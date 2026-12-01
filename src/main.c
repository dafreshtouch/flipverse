/*
 * Flipverse - src/main.c
 * Utilise par : toutes les apps (moteur commun)
 *
 * Glue Flipper : fenetre plein ecran, timer d'animation, son, LED, vibreur,
 * et lecture optionnelle des lignes perso du terminal sur la carte SD.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include "deck.h"

#include <furi_hal.h>
#include <gui/gui.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

#define HH_DATA_DIR      EXT_PATH("apps_data/flipverse") // partage par toutes les apps Flipverse
#define HH_OLD_DATA_DIR  EXT_PATH("apps_data/flippywood") // avant Flipverse (0.8)
#define HH_CUSTOM_FILE   HH_DATA_DIR "/terminal.txt"
#define HH_SETTINGS_FILE HH_DATA_DIR "/settings.bin"
#define HH_SETTINGS_MAGIC    0x48480004 // "HH" + version du format
#define HH_SETTINGS_MAGIC_V3 0x48480003 // format precedent, sans le grand ecran

typedef enum {
    EventTick,
    EventInput,
} EventType;

typedef struct {
    EventType type;
    InputEvent input;
} Event;

typedef struct {
    App app; // doit rester en premier : hh_beep() & co retrouvent la plateforme par cast
    Gui* gui;
    ViewPort* view_port;
    FuriMessageQueue* queue;
    FuriMutex* mutex;
    FuriTimer* timer;
    NotificationApp* notifications;
    bool speaker;
    uint32_t beep_until;
    float tone_freq; // derniere frequence jouee par hh_tone (0 = aucune)
    float tone_vol;
    Deck* deck; // lien avec le boitier grand ecran (NULL : coupe)
    bool deck_failed; // port occupe : on ne reessaie que si l'option est relancee
} Platform;

/* ---------- Services utilises par les modes ---------- */

void hh_beep_stop(App* app) {
    Platform* p = (Platform*)app;
    if(!p->speaker) return;
    furi_hal_speaker_stop();
    furi_hal_speaker_release();
    p->speaker = false;
    p->tone_freq = 0;
}

void hh_beep(App* app, float freq, uint32_t ms) {
    Platform* p = (Platform*)app;
    if(!app->sound) return;
    if(!p->speaker) p->speaker = furi_hal_speaker_acquire(20);
    if(!p->speaker) return;
    furi_hal_speaker_start(freq, 1.0f);
    p->tone_freq = 0;
    p->beep_until = furi_get_tick() + furi_ms_to_ticks(ms);
}

void hh_tone(App* app, float freq, float volume) {
    Platform* p = (Platform*)app;
    if(!app->sound || freq <= 0.0f || volume <= 0.0f) {
        if(p->tone_freq > 0.0f) hh_beep_stop(app);
        return;
    }
    if(!p->speaker) p->speaker = furi_hal_speaker_acquire(20);
    if(!p->speaker) return;
    // On ne relance le haut-parleur que si le son change : evite les clics
    if(freq != p->tone_freq || volume != p->tone_vol) {
        furi_hal_speaker_start(freq, volume);
        p->tone_freq = freq;
        p->tone_vol = volume;
    }
    // Filet de securite : sans nouvel appel, le son s'arrete tout seul
    p->beep_until = furi_get_tick() + furi_ms_to_ticks(150);
}

void hh_click(App* app) {
    Platform* p = (Platform*)app;
    if(!app->sound || p->tone_freq > 0.0f) return;
    if(p->speaker && furi_get_tick() < p->beep_until) return; // un bip est en cours
    if(!p->speaker) p->speaker = furi_hal_speaker_acquire(5);
    if(!p->speaker) return;
    furi_hal_speaker_start(3200.0f, 1.0f);
    furi_delay_ms(1);
    furi_hal_speaker_stop();
    p->beep_until = 0; // le tick suivant rend le haut-parleur
}

static const NotificationSequence sequence_white = {
    &message_red_255,
    &message_green_255,
    &message_blue_255,
    NULL,
};

void hh_led(App* app, HhLed led) {
    Platform* p = (Platform*)app;
    switch(led) {
    case HhLedWhite:
        notification_message(p->notifications, &sequence_white);
        break;
    case HhLedRed:
        notification_message(p->notifications, &sequence_set_only_red_255);
        break;
    case HhLedGreen:
        notification_message(p->notifications, &sequence_set_only_green_255);
        break;
    default:
        notification_message(p->notifications, &sequence_reset_rgb);
        break;
    }
}

void hh_vibro(App* app) {
    Platform* p = (Platform*)app;
    // Le vibreur fait du bruit : il suit le reglage du son
    if(app->sound) notification_message(p->notifications, &sequence_single_vibro);
}

void hh_clock(uint8_t* hour, uint8_t* minute, uint8_t* second, uint16_t* year, uint8_t* month, uint8_t* day) {
    DateTime now;
    furi_hal_rtc_get_datetime(&now);
    *hour = now.hour;
    *minute = now.minute;
    *second = now.second;
    *year = now.year;
    *month = now.month;
    *day = now.day;
}

/* ---------- Fichiers de donnees (tle.txt...) ---------- */

size_t hh_read_data_file(const char* name, char* buf, size_t size) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", HH_DATA_DIR, name);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    size_t total = 0;
    if(storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        size_t read;
        while(total < size && (read = storage_file_read(file, buf + total, size - total)) > 0) total += read;
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    return total;
}

bool hh_write_data_file(const char* name, const void* buf, size_t size) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", HH_DATA_DIR, name);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    storage_simply_mkdir(storage, HH_DATA_DIR);
    bool ok = storage_file_open(file, path, FSAM_WRITE, FSOM_CREATE_ALWAYS) &&
              storage_file_write(file, buf, size) == size;
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

bool hh_append_data_file(const char* name, const void* buf, size_t size) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", HH_DATA_DIR, name);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    storage_simply_mkdir(storage, HH_DATA_DIR);
    bool ok = storage_file_open(file, path, FSAM_WRITE, FSOM_OPEN_APPEND) &&
              storage_file_write(file, buf, size) == size;
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

bool hh_read_data_lines(const char* name, bool (*line)(const char* text, void* ctx), void* ctx) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", HH_DATA_DIR, name);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    bool found = storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING);
    if(found) {
        char buf[64];
        char text[96];
        size_t len = 0, read;
        bool more = true;
        while(more && (read = storage_file_read(file, buf, sizeof(buf))) > 0) {
            for(size_t i = 0; i < read && more; i++) {
                char ch = buf[i];
                if(ch == '\n' || ch == '\r') {
                    if(len) {
                        text[len] = '\0';
                        more = line(text, ctx);
                    }
                    len = 0;
                } else if(len < sizeof(text) - 1) {
                    text[len++] = ch;
                }
            }
        }
        if(more && len) {
            text[len] = '\0';
            line(text, ctx);
        }
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    return found;
}

// Appelle `file` pour chaque fichier du sous-dossier `dir` des donnees (false : arrete la liste)
bool hh_list_data_dir(const char* dir, bool (*file)(const char* name, void* ctx), void* ctx) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", HH_DATA_DIR, dir);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* handle = storage_file_alloc(storage);
    bool found = storage_dir_open(handle, path);
    if(found) {
        FileInfo info;
        char name[64];
        while(storage_dir_read(handle, &info, name, sizeof(name))) {
            if(!file_info_is_dir(&info) && !file(name, ctx)) break;
        }
    }
    storage_dir_close(handle);
    storage_file_free(handle);
    furi_record_close(RECORD_STORAGE);
    return found;
}

/* ---------- Ancien dossier de donnees ---------- */

// Recopie une fois les fichiers de apps_data/flippywood/ dans apps_data/flipverse/,
// sans ecraser un fichier deja present. L'ancien dossier reste en place.
static void migrate_old_data(void) {
    static const char* const names[] = {"settings.bin", "terminal.txt", "tle.txt", "marine.bin"};
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* src = storage_file_alloc(storage);
    File* dst = storage_file_alloc(storage);
    char from[96], to[96];
    uint8_t buf[64];
    size_t read;
    storage_simply_mkdir(storage, HH_DATA_DIR);
    for(size_t i = 0; i < COUNT_OF(names); i++) {
        snprintf(from, sizeof(from), "%s/%s", HH_OLD_DATA_DIR, names[i]);
        snprintf(to, sizeof(to), "%s/%s", HH_DATA_DIR, names[i]);
        if(storage_file_open(src, from, FSAM_READ, FSOM_OPEN_EXISTING) &&
           storage_file_open(dst, to, FSAM_WRITE, FSOM_CREATE_NEW)) {
            while((read = storage_file_read(src, buf, sizeof(buf))) > 0) storage_file_write(dst, buf, read);
        }
        storage_file_close(dst);
        storage_file_close(src);
    }
    storage_file_free(dst);
    storage_file_free(src);
    furi_record_close(RECORD_STORAGE);
}

/* ---------- Lignes perso du terminal ---------- */

// Une ligne de texte par ligne du fichier, 21 caracteres max, 32 lignes max.
static void load_custom_lines(App* app) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);

    if(storage_file_open(file, HH_CUSTOM_FILE, FSAM_READ, FSOM_OPEN_EXISTING)) {
        char buf[64];
        size_t read;
        uint8_t col = 0;
        while(app->custom_count < HH_CUSTOM_MAX && (read = storage_file_read(file, buf, sizeof(buf))) > 0) {
            for(size_t i = 0; i < read && app->custom_count < HH_CUSTOM_MAX; i++) {
                char ch = buf[i];
                if(ch == '\n') {
                    if(col) app->custom_count++;
                    col = 0;
                } else if(ch >= ' ' && ch <= '~' && col < TERM_COLS) {
                    app->custom[app->custom_count][col++] = ch;
                    app->custom[app->custom_count][col] = '\0';
                }
            }
        }
        if(col && app->custom_count < HH_CUSTOM_MAX) app->custom_count++;
    }

    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

/* ---------- Reglages memorises d'un lancement a l'autre ---------- */

typedef struct {
    uint32_t magic;
    uint16_t countdown_set_s;
    uint8_t sound;
    uint8_t dark;
    uint8_t zone_home;
    uint8_t zone_sel;
    uint8_t world_view;
    uint8_t pomo_focus_min;
    uint8_t deck; // depuis la version 4
    uint8_t reserved[3];
} Settings;

#define HH_SETTINGS_SIZE_V3 12 // le format 3 est le debut du format 4
_Static_assert(sizeof(Settings) == 16, "settings.bin: format 4 is 16 bytes");

static void settings_load(App* app) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    Settings settings;
    memset(&settings, 0, sizeof(settings));
    size_t read = 0;
    if(storage_file_open(file, HH_SETTINGS_FILE, FSAM_READ, FSOM_OPEN_EXISTING)) {
        read = storage_file_read(file, &settings, sizeof(settings));
    }

    // Un fichier au format 3 se relit tel quel : le grand ecran reste coupe
    if((settings.magic == HH_SETTINGS_MAGIC && read == sizeof(settings)) ||
       (settings.magic == HH_SETTINGS_MAGIC_V3 && read == HH_SETTINGS_SIZE_V3)) {
        app->sound = settings.sound != 0;
        app->deck = settings.deck != 0;
        app->dark = settings.dark != 0;
        app->world_view = settings.world_view != 0;
        if(settings.zone_home < ZONE_COUNT) app->zone_home = settings.zone_home;
        if(settings.zone_sel < ZONE_COUNT) app->zone_sel = settings.zone_sel;
        if(settings.pomo_focus_min >= 5 && settings.pomo_focus_min <= 90) {
            app->pomo_focus_min = settings.pomo_focus_min;
        }
        if(settings.countdown_set_s >= 5 && settings.countdown_set_s <= 5999) {
            app->countdown_set_s = settings.countdown_set_s;
        }
    }

    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

static void settings_save(const App* app) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    Settings settings = {
        .magic = HH_SETTINGS_MAGIC,
        .countdown_set_s = app->countdown_set_s,
        .sound = app->sound,
        .dark = app->dark,
        .zone_home = app->zone_home,
        .zone_sel = app->zone_sel,
        .world_view = app->world_view,
        .pomo_focus_min = app->pomo_focus_min,
        .deck = app->deck,
    };

    storage_simply_mkdir(storage, HH_DATA_DIR);
    if(storage_file_open(file, HH_SETTINGS_FILE, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        storage_file_write(file, &settings, sizeof(settings));
    }

    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

/* ---------- Callbacks ---------- */

static void draw_callback(Canvas* canvas, void* context) {
    Platform* p = context;
    furi_mutex_acquire(p->mutex, FuriWaitForever);
    hh_draw(canvas, &p->app);
    furi_mutex_release(p->mutex);
}

static void input_callback(InputEvent* input, void* context) {
    Platform* p = context;
    Event event = {.type = EventInput, .input = *input};
    furi_message_queue_put(p->queue, &event, FuriWaitForever);
}

static void timer_callback(void* context) {
    Platform* p = context;
    Event event = {.type = EventTick};
    furi_message_queue_put(p->queue, &event, 0);
}

/* ---------- Grand ecran (boitier Flipverse Deck) ---------- */

// Touche venue du boitier : meme file que les touches du Flipper, qui continuent de marcher
static void deck_input_callback(InputKey key, InputType type, void* context) {
    Platform* p = context;
    Event event = {.type = EventInput, .input = {.key = key, .type = type}};
    furi_message_queue_put(p->queue, &event, 0);
}

// Ouvre ou ferme le lien selon l'option du menu, et tient l'etat affiche a jour.
// Hors du verrou de l'app : ouvrir ou fermer le lien prend celui de la GUI, qui dessine sous le notre.
static void deck_sync(Platform* p) {
    App* app = &p->app;
    furi_mutex_acquire(p->mutex, FuriWaitForever);
    bool wanted = app->deck;
    furi_mutex_release(p->mutex);

    if(wanted && !p->deck && !p->deck_failed) {
        p->deck = deck_start(p->gui, menu_pages[0].title, deck_input_callback, p);
        p->deck_failed = (p->deck == NULL);
    } else if(!wanted) {
        if(p->deck) deck_stop(p->deck);
        p->deck = NULL;
        p->deck_failed = false;
    }

    DeckState state = DeckOff;
    if(wanted) state = !p->deck ? DeckBusy : (deck_is_linked(p->deck) ? DeckLinked : DeckWaiting);
    furi_mutex_acquire(p->mutex, FuriWaitForever);
    if(app->deck == wanted) app->deck_state = state;
    furi_mutex_release(p->mutex);
}

/* ---------- Point d'entree ---------- */

int32_t hh_main(void) {

    Platform* p = malloc(sizeof(Platform));
    memset(p, 0, sizeof(Platform));
    hh_init(&p->app);
    srand(furi_hal_random_get());
    migrate_old_data();
    settings_load(&p->app);
    load_custom_lines(&p->app);
    app_init(&p->app);

    p->queue = furi_message_queue_alloc(16, sizeof(Event));
    p->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    p->notifications = furi_record_open(RECORD_NOTIFICATION);

    p->view_port = view_port_alloc();
    view_port_draw_callback_set(p->view_port, draw_callback, p);
    view_port_input_callback_set(p->view_port, input_callback, p);
    p->gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(p->gui, p->view_port, GuiLayerFullscreen);

    // Un accessoire d'ecran ne doit jamais s'eteindre en pleine prise
    notification_message(p->notifications, &sequence_display_backlight_enforce_on);

    p->timer = furi_timer_alloc(timer_callback, FuriTimerTypePeriodic, p);
    furi_timer_start(p->timer, furi_ms_to_ticks(HH_TICK_MS));

    Event event;
    bool running = true;
    while(running) {
        if(furi_message_queue_get(p->queue, &event, FuriWaitForever) != FuriStatusOk) continue;

        furi_mutex_acquire(p->mutex, FuriWaitForever);
        if(event.type == EventTick) {
            if(p->speaker && furi_get_tick() >= p->beep_until) hh_beep_stop(&p->app);
            hh_tick(&p->app);
        } else {
            running = hh_input(&p->app, event.input.key, event.input.type);
        }
        furi_mutex_release(p->mutex);
        if(running) deck_sync(p);
        view_port_update(p->view_port);
    }

    if(p->deck) deck_stop(p->deck);
    furi_timer_stop(p->timer);
    furi_timer_free(p->timer);
    // Le dessin peut encore tourner dans le thread de la GUI : on garde le verrou
    furi_mutex_acquire(p->mutex, FuriWaitForever);
    hh_exit(&p->app);
    furi_mutex_release(p->mutex);
    settings_save(&p->app);
    notification_message(p->notifications, &sequence_reset_rgb);
    notification_message(p->notifications, &sequence_display_backlight_enforce_auto);

    gui_remove_view_port(p->gui, p->view_port);
    view_port_free(p->view_port);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_NOTIFICATION);
    furi_mutex_free(p->mutex);
    furi_message_queue_free(p->queue);
    free(p);
    return 0;
}

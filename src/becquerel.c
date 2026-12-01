/*
 * Flipverse - src/becquerel.c
 * Utilise par : Becquerel
 *
 * Un compteur Geiger : un module a tube (J305, M4011, SBM-20...) alimente par la sortie 5 V
 * du Flipper, ses impulsions sur la broche A7, comptees par une interruption.
 * - Counter : coups par minute, debit de dose en uSv/h, incertitude statistique, clics et LED ;
 * - History : les 60 dernieres secondes et les 2 dernieres heures ;
 * - Dose : dose recue depuis le debut, comparee a des doses de tous les jours ;
 * - Tube : le facteur de conversion du tube, l'alarme, les clics ;
 * - Wiring : le branchement.
 * L'interruption ne fait que compter (rien d'autre n'est permis dans une interruption) ; le
 * reste est fait a chaque tick. Une ligne par minute dans geiger.csv sur la carte SD.
 * A7 partage la ligne d'interruption 7 avec l'UART (broche 14) qu'ecoute le service Expansion
 * du firmware : il est coupe pendant la mesure (sinon le Flipper plante), puis relance.
 * En quittant : l'interruption est retiree, Expansion relance et le 5 V coupe, s'il a ete
 * allume ici.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <furi_hal.h>
#include <math.h>

#define GEIGER_MAGIC 0x47454931 // "GEI1"
#define TICKS_PER_S  (1000 / HH_TICK_MS)
#define MINUTES      120

typedef struct {
    const char* name;
    uint16_t cpm_per_usv; // coups par minute pour 1 uSv/h (gamma du cesium 137)
} Tube;

static const Tube tubes[] = {
    {"J305", 123}, {"M4011", 151}, {"SBM-20", 175}, {"STS-5", 175}, {"Custom", 0},
};
#define TUBE_CUSTOM (COUNT_OF(tubes) - 1)

typedef struct {
    bool started;
    bool powered;
    volatile uint32_t pulses; // ecrit par l'interruption
    uint32_t seen;
    uint32_t total;
    uint32_t seconds;
    uint32_t sub;
    uint32_t sec_acc;
    uint16_t per_sec[60];
    uint8_t sec_head;
    uint16_t per_min[MINUTES];
    uint8_t min_head, min_n;
    uint32_t min_acc;
    uint8_t led_ticks;
    bool alarm;
} GeigerHw;

static GeigerHw gh;

void becquerel_prefs_init(App* app) {
    GeigerPrefs* c = &app->cfg.geiger;
    c->tube = 0;
    c->custom_cpm = 150;
    c->alarm100 = 50;
    c->clicks = 1;
    c->led = 1;
    prefs_open(app, "becquerel.bin", GEIGER_MAGIC, sizeof(GeigerPrefs));
    if(c->tube >= COUNT_OF(tubes)) c->tube = 0;
    if(c->custom_cpm < 10 || c->custom_cpm > 2000) c->custom_cpm = 150;
    if(c->alarm100 < 10 || c->alarm100 > 10000) c->alarm100 = 50;
    c->clicks = c->clicks ? 1 : 0;
    c->led = c->led ? 1 : 0;
}

static float cpm_per_usv(const App* app) {
    const GeigerPrefs* c = &app->cfg.geiger;
    return c->tube == TUBE_CUSTOM ? (float)c->custom_cpm : (float)tubes[c->tube].cpm_per_usv;
}

/* ---------- Interruption et alimentation ---------- */

static void pulse_isr(void* context) {
    UNUSED(context);
    gh.pulses++;
}

static void session_start(void) {
    if(gh.started) return;
    gh.started = true;
    gh.powered = hw_otg_on();
    // A7 partage la ligne d'interruption 7 avec l'UART qu'ecoute le service Expansion
    hw_expansion_pause();
    // Sortie du module : niveau haut au repos, une impulsion basse par coup
    furi_hal_gpio_init(&gpio_ext_pa7, GpioModeInterruptFall, GpioPullUp, GpioSpeedVeryHigh);
    furi_hal_gpio_add_int_callback(&gpio_ext_pa7, pulse_isr, NULL);
}

static void session_stop(void) {
    if(!gh.started) return;
    furi_hal_gpio_remove_int_callback(&gpio_ext_pa7);
    furi_hal_gpio_init_simple(&gpio_ext_pa7, GpioModeAnalog);
    hw_expansion_resume();
    hw_otg_off();
    gh.started = false;
}

/* ---------- Comptage, a chaque tick ---------- */

// Coups par minute sur la derniere minute (ou depuis le debut, s'il y a moins d'une minute)
static float cpm_now(uint32_t* counts) {
    uint32_t n = gh.seconds < 60 ? gh.seconds : 60, sum = 0;
    for(uint32_t i = 0; i < n; i++) sum += gh.per_sec[(gh.sec_head + 60 - 1 - i) % 60];
    if(counts) *counts = sum;
    return n ? sum * 60.0f / n : 0.0f;
}

static void log_minute(App* app, uint32_t cpm) {
    uint8_t h, m, s, mo, d;
    uint16_t y;
    hh_clock(&h, &m, &s, &y, &mo, &d);
    char usv[16], line[64];
    tools_fixed(usv, sizeof(usv), cpm / cpm_per_usv(app), 3);
    int n = snprintf(line, sizeof(line), "%04u-%02u-%02u %02u:%02u,%lu,%s\n", y, mo, d, h, m, (unsigned long)cpm, usv);
    if(n > 0) hh_append_data_file("geiger.csv", line, (size_t)n);
}

void becquerel_background(App* app) {
    GeigerPrefs* c = &app->cfg.geiger;
    prefs_background(app);
    if(gh.led_ticks && --gh.led_ticks == 0 && !gh.alarm) hh_led(app, HhLedOff);
    if(!gh.started) return;
    uint32_t now = gh.pulses;
    uint32_t fresh = now - gh.seen;
    gh.seen = now;
    gh.sec_acc += fresh;
    gh.total += fresh;
    if(fresh) {
        // Un clic par coup (trois au plus par tick), un eclair vert
        for(uint32_t i = 0; i < fresh && i < 3 && c->clicks; i++) hh_click(app);
        if(c->led && !gh.alarm) {
            hh_led(app, HhLedGreen);
            gh.led_ticks = 1;
        }
    }
    if(++gh.sub < TICKS_PER_S) return;
    gh.sub = 0;
    gh.per_sec[gh.sec_head] = (uint16_t)(gh.sec_acc > 65535 ? 65535 : gh.sec_acc);
    gh.sec_head = (uint8_t)((gh.sec_head + 1) % 60);
    gh.min_acc += gh.sec_acc;
    gh.sec_acc = 0;
    gh.seconds++;
    if(gh.seconds % 60 == 0) {
        gh.per_min[gh.min_head] = (uint16_t)(gh.min_acc > 65535 ? 65535 : gh.min_acc);
        gh.min_head = (uint8_t)((gh.min_head + 1) % MINUTES);
        if(gh.min_n < MINUTES) gh.min_n++;
        log_minute(app, gh.min_acc);
        gh.min_acc = 0;
    }
    // Alarme : au-dessus du seuil, apres 10 s de mesure
    float usv = cpm_now(NULL) / cpm_per_usv(app);
    bool alarm = gh.seconds >= 10 && usv * 100.0f > c->alarm100;
    if(alarm && gh.seconds % 2 == 0) hh_beep(app, 2637.0f, 150);
    if(alarm != gh.alarm) hh_led(app, alarm ? HhLedRed : HhLedOff);
    gh.alarm = alarm;
}

void becquerel_exit(App* app) {
    session_stop();
    prefs_flush(app);
}

/* ---------- Ecrans ---------- */

static void fmt_usv(char* out, size_t size, float usv) {
    char num[12];
    if(usv >= 1000.0f) {
        tools_fixed(num, sizeof(num), usv / 1000.0f, 2);
        snprintf(out, size, "%s mSv", num);
    } else {
        tools_fixed(num, sizeof(num), usv, usv >= 10.0f ? 1 : usv >= 1.0f ? 2 : 3);
        snprintf(out, size, "%s uSv", num);
    }
}

static void draw_counter(Canvas* canvas, App* app) {
    char buf[40], a[24];
    uint32_t counts;
    float cpm = cpm_now(&counts);
    float usv = cpm / cpm_per_usv(app);
    tools_header(canvas, app, gh.alarm ? "COUNTER  ALARM" : "COUNTER", tubes[app->cfg.geiger.tube].name);

    snprintf(buf, sizeof(buf), "%lu", (unsigned long)lroundf(cpm));
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 70, 30, AlignRight, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 73, 21, "counts");
    canvas_draw_str(canvas, 73, 30, gh.seconds < 60 ? "/min est." : "/min");

    canvas_set_font(canvas, FontPrimary);
    fmt_usv(a, sizeof(a), usv);
    snprintf(buf, sizeof(buf), "%s/h", a);
    canvas_draw_str(canvas, 2, 43, buf);
    canvas_set_font(canvas, FontSecondary);
    if(counts) {
        snprintf(buf, sizeof(buf), "+-%ld%%", lroundf(100.0f / sqrtf((float)counts)));
        canvas_draw_str_aligned(canvas, 126, 43, AlignRight, AlignBottom, buf);
    }

    // Echelle : fond naturel, eleve, haut (0,3 et 1 uSv/h), sur une echelle logarithmique
    int32_t x0 = 2, w = 124, y = 47;
    canvas_draw_frame(canvas, x0, y, w, 6);
    float pos = usv <= 0.03f ? 0.0f : (log10f(usv) + 1.5f) / 3.5f; // 0,03 a 100 uSv/h
    if(pos > 1.0f) pos = 1.0f;
    canvas_draw_box(canvas, x0 + 1, y + 1, (int32_t)(pos * (w - 2)), 4);
    for(int8_t i = 0; i < 2; i++) {
        float mark = ((i ? 0.0f : log10f(0.3f)) + 1.5f) / 3.5f;
        int32_t mx = x0 + (int32_t)(mark * (w - 2));
        canvas_draw_line(canvas, mx, y - 2, mx, y + 7);
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 63, "natural");
    canvas_draw_str(canvas, 58, 63, "raised");
    canvas_draw_str_aligned(canvas, 126, 63, AlignRight, AlignBottom, "high");
    if(gh.started && !gh.total && gh.seconds > 60) {
        hh_bg(canvas, app);
        canvas_draw_box(canvas, 0, 32, 128, 22);
        hh_fg(canvas, app);
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 42, AlignCenter, AlignBottom, "No pulse in a minute:");
        canvas_draw_str_aligned(canvas, 64, 52, AlignCenter, AlignBottom, "check the wiring (OK)");
    }
}

static void draw_history(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    char buf[24];
    bool minutes = s->view == 0;
    tools_header(canvas, app, "HISTORY", minutes ? "2 h, OK: 60 s" : "60 s, OK: 2 h");
    uint8_t n = minutes ? gh.min_n : (uint8_t)(gh.seconds < 60 ? gh.seconds : 60);
    if(!n) {
        canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignBottom, minutes ? "First minute..." : "Counting...");
        return;
    }
    uint16_t top = 1;
    for(uint8_t i = 0; i < n; i++) {
        uint16_t v = minutes ? gh.per_min[(gh.min_head + MINUTES - 1 - i) % MINUTES] : gh.per_sec[(gh.sec_head + 60 - 1 - i) % 60];
        if(v > top) top = v;
    }
    int32_t bar = minutes ? 1 : 2;
    for(uint8_t i = 0; i < n; i++) {
        uint16_t v = minutes ? gh.per_min[(gh.min_head + MINUTES - 1 - i) % MINUTES] : gh.per_sec[(gh.sec_head + 60 - 1 - i) % 60];
        int32_t h = v * 44 / top;
        int32_t x = 126 - (i + 1) * bar;
        if(x < 2) break;
        if(h) canvas_draw_box(canvas, x, 58 - h, bar, h);
    }
    canvas_draw_line(canvas, 0, 58, 127, 58);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "max %u%s", top, minutes ? "/min" : "/s");
    canvas_draw_str_aligned(canvas, 64, 64, AlignCenter, AlignBottom, buf);
    canvas_draw_str(canvas, 2, 64, minutes ? "-2 h" : "-60 s");
    canvas_draw_str_aligned(canvas, 127, 64, AlignRight, AlignBottom, "now");
}

static void draw_dose(Canvas* canvas, App* app) {
    char buf[48], a[24];
    float dose = gh.total / cpm_per_usv(app) / 60.0f; // uSv
    tools_header(canvas, app, "DOSE", "since start");
    canvas_set_font(canvas, FontPrimary);
    fmt_usv(a, sizeof(a), dose);
    canvas_draw_str(canvas, 2, 24, a);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", (unsigned long)(gh.seconds / 3600), (unsigned long)(gh.seconds / 60 % 60),
             (unsigned long)(gh.seconds % 60));
    canvas_draw_str_aligned(canvas, 126, 24, AlignRight, AlignBottom, buf);
    snprintf(buf, sizeof(buf), "%lu counts", (unsigned long)gh.total);
    canvas_draw_str(canvas, 2, 34, buf);
    // Reperes : doses de la vie courante
    static const struct {
        const char* what;
        float usv;
    } refs[] = {
        {"a banana", 0.1f}, {"a dental X-ray", 5.0f}, {"a flight Paris-NY", 40.0f}, {"a chest CT scan", 7000.0f},
    };
    canvas_set_font(canvas, FontBatteryPercent);
    for(uint8_t i = 0; i < COUNT_OF(refs); i++) {
        float r = dose / refs[i].usv;
        if(r >= 1.0f) {
            tools_fixed(a, sizeof(a), r, r < 10.0f ? 1 : 0);
            snprintf(buf, sizeof(buf), "%s x %s", a, refs[i].what);
        } else if(r >= 0.01f) {
            snprintf(buf, sizeof(buf), "%ld%% of %s", lroundf(r * 100.0f), refs[i].what);
        } else {
            snprintf(buf, sizeof(buf), "<1%% of %s", refs[i].what);
        }
        canvas_draw_str(canvas, 2, 42 + i * 7, buf);
    }
}

static void draw_tube(Canvas* canvas, App* app) {
    SensorScreenState* s = &app->s.sensor;
    GeigerPrefs* c = &app->cfg.geiger;
    char val[24], a[16];
    tools_header(canvas, app, "TUBE", "");
    tools_field(canvas, app, 0, 11, HH_W, "Tube", tubes[c->tube].name, s->field == 0);
    snprintf(val, sizeof(val), "%ld cpm", lroundf(cpm_per_usv(app)));
    tools_field(canvas, app, 0, 20, HH_W, c->tube == TUBE_CUSTOM ? "1 uSv/h is" : "1 uSv/h is (fixed)", val, s->field == 1);
    tools_fixed(a, sizeof(a), c->alarm100 / 100.0f, 2);
    snprintf(val, sizeof(val), "%s uSv/h", a);
    tools_field(canvas, app, 0, 29, HH_W, "Alarm above", val, s->field == 2);
    tools_field(canvas, app, 0, 38, HH_W, "Clicks", c->clicks ? "on" : "off", s->field == 3);
    tools_field(canvas, app, 0, 47, HH_W, "LED flash", c->led ? "on" : "off", s->field == 4);
    tools_hint(canvas, app, "Cs-137 gamma factors");
}

static void draw_wiring(Canvas* canvas, App* app) {
    char buf[40];
    tools_header(canvas, app, "WIRING", "Geiger module");
    static const char* const flip[3] = {"1  5V", "8  GND", "2  A7"};
    static const char* const board[3] = {"5V", "GND", "OUT"};
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < 3; i++) {
        int32_t y = 21 + i * 10;
        canvas_draw_str(canvas, 2, y, flip[i]);
        for(int32_t x = 36; x < 86; x += 2) canvas_draw_dot(canvas, x, y - 3);
        canvas_draw_str(canvas, 90, y, board[i]);
    }
    canvas_draw_frame(canvas, 86, 12, 38, 34);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 2, 53, "5V signal: use 10k/20k");
    snprintf(buf, sizeof(buf), "5 V %s, %lu pulses", hw_otg_is_on() ? "on" : "off", (unsigned long)gh.total);
    canvas_draw_str(canvas, 2, 61, buf);
}

/* ---------- Module ---------- */

void becquerel_enter(App* app) {
    // La mesure demarre au premier ecran de mesure et ne s'arrete qu'en quittant l'app
    if(app->mode != ModeGeigerTube) session_start();
}

void becquerel_tick(App* app) {
    UNUSED(app);
}

void becquerel_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeGeiger:
        draw_counter(canvas, app);
        break;
    case ModeGeigerHistory:
        draw_history(canvas, app);
        break;
    case ModeGeigerDose:
        draw_dose(canvas, app);
        break;
    case ModeGeigerTube:
        draw_tube(canvas, app);
        break;
    default:
        draw_wiring(canvas, app);
        break;
    }
}

void becquerel_input(App* app, InputKey key, InputType type) {
    SensorScreenState* s = &app->s.sensor;
    GeigerPrefs* c = &app->cfg.geiger;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(app->mode == ModeGeiger && key == InputKeyOk && !gh.total) {
        hh_enter(app, ModeGeigerWiring);
        return;
    }
    if(app->mode == ModeGeigerHistory && key == InputKeyOk) {
        s->view ^= 1;
        return;
    }
    if(app->mode != ModeGeigerTube) return;
    if(key == InputKeyUp) s->field = (uint8_t)((s->field + 4) % 5);
    if(key == InputKeyDown || key == InputKeyOk) s->field = (uint8_t)((s->field + 1) % 5);
    int32_t d = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!d) return;
    int32_t fast = type == InputTypeRepeat ? 10 : 1;
    if(s->field == 0) c->tube = (uint8_t)((c->tube + COUNT_OF(tubes) + d) % COUNT_OF(tubes));
    if(s->field == 1 && c->tube == TUBE_CUSTOM) {
        int32_t v = c->custom_cpm + d * fast;
        c->custom_cpm = (uint16_t)(v < 10 ? 10 : v > 2000 ? 2000 : v);
    }
    if(s->field == 2) {
        int32_t v = c->alarm100 + d * 5 * fast;
        c->alarm100 = (uint16_t)(v < 10 ? 10 : v > 10000 ? 10000 : v);
    }
    if(s->field == 3) c->clicks ^= 1;
    if(s->field == 4) c->led ^= 1;
    prefs_touch(app);
}

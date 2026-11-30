/*
 * Flippywood - src/deck.c
 * Utilise par : les cinq apps (moteur commun)
 *
 * Grand ecran : recopie l'ecran de l'app sur le boitier Flippywood Deck (ESP32 + ecran 3,5")
 * par l'USART du port GPIO, et rejoue dans l'app les touches du boitier.
 *
 * La GUI nous passe chaque image affichee (gui_add_framebuffer_callback) ; un thread
 * l'envoie au boitier, en ne transmettant que ce qui a change depuis l'image precedente.
 * Rien n'est emis tant que le boitier ne s'est pas annonce : sans boitier, l'option ne
 * fait qu'ecouter le port.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "deck.h"
#include "deck_proto.h"

#include <furi_hal.h>
#include <furi_hal_serial.h>
#include <furi_hal_serial_control.h>
#include <expansion/expansion.h>

#define DECK_FRAME_MIN_MS 33 // au plus 30 images par seconde
#define DECK_KEYFRAME_MS  2000 // une image complete de temps en temps, par securite
#define DECK_ALIVE_MS     1000 // sans image a envoyer, on salue quand meme le boitier

typedef enum {
    DeckFlagStop = (1 << 0),
    DeckFlagRx = (1 << 1),
    DeckFlagFrame = (1 << 2),
} DeckFlag;

#define DECK_FLAGS_ALL (DeckFlagStop | DeckFlagRx | DeckFlagFrame)

typedef enum {
    RxSync0,
    RxSync1,
    RxType,
    RxLen0,
    RxLen1,
    RxData,
    RxCrc,
} RxState;

struct Deck {
    Gui* gui;
    char name[DECK_NAME_MAX + 1];
    DeckInputCallback input_cb;
    void* input_ctx;

    Expansion* expansion;
    FuriHalSerialHandle* serial;
    bool otg_ours; // c'est nous qui avons allume le 5 V du port GPIO
    FuriThread* thread;
    FuriStreamBuffer* rx;

    // Derniere image recue de la GUI (protegee par fb_mutex)
    FuriMutex* fb_mutex;
    uint8_t fb_new[DECK_FB_SIZE];
    bool fb_dirty;

    // Etat du thread d'envoi
    uint8_t fb_sent[DECK_FB_SIZE]; // ce que le boitier affiche
    uint8_t fb_work[DECK_FB_SIZE];
    uint8_t tx[DECK_MAX_PAYLOAD + 8];
    uint8_t seq;
    bool need_full;
    bool pending; // une image attend son tour (limite de debit)
    volatile bool linked;
    uint32_t heard_at;
    uint32_t sent_at; // derniere image
    uint32_t full_at; // derniere image complete
    uint32_t tx_at; // dernier paquet, quel qu'il soit

    // Decodeur des paquets du boitier
    RxState rx_state;
    uint8_t rx_type;
    uint16_t rx_len;
    uint16_t rx_pos;
    uint8_t rx_crc;
    uint8_t rx_buf[8];
};

/* ---------- Envoi ---------- */

// Envoie le paquet prepare dans deck->tx (donnees deja en place a partir de tx + 5)
static void deck_tx(Deck* deck, uint8_t type, size_t len) {
    uint8_t* p = deck->tx;
    p[0] = DECK_SYNC0;
    p[1] = DECK_SYNC1;
    p[2] = type;
    p[3] = len & 0xFF;
    p[4] = len >> 8;
    p[5 + len] = deck_crc8(0, p + 2, 3 + len);
    furi_hal_serial_tx(deck->serial, p, 6 + len);
    deck->tx_at = furi_get_tick();
}

static void deck_send(Deck* deck, uint8_t type, const uint8_t* a, size_t a_len, const uint8_t* b, size_t b_len) {
    if(a_len) memcpy(deck->tx + 5, a, a_len);
    if(b_len) memcpy(deck->tx + 5 + a_len, b, b_len);
    deck_tx(deck, type, a_len + b_len);
}

static void deck_send_hello(Deck* deck) {
    uint8_t version = DECK_PROTO_VERSION;
    deck_send(deck, DECK_PKT_HELLO, &version, 1, (const uint8_t*)deck->name, strlen(deck->name));
}

// Differences entre deux images ; renvoie 0 si elles prennent autant de place qu'une image complete
static size_t deck_encode_delta(const uint8_t* old, const uint8_t* cur, uint8_t* out, size_t max) {
    size_t i = 0, o = 0;
    while(i < DECK_FB_SIZE) {
        size_t n = 0;
        if(old[i] == cur[i]) {
            while(i < DECK_FB_SIZE && n < 128 && old[i] == cur[i]) {
                i++;
                n++;
            }
            if(o + 1 > max) return 0;
            out[o++] = 0x80 | (n - 1);
        } else {
            size_t start = i;
            // Un octet identique isole reste dans le bloc : moins cher qu'un nouveau bloc
            while(i < DECK_FB_SIZE && n < 128 &&
                  (old[i] != cur[i] || (i + 1 < DECK_FB_SIZE && old[i + 1] != cur[i + 1]))) {
                i++;
                n++;
            }
            if(o + 1 + n > max) return 0;
            out[o++] = n - 1;
            memcpy(out + o, cur + start, n);
            o += n;
        }
    }
    return o;
}

static void deck_send_frame(Deck* deck, uint32_t now) {
    furi_mutex_acquire(deck->fb_mutex, FuriWaitForever);
    memcpy(deck->fb_work, deck->fb_new, DECK_FB_SIZE);
    deck->fb_dirty = false;
    furi_mutex_release(deck->fb_mutex);

    if(now - deck->full_at >= furi_ms_to_ticks(DECK_KEYFRAME_MS)) deck->need_full = true;

    // Les differences s'ecrivent juste apres l'en-tete du paquet : 5 octets + le numero d'image
    uint8_t* delta = deck->tx + 6;
    size_t delta_len = 0;
    if(!deck->need_full) {
        if(memcmp(deck->fb_work, deck->fb_sent, DECK_FB_SIZE) == 0) return; // rien n'a change
        delta_len = deck_encode_delta(deck->fb_sent, deck->fb_work, delta, DECK_FB_SIZE - 8);
    }

    deck->seq++;
    if(delta_len) {
        deck->tx[5] = deck->seq; // les differences sont deja en place, juste derriere
        deck_tx(deck, DECK_PKT_DELTA, 1 + delta_len);
    } else {
        deck_send(deck, DECK_PKT_FULL, &deck->seq, 1, deck->fb_work, DECK_FB_SIZE);
        deck->need_full = false;
        deck->full_at = now;
    }
    memcpy(deck->fb_sent, deck->fb_work, DECK_FB_SIZE);
    deck->sent_at = now;
}

/* ---------- Reception ---------- */

static void deck_handle_packet(Deck* deck) {
    deck->heard_at = furi_get_tick();
    if(!deck->linked) {
        // Le boitier vient d'apparaitre (ou de redemarrer) : on se presente et on renvoie tout
        deck->linked = true;
        deck_send_hello(deck);
        deck->need_full = true;
        deck->pending = true;
    }

    switch(deck->rx_type) {
    case DECK_PKT_REQ_FULL:
        deck->need_full = true;
        deck->pending = true;
        break;
    case DECK_PKT_INPUT:
        if(deck->rx_len >= 2 && deck->rx_buf[0] < DECK_KEY_COUNT && deck->rx_buf[1] <= DECK_TYPE_REPEAT) {
            deck->input_cb((InputKey)deck->rx_buf[0], (InputType)deck->rx_buf[1], deck->input_ctx);
        }
        break;
    default:
        break;
    }
}

static void deck_parse(Deck* deck, uint8_t byte) {
    switch(deck->rx_state) {
    case RxSync0:
        if(byte == DECK_SYNC0) deck->rx_state = RxSync1;
        break;
    case RxSync1:
        deck->rx_state = (byte == DECK_SYNC1) ? RxType : (byte == DECK_SYNC0 ? RxSync1 : RxSync0);
        break;
    case RxType:
        deck->rx_type = byte;
        deck->rx_crc = deck_crc8(0, &byte, 1);
        deck->rx_state = RxLen0;
        break;
    case RxLen0:
        deck->rx_len = byte;
        deck->rx_crc = deck_crc8(deck->rx_crc, &byte, 1);
        deck->rx_state = RxLen1;
        break;
    case RxLen1:
        deck->rx_len |= byte << 8;
        deck->rx_crc = deck_crc8(deck->rx_crc, &byte, 1);
        deck->rx_pos = 0;
        // Le boitier n'envoie que des petits paquets : le reste est du bruit
        if(deck->rx_len > sizeof(deck->rx_buf)) {
            deck->rx_state = RxSync0;
        } else {
            deck->rx_state = deck->rx_len ? RxData : RxCrc;
        }
        break;
    case RxData:
        deck->rx_buf[deck->rx_pos++] = byte;
        deck->rx_crc = deck_crc8(deck->rx_crc, &byte, 1);
        if(deck->rx_pos >= deck->rx_len) deck->rx_state = RxCrc;
        break;
    case RxCrc:
        if(byte == deck->rx_crc) deck_handle_packet(deck);
        deck->rx_state = RxSync0;
        break;
    }
}

// Appele sous interruption : on stocke, le thread decode
static void deck_rx_callback(FuriHalSerialHandle* handle, FuriHalSerialRxEvent event, void* context) {
    Deck* deck = context;
    if(event & FuriHalSerialRxEventData) {
        while(furi_hal_serial_async_rx_available(handle)) {
            uint8_t byte = furi_hal_serial_async_rx(handle);
            furi_stream_buffer_send(deck->rx, &byte, 1, 0);
        }
        furi_thread_flags_set(furi_thread_get_id(deck->thread), DeckFlagRx);
    }
}

/* ---------- Image affichee par la GUI ---------- */

static void deck_framebuffer_callback(uint8_t* data, size_t size, CanvasOrientation orientation, void* context) {
    Deck* deck = context;
    UNUSED(orientation); // les apps Flippywood sont toujours a l'horizontale
    if(size != DECK_FB_SIZE || !deck->linked) return;
    furi_mutex_acquire(deck->fb_mutex, FuriWaitForever);
    memcpy(deck->fb_new, data, DECK_FB_SIZE);
    deck->fb_dirty = true;
    furi_mutex_release(deck->fb_mutex);
    furi_thread_flags_set(furi_thread_get_id(deck->thread), DeckFlagFrame);
}

/* ---------- Thread d'envoi ---------- */

static int32_t deck_worker(void* context) {
    Deck* deck = context;
    uint8_t buf[32];

    while(true) {
        uint32_t flags = furi_thread_flags_wait(DECK_FLAGS_ALL, FuriFlagWaitAny, furi_ms_to_ticks(20));
        if(!(flags & FuriFlagError) && (flags & DeckFlagStop)) break;

        size_t n;
        while((n = furi_stream_buffer_receive(deck->rx, buf, sizeof(buf), 0)) > 0) {
            for(size_t i = 0; i < n; i++) deck_parse(deck, buf[i]);
        }

        uint32_t now = furi_get_tick();
        if(deck->linked && now - deck->heard_at > furi_ms_to_ticks(DECK_TIMEOUT_MS)) {
            deck->linked = false; // boitier debranche ou eteint
            deck->pending = false;
        }
        if(!deck->linked) continue;

        furi_mutex_acquire(deck->fb_mutex, FuriWaitForever);
        if(deck->fb_dirty) deck->pending = true;
        furi_mutex_release(deck->fb_mutex);

        if(deck->pending && now - deck->sent_at >= furi_ms_to_ticks(DECK_FRAME_MIN_MS)) {
            deck->pending = false;
            deck_send_frame(deck, now);
        }
        if(now - deck->tx_at >= furi_ms_to_ticks(DECK_ALIVE_MS)) deck_send_hello(deck);
    }

    if(deck->linked) deck_send(deck, DECK_PKT_BYE, NULL, 0, NULL, 0);
    furi_hal_serial_tx_wait_complete(deck->serial);
    return 0;
}

/* ---------- Interface pour main.c ---------- */

Deck* deck_start(Gui* gui, const char* name, DeckInputCallback input_cb, void* input_ctx) {
    Deck* deck = malloc(sizeof(Deck));
    memset(deck, 0, sizeof(Deck));
    deck->gui = gui;
    strlcpy(deck->name, name, sizeof(deck->name));
    deck->input_cb = input_cb;
    deck->input_ctx = input_ctx;

    // Le service "Expansion modules" ecoute peut-etre deja le port : on le met en pause
    deck->expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(deck->expansion);

    deck->serial = furi_hal_serial_control_acquire(FuriHalSerialIdUsart);
    if(!deck->serial) {
        expansion_enable(deck->expansion);
        furi_record_close(RECORD_EXPANSION);
        free(deck);
        return NULL; // port deja pris par une autre app
    }
    furi_hal_serial_init(deck->serial, DECK_BAUD);

    // Le boitier peut etre alimente par la broche 1 (5 V) du Flipper
    if(!furi_hal_power_is_otg_enabled()) {
        furi_hal_power_enable_otg();
        deck->otg_ours = true;
    }

    deck->rx = furi_stream_buffer_alloc(512, 1);
    deck->fb_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    deck->rx_state = RxSync0;

    deck->thread = furi_thread_alloc_ex("FwDeck", 1024, deck_worker, deck);
    furi_thread_start(deck->thread);

    furi_hal_serial_async_rx_start(deck->serial, deck_rx_callback, deck, false);
    gui_add_framebuffer_callback(gui, deck_framebuffer_callback, deck);
    return deck;
}

void deck_stop(Deck* deck) {
    gui_remove_framebuffer_callback(deck->gui, deck_framebuffer_callback, deck);
    furi_hal_serial_async_rx_stop(deck->serial);

    furi_thread_flags_set(furi_thread_get_id(deck->thread), DeckFlagStop);
    furi_thread_join(deck->thread);
    furi_thread_free(deck->thread);

    furi_hal_serial_deinit(deck->serial);
    furi_hal_serial_control_release(deck->serial);
    if(deck->otg_ours) furi_hal_power_disable_otg();

    expansion_enable(deck->expansion);
    furi_record_close(RECORD_EXPANSION);

    furi_mutex_free(deck->fb_mutex);
    furi_stream_buffer_free(deck->rx);
    free(deck);
}

bool deck_is_linked(const Deck* deck) {
    return deck->linked;
}

/*
 * Flipverse - emulator/runtime/sim_deck.c
 *
 * The Flipverse Deck (deck/), the big screen case, as seen from the Flipper's USART: the
 * case's side of src/deck_proto.h, written after deck/firmware/src/main.cpp. It says hello
 * every 500 ms, keeps its own copy of the screen from FULL and DELTA packets (asking for a
 * full frame when a sequence number is missing), and sends the presses of its buttons.
 * Plain C on the virtual clock, without furi, like the other device models.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "../../src/deck_proto.h"
#include "sim.h"

#define HELLO_MS   500
#define REQ_GAP_MS 150

enum { RxSync0, RxSync1, RxType, RxLen0, RxLen1, RxData, RxCrc };

static struct {
    bool live; // l'app s'est presentee et n'a pas dit au revoir
    bool have_frame;
    uint8_t fb[DECK_FB_SIZE];
    uint8_t last_seq;
    char name[DECK_NAME_MAX + 1];
    uint32_t frames;
    uint32_t heard_at;
    uint32_t hello_at;
    bool hello_sent;
    bool req_full;
    uint32_t req_at;

    // Decodeur
    int rx_state;
    uint8_t rx_type;
    uint16_t rx_len, rx_pos;
    uint8_t rx_crc;
    uint8_t rx_buf[DECK_MAX_PAYLOAD];

    // Paquets a envoyer
    uint8_t out[256];
    size_t out_len;
} deck;

void sim_deck_reset(void) {
    memset(&deck, 0, sizeof(deck));
}

static void queue_packet(uint8_t type, const uint8_t* data, uint16_t len) {
    if(deck.out_len + 6u + len > sizeof(deck.out)) return; // la ligne deborde : on perd le paquet
    uint8_t* p = deck.out + deck.out_len;
    p[0] = DECK_SYNC0;
    p[1] = DECK_SYNC1;
    p[2] = type;
    p[3] = (uint8_t)(len & 0xFF);
    p[4] = (uint8_t)(len >> 8);
    if(len) memcpy(p + 5, data, len);
    p[5 + len] = deck_crc8(0, p + 2, 3u + len);
    deck.out_len += 6u + len;
}

static bool apply_delta(const uint8_t* data, size_t len) {
    size_t pos = 0, i = 0;
    while(i < len) {
        uint8_t c = data[i++];
        size_t n = (c & 0x7Fu) + 1;
        if(!(c & 0x80)) {
            if(i + n > len || pos + n > DECK_FB_SIZE) return false;
            memcpy(deck.fb + pos, data + i, n);
            i += n;
        }
        pos += n;
        if(pos > DECK_FB_SIZE) return false;
    }
    return true;
}

static void on_packet(uint32_t now) {
    const uint8_t* data = deck.rx_buf;
    size_t len = deck.rx_len;
    deck.heard_at = now;
    switch(deck.rx_type) {
    case DECK_PKT_HELLO: {
        char name[DECK_NAME_MAX + 1] = {0};
        if(len > 1) memcpy(name, data + 1, len - 1 < DECK_NAME_MAX ? len - 1 : DECK_NAME_MAX);
        if(!deck.live || strcmp(name, deck.name) != 0) {
            strcpy(deck.name, name);
            deck.live = true;
            deck.have_frame = false;
            deck.req_full = true;
        }
        break;
    }
    case DECK_PKT_FULL:
        if(len != 1 + DECK_FB_SIZE) break;
        deck.last_seq = data[0];
        memcpy(deck.fb, data + 1, DECK_FB_SIZE);
        deck.have_frame = true;
        deck.live = true;
        deck.frames++;
        break;
    case DECK_PKT_DELTA:
        if(len < 1) break;
        if(!deck.have_frame || data[0] != (uint8_t)(deck.last_seq + 1) || !apply_delta(data + 1, len - 1)) {
            deck.have_frame = false;
            deck.req_full = true;
            break;
        }
        deck.last_seq = data[0];
        deck.frames++;
        break;
    case DECK_PKT_BYE:
        deck.live = false;
        deck.have_frame = false;
        deck.name[0] = 0;
        break;
    default:
        break;
    }
}

void sim_deck_receive(const uint8_t* data, size_t size, uint32_t now) {
    for(size_t k = 0; k < size; k++) {
        uint8_t byte = data[k];
        switch(deck.rx_state) {
        case RxSync0:
            if(byte == DECK_SYNC0) deck.rx_state = RxSync1;
            break;
        case RxSync1:
            deck.rx_state = byte == DECK_SYNC1 ? RxType : (byte == DECK_SYNC0 ? RxSync1 : RxSync0);
            break;
        case RxType:
            deck.rx_type = byte;
            deck.rx_crc = deck_crc8(0, &byte, 1);
            deck.rx_state = RxLen0;
            break;
        case RxLen0:
            deck.rx_len = byte;
            deck.rx_crc = deck_crc8(deck.rx_crc, &byte, 1);
            deck.rx_state = RxLen1;
            break;
        case RxLen1:
            deck.rx_len |= (uint16_t)(byte << 8);
            deck.rx_crc = deck_crc8(deck.rx_crc, &byte, 1);
            deck.rx_pos = 0;
            if(deck.rx_len > sizeof(deck.rx_buf)) deck.rx_state = RxSync0;
            else deck.rx_state = deck.rx_len ? RxData : RxCrc;
            break;
        case RxData:
            deck.rx_buf[deck.rx_pos++] = byte;
            deck.rx_crc = deck_crc8(deck.rx_crc, &byte, 1);
            if(deck.rx_pos >= deck.rx_len) deck.rx_state = RxCrc;
            break;
        default:
            if(byte == deck.rx_crc) on_packet(now);
            deck.rx_state = RxSync0;
            break;
        }
    }
}

void sim_deck_press(uint8_t key) {
    if(!deck.live || key >= DECK_KEY_COUNT) return; // comme le firmware : rien sans app
    static const uint8_t types[] = {DECK_TYPE_PRESS, DECK_TYPE_SHORT, DECK_TYPE_RELEASE};
    for(size_t i = 0; i < sizeof(types); i++) {
        uint8_t data[2] = {key, types[i]};
        queue_packet(DECK_PKT_INPUT, data, 2);
    }
}

// Ce que le boitier a a dire maintenant (salut, demande d'image, touches)
size_t sim_deck_send(uint32_t now, uint8_t* out, size_t max) {
    if(deck.live && now - deck.heard_at > DECK_TIMEOUT_MS) {
        deck.live = false; // plus de nouvelles de l'app
        deck.have_frame = false;
    }
    if(!deck.hello_sent || now - deck.hello_at >= HELLO_MS) {
        uint8_t version = DECK_PROTO_VERSION;
        queue_packet(DECK_PKT_DECK_HELLO, &version, 1);
        deck.hello_at = now;
        deck.hello_sent = true;
    }
    if(deck.req_full && now - deck.req_at >= REQ_GAP_MS) {
        queue_packet(DECK_PKT_REQ_FULL, NULL, 0);
        deck.req_full = false;
        deck.req_at = now;
    }
    size_t n = deck.out_len < max ? deck.out_len : max;
    memcpy(out, deck.out, n);
    memmove(deck.out, deck.out + n, deck.out_len - n);
    deck.out_len -= n;
    return n;
}

uint32_t sim_deck_next(uint32_t now) {
    if(deck.out_len) return 0;
    uint32_t next = !deck.hello_sent || now - deck.hello_at >= HELLO_MS ? 0 : deck.hello_at + HELLO_MS - now;
    if(deck.req_full) {
        uint32_t req = now - deck.req_at >= REQ_GAP_MS ? 0 : deck.req_at + REQ_GAP_MS - now;
        if(req < next) next = req;
    }
    return next;
}

bool sim_deck_live(void) {
    return deck.live && deck.have_frame;
}

uint32_t sim_deck_frames(void) {
    return deck.frames;
}

const uint8_t* sim_deck_screen(void) {
    return deck.fb;
}

const char* sim_deck_name(void) {
    return deck.name;
}

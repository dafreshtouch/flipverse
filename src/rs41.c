/*
 * Flipverse - src/rs41.c
 * Utilise par : Sonde Hunter (et emulator/tests/rs41_test.py)
 *
 * Decodeur des radiosondes Vaisala RS41, sans materiel :
 * - le recepteur donne des durees de niveaux ; chacune devient un nombre de bits a 4800 bauds ;
 * - l'en-tete de 64 bits (86 35 F4 40 93 DF 1A 60, octets envoyes bit de poids faible
 *   d'abord) est cherche dans les deux polarites, a deux erreurs pres ;
 * - les 320 octets de la trame sont debrouilles par le masque XOR de 64 octets, puis chaque
 *   bloc est verifie par son CRC-16/CCITT : 0x79 (numero de trame, numero de serie),
 *   0x7C (semaine et temps GPS), 0x7B (position et vitesse ECEF, en cm et cm/s) ;
 * - la position ECEF devient latitude, longitude, altitude (WGS84) et la vitesse est, nord, haut.
 * Format decrit par les decodeurs libres des RS41 (rs1729/RS, radiosonde_auto_rx) ; ce code
 * est ecrit pour Flipverse. Les codes Reed-Solomon ne sont pas utilises : une trame abimee
 * est simplement ignoree.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

static const uint8_t header[8] = {0x86, 0x35, 0xF4, 0x40, 0x93, 0xDF, 0x1A, 0x60};

static const uint8_t mask[64] = {
    0x96, 0x83, 0x3E, 0x51, 0xB1, 0x49, 0x08, 0x98, 0x32, 0x05, 0x59, 0x0E, 0xF9, 0x44, 0xC6, 0x26,
    0x21, 0x60, 0xC2, 0xEA, 0x79, 0x5D, 0x6D, 0xA1, 0x54, 0x69, 0x47, 0x0C, 0xDC, 0xE8, 0x5C, 0xF1,
    0xF7, 0x76, 0x82, 0x7F, 0x07, 0x99, 0xA2, 0x2C, 0x93, 0x7C, 0x30, 0x63, 0xF5, 0x10, 0x2E, 0x61,
    0xD0, 0xBC, 0xB4, 0xB6, 0x06, 0xAA, 0xF4, 0x23, 0x78, 0x6E, 0x3B, 0xAE, 0xBF, 0x7B, 0x4C, 0xC1,
};

// L'en-tete dans l'ordre de reception : le premier bit recu en haut de hi
static uint32_t head_hi, head_lo;

void rs41_init(Rs41* r) {
    memset(r, 0, sizeof(Rs41));
    r->bit_us = 1e6f / 4800.0f;
    if(!head_hi) {
        for(int i = 0; i < 64; i++) {
            uint32_t bit = (header[i / 8] >> (i % 8)) & 1;
            if(i < 32) {
                head_hi |= bit << (31 - i);
            } else {
                head_lo |= bit << (63 - i);
            }
        }
    }
}

static int bit_errors(uint32_t a, uint32_t b) {
    uint32_t x = a ^ b;
    int n = 0;
    while(x) {
        x &= x - 1;
        n++;
    }
    return n;
}

static bool push_bit(Rs41* r, uint32_t bit) {
    if(!r->synced) {
        r->win_hi = (r->win_hi << 1) | (r->win_lo >> 31);
        r->win_lo = (r->win_lo << 1) | bit;
        int direct = bit_errors(r->win_hi, head_hi) + bit_errors(r->win_lo, head_lo);
        int inverse = bit_errors(~r->win_hi, head_hi) + bit_errors(~r->win_lo, head_lo);
        if(direct <= 2 || inverse <= 2) {
            r->synced = true;
            r->inverted = inverse < direct;
            r->nbits = 64;
            memset(r->frame, 0, sizeof(r->frame));
            memcpy(r->frame, header, 8);
        }
        return false;
    }
    if(r->inverted) bit ^= 1;
    r->frame[r->nbits / 8] |= (uint8_t)(bit << (r->nbits % 8)); // bit de poids faible d'abord
    if(++r->nbits < RS41_FRAME_LEN * 8) return false;
    r->synced = false;
    r->win_hi = r->win_lo = 0;
    return true;
}

bool rs41_feed(Rs41* r, bool level, uint32_t duration_us) {
    int32_t n = (int32_t)((float)duration_us / r->bit_us + 0.5f);
    if(n < 1) n = 1;
    if(n > 64) n = 64; // un long silence : on garde juste de quoi resynchroniser
    bool done = false;
    for(int32_t i = 0; i < n && !done; i++) done = push_bit(r, level ? 1 : 0);
    return done;
}

/* ---------- Trame ---------- */

static uint16_t crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for(size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)(data[i] << 8);
        for(int b = 0; b < 8; b++) crc = (uint16_t)(crc & 0x8000 ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}

static uint16_t u16(const uint8_t* p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t u32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Un bloc : identifiant et longueur attendus, puis le CRC de ses donnees
static bool block_ok(const uint8_t* d, size_t pos, uint8_t id, uint8_t len) {
    if(d[pos] != id || d[pos + 1] != len) return false;
    return u16(d + pos + 2 + len) == crc16(d + pos + 2, len);
}

bool rs41_parse(const uint8_t raw[RS41_FRAME_LEN], Rs41Frame* out) {
    uint8_t d[RS41_FRAME_LEN];
    for(int i = 0; i < RS41_FRAME_LEN; i++) d[i] = raw[i] ^ mask[i % 64];
    memset(out, 0, sizeof(Rs41Frame));
    if(!block_ok(d, 0x39, 0x79, 0x28)) return false;
    out->frame_nb = u16(d + 0x3B);
    for(int i = 0; i < 8; i++) {
        char c = (char)d[0x3D + i];
        out->serial[i] = c >= ' ' && c <= '~' ? c : '?';
    }
    if(block_ok(d, 0x93, 0x7C, 0x1E)) {
        // Temps GPS -> UTC : epoque du 6 janvier 1980, 18 secondes intercalaires
        uint32_t week = u16(d + 0x95), tow = u32(d + 0x97);
        out->unix_s = week * 604800u + tow / 1000u + 315964800u - 18u;
        out->time_ok = true;
    }
    if(block_ok(d, 0x112, 0x7B, 0x15)) {
        float x = (int32_t)u32(d + 0x114) / 100.0f, y = (int32_t)u32(d + 0x118) / 100.0f, z = (int32_t)u32(d + 0x11C) / 100.0f;
        float vx = (int16_t)u16(d + 0x120) / 100.0f, vy = (int16_t)u16(d + 0x122) / 100.0f, vz = (int16_t)u16(d + 0x124) / 100.0f;
        // ECEF -> WGS84 (formule de Bowring)
        const float a = 6378137.0f, b = 6356752.314f, e2 = 6.69437999e-3f, ep2 = 6.73949674e-3f;
        float p = sqrtf(x * x + y * y);
        float th = atan2f(z * a, p * b);
        float st = sinf(th), ct = cosf(th);
        float lat = atan2f(z + ep2 * b * st * st * st, p - e2 * a * ct * ct * ct);
        float lon = atan2f(y, x);
        float sl = sinf(lat), cl = cosf(lat);
        float n = a / sqrtf(1.0f - e2 * sl * sl);
        out->alt = p / cl - n;
        out->lat = lat * 57.29578f;
        out->lon = lon * 57.29578f;
        float so = sinf(lon), co = cosf(lon);
        out->ve = -so * vx + co * vy;
        out->vn = -sl * co * vx - sl * so * vy + cl * vz;
        out->vu = cl * co * vx + cl * so * vy + sl * vz;
        out->sats = d[0x126];
        out->pos_ok = p > 1000.0f && out->alt > -1000.0f && out->alt < 60000.0f;
    }
    return true;
}

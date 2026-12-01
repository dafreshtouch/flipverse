/*
 * Flipverse - emulator/runtime/sim_rs41.c
 *
 * A Vaisala RS41 radiosonde, as heard by the emulated Flipper:
 * - its flight: launched from Uccle (the radiosonde station of the Belgian weather service)
 *   35 minutes before the emulator started, it climbs at 5 m/s, bursts at 30 km and comes
 *   down under its parachute, drifting east with the jet stream;
 * - its frames, one per second: 320 bytes, header, frame number and serial (block 0x79),
 *   GPS week and time (0x7C), ECEF position and velocity (0x7B), each block with its
 *   CRC-16/CCITT, the whole frame whitened by the 64-byte XOR mask, sent LSB first in GFSK
 *   at 4800 baud. Layout as described by the open RS41 decoders (rs1729/RS, auto_rx); the
 *   Reed-Solomon bytes, measurements and raw GPS data are left at zero;
 * - the signal level: 60 mW, free space loss, to a receiver in Brussels.
 * No libm: sim.c's maths, so native and WebAssembly runs hear the same bits.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "sim.h"

#define PI        3.14159265358979323846
#define DEG       (PI / 180.0)
#define SITE_LAT  50.80
#define SITE_LON  4.36
#define SITE_ALT  100.0
#define RX_LAT    50.85
#define RX_LON    4.35
#define BURST     30000.0
#define ASCENT    5.0
#define STEP_S    10
#define TABLE_N   1100 // 3 h de vol, un point toutes les 10 s
#define LAUNCH_AGO (35 * 60)

static const uint8_t mask[64] = {
    0x96, 0x83, 0x3E, 0x51, 0xB1, 0x49, 0x08, 0x98, 0x32, 0x05, 0x59, 0x0E, 0xF9, 0x44, 0xC6, 0x26,
    0x21, 0x60, 0xC2, 0xEA, 0x79, 0x5D, 0x6D, 0xA1, 0x54, 0x69, 0x47, 0x0C, 0xDC, 0xE8, 0x5C, 0xF1,
    0xF7, 0x76, 0x82, 0x7F, 0x07, 0x99, 0xA2, 0x2C, 0x93, 0x7C, 0x30, 0x63, 0xF5, 0x10, 0x2E, 0x61,
    0xD0, 0xBC, 0xB4, 0xB6, 0x06, 0xAA, 0xF4, 0x23, 0x78, 0x6E, 0x3B, 0xAE, 0xBF, 0x7B, 0x4C, 0xC1,
};
// En-tete avant le masque ; sur l'air : 86 35 F4 40 93 DF 1A 60
static const uint8_t header[8] = {0x10, 0xB6, 0xCA, 0x11, 0x22, 0x96, 0x12, 0xF8};

uint16_t sim_crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for(size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)(data[i] << 8);
        for(int b = 0; b < 8; b++) crc = (uint16_t)(crc & 0x8000 ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}

static void put16(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t* p, uint32_t v) {
    for(int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i));
}

// Bloc : identifiant, longueur, donnees deja ecrites, puis le CRC des donnees
static void block(uint8_t* frame, size_t pos, uint8_t id, uint8_t len) {
    frame[pos] = id;
    frame[pos + 1] = len;
    put16(frame + pos + 2 + len, sim_crc16(frame + pos + 2, len));
}

void sim_rs41_encode(uint16_t frame_nb, const char serial[8], uint16_t gps_week, uint32_t tow_ms, const int32_t ecef_cm[3],
                     const int16_t vel_cms[3], uint8_t sats, uint8_t out[RS41_FRAME]) {
    uint8_t* f = out;
    memset(f, 0, RS41_FRAME);
    memcpy(f, header, 8);
    f[0x38] = 0x0F; // trame standard de 320 octets
    put16(f + 0x3B, frame_nb);
    memcpy(f + 0x3D, serial, 8);
    block(f, 0x39, 0x79, 0x28);
    block(f, 0x65, 0x7A, 0x2A);
    put16(f + 0x95, gps_week);
    put32(f + 0x97, tow_ms);
    block(f, 0x93, 0x7C, 0x1E);
    block(f, 0xB5, 0x7D, 0x59);
    for(int k = 0; k < 3; k++) {
        put32(f + 0x114 + 4 * k, (uint32_t)ecef_cm[k]);
        put16(f + 0x120 + 2 * k, (uint16_t)vel_cms[k]);
    }
    f[0x126] = sats;
    f[0x127] = 4; // precision
    f[0x128] = 15; // pDOP x 10
    block(f, 0x112, 0x7B, 0x15);
    block(f, 0x12B, 0x76, 0x11);
    for(int i = 0; i < RS41_FRAME; i++) f[i] ^= mask[i % 64];
}

/* ---------- Le vol ---------- */

static float alt_t[TABLE_N], east_t[TABLE_N], north_t[TABLE_N];
static bool built;

static double wind_east(double h) {
    double d = (h - 11000.0) / 4000.0;
    return 6.0 + 24.0 * sim_exp(-d * d); // courant-jet vers 11 km
}

static double wind_north(double h) {
    return 3.0 * sim_sin(h / 6000.0);
}

static double descent_rate(double h) {
    // 5 m/s au sol, plus vite la ou l'air est rare
    return ASCENT * sim_exp(h / 15000.0);
}

static void build(void) {
    built = true;
    double h = SITE_ALT, e = 0.0, n = 0.0;
    bool falling = false;
    for(int i = 0; i < TABLE_N; i++) {
        alt_t[i] = (float)h;
        east_t[i] = (float)e;
        north_t[i] = (float)n;
        double v = 0.0;
        if(!falling) {
            v = ASCENT;
            if(h + v * STEP_S >= BURST) falling = true;
        } else if(h > SITE_ALT) {
            v = -descent_rate(h);
        }
        double dh = v * STEP_S;
        if(h + dh < SITE_ALT) dh = SITE_ALT - h;
        if(h > SITE_ALT + 1.0 || !falling) {
            e += wind_east(h) * STEP_S;
            n += wind_north(h) * STEP_S;
        }
        h += dh;
    }
}

static double launch_unix = -1.0;

void sim_rs41_state(double unix_s, double* lat, double* lon, double* alt, double* ve, double* vn, double* vu) {
    if(!built) build();
    if(launch_unix < 0.0) launch_unix = unix_s - LAUNCH_AGO;
    double t = (unix_s - launch_unix) / STEP_S;
    if(t < 0.0) t = 0.0;
    int i = (int)t;
    if(i >= TABLE_N - 1) i = TABLE_N - 2;
    double f = t - i;
    if(f > 1.0) f = 1.0;
    double h = alt_t[i] + (alt_t[i + 1] - alt_t[i]) * f;
    double e = east_t[i] + (east_t[i + 1] - east_t[i]) * f;
    double n = north_t[i] + (north_t[i + 1] - north_t[i]) * f;
    *alt = h;
    *vu = (alt_t[i + 1] - alt_t[i]) / STEP_S;
    *ve = (east_t[i + 1] - east_t[i]) / STEP_S;
    *vn = (north_t[i + 1] - north_t[i]) / STEP_S;
    *lat = SITE_LAT + n / 6371000.0 / DEG;
    *lon = SITE_LON + e / (6371000.0 * sim_cos(SITE_LAT * DEG)) / DEG;
}

static void to_ecef(double lat, double lon, double h, double out[3]) {
    const double a = 6378137.0, e2 = 6.69437999014e-3;
    double sp = sim_sin(lat * DEG), cp = sim_cos(lat * DEG), sl = sim_sin(lon * DEG), cl = sim_cos(lon * DEG);
    double nn = a / sim_sqrt(1.0 - e2 * sp * sp);
    out[0] = (nn + h) * cp * cl;
    out[1] = (nn + h) * cp * sl;
    out[2] = (nn * (1.0 - e2) + h) * sp;
}

void sim_rs41_frame(uint32_t unix_s, uint8_t out[RS41_FRAME]) {
    double lat, lon, alt, ve, vn, vu, x[3];
    sim_rs41_state(unix_s, &lat, &lon, &alt, &ve, &vn, &vu);
    to_ecef(lat, lon, alt, x);
    double sp = sim_sin(lat * DEG), cp = sim_cos(lat * DEG), sl = sim_sin(lon * DEG), cl = sim_cos(lon * DEG);
    double v[3] = {
        -sl * ve - sp * cl * vn + cp * cl * vu,
        cl * ve - sp * sl * vn + cp * sl * vu,
        cp * vn + sp * vu,
    };
    int32_t ecef[3];
    int16_t vel[3];
    for(int k = 0; k < 3; k++) {
        ecef[k] = (int32_t)(x[k] * 100.0 + (x[k] >= 0 ? 0.5 : -0.5));
        vel[k] = (int16_t)(v[k] * 100.0 + (v[k] >= 0 ? 0.5 : -0.5));
    }
    // Temps GPS : depuis le 6 janvier 1980, 18 secondes intercalaires d'avance
    uint32_t gps = unix_s - 315964800u + 18u;
    uint16_t frame_nb = (uint16_t)(unix_s - (uint32_t)launch_unix);
    sim_rs41_encode(frame_nb, "S4820173", (uint16_t)(gps / 604800u), (gps % 604800u) * 1000u, ecef, vel, 9, out);
}

double sim_rs41_rssi(uint32_t unix_s) {
    double lat, lon, alt, ve, vn, vu, a[3], b[3];
    sim_rs41_state(unix_s, &lat, &lon, &alt, &ve, &vn, &vu);
    to_ecef(lat, lon, alt, a);
    to_ecef(RX_LAT, RX_LON, 50.0, b);
    double d = sim_sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])) / 1000.0;
    if(d < 0.05) d = 0.05;
    sim_set(SimSondeAlt, alt);
    sim_set(SimSondeKm, d);
    // 60 mW (17,8 dBm), perte en espace libre a 404 MHz, 8 dB de pertes d'antennes ; au sol, 20 dB de plus
    double loss = 32.45 + 20.0 * sim_log(d) / sim_log(10.0) + 52.1 + 8.0 + (alt < SITE_ALT + 50.0 ? 20.0 : 0.0);
    return 17.8 - loss;
}

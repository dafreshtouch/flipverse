/*
 * Flipverse - emulator/runtime/sim.c
 *
 * Parameters of the simulated hardware (set by the page's Sensors panel, or by the `sim:`
 * step of the runners), the maths of the simulation and the scenario of the vario.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "host.h"
#include "sim.h"

typedef struct {
    const char* key;
    const char* label;
    const char* unit;
    const char* group; // i2c, gpio, subghz, uart, all
    double min, max, step, value;
    bool readonly;
} SimDef;

static SimDef defs[SimCount] = {
    [SimUnplug] = {"unplug", "Unplug every device", "", "all", 0, 1, 1, 0, false},
    [SimBmp280] = {"bmp280", "BMP280 pressure sensor, I2C 0x76", "", "i2c", 0, 1, 1, 1, false},
    [SimVario] = {"vario", "Steady climb instead of thermals", "", "i2c", 0, 1, 1, 0, false},
    [SimClimb] = {"climb", "Steady climb", "m/s", "i2c", -5, 5, 0.1, 0, false},
    [SimAlt0] = {"alt0", "Start altitude", "m", "i2c", 0, 4000, 10, 500, false},
    [SimQnh] = {"qnh", "Sea level pressure (QNH)", "hPa", "i2c", 950, 1050, 0.5, 1013.25, false},
    [SimTemp] = {"temp", "Air temperature at the start", "C", "i2c", -30, 45, 1, 15, false},
    [SimMpu6050] = {"mpu6050", "MPU6050 accelerometer, I2C 0x68", "", "i2c", 0, 1, 1, 1, false},
    [SimPga] = {"pga", "Earthquake: peak ground acceleration", "g", "i2c", 0, 1, 0.01, 0.08, false},
    [SimQuakeEvery] = {"quake_every", "An earthquake every", "s", "i2c", 5, 600, 5, 40, false},
    [SimNoise] = {"noise", "Ground noise", "mg", "i2c", 0, 50, 1, 3, false},
    [SimTiltX] = {"tilt_x", "Sensor tilt, X", "deg", "i2c", -45, 45, 1, 3, false},
    [SimTiltY] = {"tilt_y", "Sensor tilt, Y", "deg", "i2c", -45, 45, 1, -2, false},
    [SimGeiger] = {"geiger", "Geiger counter on A7, powered by 5 V", "", "gpio", 0, 1, 1, 1, false},
    [SimCpm] = {"cpm", "Radiation", "counts/min", "gpio", 0, 20000, 5, 25, false},
    [SimSonde] = {"sonde", "RS41 radiosonde in flight", "", "subghz", 0, 1, 1, 1, false},
    [SimSondeMhz] = {"sonde_mhz", "Its frequency", "MHz", "subghz", 400, 406, 0.01, 404.1, false},
    [SimOtg] = {"otg", "5 V output (OTG)", "", "gpio", 0, 1, 1, 0, true},
    [SimAlt] = {"alt", "Altitude of the glider", "m", "i2c", 0, 10000, 1, 500, true},
    [SimPulses] = {"pulses", "Geiger pulses", "", "gpio", 0, 1e9, 1, 0, true},
    [SimSondeAlt] = {"sonde_alt", "Altitude of the sonde", "m", "subghz", 0, 40000, 1, 0, true},
    [SimSondeKm] = {"sonde_km", "Distance from Brussels", "km", "subghz", 0, 1000, 0.1, 0, true},
    [SimRssi] = {"rssi", "Signal at the Flipper", "dBm", "subghz", -130, 0, 1, -130, true},
    [SimDeck] = {"deck", "Flipverse Deck (big screen) on the USART", "", "uart", 0, 1, 1, 1, false},
    [SimDeckKey] = {"deck_key", "Press a Deck key: 1 Up 2 Down 3 Right 4 Left 5 OK 6 Back", "", "uart", 0, 6, 1, 0, false},
    [SimDeckLink] = {"deck_link", "Deck shows the app", "", "uart", 0, 1, 1, 0, true},
    [SimDeckFrames] = {"deck_frames", "Frames received by the Deck", "", "uart", 0, 1e9, 1, 0, true},
    [SimDeckMatch] = {"deck_match", "Deck screen = Flipper screen", "", "uart", 0, 1, 1, 0, true},
};

static uint32_t used;
void (*sim_on_change)(void); // hw.c : reveille le thread du materiel

double sim_get(SimParam p) {
    return p < SimCount ? defs[p].value : 0.0;
}

void sim_set(SimParam p, double value) {
    if(p >= SimCount) return;
    if(value < defs[p].min) value = defs[p].min;
    if(value > defs[p].max) value = defs[p].max;
    defs[p].value = value;
}

int32_t sim_find(const char* key) {
    for(int32_t i = 0; i < SimCount; i++) {
        if(strcmp(defs[i].key, key) == 0) return i;
    }
    return -1;
}

void sim_mark_used(uint32_t bits) {
    used |= bits;
}

uint32_t sim_used(void) {
    return used;
}

bool sim_connected(SimParam device) {
    return defs[SimUnplug].value < 0.5 && defs[device].value > 0.5;
}

/* ---------- Exports for the hosts ---------- */

EMU_EXPORT(emu_sim_describe) const char* emu_sim_describe(void) {
    static char json[8192];
    size_t n = 0;
    n += (size_t)snprintf(json + n, sizeof(json) - n, "[");
    for(int32_t i = 0; i < SimCount && n < sizeof(json); i++) {
        const SimDef* d = &defs[i];
        // Nombres en entiers et millioniemes : printf de wasi et de glibc ecrivent pareil
        n += (size_t)snprintf(json + n, sizeof(json) - n,
                              "%s{\"key\":\"%s\",\"label\":\"%s\",\"unit\":\"%s\",\"group\":\"%s\",\"min\":%ld,\"max\":%ld,"
                              "\"step\":%ld,\"ro\":%d}",
                              i ? "," : "", d->key, d->label, d->unit, d->group, (long)d->min, (long)d->max,
                              (long)(d->step * 1000000.0), d->readonly);
    }
    if(n < sizeof(json)) snprintf(json + n, sizeof(json) - n, "]");
    return json;
}

EMU_EXPORT(emu_sim_set) void emu_sim_set(int32_t id, float value) {
    if(id >= 0 && id < SimCount && !defs[id].readonly) sim_set((SimParam)id, value);
    if(sim_on_change) sim_on_change();
}

EMU_EXPORT(emu_sim_get) float emu_sim_get(int32_t id) {
    return id >= 0 && id < SimCount ? (float)defs[id].value : 0.0f;
}

EMU_EXPORT(emu_sim_used) uint32_t emu_sim_used(void) {
    return used;
}

/* ---------- Maths ---------- */

#define SIM_PI  3.14159265358979323846
#define SIM_LN2 0.69314718055994530942

double sim_sqrt(double x) {
    if(x <= 0.0) return 0.0;
    double r = x > 1.0 ? x : 1.0;
    for(int i = 0; i < 64; i++) {
        double next = 0.5 * (r + x / r);
        if(next >= r) break;
        r = next;
    }
    return r;
}

double sim_exp(double x) {
    if(x > 700.0) x = 700.0;
    if(x < -700.0) return 0.0;
    long n = (long)(x / SIM_LN2 + (x >= 0 ? 0.5 : -0.5));
    double r = x - (double)n * SIM_LN2;
    double term = 1.0, sum = 1.0;
    for(int k = 1; k < 20; k++) {
        term *= r / k;
        sum += term;
    }
    for(; n > 0; n--) sum *= 2.0;
    for(; n < 0; n++) sum *= 0.5;
    return sum;
}

double sim_log(double x) {
    if(x <= 0.0) return -1e300;
    int e = 0;
    while(x >= 2.0) {
        x *= 0.5;
        e++;
    }
    while(x < 1.0) {
        x *= 2.0;
        e--;
    }
    double s = (x - 1.0) / (x + 1.0), s2 = s * s, term = s, sum = 0.0;
    for(int k = 1; k < 40; k += 2) {
        sum += term / k;
        term *= s2;
    }
    return e * SIM_LN2 + 2.0 * sum;
}

double sim_pow(double x, double y) {
    return x <= 0.0 ? 0.0 : sim_exp(y * sim_log(x));
}

double sim_sin(double x) {
    long turns = (long)(x / (2.0 * SIM_PI));
    x -= (double)turns * 2.0 * SIM_PI;
    if(x > SIM_PI) x -= 2.0 * SIM_PI;
    if(x < -SIM_PI) x += 2.0 * SIM_PI;
    double term = x, sum = x, x2 = x * x;
    for(int k = 1; k < 14; k++) {
        term *= -x2 / ((2 * k) * (2 * k + 1));
        sum += term;
    }
    return sum;
}

double sim_cos(double x) {
    return sim_sin(x + SIM_PI / 2.0);
}

uint32_t sim_hash(uint32_t a, uint32_t b) {
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

double sim_uniform(uint32_t a, uint32_t b) {
    return ((double)(sim_hash(a, b) >> 8) + 0.5) / 16777216.0;
}

double sim_noise(uint32_t a, uint32_t b) {
    return sim_uniform(a, b * 2u) + sim_uniform(a, b * 2u + 1u) - 1.0;
}

/* ---------- Vario scenario ---------- */

// Taux de montee du scenario "thermiques" : 60 s a +1,8 m/s, 90 s a -1,1 m/s, rampes de 6 s
static double thermal_climb(double t_s) {
    double c = t_s - 150.0 * (double)(long)(t_s / 150.0);
    double up = 1.8, down = -1.1;
    if(c < 6.0) return down + (up - down) * c / 6.0;
    if(c < 60.0) return up + 0.3 * sim_sin(c * 0.7);
    if(c < 66.0) return up + (down - up) * (c - 60.0) / 6.0;
    return down + 0.15 * sim_sin(c * 0.5);
}

double sim_altitude(uint32_t now_ms) {
    static uint32_t last_ms;
    static double alt;
    static double alt0 = -1.0;
    if(alt0 != sim_get(SimAlt0)) {
        // Nouvelle altitude de depart : le vol recommence
        alt0 = sim_get(SimAlt0);
        alt = alt0;
        last_ms = now_ms;
    }
    // Integration par pas de 10 ms, jusqu'a l'instant demande
    while((int32_t)(now_ms - last_ms) >= 10) {
        last_ms += 10;
        double climb = sim_get(SimVario) > 0.5 ? sim_get(SimClimb) : thermal_climb(last_ms / 1000.0);
        alt += climb * 0.01;
        if(alt < 0.0) alt = 0.0;
    }
    sim_set(SimAlt, alt);
    return alt;
}

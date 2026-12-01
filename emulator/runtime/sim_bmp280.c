/*
 * Flipverse - emulator/runtime/sim_bmp280.c
 *
 * A Bosch BMP280 pressure sensor on I2C address 0x76, register by register: chip id 0x58,
 * reset, ctrl_meas (oversampling, sleep / forced / normal mode), config (standby time,
 * IIR filter), status, calibration words (the example of the datasheet) and the raw
 * readings. The raw values are found by bisection over the integer compensation formula of
 * the datasheet, so an app that compensates them gets back the simulated pressure and
 * temperature to the pascal. Pressure follows the altitude of the vario scenario (sim.c).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "sim.h"

const SimBmp280Calib sim_bmp280_calib = {27504, 26435, -1000, 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000};

int32_t sim_bmp280_temp(int32_t adc_t, int32_t* t_fine) {
    const SimBmp280Calib* c = &sim_bmp280_calib;
    int32_t var1 = (((adc_t >> 3) - ((int32_t)c->t1 * 2)) * (int32_t)c->t2) >> 11;
    int32_t d = (adc_t >> 4) - (int32_t)c->t1;
    int32_t var2 = (((d * d) >> 12) * (int32_t)c->t3) >> 14;
    *t_fine = var1 + var2;
    return (*t_fine * 5 + 128) >> 8;
}

uint32_t sim_bmp280_press(int32_t adc_p, int32_t t_fine) {
    // Version 64 bits de la fiche technique ; decalages a gauche ecrits en multiplications
    const SimBmp280Calib* c = &sim_bmp280_calib;
    int64_t var1 = (int64_t)t_fine - 128000;
    int64_t var2 = var1 * var1 * (int64_t)c->p6;
    var2 = var2 + var1 * (int64_t)c->p5 * 131072;
    var2 = var2 + (int64_t)c->p4 * 34359738368LL;
    var1 = ((var1 * var1 * (int64_t)c->p3) >> 8) + var1 * (int64_t)c->p2 * 4096;
    var1 = ((140737488355328LL + var1) * (int64_t)c->p1) >> 33;
    if(var1 == 0) return 0;
    int64_t p = 1048576 - adc_p;
    p = ((p * 2147483648LL - var2) * 3125) / var1;
    var1 = ((int64_t)c->p9 * (p >> 13) * (p >> 13)) >> 25;
    var2 = ((int64_t)c->p8 * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (int64_t)c->p7 * 16;
    return (uint32_t)p;
}

int32_t sim_bmp280_adc_t(double celsius) {
    int32_t want = (int32_t)(celsius * 100.0 + (celsius >= 0 ? 0.5 : -0.5)), lo = 0, hi = (1 << 20) - 1, t_fine;
    while(lo < hi) {
        int32_t mid = lo + (hi - lo) / 2;
        if(sim_bmp280_temp(mid, &t_fine) < want) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

int32_t sim_bmp280_adc_p(double pascal, int32_t t_fine) {
    // La pression compensee baisse quand la valeur brute monte
    uint32_t want = (uint32_t)(pascal * 256.0 + 0.5);
    int32_t lo = 1, hi = (1 << 20) - 1;
    while(lo < hi) {
        int32_t mid = lo + (hi - lo) / 2;
        if(sim_bmp280_press(mid, t_fine) > want) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

/* ---------- Registres ---------- */

static uint8_t regs[256];
static uint8_t pointer;
static uint32_t forced_at; // debut de la derniere mesure forcee
static uint32_t sequence;

static void reset(void) {
    memset(regs, 0, sizeof(regs));
    forced_at = 0;
    const SimBmp280Calib* c = &sim_bmp280_calib;
    const uint16_t words[12] = {c->t1, (uint16_t)c->t2, (uint16_t)c->t3, c->p1, (uint16_t)c->p2, (uint16_t)c->p3,
                                (uint16_t)c->p4, (uint16_t)c->p5, (uint16_t)c->p6, (uint16_t)c->p7, (uint16_t)c->p8, (uint16_t)c->p9};
    for(int i = 0; i < 12; i++) {
        regs[0x88 + 2 * i] = (uint8_t)(words[i] & 0xFF);
        regs[0x89 + 2 * i] = (uint8_t)(words[i] >> 8);
    }
    regs[0xD0] = 0x58;
    regs[0xF7] = 0x80; // valeurs de remise a zero : 0x80000
    regs[0xFA] = 0x80;
    pointer = 0;
}

static uint8_t oversampling(uint8_t code) {
    static const uint8_t n[8] = {0, 1, 2, 4, 8, 16, 16, 16};
    return n[code & 7];
}

// Duree d'une mesure, en ms (typique de la fiche technique)
static uint32_t measure_ms(void) {
    double t = 1.25 + 2.3 * oversampling(regs[0xF4] >> 5) + 2.3 * oversampling(regs[0xF4] >> 2) + 0.575;
    return (uint32_t)(t + 0.999);
}

static uint32_t period_ms(void) {
    static const uint32_t standby[8] = {1, 63, 125, 250, 500, 1000, 2000, 4000};
    return measure_ms() + standby[regs[0xF5] >> 5];
}

// Mesure terminee a l'instant `at` : registres de donnees
static void measure(uint32_t at) {
    double alt = sim_altitude(at);
    double alt0 = sim_get(SimAlt0);
    double pressure = sim_get(SimQnh) * 100.0 * sim_pow(1.0 - 2.25577e-5 * alt, 5.25588);
    double temp = sim_get(SimTemp) - 0.0065 * (alt - alt0);
    uint8_t osr_p = oversampling(regs[0xF4] >> 2), osr_t = oversampling(regs[0xF4] >> 5);
    static const double filter[8] = {1, 2, 4, 8, 16, 16, 16, 16};
    double k = sim_sqrt(filter[(regs[0xF5] >> 2) & 7]);
    sequence++;
    if(osr_p) pressure += 2.6 / sim_sqrt(osr_p) / k * sim_noise(0xB280u, sequence);
    temp += 0.01 / k * sim_noise(0xB281u, sequence);
    int32_t adc_t = osr_t ? sim_bmp280_adc_t(temp) : 0x80000;
    int32_t t_fine;
    sim_bmp280_temp(adc_t, &t_fine);
    int32_t adc_p = osr_p ? sim_bmp280_adc_p(pressure, t_fine) : 0x80000;
    regs[0xF7] = (uint8_t)(adc_p >> 12);
    regs[0xF8] = (uint8_t)(adc_p >> 4);
    regs[0xF9] = (uint8_t)((adc_p & 0xF) << 4);
    regs[0xFA] = (uint8_t)(adc_t >> 12);
    regs[0xFB] = (uint8_t)(adc_t >> 4);
    regs[0xFC] = (uint8_t)((adc_t & 0xF) << 4);
}

static uint32_t last_measure = UINT32_MAX;

static void update(uint32_t now) {
    uint8_t mode = regs[0xF4] & 3;
    regs[0xF3] = 0;
    if(mode == 3) {
        uint32_t period = period_ms();
        uint32_t done = now / period * period;
        if(done != last_measure) {
            last_measure = done;
            measure(done);
        }
        if(now - done < measure_ms()) regs[0xF3] |= 0x08;
    } else if(forced_at) {
        if(now - forced_at < measure_ms()) {
            regs[0xF3] |= 0x08;
        } else {
            measure(forced_at + measure_ms());
            forced_at = 0;
        }
    }
}

static bool booted;

static void ensure_booted(void) {
    if(!booted) {
        booted = true;
        reset();
    }
}

static void write(const uint8_t* data, size_t size, uint32_t now) {
    ensure_booted();
    update(now);
    if(size == 1) {
        pointer = data[0];
        return;
    }
    // En I2C, le BMP280 recoit des paires registre, valeur
    for(size_t i = 0; i + 1 < size; i += 2) {
        uint8_t reg = data[i], value = data[i + 1];
        if(reg == 0xE0 && value == 0xB6) {
            reset();
        } else if(reg == 0xF4) {
            regs[0xF4] = value;
            if((value & 3) == 1 || (value & 3) == 2) {
                forced_at = now ? now : 1; // mesure forcee, puis retour en veille
                regs[0xF4] &= 0xFC;
            }
        } else if(reg == 0xF5) {
            regs[0xF5] = value & 0xFD;
        }
        pointer = reg;
    }
}

static void read(uint8_t* data, size_t size, uint32_t now) {
    ensure_booted();
    update(now);
    for(size_t i = 0; i < size; i++) data[i] = regs[(uint8_t)(pointer + i)];
    pointer = (uint8_t)(pointer + size);
}

const SimI2cDevice sim_bmp280 = {0x76, SimBmp280, reset, write, read};

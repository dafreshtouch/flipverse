/*
 * Flipverse - emulator/runtime/sim_mpu6050.c
 *
 * An InvenSense MPU6050 accelerometer and gyroscope on I2C address 0x68: WHO_AM_I 0x68,
 * sleep after power-on (PWR_MGMT_1 = 0x40), sample rate divider and digital low-pass filter,
 * accelerometer range, the raw readings, and the 1024-byte FIFO with its overflow flag.
 * The sensor lies on a table, a bit tilted (gravity), with some ground noise, and an
 * earthquake shakes it now and then: a P wave, then the stronger S wave (sim.c parameters).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "sim.h"

#define FIFO_SIZE 1024
#define DEG       (3.14159265358979323846 / 180.0)

static uint8_t regs[128];
static uint8_t pointer;
static uint8_t fifo[FIFO_SIZE];
static uint32_t fifo_head, fifo_count;
static bool fifo_running;
static uint32_t fifo_start_ms;
static uint64_t fifo_produced; // echantillons deja mis dans la FIFO
static bool booted;

static void reset(void) {
    memset(regs, 0, sizeof(regs));
    regs[0x6B] = 0x40; // en veille a la mise sous tension
    regs[0x75] = 0x68;
    pointer = 0;
    fifo_head = fifo_count = 0;
    fifo_running = false;
}

static void ensure_booted(void) {
    if(!booted) {
        booted = true;
        reset();
    }
}

static double sample_rate(void) {
    uint8_t dlpf = regs[0x1A] & 7;
    double gyro_rate = (dlpf == 0 || dlpf == 7) ? 8000.0 : 1000.0;
    return gyro_rate / (1.0 + regs[0x19]);
}

static double lsb_per_g(void) {
    static const double lsb[4] = {16384.0, 8192.0, 4096.0, 2048.0};
    return lsb[(regs[0x1C] >> 3) & 3];
}

// Acceleration (g) de l'echantillon numero `index` a `rate` Hz depuis le debut de la FIFO
static void acceleration(uint64_t index, double rate, double out[3]) {
    double t = (double)index / rate;
    double tx = sim_get(SimTiltX) * DEG, ty = sim_get(SimTiltY) * DEG;
    out[0] = sim_sin(ty);
    out[1] = -sim_sin(tx) * sim_cos(ty);
    out[2] = sim_cos(tx) * sim_cos(ty);
    double noise = sim_get(SimNoise) / 1000.0;
    uint32_t i = (uint32_t)index;
    for(int k = 0; k < 3; k++) out[k] += noise * sim_noise(0x6050u + (uint32_t)k, i);
    // Seisme : le premier 8 s apres le debut, puis toutes les quake_every secondes
    double every = sim_get(SimQuakeEvery);
    double since = t - 8.0;
    if(since < 0.0 || sim_get(SimPga) <= 0.0) return;
    long n = (long)(since / every);
    double q = since - (double)n * every;
    double pga = sim_get(SimPga) * (n % 2 ? 0.5 : 1.0);
    if(q < 3.0) {
        // Onde P : petite, rapide, surtout verticale
        double env = q / 3.0;
        out[2] += 0.2 * pga * env * sim_sin(2.0 * 3.14159265358979 * 7.0 * q);
    } else if(q < 25.0) {
        // Onde S : la plus forte, horizontale, enveloppe t e^(1 - t / tau)
        double s = q - 3.0, tau = 2.5;
        double env = (s / tau) * sim_exp(1.0 - s / tau);
        double w = 2.0 * 3.14159265358979;
        out[0] += pga * env * (0.8 * sim_sin(w * 2.3 * s) + 0.2 * sim_sin(w * 4.1 * s + 1.0));
        out[1] += pga * env * (0.7 * sim_sin(w * 1.9 * s + 0.6) + 0.3 * sim_sin(w * 3.3 * s));
        out[2] += 0.3 * pga * env * sim_sin(w * 2.9 * s + 2.0);
    }
}

static int16_t counts(double g) {
    double c = g * lsb_per_g();
    if(c > 32767.0) c = 32767.0;
    if(c < -32768.0) c = -32768.0;
    return (int16_t)(c >= 0 ? c + 0.5 : c - 0.5);
}

static void fifo_push(uint8_t byte) {
    if(fifo_count == FIFO_SIZE) {
        // Pleine : l'octet le plus ancien est perdu, et le drapeau de debordement se leve
        fifo_head = (fifo_head + 1) % FIFO_SIZE;
        fifo_count--;
        regs[0x3A] |= 0x10;
    }
    fifo[(fifo_head + fifo_count) % FIFO_SIZE] = byte;
    fifo_count++;
}

static void sample_bytes(uint64_t index, double rate, uint8_t* out, size_t* n) {
    double a[3];
    acceleration(index, rate, a);
    *n = 0;
    uint8_t en = regs[0x23];
    if(en & 0x08) {
        for(int k = 0; k < 3; k++) {
            int16_t v = counts(a[k]);
            out[(*n)++] = (uint8_t)((uint16_t)v >> 8);
            out[(*n)++] = (uint8_t)(v & 0xFF);
        }
    }
    if(en & 0x80) {
        int16_t t = (int16_t)((sim_get(SimTemp) + 5.0 - 36.53) * 340.0);
        out[(*n)++] = (uint8_t)((uint16_t)t >> 8);
        out[(*n)++] = (uint8_t)(t & 0xFF);
    }
    for(int k = 0; k < 3; k++) {
        if(en & (0x40 >> k)) {
            int16_t v = (int16_t)(20.0 * sim_noise(0x6051u + (uint32_t)k, (uint32_t)index));
            out[(*n)++] = (uint8_t)((uint16_t)v >> 8);
            out[(*n)++] = (uint8_t)(v & 0xFF);
        }
    }
}

static void update(uint32_t now) {
    bool asleep = (regs[0x6B] & 0x40) != 0;
    bool fifo_on = (regs[0x6A] & 0x40) != 0 && (regs[0x23] & 0xF8) != 0 && !asleep;
    if(fifo_on && !fifo_running) {
        fifo_running = true;
        fifo_start_ms = now;
        fifo_produced = 0;
    }
    if(!fifo_on) fifo_running = false;
    double rate = sample_rate();
    if(fifo_running) {
        uint64_t due = (uint64_t)((double)(now - fifo_start_ms) * rate / 1000.0);
        // Longue absence : seuls les derniers echantillons peuvent rester dans la FIFO
        if(due > fifo_produced + FIFO_SIZE) {
            fifo_produced = due - FIFO_SIZE;
            regs[0x3A] |= 0x10;
        }
        uint8_t bytes[14];
        size_t n;
        for(; fifo_produced < due; fifo_produced++) {
            sample_bytes(fifo_produced, rate, bytes, &n);
            for(size_t i = 0; i < n; i++) fifo_push(bytes[i]);
        }
    }
    // Registres de mesure : l'echantillon courant
    if(!asleep) {
        uint32_t since = fifo_running ? now - fifo_start_ms : now;
        uint64_t index = (uint64_t)((double)since * rate / 1000.0);
        double a[3];
        acceleration(index, rate, a);
        for(int k = 0; k < 3; k++) {
            int16_t v = counts(a[k]);
            regs[0x3B + 2 * k] = (uint8_t)((uint16_t)v >> 8);
            regs[0x3C + 2 * k] = (uint8_t)(v & 0xFF);
        }
        int16_t t = (int16_t)((sim_get(SimTemp) + 5.0 - 36.53) * 340.0);
        regs[0x41] = (uint8_t)((uint16_t)t >> 8);
        regs[0x42] = (uint8_t)(t & 0xFF);
        regs[0x3A] |= 0x01;
    }
    regs[0x72] = (uint8_t)(fifo_count >> 8);
    regs[0x73] = (uint8_t)(fifo_count & 0xFF);
}

static void write(const uint8_t* data, size_t size, uint32_t now) {
    ensure_booted();
    update(now);
    if(!size) return;
    pointer = data[0];
    // Ecriture en rafale : registres consecutifs
    for(size_t i = 1; i < size; i++) {
        uint8_t reg = (uint8_t)(pointer & 0x7F), value = data[i];
        if(reg == 0x6B && (value & 0x80)) {
            reset();
        } else if(reg == 0x6A) {
            regs[0x6A] = value & 0x40;
            if(value & 0x04) {
                fifo_head = fifo_count = 0;
                fifo_running = false;
            }
        } else if(reg != 0x75 && reg != 0x3A && !(reg >= 0x3B && reg <= 0x48) && reg != 0x72 && reg != 0x73) {
            regs[reg] = value;
        }
        pointer++;
    }
    update(now);
}

static void read(uint8_t* data, size_t size, uint32_t now) {
    ensure_booted();
    update(now);
    for(size_t i = 0; i < size; i++) {
        uint8_t reg = (uint8_t)(pointer & 0x7F);
        if(reg == 0x74) {
            // FIFO_R_W : l'adresse n'avance pas, chaque lecture vide un octet
            if(fifo_count) {
                data[i] = fifo[fifo_head];
                fifo_head = (fifo_head + 1) % FIFO_SIZE;
                fifo_count--;
            } else {
                data[i] = 0xFF;
            }
            regs[0x72] = (uint8_t)(fifo_count >> 8);
            regs[0x73] = (uint8_t)(fifo_count & 0xFF);
            continue;
        }
        data[i] = regs[reg];
        if(reg == 0x3A) regs[0x3A] = 0; // INT_STATUS s'efface a la lecture
        pointer++;
    }
}

const SimI2cDevice sim_mpu6050 = {0x68, SimMpu6050, reset, write, read};

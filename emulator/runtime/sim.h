/*
 * Flipverse - emulator/runtime/sim.h
 *
 * Simulated hardware: the devices wired to the GPIO header of the emulated Flipper and the
 * world they measure (air pressure of a glider in thermals, ground shaking, radiation...).
 * Everything is computed from the virtual clock with its own random numbers and its own
 * maths (no libm), so a run gives the same values natively and in WebAssembly.
 * This header does not depend on furi: test drivers link sim.c and the device models alone.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    SimUnplug, // tout debrancher (tests de robustesse)
    SimBmp280,
    SimVario, // 0 thermiques, 1 montee constante
    SimClimb,
    SimAlt0,
    SimQnh,
    SimTemp,
    SimMpu6050,
    SimPga,
    SimQuakeEvery,
    SimNoise,
    SimTiltX,
    SimTiltY,
    SimGeiger,
    SimCpm,
    SimSonde,
    SimSondeMhz,
    SimOtg, // lecture seule
    SimAlt,
    SimPulses,
    SimSondeAlt,
    SimSondeKm,
    SimRssi,
    SimCount,
} SimParam;

/* Bits of emu_sim_used(): which hardware the app has touched */
#define SIM_USED_I2C    1u
#define SIM_USED_GPIO   2u
#define SIM_USED_OTG    4u
#define SIM_USED_SUBGHZ 8u

double sim_get(SimParam p);
void sim_set(SimParam p, double value);
int32_t sim_find(const char* key);
void sim_mark_used(uint32_t bits);
uint32_t sim_used(void);
extern void (*sim_on_change)(void); // called after the host changes a parameter
bool sim_connected(SimParam device); // branche et pas tout debranche

/* Maths without libm: the same bits on every platform */
double sim_sqrt(double x);
double sim_exp(double x);
double sim_log(double x);
double sim_pow(double x, double y);
double sim_sin(double x);
double sim_cos(double x);
uint32_t sim_hash(uint32_t a, uint32_t b);
double sim_uniform(uint32_t a, uint32_t b); // ]0, 1[
double sim_noise(uint32_t a, uint32_t b); // somme de deux uniformes : -1..1, en cloche

/* The flight of the vario scenario: altitude (m) at a time of the virtual clock */
double sim_altitude(uint32_t now_ms);

/* I2C devices: registers behind a 7-bit address */
typedef struct {
    uint8_t address;
    SimParam param; // branche si sim_connected(param)
    void (*reset)(void);
    void (*write)(const uint8_t* data, size_t size, uint32_t now_ms);
    void (*read)(uint8_t* data, size_t size, uint32_t now_ms);
} SimI2cDevice;

extern const SimI2cDevice sim_bmp280;
extern const SimI2cDevice sim_mpu6050;

/* BMP280 compensation (datasheet, integer version) and its exact inverse, for the tests */
typedef struct {
    uint16_t t1;
    int16_t t2, t3;
    uint16_t p1;
    int16_t p2, p3, p4, p5, p6, p7, p8, p9;
} SimBmp280Calib;
extern const SimBmp280Calib sim_bmp280_calib;
int32_t sim_bmp280_temp(int32_t adc_t, int32_t* t_fine); // centiemes de degre
uint32_t sim_bmp280_press(int32_t adc_p, int32_t t_fine); // Pa x 256
int32_t sim_bmp280_adc_t(double celsius);
int32_t sim_bmp280_adc_p(double pascal, int32_t t_fine);

/* RS41 radiosonde: a flight launched from Uccle 35 minutes before the emulator started */
#define RS41_FRAME 320
#define RS41_BAUD  4800
void sim_rs41_encode(uint16_t frame_nb, const char serial[8], uint16_t gps_week, uint32_t tow_ms, const int32_t ecef_cm[3],
                     const int16_t vel_cms[3], uint8_t sats, uint8_t out[RS41_FRAME]); // trame sur l'air (brouillee)
void sim_rs41_state(double unix_s, double* lat, double* lon, double* alt, double* ve, double* vn, double* vu);
void sim_rs41_frame(uint32_t unix_s, uint8_t out[RS41_FRAME]);
double sim_rs41_rssi(uint32_t unix_s); // dBm a la reception, sur la bonne frequence
uint16_t sim_crc16(const uint8_t* data, size_t len); // CRC-16/CCITT, depart 0xFFFF

/* Geiger tube on pin A7: time of the next pulse (ms of the virtual clock), 0 = none */
uint32_t sim_geiger_next(uint32_t now_ms, bool powered);
void sim_geiger_fired(void);

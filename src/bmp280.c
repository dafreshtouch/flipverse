/*
 * Flipverse - src/bmp280.c
 * Utilise par : Thermal (et emulator/tests/thermal_test.py)
 *
 * Pilote du capteur de pression Bosch BMP280 (ou BME280, meme partie pression) en I2C :
 * identite (0x58 ou 0x60), coefficients d'etalonnage, mode normal avec 16 mesures de
 * pression par resultat, 2 de temperature, filtre IIR 4 et veille de 0,5 ms : environ
 * 23 resultats par seconde. Compensation entiere de la fiche technique (version 64 bits).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#define REG_CALIB  0x88
#define REG_ID     0xD0
#define REG_RESET  0xE0
#define REG_CTRL   0xF4
#define REG_CONFIG 0xF5
#define REG_DATA   0xF7

static uint16_t u16(const uint8_t* b) {
    return (uint16_t)(b[0] | (b[1] << 8));
}

bool bmp280_begin(Bmp280* dev) {
    static const uint8_t addresses[2] = {0x76, 0x77};
    memset(dev, 0, sizeof(Bmp280));
    for(uint8_t i = 0; i < 2; i++) {
        uint8_t id = 0;
        if(!hw_i2c_read(addresses[i], REG_ID, &id, 1)) continue;
        if(id != 0x58 && id != 0x60 && id != 0x56 && id != 0x57) continue;
        dev->addr = addresses[i];
        dev->chip = id;
        uint8_t c[24];
        if(!hw_i2c_read(dev->addr, REG_CALIB, c, sizeof(c))) return false;
        Bmp280Calib* k = &dev->calib;
        k->t1 = u16(c);
        k->t2 = (int16_t)u16(c + 2);
        k->t3 = (int16_t)u16(c + 4);
        k->p1 = u16(c + 6);
        k->p2 = (int16_t)u16(c + 8);
        k->p3 = (int16_t)u16(c + 10);
        k->p4 = (int16_t)u16(c + 12);
        k->p5 = (int16_t)u16(c + 14);
        k->p6 = (int16_t)u16(c + 16);
        k->p7 = (int16_t)u16(c + 18);
        k->p8 = (int16_t)u16(c + 20);
        k->p9 = (int16_t)u16(c + 22);
        if(k->p1 == 0) return false; // etalonnage illisible
        // Veille 0,5 ms, filtre IIR 4 ; temperature x2, pression x16, mode normal
        if(!hw_i2c_write(dev->addr, REG_CONFIG, 0x08)) return false;
        if(!hw_i2c_write(dev->addr, REG_CTRL, (2 << 5) | (5 << 2) | 3)) return false;
        dev->ok = true;
        return true;
    }
    return false;
}

int32_t bmp280_compensate_t(const Bmp280Calib* c, int32_t adc_t, int32_t* t_fine) {
    int32_t var1 = (((adc_t >> 3) - ((int32_t)c->t1 * 2)) * (int32_t)c->t2) >> 11;
    int32_t d = (adc_t >> 4) - (int32_t)c->t1;
    int32_t var2 = (((d * d) >> 12) * (int32_t)c->t3) >> 14;
    *t_fine = var1 + var2;
    return (*t_fine * 5 + 128) >> 8;
}

uint32_t bmp280_compensate_p(const Bmp280Calib* c, int32_t adc_p, int32_t t_fine) {
    // Les decalages a gauche de nombres negatifs sont ecrits en multiplications (C standard)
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

bool bmp280_read(Bmp280* dev, float* pascal, float* celsius) {
    uint8_t d[6];
    if(!dev->ok || !hw_i2c_read(dev->addr, REG_DATA, d, sizeof(d))) {
        dev->ok = false;
        return false;
    }
    int32_t adc_p = (int32_t)((d[0] << 12) | (d[1] << 4) | (d[2] >> 4));
    int32_t adc_t = (int32_t)((d[3] << 12) | (d[4] << 4) | (d[5] >> 4));
    if(adc_p == 0x80000 || adc_t == 0x80000) return false; // pas encore de mesure
    int32_t t_fine;
    *celsius = bmp280_compensate_t(&dev->calib, adc_t, &t_fine) / 100.0f;
    *pascal = bmp280_compensate_p(&dev->calib, adc_p, t_fine) / 256.0f;
    return *pascal > 30000.0f && *pascal < 115000.0f;
}

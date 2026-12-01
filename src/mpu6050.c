/*
 * Flipverse - src/mpu6050.c
 * Utilise par : Richter
 *
 * Pilote de l'accelerometre MPU6050 (ou MPU6500 / MPU9250, memes registres) en I2C :
 * reveil, filtre passe-bas de 44 Hz, 100 echantillons par seconde, plage +-2 g, et FIFO
 * de l'accelerometre seul : l'app lit tous les echantillons de la derniere periode, sans
 * en perdre, meme en ne passant qu'une fois toutes les 50 ms. FIFO videe si elle deborde.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#define REG_SMPLRT_DIV  0x19
#define REG_CONFIG      0x1A
#define REG_ACCEL_CFG   0x1C
#define REG_FIFO_EN     0x23
#define REG_INT_STATUS  0x3A
#define REG_USER_CTRL   0x6A
#define REG_PWR_MGMT_1  0x6B
#define REG_FIFO_COUNT  0x72
#define REG_FIFO_RW     0x74
#define REG_WHO_AM_I    0x75
#define LSB_PER_G       16384.0f

static bool fifo_restart(Mpu6050* dev) {
    return hw_i2c_write(dev->addr, REG_USER_CTRL, 0x04) && // remise a zero de la FIFO
           hw_i2c_write(dev->addr, REG_USER_CTRL, 0x40);
}

bool mpu6050_begin(Mpu6050* dev) {
    static const uint8_t addresses[2] = {0x68, 0x69};
    memset(dev, 0, sizeof(Mpu6050));
    for(uint8_t i = 0; i < 2; i++) {
        uint8_t who = 0;
        if(!hw_i2c_read(addresses[i], REG_WHO_AM_I, &who, 1)) continue;
        if(who != 0x68 && who != 0x70 && who != 0x71 && who != 0x73) continue;
        dev->addr = addresses[i];
        dev->who = who;
        bool ok = hw_i2c_write(dev->addr, REG_PWR_MGMT_1, 0x01) && // reveil, horloge du gyroscope X
                  hw_i2c_write(dev->addr, REG_SMPLRT_DIV, 9) && // 1 kHz / 10 = 100 Hz
                  hw_i2c_write(dev->addr, REG_CONFIG, 0x03) && // passe-bas 44 Hz
                  hw_i2c_write(dev->addr, REG_ACCEL_CFG, 0x00) && // +-2 g
                  hw_i2c_write(dev->addr, REG_FIFO_EN, 0x08) && // accelerometre seul
                  fifo_restart(dev);
        dev->ok = ok;
        return ok;
    }
    return false;
}

int32_t mpu6050_read(Mpu6050* dev, float (*out)[3], int32_t max) {
    if(!dev->ok) return -1;
    uint8_t c[2], status = 0;
    if(!hw_i2c_read(dev->addr, REG_INT_STATUS, &status, 1) || !hw_i2c_read(dev->addr, REG_FIFO_COUNT, c, 2)) {
        dev->ok = false;
        return -1;
    }
    int32_t count = (c[0] << 8) | c[1];
    if((status & 0x10) || count >= 1020) {
        // Debordement : les octets ne sont plus alignes sur les echantillons
        dev->resets++;
        fifo_restart(dev);
        return 0;
    }
    int32_t n = count / 6;
    if(n > max) n = max;
    if(n <= 0) return 0;
    uint8_t buf[6 * 24];
    if(n > 24) n = 24;
    if(!hw_i2c_read(dev->addr, REG_FIFO_RW, buf, (size_t)n * 6)) {
        dev->ok = false;
        return -1;
    }
    for(int32_t i = 0; i < n; i++) {
        for(int32_t k = 0; k < 3; k++) {
            int16_t v = (int16_t)((buf[i * 6 + k * 2] << 8) | buf[i * 6 + k * 2 + 1]);
            out[i][k] = v / LSB_PER_G;
        }
    }
    dev->samples += (uint32_t)n;
    return n;
}

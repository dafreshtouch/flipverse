/*
 * Flipverse - src/hw.c
 * Utilise par : toutes les apps (grand ecran, deck.c), Thermal, Richter, Becquerel
 *
 * Acces au materiel branche sur le connecteur GPIO du Flipper :
 * - le bus I2C externe (broche 16 SCL = C0, broche 15 SDA = C1, 3,3 V sur la broche 9) ;
 *   le firmware attend les adresses 7 bits decalees d'un bit vers la gauche ;
 * - la sortie 5 V de la broche 1 (OTG), qu'on n'eteint que si c'est nous qui l'avons allumee ;
 * - la pause du service Expansion : il ecoute l'UART (RX = B7, broche 14) avec une interruption
 *   sur la ligne EXTI 7, que A7 partage ; une seconde interruption sur cette ligne fait planter
 *   le Flipper. On le coupe le temps de la mesure, et expansion_enable() remet les reglages.
 * Chaque fonction prend le bus et le rend : une app ne doit jamais le garder en quittant.
 * La sortie 5 V et la pause d'Expansion se comptent : le grand ecran (deck.c) et le compteur
 * Geiger de Becquerel peuvent les demander en meme temps, et seul le dernier a les rendre les
 * relache. Appeler depuis le thread principal de l'app uniquement.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <furi_hal.h>
#include <expansion/expansion.h>

#define I2C_TIMEOUT 10 // ms

bool hw_i2c_probe(uint8_t addr7) {
    furi_hal_i2c_acquire(&furi_hal_i2c_handle_external);
    bool ok = furi_hal_i2c_is_device_ready(&furi_hal_i2c_handle_external, (uint8_t)(addr7 << 1), I2C_TIMEOUT);
    furi_hal_i2c_release(&furi_hal_i2c_handle_external);
    return ok;
}

bool hw_i2c_read(uint8_t addr7, uint8_t reg, uint8_t* data, size_t len) {
    furi_hal_i2c_acquire(&furi_hal_i2c_handle_external);
    bool ok = furi_hal_i2c_read_mem(&furi_hal_i2c_handle_external, (uint8_t)(addr7 << 1), reg, data, len, I2C_TIMEOUT);
    furi_hal_i2c_release(&furi_hal_i2c_handle_external);
    return ok;
}

bool hw_i2c_write(uint8_t addr7, uint8_t reg, uint8_t value) {
    furi_hal_i2c_acquire(&furi_hal_i2c_handle_external);
    bool ok = furi_hal_i2c_write_reg_8(&furi_hal_i2c_handle_external, (uint8_t)(addr7 << 1), reg, value, I2C_TIMEOUT);
    furi_hal_i2c_release(&furi_hal_i2c_handle_external);
    return ok;
}

uint8_t hw_i2c_scan(uint8_t* found, uint8_t max) {
    uint8_t n = 0;
    furi_hal_i2c_acquire(&furi_hal_i2c_handle_external);
    for(uint8_t a = 0x08; a < 0x78 && n < max; a++) {
        if(furi_hal_i2c_is_device_ready(&furi_hal_i2c_handle_external, (uint8_t)(a << 1), 2)) found[n++] = a;
    }
    furi_hal_i2c_release(&furi_hal_i2c_handle_external);
    return n;
}

static bool otg_mine; // c'est nous qui l'avons allumee
static uint8_t otg_users;

bool hw_otg_on(void) {
    otg_users++;
    if(furi_hal_power_is_otg_enabled()) return true;
    otg_mine = furi_hal_power_enable_otg();
    return otg_mine;
}

void hw_otg_off(void) {
    if(!otg_users) return;
    if(--otg_users) return; // quelqu'un d'autre s'en sert encore
    if(otg_mine) furi_hal_power_disable_otg();
    otg_mine = false;
}

bool hw_otg_is_on(void) {
    return furi_hal_power_is_otg_enabled();
}

static Expansion* expansion;
static uint8_t expansion_users;

void hw_expansion_pause(void) {
    if(expansion_users++) return;
    expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(expansion);
}

void hw_expansion_resume(void) {
    if(!expansion_users) return;
    if(--expansion_users) return;
    expansion_enable(expansion);
    furi_record_close(RECORD_EXPANSION);
    expansion = NULL;
}

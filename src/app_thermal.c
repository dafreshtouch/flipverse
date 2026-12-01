/*
 * Flipverse - src/app_thermal.c
 * Utilise par : Thermal
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : un variometre de vol libre avec un capteur de pression BMP280 sur l'I2C.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Vario", ActMode, ModeVario},
    {"Graph", ActMode, ModeVarioGraph},
    {"Flight log", ActMode, ModeVarioLog},
    {"Setup", ActMode, ModeVarioSetup},
    {"Wiring", ActMode, ModeVarioWiring},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"THERMAL", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {thermal_enter, thermal_tick, thermal_draw, thermal_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeVario && mode <= ModeVarioWiring) return &module_main;
    return NULL;
}

void app_init(App* app) {
    thermal_prefs_init(app);
}

// Le capteur est lu a chaque tick, quel que soit l'ecran : le journal continue dans le menu
void app_background(App* app) {
    thermal_background(app);
}

void app_exit(App* app) {
    thermal_exit(app);
}

int32_t thermal_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

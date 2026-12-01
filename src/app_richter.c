/*
 * Flipverse - src/app_richter.c
 * Utilise par : Richter
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : un sismographe avec un accelerometre MPU6050 sur l'I2C.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Drum", ActMode, ModeSeismo},
    {"Detector", ActMode, ModeQuakeDetect},
    {"Events", ActMode, ModeQuakeLog},
    {"Level", ActMode, ModeLevel},
    {"Wiring", ActMode, ModeAccelWiring},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"RICHTER", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {richter_enter, richter_tick, richter_draw, richter_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeSeismo && mode <= ModeAccelWiring) return &module_main;
    return NULL;
}

void app_init(App* app) {
    richter_prefs_init(app);
}

// L'accelerometre est lu a chaque tick, quel que soit l'ecran : le detecteur veille aussi dans le menu
void app_background(App* app) {
    richter_background(app);
}

void app_exit(App* app) {
    richter_exit(app);
}

int32_t richter_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

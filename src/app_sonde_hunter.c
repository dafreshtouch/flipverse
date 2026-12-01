/*
 * Flipverse - src/app_sonde_hunter.c
 * Utilise par : Sonde Hunter
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : les ballons-sondes meteo RS41 : reception, position, point de chute prevu.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Receiver", ActMode, ModeSondeRx},
    {"Track", ActMode, ModeSondeTrack},
    {"Data", ActMode, ModeSondeData},
    {"Landing", ActMode, ModeSondeLanding},
    {"Setup", ActMode, ModeSondeSetup},
    {"Guide", ActHelp, 0},
    {"Home zone", ActZone, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"SONDE HUNTER", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {sonde_enter, sonde_tick, sonde_draw, sonde_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeSondeRx && mode <= ModeSondeSetup) return &module_main;
    return NULL;
}

void app_init(App* app) {
    sonde_prefs_init(app);
}

// Les trames sont decodees a chaque tick, quel que soit l'ecran, une fois la reception lancee
void app_background(App* app) {
    sonde_background(app);
}

void app_exit(App* app) {
    sonde_exit(app);
}

int32_t sonde_hunter_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

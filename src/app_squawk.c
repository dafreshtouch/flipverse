/*
 * Flipverse - src/app_squawk.c
 * Utilise par : Squawk
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : l'aviation : triangle du vent, vent de travers, vitesse vraie et altitude-densite,
 * carburant, atmosphere standard, alphabet OACI, transpondeur, signaux lumineux.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Wind triangle", ActMode, ModeWindTri},
    {"Crosswind", ActMode, ModeCrosswind},
    {"Airspeed & density alt", ActMode, ModeAirspeed},
    {"Fuel", ActMode, ModeFuel},
    {"Standard atmosphere", ActMode, ModeAtmos},
    {"Reference", ActPage, 1},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

static const MenuItem menu_reference[] = {
    {"ICAO alphabet", ActMode, ModeIcao},
    {"Transponder codes", ActMode, ModeTransponder},
    {"Light signals", ActMode, ModeLightGun},
};

const MenuPage menu_pages[] = {
    {"SQUAWK", menu_main, COUNT_OF(menu_main)},
    {"REFERENCE", menu_reference, COUNT_OF(menu_reference)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_squawk = {squawk_enter, squawk_tick, squawk_draw, squawk_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeWindTri && mode <= ModeLightGun) return &module_squawk;
    return NULL;
}

void app_init(App* app) {
    squawk_prefs_init(app);
}

void app_background(App* app) {
    prefs_background(app);
}

void app_exit(App* app) {
    prefs_flush(app);
}

int32_t squawk_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

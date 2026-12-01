/*
 * Flipverse - src/app_liftoff.c
 * Utilise par : Liftoff
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : les fusees modeles reduits : moteurs, apogee, parachute, securite du terrain,
 * compte a rebours.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Motors", ActMode, ModeMotors},
    {"Apogee & delay", ActMode, ModeApogee},
    {"Parachute", ActMode, ModeChute},
    {"Range safety", ActMode, ModeRangeSafety},
    {"Countdown", ActMode, ModeLaunchCount},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"LIFTOFF", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {liftoff_enter, liftoff_tick, liftoff_draw, liftoff_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeMotors && mode <= ModeLaunchCount) return &module_main;
    return NULL;
}

void app_init(App* app) {
    liftoff_prefs_init(app);
}

void app_background(App* app) {
    prefs_background(app);
}

void app_exit(App* app) {
    prefs_flush(app);
}

int32_t liftoff_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

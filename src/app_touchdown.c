/*
 * Flipverse - src/app_touchdown.c
 * Utilise par : Touchdown
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : un jeu d'atterrissage vu du cockpit, quatre approches.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Calm day", ActMode, ModeLandCalm},
    {"Crosswind", ActMode, ModeLandCrosswind},
    {"Gusty", ActMode, ModeLandGusty},
    {"Short field", ActMode, ModeLandShort},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"TOUCHDOWN", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {touchdown_enter, touchdown_tick, touchdown_draw, touchdown_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeLandCalm && mode <= ModeLandShort) return &module_main;
    return NULL;
}

void app_init(App* app) {
    touchdown_prefs_init(app);
}

void app_background(App* app) {
    prefs_background(app);
}

void app_exit(App* app) {
    prefs_flush(app);
}

int32_t touchdown_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

/*
 * Flipverse - src/app_mendeleev.c
 * Utilise par : Mendeleev
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : la chimie : tableau periodique et fiches des elements, masse molaire,
 * constantes physiques, convertisseur d'unites.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Periodic table", ActMode, ModeElements},
    {"Molar mass", ActMode, ModeMolar},
    {"Constants", ActMode, ModeConstants},
    {"Unit converter", ActMode, ModeUnits},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"MENDELEEV", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_chem = {mendeleev_enter, mendeleev_tick, mendeleev_draw, mendeleev_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeElements && mode <= ModeUnits) return &module_chem;
    return NULL;
}

void app_init(App* app) {
    mendeleev_prefs_init(app);
}

void app_background(App* app) {
    prefs_background(app);
}

void app_exit(App* app) {
    prefs_flush(app);
}

int32_t mendeleev_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

/*
 * Flipverse - src/app_uplink.c
 * Utilise par : Uplink
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : les satellites radioamateurs : passages, pointage de l'antenne, effet Doppler.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Satellites", ActMode, ModeUplinkSats},
    {"Live: Doppler & antenna", ActMode, ModeUplinkLive},
    {"Passes", ActMode, ModeUplinkPasses},
    {"Frequencies", ActMode, ModeUplinkFreqs},
    {"Guide", ActHelp, 0},
    {"Home zone", ActZone, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"UPLINK", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {uplink_enter, uplink_tick, uplink_draw, uplink_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeUplinkSats && mode <= ModeUplinkFreqs) return &module_main;
    return NULL;
}

void app_init(App* app) {
    uplink_prefs_init(app);
}

// Les passages se cherchent un peu a chaque tick, quel que soit l'ecran
void app_background(App* app) {
    uplink_background(app);
}

void app_exit(App* app) {
    prefs_flush(app);
}

int32_t uplink_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

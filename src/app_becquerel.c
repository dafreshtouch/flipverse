/*
 * Flipverse - src/app_becquerel.c
 * Utilise par : Becquerel
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : un compteur Geiger branche sur le GPIO (5 V sur la broche 1, impulsions sur A7).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Counter", ActMode, ModeGeiger},
    {"History", ActMode, ModeGeigerHistory},
    {"Dose", ActMode, ModeGeigerDose},
    {"Tube & alarm", ActMode, ModeGeigerTube},
    {"Wiring", ActMode, ModeGeigerWiring},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"BECQUEREL", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {becquerel_enter, becquerel_tick, becquerel_draw, becquerel_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeGeiger && mode <= ModeGeigerWiring) return &module_main;
    return NULL;
}

void app_init(App* app) {
    becquerel_prefs_init(app);
}

// Les coups sont comptes a chaque tick, quel que soit l'ecran, une fois la mesure lancee
void app_background(App* app) {
    becquerel_background(app);
}

void app_exit(App* app) {
    becquerel_exit(app);
}

int32_t becquerel_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

/*
 * Flipverse - src/app_slingshot.c
 * Utilise par : Slingshot
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : un jeu de puzzle d'assistance gravitationnelle, douze niveaux.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Play", ActMode, ModeSlingshot},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"SLINGSHOT", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_main = {slingshot_enter, slingshot_tick, slingshot_draw, slingshot_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeSlingshot && mode <= ModeSlingshot) return &module_main;
    return NULL;
}

void app_init(App* app) {
    slingshot_prefs_init(app);
}

void app_background(App* app) {
    prefs_background(app);
}

void app_exit(App* app) {
    prefs_flush(app);
}

int32_t slingshot_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

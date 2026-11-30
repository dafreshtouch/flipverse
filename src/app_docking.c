/*
 * Flippywood - src/app_docking.c
 * Utilise par : FW Docking
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : jeu d'amarrage a une station spatiale.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Easy: line up", ActMode, ModeDockEasy},
    {"Normal: 6 axes", ActMode, ModeDockNormal},
    {"Hard: drift + fuel", ActMode, ModeDockHard},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"DOCKING", menu_main, COUNT_OF(menu_main)},
};

static const Module module_docking = {docking_enter, docking_tick, docking_draw, docking_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeDockEasy && mode <= ModeDockHard) return &module_docking;
    return NULL;
}

void app_background(App* app) {
    UNUSED(app);
}

int32_t flippywood_docking_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

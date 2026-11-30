/*
 * Flippywood - src/app_marine.c
 * Utilise par : FW Marine
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : marees de la cote belge, vives-eaux, cap et distance, lune et soleil.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Tide table", ActMode, ModeTideTable},
    {"Tide curve", ActMode, ModeTideCurve},
    {"Depth & draft", ActMode, ModeDepth},
    {"Springs & neaps", ActMode, ModeTideSprings},
    {"Course & distance", ActMode, ModeCourse},
    {"Moon phase", ActMode, ModeMoon},
    {"Sun & golden hour", ActMode, ModeSun},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

const MenuPage menu_pages[] = {
    {"MARINE", menu_main, COUNT_OF(menu_main)},
};

static const Module module_marine = {marine_enter, marine_tick, marine_draw, marine_input};
static const Module module_clocks = {clocks_enter, clocks_tick, clocks_draw, clocks_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeTideTable && mode <= ModeDepth) return &module_marine;
    if(mode == ModeMoon || mode == ModeSun) return &module_clocks;
    return NULL;
}

void app_background(App* app) {
    UNUSED(app);
}

int32_t flippywood_marine_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

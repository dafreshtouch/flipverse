/*
 * Flipverse - src/app_marlin.c
 * Utilise par : Marlin
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : la mer : marees de la cote belge, profondeur, cap et distance, lune et soleil.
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
    {"MARLIN", menu_main, COUNT_OF(menu_main)},
};

static const Module module_marine = {marine_enter, marine_tick, marine_draw, marine_input};
static const Module module_sky = {sky_enter, sky_tick, sky_draw, sky_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeTideTable && mode <= ModeDepth) return &module_marine;
    if(mode == ModeMoon || mode == ModeSun) return &module_sky;
    return NULL;
}

void app_background(App* app) {
    UNUSED(app);
}

int32_t marlin_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

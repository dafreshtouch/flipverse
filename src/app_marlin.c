/*
 * Flipverse - src/app_marlin.c
 * Utilise par : Marlin
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : la mer : marees de la cote belge et des grands ports europeens, profondeur, cap et
 * distance, lune et soleil,
 * et les outils de navigation (cap a suivre, vitesse-temps-distance, feux, mouillage, Beaufort).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Tide table", ActMode, ModeTideTable},
    {"Tide port", ActMode, ModeTidePort},
    {"Tide curve", ActMode, ModeTideCurve},
    {"Depth & draft", ActMode, ModeDepth},
    {"Springs & neaps", ActMode, ModeTideSprings},
    {"Course & distance", ActMode, ModeCourse},
    {"Moon phase", ActMode, ModeMoon},
    {"Sun & golden hour", ActMode, ModeSun},
    {"Navigation", ActPage, 1},
    {"Guide", ActHelp, 0},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

static const MenuItem menu_nav[] = {
    {"Course to steer", ActMode, ModeCourseToSteer},
    {"Speed time dist.", ActMode, ModeSpeedTime},
    {"Lights & horizon", ActMode, ModeLights},
    {"Anchoring", ActMode, ModeAnchor},
    {"Beaufort", ActMode, ModeBeaufort},
};

const MenuPage menu_pages[] = {
    {"MARLIN", menu_main, COUNT_OF(menu_main)},
    {"NAVIGATION", menu_nav, COUNT_OF(menu_nav)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_marine = {marine_enter, marine_tick, marine_draw, marine_input};
static const Module module_sky = {sky_enter, sky_tick, sky_draw, sky_input};
static const Module module_nav = {nav_enter, nav_tick, nav_draw, nav_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeTideTable && mode <= ModeTidePort) return &module_marine;
    if(mode == ModeMoon || mode == ModeSun) return &module_sky;
    if(mode >= ModeCourseToSteer && mode <= ModeBeaufort) return &module_nav;
    return NULL;
}

void app_init(App* app) {
    UNUSED(app);
}

void app_background(App* app) {
    tools_background(app);
}

void app_exit(App* app) {
    tools_flush(app);
}

int32_t marlin_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

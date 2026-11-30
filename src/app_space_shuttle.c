/*
 * Flipverse - src/app_space_shuttle.c
 * Utilise par : Space Shuttle
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : l'espace : satellites, planetes, Mars, Voyager, lune, globe, jeu d'amarrage.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"ISS tracker", ActMode, ModeSatTracker},
    {"Planets", ActMode, ModePlanets},
    {"Mars clock", ActMode, ModeMars},
    {"Voyager", ActMode, ModeVoyager},
    {"Moon phase", ActMode, ModeMoon},
    {"Earth globe", ActMode, ModeGlobe},
    {"Docking game", ActPage, 1},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

static const MenuItem menu_docking[] = {
    {"Easy: line up", ActMode, ModeDockEasy},
    {"Normal: 6 axes", ActMode, ModeDockNormal},
    {"Hard: drift + fuel", ActMode, ModeDockHard},
};

const MenuPage menu_pages[] = {
    {"SPACE SHUTTLE", menu_main, COUNT_OF(menu_main)},
    {"DOCKING GAME", menu_docking, COUNT_OF(menu_docking)},
};

static const Module module_space = {space_enter, space_tick, space_draw, space_input};
static const Module module_astro = {astro_enter, astro_tick, astro_draw, astro_input};
static const Module module_sky = {sky_enter, sky_tick, sky_draw, sky_input};
static const Module module_docking = {docking_enter, docking_tick, docking_draw, docking_input};

const Module* module_of(Mode mode) {
    if(mode == ModeSatTracker || mode == ModeGlobe) return &module_space;
    if(mode >= ModePlanets && mode <= ModeVoyager) return &module_astro;
    if(mode == ModeMoon) return &module_sky;
    if(mode >= ModeDockEasy && mode <= ModeDockHard) return &module_docking;
    return NULL;
}

void app_background(App* app) {
    UNUSED(app);
}

int32_t space_shuttle_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

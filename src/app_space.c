/*
 * Flippywood - src/app_space.c
 * Utilise par : FW Space & Clock
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : traceur ISS, planetes, Mars, Voyager, horloges et outils.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Space", ActPage, 1},
    {"Clocks & tools", ActPage, 2},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

static const MenuItem menu_space[] = {
    {"ISS tracker", ActMode, ModeSatTracker},
    {"Planets", ActMode, ModePlanets},
    {"Mars clock", ActMode, ModeMars},
    {"Voyager", ActMode, ModeVoyager},
    {"Moon phase", ActMode, ModeMoon},
    {"Earth globe", ActMode, ModeGlobe},
};

static const MenuItem menu_clocks[] = {
    {"Binary clock", ActMode, ModeBinary},
    {"Nixie clock", ActMode, ModeNixie},
    {"Flip clock", ActMode, ModeFlip},
    {"Analog clock", ActMode, ModeAnalog},
    {"Stopwatch", ActMode, ModeStopwatch},
    {"Pomodoro", ActMode, ModePomodoro},
    {"Calendar", ActMode, ModeCalendar},
    {"Moon phase", ActMode, ModeMoon},
    {"Sun & golden hour", ActMode, ModeSun},
};

const MenuPage menu_pages[] = {
    {"SPACE & CLOCK", menu_main, COUNT_OF(menu_main)},
    {"SPACE", menu_space, COUNT_OF(menu_space)},
    {"CLOCKS & TOOLS", menu_clocks, COUNT_OF(menu_clocks)},
};

static const Module module_clocks = {clocks_enter, clocks_tick, clocks_draw, clocks_input};
static const Module module_space = {space_enter, space_tick, space_draw, space_input};
static const Module module_astro = {astro_enter, astro_tick, astro_draw, astro_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeBinary && mode <= ModeSun) return &module_clocks;
    if(mode == ModeSatTracker || mode == ModeGlobe) return &module_space;
    if(mode >= ModePlanets && mode <= ModeVoyager) return &module_astro;
    return NULL;
}

// Le chronometre et le Pomodoro continuent de tourner, quel que soit l'ecran
void app_background(App* app) {
    clocks_background(app);
}

int32_t flippywood_space_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

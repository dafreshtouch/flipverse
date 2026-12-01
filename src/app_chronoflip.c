/*
 * Flipverse - src/app_chronoflip.c
 * Utilise par : Chronoflip
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : les horloges : binaire, Nixie, palettes, analogique, chronometre, Pomodoro, calendrier, lune, soleil.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Binary clock", ActMode, ModeBinary},
    {"Nixie clock", ActMode, ModeNixie},
    {"Flip clock", ActMode, ModeFlip},
    {"Analog clock", ActMode, ModeAnalog},
    {"Stopwatch", ActMode, ModeStopwatch},
    {"Pomodoro", ActMode, ModePomodoro},
    {"Calendar", ActMode, ModeCalendar},
    {"Moon phase", ActMode, ModeMoon},
    {"Sun & golden hour", ActMode, ModeSun},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

const MenuPage menu_pages[] = {
    {"CHRONOFLIP", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_clocks = {clocks_enter, clocks_tick, clocks_draw, clocks_input};
static const Module module_sky = {sky_enter, sky_tick, sky_draw, sky_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeBinary && mode <= ModeCalendar) return &module_clocks;
    if(mode == ModeMoon || mode == ModeSun) return &module_sky;
    return NULL;
}

void app_init(App* app) {
    UNUSED(app);
}

void app_background(App* app) {
    clocks_background(app); // le chronometre et le Pomodoro tournent quel que soit l'ecran
}

void app_exit(App* app) {
    UNUSED(app);
}

int32_t chronoflip_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

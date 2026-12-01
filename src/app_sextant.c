/*
 * Flipverse - src/app_sextant.c
 * Utilise par : Sextant
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : le ciel et la navigation astronomique (etoiles, meridienne, horloge astro,
 * etoiles filantes, Lune).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Star finder", ActMode, ModeStarFinder},
    {"Noon sight", ActMode, ModeNoonSight},
    {"Astro clock", ActMode, ModeAstroClock},
    {"Meteor showers", ActMode, ModeMeteors},
    {"Moon phase", ActMode, ModeMoon},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

const MenuPage menu_pages[] = {
    {"SEXTANT", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_sextant = {sextant_enter, sextant_tick, sextant_draw, sextant_input};
static const Module module_sky = {sky_enter, sky_tick, sky_draw, sky_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeStarFinder && mode <= ModeMeteors) return &module_sextant;
    if(mode == ModeMoon) return &module_sky;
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

int32_t sextant_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

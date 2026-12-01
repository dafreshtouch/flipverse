/*
 * Flipverse - src/app_afterglow.c
 * Utilise par : Afterglow
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : les ecrans de veille : retro, demoscene, espace.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Retro", ActPage, 1},
    {"Demoscene", ActPage, 2},
    {"Space", ActPage, 3},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

static const MenuItem menu_retro[] = {
    {"Starfield", ActMode, ModeStars},
    {"Code rain", ActMode, ModeRain},
    {"Pipes", ActMode, ModePipes},
    {"3D maze", ActMode, ModeMaze},
    {"Flying floppies", ActMode, ModeFloppy},
};

static const MenuItem menu_demo[] = {
    {"Bouncing logo", ActMode, ModeBounce},
    {"Game of life", ActMode, ModeLife},
    {"Fire", ActMode, ModeFire},
    {"Tunnel", ActMode, ModeTunnel},
    {"Plasma", ActMode, ModePlasma},
    {"Lissajous", ActMode, ModeLissajous},
};

static const MenuItem menu_space[] = {
    {"Rocket launch", ActMode, ModeLaunch},
    {"Hyperspace", ActMode, ModeHyperspace},
    {"Starship", ActMode, ModeStarship},
    {"Docking", ActMode, ModeDocking},
};

const MenuPage menu_pages[] = {
    {"AFTERGLOW", menu_main, COUNT_OF(menu_main)},
    {"RETRO", menu_retro, COUNT_OF(menu_retro)},
    {"DEMOSCENE", menu_demo, COUNT_OF(menu_demo)},
    {"SPACE", menu_space, COUNT_OF(menu_space)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_savers = {savers_enter, savers_tick, savers_draw, savers_input};
static const Module module_demo = {demo_enter, demo_tick, demo_draw, demo_input};
static const Module module_ships = {ships_enter, ships_tick, ships_draw, ships_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeStars && mode <= ModeFloppy) return &module_savers;
    if(mode >= ModeBounce && mode <= ModeLissajous) return &module_demo;
    if(mode >= ModeLaunch && mode <= ModeDocking) return &module_ships;
    return NULL;
}

void app_init(App* app) {
    UNUSED(app);
}

void app_background(App* app) {
    UNUSED(app);
}

void app_exit(App* app) {
    UNUSED(app);
}

int32_t afterglow_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

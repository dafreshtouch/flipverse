/*
 * Flipverse - src/app_skywave.c
 * Utilise par : Skywave
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : la radio : encyclopedie de 30 stations ondes courtes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"All stations", ActMode, ModeRadioAll},
    {"Russian markers", ActMode, ModeRadioMarkers},
    {"Numbers stations", ActMode, ModeRadioNumbers},
    {"Time signals", ActMode, ModeRadioTime},
    {"Ham & utility", ActMode, ModeRadioUtility},
    {"Cold War legends", ActMode, ModeRadioLegends},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

const MenuPage menu_pages[] = {
    {"SKYWAVE", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_radio = {radio_enter, radio_tick, radio_draw, radio_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeRadioAll && mode <= ModeRadioLegends) return &module_radio;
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

int32_t skywave_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

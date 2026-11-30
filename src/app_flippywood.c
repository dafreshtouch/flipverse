/*
 * Flippywood - src/app_flippywood.c
 * Utilise par : Flippywood
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : accessoires de film, simulateur de boot, radio ondes courtes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Movie props", ActPage, 1},
    {"Boot simulator", ActPage, 2},
    {"Shortwave radio", ActPage, 3},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
    {"Home zone", ActZone, 0},
};

static const MenuItem menu_props[] = {
    {"Hacker terminal", ActMode, ModeTerminal},
    {"Access granted", ActMode, ModeGranted},
    {"Access denied", ActMode, ModeDenied},
    {"Countdown", ActMode, ModeCountdown},
    {"Download bar", ActMode, ModeDownload},
};

static const MenuItem menu_boot[] = {
    {"PC BIOS", ActMode, ModeBootBios},
    {"DOS prompt", ActMode, ModeBootDos},
    {"8-bit BASIC", ActMode, ModeBoot8bit},
    {"Unix console", ActMode, ModeBootUnix},
    {"Desktop 1990", ActMode, ModeBootDesktop},
};

static const MenuItem menu_radio[] = {
    {"All stations", ActMode, ModeRadioAll},
    {"Russian markers", ActMode, ModeRadioMarkers},
    {"Numbers stations", ActMode, ModeRadioNumbers},
    {"Time signals", ActMode, ModeRadioTime},
    {"Ham & utility", ActMode, ModeRadioUtility},
    {"Cold War legends", ActMode, ModeRadioLegends},
};

const MenuPage menu_pages[] = {
    {"FLIPPYWOOD", menu_main, COUNT_OF(menu_main)},
    {"MOVIE PROPS", menu_props, COUNT_OF(menu_props)},
    {"BOOT SIMULATOR", menu_boot, COUNT_OF(menu_boot)},
    {"SHORTWAVE RADIO", menu_radio, COUNT_OF(menu_radio)},
};

static const Module module_props = {props_enter, props_tick, props_draw, props_input};
static const Module module_boot = {boot_enter, boot_tick, boot_draw, boot_input};
static const Module module_radio = {radio_enter, radio_tick, radio_draw, radio_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeTerminal && mode <= ModeDownload) return &module_props;
    if(mode >= ModeBootBios && mode <= ModeBootDesktop) return &module_boot;
    if(mode >= ModeRadioAll && mode <= ModeRadioLegends) return &module_radio;
    return NULL;
}

void app_background(App* app) {
    UNUSED(app);
}

int32_t flippywood_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

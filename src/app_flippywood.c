/*
 * Flipverse - src/app_flippywood.c
 * Utilise par : Flippywood
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : le cinema : faux ecrans, demarrages retro, outils de plateau.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Movie props", ActPage, 1},
    {"Boot simulator", ActPage, 2},
    {"On set", ActPage, 3},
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

static const MenuItem menu_onset[] = {
    {"Slate", ActMode, ModeSlate},
    {"Timelapse", ActMode, ModeTimelapse},
    {"ND filter", ActMode, ModeNdFilter},
    {"Depth of field", ActMode, ModeDof},
    {"Sun & golden hour", ActMode, ModeSun},
};

const MenuPage menu_pages[] = {
    {"FLIPPYWOOD", menu_main, COUNT_OF(menu_main)},
    {"MOVIE PROPS", menu_props, COUNT_OF(menu_props)},
    {"BOOT SIMULATOR", menu_boot, COUNT_OF(menu_boot)},
    {"ON SET", menu_onset, COUNT_OF(menu_onset)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_props = {props_enter, props_tick, props_draw, props_input};
static const Module module_boot = {boot_enter, boot_tick, boot_draw, boot_input};
static const Module module_onset = {onset_enter, onset_tick, onset_draw, onset_input};
static const Module module_sky = {sky_enter, sky_tick, sky_draw, sky_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeTerminal && mode <= ModeDownload) return &module_props;
    if(mode >= ModeBootBios && mode <= ModeBootDesktop) return &module_boot;
    if(mode >= ModeSlate && mode <= ModeDof) return &module_onset;
    if(mode == ModeSun) return &module_sky;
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

int32_t flippywood_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

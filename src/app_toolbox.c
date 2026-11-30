/*
 * Flippywood - src/app_toolbox.c
 * Utilise par : FW Toolbox
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : outils de tournage et de photo, calculs d'electronique.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"On set", ActPage, 1},
    {"Electronics", ActPage, 2},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

static const MenuItem menu_onset[] = {
    {"Slate", ActMode, ModeSlate},
    {"Timelapse", ActMode, ModeTimelapse},
    {"ND filter", ActMode, ModeNdFilter},
    {"Depth of field", ActMode, ModeDof},
};

static const MenuItem menu_bench[] = {
    {"Resistor colors", ActMode, ModeResistor},
    {"LED resistor", ActMode, ModeLedResistor},
    {"Voltage divider", ActMode, ModeDivider},
    {"555 timer", ActMode, Mode555},
    {"Number bases", ActMode, ModeBases},
};

const MenuPage menu_pages[] = {
    {"TOOLBOX", menu_main, COUNT_OF(menu_main)},
    {"ON SET", menu_onset, COUNT_OF(menu_onset)},
    {"ELECTRONICS", menu_bench, COUNT_OF(menu_bench)},
};

static const Module module_onset = {onset_enter, onset_tick, onset_draw, onset_input};
static const Module module_bench = {bench_enter, bench_tick, bench_draw, bench_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeSlate && mode <= ModeDof) return &module_onset;
    if(mode >= ModeResistor && mode <= ModeBases) return &module_bench;
    return NULL;
}

void app_background(App* app) {
    tools_background(app);
}

int32_t flippywood_toolbox_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

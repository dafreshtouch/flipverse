/*
 * Flipverse - src/app_ohm_sweet_ohm.c
 * Utilise par : Ohm Sweet Ohm
 *
 * Point d'entree de l'app, ses pages de menu et ses modules.
 * Contenu : l'electronique : resistances, LED, pont diviseur, NE555, bases.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

static const MenuItem menu_main[] = {
    {"Resistor colors", ActMode, ModeResistor},
    {"LED resistor", ActMode, ModeLedResistor},
    {"Voltage divider", ActMode, ModeDivider},
    {"555 timer", ActMode, Mode555},
    {"Number bases", ActMode, ModeBases},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"OHM SWEET OHM", menu_main, COUNT_OF(menu_main)},
};
_Static_assert(COUNT_OF(menu_pages) <= HH_MENU_PAGES, "too many menu pages");

static const Module module_bench = {bench_enter, bench_tick, bench_draw, bench_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeResistor && mode <= ModeBases) return &module_bench;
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

int32_t ohm_sweet_ohm_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

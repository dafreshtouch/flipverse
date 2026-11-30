#include "app.h"

/* FW Docking : jeu d'amarrage a une station spatiale. */

static const MenuItem menu_main[] = {
    {"Easy: line up", ActMode, ModeDockEasy},
    {"Normal: 6 axes", ActMode, ModeDockNormal},
    {"Hard: drift + fuel", ActMode, ModeDockHard},
    {"Sound", ActSound, 0},
    {"Theme", ActTheme, 0},
    {"Big screen", ActDeck, 0},
};

const MenuPage menu_pages[] = {
    {"DOCKING", menu_main, COUNT_OF(menu_main)},
};

static const Module module_docking = {docking_enter, docking_tick, docking_draw, docking_input};

const Module* module_of(Mode mode) {
    if(mode >= ModeDockEasy && mode <= ModeDockHard) return &module_docking;
    return NULL;
}

void app_background(App* app) {
    UNUSED(app);
}

int32_t flippywood_docking_app(void* arg) {
    UNUSED(arg);
    return hh_main();
}

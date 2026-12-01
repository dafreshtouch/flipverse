/*
 * Flipverse - src/core.c
 * Utilise par : toutes les apps (moteur commun)
 *
 * Moteur de menu et aiguillage vers les modes, communs a toutes les apps.
 * Les menus et les modules de chaque app sont dans les fichiers app_*.c.
 * Retour : revient au menu depuis un mode, quitte l'app depuis le menu principal.
 * Maintenir OK sur une entree du menu : son aide, si l'app en a une (help.c).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#define MENU_VISIBLE 5

/* ---------- Changement de mode ---------- */

void hh_enter(App* app, Mode mode) {
    hh_beep_stop(app);
    hh_led(app, HhLedOff);
    memset(&app->s, 0, sizeof(app->s));
    term_clear(&app->term);
    app->ticks = 0;
    app->mode = mode;

    const Module* module = module_of(mode);
    if(module) module->enter(app);
}

void hh_init(App* app) {
    memset(app, 0, sizeof(App));
    app->sound = true;
    app->dark = true;
    app->countdown_set_s = 30;
    app->zone_home = ZONE_BRUSSELS;
    app->zone_sel = ZONE_BRUSSELS;
    app->pomo_focus_min = 25;
    app->tide_port = 1; // Oostende
    app->nav_from = 1;
    app->nav_to = 3;
    app->nav_speed = 2;
    app->nav_var = 2;
    app->draft_cm = 150;
    app->chart_cm = 200;
    app->margin_cm = 50;
    app->mode = ModeMenu;
}

/* ---------- Menu ---------- */

/* L'aide d'une entree du menu : celle de son ecran ou de sa page */
static const HelpTopic* menu_item_help(const MenuItem* item) {
    if(item->action == ActMode) return help_find(HelpMode, item->value);
    if(item->action == ActPage) return help_find(HelpPage, item->value);
    if(item->action == ActHelp) return help_find(HelpGuide, 0);
    return NULL;
}

static void menu_draw(Canvas* canvas, App* app) {
    const MenuPage* page = &menu_pages[app->menu_page];
    uint8_t pos = app->menu_pos[app->menu_page];
    uint8_t top = app->menu_top[app->menu_page];

    // Bandeau de titre
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 12);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 3, 10, page->title);
    // L'entree choisie a une aide : on le signale dans le bandeau
    if(menu_item_help(&page->items[pos])) {
        uint16_t title_w = canvas_string_width(canvas, page->title);
        hh_font_small(canvas);
        const char* hint = title_w + 58 < HH_W ? "hold OK: ?" : "?";
        canvas_draw_str_aligned(canvas, HH_W - 3, 9, AlignRight, AlignBottom, hint);
    }

    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < MENU_VISIBLE && top + i < page->count; i++) {
        const MenuItem* item = &page->items[top + i];
        int32_t y = 13 + i * 10;
        const char* value = NULL;

        hh_fg(canvas, app);
        if(top + i == pos) {
            canvas_draw_rbox(canvas, 0, y, HH_W - 5, 10, 2);
            hh_bg(canvas, app);
        }
        canvas_draw_str(canvas, 4, y + 8, item->label);

        if(item->action == ActPage) value = ">";
        if(item->action == ActSound) value = app->sound ? "ON" : "OFF";
        if(item->action == ActTheme) value = app->dark ? "Dark" : "Light";
        if(item->action == ActZone) value = zone_get(app->zone_home)->name;
        if(item->action == ActDeck) {
            static const char* const deck_labels[] = {"OFF", "Wait", "ON", "Busy"};
            value = deck_labels[app->deck_state];
        }
        if(value) canvas_draw_str_aligned(canvas, HH_W - 9, y + 8, AlignRight, AlignBottom, value);
    }

    // Ascenseur
    if(page->count > MENU_VISIBLE) {
        int32_t track = HH_H - 14;
        int32_t size = track * MENU_VISIBLE / page->count;
        int32_t offset = (track - size) * top / (page->count - MENU_VISIBLE);
        hh_fg(canvas, app);
        canvas_draw_line(canvas, HH_W - 2, 13, HH_W - 2, HH_H - 1);
        canvas_draw_box(canvas, HH_W - 3, 13 + offset, 3, size);
    }
}

static bool menu_input(App* app, InputKey key, InputType type) {
    const MenuPage* page = &menu_pages[app->menu_page];
    uint8_t* pos = &app->menu_pos[app->menu_page];
    uint8_t* top = &app->menu_top[app->menu_page];

    if(key == InputKeyOk && type == InputTypeLong) {
        help_open(app, menu_item_help(&page->items[*pos]));
        return true;
    }
    if(type != InputTypeShort && type != InputTypeRepeat) return true;

    switch(key) {
    case InputKeyUp:
        *pos = (*pos == 0) ? page->count - 1 : *pos - 1;
        break;
    case InputKeyDown:
        *pos = (*pos + 1) % page->count;
        break;
    case InputKeyOk:
    case InputKeyRight: {
        const MenuItem* item = &page->items[*pos];
        if(item->action == ActMode && type == InputTypeShort) {
            hh_enter(app, (Mode)item->value);
        } else if(item->action == ActPage) {
            app->menu_page = item->value;
        } else if(item->action == ActSound) {
            app->sound = !app->sound;
            if(app->sound) hh_beep(app, 1760.0f, 60);
        } else if(item->action == ActTheme) {
            app->dark = !app->dark;
        } else if(item->action == ActZone) {
            app->zone_home = (app->zone_home + 1) % ZONE_COUNT;
        } else if(item->action == ActDeck && type == InputTypeShort) {
            app->deck = !app->deck; // main.c ouvre ou ferme le lien
            app->deck_state = app->deck ? DeckWaiting : DeckOff;
        } else if(item->action == ActHelp && type == InputTypeShort) {
            help_open(app, help_find(HelpGuide, 0));
        }
        return true;
    }
    case InputKeyLeft:
        if(page->items[*pos].action == ActZone) {
            app->zone_home = (app->zone_home + ZONE_COUNT - 1) % ZONE_COUNT;
            return true;
        }
        /* fallthrough */
    case InputKeyBack:
        if(type != InputTypeShort) return true;
        if(app->menu_page == 0) return key != InputKeyBack; // Retour au menu principal : quitter
        app->menu_page = 0;
        return true;
    default:
        break;
    }

    // Garde la selection dans la fenetre visible
    if(*pos < *top) *top = *pos;
    if(*pos >= *top + MENU_VISIBLE) *top = *pos - MENU_VISIBLE + 1;
    return true;
}

/* ---------- Points d'entree appeles par main.c ---------- */

void hh_exit(App* app) {
    hh_beep_stop(app);
    app_exit(app);
}

void hh_tick(App* app) {
    app->ticks++;
    app_background(app);
    const Module* module = module_of(app->mode);
    if(module) module->tick(app);
}

void hh_draw(Canvas* canvas, App* app) {
    // Fond : sombre (texte allume sur ecran eteint) ou clair
    if(app->dark) {
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
    }

    const Module* module = module_of(app->mode);
    if(app->mode == ModeHelp) {
        help_draw(canvas, app);
    } else if(module) {
        module->draw(canvas, app);
    } else {
        menu_draw(canvas, app);
    }
}

bool hh_input(App* app, InputKey key, InputType type) {
    if(app->mode == ModeMenu) return menu_input(app, key, type);

    if(key == InputKeyBack) {
        if(type == InputTypeShort || type == InputTypeLong) hh_enter(app, ModeMenu);
        return true;
    }
    if(app->mode == ModeHelp) {
        help_input(app, key, type);
        return true;
    }
    const Module* module = module_of(app->mode);
    if(module) module->input(app, key, type);
    return true;
}

/*
 * Flipverse - src/help.c
 * Utilise par : toutes les apps (moteur commun) ; textes dans help_*.c
 *
 * Ecrans d'aide. Dans le menu, maintenir OK sur une entree ouvre son explication ; l'entree
 * "Guide" ouvre le guide general de l'app. Le texte est replie a la largeur de l'ecran au
 * premier dessin, puis defile : Haut / Bas une ligne, Gauche / Droite une page. OK ouvre
 * l'ecran explique, Retour revient au menu.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#define HELP_TOP     13 // sous le bandeau de titre
#define HELP_LINE_H  10
#define HELP_VISIBLE 5
#define HELP_WIDTH   (HH_W - 7) // place pour l'ascenseur
#define HELP_OPEN    0xFFFF // ligne finale "OK: open"

const HelpTopic* help_find(HelpKind kind, uint8_t value) {
    for(uint8_t i = 0; i < help_topic_count; i++) {
        const HelpTopic* t = &help_topics[i];
        if(t->kind == kind && (kind == HelpGuide || t->value == value)) return t;
    }
    return NULL;
}

void help_open(App* app, const HelpTopic* topic) {
    if(!topic) return;
    hh_enter(app, ModeHelp);
    app->s.help.topic = topic;
}

static bool help_heading(const HelpState* h, uint8_t line) {
    return (h->heading[line / 8] >> (line % 8)) & 1;
}

/* Replie le texte en lignes qui tiennent dans la largeur, coupees aux espaces */
static void help_wrap(Canvas* canvas, HelpState* h) {
    const char* text = h->topic->text;
    uint16_t pos = 0;
    h->lines = 0;
    memset(h->heading, 0, sizeof(h->heading));
    while(text[pos] && h->lines < HELP_MAX_LINES - 1) {
        bool heading = text[pos] == '#' && (pos == 0 || text[pos - 1] == '\n');
        if(heading) {
            pos++;
            while(text[pos] == ' ') pos++;
        }
        canvas_set_font(canvas, heading ? FontPrimary : FontSecondary);
        uint16_t start = pos, space = 0;
        char buf[64];
        size_t n = 0;
        while(text[pos] && text[pos] != '\n' && n < sizeof(buf) - 1) {
            buf[n] = text[pos];
            buf[n + 1] = '\0';
            if(canvas_string_width(canvas, buf) > HELP_WIDTH) break;
            if(text[pos] == ' ') space = pos;
            n++;
            pos++;
        }
        uint16_t end = pos;
        if(text[pos] && text[pos] != '\n' && space > start) {
            end = space; // coupe au dernier espace
            pos = space + 1;
        } else if(text[pos] == '\n') {
            pos++;
        }
        if(heading) h->heading[h->lines / 8] |= (uint8_t)(1u << (h->lines % 8));
        h->start[h->lines] = start;
        h->len[h->lines] = (uint8_t)(end - start);
        h->lines++;
    }
    // Derniere ligne : ce que fait OK
    if(h->topic->kind != HelpGuide && h->lines < HELP_MAX_LINES) {
        h->start[h->lines] = HELP_OPEN;
        h->len[h->lines] = 0;
        h->lines++;
    }
    h->wrapped = true;
}

void help_draw(Canvas* canvas, App* app) {
    HelpState* h = &app->s.help;
    if(!h->topic) return;
    if(!h->wrapped) help_wrap(canvas, h);

    // Bandeau de titre, comme le menu
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 12);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 3, 10, h->topic->title);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, HH_W - 3, 9, AlignRight, AlignBottom, "?");
    hh_fg(canvas, app);

    char buf[64];
    for(uint8_t i = 0; i < HELP_VISIBLE && h->top + i < h->lines; i++) {
        uint8_t line = h->top + i;
        int32_t y = HELP_TOP + i * HELP_LINE_H + 8;
        if(h->start[line] == HELP_OPEN) {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str(canvas, 1, y, "> OK: open it   Back: menu");
            continue;
        }
        size_t n = h->len[line] < sizeof(buf) - 1 ? h->len[line] : sizeof(buf) - 1;
        memcpy(buf, h->topic->text + h->start[line], n);
        buf[n] = '\0';
        canvas_set_font(canvas, help_heading(h, line) ? FontPrimary : FontSecondary);
        canvas_draw_str(canvas, 1, y, buf);
    }

    // Ascenseur
    if(h->lines > HELP_VISIBLE) {
        int32_t track = HH_H - 14;
        int32_t size = track * HELP_VISIBLE / h->lines;
        if(size < 3) size = 3;
        int32_t offset = (track - size) * h->top / (h->lines - HELP_VISIBLE);
        canvas_draw_line(canvas, HH_W - 2, 13, HH_W - 2, HH_H - 1);
        canvas_draw_box(canvas, HH_W - 3, 13 + offset, 3, size);
    }
}

void help_input(App* app, InputKey key, InputType type) {
    HelpState* h = &app->s.help;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    uint8_t last = h->lines > HELP_VISIBLE ? h->lines - HELP_VISIBLE : 0;
    int32_t top = h->top;
    if(key == InputKeyUp) top--;
    if(key == InputKeyDown) top++;
    if(key == InputKeyLeft) top -= HELP_VISIBLE - 1;
    if(key == InputKeyRight) top += HELP_VISIBLE - 1;
    h->top = (uint8_t)(top < 0 ? 0 : top > last ? last : top);

    if(key == InputKeyOk && type == InputTypeShort && h->topic) {
        const HelpTopic* t = h->topic;
        if(t->kind == HelpMode) {
            hh_enter(app, (Mode)t->value);
        } else if(t->kind == HelpPage) {
            hh_enter(app, ModeMenu);
            app->menu_page = t->value;
        }
    }
}

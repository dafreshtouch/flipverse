/*
 * Flippywood - src/boot.c
 * Utilise par : Flippywood
 *
 * Simulateur de boot : de vieilles machines imaginaires qui demarrent.
 * Les quatre machines "texte" partagent un petit moteur de script ;
 * le bureau annees 90 est dessine a part.
 * OK : rejouer la sequence.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

enum {
    BsPrint, // affiche une ligne puis attend arg ms
    BsPrompt, // affiche sans retour a la ligne puis attend arg ms
    BsType, // tape le texte caractere par caractere, puis attend arg ms
    BsClear, // efface l'ecran puis attend arg ms
    BsBeep, // bip de arg Hz
    BsMem, // test memoire qui compte jusqu'a arg Ko
    BsLoop, // repete la ligne a l'infini
    BsEnd, // fin : curseur clignotant
};

#define P(text, ms)      {BsPrint, ms, text}
#define PROMPT(text, ms) {BsPrompt, ms, text}
#define TYPE(text, ms)   {BsType, ms, text}
#define CLEAR(ms)        {BsClear, ms, NULL}
#define BEEP(hz)         {BsBeep, hz, NULL}
#define MEM(text, kb)    {BsMem, kb, text}
#define LOOP(text)       {BsLoop, 0, text}
#define END()            {BsEnd, 0, NULL}

// Chaque ligne fait 21 caracteres au maximum

static const BootStep script_bios[] = {
    CLEAR(400),
    BEEP(880),
    P("FlipBIOS 2.51 (C)1992", 500),
    P("CPU: 80486DX 33MHz", 400),
    MEM("Memory: ", 4096),
    P("FDD A: 1.44M 3.5in", 300),
    P("HDD C: 120MB", 500),
    P("Keyboard...... OK", 200),
    P("Mouse......... none", 700),
    P("Press DEL for SETUP", 1200),
    P("Booting from C:...", 1200),
    CLEAR(500),
    P("Starting FLIP-DOS...", 1000),
    P("", 200),
    P("HIMEM: testing.. OK", 600),
    P("MOUSE: not found", 500),
    P("", 100),
    PROMPT("C:\\>", 0),
    END(),
};

static const BootStep script_dos[] = {
    CLEAR(300),
    P("FLIP-DOS Version 3.30", 600),
    P("", 200),
    PROMPT("C:\\>", 800),
    TYPE("dir", 300),
    P(" Volume: FLIPPER", 100),
    P("COMMAND  COM  54645", 80),
    P("AUTOEXEC BAT    128", 80),
    P("CONFIG   SYS     96", 80),
    P("GAMES    <DIR>", 80),
    P("  3 file(s)  54869 b", 600),
    PROMPT("C:\\>", 700),
    TYPE("cd games", 300),
    PROMPT("C:\\GAMES>", 700),
    TYPE("play.exe", 600),
    P("Loading........", 1500),
    P("Out of memory (640K)", 1200),
    PROMPT("Abort, Retry, Fail?", 1000),
    TYPE("a", 400),
    PROMPT("C:\\GAMES>", 0),
    END(),
};

static const BootStep script_8bit[] = {
    CLEAR(600),
    P("", 0),
    P("*** FLIP-64 BASIC ***", 100),
    P("", 0),
    P("64K RAM  38911 FREE", 300),
    P("", 0),
    P("READY.", 1200),
    TYPE("10 PRINT \"FLIPPER!\"", 300),
    TYPE("20 GOTO 10", 300),
    TYPE("RUN", 400),
    LOOP("FLIPPER!"),
};

static const BootStep script_unix[] = {
    CLEAR(300),
    P("[0.000] Booting...", 150),
    P("[0.012] cpu0: STM32WB", 150),
    P("[0.034] mem: 256K", 150),
    P("[0.120] sd0: 32GB", 150),
    P("[0.340] nfc0: ready", 150),
    P("[0.512] subghz: ready", 150),
    P("[0.730] ir0: ready", 400),
    P("[ OK ] Mounted /ext", 250),
    P("[ OK ] Started gui", 250),
    P("[ OK ] Reached target", 900),
    CLEAR(300),
    P("FlipNix 4.2 (tty1)", 400),
    P("", 0),
    PROMPT("flipper login: ", 900),
    TYPE("root", 300),
    PROMPT("Password: ", 1200),
    P("", 300),
    P("Last login: tty1", 300),
    PROMPT("# ", 700),
    TYPE("uname -a", 300),
    P("FlipNix 4.2 armv7m", 500),
    PROMPT("# ", 900),
    TYPE("fortune", 400),
    P("You will ship a .fap", 800),
    PROMPT("# ", 0),
    END(),
};

/* ---------- Moteur de script ---------- */

static void boot_next(BootState* b, uint16_t wait_ms) {
    b->step++;
    b->pos = 0;
    b->wait = wait_ms / HH_TICK_MS;
}

static void script_tick(App* app) {
    BootState* b = &app->s.boot;
    Term* term = &app->term;

    if(b->wait) {
        b->wait--;
        return;
    }

    const BootStep* step = &b->script[b->step];
    switch(step->op) {
    case BsPrint:
        term_puts(term, step->text);
        term_newline(term);
        boot_next(b, step->arg);
        break;
    case BsPrompt:
        term_puts(term, step->text);
        boot_next(b, step->arg);
        break;
    case BsType:
        if(step->text[b->pos]) {
            term_putc(term, step->text[b->pos++]);
            b->wait = 1 + rand() % 3; // frappe irreguliere, plus humaine
        } else {
            term_newline(term);
            boot_next(b, step->arg);
        }
        break;
    case BsClear:
        term_clear(term);
        boot_next(b, step->arg);
        break;
    case BsBeep:
        hh_beep(app, (float)step->arg, 150);
        boot_next(b, 300);
        break;
    case BsMem: {
        char buf[40];
        b->mem += 128;
        if(b->mem >= step->arg) {
            snprintf(buf, sizeof(buf), "%s%5uK OK", step->text, (unsigned)step->arg);
            term_setline(term, buf);
            term_newline(term);
            b->mem = 0;
            boot_next(b, 300);
        } else {
            snprintf(buf, sizeof(buf), "%s%5uK", step->text, (unsigned)b->mem);
            term_setline(term, buf);
        }
        break;
    }
    case BsLoop:
        term_puts(term, step->text);
        term_newline(term);
        b->wait = 1;
        break;
    default:
        break;
    }
}

/* ---------- Bureau annees 90 (graphique) ---------- */

#define DESKTOP_T_WELCOME 20
#define DESKTOP_T_LOADING 60
#define DESKTOP_T_READY   170

static void desktop_window(Canvas* canvas, int32_t x, int32_t y, int32_t w, int32_t h) {
    // Ombre, fond, cadre
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_box(canvas, x + 2, y + 2, w, h);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x, y, w, h);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_frame(canvas, x, y, w, h);
}

static void desktop_draw(Canvas* canvas, App* app) {
    uint32_t t = app->ticks;

    // Toujours en clair, quel que soit le theme : fond trame "gris" 50 %
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
    canvas_set_color(canvas, ColorBlack);
    for(int32_t y = 0; y < HH_H; y++) {
        for(int32_t x = y & 1; x < HH_W; x += 2) {
            canvas_draw_dot(canvas, x, y);
        }
    }

    if(t < DESKTOP_T_WELCOME) return;

    if(t < DESKTOP_T_READY) {
        desktop_window(canvas, 14, 12, 100, 36);
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 26, AlignCenter, AlignBottom, "Welcome to FlipOS");
        if(t >= DESKTOP_T_LOADING) {
            int32_t fill = (int32_t)(t - DESKTOP_T_LOADING) * 80 / (DESKTOP_T_READY - DESKTOP_T_LOADING);
            canvas_draw_frame(canvas, 22, 32, 84, 8);
            hh_box(canvas, 24, 34, fill, 4);
            // Les extensions se chargent une a une en bas de l'ecran
            uint32_t icons = (t - DESKTOP_T_LOADING) / 16;
            for(uint32_t i = 0; i < icons && i < 6; i++) {
                int32_t x = 4 + (int32_t)i * 13;
                canvas_set_color(canvas, ColorWhite);
                canvas_draw_box(canvas, x, 52, 10, 10);
                canvas_set_color(canvas, ColorBlack);
                canvas_draw_frame(canvas, x, 52, 10, 10);
                if(i % 3 == 0) canvas_draw_disc(canvas, x + 4, 56, 2);
                if(i % 3 == 1) canvas_draw_line(canvas, x + 2, 59, x + 7, 54);
                if(i % 3 == 2) canvas_draw_frame(canvas, x + 3, 55, 4, 4);
            }
        }
        return;
    }

    // Bureau : barre de menus, fenetre, disque et corbeille
    uint8_t hour, minute, second, month, day;
    uint16_t year;
    char clock[16];
    hh_clock(&hour, &minute, &second, &year, &month, &day);
    snprintf(clock, sizeof(clock), "%02u:%02u", (unsigned)hour, (unsigned)minute);

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_line(canvas, 0, 10, HH_W - 1, 10);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 3, 8, "File   Edit   View");
    canvas_draw_str_aligned(canvas, 125, 8, AlignRight, AlignBottom, clock);

    desktop_window(canvas, 6, 17, 84, 38);
    for(int32_t y = 19; y < 26; y += 2) {
        canvas_draw_line(canvas, 8, y, 87, y);
    }
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 30, 18, 36, 8);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_line(canvas, 6, 26, 89, 26);
    canvas_draw_str_aligned(canvas, 48, 25, AlignCenter, AlignBottom, "System");
    canvas_draw_str(canvas, 10, 37, "FlipOS 7.0");
    canvas_draw_str(canvas, 10, 47, "256K free");

    // Disque dur
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 104, 15, 16, 12);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, 104, 15, 16, 12, 2);
    canvas_draw_line(canvas, 107, 23, 112, 23);
    canvas_draw_dot(canvas, 116, 23);

    // Corbeille
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 106, 44, 12, 15);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_frame(canvas, 107, 47, 10, 12);
    canvas_draw_line(canvas, 105, 45, 118, 45);
    canvas_draw_line(canvas, 110, 43, 113, 43);
    canvas_draw_line(canvas, 110, 49, 110, 56);
    canvas_draw_line(canvas, 113, 49, 113, 56);
}

/* ---------- Aiguillage ---------- */

void boot_enter(App* app) {
    BootState* b = &app->s.boot;
    switch(app->mode) {
    case ModeBootBios:
        b->script = script_bios;
        break;
    case ModeBootDos:
        b->script = script_dos;
        break;
    case ModeBoot8bit:
        b->script = script_8bit;
        break;
    case ModeBootUnix:
        b->script = script_unix;
        break;
    default:
        b->script = NULL;
        break;
    }
}

void boot_tick(App* app) {
    if(app->mode == ModeBootDesktop) {
        if(app->ticks == 2) hh_beep(app, 523.25f, 500); // "bong" de demarrage
    } else {
        script_tick(app);
    }
}

void boot_draw(Canvas* canvas, App* app) {
    if(app->mode == ModeBootDesktop) {
        desktop_draw(canvas, app);
    } else {
        hh_fg(canvas, app);
        term_draw(canvas, &app->term, (app->ticks / 6) % 2 == 0);
    }
}

void boot_input(App* app, InputKey key, InputType type) {
    if(key == InputKeyOk && type == InputTypeShort) {
        Mode mode = app->mode;
        hh_beep_stop(app);
        memset(&app->s, 0, sizeof(app->s));
        term_clear(&app->term);
        app->ticks = 0;
        app->mode = mode;
        boot_enter(app);
    }
}

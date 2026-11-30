/*
 * Flippywood - src/props.c
 * Utilise par : Flippywood
 *
 * Accessoires de film : tout ce qui passe bien en plan serre.
 * Les textes sont volontairement en anglais (convention cinema).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

/* =====================================================================
 * Terminal de "piratage"
 * OK       : bascule auto / manuel
 * Auto     : Haut / Bas = vitesse de frappe
 * Manuel   : chaque appui sur une fleche tape quelques caracteres
 *            (l'acteur peut marteler les touches, le texte suit)
 * ===================================================================== */

static const char* const hack_lines[] = {
    "> ssh root@10.0.4.21",
    "Connecting...",
    "Bypassing firewall...",
    "Firewall: BYPASSED",
    "> decrypt --key=auto",
    "Brute force: 4096/s",
    "Key found: 0x3F9AC21E",
    "Proxy chain: 7 hops",
    "Tracing route... OK",
    "> cat /etc/shadow",
    "root:$6$xK2f9:0:0:::",
    "Injecting payload...",
    "Uploading worm.bin",
    "Disabling alarms...",
    "> exploit --zero-day",
    "Satellite uplink: OK",
    "Mainframe unlocked",
    "Overriding protocol",
    "Scanning ports 1-1024",
    "Port 22: OPEN",
    "Port 443: OPEN",
    "Privileges: ROOT",
    "Dumping database...",
    "Erasing logs...",
    "[##########] 100%",
    "Trace detected! 12s",
};
#define HACK_LINES_COUNT (sizeof(hack_lines) / sizeof(hack_lines[0]))

static void terminal_next(App* app) {
    TerminalState* t = &app->s.terminal;
    if(app->custom_count) {
        // Lignes perso de la carte SD, dans l'ordre du fichier
        t->text = app->custom[t->custom_idx];
        t->custom_idx = (t->custom_idx + 1) % app->custom_count;
    } else if(rand() % 100 < 30) {
        snprintf(
            t->buf,
            sizeof(t->buf),
            "%04X %08lX %06lX",
            (unsigned)(rand() & 0xFFFF),
            (unsigned long)(((uint32_t)rand() << 16) ^ (uint32_t)rand()),
            (unsigned long)(rand() & 0xFFFFFF));
        t->text = t->buf;
    } else {
        uint8_t idx;
        do {
            idx = rand() % HACK_LINES_COUNT;
        } while(idx == t->last);
        t->last = idx;
        t->text = hack_lines[idx];
    }
    t->pos = 0;
}

static void terminal_advance(App* app, uint8_t count) {
    TerminalState* t = &app->s.terminal;
    while(count--) {
        if(t->text[t->pos]) {
            term_putc(&app->term, t->text[t->pos++]);
        } else {
            term_newline(&app->term);
            terminal_next(app);
            if(!t->manual) t->wait = rand() % 8;
            return;
        }
    }
}

static void terminal_enter(App* app) {
    TerminalState* t = &app->s.terminal;
    t->speed = 1;
    t->last = 0xFF;
    terminal_next(app);
}

static void terminal_tick(App* app) {
    TerminalState* t = &app->s.terminal;
    if(t->manual) return;
    if(t->wait) {
        t->wait--;
        return;
    }
    terminal_advance(app, t->speed);
}

static void terminal_input(App* app, InputKey key, InputType type) {
    TerminalState* t = &app->s.terminal;
    if(key == InputKeyOk) {
        if(type == InputTypeShort) {
            t->manual = !t->manual;
            t->wait = 0;
        }
    } else if(t->manual) {
        if(type == InputTypePress || type == InputTypeRepeat) terminal_advance(app, 3);
    } else if(type == InputTypeShort || type == InputTypeRepeat) {
        if(key == InputKeyUp && t->speed < 4) t->speed++;
        if(key == InputKeyDown && t->speed > 1) t->speed--;
    }
}

static void terminal_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    bool cursor = app->s.terminal.manual || (app->ticks / 6) % 2 == 0;
    term_draw(canvas, &app->term, cursor);
}

/* =====================================================================
 * ACCESS GRANTED / ACCESS DENIED
 * OK : rejouer la sequence
 * ===================================================================== */

static void access_enter(App* app) {
    app->s.access.granted = (app->mode == ModeGranted);
}

static void access_tick(App* app) {
    AccessState* a = &app->s.access;
    if(a->phase != 0) return;

    a->progress += 2 + rand() % 4;
    a->id_a = rand() & 0xFFFF;
    a->id_b = rand() & 0xFFFF;
    if(a->progress >= 100) {
        a->phase = 1;
        app->ticks = 0;
        if(a->granted) {
            hh_led(app, HhLedGreen);
            hh_beep(app, 1760.0f, 250);
        } else {
            hh_led(app, HhLedRed);
            hh_beep(app, 196.0f, 600);
            hh_vibro(app);
        }
    }
}

static void access_draw(Canvas* canvas, App* app) {
    AccessState* a = &app->s.access;
    hh_fg(canvas, app);

    if(a->phase == 0) {
        char id[24];
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 17, AlignCenter, AlignBottom, "AUTHENTICATING");
        canvas_draw_frame(canvas, 14, 24, 100, 12);
        hh_box(canvas, 16, 26, a->progress * 96 / 100, 8);
        snprintf(id, sizeof(id), "ID %04X-%04X", (unsigned)a->id_a, (unsigned)a->id_b);
        canvas_set_font(canvas, FontKeyboard);
        canvas_draw_str_aligned(canvas, 64, 52, AlignCenter, AlignBottom, id);
        return;
    }

    // Resultat : le cadre clignote en negatif (plus rapide pour DENIED)
    uint8_t period = a->granted ? 10 : 5;
    if((app->ticks / period) % 2 == 0) {
        canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
        hh_bg(canvas, app);
    }
    hh_big_center(canvas, 8, "ACCESS", 3);
    hh_big_center(canvas, 35, a->granted ? "GRANTED" : "DENIED", 3);
}

/* =====================================================================
 * Compte a rebours
 * Reglage  : Haut / Bas = 10 s, Gauche / Droite = 1 min, OK = lancer
 * En cours : OK = pause / reprise
 * Termine  : OK = retour au reglage
 * ===================================================================== */

#define COUNTDOWN_MIN_S 5
#define COUNTDOWN_MAX_S 5999

static void countdown_enter(App* app) {
    CountdownState* c = &app->s.countdown;
    c->remaining_ms = (int32_t)app->countdown_set_s * 1000;
    c->last_slot = -1;
}

static void countdown_adjust(App* app, int32_t delta) {
    int32_t value = (int32_t)app->countdown_set_s + delta;
    if(value < COUNTDOWN_MIN_S) value = COUNTDOWN_MIN_S;
    if(value > COUNTDOWN_MAX_S) value = COUNTDOWN_MAX_S;
    app->countdown_set_s = (uint16_t)value;
    app->s.countdown.remaining_ms = value * 1000;
}

static void countdown_tick(App* app) {
    CountdownState* c = &app->s.countdown;
    if(!c->running) return;

    // Le tick systeme du Flipper vaut 1 ms
    uint32_t now = furi_get_tick();
    c->remaining_ms -= (int32_t)(now - c->last);
    c->last = now;

    if(c->remaining_ms <= 0) {
        c->remaining_ms = 0;
        c->running = false;
        c->done = true;
        app->ticks = 0;
        hh_led(app, HhLedRed);
        hh_beep(app, 2600.0f, 2000);
        hh_vibro(app);
        return;
    }

    // Bips : 1 par seconde, puis 2 (< 10 s), puis 4 (< 3 s)
    int32_t period = c->remaining_ms > 10000 ? 1000 : (c->remaining_ms > 3000 ? 500 : 250);
    int32_t slot = c->remaining_ms / period;
    if(slot != c->last_slot) {
        c->last_slot = slot;
        hh_beep(app, 2000.0f, 50);
    }
    if(!c->led && c->remaining_ms <= 10000) {
        c->led = true;
        hh_led(app, HhLedRed);
    }
}

static void countdown_input(App* app, InputKey key, InputType type) {
    CountdownState* c = &app->s.countdown;
    bool step = (type == InputTypeShort || type == InputTypeRepeat);

    if(key == InputKeyOk && type == InputTypeShort) {
        if(c->done) {
            hh_beep_stop(app);
            hh_led(app, HhLedOff);
            memset(c, 0, sizeof(CountdownState));
            countdown_enter(app);
        } else {
            c->started = true;
            c->running = !c->running;
            c->last = furi_get_tick();
        }
    } else if(!c->started && step) {
        if(key == InputKeyUp) countdown_adjust(app, 10);
        if(key == InputKeyDown) countdown_adjust(app, -10);
        if(key == InputKeyRight) countdown_adjust(app, 60);
        if(key == InputKeyLeft) countdown_adjust(app, -60);
    }
}

static void countdown_draw(Canvas* canvas, App* app) {
    CountdownState* c = &app->s.countdown;
    char time[32];
    int32_t ms = c->remaining_ms;
    snprintf(
        time,
        sizeof(time),
        "%02d:%02d:%02d",
        (int)(ms / 60000),
        (int)((ms / 1000) % 60),
        (int)((ms % 1000) / 10));

    hh_fg(canvas, app);

    if(c->done) {
        // Fin : tout l'ecran clignote
        if((app->ticks / 4) % 2 == 0) {
            canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
            hh_bg(canvas, app);
        }
        canvas_set_font(canvas, FontBigNumbers);
        canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignBottom, time);
        return;
    }

    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignBottom, time);

    canvas_set_font(canvas, FontPrimary);
    if(!c->started) {
        canvas_draw_str_aligned(canvas, 64, 13, AlignCenter, AlignBottom, "SET TIMER");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(
            canvas, 64, 61, AlignCenter, AlignBottom, "OK: start    Arrows: time");
        return;
    }

    if(!c->running) {
        canvas_draw_str_aligned(canvas, 64, 13, AlignCenter, AlignBottom, "PAUSED");
    } else if((app->ticks / 10) % 2 == 0) {
        canvas_draw_rbox(canvas, 42, 3, 44, 12, 2);
        hh_bg(canvas, app);
        canvas_draw_str_aligned(canvas, 64, 13, AlignCenter, AlignBottom, "ARMED");
        hh_fg(canvas, app);
    } else {
        canvas_draw_str_aligned(canvas, 64, 13, AlignCenter, AlignBottom, "ARMED");
    }

    // Jauge du temps restant
    int32_t total = (int32_t)app->countdown_set_s * 1000;
    canvas_draw_frame(canvas, 8, 50, 112, 8);
    hh_box(canvas, 10, 52, (int32_t)((int64_t)ms * 108 / total), 4);
}

/* =====================================================================
 * Barre de telechargement
 * OK : recommencer (avec un autre nom de fichier)
 * ===================================================================== */

static const char* const download_files[] = {
    "secret_files.zip",
    "mainframe.db",
    "project_x.tar.gz",
    "passwords.txt",
    "blueprints.dwg",
    "evidence_042.mov",
};
#define DOWNLOAD_FILES_COUNT (sizeof(download_files) / sizeof(download_files[0]))
#define DOWNLOAD_TOTAL_MB    842

static void download_enter(App* app) {
    DownloadState* d = &app->s.download;
    d->file = rand() % DOWNLOAD_FILES_COUNT;
    d->speed = 110;
}

static void download_tick(App* app) {
    DownloadState* d = &app->s.download;
    if(d->done) return;

    if(d->stall) {
        d->stall--;
        return;
    }
    d->permille += rand() % 10;
    if(rand() % 40 == 0) d->stall = 4 + rand() % 16; // petit blocage pour le suspense
    int32_t speed = (int32_t)d->speed + rand() % 21 - 10;
    if(speed < 60) speed = 60;
    if(speed > 180) speed = 180;
    d->speed = (uint16_t)speed;

    if(d->permille >= 1000) {
        d->permille = 1000;
        d->done = true;
        app->ticks = 0;
        hh_led(app, HhLedGreen);
        hh_beep(app, 1568.0f, 300);
    }
}

static void download_draw(Canvas* canvas, App* app) {
    DownloadState* d = &app->s.download;
    const char* file = download_files[d->file];
    char buf[32];

    hh_fg(canvas, app);

    if(d->done) {
        if((app->ticks / 8) % 2 == 0) {
            canvas_draw_box(canvas, 0, 0, HH_W, HH_H);
            hh_bg(canvas, app);
        } else {
            canvas_draw_frame(canvas, 0, 0, HH_W, HH_H);
        }
        hh_big_center(canvas, 14, "COMPLETE", 2);
        canvas_set_font(canvas, FontKeyboard);
        canvas_draw_str_aligned(canvas, 64, 48, AlignCenter, AlignBottom, file);
        return;
    }

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "DOWNLOADING");

    canvas_set_font(canvas, FontKeyboard);
    canvas_draw_str(canvas, 2, 22, file);

    canvas_draw_frame(canvas, 2, 26, 124, 14);
    hh_box(canvas, 4, 28, d->permille * 120 / 1000, 10);

    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%d%%", (int)(d->permille / 10));
    canvas_draw_str(canvas, 2, 52, buf);

    uint16_t speed = d->stall ? 0 : d->speed;
    snprintf(buf, sizeof(buf), "%d.%d MB/s", (int)(speed / 10), (int)(speed % 10));
    canvas_draw_str_aligned(canvas, 126, 52, AlignRight, AlignBottom, buf);

    canvas_set_font(canvas, FontSecondary);
    snprintf(
        buf,
        sizeof(buf),
        "%d / %d MB",
        (int)((uint32_t)d->permille * DOWNLOAD_TOTAL_MB / 1000),
        DOWNLOAD_TOTAL_MB);
    canvas_draw_str(canvas, 2, 63, buf);
    snprintf(buf, sizeof(buf), "ETA 00:%02d", (int)((1000 - d->permille) / 90));
    canvas_draw_str_aligned(canvas, 126, 63, AlignRight, AlignBottom, buf);
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void props_enter(App* app) {
    switch(app->mode) {
    case ModeTerminal:
        terminal_enter(app);
        break;
    case ModeGranted:
    case ModeDenied:
        access_enter(app);
        break;
    case ModeCountdown:
        countdown_enter(app);
        break;
    case ModeDownload:
        download_enter(app);
        break;
    default:
        break;
    }
}

void props_tick(App* app) {
    switch(app->mode) {
    case ModeTerminal:
        terminal_tick(app);
        break;
    case ModeGranted:
    case ModeDenied:
        access_tick(app);
        break;
    case ModeCountdown:
        countdown_tick(app);
        break;
    case ModeDownload:
        download_tick(app);
        break;
    default:
        break;
    }
}

void props_draw(Canvas* canvas, App* app) {
    switch(app->mode) {
    case ModeTerminal:
        terminal_draw(canvas, app);
        break;
    case ModeGranted:
    case ModeDenied:
        access_draw(canvas, app);
        break;
    case ModeCountdown:
        countdown_draw(canvas, app);
        break;
    case ModeDownload:
        download_draw(canvas, app);
        break;
    default:
        break;
    }
}

void props_input(App* app, InputKey key, InputType type) {
    switch(app->mode) {
    case ModeTerminal:
        terminal_input(app, key, type);
        break;
    case ModeCountdown:
        countdown_input(app, key, type);
        break;
    case ModeGranted:
    case ModeDenied:
    case ModeDownload:
        // OK : rejouer la sequence depuis le debut
        if(key == InputKeyOk && type == InputTypeShort) {
            Mode mode = app->mode;
            hh_beep_stop(app);
            hh_led(app, HhLedOff);
            memset(&app->s, 0, sizeof(app->s));
            app->ticks = 0;
            app->mode = mode;
            props_enter(app);
        }
        break;
    default:
        break;
    }
}

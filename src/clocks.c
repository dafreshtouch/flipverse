/*
 * Flippywood - src/clocks.c
 * Utilise par : Chronoflip
 *
 * Horloges et outils : binaire, Nixie, palettes, analogique, chronometre, Pomodoro,
 * calendrier. La lune et le soleil sont dans sky.c.
 * Retour revient au menu ; le chronometre et le Pomodoro continuent de tourner
 * en arriere-plan, et le Pomodoro sonne meme depuis un autre ecran.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include <math.h>

static const char* const weekday_names[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
static const char* const month_names[12] = {
    "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
    "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER",
};

/* =====================================================================
 * Horloge a tubes Nixie
 * ===================================================================== */

static void nixie_tube(Canvas* canvas, int32_t x, uint8_t digit) {
    char str[2] = {(char)('0' + digit), 0};
    canvas_draw_rframe(canvas, x, 6, 18, 38, 5); // verre
    canvas_draw_line(canvas, x + 8, 4, x + 9, 4); // queusot
    canvas_draw_line(canvas, x + 8, 5, x + 9, 5);
    canvas_draw_box(canvas, x + 1, 44, 16, 4); // culot
    canvas_draw_line(canvas, x + 4, 48, x + 4, 51); // broches
    canvas_draw_line(canvas, x + 9, 48, x + 9, 51);
    canvas_draw_line(canvas, x + 13, 48, x + 13, 51);
    canvas_draw_str(canvas, x + 3, 33, str);
}

static void nixie_draw(Canvas* canvas, App* app) {
    uint8_t hour, minute, second, month, day;
    uint16_t year;
    char date[24];
    hh_clock(&hour, &minute, &second, &year, &month, &day);

    hh_fg(canvas, app);
    canvas_set_font(canvas, FontBigNumbers);
    nixie_tube(canvas, 2, hour / 10);
    nixie_tube(canvas, 21, hour % 10);
    nixie_tube(canvas, 46, minute / 10);
    nixie_tube(canvas, 65, minute % 10);
    nixie_tube(canvas, 90, second / 10);
    nixie_tube(canvas, 109, second % 10);

    // Deux-points : ils battent la seconde
    if(second % 2 == 0) {
        canvas_draw_box(canvas, 41, 18, 3, 3);
        canvas_draw_box(canvas, 41, 30, 3, 3);
        canvas_draw_box(canvas, 85, 18, 3, 3);
        canvas_draw_box(canvas, 85, 30, 3, 3);
    }

    snprintf(date, sizeof(date), "%02u.%02u.%04u", (unsigned)day, (unsigned)month, (unsigned)year);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, date);
}

/* =====================================================================
 * Horloge binaire multi-fuseaux
 * Gauche / Droite : changer de ville
 * OK              : vue une ville (H, M, S) / vue monde (4 villes, H et M)
 * ===================================================================== */

#define WORLD_ROWS 4

static void binary_bit(Canvas* canvas, int32_t x, int32_t y, uint8_t radius, bool on) {
    if(on) {
        canvas_draw_disc(canvas, x, y, radius);
    } else {
        canvas_draw_circle(canvas, x, y, radius);
    }
}

static void binary_zone_time(App* app, uint8_t zone, ZoneTime* time, uint8_t* second) {
    uint8_t hour, minute, month, day;
    uint16_t year;
    hh_clock(&hour, &minute, second, &year, &month, &day);
    zone_convert(app->zone_home, zone, year, month, day, hour, minute, time);
}

// Une ville : heures, minutes, secondes
static void binary_draw_single(Canvas* canvas, App* app) {
    static const char* const weights[6] = {"32", "16", "8", "4", "2", "1"};
    static const char* const labels[3] = {"H", "M", "S"};
    const Zone* zone = zone_get(app->zone_sel);
    ZoneTime time;
    uint8_t value[3];
    char info[40];
    char utc[12];

    binary_zone_time(app, app->zone_sel, &time, &value[2]);
    value[0] = time.hour;
    value[1] = time.minute;

    hh_fg(canvas, app);
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t bit = 0; bit < 6; bit++) {
        canvas_draw_str_aligned(canvas, 34 + bit * 17, 8, AlignCenter, AlignBottom, weights[bit]);
    }
    canvas_set_font(canvas, FontPrimary);
    for(uint8_t row = 0; row < 3; row++) {
        int32_t y = 18 + row * 13;
        canvas_draw_str(canvas, 6, y + 4, labels[row]);
        for(uint8_t bit = 0; bit < 6; bit++) {
            binary_bit(canvas, 34 + bit * 17, y, 5, value[row] & (0x20 >> bit));
        }
    }

    // Ligne du bas : < Ville  UTC+9  +1d >
    int32_t abs_min = time.offset_min < 0 ? -time.offset_min : time.offset_min;
    if(abs_min % 60) {
        snprintf(
            utc,
            sizeof(utc),
            "%c%d:%02d",
            time.offset_min < 0 ? '-' : '+',
            (int)(abs_min / 60),
            (int)(abs_min % 60));
    } else {
        snprintf(utc, sizeof(utc), "%c%d", time.offset_min < 0 ? '-' : '+', (int)(abs_min / 60));
    }
    snprintf(
        info,
        sizeof(info),
        "%s  UTC%s%s",
        zone->name,
        utc,
        time.day_delta > 0 ? "  +1d" : (time.day_delta < 0 ? "  -1d" : ""));
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 1, 63, "<");
    canvas_draw_str_aligned(canvas, 127, 63, AlignRight, AlignBottom, ">");
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, info);
}

// Vue monde : 4 villes d'un coup, heures (5 bits) et minutes (6 bits)
static void binary_draw_world(Canvas* canvas, App* app) {
    uint8_t second = 0;

    hh_fg(canvas, app);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 49, 8, AlignCenter, AlignBottom, "HOURS");
    canvas_draw_str_aligned(canvas, 102, 8, AlignCenter, AlignBottom, "MINUTES");

    for(uint8_t row = 0; row < WORLD_ROWS; row++) {
        uint8_t index = (app->zone_sel + row) % ZONE_COUNT;
        const Zone* zone = zone_get(index);
        ZoneTime time;
        char label[8];
        int32_t y = 17 + row * 13;

        binary_zone_time(app, index, &time, &second);
        snprintf(
            label,
            sizeof(label),
            "%s%s",
            zone->code,
            time.day_delta > 0 ? "+" : (time.day_delta < 0 ? "-" : ""));
        canvas_draw_str(canvas, 1, y + 4, label);

        for(uint8_t bit = 0; bit < 5; bit++) {
            binary_bit(canvas, 31 + bit * 9, y, 3, time.hour & (0x10 >> bit));
        }
        for(uint8_t bit = 0; bit < 6; bit++) {
            binary_bit(canvas, 79 + bit * 9, y, 3, time.minute & (0x20 >> bit));
        }
        // Le separateur bat la seconde
        if(second % 2 == 0) {
            canvas_draw_dot(canvas, 73, y - 2);
            canvas_draw_dot(canvas, 73, y + 2);
        }
    }
}

static void binary_draw(Canvas* canvas, App* app) {
    if(app->world_view) {
        binary_draw_world(canvas, app);
    } else {
        binary_draw_single(canvas, app);
    }
}

static void binary_input(App* app, InputKey key, InputType type) {
    if(key == InputKeyRight) {
        app->zone_sel = (app->zone_sel + 1) % ZONE_COUNT;
    } else if(key == InputKeyLeft) {
        app->zone_sel = (app->zone_sel + ZONE_COUNT - 1) % ZONE_COUNT;
    } else if(key == InputKeyOk && type == InputTypeShort) {
        app->world_view = !app->world_view;
    }
}

/* =====================================================================
 * Horloge a palettes
 * Les chiffres basculent comme sur un vieux reveil a volets.
 * ===================================================================== */

#define FLIP_ANIM   8
#define FLIP_Y      6
#define FLIP_H      42
#define FLIP_W      56
#define FLIP_MID    (FLIP_Y + FLIP_H / 2)
#define FLIP_DIGITS (FLIP_Y + 7) // chiffres de 28 px centres sur la ligne de separation

static void flip_tick(App* app) {
    FlipState* f = &app->s.flip;
    uint8_t hour, minute, second, month, day;
    uint16_t year;
    hh_clock(&hour, &minute, &second, &year, &month, &day);

    if(f->anim_hour) f->anim_hour--;
    if(f->anim_minute) f->anim_minute--;

    if(!f->ready) {
        f->hour = hour;
        f->minute = minute;
        f->ready = true;
        return;
    }
    if(minute != f->minute) {
        f->old_minute = f->minute;
        f->minute = minute;
        f->anim_minute = FLIP_ANIM;
    }
    if(hour != f->hour) {
        f->old_hour = f->hour;
        f->hour = hour;
        f->anim_hour = FLIP_ANIM;
    }
}

static void flip_digits(Canvas* canvas, int32_t x, uint8_t value, int32_t y0, int32_t y1) {
    char str[4];
    snprintf(str, sizeof(str), "%02u", (unsigned)(value % 100));
    hh_clip(y0, y1);
    hh_big_text(canvas, x + 6, FLIP_DIGITS, str, 4);
    hh_clip_reset();
}

static void flip_panel(Canvas* canvas, App* app, int32_t x, uint8_t value, uint8_t old, uint8_t anim) {
    int32_t bottom = FLIP_Y + FLIP_H;

    hh_fg(canvas, app);
    canvas_draw_rbox(canvas, x, FLIP_Y, FLIP_W, FLIP_H, 4);
    canvas_draw_box(canvas, x - 2, FLIP_MID - 4, 2, 8); // charnieres
    canvas_draw_box(canvas, x + FLIP_W, FLIP_MID - 4, 2, 8);

    hh_bg(canvas, app);
    if(!anim) {
        flip_digits(canvas, x, value, FLIP_Y, bottom);
    } else {
        int32_t p = FLIP_ANIM - anim; // 0..7
        if(p < 4) {
            // Le volet du haut tombe : le nouveau chiffre apparait au-dessus
            int32_t wipe = FLIP_Y + (FLIP_MID - FLIP_Y) * (p + 1) / 4;
            flip_digits(canvas, x, value, FLIP_Y, wipe);
            flip_digits(canvas, x, old, wipe, FLIP_MID);
            flip_digits(canvas, x, old, FLIP_MID, bottom);
            canvas_draw_line(canvas, x + 1, wipe, x + FLIP_W - 2, wipe);
        } else {
            // Le volet recouvre le bas
            int32_t wipe = FLIP_MID + (bottom - FLIP_MID) * (p - 3) / 4;
            flip_digits(canvas, x, value, FLIP_Y, wipe);
            flip_digits(canvas, x, old, wipe, bottom);
            canvas_draw_line(canvas, x + 1, wipe, x + FLIP_W - 2, wipe);
        }
    }
    canvas_draw_line(canvas, x, FLIP_MID, x + FLIP_W - 1, FLIP_MID); // separation des volets
}

static void flip_draw(Canvas* canvas, App* app) {
    FlipState* f = &app->s.flip;
    uint8_t hour, minute, second, month, day;
    uint16_t year;
    char date[24];
    hh_clock(&hour, &minute, &second, &year, &month, &day);
    if(!f->ready) {
        f->hour = hour;
        f->minute = minute;
    }

    flip_panel(canvas, app, 4, f->hour, f->old_hour, f->anim_hour);
    flip_panel(canvas, app, 68, f->minute, f->old_minute, f->anim_minute);

    // Secondes : une barre qui se remplit sous les volets
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 4, 51, (size_t)(second * 120 / 59), 2);

    int32_t days = cal_days(year, month, day);
    snprintf(
        date,
        sizeof(date),
        "%s %02u.%02u.%04u",
        weekday_names[cal_weekday(days)],
        (unsigned)day,
        (unsigned)month,
        (unsigned)year);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom, date);
}

/* =====================================================================
 * Horloge analogique
 * ===================================================================== */

#define ANALOG_X 31
#define ANALOG_Y 32
#define ANALOG_R 29

static void analog_hand(Canvas* canvas, uint8_t angle, int32_t length, bool thick) {
    int32_t x = ANALOG_X + hh_sin(angle) * length / 127;
    int32_t y = ANALOG_Y - hh_cos(angle) * length / 127;
    canvas_draw_line(canvas, ANALOG_X, ANALOG_Y, x, y);
    if(thick) {
        canvas_draw_line(canvas, ANALOG_X + 1, ANALOG_Y, x + 1, y);
        canvas_draw_line(canvas, ANALOG_X, ANALOG_Y + 1, x, y + 1);
    }
}

static void analog_draw(Canvas* canvas, App* app) {
    uint8_t hour, minute, second, month, day;
    uint16_t year;
    char buf[24];
    hh_clock(&hour, &minute, &second, &year, &month, &day);

    hh_fg(canvas, app);
    canvas_draw_circle(canvas, ANALOG_X, ANALOG_Y, ANALOG_R);
    for(uint8_t i = 0; i < 12; i++) {
        uint8_t angle = (uint8_t)(i * 256 / 12);
        int32_t inner = (i % 3 == 0) ? ANALOG_R - 6 : ANALOG_R - 3;
        canvas_draw_line(
            canvas,
            ANALOG_X + hh_sin(angle) * inner / 127,
            ANALOG_Y - hh_cos(angle) * inner / 127,
            ANALOG_X + hh_sin(angle) * (ANALOG_R - 1) / 127,
            ANALOG_Y - hh_cos(angle) * (ANALOG_R - 1) / 127);
    }

    uint32_t minute_of_hour = minute * 60 + second;
    uint32_t minute_of_half_day = (hour % 12) * 60 + minute;
    analog_hand(canvas, (uint8_t)(minute_of_half_day * 256 / 720), 15, true);
    analog_hand(canvas, (uint8_t)(minute_of_hour * 256 / 3600), 23, true);
    analog_hand(canvas, (uint8_t)(second * 256 / 60), 26, false);
    canvas_draw_disc(canvas, ANALOG_X, ANALOG_Y, 2);

    // Partie numerique a droite
    snprintf(buf, sizeof(buf), "%02u:%02u", (unsigned)hour, (unsigned)minute);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 96, 30, AlignCenter, AlignBottom, buf);

    int32_t days = cal_days(year, month, day);
    snprintf(buf, sizeof(buf), "%s %02u.%02u", weekday_names[cal_weekday(days)], (unsigned)day, (unsigned)month);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 96, 44, AlignCenter, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 96, 56, AlignCenter, AlignBottom, zone_get(app->zone_home)->name);
}

/* =====================================================================
 * Chronometre
 * OK : marche / arret ; Bas : tour (en marche) ou remise a zero (a l'arret)
 * ===================================================================== */

static uint32_t sw_elapsed(const App* app) {
    return app->sw_accum_ms + (app->sw_running ? furi_get_tick() - app->sw_start : 0);
}

static void sw_format(char* out, size_t size, uint32_t ms) {
    uint32_t cs = (ms / 10) % 100;
    uint32_t s = (ms / 1000) % 60;
    uint32_t m = (ms / 60000) % 60;
    uint32_t h = ms / 3600000;
    if(h) {
        snprintf(out, size, "%lu:%02lu:%02lu", (unsigned long)h, (unsigned long)m, (unsigned long)s);
    } else {
        snprintf(out, size, "%02lu:%02lu.%02lu", (unsigned long)m, (unsigned long)s, (unsigned long)cs);
    }
}

static void stopwatch_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort) return;
    uint32_t now = furi_get_tick();

    if(key == InputKeyOk) {
        if(app->sw_running) {
            app->sw_accum_ms += now - app->sw_start;
            app->sw_running = false;
        } else {
            app->sw_start = now;
            app->sw_running = true;
        }
        hh_beep(app, 2093.0f, 30);
    } else if(key == InputKeyDown) {
        if(app->sw_running) {
            uint32_t elapsed = sw_elapsed(app);
            memmove(&app->sw_laps[1], &app->sw_laps[0], 2 * sizeof(uint32_t));
            app->sw_laps[0] = elapsed - app->sw_lap_start_ms;
            app->sw_lap_start_ms = elapsed;
            app->sw_lap_count++;
            hh_beep(app, 1568.0f, 30);
        } else {
            app->sw_accum_ms = 0;
            app->sw_lap_start_ms = 0;
            app->sw_lap_count = 0;
            memset(app->sw_laps, 0, sizeof(app->sw_laps));
        }
    }
}

static void stopwatch_draw(Canvas* canvas, App* app) {
    uint32_t elapsed = sw_elapsed(app);
    char buf[24];
    char main_part[16];

    hh_fg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "STOPWATCH");
    canvas_set_font(canvas, FontSecondary);
    if(app->sw_running) {
        if((app->ticks / 10) % 2 == 0) canvas_draw_disc(canvas, 122, 6, 3);
    } else if(elapsed) {
        canvas_draw_box(canvas, 118, 3, 3, 7); // pause
        canvas_draw_box(canvas, 123, 3, 3, 7);
    }

    // Temps principal : gros chiffres + centiemes plus petits
    sw_format(buf, sizeof(buf), elapsed);
    char* dot = strchr(buf, '.');
    size_t main_len = dot ? (size_t)(dot - buf) : strlen(buf);
    memcpy(main_part, buf, main_len);
    main_part[main_len] = '\0';
    canvas_set_font(canvas, FontBigNumbers);
    int32_t main_w = canvas_string_width(canvas, main_part);
    canvas_set_font(canvas, FontPrimary);
    int32_t frac_w = dot ? canvas_string_width(canvas, dot) : 0;
    int32_t x = (HH_W - main_w - frac_w - 1) / 2;
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str(canvas, x, 33, main_part);
    if(dot) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, x + main_w + 1, 33, dot);
    }

    // Derniers tours
    canvas_set_font(canvas, FontSecondary);
    if(app->sw_lap_count == 0) {
        canvas_draw_str_aligned(canvas, 64, 52, AlignCenter, AlignBottom, "OK: start/stop");
        canvas_draw_str_aligned(canvas, 64, 62, AlignCenter, AlignBottom, "Down: lap / reset");
        return;
    }
    for(uint8_t i = 0; i < 2 && i < app->sw_lap_count; i++) {
        char lap[24];
        int32_t y = 50 + i * 10;
        sw_format(lap, sizeof(lap), app->sw_laps[i]);
        snprintf(buf, sizeof(buf), "Lap %u", (unsigned)(app->sw_lap_count - i));
        canvas_draw_str(canvas, 14, y, buf);
        canvas_draw_str_aligned(canvas, 114, y, AlignRight, AlignBottom, lap);
    }
    canvas_draw_line(canvas, 10, 41, 117, 41);
}

/* =====================================================================
 * Pomodoro : 4 sessions de concentration, pauses de 5 min, puis 15 min
 * OK : lancer / pause ; Droite : passer a la phase suivante ; Bas : tout remettre a zero
 * Avant de lancer : Haut / Bas regle la duree de concentration
 * ===================================================================== */

#define POMO_SHORT_MIN 5
#define POMO_LONG_MIN  15
#define POMO_ALERT_MS  3000

static uint32_t pomo_alert_until = 0;

static uint32_t pomo_duration_ms(const App* app, uint8_t phase) {
    uint32_t minutes = phase == 0 ? app->pomo_focus_min : (phase == 1 ? POMO_SHORT_MIN : POMO_LONG_MIN);
    return minutes * 60000;
}

static uint32_t pomo_left(const App* app) {
    if(app->pomo_running) {
        int32_t left = (int32_t)(app->pomo_end - furi_get_tick());
        return left > 0 ? (uint32_t)left : 0;
    }
    return app->pomo_started ? app->pomo_left_ms : pomo_duration_ms(app, app->pomo_phase);
}

static void pomo_next_phase(App* app, bool count) {
    if(app->pomo_phase == 0) {
        if(count) app->pomo_done++;
        app->pomo_phase = (count && app->pomo_done % 4 == 0) ? 2 : 1;
    } else {
        app->pomo_phase = 0;
    }
    app->pomo_end = furi_get_tick() + pomo_duration_ms(app, app->pomo_phase);
    app->pomo_left_ms = pomo_duration_ms(app, app->pomo_phase);
}

void clocks_background(App* app) {
    uint32_t now = furi_get_tick();

    if(app->pomo_running && (int32_t)(now - app->pomo_end) >= 0) {
        pomo_next_phase(app, true);
        // Fin de phase : signal sonore et lumineux, quel que soit l'ecran affiche
        hh_beep(app, app->pomo_phase == 0 ? 1047.0f : 1568.0f, 700);
        hh_vibro(app);
        hh_led(app, app->pomo_phase == 0 ? HhLedRed : HhLedGreen);
        pomo_alert_until = now + POMO_ALERT_MS;
    }
    if(pomo_alert_until && (int32_t)(now - pomo_alert_until) >= 0) {
        pomo_alert_until = 0;
        hh_led(app, HhLedOff);
    }
}

static void pomodoro_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    uint32_t now = furi_get_tick();

    if(!app->pomo_started) {
        if(key == InputKeyUp && app->pomo_focus_min < 90) app->pomo_focus_min += 5;
        if(key == InputKeyDown && app->pomo_focus_min > 5) app->pomo_focus_min -= 5;
    }
    if(type != InputTypeShort) return;

    if(key == InputKeyOk) {
        if(app->pomo_running) {
            app->pomo_left_ms = pomo_left(app);
            app->pomo_running = false;
        } else {
            uint32_t left = app->pomo_started ? app->pomo_left_ms : pomo_duration_ms(app, app->pomo_phase);
            app->pomo_end = now + left;
            app->pomo_running = true;
            app->pomo_started = true;
        }
    } else if(key == InputKeyRight && app->pomo_started) {
        pomo_next_phase(app, false);
    } else if(key == InputKeyDown && app->pomo_started) {
        app->pomo_phase = 0;
        app->pomo_running = false;
        app->pomo_started = false;
        app->pomo_done = 0;
    }
}

static void pomodoro_draw(Canvas* canvas, App* app) {
    static const char* const phase_names[3] = {"FOCUS", "SHORT BREAK", "LONG BREAK"};
    uint32_t left = pomo_left(app);
    uint32_t total = pomo_duration_ms(app, app->pomo_phase);
    uint32_t seconds = (left + 999) / 1000;
    char buf[24];

    // Bandeau de phase
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 12);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 3, 10, phase_names[app->pomo_phase]);
    snprintf(buf, sizeof(buf), "#%u", (unsigned)(app->pomo_done + (app->pomo_phase == 0 ? 1 : 0)));
    canvas_draw_str_aligned(canvas, 125, 10, AlignRight, AlignBottom, buf);

    hh_fg(canvas, app);
    snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)(seconds / 60), (unsigned long)(seconds % 60));
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 64, 34, AlignCenter, AlignBottom, buf);

    // Progression de la phase (avant le depart : rappel du reglage)
    if(app->pomo_started) {
        canvas_draw_frame(canvas, 8, 39, 112, 7);
        hh_box(canvas, 10, 41, (int32_t)((uint64_t)(total - left) * 108 / total), 3);
    } else {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 46, AlignCenter, AlignBottom, "Up/Down: duration");
    }

    // Les 4 sessions du cycle
    uint8_t filled = app->pomo_phase == 2 ? 4 : app->pomo_done % 4;
    for(uint8_t i = 0; i < 4; i++) {
        int32_t x = 12 + i * 10;
        if(i < filled) {
            canvas_draw_disc(canvas, x, 56, 3);
        } else {
            canvas_draw_circle(canvas, x, 56, 3);
        }
    }

    canvas_set_font(canvas, FontSecondary);
    const char* status;
    if(!app->pomo_started) {
        status = "OK: start";
    } else if(!app->pomo_running) {
        status = "PAUSED";
    } else {
        status = "Right: skip";
    }
    canvas_draw_str_aligned(canvas, 126, 60, AlignRight, AlignBottom, status);
}

/* =====================================================================
 * Calendrier du mois, avec numeros de semaine ISO
 * Gauche / Droite : mois ; Haut / Bas : annee ; OK : aujourd'hui
 * ===================================================================== */

static void calendar_draw(Canvas* canvas, App* app) {
    static const char* const heads[7] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    uint8_t hour, minute, second, today_month, today_day;
    uint16_t today_year;
    char buf[24];
    hh_clock(&hour, &minute, &second, &today_year, &today_month, &today_day);

    // Mois affiche
    int32_t index = (int32_t)today_year * 12 + (today_month - 1) + app->s.date.day_offset;
    int32_t year = index / 12;
    int32_t month = index % 12 + 1;
    int32_t first = cal_days(year, month, 1);
    int32_t count = cal_month_days(year, month);
    int32_t lead = cal_weekday(first);
    int32_t today = cal_days(today_year, today_month, today_day);

    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%s %ld", month_names[month - 1], (long)year);
    canvas_draw_str_aligned(canvas, 64, 9, AlignCenter, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 8, "<");
    canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, ">");

    hh_fg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 1, 17, "Wk");
    for(int32_t col = 0; col < 7; col++) {
        canvas_draw_str_aligned(canvas, 23 + col * 15, 17, AlignCenter, AlignBottom, heads[col]);
    }
    canvas_draw_line(canvas, 0, 18, HH_W - 1, 18);
    for(int32_t y = 19; y < HH_H; y += 2) canvas_draw_dot(canvas, 13, y);

    int32_t rows = (lead + count + 6) / 7;
    for(int32_t row = 0; row < rows; row++) {
        int32_t y = 25 + row * 7 + (rows < 6 ? 3 : 0);
        int32_t monday = first - lead + row * 7;
        snprintf(buf, sizeof(buf), "%ld", (long)cal_iso_week(monday));
        hh_fg(canvas, app);
        canvas_draw_str_aligned(canvas, 11, y, AlignRight, AlignBottom, buf);

        for(int32_t col = 0; col < 7; col++) {
            int32_t date = monday + col;
            int32_t number = date - first + 1;
            if(number < 1 || number > count) continue;
            int32_t x = 23 + col * 15;
            snprintf(buf, sizeof(buf), "%ld", (long)number);
            hh_fg(canvas, app);
            if(date == today) {
                canvas_draw_box(canvas, x - 6, y - 7, 13, 8);
                hh_bg(canvas, app);
            }
            canvas_draw_str_aligned(canvas, x, y, AlignCenter, AlignBottom, buf);
        }
    }
}

static void calendar_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    int16_t* offset = &app->s.date.day_offset;
    if(key == InputKeyRight && *offset < 1200) (*offset)++;
    if(key == InputKeyLeft && *offset > -1200) (*offset)--;
    if(key == InputKeyUp && *offset < 1188) *offset += 12;
    if(key == InputKeyDown && *offset > -1188) *offset -= 12;
    if(key == InputKeyOk) *offset = 0;
}


void clocks_enter(App* app) {
    UNUSED(app);
}

void clocks_tick(App* app) {
    if(app->mode == ModeFlip) flip_tick(app);
}

void clocks_draw(Canvas* canvas, App* app) {
    switch(app->mode) {
    case ModeBinary:
        binary_draw(canvas, app);
        break;
    case ModeNixie:
        nixie_draw(canvas, app);
        break;
    case ModeFlip:
        flip_draw(canvas, app);
        break;
    case ModeAnalog:
        analog_draw(canvas, app);
        break;
    case ModeStopwatch:
        stopwatch_draw(canvas, app);
        break;
    case ModePomodoro:
        pomodoro_draw(canvas, app);
        break;
    case ModeCalendar:
        calendar_draw(canvas, app);
        break;
    default:
        break;
    }
}

void clocks_input(App* app, InputKey key, InputType type) {
    switch(app->mode) {
    case ModeBinary:
        if(type == InputTypeShort || type == InputTypeRepeat) binary_input(app, key, type);
        break;
    case ModeStopwatch:
        stopwatch_input(app, key, type);
        break;
    case ModePomodoro:
        pomodoro_input(app, key, type);
        break;
    case ModeCalendar:
        calendar_input(app, key, type);
        break;
    default:
        break;
    }
}

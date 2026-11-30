/*
 * Flippywood - src/clocks.c
 * Utilise par : FW Space & Clock, FW Marine
 *
 * Horloges et outils.
 * Retour revient au menu ; le chronometre et le Pomodoro continuent de tourner
 * en arriere-plan, et le Pomodoro sonne meme depuis un autre ecran.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include <math.h>

#define SUN_DEG (3.14159265f / 180.0f)

static const char* const weekday_names[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
static const char* const month_names[12] = {
    "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
    "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER",
};

// Duree lisible : "12 min" ou "3h05"
static void format_duration(char* out, size_t size, int32_t minutes) {
    if(minutes < 60) {
        snprintf(out, size, "%d min", (int)minutes);
    } else {
        snprintf(out, size, "%dh%02d", (int)(minutes / 60), (int)(minutes % 60));
    }
}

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

/* =====================================================================
 * Phase de lune : aspect a ~0,1 degre pres, dates des phases a quelques minutes pres
 * Gauche / Droite : jour ; Haut / Bas : semaine ; OK : aujourd'hui
 * ===================================================================== */

#define MOON_X 31
#define MOON_Y 32
#define MOON_R 27

// Elongation Lune-Soleil en degres (0 = nouvelle lune, 180 = pleine lune), avec les
// principaux termes correctifs (Meeus, chap. 48) : precision de l'ordre du dixieme de degre.
static float moon_elongation(int32_t utc) {
    int32_t j2000 = cal_days(2000, 1, 1) * 1440 + 720; // 01.01.2000 12:00 UTC
    float days = (float)(utc - j2000) / 1440.0f;
    float d = fmodf(297.8502f + 12.19074912f * days, 360.0f) * SUN_DEG; // elongation moyenne
    float m = fmodf(357.5291f + 0.98560028f * days, 360.0f) * SUN_DEG; // anomalie du Soleil
    float mp = fmodf(134.9634f + 13.06499295f * days, 360.0f) * SUN_DEG; // anomalie de la Lune
    float phase_angle = 180.0f - d / SUN_DEG - 6.289f * sinf(mp) + 2.100f * sinf(m) -
                        1.274f * sinf(2 * d - mp) - 0.658f * sinf(2 * d) - 0.214f * sinf(2 * mp) -
                        0.110f * sinf(d);
    float elongation = fmodf(180.0f - phase_angle, 360.0f);
    return elongation < 0 ? elongation + 360.0f : elongation;
}

// Prochain (ou precedent) instant ou l'elongation vaut `target` : quelques iterations de Newton
static int32_t moon_find(int32_t utc, float target, bool forward) {
    const float rate = 12.19075f / 1440.0f; // degres par minute, en moyenne
    float gap = fmodf(target - moon_elongation(utc) + 720.0f, 360.0f);
    if(!forward) gap -= 360.0f;
    int32_t guess = utc + (int32_t)(gap / rate);
    for(uint8_t i = 0; i < 6; i++) {
        float diff = fmodf(moon_elongation(guess) - target + 540.0f, 360.0f) - 180.0f;
        guess -= (int32_t)(diff / rate);
    }
    return guess;
}

static void moon_draw(Canvas* canvas, App* app) {
    static const char* const names[8][2] = {
        {"New", "moon"},
        {"Waxing", "crescent"},
        {"First", "quarter"},
        {"Waxing", "gibbous"},
        {"Full", "moon"},
        {"Waning", "gibbous"},
        {"Last", "quarter"},
        {"Waning", "crescent"},
    };
    uint8_t second;
    char buf[24];
    int32_t utc = hh_now_utc(app, &second) + app->s.date.day_offset * 1440;

    float elongation = moon_elongation(utc);
    uint8_t angle = (uint8_t)((int32_t)(elongation * 256.0f / 360.0f) & 0xFF);
    int32_t lit = (int32_t)((1.0f - cosf(elongation * SUN_DEG)) * 50.0f + 0.5f);
    bool south = zone_get(app->zone_home)->lat < 0; // vue de l'hemisphere sud : image inversee

    // Disque : partie eclairee pleine, partie sombre legerement tramee
    hh_fg(canvas, app);
    for(int32_t dy = -MOON_R; dy <= MOON_R; dy++) {
        int32_t w = (int32_t)sqrtf((float)(MOON_R * MOON_R - dy * dy));
        int32_t edge = w * hh_cos(angle) / 127;
        int32_t from, to;
        if(angle < 128) {
            from = edge; // croissante : eclairee a droite
            to = w;
        } else {
            from = -w; // decroissante : eclairee a gauche
            to = -edge;
        }
        if(south) {
            int32_t tmp = -to;
            to = -from;
            from = tmp;
        }
        for(int32_t dx = -w; dx <= w; dx++) {
            bool on = dx >= from && dx <= to;
            if(on || hh_bayer(dx, dy) < 24) canvas_draw_dot(canvas, MOON_X + dx, MOON_Y + dy);
        }
    }
    canvas_draw_circle(canvas, MOON_X, MOON_Y, MOON_R);

    // Infos a droite
    int32_t x = 66;
    canvas_set_font(canvas, FontSecondary);
    if(app->s.date.day_offset == 0) {
        canvas_draw_str(canvas, x, 8, "Today");
    } else {
        int32_t days, y, m, d;
        days = (utc + zone_offset_at(app->zone_home, utc)) / 1440;
        cal_date(days, &y, &m, &d);
        snprintf(buf, sizeof(buf), "%s %02ld.%02ld", weekday_names[cal_weekday(days)], (long)d, (long)m);
        canvas_draw_str(canvas, x, 8, buf);
    }

    uint8_t phase = (uint8_t)((angle + 16) / 32) % 8;
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, x, 21, names[phase][0]);
    canvas_draw_str(canvas, x, 31, names[phase][1]);

    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "Lit %ld%%", (long)lit);
    canvas_draw_str(canvas, x, 42, buf);

    // Age depuis la derniere nouvelle lune, et prochaine pleine ou nouvelle lune
    int32_t age = utc - moon_find(utc, 0.0f, false);
    snprintf(buf, sizeof(buf), "Age %ld.%ld d", (long)(age / 1440), (long)(age % 1440 / 144));
    canvas_draw_str(canvas, x, 51, buf);

    int32_t to_full = moon_find(utc, 180.0f, true) - utc;
    int32_t to_new = moon_find(utc, 0.0f, true) - utc;
    bool full_next = to_full < to_new;
    int32_t left = full_next ? to_full : to_new;
    if(left < 1440) {
        format_duration(buf, sizeof(buf), left);
        char line[32];
        snprintf(line, sizeof(line), "%s in %s", full_next ? "Full" : "New", buf);
        canvas_draw_str(canvas, x, 60, line);
    } else {
        snprintf(buf, sizeof(buf), "%s in %ld d", full_next ? "Full" : "New", (long)((left + 720) / 1440));
        canvas_draw_str(canvas, x, 60, buf);
    }
}

static void date_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    int16_t* offset = &app->s.date.day_offset;
    if(key == InputKeyRight && *offset < 3650) (*offset)++;
    if(key == InputKeyLeft && *offset > -3650) (*offset)--;
    if(key == InputKeyUp && *offset < 3643) *offset += 7;
    if(key == InputKeyDown && *offset > -3643) *offset -= 7;
    if(key == InputKeyOk) *offset = 0;
}

/* =====================================================================
 * Soleil : lever, coucher, golden hour et heure bleue
 * Gauche / Droite : jour ; Haut / Bas : ville ; OK : aujourd'hui, ville d'origine
 *
 * Golden hour : soleil entre -4 et +6 degres ; heure bleue : entre -6 et -4.
 * Calcul : equation du lever de soleil (precision de l'ordre de la minute).
 * ===================================================================== */


typedef struct {
    int32_t noon_utc; // 12:00 UTC du jour etudie, en minutes depuis 1970
    float transit; // midi solaire, en jours apres noon_utc
    float sin_lat, cos_lat, sin_dec, cos_dec;
} SunDay;

typedef struct {
    int32_t blue_am, golden_am, rise, golden_am_end, noon;
    int32_t golden_pm, set, golden_pm_end, blue_pm_end;
    bool ok_blue, ok_golden, ok_rise;
} SunTimes;

static void sun_day(SunDay* sd, const Zone* zone, int32_t days) {
    float lat = zone->lat / 100.0f;
    float lon = zone->lon / 100.0f;
    int32_t n = days - cal_days(2000, 1, 1);

    float jstar = (float)n - lon / 360.0f;
    float m = fmodf(357.5291f + 0.98560028f * jstar, 360.0f);
    float c = 1.9148f * sinf(m * SUN_DEG) + 0.02f * sinf(2 * m * SUN_DEG) + 0.0003f * sinf(3 * m * SUN_DEG);
    float lambda = fmodf(m + c + 180.0f + 102.9372f, 360.0f);
    float sin_dec = sinf(lambda * SUN_DEG) * sinf(23.4397f * SUN_DEG);

    sd->noon_utc = days * 1440 + 720;
    sd->transit = -lon / 360.0f + 0.0053f * sinf(m * SUN_DEG) - 0.0069f * sinf(2 * lambda * SUN_DEG);
    sd->sin_lat = sinf(lat * SUN_DEG);
    sd->cos_lat = cosf(lat * SUN_DEG);
    sd->sin_dec = sin_dec;
    sd->cos_dec = sqrtf(1.0f - sin_dec * sin_dec);
}

// Heure UTC (minutes depuis 1970) ou le soleil passe a la hauteur `elevation`
static bool sun_event(const SunDay* sd, float elevation, bool rising, int32_t* out) {
    float cos_h = (sinf(elevation * SUN_DEG) - sd->sin_lat * sd->sin_dec) / (sd->cos_lat * sd->cos_dec);
    if(cos_h < -1.0f || cos_h > 1.0f) return false;
    float hour_angle = acosf(cos_h) / SUN_DEG / 360.0f; // en jours
    float when = sd->transit + (rising ? -hour_angle : hour_angle);
    *out = sd->noon_utc + (int32_t)floorf(when * 1440.0f + 0.5f);
    return true;
}

static void sun_times(SunTimes* t, const Zone* zone, int32_t days) {
    SunDay sd;
    sun_day(&sd, zone, days);
    t->noon = sd.noon_utc + (int32_t)floorf(sd.transit * 1440.0f + 0.5f);
    t->ok_rise = sun_event(&sd, -0.833f, true, &t->rise) & sun_event(&sd, -0.833f, false, &t->set);
    t->ok_golden = sun_event(&sd, -4.0f, true, &t->golden_am) & sun_event(&sd, 6.0f, true, &t->golden_am_end) &
                   sun_event(&sd, 6.0f, false, &t->golden_pm) & sun_event(&sd, -4.0f, false, &t->golden_pm_end);
    t->ok_blue = sun_event(&sd, -6.0f, true, &t->blue_am) & sun_event(&sd, -6.0f, false, &t->blue_pm_end);
}

// Heure locale de la ville, sans zero inutile : "7:58", "16:41"
static void sun_hm(char* out, size_t size, uint8_t zone, int32_t utc, bool ok) {
    if(!ok) {
        snprintf(out, size, "--:--");
        return;
    }
    int32_t local = utc + zone_offset_at(zone, utc);
    int32_t minute_of_day = ((local % 1440) + 1440) % 1440;
    snprintf(out, size, "%ld:%02ld", (long)(minute_of_day / 60), (long)(minute_of_day % 60));
}

// Plage horaire "debut - fin", avec un tiret dessine (plus etroit que le caractere)
static void sun_range(Canvas* canvas, int32_t x, int32_t y, bool right, uint8_t zone, int32_t from, int32_t to, bool ok) {
    char a[8], b[8];
    sun_hm(a, sizeof(a), zone, from, ok);
    sun_hm(b, sizeof(b), zone, to, ok);
    int32_t wa = canvas_string_width(canvas, a);
    int32_t wb = canvas_string_width(canvas, b);
    if(right) x -= wa + 5 + wb;
    canvas_draw_str(canvas, x, y, a);
    canvas_draw_line(canvas, x + wa + 1, y - 3, x + wa + 3, y - 3);
    canvas_draw_str(canvas, x + wa + 5, y, b);
}

static void sun_enter(App* app) {
    app->s.date.zone = app->zone_home;
}

static void sun_status(char* out, size_t size, const SunTimes* t, const Zone* zone, int32_t days, int32_t now) {
    char dur[20];
    if(!t->ok_golden) {
        snprintf(out, size, "No golden hour today");
        return;
    }
    if(now >= t->golden_am && now < t->golden_am_end) {
        format_duration(dur, sizeof(dur), t->golden_am_end - now);
        snprintf(out, size, "GOLDEN HOUR  %s left", dur);
    } else if(now >= t->golden_pm && now < t->golden_pm_end) {
        format_duration(dur, sizeof(dur), t->golden_pm_end - now);
        snprintf(out, size, "GOLDEN HOUR  %s left", dur);
    } else if(t->ok_blue && now >= t->blue_am && now < t->golden_am) {
        format_duration(dur, sizeof(dur), t->golden_am - now);
        snprintf(out, size, "BLUE HOUR  %s left", dur);
    } else if(t->ok_blue && now >= t->golden_pm_end && now < t->blue_pm_end) {
        format_duration(dur, sizeof(dur), t->blue_pm_end - now);
        snprintf(out, size, "BLUE HOUR  %s left", dur);
    } else {
        int32_t next;
        if(now < t->golden_am) {
            next = t->golden_am;
        } else if(now < t->golden_pm) {
            next = t->golden_pm;
        } else {
            SunTimes tomorrow;
            sun_times(&tomorrow, zone, days + 1);
            next = tomorrow.golden_am;
        }
        format_duration(dur, sizeof(dur), next - now);
        snprintf(out, size, "Golden hour in %s", dur);
    }
}

static void sun_draw(Canvas* canvas, App* app) {
    uint8_t zone_index = app->s.date.zone;
    const Zone* zone = zone_get(zone_index);
    uint8_t second;
    char buf[40], a[8], b[8];

    // Jour etudie : date locale de la ville, decalee de day_offset
    int32_t now = hh_now_utc(app, &second);
    int32_t local_now = now + zone_offset_at(zone_index, now);
    int32_t days = (local_now >= 0 ? local_now / 1440 : (local_now - 1439) / 1440) + app->s.date.day_offset;
    int32_t year, month, day;
    cal_date(days, &year, &month, &day);

    SunTimes t;
    sun_times(&t, zone, days);

    // Bandeau : ville et date
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 8, zone->name);
    snprintf(buf, sizeof(buf), "%s %02ld.%02ld", weekday_names[cal_weekday(days)], (long)day, (long)month);
    canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, buf);

    hh_fg(canvas, app);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 22, 18, "Morning");
    canvas_draw_str_aligned(canvas, 126, 18, AlignRight, AlignBottom, "Evening");
    canvas_draw_line(canvas, 0, 19, HH_W - 1, 19);

    canvas_draw_str(canvas, 2, 28, "Sun");
    sun_hm(a, sizeof(a), zone_index, t.rise, t.ok_rise);
    canvas_draw_str(canvas, 22, 28, a);
    sun_hm(b, sizeof(b), zone_index, t.set, t.ok_rise);
    canvas_draw_str_aligned(canvas, 126, 28, AlignRight, AlignBottom, b);

    canvas_draw_str(canvas, 2, 38, "Gold");
    sun_range(canvas, 22, 38, false, zone_index, t.golden_am, t.golden_am_end, t.ok_golden);
    sun_range(canvas, 126, 38, true, zone_index, t.golden_pm, t.golden_pm_end, t.ok_golden);

    canvas_draw_str(canvas, 2, 48, "Blue");
    sun_range(canvas, 22, 48, false, zone_index, t.blue_am, t.golden_am, t.ok_blue);
    sun_range(canvas, 126, 48, true, zone_index, t.golden_pm_end, t.blue_pm_end, t.ok_blue);

    // Ligne du bas : etat en direct (aujourd'hui) ou midi solaire et duree du jour
    canvas_draw_box(canvas, 0, 53, HH_W, 11);
    hh_bg(canvas, app);
    if(app->s.date.day_offset == 0) {
        sun_status(buf, sizeof(buf), &t, zone, days, now);
    } else if(t.ok_rise) {
        int32_t length = t.set - t.rise;
        sun_hm(a, sizeof(a), zone_index, t.noon, true);
        snprintf(buf, sizeof(buf), "Noon %s   Day %ldh%02ld", a, (long)(length / 60), (long)(length % 60));
    } else {
        snprintf(buf, sizeof(buf), "Polar day / night");
    }
    canvas_draw_str_aligned(canvas, 64, 62, AlignCenter, AlignBottom, buf);
}

static void sun_input(App* app, InputKey key, InputType type) {
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    DateViewState* s = &app->s.date;
    if(key == InputKeyRight && s->day_offset < 3650) s->day_offset++;
    if(key == InputKeyLeft && s->day_offset > -3650) s->day_offset--;
    if(key == InputKeyUp) s->zone = (s->zone + ZONE_COUNT - 1) % ZONE_COUNT;
    if(key == InputKeyDown) s->zone = (s->zone + 1) % ZONE_COUNT;
    if(key == InputKeyOk && type == InputTypeShort) {
        s->day_offset = 0;
        s->zone = app->zone_home;
    }
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void clocks_enter(App* app) {
    if(app->mode == ModeSun) sun_enter(app);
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
    case ModeMoon:
        moon_draw(canvas, app);
        break;
    case ModeSun:
        sun_draw(canvas, app);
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
    case ModeMoon:
        date_input(app, key, type);
        break;
    case ModeSun:
        sun_input(app, key, type);
        break;
    default:
        break;
    }
}

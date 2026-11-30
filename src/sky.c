/*
 * Flippywood - src/sky.c
 * Utilise par : Flippywood, Space Shuttle, Marlin, Chronoflip
 *
 * Lune et soleil, partages par plusieurs apps :
 * - Moon phase : aspect, phase, eclairement, age, prochaine pleine ou nouvelle lune ;
 * - Sun & golden hour : lever, coucher, golden hour et heure bleue pour les 12 villes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include <math.h>

#define SUN_DEG (3.14159265f / 180.0f)

static const char* const weekday_names[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

// Duree lisible : "12 min" ou "3h05"
static void format_duration(char* out, size_t size, int32_t minutes) {
    if(minutes < 60) {
        snprintf(out, size, "%d min", (int)minutes);
    } else {
        snprintf(out, size, "%dh%02d", (int)(minutes / 60), (int)(minutes % 60));
    }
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

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void sky_enter(App* app) {
    if(app->mode == ModeSun) sun_enter(app);
}

void sky_tick(App* app) {
    UNUSED(app);
}

void sky_draw(Canvas* canvas, App* app) {
    if(app->mode == ModeMoon) {
        moon_draw(canvas, app);
    } else {
        sun_draw(canvas, app);
    }
}

void sky_input(App* app, InputKey key, InputType type) {
    if(app->mode == ModeMoon) {
        date_input(app, key, type);
    } else {
        sun_input(app, key, type);
    }
}

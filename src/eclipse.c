/*
 * Flipverse - src/eclipse.c
 * Utilise par : Space Shuttle
 *
 * Deux ecrans sur les calculs de moon.c :
 * - Eclipses : les 16 prochaines eclipses de Soleil et de Lune, cherchees lunaison par lunaison
 *   (une syzygie par tick), avec ce qu'on en voit depuis la Home zone. OK : la fiche, avec le
 *   Soleil et la Lune au maximum (solaire) ou la Lune dans l'ombre de la Terre (lunaire).
 * - Moon tracker : lever, passage au sud et coucher de la Lune vus de la Home zone, courbe de
 *   sa hauteur sur la journee, distance, perigee, apogee et pleine lune suivantes.
 * Les heures sont celles de la Home zone.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

#define DAY_S       86400
#define HALF_MONTH  1275721 // demi-lunaison, secondes
#define RISE_ALT    (-0.833f) // centre de la Lune au lever : refraction 34' + demi-diametre
#define DEG_TO_RAD  (3.14159265f / 180.0f)

static const char* const type_names[] = {"-", "Penumbral", "Partial", "Annular", "Total", "Hybrid"};
static const char* const wd_short[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

static float wrap_deg180(float deg) {
    deg = fmodf(deg + 180.0f, 360.0f);
    return (deg < 0.0f ? deg + 360.0f : deg) - 180.0f;
}

/* ---------- Temps et lieu ---------- */

static int32_t now_unix(const App* app) {
    uint8_t second;
    int32_t minutes = hh_now_utc(app, &second);
    return minutes * 60 + second;
}

static int32_t local_min(const App* app, int32_t unix_s) {
    int32_t m = unix_s / 60;
    return m + zone_offset_at(app->zone_home, m);
}

static void fmt_hm(char* out, size_t size, const App* app, int32_t unix_s) {
    int32_t m = local_min(app, unix_s);
    int32_t mod = ((m % 1440) + 1440) % 1440;
    snprintf(out, size, "%02ld:%02ld", (long)(mod / 60), (long)(mod % 60));
}

static void fmt_date(char* out, size_t size, const App* app, int32_t unix_s, bool weekday) {
    int32_t days = local_min(app, unix_s) / 1440;
    int32_t y, m, d;
    cal_date(days, &y, &m, &d);
    if(weekday) {
        snprintf(out, size, "%s %02ld.%02ld", wd_short[cal_weekday(days)], (long)d, (long)m);
    } else {
        snprintf(out, size, "%02ld.%02ld.%02ld", (long)d, (long)m, (long)(y % 100));
    }
}

static void home(const App* app, float* lat, float* lon) {
    const Zone* z = zone_get(app->zone_home);
    *lat = z->lat / 100.0f;
    *lon = z->lon / 100.0f;
}

static const char* compass(float az) {
    static const char* const pts[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    return pts[(int32_t)((az + 22.5f) / 45.0f) % 8];
}

// 384400 -> "384 400"
static void fmt_km(char* out, size_t size, float km) {
    long v = lroundf(km);
    snprintf(out, size, "%ld %03ld km", v / 1000, v % 1000);
}

static float moon_alt_at(int32_t t, float lat, float lon, float* az) {
    CelBody m, mt;
    float alt, a;
    moon_position(t, &m);
    moon_topocentric(&m, t, lat, lon, &mt);
    moon_altaz(t, &mt, lat, lon, &alt, &a);
    if(az) *az = a;
    return alt;
}

// Petit soleil ou petite lune (7 x 7) devant une ligne de la liste
static void glyph(Canvas* canvas, int32_t x, int32_t y, bool sun) {
    if(sun) {
        canvas_draw_circle(canvas, x + 3, y + 3, 2);
        canvas_draw_dot(canvas, x + 3, y);
        canvas_draw_dot(canvas, x + 3, y + 6);
        canvas_draw_dot(canvas, x, y + 3);
        canvas_draw_dot(canvas, x + 6, y + 3);
    } else {
        canvas_draw_disc(canvas, x + 3, y + 3, 3);
    }
}

/* =====================================================================
 * Eclipses
 * ===================================================================== */

static void eclipse_start(App* app) {
    EclipseState* e = &app->s.eclipse;
    e->zone = app->zone_home;
    e->next = now_unix(app) - 3 * DAY_S;
    e->next_full = false;
}

static void eclipse_search(App* app) {
    EclipseState* e = &app->s.eclipse;
    if(e->done) return;
    float lat, lon;
    home(app, &lat, &lon);
    int32_t t = moon_phase_time(e->next, e->next_full ? 180.0f : 0.0f);
    Eclipse ec;
    // On garde aussi une eclipse du jour, deja commencee
    if(moon_eclipse_at(t, !e->next_full, lat, lon, &ec) && ec.t_max > now_unix(app) - DAY_S / 2) {
        e->list[e->count++] = ec;
    }
    e->next = t + HALF_MONTH;
    e->next_full = !e->next_full;
    e->checked++;
    if(e->count >= ECLIPSE_MAX || e->checked > 400) e->done = true;
}

static const char* local_summary(const Eclipse* ec, char* buf, size_t size) {
    if(ec->solar) {
        if(ec->local == EclipseLocalOutside || ec->local == EclipseLocalBelow) return "-";
        snprintf(buf, size, "%s%d%%", ec->local == EclipseLocalPartly ? "~" : "", (ec->obscuration1000 + 5) / 10);
        return buf;
    }
    return ec->local == EclipseLocalVisible ? "seen" : ec->local == EclipseLocalPartly ? "part" : "-";
}

static void draw_list(Canvas* canvas, App* app) {
    EclipseState* e = &app->s.eclipse;
    char buf[32], date[16];
    tools_header(canvas, app, "ECLIPSES", zone_get(e->zone)->name);
    if(e->count == 0) {
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignBottom, "Computing...");
        return;
    }
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < 5 && e->top + i < e->count; i++) {
        const Eclipse* ec = &e->list[e->top + i];
        int32_t y = 11 + i * 10;
        hh_fg(canvas, app);
        if(e->top + i == e->sel) {
            canvas_draw_rbox(canvas, 0, y, HH_W - 4, 10, 2);
            hh_bg(canvas, app);
        }
        glyph(canvas, 2, y + 1, ec->solar);
        fmt_date(date, sizeof(date), app, ec->t_max, false);
        canvas_draw_str(canvas, 11, y + 8, date);
        canvas_draw_str(canvas, 54, y + 8, type_names[ec->type]);
        canvas_draw_str_aligned(canvas, HH_W - 7, y + 8, AlignRight, AlignBottom, local_summary(ec, buf, sizeof(buf)));
    }
    hh_fg(canvas, app);
    // Ascenseur, et la recherche qui continue
    int32_t total = e->done ? e->count : e->count + 1;
    if(total > 5) {
        int32_t track = 52, size = track * 5 / total;
        int32_t offset = (track - size) * e->top / (total - 5);
        canvas_draw_line(canvas, HH_W - 2, 11, HH_W - 2, HH_H - 1);
        canvas_draw_box(canvas, HH_W - 3, 11 + offset, 3, size);
    }
}

// Disque plein ou cercle trame (ombre de la Terre)
static void dither_disc(Canvas* canvas, int32_t cx, int32_t cy, int32_t r) {
    for(int32_t y = -r; y <= r; y++) {
        for(int32_t x = -r; x <= r; x++) {
            if(x * x + y * y <= r * r && ((x + y) & 1) == 0) canvas_draw_dot(canvas, cx + x, cy + y);
        }
    }
}

static void draw_solar(Canvas* canvas, App* app, const Eclipse* ec) {
    char buf[48], a[32], b[12];
    float lat, lon;
    home(app, &lat, &lon);
    fmt_date(buf, sizeof(buf), app, ec->t_max, true);
    tools_header(canvas, app, "SOLAR ECLIPSE", buf);

    // Le Soleil et la Lune au maximum, vus d'ici (nord en haut, est a gauche)
    int32_t cx = 21, cy = 33, rs_px = 15;
    int32_t t = ec->local == EclipseLocalOutside ? ec->t_max : ec->local_max;
    CelBody m, s, mt, st;
    moon_position(t, &m);
    moon_sun_position(t, &s);
    moon_topocentric(&m, t, lat, lon, &mt);
    moon_topocentric(&s, t, lat, lon, &st);
    float rs = moon_semidiameter(st.dist_km, 696000.0f), rm = moon_semidiameter(mt.dist_km, 1737.4f);
    float dx = -wrap_deg180(mt.ra - st.ra) * cosf(st.dec * DEG_TO_RAD), dy = -(mt.dec - st.dec);
    float k = rs_px / rs;
    canvas_draw_disc(canvas, cx, cy, rs_px);
    int32_t mx = cx + (int32_t)lroundf(dx * k), my = cy + (int32_t)lroundf(dy * k);
    int32_t mr = (int32_t)lroundf(rm * k);
    hh_bg(canvas, app);
    canvas_draw_disc(canvas, mx, my, mr);
    hh_fg(canvas, app);
    canvas_draw_circle(canvas, mx, my, mr);

    int32_t x = 45;
    canvas_set_font(canvas, FontSecondary);
    if(ec->type == EclipsePartial) {
        snprintf(buf, sizeof(buf), "Partial %d.%02d", ec->mag1000 / 1000, (ec->mag1000 % 1000) / 10);
    } else {
        snprintf(buf, sizeof(buf), "%s", type_names[ec->type]);
    }
    canvas_draw_str(canvas, x, 19, buf);
    if(ec->local == EclipseLocalOutside) {
        canvas_draw_str(canvas, x, 28, "Not seen here");
        fmt_hm(a, sizeof(a), app, ec->t_max);
        snprintf(buf, sizeof(buf), "Max %s", a);
        canvas_draw_str(canvas, x, 37, buf);
    } else {
        fmt_hm(a, sizeof(a), app, ec->local_max);
        snprintf(buf, sizeof(buf), "Max %s", a);
        canvas_draw_str(canvas, x, 28, buf);
        if(ec->local_type == EclipseTotal || ec->local_type == EclipseAnnular) {
            snprintf(buf, sizeof(buf), "%s here!", ec->local_type == EclipseTotal ? "TOTAL" : "RING");
        } else {
            snprintf(buf, sizeof(buf), "%d%% of Sun hidden", (ec->obscuration1000 + 5) / 10);
            if(canvas_string_width(canvas, buf) > HH_W - x) snprintf(buf, sizeof(buf), "%d%% hidden", (ec->obscuration1000 + 5) / 10);
        }
        canvas_draw_str(canvas, x, 37, buf);
        fmt_hm(a, sizeof(a), app, ec->c[0]);
        fmt_hm(b, sizeof(b), app, ec->c[3]);
        snprintf(buf, sizeof(buf), "%s-%s", a, b);
        canvas_draw_str(canvas, x, 46, buf);
        if(ec->local == EclipseLocalBelow) {
            snprintf(buf, sizeof(buf), "Sun below horizon");
        } else if(ec->local == EclipseLocalPartly) {
            float alt1, az;
            CelBody s1, st1;
            moon_sun_position(ec->c[0], &s1);
            moon_topocentric(&s1, ec->c[0], lat, lon, &st1);
            moon_altaz(ec->c[0], &st1, lat, lon, &alt1, &az);
            snprintf(buf, sizeof(buf), alt1 < 0.0f ? "Sun rises during it" : "Sun sets during it");
        } else {
            snprintf(buf, sizeof(buf), "Sun %d", ec->alt_max);
        }
        canvas_draw_str(canvas, x, 55, buf);
        if(ec->local == EclipseLocalVisible) {
            int32_t mx2 = tools_degree_mark(canvas, x + canvas_string_width(canvas, buf) + 1, 55, 6);
            canvas_draw_str(canvas, mx2 + 2, 55, "up");
        }
    }
    // Ou l'eclipse est la plus forte, sur toute la largeur
    space_describe_place(a, sizeof(a), ec->where_lat / 100.0f * DEG_TO_RAD, ec->where_lon / 100.0f * DEG_TO_RAD);
    snprintf(buf, sizeof(buf), "Peak: %s", a);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 0, 57, HH_W, 7); // la Lune peut descendre jusqu'ici
    hh_fg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 0, 64, canvas_string_width(canvas, buf) <= HH_W ? buf : a);
    canvas_set_font(canvas, FontSecondary);
}

static void draw_lunar(Canvas* canvas, App* app, const Eclipse* ec) {
    char buf[48], a[32], b[12];
    float lat, lon;
    home(app, &lat, &lon);
    fmt_date(buf, sizeof(buf), app, ec->t_max, true);
    tools_header(canvas, app, "LUNAR ECLIPSE", buf);

    // L'ombre de la Terre (penombre en pointilles, ombre tramee) et la Lune au maximum
    int32_t cx = 21, cy = 33, rp_px = 19;
    CelBody m, s;
    moon_position(ec->t_max, &m);
    moon_sun_position(ec->t_max, &s);
    float pm = asinf(6378.137f / m.dist_km) / DEG_TO_RAD, ps = asinf(6378.137f / s.dist_km) / DEG_TO_RAD;
    float ss = moon_semidiameter(s.dist_km, 696000.0f), sm = moon_semidiameter(m.dist_km, 1737.4f);
    float rp = 1.01f * pm + ps + ss, ru = 1.01f * pm + ps - ss;
    float k = rp_px / rp;
    for(int32_t i = 0; i < 64; i += 2) {
        float ang = i * 3.14159265f / 32.0f;
        canvas_draw_dot(canvas, cx + (int32_t)lroundf(cosf(ang) * rp_px), cy + (int32_t)lroundf(sinf(ang) * rp_px));
    }
    dither_disc(canvas, cx, cy, (int32_t)lroundf(ru * k));
    float sigma = fabsf((float)ec->gamma1000) / 1000.0f * pm;
    int32_t my = cy - (int32_t)lroundf((ec->gamma1000 >= 0 ? 1.0f : -1.0f) * sigma * k);
    int32_t mr = (int32_t)lroundf(sm * k);
    if(my < 12) my = 12; // Lune tout au bord de la penombre
    if(my > 55) my = 55;
    canvas_draw_line(canvas, 0, my, 42, my);
    canvas_draw_line(canvas, 0, my, 3, my - 2); // la Lune va vers l'est (a gauche)
    canvas_draw_line(canvas, 0, my, 3, my + 2);
    hh_bg(canvas, app);
    canvas_draw_disc(canvas, cx, my, mr);
    hh_fg(canvas, app);
    canvas_draw_circle(canvas, cx, my, mr);

    int32_t x = 45;
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%s %d.%02d", ec->type == EclipsePenumbral ? "Penumbral" : type_names[ec->type],
             ec->mag1000 / 1000, (ec->mag1000 % 1000) / 10);
    canvas_draw_str(canvas, x, 19, buf);
    fmt_hm(a, sizeof(a), app, ec->t_max);
    snprintf(buf, sizeof(buf), "Max %s", a);
    canvas_draw_str(canvas, x, 28, buf);
    // Phase principale : totalite, partielle, ou penombrale
    int32_t from = ec->type == EclipseTotal ? ec->c[2] : ec->type == EclipsePartial ? ec->c[1] : ec->c[0];
    int32_t to = ec->type == EclipseTotal ? ec->c[3] : ec->type == EclipsePartial ? ec->c[4] : ec->c[5];
    fmt_hm(a, sizeof(a), app, from);
    fmt_hm(b, sizeof(b), app, to);
    snprintf(buf, sizeof(buf), "%s-%s", a, b);
    canvas_draw_str(canvas, x, 37, buf);
    if(ec->local == EclipseLocalVisible) {
        snprintf(buf, sizeof(buf), "Moon %d", ec->alt_max);
        canvas_draw_str(canvas, x, 46, buf);
        int32_t mx2 = tools_degree_mark(canvas, x + canvas_string_width(canvas, buf) + 1, 46, 6);
        canvas_draw_str(canvas, mx2 + 2, 46, "up here");
    } else if(ec->local == EclipseLocalPartly) {
        float start_alt = moon_alt_at(from, lat, lon, NULL);
        canvas_draw_str(canvas, x, 46, start_alt > 0.0f ? "Moon sets during it" : "Moon rises during it");
    } else {
        canvas_draw_str(canvas, x, 46, "Moon down here");
    }
    // Ou la Lune est au zenith au maximum, sur toute la largeur
    space_describe_place(a, sizeof(a), ec->where_lat / 100.0f * DEG_TO_RAD, ec->where_lon / 100.0f * DEG_TO_RAD);
    snprintf(buf, sizeof(buf), "Overhead: %s", a);
    hh_bg(canvas, app);
    canvas_draw_box(canvas, 0, 57, HH_W, 7);
    hh_fg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 0, 64, canvas_string_width(canvas, buf) <= HH_W ? buf : a);
    canvas_set_font(canvas, FontSecondary);
}

static void eclipse_input_list(App* app, InputKey key, InputType type) {
    EclipseState* e = &app->s.eclipse;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(e->count == 0) return;
    if(e->detail) {
        if(key == InputKeyOk && type == InputTypeShort) e->detail = false;
        if(key == InputKeyRight || key == InputKeyDown) e->sel = (uint8_t)((e->sel + 1) % e->count);
        if(key == InputKeyLeft || key == InputKeyUp) e->sel = (uint8_t)((e->sel + e->count - 1) % e->count);
    } else {
        if(key == InputKeyDown) e->sel = (uint8_t)((e->sel + 1) % e->count);
        if(key == InputKeyUp) e->sel = (uint8_t)((e->sel + e->count - 1) % e->count);
        if((key == InputKeyOk || key == InputKeyRight) && type == InputTypeShort) e->detail = true;
    }
    if(e->sel < e->top) e->top = e->sel;
    if(e->sel >= e->top + 5) e->top = (uint8_t)(e->sel - 4);
}

/* =====================================================================
 * Moon tracker
 * ===================================================================== */

typedef struct {
    float lat, lon;
} Place;

static float rise_gap(int32_t t, const Place* p) {
    return moon_alt_at(t, p->lat, p->lon, NULL) - RISE_ALT;
}

// Instant ou la hauteur franchit le seuil entre a et b (signes opposes)
static int32_t cross(int32_t a, int32_t b, const Place* p) {
    float fa = rise_gap(a, p);
    while(b - a > 10) {
        int32_t m = a + (b - a) / 2;
        float fm = rise_gap(m, p);
        if((fm < 0.0f) == (fa < 0.0f)) {
            a = m;
            fa = fm;
        } else {
            b = m;
        }
    }
    return a + (b - a) / 2;
}

static void moontrack_day(App* app) {
    MoonTrackState* s = &app->s.moontrack;
    Place p;
    home(app, &p.lat, &p.lon);
    int32_t now = now_unix(app);
    int32_t day = local_min(app, now) / 1440 + s->day_offset;
    int32_t offset = zone_offset_at(app->zone_home, day * 1440);
    s->day_start = (day * 1440 - offset) * 60;
    s->rise = s->set = s->transit = 0;
    float prev = 0.0f, best = -100.0f;
    int32_t best_i = 0;
    for(int32_t i = 0; i < MOON_SAMPLES; i++) {
        int32_t t = s->day_start + i * 900;
        float alt = moon_alt_at(t, p.lat, p.lon, NULL);
        s->alt[i] = (int8_t)(alt > 90.0f ? 90 : alt < -90.0f ? -90 : lroundf(alt));
        float gap = alt - RISE_ALT;
        if(i > 0 && (gap < 0.0f) != (prev < 0.0f)) {
            int32_t c = cross(t - 900, t, &p);
            if(gap > 0.0f && !s->rise) s->rise = c;
            if(gap < 0.0f && !s->set) s->set = c;
        }
        if(alt > best) {
            best = alt;
            best_i = i;
        }
        prev = gap;
    }
    // Passage au meridien : le plus haut, a la minute pres
    int32_t a = s->day_start + (best_i > 0 ? best_i - 1 : 0) * 900;
    int32_t b = s->day_start + (best_i < MOON_SAMPLES - 1 ? best_i + 1 : best_i) * 900;
    while(b - a > 60) {
        int32_t m1 = a + (b - a) / 3, m2 = b - (b - a) / 3;
        if(moon_alt_at(m1, p.lat, p.lon, NULL) < moon_alt_at(m2, p.lat, p.lon, NULL)) a = m1;
        else b = m2;
    }
    s->transit = a + (b - a) / 2;
    s->transit_alt = (int8_t)lroundf(moon_alt_at(s->transit, p.lat, p.lon, NULL));
    if(s->transit_alt < -60) s->transit = 0;
    s->valid = true;
}

static float moon_dist(int32_t t) {
    CelBody m;
    moon_position(t, &m);
    return m.dist_km;
}

// Extremum de la distance entre a et b (minimum si sign = 1, maximum si sign = -1)
static int32_t dist_extremum(int32_t a, int32_t b, float sign) {
    while(b - a > 120) {
        int32_t m1 = a + (b - a) / 3, m2 = b - (b - a) / 3;
        if(sign * moon_dist(m1) < sign * moon_dist(m2)) b = m2;
        else a = m1;
    }
    return a + (b - a) / 2;
}

static void moontrack_orbit(App* app) {
    MoonTrackState* s = &app->s.moontrack;
    int32_t now = now_unix(app);
    s->perigee = s->apogee = 0;
    float d0 = moon_dist(now), d1 = moon_dist(now + 6 * 3600);
    for(int32_t i = 2; i < 4 * 32 && (!s->perigee || !s->apogee); i++) {
        float d2 = moon_dist(now + i * 6 * 3600);
        int32_t t = now + (i - 1) * 6 * 3600;
        if(!s->perigee && d1 < d0 && d1 <= d2) s->perigee = dist_extremum(t - 6 * 3600, t + 6 * 3600, 1.0f);
        if(!s->apogee && d1 > d0 && d1 >= d2) s->apogee = dist_extremum(t - 6 * 3600, t + 6 * 3600, -1.0f);
        d0 = d1;
        d1 = d2;
    }
    s->perigee_km = s->perigee ? moon_dist(s->perigee) : 0.0f;
    s->apogee_km = s->apogee ? moon_dist(s->apogee) : 0.0f;
    int32_t full = moon_phase_time(now, 180.0f);
    if(full < now) full = moon_phase_time(full + 2 * HALF_MONTH, 180.0f);
    s->next_full = full;
    s->full_km = moon_dist(full);
    s->orbit_valid = true;
}

static void draw_moon_sky(Canvas* canvas, App* app) {
    MoonTrackState* s = &app->s.moontrack;
    char buf[40], a[12], b[12];
    fmt_date(buf, sizeof(buf), app, s->day_start + 43200, true);
    tools_header(canvas, app, "MOON", buf);
    if(!s->valid) {
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignBottom, "Computing...");
        return;
    }
    // Hauteur de -20 a +70 degres sur 28 pixels, de 0 h a 24 h
#define ALT_Y(alt) (37 - ((alt) + 20) * 25 / 90)
    int32_t horizon = ALT_Y(0);
    for(int32_t x = 0; x < HH_W; x += 2) canvas_draw_dot(canvas, x, horizon);
    for(int32_t h = 6; h < 24; h += 6) canvas_draw_line(canvas, h * 128 / 24, 38, h * 128 / 24, 39);
    for(int32_t i = 1; i < MOON_SAMPLES; i++) {
        int32_t x0 = (i - 1) * 4 / 3, x1 = i * 4 / 3;
        int32_t a0 = s->alt[i - 1] < -20 ? -20 : s->alt[i - 1], a1 = s->alt[i] < -20 ? -20 : s->alt[i];
        if(s->alt[i] >= 0 || s->alt[i - 1] >= 0) canvas_draw_line(canvas, x0, ALT_Y(a0), x1, ALT_Y(a1));
        else if(i % 2 == 0) canvas_draw_dot(canvas, x1, ALT_Y(a1)); // sous l'horizon : pointilles
    }
    int32_t now = now_unix(app);
    if(s->day_offset == 0 && now >= s->day_start && now < s->day_start + DAY_S) {
        int32_t x = (now - s->day_start) * 128 / DAY_S;
        for(int32_t y = 11; y < 39; y += 3) canvas_draw_dot(canvas, x, y);
    }
#undef ALT_Y

    canvas_set_font(canvas, FontSecondary);
    if(s->rise) fmt_hm(a, sizeof(a), app, s->rise);
    else snprintf(a, sizeof(a), "--:--");
    if(s->set) fmt_hm(b, sizeof(b), app, s->set);
    else snprintf(b, sizeof(b), "--:--");
    snprintf(buf, sizeof(buf), "Rise %s     Set %s", a, b);
    canvas_draw_str(canvas, 1, 46, buf);
    if(s->transit) {
        fmt_hm(a, sizeof(a), app, s->transit);
        snprintf(buf, sizeof(buf), "Highest %s at %d", a, s->transit_alt);
        canvas_draw_str(canvas, 1, 55, buf);
        tools_degree_mark(canvas, 1 + canvas_string_width(canvas, buf) + 1, 55, 6);
    }
    float illum = (1.0f - cosf(moon_elong_deg(s->day_offset == 0 ? now : s->day_start + 43200) * DEG_TO_RAD)) / 2.0f;
    if(s->day_offset == 0) {
        float lat, lon, az;
        home(app, &lat, &lon);
        float alt = moon_alt_at(now, lat, lon, &az);
        snprintf(buf, sizeof(buf), "Now %ld", lroundf(alt));
        canvas_draw_str(canvas, 1, 64, buf);
        int32_t x = tools_degree_mark(canvas, 1 + canvas_string_width(canvas, buf) + 1, 64, 6);
        snprintf(buf, sizeof(buf), "%s  %ld%% lit", compass(az), lroundf(illum * 100.0f));
        canvas_draw_str(canvas, x + 3, 64, buf);
    } else {
        snprintf(buf, sizeof(buf), "%ld%% lit at noon", lroundf(illum * 100.0f));
        canvas_draw_str(canvas, 1, 64, buf);
    }
}

static void draw_moon_orbit(Canvas* canvas, App* app) {
    MoonTrackState* s = &app->s.moontrack;
    char buf[48], a[24], b[24];
    tools_header(canvas, app, "MOON DISTANCE", "now");
    if(!s->orbit_valid) {
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignBottom, "Computing...");
        return;
    }
    float d = moon_dist(now_unix(app));
    fmt_km(buf, sizeof(buf), d);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 1, 21, buf);
    canvas_set_font(canvas, FontSecondary);
    float size = 2.0f * moon_semidiameter(d, 1737.4f) * 60.0f;
    snprintf(a, sizeof(a), "%ld.%ld'", lroundf(size * 10.0f) / 10, lroundf(size * 10.0f) % 10);
    canvas_draw_str_aligned(canvas, 127, 21, AlignRight, AlignBottom, a);
    // De 356 000 km (perigee le plus proche) a 407 000 km (apogee le plus lointain)
    canvas_draw_frame(canvas, 8, 25, 112, 5);
    int32_t x = 8 + (int32_t)lroundf((d - 356000.0f) / 51000.0f * 111.0f);
    if(x < 8) x = 8;
    if(x > 119) x = 119;
    canvas_draw_box(canvas, x - 1, 23, 3, 9);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 1, 30, "P");
    canvas_draw_str(canvas, 123, 30, "A");
    canvas_set_font(canvas, FontSecondary);
    const struct {
        const char* label;
        int32_t t;
        float km;
    } rows[3] = {{"Perigee", s->perigee, s->perigee_km}, {"Apogee", s->apogee, s->apogee_km}, {"Full", s->next_full, s->full_km}};
    for(int32_t i = 0; i < 3; i++) {
        int32_t y = 40 + i * 8;
        canvas_draw_str(canvas, 1, y, rows[i].label);
        if(!rows[i].t) continue;
        int32_t days = local_min(app, rows[i].t) / 1440, yy, mm, dd;
        cal_date(days, &yy, &mm, &dd);
        snprintf(a, sizeof(a), "%02ld.%02ld", (long)dd, (long)mm);
        canvas_draw_str(canvas, 36, y, a);
        fmt_km(b, sizeof(b), rows[i].km);
        canvas_draw_str_aligned(canvas, 127, y, AlignRight, AlignBottom, b);
    }
    // Pleine lune pres du perigee : la "super lune"
    if(s->perigee && labs((long)(s->next_full - s->perigee)) < 2 * DAY_S) {
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str_aligned(canvas, 64, 64, AlignCenter, AlignBottom, "* SUPERMOON *");
        canvas_set_font(canvas, FontSecondary);
    }
}

static void moontrack_input(App* app, InputKey key, InputType type) {
    MoonTrackState* s = &app->s.moontrack;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyUp || key == InputKeyDown) {
        if(type == InputTypeShort) s->view = !s->view;
        return;
    }
    if(key == InputKeyLeft && s->day_offset > -3650) s->day_offset--;
    if(key == InputKeyRight && s->day_offset < 3650) s->day_offset++;
    if(key == InputKeyOk) s->day_offset = 0;
    s->valid = false;
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void eclipse_enter(App* app) {
    if(app->mode == ModeEclipses) eclipse_start(app);
}

void eclipse_tick(App* app) {
    if(app->mode == ModeEclipses) {
        eclipse_search(app);
        return;
    }
    MoonTrackState* s = &app->s.moontrack;
    if(!s->valid) {
        moontrack_day(app);
    } else if(!s->orbit_valid) {
        moontrack_orbit(app);
    }
}

void eclipse_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    if(app->mode == ModeMoonTrack) {
        if(app->s.moontrack.view) draw_moon_orbit(canvas, app);
        else draw_moon_sky(canvas, app);
        return;
    }
    EclipseState* e = &app->s.eclipse;
    if(e->detail && e->count) {
        const Eclipse* ec = &e->list[e->sel];
        if(ec->solar) draw_solar(canvas, app, ec);
        else draw_lunar(canvas, app, ec);
    } else {
        draw_list(canvas, app);
    }
}

void eclipse_input(App* app, InputKey key, InputType type) {
    if(app->mode == ModeMoonTrack) moontrack_input(app, key, type);
    else eclipse_input_list(app, key, type);
}

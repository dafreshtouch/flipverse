/*
 * Flipverse - src/space.c
 * Utilise par : Space Shuttle
 *
 * Traceur de satellites (ISS, Tiangong, Hubble + fichier tle.txt) et globe terrestre.
 * Tout est calcule sur le Flipper a partir des elements orbitaux (TLE) : pas besoin d'internet.
 *
 * Vues du traceur (Haut / Bas) : carte, donnees, passages, ciel, globe.
 * Gauche / Droite : satellite. OK : zoom (carte), passage suivant (passages, ciel),
 * centrage (globe).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

#define DEGF (3.14159265f / 180.0f)

extern const uint8_t map_land[];
extern const uint8_t globe_land[];

/* ---------- Catalogue ---------- */

typedef struct {
    const char* name;
    const char* line1;
    const char* line2;
} TleText;

// Elements orbitaux compiles dans l'app, regeneres par tools/update_tle.py (chaque semaine par
// le workflow GitHub). Plus ils vieillissent, moins la position est juste : un fichier tle.txt
// plus recent sur la carte SD les remplace.
static const TleText builtin[] = {
#include "tle_builtin.inc"
};
#define BUILTIN_COUNT COUNT_OF(builtin)

static uint32_t catnum_of(const char* line1) {
    return (uint32_t)atoi(line1 + 2);
}

// Epoque d'un TLE, comparable : annee * 1000 + jour
static double epoch_key(const char* line1) {
    char yy[3] = {line1[18], line1[19], '\0'};
    int32_t y = atoi(yy);
    return (y < 57 ? 2000 + y : 1900 + y) * D(1000.0) + strtod(line1 + 20, NULL);
}

static const char* short_name(const Satellite* s) {
    switch(s->catnum) {
    case 25544:
        return "ISS";
    case 48274:
        return "Tiangong";
    case 20580:
        return "Hubble";
    default:
        return s->name;
    }
}

// Lit tle.txt (format CelesTrak a 2 ou 3 lignes) dans la liste des satellites de l'utilisateur
static void load_user_tles(TrackerState* t) {
    static char buf[1280];
    size_t len = hh_read_data_file("tle.txt", buf, sizeof(buf) - 1);
    buf[len] = '\0';
    t->user_count = 0;
    char lines[3][72];
    uint8_t n = 0;
    char* p = buf;
    while(*p && t->user_count < SAT_USER_MAX) {
        char* end = p;
        while(*end && *end != '\n' && *end != '\r') end++;
        size_t l = (size_t)(end - p);
        if(l > 0) {
            if(l > 71) l = 71;
            // Une ligne "1 ..." sans nom avant : on garde une case vide pour le nom
            if(p[0] == '1' && p[1] == ' ' && n == 0) lines[n++][0] = '\0';
            memcpy(lines[n], p, l);
            lines[n][l] = '\0';
            n++;
            if(n == 3) {
                if(lines[1][0] == '1' && lines[2][0] == '2') {
                    char(*u)[72] = t->user[t->user_count];
                    if(lines[0][0]) {
                        memcpy(u[0], lines[0], 72);
                    } else {
                        snprintf(u[0], 72, "SAT %lu", (unsigned long)catnum_of(lines[1]));
                    }
                    memcpy(u[1], lines[1], 72);
                    memcpy(u[2], lines[2], 72);
                    t->user_count++;
                }
                n = 0;
            }
        }
        p = end;
        while(*p == '\n' || *p == '\r') p++;
    }
}

// Entree i de la liste : satellites integres (remplaces par ceux du fichier s'ils sont plus recents),
// puis les autres satellites du fichier
static void catalog_entry(const TrackerState* t, uint8_t i, const char** name, const char** l1, const char** l2) {
    if(i < BUILTIN_COUNT) {
        *name = builtin[i].name;
        *l1 = builtin[i].line1;
        *l2 = builtin[i].line2;
        for(uint8_t u = 0; u < t->user_count; u++) {
            if(catnum_of(t->user[u][1]) == catnum_of(builtin[i].line1) &&
               epoch_key(t->user[u][1]) >= epoch_key(*l1)) {
                *name = t->user[u][0];
                *l1 = t->user[u][1];
                *l2 = t->user[u][2];
            }
        }
        return;
    }
    uint8_t k = BUILTIN_COUNT;
    for(uint8_t u = 0; u < t->user_count; u++) {
        bool dup = false;
        for(uint8_t b = 0; b < BUILTIN_COUNT; b++) {
            if(catnum_of(t->user[u][1]) == catnum_of(builtin[b].line1)) dup = true;
        }
        if(dup) continue;
        if(k == i) {
            *name = t->user[u][0];
            *l1 = t->user[u][1];
            *l2 = t->user[u][2];
            return;
        }
        k++;
    }
    *name = builtin[0].name;
    *l1 = builtin[0].line1;
    *l2 = builtin[0].line2;
}

static uint8_t catalog_count(const TrackerState* t) {
    uint8_t n = BUILTIN_COUNT;
    for(uint8_t u = 0; u < t->user_count; u++) {
        bool dup = false;
        for(uint8_t b = 0; b < BUILTIN_COUNT; b++) {
            if(catnum_of(t->user[u][1]) == catnum_of(builtin[b].line1)) dup = true;
        }
        if(!dup) n++;
    }
    return n;
}

// Nom court pour la ligne d'etat de la carte (4 caracteres max)
static void tag_name(char* out, size_t size, const Satellite* s) {
    const char* n = s->catnum == 25544 ? "ISS" : s->catnum == 48274 ? "CSS" : s->catnum == 20580 ? "HST" : s->name;
    size_t i = 0;
    while(n[i] && i < 4 && i + 1 < size) {
        out[i] = n[i];
        i++;
    }
    out[i] = '\0';
}

/* ---------- Temps ---------- */

static int32_t now_unix(const App* app) {
    uint8_t second;
    int32_t m = hh_now_utc(app, &second);
    return m * 60 + second;
}

static int32_t local_of(const App* app, int32_t unix_s) {
    return unix_s + zone_offset_at(app->zone_home, unix_s / 60) * 60;
}

static const char* const wd_short[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

static const char* compass(int32_t az) {
    static const char* const pts[16] = {
        "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};
    return pts[((az * 16 + 180) / 360) % 16];
}

static const char* compass8(int32_t az) {
    static const char* const pts[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    return pts[((az * 8 + 180) / 360) % 8];
}

/* ---------- Villes et oceans (ligne "Over") ---------- */

typedef struct {
    const char* name;
    int16_t lat, lon; // dixiemes de degre
} City;

static const City cities[] = {
    {"London", 515, -1},        {"Paris", 489, 24},          {"Brussels", 508, 44},      {"Berlin", 525, 134},
    {"Madrid", 404, -37},       {"Lisbon", 387, -91},        {"Rome", 419, 125},         {"Warsaw", 522, 210},
    {"Stockholm", 593, 181},    {"Athens", 380, 237},        {"Kyiv", 504, 305},         {"Moscow", 558, 376},
    {"Istanbul", 410, 290},     {"Reykjavik", 641, -219},    {"Cairo", 300, 312},        {"Casablanca", 336, -76},
    {"Algiers", 368, 31},       {"Dakar", 147, -174},        {"Lagos", 65, 34},          {"Kinshasa", -43, 153},
    {"Luanda", -88, 132},       {"Addis Ababa", 90, 387},    {"Nairobi", -13, 368},      {"Johannesburg", -262, 280},
    {"Cape Town", -339, 184},   {"Antananarivo", -189, 475}, {"Riyadh", 247, 467},       {"Dubai", 252, 553},
    {"Tehran", 357, 514},       {"Baikonur", 456, 633},      {"Karachi", 249, 670},      {"Delhi", 286, 772},
    {"Mumbai", 191, 729},       {"Kolkata", 226, 884},       {"Almaty", 432, 769},       {"Novosibirsk", 550, 829},
    {"Bangkok", 138, 1005},     {"Singapore", 13, 1038},     {"Jakarta", -62, 1068},     {"Manila", 146, 1210},
    {"Hong Kong", 223, 1142},   {"Ulaanbaatar", 479, 1069},  {"Beijing", 399, 1164},     {"Shanghai", 312, 1215},
    {"Seoul", 376, 1270},       {"Tokyo", 357, 1397},        {"Darwin", -125, 1308},     {"Perth", -320, 1159},
    {"Brisbane", -275, 1530},   {"Sydney", -339, 1512},      {"Auckland", -368, 1748},   {"Honolulu", 213, -1579},
    {"Anchorage", 612, -1499},  {"Vancouver", 493, -1231},   {"Los Angeles", 341, -1182}, {"Denver", 397, -1050},
    {"Mexico City", 194, -991}, {"Houston", 298, -954},      {"Chicago", 419, -876},     {"New York", 407, -740},
    {"Cape Canaveral", 284, -806}, {"Havana", 231, -824},    {"Bogota", 47, -741},       {"Kourou", 52, -528},
    {"Lima", -120, -770},       {"Sao Paulo", -236, -466},   {"Rio de Janeiro", -229, -432}, {"Buenos Aires", -346, -584},
    {"Santiago", -334, -707},
};

// Distance sur la sphere (km)
static float great_circle(float lat1, float lon1, float lat2, float lon2) {
    float c = sinf(lat1) * sinf(lat2) + cosf(lat1) * cosf(lat2) * cosf(lon1 - lon2);
    if(c > 1.0f) c = 1.0f;
    if(c < -1.0f) c = -1.0f;
    return 6371.0f * acosf(c);
}

static bool land_at(float lat_deg, float lon_deg) {
    int32_t x = (int32_t)((lon_deg + 180.0f) * 256.0f / 360.0f);
    int32_t y = (int32_t)((90.0f - lat_deg) * 128.0f / 180.0f);
    x = ((x % 256) + 256) % 256;
    if(y < 0) y = 0;
    if(y > 127) y = 127;
    return globe_land[y * 32 + x / 8] & (1 << (x & 7));
}

static const char* ocean_name(float lat, float lon) {
    if(lat < -55.0f) return "Southern Ocean";
    if(lat > 66.0f) return "Arctic Ocean";
    if(lat > 30.0f && lat < 46.0f && lon > -5.5f && lon < 36.0f) return "Mediterranean Sea";
    if(lon >= 20.0f && lon <= 115.0f && lat < 25.0f) return "Indian Ocean";
    if(lat > 8.0f && lon >= -98.0f && lon < -80.0f && lat > 17.0f) return "Gulf of Mexico";
    if(lat > 8.0f && lon >= -80.0f && lon <= 20.0f) return "Atlantic Ocean";
    if(lat <= 8.0f && lon >= -68.0f && lon <= 20.0f) return "Atlantic Ocean";
    return "Pacific Ocean";
}

void space_describe_place(char* out, size_t size, float lat, float lon) {
    float best = 1e9f;
    const City* city = &cities[0];
    for(size_t i = 0; i < COUNT_OF(cities); i++) {
        float d =
            great_circle(lat, lon, cities[i].lat * 0.1f * DEGF, cities[i].lon * 0.1f * DEGF);
        if(d < best) {
            best = d;
            city = &cities[i];
        }
    }
    float lat_d = lat / DEGF, lon_d = lon / DEGF;
    if(best < 400.0f) {
        snprintf(out, size, "Near %s", city->name);
    } else if(land_at(lat_d, lon_d)) {
        snprintf(out, size, "%lu km from %s", (unsigned long)(best + 0.5f), city->name);
    } else {
        snprintf(out, size, "Over %s", ocean_name(lat_d, lon_d));
    }
}

/* ---------- Calculs ---------- */

static void select_satellite(App* app) {
    TrackerState* t = &app->s.tracker;
    const char *name, *l1, *l2;
    catalog_entry(t, t->index, &name, &l1, &l2);
    t->sat_ok = tle_parse(&t->sat, name, l1, l2);
    t->track_t = 0;
    t->now_t = 0;
    t->pass_sel = 0;
    t->sky_for = 0xFF;
    t->alerted = false;
    t->search.count = 0;
    if(t->sat_ok) pass_search_start(&t->search, now_unix(app));
}

static void compute_track(App* app, int32_t now) {
    TrackerState* t = &app->s.tracker;
    double jd0 = sat_jd(now);
    Vec3 sun;
    sat_sun_dir(jd0, &sun);
    for(int32_t i = 0; i < TRACK_N; i++) {
        double jd = jd0 + (i - 45) / D(1440.0);
        Vec3 teme, ecef;
        float lat = 0, lon = 0, alt;
        if(sat_propagate(&t->sat, (jd - t->sat.epoch_jd) * D(1440.0), &teme, NULL)) {
            sat_teme_to_ecef(&teme, sat_gmst(jd), &ecef);
            sat_geodetic(&ecef, &lat, &lon, &alt);
        }
        t->track_lat[i] = (int16_t)(lat / DEGF * 100.0f);
        t->track_lon[i] = (int16_t)(lon / DEGF * 100.0f);
        if(sat_sunlit(&teme, &sun)) {
            t->track_lit[i / 8] |= (uint8_t)(1 << (i & 7));
        } else {
            t->track_lit[i / 8] &= (uint8_t) ~(1 << (i & 7));
        }
    }
    t->track_t = now;
}

static void sky_path(App* app) {
    TrackerState* t = &app->s.tracker;
    if(t->sky_for == t->pass_sel || t->pass_sel >= t->search.count) return;
    const Pass* p = &t->search.passes[t->pass_sel];
    for(int32_t i = 0; i < SKY_N; i++) {
        SatView v;
        sat_state(&t->sat, &t->obs, p->aos + (p->los - p->aos) * i / (SKY_N - 1), 0, &v);
        t->sky_el[i] = (int8_t)(v.el / DEGF);
        t->sky_az[i] = (uint16_t)(v.az / DEGF);
    }
    t->sky_for = t->pass_sel;
}

/* ---------- Entree, tick ---------- */

void space_enter(App* app) {
    TrackerState* t = &app->s.tracker;
    load_user_tles(t);
    t->count = catalog_count(t);
    t->index = 0;
    const Zone* z = zone_get(app->zone_home);
    sat_observer(&t->obs, z->lat / 100.0f, z->lon / 100.0f);
    t->view = app->mode == ModeGlobe ? 4 : 0;
    select_satellite(app);
}

void space_tick(App* app) {
    TrackerState* t = &app->s.tracker;
    if(!t->sat_ok) return;
    if(app->mode == ModeGlobe) t->spin += 0.6f;

    // Recherche des passages, un peu a chaque tick
    if(t->search.running && app->mode == ModeSatTracker) pass_search_step(&t->sat, &t->obs, &t->search, 30);

    int32_t now = now_unix(app);
    if(now != t->now_t) {
        t->now_t = now;
        sat_state(&t->sat, &t->obs, now, 0, &t->now);
        if(now - t->track_t >= 60 || now < t->track_t) compute_track(app, now);

        if(app->mode == ModeSatTracker && !t->search.running) {
            // Liste perimee : le premier passage est fini
            if(t->search.count == 0 || t->search.passes[0].los < now) {
                // Aucun passage trouve : on ne recommence qu'une heure plus tard
                int32_t started = t->search.end - 3 * 86400;
                if(t->search.count == 0 && now - started < 3600) return;
                pass_search_start(&t->search, now);
                t->pass_sel = 0;
                t->sky_for = 0xFF;
                t->alerted = false;
                return;
            }
            // Alerte : un passage visible commence
            const Pass* p = &t->search.passes[0];
            if(p->visible && !t->alerted && now >= p->aos - 60 && now < p->los) {
                t->alerted = true;
                hh_beep(app, 1320.0f, 150);
                hh_vibro(app);
                hh_led(app, HhLedGreen);
            }
        }
    }
}

/* ---------- Dessin : outils ---------- */

// Station spatiale 9 x 5 (panneaux solaires et module)
static const uint16_t icon_station[5] = {0x183, 0x193, 0x1FF, 0x193, 0x183};
static const uint16_t icon_station_mask[7] = {0x3C7, 0x3EF, 0x3FF, 0x3FF, 0x3FF, 0x3EF, 0x3C7};

static void draw_station(Canvas* canvas, App* app, int32_t cx, int32_t cy) {
    hh_bg(canvas, app);
    for(int32_t r = 0; r < 7; r++) {
        for(int32_t c = 0; c < 11; c++) {
            if(icon_station_mask[r] & (1 << (10 - c))) {
                int32_t x = cx - 5 + c, y = cy - 3 + r;
                if(x >= 0 && x < HH_W && y >= 0 && y < HH_H) canvas_draw_dot(canvas, x, y);
            }
        }
    }
    hh_fg(canvas, app);
    hh_sprite(canvas, cx - 4, cy - 2, icon_station, 9, 5);
}

static void draw_home(Canvas* canvas, App* app, int32_t x, int32_t y) {
    hh_bg(canvas, app);
    canvas_draw_box(canvas, x - 3, y - 3, 7, 7);
    hh_fg(canvas, app);
    canvas_draw_frame(canvas, x - 2, y - 2, 5, 5);
    canvas_draw_dot(canvas, x, y);
}

static void header(Canvas* canvas, App* app, const char* left, const char* right) {
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 9, left);
    int32_t used = 2 + canvas_string_width(canvas, left);
    if(right) {
        canvas_set_font(canvas, FontBatteryPercent);
        if(used + 4 + canvas_string_width(canvas, right) <= 126) {
            canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, right);
        }
    }
    hh_fg(canvas, app);
}

// Le satellite peut-il passer au-dessus de l'horizon d'ici ? (inclinaison + rayon de visibilite)
static bool ever_visible(const TrackerState* t) {
    double n = t->sat.no_kozai; // rad/min
    // Rayon de l'orbite a = (mu / n^2)^(1/3), par la methode de Newton
    double target = D(398600.8) / (n * n / D(3600.0));
    double r = D(6800.0);
    for(int32_t i = 0; i < 20; i++) r -= (r * r * r - target) / (D(3.0) * r * r);
    float rho = acosf(6371.0f / (float)r) / DEGF;
    float incl = (float)t->sat.incl / DEGF;
    if(incl > 90.0f) incl = 180.0f - incl;
    float lat = fabsf(t->obs.lat / DEGF);
    return incl + rho > lat;
}

static void fmt_hm(char* out, size_t size, const App* app, int32_t unix_s, bool seconds) {
    int32_t l = local_of(app, unix_s);
    int32_t s = ((l % 86400) + 86400) % 86400;
    if(seconds) {
        snprintf(out, size, "%02ld:%02ld:%02ld", (long)(s / 3600), (long)(s / 60 % 60), (long)(s % 60));
    } else {
        snprintf(out, size, "%02ld:%02ld", (long)(s / 3600), (long)(s / 60 % 60));
    }
}

static void fmt_delay(char* out, size_t size, int32_t s) {
    if(s < 0) s = 0;
    if(s < 3600) {
        snprintf(out, size, "%ldm%02lds", (long)(s / 60), (long)(s % 60));
    } else if(s < 86400) {
        snprintf(out, size, "%ldh%02ldm", (long)(s / 3600), (long)(s / 60 % 60));
    } else {
        snprintf(out, size, "%ldd %ldh", (long)(s / 86400), (long)(s / 3600 % 24));
    }
}

/* ---------- Vue carte ---------- */

#define MAP_H 56
static uint8_t viewbuf[MAP_H][HH_W / 8];

static bool view_land(int32_t x, int32_t y) {
    if(x < 0) x += HH_W;
    if(x >= HH_W) x -= HH_W;
    if(y < 0 || y >= MAP_H) return false;
    return viewbuf[y][x >> 3] & (1 << (x & 7));
}

// Projection de la vue : monde entier ou zoom x2 autour du satellite
typedef struct {
    float lon0, lat0; // coin haut-gauche
    float deg; // degres par pixel
} MapView;

static void map_view(const App* app, MapView* mv) {
    const TrackerState* t = &app->s.tracker;
    if(!t->zoom) {
        mv->lon0 = -180.0f;
        mv->lat0 = 78.75f;
        mv->deg = 2.8125f;
        return;
    }
    mv->deg = 1.40625f;
    mv->lon0 = t->now.lon / DEGF - 64.0f * mv->deg;
    float lat = t->now.lat / DEGF;
    float top = lat + 28.0f * mv->deg;
    if(top > 88.0f) top = 88.0f;
    if(top - MAP_H * mv->deg < -88.0f) top = -88.0f + MAP_H * mv->deg;
    mv->lat0 = top;
}

static bool map_project(const MapView* mv, float lat_deg, float lon_deg, int32_t* x, int32_t* y) {
    float dx = lon_deg - mv->lon0;
    dx = fmodf(dx + 720.0f, 360.0f);
    *x = (int32_t)(dx / mv->deg);
    *y = (int32_t)((mv->lat0 - lat_deg) / mv->deg);
    return *x >= 0 && *x < HH_W && *y >= 0 && *y < MAP_H;
}

static void map_line(Canvas* canvas, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t pattern, int32_t* phase) {
    int32_t dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int32_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    while(true) {
        if((pattern >> ((*phase)++ & 7)) & 1) {
            if(x0 >= 0 && x0 < HH_W && y0 >= 0 && y0 < MAP_H) canvas_draw_dot(canvas, x0, y0);
        }
        if(x0 == x1 && y0 == y1) break;
        int32_t e2 = 2 * err;
        if(e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if(e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static void subsolar(int32_t unix_s, float* lat, float* lon) {
    double jd = sat_jd(unix_s);
    Vec3 sun, e;
    sat_sun_dir(jd, &sun);
    sat_teme_to_ecef(&sun, sat_gmst(jd), &e);
    *lat = asinf(e.z);
    *lon = atan2f(e.y, e.x);
}

static void draw_map(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    MapView mv;
    map_view(app, &mv);

    // Masque terre / mer de la vue
    if(!t->zoom) {
        memcpy(viewbuf, map_land, sizeof(viewbuf));
    } else {
        memset(viewbuf, 0, sizeof(viewbuf));
        for(int32_t y = 0; y < MAP_H; y++) {
            float lat = mv.lat0 - (y + 0.5f) * mv.deg;
            for(int32_t x = 0; x < HH_W; x++) {
                if(land_at(lat, mv.lon0 + (x + 0.5f) * mv.deg)) viewbuf[y][x >> 3] |= (uint8_t)(1 << (x & 7));
            }
        }
    }

    // Jour / nuit : angle zenithal du Soleil en chaque pixel
    float slat, slon;
    subsolar(t->now_t, &slat, &slon);
    float ssin = sinf(slat), scos = cosf(slat);
    static float col_cos[HH_W];
    for(int32_t x = 0; x < HH_W; x++) col_cos[x] = cosf((mv.lon0 + (x + 0.5f) * mv.deg) * DEGF - slon);

    // Terre : cote pleine, interieur trame (50 % le jour, 19 % la nuit) ; terminateur en pointilles
    hh_fg(canvas, app);
    static float row_a[MAP_H + 1], row_b[MAP_H + 1];
    for(int32_t y = 0; y <= MAP_H; y++) {
        float lat = (mv.lat0 - (y + 0.5f) * mv.deg) * DEGF;
        row_a[y] = sinf(lat) * ssin;
        row_b[y] = cosf(lat) * scos;
    }
    for(int32_t y = 0; y < MAP_H; y++) {
        for(int32_t x = 0; x < HH_W; x++) {
            bool day = row_a[y] + row_b[y] * col_cos[x] > 0.0f;
            bool on;
            if(view_land(x, y)) {
                bool coast = !view_land(x - 1, y) || !view_land(x + 1, y) || !view_land(x, y - 1) ||
                             !view_land(x, y + 1);
                if(coast) {
                    on = day || ((x + y) & 1);
                } else {
                    on = hh_bayer(x, y) < (day ? 128 : 48);
                }
            } else {
                // Terminateur : le jour et la nuit changent entre ce pixel et son voisin
                bool day_r = row_a[y] + row_b[y] * col_cos[(x + 1) % HH_W] > 0.0f;
                bool day_d = row_a[y + 1] + row_b[y + 1] * col_cos[x] > 0.0f;
                on = (day != day_r || day != day_d) && ((x + y) & 1);
            }
            if(on) canvas_draw_dot(canvas, x, y);
        }
    }

    // Accueil
    int32_t hx, hy;
    if(map_project(&mv, t->obs.lat / DEGF, t->obs.lon / DEGF, &hx, &hy)) draw_home(canvas, app, hx, hy);

    // Zone de visibilite (satellite au-dessus de l'horizon)
    float rho = acosf(6371.0f / (6371.0f + t->now.alt));
    int32_t px = -999, py = 0, phase = 0;
    for(int32_t i = 0; i <= 48; i++) {
        float brg = i * (360.0f / 48.0f) * DEGF;
        float la = asinf(sinf(t->now.lat) * cosf(rho) + cosf(t->now.lat) * sinf(rho) * cosf(brg));
        float lo = t->now.lon + atan2f(sinf(brg) * sinf(rho) * cosf(t->now.lat), cosf(rho) - sinf(t->now.lat) * sinf(la));
        int32_t x, y;
        map_project(&mv, la / DEGF, lo / DEGF, &x, &y);
        if(px != -999 && abs(x - px) < HH_W / 2) map_line(canvas, px, py, x, y, 0x11, &phase);
        px = x;
        py = y;
    }

    // Trace au sol : passe en pointilles fins, futur plein (eclaire) ou tirets (ombre)
    px = -999;
    phase = 0;
    for(int32_t i = 0; i < TRACK_N; i++) {
        int32_t x, y;
        map_project(&mv, t->track_lat[i] / 100.0f, t->track_lon[i] / 100.0f, &x, &y);
        if(px != -999 && abs(x - px) < HH_W / 2) {
            uint8_t pattern = i <= 45 ? 0x11 : (t->track_lit[i / 8] & (1 << (i & 7))) ? 0xFF : 0x77;
            map_line(canvas, px, py, x, y, pattern, &phase);
        }
        px = x;
        py = y;
    }

    int32_t sx, sy;
    if(map_project(&mv, t->now.lat / DEGF, t->now.lon / DEGF, &sx, &sy)) {
        draw_station(canvas, app, sx, sy);
    }

    // Ligne d'etat
    char buf[40];
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, MAP_H, HH_W, 8);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    float lat = t->now.lat / DEGF, lon = t->now.lon / DEGF;
    char tag[8];
    tag_name(tag, sizeof(tag), &t->sat);
    snprintf(
        buf,
        sizeof(buf),
        "%s %.1f%c %.1f%c %ukm",
        tag,
        (double)fabsf(lat),
        lat >= 0 ? 'N' : 'S',
        (double)fabsf(lon),
        lon >= 0 ? 'E' : 'W',
        (unsigned)(t->now.alt + 0.5f));
    canvas_draw_str(canvas, 1, 63, buf);
    if(t->zoom) canvas_draw_str_aligned(canvas, 118, 63, AlignRight, AlignBottom, "x2");
    // Soleil (satellite eclaire) ou disque vide (dans l'ombre de la Terre)
    if(t->now.sunlit) {
        canvas_draw_disc(canvas, 123, 59, 2);
        canvas_draw_dot(canvas, 123, 57 - 1);
        canvas_draw_dot(canvas, 123, 61 + 1);
        canvas_draw_dot(canvas, 120, 59);
        canvas_draw_dot(canvas, 126, 59);
    } else {
        canvas_draw_circle(canvas, 123, 59, 2);
    }
    hh_fg(canvas, app);
}

/* ---------- Vue donnees ---------- */

static void draw_data(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    char buf[48];
    header(canvas, app, short_name(&t->sat), t->now.sunlit ? "SUNLIT" : "IN SHADOW");
    canvas_set_font(canvas, FontSecondary);

    float lat = t->now.lat / DEGF, lon = t->now.lon / DEGF;
    snprintf(
        buf,
        sizeof(buf),
        "Lat %.2f%c   Lon %.2f%c",
        (double)fabsf(lat),
        lat >= 0 ? 'N' : 'S',
        (double)fabsf(lon),
        lon >= 0 ? 'E' : 'W');
    canvas_draw_str(canvas, 1, 19, buf);

    snprintf(
        buf,
        sizeof(buf),
        "Alt %u km   %lu km/h",
        (unsigned)(t->now.alt + 0.5f),
        (unsigned long)(t->now.speed * 3600.0f + 0.5f));
    canvas_draw_str(canvas, 1, 28, buf);

    space_describe_place(buf, sizeof(buf), t->now.lat, t->now.lon);
    canvas_draw_str(canvas, 1, 37, buf);

    // Orbite : le compteur augmente a chaque passage au noeud ascendant
    double revs_per_day = t->sat.no_kozai * D(1440.0) / D(6.283185307179586);
    double elapsed = sat_jd(t->now_t) - t->sat.epoch_jd;
    double u0 = sat_dmod(t->sat.argp + t->sat.mo, D(6.283185307179586)) / D(6.283185307179586);
    uint32_t orbit = t->sat.revnum + (uint32_t)sat_dfloor(u0 + elapsed * revs_per_day);
    snprintf(buf, sizeof(buf), "Orbit %lu   %.1f min", (unsigned long)orbit, D(1440.0) / revs_per_day);
    canvas_draw_str(canvas, 1, 46, buf);

    const Zone* z = zone_get(app->zone_home);
    int32_t el = (int32_t)floorf(t->now.el / DEGF + 0.5f);
    snprintf(
        buf,
        sizeof(buf),
        "%s: el %ld az %lu %s",
        z->name,
        (long)el,
        (unsigned long)(t->now.az / DEGF + 0.5f) % 360,
        compass((int32_t)(t->now.az / DEGF + 0.5f)));
    canvas_draw_str(canvas, 1, 55, buf);

    double age = sat_jd(t->now_t) - t->sat.epoch_jd;
    snprintf(buf, sizeof(buf), "TLE %.1f days old%s", age, age > 14 || age < -2 ? " - UPDATE" : "");
    canvas_draw_str(canvas, 1, 64, buf);
}

/* ---------- Vue passages ---------- */

static void pass_row(char* out, size_t size, const App* app, const Pass* p) {
    char hm[8];
    fmt_hm(hm, sizeof(hm), app, p->aos, false);
    int32_t local = local_of(app, p->aos);
    snprintf(
        out,
        size,
        "%s %s %2d %s>%s",
        wd_short[cal_weekday(local / 86400)],
        hm,
        p->max_el,
        compass8(p->az_aos),
        compass8(p->az_los));
}

static void draw_passes(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    char buf[40];
    snprintf(buf, sizeof(buf), "%s passes", short_name(&t->sat));
    header(canvas, app, buf, zone_get(app->zone_home)->name);
    canvas_set_font(canvas, FontSecondary);

    if(t->search.count == 0) {
        if(t->search.running) {
            int32_t done = t->search.t - (t->search.end - 3 * 86400 - 1200);
            snprintf(buf, sizeof(buf), "Computing... %ld%%", (long)(done * 100 / (3 * 86400 + 1200)));
        } else if(!ever_visible(t)) {
            snprintf(buf, sizeof(buf), "Never above the horizon");
            canvas_draw_str_aligned(canvas, 64, 30, AlignCenter, AlignBottom, buf);
            snprintf(
                buf,
                sizeof(buf),
                "here: its orbit is tilted %ld deg",
                (long)((float)t->sat.incl / DEGF + 0.5f));
            canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignBottom, buf);
            return;
        } else {
            snprintf(buf, sizeof(buf), "No pass in the next 3 days");
        }
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignBottom, buf);
        return;
    }

    uint8_t first = t->pass_sel > 4 ? t->pass_sel - 4 : 0;
    for(uint8_t i = 0; i < 5 && first + i < t->search.count; i++) {
        const Pass* p = &t->search.passes[first + i];
        int32_t y = 11 + i * 9;
        bool sel = first + i == t->pass_sel;
        if(sel) {
            canvas_draw_box(canvas, 0, y, HH_W, 9);
            hh_bg(canvas, app);
        }
        pass_row(buf, sizeof(buf), app, p);
        canvas_draw_str(canvas, 1, y + 8, buf);
        snprintf(buf, sizeof(buf), "%ldm", (long)((p->los - p->aos + 30) / 60));
        canvas_draw_str_aligned(canvas, 112, y + 8, AlignRight, AlignBottom, buf);
        if(p->visible) canvas_draw_str(canvas, 116, y + 8, "*");
        hh_fg(canvas, app);
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 1, 63, "max elev. deg  *visible");
    if(t->search.running) canvas_draw_str_aligned(canvas, 127, 63, AlignRight, AlignBottom, "...");
}

/* ---------- Vue ciel ---------- */

#define SKY_CX 31
#define SKY_CY 32
#define SKY_R 30

static void sky_point(int32_t az, int32_t el, int32_t* x, int32_t* y) {
    float r = SKY_R * (90.0f - el) / 90.0f;
    *x = SKY_CX + (int32_t)(r * sinf(az * DEGF));
    *y = SKY_CY - (int32_t)(r * cosf(az * DEGF));
}

static void draw_sky(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    char buf[32], hm[12];
    hh_fg(canvas, app);
    canvas_draw_circle(canvas, SKY_CX, SKY_CY, SKY_R);
    for(int32_t a = 0; a < 360; a += 12) {
        int32_t x, y;
        sky_point(a, 30, &x, &y);
        canvas_draw_dot(canvas, x, y);
        sky_point(a, 60, &x, &y);
        if(a % 24 == 0) canvas_draw_dot(canvas, x, y);
    }
    canvas_draw_dot(canvas, SKY_CX, SKY_CY);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, SKY_CX, 7, AlignCenter, AlignBottom, "N");
    canvas_draw_str_aligned(canvas, SKY_CX, 63, AlignCenter, AlignBottom, "S");
    canvas_draw_str(canvas, SKY_CX + SKY_R - 6, SKY_CY + 3, "E");
    canvas_draw_str(canvas, SKY_CX - SKY_R + 2, SKY_CY + 3, "W");

    int32_t right = 66;
    canvas_set_font(canvas, FontSecondary);
    if(t->search.count == 0) {
        canvas_draw_str(canvas, right, 20, t->search.running ? "Computing..." : "No pass");
        canvas_draw_str(canvas, right, 30, "in 3 days");
        return;
    }
    sky_path(app);
    const Pass* p = &t->search.passes[t->pass_sel];

    // Trajectoire du passage
    int32_t px = 0, py = 0;
    for(int32_t i = 0; i < SKY_N; i++) {
        int32_t x, y;
        sky_point(t->sky_az[i], t->sky_el[i] < 0 ? 0 : t->sky_el[i], &x, &y);
        if(i) canvas_draw_line(canvas, px, py, x, y);
        px = x;
        py = y;
    }
    int32_t x, y;
    sky_point(t->sky_az[0], 0, &x, &y);
    canvas_draw_frame(canvas, x - 1, y - 1, 3, 3);

    // Position actuelle si le satellite est au-dessus de l'horizon
    bool up = t->now.el > 0;
    if(up && (app->ticks / 3) % 2) {
        sky_point((int32_t)(t->now.az / DEGF), (int32_t)(t->now.el / DEGF), &x, &y);
        draw_station(canvas, app, x, y);
    }

    int32_t local = local_of(app, p->aos);
    int32_t y_m = 0, m_m = 0, d_m = 0;
    cal_date(local / 86400, &y_m, &m_m, &d_m);
    snprintf(buf, sizeof(buf), "%s %ld.%02ld %s", wd_short[cal_weekday(local / 86400)], (long)d_m, (long)m_m, p->visible ? "*" : "");
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, right, 9, buf);
    canvas_set_font(canvas, FontSecondary);
    fmt_hm(hm, sizeof(hm), app, p->aos, true);
    snprintf(buf, sizeof(buf), "Rise %s", hm);
    canvas_draw_str(canvas, right, 19, buf);
    fmt_hm(hm, sizeof(hm), app, p->tmax, false);
    snprintf(buf, sizeof(buf), "Max %d %s", p->max_el, hm);
    canvas_draw_str(canvas, right, 28, buf);
    fmt_hm(hm, sizeof(hm), app, p->los, true);
    snprintf(buf, sizeof(buf), "Set %s", hm);
    canvas_draw_str(canvas, right, 37, buf);
    snprintf(buf, sizeof(buf), "%s > %s", compass(p->az_aos), compass(p->az_los));
    canvas_draw_str(canvas, right, 46, buf);

    int32_t now = t->now_t;
    if(now >= p->aos && now <= p->los && up) {
        snprintf(buf, sizeof(buf), "NOW %ld %s", (long)(t->now.el / DEGF + 0.5f), compass((int32_t)(t->now.az / DEGF + 0.5f)));
    } else if(now < p->aos) {
        char d[16];
        fmt_delay(d, sizeof(d), p->aos - now);
        snprintf(buf, sizeof(buf), "in %s", d);
    } else {
        snprintf(buf, sizeof(buf), "Over");
    }
    canvas_draw_box(canvas, right - 1, 48, HH_W - right + 1, 10);
    hh_bg(canvas, app);
    canvas_draw_str(canvas, right + 1, 56, buf);
    hh_fg(canvas, app);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, right, 64, p->visible ? "VISIBLE" : "not visible");
}

/* ---------- Globe ---------- */

// atan2 rapide (erreur < 0,3 degre), largement assez pour un texel de 1,4 degre
static float fast_atan2(float y, float x) {
    float ax = fabsf(x), ay = fabsf(y);
    float mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax;
    if(mx < 1e-9f) return 0.0f;
    float a = mn / mx, s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if(ay > ax) r = 1.57079637f - r;
    if(x < 0) r = 3.14159274f - r;
    return y < 0 ? -r : r;
}

// Globe orthographique centre sur (lat0, lon0), jour / nuit reels, trace du satellite
static void draw_globe(Canvas* canvas, App* app, int32_t cx, int32_t cy, int32_t radius, float lat0, float lon0) {
    TrackerState* t = &app->s.tracker;
    float sl0 = sinf(lat0), cl0 = cosf(lat0), so0 = sinf(lon0), co0 = cosf(lon0);
    // Axes locaux en coordonnees terrestres : est, nord, vers l'observateur
    Vec3 east = {-so0, co0, 0};
    Vec3 north = {-sl0 * co0, -sl0 * so0, cl0};
    Vec3 out = {cl0 * co0, cl0 * so0, sl0};

    double jd = sat_jd(t->now_t ? t->now_t : now_unix(app));
    Vec3 sun, sun_e;
    sat_sun_dir(jd, &sun);
    sat_teme_to_ecef(&sun, sat_gmst(jd), &sun_e);

    hh_fg(canvas, app);
    float inv = 1.0f / radius;
    for(int32_t dy = -radius; dy <= radius; dy++) {
        int32_t y = cy + dy;
        if(y < 0 || y >= HH_H) continue;
        for(int32_t dx = -radius; dx <= radius; dx++) {
            int32_t d2 = dx * dx + dy * dy;
            if(d2 > radius * radius) continue;
            int32_t x = cx + dx;
            if(x < 0 || x >= HH_W) continue;
            float e = dx * inv, n = -dy * inv;
            float o = sqrtf(1.0f - (e * e + n * n) > 0 ? 1.0f - (e * e + n * n) : 0);
            float px = e * east.x + n * north.x + o * out.x;
            float py = e * east.y + n * north.y + o * out.y;
            float pz = e * east.z + n * north.z + o * out.z;
            float light = px * sun_e.x + py * sun_e.y + pz * sun_e.z;
            float lat = fast_atan2(pz, sqrtf(px * px + py * py));
            float lon = fast_atan2(py, px);
            bool land = land_at(lat / DEGF, lon / DEGF);
            uint8_t th = hh_bayer(x, y);
            bool on;
            if(land) {
                on = light > 0.0f ? th < 210 : th < 48;
            } else {
                on = light > 0.0f ? (th < 24 + (int32_t)(light * 40.0f)) : false;
            }
            if(d2 > (radius - 1) * (radius - 1)) on = true; // contour
            if(on) canvas_draw_dot(canvas, x, y);
        }
    }

    // Trace du satellite (un peu au-dessus du sol), masquee derriere la Terre
    float k = 1.0f + t->now.alt / 6371.0f;
    int32_t px = 0, py = 0;
    bool prev = false;
    for(int32_t i = 45; i < TRACK_N; i++) {
        float la = t->track_lat[i] / 100.0f * DEGF, lo = t->track_lon[i] / 100.0f * DEGF;
        float vx = cosf(la) * cosf(lo), vy = cosf(la) * sinf(lo), vz = sinf(la);
        float e = (vx * east.x + vy * east.y + vz * east.z) * k;
        float n = (vx * north.x + vy * north.y + vz * north.z) * k;
        float o = vx * out.x + vy * out.y + vz * out.z;
        bool visible = o > 0 || (e * e + n * n) > 1.0f;
        int32_t x = cx + (int32_t)(e * radius), y = cy - (int32_t)(n * radius);
        if(visible && prev) {
            hh_bg(canvas, app);
            canvas_draw_line(canvas, px, py + 1, x, y + 1);
            hh_fg(canvas, app);
            canvas_draw_line(canvas, px, py, x, y);
        }
        prev = visible;
        px = x;
        py = y;
    }

    // Accueil et satellite
    float hx = cosf(t->obs.lat) * cosf(t->obs.lon), hy = cosf(t->obs.lat) * sinf(t->obs.lon), hz = sinf(t->obs.lat);
    if(hx * out.x + hy * out.y + hz * out.z > 0) {
        draw_home(
            canvas,
            app,
            cx + (int32_t)((hx * east.x + hy * east.y + hz * east.z) * radius),
            cy - (int32_t)((hx * north.x + hy * north.y + hz * north.z) * radius));
    }
    float vx = cosf(t->now.lat) * cosf(t->now.lon), vy = cosf(t->now.lat) * sinf(t->now.lon), vz = sinf(t->now.lat);
    float o = vx * out.x + vy * out.y + vz * out.z;
    float e = (vx * east.x + vy * east.y + vz * east.z) * k, n = (vx * north.x + vy * north.y + vz * north.z) * k;
    if(o > 0 || e * e + n * n > 1.0f) {
        draw_station(canvas, app, cx + (int32_t)(e * radius), cy - (int32_t)(n * radius));
    }
}

static void draw_globe_view(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    char buf[32];
    float lat0 = t->zoom ? t->obs.lat : t->now.lat;
    float lon0 = t->zoom ? t->obs.lon : t->now.lon;
    if(lat0 > 60.0f * DEGF) lat0 = 60.0f * DEGF;
    if(lat0 < -60.0f * DEGF) lat0 = -60.0f * DEGF;
    draw_globe(canvas, app, 34, 32, 31, lat0, lon0);

    int32_t x = 72;
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, x, 9, short_name(&t->sat));
    canvas_set_font(canvas, FontSecondary);
    float lat = t->now.lat / DEGF, lon = t->now.lon / DEGF;
    snprintf(buf, sizeof(buf), "%.2f%c", (double)fabsf(lat), lat >= 0 ? 'N' : 'S');
    canvas_draw_str(canvas, x, 20, buf);
    snprintf(buf, sizeof(buf), "%.2f%c", (double)fabsf(lon), lon >= 0 ? 'E' : 'W');
    canvas_draw_str(canvas, x, 29, buf);
    snprintf(buf, sizeof(buf), "%u km", (unsigned)(t->now.alt + 0.5f));
    canvas_draw_str(canvas, x, 38, buf);
    snprintf(buf, sizeof(buf), "%.2f km/s", (double)t->now.speed);
    canvas_draw_str(canvas, x, 47, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, x, 56, t->now.sunlit ? "SUNLIT" : "IN SHADOW");
    canvas_draw_str(canvas, x, 64, t->zoom ? "OK: follow" : "OK: home");
}

// Ecran de veille : la Terre tourne, etoiles fixes, satellite a sa position reelle
static void draw_spinning_earth(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    hh_fg(canvas, app);
    uint32_t seed = 12345;
    for(int32_t i = 0; i < 40; i++) {
        seed = seed * 1103515245u + 12345u;
        int32_t x = (seed >> 8) % HH_W, y = (seed >> 20) % HH_H;
        int32_t dx = x - 64, dy = y - 32;
        if(dx * dx + dy * dy > 33 * 33 && ((app->ticks + i * 7) % 50) != 0) canvas_draw_dot(canvas, x, y);
    }
    draw_globe(canvas, app, 64, 32, 31, 20.0f * DEGF, fmodf(t->spin, 360.0f) * DEGF - 3.14159265f);
}

/* ---------- Points d'entree ---------- */

void space_draw(Canvas* canvas, App* app) {
    TrackerState* t = &app->s.tracker;
    hh_fg(canvas, app);
    if(!t->sat_ok) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 30, AlignCenter, AlignBottom, "Bad or decayed TLE");
        canvas_draw_str_aligned(canvas, 64, 42, AlignCenter, AlignBottom, "Left/Right: other satellite");
        return;
    }
    if(t->now_t == 0) return;
    if(app->mode == ModeGlobe) {
        draw_spinning_earth(canvas, app);
        return;
    }
    switch(t->view) {
    case 0:
        draw_map(canvas, app);
        break;
    case 1:
        draw_data(canvas, app);
        break;
    case 2:
        draw_passes(canvas, app);
        break;
    case 3:
        draw_sky(canvas, app);
        break;
    default:
        draw_globe_view(canvas, app);
        break;
    }
}

void space_input(App* app, InputKey key, InputType type) {
    TrackerState* t = &app->s.tracker;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(app->mode == ModeGlobe) return;
    switch(key) {
    case InputKeyLeft:
    case InputKeyRight:
        if(t->count < 2) break;
        t->index = key == InputKeyRight ? (t->index + 1) % t->count : (t->index + t->count - 1) % t->count;
        select_satellite(app);
        break;
    case InputKeyDown:
        t->view = (t->view + 1) % 5;
        t->zoom = false;
        break;
    case InputKeyUp:
        t->view = (t->view + 4) % 5;
        t->zoom = false;
        break;
    case InputKeyOk:
        if(t->view == 2 || t->view == 3) {
            if(t->search.count) t->pass_sel = (t->pass_sel + 1) % t->search.count;
        } else if(t->view == 0 || t->view == 4) {
            t->zoom = !t->zoom;
        }
        break;
    default:
        break;
    }
}

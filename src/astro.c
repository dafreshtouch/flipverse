/*
 * Flippywood - src/astro.c
 * Utilise par : FW Space & Clock
 *
 * Utilitaires d'astronomie : planetes (systeme solaire et ciel de ce soir), heure de Mars
 * avec les sols des rovers, distance des sondes Voyager. Tout est calcule localement.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

// Calculs volontairement en double (temps, distances astronomiques) : pas d'alerte pour ces melanges
#pragma GCC diagnostic ignored "-Wdouble-promotion"
#include <math.h>

#define DEGF (3.14159265f / 180.0f)
#define AU_KM D(149597870.7)
#define C_KMS D(299792.458)

/* ---------- Temps ---------- */

// Temps courant en secondes UTC, avec la fraction de seconde (pour les compteurs qui defilent)
static double now_seconds(App* app) {
    AstroState* a = &app->s.astro;
    uint8_t second;
    int32_t m = hh_now_utc(app, &second);
    if(second != a->last_sec) {
        a->last_sec = second;
        a->sub_ticks = 0;
    }
    return (double)m * 60.0 + second + a->sub_ticks * (HH_TICK_MS / D(1000.0));
}

static double jd_of(double unix_s) {
    return D(2440587.5) + unix_s / D(86400.0);
}

/* ---------- Planetes : elements de Standish (JPL), valables 1800-2050 ---------- */

typedef struct {
    const char* name;
    float a, e, i, l, w, o; // UA, -, degres
    float da, de, di, dl, dw, dob; // par siecle
} Elements;

static const Elements planets[9] = {
    {"Mercury", 0.38709927f, 0.20563593f, 7.00497902f, 252.25032350f, 77.45779628f, 48.33076593f,
     0.00000037f, 0.00001906f, -0.00594749f, 149472.67411175f, 0.16047689f, -0.12534081f},
    {"Venus", 0.72333566f, 0.00677672f, 3.39467605f, 181.97909950f, 131.60246718f, 76.67984255f,
     0.00000390f, -0.00004107f, -0.00078890f, 58517.81538729f, 0.00268329f, -0.27769418f},
    {"Earth", 1.00000261f, 0.01671123f, -0.00001531f, 100.46457166f, 102.93768193f, 0.0f,
     0.00000562f, -0.00004392f, -0.01294668f, 35999.37244981f, 0.32327364f, 0.0f},
    {"Mars", 1.52371034f, 0.09339410f, 1.84969142f, -4.55343205f, -23.94362959f, 49.55953891f,
     0.00001847f, 0.00007882f, -0.00813131f, 19140.30268499f, 0.44441088f, -0.29257343f},
    {"Jupiter", 5.20288700f, 0.04838624f, 1.30439695f, 34.39644051f, 14.72847983f, 100.47390909f,
     -0.00011607f, -0.00013253f, -0.00183714f, 3034.74612775f, 0.21252668f, 0.20469106f},
    {"Saturn", 9.53667594f, 0.05386179f, 2.48599187f, 49.95424423f, 92.59887831f, 113.66242448f,
     -0.00125060f, -0.00050991f, 0.00193609f, 1222.49362201f, -0.41897216f, -0.28867794f},
    {"Uranus", 19.18916464f, 0.04725744f, 0.77263783f, 313.23810451f, 170.95427630f, 74.01692503f,
     -0.00196176f, -0.00004397f, -0.00242939f, 428.48202785f, 0.40805281f, 0.04240589f},
    {"Neptune", 30.06992276f, 0.00859048f, 1.77004347f, -55.12002969f, 44.96476227f, 131.78422574f,
     0.00026291f, 0.00005105f, 0.00035372f, 218.45945325f, -0.32241464f, -0.00508664f},
    {NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
#define PLANET_EARTH 2

// Position heliocentrique, ecliptique J2000, en UA
static void planet_xyz(uint8_t k, double jd, Vec3* out) {
    const Elements* p = &planets[k];
    float t = (float)((jd - D(2451545.0)) / D(36525.0));
    float a = p->a + p->da * t, e = p->e + p->de * t, inc = (p->i + p->di * t) * DEGF;
    float node = (p->o + p->dob * t) * DEGF;
    float peri = p->w + p->dw * t;
    double l = (double)p->l + (double)p->dl * t;
    float m = (float)sat_dmod(l - peri, 360.0);
    if(m > 180.0f) m -= 360.0f;
    if(m < -180.0f) m += 360.0f;
    m *= DEGF;
    float w = peri * DEGF - node;
    float ea = m + e * sinf(m);
    for(int32_t i = 0; i < 6; i++) ea -= (ea - e * sinf(ea) - m) / (1.0f - e * cosf(ea));
    float xp = a * (cosf(ea) - e), yp = a * sqrtf(1.0f - e * e) * sinf(ea);
    float cw = cosf(w), sw = sinf(w), co = cosf(node), so = sinf(node), ci = cosf(inc), si = sinf(inc);
    out->x = (cw * co - sw * so * ci) * xp + (-sw * co - cw * so * ci) * yp;
    out->y = (cw * so + sw * co * ci) * xp + (-sw * so + cw * co * ci) * yp;
    out->z = (sw * si) * xp + (cw * si) * yp;
}

static float vec_len(const Vec3* v) {
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

// Hauteur et azimut d'un astre (vecteur geocentrique ecliptique) vu de la Home zone
static void horizontal(const App* app, const Vec3* geo, double jd, float* alt, float* az) {
    const float eps = 23.43928f * DEGF;
    float x = geo->x, y = geo->y * cosf(eps) - geo->z * sinf(eps), z = geo->y * sinf(eps) + geo->z * cosf(eps);
    float ra = atan2f(y, x), dec = atan2f(z, sqrtf(x * x + y * y));
    const Zone* zone = zone_get(app->zone_home);
    float lat = zone->lat / 100.0f * DEGF, lon = zone->lon / 100.0f * DEGF;
    float ha = sat_gmst(jd) + lon - ra;
    float sa = sinf(dec) * sinf(lat) + cosf(dec) * cosf(lat) * cosf(ha);
    *alt = asinf(sa);
    float a = atan2f(-cosf(dec) * sinf(ha), sinf(dec) * cosf(lat) - cosf(dec) * sinf(lat) * cosf(ha));
    *az = a < 0 ? a + 2.0f * 3.14159265f : a;
}

static void sun_horizontal(const App* app, double jd, float* alt, float* az) {
    Vec3 earth, geo;
    planet_xyz(PLANET_EARTH, jd, &earth);
    geo.x = -earth.x;
    geo.y = -earth.y;
    geo.z = -earth.z;
    horizontal(app, &geo, jd, alt, az);
}

/* ---------- Ecrans communs ---------- */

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

static const char* const month_short[12] =
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

static const char* compass8(float az) {
    static const char* const pts[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int32_t d = (int32_t)(az / DEGF + 22.5f);
    return pts[((d % 360) + 360) % 360 / 45];
}

/* ---------- Planetes : systeme solaire vu de dessus ---------- */

static void draw_orrery(Canvas* canvas, App* app, double jd) {
    AstroState* a = &app->s.astro;
    const int32_t cx = 32, cy = 32;
    uint8_t first = a->outer ? 4 : 0, last = a->outer ? 7 : 3;
    float scale = a->outer ? 30.0f / 30.4f : 30.0f / 1.67f; // pixels par UA

    hh_fg(canvas, app);
    // Soleil
    canvas_draw_disc(canvas, cx, cy, a->outer ? 1 : 2);
    // Orbites (ellipses reelles, en pointilles) et planetes
    for(uint8_t k = first; k <= last; k++) {
        float period = 36525.0f * 360.0f / planets[k].dl; // jours
        for(int32_t s = 0; s < 64; s++) {
            Vec3 p;
            planet_xyz(k, jd + period * s / 64.0f, &p);
            canvas_draw_dot(canvas, cx + (int32_t)(p.x * scale), cy - (int32_t)(p.y * scale));
        }
        Vec3 p;
        planet_xyz(k, jd, &p);
        int32_t x = cx + (int32_t)(p.x * scale), y = cy - (int32_t)(p.y * scale);
        int32_t r = (k == 4 || k == 5) ? 2 : 1;
        hh_bg(canvas, app);
        canvas_draw_disc(canvas, x, y, r + 1);
        hh_fg(canvas, app);
        canvas_draw_disc(canvas, x, y, r);
        if(k == 5) canvas_draw_line(canvas, x - 4, y + 1, x + 4, y - 1); // anneaux
        if(k == PLANET_EARTH) canvas_draw_circle(canvas, x, y, 3);
    }
    if(a->outer) {
        // Orbite de la Terre, pour l'echelle
        Vec3 e;
        planet_xyz(PLANET_EARTH, jd, &e);
        canvas_draw_circle(canvas, cx, cy, (int32_t)(scale + 0.5f));
    }
    // Direction du point vernal (longitude 0)
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 59, cy + 3, ">");

    // Distances depuis la Terre et temps-lumiere
    Vec3 earth;
    planet_xyz(PLANET_EARTH, jd, &earth);
    char buf[32];
    int32_t row = 0;
    canvas_set_font(canvas, FontBatteryPercent);
    for(uint8_t k = a->outer ? 4 : 0; k <= (a->outer ? 7 : 3); k++) {
        if(k == PLANET_EARTH) continue;
        Vec3 p;
        planet_xyz(k, jd, &p);
        Vec3 d = {p.x - earth.x, p.y - earth.y, p.z - earth.z};
        const char* name = planets[k].name;
        float au = vec_len(&d);
        float minutes = au * (float)(AU_KM / C_KMS) / 60.0f;
        int32_t y = 18 + row * 13;
        canvas_draw_str(canvas, 64, y, name);
        if(minutes < 100.0f) {
            snprintf(buf, sizeof(buf), "%.2fAU %.0fm", (double)au, (double)minutes);
        } else {
            snprintf(buf, sizeof(buf), "%.1fAU %.1fh", (double)au, (double)(minutes / 60.0f));
        }
        canvas_draw_str(canvas, 68, y + 7, buf);
        row++;
    }
    if(!a->outer) {
        Vec3 d = {-earth.x, -earth.y, -earth.z};
        float au = vec_len(&d);
        int32_t y = 18 + row * 13;
        canvas_draw_str(canvas, 64, y, "Sun");
        snprintf(buf, sizeof(buf), "%.3fAU %.1fm", (double)au, (double)(au * (float)(AU_KM / C_KMS) / 60.0f));
        canvas_draw_str(canvas, 68, y + 7, buf);
    }
}

/* ---------- Planetes : ciel de ce soir ---------- */

static void draw_tonight(Canvas* canvas, App* app, double jd) {
    char buf[40];
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, 44, 18, "NOW");
    canvas_draw_str(canvas, 74, 18, "BEST TIME");
    canvas_draw_line(canvas, 0, 19, HH_W - 1, 19);
    // Planetes visibles a l'oeil nu ; nuit a venir echantillonnee toutes les 20 min sur 18 h
    for(uint8_t k = 0, row = 0; k < 6; k++) {
        if(k == PLANET_EARTH) continue;
        float best_alt = -1.0f, best_az = 0;
        double best_t = 0;
        for(int32_t s = 0; s <= 54; s++) {
            double t = jd + s / D(72.0);
            float sun_alt, sun_az;
            sun_horizontal(app, t, &sun_alt, &sun_az);
            if(sun_alt > -6.0f * DEGF) continue;
            Vec3 p, e;
            planet_xyz(k, t, &p);
            planet_xyz(PLANET_EARTH, t, &e);
            Vec3 g = {p.x - e.x, p.y - e.y, p.z - e.z};
            float alt, az;
            horizontal(app, &g, t, &alt, &az);
            if(alt > best_alt) {
                best_alt = alt;
                best_az = az;
                best_t = t;
            }
        }
        // Position actuelle
        Vec3 p, e;
        planet_xyz(k, jd, &p);
        planet_xyz(PLANET_EARTH, jd, &e);
        Vec3 g = {p.x - e.x, p.y - e.y, p.z - e.z};
        float alt, az;
        horizontal(app, &g, jd, &alt, &az);

        int32_t y = 28 + row * 9;
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 1, y, planets[k].name);
        canvas_set_font(canvas, FontBatteryPercent);
        if(alt > 0) {
            snprintf(buf, sizeof(buf), "%ld %s", (long)(alt / DEGF + 0.5f), compass8(az));
        } else {
            snprintf(buf, sizeof(buf), "down");
        }
        canvas_draw_str(canvas, 44, y, buf);
        if(best_alt > 10.0f * DEGF) {
            int32_t local = (int32_t)((best_t - D(2440587.5)) * D(86400.0)) / 60;
            local += zone_offset_at(app->zone_home, local);
            snprintf(
                buf,
                sizeof(buf),
                "%02ld:%02ld %ld %s",
                (long)((local / 60) % 24),
                (long)(local % 60),
                (long)(best_alt / DEGF + 0.5f),
                compass8(best_az));
        } else {
            snprintf(buf, sizeof(buf), "not tonight");
        }
        canvas_draw_str(canvas, 74, y, buf);
        row++;
    }
}

static void planets_draw(Canvas* canvas, App* app) {
    AstroState* a = &app->s.astro;
    double now = now_seconds(app) + a->offset_days * D(86400.0);
    double jd = jd_of(now);
    char title[24], date[24];
    int32_t days = (int32_t)sat_dfloor(now / D(86400.0));
    int32_t y, m, d;
    cal_date(days, &y, &m, &d);
    snprintf(date, sizeof(date), "%ld %s %ld", (long)d, month_short[(m - 1) % 12], (long)y);
    if(a->view == 0) {
        snprintf(title, sizeof(title), "PLANETS");
        header(canvas, app, title, date);
        draw_orrery(canvas, app, jd);
        if(a->offset_days) {
            canvas_set_font(canvas, FontBatteryPercent);
            snprintf(title, sizeof(title), "%+ldd", (long)a->offset_days);
            canvas_draw_str(canvas, 1, 63, title);
        }
    } else {
        header(canvas, app, "TONIGHT", zone_get(app->zone_home)->name);
        draw_tonight(canvas, app, jd);
    }
}

/* ---------- Mars : heure martienne (Allison & McEwen 2000, comme Mars24 de la NASA) ---------- */

typedef struct {
    const char* name;
    double landing_unix; // atterrissage (heure du vaisseau)
    float lon_east; // longitude du site d'atterrissage, reference de l'heure locale
} Rover;

static const Rover rovers[2] = {
    {"Curiosity", D(1344230079.0), 137.4417f}, // 6 aout 2012 05:14:39 UTC, cratere Gale
    {"Perseverance", D(1613681029.0), 77.4509f}, // 18 fevrier 2021 20:43:49 UTC, cratere Jezero
};

static double mars_msd(double unix_s) {
    double jd_tt = jd_of(unix_s) + D(69.184) / D(86400.0); // TT - UTC depuis 2017
    return (jd_tt - D(2405522.0028779)) / D(1.0274912517);
}

static int32_t rover_sol(const Rover* r, double unix_s) {
    double lon = r->lon_east / D(360.0);
    return (int32_t)(sat_dfloor(mars_msd(unix_s) + lon) - sat_dfloor(mars_msd(r->landing_unix) + lon));
}

static void fmt_mars_time(char* out, size_t size, double hours, bool seconds) {
    hours = sat_dmod(hours, D(24.0));
    if(hours < 0) hours += 24.0;
    int32_t s = (int32_t)(hours * D(3600.0));
    if(seconds) {
        snprintf(out, size, "%02ld:%02ld:%02ld", (long)(s / 3600), (long)(s / 60 % 60), (long)(s % 60));
    } else {
        snprintf(out, size, "%02ld:%02ld", (long)(s / 3600), (long)(s / 60 % 60));
    }
}

// Longitude solaire aereocentrique Ls (degres) : 0 = equinoxe de printemps nord
static float mars_ls(double unix_s) {
    double d = jd_of(unix_s) + D(69.184) / D(86400.0) - D(2451545.0);
    float m = (float)sat_dmod(D(19.3871) + D(0.52402073) * d, D(360.0)) * DEGF;
    float afms = (float)sat_dmod(D(270.3871) + D(0.524038496) * d, D(360.0));
    float eq = (10.691f + 3.0e-7f * (float)d) * sinf(m) + 0.623f * sinf(2 * m) + 0.050f * sinf(3 * m) +
               0.005f * sinf(4 * m) + 0.0005f * sinf(5 * m);
    float ls = fmodf(afms + eq, 360.0f);
    return ls < 0 ? ls + 360.0f : ls;
}

// Annee martienne (numerotation de Clancy : l'annee 1 commence le 11 avril 1955)
static int32_t mars_year(double unix_s, float ls) {
    double f = (unix_s - D(1612656000.0)) / D(86400.0) / D(686.9726); // 7 fevrier 2021 = debut de l'annee 36
    int32_t n = (int32_t)sat_dfloor(f);
    double frac = f - n;
    if(ls < 90.0f && frac > 0.75) n++;
    if(ls > 270.0f && frac < 0.25) n--;
    return 36 + n;
}

static void mars_draw(Canvas* canvas, App* app) {
    char buf[40], hm[16];
    double now = now_seconds(app);
    double msd = mars_msd(now);
    float ls = mars_ls(now);
    static const char* const seasons[4] = {"spring", "summer", "autumn", "winter"};
    snprintf(buf, sizeof(buf), "MY%ld Ls %ld", (long)mars_year(now, ls), (long)ls);
    header(canvas, app, "MARS TIME", buf);

    fmt_mars_time(hm, sizeof(hm), msd * D(24.0), true);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 64, 29, AlignCenter, AlignBottom, hm);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "MTC  sol %ld", (long)sat_dfloor(msd));
    canvas_draw_str_aligned(canvas, 64, 37, AlignCenter, AlignBottom, buf);

    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < 2; i++) {
        const Rover* r = &rovers[i];
        int32_t y = 46 + i * 9;
        canvas_draw_str(canvas, 1, y, r->name);
        snprintf(buf, sizeof(buf), "sol %ld", (long)rover_sol(r, now));
        canvas_draw_str_aligned(canvas, 97, y, AlignRight, AlignBottom, buf);
        fmt_mars_time(hm, sizeof(hm), msd * D(24.0) + r->lon_east / D(15.0), false);
        canvas_draw_str_aligned(canvas, 127, y, AlignRight, AlignBottom, hm);
    }

    // Distance Terre - Mars : delai des communications
    double jd = jd_of(now);
    Vec3 e, m;
    planet_xyz(PLANET_EARTH, jd, &e);
    planet_xyz(3, jd, &m);
    Vec3 d = {m.x - e.x, m.y - e.y, m.z - e.z};
    int32_t light = (int32_t)(vec_len(&d) * (float)(AU_KM / C_KMS));
    snprintf(
        buf,
        sizeof(buf),
        "Light %ldm%02lds   N. %s",
        (long)(light / 60),
        (long)(light % 60),
        seasons[(int32_t)(ls / 90.0f) % 4]);
    canvas_draw_str(canvas, 1, 64, buf);
}

/* ---------- Voyager ---------- */

typedef struct {
    const char* name;
    double launch_unix;
    float lon, lat; // direction (ecliptique J2000, degres)
    double ref_unix; // instant de calage
    double ref_au; // distance au Soleil a cet instant
    double speed_au_yr;
} Probe;

// Cale sur les distances publiees par la NASA : Voyager 1 a un jour-lumiere de la Terre le
// 18 novembre 2026 a 10:16:07 UTC ; Voyager 2 a 143,16087 UA le 24 aout 2026 a 15:40 UTC.
static const Probe probes[2] = {
    {"VOYAGER 1", D(242312160.0), 256.098f, 34.880f, D(1794996967.0), D(172.38331), D(3.57559)},
    {"VOYAGER 2", D(240935340.0), 290.169f, -38.816f, D(1787586000.0), D(143.75341), D(3.23386)},
};

// Distance de la sonde au Soleil (UA) : elle s'eloigne en ligne droite a vitesse constante
static double probe_r_sun(const Probe* p, double unix_s) {
    return p->ref_au + p->speed_au_yr * (unix_s - p->ref_unix) / (D(86400.0) * D(365.25));
}

static double probe_earth_km(const Probe* p, double unix_s) {
    double r = probe_r_sun(p, unix_s);
    float lo = p->lon * DEGF, la = p->lat * DEGF;
    double ux = cosf(la) * cosf(lo), uy = cosf(la) * sinf(lo), uz = sinf(la);
    // Terre : positions calculees aux minutes rondes, interpolees entre les deux (compteur fluide)
    double t0 = sat_dfloor(unix_s / D(60.0)) * D(60.0);
    Vec3 e0, e1;
    planet_xyz(PLANET_EARTH, jd_of(t0), &e0);
    planet_xyz(PLANET_EARTH, jd_of(t0 + D(60.0)), &e1);
    double f = (unix_s - t0) / D(60.0);
    double ex = e0.x + (e1.x - e0.x) * f, ey = e0.y + (e1.y - e0.y) * f, ez = e0.z + (e1.z - e0.z) * f;
    double dx = ux * r - ex, dy = uy * r - ey, dz = uz * r - ez;
    return sat_dsqrt(dx * dx + dy * dy + dz * dz) * AU_KM;
}

static void voyager_draw(Canvas* canvas, App* app) {
    AstroState* a = &app->s.astro;
    const Probe* p = &probes[a->which % 2];
    char buf[40];
    double now = now_seconds(app);

    // Age de la mission
    int32_t days = (int32_t)((now - p->launch_unix) / D(86400.0));
    int32_t years = (int32_t)(days / D(365.2425));
    snprintf(buf, sizeof(buf), "%ld y %ld d", (long)years, (long)(days - (int32_t)(years * D(365.2425))));
    header(canvas, app, p->name, buf);

    double km = probe_earth_km(p, now);
    double rate = (probe_earth_km(p, now + D(600.0)) - km) / D(10.0); // km par minute
    // Distance en milliards de km, chiffres qui defilent
    uint64_t whole = (uint64_t)km;
    snprintf(buf, sizeof(buf), "%llu", (unsigned long long)whole);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 64, 29, AlignCenter, AlignBottom, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "km from Earth  %+.1f km/s", rate / 60.0);
    canvas_draw_str_aligned(canvas, 64, 37, AlignCenter, AlignBottom, buf);

    canvas_set_font(canvas, FontSecondary);
    int32_t light = (int32_t)(km / C_KMS);
    snprintf(buf, sizeof(buf), "Light time %ldh %02ldm %02lds", (long)(light / 3600), (long)(light / 60 % 60), (long)(light % 60));
    canvas_draw_str(canvas, 1, 46, buf);

    snprintf(buf, sizeof(buf), "%.2f AU  (Sun %.2f AU)", km / AU_KM, probe_r_sun(p, now));
    canvas_draw_str(canvas, 1, 55, buf);

    // Une commande envoyee maintenant arrive a...
    int32_t arrive = (int32_t)(now + light) / 60;
    int32_t local = arrive + zone_offset_at(app->zone_home, arrive);
    int32_t y, m, d;
    cal_date(local / 1440, &y, &m, &d);
    snprintf(
        buf,
        sizeof(buf),
        "Sent now: arrives %ld %s %02ld:%02ld",
        (long)d,
        month_short[(m - 1) % 12],
        (long)((local / 60) % 24),
        (long)(local % 60));
    canvas_draw_str(canvas, 1, 64, buf);
}

/* ---------- Points d'entree ---------- */

void astro_enter(App* app) {
    AstroState* a = &app->s.astro;
    memset(a, 0, sizeof(*a));
    a->last_sec = 0xFF;
}

void astro_tick(App* app) {
    AstroState* a = &app->s.astro;
    if(a->sub_ticks < 19) a->sub_ticks++;
    if(a->hold) a->offset_days += a->hold;
}

void astro_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    if(app->mode == ModePlanets) {
        planets_draw(canvas, app);
    } else if(app->mode == ModeMars) {
        mars_draw(canvas, app);
    } else {
        voyager_draw(canvas, app);
    }
}

void astro_input(App* app, InputKey key, InputType type) {
    AstroState* a = &app->s.astro;
    if(app->mode == ModePlanets) {
        // Gauche / Droite : voyager dans le temps (maintenir pour accelerer)
        if(key == InputKeyLeft || key == InputKeyRight) {
            int32_t step = a->outer ? 30 : 2;
            if(type == InputTypePress || type == InputTypeShort) {
                if(type == InputTypeShort) a->offset_days += key == InputKeyRight ? step : -step;
            } else if(type == InputTypeLong) {
                a->hold = key == InputKeyRight ? step / 2 + 1 : -(step / 2 + 1);
            } else if(type == InputTypeRelease) {
                a->hold = 0;
            }
            return;
        }
        if(type != InputTypeShort) return;
        if(key == InputKeyUp || key == InputKeyDown) {
            a->view = !a->view;
        } else if(key == InputKeyOk) {
            if(a->offset_days) {
                a->offset_days = 0;
            } else {
                a->outer = !a->outer;
            }
        }
        return;
    }
    if(type != InputTypeShort) return;
    if(app->mode == ModeVoyager && (key == InputKeyLeft || key == InputKeyRight || key == InputKeyOk)) {
        a->which = !a->which;
    }
}

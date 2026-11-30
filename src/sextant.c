/*
 * Flipverse - src/sextant.c
 * Utilise par : Sextant
 *
 * Le ciel et la navigation astronomique, depuis la Home zone :
 * - Star finder : les 57 etoiles de navigation et Polaris, hauteur et direction maintenant,
 *   en liste (les plus brillantes d'abord) ou sur une carte du ciel ;
 * - Noon sight : latitude par la hauteur du Soleil a midi, lue au sextant, avec les
 *   corrections de l'almanach (index, depression, refraction, parallaxe, demi-diametre) ;
 * - Astro clock : UTC, jour julien, temps sideral, equation du temps, temps GPS, Unix ;
 * - Meteors : calendrier des essaims d'etoiles filantes, hauteur du radiant, Lune au pic.
 * Les calculs sont dans celestial.c.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define SX_RAD (3.14159265f / 180.0f)

typedef struct {
    const char* name;
    const char* con; // constellation (abreviation IAU)
    float ra, dec; // J2000, degres
    int8_t mag10;
} Star;

static const Star stars[] = {
#include "stars.inc"
};
#define STAR_COUNT COUNT_OF(stars)

// Positions du moment, recalculees chaque seconde
static float star_alt[STAR_COUNT], star_az[STAR_COUNT];
static float star_ra[STAR_COUNT], star_dec[STAR_COUNT]; // equinoxe de la date
static uint8_t visible[STAR_COUNT];
static uint8_t visible_count;
static float sun_alt_now;

static const char* const compass16[16] = {
    "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};

static const char* compass(float az) {
    return compass16[(int32_t)((az + 11.25f) / 22.5f) % 16];
}

static int32_t now_unix(const App* app) {
    uint8_t second;
    int32_t minutes = hh_now_utc(app, &second);
    return minutes * 60 + second;
}

static float home_lat(const App* app) {
    return zone_get(app->zone_home)->lat / 100.0f;
}

static float home_lon(const App* app) {
    return zone_get(app->zone_home)->lon / 100.0f;
}

// "N 50°46.7'" : degres et minutes au dixieme ; renvoie la largeur dessinee
static int32_t draw_dm(Canvas* canvas, int32_t x, int32_t y, float value, const char* pos, const char* neg, int32_t cap) {
    char a[16], b[16];
    long tenths = lroundf(fabsf(value) * 600.0f);
    snprintf(a, sizeof(a), "%s%s%ld", value < 0.0f ? neg : pos, (pos[0] || neg[0]) ? " " : "", tenths / 600);
    snprintf(b, sizeof(b), "%02ld.%ld'", (tenths % 600) / 10, tenths % 10);
    canvas_draw_str(canvas, x, y, a);
    int32_t x2 = tools_degree_mark(canvas, x + canvas_string_width(canvas, a), y, cap);
    canvas_draw_str(canvas, x2, y, b);
    return x2 + canvas_string_width(canvas, b) - x;
}

static void fmt_mag(char* out, size_t size, int8_t mag10) {
    int32_t m = mag10 < 0 ? -mag10 : mag10;
    snprintf(out, size, "%s%ld.%ld", mag10 < 0 ? "-" : "", (long)(m / 10), (long)(m % 10));
}

/* =====================================================================
 * Star finder
 * Haut / Bas : etoile ; OK : liste / carte du ciel
 * ===================================================================== */

#define SKY_CX 32
#define SKY_CY 33
#define SKY_R  29

static void stars_update(App* app) {
    CelTime t = cel_time(now_unix(app));
    float T = cel_centuries(t);
    float lst = cel_gmst(t) + home_lon(app), lat = home_lat(app);
    visible_count = 0;
    for(uint8_t i = 0; i < STAR_COUNT; i++) {
        if(app->ticks == 0 || star_ra[i] == 0.0f) cel_precess(stars[i].ra, stars[i].dec, T, &star_ra[i], &star_dec[i]);
        cel_altaz(star_ra[i], star_dec[i], lst, lat, &star_alt[i], &star_az[i]);
        if(star_alt[i] > 0.0f) visible[visible_count++] = i; // le catalogue est deja trie par eclat
    }
    CelSun sun;
    float az;
    cel_sun(t, &sun);
    cel_altaz(sun.ra, sun.dec, lst, lat, &sun_alt_now, &az);
}

// Position de l'etoile choisie dans la liste des etoiles visibles (ou 0)
static uint8_t selected_rank(const App* app) {
    for(uint8_t i = 0; i < visible_count; i++)
        if(visible[i] == app->s.tool.field) return i;
    return 0;
}

static void draw_star_list(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    char buf[32], val[16];
    snprintf(buf, sizeof(buf), "%s%u up, %s", sun_alt_now > -6.0f ? "daylight, " : "", (unsigned)visible_count, zone_get(app->zone_home)->code);
    tools_header(canvas, app, "STARS", buf);
    if(!visible_count) {
        canvas_draw_str(canvas, 2, 30, "No navigational star up");
        return;
    }
    uint8_t rank = selected_rank(app);
    if(rank < t->top) t->top = rank;
    if(rank >= t->top + 5) t->top = rank - 4;
    for(uint8_t row = 0; row < 5 && t->top + row < visible_count; row++) {
        uint8_t i = visible[t->top + row];
        int32_t y = 11 + row * 10;
        hh_fg(canvas, app);
        if(i == t->field) {
            canvas_draw_rbox(canvas, 0, y, HH_W, 10, 2);
            hh_bg(canvas, app);
        }
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 3, y + 8, stars[i].name);
        fmt_mag(val, sizeof(val), stars[i].mag10);
        canvas_draw_str_aligned(canvas, 74, y + 8, AlignRight, AlignBottom, val);
        snprintf(buf, sizeof(buf), "%ld", lroundf(star_alt[i]));
        canvas_draw_str_aligned(canvas, 96, y + 8, AlignRight, AlignBottom, buf);
        tools_degree_mark(canvas, 96, y + 8, 7);
        canvas_draw_str_aligned(canvas, 125, y + 8, AlignRight, AlignBottom, compass(star_az[i]));
    }
    hh_fg(canvas, app);
}

static void draw_star_sky(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    char buf[32], val[16];
    hh_fg(canvas, app);
    canvas_draw_circle(canvas, SKY_CX, SKY_CY, SKY_R);
    canvas_draw_dot(canvas, SKY_CX, SKY_CY);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, SKY_CX, 7, AlignCenter, AlignBottom, "N");
    canvas_draw_str(canvas, SKY_CX + SKY_R - 3, SKY_CY + 3, "E");
    canvas_draw_str(canvas, SKY_CX - SKY_R, SKY_CY + 3, "W");
    for(uint8_t v = 0; v < visible_count; v++) {
        uint8_t i = visible[v];
        float r = SKY_R * (90.0f - star_alt[i]) / 90.0f;
        int32_t x = SKY_CX + (int32_t)(r * sinf(star_az[i] * SX_RAD));
        int32_t y = SKY_CY - (int32_t)(r * cosf(star_az[i] * SX_RAD));
        if(stars[i].mag10 < 5) {
            canvas_draw_disc(canvas, x, y, 1);
        } else if(stars[i].mag10 < 15) {
            canvas_draw_box(canvas, x, y, 2, 2);
        } else {
            canvas_draw_dot(canvas, x, y);
        }
        if(i == t->field) canvas_draw_circle(canvas, x, y, 4);
    }

    // Fiche de l'etoile choisie
    int32_t x = 67;
    if(!visible_count) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, x, 20, "No star up");
        return;
    }
    uint8_t i = t->field;
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, x, 9, stars[i].name);
    canvas_set_font(canvas, FontSecondary);
    fmt_mag(val, sizeof(val), stars[i].mag10);
    snprintf(buf, sizeof(buf), "%s  mag %s", stars[i].con, val);
    canvas_draw_str(canvas, x, 20, buf);
    canvas_draw_str(canvas, x, 31, "Alt");
    draw_dm(canvas, x + 18, 31, star_alt[i], "", "-", 7);
    canvas_draw_str(canvas, x, 42, "Az");
    snprintf(buf, sizeof(buf), "%ld", lroundf(star_az[i]));
    canvas_draw_str(canvas, x + 18, 42, buf);
    int32_t xd = tools_degree_mark(canvas, x + 18 + canvas_string_width(canvas, buf), 42, 7);
    canvas_draw_str(canvas, xd + 2, 42, compass(star_az[i]));
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str(canvas, x, 52, sun_alt_now > -6.0f ? "Sky too bright" : "Night sky");
    canvas_draw_str(canvas, x, 62, "OK list");
}

static void star_move(App* app, int32_t delta) {
    ToolState* t = &app->s.tool;
    if(!visible_count) return;
    int32_t rank = (int32_t)selected_rank(app) + delta;
    if(rank < 0) rank = visible_count - 1;
    if(rank >= visible_count) rank = 0;
    t->field = visible[rank];
}

/* =====================================================================
 * Noon sight : latitude par la meridienne du Soleil (bord inferieur)
 * Haut / Bas : champ ; Gauche / Droite : valeur (appui : 0,1', maintien : 1')
 * ===================================================================== */

typedef struct {
    float dip, refr, parallax, sd; // minutes d'arc
    float ho; // hauteur vraie, degres
    float dec; // declinaison du Soleil a midi, degres
    float lat; // latitude, degres
    int32_t lan_min; // midi vrai a la Home zone, minutes UTC depuis 1970
    float expected; // hauteur attendue a midi a la Home zone, degres
} NoonSight;

static NoonSight noon_compute(const App* app) {
    const ToolboxSettings* tb = &app->tb;
    NoonSight n;
    uint8_t second;
    int32_t now_min = hh_now_utc(app, &second);
    int32_t day_start = now_min - now_min % 1440;
    // Midi vrai : 12:00 UTC moins l'equation du temps et la longitude (4 min par degre)
    CelSun sun;
    cel_sun(cel_time((day_start + 720) * 60), &sun);
    float lon = home_lon(app);
    n.lan_min = day_start + (int32_t)lroundf(720.0f - sun.eot_min - lon * 4.0f);
    cel_sun(cel_time(n.lan_min * 60), &sun);
    n.dec = sun.dec;

    float hs = tb->noon_deg + tb->noon_min10 / 600.0f;
    n.dip = cel_dip(tb->noon_eye2 / 2.0f);
    float ha = hs + (tb->noon_ic10 / 10.0f - n.dip) / 60.0f; // hauteur apparente
    n.refr = cel_refraction(ha);
    n.parallax = cel_sun_parallax(ha);
    n.sd = cel_sun_semidiameter(sun.dist_au);
    n.ho = ha + (-n.refr + n.parallax + n.sd) / 60.0f;
    float zenith = 90.0f - n.ho;
    n.lat = tb->noon_north ? n.dec - zenith : n.dec + zenith;
    n.expected = 90.0f - fabsf(home_lat(app) - n.dec);
    return n;
}

static void draw_noon(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    char buf[80], val[24], num[16];
    NoonSight n = noon_compute(app);
    int32_t lan_local = n.lan_min + zone_offset_at(app->zone_home, n.lan_min);
    snprintf(buf, sizeof(buf), "%02ld:%02ld %s", (long)(lan_local % 1440 / 60), (long)(lan_local % 60), zone_get(app->zone_home)->code);
    tools_header(canvas, app, "NOON SIGHT", buf);

    snprintf(val, sizeof(val), "%u", (unsigned)tb->noon_deg);
    tools_field_deg(canvas, app, 0, 11, 40, "Hs", val, t->field == 0);
    snprintf(val, sizeof(val), "%02u.%u'", (unsigned)(tb->noon_min10 / 10), (unsigned)(tb->noon_min10 % 10));
    tools_field(canvas, app, 41, 11, 31, "", val, t->field == 1);
    tools_fixed(num, sizeof(num), tb->noon_ic10 / 10.0f, 1);
    snprintf(val, sizeof(val), "%s%s'", tb->noon_ic10 > 0 ? "+" : "", num);
    tools_field(canvas, app, 73, 11, 55, "IC", val, t->field == 2);
    tools_fixed(num, sizeof(num), tb->noon_eye2 / 2.0f, 1);
    snprintf(val, sizeof(val), "%s m", num);
    tools_field(canvas, app, 0, 20, 72, "Eye", val, t->field == 3);
    tools_field(canvas, app, 73, 20, 55, "Sun", tb->noon_north ? "north" : "south", t->field == 4);

    // Hauteur vraie et declinaison
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 38, "Ho");
    draw_dm(canvas, 14, 38, n.ho, "", "-", 7);
    canvas_draw_str(canvas, 66, 38, "Dec");
    draw_dm(canvas, 84, 38, n.dec, "N", "S", 7);

    // Latitude
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 50, "Lat");
    draw_dm(canvas, 24, 50, n.lat, "N", "S", 8);

    canvas_set_font(canvas, FontBatteryPercent);
    tools_fixed(num, sizeof(num), n.dip, 1);
    char refr[16], sd[16];
    tools_fixed(refr, sizeof(refr), n.refr, 1);
    tools_fixed(sd, sizeof(sd), n.sd + n.parallax, 1);
    snprintf(buf, sizeof(buf), "dip-%s R-%s SD+P+%s", num, refr, sd);
    canvas_draw_str(canvas, 2, 57, buf);
    snprintf(buf, sizeof(buf), "Ho at %s:", zone_get(app->zone_home)->code);
    canvas_draw_str(canvas, 2, 64, buf);
    draw_dm(canvas, 6 + canvas_string_width(canvas, buf), 64, n.expected, "", "-", 6);
}

static void noon_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    ToolboxSettings* tb = &app->tb;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    if(key == InputKeyUp) t->field = (uint8_t)((t->field + 4) % 5);
    if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 5);
    int32_t dir = key == InputKeyRight ? 1 : key == InputKeyLeft ? -1 : 0;
    if(!dir) return;
    int32_t fine = type == InputTypeRepeat ? 10 : 1; // maintenir : par minute entiere
    if(t->field == 0) tb->noon_deg = (uint8_t)CLAMP((int32_t)tb->noon_deg + dir, 89, 0);
    if(t->field == 1) {
        int32_t v = (int32_t)tb->noon_min10 + dir * fine;
        if(v < 0 && tb->noon_deg > 0) {
            v += 600;
            tb->noon_deg--;
        } else if(v >= 600 && tb->noon_deg < 89) {
            v -= 600;
            tb->noon_deg++;
        }
        tb->noon_min10 = (uint16_t)CLAMP(v, 599, 0);
    }
    if(t->field == 2) tb->noon_ic10 = (int16_t)CLAMP((int32_t)tb->noon_ic10 + dir * fine, 99, -99);
    if(t->field == 3) tb->noon_eye2 = (uint8_t)CLAMP((int32_t)tb->noon_eye2 + dir, 60, 0);
    if(t->field == 4) tb->noon_north = !tb->noon_north;
    tools_touch(app);
}

/* =====================================================================
 * Astro clock
 * ===================================================================== */

#define GPS_EPOCH_UNIX 315964800 // 1980-01-06 00:00:00 UTC
#define GPS_LEAP_S     18 // GPS - UTC depuis 2017

static void fmt_hms(char* out, size_t size, float hours) {
    long s = lroundf(hours * 3600.0f) % 86400;
    if(s < 0) s += 86400;
    snprintf(out, size, "%02ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60);
}

static void draw_astro_clock(Canvas* canvas, App* app) {
    char buf[64], a[16], b[16];
    int32_t unix_s = now_unix(app);
    int32_t days = unix_s / 86400, sec = unix_s % 86400;
    int32_t y, m, d;
    cal_date(days, &y, &m, &d);
    tools_header(canvas, app, "ASTRO CLOCK", zone_get(app->zone_home)->name);
    canvas_set_font(canvas, FontBatteryPercent);

    snprintf(buf, sizeof(buf), "UTC  %04ld-%02ld-%02ld %02ld:%02ld:%02ld", (long)y, (long)m, (long)d, (long)(sec / 3600), (long)(sec / 60 % 60), (long)(sec % 60));
    canvas_draw_str(canvas, 2, 17, buf);

    // Jour julien = 2440587,5 + jours Unix, en entiers pour garder les 5 decimales ;
    // x 100000 / 86400 = x 125 / 108, sans depasser 32 bits
    int32_t half = sec + 43200, jd = 2440587 + days + (half >= 86400 ? 1 : 0);
    if(half >= 86400) half -= 86400;
    snprintf(buf, sizeof(buf), "JD   %ld.%05ld", (long)jd, (long)(half * 125 / 108));
    canvas_draw_str(canvas, 2, 24, buf);
    int32_t doy = cal_days(y, m, d) - cal_days(y, 1, 1) + 1;
    snprintf(buf, sizeof(buf), "MJD  %ld.%05ld DOY %ld", (long)(40587 + days), (long)(sec * 125 / 108), (long)doy);
    canvas_draw_str(canvas, 2, 31, buf);

    CelTime t = cel_time(unix_s);
    float gmst = cel_gmst(t);
    CelSun sun;
    cel_sun(t, &sun);
    fmt_hms(a, sizeof(a), gmst / 15.0f);
    long eot = lroundf(sun.eot_min * 60.0f), eabs = eot < 0 ? -eot : eot;
    snprintf(buf, sizeof(buf), "GMST %s EoT %s%ld:%02ld", a, eot < 0 ? "-" : "+", eabs / 60, eabs % 60);
    canvas_draw_str(canvas, 2, 38, buf);
    fmt_hms(a, sizeof(a), (gmst + home_lon(app)) / 15.0f);
    // Temps solaire vrai a la longitude de la ville : UTC + longitude + equation du temps
    fmt_hms(b, sizeof(b), sec / 3600.0f + home_lon(app) / 15.0f + sun.eot_min / 60.0f);
    b[5] = '\0'; // HH:MM
    snprintf(buf, sizeof(buf), "LST  %s sun %s", a, b);
    canvas_draw_str(canvas, 2, 45, buf);
    int32_t gps = unix_s - GPS_EPOCH_UNIX + GPS_LEAP_S;
    snprintf(buf, sizeof(buf), "GPS  week %ld, %ld s", (long)(gps / 604800), (long)(gps % 604800));
    canvas_draw_str(canvas, 2, 52, buf);
    snprintf(buf, sizeof(buf), "UNIX %ld", (long)unix_s);
    canvas_draw_str(canvas, 2, 59, buf);
}

/* =====================================================================
 * Meteors : calendrier des essaims (valeurs moyennes de l'IMO)
 * Gauche / Droite : essaim
 * ===================================================================== */

typedef struct {
    const char* name;
    const char* parent;
    uint8_t peak_m, peak_d;
    uint8_t from_m, from_d, to_m, to_d;
    uint8_t zhr;
    uint8_t speed; // km/s
    int16_t ra, dec; // radiant, degres
} Shower;

static const Shower showers[] = {
    {"Quadrantids", "2003 EH1", 1, 3, 12, 28, 1, 12, 80, 41, 230, 49},
    {"Lyrids", "C/1861 G1 Thatcher", 4, 22, 4, 14, 4, 30, 18, 49, 271, 34},
    {"Eta Aquariids", "1P/Halley", 5, 6, 4, 19, 5, 28, 50, 66, 338, -1},
    {"S. Delta Aquar.", "96P/Machholz", 7, 31, 7, 12, 8, 23, 25, 41, 340, -16},
    {"Alpha Capric.", "169P/NEAT", 7, 31, 7, 3, 8, 15, 5, 23, 307, -10},
    {"Perseids", "109P/Swift-Tuttle", 8, 12, 7, 17, 8, 24, 100, 59, 48, 58},
    {"Draconids", "21P/Giacobini-Z.", 10, 8, 10, 6, 10, 10, 10, 20, 262, 54},
    {"S. Taurids", "2P/Encke", 10, 10, 9, 10, 11, 20, 5, 27, 32, 9},
    {"Orionids", "1P/Halley", 10, 21, 10, 2, 11, 7, 20, 66, 95, 16},
    {"N. Taurids", "2P/Encke", 11, 12, 10, 20, 12, 10, 5, 29, 58, 22},
    {"Leonids", "55P/Tempel-Tuttle", 11, 17, 11, 6, 11, 30, 15, 71, 152, 22},
    {"Geminids", "3200 Phaethon", 12, 14, 12, 4, 12, 20, 150, 35, 112, 33},
    {"Ursids", "8P/Tuttle", 12, 22, 12, 17, 12, 26, 10, 33, 217, 76},
};
#define SHOWER_COUNT COUNT_OF(showers)

static const char* const month_short[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

// Prochaine fenetre d'activite qui n'est pas finie : jours avant le pic, et si l'essaim est actif
static int32_t shower_days(const Shower* s, int32_t today, int32_t year, bool* active) {
    bool wraps = s->to_m < s->from_m; // a cheval sur le nouvel an (Quadrantides)
    for(int32_t start = year - 1; start <= year + 1; start++) {
        int32_t from = cal_days(start, s->from_m, s->from_d);
        int32_t to = cal_days(start + (wraps ? 1 : 0), s->to_m, s->to_d);
        if(to < today) continue;
        int32_t peak = cal_days(start + (s->peak_m < s->from_m ? 1 : 0), s->peak_m, s->peak_d);
        *active = today >= from;
        return peak - today;
    }
    *active = false;
    return 0;
}

static uint8_t next_shower(const App* app) {
    int32_t now_days = now_unix(app) / 86400, y, m, d;
    cal_date(now_days, &y, &m, &d);
    uint8_t best = 0;
    int32_t best_days = 100000;
    for(uint8_t i = 0; i < SHOWER_COUNT; i++) {
        bool active;
        int32_t days = shower_days(&showers[i], now_days, y, &active);
        if(active) days -= 1000; // un essaim actif passe devant
        if(days < best_days) {
            best_days = days;
            best = i;
        }
    }
    return best;
}

static void draw_meteors(Canvas* canvas, App* app) {
    ToolState* t = &app->s.tool;
    const Shower* s = &showers[t->field % SHOWER_COUNT];
    char buf[48];
    int32_t unix_s = now_unix(app), today = unix_s / 86400, y, m, d;
    cal_date(today, &y, &m, &d);
    bool active;
    int32_t days = shower_days(s, today, y, &active);

    snprintf(buf, sizeof(buf), "%u/%u", (unsigned)(t->field % SHOWER_COUNT + 1), (unsigned)SHOWER_COUNT);
    tools_header(canvas, app, "METEORS", buf);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 21, s->name);
    canvas_set_font(canvas, FontBatteryPercent);
    if(active && days >= 0 && days <= 1) {
        snprintf(buf, sizeof(buf), "PEAK NOW");
    } else if(active) {
        snprintf(buf, sizeof(buf), "ACTIVE");
    } else {
        snprintf(buf, sizeof(buf), "in %ld d", (long)days);
    }
    canvas_draw_str_aligned(canvas, 126, 20, AlignRight, AlignBottom, buf);

    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "Peak %s %u", month_short[s->peak_m - 1], (unsigned)s->peak_d);
    canvas_draw_str(canvas, 2, 31, buf);
    snprintf(buf, sizeof(buf), "%s %u-%s %u", month_short[s->from_m - 1], (unsigned)s->from_d, month_short[s->to_m - 1], (unsigned)s->to_d);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, 126, 31, AlignRight, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "ZHR %u   %u km/s", (unsigned)s->zhr, (unsigned)s->speed);
    canvas_draw_str(canvas, 2, 40, buf);

    // Radiant maintenant, depuis la Home zone
    CelTime now = cel_time(unix_s);
    float alt, az;
    cel_altaz(s->ra, s->dec, cel_gmst(now) + home_lon(app), home_lat(app), &alt, &az);
    snprintf(buf, sizeof(buf), "Radiant %ld", lroundf(alt));
    canvas_draw_str(canvas, 2, 49, buf);
    int32_t x = tools_degree_mark(canvas, 2 + canvas_string_width(canvas, buf), 49, 7);
    canvas_draw_str(canvas, x + 1, 49, alt > 0.0f ? compass(az) : "below horizon");

    // Lune la nuit du pic (vers minuit UTC)
    float illum = cel_moon_illumination(cel_time((today + days) * 86400));
    snprintf(buf, sizeof(buf), "Moon %ld%% at peak", lroundf(illum * 100.0f));
    canvas_draw_str(canvas, 2, 58, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, 126, 64, AlignRight, AlignBottom, s->parent);
}

/* =====================================================================
 * Aiguillage
 * ===================================================================== */

void sextant_enter(App* app) {
    tools_load(app);
    ToolboxSettings* tb = &app->tb;
    if(tb->noon_deg > 89) tb->noon_deg = 17;
    if(tb->noon_min10 > 599) tb->noon_min10 = 0;
    if(tb->noon_ic10 > 99 || tb->noon_ic10 < -99) tb->noon_ic10 = 0;
    if(tb->noon_eye2 > 60) tb->noon_eye2 = 5;
    tb->noon_north = tb->noon_north ? 1 : 0;
    if(app->mode == ModeStarFinder) {
        for(uint8_t i = 0; i < STAR_COUNT; i++) star_ra[i] = 0.0f; // precession a refaire
        stars_update(app);
        app->s.tool.field = visible_count ? visible[0] : 0;
    }
    if(app->mode == ModeMeteors) app->s.tool.field = next_shower(app);
}

void sextant_tick(App* app) {
    if(app->mode == ModeStarFinder && app->ticks % 20 == 0) stars_update(app);
}

void sextant_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeStarFinder:
        if(app->s.tool.view) {
            draw_star_sky(canvas, app);
        } else {
            draw_star_list(canvas, app);
        }
        break;
    case ModeNoonSight:
        draw_noon(canvas, app);
        break;
    case ModeAstroClock:
        draw_astro_clock(canvas, app);
        break;
    default:
        draw_meteors(canvas, app);
        break;
    }
}

void sextant_input(App* app, InputKey key, InputType type) {
    ToolState* t = &app->s.tool;
    bool press = type == InputTypeShort || type == InputTypeRepeat;
    switch(app->mode) {
    case ModeStarFinder:
        if(!press) return;
        if(key == InputKeyOk && type == InputTypeShort) t->view = !t->view;
        if(key == InputKeyUp || key == InputKeyLeft) star_move(app, -1);
        if(key == InputKeyDown || key == InputKeyRight) star_move(app, 1);
        break;
    case ModeNoonSight:
        noon_input(app, key, type);
        break;
    case ModeMeteors:
        if(!press) return;
        if(key == InputKeyRight || key == InputKeyDown) t->field = (uint8_t)((t->field + 1) % SHOWER_COUNT);
        if(key == InputKeyLeft || key == InputKeyUp) t->field = (uint8_t)((t->field + SHOWER_COUNT - 1) % SHOWER_COUNT);
        if(key == InputKeyOk) t->field = next_shower(app);
        break;
    default:
        break;
    }
}

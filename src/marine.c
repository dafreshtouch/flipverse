/*
 * Flipverse - src/marine.c
 * Utilise par : Marlin
 *
 * Outils marins pour la cote belge, l'Escaut et les ports voisins :
 * - marees : heures et hauteurs des pleines et basses mers, courbe du jour, vives-eaux et
 *   mortes-eaux, calcul de profondeur selon le tirant d'eau ;
 * - cap et distance entre ports (loxodromie).
 *
 * Trois familles de ports :
 * - Nieuwpoort, Oostende, Zeebrugge (harmonique), Blankenberge (interpole) ;
 * - Vlissingen, Prosperpolder, Antwerpen : ports rattaches. Heures et hauteurs deduites des
 *   marees de Zeebrugge par des relations ajustees sur les tables officielles de janvier 2025
 *   (environ 3 min et 5 cm d'ecart type en pleine mer, 6 a 9 min et 6 cm en basse mer) ;
 * - Terneuzen, Hansweert, Dunkerque, Gravelines, Calais, Boulogne : heure de la pleine mer
 *   seulement, par les ecarts moyens publies dans les Getijtafels (Vlaamse Hydrografie).
 *
 * Marees : prediction harmonique a 49 composantes. Constantes tirees de "Harmonic tidal
 * predictions", Infrastructuur in het Leefmilieu 1/99 (VLIZ 220039), analyses 1978-1996 des
 * maregraphes de Nieuwpoort, Oostende et Zeebrugge, puis calees sur les tables officielles de
 * janvier et juin 2025 : niveau moyen ajuste, onde annuelle SA reduite de moitie, ondes MA2 et
 * MB2 retournees, onde 2MK2 (tres incertaine) ecartee. Ecart type obtenu : environ 4 minutes
 * et 4 a 5 cm ; au pire 18 minutes et 13 cm.
 *
 * C'est une prediction astronomique : le vent et la pression peuvent decaler le niveau reel de
 * plusieurs decimetres. Ne remplace ni les tables officielles ni les cartes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>
#include <stdlib.h>

// Les arguments astronomiques se calculent en double : pas d'alerte pour ces melanges
#pragma GCC diagnostic ignored "-Wdouble-promotion"

#define DEGF (3.14159265f / 180.0f)

/* ---------- Constantes harmoniques ---------- */

enum {
    BSa,
    BQ1,
    BO1,
    BP1,
    BK1,
    BN2,
    BNu2,
    BM2,
    BLda2,
    BT2,
    BS2,
    BK2,
    BASES,
};

typedef struct {
    float speed; // degres par heure
    float h[3]; // amplitude en cm : Nieuwpoort, Oostende, Zeebrugge
    float g[3]; // phase en degres, temps universel
    int8_t n[BASES]; // decomposition sur les ondes de base (ondes composees d'eau peu profonde)
} Constituent;

static const Constituent constituents[] = {
#include "tide_table.inc"
};
#define CONSTITUENTS COUNT_OF(constituents)

typedef enum {
    PortHarmonic, // maregraphe avec constantes harmoniques (index dans `gauge`)
    PortBlend, // Blankenberge : interpole entre Oostende et Zeebrugge
    PortSecondary, // rattache a Zeebrugge par des relations heure / hauteur
    PortTimeOnly, // heure de la pleine mer seulement : decalage par rapport a un autre port
} PortKind;

typedef struct {
    const char* name;
    uint8_t kind;
    uint8_t gauge; // PortHarmonic : colonne des constantes ; PortTimeOnly : port de base
    float z0; // niveau moyen au-dessus du TAW (m), cale sur les tables officielles
    float lat; // zero des cartes (LAT) sous le TAW (m)
    int16_t offset_min; // PortTimeOnly : decalage de la pleine mer (minutes)
    // PortSecondary : pour la pleine mer [0] et la basse mer [1],
    // decalage (min) = t[0] + t[1] * h + t[2] * hp ; hauteur (m LAT) = h[0] + h[1] * h + h[2] * hp
    // ou h est la hauteur de la maree de Zeebrugge (m LAT) et hp celle de l'extreme precedent.
    float t[2][3], h[2][3];
} TidePort;

enum {
    PNieuwpoort,
    POostende,
    PBlankenberge,
    PZeebrugge,
    PVlissingen,
    PProsperpolder,
    PAntwerpen,
};

static const TidePort tide_ports[] = {
    {"Nieuwpoort", PortHarmonic, 0, 2.329f, 0.65f, 0, {{0}}, {{0}}},
    {"Oostende", PortHarmonic, 1, 2.306f, 0.50f, 0, {{0}}, {{0}}},
    {"Blankenberge", PortBlend, 0, 2.299f, 0.32f, 0, {{0}}, {{0}}},
    {"Zeebrugge", PortHarmonic, 2, 2.297f, 0.23f, 0, {{0}}, {{0}}},
    {"Vlissingen", PortSecondary, 0, 0, 0.23f, 0,
     {{-67.34f, 19.57f, 10.34f}, {0.20f, -9.89f, 8.51f}},
     {{-0.0419f, 1.0474f, 0.0736f}, {-0.7049f, 0.9787f, 0.1502f}}},
    {"Prosperpolder", PortSecondary, 0, 0, 0.69f, 0,
     {{-63.03f, 35.83f, 16.52f}, {-10.10f, -21.52f, 33.96f}},
     {{0.8057f, 1.1243f, -0.0215f}, {0.0429f, 0.8920f, 0.0204f}}},
    {"Antwerpen", PortSecondary, 0, 0, 0.77f, 0,
     {{-17.77f, 32.52f, 12.82f}, {-2.51f, -24.65f, 41.09f}},
     {{1.1658f, 1.0835f, -0.0051f}, {0.0623f, 0.8801f, 0.0052f}}},
    // Heure de la pleine mer seulement (ecarts moyens des Getijtafels 2025)
    {"Terneuzen", PortTimeOnly, PAntwerpen, 0, 0, -85, {{0}}, {{0}}},
    {"Hansweert", PortTimeOnly, PAntwerpen, 0, 0, -47, {{0}}, {{0}}},
    {"Dunkerque", PortTimeOnly, POostende, 0, 0, -21, {{0}}, {{0}}},
    {"Gravelines", PortTimeOnly, POostende, 0, 0, -31, {{0}}, {{0}}},
    {"Calais", PortTimeOnly, POostende, 0, 0, -42, {{0}}, {{0}}},
    {"Boulogne", PortTimeOnly, POostende, 0, 0, -71, {{0}}, {{0}}},
};
#define TIDE_PORTS COUNT_OF(tide_ports)
#define BLANK_OOSTENDE 0.22f // poids d'Oostende dans l'interpolation (Zeebrugge : le reste)

static bool has_heights(uint8_t port) {
    return tide_ports[port].kind != PortTimeOnly;
}

/* ---------- Prediction ---------- */

static double dmod360(double x) {
    int64_t k = (int64_t)(x / 360.0);
    x -= (double)k * 360.0;
    return x < 0 ? x + 360.0 : x;
}

// Amplitudes (cm) et phases (degres) de chaque composante a l'instant t0, pour les 3 maregraphes
typedef struct {
    float amp[CONSTITUENTS][3];
    float phase[CONSTITUENTS][3];
} TideSetup;

static TideSetup setup;

static void tide_setup(int32_t utc_min) {
    // Arguments astronomiques (longitudes moyennes, degres) ; T en siecles depuis J2000
    double days = utc_min / D(1440.0) - D(10957.5);
    double t = days / D(36525.0);
    double s = D(218.3164) + D(481267.8812) * t; // Lune
    double h = D(280.4665) + D(36000.7698) * t; // Soleil
    double p = D(83.3532) + D(4069.0137) * t; // perigee lunaire
    double node = D(125.0445) - D(1934.1363) * t; // noeud ascendant lunaire
    double p1 = D(282.9404) + D(1.7195) * t; // perihelie
    double hours = (double)(((utc_min % 1440) + 1440) % 1440) / D(60.0);
    double tt = D(15.0) * hours; // angle horaire du Soleil moyen, compte depuis minuit

    float nr = (float)dmod360(node) * DEGF;
    float cn = cosf(nr), sn = sinf(nr), c2n = cosf(2 * nr), s2n = sinf(2 * nr);
    // Corrections nodales (Schureman) : f multiplie l'amplitude, u s'ajoute a la phase
    float f_m2 = 1.0f - 0.037f * cn, u_m2 = -2.1f * sn;
    float f_o1 = 1.009f + 0.187f * cn - 0.015f * c2n, u_o1 = 10.8f * sn - 1.3f * s2n;
    float f_k1 = 1.006f + 0.115f * cn - 0.009f * c2n, u_k1 = -8.9f * sn + 0.7f * s2n;
    float f_k2 = 1.024f + 0.286f * cn + 0.008f * c2n, u_k2 = -17.7f * sn + 0.7f * s2n;

    double v[BASES];
    float f[BASES], u[BASES];
    for(int32_t i = 0; i < BASES; i++) {
        f[i] = 1.0f;
        u[i] = 0.0f;
    }
    v[BSa] = h;
    v[BQ1] = tt - 3 * s + h + p - 90;
    v[BO1] = tt - 2 * s + h - 90;
    v[BP1] = tt - h - 90;
    v[BK1] = tt + h + 90;
    v[BN2] = 2 * tt - 3 * s + 2 * h + p;
    v[BNu2] = 2 * tt - 3 * s + 4 * h - p;
    v[BM2] = 2 * tt - 2 * s + 2 * h;
    v[BLda2] = 2 * tt - s + p + 180;
    v[BT2] = 2 * tt - h + p1;
    v[BS2] = 2 * tt;
    v[BK2] = 2 * tt + 2 * h;
    f[BQ1] = f[BO1] = f_o1;
    u[BQ1] = u[BO1] = u_o1;
    f[BK1] = f_k1;
    u[BK1] = u_k1;
    f[BK2] = f_k2;
    u[BK2] = u_k2;
    f[BN2] = f[BNu2] = f[BM2] = f[BLda2] = f_m2;
    u[BN2] = u[BNu2] = u[BM2] = u[BLda2] = u_m2;
    for(int32_t i = 0; i < BASES; i++) v[i] = dmod360(v[i]);

    for(size_t c = 0; c < CONSTITUENTS; c++) {
        const Constituent* k = &constituents[c];
        double arg = 0;
        float ff = 1.0f;
        for(int32_t b = 0; b < BASES; b++) {
            int32_t n = k->n[b];
            if(!n) continue;
            arg += n * (v[b] + (double)u[b]);
            for(int32_t j = 0; j < abs(n); j++) ff *= f[b];
        }
        float a = (float)dmod360(arg);
        for(int32_t port = 0; port < 3; port++) {
            setup.amp[c][port] = ff * k->h[port];
            setup.phase[c][port] = (a - k->g[port]) * DEGF;
        }
    }
}

// Hauteur (cm au-dessus du TAW) `hours` heures apres l'instant du dernier tide_setup,
// pour un port harmonique ou interpole
static float tide_height(uint8_t port, float hours) {
    const TidePort* p = &tide_ports[port];
    bool blend = p->kind == PortBlend;
    float sum[3] = {0, 0, 0};
    bool need[3] = {!blend && p->gauge == 0, blend || p->gauge == 1, blend || p->gauge == 2};
    for(size_t c = 0; c < CONSTITUENTS; c++) {
        float w = constituents[c].speed * hours * DEGF;
        for(int32_t g = 0; g < 3; g++) {
            if(need[g]) sum[g] += setup.amp[c][g] * cosf(w + setup.phase[c][g]);
        }
    }
    float cm = blend ? BLANK_OOSTENDE * sum[1] + (1.0f - BLANK_OOSTENDE) * sum[2] : sum[p->gauge];
    return cm + p->z0 * 100.0f;
}

// Pleines et basses mers d'un port harmonique entre `from` et `to` (heures apres tide_setup)
typedef struct {
    float hours;
    float cm; // au-dessus du TAW
    bool high;
} Extreme;

static int32_t find_extremes(uint8_t port, float from, float to, Extreme* out, int32_t max) {
    int32_t count = 0;
    float prev2 = tide_height(port, from - 0.2f), prev = tide_height(port, from - 0.1f);
    for(float h = from; h <= to + 0.1f; h += 0.1f) {
        float cur = tide_height(port, h);
        bool high = prev > prev2 && prev >= cur, low = prev < prev2 && prev <= cur;
        if((high || low) && count < max) {
            // Sommet de la parabole passant par les trois derniers points
            float den = prev2 - 2 * prev + cur;
            float off = den != 0 ? 0.5f * (prev2 - cur) / den : 0;
            out[count].hours = h - 0.1f + off * 0.1f;
            out[count].cm = tide_height(port, out[count].hours);
            out[count].high = high;
            count++;
        }
        prev2 = prev;
        prev = cur;
    }
    return count;
}

// Pleines et basses mers d'un port rattache : celles de Zeebrugge, decalees et mises a l'echelle
static int32_t secondary_extremes(uint8_t port, Extreme* out, int32_t max) {
    const TidePort* p = &tide_ports[port];
    const float ref_lat = tide_ports[PZeebrugge].lat;
    static Extreme ref[12];
    int32_t n = find_extremes(PZeebrugge, -13.0f, 30.0f, ref, COUNT_OF(ref));
    int32_t count = 0;
    for(int32_t i = 1; i < n && count < max; i++) {
        float h = ref[i].cm / 100.0f + ref_lat, hp = ref[i - 1].cm / 100.0f + ref_lat; // m LAT
        int32_t k = ref[i].high ? 0 : 1;
        out[count].hours = ref[i].hours + (p->t[k][0] + p->t[k][1] * h + p->t[k][2] * hp) / 60.0f;
        out[count].cm = (p->h[k][0] + p->h[k][1] * h + p->h[k][2] * hp - p->lat) * 100.0f; // TAW
        out[count].high = ref[i].high;
        count++;
    }
    return count;
}

static void marine_load(App* app);
static void change_port(App* app, int32_t delta);
static void header(Canvas* canvas, App* app, const char* left, const char* right);
static void ensure_day(App* app);

/* ---------- Temps ---------- */

static int32_t now_utc(const App* app, uint8_t* second) {
    return hh_now_utc(app, second);
}

static int32_t local_now(const App* app) {
    uint8_t second;
    int32_t utc = now_utc(app, &second);
    return utc + zone_offset_at(app->zone_home, utc);
}

// Minute UTC du debut (00:00 local) du jour local `day`
static int32_t day_start_utc(const App* app, int32_t day) {
    int32_t guess = day * 1440 - zone_offset_at(app->zone_home, day * 1440);
    return day * 1440 - zone_offset_at(app->zone_home, guess);
}

static const char* const wd_short[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

/* ---------- Calcul du jour affiche ---------- */

static void add_event(TideState* t, float hours, float cm, bool high, bool with_height) {
    int32_t minute = (int32_t)lroundf(hours * 60.0f);
    if(minute < 0 || minute >= 1440 || t->event_count >= TIDE_EVENTS) return;
    t->event_min[t->event_count] = (int16_t)minute;
    t->event_cm[t->event_count] = with_height ? (int16_t)lroundf(cm) : TIDE_NO_HEIGHT;
    t->event_high[t->event_count] = high;
    t->event_count++;
}

// Remplit les marees et la courbe du jour t->day pour le port choisi
static void compute_day(App* app, TideState* t) {
    static Extreme ex[12];
    uint8_t port = app->tide_port;
    const TidePort* p = &tide_ports[port];
    tide_setup(day_start_utc(app, t->day));
    t->port = port;
    t->event_count = 0;
    t->valid = true;

    if(p->kind == PortHarmonic || p->kind == PortBlend) {
        int32_t n = find_extremes(port, 0.0f, 24.0f, ex, COUNT_OF(ex));
        for(int32_t i = 0; i < n; i++) add_event(t, ex[i].hours, ex[i].cm, ex[i].high, true);
        for(int32_t i = 0; i < TIDE_SAMPLES; i++) t->curve[i] = (int16_t)lroundf(tide_height(port, i * 0.1f));
        return;
    }
    if(p->kind == PortTimeOnly) {
        // Pleines mers du port de base, decalees
        int32_t n = tide_ports[p->gauge].kind == PortSecondary ? secondary_extremes(p->gauge, ex, COUNT_OF(ex)) :
                                                                 find_extremes(p->gauge, -3.0f, 27.0f, ex, COUNT_OF(ex));
        for(int32_t i = 0; i < n; i++) {
            if(ex[i].high) add_event(t, ex[i].hours + p->offset_min / 60.0f, 0, true, false);
        }
        memset(t->curve, 0, sizeof(t->curve));
        return;
    }
    // Port rattache : courbe en demi-sinusoides entre pleines et basses mers
    int32_t n = secondary_extremes(port, ex, COUNT_OF(ex));
    for(int32_t i = 0; i < n; i++) add_event(t, ex[i].hours, ex[i].cm, ex[i].high, true);
    int32_t k = 0;
    for(int32_t i = 0; i < TIDE_SAMPLES; i++) {
        float h = i * 0.1f;
        while(k + 2 < n && ex[k + 1].hours < h) k++;
        float span = ex[k + 1].hours - ex[k].hours;
        float x = span > 0.01f ? (h - ex[k].hours) / span : 0;
        float w = 0.5f - 0.5f * cosf(x * 3.14159265f);
        t->curve[i] = (int16_t)lroundf(ex[k].cm + (ex[k + 1].cm - ex[k].cm) * w);
    }
}

static void ensure_day(App* app) {
    TideState* t = &app->s.tide;
    if(!t->valid || t->port != app->tide_port) compute_day(app, t);
}

// Hauteur affichee (cm) selon le niveau de reference choisi
static int32_t shown_cm(const App* app, int32_t taw_cm) {
    return app->tide_taw ? taw_cm : taw_cm + (int32_t)lroundf(tide_ports[app->tide_port].lat * 100.0f);
}

static void fmt_height(char* out, size_t size, int32_t cm) {
    snprintf(out, size, "%s%ld.%02ld", cm < 0 ? "-" : "", (long)(labs(cm) / 100), (long)(labs(cm) % 100));
}

/* ---------- Cap et distance ---------- */

typedef struct {
    const char* name;
    float lat, lon; // degres : entree du port (musoirs)
} NavPort;

static const NavPort nav_ports[] = {
    {"Nieuwpoort", 51.1558f, 2.7167f},
    {"Oostende", 51.2392f, 2.9183f},
    {"Blankenberge", 51.3150f, 3.1083f},
    {"Zeebrugge", 51.3633f, 3.1883f},
    {"Vlissingen", 51.4383f, 3.6000f},
    {"Breskens", 51.4000f, 3.5683f},
    {"Dunkerque", 51.0600f, 2.3500f},
    {"Gravelines", 51.0150f, 2.1050f},
    {"Calais", 50.9733f, 1.8433f},
    {"Boulogne", 50.7450f, 1.5700f},
    {"Ramsgate", 51.3250f, 1.4250f},
};
#define NAV_PORTS COUNT_OF(nav_ports)

static const uint8_t nav_speeds[] = {4, 5, 6, 8, 10, 15, 20, 25};

// Loxodromie (route a cap constant) : cap vrai en degres et distance en milles
static void rhumb(const NavPort* a, const NavPort* b, float* course, float* dist) {
    float lat1 = a->lat * DEGF, lat2 = b->lat * DEGF;
    float dlat = lat2 - lat1, dlon = (b->lon - a->lon) * DEGF;
    float dpsi = logf(tanf(0.78539816f + lat2 / 2) / tanf(0.78539816f + lat1 / 2));
    float q = fabsf(dpsi) > 1e-6f ? dlat / dpsi : cosf(lat1);
    float c = atan2f(dlon, dpsi) / DEGF;
    *course = c < 0 ? c + 360.0f : c;
    *dist = sqrtf(dlat * dlat + q * q * dlon * dlon) / DEGF * 60.0f; // 1 minute d'arc = 1 mille
}

/* ---------- Calcul de profondeur ---------- */

// Reglages marins gardes sur la carte SD
typedef struct {
    uint32_t magic;
    int16_t draft_cm, chart_cm, margin_cm;
    uint8_t tide_port, tide_taw;
    int8_t nav_var;
    uint8_t nav_from, nav_to, nav_speed;
} MarineSettings;
#define MARINE_MAGIC 0x4D415231 // "MAR1"

static void marine_load(App* app) {
    if(app->marine_loaded) return;
    app->marine_loaded = true;
    MarineSettings m;
    if(hh_read_data_file("marine.bin", (char*)&m, sizeof(m)) != sizeof(m) || m.magic != MARINE_MAGIC) return;
    if(m.draft_cm >= 10 && m.draft_cm <= 1500) app->draft_cm = m.draft_cm;
    if(m.chart_cm >= -500 && m.chart_cm <= 3000) app->chart_cm = m.chart_cm;
    if(m.margin_cm >= 0 && m.margin_cm <= 500) app->margin_cm = m.margin_cm;
    if(m.tide_port < TIDE_PORTS) app->tide_port = m.tide_port;
    app->tide_taw = m.tide_taw != 0;
    if(m.nav_var >= -3 && m.nav_var <= 5) app->nav_var = m.nav_var;
    app->nav_from = m.nav_from;
    app->nav_to = m.nav_to;
    app->nav_speed = m.nav_speed;
}

void marine_load_settings(App* app) {
    marine_load(app);
}

static void marine_save(const App* app) {
    MarineSettings m = {
        MARINE_MAGIC, app->draft_cm, app->chart_cm, app->margin_cm, app->tide_port, app->tide_taw,
        app->nav_var, app->nav_from, app->nav_to, app->nav_speed};
    hh_write_data_file("marine.bin", &m, sizeof(m));
}

static void fmt_m(char* out, size_t size, int32_t cm) {
    snprintf(out, size, "%s%ld.%02ld", cm < 0 ? "-" : "", (long)(labs(cm) / 100), (long)(labs(cm) % 100));
}

// Hauteur d'eau au-dessus du zero des cartes (LAT), en cm, a la minute locale `minute` du jour
static int32_t lat_cm_at(const App* app, const TideState* t, int32_t minute) {
    int32_t i = minute / 6;
    if(i >= TIDE_SAMPLES - 1) i = TIDE_SAMPLES - 2;
    int32_t taw = t->curve[i] + (t->curve[i + 1] - t->curve[i]) * (minute - i * 6) / 6;
    return taw + (int32_t)lroundf(tide_ports[app->tide_port].lat * 100.0f);
}

static void draw_depth(Canvas* canvas, App* app) {
    TideState* t = &app->s.tide;
    char buf[80], a[24], b[24];
    static const char* const labels[4] = {"Port", "Draft", "Chart", "Margin"};
    header(canvas, app, "DEPTH", "m, CHART DATUM");
    canvas_set_font(canvas, FontSecondary);

    // Champs : port, tirant d'eau, sonde de la carte, pied de pilote
    for(uint8_t f = 0; f < 4; f++) {
        int32_t x = (f % 2) * 66, y = 11 + (f / 2) * 9;
        if(f == 0) {
            snprintf(buf, sizeof(buf), "%s", tide_ports[app->tide_port].name);
        } else {
            fmt_m(a, sizeof(a), f == 1 ? app->draft_cm : f == 2 ? app->chart_cm : app->margin_cm);
            snprintf(buf, sizeof(buf), "%s %s", labels[f], a);
        }
        if(t->field == f) {
            canvas_draw_box(canvas, x, y, f % 2 ? 62 : 65, 9);
            hh_bg(canvas, app);
        }
        canvas_draw_str(canvas, x + 2, y + 8, buf);
        hh_fg(canvas, app);
    }
    if(!has_heights(app->tide_port)) {
        canvas_draw_str(canvas, 1, 42, "No tide heights for this port");
        canvas_draw_str(canvas, 1, 52, "(high water time only)");
        return;
    }
    ensure_day(app);

    // Hauteur de maree necessaire : tirant d'eau + pied de pilote - sonde
    int32_t need = app->draft_cm + app->margin_cm - app->chart_cm;
    int32_t minute = local_now(app) % 1440;
    int32_t tide = lat_cm_at(app, t, minute);
    int32_t depth = app->chart_cm + tide, ukc = depth - app->draft_cm;
    fmt_m(a, sizeof(a), depth);
    fmt_m(b, sizeof(b), ukc);
    snprintf(buf, sizeof(buf), "Water %s   Under keel %s", a, b);
    canvas_draw_str(canvas, 1, 38, buf);
    fmt_m(a, sizeof(a), tide);
    fmt_m(b, sizeof(b), need);
    snprintf(buf, sizeof(buf), "Tide %s, need %s", a, b);
    canvas_draw_str(canvas, 1, 47, buf);

    // Fenetres du jour ou la maree suffit
    int32_t starts[3], ends[3], count = 0;
    bool in = false;
    for(int32_t m = 0; m <= 1440; m += 2) {
        bool ok = m < 1440 && lat_cm_at(app, t, m) >= need;
        if(ok && !in && count < 3) starts[count] = m;
        if(!ok && in && count < 3) ends[count++] = m;
        in = ok && count < 3;
    }
    bool safe_now = tide >= need;
    const char* verdict;
    char vb[40];
    if(count == 0) {
        verdict = "NO WINDOW TODAY";
    } else if(count == 1 && starts[0] == 0 && ends[0] >= 1440) {
        verdict = "ENOUGH WATER ALL DAY";
    } else if(safe_now) {
        int32_t end = 1440;
        for(int32_t i = 0; i < count; i++) {
            if(minute >= starts[i] && minute < ends[i]) end = ends[i];
        }
        if(end >= 1440) {
            snprintf(vb, sizeof(vb), "OK PAST MIDNIGHT");
        } else {
            snprintf(vb, sizeof(vb), "OK UNTIL %02ld:%02ld", (long)(end / 60), (long)(end % 60));
        }
        verdict = vb;
    } else if(ukc <= 0) {
        verdict = "AGROUND NOW";
    } else {
        verdict = "TOO SHALLOW NOW";
    }
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_box(canvas, 0, 48, HH_W, 8);
    hh_bg(canvas, app);
    canvas_draw_str(canvas, 2, 55, verdict);
    hh_fg(canvas, app);
    // Fenetres : "OK 00:00-03:10 12:50-17:40"
    size_t n = (size_t)snprintf(buf, sizeof(buf), count ? "" : "Tide too low all day");
    for(int32_t i = 0; i < count && i < 2 && n < sizeof(buf); i++) {
        int32_t e = ends[i] >= 1440 ? 1440 : ends[i];
        n += (size_t)snprintf(
            buf + n,
            sizeof(buf) - n,
            "%02ld:%02ld-%02ld:%02ld  ",
            (long)(starts[i] / 60),
            (long)(starts[i] % 60),
            (long)(e / 60),
            (long)(e % 60));
    }
    canvas_draw_str(canvas, 2, 63, buf);
}

/* ---------- Entree, tick ---------- */

void marine_enter(App* app) {
    TideState* t = &app->s.tide;
    int32_t local = local_now(app);
    t->day = local / 1440;
    t->cursor = (int16_t)(local % 1440);
    t->follow_now = true;
    t->range_from = t->day;
    if(app->tide_port >= TIDE_PORTS) app->tide_port = POostende;
    marine_load(app);
    if(app->nav_from >= NAV_PORTS) app->nav_from = 1;
    t->field = 1;
    if(app->nav_to >= NAV_PORTS) app->nav_to = 3;
    if(app->nav_speed >= COUNT_OF(nav_speeds)) app->nav_speed = 2;
}

void marine_tick(App* app) {
    TideState* t = &app->s.tide;
    // Les reglages s'enregistrent 2 secondes apres la derniere modification
    if(app->marine_dirty && --app->marine_dirty == 0) marine_save(app);
    if(app->mode == ModeDepth) {
        // Le calcul suit l'heure : on reste sur le jour courant
        int32_t day = local_now(app) / 1440;
        if(day != t->day) {
            t->day = day;
            t->valid = false;
        }
    }
    if(app->mode == ModeTideCurve && t->follow_now) {
        int32_t local = local_now(app);
        if(local / 1440 != t->day) {
            t->day = local / 1440;
            t->valid = false;
        }
        t->cursor = (int16_t)(local % 1440);
    }
    // Vives-eaux : un jour de marnage par tick (le calcul complet prend environ une seconde)
    if(app->mode == ModeTideSprings && t->range_done < TIDE_DAYS + 4 && has_heights(app->tide_port)) {
        // range_cm[2] est aujourd'hui ; les 2 jours d'avant et d'apres ne servent qu'au lissage
        static TideState scratch;
        scratch.day = t->range_from - 2 + t->range_done;
        compute_day(app, &scratch);
        int32_t lo = 32767, hi = -32768;
        for(int32_t i = 0; i < TIDE_SAMPLES; i++) {
            if(scratch.curve[i] < lo) lo = scratch.curve[i];
            if(scratch.curve[i] > hi) hi = scratch.curve[i];
        }
        t->range_cm[t->range_done++] = (int16_t)(hi - lo);
        t->valid = false; // tide_setup a change : la courbe du jour est a refaire
    }
}

/* ---------- Dessin ---------- */

static void header(Canvas* canvas, App* app, const char* left, const char* right) {
    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 9, left);
    int32_t used = 2 + canvas_string_width(canvas, left);
    canvas_set_font(canvas, FontBatteryPercent);
    if(right && used + 4 + canvas_string_width(canvas, right) <= 126) {
        canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, right);
    }
    hh_fg(canvas, app);
}

static void day_label(char* out, size_t size, const App* app, int32_t day) {
    int32_t y, m, d;
    cal_date(day, &y, &m, &d);
    const char* datum = !has_heights(app->tide_port) ? "" : app->tide_taw ? "TAW" : "LAT";
    snprintf(out, size, "%s %ld.%02ld %s", wd_short[cal_weekday(day)], (long)d, (long)m, datum);
}

static void draw_table(Canvas* canvas, App* app) {
    TideState* t = &app->s.tide;
    char buf[64], hb[24];
    ensure_day(app);
    day_label(buf, sizeof(buf), app, t->day);
    header(canvas, app, tide_ports[app->tide_port].name, buf);

    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < t->event_count && i < 5; i++) {
        int32_t y = 19 + i * 9;
        canvas_draw_str(canvas, 2, y, t->event_high[i] ? "High" : "Low");
        if(t->event_high[i]) canvas_draw_box(canvas, 26, y - 6, 3, 6);
        if(!t->event_high[i]) canvas_draw_box(canvas, 26, y - 2, 3, 2);
        snprintf(buf, sizeof(buf), "%02d:%02d", t->event_min[i] / 60, t->event_min[i] % 60);
        canvas_draw_str(canvas, 38, y, buf);
        if(t->event_cm[i] != TIDE_NO_HEIGHT) {
            fmt_height(hb, sizeof(hb), shown_cm(app, t->event_cm[i]));
            snprintf(buf, sizeof(buf), "%s m", hb);
            canvas_draw_str_aligned(canvas, 126, y, AlignRight, AlignBottom, buf);
        }
    }
    if(!has_heights(app->tide_port)) {
        const TidePort* p = &tide_ports[app->tide_port];
        canvas_set_font(canvas, FontBatteryPercent);
        snprintf(
            buf,
            sizeof(buf),
            "HW %s %dh%02d %s",
            tide_ports[p->gauge].name,
            abs(p->offset_min) / 60,
            abs(p->offset_min) % 60,
            p->offset_min < 0 ? "earlier" : "later");
        canvas_draw_str(canvas, 2, 46, buf);
        canvas_draw_str(canvas, 2, 55, "Approx. time, no heights");
        canvas_draw_str(canvas, 2, 63, "Prediction, not for nav.");
        return;
    }

    // Aujourd'hui : niveau actuel et sens de la maree
    int32_t local = local_now(app);
    canvas_set_font(canvas, FontBatteryPercent);
    if(local / 1440 == t->day) {
        int32_t minute = local % 1440, i = minute / 6;
        int32_t cm = t->curve[i] + (t->curve[i + 1] - t->curve[i]) * (minute % 6) / 6;
        fmt_height(hb, sizeof(hb), shown_cm(app, cm));
        snprintf(buf, sizeof(buf), "NOW %s m %s", hb, t->curve[i + 1] >= t->curve[i] ? "RISING" : "FALLING");
        hh_fg(canvas, app);
        canvas_draw_box(canvas, 0, 56, HH_W, 8);
        hh_bg(canvas, app);
        canvas_draw_str(canvas, 2, 63, buf);
        hh_fg(canvas, app);
    } else if(t->event_count < 5) {
        canvas_draw_str(canvas, 2, 63, "Prediction, not for nav.");
    }
}

// Message des ecrans qui ont besoin des hauteurs, pour un port ou l'on n'a que l'heure
static bool no_heights(Canvas* canvas, App* app) {
    if(has_heights(app->tide_port)) return false;
    header(canvas, app, tide_ports[app->tide_port].name, NULL);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 30, AlignCenter, AlignBottom, "No tide heights for this port");
    canvas_draw_str_aligned(canvas, 64, 42, AlignCenter, AlignBottom, "(high water time only)");
    canvas_draw_str_aligned(canvas, 64, 56, AlignCenter, AlignBottom, "Pick another port");
    return true;
}

static void draw_curve(Canvas* canvas, App* app) {
    TideState* t = &app->s.tide;
    char buf[64], hb[24];
    if(no_heights(canvas, app)) return;
    ensure_day(app);
    day_label(buf, sizeof(buf), app, t->day);
    header(canvas, app, tide_ports[app->tide_port].name, buf);

    // Echelle : du plus bas au plus haut de la journee, avec une marge
    int32_t lo = 32767, hi = -32768;
    for(int32_t i = 0; i < TIDE_SAMPLES; i++) {
        if(t->curve[i] < lo) lo = t->curve[i];
        if(t->curve[i] > hi) hi = t->curve[i];
    }
    const int32_t top = 13, bottom = 49, left = 4;
    if(hi - lo < 50) hi = lo + 50;
    // Courbe remplie en trame, contour plein ; 1 pixel = 12 minutes
    int32_t prev_y = 0;
    for(int32_t x = 0; x <= 120; x++) {
        int32_t y = bottom - (t->curve[x * 2] - lo) * (bottom - top) / (hi - lo);
        for(int32_t yy = y + 1; yy <= bottom + 2; yy++) {
            if(hh_bayer(left + x, yy) < 70) canvas_draw_dot(canvas, left + x, yy);
        }
        if(x) canvas_draw_line(canvas, left + x - 1, prev_y, left + x, y);
        prev_y = y;
    }
    // Graduations : toutes les 6 heures
    canvas_set_font(canvas, FontBatteryPercent);
    for(int32_t h = 0; h <= 24; h += 6) {
        int32_t x = left + h * 5;
        canvas_draw_line(canvas, x, bottom + 3, x, bottom + 4);
    }
    // Curseur
    int32_t cx = left + t->cursor / 12;
    for(int32_t y = top - 1; y <= bottom + 2; y += 2) canvas_draw_dot(canvas, cx, y);
    int32_t i = t->cursor / 6;
    int32_t cm = t->curve[i] + (t->curve[i + 1 < TIDE_SAMPLES ? i + 1 : i] - t->curve[i]) * (t->cursor % 6) / 6;
    int32_t cy = bottom - (cm - lo) * (bottom - top) / (hi - lo);
    hh_bg(canvas, app);
    canvas_draw_disc(canvas, cx, cy, 2);
    hh_fg(canvas, app);
    canvas_draw_circle(canvas, cx, cy, 2);

    fmt_height(hb, sizeof(hb), shown_cm(app, cm));
    bool rising = t->curve[i + 1 < TIDE_SAMPLES ? i + 1 : i] >= t->curve[i];
    snprintf(
        buf,
        sizeof(buf),
        "%s%02d:%02d %sm %s",
        t->follow_now ? "NOW " : "",
        t->cursor / 60,
        t->cursor % 60,
        hb,
        rising ? "RISING" : "FALLING");
    canvas_draw_box(canvas, 0, 56, HH_W, 8);
    hh_bg(canvas, app);
    canvas_draw_str(canvas, 2, 63, buf);
    hh_fg(canvas, app);
}

static void draw_springs(Canvas* canvas, App* app) {
    TideState* t = &app->s.tide;
    char buf[80];
    if(no_heights(canvas, app)) return;
    header(canvas, app, tide_ports[app->tide_port].name, "TIDAL RANGE");
    canvas_set_font(canvas, FontSecondary);
    if(t->range_done < TIDE_DAYS + 4) {
        snprintf(buf, sizeof(buf), "Computing... %d/%d", t->range_done, TIDE_DAYS + 4);
        canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignBottom, buf);
        return;
    }
    // Barres : marnage de chacun des 16 jours (r[1] = aujourd'hui). Vive-eau et morte-eau : premier
    // maximum et premier minimum de la serie lissee sur 5 jours (le marnage d'un jour isole
    // oscille a cause de l'inegalite entre les deux marees de la journee).
    const int16_t* r = t->range_cm + 1;
    int32_t hi = 0, lo = 32767, spring = -1, neap = -1;
    int32_t sm[TIDE_DAYS + 2];
    for(int32_t d = 1; d <= TIDE_DAYS; d++) {
        if(r[d] > hi) hi = r[d];
        if(r[d] < lo) lo = r[d];
    }
    for(int32_t d = 1; d <= TIDE_DAYS; d++) sm[d] = r[d - 2] + 2 * r[d - 1] + 3 * r[d] + 2 * r[d + 1] + r[d + 2];
    for(int32_t d = 2; d < TIDE_DAYS; d++) {
        if(spring < 0 && sm[d] >= sm[d - 1] && sm[d] > sm[d + 1]) spring = d;
        if(neap < 0 && sm[d] <= sm[d - 1] && sm[d] < sm[d + 1]) neap = d;
    }
    canvas_set_font(canvas, FontBatteryPercent);
    for(int32_t d = 1; d <= TIDE_DAYS; d++) {
        // Hauteur de barre : de 5 px (plus petit marnage) a 24 px (plus grand)
        int32_t x = 1 + (d - 1) * 8, h = 5 + (r[d] - lo) * 19 / (hi > lo ? hi - lo : 1);
        if(d == 1) {
            canvas_draw_box(canvas, x, 36 - h, 6, h);
        } else {
            canvas_draw_frame(canvas, x, 36 - h, 6, h);
        }
        if(d == spring) canvas_draw_str(canvas, x + 1, 44, "S");
        if(d == neap) canvas_draw_str(canvas, x + 1, 44, "N");
    }
    canvas_set_font(canvas, FontSecondary);
    int32_t today = r[1];
    const char* trend = r[2] > today ? "growing" : "easing";
    snprintf(buf, sizeof(buf), "Today %ld.%ld m, %s", (long)(today / 100), (long)(today % 100 / 10), trend);
    canvas_draw_str(canvas, 1, 54, buf);
    int32_t y, m, dd;
    char a[32] = "-", b[32] = "-";
    if(spring > 0) {
        int32_t day = t->range_from + spring - 1;
        cal_date(day, &y, &m, &dd);
        snprintf(a, sizeof(a), "%s %ld.%02ld", wd_short[cal_weekday(day)], (long)dd, (long)m);
    }
    if(neap > 0) {
        int32_t day = t->range_from + neap - 1;
        cal_date(day, &y, &m, &dd);
        snprintf(b, sizeof(b), "%s %ld.%02ld", wd_short[cal_weekday(day)], (long)dd, (long)m);
    }
    snprintf(buf, sizeof(buf), "Spr. %s  Neap %s", a, b);
    canvas_draw_str(canvas, 1, 63, buf);
}

static void fmt_latlon(char* out, size_t size, float v, char pos, char neg) {
    float a = fabsf(v);
    int32_t deg = (int32_t)a;
    float min = (a - deg) * 60.0f;
    snprintf(out, size, "%ld %04.1f'%c", (long)deg, (double)min, v >= 0 ? pos : neg);
}

static void draw_course(Canvas* canvas, App* app) {
    char buf[80];
    const NavPort* a = &nav_ports[app->nav_from];
    const NavPort* b = &nav_ports[app->nav_to];
    header(canvas, app, "COURSE", "RHUMB LINE");
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%s > %s", a->name, b->name);
    canvas_draw_str(canvas, 1, 19, buf);
    if(app->nav_from == app->nav_to) {
        canvas_draw_str(canvas, 1, 34, "Pick two different ports");
        canvas_draw_str(canvas, 1, 46, "Up/Down: from   Left/Right: to");
        return;
    }
    float course, dist;
    rhumb(a, b, &course, &dist);
    int32_t tc = (int32_t)lroundf(course) % 360;
    int32_t mc = ((tc - app->nav_var) % 360 + 360) % 360;
    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%03ld T   %03ld M", (long)tc, (long)mc);
    canvas_draw_str(canvas, 1, 31, buf);
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%.1f NM", (double)dist);
    canvas_draw_str_aligned(canvas, 126, 31, AlignRight, AlignBottom, buf);

    uint8_t kn = nav_speeds[app->nav_speed];
    int32_t minutes = (int32_t)lroundf(dist / kn * 60.0f);
    snprintf(buf, sizeof(buf), "At %u kn: %ldh%02ld", (unsigned)kn, (long)(minutes / 60), (long)(minutes % 60));
    canvas_draw_str(canvas, 1, 41, buf);
    snprintf(buf, sizeof(buf), "Back %03ld T", (long)((tc + 180) % 360));
    canvas_draw_str_aligned(canvas, 126, 41, AlignRight, AlignBottom, buf);

    char la[28], lo[28];
    fmt_latlon(la, sizeof(la), b->lat, 'N', 'S');
    fmt_latlon(lo, sizeof(lo), b->lon, 'E', 'W');
    snprintf(buf, sizeof(buf), "To %s %s", la, lo);
    canvas_draw_str(canvas, 1, 51, buf);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "Var %d%c  Straight line", abs(app->nav_var), app->nav_var >= 0 ? 'E' : 'W');
    canvas_draw_box(canvas, 0, 56, HH_W, 8);
    hh_bg(canvas, app);
    canvas_draw_str(canvas, 2, 63, buf);
    hh_fg(canvas, app);
}

void marine_draw(Canvas* canvas, App* app) {
    hh_fg(canvas, app);
    switch(app->mode) {
    case ModeTideTable:
        draw_table(canvas, app);
        break;
    case ModeTideCurve:
        draw_curve(canvas, app);
        break;
    case ModeTideSprings:
        draw_springs(canvas, app);
        break;
    case ModeDepth:
        draw_depth(canvas, app);
        break;
    default:
        draw_course(canvas, app);
        break;
    }
}

/* ---------- Touches ---------- */

static void change_port(App* app, int32_t delta) {
    TideState* t = &app->s.tide;
    app->tide_port = (uint8_t)((app->tide_port + TIDE_PORTS + delta) % TIDE_PORTS);
    app->marine_dirty = 40;
    t->valid = false;
    t->range_done = 0;
}

void marine_input(App* app, InputKey key, InputType type) {
    TideState* t = &app->s.tide;
    bool press = type == InputTypeShort || type == InputTypeRepeat;
    if(app->mode == ModeDepth) {
        if(!press) return;
        int32_t step = key == InputKeyRight ? 10 : key == InputKeyLeft ? -10 : 0;
        if(key == InputKeyUp) t->field = (uint8_t)((t->field + 3) % 4);
        if(key == InputKeyDown || key == InputKeyOk) t->field = (uint8_t)((t->field + 1) % 4);
        if(step && t->field == 0) change_port(app, step > 0 ? 1 : -1);
        if(step && t->field == 1) app->draft_cm = (int16_t)(app->draft_cm + step < 10 ? 10 : app->draft_cm + step > 1500 ? 1500 : app->draft_cm + step);
        if(step && t->field == 2) app->chart_cm = (int16_t)(app->chart_cm + step < -500 ? -500 : app->chart_cm + step > 3000 ? 3000 : app->chart_cm + step);
        if(step && t->field == 3) app->margin_cm = (int16_t)(app->margin_cm + step < 0 ? 0 : app->margin_cm + step > 500 ? 500 : app->margin_cm + step);
        if(step) app->marine_dirty = 40;
        return;
    }
    if(app->mode == ModeCourse) {
        if(key == InputKeyOk && type == InputTypeLong) {
            app->nav_var = app->nav_var >= 5 ? -3 : app->nav_var + 1; // declinaison : -3 a +5
            app->marine_dirty = 40;
            return;
        }
        if(!press) return;
        app->marine_dirty = 40;
        if(key == InputKeyUp) app->nav_from = (uint8_t)((app->nav_from + NAV_PORTS - 1) % NAV_PORTS);
        if(key == InputKeyDown) app->nav_from = (uint8_t)((app->nav_from + 1) % NAV_PORTS);
        if(key == InputKeyLeft) app->nav_to = (uint8_t)((app->nav_to + NAV_PORTS - 1) % NAV_PORTS);
        if(key == InputKeyRight) app->nav_to = (uint8_t)((app->nav_to + 1) % NAV_PORTS);
        if(key == InputKeyOk && type == InputTypeShort) app->nav_speed = (uint8_t)((app->nav_speed + 1) % COUNT_OF(nav_speeds));
        return;
    }
    if(key == InputKeyOk && type == InputTypeLong) {
        app->tide_taw = !app->tide_taw; // niveau de reference : LAT (cartes) ou TAW
        app->marine_dirty = 40;
        return;
    }
    if(!press) return;
    if(app->mode == ModeTideTable) {
        if(key == InputKeyLeft) change_port(app, -1);
        if(key == InputKeyRight) change_port(app, 1);
        if(key == InputKeyUp || key == InputKeyDown) {
            t->day += key == InputKeyDown ? 1 : -1;
            t->valid = false;
        }
        if(key == InputKeyOk && type == InputTypeShort) {
            t->day = local_now(app) / 1440;
            t->valid = false;
        }
    } else if(app->mode == ModeTideCurve) {
        if(key == InputKeyUp) change_port(app, -1);
        if(key == InputKeyDown) change_port(app, 1);
        if(key == InputKeyLeft || key == InputKeyRight) {
            // Curseur par pas de 10 minutes ; il passe au jour voisin en bout de courbe
            t->follow_now = false;
            int32_t c = t->cursor - t->cursor % 10 + (key == InputKeyRight ? 10 : (t->cursor % 10 ? 0 : -10));
            if(c >= 1440) {
                c -= 1440;
                t->day++;
                t->valid = false;
            } else if(c < 0) {
                c += 1440;
                t->day--;
                t->valid = false;
            }
            t->cursor = (int16_t)c;
        }
        if(key == InputKeyOk && type == InputTypeShort) {
            t->follow_now = true;
            t->day = local_now(app) / 1440;
            t->valid = false;
        }
    } else {
        if(key == InputKeyLeft || key == InputKeyUp) change_port(app, -1);
        if(key == InputKeyRight || key == InputKeyDown) change_port(app, 1);
    }
}

/*
 * Flipverse - src/marine.c
 * Utilise par : Marlin
 *
 * Outils marins pour la cote belge, l'Escaut et les grands ports d'Europe de l'Ouest :
 * - marees : heures et hauteurs des pleines et basses mers, courbe du jour, vives-eaux et
 *   mortes-eaux, calcul de profondeur selon le tirant d'eau ;
 * - choix du port par region ;
 * - tables de marees personnelles lues sur la carte SD (dossier tides/, fichiers CSV) ;
 * - cap et distance entre ports (loxodromie).
 *
 * Familles de ports :
 * - Nieuwpoort, Oostende, Zeebrugge (harmonique), Blankenberge (interpole) ;
 * - Vlissingen, Prosperpolder, Antwerpen : ports rattaches. Heures et hauteurs deduites des
 *   marees de Zeebrugge par des relations ajustees sur les tables officielles de janvier 2025
 *   (environ 3 min et 5 cm d'ecart type en pleine mer, 6 a 9 min et 6 cm en basse mer) ;
 * - Terneuzen, Hansweert : heure de la pleine mer seulement, par les ecarts moyens publies
 *   dans les Getijtafels (Vlaamse Hydrografie) ;
 * - les ports europeens (Manche, Atlantique, Mediterranee, mer du Nord) : prediction
 *   harmonique generique, constantes de src/tide_ports.inc (voir tools/gen_tides.py) ;
 * - les tables de la carte SD : pleines et basses mers lues telles quelles.
 *
 * Marees belges : prediction harmonique a 49 composantes. Constantes tirees de "Harmonic tidal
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
};
#define BEL_PORTS COUNT_OF(tide_ports)
#define BLANK_OOSTENDE 0.22f // poids d'Oostende dans l'interpolation (Zeebrugge : le reste)

/* ---------- Ports europeens (src/tide_ports.inc) ---------- */

// Une composante : vitesse, nombres de Doodson sur (T s h p N p1), dephasage, correction nodale.
// nodal = {2 x puissance de f(M2), 2 x multiple de u(M2), O1, K1, K2} ; special : serie propre
// (1 MM, 2 MF, 3 J1, 4 OO1, 5 L2). Memes definitions que tools/tide_model.py.
typedef struct {
    float speed; // degres par heure
    int8_t d[6];
    int16_t offset; // degres
    int8_t nodal[5];
    uint8_t special;
} TideWave;

typedef struct {
    const char* name;
    uint8_t region; // index dans tide_regions
    uint8_t zone; // fuseau horaire du port
    bool chart_datum; // zero des cartes des tables officielles (sinon plus basse mer astronomique)
    int16_t z0_cm; // niveau moyen au-dessus de ce zero
    uint16_t first; // premiere composante dans euro_terms
    uint8_t count;
} EuroPort;

typedef struct {
    uint8_t wave; // index dans tide_waves
    uint16_t amp_mm;
    uint16_t phase; // centiemes de degre (retard de phase, temps universel)
} EuroTerm;

#include "tide_ports.inc"
#define EURO_PORTS COUNT_OF(euro_ports)
#define TIDE_REGIONS COUNT_OF(tide_regions)
#define REGION_SCHELDT 1
#define REGION_TABLES (TIDE_REGIONS - 1)
#define WAVES COUNT_OF(tide_waves)

/* ---------- Tables de la carte SD (dossier tides/) ---------- */

#define TABLES_MAX 12
#define TABLE_DIR "tides"

typedef struct {
    char file[40]; // nom du fichier dans tides/
    char name[16];
    char datum[6];
    uint8_t zone;
    bool utc; // heures en temps universel (sinon heure locale du fuseau)
    bool heights; // la premiere maree de la table a une hauteur
} TablePort;

static TablePort tables[TABLES_MAX];
static uint8_t table_count;
static bool tables_scanned;

// Les quatre familles de ports, dans l'ordre de leurs numeros
typedef enum {
    FamilyBelgian, // tide_ports
    FamilyEuro, // euro_ports
    FamilyTable, // tables
} PortFamily;

static uint8_t port_count(void) {
    return (uint8_t)(BEL_PORTS + EURO_PORTS + table_count);
}

static PortFamily port_family(uint8_t port) {
    if(port < BEL_PORTS) return FamilyBelgian;
    if(port < BEL_PORTS + EURO_PORTS) return FamilyEuro;
    return FamilyTable;
}

static const EuroPort* euro_of(uint8_t port) {
    return &euro_ports[port - BEL_PORTS];
}

static TablePort* table_of(uint8_t port) {
    return &tables[port - BEL_PORTS - EURO_PORTS];
}

static const char* port_name(uint8_t port) {
    switch(port_family(port)) {
    case FamilyBelgian:
        return tide_ports[port].name;
    case FamilyEuro:
        return euro_of(port)->name;
    default:
        return table_of(port)->name;
    }
}

static uint8_t port_region(uint8_t port) {
    switch(port_family(port)) {
    case FamilyBelgian:
        return tide_ports[port].kind == PortHarmonic || tide_ports[port].kind == PortBlend ? 0 : REGION_SCHELDT;
    case FamilyEuro:
        return euro_of(port)->region;
    default:
        return REGION_TABLES;
    }
}

// Fuseau horaire du port : les heures de maree sont celles du port, comme sur les tables
static uint8_t port_zone(uint8_t port) {
    switch(port_family(port)) {
    case FamilyBelgian:
        return ZONE_BRUSSELS;
    case FamilyEuro:
        return euro_of(port)->zone;
    default:
        return table_of(port)->zone;
    }
}

static bool has_heights(uint8_t port) {
    switch(port_family(port)) {
    case FamilyBelgian:
        return tide_ports[port].kind != PortTimeOnly;
    case FamilyEuro:
        return true;
    default:
        return table_of(port)->heights;
    }
}

// Ecart (cm) entre le niveau de reference interne et le zero des cartes (plus basse mer)
static int32_t chart_offset_cm(uint8_t port) {
    switch(port_family(port)) {
    case FamilyBelgian:
        return (int32_t)lroundf(tide_ports[port].lat * 100.0f); // hauteurs internes : TAW
    case FamilyEuro:
        return euro_of(port)->z0_cm; // hauteurs internes : niveau moyen
    default:
        return 0; // hauteurs internes : celles de la table
    }
}

// Nom du niveau de reference affiche
static const char* datum_name(const App* app, uint8_t port) {
    switch(port_family(port)) {
    case FamilyBelgian:
        return app->tide_taw ? "TAW" : "LAT";
    case FamilyEuro:
        return app->tide_taw ? "MSL" : euro_of(port)->chart_datum ? "CD" : "LAT";
    default:
        return table_of(port)->datum;
    }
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

// Port europeen : amplitude (cm), phase (radians) et vitesse (radians par heure) de chaque
// composante a l'instant du dernier euro_setup
typedef struct {
    float amp, phase, speed;
} EuroWave;

static EuroWave euro_setup_waves[64];
static uint8_t euro_setup_count;

// Corrections nodales : f et u (degres) de M2, O1, K1, K2 puis des series propres
enum {
    NodM2,
    NodO1,
    NodK1,
    NodK2,
    NodMm,
    NodMf,
    NodJ1,
    NodOo1,
    NodL2,
    NodCount,
};

static void euro_setup(uint8_t port, int32_t utc_min) {
    // Arguments astronomiques (degres) : T, s, h, p, N, p1 (voir tools/tide_model.py)
    double days = utc_min / D(1440.0) - D(10957.5);
    double t = days / D(36525.0);
    double a[6];
    a[0] = D(15.0) * (double)(((utc_min % 1440) + 1440) % 1440) / D(60.0) + D(180.0);
    a[1] = D(218.3164) + D(481267.8812) * t;
    a[2] = D(280.4665) + D(36000.7698) * t;
    a[3] = D(83.3532) + D(4069.0137) * t;
    a[4] = D(125.0445) - D(1934.1363) * t;
    a[5] = D(282.9404) + D(1.7195) * t;
    for(int32_t i = 0; i < 6; i++) a[i] = dmod360(a[i]);

    float n = (float)a[4] * DEGF;
    float cn = cosf(n), sn = sinf(n), c2n = cosf(2 * n), s2n = sinf(2 * n), c3n = cosf(3 * n), s3n = sinf(3 * n);
    float f[NodCount], u[NodCount];
    f[NodM2] = 1.0004f - 0.0373f * cn + 0.0002f * c2n;
    u[NodM2] = -2.14f * sn;
    f[NodO1] = 1.0089f + 0.1871f * cn - 0.0147f * c2n + 0.0014f * c3n;
    u[NodO1] = 10.80f * sn - 1.34f * s2n + 0.19f * s3n;
    f[NodK1] = 1.0060f + 0.1150f * cn - 0.0088f * c2n + 0.0006f * c3n;
    u[NodK1] = -8.86f * sn + 0.68f * s2n - 0.07f * s3n;
    f[NodK2] = 1.0246f + 0.2863f * cn + 0.0083f * c2n - 0.0015f * c3n;
    u[NodK2] = -17.74f * sn + 0.68f * s2n - 0.04f * s3n;
    f[NodMm] = 1.0000f - 0.1300f * cn + 0.0013f * c2n;
    u[NodMm] = 0;
    f[NodMf] = 1.0429f + 0.4135f * cn - 0.0040f * c2n;
    u[NodMf] = -23.74f * sn + 2.68f * s2n - 0.38f * s3n;
    f[NodJ1] = 1.0129f + 0.1676f * cn - 0.0170f * c2n + 0.0016f * c3n;
    u[NodJ1] = -12.94f * sn + 1.34f * s2n - 0.19f * s3n;
    f[NodOo1] = 1.1027f + 0.6504f * cn + 0.0317f * c2n - 0.0014f * c3n;
    u[NodOo1] = -36.68f * sn + 4.02f * s2n - 0.57f * s3n;
    // L2 depend aussi du perigee lunaire (Schureman, formule 215)
    float cos_i = 0.91370f - 0.03569f * cn;
    float tan2 = (1 - cos_i) / (1 + cos_i);
    float xi = 11.87f * sn - 1.34f * s2n + 0.19f * s3n;
    float pp = ((float)a[3] - xi) * DEGF;
    float ra = sqrtf(1 - 12 * tan2 * cosf(2 * pp) + 36 * tan2 * tan2);
    f[NodL2] = f[NodM2] * ra;
    u[NodL2] = u[NodM2] - atan2f(sinf(2 * pp), 1 / (6 * tan2) - cosf(2 * pp)) / DEGF;
    float root_m2 = sqrtf(f[NodM2]);

    const EuroPort* e = euro_of(port);
    euro_setup_count = 0;
    for(uint16_t k = 0; k < e->count && euro_setup_count < COUNT_OF(euro_setup_waves); k++) {
        const EuroTerm* term = &euro_terms[e->first + k];
        const TideWave* w = &tide_waves[term->wave];
        double v = w->offset;
        for(int32_t i = 0; i < 6; i++) v += w->d[i] * a[i];
        float ff, uu;
        if(w->special) {
            ff = f[NodMm + w->special - 1];
            uu = u[NodMm + w->special - 1];
        } else {
            ff = 1.0f;
            for(int32_t j = 0; j < w->nodal[0]; j++) ff *= root_m2;
            for(int32_t b = 0; b < 3; b++) {
                for(int32_t j = 0; j < abs(w->nodal[2 + b]); j++) ff *= f[NodO1 + b];
            }
            uu = w->nodal[1] * 0.5f * u[NodM2] + w->nodal[2] * u[NodO1] + w->nodal[3] * u[NodK1] + w->nodal[4] * u[NodK2];
        }
        EuroWave* out = &euro_setup_waves[euro_setup_count++];
        out->amp = ff * term->amp_mm / 10.0f;
        out->phase = ((float)dmod360(v + (double)uu) - term->phase / 100.0f) * DEGF;
        out->speed = w->speed * DEGF;
    }
}

// Hauteur (cm par rapport au niveau moyen) `hours` heures apres l'instant du dernier euro_setup
static float euro_height(float hours) {
    float sum = 0;
    for(uint8_t k = 0; k < euro_setup_count; k++) {
        const EuroWave* w = &euro_setup_waves[k];
        sum += w->amp * cosf(w->speed * hours + w->phase);
    }
    return sum;
}

// Prepare le calcul des hauteurs d'un port a partir de l'instant utc_min
static void port_setup(uint8_t port, int32_t utc_min) {
    if(port_family(port) == FamilyEuro) {
        euro_setup(port, utc_min);
    } else {
        tide_setup(utc_min);
    }
}

// Hauteur `hours` heures apres le dernier port_setup : cm au-dessus du TAW (ports belges
// harmoniques ou interpole) ou par rapport au niveau moyen (ports europeens)
static float tide_height(uint8_t port, float hours) {
    if(port_family(port) == FamilyEuro) return euro_height(hours);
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
static void pick_open_region(App* app, uint8_t region);
static void draw_picker(Canvas* canvas, App* app);

/* ---------- Temps ---------- */

static int32_t now_utc(const App* app, uint8_t* second) {
    return hh_now_utc(app, second);
}

// Les heures de maree sont celles du fuseau du port affiche (heure d'ete comprise)
static int32_t local_now(const App* app) {
    uint8_t second;
    int32_t utc = now_utc(app, &second);
    return utc + zone_offset_at(port_zone(app->tide_port), utc);
}

// Minute UTC du debut (00:00 local) du jour local `day`, dans le fuseau `zone`
static int32_t zone_day_start(uint8_t zone, int32_t day) {
    int32_t guess = day * 1440 - zone_offset_at(zone, day * 1440);
    return day * 1440 - zone_offset_at(zone, guess);
}

static int32_t day_start_utc(const App* app, int32_t day) {
    return zone_day_start(port_zone(app->tide_port), day);
}

static const char* const wd_short[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

/* ---------- Tables de la carte SD ---------- */

// Format (voir README, "Your own tide tables") : une maree par ligne, champs separes par ',',
// ';' ou tabulation : date (AAAA-MM-JJ ou JJ/MM/AAAA), heure (HH:MM), type (HW/LW, PM/BM,
// High/Low...) et hauteur en metres (facultative). Lignes d'en-tete "# cle: valeur" : name,
// zone (LON, BRU, UTC ou un autre code de ville), times (UTC ou local), datum.

typedef struct {
    int32_t utc; // minute UTC
    int16_t cm; // TIDE_NO_HEIGHT : heure seule
    int8_t high; // 1 pleine mer, 0 basse mer, -1 inconnu
} TableEvent;

#define TABLE_CACHE 128
static TableEvent table_cache[TABLE_CACHE];
static uint8_t table_cache_count;
static int16_t table_cache_port = -1;
static int32_t table_cache_from, table_cache_to; // fenetre chargee (minutes UTC)

static char lower(char c) {
    return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

static bool starts_with(const char* s, const char* prefix) {
    while(*prefix) {
        if(lower(*s++) != *prefix++) return false;
    }
    return true;
}

static const char* skip_spaces(const char* s) {
    while(*s == ' ' || *s == '\t' || *s == '"') s++;
    return s;
}

// Lit un entier de `digits` chiffres au plus ; false s'il n'y en a aucun
static bool read_int(const char** s, int32_t digits, int32_t* out) {
    int32_t v = 0, n = 0;
    while(n < digits && **s >= '0' && **s <= '9') {
        v = v * 10 + (**s - '0');
        (*s)++;
        n++;
    }
    *out = v;
    return n > 0;
}

// Date AAAA-MM-JJ, AAAA/MM/JJ ou JJ/MM/AAAA (JJ-MM-AAAA, JJ.MM.AAAA) : jours depuis 1970
static bool parse_date(const char** s, int32_t* day) {
    int32_t a, b, c;
    const char* p = *s;
    if(!read_int(&p, 4, &a) || (*p != '-' && *p != '/' && *p != '.')) return false;
    p++;
    if(!read_int(&p, 2, &b) || (*p != '-' && *p != '/' && *p != '.')) return false;
    p++;
    if(!read_int(&p, 4, &c)) return false;
    int32_t y = a > 31 ? a : c, m = b, d = a > 31 ? c : a;
    if(y < 100) y += 2000;
    if(m < 1 || m > 12 || d < 1 || d > 31 || y < 1971 || y > 2037) return false;
    *day = cal_days(y, m, d);
    *s = p;
    return true;
}

// Heure HH:MM ou HHhMM : minute du jour
static bool parse_time(const char** s, int32_t* minute) {
    int32_t h, m;
    const char* p = *s;
    if(!read_int(&p, 2, &h) || (*p != ':' && *p != 'h' && *p != 'H')) return false;
    p++;
    if(!read_int(&p, 2, &m) || h > 23 || m > 59) return false;
    if(*p == ':') { // secondes ignorees
        int32_t sec;
        p++;
        read_int(&p, 2, &sec);
    }
    *minute = h * 60 + m;
    *s = p;
    return true;
}

// Hauteur en metres ("4.35", "4,35", "-0.2") : cm
static bool parse_height(const char* s, int16_t* cm) {
    s = skip_spaces(s);
    bool neg = *s == '-';
    if(*s == '-' || *s == '+') s++;
    int32_t whole, frac = 0, scale = 1;
    if(!read_int(&s, 3, &whole)) return false;
    if(*s == '.' || *s == ',') {
        s++;
        int32_t digits = 0;
        while(*s >= '0' && *s <= '9') {
            if(digits < 2) {
                frac = frac * 10 + (*s - '0');
                scale *= 10;
            }
            digits++;
            s++;
        }
    }
    int32_t v = whole * 100 + frac * 100 / scale;
    *cm = (int16_t)(neg ? -v : v);
    return true;
}

// Zone d'un en-tete "zone:" : code de ville (LON, BRU...) ou fuseau IANA d'Europe de l'Ouest
static int32_t parse_zone(const char* v) {
    if(starts_with(v, "europe/london") || starts_with(v, "europe/lisbon") || starts_with(v, "europe/dublin")) {
        return ZONE_LONDON;
    }
    if(starts_with(v, "europe/")) return ZONE_BRUSSELS;
    if(strlen(v) < 3) return -1;
    for(uint8_t i = 0; i < ZONE_COUNT; i++) {
        const char* code = zone_get(i)->code;
        if(lower(v[0]) == lower(code[0]) && lower(v[1]) == lower(code[1]) && lower(v[2]) == lower(code[2])) return i;
    }
    return -1;
}

// Decoupe une ligne de donnees en maree ; false si ce n'en est pas une (titre de colonnes...).
// Mots separes par des espaces et par ';' (virgule decimale permise), sinon par des
// tabulations ou des virgules. Le premier nombre apres l'heure est la hauteur.
static bool parse_event(const char* line, int32_t* day, int32_t* minute, int8_t* high, int16_t* cm) {
    char sep = strchr(line, ';') ? ';' : strchr(line, '\t') ? '\t' : ',';
    char word[32];
    bool have_day = false, have_time = false;
    *high = -1;
    *cm = TIDE_NO_HEIGHT;
    const char* p = line;
    while(*p) {
        size_t n = 0;
        while(*p && *p != sep && *p != ' ' && *p != '\t') {
            if(n < sizeof(word) - 1) word[n++] = *p;
            p++;
        }
        word[n] = '\0';
        if(*p) p++;
        const char* f = skip_spaces(word);
        if(!*f) continue;
        if(!have_day && parse_date(&f, day)) {
            have_day = true;
            if(*f == 'T' || *f == 't') f++;
            if(parse_time(&f, minute)) have_time = true;
            continue;
        }
        if(have_day && !have_time && parse_time(&f, minute)) {
            have_time = true;
            continue;
        }
        char c = lower(*f);
        if(c >= 'a' && c <= 'z') {
            // HW, High, PM (pleine mer), Pleamar, HM / LW, Low, BM (basse mer), Bajamar, NW
            if(*high < 0 && (c == 'h' || c == 'p')) *high = 1;
            if(*high < 0 && (c == 'l' || c == 'b' || c == 'n')) *high = 0;
            continue;
        }
        if(have_time && *cm == TIDE_NO_HEIGHT) parse_height(f, cm);
    }
    return have_day && have_time;
}

typedef struct {
    TablePort* table;
    bool done;
} TableScan;

// En-tete d'une table : jusqu'a la premiere maree
static bool table_header_line(const char* text, void* ctx) {
    TableScan* scan = ctx;
    TablePort* t = scan->table;
    text = skip_spaces(text);
    if(*text == '#') {
        text = skip_spaces(text + 1);
        const char* v = strchr(text, ':');
        if(!v) v = strchr(text, '=');
        if(!v) return true;
        v = skip_spaces(v + 1);
        if(starts_with(text, "name")) {
            snprintf(t->name, sizeof(t->name), "%s", v);
        } else if(starts_with(text, "zone")) {
            int32_t z = parse_zone(v);
            if(z >= 0) t->zone = (uint8_t)z;
        } else if(starts_with(text, "times")) {
            t->utc = starts_with(v, "utc") || starts_with(v, "gmt");
        } else if(starts_with(text, "datum")) {
            snprintf(t->datum, sizeof(t->datum), "%s", v);
        }
        return true;
    }
    int32_t day, minute;
    int8_t high;
    int16_t cm;
    if(!parse_event(text, &day, &minute, &high, &cm)) return true;
    t->heights = cm != TIDE_NO_HEIGHT;
    scan->done = true;
    return false;
}

static bool table_file(const char* name, void* ctx) {
    App* app = ctx;
    size_t len = strlen(name);
    if(table_count >= TABLES_MAX || len < 5 || len >= sizeof(tables[0].file) || !starts_with(name + len - 4, ".csv")) {
        return true;
    }
    TablePort* t = &tables[table_count];
    memset(t, 0, sizeof(*t));
    snprintf(t->file, sizeof(t->file), "%s", name);
    snprintf(t->name, sizeof(t->name), "%.*s", (int)(len - 4), name);
    snprintf(t->datum, sizeof(t->datum), "CD");
    t->zone = app->zone_home;
    char path[56];
    snprintf(path, sizeof(path), "%s/%s", TABLE_DIR, name);
    TableScan scan = {t, false};
    hh_read_data_lines(path, table_header_line, &scan);
    if(!scan.done) return true; // aucune maree lisible : fichier ignore
    // Range par nom (tri par insertion)
    uint8_t k = table_count++;
    while(k > 0 && strcmp(tables[k - 1].name, tables[k].name) > 0) {
        TablePort tmp = tables[k - 1];
        tables[k - 1] = tables[k];
        tables[k] = tmp;
        k--;
    }
    return true;
}

static void tables_scan(App* app) {
    if(tables_scanned) return;
    tables_scanned = true;
    table_count = 0;
    hh_list_data_dir(TABLE_DIR, table_file, app);
}

typedef struct {
    const TablePort* table;
    int32_t from, to;
} TableLoad;

static bool table_event_line(const char* text, void* ctx) {
    TableLoad* load = ctx;
    text = skip_spaces(text);
    if(*text == '#') return true;
    int32_t day, minute;
    int8_t high;
    int16_t cm;
    if(!parse_event(text, &day, &minute, &high, &cm)) return true;
    int32_t utc = day * 1440 + minute;
    if(!load->table->utc) utc = zone_day_start(load->table->zone, day) + minute;
    if(utc < load->from || utc >= load->to) return true;
    // Garde l'ordre chronologique (les fichiers le sont normalement deja)
    if(table_cache_count >= TABLE_CACHE) return false;
    int32_t k = table_cache_count++;
    while(k > 0 && table_cache[k - 1].utc > utc) {
        table_cache[k] = table_cache[k - 1];
        k--;
    }
    table_cache[k] = (TableEvent){utc, cm, high};
    return true;
}

// Charge les marees de la table autour de l'instant `utc` (de 2 jours avant a 22 jours apres)
static void table_load(uint8_t port, int32_t utc) {
    if(table_cache_port == port && utc - 1440 >= table_cache_from && utc + 2880 <= table_cache_to) return;
    const TablePort* t = table_of(port);
    TableLoad load = {t, utc - 2 * 1440, utc + 22 * 1440};
    table_cache_count = 0;
    table_cache_port = port;
    table_cache_from = load.from;
    table_cache_to = load.to;
    char path[56];
    snprintf(path, sizeof(path), "%s/%s", TABLE_DIR, t->file);
    hh_read_data_lines(path, table_event_line, &load);
    if(table_cache_count >= TABLE_CACHE) table_cache_to = table_cache[TABLE_CACHE - 1].utc;
    // Type manquant : pleine mer si plus haute que ses voisines
    for(int32_t i = 0; i < table_cache_count; i++) {
        TableEvent* e = &table_cache[i];
        if(e->high >= 0) continue;
        int32_t a = i > 0 ? table_cache[i - 1].cm : e->cm, b = i + 1 < table_cache_count ? table_cache[i + 1].cm : e->cm;
        e->high = e->cm != TIDE_NO_HEIGHT && e->cm * 2 >= a + b;
    }
}

// Marees de la table de -14 h a +38 h autour du debut du jour (heures depuis start_utc)
static int32_t table_extremes(uint8_t port, int32_t start_utc, Extreme* out, int32_t max) {
    table_load(port, start_utc);
    int32_t n = 0;
    for(int32_t i = 0; i < table_cache_count && n < max; i++) {
        const TableEvent* e = &table_cache[i];
        if(e->utc < start_utc - 14 * 60 || e->utc > start_utc + 38 * 60) continue;
        out[n].hours = (e->utc - start_utc) / 60.0f;
        out[n].cm = e->cm == TIDE_NO_HEIGHT ? 0 : e->cm;
        out[n].high = e->high > 0;
        n++;
    }
    return n;
}


/* ---------- Calcul du jour affiche ---------- */

static void add_event(TideState* t, float hours, float cm, bool high, bool with_height) {
    int32_t minute = (int32_t)lroundf(hours * 60.0f);
    if(minute < 0 || minute >= 1440 || t->event_count >= TIDE_EVENTS) return;
    t->event_min[t->event_count] = (int16_t)minute;
    t->event_cm[t->event_count] = with_height ? (int16_t)lroundf(cm) : TIDE_NO_HEIGHT;
    t->event_high[t->event_count] = high;
    t->event_count++;
}

// Fusionne les doubles pleines (ou basses) mers d'une tenue du plein : deux pleines mers a
// moins de 4 heures, separees par une basse mer a moins de 20 % du marnage sous la plus
// basse des deux, n'en font qu'une (la plus haute). Meme regle que tools/tide_model.py.
static int32_t merge_stands(Extreme* ev, int32_t n) {
    int32_t k = 1;
    while(k + 1 < n) {
        const Extreme *a = &ev[k - 1], *b = &ev[k], *c = &ev[k + 1];
        if(a->high != c->high || b->high == a->high || c->hours - a->hours > 4.0f) {
            k++;
            continue;
        }
        // Marnage : de l'extreme oppose voisin le plus eloigne jusqu'au plus haut des deux
        float span, dip;
        if(a->high) {
            float far = b->cm;
            if(k >= 2 && ev[k - 2].cm < far) far = ev[k - 2].cm;
            if(k + 2 < n && ev[k + 2].cm < far) far = ev[k + 2].cm;
            span = fmaxf(a->cm, c->cm) - far;
            dip = fminf(a->cm, c->cm) - b->cm;
        } else {
            float far = b->cm;
            if(k >= 2 && ev[k - 2].cm > far) far = ev[k - 2].cm;
            if(k + 2 < n && ev[k + 2].cm > far) far = ev[k + 2].cm;
            span = far - fminf(a->cm, c->cm);
            dip = b->cm - fmaxf(a->cm, c->cm);
        }
        if(span > 0 && dip < 0.2f * span) {
            Extreme keep = ((a->cm >= c->cm) == a->high) ? *a : *c;
            ev[k - 1] = keep;
            memmove(&ev[k], &ev[k + 2], (size_t)(n - k - 2) * sizeof(Extreme));
            n -= 2;
            if(k > 1) k--;
        } else {
            k++;
        }
    }
    return n;
}

// Courbe du jour en demi-sinusoides entre des pleines et basses mers connues (heures du jour)
static void curve_between(TideState* t, const Extreme* ex, int32_t n) {
    int32_t k = 0;
    for(int32_t i = 0; i < TIDE_SAMPLES; i++) {
        float h = i * 0.1f;
        if(n < 2) {
            t->curve[i] = n ? (int16_t)lroundf(ex[0].cm) : 0;
            continue;
        }
        while(k + 2 < n && ex[k + 1].hours < h) k++;
        float span = ex[k + 1].hours - ex[k].hours;
        float x = span > 0.01f ? (h - ex[k].hours) / span : 0;
        if(x < 0) x = 0;
        if(x > 1) x = 1;
        float w = 0.5f - 0.5f * cosf(x * 3.14159265f);
        t->curve[i] = (int16_t)lroundf(ex[k].cm + (ex[k + 1].cm - ex[k].cm) * w);
    }
}

// Remplit les marees et la courbe du jour t->day pour le port choisi
static void compute_day(App* app, TideState* t) {
    static Extreme ex[24];
    uint8_t port = app->tide_port;
    int32_t start = day_start_utc(app, t->day);
    t->port = port;
    t->event_count = 0;
    t->valid = true;

    if(port_family(port) == FamilyEuro) {
        // Recherche 6 heures au-dela du jour, pour fusionner les tenues du plein des deux bouts
        port_setup(port, start);
        int32_t n = merge_stands(ex, find_extremes(port, -6.0f, 30.0f, ex, COUNT_OF(ex)));
        for(int32_t i = 0; i < n; i++) add_event(t, ex[i].hours, ex[i].cm, ex[i].high, true);
        for(int32_t i = 0; i < TIDE_SAMPLES; i++) t->curve[i] = (int16_t)lroundf(tide_height(port, i * 0.1f));
        return;
    }
    if(port_family(port) == FamilyTable) {
        int32_t n = table_extremes(port, start, ex, COUNT_OF(ex));
        bool heights = has_heights(port);
        for(int32_t i = 0; i < n; i++) add_event(t, ex[i].hours, ex[i].cm, ex[i].high, heights);
        if(heights) {
            curve_between(t, ex, n);
        } else {
            memset(t->curve, 0, sizeof(t->curve));
        }
        return;
    }
    const TidePort* p = &tide_ports[port];
    tide_setup(start);
    if(p->kind == PortHarmonic || p->kind == PortBlend) {
        int32_t n = find_extremes(port, 0.0f, 24.0f, ex, 12);
        for(int32_t i = 0; i < n; i++) add_event(t, ex[i].hours, ex[i].cm, ex[i].high, true);
        for(int32_t i = 0; i < TIDE_SAMPLES; i++) t->curve[i] = (int16_t)lroundf(tide_height(port, i * 0.1f));
        return;
    }
    if(p->kind == PortTimeOnly) {
        // Pleines mers du port de base, decalees
        int32_t n = tide_ports[p->gauge].kind == PortSecondary ? secondary_extremes(p->gauge, ex, 12) :
                                                                 find_extremes(p->gauge, -3.0f, 27.0f, ex, 12);
        for(int32_t i = 0; i < n; i++) {
            if(ex[i].high) add_event(t, ex[i].hours + p->offset_min / 60.0f, 0, true, false);
        }
        memset(t->curve, 0, sizeof(t->curve));
        return;
    }
    // Port rattache : courbe en demi-sinusoides entre pleines et basses mers
    int32_t n = secondary_extremes(port, ex, 12);
    for(int32_t i = 0; i < n; i++) add_event(t, ex[i].hours, ex[i].cm, ex[i].high, true);
    curve_between(t, ex, n);
}

static void ensure_day(App* app) {
    TideState* t = &app->s.tide;
    if(!t->valid || t->port != app->tide_port) compute_day(app, t);
}

// Hauteur affichee (cm) selon le niveau de reference choisi : zero des cartes (plus basse mer
// astronomique), ou niveau interne (TAW des ports belges, niveau moyen des ports europeens)
static int32_t shown_cm(const App* app, int32_t cm) {
    if(port_family(app->tide_port) == FamilyTable) return cm;
    return app->tide_taw ? cm : cm + chart_offset_cm(app->tide_port);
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
    tables_scan(app);
    MarineSettings m;
    if(hh_read_data_file("marine.bin", (char*)&m, sizeof(m)) != sizeof(m) || m.magic != MARINE_MAGIC) return;
    if(m.draft_cm >= 10 && m.draft_cm <= 1500) app->draft_cm = m.draft_cm;
    if(m.chart_cm >= -500 && m.chart_cm <= 3000) app->chart_cm = m.chart_cm;
    if(m.margin_cm >= 0 && m.margin_cm <= 500) app->margin_cm = m.margin_cm;
    if(m.tide_port < port_count()) app->tide_port = m.tide_port;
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
    return taw + chart_offset_cm(app->tide_port);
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
            snprintf(buf, sizeof(buf), "%s", port_name(app->tide_port));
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
    marine_load(app);
    if(app->tide_port >= port_count()) app->tide_port = POostende;
    int32_t local = local_now(app);
    t->day = local / 1440;
    t->cursor = (int16_t)(local % 1440);
    t->follow_now = true;
    t->range_from = t->day;
    if(app->mode == ModeTidePort) pick_open_region(app, port_region(app->tide_port));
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
    const char* datum = !has_heights(app->tide_port) ? "" : datum_name(app, app->tide_port);
    snprintf(out, size, "%s %ld.%02ld %s", wd_short[cal_weekday(day)], (long)d, (long)m, datum);
}

static void draw_table(Canvas* canvas, App* app) {
    TideState* t = &app->s.tide;
    char buf[64], hb[24];
    ensure_day(app);
    day_label(buf, sizeof(buf), app, t->day);
    header(canvas, app, port_name(app->tide_port), buf);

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
    if(!has_heights(app->tide_port) && port_family(app->tide_port) == FamilyTable) {
        canvas_set_font(canvas, FontBatteryPercent);
        if(!t->event_count) canvas_draw_str(canvas, 2, 46, "No tide this day in your table");
        canvas_draw_str(canvas, 2, 55, "Times from your table");
        canvas_draw_str(canvas, 2, 63, "No heights in the file");
        return;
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
        canvas_draw_str(canvas, 2, 63, port_family(app->tide_port) == FamilyTable ? "From your table" : "Prediction, not for nav.");
    }
    if(!t->event_count) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 34, AlignCenter, AlignBottom, "No tide this day");
        canvas_draw_str_aligned(canvas, 64, 45, AlignCenter, AlignBottom, "in your table");
    }
}

// Message des ecrans qui ont besoin des hauteurs, pour un port ou l'on n'a que l'heure
static bool no_heights(Canvas* canvas, App* app) {
    if(has_heights(app->tide_port)) return false;
    header(canvas, app, port_name(app->tide_port), NULL);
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
    header(canvas, app, port_name(app->tide_port), buf);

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
    header(canvas, app, port_name(app->tide_port), "TIDAL RANGE");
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
    case ModeTidePort:
        draw_picker(canvas, app);
        break;
    default:
        draw_course(canvas, app);
        break;
    }
}

/* ---------- Choix du port ---------- */

#define PICK_ROWS 6
#define PICK_MAX 128 // ports d'une region au plus (9 belges + 73 europeens + 12 tables en tout)
_Static_assert(BEL_PORTS + EURO_PORTS + TABLES_MAX <= PICK_MAX, "too many ports");

// Ports d'une region, dans l'ordre de leurs numeros
static uint8_t region_ports(uint8_t region, uint8_t* out, uint8_t max) {
    uint8_t n = 0;
    for(uint8_t p = 0; p < port_count() && n < max; p++) {
        if(port_region(p) == region) out[n++] = p;
    }
    return n;
}

// Regions qui ont au moins un port
static uint8_t used_regions(uint8_t* out) {
    uint8_t n = 0, tmp[1];
    for(uint8_t r = 0; r < TIDE_REGIONS; r++) {
        if(region_ports(r, tmp, 1)) out[n++] = r;
    }
    return n;
}

static void pick_scroll(TideState* t) {
    if(t->pick_pos < t->pick_top) t->pick_top = t->pick_pos;
    if(t->pick_pos >= t->pick_top + PICK_ROWS) t->pick_top = (uint8_t)(t->pick_pos - PICK_ROWS + 1);
}

// Ouvre la liste des ports de la region du port choisi, sur ce port
static void pick_open_region(App* app, uint8_t region) {
    TideState* t = &app->s.tide;
    uint8_t ports[PICK_MAX];
    uint8_t n = region_ports(region, ports, sizeof(ports));
    t->pick_level = 1;
    t->pick_region = region;
    t->pick_pos = 0;
    t->pick_top = 0;
    for(uint8_t i = 0; i < n; i++) {
        if(ports[i] == app->tide_port) t->pick_pos = i;
    }
    pick_scroll(t);
}

static void draw_pick_row(Canvas* canvas, App* app, uint8_t row, bool selected, bool marked, const char* left, const char* right) {
    int32_t y = 10 + row * 9;
    if(selected) {
        canvas_draw_box(canvas, 0, y, HH_W - 3, 9);
        hh_bg(canvas, app);
    }
    if(marked) canvas_draw_disc(canvas, 4, y + 4, 2);
    canvas_draw_str(canvas, 9, y + 8, left);
    if(right) canvas_draw_str_aligned(canvas, HH_W - 5, y + 8, AlignRight, AlignBottom, right);
    hh_fg(canvas, app);
}

static void draw_scrollbar(Canvas* canvas, uint8_t top, uint8_t count) {
    if(count <= PICK_ROWS) return;
    int32_t h = 54 * PICK_ROWS / count, y = 10 + (54 - h) * top / (count - PICK_ROWS);
    canvas_draw_line(canvas, HH_W - 1, 10, HH_W - 1, 63);
    canvas_draw_box(canvas, HH_W - 2, y, 2, h);
}

static void draw_picker(Canvas* canvas, App* app) {
    TideState* t = &app->s.tide;
    char buf[16];
    if(t->pick_level == 0) {
        uint8_t regions[TIDE_REGIONS], ports[PICK_MAX];
        uint8_t n = used_regions(regions);
        header(canvas, app, "TIDE PORTS", "PICK A REGION");
        canvas_set_font(canvas, FontSecondary);
        for(uint8_t row = 0; row < PICK_ROWS && t->pick_top + row < n; row++) {
            uint8_t i = t->pick_top + row, r = regions[i];
            snprintf(buf, sizeof(buf), "%u", (unsigned)region_ports(r, ports, sizeof(ports)));
            draw_pick_row(canvas, app, row, i == t->pick_pos, r == port_region(app->tide_port), tide_regions[r], buf);
        }
        draw_scrollbar(canvas, t->pick_top, n);
        return;
    }
    uint8_t ports[PICK_MAX];
    uint8_t n = region_ports(t->pick_region, ports, sizeof(ports));
    snprintf(buf, sizeof(buf), "%u/%u", (unsigned)(t->pick_pos + 1), (unsigned)n);
    header(canvas, app, tide_regions[t->pick_region], buf);
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t row = 0; row < PICK_ROWS && t->pick_top + row < n; row++) {
        uint8_t i = t->pick_top + row;
        draw_pick_row(canvas, app, row, i == t->pick_pos, ports[i] == app->tide_port, port_name(ports[i]), NULL);
    }
    draw_scrollbar(canvas, t->pick_top, n);
}

static void picker_input(App* app, InputKey key, InputType type) {
    TideState* t = &app->s.tide;
    if(type != InputTypeShort && type != InputTypeRepeat) return;
    uint8_t regions[TIDE_REGIONS], ports[PICK_MAX];
    uint8_t n = t->pick_level == 0 ? used_regions(regions) : region_ports(t->pick_region, ports, sizeof(ports));
    if(!n) return;
    if(key == InputKeyUp) t->pick_pos = (uint8_t)((t->pick_pos + n - 1) % n);
    if(key == InputKeyDown) t->pick_pos = (uint8_t)((t->pick_pos + 1) % n);
    if(t->pick_level == 0) {
        if((key == InputKeyRight || key == InputKeyOk) && type == InputTypeShort) pick_open_region(app, regions[t->pick_pos]);
    } else {
        if(key == InputKeyLeft) {
            uint8_t count = used_regions(regions);
            t->pick_level = 0;
            t->pick_pos = 0;
            for(uint8_t i = 0; i < count; i++) {
                if(regions[i] == t->pick_region) t->pick_pos = i;
            }
            t->pick_top = 0;
        }
        if(key == InputKeyOk && type == InputTypeShort) {
            if(app->tide_port != ports[t->pick_pos]) {
                app->tide_port = ports[t->pick_pos];
                app->marine_dirty = 40;
            }
            hh_enter(app, ModeTideTable);
            return;
        }
    }
    pick_scroll(t);
}

/* ---------- Touches ---------- */

static void change_port(App* app, int32_t delta) {
    TideState* t = &app->s.tide;
    app->tide_port = (uint8_t)((app->tide_port + port_count() + delta) % port_count());
    app->marine_dirty = 40;
    t->valid = false;
    t->range_done = 0;
}

void marine_input(App* app, InputKey key, InputType type) {
    TideState* t = &app->s.tide;
    if(app->mode == ModeTidePort) {
        picker_input(app, key, type);
        return;
    }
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

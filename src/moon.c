/*
 * Flipverse - src/moon.c
 * Utilise par : Space Shuttle (eclipses, Moon tracker)
 *
 * Positions precises de la Lune et du Soleil, et eclipses, sans affichage.
 * - Lune : theorie de Meeus (chapitre 47 : arguments D, M, M', F, plus Venus et Jupiter), dont
 *   les amplitudes ont ete ajustees sur PyEphem par tools/gen_moon.py (moon_terms.inc) : environ
 *   2,5" en longitude et 2 km en distance de 2015 a 2045, nutation et aberration comprises.
 * - Soleil : anomalie moyenne, Lune, Venus, Mars, Jupiter : environ 2".
 * - Parallaxe : position vue du lieu (topocentrique), indispensable pour la Lune (jusqu'a 1 deg).
 * - Eclipses : instant de nouvelle ou de pleine lune, puis geometrie de l'ombre. Solaire : axe
 *   de l'ombre et cones de penombre et d'ombre (type, point du plus grand assombrissement),
 *   puis circonstances locales par la separation des disques vus du lieu. Lunaire : ombre de la
 *   Terre agrandie selon Danjon (rayon terrestre + 1 %), contacts P1 U1 U2 U3 U4 P4.
 * Les arguments sont reduits en double (les angles de la Lune croissent de 13 deg par jour), les
 * series sont evaluees en float.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

// Les arguments se reduisent en double : pas d'alerte pour ces melanges
#pragma GCC diagnostic ignored "-Wdouble-promotion"

#define RAD      (3.14159265f / 180.0f)
#define AU_KM    149597870.7f
#define EARTH_R  6378.137f
#define MOON_R   1737.4f
#define SUN_R    696000.0f
#define DANJON   1.01f // ombre de la Terre : rayon agrandi de 1 % par l'atmosphere

typedef struct {
    int8_t d, m, mp, f;
    float s, c;
} MoonTerm;

typedef struct {
    int8_t l, mp, f, a1, a2, a3, om;
    float s, c;
} MoonExtra;

typedef struct {
    int8_t m, d, om, l0, v, j, ma, t;
    float ls, lc, rs, rc;
} SunTerm;

#include "moon_terms.inc"

typedef struct {
    float x, y, z;
} V3;

/* ---------- Temps et elements moyens ---------- */

typedef struct {
    double T; // siecles juliens TT depuis J2000
    float Lp, D, M, Mp, F, A1, A2, A3, Om, L0, V, J, Ma; // radians, reduits
    float Lp_deg, L0_deg;
    float E;
} Fund;

// Reste dans [0, 360[ sans la libm double (trop lourde pour un .fap, comme dans sat.c)
static double reduce_deg(double deg) {
    double q = deg / 360.0;
    int64_t i = (int64_t)q;
    if((double)i > q) i--;
    return deg - (double)i * 360.0;
}

static float wrap360f(float deg) {
    deg = fmodf(deg, 360.0f);
    return deg < 0.0f ? deg + 360.0f : deg;
}

static float wrap180f(float deg) {
    deg = wrap360f(deg);
    return deg > 180.0f ? deg - 360.0f : deg;
}

static void fundamentals(int32_t unix_s, Fund* f) {
    double T = (((double)unix_s + MOON_DELTA_T) / 86400.0 + 2440587.5 - 2451545.0) / 36525.0;
    double T2 = T * T, T3 = T2 * T, T4 = T3 * T;
    f->T = T;
    double Lp = reduce_deg(218.3164477 + 481267.88123421 * T - 0.0015786 * T2 + T3 / 538841.0 - T4 / 65194000.0);
    double D = reduce_deg(297.8501921 + 445267.1114034 * T - 0.0018819 * T2 + T3 / 545868.0 - T4 / 113065000.0);
    double M = reduce_deg(357.5291092 + 35999.0502909 * T - 0.0001536 * T2 + T3 / 24490000.0);
    double Mp = reduce_deg(134.9633964 + 477198.8675055 * T + 0.0087414 * T2 + T3 / 69699.0 - T4 / 14712000.0);
    double F = reduce_deg(93.2720950 + 483202.0175233 * T - 0.0036539 * T2 - T3 / 3526000.0 + T4 / 863310000.0);
    double L0 = reduce_deg(280.46646 + 36000.76983 * T + 0.0003032 * T2);
    double LE = L0 + 180.0;
    f->Lp_deg = (float)Lp;
    f->L0_deg = (float)L0;
    f->Lp = (float)Lp * RAD;
    f->D = (float)D * RAD;
    f->M = (float)M * RAD;
    f->Mp = (float)Mp * RAD;
    f->F = (float)F * RAD;
    f->L0 = (float)L0 * RAD;
    f->A1 = (float)reduce_deg(119.75 + 131.849 * T) * RAD;
    f->A2 = (float)reduce_deg(53.09 + 479264.290 * T) * RAD;
    f->A3 = (float)reduce_deg(313.45 + 481266.484 * T) * RAD;
    f->Om = (float)reduce_deg(125.04452 - 1934.136261 * T) * RAD;
    f->V = (float)reduce_deg(181.979801 + 58517.8156760 * T - LE) * RAD;
    f->J = (float)reduce_deg(34.351519 + 3034.9056606 * T - LE) * RAD;
    f->Ma = (float)reduce_deg(355.433 + 19140.2993 * T - LE) * RAD;
    f->E = (float)(1.0 - 0.002516 * T - 0.0000074 * T2);
}

// Temps sideral moyen de Greenwich (degres), en temps universel
static float gmst_deg(int32_t unix_s) {
    double d = (double)unix_s / 86400.0 + 2440587.5 - 2451545.0;
    double T = d / 36525.0;
    return (float)reduce_deg(280.46061837 + 360.98564736629 * d + 0.000387933 * T * T);
}

/* ---------- Coordonnees ---------- */

static void ecl_to_equ(float lon, float lat, const Fund* f, float* ra, float* dec) {
    // Obliquite vraie : moyenne + nutation (Meeus 22)
    float d_eps = 9.20f * cosf(f->Om) + 0.57f * cosf(2.0f * f->L0) + 0.10f * cosf(2.0f * f->Lp) - 0.09f * cosf(2.0f * f->Om);
    float eps = (23.439291f - 0.0130042f * (float)f->T + d_eps / 3600.0f) * RAD;
    float l = lon * RAD, b = lat * RAD;
    float y = sinf(l) * cosf(eps) - tanf(b) * sinf(eps);
    *ra = wrap360f(atan2f(y, cosf(l)) / RAD);
    *dec = asinf(sinf(b) * cosf(eps) + cosf(b) * sinf(eps) * sinf(l)) / RAD;
}

static void to_vec(const CelBody* b, V3* v) {
    float cd = cosf(b->dec * RAD);
    v->x = b->dist_km * cd * cosf(b->ra * RAD);
    v->y = b->dist_km * cd * sinf(b->ra * RAD);
    v->z = b->dist_km * sinf(b->dec * RAD);
}

static void from_vec(const V3* v, CelBody* b) {
    float r = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    b->dist_km = r;
    b->ra = wrap360f(atan2f(v->y, v->x) / RAD);
    b->dec = asinf(v->z / r) / RAD;
}

static float dot(const V3* a, const V3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// Angle entre deux directions ; atan2 garde la precision pour les petits angles (acos non)
static float angle_between(const V3* a, const V3* b) {
    float na = sqrtf(dot(a, a)), nb = sqrtf(dot(b, b));
    V3 u = {a->x / na, a->y / na, a->z / na}, v = {b->x / nb, b->y / nb, b->z / nb};
    V3 c = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    return atan2f(sqrtf(dot(&c, &c)), dot(&u, &v)) / RAD;
}

/* ---------- Lune et Soleil ---------- */

void moon_position(int32_t unix_s, CelBody* out) {
    Fund f;
    fundamentals(unix_s, &f);
    float lon = MOON_LON_CONST, lat = MOON_LAT_CONST, dist = MOON_DIST_CONST;
    float e1 = f.E, e2 = f.E * f.E;
    for(size_t i = 0; i < COUNT_OF(moon_lon_terms); i++) {
        const MoonTerm* t = &moon_lon_terms[i];
        float a = t->d * f.D + t->m * f.M + t->mp * f.Mp + t->f * f.F;
        float e = t->m == 0 ? 1.0f : (t->m == 1 || t->m == -1) ? e1 : e2;
        lon += e * (t->s * sinf(a) + t->c * cosf(a));
    }
    for(size_t i = 0; i < COUNT_OF(moon_dist_terms); i++) {
        const MoonTerm* t = &moon_dist_terms[i];
        float a = t->d * f.D + t->m * f.M + t->mp * f.Mp + t->f * f.F;
        float e = t->m == 0 ? 1.0f : (t->m == 1 || t->m == -1) ? e1 : e2;
        dist += e * (t->s * sinf(a) + t->c * cosf(a));
    }
    for(size_t i = 0; i < COUNT_OF(moon_lat_terms); i++) {
        const MoonTerm* t = &moon_lat_terms[i];
        float a = t->d * f.D + t->m * f.M + t->mp * f.Mp + t->f * f.F;
        float e = t->m == 0 ? 1.0f : (t->m == 1 || t->m == -1) ? e1 : e2;
        lat += e * (t->s * sinf(a) + t->c * cosf(a));
    }
    for(size_t i = 0; i < COUNT_OF(moon_lon_extra); i++) {
        const MoonExtra* t = &moon_lon_extra[i];
        float a = t->l * f.Lp + t->mp * f.Mp + t->f * f.F + t->a1 * f.A1 + t->a2 * f.A2 + t->a3 * f.A3 + t->om * f.Om;
        lon += t->s * sinf(a) + t->c * cosf(a);
    }
    for(size_t i = 0; i < COUNT_OF(moon_lat_extra); i++) {
        const MoonExtra* t = &moon_lat_extra[i];
        float a = t->l * f.Lp + t->mp * f.Mp + t->f * f.F + t->a1 * f.A1 + t->a2 * f.A2 + t->a3 * f.A3 + t->om * f.Om;
        lat += t->s * sinf(a) + t->c * cosf(a);
    }
    out->lon = wrap360f(f.Lp_deg + lon);
    out->lat = lat;
    out->dist_km = dist;
    ecl_to_equ(out->lon, out->lat, &f, &out->ra, &out->dec);
}

void moon_sun_position(int32_t unix_s, CelBody* out) {
    Fund f;
    fundamentals(unix_s, &f);
    float lon = SUN_LON_CONST, dist = SUN_DIST_CONST;
    float T = (float)f.T;
    for(size_t i = 0; i < COUNT_OF(sun_terms); i++) {
        const SunTerm* t = &sun_terms[i];
        float a = t->m * f.M + t->d * f.D + t->om * f.Om + t->l0 * f.L0 + t->v * f.V + t->j * f.J + t->ma * f.Ma;
        float k = t->t ? T : 1.0f;
        float s = sinf(a), c = cosf(a);
        lon += k * (t->ls * s + t->lc * c);
        dist += k * (t->rs * s + t->rc * c);
    }
    out->lon = wrap360f(f.L0_deg + lon);
    out->lat = 0.0f;
    out->dist_km = dist * AU_KM;
    ecl_to_equ(out->lon, 0.0f, &f, &out->ra, &out->dec);
}

/* Vu d'un lieu de la surface (latitude, longitude en degres, altitude 0) */
static void observer_vec(int32_t unix_s, float lat_deg, float lon_deg, V3* v) {
    float phi = lat_deg * RAD;
    float u = atan2f(0.99664719f * sinf(phi), cosf(phi));
    float rs = 0.99664719f * sinf(u), rc = cosf(u);
    float lst = (gmst_deg(unix_s) + lon_deg) * RAD;
    v->x = EARTH_R * rc * cosf(lst);
    v->y = EARTH_R * rc * sinf(lst);
    v->z = EARTH_R * rs;
}

void moon_topocentric(const CelBody* geo, int32_t unix_s, float lat_deg, float lon_deg, CelBody* topo) {
    V3 b, o;
    to_vec(geo, &b);
    observer_vec(unix_s, lat_deg, lon_deg, &o);
    V3 d = {b.x - o.x, b.y - o.y, b.z - o.z};
    *topo = *geo;
    from_vec(&d, topo);
}

void moon_altaz(int32_t unix_s, const CelBody* topo, float lat_deg, float lon_deg, float* alt, float* az) {
    float h = (gmst_deg(unix_s) + lon_deg - topo->ra) * RAD;
    float phi = lat_deg * RAD, dec = topo->dec * RAD;
    float s = sinf(phi) * sinf(dec) + cosf(phi) * cosf(dec) * cosf(h);
    *alt = asinf(s) / RAD;
    float y = -cosf(dec) * sinf(h);
    float x = sinf(dec) * cosf(phi) - cosf(dec) * sinf(phi) * cosf(h);
    *az = wrap360f(atan2f(y, x) / RAD);
}

float moon_semidiameter(float dist_km, float radius_km) {
    return asinf(radius_km / dist_km) / RAD;
}

float moon_elong_deg(int32_t unix_s) {
    CelBody m, s;
    moon_position(unix_s, &m);
    moon_sun_position(unix_s, &s);
    return wrap360f(m.lon - s.lon);
}

// Nouvelle lune proche de 2000-01-06 18:14 UTC, et lunaison moyenne (Meeus 49.1)
#define NEW_MOON_EPOCH 947182440
#define SYNODIC_S      2551442.9f

int32_t moon_phase_time(int32_t near_unix, float elongation) {
    // Lunaison moyenne la plus proche, puis Newton sur l'elongation (12,19 deg par jour)
    float k = (float)lroundf(((float)(near_unix - NEW_MOON_EPOCH) - elongation / 360.0f * SYNODIC_S) / SYNODIC_S);
    int32_t t = NEW_MOON_EPOCH + (int32_t)(k * SYNODIC_S + elongation / 360.0f * SYNODIC_S);
    for(int32_t i = 0; i < 8; i++) {
        float e = wrap180f(moon_elong_deg(t) - elongation);
        int32_t dt = (int32_t)(-e / 12.1907f * 86400.0f);
        t += dt;
        if(dt > -2 && dt < 2) break;
    }
    return t;
}

/* ---------- Eclipses : outils ---------- */

// Minimum d'une fonction sur [a, b] (section doree), a la seconde pres
static int32_t minimize(float (*fn)(int32_t t, void* ctx), void* ctx, int32_t a, int32_t b, float* value) {
    const float g = 0.618034f;
    int32_t c = b - (int32_t)((float)(b - a) * g), d = a + (int32_t)((float)(b - a) * g);
    float fc = fn(c, ctx), fd = fn(d, ctx);
    while(b - a > 2) {
        if(fc < fd) {
            b = d;
            d = c;
            fd = fc;
            c = b - (int32_t)((float)(b - a) * g);
            fc = fn(c, ctx);
        } else {
            a = c;
            c = d;
            fc = fd;
            d = a + (int32_t)((float)(b - a) * g);
            fd = fn(d, ctx);
        }
    }
    int32_t t = a + (b - a) / 2; // a + b deborderait
    *value = fn(t, ctx);
    return t;
}

// Racine d'une fonction entre a et b (signes opposes), a la seconde pres
static int32_t bisect(float (*fn)(int32_t t, void* ctx), void* ctx, int32_t a, int32_t b) {
    float fa = fn(a, ctx);
    while(b - a > 1) {
        int32_t m = a + (b - a) / 2;
        float fm = fn(m, ctx);
        if((fm < 0.0f) == (fa < 0.0f)) {
            a = m;
            fa = fm;
        } else {
            b = m;
        }
    }
    return a + (b - a) / 2;
}

static void geo_point(const V3* p, int32_t unix_s, int16_t* lat, int16_t* lon) {
    float r = sqrtf(dot(p, p));
    float geoc = asinf(p->z / r);
    float geod = atan2f(sinf(geoc), 0.99330562f * cosf(geoc)); // latitude geodesique
    float lo = wrap180f(atan2f(p->y, p->x) / RAD - gmst_deg(unix_s));
    *lat = (int16_t)lroundf(geod / RAD * 100.0f);
    *lon = (int16_t)lroundf(lo * 100.0f);
}

/* ---------- Eclipse de Soleil ---------- */

typedef struct {
    V3 M, S, u, P; // Lune, Soleil (km), axe Soleil -> Lune, point de l'axe le plus proche du centre
    float d_sm, s_m0; // distance Soleil-Lune, distance Lune -> plan fondamental
} Axis;

static void axis_at(int32_t t, Axis* a) {
    CelBody m, s;
    moon_position(t, &m);
    moon_sun_position(t, &s);
    to_vec(&m, &a->M);
    to_vec(&s, &a->S);
    V3 d = {a->M.x - a->S.x, a->M.y - a->S.y, a->M.z - a->S.z};
    a->d_sm = sqrtf(dot(&d, &d));
    a->u = (V3){d.x / a->d_sm, d.y / a->d_sm, d.z / a->d_sm};
    a->s_m0 = -dot(&a->M, &a->u);
    a->P = (V3){a->M.x + a->s_m0 * a->u.x, a->M.y + a->s_m0 * a->u.y, a->M.z + a->s_m0 * a->u.z};
}

static float axis_distance(int32_t t, void* ctx) {
    UNUSED(ctx);
    Axis a;
    axis_at(t, &a);
    return sqrtf(dot(&a.P, &a.P));
}

typedef struct {
    float lat, lon;
    float offset; // 0 : contacts exterieurs ; 1 : contacts interieurs (totalite, anneau)
} LocalCtx;

// Separation des centres moins la somme (ou la difference) des rayons, vus du lieu ; < 0 : eclipse
static float local_gap(int32_t t, void* ctx) {
    LocalCtx* c = ctx;
    CelBody m, s, mt, st;
    moon_position(t, &m);
    moon_sun_position(t, &s);
    moon_topocentric(&m, t, c->lat, c->lon, &mt);
    moon_topocentric(&s, t, c->lat, c->lon, &st);
    V3 a, b;
    to_vec(&mt, &a);
    to_vec(&st, &b);
    float sep = angle_between(&a, &b);
    float rm = moon_semidiameter(mt.dist_km, MOON_R), rs = moon_semidiameter(st.dist_km, SUN_R);
    return c->offset > 0.5f ? sep - fabsf(rm - rs) : sep - (rm + rs);
}

static float local_sep(int32_t t, void* ctx) {
    LocalCtx c = *(LocalCtx*)ctx;
    c.offset = 0.0f;
    float g = local_gap(t, &c);
    return g; // meme minimum que la separation (rayons presque constants)
}

// Part du disque solaire couverte par la Lune
static float obscuration(float sep, float rm, float rs) {
    if(sep >= rm + rs) return 0.0f;
    if(sep <= fabsf(rm - rs)) return rm >= rs ? 1.0f : (rm * rm) / (rs * rs);
    float a1 = acosf((sep * sep + rs * rs - rm * rm) / (2.0f * sep * rs));
    float a2 = acosf((sep * sep + rm * rm - rs * rs) / (2.0f * sep * rm));
    float area = rs * rs * (a1 - sinf(2.0f * a1) / 2.0f) + rm * rm * (a2 - sinf(2.0f * a2) / 2.0f);
    return area / (3.14159265f * rs * rs);
}

static void sun_local(int32_t t, float lat, float lon, float* sep, float* rm, float* rs, float* alt) {
    CelBody m, s, mt, st;
    moon_position(t, &m);
    moon_sun_position(t, &s);
    moon_topocentric(&m, t, lat, lon, &mt);
    moon_topocentric(&s, t, lat, lon, &st);
    V3 a, b;
    to_vec(&mt, &a);
    to_vec(&st, &b);
    *sep = angle_between(&a, &b);
    *rm = moon_semidiameter(mt.dist_km, MOON_R);
    *rs = moon_semidiameter(st.dist_km, SUN_R);
    float az;
    moon_altaz(t, &st, lat, lon, alt, &az);
}

static bool solar_eclipse(int32_t t_new, float lat, float lon, Eclipse* e) {
    float gmin;
    int32_t t = minimize(axis_distance, NULL, t_new - 4 * 3600, t_new + 4 * 3600, &gmin);
    Axis a;
    axis_at(t, &a);
    float gamma = gmin / EARTH_R;
    float k = (SUN_R - MOON_R) / a.d_sm;
    float rp = MOON_R + a.s_m0 * (SUN_R + MOON_R) / a.d_sm; // penombre sur le plan fondamental
    float ru = MOON_R - a.s_m0 * k; // ombre (> 0) ou anneau (< 0)
    if(gamma > 1.0f + rp / EARTH_R) return false;

    e->t_max = t;
    e->solar = 1;
    e->gamma1000 = (int16_t)lroundf(gamma * 1000.0f * (a.P.z >= 0.0f ? 1.0f : -1.0f));
    V3 where;
    if(gamma < 1.0f) {
        // Eclipse centrale : ombre au point ou l'axe touche la Terre, cote Soleil
        float s_first = a.s_m0 - sqrtf(EARTH_R * EARTH_R - gmin * gmin);
        float r_mid = MOON_R - s_first * k, r_end = MOON_R - a.s_m0 * k;
        e->type = r_mid > 0.0f ? (r_end < 0.0f ? EclipseHybrid : EclipseTotal) : EclipseAnnular;
        where = (V3){a.M.x + s_first * a.u.x, a.M.y + s_first * a.u.y, a.M.z + s_first * a.u.z};
        // Grandeur : diametre apparent de la Lune sur celui du Soleil, au centre de la trace
        float d_sun = sqrtf((where.x - a.S.x) * (where.x - a.S.x) + (where.y - a.S.y) * (where.y - a.S.y) +
                            (where.z - a.S.z) * (where.z - a.S.z));
        e->mag1000 = (int16_t)lroundf((MOON_R / s_first) / (SUN_R / d_sun) * 1000.0f);
    } else {
        e->type = EclipsePartial;
        float x = gamma - 1.0f;
        e->mag1000 = (int16_t)lroundf((rp / EARTH_R - x) / ((rp - ru) / EARTH_R) * 1000.0f);
        where = (V3){a.P.x / gamma, a.P.y / gamma, a.P.z / gamma}; // bord de la Terre le plus proche
    }
    geo_point(&where, t, &e->where_lat, &e->where_lon);

    // Circonstances locales : separation des disques vus du lieu, toutes les 5 minutes
    LocalCtx ctx = {lat, lon, 0.0f};
    int32_t best = t;
    float best_gap = 1e9f;
    for(int32_t tt = t - 4 * 3600; tt <= t + 4 * 3600; tt += 300) {
        float g = local_gap(tt, &ctx);
        if(g < best_gap) {
            best_gap = g;
            best = tt;
        }
    }
    if(best_gap >= 0.0f) {
        e->local = EclipseLocalOutside;
        return true;
    }
    float gap;
    int32_t tm = minimize(local_sep, &ctx, best - 300, best + 300, &gap);
    int32_t c1 = tm, c4 = tm;
    while(c1 > tm - 5 * 3600 && local_gap(c1, &ctx) < 0.0f) c1 -= 300;
    while(c4 < tm + 5 * 3600 && local_gap(c4, &ctx) < 0.0f) c4 += 300;
    e->c[0] = bisect(local_gap, &ctx, c1, tm);
    e->c[3] = bisect(local_gap, &ctx, tm, c4);
    e->c[1] = e->c[2] = 0;
    float sep, rm, rs, alt;
    sun_local(tm, lat, lon, &sep, &rm, &rs, &alt);
    e->local_max = tm;
    e->local_mag1000 = (int16_t)lroundf((rm + rs - sep) / (2.0f * rs) * 1000.0f);
    e->obscuration1000 = (int16_t)lroundf(obscuration(sep, rm, rs) * 1000.0f);
    e->alt_max = (int8_t)lroundf(alt);
    e->local_type = EclipsePartial;
    if(sep < fabsf(rm - rs)) {
        LocalCtx inner = {lat, lon, 1.0f};
        e->local_type = rm > rs ? EclipseTotal : EclipseAnnular;
        int32_t c2 = tm, c3 = tm;
        while(c2 > e->c[0] && local_gap(c2, &inner) < 0.0f) c2 -= 30;
        while(c3 < e->c[3] && local_gap(c3, &inner) < 0.0f) c3 += 30;
        e->c[1] = bisect(local_gap, &inner, c2, tm);
        e->c[2] = bisect(local_gap, &inner, tm, c3);
    }
    // Visible si le Soleil est leve a un moment de l'eclipse
    float alt1, alt4;
    sun_local(e->c[0], lat, lon, &sep, &rm, &rs, &alt1);
    sun_local(e->c[3], lat, lon, &sep, &rm, &rs, &alt4);
    if(alt > 0.0f && alt1 > 0.0f && alt4 > 0.0f) e->local = EclipseLocalVisible;
    else if(alt > 0.0f || alt1 > 0.0f || alt4 > 0.0f) e->local = EclipseLocalPartly;
    else e->local = EclipseLocalBelow;
    return true;
}

/* ---------- Eclipse de Lune ---------- */

static float antisun_distance(int32_t t, void* ctx) {
    UNUSED(ctx);
    CelBody m, s;
    moon_position(t, &m);
    moon_sun_position(t, &s);
    V3 a, b;
    to_vec(&m, &a);
    to_vec(&s, &b);
    b = (V3){-b.x, -b.y, -b.z};
    return angle_between(&a, &b);
}

static bool lunar_eclipse(int32_t t_full, float lat, float lon, Eclipse* e) {
    float sigma;
    int32_t t = minimize(antisun_distance, NULL, t_full - 4 * 3600, t_full + 4 * 3600, &sigma);
    CelBody m, s;
    moon_position(t, &m);
    moon_sun_position(t, &s);
    float pm = asinf(EARTH_R / m.dist_km) / RAD, ps = asinf(EARTH_R / s.dist_km) / RAD;
    float sm = moon_semidiameter(m.dist_km, MOON_R), ss = moon_semidiameter(s.dist_km, SUN_R);
    float ru = DANJON * pm + ps - ss, rp = DANJON * pm + ps + ss;
    if(sigma > rp + sm) return false;

    e->t_max = t;
    e->solar = 0;
    e->gamma1000 = (int16_t)lroundf(sigma / pm * 1000.0f * (m.lat >= 0.0f ? 1.0f : -1.0f));
    if(sigma > ru + sm) e->type = EclipsePenumbral;
    else if(sigma > ru - sm) e->type = EclipsePartial;
    else e->type = EclipseTotal;
    float mag = e->type == EclipsePenumbral ? (rp + sm - sigma) / (2.0f * sm) : (ru + sm - sigma) / (2.0f * sm);
    e->mag1000 = (int16_t)lroundf(mag * 1000.0f);

    // Contacts : mouvement presque rectiligne de la Lune dans l'ombre
    float s1 = antisun_distance(t - 3600, NULL), s2 = antisun_distance(t + 3600, NULL);
    float d1 = s1 * s1 - sigma * sigma, d2 = s2 * s2 - sigma * sigma;
    float v = (sqrtf(d1 > 0.0f ? d1 : 0.0f) + sqrtf(d2 > 0.0f ? d2 : 0.0f)) / 7200.0f;
    float radii[3] = {rp + sm, ru + sm, ru - sm};
    for(int32_t i = 0; i < 3; i++) {
        float r = radii[i];
        if(r <= sigma || v <= 0.0f) {
            e->c[i] = e->c[5 - i] = 0;
            continue;
        }
        int32_t half = (int32_t)(sqrtf(r * r - sigma * sigma) / v);
        e->c[i] = t - half;
        e->c[5 - i] = t + half;
    }

    // Lieu ou la Lune est au zenith au maximum
    V3 mv;
    to_vec(&m, &mv);
    geo_point(&mv, t, &e->where_lat, &e->where_lon);

    // Vue de la Home zone : la Lune est-elle levee pendant la phase visible ?
    int32_t from = e->type == EclipsePenumbral ? e->c[0] : e->c[1];
    int32_t to = e->type == EclipsePenumbral ? e->c[5] : e->c[4];
    CelBody mt;
    float alt, az;
    moon_topocentric(&m, t, lat, lon, &mt);
    moon_altaz(t, &mt, lat, lon, &alt, &az);
    e->alt_max = (int8_t)lroundf(alt);
    e->local_max = t;
    int32_t up = 0, samples = 0;
    for(int32_t tt = from; tt <= to; tt += 600) {
        CelBody g;
        moon_position(tt, &g);
        moon_topocentric(&g, tt, lat, lon, &mt);
        moon_altaz(tt, &mt, lat, lon, &alt, &az);
        samples++;
        if(alt > 0.0f) up++;
    }
    e->local = up == 0 ? EclipseLocalBelow : up == samples ? EclipseLocalVisible : EclipseLocalPartly;
    e->local_type = e->type;
    e->local_mag1000 = e->mag1000;
    e->obscuration1000 = 0;
    return true;
}

bool moon_eclipse_at(int32_t t_syzygy, bool solar, float lat, float lon, Eclipse* out) {
    memset(out, 0, sizeof(Eclipse));
    // Tri rapide : la Lune doit etre pres d'un noeud de son orbite
    CelBody m;
    moon_position(t_syzygy, &m);
    if(fabsf(m.lat) > (solar ? 1.8f : 1.7f)) return false;
    return solar ? solar_eclipse(t_syzygy, lat, lon, out) : lunar_eclipse(t_syzygy, lat, lon, out);
}

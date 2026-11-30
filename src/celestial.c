/*
 * Flipverse - src/celestial.c
 * Utilise par : Sextant
 *
 * Calculs de position du ciel, sans affichage, testes contre PyEphem
 * (emulator/tests/celestial_test.py) :
 * - temps : jours depuis J2000 decoupes en entier + fraction (la precision du float ne suffit
 *   pas pour un jour julien entier), temps sideral moyen de Greenwich ;
 * - precession des coordonnees J2000 a la date (Meeus, chapitre 21) ;
 * - hauteur et azimut d'un astre ;
 * - Soleil : ascension droite, declinaison, equation du temps, distance (Meeus, chapitre 25,
 *   precision de l'ordre de 0,01 degre) ;
 * - corrections du sextant : refraction (Bennett), depression de l'horizon, demi-diametre,
 *   parallaxe ;
 * - fraction eclairee de la Lune (Meeus, chapitre 48, a quelques pour cent pres).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define CEL_RAD (3.14159265f / 180.0f)
#define CEL_J2000_UNIX 946728000 // 2000-01-01 12:00:00 UTC

static float wrap360(float deg) {
    deg = fmodf(deg, 360.0f);
    return deg < 0.0f ? deg + 360.0f : deg;
}

static float wrap180(float deg) {
    deg = wrap360(deg);
    return deg > 180.0f ? deg - 360.0f : deg;
}

CelTime cel_time(int32_t unix_s) {
    int32_t since = unix_s - CEL_J2000_UNIX;
    CelTime t;
    t.day = since / 86400;
    int32_t rest = since % 86400;
    if(rest < 0) {
        rest += 86400;
        t.day--;
    }
    t.frac = (float)rest / 86400.0f;
    return t;
}

float cel_centuries(CelTime t) {
    return ((float)t.day + t.frac) / 36525.0f;
}

float cel_gmst(CelTime t) {
    // 360,98564736629 deg par jour : les 360 deg de chaque jour entier tombent, il reste
    // 0,98564736629 deg par jour, que le float porte sans perte genante.
    float T = cel_centuries(t);
    float g = 280.46061837f + wrap360(0.98564736629f * (float)t.day) + 360.98564736629f * t.frac;
    g += 0.000387933f * T * T;
    return wrap360(g);
}

void cel_precess(float ra, float dec, float T, float* ra_out, float* dec_out) {
    float zeta = (2306.2181f * T + 0.30188f * T * T) / 3600.0f;
    float z = (2306.2181f * T + 1.09468f * T * T) / 3600.0f;
    float theta = (2004.3109f * T - 0.42665f * T * T) / 3600.0f;
    float cd = cosf(dec * CEL_RAD), sd = sinf(dec * CEL_RAD);
    float az = (ra + zeta) * CEL_RAD;
    float ct = cosf(theta * CEL_RAD), st = sinf(theta * CEL_RAD);
    float a = cd * sinf(az);
    float b = ct * cd * cosf(az) - st * sd;
    float c = st * cd * cosf(az) + ct * sd;
    *ra_out = wrap360(atan2f(a, b) / CEL_RAD + z);
    // Pres du pole, l'arc cosinus est plus precis que l'arc sinus
    float dec_new = c > 0.99f || c < -0.99f ? acosf(sqrtf(a * a + b * b)) / CEL_RAD : asinf(c) / CEL_RAD;
    if(c < 0.0f && dec_new > 0.0f) dec_new = -dec_new;
    *dec_out = dec_new;
}

void cel_altaz(float ra, float dec, float lst, float lat, float* alt, float* az) {
    float h = (lst - ra) * CEL_RAD;
    float sl = sinf(lat * CEL_RAD), cl = cosf(lat * CEL_RAD);
    float sd = sinf(dec * CEL_RAD), cd = cosf(dec * CEL_RAD);
    float s = sl * sd + cl * cd * cosf(h);
    if(s > 1.0f) s = 1.0f;
    if(s < -1.0f) s = -1.0f;
    *alt = asinf(s) / CEL_RAD;
    *az = wrap360(atan2f(-sinf(h) * cd, cl * sd - sl * cd * cosf(h)) / CEL_RAD);
}

void cel_sun(CelTime t, CelSun* sun) {
    float T = cel_centuries(t);
    // Les termes seculaires depassent 9 000 degres : on retire les tours entiers des jours
    // entiers avant d'ajouter la fraction, pour garder la precision du float.
    float L0 = wrap360(280.46646f + wrap360(0.98564736f * (float)t.day) + 0.98564736f * t.frac);
    float M = wrap360(357.52911f + wrap360(0.98560028f * (float)t.day) + 0.98560028f * t.frac);
    float e = 0.016708634f - 0.000042037f * T;
    float Mr = M * CEL_RAD;
    float C = (1.914602f - 0.004817f * T) * sinf(Mr) + (0.019993f - 0.000101f * T) * sinf(2.0f * Mr) +
              0.000289f * sinf(3.0f * Mr);
    float true_long = L0 + C;
    float nu = (M + C) * CEL_RAD;
    sun->dist_au = 1.000001018f * (1.0f - e * e) / (1.0f + e * cosf(nu));
    float omega = (125.04f - 1934.136f * T) * CEL_RAD;
    float lambda = (true_long - 0.00569f - 0.00478f * sinf(omega)) * CEL_RAD;
    float eps = (23.439291f - 0.0130042f * T + 0.00256f * cosf(omega)) * CEL_RAD;
    sun->ra = wrap360(atan2f(cosf(eps) * sinf(lambda), cosf(lambda)) / CEL_RAD);
    sun->dec = asinf(sinf(eps) * sinf(lambda)) / CEL_RAD;
    // Equation du temps : temps solaire vrai - temps solaire moyen, en minutes
    sun->eot_min = 4.0f * wrap180(L0 - 0.0057183f - sun->ra);
}

float cel_refraction(float apparent_alt) {
    float h = apparent_alt < -1.0f ? -1.0f : apparent_alt;
    return 1.0f / tanf((h + 7.31f / (h + 4.4f)) * CEL_RAD); // minutes d'arc
}

float cel_dip(float eye_m) {
    return 1.76f * sqrtf(eye_m > 0.0f ? eye_m : 0.0f); // minutes d'arc
}

float cel_sun_semidiameter(float dist_au) {
    return 15.99f / dist_au; // minutes d'arc
}

float cel_sun_parallax(float alt) {
    return 0.146f * cosf(alt * CEL_RAD); // minutes d'arc (8,8 secondes a l'horizon)
}

float cel_moon_illumination(CelTime t) {
    float D = wrap360(297.8501921f + wrap360(12.19074912f * (float)t.day) + 12.19074912f * t.frac) * CEL_RAD;
    float M = wrap360(357.5291092f + wrap360(0.98560028f * (float)t.day) + 0.98560028f * t.frac) * CEL_RAD;
    float Mp = wrap360(134.9633964f + wrap360(13.06499295f * (float)t.day) + 13.06499295f * t.frac) * CEL_RAD;
    float i = 180.0f - D / CEL_RAD - 6.289f * sinf(Mp) + 2.100f * sinf(M) - 1.274f * sinf(2.0f * D - Mp) -
              0.658f * sinf(2.0f * D) - 0.214f * sinf(2.0f * Mp) - 0.110f * sinf(D);
    return (1.0f + cosf(i * CEL_RAD)) / 2.0f;
}

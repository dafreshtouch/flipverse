/*
 * Flippywood - src/sat.c
 * Utilise par : FW Space & Clock
 *
 * Calculs orbitaux, sans affichage :
 * - lecture des TLE (elements orbitaux a deux lignes) ;
 * - propagateur SGP4 "near-Earth" (periode < 225 min), d'apres l'implementation de reference
 *   de Vallado et al. (2006), constantes WGS-72. La partie seculaire, qui accumule le temps,
 *   est calculee en double ; la partie periodique en float (FPU du Flipper) ;
 * - repere terrestre, coordonnees geographiques, azimut / elevation depuis la Home zone ;
 * - position du Soleil, ombre de la Terre, recherche des prochains passages.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

// Calculs volontairement en double (temps, distances astronomiques) : pas d'alerte pour ces melanges
#pragma GCC diagnostic ignored "-Wdouble-promotion"
#include <math.h>
#include <stdlib.h>

#define PI2 D(6.283185307179586)
#define DEG (D(3.14159265358979) / D(180.0))
#define RE_KM D(6378.135) // rayon equatorial WGS-72 (SGP4)
#define MU D(398600.8)
#define J2 D(0.001082616)
#define J3 (-D(0.00000253881))
#define J4 (-D(0.00000165597))
#define J3OJ2 (J3 / J2)

/* ---------- Petites fonctions en double, sans la libm double (trop lourde pour un .fap) ---------- */

double sat_dfloor(double x) {
    int64_t i = (int64_t)x;
    if((double)i > x) i--;
    return (double)i;
}

// Reste dans [0, m[
double sat_dmod(double x, double m) {
    return x - sat_dfloor(x / m) * m;
}

double sat_dsqrt(double x) {
    if(x <= 0) return 0;
    double y = sqrtf((float)x);
    y = 0.5 * (y + x / y);
    return 0.5 * (y + x / y);
}

// x^(2/3) par la methode de Newton sur a^3 = x^2 (x proche de 1 pour les orbites basses)
static double pow_two_thirds(double x) {
    double x2 = x * x;
    double a = 1.0 + (x - 1.0) * (D(2.0) / D(3.0));
    if(a < 0.2) a = 0.2;
    for(int32_t i = 0; i < 12; i++) a -= (a * a * a - x2) / (3.0 * a * a);
    return a;
}

/* ---------- Lecture des TLE ---------- */

// Nombre a virgule implicite, format TLE " 12345-3" = 0.12345e-3
static double tle_implied(const char* s) {
    char mant[8] = {0};
    int32_t i = 0, k = 0;
    bool neg = false;
    while(s[i] == ' ') i++;
    if(s[i] == '-' || s[i] == '+') neg = s[i++] == '-';
    while(k < 5 && s[i] >= '0' && s[i] <= '9') mant[k++] = s[i++];
    double m = strtod(mant, NULL);
    for(int32_t j = 0; j < k; j++) m /= 10.0;
    int32_t e = 0;
    if(s[i] == '-' || s[i] == '+') {
        bool eneg = s[i] == '-';
        e = s[i + 1] - '0';
        if(eneg) e = -e;
    }
    for(; e > 0; e--) m *= 10.0;
    for(; e < 0; e++) m /= 10.0;
    return neg ? -m : m;
}

static double tle_field(const char* line, int32_t from, int32_t len) {
    char buf[16];
    if(len > 15) len = 15;
    memcpy(buf, line + from, len);
    buf[len] = '\0';
    return strtod(buf, NULL);
}

static bool tle_checksum(const char* line) {
    int32_t sum = 0;
    for(int32_t i = 0; i < 68; i++) {
        char c = line[i];
        if(c >= '0' && c <= '9') sum += c - '0';
        if(c == '-') sum++;
    }
    return line[68] - '0' == sum % 10;
}

bool tle_parse(Satellite* sat, const char* name, const char* l1, const char* l2) {
    if(strlen(l1) < 69 || strlen(l2) < 69 || l1[0] != '1' || l2[0] != '2') return false;
    if(!tle_checksum(l1) || !tle_checksum(l2)) return false;
    memset(sat, 0, sizeof(*sat));
    // Nom : sans espaces de fin
    size_t n = strlen(name);
    while(n && (name[n - 1] == ' ' || name[n - 1] == '\r')) n--;
    if(n > sizeof(sat->name) - 1) n = sizeof(sat->name) - 1;
    memcpy(sat->name, name, n);
    sat->catnum = (uint32_t)tle_field(l1, 2, 5);

    int32_t year = (int32_t)tle_field(l1, 18, 2);
    year += year < 57 ? 2000 : 1900;
    double day = tle_field(l1, 20, 12);
    sat->epoch_jd = D(2440587.5) + cal_days(year, 1, 1) + day - 1.0;
    sat->bstar = tle_implied(l1 + 53);

    sat->incl = tle_field(l2, 8, 8) * DEG;
    sat->node = tle_field(l2, 17, 8) * DEG;
    char ecc[10] = "0.";
    memcpy(ecc + 2, l2 + 26, 7);
    sat->ecc = strtod(ecc, NULL);
    sat->argp = tle_field(l2, 34, 8) * DEG;
    sat->mo = tle_field(l2, 43, 8) * DEG;
    sat->no_kozai = tle_field(l2, 52, 11) * PI2 / D(1440.0); // rad/min
    sat->revnum = (uint32_t)tle_field(l2, 63, 5);
    return sat_init(sat);
}

/* ---------- SGP4 : initialisation ---------- */

bool sat_init(Satellite* s) {
    const double xke = D(60.0) / sat_dsqrt(RE_KM * RE_KM * RE_KM / MU);
    const double x2o3 = D(2.0) / D(3.0);
    const double ss = D(78.0) / RE_KM + 1.0;
    const double q = (D(120.0) - D(78.0)) / RE_KM;
    const double qzms2t = q * q * q * q;

    double eccsq = s->ecc * s->ecc;
    double omeosq = 1.0 - eccsq;
    double rteosq = sat_dsqrt(omeosq);
    double cosio = cosf((float)s->incl);
    double cosio2 = cosio * cosio;
    double ak = pow_two_thirds(xke / s->no_kozai);
    double d1 = 0.75 * J2 * (3.0 * cosio2 - 1.0) / (rteosq * omeosq);
    double del = d1 / (ak * ak);
    double adel = ak * (1.0 - del * del - del * (D(1.0) / D(3.0) + D(134.0) * del * del / D(81.0)));
    del = d1 / (adel * adel);
    double no = s->no_kozai / (1.0 + del);
    double ao = pow_two_thirds(xke / no);
    s->a0 = ao;
    double sinio = sinf((float)s->incl);
    double po = ao * omeosq;
    double con42 = 1.0 - 5.0 * cosio2;
    double con41 = -con42 - cosio2 - cosio2;
    double posq = po * po;
    double rp = ao * (1.0 - s->ecc);

    if(PI2 / no >= 225.0) return false; // orbite haute : SDP4 non gere

    s->isimp = rp < (D(220.0) / RE_KM + 1.0);
    double sfour = ss;
    double qzms24 = qzms2t;
    double perige = (rp - 1.0) * RE_KM;
    if(perige < 156.0) {
        sfour = perige < 98.0 ? 20.0 : perige - 78.0;
        double qs = (D(120.0) - sfour) / RE_KM;
        qzms24 = qs * qs * qs * qs;
        sfour = sfour / RE_KM + 1.0;
    }
    double pinvsq = 1.0 / posq;
    double tsi = 1.0 / (ao - sfour);
    double eta = ao * s->ecc * tsi;
    double etasq = eta * eta;
    double eeta = s->ecc * eta;
    double psisq = 1.0 - etasq;
    if(psisq < 0) psisq = -psisq;
    double coef = qzms24 * tsi * tsi * tsi * tsi;
    double coef1 = coef / (psisq * psisq * psisq * sat_dsqrt(psisq));
    double cc2 = coef1 * no *
                 (ao * (1.0 + 1.5 * etasq + eeta * (4.0 + etasq)) +
                  0.375 * J2 * tsi / psisq * con41 * (8.0 + 3.0 * etasq * (8.0 + etasq)));
    double cc1 = s->bstar * cc2;
    double cc3 = s->ecc > 1.0e-4 ? -2.0 * coef * tsi * J3OJ2 * no * sinio / s->ecc : 0.0;
    double x1mth2 = 1.0 - cosio2;
    double cc4 = 2.0 * no * coef1 * ao * omeosq *
                 (eta * (2.0 + 0.5 * etasq) + s->ecc * (0.5 + 2.0 * etasq) -
                  J2 * tsi / (ao * psisq) *
                      (-3.0 * con41 * (1.0 - 2.0 * eeta + etasq * (1.5 - 0.5 * eeta)) +
                       0.75 * x1mth2 * (2.0 * etasq - eeta * (1.0 + etasq)) * cosf((float)(2.0 * s->argp))));
    double cc5 = 2.0 * coef1 * ao * omeosq * (1.0 + 2.75 * (etasq + eeta) + eeta * etasq);
    double cosio4 = cosio2 * cosio2;
    double temp1 = 1.5 * J2 * pinvsq * no;
    double temp2 = 0.5 * temp1 * J2 * pinvsq;
    double temp3 = -0.46875 * J4 * pinvsq * pinvsq * no;
    s->mdot = no + 0.5 * temp1 * rteosq * con41 + 0.0625 * temp2 * rteosq * (13.0 - 78.0 * cosio2 + 137.0 * cosio4);
    s->argpdot = -0.5 * temp1 * con42 + 0.0625 * temp2 * (7.0 - 114.0 * cosio2 + 395.0 * cosio4) +
                 temp3 * (3.0 - 36.0 * cosio2 + 49.0 * cosio4);
    double xhdot1 = -temp1 * cosio;
    s->nodedot = xhdot1 + (0.5 * temp2 * (4.0 - 19.0 * cosio2) + 2.0 * temp3 * (3.0 - 7.0 * cosio2)) * cosio;
    s->omgcof = s->bstar * cc3 * cosf((float)s->argp);
    s->xmcof = s->ecc > 1.0e-4 ? -x2o3 * coef * s->bstar / eeta : 0.0;
    s->nodecf = 3.5 * omeosq * xhdot1 * cc1;
    s->t2cof = 1.5 * cc1;
    s->xlcof = (cosio + 1.0 > 1.5e-12 || cosio + 1.0 < -1.5e-12) ? -0.25 * J3OJ2 * sinio * (3.0 + 5.0 * cosio) / (1.0 + cosio) :
                                             -0.25 * J3OJ2 * sinio * (3.0 + 5.0 * cosio) / 1.5e-12;
    s->aycof = -0.5 * J3OJ2 * sinio;
    double dm = 1.0 + eta * cosf((float)s->mo);
    s->delmo = dm * dm * dm;
    s->sinmao = sinf((float)s->mo);
    s->x7thm1 = 7.0 * cosio2 - 1.0;
    s->con41 = con41;
    s->x1mth2 = x1mth2;
    s->cc1 = cc1;
    s->cc4 = cc4;
    s->cc5 = cc5;
    s->eta = eta;
    s->no = no;
    s->xke = xke;
    if(!s->isimp) {
        double cc1sq = cc1 * cc1;
        s->d2 = 4.0 * ao * tsi * cc1sq;
        double temp = s->d2 * tsi * cc1 / 3.0;
        s->d3 = (17.0 * ao + sfour) * temp;
        s->d4 = 0.5 * temp * ao * tsi * (221.0 * ao + 31.0 * sfour) * cc1;
        s->t3cof = s->d2 + 2.0 * cc1sq;
        s->t4cof = 0.25 * (3.0 * s->d3 + cc1 * (12.0 * s->d2 + 10.0 * cc1sq));
        s->t5cof = 0.2 * (3.0 * s->d4 + 12.0 * cc1 * s->d3 + 6.0 * s->d2 * s->d2 + 15.0 * cc1sq * (2.0 * s->d2 + cc1sq));
    }
    s->ok = true;
    return true;
}

/* ---------- SGP4 : propagation ---------- */

// Position (km) et vitesse (km/s) dans le repere TEME, `tsince` minutes apres l'epoque
bool sat_propagate(const Satellite* s, double tsince, Vec3* pos, Vec3* vel) {
    if(!s->ok) return false;
    double t = tsince;
    double t2 = t * t;

    // Partie seculaire et trainee (double : ces angles grandissent avec le temps)
    double xmdf = s->mo + s->mdot * t;
    double argpdf = s->argp + s->argpdot * t;
    double nodedf = s->node + s->nodedot * t;
    double argpm = argpdf;
    double mm = xmdf;
    double nodem = nodedf + s->nodecf * t2;
    double tempa = 1.0 - s->cc1 * t;
    double tempe = s->bstar * s->cc4 * t;
    double templ = s->t2cof * t2;
    if(!s->isimp) {
        double delomg = s->omgcof * t;
        double delmtemp = 1.0 + s->eta * cosf((float)sat_dmod(xmdf, PI2));
        double delm = s->xmcof * (delmtemp * delmtemp * delmtemp - s->delmo);
        double temp = delomg + delm;
        mm = xmdf + temp;
        argpm = argpdf - temp;
        double t3 = t2 * t;
        double t4 = t3 * t;
        tempa = tempa - s->d2 * t2 - s->d3 * t3 - s->d4 * t4;
        tempe = tempe + s->bstar * s->cc5 * (sinf((float)sat_dmod(mm, PI2)) - s->sinmao);
        templ = templ + s->t3cof * t3 + t4 * (s->t4cof + t * s->t5cof);
    }
    double am = s->a0 * tempa * tempa;
    if(am < 0.95) return false; // satellite retombe
    double nm = s->xke / (am * sat_dsqrt(am));
    double em = s->ecc - tempe;
    if(em >= 1.0 || em < -0.001) return false;
    if(em < 1.0e-6) em = 1.0e-6;
    mm = mm + s->no * templ;
    double xlm = mm + argpm + nodem;
    nodem = sat_dmod(nodem, PI2);
    argpm = sat_dmod(argpm, PI2);
    xlm = sat_dmod(xlm, PI2);
    mm = sat_dmod(xlm - argpm - nodem, PI2);

    // Partie periodique (float)
    float inclm = (float)s->incl;
    float sinip = sinf(inclm), cosip = cosf(inclm);
    float ep = (float)em;
    float fargp = (float)argpm;
    float fam = (float)am;
    float axnl = ep * cosf(fargp);
    float temp = 1.0f / (fam * (1.0f - ep * ep));
    float aynl = ep * sinf(fargp) + temp * (float)s->aycof;
    double xl = mm + argpm + nodem + temp * s->xlcof * axnl;
    float u = (float)sat_dmod(xl - nodem, PI2);

    float eo1 = u, tem5 = 9999.9f, sineo1 = 0, coseo1 = 1;
    for(int32_t ktr = 0; ktr < 10 && fabsf(tem5) >= 1.0e-6f; ktr++) {
        sineo1 = sinf(eo1);
        coseo1 = cosf(eo1);
        tem5 = 1.0f - coseo1 * axnl - sineo1 * aynl;
        tem5 = (u - aynl * coseo1 + axnl * sineo1 - eo1) / tem5;
        if(fabsf(tem5) >= 0.95f) tem5 = tem5 > 0.0f ? 0.95f : -0.95f;
        eo1 += tem5;
    }
    sineo1 = sinf(eo1);
    coseo1 = cosf(eo1);

    float ecose = axnl * coseo1 + aynl * sineo1;
    float esine = axnl * sineo1 - aynl * coseo1;
    float el2 = axnl * axnl + aynl * aynl;
    float pl = fam * (1.0f - el2);
    if(pl < 0.0f) return false;
    float rl = fam * (1.0f - ecose);
    float rdotl = sqrtf(fam) * esine / rl;
    float rvdotl = sqrtf(pl) / rl;
    float betal = sqrtf(1.0f - el2);
    temp = esine / (1.0f + betal);
    float sinu = fam / rl * (sineo1 - aynl - axnl * temp);
    float cosu = fam / rl * (coseo1 - axnl + aynl * temp);
    float su = atan2f(sinu, cosu);
    float sin2u = (cosu + cosu) * sinu;
    float cos2u = 1.0f - 2.0f * sinu * sinu;
    temp = 1.0f / pl;
    float temp1 = 0.5f * (float)J2 * temp;
    float temp2 = temp1 * temp;
    float con41 = (float)s->con41, x1mth2 = (float)s->x1mth2;
    float fnm = (float)nm, fxke = (float)s->xke;

    float mrt = rl * (1.0f - 1.5f * temp2 * betal * con41) + 0.5f * temp1 * x1mth2 * cos2u;
    su = su - 0.25f * temp2 * (float)s->x7thm1 * sin2u;
    float xnode = (float)nodem + 1.5f * temp2 * cosip * sin2u;
    float xinc = inclm + 1.5f * temp2 * cosip * sinip * cos2u;
    float mvt = rdotl - fnm * temp1 * x1mth2 * sin2u / fxke;
    float rvdot = rvdotl + fnm * temp1 * (x1mth2 * cos2u + 1.5f * con41) / fxke;
    if(mrt < 1.0f) return false;

    float sinsu = sinf(su), cossu = cosf(su);
    float snod = sinf(xnode), cnod = cosf(xnode);
    float sini = sinf(xinc), cosi = cosf(xinc);
    float xmx = -snod * cosi, xmy = cnod * cosi;
    float ux = xmx * sinsu + cnod * cossu, uy = xmy * sinsu + snod * cossu, uz = sini * sinsu;
    float vx = xmx * cossu - cnod * sinsu, vy = xmy * cossu - snod * sinsu, vz = sini * cossu;
    const float re = (float)RE_KM;
    const float vkm = (float)(RE_KM * s->xke / 60.0);
    pos->x = mrt * ux * re;
    pos->y = mrt * uy * re;
    pos->z = mrt * uz * re;
    if(vel) {
        vel->x = (mvt * ux + rvdot * vx) * vkm;
        vel->y = (mvt * uy + rvdot * vy) * vkm;
        vel->z = (mvt * uz + rvdot * vz) * vkm;
    }
    return true;
}

/* ---------- Temps et reperes ---------- */

double sat_jd(int32_t unix_s) {
    return D(2440587.5) + unix_s / D(86400.0);
}

// Temps sideral moyen de Greenwich (IAU 1982), en radians
float sat_gmst(double jd) {
    double t = (jd - D(2451545.0)) / D(36525.0);
    double sec = D(67310.54841) + (D(876600.0) * D(3600.0) + D(8640184.812866)) * t + D(0.093104) * t * t -
                 D(6.2e-6) * t * t * t;
    return (float)sat_dmod(sec * PI2 / D(86400.0), PI2);
}

void sat_teme_to_ecef(const Vec3* teme, float gmst, Vec3* ecef) {
    float c = cosf(gmst), s = sinf(gmst);
    ecef->x = c * teme->x + s * teme->y;
    ecef->y = -s * teme->x + c * teme->y;
    ecef->z = teme->z;
}

#define WGS84_A 6378.137f
#define WGS84_E2 0.00669437999f

void sat_geodetic(const Vec3* ecef, float* lat, float* lon, float* alt) {
    float p = sqrtf(ecef->x * ecef->x + ecef->y * ecef->y);
    *lon = atan2f(ecef->y, ecef->x);
    float phi = atan2f(ecef->z, p * (1.0f - WGS84_E2));
    float n = WGS84_A;
    for(int32_t i = 0; i < 4; i++) {
        float sp = sinf(phi);
        n = WGS84_A / sqrtf(1.0f - WGS84_E2 * sp * sp);
        phi = atan2f(ecef->z + n * WGS84_E2 * sp, p);
    }
    *lat = phi;
    *alt = p / cosf(phi) - n;
}

void sat_observer(Observer* obs, float lat_deg, float lon_deg) {
    obs->lat = lat_deg * (float)DEG;
    obs->lon = lon_deg * (float)DEG;
    float sp = sinf(obs->lat), cp = cosf(obs->lat);
    float n = WGS84_A / sqrtf(1.0f - WGS84_E2 * sp * sp);
    obs->ecef.x = n * cp * cosf(obs->lon);
    obs->ecef.y = n * cp * sinf(obs->lon);
    obs->ecef.z = n * (1.0f - WGS84_E2) * sp;
}

// Azimut (depuis le nord, sens horaire) et elevation, en radians ; distance en km
void sat_look_angles(const Observer* obs, const Vec3* ecef, float* az, float* el, float* range) {
    float dx = ecef->x - obs->ecef.x, dy = ecef->y - obs->ecef.y, dz = ecef->z - obs->ecef.z;
    float sp = sinf(obs->lat), cp = cosf(obs->lat), sl = sinf(obs->lon), cl = cosf(obs->lon);
    float south = sp * cl * dx + sp * sl * dy - cp * dz;
    float east = -sl * dx + cl * dy;
    float up = cp * cl * dx + cp * sl * dy + sp * dz;
    float r = sqrtf(dx * dx + dy * dy + dz * dz);
    *el = asinf(up / r);
    float a = atan2f(east, -south);
    *az = a < 0 ? a + (float)PI2 : a;
    if(range) *range = r;
}

// Direction du Soleil (vecteur unitaire, repere equatorial ~ TEME), formule de l'Almanach
void sat_sun_dir(double jd, Vec3* dir) {
    float n = (float)(jd - D(2451545.0));
    float l = fmodf(280.460f + 0.9856474f * n, 360.0f) * (float)DEG;
    float g = fmodf(357.528f + 0.9856003f * n, 360.0f) * (float)DEG;
    float lambda = l + (1.915f * sinf(g) + 0.020f * sinf(2.0f * g)) * (float)DEG;
    float eps = (23.439f - 0.0000004f * n) * (float)DEG;
    dir->x = cosf(lambda);
    dir->y = cosf(eps) * sinf(lambda);
    dir->z = sinf(eps) * sinf(lambda);
}

// Satellite eclaire par le Soleil ? (ombre cylindrique de la Terre)
bool sat_sunlit(const Vec3* teme, const Vec3* sun) {
    float s = teme->x * sun->x + teme->y * sun->y + teme->z * sun->z;
    if(s > 0) return true;
    float r2 = teme->x * teme->x + teme->y * teme->y + teme->z * teme->z;
    return r2 - s * s > (float)(RE_KM * RE_KM);
}

// Elevation du Soleil vue de l'observateur (radians)
float sat_sun_elevation(const Observer* obs, const Vec3* sun, float gmst) {
    Vec3 e;
    sat_teme_to_ecef(sun, gmst, &e);
    float cp = cosf(obs->lat);
    return asinf(cp * cosf(obs->lon) * e.x + cp * sinf(obs->lon) * e.y + sinf(obs->lat) * e.z);
}

/* ---------- Etat complet a un instant ---------- */

bool sat_state(const Satellite* s, const Observer* obs, int32_t unix_s, float frac, SatView* v) {
    double jd = sat_jd(unix_s) + frac / D(86400.0);
    Vec3 teme, vel;
    if(!sat_propagate(s, (jd - s->epoch_jd) * D(1440.0), &teme, &vel)) return false;
    float gmst = sat_gmst(jd);
    sat_teme_to_ecef(&teme, gmst, &v->ecef);
    sat_geodetic(&v->ecef, &v->lat, &v->lon, &v->alt);
    sat_look_angles(obs, &v->ecef, &v->az, &v->el, &v->range);
    v->speed = sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
    Vec3 sun;
    sat_sun_dir(jd, &sun);
    v->sunlit = sat_sunlit(&teme, &sun);
    v->sun_el = sat_sun_elevation(obs, &sun, gmst);
    return true;
}

// Elevation seule (recherche des passages)
static float sat_elevation(const Satellite* s, const Observer* obs, double jd) {
    Vec3 teme, ecef;
    if(!sat_propagate(s, (jd - s->epoch_jd) * D(1440.0), &teme, NULL)) return -1.6f;
    sat_teme_to_ecef(&teme, sat_gmst(jd), &ecef);
    float az, el;
    sat_look_angles(obs, &ecef, &az, &el, NULL);
    return el;
}

/* ---------- Recherche des passages ---------- */

void pass_search_start(PassSearch* ps, int32_t from_unix) {
    memset(ps, 0, sizeof(*ps));
    ps->t = from_unix - 20 * 60; // un passage peut deja etre en cours
    ps->end = from_unix + 3 * 86400;
    ps->prev_el = -2.0f;
    ps->running = true;
}

// Instant (s) ou l'elevation franchit 0 entre a et b ; `rising` : elle monte
static double pass_cross(const Satellite* s, const Observer* obs, double a, double b, bool rising) {
    for(int32_t i = 0; i < 12; i++) {
        double m = (a + b) * 0.5;
        bool above = sat_elevation(s, obs, sat_jd(0) + m / D(86400.0)) > 0;
        if(above == rising) {
            b = m;
        } else {
            a = m;
        }
    }
    return (a + b) * 0.5;
}

static void pass_finish(const Satellite* s, const Observer* obs, PassSearch* ps) {
    Pass* p = &ps->passes[ps->count];
    double aos = p->aos, los = p->los;
    // Maximum : recherche par sections dorees
    double a = aos, b = los;
    for(int32_t i = 0; i < 24; i++) {
        double m1 = b - (b - a) * D(0.618), m2 = a + (b - a) * D(0.618);
        if(sat_elevation(s, obs, sat_jd(0) + m1 / D(86400.0)) < sat_elevation(s, obs, sat_jd(0) + m2 / D(86400.0))) {
            a = m1;
        } else {
            b = m2;
        }
    }
    p->tmax = (int32_t)((a + b) * 0.5);
    SatView v;
    sat_state(s, obs, p->tmax, 0, &v);
    p->max_el = (int8_t)(v.el / (float)DEG + 0.5f);
    sat_state(s, obs, p->aos, 0, &v);
    p->az_aos = (uint16_t)(v.az / (float)DEG);
    sat_state(s, obs, p->los, 0, &v);
    p->az_los = (uint16_t)(v.az / (float)DEG);
    // Visible a l'oeil nu : satellite eclaire, ciel nocturne (Soleil < -6 deg), elevation >= 10 deg
    p->visible = false;
    for(int32_t t = p->aos; t <= p->los; t += 15) {
        sat_state(s, obs, t, 0, &v);
        if(v.sunlit && v.sun_el < -6.0f * (float)DEG && v.el >= 10.0f * (float)DEG) {
            if(!p->visible) p->vis_start = t;
            p->visible = true;
            p->vis_end = t;
        }
    }
    ps->count++;
}

// Avance la recherche de `steps` pas de 60 s ; renvoie true quand elle est finie
bool pass_search_step(const Satellite* s, const Observer* obs, PassSearch* ps, int32_t steps) {
    while(ps->running && steps-- > 0) {
        float el = sat_elevation(s, obs, sat_jd(ps->t));
        if(ps->prev_el > -1.9f) {
            if(el > 0 && ps->prev_el <= 0) {
                ps->in_pass = true;
                ps->passes[ps->count].aos = (int32_t)pass_cross(s, obs, ps->t - 60, ps->t, true);
            } else if(el <= 0 && ps->prev_el > 0 && ps->in_pass) {
                ps->passes[ps->count].los = (int32_t)pass_cross(s, obs, ps->t - 60, ps->t, false);
                pass_finish(s, obs, ps);
                ps->in_pass = false;
            }
        } else if(el > 0) {
            // Deja au-dessus de l'horizon au debut de la recherche : on remonte jusqu'a l'AOS
            int32_t back = ps->t;
            while(back > ps->t - 1800 && sat_elevation(s, obs, sat_jd(back)) > 0) back -= 30;
            ps->passes[ps->count].aos = (int32_t)pass_cross(s, obs, back, back + 30, true);
            ps->in_pass = true;
        }
        ps->prev_el = el;
        ps->t += 60;
        if(ps->count >= PASS_MAX || ps->t > ps->end) ps->running = false;
        // Les passages deja termines avant "maintenant" ne nous interessent pas
        if(ps->count && ps->passes[ps->count - 1].los < ps->end - 3 * 86400) {
            ps->count--;
        }
    }
    return !ps->running;
}

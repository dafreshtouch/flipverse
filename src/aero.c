/*
 * Flipverse - src/aero.c
 * Utilise par : Squawk (et les tests de emulator/tests/squawk_test.py)
 *
 * Formules de l'aviation, sans affichage :
 * - triangle du vent (cap a tenir, derive, vitesse sol) et composantes sur une piste ;
 * - atmosphere standard OACI (Doc 7488) jusqu'a 20 km : temperature, pression, masse volumique ;
 * - altitude-pression depuis le QNH, altitude-densite, vitesse vraie depuis la vitesse
 *   conventionnelle (formule compressible, subsonique) et nombre de Mach.
 * Unites des pilotes : pieds, noeuds, hectopascals, degres Celsius.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define RAD (3.14159265f / 180.0f)

// Atmosphere standard
#define T0      288.15f // K au niveau de la mer
#define P0      1013.25f // hPa
#define LAPSE   0.0065f // K/m dans la troposphere
#define H_TROPO 11000.0f // m
#define T_TROPO 216.65f // K de 11 a 20 km
#define P_TROPO 226.3206f // hPa a 11 km
#define EXP_P   5.255877f // g / (R * lapse)
#define G_RT11  1.576885e-4f // g / (R * 216.65 K), par metre
#define R_AIR   287.05287f // J/(kg.K)
#define A0_KT   661.4786f // vitesse du son au niveau de la mer
#define FT      0.3048f

float aero_wrap360(float deg) {
    deg = fmodf(deg, 360.0f);
    return deg < 0.0f ? deg + 360.0f : deg;
}

bool aero_wind_triangle(float tc, float tas, float wdir, float wspd, float* heading, float* gs, float* wca) {
    // Vent venant de wdir : angle entre le vent et la route
    float a = (wdir - tc) * RAD;
    if(tas <= 0.0f) return false;
    float s = wspd * sinf(a) / tas;
    if(s > 1.0f || s < -1.0f) return false; // vent de travers plus fort que l'avion
    float c = asinf(s);
    float g = tas * cosf(c) - wspd * cosf(a);
    if(g <= 0.0f) return false; // l'avion recule
    *wca = c / RAD;
    *heading = aero_wrap360(tc + *wca);
    *gs = g;
    return true;
}

void aero_wind_components(float runway, float wdir, float wspd, float* head, float* cross) {
    float a = (wdir - runway) * RAD;
    *head = wspd * cosf(a); // negatif : vent arriere
    *cross = wspd * sinf(a); // positif : vent venant de la droite
}

/* ---------- Atmosphere standard ---------- */

static float isa_temp_k(float h_m) {
    return h_m < H_TROPO ? T0 - LAPSE * h_m : T_TROPO;
}

float aero_isa_temp_c(float alt_ft) {
    return isa_temp_k(alt_ft * FT) - 273.15f;
}

float aero_isa_pressure_hpa(float alt_ft) {
    float h = alt_ft * FT;
    if(h < H_TROPO) return P0 * powf(1.0f - LAPSE * h / T0, EXP_P);
    return P_TROPO * expf(-G_RT11 * (h - H_TROPO));
}

float aero_isa_density(float alt_ft) {
    return aero_isa_pressure_hpa(alt_ft) * 100.0f / (R_AIR * isa_temp_k(alt_ft * FT));
}

float aero_speed_of_sound_kt(float temp_c) {
    float t = temp_c + 273.15f;
    return A0_KT * sqrtf((t > 1.0f ? t : 1.0f) / T0);
}

// Altitude standard (pieds) d'une pression (hPa)
static float alt_of_pressure(float p_hpa) {
    if(p_hpa > P_TROPO) return (1.0f - powf(p_hpa / P0, 1.0f / EXP_P)) * T0 / LAPSE / FT;
    return (H_TROPO + logf(P_TROPO / p_hpa) / G_RT11) / FT;
}

float aero_pressure_alt_ft(float elev_ft, float qnh_hpa) {
    // Le QNH ramene la pression du terrain au niveau de la mer selon l'atmosphere standard :
    // altitude-pression = altitude du terrain + ecart entre 1013,25 et le QNH, en pieds standard
    return elev_ft + alt_of_pressure(qnh_hpa);
}

float aero_density_alt_ft(float pa_ft, float oat_c) {
    float rho = aero_isa_pressure_hpa(pa_ft) * 100.0f / (R_AIR * (oat_c + 273.15f));
    float rho_tropo = P_TROPO * 100.0f / (R_AIR * T_TROPO);
    float rho0 = P0 * 100.0f / (R_AIR * T0);
    if(rho > rho_tropo) {
        return (1.0f - powf(rho / rho0, 1.0f / (EXP_P - 1.0f))) * T0 / LAPSE / FT;
    }
    return (H_TROPO + logf(rho_tropo / rho) / G_RT11) / FT;
}

float aero_tas_kt(float cas_kt, float pa_ft, float oat_c, float* mach) {
    // Pression d'impact de la vitesse conventionnelle, puis Mach a la pression du vol
    float r = cas_kt / A0_KT;
    float qc = P0 * (powf(1.0f + 0.2f * r * r, 3.5f) - 1.0f);
    float p = aero_isa_pressure_hpa(pa_ft);
    float m = sqrtf(5.0f * (powf(qc / p + 1.0f, 2.0f / 7.0f) - 1.0f));
    if(mach) *mach = m;
    return m * aero_speed_of_sound_kt(oat_c);
}

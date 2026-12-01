/*
 * Flipverse - src/vario.c
 * Utilise par : Thermal
 *
 * Du capteur de pression au variometre : altitude de l'atmosphere standard pour un QNH,
 * et filtre de Kalman a deux etats (altitude, vitesse verticale) qui lisse le bruit du
 * capteur sans trop retarder le signal : la vitesse verticale suit une thermique en
 * moins d'une seconde.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define SIGMA_ACCEL 0.8f // m/s2 : changements de vitesse verticale attendus
#define SIGMA_ALT   0.25f // m : bruit de l'altitude mesuree

float vario_altitude(float pascal, float qnh_pa) {
    return 44330.77f * (1.0f - powf(pascal / qnh_pa, 0.190263f));
}

float vario_qnh_for(float pascal, float altitude_m) {
    return pascal / powf(1.0f - altitude_m / 44330.77f, 1.0f / 0.190263f);
}

void vario_update(Vario* k, float z, float dt) {
    if(!k->init) {
        k->init = true;
        k->h = z;
        k->v = 0.0f;
        k->p00 = 1.0f;
        k->p01 = 0.0f;
        k->p11 = 1.0f;
        return;
    }
    // Prediction : vitesse constante, acceleration en bruit blanc
    float q = SIGMA_ACCEL * SIGMA_ACCEL;
    float dt2 = dt * dt;
    k->h += k->v * dt;
    k->p00 += dt * (2.0f * k->p01 + dt * k->p11) + q * dt2 * dt2 / 4.0f;
    k->p01 += dt * k->p11 + q * dt2 * dt / 2.0f;
    k->p11 += q * dt2;
    // Mesure de l'altitude
    float s = k->p00 + SIGMA_ALT * SIGMA_ALT;
    float k0 = k->p00 / s, k1 = k->p01 / s;
    float y = z - k->h;
    k->h += k0 * y;
    k->v += k1 * y;
    float p00 = k->p00, p01 = k->p01;
    k->p00 = (1.0f - k0) * p00;
    k->p01 = (1.0f - k0) * p01;
    k->p11 -= k1 * p01;
}

/*
 * Flipverse - src/seismo.c
 * Utilise par : Richter (et emulator/tests/richter_test.py)
 *
 * Le sismographe, sans affichage :
 * - la gravite (passe-bas tres lent) donne l'inclinaison du capteur, le reste (passe-haut)
 *   est le mouvement du sol ;
 * - detecteur STA/LTA, celui des stations sismiques : moyenne courte (1 s) sur moyenne
 *   longue (30 s) de l'energie du mouvement ; il se declenche quand le rapport depasse le
 *   seuil, et le seisme finit quand le rapport retombe sous 1,5 ;
 * - acceleration horizontale maximale (PGA), frequence dominante, et intensite de Mercalli
 *   par la relation de Wald et al. (1999) pour la Californie.
 * Un seul capteur ne donne pas la magnitude de Richter : il faudrait la distance du foyer
 * et un sismometre etalonne. On mesure ce que le sol fait ici : l'intensite.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define STA_K   (1.0f / (1.0f * SEISMO_RATE)) // 1 s
#define LTA_K   (1.0f / (30.0f * SEISMO_RATE)) // 30 s
#define BASE_K  (1.0f / (5.0f * SEISMO_RATE)) // gravite : 5 s
#define FLOOR_G 0.0015f // pas de declenchement sous 1,5 mg d'agitation
#define END_RATIO 1.5f

void seismo_init(Seismo* s) {
    memset(s, 0, sizeof(Seismo));
}

float seismo_ratio(const Seismo* s) {
    return s->lta > 1e-12f ? s->sta / s->lta : 0.0f;
}

float seismo_mmi(float pga_g) {
    float cms2 = pga_g * 980.665f;
    if(cms2 < 0.1f) return 1.0f;
    float mmi = 3.66f * log10f(cms2) - 1.66f;
    if(mmi < 5.0f) mmi = 2.20f * log10f(cms2) + 1.00f; // intensites faibles
    if(mmi < 1.0f) mmi = 1.0f;
    if(mmi > 10.0f) mmi = 10.0f;
    return mmi;
}

const char* seismo_roman(float mmi) {
    static const char* const roman[] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
    int32_t i = (int32_t)(mmi + 0.5f) - 1;
    if(i < 0) i = 0;
    if(i > 9) i = 9;
    return roman[i];
}

void seismo_tilt(const Seismo* s, float* x_deg, float* y_deg) {
    float gx = s->base[0], gy = s->base[1], gz = s->base[2];
    *x_deg = atan2f(gx, sqrtf(gy * gy + gz * gz)) * 57.29578f;
    *y_deg = atan2f(-gy, gz) * 57.29578f;
}

bool seismo_push(Seismo* s, const float a[3], float threshold, uint32_t now_utc) {
    s->n++;
    if(s->n == 1) {
        for(int k = 0; k < 3; k++) {
            s->base[k] = a[k];
            s->prev[k] = a[k];
        }
    }
    // Gravite par passe-bas, mouvement = mesure - gravite
    float e = 0.0f;
    for(int k = 0; k < 3; k++) {
        s->base[k] += (a[k] - s->base[k]) * BASE_K;
        s->hp[k] = a[k] - s->base[k];
        e += s->hp[k] * s->hp[k];
    }
    // Les premieres secondes servent a apprendre le bruit
    if(s->n < 2 * SEISMO_RATE) {
        s->sta += (e - s->sta) * 0.05f;
        s->lta = s->sta;
        return false;
    }
    s->sta += (e - s->sta) * STA_K;
    if(!s->triggered) s->lta += (e - s->lta) * LTA_K; // la moyenne longue se fige pendant le seisme
    float ratio = seismo_ratio(s);
    float horiz = sqrtf(s->hp[0] * s->hp[0] + s->hp[1] * s->hp[1]);
    if(!s->triggered) {
        if(ratio > threshold && s->sta > FLOOR_G * FLOOR_G) {
            s->triggered = true;
            s->trig_n = s->n;
            s->peak_h = horiz;
            s->crossings = 0;
            s->swing = 0.0f;
            s->last_x = s->hp[0];
            s->current.start = now_utc;
            return true;
        }
        return false;
    }
    if(horiz > s->peak_h) s->peak_h = horiz;
    // Passages par zero de l'axe X : frequence dominante. Un passage ne compte qu'apres une
    // vraie oscillation (30 % du pic), pour que le bruit de la fin du seisme ne s'y ajoute pas
    float ax = fabsf(s->hp[0]);
    if(ax > s->swing) s->swing = ax;
    if((s->hp[0] >= 0.0f) != (s->last_x >= 0.0f)) {
        if(s->swing > 0.3f * s->peak_h) {
            if(!s->crossings) s->first_cross = s->n;
            s->last_cross = s->n;
            s->crossings++;
        }
        s->swing = 0.0f;
    }
    s->last_x = s->hp[0];
    if(ratio < END_RATIO || s->n - s->trig_n > 120u * SEISMO_RATE) {
        s->triggered = false;
        float duration = (float)(s->n - s->trig_n) / SEISMO_RATE;
        s->current.duration_s = (uint16_t)(duration + 0.5f);
        s->current.pga_mg = (uint16_t)(s->peak_h * 1000.0f + 0.5f);
        // Demi-periodes entre le premier et le dernier passage par zero comptes
        float span = (float)(s->last_cross - s->first_cross) / SEISMO_RATE;
        float f = s->crossings > 1 && span > 0.05f ? (s->crossings - 1) / (2.0f * span) : 0.0f;
        s->current.freq10 = (uint8_t)(f * 10.0f > 255.0f ? 255.0f : f * 10.0f + 0.5f);
        s->current.mmi10 = (uint8_t)(seismo_mmi(s->peak_h) * 10.0f + 0.5f);
        s->event_ready = true;
        s->lta = s->sta; // repart du calme retrouve
    }
    return false;
}

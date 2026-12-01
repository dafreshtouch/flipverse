/*
 * Flipverse - src/rocket.c
 * Utilise par : Liftoff (et emulator/tests/liftoff_test.py)
 *
 * Vol d'une fusee modele reduit, sans affichage : moteurs certifies (motors.inc, genere par
 * tools/gen_motors.py depuis thrustcurve.org), poussee interpolee sur leur courbe, et vol
 * vertical integre pas a pas jusqu'a l'apogee : la masse baisse avec le propergol brule,
 * la trainee suit la masse volumique de l'atmosphere standard (aero.c).
 * Classes d'impulsion de la NAR et distances de securite du Model Rocket Safety Code.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define G0 9.80665f

const Motor rocket_motors[] = {
#include "motors.inc"
};
const uint8_t rocket_motor_count = COUNT_OF(rocket_motors);

float rocket_thrust(const Motor* m, float t) {
    if(t < 0.0f || t >= m->curve_s) return 0.0f;
    float pos = t / m->curve_s * (MOTOR_CURVE - 1);
    int32_t i = (int32_t)pos;
    if(i >= MOTOR_CURVE - 1) return m->curve[MOTOR_CURVE - 1] / 10.0f;
    float f = pos - (float)i;
    return (m->curve[i] * (1.0f - f) + m->curve[i + 1] * f) / 10.0f;
}

// Impulse delivree de 0 a t (methode des trapezes sur la courbe), pour la masse brulee
static float impulse_until(const Motor* m, float t) {
    float dt = m->curve_s / (MOTOR_CURVE - 1);
    float sum = 0.0f;
    for(int32_t i = 0; i < MOTOR_CURVE - 1; i++) {
        float t0 = i * dt;
        if(t <= t0) break;
        float t1 = t0 + dt < t ? t0 + dt : t;
        sum += (rocket_thrust(m, t0) + rocket_thrust(m, t1)) / 2.0f * (t1 - t0);
    }
    return sum;
}

typedef struct {
    float h, v;
} Phase;

static float accel(const Motor* m, const RocketSpec* r, float t, float h, float v, float area) {
    float burnt = m->impulse > 0.0f ? impulse_until(m, t) / m->impulse : 1.0f;
    if(burnt > 1.0f) burnt = 1.0f;
    float mass = (r->dry_g + m->total_g - m->prop_g * burnt) / 1000.0f;
    float rho = aero_isa_density((h > 0.0f ? h : 0.0f) / 0.3048f);
    float drag = 0.5f * rho * r->cd * area * v * fabsf(v);
    return (rocket_thrust(m, t) - drag) / mass - G0;
}

void rocket_simulate(const Motor* m, const RocketSpec* r, RocketFlight* out) {
    memset(out, 0, sizeof(RocketFlight));
    float area = 3.14159265f * r->diam_mm * r->diam_mm / 4.0e6f;
    float h = 0.0f, v = 0.0f, t = 0.0f;
    const float dt = 0.01f;
    bool off_rod = false;
    float weight = (r->dry_g + m->total_g) / 1000.0f * G0;
    out->thrust_weight = m->avg_thrust / weight;
    // Sur la rampe, la fusee ne part que quand la poussee depasse son poids
    while(t < 60.0f) {
        // Runge-Kutta d'ordre 2 (point milieu)
        float a1 = accel(m, r, t, h, v, area);
        if(h <= 0.0f && v <= 0.0f && a1 < 0.0f) a1 = 0.0f;
        float hm = h + v * dt / 2.0f, vm = v + a1 * dt / 2.0f;
        float a2 = accel(m, r, t + dt / 2.0f, hm, vm, area);
        if(h <= 0.0f && vm <= 0.0f && a2 < 0.0f) a2 = 0.0f;
        float nh = h + vm * dt, nv = v + a2 * dt;
        t += dt;
        if(nh < 0.0f) {
            nh = 0.0f;
            nv = 0.0f;
        }
        float g = (nv - v) / dt / G0;
        if(g > out->max_accel_g) out->max_accel_g = g;
        if(!off_rod && nh >= r->rod_m) {
            off_rod = true;
            out->rod_speed = nv;
        }
        if(t <= m->curve_s + 1e-4f) {
            out->burnout_alt = nh;
            out->burnout_speed = nv;
        }
        if(nv > out->max_speed) out->max_speed = nv;
        // Trace de l'altitude, un point toutes les 0,1 s
        int32_t k = (int32_t)(t * 10.0f + 0.5f);
        if(k < ROCKET_TRACE && fabsf(t * 10.0f - k) < 0.05f) out->trace[k] = (int16_t)nh;
        if(t > 0.05f && nv <= 0.0f && v > 0.0f) {
            out->apogee_m = nh > h ? nh : h;
            out->apogee_s = t;
            out->trace_n = (uint8_t)(k < ROCKET_TRACE ? k + 1 : ROCKET_TRACE);
            out->ok = true;
            return;
        }
        if(t > m->curve_s + 0.5f && nh <= 0.0f) break; // ne decolle pas
        h = nh;
        v = nv;
    }
    out->ok = false;
}

/* ---------- Classes et securite ---------- */

static const RocketClass classes[] = {
    {"1/4A", 0.0f, 0.625f, 50, 15, 30},   {"1/2A", 0.626f, 1.25f, 50, 15, 30},
    {"A", 1.26f, 2.5f, 100, 15, 30},      {"B", 2.51f, 5.0f, 200, 15, 30},
    {"C", 5.01f, 10.0f, 400, 15, 30},     {"D", 10.01f, 20.0f, 500, 15, 30},
    {"E", 20.01f, 40.0f, 1000, 30, 30},   {"F", 40.01f, 80.0f, 1000, 30, 50},
    {"G", 80.01f, 160.0f, 1000, 30, 50},
};

const RocketClass* rocket_class(uint8_t index) {
    return &classes[index < COUNT_OF(classes) ? index : 0];
}

uint8_t rocket_class_count(void) {
    return COUNT_OF(classes);
}

uint8_t rocket_class_of(float impulse) {
    for(uint8_t i = 0; i < COUNT_OF(classes); i++) {
        if(impulse <= classes[i].max_ns) return i;
    }
    return COUNT_OF(classes) - 1;
}

// Retard du moteur le plus proche de l'ideal (apogee - fin de poussee) ; 255 : aucun
uint8_t rocket_best_delay(const Motor* m, float ideal_s) {
    uint8_t best = 255;
    float best_err = 1e9f;
    const char* p = m->delays;
    while(*p) {
        int32_t d = 0;
        bool digits = false;
        while(*p >= '0' && *p <= '9') {
            d = d * 10 + (*p++ - '0');
            digits = true;
        }
        if(digits && d > 0) {
            float err = fabsf(d - ideal_s);
            if(err < best_err) {
                best_err = err;
                best = (uint8_t)d;
            }
        }
        while(*p && (*p < '0' || *p > '9')) p++;
    }
    return best;
}

float rocket_chute_diameter_m(float mass_g, float descent_ms, float cd) {
    // Poids = trainee a la vitesse de descente : m g = 1/2 rho Cd (pi D^2 / 4) v^2
    float rho = 1.225f;
    return sqrtf(8.0f * mass_g / 1000.0f * G0 / (3.14159265f * rho * cd * descent_ms * descent_ms));
}

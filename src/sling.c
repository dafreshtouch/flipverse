/*
 * Flipverse - src/sling.c
 * Utilise par : Slingshot (et emulator/tests/slingshot_test.py, qui resout chaque niveau)
 *
 * Physique du jeu, sans affichage : les niveaux, la position des planetes (fixes ou en
 * orbite), le tir et un pas d'integration de la sonde (vitesse-Verlet, un quart de tick).
 * Unites : pixels de l'ecran et ticks de 50 ms.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>

#define RAD       (3.14159265f / 180.0f)
#define SUBSTEP   0.25f // tick
#define SPEED_PER 0.08f // vitesse (pixels par tick) par point de puissance

// Styles des planetes : 0 pleine, 1 anneau, 2 rayee, 3 tramee. Le "par" (avant-dernier
// nombre) est la puissance minimale trouvee par emulator/tests/slingshot_test.py.
static const SlingLevel levels[SLING_LEVELS] = {
    {"First light", 10, 20, 116, 22, 6, 1, {{64, 52, 0, 0, 0, 8, 5, 0}}, 48, 5, 0},
    {"Bend it", 8, 32, 120, 32, 5, 1, {{64, 32, 0, 0, 0, 22, 8, 2}}, 36, 8, 1},
    {"Dark side", 8, 32, 118, 32, 5, 1, {{88, 32, 0, 0, 0, 26, 9, 1}}, 30, 5, 1},
    {"Two worlds", 8, 54, 120, 10, 5, 2, {{44, 22, 0, 0, 0, 16, 6, 0}, {84, 44, 0, 0, 0, 16, 6, 3}}, 30, 4, 1},
    {"Moonrise", 8, 32, 120, 32, 5, 2, {{64, 32, 0, 0, 0, 18, 6, 0}, {64, 32, 20, 150, 90, 6, 3, 3}}, 28, 1, 1},
    {"Hairpin", 30, 10, 30, 54, 5, 1, {{70, 32, 0, 0, 0, 34, 10, 2}}, 24, 8, 1},
    {"Gate", 8, 32, 120, 32, 4, 2, {{64, 14, 0, 0, 0, 22, 7, 1}, {64, 50, 0, 0, 0, 22, 7, 3}}, 24, 1, 1},
    {"Carousel", 8, 56, 120, 8, 5, 3, {{64, 32, 0, 0, 0, 20, 6, 0}, {64, 32, 22, 180, 0, 7, 3, 3}, {64, 32, 22, 180, 180, 7, 3, 3}}, 24, 1, 1},
    {"Grand tour", 6, 32, 122, 32, 5, 3, {{36, 20, 0, 0, 0, 16, 6, 2}, {64, 44, 0, 0, 0, 20, 7, 1}, {94, 20, 0, 0, 0, 16, 6, 0}}, 20, 4, 1},
    {"Retrograde", 8, 10, 120, 54, 5, 2, {{64, 32, 0, 0, 0, 28, 8, 1}, {64, 32, 24, -120, 270, 8, 3, 3}}, 20, 1, 1},
    {"Binary", 8, 32, 120, 32, 4, 2, {{64, 32, 10, 90, 0, 18, 5, 0}, {64, 32, 10, 90, 180, 18, 5, 2}}, 16, 2, 1},
    {"Deep space", 6, 58, 124, 6, 4, 4, {{30, 30, 0, 0, 0, 14, 5, 3}, {60, 48, 0, 0, 0, 18, 6, 1}, {92, 22, 0, 0, 0, 18, 6, 2}, {92, 22, 14, 110, 45, 4, 2, 0}}, 14, 1, 2},
};

const SlingLevel* sling_level(uint8_t index) {
    return &levels[index < SLING_LEVELS ? index : 0];
}

void sling_body_pos(const SlingBody* b, uint32_t t, float* x, float* y) {
    if(b->orbit_r <= 0.0f) {
        *x = b->x;
        *y = b->y;
        return;
    }
    float a = (b->phase + 360.0f * (float)t / b->period) * RAD;
    *x = b->x + b->orbit_r * cosf(a);
    *y = b->y + b->orbit_r * sinf(a);
}

// Position a un instant fractionnaire (sous-pas) : t en quarts de tick
static void body_at(const SlingBody* b, float t, float* x, float* y) {
    if(b->orbit_r <= 0.0f) {
        *x = b->x;
        *y = b->y;
        return;
    }
    float a = (b->phase + 360.0f * t / b->period) * RAD;
    *x = b->x + b->orbit_r * cosf(a);
    *y = b->y + b->orbit_r * sinf(a);
}

static void gravity(const SlingLevel* lv, float t, float px, float py, float* ax, float* ay, bool* hit) {
    *ax = *ay = 0.0f;
    *hit = false;
    for(uint8_t i = 0; i < lv->bodies; i++) {
        float bx, by;
        body_at(&lv->body[i], t, &bx, &by);
        float dx = bx - px, dy = by - py;
        float r2 = dx * dx + dy * dy;
        float rad = lv->body[i].radius;
        if(r2 < rad * rad) *hit = true;
        float r = sqrtf(r2 + 1.0f);
        float k = lv->body[i].gm / (r * r * r);
        *ax += dx * k;
        *ay += dy * k;
    }
}

uint8_t sling_step(const SlingLevel* lv, uint32_t t, float* px, float* py, float* vx, float* vy) {
    // t : quarts de tick depuis le debut du niveau
    float tt = t * SUBSTEP;
    float ax, ay;
    bool hit;
    gravity(lv, tt, *px, *py, &ax, &ay, &hit);
    *vx += ax * SUBSTEP / 2.0f;
    *vy += ay * SUBSTEP / 2.0f;
    *px += *vx * SUBSTEP;
    *py += *vy * SUBSTEP;
    gravity(lv, tt + SUBSTEP, *px, *py, &ax, &ay, &hit);
    *vx += ax * SUBSTEP / 2.0f;
    *vy += ay * SUBSTEP / 2.0f;
    if(hit) return 2;
    float dx = *px - lv->tx, dy = *py - lv->ty;
    if(dx * dx + dy * dy < (float)(lv->target_r * lv->target_r)) return 1;
    if(*px < -60.0f || *px > 188.0f || *py < -60.0f || *py > 124.0f) return 3;
    return 0;
}

uint8_t sling_launch_speed_fuel(uint8_t power) {
    return power;
}

void sling_launch(uint8_t power, float angle, float* vx, float* vy) {
    float v = power * SPEED_PER;
    *vx = v * cosf(angle * RAD);
    *vy = v * sinf(angle * RAD);
}

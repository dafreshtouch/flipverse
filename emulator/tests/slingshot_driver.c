/*
 * Flipverse - emulator/tests/slingshot_driver.c
 *
 * Resout les niveaux de Slingshot (src/sling.c) par force brute, pour slingshot_test.py :
 *   solve L   ->  puissance minimale qui atteint la cible sans poussee en vol, nombre de tirs
 *                 gagnants a cette puissance, un angle et un instant de tir gagnants (ticks
 *                 apres le debut du niveau)
 * Tous les angles (pas de 1 degre), toutes les puissances, et pour les niveaux dont les
 * planetes bougent, 12 instants de tir sur un tour.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include <math.h>


static uint8_t fly(const SlingLevel* lv, uint32_t launch_tick, uint8_t power, float angle) {
    float px = lv->sx, py = lv->sy, vx, vy;
    sling_launch(power, angle, &vx, &vy);
    for(uint32_t k = 0; k < SLING_MAX_TICKS * 4; k++) {
        uint8_t r = sling_step(lv, launch_tick * 4 + k, &px, &py, &vx, &vy);
        if(r) return r;
    }
    return 3;
}

int main(void) {
    char cmd[16];
    int level;
    while(scanf("%15s %d", cmd, &level) == 2) {
        const SlingLevel* lv = sling_level((uint8_t)level);
        float period = 0.0f;
        for(uint8_t i = 0; i < lv->bodies; i++) {
            float p = fabsf(lv->body[i].period);
            if(lv->body[i].orbit_r > 0.0f && p > period) period = p;
        }
        uint32_t delays = period > 0.0f ? 12 : 1;
        int best = 0, wins = 0, best_angle = 0, best_delay = 0;
        for(int power = 1; power <= 30 && !best; power++) {
            for(uint32_t d = 0; d < delays; d++) {
                uint32_t launch = (uint32_t)(period * d / delays);
                for(int a = 0; a < 360; a++) {
                    if(fly(lv, launch, (uint8_t)power, (float)a) == 1) {
                        wins++;
                        if(!best) {
                            best = power;
                            best_angle = a;
                            best_delay = (int)launch;
                        }
                    }
                }
            }
        }
        printf("%d %d %d %d\n", best, wins, best_angle, best_delay);
        fflush(stdout);
    }
    return 0;
}

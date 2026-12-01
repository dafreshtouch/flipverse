/*
 * Flipverse - emulator/tests/liftoff_driver.c
 *
 * Expose src/rocket.c (vol de Liftoff) a liftoff_test.py :
 *   fly M DRY_G DIAM_MM CD ROD_M  ->  ok apogee_m apogee_s max_speed rod_speed thrust_weight
 *   delay M IDEAL_S                ->  retard conseille (255 : aucun)
 *   chute MASS_G V CD              ->  diametre en metres
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

int main(void) {
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        int m;
        float a, b, c, d;
        if(strcmp(cmd, "fly") == 0 && scanf("%d %f %f %f %f", &m, &a, &b, &c, &d) == 5) {
            RocketSpec r = {a, b, c, d};
            static RocketFlight f;
            rocket_simulate(&rocket_motors[m], &r, &f);
            printf("%d %.3f %.3f %.3f %.3f %.3f\n", f.ok, (double)f.apogee_m, (double)f.apogee_s, (double)f.max_speed,
                   (double)f.rod_speed, (double)f.thrust_weight);
        } else if(strcmp(cmd, "delay") == 0 && scanf("%d %f", &m, &a) == 2) {
            printf("%u\n", rocket_best_delay(&rocket_motors[m], a));
        } else if(strcmp(cmd, "chute") == 0 && scanf("%f %f %f", &a, &b, &c) == 3) {
            printf("%.4f\n", (double)rocket_chute_diameter_m(a, b, c));
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

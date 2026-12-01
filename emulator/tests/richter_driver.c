/*
 * Flipverse - emulator/tests/richter_driver.c
 *
 * Expose le sismographe de Richter (src/seismo.c) a richter_test.py :
 *   mmi PGA_G                ->  intensite
 *   reset                    ->  nouveau detecteur
 *   run THRESHOLD N          ->  lit N lignes "x y z" (g), repond : nombre de declenchements,
 *                                numero de l'echantillon du premier, puis pour chaque seisme
 *                                fini : duree, PGA en mg, frequence x 10, intensite x 10
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

int main(void) {
    static Seismo s;
    seismo_init(&s);
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        if(strcmp(cmd, "mmi") == 0) {
            float g;
            if(scanf("%f", &g) != 1) return 1;
            printf("%.3f %s\n", (double)seismo_mmi(g), seismo_roman(seismo_mmi(g)));
        } else if(strcmp(cmd, "reset") == 0) {
            seismo_init(&s);
            printf("ok\n");
        } else if(strcmp(cmd, "run") == 0) {
            float thr;
            long n;
            if(scanf("%f %ld", &thr, &n) != 2) return 1;
            long triggers = 0, first = -1;
            char events[512] = "";
            for(long i = 0; i < n; i++) {
                float a[3];
                if(scanf("%f %f %f", &a[0], &a[1], &a[2]) != 3) return 1;
                if(seismo_push(&s, a, thr, 0)) {
                    if(first < 0) first = i;
                    triggers++;
                }
                if(s.event_ready) {
                    s.event_ready = false;
                    size_t len = strlen(events);
                    snprintf(events + len, sizeof(events) - len, " %u %u %u %u", s.current.duration_s, s.current.pga_mg,
                             s.current.freq10, s.current.mmi10);
                }
            }
            printf("%ld %ld%s\n", triggers, first, events);
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

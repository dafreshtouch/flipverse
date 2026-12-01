/*
 * Flipverse - emulator/tests/moon_driver.c
 *
 * Petit programme qui expose src/moon.c a moon_test.py. Une requete par ligne sur l'entree
 * standard, une reponse par ligne :
 *   pos UNIX                  ->  ra dec dist_km (Lune) ra dec dist_km (Soleil), apparents geocentriques
 *   topo UNIX LAT LON         ->  ra dec dist_km alt az (Lune vue du lieu)
 *   phase UNIX ELONGATION     ->  instant UNIX de la phase la plus proche (0 nouvelle, 180 pleine)
 *   eclipse UNIX SOLAR LAT LON -> found type t_max mag1000 gamma1000 local local_type local_max
 *                                 local_mag1000 obscuration1000 alt_max c0..c5
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

int main(void) {
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        if(strcmp(cmd, "pos") == 0) {
            long t;
            if(scanf("%ld", &t) != 1) return 1;
            CelBody m, s;
            moon_position((int32_t)t, &m);
            moon_sun_position((int32_t)t, &s);
            printf("%.6f %.6f %.3f %.6f %.6f %.1f\n", (double)m.ra, (double)m.dec, (double)m.dist_km, (double)s.ra,
                   (double)s.dec, (double)s.dist_km);
        } else if(strcmp(cmd, "topo") == 0) {
            long t;
            float lat, lon, alt, az;
            if(scanf("%ld %f %f", &t, &lat, &lon) != 3) return 1;
            CelBody m, mt;
            moon_position((int32_t)t, &m);
            moon_topocentric(&m, (int32_t)t, lat, lon, &mt);
            moon_altaz((int32_t)t, &mt, lat, lon, &alt, &az);
            printf("%.6f %.6f %.3f %.5f %.5f\n", (double)mt.ra, (double)mt.dec, (double)mt.dist_km, (double)alt, (double)az);
        } else if(strcmp(cmd, "phase") == 0) {
            long t;
            float e;
            if(scanf("%ld %f", &t, &e) != 2) return 1;
            printf("%ld\n", (long)moon_phase_time((int32_t)t, e));
        } else if(strcmp(cmd, "eclipse") == 0) {
            long t;
            int solar;
            float lat, lon;
            if(scanf("%ld %d %f %f", &t, &solar, &lat, &lon) != 4) return 1;
            Eclipse e;
            bool found = moon_eclipse_at((int32_t)t, solar != 0, lat, lon, &e);
            printf("%d %d %ld %d %d %d %d %ld %d %d %d", found, e.type, (long)e.t_max, e.mag1000, e.gamma1000, e.local,
                   e.local_type, (long)e.local_max, e.local_mag1000, e.obscuration1000, e.alt_max);
            for(int i = 0; i < 6; i++) printf(" %ld", (long)e.c[i]);
            printf("\n");
        }
        fflush(stdout);
    }
    return 0;
}

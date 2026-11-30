/*
 * Flipverse - emulator/tests/celestial_driver.c
 *
 * Petit programme qui expose src/celestial.c a celestial_test.py. Une requete par ligne
 * sur l'entree standard, une reponse par ligne :
 *   star UNIX RA2000 DEC2000 LAT LON  ->  alt az (degres)
 *   sun UNIX                          ->  ra dec eot_min dist_au
 *   gmst UNIX                         ->  gmst_deg
 *   moon UNIX                         ->  fraction eclairee
 *   refr ALT                          ->  refraction en minutes d'arc
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

int main(void) {
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        if(strcmp(cmd, "star") == 0) {
            long unix_s;
            float ra, dec, lat, lon, rad, decd, alt, az;
            if(scanf("%ld %f %f %f %f", &unix_s, &ra, &dec, &lat, &lon) != 5) return 1;
            CelTime t = cel_time((int32_t)unix_s);
            cel_precess(ra, dec, cel_centuries(t), &rad, &decd);
            cel_altaz(rad, decd, cel_gmst(t) + lon, lat, &alt, &az);
            printf("%.5f %.5f\n", (double)alt, (double)az);
        } else if(strcmp(cmd, "sun") == 0) {
            long unix_s;
            if(scanf("%ld", &unix_s) != 1) return 1;
            CelSun s;
            cel_sun(cel_time((int32_t)unix_s), &s);
            printf("%.5f %.5f %.4f %.6f\n", (double)s.ra, (double)s.dec, (double)s.eot_min, (double)s.dist_au);
        } else if(strcmp(cmd, "gmst") == 0) {
            long unix_s;
            if(scanf("%ld", &unix_s) != 1) return 1;
            printf("%.5f\n", (double)cel_gmst(cel_time((int32_t)unix_s)));
        } else if(strcmp(cmd, "moon") == 0) {
            long unix_s;
            if(scanf("%ld", &unix_s) != 1) return 1;
            printf("%.4f\n", (double)cel_moon_illumination(cel_time((int32_t)unix_s)));
        } else if(strcmp(cmd, "refr") == 0) {
            float alt;
            if(scanf("%f", &alt) != 1) return 1;
            printf("%.4f\n", (double)cel_refraction(alt));
        }
        fflush(stdout);
    }
    return 0;
}

/*
 * Flipverse - emulator/tests/squawk_driver.c
 *
 * Expose src/aero.c (formules de Squawk) a squawk_test.py. Une requete par ligne :
 *   wind TC TAS WDIR WSPD   ->  ok heading gs wca
 *   xw RWY WDIR WSPD        ->  head cross
 *   isa ALT_FT              ->  temp_c pressure_hpa density sound_kt
 *   pa ELEV QNH             ->  pressure_alt_ft
 *   da PA OAT               ->  density_alt_ft
 *   tas CAS PA OAT          ->  tas_kt mach
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

int main(void) {
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        float a, b, c, d;
        if(strcmp(cmd, "wind") == 0 && scanf("%f %f %f %f", &a, &b, &c, &d) == 4) {
            float h = 0, gs = 0, wca = 0;
            bool ok = aero_wind_triangle(a, b, c, d, &h, &gs, &wca);
            printf("%d %.4f %.4f %.4f\n", ok, (double)h, (double)gs, (double)wca);
        } else if(strcmp(cmd, "xw") == 0 && scanf("%f %f %f", &a, &b, &c) == 3) {
            float head, cross;
            aero_wind_components(a, b, c, &head, &cross);
            printf("%.4f %.4f\n", (double)head, (double)cross);
        } else if(strcmp(cmd, "isa") == 0 && scanf("%f", &a) == 1) {
            float t = aero_isa_temp_c(a);
            printf("%.4f %.4f %.6f %.4f\n", (double)t, (double)aero_isa_pressure_hpa(a), (double)aero_isa_density(a),
                   (double)aero_speed_of_sound_kt(t));
        } else if(strcmp(cmd, "pa") == 0 && scanf("%f %f", &a, &b) == 2) {
            printf("%.3f\n", (double)aero_pressure_alt_ft(a, b));
        } else if(strcmp(cmd, "da") == 0 && scanf("%f %f", &a, &b) == 2) {
            printf("%.3f\n", (double)aero_density_alt_ft(a, b));
        } else if(strcmp(cmd, "tas") == 0 && scanf("%f %f %f", &a, &b, &c) == 3) {
            float mach;
            float tas = aero_tas_kt(a, b, c, &mach);
            printf("%.4f %.5f\n", (double)tas, (double)mach);
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

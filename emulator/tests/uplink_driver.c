/*
 * Flipverse - emulator/tests/uplink_driver.c
 *
 * Expose le SGP4 et la recherche de passages (src/sat.c) a uplink_test.py :
 *   tle NOM|LIGNE1|LIGNE2        ->  ok
 *   obs LAT LON                  ->  ok
 *   look UNIX                    ->  az el (degres) distance (km) vitesse radiale (km/s, centree sur 1 s)
 *   passes UNIX                  ->  aos tmax los max_el ... pour chaque passage des 3 jours
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

void hh_clock(uint8_t* hour, uint8_t* minute, uint8_t* second, uint16_t* year, uint8_t* month, uint8_t* day) {
    *hour = *minute = *second = 0;
    *year = 2026;
    *month = *day = 1;
}

int main(void) {
    static Satellite sat;
    static Observer obs;
    static PassSearch ps;
    char line[400];
    while(fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = '\0';
        if(strncmp(line, "tle ", 4) == 0) {
            char* name = line + 4;
            char* l1 = strchr(name, '|');
            if(!l1) return 1;
            *l1++ = '\0';
            char* l2 = strchr(l1, '|');
            if(!l2) return 1;
            *l2++ = '\0';
            printf("%d\n", tle_parse(&sat, name, l1, l2));
        } else if(strncmp(line, "obs ", 4) == 0) {
            float lat, lon;
            if(sscanf(line + 4, "%f %f", &lat, &lon) != 2) return 1;
            sat_observer(&obs, lat, lon);
            printf("1\n");
        } else if(strncmp(line, "look ", 5) == 0) {
            long t = atol(line + 5);
            SatView a, b, c;
            sat_state(&sat, &obs, (int32_t)t, 0, &a);
            sat_state(&sat, &obs, (int32_t)t, -0.5f, &b);
            sat_state(&sat, &obs, (int32_t)t, 0.5f, &c);
            printf("%.4f %.4f %.4f %.5f\n", (double)(a.az * 57.29578f), (double)(a.el * 57.29578f), (double)a.range,
                   (double)(c.range - b.range));
        } else if(strncmp(line, "passes ", 7) == 0) {
            pass_search_start(&ps, (int32_t)atol(line + 7));
            while(!pass_search_step(&sat, &obs, &ps, 1000)) {
            }
            for(uint8_t i = 0; i < ps.count; i++) {
                printf("%ld %ld %ld %d ", (long)ps.passes[i].aos, (long)ps.passes[i].tmax, (long)ps.passes[i].los,
                       ps.passes[i].max_el);
            }
            printf("\n");
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

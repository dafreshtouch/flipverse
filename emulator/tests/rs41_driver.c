/*
 * Flipverse - emulator/tests/rs41_driver.c
 *
 * Expose a rs41_test.py le decodeur de Sonde Hunter (src/rs41.c) et l'encodeur de la sonde
 * de l'emulateur (emulator/runtime/sim_rs41.c) :
 *   runs N                    ->  lit N lignes "niveau duree_us" ; une ligne par trame decodee :
 *                                 ok numero serie time_ok unix pos_ok lat lon alt ve vn vu sats
 *   encode NB SERIAL WEEK TOW X Y Z VX VY VZ SATS  ->  la trame sur l'air, en hexadecimal
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include "sim.h"

int main(void) {
    static Rs41 r;
    rs41_init(&r);
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        if(strcmp(cmd, "runs") == 0) {
            long n;
            if(scanf("%ld", &n) != 1) return 1;
            for(long i = 0; i < n; i++) {
                int level;
                unsigned long d;
                if(scanf("%d %lu", &level, &d) != 2) return 1;
                if(rs41_feed(&r, level != 0, (uint32_t)d)) {
                    Rs41Frame f;
                    bool ok = rs41_parse(r.frame, &f);
                    printf("frame %d %u %s %d %lu %d %.6f %.6f %.2f %.2f %.2f %.2f %u\n", ok, f.frame_nb, ok ? f.serial : "-",
                           f.time_ok, (unsigned long)f.unix_s, f.pos_ok, (double)f.lat, (double)f.lon, (double)f.alt,
                           (double)f.ve, (double)f.vn, (double)f.vu, f.sats);
                }
            }
            printf("end\n");
        } else if(strcmp(cmd, "encode") == 0) {
            unsigned nb, week, sats;
            char serial[16];
            unsigned long tow;
            long x, y, z, vx, vy, vz;
            if(scanf("%u %15s %u %lu %ld %ld %ld %ld %ld %ld %u", &nb, serial, &week, &tow, &x, &y, &z, &vx, &vy, &vz, &sats) != 11)
                return 1;
            int32_t ecef[3] = {(int32_t)x, (int32_t)y, (int32_t)z};
            int16_t vel[3] = {(int16_t)vx, (int16_t)vy, (int16_t)vz};
            uint8_t out[RS41_FRAME];
            sim_rs41_encode((uint16_t)nb, serial, (uint16_t)week, (uint32_t)tow, ecef, vel, (uint8_t)sats, out);
            for(int i = 0; i < RS41_FRAME; i++) printf("%02x", out[i]);
            printf("\n");
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

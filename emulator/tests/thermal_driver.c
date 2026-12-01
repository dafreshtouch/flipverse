/*
 * Flipverse - emulator/tests/thermal_driver.c
 *
 * Expose a thermal_test.py la compensation BMP280 de l'app (src/bmp280.c), le modele du
 * capteur de l'emulateur (emulator/runtime/sim_bmp280.c) et le variometre (src/vario.c) :
 *   comp ADC_T ADC_P        ->  centiemes_de_degre t_fine pression_x256   (etalonnage de la fiche)
 *   inv CELSIUS PASCAL      ->  pression lue par l'app (Pa) et temperature (degres)
 *   alt PASCAL QNH_PA       ->  altitude (m)
 *   qnh PASCAL ALT          ->  QNH (Pa)
 *   kalman DT Z             ->  altitude et vitesse verticale filtrees (etat garde)
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include "sim.h"

// Le bus I2C n'est pas utilise ici
bool hw_i2c_read(uint8_t addr7, uint8_t reg, uint8_t* data, size_t len) {
    UNUSED(addr7);
    UNUSED(reg);
    UNUSED(data);
    UNUSED(len);
    return false;
}

bool hw_i2c_write(uint8_t addr7, uint8_t reg, uint8_t value) {
    UNUSED(addr7);
    UNUSED(reg);
    UNUSED(value);
    return false;
}

int main(void) {
    Bmp280Calib calib = {27504, 26435, -1000, 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000};
    Vario k = {0};
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        if(strcmp(cmd, "comp") == 0) {
            long t, p;
            if(scanf("%ld %ld", &t, &p) != 2) return 1;
            int32_t t_fine;
            int32_t c = bmp280_compensate_t(&calib, (int32_t)t, &t_fine);
            printf("%ld %ld %lu\n", (long)c, (long)t_fine, (unsigned long)bmp280_compensate_p(&calib, (int32_t)p, t_fine));
        } else if(strcmp(cmd, "inv") == 0) {
            double c, p;
            if(scanf("%lf %lf", &c, &p) != 2) return 1;
            int32_t adc_t = sim_bmp280_adc_t(c), t_fine;
            int32_t centi = bmp280_compensate_t(&calib, adc_t, &t_fine);
            int32_t adc_p = sim_bmp280_adc_p(p, t_fine);
            printf("%.3f %.2f\n", bmp280_compensate_p(&calib, adc_p, t_fine) / 256.0, centi / 100.0);
        } else if(strcmp(cmd, "alt") == 0) {
            float p, q;
            if(scanf("%f %f", &p, &q) != 2) return 1;
            printf("%.3f\n", (double)vario_altitude(p, q));
        } else if(strcmp(cmd, "qnh") == 0) {
            float p, a;
            if(scanf("%f %f", &p, &a) != 2) return 1;
            printf("%.2f\n", (double)vario_qnh_for(p, a));
        } else if(strcmp(cmd, "kalman") == 0) {
            float dt, z;
            if(scanf("%f %f", &dt, &z) != 2) return 1;
            vario_update(&k, z, dt);
            printf("%.4f %.4f\n", (double)k.h, (double)k.v);
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

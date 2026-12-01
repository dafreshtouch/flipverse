/*
 * Flipverse - emulator/tests/mendeleev_driver.c
 *
 * Expose src/elements.c (tableau periodique de Mendeleev) a mendeleev_test.py :
 *   element Z          ->  symbole masse famille groupe periode etat crochets en100 fusion ebullition
 *   cell Z             ->  ligne colonne, puis l'element trouve dans cette case
 *   molar Z N [Z N...] 0 ->  masse molaire
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

int main(void) {
    char cmd[16];
    while(scanf("%15s", cmd) == 1) {
        int z;
        if(strcmp(cmd, "element") == 0 && scanf("%d", &z) == 1) {
            const Element* e = chem_element((uint8_t)z);
            printf("%s %.5f %u %u %u %u %d %u %u %u\n", e->symbol, (double)e->mass, e->category, e->group, e->period,
                   e->state, e->bracket, e->en100, e->melt_k, e->boil_k);
        } else if(strcmp(cmd, "cell") == 0 && scanf("%d", &z) == 1) {
            uint8_t row, col;
            chem_position((uint8_t)z, &row, &col);
            printf("%u %u %u\n", row, col, chem_at(row, col));
        } else if(strcmp(cmd, "molar") == 0) {
            uint8_t zs[MOLAR_SLOTS] = {0}, ns[MOLAR_SLOTS] = {0};
            uint8_t count = 0;
            int n;
            while(scanf("%d", &z) == 1 && z) {
                if(scanf("%d", &n) != 1) return 1;
                if(count < MOLAR_SLOTS) {
                    zs[count] = (uint8_t)z;
                    ns[count++] = (uint8_t)n;
                }
            }
            printf("%.4f\n", (double)chem_molar_mass(zs, ns, count));
        } else {
            return 1;
        }
        fflush(stdout);
    }
    return 0;
}

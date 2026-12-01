/*
 * Flipverse - src/elements.c
 * Utilise par : Mendeleev (et emulator/tests/mendeleev_test.py)
 *
 * Le tableau periodique, sans affichage : donnees des 118 elements (elements.inc, genere par
 * tools/gen_elements.py), place de chaque element dans le tableau de 18 colonnes (lanthanides
 * et actinides sur deux lignes a part, du lanthane au lutecium et de l'actinium au lawrencium)
 * et masse molaire d'une formule.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

const Element chem_elements[118] = {
#include "elements.inc"
};

const Element* chem_element(uint8_t z) {
    if(z < 1 || z > 118) z = 1;
    return &chem_elements[z - 1];
}

void chem_position(uint8_t z, uint8_t* row, uint8_t* col) {
    const Element* e = chem_element(z);
    if(z >= 57 && z <= 71) {
        *row = 7;
        *col = (uint8_t)(2 + z - 57);
    } else if(z >= 89 && z <= 103) {
        *row = 8;
        *col = (uint8_t)(2 + z - 89);
    } else {
        *row = (uint8_t)(e->period - 1);
        *col = (uint8_t)(e->group - 1);
    }
}

uint8_t chem_at(uint8_t row, uint8_t col) {
    for(uint8_t z = 1; z <= 118; z++) {
        uint8_t r, c;
        chem_position(z, &r, &c);
        if(r == row && c == col) return z;
    }
    return 0;
}

float chem_molar_mass(const uint8_t* z, const uint8_t* n, uint8_t count) {
    float m = 0.0f;
    for(uint8_t i = 0; i < count; i++) {
        if(z[i] >= 1 && z[i] <= 118) m += chem_elements[z[i] - 1].mass * (float)n[i];
    }
    return m;
}

const char* chem_category_name(uint8_t category) {
    static const char* const names[] = {
        "Nonmetal", "Noble gas", "Alkali metal", "Alkaline earth metal", "Metalloid",
        "Halogen", "Post-transition metal", "Transition metal", "Lanthanide", "Actinide",
    };
    return category < COUNT_OF(names) ? names[category] : "";
}

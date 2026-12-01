#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Writes src/elements.inc, the periodic table of Mendeleev, from the `mendeleev` package.

    pip install mendeleev
    python3 tools/gen_elements.py

Data: atomic weights (IUPAC), Pauling electronegativity, melting and boiling points,
density, year of discovery and electron configuration, as given by mendeleev. A few
values are set here (see FIXES). The output is committed: the build does not need the package.
"""

import math
import pathlib
import re

from mendeleev.fetch import fetch_table

ROOT = pathlib.Path(__file__).resolve().parent.parent
ROOM_K = 293.15

# series_id de mendeleev -> ChemCategory de src/app.h
CATEGORY = {1: "ChemNonmetal", 2: "ChemNoble", 3: "ChemAlkali", 4: "ChemAlkaline", 5: "ChemMetalloid",
            6: "ChemHalogen", 7: "ChemPostTransition", 8: "ChemTransition", 9: "ChemLanthanide",
            10: "ChemActinide"}
# Annees de decouverte absentes de mendeleev (les autres absentes : connus depuis l'Antiquite)
YEARS = {30: 1746, 33: 1250, 83: 1753}
# Elements sans isotope stable mais avec une masse atomique standard (IUPAC) : Th, Pa, U
STANDARD_WEIGHT = {90, 91, 92}

HEADER = """/*
 * Flipverse - src/elements.inc
 * Utilise par : Mendeleev (inclus par src/elements.c)
 *
 * Les 118 elements : symbole, nom, masse molaire, famille, groupe, periode, etat a 20 C,
 * masse entre crochets, sublimation, electronegativite x 100, fusion et ebullition (K),
 * masse volumique (g/cm3, g/L pour les gaz), annee de decouverte, configuration electronique.
 * Genere par tools/gen_elements.py a partir du paquet Python mendeleev : ne pas modifier a la main.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */
"""


def cfloat(x):
    """Constante float du C : toujours avec un point ou un exposant."""
    text = "%.6g" % x
    if "." not in text and "e" not in text:
        text += ".0"
    return text + "f"


def num(x):
    return x is not None and not (isinstance(x, float) and math.isnan(x))


def main():
    elements = fetch_table("elements").set_index("atomic_number")
    phases = fetch_table("phasetransitions")
    rows = []
    for z in range(1, 119):
        e = elements.loc[z]
        melt = boil = None
        sublimes = False
        for p in phases[phases.atomic_number == z].itertuples():
            if melt is None and num(p.melting_point):
                melt = p.melting_point
            if boil is None and num(p.boiling_point):
                boil = p.boiling_point
                sublimes = p.is_sublimation_point == 1 or p.is_sublimation_point is True
            if melt is not None or boil is not None:
                break
        if sublimes:
            melt = None
        if melt is not None and melt > ROOM_K or (sublimes and boil > ROOM_K):
            state = 0
        elif melt is not None and boil is not None and boil > ROOM_K:
            state = 1
        elif boil is not None and boil <= ROOM_K:
            state = 2
        else:
            state = 3
        category = CATEGORY.get(int(e.series_id), "ChemTransition")
        if 57 <= z <= 71:
            category = "ChemLanthanide"
        if 89 <= z <= 103:
            category = "ChemActinide"
        group = 0 if (58 <= z <= 71 or 90 <= z <= 103) else int(e.group_id)
        density = float(e.density) if num(e.density) else 0.0
        if state == 2:
            density *= 1000.0  # g/L
        year = YEARS.get(z, int(e.discovery_year) if num(e.discovery_year) else 0)
        bracket = bool(e.is_radioactive) and z not in STANDARD_WEIGHT
        en = int(round(e.en_pauling * 100)) if num(e.en_pauling) else 0
        config = str(e.electronic_configuration).replace("  ", " ").strip()
        config = re.sub(r"(\d[spdf])(?=\s|$)", r"\g<1>1", config)  # "2s" -> "2s1"
        rows.append('    {"%s", "%s", %s, %s, %d, %d, %d, %s, %s, %d, %d, %d, %s, %d, "%s"},' % (
            e.symbol, e["name"], cfloat(e.atomic_weight), category, group, int(e.period), state,
            "true" if bracket else "false", "true" if sublimes else "false", en,
            int(round(melt)) if melt else 0, int(round(boil)) if boil else 0, cfloat(density), year, config))
    (ROOT / "src" / "elements.inc").write_text(HEADER + "\n".join(rows) + "\n")
    print("src/elements.inc: 118 elements")


if __name__ == "__main__":
    main()

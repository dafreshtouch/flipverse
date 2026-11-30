#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Genere src/stars.inc : les 57 etoiles de navigation de l'almanach nautique et Polaris.

Coordonnees J2000 et magnitudes tirees de PyEphem (pip install ephem) ; la constellation
vient de ephem.constellation(). Sextant precesse ces coordonnees a la date.

Usage : python3 tools/gen_stars.py
"""
import math
import pathlib

import ephem

ROOT = pathlib.Path(__file__).resolve().parent.parent
# Nom PyEphem -> nom affiche (12 caracteres au plus pour l'ecran du Flipper)
STARS = {
    "Acamar": None, "Achernar": None, "Acrux": None, "Adhara": None, "Aldebaran": None, "Alioth": None,
    "Alkaid": None, "Alnair": None, "Alnilam": None, "Alphard": None, "Alphecca": None, "Alpheratz": None,
    "Altair": None, "Ankaa": None, "Antares": None, "Arcturus": None, "Atria": None, "Avior": None,
    "Bellatrix": None, "Betelgeuse": None, "Canopus": None, "Capella": None, "Deneb": None,
    "Denebola": None, "Diphda": None, "Dubhe": None, "Elnath": None, "Eltanin": None, "Enif": None,
    "Fomalhaut": None, "Gacrux": None, "Gienah Corvi": "Gienah", "Hadar": None, "Hamal": None,
    "Kaus Australis": "Kaus Austr.", "Kochab": None, "Markab": None, "Menkar": None, "Menkent": None,
    "Miaplacidus": None, "Mirfak": None, "Nunki": None, "Peacock": None, "Pollux": None, "Procyon": None,
    "Rasalhague": None, "Regulus": None, "Rigel": None, "Rigil Kentaurus": "Rigil Kent.", "Sabik": None,
    "Schedar": None, "Shaula": None, "Sirius": None, "Spica": None, "Suhail": None, "Vega": None,
    "Zubenelgenubi": "Zubenelg.", "Polaris": None,
}

HEADER = """/*
 * Flipverse - src/stars.inc
 * Utilise par : Sextant (inclus par src/sextant.c)
 *
 * Les 57 etoiles de navigation de l'almanach nautique et Polaris : nom, constellation,
 * ascension droite et declinaison J2000 (degres), magnitude x 10.
 * Genere par tools/gen_stars.py a partir de PyEphem : ne pas modifier a la main.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */"""


def main():
    lines = [HEADER]
    rows = []
    for name, shown in STARS.items():
        star = ephem.star(name)
        star.compute("2026/1/1")
        const = ephem.constellation((star._ra, star._dec))[0]
        rows.append((float(star.mag), shown or name, const, math.degrees(star._ra), math.degrees(star._dec)))
    for mag, shown, const, ra, dec in sorted(rows):  # les plus brillantes d'abord
        lines.append(f'    {{"{shown}", "{const}", {ra:.4f}f, {dec:.4f}f, {round(mag * 10)}}},')
    (ROOT / "src" / "stars.inc").write_text("\n".join(lines) + "\n")
    print(f"{len(rows)} etoiles ecrites dans src/stars.inc")


if __name__ == "__main__":
    main()

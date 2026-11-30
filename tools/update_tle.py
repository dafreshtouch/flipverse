#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Met a jour les elements orbitaux (TLE) des satellites suivis par FW Space & Clock.

Telecharge les TLE sur CelesTrak, verifie leur somme de controle, puis ecrit :
  - data/tle.txt       : a deposer dans SD Card/apps_data/flippywood/ (mise a jour sans reinstaller)
  - src/tle_builtin.inc : les TLE compiles dans l'app (utilises s'il n'y a pas de tle.txt)

Usage : python3 tools/update_tle.py            (telecharge)
        python3 tools/update_tle.py fichier    (lit un fichier TLE local, pour les tests)
"""
import pathlib
import sys
import urllib.request

SATELLITES = [(25544, "ISS (ZARYA)"), (48274, "CSS (TIANHE)"), (20580, "HST")]
URL = "https://celestrak.org/NORAD/elements/gp.php?CATNR={}&FORMAT=TLE"
ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADER = [
    "/*",
    " * Flippywood - src/tle_builtin.inc",
    " * Utilise par : FW Space & Clock (inclus par src/space.c)",
    " *",
    " * Elements orbitaux integres a l'app, utilises s'il n'y a pas de tle.txt sur la carte SD.",
    " * Genere par tools/update_tle.py : ne pas modifier a la main.",
    " *",
    " * SPDX-FileCopyrightText: 2026 dafreshtouch",
    " * SPDX-License-Identifier: MIT",
    " */",
]


def checksum_ok(line):
    total = sum(int(c) if c.isdigit() else (1 if c == "-" else 0) for c in line[:68])
    return len(line) >= 69 and line[68].isdigit() and total % 10 == int(line[68])


def parse(text):
    """Renvoie {numero de catalogue: (ligne 1, ligne 2)} pour les TLE valides du texte."""
    found = {}
    lines = [l.rstrip() for l in text.splitlines() if l.strip()]
    for a, b in zip(lines, lines[1:]):
        if a.startswith("1 ") and b.startswith("2 ") and checksum_ok(a) and checksum_ok(b):
            if a[2:7] == b[2:7]:
                found[int(a[2:7])] = (a[:69], b[:69])
    return found


def main():
    if len(sys.argv) > 1:
        found = parse(pathlib.Path(sys.argv[1]).read_text())
    else:
        found = {}
        for catnr, _ in SATELLITES:
            request = urllib.request.Request(URL.format(catnr), headers={"User-Agent": "flippywood-tle-updater"})
            with urllib.request.urlopen(request, timeout=30) as response:
                found.update(parse(response.read().decode("ascii", "replace")))

    missing = [name for catnr, name in SATELLITES if catnr not in found]
    if missing:
        sys.exit("TLE manquant ou invalide pour : " + ", ".join(missing) + " (rien n'a ete modifie)")

    txt, inc = [], HEADER[:]
    for catnr, name in SATELLITES:
        l1, l2 = found[catnr]
        txt += [name, l1, l2]
        inc += ['    {"%s",' % name, '     "%s",' % l1, '     "%s"},' % l2]
    (ROOT / "data").mkdir(exist_ok=True)
    (ROOT / "data" / "tle.txt").write_text("\n".join(txt) + "\n")
    (ROOT / "src" / "tle_builtin.inc").write_text("\n".join(inc) + "\n")
    epoch = found[SATELLITES[0][0]][0][18:32]
    print("TLE mis a jour, epoque ISS : 20%s jour %s" % (epoch[:2], epoch[2:]))


if __name__ == "__main__":
    main()

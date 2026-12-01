#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Met a jour les elements orbitaux (TLE) des satellites suivis par Space Shuttle et Uplink.

Telecharge les TLE, verifie leur somme de controle, puis ecrit :
  - data/tle.txt, src/tle_builtin.inc        : Space Shuttle (ISS, station chinoise, Hubble), CelesTrak
  - data/tle_ham.txt, src/tle_ham.inc        : Uplink (satellites radioamateurs), fichier "nasabare"
                                               d'AMSAT, ou le groupe "amateur" de CelesTrak
Les .txt se deposent dans SD Card/apps_data/flipverse/ (mise a jour sans reinstaller), les .inc
sont compiles dans les apps.

Usage : python3 tools/update_tle.py                    (telecharge les deux groupes)
        python3 tools/update_tle.py --group ham        (un seul groupe : space ou ham)
        python3 tools/update_tle.py fichier            (Space Shuttle depuis un fichier local, pour les tests)
"""
import pathlib
import sys
import urllib.request

SATELLITES = [(25544, "ISS (ZARYA)"), (48274, "CSS (TIANHE)"), (20580, "HST")]
URL = "https://celestrak.org/NORAD/elements/gp.php?CATNR={}&FORMAT=TLE"
# Satellites d'Uplink : meme ordre que la table des frequences de src/uplink.c
HAM = [(25544, "ISS"), (27607, "SO-50"), (43017, "AO-91"), (43678, "PO-101"), (44909, "RS-44"), (7530, "AO-07"),
       (24278, "FO-29")]
HAM_URLS = ["https://www.amsat.org/tle/current/nasabare.txt",
            "https://celestrak.org/NORAD/elements/gp.php?GROUP=amateur&FORMAT=TLE"]
ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADER = [
    "/*",
    " * Flipverse - src/tle_builtin.inc",
    " * Utilise par : Space Shuttle (inclus par src/space.c)",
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


def fetch(url):
    request = urllib.request.Request(url, headers={"User-Agent": "flipverse-tle-updater"})
    with urllib.request.urlopen(request, timeout=30) as response:
        return response.read().decode("ascii", "replace")


def write(sats, found, txt_name, inc_name, used_by):
    txt, inc = [], [line.replace("Space Shuttle (inclus par src/space.c)", used_by).replace("tle_builtin.inc", inc_name)
                    .replace("de tle.txt sur", "de %s sur" % txt_name) for line in HEADER]
    for catnr, name in sats:
        l1, l2 = found[catnr]
        txt += [name, l1, l2]
        inc += ['    {"%s",' % name, '     "%s",' % l1, '     "%s"},' % l2]
    (ROOT / "data").mkdir(exist_ok=True)
    (ROOT / "data" / txt_name).write_text("\n".join(txt) + "\n")
    (ROOT / "src" / inc_name).write_text("\n".join(inc) + "\n")


def update_space(path=None):
    if path:
        found = parse(pathlib.Path(path).read_text())
    else:
        found = {}
        for catnr, _ in SATELLITES:
            found.update(parse(fetch(URL.format(catnr))))
    missing = [name for catnr, name in SATELLITES if catnr not in found]
    if missing:
        print("Space Shuttle : TLE manquant ou invalide pour " + ", ".join(missing) + " (rien n'a ete modifie)")
        return False
    write(SATELLITES, found, "tle.txt", "tle_builtin.inc", "Space Shuttle (inclus par src/space.c)")
    epoch = found[SATELLITES[0][0]][0][18:32]
    print("TLE de Space Shuttle mis a jour, epoque ISS : 20%s jour %s" % (epoch[:2], epoch[2:]))
    return True


def update_ham():
    found = {}
    for url in HAM_URLS:
        try:
            found = parse(fetch(url))
        except OSError as error:
            print("Uplink : %s injoignable (%s)" % (url, error))
            continue
        if all(catnr in found for catnr, _ in HAM):
            break
    missing = [name for catnr, name in HAM if catnr not in found]
    if missing:
        print("Uplink : TLE manquant ou invalide pour " + ", ".join(missing) + " (rien n'a ete modifie)")
        return False
    write(HAM, found, "tle_ham.txt", "tle_ham.inc", "Uplink (inclus par src/uplink.c)")
    print("TLE d'Uplink mis a jour : %d satellites" % len(HAM))
    return True


def main():
    args = sys.argv[1:]
    group = "all"
    if args[:1] == ["--group"]:
        group = args[1]
        args = args[2:]
    ok = True
    if group in ("all", "space"):
        try:
            ok &= update_space(args[0] if args else None)
        except OSError as error:
            print("Space Shuttle : CelesTrak injoignable (%s)" % error)
            ok = False
    if group in ("all", "ham") and not args:
        ok &= update_ham()
    if not ok:
        sys.exit(1)


if __name__ == "__main__":
    main()

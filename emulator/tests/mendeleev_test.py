#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks src/elements.c, the periodic table of Mendeleev: every element has its own cell and
is found back from it, the layout follows the periods and groups, a few well-known elements
have the expected data, and molar masses of common compounds match the published values.
Run by `python3 emulator/build.py --test`, or alone: python3 emulator/tests/mendeleev_test.py
"""

import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]

# Molar masses (g/mol) from the IUPAC standard atomic weights, as printed in handbooks
COMPOUNDS = [
    ("H2O", [(1, 2), (8, 1)], 18.015), ("CO2", [(6, 1), (8, 2)], 44.009), ("NaCl", [(11, 1), (17, 1)], 58.443),
    ("C6H12O6", [(6, 6), (1, 12), (8, 6)], 180.156), ("H2SO4", [(1, 2), (16, 1), (8, 4)], 98.072),
    ("C8H10N4O2", [(6, 8), (1, 10), (7, 4), (8, 2)], 194.194), ("CaCO3", [(20, 1), (6, 1), (8, 3)], 100.086),
    ("Fe2O3", [(26, 2), (8, 3)], 159.687), ("C2H6O", [(6, 2), (1, 6), (8, 1)], 46.069),
    ("NH3", [(7, 1), (1, 3)], 17.031), ("UF6", [(92, 1), (9, 6)], 352.019),
]
# symbol, state at 20 C (0 solid, 1 liquid, 2 gas), group, period
KNOWN = {1: ("H", 2, 1, 1), 2: ("He", 2, 18, 1), 6: ("C", 0, 14, 2), 26: ("Fe", 0, 8, 4), 35: ("Br", 1, 17, 4),
         55: ("Cs", 0, 1, 6), 80: ("Hg", 1, 12, 6), 79: ("Au", 0, 11, 6), 86: ("Rn", 2, 18, 6),
         118: ("Og", 3, 18, 7)}


def main():
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "mendeleev_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src",
               "-o", exe, ROOT / "emulator" / "tests" / "mendeleev_driver.c", ROOT / "src" / "elements.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        def ask(line):
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
            return proc.stdout.readline().split()

        failures = []
        cells = {}
        for z in range(1, 119):
            row, col, back = (int(x) for x in ask("cell %d" % z))
            if back != z or (row, col) in cells or col > 17 or row > 8:
                failures.append("element %d: cell %d,%d gives %d" % (z, row, col, back))
            cells[(row, col)] = z
            sym, mass, cat, group, period, state, bracket, en, melt, boil = ask("element %d" % z)
            if not (0 < float(mass) < 300) or int(period) != (row + 1 if row < 7 else (6 if row == 7 else 7)):
                failures.append("element %d %s: mass %s period %s" % (z, sym, mass, period))
            if z in KNOWN:
                want = KNOWN[z]
                if (sym, int(state), int(group), int(period)) != want:
                    failures.append("element %d: %s state %s group %s period %s, want %s" % (z, sym, state, group, period, want))
        # Masses decroissantes seulement aux inversions connues (Ar-K, Co-Ni, Te-I, Th-Pa, U-Np, Pu-Am)
        masses = [float(ask("element %d" % z)[1]) for z in range(1, 119)]
        inversions = [z + 1 for z in range(1, 118) if masses[z] < masses[z - 1]]
        if not set(inversions) <= {19, 28, 53, 91, 93, 95, 105, 108, 110, 112, 115, 117, 118}:
            failures.append("unexpected mass inversions at Z = %s" % inversions)
        for name, parts, want in COMPOUNDS:
            got = float(ask("molar " + " ".join("%d %d" % p for p in parts) + " 0")[0])
            if abs(got - want) > 0.011:
                failures.append("%s: %.3f g/mol, published %.3f" % (name, got, want))
        proc.stdin.close()
        proc.wait()

    if failures:
        print("mendeleev FAILED")
        for f in failures:
            print("        " + f)
        sys.exit(1)
    print("mendeleev 118 cells, element data, %d molar masses: ok" % len(COMPOUNDS))


if __name__ == "__main__":
    main()

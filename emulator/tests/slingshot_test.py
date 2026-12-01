#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks the levels of Slingshot (src/sling.c): every level can be won without boosts, and its
par (the fuel for three stars) is the least launch power that wins, found by trying every
angle and power, and launch times for the levels with moving planets. Run by
`python3 emulator/build.py --test`, or alone: python3 emulator/tests/slingshot_test.py
"""

import pathlib
import re
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


def main():
    pars = [int(m.group(1)) for m in re.finditer(r'\}, \d+, (\d+), \d+\},', (ROOT / "src" / "sling.c").read_text())]
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "slingshot_driver"
        cmd = ["gcc", "-std=gnu17", "-O2", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src", "-o", exe,
               ROOT / "emulator" / "tests" / "slingshot_driver.c", ROOT / "src" / "sling.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        out = subprocess.run([str(exe)], input="".join("solve %d\n" % i for i in range(len(pars))), capture_output=True,
                             text=True, check=True).stdout.split("\n")
        for i, par in enumerate(pars):
            best, wins, angle, delay = (int(x) for x in out[i].split())
            if not best:
                failures.append("level %d cannot be won" % (i + 1))
            elif best != par:
                failures.append("level %d: par is %d, least winning power %d (angle %d, at tick %d)" % (i + 1, par, best, angle, delay))
    if len(pars) != 12:
        failures.append("%d levels found in sling.c" % len(pars))
    if failures:
        print("sling   FAILED")
        for f in failures:
            print("        " + f)
        sys.exit(1)
    print("sling   %d levels won by the solver, pars right: ok" % len(pars))


if __name__ == "__main__":
    main()

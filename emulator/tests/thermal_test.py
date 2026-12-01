#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks Thermal's pressure chain: the BMP280 compensation of the app (src/bmp280.c) on the
example of the Bosch datasheet, the round trip through the emulator's sensor model (raw values
found by bisection, then compensated by the app) from 300 to 1100 hPa, the standard atmosphere
altitude and its QNH inverse, and the Kalman filter of the variometer (lag and noise on a
simulated climb). Run by `python3 emulator/build.py --test`, or alone:
python3 emulator/tests/thermal_test.py
"""

import math
import pathlib
import random
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]


def main():
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "thermal_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src",
               "-I", ROOT / "emulator" / "runtime", "-o", exe, ROOT / "emulator" / "tests" / "thermal_driver.c",
               ROOT / "src" / "bmp280.c", ROOT / "src" / "vario.c", ROOT / "emulator" / "runtime" / "sim_bmp280.c",
               ROOT / "emulator" / "runtime" / "sim.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        def ask(line):
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
            return [float(x) for x in proc.stdout.readline().split()]

        # Exemple de la fiche technique Bosch (BST-BMP280-DS001, 8.2) : 25,08 C et 100653,27 Pa en
        # virgule flottante ; la version entiere 64 bits donne 25767233 / 256 = 100653,25 Pa
        t, t_fine, p = ask("comp 519888 415148")
        if (t, t_fine, p) != (2508, 128422, 25767233):
            failures.append("datasheet example: %.2f C, t_fine %d, %.2f Pa" % (t / 100, t_fine, p / 256))

        worst = 0.0
        for celsius in (-20.0, 0.0, 15.0, 25.0, 40.0):
            for pascal in range(30000, 110001, 2500):
                got, tc = ask("inv %f %f" % (celsius, pascal))
                worst = max(worst, abs(got - pascal))
                if abs(tc - celsius) > 0.011:
                    failures.append("temperature round trip %.2f -> %.2f" % (celsius, tc))
        if worst > 0.2:
            failures.append("pressure round trip off by %.3f Pa" % worst)

        for pascal, qnh in ((101325, 101325), (89876, 101325), (79501, 101325), (70000, 102000), (50000, 99000)):
            want = 44330.77 * (1 - (pascal / qnh) ** 0.190263)
            got = ask("alt %f %f" % (pascal, qnh))[0]
            if abs(got - want) > 0.05 + abs(want) * 2e-6:
                failures.append("altitude %d Pa, QNH %d: %.3f m, want %.3f" % (pascal, qnh, got, want))
            back = ask("qnh %f %f" % (pascal, want))[0]
            if abs(back - qnh) > 2.0:
                failures.append("QNH for %d Pa at %.1f m: %.1f, want %d" % (pascal, want, back, qnh))

        # Variometre : 20 s a 0, puis +2 m/s ; capteur bruite a 0,25 m
        rnd = random.Random(4)
        dt, h, vs = 0.05, 500.0, []
        lag = None
        for i in range(1200):
            climb = 2.0 if i >= 400 else 0.0
            h += climb * dt
            _, v = ask("kalman %f %f" % (dt, h + rnd.gauss(0, 0.25)))
            if i >= 400 and lag is None and v > 1.6:
                lag = (i - 400) * dt
            if i >= 800:
                vs.append(v)
        mean = sum(vs) / len(vs)
        sd = math.sqrt(sum((v - mean) ** 2 for v in vs) / len(vs))
        if lag is None or lag > 1.5 or abs(mean - 2.0) > 0.1 or sd > 0.2:
            failures.append("vario: 80%% of a step in %s s, mean %.2f m/s, noise %.2f m/s" % (lag, mean, sd))
        proc.stdin.close()
        proc.wait()

    if failures:
        print("thermal FAILED")
        for f in failures:
            print("        " + f)
        sys.exit(1)
    print("thermal datasheet example, round trip 300-1100 hPa (worst %.2f Pa), altitude, QNH, vario %.2f s, noise %.2f m/s: ok"
          % (worst, lag, sd))


if __name__ == "__main__":
    main()

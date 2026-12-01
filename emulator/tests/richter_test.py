#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks Richter's seismograph (src/seismo.c): the intensity of a peak ground acceleration falls
in the bands of the USGS ShakeMap scale (Wald et al. 1999); the STA/LTA detector stays quiet on
ten minutes of sensor noise, triggers within a second on a synthetic earthquake, ends the event
and measures its peak acceleration and frequency. Run by `python3 emulator/build.py --test`,
or alone: python3 emulator/tests/richter_test.py
"""

import math
import pathlib
import random
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
RATE = 100

# ShakeMap : acceleration maximale (% de g) -> intensite
BANDS = [(0.1, "I"), (0.8, "III"), (2.5, "IV"), (6.0, "V"), (13.0, "VI"), (25.0, "VII"), (50.0, "VIII"), (90.0, "IX"),
         (150.0, "X")]


def noise(rnd, seconds, sd=0.003, tilt=(0.05, -0.03)):
    gx, gy = tilt
    gz = math.sqrt(1 - gx * gx - gy * gy)
    return [(gx + rnd.gauss(0, sd), gy + rnd.gauss(0, sd), gz + rnd.gauss(0, sd)) for _ in range(int(seconds * RATE))]


def quake(rnd, pga, freq, seconds=20, sd=0.003):
    out = []
    for i in range(int(seconds * RATE)):
        t = i / RATE
        env = (t / 2.5) * math.exp(1 - t / 2.5)
        x = pga * env * math.sin(2 * math.pi * freq * t)
        y = 0.5 * pga * env * math.sin(2 * math.pi * freq * t + 1.0)
        out.append((0.05 + x + rnd.gauss(0, sd), -0.03 + y + rnd.gauss(0, sd), 0.998 + rnd.gauss(0, sd)))
    return out


def main():
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "richter_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src", "-o", exe,
               ROOT / "emulator" / "tests" / "richter_driver.c", ROOT / "src" / "seismo.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        def ask(line):
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
            return proc.stdout.readline().split()

        def run(samples, threshold=4.0):
            proc.stdin.write("run %f %d\n" % (threshold, len(samples)))
            proc.stdin.write("".join("%.6f %.6f %.6f\n" % s for s in samples))
            proc.stdin.flush()
            return [int(x) for x in proc.stdout.readline().split()]

        for pct, roman in BANDS:
            got = ask("mmi %f" % (pct / 100))[1]
            if got != roman:
                failures.append("PGA %.1f%% g: intensity %s, ShakeMap %s" % (pct, got, roman))

        rnd = random.Random(7)
        quiet = run(noise(rnd, 600))
        if quiet[0] != 0:
            failures.append("%d false triggers in 10 minutes of noise" % quiet[0])

        ask("reset")
        before = noise(rnd, 60)
        result = run(before + quake(rnd, 0.05, 2.5) + noise(rnd, 30))
        triggers, first = result[0], result[1]
        delay = (first - len(before)) / RATE if first >= 0 else None
        if triggers != 1 or delay is None or not 0 <= delay <= 1.0:
            failures.append("quake: %d triggers, first after %s s" % (triggers, delay))
        if len(result) >= 6:
            duration, pga_mg, freq10, mmi10 = result[2:6]
            # Pic horizontal theorique : enveloppe 1 au maximum, axes X et Y/2 dephases
            if not 45 <= pga_mg <= 62 or not 20 <= freq10 <= 30 or not 5 <= duration <= 40:
                failures.append("quake measured %d mg, %.1f Hz, %d s" % (pga_mg, freq10 / 10, duration))
        else:
            failures.append("the quake never ended")
        proc.stdin.close()
        proc.wait()

    if failures:
        print("richter FAILED")
        for f in failures:
            print("        " + f)
        sys.exit(1)
    print("richter ShakeMap intensities, 10 min of noise without trigger, quake caught in %.2f s: ok" % delay)


if __name__ == "__main__":
    main()

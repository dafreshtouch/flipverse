#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks src/rocket.c, the flight simulator of Liftoff: each thrust curve of src/motors.inc
delivers the certified total impulse, and the apogee of many rockets matches an independent
double-precision Runge-Kutta integration written here (same model: vertical flight, mass
falling with the burnt propellant, quadratic drag in the standard atmosphere). Also the
ejection delay choice and the parachute formula. Run by `python3 emulator/build.py --test`,
or alone: python3 emulator/tests/liftoff_test.py
"""

import math
import pathlib
import random
import re
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
G0 = 9.80665


def motors():
    out = []
    for line in (ROOT / "src" / "motors.inc").read_text().splitlines():
        m = re.match(r'\s*\{"([^"]+)", "([^"]+)", (\d+), ([\d.]+)f, ([\d.]+)f, ([\d.]+)f, ([\d.]+)f, ([\d.]+)f, "([^"]*)", ([\d.]+)f, \{([^}]*)\}\},', line)
        if m:
            curve = [int(x) / 10.0 for x in m.group(11).split(",")]
            out.append({"name": m.group(1), "impulse": float(m.group(4)), "total_g": float(m.group(7)),
                        "prop_g": float(m.group(8)), "delays": m.group(9), "span": float(m.group(10)), "curve": curve})
    return out


def thrust(m, t):
    if t < 0 or t >= m["span"]:
        return 0.0
    pos = t / m["span"] * (len(m["curve"]) - 1)
    i = min(int(pos), len(m["curve"]) - 2)
    f = pos - i
    return m["curve"][i] * (1 - f) + m["curve"][i + 1] * f


def density(h):
    h = max(h, 0.0)
    t = 288.15 - 0.0065 * h
    p = 101325 * (t / 288.15) ** 5.255877
    return p / (287.05287 * t)


def reference_apogee(m, dry_g, diam_mm, cd):
    area = math.pi * (diam_mm / 1000) ** 2 / 4
    dt = 0.001
    burnt = 0.0

    def acc(t, h, v, burnt):
        mass = (dry_g + m["total_g"] - m["prop_g"] * min(burnt / m["impulse"], 1.0)) / 1000
        a = (thrust(m, t) - 0.5 * density(h) * cd * area * v * abs(v)) / mass - G0
        return 0.0 if h <= 0 and v <= 0 and a < 0 else a

    t = h = v = 0.0
    while t < 60:
        k1v = acc(t, h, v, burnt)
        k1h = v
        k2v = acc(t + dt / 2, h + k1h * dt / 2, v + k1v * dt / 2, burnt + thrust(m, t) * dt / 2)
        k2h = v + k1v * dt / 2
        k3v = acc(t + dt / 2, h + k2h * dt / 2, v + k2v * dt / 2, burnt + thrust(m, t) * dt / 2)
        k3h = v + k2v * dt / 2
        k4v = acc(t + dt, h + k3h * dt, v + k3v * dt, burnt + thrust(m, t + dt / 2) * dt)
        k4h = v + k3v * dt
        burnt += (thrust(m, t) + thrust(m, t + dt)) / 2 * dt
        nh = h + (k1h + 2 * k2h + 2 * k3h + k4h) * dt / 6
        nv = v + (k1v + 2 * k2v + 2 * k3v + k4v) * dt / 6
        t += dt
        if nh < 0:
            nh, nv = 0.0, 0.0
        if t > 0.05 and nv <= 0 < v:
            return max(nh, h), t
        h, v = nh, nv
    return None, None


def main():
    table = motors()
    failures = []
    for m in table:
        dt = m["span"] / (len(m["curve"]) - 1)
        impulse = sum((a + b) / 2 * dt for a, b in zip(m["curve"], m["curve"][1:]))
        if abs(impulse - m["impulse"]) / m["impulse"] > 0.02:
            failures.append("%s: curve gives %.2f Ns, certified %.2f" % (m["name"], impulse, m["impulse"]))

    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "liftoff_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src", "-o", exe,
               ROOT / "emulator" / "tests" / "liftoff_driver.c", ROOT / "src" / "rocket.c", ROOT / "src" / "aero.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        def ask(line):
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
            return [float(x) for x in proc.stdout.readline().split()]

        rnd = random.Random(3)
        worst = worst_t = 0.0
        flights = 0
        for i, m in enumerate(table):
            for _ in range(4):
                dry = rnd.uniform(15, 400) * (1 + m["impulse"] / 40)
                diam = rnd.choice([18, 25, 33, 41, 54])
                cd = rnd.uniform(0.4, 1.0)
                ok, apogee, t_apo, _, _, tw = ask("fly %d %f %f %f 1.0" % (i, dry, diam, cd))
                ref, ref_t = reference_apogee(m, dry, diam, cd)
                if ref is None or ref < 1.0:
                    if ok and apogee > 2.0:
                        failures.append("%s %.0f g: flies to %.1f m, reference stays on the pad" % (m["name"], dry, apogee))
                    continue
                flights += 1
                err = abs(apogee - ref) / ref
                worst = max(worst, err)
                worst_t = max(worst_t, abs(t_apo - ref_t))
                if err > 0.01 or abs(t_apo - ref_t) > 0.1:
                    failures.append("%s %.0f g %d mm Cd %.2f: apogee %.1f m at %.2f s, reference %.1f m at %.2f s"
                                    % (m["name"], dry, diam, cd, apogee, t_apo, ref, ref_t))
        c6 = [i for i, m in enumerate(table) if m["name"] == "C6"][0]
        if ask("delay %d 4.4" % c6)[0] != 5 or ask("delay %d 1.0" % c6)[0] != 3:
            failures.append("C6 delays: wrong choice")
        # Parachute de 1 kg a 4,5 m/s, Cd 0,75 : D = sqrt(8 m g / (pi rho Cd v^2))
        want = math.sqrt(8 * 1.0 * G0 / (math.pi * 1.225 * 0.75 * 4.5 ** 2))
        got = ask("chute 1000 4.5 0.75")[0]
        if abs(got - want) > 1e-3:
            failures.append("parachute %.4f m, want %.4f" % (got, want))
        proc.stdin.close()
        proc.wait()

    if failures:
        print("liftoff FAILED")
        for f in failures:
            print("        " + f)
        sys.exit(1)
    print("liftoff %d thrust curves, %d flights vs Runge-Kutta (worst %.2f%%, %.3f s), delays, parachute: ok"
          % (len(table), flights, worst * 100, worst_t))


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks src/aero.c, the formulas of Squawk: the standard atmosphere against the ICAO table
(Doc 7488), the wind triangle by adding the vectors back, the runway components, and the
pressure altitude, density altitude and true airspeed against an independent double-precision
version written here from the textbook formulas. Run by `python3 emulator/build.py --test`,
or alone: python3 emulator/tests/squawk_test.py
"""

import math
import pathlib
import random
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
FT = 0.3048

# ICAO standard atmosphere (Doc 7488) at pressure altitudes, as printed in the aviation tables:
# altitude ft -> temperature C, pressure hPa, density kg/m3. Pressure altitude is geopotential.
ISA_TABLE = [
    (0, 15.0, 1013.25, 1.2250), (5000, 5.09, 843.07, 1.0556), (10000, -4.81, 696.82, 0.9046),
    (20000, -24.62, 465.63, 0.6527), (30000, -44.44, 300.90, 0.4583), (36089, -56.5, 226.32, 0.3639),
    (40000, -56.5, 187.54, 0.3016), (60000, -56.5, 71.72, 0.1153),
]


def ref_pressure(alt_ft):
    h = alt_ft * FT
    if h < 11000:
        return 1013.25 * (1 - 0.0065 * h / 288.15) ** 5.255877
    return 226.3206 * math.exp(-9.80665 / (287.05287 * 216.65) * (h - 11000))


def ref_temp_k(alt_ft):
    h = alt_ft * FT
    return 288.15 - 0.0065 * h if h < 11000 else 216.65


def ref_pressure_alt(elev, qnh):
    return elev + (1 - (qnh / 1013.25) ** (1 / 5.255877)) * 288.15 / 0.0065 / FT


def ref_density_alt(pa, oat):
    rho = ref_pressure(pa) * 100 / (287.05287 * (oat + 273.15))
    # Altitude standard de meme masse volumique, par dichotomie
    lo, hi = -5000.0, 70000.0
    for _ in range(100):
        mid = (lo + hi) / 2
        if ref_pressure(mid) * 100 / (287.05287 * ref_temp_k(mid)) > rho:
            lo = mid
        else:
            hi = mid
    return lo


def ref_tas(cas, pa, oat):
    a0 = 661.4786
    qc = 1013.25 * ((1 + 0.2 * (cas / a0) ** 2) ** 3.5 - 1)
    p = ref_pressure(pa)
    mach = math.sqrt(5 * ((qc / p + 1) ** (2 / 7) - 1))
    return mach * a0 * math.sqrt((oat + 273.15) / 288.15), mach


def main():
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "squawk_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src",
               "-o", exe, ROOT / "emulator" / "tests" / "squawk_driver.c", ROOT / "src" / "aero.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        def ask(line):
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
            return [float(x) for x in proc.stdout.readline().split()]

        failures = []
        for alt_ft, t, p, rho in ISA_TABLE:
            got_t, got_p, got_rho, _ = ask("isa %f" % alt_ft)
            if abs(got_t - t) > 0.02 or abs(got_p - p) / p > 2e-4 or abs(got_rho - rho) / rho > 5e-4:
                failures.append("ISA %d ft: %.2f C %.2f hPa %.5f, table %.2f %.2f %.5f" % (alt_ft, got_t, got_p, got_rho, t, p, rho))
        sound = ask("isa 0")[3]
        if abs(sound - 661.48) > 0.05:
            failures.append("speed of sound at sea level %.2f kt" % sound)

        rnd = random.Random(1)
        worst_wind = 0.0
        for _ in range(2000):
            tc, tas = rnd.uniform(0, 360), rnd.uniform(60, 450)
            wdir, wspd = rnd.uniform(0, 360), rnd.uniform(0, 0.8 * tas)
            ok, heading, gs, wca = ask("wind %f %f %f %f" % (tc, tas, wdir, wspd))
            # Vecteur air + vent (le vent souffle vers wdir + 180) = vecteur sol le long de la route
            ax, ay = tas * math.sin(math.radians(heading)), tas * math.cos(math.radians(heading))
            wx, wy = -wspd * math.sin(math.radians(wdir)), -wspd * math.cos(math.radians(wdir))
            gx, gy = gs * math.sin(math.radians(tc)), gs * math.cos(math.radians(tc))
            if not ok:
                cross = wspd * math.sin(math.radians(wdir - tc))
                along = math.sqrt(max(tas * tas - cross * cross, 0)) - wspd * math.cos(math.radians(wdir - tc))
                if abs(cross) < tas and along > 0.1:
                    failures.append("wind %s refused" % [tc, tas, wdir, wspd])
                continue
            worst_wind = max(worst_wind, math.hypot(ax + wx - gx, ay + wy - gy))
        if worst_wind > 0.05:
            failures.append("wind triangle: vectors miss by %.3f kt" % worst_wind)

        head, cross = ask("xw 250 220 15")
        if abs(head - 15 * math.cos(math.radians(30))) > 1e-3 or abs(cross + 7.5) > 1e-3:
            failures.append("runway 25, wind 220/15: head %.3f cross %.3f" % (head, cross))

        worst_pa = worst_da = worst_tas = worst_mach = 0.0
        for _ in range(500):
            elev, qnh = rnd.uniform(-500, 15000), rnd.uniform(950, 1050)
            pa = ask("pa %f %f" % (elev, qnh))[0]
            worst_pa = max(worst_pa, abs(pa - ref_pressure_alt(elev, qnh)))
            oat = (15 - 1.98 * pa / 1000) + rnd.uniform(-30, 30)
            da = ask("da %f %f" % (pa, oat))[0]
            worst_da = max(worst_da, abs(da - ref_density_alt(pa, oat)))
            cas, alt = rnd.uniform(50, 400), rnd.uniform(0, 41000)
            oat2 = ref_temp_k(alt) - 273.15 + rnd.uniform(-20, 20)
            tas, mach = ask("tas %f %f %f" % (cas, alt, oat2))
            ref, ref_mach = ref_tas(cas, alt, oat2)
            worst_tas = max(worst_tas, abs(tas - ref))
            worst_mach = max(worst_mach, abs(mach - ref_mach))
        if worst_pa > 2.0 or worst_da > 5.0 or worst_tas > 0.2 or worst_mach > 5e-4:
            failures.append("pressure alt %.2f ft, density alt %.2f ft, TAS %.3f kt, Mach %.5f" % (worst_pa, worst_da, worst_tas, worst_mach))
        # Au niveau de la mer en atmosphere standard, vitesse vraie = vitesse conventionnelle
        tas, _ = ask("tas 120 0 15")
        if abs(tas - 120) > 0.05:
            failures.append("TAS at sea level ISA: %.3f kt for 120 kt" % tas)
        proc.stdin.close()
        proc.wait()

    if failures:
        print("squawk  FAILED")
        for f in failures:
            print("        " + f)
        sys.exit(1)
    print("squawk  ISA table, 2000 wind triangles (worst %.3f kt), pressure/density altitude, TAS: ok" % worst_wind)


if __name__ == "__main__":
    main()

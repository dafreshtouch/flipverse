#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks src/celestial.c (the sky maths of Sextant) against PyEphem, a reference library:
star altitude and azimuth with precession, Sun position and equation of time, sidereal time,
Moon illumination, refraction. Run by `python3 emulator/build.py --test` when PyEphem is
installed (pip install ephem), or on its own:

    python3 emulator/tests/celestial_test.py

Exits with 1 and lists the cases outside tolerance.
"""

import calendar
import datetime
import math
import pathlib
import random
import subprocess
import sys
import tempfile

try:
    import ephem
except ImportError:
    print("celestial test skipped: PyEphem is not installed (pip install ephem)")
    sys.exit(0)

ROOT = pathlib.Path(__file__).resolve().parents[2]

# Tolerances : le Flipper calcule en float, sans nutation ni aberration (~20")
TOL_ALTAZ_DEG = 0.05
TOL_SUN_DEG = 0.02
TOL_EOT_MIN = 0.25
TOL_GMST_DEG = 0.01
TOL_MOON = 0.03
TOL_REFR_MIN = 0.6

NAV_STARS = [
    "Acamar", "Achernar", "Acrux", "Adhara", "Aldebaran", "Alioth", "Alkaid", "Alnair", "Alnilam",
    "Alphard", "Alphecca", "Alpheratz", "Altair", "Ankaa", "Antares", "Arcturus", "Atria", "Avior",
    "Bellatrix", "Betelgeuse", "Canopus", "Capella", "Deneb", "Denebola", "Diphda", "Dubhe", "Elnath",
    "Eltanin", "Enif", "Fomalhaut", "Gacrux", "Gienah Corvi", "Hadar", "Hamal", "Kaus Australis",
    "Kochab", "Markab", "Menkar", "Menkent", "Miaplacidus", "Mirfak", "Nunki", "Peacock", "Pollux",
    "Procyon", "Rasalhague", "Regulus", "Rigel", "Rigil Kentaurus", "Sabik", "Schedar", "Shaula",
    "Sirius", "Spica", "Suhail", "Vega", "Zubenelgenubi", "Polaris",
]
PLACES = [(50.85, 4.35), (51.23, 2.92), (-33.87, 151.21), (40.71, -74.01), (64.0, -21.9), (0.0, 0.0)]


def build_driver(tmp):
    exe = tmp / "celestial_driver"
    cmd = [
        "gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src",
        "-o", exe, ROOT / "emulator" / "tests" / "celestial_driver.c", ROOT / "src" / "celestial.c", "-lm",
    ]
    subprocess.run([str(c) for c in cmd], check=True)
    return exe


def run(exe, lines):
    out = subprocess.run([str(exe)], input="\n".join(lines) + "\n", capture_output=True, text=True, check=True)
    return [list(map(float, l.split())) for l in out.stdout.strip().splitlines()]


def unix(dt):
    return calendar.timegm(dt.timetuple())


def angle_diff(a, b):
    return (a - b + 180.0) % 360.0 - 180.0


def main():
    rng = random.Random(42)
    failures = []
    start = datetime.datetime(2026, 1, 1)
    times = [start + datetime.timedelta(days=rng.uniform(0, 365 * 8)) for _ in range(40)]
    times = [t.replace(microsecond=0) for t in times]

    with tempfile.TemporaryDirectory() as tmpdir:
        exe = build_driver(pathlib.Path(tmpdir))

        # Etoiles : hauteur et azimut
        cases, expected = [], []
        for t in times[:12]:
            for lat, lon in PLACES:
                obs = ephem.Observer()
                obs.lat, obs.lon, obs.date, obs.pressure, obs.elevation = str(lat), str(lon), t, 0, 0
                for name in NAV_STARS:
                    star = ephem.star(name)
                    star.compute(obs)
                    cases.append(f"star {unix(t)} {math.degrees(star._ra):.7f} {math.degrees(star._dec):.7f} {lat} {lon}")
                    expected.append((name, t, lat, lon, math.degrees(star.alt), math.degrees(star.az)))
        for (name, t, lat, lon, alt, az), (calt, caz) in zip(expected, run(exe, cases)):
            daz = abs(angle_diff(caz, az)) * math.cos(math.radians(alt))
            if abs(calt - alt) > TOL_ALTAZ_DEG or (alt < 89 and daz > TOL_ALTAZ_DEG):
                failures.append(f"star {name} {t} ({lat},{lon}): alt {calt:.4f} vs {alt:.4f}, az {caz:.4f} vs {az:.4f}")
        worst = max(abs(c[0] - e[4]) for c, e in zip(run(exe, cases), expected))

        # Soleil, equation du temps, temps sideral, Lune
        sun_lines, gmst_lines, moon_lines = [], [], []
        for t in times:
            sun_lines.append(f"sun {unix(t)}")
            gmst_lines.append(f"gmst {unix(t)}")
            moon_lines.append(f"moon {unix(t)}")
        for t, (ra, dec, eot, dist) in zip(times, run(exe, sun_lines)):
            sun = ephem.Sun(t)
            if abs(angle_diff(ra, math.degrees(sun.ra))) > TOL_SUN_DEG or abs(dec - math.degrees(sun.dec)) > TOL_SUN_DEG:
                failures.append(f"sun {t}: ra {ra:.4f} vs {math.degrees(sun.ra):.4f}, dec {dec:.4f} vs {math.degrees(sun.dec):.4f}")
            if abs(dist - sun.earth_distance) > 0.0005:
                failures.append(f"sun distance {t}: {dist:.5f} vs {sun.earth_distance:.5f}")
            # Equation du temps : passage du Soleil au meridien de Greenwich
            obs = ephem.Observer()
            obs.lat, obs.lon, obs.pressure = "0", "0", 0
            obs.date = ephem.Date(t.replace(hour=0, minute=0, second=0))
            transit = obs.next_transit(ephem.Sun()).datetime()
            noon = transit.replace(hour=12, minute=0, second=0, microsecond=0)
            ref_eot = (noon - transit).total_seconds() / 60.0
            (_, _, eot_noon, _), = run(exe, [f"sun {unix(noon)}"])
            if abs(eot_noon - ref_eot) > TOL_EOT_MIN:
                failures.append(f"equation of time {noon.date()}: {eot_noon:.2f} vs {ref_eot:.2f} min")
        for t, (gmst,) in zip(times, run(exe, gmst_lines)):
            obs = ephem.Observer()
            obs.lon, obs.date = "0", t
            ref = math.degrees(obs.sidereal_time())
            if abs(angle_diff(gmst, ref)) > TOL_GMST_DEG:
                failures.append(f"gmst {t}: {gmst:.4f} vs {ref:.4f}")
        for t, (illum,) in zip(times, run(exe, moon_lines)):
            ref = ephem.Moon(t).moon_phase
            if abs(illum - ref) > TOL_MOON:
                failures.append(f"moon {t}: {illum:.3f} vs {ref:.3f}")

        # Refraction : Bennett contre PyEphem (1010 hPa, 10 degres C)
        refr_alts = [5, 10, 20, 30, 45, 60, 80]
        for alt, (refr,) in zip(refr_alts, run(exe, [f"refr {a}" for a in refr_alts])):
            obs = ephem.Observer()
            obs.lat, obs.lon, obs.date, obs.elevation = "0", "0", "2026/6/1", 0
            # Une etoile fictive a la hauteur vraie voulue, au meridien
            obs.pressure, obs.temp = 1010, 10
            body = ephem.FixedBody()
            body._ra = obs.sidereal_time()
            body._dec = math.radians(90 - alt)
            body._epoch = obs.date
            body.compute(obs)
            apparent = math.degrees(body.alt)
            obs.pressure = 0
            body.compute(obs)
            ref = (apparent - math.degrees(body.alt)) * 60.0
            if abs(refr - ref) > TOL_REFR_MIN:
                failures.append(f"refraction at {alt} deg: {refr:.2f}' vs {ref:.2f}'")

    for f in failures:
        print("FAIL", f)
    print(f"celestial {len(expected)} star positions (worst altitude error {worst * 60:.1f}'), "
          f"{len(times)} Sun, sidereal time and Moon dates: {'ok' if not failures else f'{len(failures)} FAILED'}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()

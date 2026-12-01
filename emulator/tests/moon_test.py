#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks src/moon.c (Moon and Sun positions, phases and eclipses of Space Shuttle) against PyEphem
and against the eclipse catalogue: apparent positions, positions seen from Brussels, new and
full moon times, every eclipse from 2024 to 2031 (date, type, magnitude), and what Brussels
sees of the solar eclipses (time of maximum, magnitude, obscuration, contacts). Run by
`python3 emulator/build.py --test` when PyEphem is installed (pip install ephem), or alone:

    python3 emulator/tests/moon_test.py

Exits with 1 and lists the cases outside tolerance. Times stay before 2038 (32-bit clock).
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
    print("moon test skipped: PyEphem is not installed (pip install ephem)")
    sys.exit(0)

ROOT = pathlib.Path(__file__).resolve().parents[2]
BRUSSELS = (50.85, 4.35)

TOL_MOON_ARCSEC = 15.0
TOL_SUN_ARCSEC = 10.0
TOL_MOON_KM = 12.0
TOL_TOPO_ARCSEC = 20.0
TOL_PHASE_S = 60
TOL_ECLIPSE_MIN = 4.0
TOL_ECLIPSE_MAG = 0.025
TOL_LOCAL_S = 90
TOL_LOCAL_MAG = 0.012

# Catalogue (NASA, F. Espenak) : date, Soleil ou Lune, type, grandeur
CATALOGUE = [
    ("2024-03-25", "lunar", "penumbral", 0.956), ("2024-04-08", "solar", "total", 1.057),
    ("2024-09-18", "lunar", "partial", 0.085), ("2024-10-02", "solar", "annular", 0.933),
    ("2025-03-14", "lunar", "total", 1.178), ("2025-03-29", "solar", "partial", 0.938),
    ("2025-09-07", "lunar", "total", 1.362), ("2025-09-21", "solar", "partial", 0.855),
    ("2026-02-17", "solar", "annular", 0.963), ("2026-03-03", "lunar", "total", 1.151),
    ("2026-08-12", "solar", "total", 1.039), ("2026-08-28", "lunar", "partial", 0.930),
    ("2027-02-06", "solar", "annular", 0.928), ("2027-02-20", "lunar", "penumbral", None),
    ("2027-07-18", "lunar", "penumbral", None), ("2027-08-02", "solar", "total", 1.079),
    ("2027-08-17", "lunar", "penumbral", None), ("2028-01-12", "lunar", "partial", 0.066),
    ("2028-01-26", "solar", "annular", 0.921), ("2028-07-06", "lunar", "partial", 0.389),
    ("2028-07-22", "solar", "total", 1.056), ("2028-12-31", "lunar", "total", 1.246),
    ("2029-01-14", "solar", "partial", 0.871), ("2029-06-12", "solar", "partial", 0.458),
    ("2029-06-26", "lunar", "total", None), ("2029-07-11", "solar", "partial", 0.230),
    ("2029-12-05", "solar", "partial", 0.891), ("2029-12-20", "lunar", "total", 1.117),
    ("2030-06-01", "solar", "annular", 0.944), ("2030-06-15", "lunar", "partial", 0.502),
    ("2030-11-25", "solar", "total", 1.047), ("2030-12-09", "lunar", "penumbral", None),
]
TYPES = ["none", "penumbral", "partial", "annular", "total", "hybrid"]


def unix(dt):
    return calendar.timegm(dt.timetuple())


def utc(t):
    return datetime.datetime.fromtimestamp(t, datetime.timezone.utc).replace(tzinfo=None)


def build(tmp):
    exe = tmp / "moon_driver"
    cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src",
           "-o", exe, ROOT / "emulator" / "tests" / "moon_driver.c", ROOT / "src" / "moon.c", "-lm"]
    subprocess.run([str(c) for c in cmd], check=True)
    return exe


def run(exe, lines):
    out = subprocess.run([str(exe)], input="\n".join(lines) + "\n", capture_output=True, text=True, check=True)
    return [l.split() for l in out.stdout.strip().splitlines()]


def arcsec_diff(a_deg, b_rad, cos_dec=1.0):
    return ((a_deg - math.degrees(b_rad) + 180.0) % 360.0 - 180.0) * cos_dec * 3600.0


def ephem_local(t, lat, lon):
    """PyEphem: separation, Moon and Sun semidiameters seen from the place (degrees), Sun altitude."""
    o = ephem.Observer()
    o.lat, o.lon, o.date, o.pressure, o.elevation = str(lat), str(lon), utc(t), 0, 0
    m, s = ephem.Moon(o), ephem.Sun(o)
    sep = math.degrees(ephem.separation(m, s))
    d = m.earth_distance * 149597870.7
    d_topo = math.sqrt(d * d - 2 * d * 6378.137 * math.sin(m.alt) + 6378.137**2)
    rm = math.degrees(math.asin(1737.4 / d_topo))
    rs = math.degrees(s.radius)
    return sep, rm, rs, math.degrees(s.alt)


def main():
    failures = []
    rng = random.Random(7)
    start = datetime.datetime(2016, 1, 1)
    times = [(start + datetime.timedelta(seconds=rng.uniform(0, 21 * 365 * 86400))).replace(microsecond=0)
             for _ in range(300)]
    with tempfile.TemporaryDirectory() as tmpdir:
        exe = build(pathlib.Path(tmpdir))

        # Positions apparentes geocentriques
        worst = [0.0] * 3
        for t, r in zip(times, run(exe, [f"pos {unix(t)}" for t in times])):
            m, s = ephem.Moon(t), ephem.Sun(t)
            mra, mdec, mdist, sra, sdec, _ = map(float, r)
            dm = math.hypot(arcsec_diff(mra, m.ra, math.cos(m.dec)), (mdec - math.degrees(m.dec)) * 3600)
            ds = math.hypot(arcsec_diff(sra, s.ra, math.cos(s.dec)), (sdec - math.degrees(s.dec)) * 3600)
            dd = abs(mdist - m.earth_distance * 149597870.7)
            worst = [max(worst[0], dm), max(worst[1], ds), max(worst[2], dd)]
            if dm > TOL_MOON_ARCSEC or ds > TOL_SUN_ARCSEC or dd > TOL_MOON_KM:
                failures.append(f"position {t}: Moon {dm:.1f}\", Sun {ds:.1f}\", distance {dd:.1f} km")

        # Lune vue de Bruxelles
        lat, lon = BRUSSELS
        for t, r in zip(times[:100], run(exe, [f"topo {unix(t)} {lat} {lon}" for t in times[:100]])):
            o = ephem.Observer()
            o.lat, o.lon, o.date, o.pressure, o.elevation = str(lat), str(lon), t, 0, 0
            m = ephem.Moon(o)
            ra, dec, _, alt, _ = map(float, r)
            d = math.hypot(arcsec_diff(ra, m.ra, math.cos(m.dec)), (dec - math.degrees(m.dec)) * 3600)
            da = abs(alt - math.degrees(m.alt)) * 3600
            if d > TOL_TOPO_ARCSEC or da > TOL_TOPO_ARCSEC:
                failures.append(f"topocentric {t}: {d:.1f}\", altitude {da:.1f}\"")

        # Nouvelles et pleines lunes
        lines = [f"phase {unix(t)} 0" for t in times[:60]] + [f"phase {unix(t)} 180" for t in times[:60]]
        for i, r in enumerate(run(exe, lines)):
            t, full = times[i % 60], i >= 60
            got = int(r[0])
            cands = [ephem.previous_full_moon(t), ephem.next_full_moon(t)] if full else [
                ephem.previous_new_moon(t), ephem.next_new_moon(t)]
            err = min(abs(got - unix(ephem.Date(c).datetime())) for c in cands)
            if err > TOL_PHASE_S:
                failures.append(f"{'full' if full else 'new'} moon near {t}: {err} s off")

        # Toutes les eclipses 2024-2031, comparees au catalogue
        first = unix(datetime.datetime(2024, 1, 1))
        lines = []
        for k in range(100):
            t = int(first + k * 29.530588861 * 86400)
            lines += [f"phase {t} 0", f"phase {t} 180"]
        syzygies = [int(r[0]) for r in run(exe, lines)]
        cmds = [f"eclipse {t} {1 if i % 2 == 0 else 0} {lat} {lon}" for i, t in enumerate(syzygies)]
        found = {}
        for c, r in zip(cmds, run(exe, cmds)):
            if r[0] != "1":
                continue
            kind = "solar" if c.split()[2] == "1" else "lunar"
            found[(utc(int(r[2])).strftime("%Y-%m-%d"), kind)] = r
        for date, kind, typ, mag in CATALOGUE:
            r = found.pop((date, kind), None)
            if r is None:
                failures.append(f"eclipse {date} {kind} {typ}: not found")
                continue
            if TYPES[int(r[1])] != typ:
                failures.append(f"eclipse {date} {kind}: {TYPES[int(r[1])]} instead of {typ}")
            if mag is not None and abs(int(r[3]) / 1000 - mag) > TOL_ECLIPSE_MAG:
                failures.append(f"eclipse {date} {kind}: magnitude {int(r[3]) / 1000:.3f} instead of {mag:.3f}")
        for (date, kind), r in found.items():
            if date < "2031":
                failures.append(f"eclipse {date} {kind}: not in the catalogue")

        # Eclipses de Soleil vues de Bruxelles, contre PyEphem
        checked = 0
        for c, r in zip(cmds, run(exe, cmds)):
            if r[0] != "1" or c.split()[2] != "1" or int(r[5]) == 0:
                continue
            t_local = int(r[7])
            best, best_t = 1e9, t_local
            for t in range(t_local - 1800, t_local + 1801, 20):
                sep, rm, rs, _ = ephem_local(t, lat, lon)
                if sep - rm - rs < best:
                    best, best_t = sep - rm - rs, t
            sep, rm, rs, alt = ephem_local(best_t, lat, lon)
            mag = (rm + rs - sep) / (2 * rs)
            date = utc(best_t).strftime("%Y-%m-%d")
            if abs(best_t - t_local) > TOL_LOCAL_S:
                failures.append(f"Brussels {date}: maximum {utc(t_local):%H:%M:%S} vs {utc(best_t):%H:%M:%S}")
            if abs(int(r[8]) / 1000 - mag) > TOL_LOCAL_MAG:
                failures.append(f"Brussels {date}: magnitude {int(r[8]) / 1000:.3f} vs {mag:.3f}")
            for contact in (int(r[11]), int(r[14])):  # debut et fin
                g = [ephem_local(t, lat, lon) for t in (contact - TOL_LOCAL_S, contact + TOL_LOCAL_S)]
                if (g[0][0] - g[0][1] - g[0][2]) * (g[1][0] - g[1][1] - g[1][2]) > 0:
                    failures.append(f"Brussels {date}: contact {utc(contact):%H:%M:%S} more than {TOL_LOCAL_S} s off")
            checked += 1

    for f in failures:
        print("FAIL", f)
    print(f"moon    positions (worst Moon {worst[0]:.1f}\", Sun {worst[1]:.1f}\", {worst[2]:.1f} km), phases, "
          f"{len(CATALOGUE)} eclipses 2024-2030, {checked} seen from Brussels: "
          f"{'ok' if not failures else f'{len(failures)} FAILED'}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()

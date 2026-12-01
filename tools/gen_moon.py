#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Generate src/moon_terms.inc: the periodic terms of the Moon and the Sun used by src/moon.c.

The arguments are those of the lunar theory as tabulated by J. Meeus (Astronomical Algorithms,
chapter 47: multiples of D, M, M', F, plus the Venus and Jupiter terms A1, A2, A3) and, for the
Sun, multiples of its mean anomaly with the Moon and nutation terms. Their amplitudes are fitted
by least squares to PyEphem, a reference library, over 2015-2045, which also folds in nutation
and aberration: the Flipper gets apparent positions of date directly.

    pip install ephem numpy
    python3 tools/gen_moon.py          # writes src/moon_terms.inc and prints the residuals

The Flipper evaluates the series in float after reducing the arguments in double.
"""

import math
import pathlib

import ephem
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "src" / "moon_terms.inc"
DELTA_T = 69.0  # TT - UT, secondes (2015-2030 : 68 a 70 s) ; moon.c ajoute la meme valeur
J2000 = 2451545.0

# Arguments de Meeus : D, M, M', F (tables 47.A et 47.B)
LON_ARGS = [
    (0, 0, 1, 0), (2, 0, -1, 0), (2, 0, 0, 0), (0, 0, 2, 0), (0, 1, 0, 0), (0, 0, 0, 2), (2, 0, -2, 0),
    (2, -1, -1, 0), (2, 0, 1, 0), (2, -1, 0, 0), (0, 1, -1, 0), (1, 0, 0, 0), (0, 1, 1, 0), (2, 0, 0, -2),
    (0, 0, 1, 2), (0, 0, 1, -2), (4, 0, -1, 0), (0, 0, 3, 0), (4, 0, -2, 0), (2, 1, -1, 0), (2, 1, 0, 0),
    (1, 0, -1, 0), (1, 1, 0, 0), (2, -1, 1, 0), (2, 0, 2, 0), (4, 0, 0, 0), (2, 0, -3, 0), (0, 1, -2, 0),
    (2, 0, -1, 2), (2, -1, -2, 0), (1, 0, 1, 0), (2, -2, 0, 0), (0, 1, 2, 0), (0, 2, 0, 0), (2, -2, -1, 0),
    (2, 0, 1, -2), (2, 0, 0, 2), (4, -1, -1, 0), (0, 0, 2, 2), (3, 0, -1, 0), (2, 1, 1, 0), (4, -1, -2, 0),
    (0, 2, -1, 0), (2, 2, -1, 0), (2, 1, -2, 0), (2, -1, 0, -2), (4, 0, 1, 0), (0, 0, 4, 0), (4, -1, 0, 0),
    (1, 0, -2, 0), (2, 1, 0, -2), (0, 0, 2, -2), (1, 1, 1, 0), (3, 0, -2, 0), (4, 0, -3, 0), (2, -1, 2, 0),
    (0, 2, 1, 0), (1, 1, -1, 0), (2, 0, 3, 0), (2, 0, -1, -2),
]
LAT_ARGS = [
    (0, 0, 0, 1), (0, 0, 1, 1), (0, 0, 1, -1), (2, 0, 0, -1), (2, 0, -1, 1), (2, 0, -1, -1), (2, 0, 0, 1),
    (0, 0, 2, 1), (2, 0, 1, -1), (0, 0, 2, -1), (2, -1, 0, -1), (2, 0, -2, -1), (2, 0, 1, 1), (2, 1, 0, -1),
    (2, -1, -1, 1), (2, -1, 0, 1), (2, -1, -1, -1), (0, 1, -1, -1), (4, 0, -1, -1), (0, 1, 0, 1), (0, 0, 0, 3),
    (0, 1, -1, 1), (1, 0, 0, 1), (0, 1, 1, 1), (0, 1, 1, -1), (0, 1, 0, -1), (1, 0, 0, -1), (0, 0, 3, 1),
    (4, 0, 0, -1), (4, 0, -1, 1), (0, 0, 1, -3), (4, 0, -2, 1), (2, 0, 0, -3), (2, 0, 2, -1), (2, -1, 1, -1),
    (2, 0, -2, 1), (0, 0, 3, -1), (2, 0, 2, 1), (2, 0, -3, -1), (2, 1, -1, 1), (2, 1, 0, 1), (4, 0, 0, 1),
    (2, -1, 1, 1), (2, -2, 0, -1), (0, 0, 1, 3), (2, 1, 1, -1), (1, 1, 0, -1), (1, 1, 0, 1), (0, 1, -2, -1),
    (2, 1, -1, -1), (1, 0, 1, 1), (2, -1, -2, -1), (0, 1, 2, 1), (4, 0, -2, -1), (4, -1, -1, -1), (1, 0, 1, -1),
    (4, 0, 1, -1), (1, 0, -1, -1), (4, -1, 0, -1), (2, -2, 0, 1),
]
# Termes additionnels : (nom, coefficients sur L', M', F, A1, A2, A3, Omega)
EXTRA_LON = [("A1", 0, 0, 0, 1, 0, 0, 0), ("L-F", 1, 0, -1, 0, 0, 0, 0), ("A2", 0, 0, 0, 0, 1, 0, 0),
             ("Om", 0, 0, 0, 0, 0, 0, 1), ("2Om", 0, 0, 0, 0, 0, 0, 2), ("2L", 2, 0, 0, 0, 0, 0, 0)]
EXTRA_LAT = [("L", 1, 0, 0, 0, 0, 0, 0), ("A3", 0, 0, 0, 0, 0, 1, 0), ("A1-F", 0, 0, -1, 1, 0, 0, 0),
             ("A1+F", 0, 0, 1, 1, 0, 0, 0), ("L-M'", 1, -1, 0, 0, 0, 0, 0), ("L+M'", 1, 1, 0, 0, 0, 0, 0)]
# Soleil : multiples de M, D (Lune), Omega, L0, et des longitudes moyennes de Venus, Jupiter et Mars
# moins celle de la Terre ; t = 1 : amplitude proportionnelle a T (excentricite qui diminue)
SUN_ARGS = [  # (nom, M, D, Om, L0, Venus, Jupiter, Mars, t)
    ("M", 1, 0, 0, 0, 0, 0, 0, 0), ("2M", 2, 0, 0, 0, 0, 0, 0, 0), ("3M", 3, 0, 0, 0, 0, 0, 0, 0),
    ("4M", 4, 0, 0, 0, 0, 0, 0, 0), ("T M", 1, 0, 0, 0, 0, 0, 0, 1), ("T 2M", 2, 0, 0, 0, 0, 0, 0, 1),
    ("D", 0, 1, 0, 0, 0, 0, 0, 0), ("Om", 0, 0, 1, 0, 0, 0, 0, 0), ("2L", 0, 0, 0, 2, 0, 0, 0, 0),
    ("2Om", 0, 0, 2, 0, 0, 0, 0, 0),
    ("V", 0, 0, 0, 0, 1, 0, 0, 0), ("2V", 0, 0, 0, 0, 2, 0, 0, 0), ("3V", 0, 0, 0, 0, 3, 0, 0, 0),
    ("4V", 0, 0, 0, 0, 4, 0, 0, 0), ("2V-M", -1, 0, 0, 0, 2, 0, 0, 0), ("3V-M", -1, 0, 0, 0, 3, 0, 0, 0),
    ("J", 0, 0, 0, 0, 0, 1, 0, 0), ("2J", 0, 0, 0, 0, 0, 2, 0, 0), ("J-M", -1, 0, 0, 0, 0, 1, 0, 0),
    ("Ma", 0, 0, 0, 0, 0, 0, 1, 0), ("2Ma", 0, 0, 0, 0, 0, 0, 2, 0), ("2Ma-M", -1, 0, 0, 0, 0, 0, 2, 0),
]


def fundamentals(T):
    """Mean elements in degrees (Meeus 47.1 to 47.7 and 22): numpy arrays of T (Julian centuries, TT)."""
    Lp = 218.3164477 + 481267.88123421 * T - 0.0015786 * T**2 + T**3 / 538841 - T**4 / 65194000
    D = 297.8501921 + 445267.1114034 * T - 0.0018819 * T**2 + T**3 / 545868 - T**4 / 113065000
    M = 357.5291092 + 35999.0502909 * T - 0.0001536 * T**2 + T**3 / 24490000
    Mp = 134.9633964 + 477198.8675055 * T + 0.0087414 * T**2 + T**3 / 69699 - T**4 / 14712000
    F = 93.2720950 + 483202.0175233 * T - 0.0036539 * T**2 - T**3 / 3526000 + T**4 / 863310000
    A1 = 119.75 + 131.849 * T
    A2 = 53.09 + 479264.290 * T
    A3 = 313.45 + 481266.484 * T
    Om = 125.04452 - 1934.136261 * T
    L0 = 280.46646 + 36000.76983 * T + 0.0003032 * T**2
    E = 1 - 0.002516 * T - 0.0000074 * T**2
    # Longitudes moyennes heliocentriques de Venus, Jupiter, Mars, moins celle de la Terre
    LE = L0 + 180.0
    V = 181.979801 + 58517.8156760 * T - LE
    J = 34.351519 + 3034.9056606 * T - LE
    Ma = 355.433 + 19140.2993 * T - LE
    return dict(Lp=Lp, D=D, M=M, Mp=Mp, F=F, A1=A1, A2=A2, A3=A3, Om=Om, L0=L0, E=E, V=V, J=J, Ma=Ma, T=T)


def wrap180(x):
    return (x + 180.0) % 360.0 - 180.0


def sample():
    jd_ut = np.arange(ephem.julian_date("2015/1/1"), ephem.julian_date("2045/12/31"), 0.3712)
    lon, lat, dist, slon, sdist = [], [], [], [], []
    for jd in jd_ut:
        d = ephem.Date(jd - 2415020.0)
        m = ephem.Moon(d)
        s = ephem.Sun(d)
        e = ephem.Ecliptic(ephem.Equatorial(m.ra, m.dec, epoch=d), epoch=d)
        es = ephem.Ecliptic(ephem.Equatorial(s.ra, s.dec, epoch=d), epoch=d)
        lon.append(math.degrees(e.lon))
        lat.append(math.degrees(e.lat))
        dist.append(m.earth_distance * 149597870.7)
        slon.append(math.degrees(es.lon))
        sdist.append(s.earth_distance)
    T = (jd_ut + DELTA_T / 86400.0 - J2000) / 36525.0
    return T, np.array(lon), np.array(lat), np.array(dist), np.array(slon), np.array(sdist)


def columns_moon(f, args, extra):
    cols, names = [], []
    for d, m, mp, fF in args:
        a = np.radians(d * f["D"] + m * f["M"] + mp * f["Mp"] + fF * f["F"]) % (2 * np.pi)
        e = f["E"] ** abs(m)
        cols += [e * np.sin(a), e * np.cos(a)]
        names.append(("dmmf", d, m, mp, fF))
    for name, cl, cmp, cf, c1, c2, c3, co in extra:
        a = np.radians(cl * f["Lp"] + cmp * f["Mp"] + cf * f["F"] + c1 * f["A1"] + c2 * f["A2"] + c3 * f["A3"] + co * f["Om"])
        cols += [np.sin(a), np.cos(a)]
        names.append(("extra", cl, cmp, cf, c1, c2, c3, co))
    return np.array(cols).T, names


def fit(A, y):
    A1 = np.hstack([A, np.ones((A.shape[0], 1))])
    coef, *_ = np.linalg.lstsq(A1, y, rcond=None)
    res = y - A1 @ coef
    return coef, res


def main():
    print("sampling PyEphem 2015-2045...")
    T, lon, lat, dist, slon, sdist = sample()
    f = fundamentals(T)

    A, names_lon = columns_moon(f, LON_ARGS, EXTRA_LON)
    c_lon, r_lon = fit(A, wrap180(lon - f["Lp"]))
    A, names_lat = columns_moon(f, LAT_ARGS, EXTRA_LAT)
    c_lat, r_lat = fit(A, lat)
    A, names_dist = columns_moon(f, LON_ARGS, [])
    c_dist, r_dist = fit(A, dist)

    cols = []
    for name, cm, cd, co, cl, cv, cj, cma, ct in SUN_ARGS:
        a = np.radians(cm * f["M"] + cd * f["D"] + co * f["Om"] + cl * f["L0"] + cv * f["V"] + cj * f["J"] + cma * f["Ma"])
        k = f["T"] if ct else 1.0
        cols += [k * np.sin(a), k * np.cos(a)]
    S = np.array(cols).T
    c_slon, r_slon = fit(S, wrap180(slon - f["L0"]))
    c_sdist, r_sdist = fit(S, sdist)

    def stats(r, unit, k):
        return f"rms {np.sqrt(np.mean(r**2)) * k:.2f}{unit}, max {np.max(np.abs(r)) * k:.2f}{unit}"

    print("moon longitude", stats(r_lon, '"', 3600))
    print("moon latitude ", stats(r_lat, '"', 3600))
    print("moon distance ", stats(r_dist, " km", 1))
    print("sun longitude ", stats(r_slon, '"', 3600))
    print("sun distance  ", stats(r_sdist, " km", 149597870.7))

    def keep(s, c, limit):
        return math.hypot(s, c) >= limit

    lines = [
        "/* Generated by tools/gen_moon.py: do not edit. Fitted to PyEphem over 2015-2045. */",
        "/* Moon: {d, m, mp, f, sin, cos}, amplitudes in degrees (longitude, latitude) or km (distance) */",
        "",
    ]

    def emit(name, names, coef, limit, scale_fmt):
        rows = []
        for i, n in enumerate(names):
            s, c = coef[2 * i], coef[2 * i + 1]
            if n[0] != "dmmf" or not keep(s, c, limit):
                continue
            rows.append(f"    {{{n[1]}, {n[2]}, {n[3]}, {n[4]}, {s:{scale_fmt}}f, {c:{scale_fmt}}f}},")
        lines.append(f"static const MoonTerm {name}[] = {{")
        lines.extend(rows)
        lines.append("};")
        return len(rows)

    n1 = emit("moon_lon_terms", names_lon, c_lon, 0.3 / 3600, ".7e")
    n2 = emit("moon_lat_terms", names_lat, c_lat, 0.3 / 3600, ".7e")
    n3 = emit("moon_dist_terms", names_dist, c_dist, 0.5, ".4f")

    def extras(name, names, coef):
        lines.append(f"static const MoonExtra {name}[] = {{")
        for i, n in enumerate(names):
            if n[0] != "extra":
                continue
            s, c = coef[2 * i], coef[2 * i + 1]
            lines.append(f"    {{{', '.join(str(x) for x in n[1:])}, {s:.7e}f, {c:.7e}f}},")
        lines.append("};")

    extras("moon_lon_extra", names_lon, c_lon)
    extras("moon_lat_extra", names_lat, c_lat)
    lines.append(f"#define MOON_LON_CONST {c_lon[-1]:.7e}f")
    lines.append(f"#define MOON_LAT_CONST {c_lat[-1]:.7e}f")
    lines.append(f"#define MOON_DIST_CONST {c_dist[-1]:.4f}f")
    lines.append("")
    lines.append("/* Sun: {M, D, Omega, L0, Venus, Jupiter, Mars multiples, x T, lon sin, lon cos, dist sin, dist cos},")
    lines.append(" * degrees (longitude) or AU (distance) */")
    lines.append("static const SunTerm sun_terms[] = {")
    for i, (name, cm, cd, co, cl, cv, cj, cma, ct) in enumerate(SUN_ARGS):
        lines.append(
            f"    {{{cm}, {cd}, {co}, {cl}, {cv}, {cj}, {cma}, {ct}, {c_slon[2 * i]:.7e}f, {c_slon[2 * i + 1]:.7e}f, "
            f"{c_sdist[2 * i]:.7e}f, {c_sdist[2 * i + 1]:.7e}f}}, /* {name} */")
    lines.append("};")
    lines.append(f"#define SUN_LON_CONST {c_slon[-1]:.7e}f")
    lines.append(f"#define SUN_DIST_CONST {c_sdist[-1]:.9f}f")
    lines.append(f"#define MOON_DELTA_T {DELTA_T:.1f}")
    OUT.write_text("\n".join(lines) + "\n")
    print(f"wrote {OUT.relative_to(ROOT)}: {n1} longitude, {n2} latitude, {n3} distance terms")


if __name__ == "__main__":
    main()

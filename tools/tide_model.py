#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Harmonic tide prediction, the same as Marlin's European ports on the Flipper.

Used by tools/gen_tides.py (constants and lowest astronomical tide of each port),
tools/tides.py (tide tables exported as CSV or XLSX) and emulator/tests/tide_test.py
(the C code of src/marine.c must give the same tides).

Constituents: those of TICON-3 less M1 (under 2 cm everywhere in Europe, and its phase
convention varies between analyses), then shallow-water constituents fitted by
tools/gen_tides.py on recent observations where they improve the prediction.

Equilibrium arguments follow Schureman (1958): V = a*T + b*s + c*h + d*p + e*N + f*p1 +
offset, with T the hour angle of the mean Sun (180 degrees at 00:00 UTC). Two
conventions were checked against NOAA's constants at the same gauges (San Francisco,
New York, Boston, Key West, Honolulu): TICON-3 counts SA from the solar perigee
(V = h - p1, as Doodson) and S1 as V = T.

Nodal corrections: the usual series in the longitude of the Moon's node N (Schureman,
Pugh) for M2, O1, K1 and K2, combined for the compound constituents, and special series
for MM, MF, J1, OO1 and L2 (L2 also depends on the lunar perigee).

A height is mean level + sum of f * H * cos(V + u - G), with H the amplitude and G the
Greenwich phase lag of each constituent.
"""

import math

# Nodal correction of a constituent: either the name of a special series, or
# (2 * power of f(M2), 2 * multiple of u(M2), O1, K1, K2): f = f(M2)^(a/2) * f(O1)^|b| *
# f(K1)^|c| * f(K2)^|d| and u = (e/2) * u(M2) + b * u(O1) + c * u(K1) + d * u(K2).
NONE = (0, 0, 0, 0, 0)
M2 = (2, 2, 0, 0, 0)
O1 = (0, 0, 1, 0, 0)
K1 = (0, 0, 0, 1, 0)
K2 = (0, 0, 0, 0, 1)

# Name, Doodson coefficients (T, s, h, p, N, p1), phase offset (degrees), nodal correction.
# Same order as the `tide_waves` table that tools/gen_tides.py writes for src/marine.c.
CONSTITUENTS = [
    ("SA", (0, 0, 1, 0, 0, -1), 0, NONE),
    ("SSA", (0, 0, 2, 0, 0, 0), 0, NONE),
    ("MM", (0, 1, 0, -1, 0, 0), 0, "mm"),
    ("MSF", (0, 2, -2, 0, 0, 0), 0, (2, -2, 0, 0, 0)),
    ("MF", (0, 2, 0, 0, 0, 0), 0, "mf"),
    ("MTM", (0, 3, 0, -1, 0, 0), 0, "mf"),
    ("MSQ", (0, 4, -2, 0, 0, 0), 0, "mf"),
    ("2Q1", (1, -4, 1, 2, 0, 0), 90, O1),
    ("Q1", (1, -3, 1, 1, 0, 0), 90, O1),
    ("O1", (1, -2, 1, 0, 0, 0), 90, O1),
    ("P1", (1, 0, -1, 0, 0, 0), 90, NONE),
    ("S1", (1, 0, 0, 0, 0, 0), 0, NONE),
    ("K1", (1, 0, 1, 0, 0, 0), -90, K1),
    ("J1", (1, 1, 1, -1, 0, 0), -90, "j1"),
    ("OO1", (1, 2, 1, 0, 0, 0), -90, "oo1"),
    ("EP2", (2, -5, 4, 1, 0, 0), 0, M2),
    ("2N2", (2, -4, 2, 2, 0, 0), 0, M2),
    ("MI2", (2, -4, 4, 0, 0, 0), 0, M2),
    ("N2", (2, -3, 2, 1, 0, 0), 0, M2),
    ("NI2", (2, -3, 4, -1, 0, 0), 0, M2),
    ("MA2", (2, -2, 1, 0, 0, 0), 0, NONE),
    ("M2", (2, -2, 2, 0, 0, 0), 0, M2),
    ("MB2", (2, -2, 3, 0, 0, 0), 0, NONE),
    ("MKS", (2, -2, 4, 0, 0, 0), 0, (2, 2, 0, 0, 1)),
    ("LM2", (2, -1, 0, 1, 0, 0), 180, M2),
    ("L2", (2, -1, 2, -1, 0, 0), 180, "l2"),
    ("T2", (2, 0, -1, 0, 0, 1), 0, NONE),
    ("S2", (2, 0, 0, 0, 0, 0), 0, NONE),
    ("R2", (2, 0, 1, 0, 0, -1), 180, NONE),
    ("K2", (2, 0, 2, 0, 0, 0), 0, K2),
    ("M3", (3, -3, 3, 0, 0, 0), 180, (3, 3, 0, 0, 0)),
    ("S3", (3, 0, 0, 0, 0, 0), 180, NONE),
    ("MN4", (4, -5, 4, 1, 0, 0), 0, (4, 4, 0, 0, 0)),
    ("M4", (4, -4, 4, 0, 0, 0), 0, (4, 4, 0, 0, 0)),
    ("N4", (4, -6, 4, 2, 0, 0), 0, (4, 4, 0, 0, 0)),
    ("MS4", (4, -2, 2, 0, 0, 0), 0, M2),
    ("S4", (4, 0, 0, 0, 0, 0), 0, NONE),
    ("M6", (6, -6, 6, 0, 0, 0), 0, (6, 6, 0, 0, 0)),
    ("M8", (8, -8, 8, 0, 0, 0), 0, (8, 8, 0, 0, 0)),
    # Ondes d'eau peu profonde ajoutees par tools/gen_tides.py (absentes de TICON-3)
    ("MO3", (3, -4, 3, 0, 0, 0), 90, (2, 2, 1, 0, 0)),
    ("2SM2", (2, 2, -2, 0, 0, 0), 0, (2, -2, 0, 0, 0)),
    ("MSN2", (2, 1, 0, -1, 0, 0), 0, (4, 0, 0, 0, 0)),
    ("3MS4", (4, -6, 6, 0, 0, 0), 0, (6, 6, 0, 0, 0)),
    ("2MN6", (6, -7, 6, 1, 0, 0), 0, (6, 6, 0, 0, 0)),
    ("2MS6", (6, -4, 4, 0, 0, 0), 0, (4, 4, 0, 0, 0)),
    ("MSN6", (6, -5, 4, 1, 0, 0), 0, (4, 4, 0, 0, 0)),
    ("2SM6", (6, -2, 2, 0, 0, 0), 0, M2),
    ("3MS8", (8, -6, 6, 0, 0, 0), 0, (6, 6, 0, 0, 0)),
    ("2MS8", (8, -4, 4, 0, 0, 0), 0, (4, 4, 0, 0, 0)),
]
NAMES = [c[0] for c in CONSTITUENTS]
TICON = NAMES[: NAMES.index("M8") + 1]  # composantes lues dans TICON-3
SHALLOW = NAMES[NAMES.index("M8") + 1 :]  # composantes ajustees sur les observations
SPECIAL = ["mm", "mf", "j1", "oo1", "l2"]  # series nodales particulieres (1 a 5 en C)

# Rates of the astronomical arguments, degrees per hour
RATES = (15.0, 0.5490165, 0.0410686, 0.0046418, -0.0022064, 0.0000020)


def speed(i):
    """Angular speed of constituent i, degrees per hour."""
    return sum(n * r for n, r in zip(CONSTITUENTS[i][1], RATES))


def astro(utc_min):
    """Arguments T, s, h, p, N, p1 (degrees) at utc_min minutes after 1970-01-01 00:00 UTC."""
    days = utc_min / 1440.0 - 10957.5  # depuis J2000
    t = days / 36525.0
    s = 218.3164 + 481267.8812 * t
    h = 280.4665 + 36000.7698 * t
    p = 83.3532 + 4069.0137 * t
    n = 125.0445 - 1934.1363 * t
    p1 = 282.9404 + 1.7195 * t
    hours = (utc_min % 1440) / 60.0
    return (15.0 * hours + 180.0, s, h, p, n, p1)


def nodal_bases(n_deg, p_deg):
    """f and u (degrees) of M2, O1, K1, K2 and of the special series, for node N and perigee p."""
    n = math.radians(n_deg)
    cn, sn, c2n, s2n, c3n, s3n = (math.cos(n), math.sin(n), math.cos(2 * n), math.sin(2 * n),
                                  math.cos(3 * n), math.sin(3 * n))
    f, u = {}, {}
    f["m2"], u["m2"] = 1.0004 - 0.0373 * cn + 0.0002 * c2n, -2.14 * sn
    f["o1"], u["o1"] = 1.0089 + 0.1871 * cn - 0.0147 * c2n + 0.0014 * c3n, 10.80 * sn - 1.34 * s2n + 0.19 * s3n
    f["k1"], u["k1"] = 1.0060 + 0.1150 * cn - 0.0088 * c2n + 0.0006 * c3n, -8.86 * sn + 0.68 * s2n - 0.07 * s3n
    f["k2"], u["k2"] = 1.0246 + 0.2863 * cn + 0.0083 * c2n - 0.0015 * c3n, -17.74 * sn + 0.68 * s2n - 0.04 * s3n
    f["mm"], u["mm"] = 1.0000 - 0.1300 * cn + 0.0013 * c2n, 0.0
    f["mf"], u["mf"] = 1.0429 + 0.4135 * cn - 0.0040 * c2n, -23.74 * sn + 2.68 * s2n - 0.38 * s3n
    f["j1"], u["j1"] = 1.0129 + 0.1676 * cn - 0.0170 * c2n + 0.0016 * c3n, -12.94 * sn + 1.34 * s2n - 0.19 * s3n
    f["oo1"], u["oo1"] = 1.1027 + 0.6504 * cn + 0.0317 * c2n - 0.0014 * c3n, -36.68 * sn + 4.02 * s2n - 0.57 * s3n
    # L2 depend aussi du perigee lunaire (Schureman, formule 215)
    cos_i = 0.91370 - 0.03569 * cn
    tan2 = (1 - cos_i) / (1 + cos_i)  # tan^2(I/2)
    xi = 11.87 * sn - 1.34 * s2n + 0.19 * s3n
    pp = math.radians(p_deg - xi)
    ra = math.sqrt(1 - 12 * tan2 * math.cos(2 * pp) + 36 * tan2 * tan2)
    r = math.degrees(math.atan2(math.sin(2 * pp), 1 / (6 * tan2) - math.cos(2 * pp)))
    f["l2"], u["l2"] = f["m2"] * ra, u["m2"] - r
    return f, u


def nodal(spec, f, u):
    """f and u of a constituent from its nodal specification and nodal_bases()."""
    if isinstance(spec, str):
        return f[spec], u[spec]
    a2, e2, b, c, d = spec
    ff = f["m2"] ** (a2 / 2) * f["o1"] ** abs(b) * f["k1"] ** abs(c) * f["k2"] ** abs(d)
    uu = e2 / 2 * u["m2"] + b * u["o1"] + c * u["k1"] + d * u["k2"]
    return ff, uu


def setup(utc_min):
    """(f, V + u in degrees) of every constituent at utc_min."""
    a = astro(utc_min)
    f, u = nodal_bases(a[4], a[3])
    out = []
    for name, d, off, spec in CONSTITUENTS:
        ff, uu = nodal(spec, f, u)
        v = sum(n * x for n, x in zip(d, a)) + off + uu
        out.append((ff, v % 360.0))
    return out


SPEEDS = [speed(i) for i in range(len(CONSTITUENTS))]


class Port:
    """A port: mean level above the datum (m) and {constituent: (amplitude m, phase lag degrees)}."""

    def __init__(self, consts, z0=0.0):
        self.z0 = z0
        self.consts = [(NAMES.index(k), a, g) for k, (a, g) in consts.items() if k in NAMES]

    def height(self, utc_min, base=None):
        """Height (m) at utc_min. `base` = (t0, setup(t0)) of the same day, to go faster."""
        if base is None:
            t0 = utc_min - utc_min % 1440
            base = (t0, setup(t0))
        t0, s = base
        hours = (utc_min - t0) / 60.0
        z = self.z0
        for i, a, g in self.consts:
            f, v = s[i]
            z += f * a * math.cos(math.radians(v + SPEEDS[i] * hours - g))
        return z

    def heights(self, start_min, count, step_min):
        """count heights from start_min every step_min minutes (one nodal setup per day)."""
        out, base = [], None
        for k in range(count):
            t = start_min + k * step_min
            t0 = t - t % 1440
            if base is None or base[0] != t0:
                base = (t0, setup(t0))
            out.append(self.height(t, base))
        return out

    def extremes(self, start_min, end_min, merge=True):
        """High and low waters between two instants: list of (utc_min, height m, is_high).

        Searched 6 hours beyond each end, so that the tidal stands at the ends merge as in
        the middle; heights every 6 minutes, extremes refined by a parabola.
        """
        step = 6
        lo = start_min - 360
        n = (end_min + 360 - lo) // step + 3
        z = self.heights(lo - step, n, step)
        out = []
        for k in range(1, n - 1):
            a, b, c = z[k - 1], z[k], z[k + 1]
            high, low = b > a and b >= c, b < a and b <= c
            if not (high or low):
                continue
            den = a - 2 * b + c
            off = 0.5 * (a - c) / den if den else 0.0
            t = lo - step + (k + off) * step
            out.append((t, self.height(t), high))
        if merge:
            out = merge_stands(out)
        return [e for e in out if start_min <= e[0] < end_min]


def merge_stands(events):
    """Merges the double high (or low) waters of a tidal stand into one event.

    Two highs with a low between them less than 20% of the tide's range below the lower
    high, at most 4 hours apart, become the higher of the two (same for two lows). Same
    rule as merge_stands() in src/marine.c. Events: (time in minutes, height, is_high).
    """
    ev = list(events)
    k = 1
    while k + 1 < len(ev):
        a, b, c = ev[k - 1], ev[k], ev[k + 1]
        if a[2] != c[2] or b[2] == a[2] or c[0] - a[0] > 240:
            k += 1
            continue
        # marnage : de l'extreme oppose le plus eloigne voisin jusqu'au plus haut des deux
        far = [e[1] for e in (ev[k - 2] if k >= 2 else None, ev[k + 2] if k + 2 < len(ev) else None) if e]
        if a[2]:
            span = max(a[1], c[1]) - min(far + [b[1]])
            dip = min(a[1], c[1]) - b[1]
        else:
            span = max(far + [b[1]]) - min(a[1], c[1])
            dip = b[1] - max(a[1], c[1])
        if span > 0 and dip < 0.2 * span:
            keep = a if (a[1] >= c[1]) == a[2] else c
            ev[k - 1 : k + 2] = [keep]
            k = max(1, k - 1)
        else:
            k += 1
    return ev

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Writes src/motors.inc, the model rocket motors of Liftoff, from thrustcurve.org.

    python3 tools/gen_motors.py

For each motor of MOTORS: certified total impulse, burn time, masses, delays, and the
thrust curve resampled to CURVE_POINTS points over the burn. The data of thrustcurve.org
comes from the motor certifications (NAR, TRA, CAR). The output is committed: the build
does not need the network.
"""

import json
import pathlib
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
API = "https://www.thrustcurve.org/api/v1/"
CURVE_POINTS = 16
# (fabricant, nom courant) : les moteurs les plus courants, de 1/2A a G
MOTORS = [("Estes", "A3"), ("Estes", "A8"), ("Estes", "B4"), ("Estes", "B6"), ("Estes", "C6"), ("Estes", "C11"),
          ("Estes", "D12"), ("Estes", "E9"), ("Estes", "E12"), ("Estes", "F15"), ("AeroTech", "F39"),
          ("AeroTech", "G40"), ("AeroTech", "G80")]

HEADER = """/*
 * Flipverse - src/motors.inc
 * Utilise par : Liftoff (inclus par src/rocket.c)
 *
 * Moteurs de fusee modele reduit : nom, fabricant, diametre (mm), impulsion totale (N.s),
 * poussee moyenne (N), duree de combustion (s), masse totale et masse de propergol (g),
 * retards disponibles, duree de la courbe (s) et courbe de poussee en %d points regulierement
 * espaces sur cette duree (dixiemes de newton). Donnees de certification publiees par thrustcurve.org.
 * Genere par tools/gen_motors.py : ne pas modifier a la main.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */
"""


def post(path, payload):
    request = urllib.request.Request(API + path, data=json.dumps(payload).encode(),
                                     headers={"Content-Type": "application/json", "User-Agent": "flipverse-motors"})
    with urllib.request.urlopen(request, timeout=30) as response:
        return json.load(response)


def resample(samples, burn):
    """Poussee a CURVE_POINTS instants regulierement espaces de 0 a la fin de la combustion."""
    pts = sorted((s["time"], s["thrust"]) for s in samples)
    if pts[0][0] > 0:
        pts.insert(0, (0.0, 0.0))
    out = []
    for i in range(CURVE_POINTS):
        t = burn * i / (CURVE_POINTS - 1)
        for (t0, f0), (t1, f1) in zip(pts, pts[1:]):
            if t0 <= t <= t1:
                out.append(f0 + (f1 - f0) * (t - t0) / (t1 - t0) if t1 > t0 else f1)
                break
        else:
            out.append(0.0)
    return out


def main():
    rows = []
    for maker, name in MOTORS:
        found = post("search.json", {"manufacturer": maker, "commonName": name})["results"]
        motor = sorted(found, key=lambda m: m.get("availability") != "regular")[0]
        files = post("download.json", {"motorIds": [motor["motorId"]], "data": "samples"})["results"]
        curve = None
        for f in files:
            if f.get("samples"):
                curve = f["samples"]
                if f.get("source") == "cert":
                    break
        burn = motor["burnTimeS"]
        # La courbe couvre sa propre duree (fin de la poussee mesuree), pas la duree certifiee
        span = max(s["time"] for s in curve)
        points = resample(curve, span)
        # La courbe garde l'impulsion certifiee : on l'ajuste a l'impulsion totale
        dt = span / (CURVE_POINTS - 1)
        area = sum((a + b) / 2 * dt for a, b in zip(points, points[1:]))
        scale = motor["totImpulseNs"] / area if area > 0 else 1.0
        tenths = ", ".join(str(int(round(p * scale * 10))) for p in points)
        delays = motor.get("delays") or ""
        rows.append('    {"%s", "%s", %d, %.2ff, %.2ff, %.2ff, %.1ff, %.1ff, "%s", %.3ff, {%s}},' % (
            motor["commonName"], motor["manufacturerAbbrev"], motor["diameter"], motor["totImpulseNs"],
            motor["avgThrustN"], burn, motor["totalWeightG"], motor["propWeightG"], delays, span, tenths))
        print("%-8s %-8s %6.2f Ns %5.2f s %s" % (maker, motor["commonName"], motor["totImpulseNs"], burn, delays))
    (ROOT / "src" / "motors.inc").write_text(HEADER % CURVE_POINTS + "\n".join(rows) + "\n")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Writes the tide constants of Marlin's European ports: src/tide_ports.inc and data/tide_ports.json.

    pip install numpy
    python3 tools/gen_tides.py [--cache DIR]

1. Harmonic constants: TICON-3 (Hart-Davis, Dettmering, Seitz 2022, CC BY 4.0,
   doi:10.1594/PANGAEA.951610), 39 constituents from the GESLA-3 tide gauge records.
   Each port takes the TICON-3 gauge within 2.5 km that best matches the observations
   below (or, without observations, the longest coastal record).
2. Shallow-water constituents missing from TICON-3 (2MS6, 3MS8...), which shape the
   double high waters of the Channel: fitted on the residual of three months of
   observations (2026-09-01 to 2026-11-30) of the IOC Sea Level Station Monitoring
   Facility (VLIZ / UNESCO-IOC, doi:10.14284/482), after removing the weather surge (25-hour
   running mean). Kept only when they improve the prediction of November when fitted on
   September and October.
3. Datum. In France (SHOM REFMAR gauges) and in the United Kingdom (National Tide Gauge
   Network), the observations are heights above the chart datum of the official tables
   (zero hydrographique, Admiralty chart datum): the mean level above it is the median of
   observation - prediction, less 0.09 m, the autumn excess measured on 13 UK ports
   against the Admiralty values (spread 0.05 m). Elsewhere, and where a port has no
   observations, the datum is the lowest astronomical tide (LAT): lowest predicted level
   over 2020-2038 (a full nodal cycle), close to the chart datum.

Downloads go to the cache folder (default: .cache/tides), reused on the next run.
"""

import argparse
import calendar
import io
import json
import math
import os
import sys
import time
import urllib.request
import zipfile

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tide_model as T  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TICON_URL = "https://download.pangaea.de/dataset/951610/files/TICON_3.zip"
IOC_URL = "https://www.ioc-sealevelmonitoring.org/service.php?query=data&code={code}&timestart={a}&timestop={b}&format=json"
OBS_MONTHS = [("2026-09-01", "2026-09-30"), ("2026-10-01", "2026-10-31"), ("2026-11-01", "2026-11-30")]
TEST_FROM = calendar.timegm((2026, 11, 1, 0, 0, 0)) // 60  # mois de controle

# Regions, in the order of the port picker. Belgium and the Scheldt are the ports of
# src/marine.c with their own calibrated model; "My tables" holds the SD card tables.
REGIONS = ["Belgium", "Scheldt", "Hauts-de-France", "Normandy", "Brittany", "Bay of Biscay",
           "North Spain", "Portugal", "Gulf of Cadiz", "Spain (Med)", "France (Med)", "Italy",
           "UK South", "UK East", "UK West", "North Sea", "My tables"]
ZONE_LONDON, ZONE_BRUSSELS = "LON", "BRU"
UK_TIME = {"Portugal", "UK South", "UK East", "UK West"}

# Region, name (as on the Flipper, 15 characters at most), lat, lon of the tide gauge,
# IOC station code (None: no recent observations)
PORTS = [
    ("Hauts-de-France", "Dunkerque", 51.048, 2.366, "dunk"),
    ("Hauts-de-France", "Calais", 50.969, 1.868, "cala"),
    ("Hauts-de-France", "Boulogne", 50.727, 1.577, "boul"),
    ("Normandy", "Dieppe", 49.929, 1.085, "diep"),
    ("Normandy", "Le Havre", 49.482, 0.106, "leha"),
    ("Normandy", "Ouistreham", 49.279, -0.249, "ouis"),
    ("Normandy", "Cherbourg", 49.651, -1.636, "cher"),
    ("Brittany", "Saint-Malo", 48.641, -2.028, "stma"),
    ("Brittany", "Roscoff", 48.718, -3.966, "rosc"),
    ("Brittany", "Brest", 48.383, -4.495, "bres"),
    ("Brittany", "Concarneau", 47.873, -3.907, "conc"),
    ("Brittany", "Port-Tudy", 47.644, -3.446, "tudy"),
    ("Brittany", "Le Crouesty", 47.543, -2.895, "lecy"),
    ("Bay of Biscay", "Saint-Nazaire", 47.267, -2.202, "sain"),
    ("Bay of Biscay", "Les Sables", 46.498, -1.794, "leso"),
    ("Bay of Biscay", "La Rochelle", 46.158, -1.221, "larp"),
    ("Bay of Biscay", "Arcachon", 44.665, -1.163, "arca"),
    ("Bay of Biscay", "Boucau-Bayonne", 43.527, -1.515, "bouc"),
    ("Bay of Biscay", "Socoa", 43.395, -1.682, "scoa"),
    ("North Spain", "Bilbao", 43.357, -3.050, "bil3"),
    ("North Spain", "Santander", 43.461, -3.791, "san2"),
    ("North Spain", "Gijon", 43.558, -5.698, "gij2"),
    ("North Spain", "A Coruna", 43.357, -8.389, "cor2"),
    ("North Spain", "Vigo", 42.243, -8.726, "vig2"),
    ("Portugal", "Leixoes", 41.187, -8.704, None),
    ("Portugal", "Cascais", 38.692, -9.417, "casc"),
    ("Portugal", "Lagos", 37.098, -8.668, "lgos"),
    ("Gulf of Cadiz", "Huelva", 37.132, -6.834, "huel"),
    ("Gulf of Cadiz", "Cadiz", 36.540, -6.283, "cadi"),
    ("Gulf of Cadiz", "Tarifa", 36.009, -5.603, "tari"),
    ("Gulf of Cadiz", "Algeciras", 36.177, -5.398, "alge"),
    ("Gulf of Cadiz", "Ceuta", 35.890, -5.314, "ceut1"),
    ("Spain (Med)", "Malaga", 36.712, -4.417, "mal3"),
    ("Spain (Med)", "Almeria", 36.830, -2.478, "alme"),
    ("Spain (Med)", "Cartagena", 37.597, -0.974, "carg"),
    ("Spain (Med)", "Alicante", 38.338, -0.478, "alac1"),
    ("Spain (Med)", "Valencia", 39.460, -0.330, "vale"),
    ("Spain (Med)", "Barcelona", 41.342, 2.163, "barc"),
    ("Spain (Med)", "Palma", 39.552, 2.639, "palm"),
    ("France (Med)", "Port-Vendres", 42.520, 3.107, "ptve"),
    ("France (Med)", "Sete", 43.398, 3.699, "sete"),
    ("France (Med)", "Marseille", 43.279, 5.354, "mars"),
    ("France (Med)", "Toulon", 43.117, 5.913, "toul"),
    ("France (Med)", "Nice", 43.696, 7.285, "nice"),
    ("France (Med)", "Ajaccio", 41.923, 8.763, "ajac"),
    ("Italy", "Genova", 44.410, 8.925, "GE25"),
    ("Italy", "Livorno", 43.546, 10.299, "LI11"),
    ("Italy", "Civitavecchia", 42.094, 11.790, "CI20"),
    ("Italy", "Napoli", 40.841, 14.269, "NA23"),
    ("Italy", "Palermo", 38.121, 13.371, "PA07"),
    ("Italy", "Cagliari", 39.210, 9.114, "CA02"),
    ("Italy", "Venezia", 45.418, 12.427, "VE19"),
    ("Italy", "Trieste", 45.649, 13.758, "TR22"),
    ("UK South", "Dover", 51.114, 1.322, "dove"),
    ("UK South", "Newhaven", 50.782, 0.057, "nhav"),
    ("UK South", "Portsmouth", 50.802, -1.111, "ptmt"),
    ("UK South", "Weymouth", 50.609, -2.448, "weym"),
    ("UK South", "Plymouth", 50.368, -4.185, "plym"),
    ("UK South", "Newlyn", 50.103, -5.543, "newl2"),
    ("UK South", "St Helier", 49.183, -2.117, None),
    ("UK East", "Sheerness", 51.446, 0.743, "shee"),
    ("UK East", "Harwich", 51.948, 1.292, "harw"),
    ("UK East", "Lowestoft", 52.473, 1.750, "lowe"),
    ("UK East", "Immingham", 53.630, -0.187, "immi"),
    ("UK East", "North Shields", 55.007, -1.440, None),
    ("UK West", "Avonmouth", 51.511, -2.712, "avon"),
    ("UK West", "Milford Haven", 51.707, -5.052, "mhav"),
    ("UK West", "Holyhead", 53.314, -4.620, "holy2"),
    ("UK West", "Liverpool", 53.449, -3.018, "live"),
    ("North Sea", "Hoek v Holland", 51.978, 4.120, "hoek"),
    ("North Sea", "IJmuiden", 52.462, 4.555, None),
    ("North Sea", "Den Helder", 52.964, 4.745, None),
    ("North Sea", "Cuxhaven", 53.868, 8.718, None),
]
# Regions where the IOC observations are heights above the chart datum (REFMAR, UK network)
CHART_DATUM_OBS = {"Hauts-de-France", "Normandy", "Brittany", "Bay of Biscay", "France (Med)", "UK South", "UK East", "UK West"}
AUTUMN_EXCESS = 0.09  # m : niveau moyen de septembre a novembre au-dessus du niveau annuel
MIN_AMP_MM = 3  # composantes plus petites ignorees
MIN_GAIN = 0.05  # gain minimal des ondes d'eau peu profonde sur le mois de controle


def log(*a):
    print(*a, file=sys.stderr, flush=True)


def fetch(url, path, tries=4):
    if os.path.exists(path):
        return open(path, "rb").read()
    for k in range(tries):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "flipverse-gen-tides"})
            data = urllib.request.urlopen(req, timeout=180).read()
            os.makedirs(os.path.dirname(path), exist_ok=True)
            open(path, "wb").write(data)
            return data
        except Exception as e:  # reseau : on reessaie
            log("  retry", url, e)
            time.sleep(5 * (k + 1))
    raise SystemExit("download failed: " + url)


def km(a, b, c, d):
    return 111.2 * math.hypot(c - a, (d - b) * math.cos(math.radians((a + c) / 2)))


def load_ticon(cache):
    data = fetch(TICON_URL, os.path.join(cache, "TICON_3.zip"))
    text = zipfile.ZipFile(io.BytesIO(data)).read("TICON_3.txt").decode()
    gauges = {}
    for line in text.splitlines():
        r = line.split("\t")
        if len(r) < 14 or not r[3]:
            continue
        key = (r[0], r[1], r[12])
        g = gauges.setdefault(key, dict(lat=float(r[0]), lon=(float(r[1]) + 180) % 360 - 180, src=r[12],
                                        kind=r[13].strip(), start=r[10], end=r[11], c={}))
        g["c"][r[2].strip()] = (float(r[3]) / 100.0, float(r[4]))  # m, degres
    return list(gauges.values())


def load_obs(cache, code):
    """6-minute medians of the IOC observations: {utc minute: height m}."""
    path = os.path.join(cache, "ioc", code + ".txt")
    if not os.path.exists(path):
        bins = {}
        for a, b in OBS_MONTHS:
            url = IOC_URL.format(code=code, a=a, b=b)
            raw = fetch(url, os.path.join(cache, "ioc", f"{code}_{a}.json"))
            for r in json.loads(raw):
                if r.get("slevel") is None:
                    continue
                t = r["stime"]
                m = calendar.timegm((int(t[:4]), int(t[5:7]), int(t[8:10]), int(t[11:13]), int(t[14:16]), 0)) // 60
                bins.setdefault(m - m % 6, []).append(float(r["slevel"]))
        with open(path, "w") as f:
            for m in sorted(bins):
                v = sorted(bins[m])
                f.write(f"{m} {v[len(v) // 2]:.4f}\n")
    obs = {}
    for line in open(path):
        m, v = line.split()
        obs[int(m)] = float(v)
    return obs


class Model:
    """Fast numpy prediction for a list of (constituent index, amplitude m, phase lag deg)."""

    def __init__(self, terms):
        self.idx = np.array([t[0] for t in terms], dtype=int)
        self.amp = np.array([t[1] for t in terms])
        self.g = np.radians(np.array([t[2] for t in terms]))
        self.speed = np.radians(np.array([T.SPEEDS[i] for i in self.idx]))

    def heights(self, start, n, step=6):
        out = np.empty(n)
        k = 0
        while k < n:
            t = start + k * step
            day = t - t % 1440
            s = T.setup(day)
            f = np.array([s[i][0] for i in self.idx])
            v = np.radians(np.array([s[i][1] for i in self.idx]))
            m = min(n - k, (day + 1440 - t + step - 1) // step)
            hrs = (t - day + step * np.arange(m)) / 60.0
            out[k:k + m] = (f * self.amp * np.cos(v + np.outer(hrs, self.speed) - self.g)).sum(axis=1)
            k += m
        return out


def basis(names, start, n, step=6):
    """Columns f*cos(V+u), f*sin(V+u) of the shallow-water constituents, every step minutes."""
    idx = [T.NAMES.index(k) for k in names]
    cols = np.empty((n, 2 * len(idx)))
    sp = np.radians(np.array([T.SPEEDS[i] for i in idx]))
    k = 0
    while k < n:
        t = start + k * step
        day = t - t % 1440
        s = T.setup(day)
        f = np.array([s[i][0] for i in idx])
        v = np.radians(np.array([s[i][1] for i in idx]))
        m = min(n - k, (day + 1440 - t + step - 1) // step)
        ph = v + np.outer((t - day + step * np.arange(m)) / 60.0, sp)
        cols[k:k + m, 0::2] = f * np.cos(ph)
        cols[k:k + m, 1::2] = f * np.sin(ph)
        k += m
    return cols


def running_mean(x, w=250):
    ok = ~np.isnan(x)
    num = np.convolve(np.where(ok, x, 0.0), np.ones(w), mode="same")
    den = np.convolve(ok * 1.0, np.ones(w), mode="same")
    return num / np.maximum(den, 1)


def residual(terms, obs):
    """Grid, high-pass residual (observation - prediction - surge) and its validity mask."""
    times = np.array(sorted(obs))
    start = int(times[0] - times[0] % 1440)
    n = int((times[-1] - start) // 6 + 1)
    grid = start + 6 * np.arange(n)
    o = np.full(n, np.nan)
    o[(times - start) // 6] = [obs[t] for t in times]
    res = o - Model(terms).heights(start, n)
    res -= np.nanmedian(res)
    hf = res - running_mean(res)
    ok = ~np.isnan(hf) & (np.abs(hf) < 1.0)
    return start, grid, hf, ok


def ticon_terms(gauge):
    return [(T.NAMES.index(k), a, g) for k, (a, g) in gauge["c"].items() if k in T.TICON]


def score(gauge, obs):
    start, grid, hf, ok = residual(ticon_terms(gauge), obs)
    return float(np.sqrt(np.mean(hf[ok] ** 2)))


def fit_shallow(terms, obs):
    """Shallow-water constituents fitted on the observations, or [] if they do not help."""
    start, grid, hf, ok = residual(terms, obs)
    if ok.sum() < 5000:
        return [], None
    a = basis(T.SHALLOW, start, len(grid))
    train = ok & (grid < TEST_FROM)
    test = ok & (grid >= TEST_FROM)
    if train.sum() < 3000 or test.sum() < 1500:
        return [], None
    coef = np.linalg.lstsq(a[train], hf[train], rcond=None)[0]
    before = float(np.sqrt(np.mean(hf[test] ** 2)))
    after = float(np.sqrt(np.mean((hf[test] - a[test] @ coef) ** 2)))
    check = dict(test_rms_cm=round(before * 100, 1), with_shallow_cm=round(after * 100, 1))
    if after > before * (1 - MIN_GAIN):
        return [], check
    coef = np.linalg.lstsq(a[ok], hf[ok], rcond=None)[0]  # ajustement final sur les 3 mois
    out = []
    for j, k in enumerate(T.SHALLOW):
        amp = math.hypot(coef[2 * j], coef[2 * j + 1])
        g = math.degrees(math.atan2(coef[2 * j + 1], coef[2 * j])) % 360
        out.append((T.NAMES.index(k), amp, g))
    return out, check


def observed_mean(terms, obs):
    """Mean level (m) above the gauge zero: median of observation - prediction, less the autumn excess."""
    times = np.array(sorted(obs))
    start = int(times[0] - times[0] % 1440)
    n = int((times[-1] - start) // 6 + 1)
    o = np.full(n, np.nan)
    o[(times - start) // 6] = [obs[t] for t in times]
    return float(np.nanmedian(o - Model(terms).heights(start, n))) - AUTUMN_EXCESS


def lowest_tide(terms):
    """Lowest level of the prediction over 2020-2038 (m, about mean sea level)."""
    start = calendar.timegm((2020, 1, 1, 0, 0, 0)) // 60
    n = (calendar.timegm((2039, 1, 1, 0, 0, 0)) // 60 - start) // 30
    z = Model(terms).heights(start, n, 30)
    k = int(np.argmin(z))
    t = start + 30 * k
    fine = Model(terms).heights(t - 60, 121, 1)  # affine a la minute pres
    return float(fine.min()), float(z.max())


def quantize(terms):
    """Terms as stored on the Flipper: amplitude in mm, phase in hundredths of a degree."""
    out = []
    for i, a, g in sorted(terms):
        mm = int(round(a * 1000))
        if mm >= MIN_AMP_MM:
            out.append((i, mm, int(round(g * 100)) % 36000))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--cache", default=os.path.join(ROOT, ".cache", "tides"))
    ap.add_argument("--only", nargs="*", help="ports to compute (others are skipped: for tests)")
    args = ap.parse_args()
    gauges = load_ticon(args.cache)
    log(f"TICON-3: {len(gauges)} gauges")
    ports = []
    for region, name, lat, lon, code in PORTS:
        if args.only and name not in args.only:
            continue
        cands = [g for g in gauges if km(lat, lon, g["lat"], g["lon"]) < 2.5]
        if not cands:
            raise SystemExit(f"{name}: no TICON-3 gauge within 2.5 km")
        obs = load_obs(args.cache, code) if code else None
        if obs and len(obs) < 5000:
            obs = None
        if obs:
            best = min(cands, key=lambda g: score(g, obs))
        else:
            best = max(cands, key=lambda g: ((g["kind"] == "Coastal"), int(g["end"][-4:]) - int(g["start"][-4:])))
        terms = ticon_terms(best)
        shallow, check = fit_shallow(terms, obs) if obs else ([], None)
        stored = quantize(terms + shallow)
        model = [(i, mm / 1000.0, cd / 100.0) for i, mm, cd in stored]
        low, high = lowest_tide(model)
        if obs and region in CHART_DATUM_OBS:
            datum, z0 = "CD", observed_mean(model, obs)
        else:
            datum, z0 = "LAT", -low
        z0_cm = int(round(z0 * 100))
        ports.append(dict(
            name=name, region=region, zone=ZONE_LONDON if region in UK_TIME else ZONE_BRUSSELS,
            lat=lat, lon=lon, datum=datum, z0_cm=z0_cm, lat_cm=int(round((z0 + low) * 100)),
            hat_cm=int(round((z0 + high) * 100)),
            gauge=dict(lat=best["lat"], lon=best["lon"], source=best["src"], kind=best["kind"],
                       start=best["start"], end=best["end"]),
            ioc=code if obs else None, shallow=bool(shallow), check=check,
            terms=[[T.NAMES[i], mm, cd] for i, mm, cd in stored]))
        log(f"{name:15s} {best['src']:14s} {best['start'][-4:]}-{best['end'][-4:]}  MSL {z0:.2f} m above {datum},"
            f" LAT {z0 + low:+.2f} HAT {z0 + high:.2f} m  {len(stored)} terms" + (f"  shallow {check}" if shallow else (f"  ({check})" if check else "")))
    write_json(ports)
    write_inc(ports)


def write_json(ports):
    out = dict(
        source="TICON-3 (Hart-Davis, Dettmering, Seitz 2022, CC BY 4.0, doi:10.1594/PANGAEA.951610); shallow-water "
               "constituents fitted on IOC Sea Level Station Monitoring Facility observations (VLIZ/UNESCO-IOC, "
               "doi:10.14284/482), 2026-09-01 to 2026-11-30. Generated by tools/gen_tides.py.",
        units=dict(amplitude="mm", phase="hundredths of a degree, Greenwich lag",
                   z0="cm, mean sea level above the datum (CD: chart datum of the official tables; LAT: lowest astronomical tide)",
                   lat="cm, lowest astronomical tide above the datum", hat="cm, highest astronomical tide above the datum"),
        license="CC BY 4.0 (adapted from TICON-3: constants rounded, shallow-water constituents added, mean level and "
                "datum computed)",
        regions=REGIONS, ports=ports)
    with open(os.path.join(ROOT, "data", "tide_ports.json"), "w") as f:
        json.dump(out, f, indent=1)
        f.write("\n")


def write_inc(ports):
    lines = [
        "/*",
        " * Flipverse - src/tide_ports.inc",
        " * Utilise par : Marlin (inclus par src/marine.c)",
        " *",
        " * Genere par tools/gen_tides.py : ne pas modifier a la main.",
        " * Constantes harmoniques des ports europeens : TICON-3 (Hart-Davis, Dettmering, Seitz 2022,",
        " * CC BY 4.0, doi:10.1594/PANGAEA.951610), plus des ondes d'eau peu profonde ajustees sur les",
        " * observations du IOC Sea Level Station Monitoring Facility (VLIZ / UNESCO-IOC, doi:10.14284/482).",
        " *",
        " * Donnees adaptees de TICON-3 (licence CC BY 4.0) : constantes arrondies, ondes d'eau peu",
        " * profonde ajoutees, niveau moyen et zero des cartes calcules (voir tools/gen_tides.py).",
        " *",
        " * SPDX-FileCopyrightText: 2026 dafreshtouch",
        " * SPDX-FileCopyrightText: 2022 Michael G. Hart-Davis, Denise Dettmering, Florian Seitz (TICON-3)",
        " * SPDX-License-Identifier: MIT AND CC-BY-4.0",
        " */",
        "",
        "// Composantes : vitesse (deg/h), Doodson (T s h p N p1), dephasage (deg), correction nodale",
        "static const TideWave tide_waves[] = {",
    ]
    for name, d, off, spec in T.CONSTITUENTS:
        sp = T.SPECIAL.index(spec) + 1 if isinstance(spec, str) else 0
        nod = (0, 0, 0, 0, 0) if isinstance(spec, str) else spec
        lines.append(f"    {{{T.SPEEDS[T.NAMES.index(name)]:.7f}f, {{{', '.join(map(str, d))}}}, {off}, "
                     f"{{{', '.join(map(str, nod))}}}, {sp}}}, // {name}")
    lines += ["};", "", "static const char* const tide_regions[] = {"]
    lines += [f'    "{r}",' for r in REGIONS]
    lines += ["};", "", "// Nom, region, fuseau, zero des cartes officiel (true) ou plus basse mer astronomique,",
              "// niveau moyen au-dessus de ce zero (cm), premiere composante et nombre de composantes",
              "static const EuroPort euro_ports[] = {"]
    first = 0
    for p in ports:
        zone = "ZONE_LONDON" if p["zone"] == ZONE_LONDON else "ZONE_BRUSSELS"
        cd = "true" if p["datum"] == "CD" else "false"
        lines.append(f'    {{"{p["name"]}", {REGIONS.index(p["region"])}, {zone}, {cd}, {p["z0_cm"]}, {first}, {len(p["terms"])}}},')
        first += len(p["terms"])
    lines += ["};", "", "// Composante, amplitude (mm), phase (centiemes de degre, temps universel)",
              "static const EuroTerm euro_terms[] = {"]
    for p in ports:
        lines.append(f"    // {p['name']}")
        row = []
        for k, mm, cd in p["terms"]:
            row.append(f"{{{T.NAMES.index(k)}, {mm}, {cd}}}")
        for j in range(0, len(row), 6):
            lines.append("    " + ", ".join(row[j:j + 6]) + ",")
    lines += ["};", ""]
    with open(os.path.join(ROOT, "src", "tide_ports.inc"), "w") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()

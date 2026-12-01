#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks Marlin's tides (src/marine.c) against tools/tide_model.py:
- every European port of src/tide_ports.inc gives the high and low waters and the curve of
  the Python model fed with data/tide_ports.json (same constants, same stand merging), on
  days spread over 2026-2037, summer time changes included: times within 1 minute, heights
  within 1 cm;
- the tide tables of the SD card (tides/*.csv) are read in their various forms: separators,
  decimal comma, day first, words for high and low water, UTC or local times, no type,
  no height;
- tools/tides.py: a prediction exported as XLSX, converted back to the Flipper's CSV, gives
  on the Flipper the same tides as the port itself; a French table with one day per row
  is converted.
Run by `python3 emulator/build.py --test`, or alone: python3 emulator/tests/tide_test.py
"""

import calendar
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import tide_model as T  # noqa: E402
import tides  # noqa: E402

DAYS = ["2026-01-15", "2026-11-07", "2027-03-28", "2029-06-21", "2031-10-26", "2034-02-02", "2037-08-30"]
TOL_MIN = 1.0
TOL_CM = 1.0


def day_number(text):
    return calendar.timegm((int(text[:4]), int(text[5:7]), int(text[8:10]), 0, 0, 0)) // 86400


class Driver:
    def __init__(self, exe):
        self.proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

    def ask(self, line):
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        out = self.proc.stdout.readline()
        if not out:
            raise SystemExit(f"tide driver stopped on: {line}")
        return out.rstrip("\n")

    def day(self, port, day):
        head, curve = self.ask(f"day {port} {day}").split("|")
        parts = head.split()
        events = []
        for e in parts[1:]:
            minute, cm, kind = e.split(":")
            events.append((int(minute), int(cm), kind == "H"))
        return int(parts[0]), events, [int(x) for x in curve.split()]

    def close(self):
        self.proc.stdin.close()
        self.proc.wait()


def check_ports(drv, failures):
    data = json.loads((ROOT / "data" / "tide_ports.json").read_text())
    ports = {}
    for entry in drv.ask("ports").split("\t"):
        num, name, region, zone, datum = entry.split("|")
        ports[name] = (int(num), region, zone, datum)
    worst_t = worst_h = 0.0
    count = 0
    for p in data["ports"]:
        if p["name"] not in ports:
            failures.append(f"{p['name']}: not in src/tide_ports.inc")
            continue
        num, region, zone, datum = ports[p["name"]]
        if region != p["region"] or zone != p["zone"] or datum != p["datum"]:
            failures.append(f"{p['name']}: region/zone/datum {region}/{zone}/{datum} instead of {p['region']}/{p['zone']}/{p['datum']}")
        model = T.Port({k: (mm / 1000.0, cd / 100.0) for k, mm, cd in p["terms"]})
        for text in DAYS:
            start, events, curve = drv.day(num, day_number(text))
            ref = [(t - start, h * 100, hi) for t, h, hi in model.extremes(start, start + 1440)]
            # Appariement par l'heure : une maree a quelques minutes de minuit peut tomber d'un
            # cote ou de l'autre selon l'arrondi
            for mine, other in ((events, ref), (ref, events)):
                for t1, h1, hi in mine:
                    if not 5 <= t1 <= 1434:
                        continue
                    match = [e for e in other if e[2] == hi and abs(e[0] - t1) <= 3]
                    if not match:
                        failures.append(f"{p['name']} {text}: tide at {t1:.0f} min ({'high' if hi else 'low'}) "
                                        f"missing on the other side: C {events}, Python {[(round(t), round(h), x) for t, h, x in ref]}")
                        continue
                    t2, h2, _ = min(match, key=lambda e: abs(e[0] - t1))
                    worst_t = max(worst_t, abs(t1 - t2))
                    worst_h = max(worst_h, abs(h1 - h2))
                    if abs(t1 - t2) > TOL_MIN or abs(h1 - h2) > TOL_CM + 0.5:
                        failures.append(f"{p['name']} {text}: tide at {t1:.1f} min, {h1:.1f} cm against {t2:.1f} min, {h2:.1f} cm")
            heights = model.heights(start, 25, 60)
            for i, (c, h) in enumerate(zip(curve, heights)):
                worst_h = max(worst_h, abs(c - h * 100))
                if abs(c - h * 100) > TOL_CM + 0.5:
                    failures.append(f"{p['name']} {text}: curve at {i} h {c} cm instead of {h * 100:.1f}")
                    break
            count += 1
    print(f"tide ports: {len(data['ports'])} ports x {len(DAYS)} days ({count} days compared), worst {worst_t:.1f} min, {worst_h:.2f} cm")


TABLES = {
    # Format ecrit par tools/tides.py : heures UTC
    "a_utc.csv": "# Marlin tide table\n# name: Test UTC\n# zone: BRU\n# times: UTC\n# datum: ZH\n"
                 "date,time,tide,height_m\n2027-01-05,02:12,HW,10.85\n2027-01-05,08:40,LW,2.10\n"
                 "2027-01-05,14:30,HW,10.50\n2027-01-05,20:58,LW,2.40\n2027-01-06,02:55,HW,10.60\n",
    # Point-virgule, virgule decimale, jour en premier, PM/BM, heure locale de Londres
    "b_french.csv": "# name: Test FR\n# zone: Europe/London\nDate;Heure;Maree;Hauteur\n"
                    "05/01/2027;03:12;PM;10,85\n05/01/2027;09:40;BM;2,10\n05/01/2027;15:30;PM;10,50\n",
    # Date et heure ensemble, sans type : deduit des hauteurs ; heure locale (fuseau par defaut)
    "c_notype.csv": "2027-01-05T03:12,10.85\n2027-01-05T09:40,2.10\n2027-01-05T15:30,10.50\n2027-01-05T21:58,2.40\n",
    # Espaces, mots, coefficient apres la hauteur, sans en-tete
    "d_words.csv": "# name: Words\n2027-01-05 03:12 High water 10.85 m coef 95\n2027-01-05 09:40 Low water 2.10 m\n",
    # Heures seules
    "e_times.csv": "# name: Times only\n2027-01-05,03:12,HW\n2027-01-05,15:30,HW\n",
    # Pas une table : ignore
    "f_empty.csv": "# name: Nothing\nhello,world\n",
    "notes.txt": "not a csv\n",
}


def check_tables(drv, failures):
    with tempfile.TemporaryDirectory() as tmp:
        (pathlib.Path(tmp) / "tides").mkdir()
        for name, text in TABLES.items():
            (pathlib.Path(tmp) / "tides" / name).write_text(text)
        drv.ask(f"data {tmp}")
        ports = {}
        for entry in drv.ask("ports").split("\t"):
            num, name, region, zone, datum = entry.split("|")
            if region == "My tables":
                ports[name] = (int(num), zone, datum)
        want = {"Test UTC": ("BRU", "ZH"), "Test FR": ("LON", "CD"), "c_notype": ("BRU", "CD"),
                "Words": ("BRU", "CD"), "Times only": ("BRU", "CD")}
        if set(ports) != set(want):
            failures.append(f"tables found: {sorted(ports)} instead of {sorted(want)}")
            return
        for name, (zone, datum) in want.items():
            if ports[name][1:] != (zone, datum):
                failures.append(f"table {name}: zone/datum {ports[name][1:]} instead of {(zone, datum)}")
        day = day_number("2027-01-05")
        expect = {
            # 02:12 UTC = 03:12 a Bruxelles en hiver
            "Test UTC": [(192, 1085, True), (580, 210, False), (930, 1050, True), (1318, 240, False)],
            # Londres en hiver = UTC : 03:12 heure de Londres
            "Test FR": [(192, 1085, True), (580, 210, False), (930, 1050, True)],
            "c_notype": [(192, 1085, True), (580, 210, False), (930, 1050, True), (1318, 240, False)],
            "Words": [(192, 1085, True), (580, 210, False)],
            "Times only": [(192, -32768, True), (930, -32768, True)],
        }
        for name, ref in expect.items():
            start, events, curve = drv.day(ports[name][0], day)
            if events != ref:
                failures.append(f"table {name}: {events} instead of {ref}")
        # La courbe passe par les pleines et basses mers de la table
        start, events, curve = drv.day(ports["Test UTC"][0], day)
        if not (1040 <= max(curve) <= 1085 and 210 <= min(curve) <= 260):
            failures.append(f"table Test UTC: curve {curve}")
        start, events, curve = drv.day(ports["Test UTC"][0], day + 30)
        if events:
            failures.append(f"table Test UTC: tides on a day not in the table: {events}")
        print(f"tide tables: {len(ports)} SD card tables read")


def check_converter(drv, failures):
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        (tmp / "tides").mkdir()
        tides.main(["export", "Brest", "--from", "2027-01-04", "--days", "3", "-o", str(tmp / "brest.xlsx")])
        tides.main(["convert", str(tmp / "brest.xlsx"), "-o", str(tmp / "tides" / "brest.csv"), "--name", "Brest XLSX",
                    "--tz", "Europe/Brussels"])
        (tmp / "wide.csv").write_text("Date;PM;Hauteur;BM;Hauteur;PM;Hauteur;BM;Hauteur\n"
                                      "05/01/2027;03:12;10,85;09:40;2,10;15:30;10,50;21:58;2,40\n")
        tides.main(["convert", str(tmp / "wide.csv"), "-o", str(tmp / "tides" / "wide.csv"), "--name", "Wide"])
        drv.ask(f"data {tmp}")
        ports = {}
        for entry in drv.ask("ports").split("\t"):
            num, name, region, zone, datum = entry.split("|")
            ports[name] = int(num)
        z0 = next(p["z0_cm"] for p in json.loads((ROOT / "data" / "tide_ports.json").read_text())["ports"] if p["name"] == "Brest")
        day = day_number("2027-01-05")
        _, ref, _ = drv.day(ports["Brest"], day)
        _, got, _ = drv.day(ports["Brest XLSX"], day)
        ok = len(ref) == len(got) and all(a[2] == b[2] and abs(a[0] - b[0]) <= 1 and abs(a[1] + z0 - b[1]) <= 1
                                          for a, b in zip(ref, got))
        if not ok:
            failures.append(f"converter: Brest via XLSX {got} instead of {[(t, h + z0, k) for t, h, k in ref]}")
        _, got, _ = drv.day(ports["Wide"], day)
        if got != [(192, 1085, True), (580, 210, False), (930, 1050, True), (1318, 240, False)]:
            failures.append(f"converter: French table {got}")
        print("tide converter: XLSX and French tables converted")


def main():
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "tide_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src", "-o", exe,
               ROOT / "emulator" / "tests" / "tide_driver.c", ROOT / "src" / "zones.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        drv = Driver(exe)
        check_ports(drv, failures)
        check_tables(drv, failures)
        check_converter(drv, failures)
        drv.close()
    if failures:
        print(f"tide test: {len(failures)} failures")
        for f in failures[:30]:
            print("  " + f)
        sys.exit(1)
    print("tide test ok")


if __name__ == "__main__":
    main()

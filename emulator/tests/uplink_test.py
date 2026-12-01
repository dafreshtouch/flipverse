#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks what Uplink computes with src/sat.c against PyEphem, for the satellites of
data/tle_ham.txt seen from Brussels: azimuth, elevation, distance and the range rate that gives
the Doppler shift, then the passes of the next three days (rise, highest point and set times).
Run by `python3 emulator/build.py --test` when PyEphem is installed (pip install ephem), or
alone: python3 emulator/tests/uplink_test.py
"""

import calendar
import datetime
import math
import pathlib
import subprocess
import sys
import tempfile

try:
    import ephem
except ImportError:
    print("uplink test skipped: PyEphem is not installed (pip install ephem)")
    sys.exit(0)

ROOT = pathlib.Path(__file__).resolve().parents[2]
BRUSSELS = (50.85, 4.35)
TOL_ANGLE = 0.3  # degres
TOL_RANGE = 3.0  # km
TOL_RATE = 0.015  # km/s : 15 m/s, moins de 25 Hz sur 437 MHz
TOL_PASS = 30  # s


def unix(dt):
    return calendar.timegm(dt.timetuple())


def tles():
    lines = [l.rstrip() for l in (ROOT / "data" / "tle_ham.txt").read_text().splitlines() if l.strip()]
    return [(lines[i], lines[i + 1], lines[i + 2]) for i in range(0, len(lines) - 2, 3)]


def main():
    failures = []
    worst = {"angle": 0.0, "range": 0.0, "rate": 0.0, "pass": 0}
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "uplink_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src", "-o", exe,
               ROOT / "emulator" / "tests" / "uplink_driver.c", ROOT / "src" / "sat.c", ROOT / "src" / "zones.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        def ask(line):
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
            return proc.stdout.readline().split()

        ask("obs %f %f" % BRUSSELS)
        sats = tles()
        for name, l1, l2 in sats:
            if ask("tle %s|%s|%s" % (name, l1, l2)) != ["1"]:
                failures.append("%s: TLE refused" % name)
                continue
            body = ephem.readtle(name, l1, l2)
            obs = ephem.Observer()
            obs.lat, obs.lon = str(BRUSSELS[0]), str(BRUSSELS[1])
            obs.elevation = 0
            obs.pressure = 0  # sans refraction, comme sat.c
            # Epoque du TLE : on compare dans les deux jours qui suivent
            epoch = body._epoch.datetime()
            start = epoch.replace(microsecond=0) + datetime.timedelta(hours=2)
            for k in range(0, 48 * 60, 37):
                when = start + datetime.timedelta(minutes=k)
                obs.date = when
                body.compute(obs)
                az, el, rng, rate = (float(x) for x in ask("look %d" % unix(when)))
                e_az, e_el = math.degrees(body.az), math.degrees(body.alt)
                d_az = abs((az - e_az + 180) % 360 - 180) * math.cos(math.radians(e_el))
                worst["angle"] = max(worst["angle"], d_az, abs(el - e_el))
                worst["range"] = max(worst["range"], abs(rng - body.range / 1000))
                worst["rate"] = max(worst["rate"], abs(rate - body.range_velocity / 1000))
                if max(d_az, abs(el - e_el)) > TOL_ANGLE or abs(rng - body.range / 1000) > TOL_RANGE or \
                        abs(rate - body.range_velocity / 1000) > TOL_RATE:
                    failures.append("%s at %s: az %.2f el %.2f %.1f km %.4f km/s, PyEphem %.2f %.2f %.1f %.4f"
                                    % (name, when, az, el, rng, rate, e_az, e_el, body.range / 1000, body.range_velocity / 1000))
                    break
            # Passages des trois jours qui suivent
            got = [int(x) for x in ask("passes %d" % unix(start))]
            obs.date = start
            for i in range(0, len(got), 4):
                aos, tmax, los, _ = got[i:i + 4]
                try:
                    rise, _, culm, _, setting, _ = obs.next_pass(body)
                except ValueError:
                    break
                if rise is None or setting is None:
                    break
                e_rise, e_set = unix(rise.datetime()), unix(setting.datetime())
                diff = max(abs(aos - e_rise), abs(los - e_set))
                worst["pass"] = max(worst["pass"], diff)
                if diff > TOL_PASS:
                    failures.append("%s pass: %s to %s, PyEphem %s to %s" % (name, aos, los, e_rise, e_set))
                    break
                obs.date = setting.datetime() + datetime.timedelta(minutes=1)
        proc.stdin.close()
        proc.wait()

    if failures:
        print("uplink  FAILED")
        for f in failures[:10]:
            print("        " + f)
        sys.exit(1)
    print("uplink  %d satellites vs PyEphem: %.2f deg, %.2f km, %.1f m/s, passes within %d s: ok"
          % (len(sats), worst["angle"], worst["range"], worst["rate"] * 1000, worst["pass"]))


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Regenerate the screenshots in docs/screens/ from the native emulator.

    python3 emulator/build.py --native   # once, builds emulator/build/native/<appid>
    python3 emulator/screens.py          # docs/screens/<appid>.png and docs/screens/apps.png

Each app gets one picture of six screens, played by a key script at a fixed date and seed,
so the pictures only change when the app's drawing changes. Needs Pillow.
"""

import pathlib
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

EMU = pathlib.Path(__file__).resolve().parent
ROOT = EMU.parent
OUT = ROOT / "docs" / "screens"
NATIVE = EMU / "build" / "native"
TIME = "2026-11-30 21:00:00"
SCALE = 3

# (titre, sous-titre, [(legende, touches), ...]) ; chaque capture repart d'une app neuve
APPS = {
    "flippywood": ("Flippywood", "cinema", [
        ("Menu", []),
        ("Hacker terminal", ["ok", "ok", "wait:70"]),
        ("Access granted", ["ok", "down", "ok", "wait:45"]),
        ("PC BIOS", ["down", "ok", "ok", "wait:80"]),
        ("Slate", ["down", "down", "ok", "ok", "down", "down", "wait:6"]),
        ("Depth of field", ["down", "down", "ok", "down", "down", "down", "ok"]),
    ]),
    "skywave": ("Skywave", "radio", [
        ("Menu", []),
        ("Receiver", ["ok", "wait:40"]),
        ("Decoder", ["ok", "down", "wait:40"]),
        ("Schedule", ["down", "down", "ok", "right", "right", "right", "right", "right", "right", "down", "down", "wait:5"]),
        ("DCF77, live", ["down", "down", "down", "ok", "wait:40"]),
        ("Fact sheet", ["down", "down", "ok", "down", "down", "down", "wait:5"]),
    ]),
    "space_shuttle": ("Space Shuttle", "space", [
        ("Menu", []),
        ("ISS tracker", ["ok", "wait:20"]),
        ("Passes over Brussels", ["ok", "down", "down", "wait:100"]),
        ("Planets", ["down", "ok", "wait:10"]),
        ("Voyager", ["down", "down", "down", "ok", "wait:10"]),
        ("Docking game", ["up", "up", "up", "up", "up", "ok", "ok", "wait:40"]),
        ("Eclipses", ["down"] * 6 + ["ok", "wait:40", "down", "down", "down", "ok"]),
        ("Moon tracker", ["down"] * 5 + ["ok", "wait:10"]),
        ("Orbit lab: Hohmann", ["down"] * 8 + ["ok", "down", "ok"]),
    ]),
    "marlin": ("Marlin", "sea", [
        ("Menu", []),
        ("Tide port: regions", ["down", "ok", "left"]),
        ("Tide port: Brittany", ["down", "ok", "left"] + ["down"] * 4 + ["right"]),
        ("Tide table: Brest", ["down", "ok", "left"] + ["down"] * 4 + ["right", "down", "down", "ok", "wait:5"]),
        ("Tide curve: Le Havre", ["down", "ok", "left", "down", "down", "down", "right", "down", "ok", "wait:5",
                                  "back", "down", "ok", "wait:10"]),
        ("Table from the SD card", ["down", "ok", "left", "up", "right", "ok", "down"]),
        ("Depth & draft", ["down", "down", "down", "ok", "wait:10"]),
        ("Course to steer", ["up", "up", "up", "up", "up", "ok", "ok"]),
        ("Anchoring", ["up", "up", "up", "up", "up", "ok", "down", "down", "down", "ok"]),
    ]),
    "sextant": ("Sextant", "night sky and celestial navigation", [
        ("Menu", []),
        ("Star finder", ["ok", "wait:2"]),
        ("Sky chart", ["ok", "wait:2", "ok"]),
        ("Noon sight", ["down", "ok"]),
        ("Astro clock", ["down", "down", "ok"]),
        ("Meteor showers", ["down", "down", "down", "ok"]),
    ]),
    "afterglow": ("Afterglow", "screensavers", [
        ("Menu", []),
        ("Starfield", ["ok", "ok", "wait:40"]),
        ("3D maze", ["ok", "down", "down", "down", "ok", "wait:40"]),
        ("Plasma", ["down", "ok", "down", "down", "down", "down", "ok", "wait:30"]),
        ("Rocket launch", ["down", "down", "ok", "ok", "wait:140"]),
        ("Hyperspace", ["down", "down", "ok", "down", "ok", "wait:120"]),
    ]),
    "chronoflip": ("Chronoflip", "clocks", [
        ("Menu", []),
        ("Binary clock", ["ok", "wait:5"]),
        ("Nixie clock", ["down", "ok", "wait:5"]),
        ("Flip clock", ["down", "down", "ok", "wait:5"]),
        ("Calendar", ["up", "up", "up", "up", "up", "up", "ok"]),
        ("Sun & golden hour", ["up", "up", "up", "up", "ok", "wait:5"]),
    ]),
    "squawk": ("Squawk", "aviation", [
        ("Menu", []),
        ("Wind triangle", ["ok", "ok"]),
        ("Crosswind", ["down", "ok"]),
        ("Airspeed & density altitude", ["down", "down", "ok"]),
        ("Transponder", ["down"] * 5 + ["ok", "down", "ok", "ok", "wait:2"]),
        ("Light signals", ["down"] * 5 + ["ok", "down", "down", "ok", "wait:2"]),
    ]),
    "mendeleev": ("Mendeleev", "chemistry", [
        ("Periodic table", ["ok", "right", "right", "right", "right", "up", "wait:6"]),
        ("Element sheet", ["ok", "ok"]),
        ("Molar mass", ["down", "ok"]),
        ("Constants", ["down", "down", "ok"]),
        ("Unit converter", ["down", "down", "down", "ok", "right", "right", "right"]),
    ]),
    "liftoff": ("Liftoff", "model rocketry", [
        ("Motors", ["ok"]),
        ("Apogee & delay", ["down", "ok"]),
        ("Flight curve", ["down", "ok", "ok"]),
        ("Parachute", ["down", "down", "ok"]),
        ("Range safety", ["down", "down", "down", "ok"]),
        ("Countdown", ["down", "down", "down", "down", "ok", "ok", "wait:70"]),
    ]),
    "touchdown": ("Touchdown", "landing game", [
        ("Menu", []),
        ("Briefing", ["down", "ok"]),
        ("Final approach", ["ok", "ok", "wait:200"]),
        ("Short final", ["ok", "ok", "wait:520"]),
    ]),
    "slingshot": ("Slingshot", "gravity assist game", [
        ("Levels", ["ok"]),
        ("Aiming", ["ok", "ok", "wait:4"]),
        ("In flight", ["ok", "ok", "ok", "wait:45"]),
    ]),
    "thermal": ("Thermal", "variometer, BMP280 sensor", [
        ("Vario in a thermal", ["ok", "wait:300"]),
        ("Two minutes of flight", ["wait:2400", "down", "ok"]),
        ("Flight log", ["down", "down", "ok", "ok", "wait:400"]),
        ("Setup", ["down", "down", "down", "ok", "wait:20"]),
        ("Wiring", ["down", "down", "down", "down", "ok", "wait:20"]),
        ("Sensor unplugged", ["sim:bmp280=0", "ok", "wait:30"]),
    ]),
    "richter": ("Richter", "seismograph, MPU6050 sensor", [
        ("Drum: an earthquake", ["ok", "wait:330"]),
        ("Detector", ["down", "ok", "wait:240"]),
        ("Events", ["wait:900", "down", "down", "ok"]),
        ("Bubble level", ["down", "down", "down", "ok", "wait:100"]),
        ("Wiring", ["down", "down", "down", "down", "ok", "wait:20"]),
    ]),
    "becquerel": ("Becquerel", "Geiger counter on the GPIO", [
        ("Counter", ["ok", "wait:1300"]),
        ("Alarm", ["sim:cpm=2000", "ok", "wait:600"]),
        ("Last minute", ["ok", "wait:1300", "back", "down", "ok", "ok"]),
        ("Dose", ["sim:cpm=300", "ok", "wait:2400", "back", "down", "down", "ok"]),
        ("Tube & alarm", ["down", "down", "down", "ok"]),
        ("Wiring", ["down", "down", "down", "down", "ok", "wait:20"]),
    ]),
    "uplink": ("Uplink", "amateur radio satellites", [
        ("Next passes", ["ok", "wait:200"]),
        ("SO-50 rising: Doppler", ["ok", "down", "down", "ok", "wait:7900"]),
        ("Pass track", ["down", "down", "ok", "left", "left", "left", "left", "left", "left", "wait:400"]),
        ("Frequencies", ["down", "down", "down", "ok"]),
    ]),
    "sonde_hunter": ("Sonde Hunter", "weather balloons, RS41 (experimental)", [
        ("Receiver: frames decoded", ["ok", "wait:200"]),
        ("Band scan", ["ok", "ok", "wait:700"]),
        ("Track", ["ok", "wait:300", "back", "down", "ok", "wait:10"]),
        ("Data", ["ok", "wait:300", "back", "down", "down", "ok", "wait:10"]),
        ("Landing prediction", ["ok", "wait:600", "back", "down", "down", "down", "ok", "wait:10"]),
        ("Setup", ["down", "down", "down", "down", "ok"]),
    ]),
    "ohm_sweet_ohm": ("Ohm Sweet Ohm", "electronics", [
        ("Menu", []),
        ("Resistor colors", ["ok"]),
        ("LED resistor", ["down", "ok"]),
        ("Voltage divider", ["down", "down", "ok"]),
        ("555 timer", ["down", "down", "down", "ok"]),
        ("Number bases", ["down", "down", "down", "down", "ok"]),
    ]),
}

BG = (27, 19, 11)
INK = (255, 207, 159)
ACCENT = (255, 140, 40)


def font(size):
    for path in ("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        if pathlib.Path(path).exists():
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def shoot(appid, keys, tmp, name):
    binary = NATIVE / appid
    if not binary.exists():
        sys.exit(f"{binary} missing: run python3 emulator/build.py --native first")
    sd = tmp / f"sd-{appid}"
    (sd / "apps_data" / "flipverse").mkdir(parents=True, exist_ok=True)
    for tle in (ROOT / "data").glob("tle*.txt"):
        (sd / "apps_data" / "flipverse" / tle.name).write_bytes(tle.read_bytes())
    (sd / "apps_data" / "flipverse" / "tides").mkdir(exist_ok=True)
    for table in (ROOT / "data" / "tides").glob("*"):
        (sd / "apps_data" / "flipverse" / "tides" / table.name).write_bytes(table.read_bytes())
    for saved in (sd / "apps_data" / "flipverse").glob("*.bin"):
        saved.unlink()  # chaque capture part des reglages par defaut
    png = tmp / f"{name}.png"
    cmd = [binary, "--time", TIME, "--seed", "7", "--sd", sd, "--scale", str(SCALE), *keys, f"shot:{png}"]
    subprocess.run([str(c) for c in cmd], check=True, capture_output=True)
    return Image.open(png).convert("RGB")


def sheet(title, subtitle, shots):
    w, h = 128 * SCALE, 64 * SCALE
    gap, top, caption = 16, 64, 30
    cols = 3
    rows = (len(shots) + cols - 1) // cols
    img = Image.new("RGB", (cols * w + (cols + 1) * gap, top + rows * (h + caption + gap)), BG)
    draw = ImageDraw.Draw(img)
    draw.text((gap, 14), title, font=font(30), fill=ACCENT)
    tw = draw.textlength(title, font=font(30))
    draw.text((gap + tw + 14, 24), subtitle, font=font(18), fill=INK)
    for i, (label, shot) in enumerate(shots):
        x = gap + (i % cols) * (w + gap)
        y = top + (i // cols) * (h + caption + gap)
        img.paste(shot, (x, y))
        draw.text((x, y + h + 6), label, font=font(16), fill=INK)
    return img


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    menus = []
    with tempfile.TemporaryDirectory() as tmpdir:
        tmp = pathlib.Path(tmpdir)
        for appid, (title, subtitle, steps) in APPS.items():
            shots = [(label, shoot(appid, keys, tmp, f"{appid}-{i}")) for i, (label, keys) in enumerate(steps)]
            sheet(title, subtitle, shots).save(OUT / f"{appid}.png", optimize=True)
            menus.append((title, shots[0][1]))
            print(f"screens {appid}.png")
    cols = 4
    w, h = 128 * SCALE, 64 * SCALE
    # Les 7 menus : grille de 4 colonnes
    gap, top, caption = 16, 64, 30
    rows = (len(menus) + cols - 1) // cols
    sheet_all = Image.new("RGB", (cols * w + (cols + 1) * gap, top + rows * (h + caption + gap)), BG)
    draw = ImageDraw.Draw(sheet_all)
    draw.text((gap, 14), "Flipverse", font=font(30), fill=ACCENT)
    draw.text((gap + draw.textlength("Flipverse", font=font(30)) + 14, 24), f"{len(menus)} apps, one per domain", font=font(18), fill=INK)
    for i, (label, shot) in enumerate(menus):
        x = gap + (i % cols) * (w + gap)
        y = top + (i // cols) * (h + caption + gap)
        sheet_all.paste(shot, (x, y))
        draw.text((x, y + h + 6), label, font=font(16), fill=INK)
    sheet_all.save(OUT / "apps.png", optimize=True)
    print("screens apps.png")


if __name__ == "__main__":
    main()

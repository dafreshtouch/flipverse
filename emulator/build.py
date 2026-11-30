#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Build the Flippywood emulator from the app's real C sources.

    python3 emulator/build.py            # WebAssembly + emulator/dist/flippywood-emulator.html
    python3 emulator/build.py --native   # native runners (ASan + UBSan) in emulator/build/native/
    python3 emulator/build.py --test     # strict compile like ufbt, native runners, smoke test, screenshots

The list of apps and their sources is read from application.fam, so the
emulator always builds what ufbt builds. main.c is not compiled on its own:
emulator/src/emu.c includes it to reuse its settings, SD card and sound code.

Needs clang with the wasm32 target and a WASI sysroot (Debian/Ubuntu:
apt install clang lld wasi-libc libclang-rt-dev-wasm32), and gcc for --native.
"""

import argparse
import base64
import datetime
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

EMU = Path(__file__).resolve().parent
ROOT = EMU.parent
BUILD = EMU / "build"
DIST = EMU / "dist"

U8G2 = sorted((EMU / "third_party" / "u8g2").glob("*.c"))
CORE = [EMU / "src" / "emu.c", EMU / "src" / "furi.c", EMU / "src" / "canvas.c", EMU / "src" / "deck_stub.c"]
# Sources that drive Flipper hardware the emulator does not have; CORE holds their stand-ins
HARDWARE_ONLY = {"deck.c"}
COMMON_FLAGS = ["-std=gnu17", "-funsigned-char", "-Wall", "-Wextra", "-Wno-unused-parameter"]


def load_apps():
    """Reads application.fam (Python syntax) and returns the list of App(...) definitions."""
    apps = []

    class FlipperAppType:
        EXTERNAL = "EXTERNAL"

    def App(**kwargs):
        apps.append(kwargs)

    code = (ROOT / "application.fam").read_text(encoding="utf-8")
    exec(compile(code, "application.fam", "exec"), {"App": App, "FlipperAppType": FlipperAppType})
    return apps


def app_sources(app):
    sources = [ROOT / s for s in app["sources"]]
    main = next((s for s in sources if s.name == "main.c"), None)
    if main is None:
        sys.exit(f"{app['appid']}: main.c not found in application.fam sources")
    return [s for s in sources if s != main and s.name not in HARDWARE_ONLY], main.parent


def run(cmd):
    result = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stdout + result.stderr)
        sys.exit(f"command failed: {cmd[0]} ({result.returncode})")
    # Les avertissements du code de l'app restent visibles
    warnings = [l for l in result.stderr.splitlines() if "third_party" not in l]
    if warnings:
        sys.stderr.write("\n".join(warnings) + "\n")


def includes(src_dir):
    return ["-I", EMU / "sdk", "-I", EMU / "src", "-I", EMU / "third_party" / "u8g2", "-I", src_dir]


def build_wasm(app):
    sources, src_dir = app_sources(app)
    out = BUILD / "wasm" / f"{app['appid']}.wasm"
    out.parent.mkdir(parents=True, exist_ok=True)
    cmd = ["clang", "--target=wasm32-wasi", "--sysroot=/usr", "-Os", "-mexec-model=reactor", *COMMON_FLAGS]
    cmd += includes(src_dir) + ["-o", out, *CORE, *sources, *U8G2]
    cmd += ["-Wl,--strip-all", "-Wl,-z,stack-size=262144"]
    run(cmd)
    return out


def build_native(app):
    sources, src_dir = app_sources(app)
    out = BUILD / "native" / app["appid"]
    out.parent.mkdir(parents=True, exist_ok=True)
    cmd = ["gcc", "-O1", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer", *COMMON_FLAGS]
    cmd += includes(src_dir) + ["-o", out, EMU / "native" / "run.c", *CORE, *sources, *U8G2, "-lm"]
    run(cmd)
    return out


def git(*args):
    try:
        return subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True, check=True).stdout.strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return ""


def sd_defaults():
    """Files copied to the emulated SD card on first launch (same place as on the Flipper)."""
    files = {}
    tle = ROOT / "data" / "tle.txt"
    if tle.exists():
        files["/ext/apps_data/flippywood/tle.txt"] = base64.b64encode(tle.read_bytes()).decode()
    return files


def terminal_example():
    """Example text for the SD card editor (the Hacker terminal reads terminal.txt)."""
    for path in (ROOT / "terminal_example.txt", ROOT / "docs" / "terminal_example.txt", ROOT / "data" / "terminal_example.txt"):
        if path.exists():
            return path.read_text(encoding="utf-8")
    return ""


STANDALONE_HEAD = """<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
</head>
<body>
"""


def build_html(apps, wasm_files):
    payload = {
        "apps": [
            {
                "id": app["appid"],
                "name": app["name"],
                "version": app.get("fap_version", ""),
                "category": app.get("fap_category", ""),
                "description": app.get("fap_description", ""),
                "wasm": base64.b64encode(wasm.read_bytes()).decode(),
            }
            for app, wasm in zip(apps, wasm_files)
        ],
        "sd": sd_defaults(),
        "terminal": terminal_example(),
        "build": {
            "commit": git("rev-parse", "--short", "HEAD"),
            "branch": git("rev-parse", "--abbrev-ref", "HEAD"),
            "dirty": bool(git("status", "--porcelain", "--untracked-files=no")),
            "date": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC"),
        },
    }
    template = (EMU / "web" / "index.html").read_text(encoding="utf-8")
    data = json.dumps(payload, separators=(",", ":")).replace("</", "<\\/")
    page = template.replace("__EMULATOR_DATA__", data)
    DIST.mkdir(parents=True, exist_ok=True)
    # Page complete, a ouvrir directement dans un navigateur
    out = DIST / "flippywood-emulator.html"
    out.write_text(STANDALONE_HEAD + page + "</body>\n</html>\n", encoding="utf-8")
    # Meme page sans squelette, pour la publier comme artifact claude.ai
    (BUILD / "flippywood-emulator.fragment.html").write_text(page, encoding="utf-8")
    return out


SMOKE = {
    # Parcours de chaque app : ouvre chaque entree des menus, puis du fuzz
    "default": ["shot:{shots}/{app}-menu.png", "fuzz:400", "restart", "fuzz:400"],
}


# Memes avertissements que la chaine du firmware (ufbt compile avec -Werror) : 32 bits comme
# l'ARM du Flipper, sans _FORTIFY_SOURCE, pour que -Wformat-truncation raisonne pareil.
STRICT_FLAGS = [
    "-m32", "-std=gnu17", "-Os", "-U_FORTIFY_SOURCE", "-D_FORTIFY_SOURCE=0", "-funsigned-char",
    "-Wall", "-Wextra", "-Werror", "-Wdouble-promotion", "-Wundef", "-Wredundant-decls",
    "-Wno-unused-parameter",
]


def strict_check(apps):
    """Compiles every app source like the firmware toolchain would; returns False on any error."""
    probe = subprocess.run(["gcc", "-m32", "-x", "c", "-c", "-o", os.devnull, "-"], input="int x;", capture_output=True, text=True)
    if probe.returncode != 0:
        print("strict  skipped: gcc -m32 is not available (Debian, Ubuntu: apt install gcc-multilib)")
        return True
    # HARDWARE_ONLY sources need SDK headers the emulator does not mimic; ufbt checks them
    sources = sorted({ROOT / s for app in apps for s in app["sources"] if Path(s).name not in HARDWARE_ONLY})
    ok = True
    for src in sources:
        result = subprocess.run(
            ["gcc", *STRICT_FLAGS, "-I", EMU / "sdk", "-I", src.parent, "-c", src, "-o", os.devnull],
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            ok = False
            sys.stderr.write(result.stderr)
    print(f"strict  {len(sources)} files {'ok' if ok else 'FAILED'}")
    return ok


def smoke_test(app, binary):
    shots = BUILD / "shots"
    sd = BUILD / "sd-test"
    if sd.exists():
        shutil.rmtree(sd)
    tle = ROOT / "data" / "tle.txt"
    if tle.exists():
        (sd / "apps_data" / "flippywood").mkdir(parents=True)
        shutil.copy(tle, sd / "apps_data" / "flippywood" / "tle.txt")
    steps = [s.format(shots=shots, app=app["appid"]) for s in SMOKE["default"]]
    for seed in (1, 2, 3):
        result = subprocess.run([binary, "--sd", sd, "--seed", str(seed), *steps], capture_output=True, text=True)
        if result.returncode != 0 or "runtime error" in result.stderr:
            sys.stderr.write(result.stderr)
            return False
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--native", action="store_true", help="build the native runners only")
    parser.add_argument("--test", action="store_true", help="build the native runners and smoke-test every app")
    parser.add_argument("--app", help="only this appid")
    args = parser.parse_args()

    apps = load_apps()
    if args.app:
        apps = [a for a in apps if a["appid"] == args.app]
        if not apps:
            sys.exit(f"unknown appid {args.app}")

    if args.native or args.test:
        ok = strict_check(apps) if args.test else True
        for app in apps:
            binary = build_native(app)
            print(f"native  {app['appid']:<20} {binary.relative_to(ROOT)}")
            if args.test:
                passed = smoke_test(app, binary)
                ok &= passed
                print(f"smoke   {app['appid']:<20} {'ok' if passed else 'FAILED'}")
        sys.exit(0 if ok else 1)

    wasm_files = []
    for app in apps:
        wasm = build_wasm(app)
        wasm_files.append(wasm)
        print(f"wasm    {app['appid']:<20} {wasm.stat().st_size // 1024} KB")
    out = build_html(apps, wasm_files)
    print(f"html    {out.relative_to(ROOT)} ({out.stat().st_size // 1024} KB)")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Build the Flipverse emulator page and its tests from the apps' real C sources.

    python3 emulator/build.py            # WebAssembly + emulator/dist/flipverse-emulator.html
    python3 emulator/build.py --native   # native runners (ASan + UBSan) in emulator/build/native/
    python3 emulator/build.py --test     # strict compile like ufbt, sky maths vs PyEphem,
                                         # native smoke tests, WebAssembly = native check

The apps are read from application.fam, so the emulator always builds what ufbt builds,
plus the example apps of emulator/examples. Every app runs its real entry point on the
Flipverse runtime (emulator/runtime); emulator/flipemu.py does the compiling and is also
the tool for running any other app (see emulator/README.md).
"""

import argparse
import base64
import datetime
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import flipemu

EMU = Path(__file__).resolve().parent
ROOT = EMU.parent
BUILD = EMU / "build"
DIST = EMU / "dist"
EXAMPLES = EMU / "examples"


def flipverse_apps():
    return flipemu.find_apps(ROOT)


def example_apps():
    apps = []
    for fam in sorted(EXAMPLES.glob("*/application.fam")):
        apps += flipemu.find_apps(fam.parent)
    return apps


def git(*args):
    try:
        return subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True, check=True).stdout.strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return ""


def sd_defaults():
    """Files copied to the emulated SD card on first launch (same place as on the Flipper)."""
    files = {}
    for txt in sorted((ROOT / "data").glob("tle*.txt")):
        files["/ext/apps_data/flipverse/" + txt.name] = base64.b64encode(txt.read_bytes()).decode()
    for table in sorted((ROOT / "data" / "tides").glob("*")):  # tables de marees de Marlin
        files["/ext/apps_data/flipverse/tides/" + table.name] = base64.b64encode(table.read_bytes()).decode()
    return files


def quiet(line):
    if line.startswith("note:"):
        return
    print("        " + line.replace("\n", "\n        "))


def build_page(specs, examples):
    apps = []
    for spec, group in [(s, "flipverse") for s in specs] + [(s, "examples") for s in examples]:
        wasm, meta = flipemu.build_wasm(spec, BUILD / "wasm" / spec.appid, log=quiet)
        payload = flipemu.app_payload(wasm, meta)
        payload["group"] = group
        apps.append(payload)
        print(f"wasm    {spec.appid:<20} {len(wasm) // 1024} KB")
    payload = {
        "mode": "flipverse",
        "apps": apps,
        "sd": sd_defaults(),
        "build": {
            "version": flipemu.VERSION,
            "commit": git("rev-parse", "--short", "HEAD"),
            "branch": git("rev-parse", "--abbrev-ref", "HEAD"),
            "dirty": bool(git("status", "--porcelain", "--untracked-files=no")),
            "date": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC"),
        },
    }
    fragment = flipemu.page(payload)
    DIST.mkdir(parents=True, exist_ok=True)
    out = DIST / "flipverse-emulator.html"
    out.write_text(flipemu.standalone(fragment), encoding="utf-8")
    # Meme page sans squelette, pour la publier comme artifact claude.ai
    (BUILD / "flipverse-emulator.fragment.html").write_text(fragment, encoding="utf-8")
    return out


def build_native(spec):
    exe = flipemu.build_native(spec, BUILD / "obj" / spec.appid, log=quiet)
    out = BUILD / "native" / spec.appid
    out.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(exe, out)
    return out


# Memes avertissements que la chaine du firmware (ufbt compile avec -Werror) : 32 bits comme
# l'ARM du Flipper, sans _FORTIFY_SOURCE, pour que -Wformat-truncation raisonne pareil.
STRICT_FLAGS = [
    "-m32", "-std=gnu17", "-Os", "-U_FORTIFY_SOURCE", "-D_FORTIFY_SOURCE=0", "-funsigned-char",
    "-Wall", "-Wextra", "-Werror", "-Wdouble-promotion", "-Wundef", "-Wredundant-decls",
    "-Wno-unused-parameter",
]


def strict_check(specs):
    """Compiles every app source like the firmware toolchain would; returns False on any error."""
    probe = subprocess.run(["gcc", "-m32", "-x", "c", "-c", "-o", os.devnull, "-"], input="int x;", capture_output=True, text=True)
    if probe.returncode != 0:
        print("strict  skipped: gcc -m32 is not available (Debian, Ubuntu: apt install gcc-multilib)")
        return True
    ok, count = True, 0
    with tempfile.TemporaryDirectory() as tmp:
        for spec in specs:
            gen = Path(tmp) / spec.appid
            gen.mkdir()
            flipemu.gen_icons(spec, gen)
            for src in spec.sources:
                count += 1
                result = subprocess.run(
                    ["gcc", *STRICT_FLAGS, *flipemu.includes([gen, *spec.include_paths, src.parent, EMU / "sdk"]),
                     f'-DAPPID="{spec.appid}"', "-c", src, "-o", os.devnull],
                    capture_output=True, text=True)
                if result.returncode != 0:
                    ok = False
                    sys.stderr.write(result.stderr)
    print(f"strict  {count} files {'ok' if ok else 'FAILED'}")
    return ok


# Le materiel simule est debranche puis rebranche en plein milieu : les apps a capteur doivent
# s'en remettre (les autres ne le voient pas)
SMOKE = ["shot:{shots}/{appid}.png", "fuzz:400", "restart", "sim:unplug=1", "fuzz:150", "sim:unplug=0", "fuzz:250"]
# Parcours compare entre WebAssembly et natif : memes touches, memes horloges, meme hasard
COMPARE = ["wait:4", "dump:{out}/0.bin", "ok", "wait:10", "dump:{out}/1.bin", "down", "down", "ok", "wait:20",
           "dump:{out}/2.bin", "fuzz:60", "dump:{out}/3.bin"]


def fresh_sd(path):
    if path.exists():
        shutil.rmtree(path)
    (path / "apps_data" / "flipverse").mkdir(parents=True)
    for txt in (ROOT / "data").glob("tle*.txt"):
        shutil.copy(txt, path / "apps_data" / "flipverse" / txt.name)
    shutil.copytree(ROOT / "data" / "tides", path / "apps_data" / "flipverse" / "tides")


def smoke_test(spec, binary):
    sd = BUILD / "sd-test" / spec.appid
    for seed in (1, 2, 3):
        fresh_sd(sd)
        steps = [s.format(shots=BUILD / "shots", appid=spec.appid) for s in SMOKE]
        result = subprocess.run([binary, "--quiet", "--sd", sd, "--seed", str(seed), *steps], capture_output=True, text=True)
        if result.returncode != 0 or "runtime error" in result.stderr or "ERROR: AddressSanitizer" in result.stderr:
            sys.stderr.write(result.stderr)
            return False
    return True


def compare_test(spec, binary):
    """Same key script natively and in WebAssembly (Node): the frames must be identical."""
    wasm = BUILD / "wasm" / spec.appid / f"{spec.appid}.wasm"
    out = BUILD / "compare" / spec.appid
    frames = {}
    for kind in ("native", "wasm"):
        d = out / kind
        d.mkdir(parents=True, exist_ok=True)
        sd = out / f"sd-{kind}"
        fresh_sd(sd)
        steps = [s.format(out=d) for s in COMPARE]
        if kind == "native":
            cmd = [binary, "--quiet", "--seed", "5", "--sd", sd, *steps]
        else:
            cmd = ["node", EMU / "tests" / "wasm_run.js", wasm, "--seed", "5", "--sd", sd, *steps]
        result = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
        if result.returncode != 0:
            sys.stderr.write(result.stderr)
            return False
        frames[kind] = [(d / f"{i}.bin").read_bytes() for i in range(4)]
    for i, (a, b) in enumerate(zip(frames["native"], frames["wasm"])):
        if a != b:
            diff = sum(bin(x ^ y).count("1") for x, y in zip(a, b))
            print(f"compare {spec.appid}: frame {i} differs ({diff} pixels)")
            return False
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--native", action="store_true", help="build the native runners only")
    parser.add_argument("--test", action="store_true", help="build everything and run the tests")
    parser.add_argument("--app", help="only this appid")
    args = parser.parse_args()

    try:
        specs, examples = flipverse_apps(), example_apps()
        if args.app:
            specs = [s for s in specs if s.appid == args.app]
            examples = [s for s in examples if s.appid == args.app]
            if not specs and not examples:
                sys.exit(f"unknown appid {args.app}")
        everything = specs + examples

        if args.native or args.test:
            ok = True
            if args.test:
                ok &= strict_check(everything)
                # Calculs des apps contre des references (PyEphem, catalogues, formules publiees) :
                # chaque tests/*_test.py compile son pilote C et s'ignore lui-meme s'il lui manque
                # une dependance
                for test in sorted((EMU / "tests").glob("*_test.py")):
                    ok &= subprocess.run([sys.executable, str(test)]).returncode == 0
                out = build_page(specs, examples)
                print(f"html    {out.relative_to(ROOT)} ({out.stat().st_size // 1024} KB)")
            node = shutil.which("node")
            for spec in everything:
                binary = build_native(spec)
                print(f"native  {spec.appid:<20} {binary.relative_to(ROOT)}")
                if args.test:
                    passed = smoke_test(spec, binary)
                    ok &= passed
                    print(f"smoke   {spec.appid:<20} {'ok' if passed else 'FAILED'}")
                    if node:
                        same = compare_test(spec, binary)
                        ok &= same
                        print(f"compare {spec.appid:<20} {'ok (WebAssembly = native)' if same else 'FAILED'}")
            if args.test and not node:
                print("compare skipped: Node.js is not installed")
            sys.exit(0 if ok else 1)

        out = build_page(specs, examples)
        print(f"html    {out.relative_to(ROOT)} ({out.stat().st_size // 1024} KB)")
    except flipemu.BuildError as e:
        sys.exit(f"error: {e}")


if __name__ == "__main__":
    main()

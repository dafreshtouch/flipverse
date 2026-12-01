#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks the big screen link (src/deck.c) against the emulator's Flipverse Deck
(runtime/sim_deck.c), the case's side of src/deck_proto.h, in a real app (Flippywood):
- with Big screen ON the case shows exactly the Flipper's screen, through FULL and DELTA
  packets, and the menu says ON;
- the case's buttons do what the Flipper's do: the same presses give the same screen, and
  the Flipper's own keys keep working while the case is linked;
- unplugged, the menu says Wait after the timeout; plugged back, the link comes back by itself;
- the choice is remembered: the next launch links straight away, and Back on the case leaves
  the app like Back on the Flipper.
Run by `python3 emulator/build.py --test`, or alone: python3 emulator/tests/deck_test.py
"""

import pathlib
import subprocess
import sys
import tempfile

EMU = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(EMU))
import flipemu  # noqa: E402

APP = "flippywood"
# Menu principal de Flippywood : Movie props, Boot simulator, On set, Sound, Theme, Big screen
TO_BIG_SCREEN = ["down"] * 5
LINK = TO_BIG_SCREEN + ["ok", "wait:30"]
KEY = {"up": 1, "down": 2, "right": 3, "left": 4, "ok": 5, "back": 6}  # valeurs de sim:deck_key


def main():
    spec = next((s for s in flipemu.find_apps(EMU.parent) if s.appid == APP), None)
    if spec is None:
        print(f"deck    skipped: no {APP} in application.fam")
        return 0
    try:
        exe = flipemu.build_native(spec, EMU / "build" / "obj" / APP, log=lambda line: None)
    except flipemu.BuildError as e:
        print(f"deck    FAILED to build: {e}")
        return 1

    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)

        def run(name, steps, sd=None):
            sd = sd or tmp / ("sd-" + name)
            proc = subprocess.run([str(exe), "--quiet", "--sd", str(sd), *steps], capture_output=True, text=True)
            if proc.returncode != 0:
                errors = [l for l in proc.stderr.splitlines() if "makecontext" not in l]
                failures.append(f"{name}: exit {proc.returncode} {' / '.join(errors)[-300:]}")
            return proc.returncode == 0

        def frame(name):
            path = tmp / (name + ".bin")
            return path.read_bytes() if path.exists() else b""

        # Lien, ecran recopie a l'identique, etat ON dans le menu
        run("link", LINK + ["expect:deck_link=1", "expect:deck_frames>=1", "expect:deck_match=1"])

        # Memes appuis par le boitier et par le Flipper : meme ecran (Haut sur Theme, OK le bascule,
        # puis Droite ouvre une page)
        moves = ["up", "ok", "up", "up", "up", "right"]
        deck_steps = [s for k in moves for s in (f"sim:deck_key={KEY[k]}", "wait:4")]
        run("deck-keys", LINK + [f"dump:{tmp / 'start.bin'}"] + deck_steps +
            ["wait:10", f"dump:{tmp / 'deck.bin'}", "expect:deck_match=1"])
        run("flipper-keys", LINK + [s for k in moves for s in (k, "wait:3")] +
            ["wait:10", f"dump:{tmp / 'flipper.bin'}", "expect:deck_match=1"])
        if frame("deck") != frame("flipper"):
            failures.append("the case's keys and the Flipper's keys give different screens")
        if frame("deck") == frame("start"):
            failures.append("the case's keys did nothing")

        # Debranche puis rebranche
        run("unplug", LINK + ["sim:deck=0", "wait:60", "expect:deck_link=0", "sim:deck=1", "wait:30",
                              "expect:deck_link=1", "expect:deck_match=1"])

        # Option memorisee, Retour du boitier pour quitter
        sd = tmp / "sd-remember"
        run("remember-1", LINK + ["back"], sd)
        run("remember-2", ["wait:30", "expect:deck_link=1", "expect:deck_match=1",
                           f"sim:deck_key={KEY['back']}", "wait:20", "expect:deck_link=0"], sd)

    if failures:
        for f in failures:
            print(f"deck    FAILED {f}")
        return 1
    print("deck    ok (screen mirrored, case keys = Flipper keys, unplug, remembered)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

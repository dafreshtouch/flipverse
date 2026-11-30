#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Prepare le prototype 3D interactif du Flipverse Deck (deck/prototype/).

- Exporte chaque piece du boitier en place depuis OpenSCAD (parts "proto_..."),
  puis les reunit dans deck/prototype/deck.gltf.json (glTF, donnees integrees),
  un noeud nomme par piece.
- Copie les apps compilees par l'emulateur (emulator/build/wasm/*.wasm) dans
  deck/prototype/apps/.

Prerequis : openscad, pip install trimesh, et python3 emulator/build.py pour les .wasm.
Usage : python3 deck/tools/make_prototype.py
"""

import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import trimesh

ROOT = Path(__file__).resolve().parents[2]
SCAD = ROOT / "deck" / "case" / "flipverse_deck.scad"
OUT = ROOT / "deck" / "prototype"
WASM = ROOT / "emulator" / "build" / "wasm"

# Nom du noeud dans le GLB : part OpenSCAD
PARTS = {
    "front": "proto_front",
    "back": "proto_back",
    "bezel": "proto_bezel",
    "carrier": "proto_carrier",
    "dpad": "proto_dpad",
    "ok": "proto_ok",
    "back_btn": "proto_back_btn",
    "mode": "proto_mode",
    "stripes": "proto_stripes",
    "logo": "proto_logo",
    "glass": "proto_glass",
    "pcb": "proto_pcb",
    "switches": "proto_switches",
    "esp": "proto_esp",
    "usb": "proto_usb",
}


def export(part, path):
    cmd = ["openscad", "-o", str(path), "-D", f'part="{part}"', str(SCAD)]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0 or not path.exists():
        sys.exit(f"openscad a echoue pour {part} :\n{result.stderr}")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    scene = trimesh.Scene()
    with tempfile.TemporaryDirectory() as tmp:
        for name, part in PARTS.items():
            stl = Path(tmp) / f"{name}.stl"
            export(part, stl)
            mesh = trimesh.load(stl, force="mesh")
            mesh.merge_vertices()
            # Aretes vives au-dela de 35 degres, surfaces courbes lissees
            mesh = trimesh.graph.smooth_shade(mesh, angle=0.6)
            scene.add_geometry(mesh, node_name=name, geom_name=name)
            print(f"{name:10s} {len(mesh.faces):6d} triangles")
    # glTF en JSON plutot que .glb : les pages publiees ne servent que des types web courants
    files = trimesh.exchange.gltf.export_gltf(scene, include_normals=True, embed_buffers=True)
    gltf = OUT / "deck.gltf.json"
    gltf.write_bytes(files["model.gltf"])
    print(f"ok : {gltf.relative_to(ROOT)} ({gltf.stat().st_size // 1024} Ko)")

    apps = OUT / "apps"
    shutil.rmtree(apps, ignore_errors=True)
    apps.mkdir()
    # Seulement les apps du manifeste : build/wasm peut garder d'anciennes apps
    appids = re.findall(r'appid="([^"]+)"', (ROOT / "application.fam").read_text(encoding="utf-8"))
    wasm = [WASM / f"{a}.wasm" for a in appids if (WASM / f"{a}.wasm").exists()]
    if not wasm:
        sys.exit("pas de .wasm : lance d'abord python3 emulator/build.py")
    for f in wasm:
        shutil.copy2(f, apps / f.name)
    print(f"ok : {len(wasm)} apps dans {apps.relative_to(ROOT)}")
    # Image de secours si le navigateur n'a pas WebGL
    shutil.copy2(ROOT / "deck" / "img" / "deck_front.png", OUT / "deck_front.png")


if __name__ == "__main__":
    main()

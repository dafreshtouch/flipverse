#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Apercus du Flippywood Deck.

- Recupere des images 128 x 64 dans les captures de docs/screens/ (affichees x3).
- Ecrit deck/case/screen_frame.scad : pixels allumes de l'image d'exemple, pour le rendu 3D.
- Simule l'affichage du firmware (deck/firmware/src/main.cpp) : deck/img/screen_*.png.

Usage : python3 deck/tools/make_previews.py   (Pillow requis)
"""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT_IMG = ROOT / "deck" / "img"
OUT_SCAD = ROOT / "deck" / "case" / "screen_frame.scad"

# Captures : (fichier, coin haut-gauche de l'image x3)
FRAMES = {
    "docking_approach": ("docking.png", (804, 56)),
    "docking_final": ("docking.png", (408, 278)),
    "docking_docked": ("docking.png", (804, 278)),
}

# Memes couleurs que le firmware : (fond eclaire, encre)
PALETTES = {
    "PHOSPHOR": (0x6CFF3C, 0x031203),
    "AMBER": (0xFFB020, 0x160A00),
    "FLIPPER": (0xFF8C1A, 0x1A0C00),
    "ICE": (0x7FE3FF, 0x02121A),
    "PAPER": (0xE6E0CC, 0x1C1A16),
    "SYNTH": (0xFF5AD2, 0x12001C),
}

W, H, S = 480, 320, 3
SW, SH = 128 * S, 64 * S
X0, Y0 = (W - SW) // 2, (H - SH) // 2


def rgb(c):
    return ((c >> 16) & 255, (c >> 8) & 255, c & 255)


def mix(a, b, t):  # t/256 de a
    return tuple((x * t + y * (256 - t)) >> 8 for x, y in zip(rgb(a), rgb(b)))


def grab(name):
    """Image 128 x 64 : True = pixel noir du Flipper (encre)."""
    file, (x0, y0) = FRAMES[name]
    im = Image.open(ROOT / "docs" / "screens" / file).convert("RGB")
    px = im.load()
    return [[sum(px[x0 + 3 * x + 1, y0 + 3 * y + 1]) < 200 for x in range(128)] for y in range(64)]


def write_scad(fb):
    runs = []
    for y in range(64):
        x = 0
        while x < 128:
            if not fb[y][x]:
                start = x
                while x < 128 and not fb[y][x]:
                    x += 1
                runs.append((start, y, x - start))
            else:
                x += 1
    lines = ",\n".join(f"    [{a}, {b}, {c}]" for a, b, c in runs)
    OUT_SCAD.write_text(
        "// Genere par deck/tools/make_previews.py : pixels eclaires d'une image du jeu Docking\n"
        "// SPDX-FileCopyrightText: 2026 dafreshtouch\n"
        "// SPDX-License-Identifier: MIT\n"
        "// [x, y, longueur], y vers le bas, pour l'apercu 3D du boitier.\n"
        f"screen_runs = [\n{lines}\n];\n"
    )


def font(size):
    for name in ("DejaVuSansMono-Bold.ttf", "LiberationMono-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default()


def render(fb, palette="PHOSPHOR", style="scanlines", status="DOCKING"):
    lit_c, ink_c = PALETTES[palette]
    lit, ink = rgb(lit_c), rgb(ink_c)
    dim = mix(lit_c, 0, 96)
    im = Image.new("RGB", (W, H), (0, 0, 0))
    d = ImageDraw.Draw(im)

    # Un pixel du Flipper agrandi, comme build_patterns() du firmware
    def pattern(on_lit):
        pat = []
        for r in range(S):
            row = []
            for c in range(S):
                a, b = lit, ink
                edge = r == S - 1 or (style == "dots" and c == S - 1)
                if style == "scanlines" and edge:
                    a = mix(lit_c, ink_c, 150)
                if style == "dots" and edge:
                    a, b = mix(lit_c, ink_c, 90), mix(lit_c, ink_c, 12)
                row.append(a if on_lit else b)
            pat.append(row)
        return pat

    pl, pi = pattern(True), pattern(False)
    px = im.load()
    for y in range(64):
        for x in range(128):
            pat = pi if fb[y][x] else pl
            for r in range(S):
                for c in range(S):
                    px[X0 + x * S + c, Y0 + y * S + r] = pat[r][c]

    # Bandeaux
    f = font(16)
    ty = 20
    d.text((X0, ty), "FLIPPYWOOD", fill=lit, font=f)
    sx = X0 + 11 * 12
    for i in range(4):
        x = sx + i * 8
        d.polygon([(x + 5, ty), (x + 8, ty), (x + 3, ty + 15), (x, ty + 15)], fill=(255, 140, 26))
    tw = d.textlength(status, font=f)
    d.text((X0 + SW - tw - 20, ty), status, fill=lit, font=f)
    d.ellipse((X0 + SW - 12, ty + 2, X0 + SW, ty + 14), fill=lit)
    d.rounded_rectangle((X0 - 5, Y0 - 5, X0 + SW + 4, Y0 + SH + 4), radius=5, outline=dim)
    return im


def main():
    OUT_IMG.mkdir(parents=True, exist_ok=True)
    frames = {name: grab(name) for name in FRAMES}
    write_scad(frames["docking_approach"])

    render(frames["docking_approach"]).resize((W * 2, H * 2), Image.NEAREST).save(OUT_IMG / "screen_docking.png")

    # Planche : trois palettes et trois styles
    combos = [
        ("docking_approach", "PHOSPHOR", "scanlines"),
        ("docking_final", "AMBER", "flat"),
        ("docking_docked", "ICE", "dots"),
    ]
    sheet = Image.new("RGB", (W * 3 + 40, H + 20), (24, 24, 24))
    for i, (name, pal, sty) in enumerate(combos):
        sheet.paste(render(frames[name], pal, sty), (10 + i * (W + 10), 10))
    sheet.save(OUT_IMG / "screen_styles.png")
    print("ok :", OUT_SCAD.relative_to(ROOT), "et deck/img/")


if __name__ == "__main__":
    main()

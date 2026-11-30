#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Flipverse emulator: run your own Flipper Zero app in a browser, or headless.

    python3 emulator/flipemu.py build path/to/my_app          # my_app/dist/emulator/<appid>.html and .wasm
    python3 emulator/flipemu.py serve path/to/my_app          # http://localhost:8000, rebuilds on save
    python3 emulator/flipemu.py run   path/to/my_app ok down shot:menu.png
                                                              # native run (AddressSanitizer), key script

The app folder is the one with application.fam, as for ufbt. The same C sources are
compiled against the Flipverse runtime (emulator/runtime): furi threads, queues, mutexes
and timers, the GUI with view ports, ViewDispatcher, SceneManager and the usual modules,
notifications, storage on an emulated SD card and dialogs. PNG files from fap_icon_assets
become I_<name> icons as with fbt. A function the runtime does not have (GPIO, Sub-GHz,
NFC...) still links: calling it logs "not emulated" and returns 0.

Needs clang and lld with the wasm32 target, a WASI sysroot and Binaryen (Debian, Ubuntu:
apt install clang lld wasi-libc libclang-rt-dev-wasm32 binaryen), and gcc for `run`.
"""

import argparse
import base64
import datetime
import http.server
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
import zlib
from dataclasses import dataclass, field
from pathlib import Path

EMU = Path(__file__).resolve().parent
ROOT = EMU.parent
CACHE = EMU / "build" / "cache"
RUNTIME_SOURCES = sorted((EMU / "runtime").glob("*.c")) + sorted((EMU / "runtime" / "modules").glob("*.c"))
U8G2_SOURCES = sorted((EMU / "third_party" / "u8g2").glob("*.c"))
RUNTIME_INCLUDES = [EMU / "sdk", EMU / "runtime", EMU / "third_party" / "u8g2"]
VERSION = (ROOT / "VERSION").read_text().strip() if (ROOT / "VERSION").exists() else "dev"

WASM_CC = ["clang", "--target=wasm32-wasi", "--sysroot=/usr"]
WASM_CFLAGS = ["-O2", "-std=gnu17", "-funsigned-char", "-fno-exceptions"]
NATIVE_CC = ["gcc"]
NATIVE_CFLAGS = ["-O1", "-g", "-std=gnu17", "-funsigned-char", "-Wno-format-truncation", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
WARNINGS = ["-Wall", "-Wextra", "-Wno-unused-parameter"]


class BuildError(Exception):
    pass


# ---------- application.fam ----------

@dataclass
class AppSpec:
    appid: str
    name: str
    entry: str
    app_dir: Path
    sources: list
    version: str = ""
    category: str = ""
    description: str = ""
    author: str = ""
    stack: int = 2048
    icon: Path = None
    icon_assets: Path = None
    file_assets: Path = None
    cdefines: list = field(default_factory=list)
    include_paths: list = field(default_factory=list)


def load_fam(fam):
    """Reads an application.fam (Python syntax) and returns its App(...) definitions."""
    apps = []

    class FlipperAppType:
        def __getattr__(self, name):
            return name

    def App(**kwargs):
        apps.append(kwargs)

    code = fam.read_text(encoding="utf-8")
    exec(compile(code, str(fam), "exec"), {"App": App, "FlipperAppType": FlipperAppType()})
    return apps


SKIP_DIRS = {"build", "dist", ".git", ".github", ".ufbt", "lib", "node_modules", "emulator"}


def glob_sources(app_dir, patterns):
    found = []
    for pattern in patterns:
        if "/" in pattern or not any(ch in pattern for ch in "*?["):
            found += [p for p in sorted(app_dir.glob(pattern)) if p.is_file()]
            continue
        for path in sorted(app_dir.rglob(pattern)):
            parts = set(path.relative_to(app_dir).parts[:-1])
            if path.is_file() and path.suffix in (".c", ".cpp", ".cc") and not parts & SKIP_DIRS:
                found.append(path)
    unique = []
    for path in found:
        if path.suffix == ".c" and path not in unique:
            unique.append(path)
    return unique


def app_spec(app, app_dir):
    sources = glob_sources(app_dir, app.get("sources", ["*.c*"]))
    if not sources:
        raise BuildError(f"{app['appid']}: no C sources found in {app_dir}")

    def folder(key):
        value = app.get(key)
        return (app_dir / value) if value else None

    defines = []
    for d in app.get("cdefines", []):
        defines.append(f"{d[0]}={d[1]}" if isinstance(d, (tuple, list)) else str(d))
    version = app.get("fap_version", "")
    if isinstance(version, (tuple, list)):
        version = ".".join(str(v) for v in version)
    return AppSpec(
        appid=app["appid"],
        name=app.get("name", app["appid"]),
        entry=app["entry_point"],
        app_dir=app_dir,
        sources=sources,
        version=str(version),
        category=app.get("fap_category", ""),
        description=app.get("fap_description", ""),
        author=app.get("fap_author", ""),
        stack=int(app.get("stack_size", 2048)),
        icon=folder("fap_icon"),
        icon_assets=folder("fap_icon_assets"),
        file_assets=folder("fap_file_assets"),
        cdefines=defines,
        include_paths=[app_dir / p for p in app.get("fap_include_paths", ["."])],
    )


def find_apps(path, appid=None):
    path = Path(path).resolve()
    fam = path if path.name == "application.fam" else path / "application.fam"
    if not fam.exists():
        raise BuildError(f"no application.fam in {path}")
    apps = [a for a in load_fam(fam) if "entry_point" in a]
    if appid:
        apps = [a for a in apps if a["appid"] == appid]
    if not apps:
        raise BuildError(f"no app {'named ' + appid + ' ' if appid else ''}with an entry_point in {fam}")
    return [app_spec(a, fam.parent) for a in apps]


# ---------- Icons (PNG to XBM, like fbt) ----------

def read_png(path):
    """Minimal PNG decoder: returns (width, height, rows of grey levels 0..255)."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise BuildError(f"{path}: not a PNG file")
    pos, idat, palette = 8, b"", None
    width = height = depth = ctype = interlace = 0
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", chunk)
        elif kind == b"PLTE":
            palette = [tuple(chunk[i:i + 3]) for i in range(0, len(chunk), 3)]
        elif kind == b"IDAT":
            idat += chunk
    if interlace:
        raise BuildError(f"{path}: interlaced PNG files are not supported, save it without interlacing")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ctype]
    bits = depth * channels
    stride = (width * bits + 7) // 8
    bpp = max(1, bits // 8)
    raw = zlib.decompress(idat)
    rows, prev = [], bytearray(stride)
    for y in range(height):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if f == 1:
                line[i] = (line[i] + a) & 0xFF
            elif f == 2:
                line[i] = (line[i] + b) & 0xFF
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 0xFF
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 0xFF
        prev = line
        grey = []
        for x in range(width):
            if depth < 8:
                byte = line[(x * depth) // 8]
                shift = 8 - depth - (x * depth) % 8
                v = (byte >> shift) & ((1 << depth) - 1)
                if ctype == 3:
                    r, g, b = palette[v]
                    grey.append((r * 299 + g * 587 + b * 114) // 1000)
                else:
                    grey.append(v * 255 // ((1 << depth) - 1))
                continue
            step = channels * (depth // 8)
            px = line[x * step:(x + 1) * step:depth // 8]
            if ctype == 3:
                r, g, b = palette[px[0]]
            elif ctype in (0, 4):
                r = g = b = px[0]
            else:
                r, g, b = px[0], px[1], px[2]
            grey.append((r * 299 + g * 587 + b * 114) // 1000)
        rows.append(grey)
    return width, height, rows


def png_to_xbm(path):
    """Black pixels become set bits (drawn), like fbt's convert("1") then invert."""
    width, height, rows = read_png(path)
    out = bytearray()
    for row in rows:
        for x0 in range(0, width, 8):
            byte = 0
            for bit in range(8):
                x = x0 + bit
                if x < width and row[x] < 128:
                    byte |= 1 << bit
            out.append(byte)
    return width, height, bytes(out)


def c_ident(name):
    return re.sub(r"\W", "_", name)


def c_bytes(data):
    return ",".join(f"0x{b:02x}" for b in data)


def gen_icons(spec, gen):
    """<appid>_icons.h and .c from fap_icon_assets: I_<file> icons, A_<folder> animations."""
    header = [
        "/* Generated by emulator/flipemu.py from fap_icon_assets */",
        "#pragma once",
        "#include <gui/icon.h>",
        "",
    ]
    source = ['/* Generated by emulator/flipemu.py from fap_icon_assets */', '#include "icon_i.h"', ""]
    names = set()
    folder = spec.icon_assets
    if folder and folder.is_dir():
        for png in sorted(folder.glob("*.png")):
            w, h, data = png_to_xbm(png)
            name = "I_" + c_ident(png.stem)
            source += [
                f"static const uint8_t {name}_0[] = {{{c_bytes(data)}}};",
                f"static const uint8_t* const {name}_frames[] = {{{name}_0}};",
                f"const Icon {name} = {{.width = {w}, .height = {h}, .frame_count = 1, .frame_rate = 0, .frames = {name}_frames}};",
            ]
            header.append(f"extern const Icon {name};")
            names.add(name)
        for anim in sorted(p for p in folder.iterdir() if p.is_dir()):
            frames = sorted(anim.glob("frame_*.png"), key=lambda p: int(re.sub(r"\D", "", p.stem) or 0))
            if not frames:
                continue
            rate_file = anim / "frame_rate"
            rate = int(rate_file.read_text().strip()) if rate_file.exists() else 4
            name = "A_" + c_ident(anim.name)
            refs = []
            w = h = 0
            for i, png in enumerate(frames):
                w, h, data = png_to_xbm(png)
                source.append(f"static const uint8_t {name}_{i}[] = {{{c_bytes(data)}}};")
                refs.append(f"{name}_{i}")
            source += [
                f"static const uint8_t* const {name}_frames[] = {{{', '.join(refs)}}};",
                f"const Icon {name} = {{.width = {w}, .height = {h}, .frame_count = {len(frames)}, .frame_rate = {rate}, .frames = {name}_frames}};",
            ]
            header.append(f"extern const Icon {name};")
            names.add(name)
    (gen / f"{spec.appid}_icons.h").write_text("\n".join(header) + "\n")
    (gen / f"{spec.appid}_icons.c").write_text("\n".join(source) + "\n")
    return names


def gen_placeholders(names, gen):
    """Firmware icons the app uses but the emulator does not ship: drawn as dotted frames."""
    lines = ['/* Generated by emulator/flipemu.py: firmware icons drawn as placeholders */', '#include "icon_i.h"', ""]
    for name in sorted(names):
        m = re.search(r"_(\d+)x(\d+)$", name)
        w, h = (int(m.group(1)), int(m.group(2))) if m else (10, 10)
        lines.append(f"const Icon {name} = {{.width = {w}, .height = {h}, .frame_count = 1, .placeholder = 1}};")
    path = gen / "emu_placeholders.c"
    path.write_text("\n".join(lines) + "\n")
    return path


def gen_entry(spec, gen):
    path = gen / "emu_entry.c"
    path.write_text(
        "/* Generated by emulator/flipemu.py: the app's entry point for the runtime */\n"
        "#include <stdint.h>\n\n"
        f'const char emu_appid[] = "{spec.appid}";\n'
        f"const uint32_t emu_app_stack_size = {spec.stack};\n"
        f"int32_t {spec.entry}(void* p);\n\n"
        f"int32_t emu_app_main(void* p) {{\n    return {spec.entry}(p);\n}}\n"
    )
    return path


def gen_stubs(names, gen):
    """Native build only: functions the runtime lacks log once and return 0."""
    lines = ["/* Generated by emulator/flipemu.py: functions the emulator does not have */", "void emu_stub_missing(const char* name);", ""]
    for name in sorted(names):
        lines.append(f'long {name}() {{ emu_stub_missing("{name}"); return 0; }}')
    path = gen / "emu_stubs.c"
    path.write_text("\n".join(lines) + "\n")
    return path


def fap_icon_bits(spec):
    """The 10 x 10 menu icon, as hex (rows of 2 bytes), for the emulator's app list."""
    if not spec.icon or not spec.icon.exists():
        return ""
    try:
        w, h, data = png_to_xbm(spec.icon)
    except Exception:
        return ""
    return data.hex() if (w, h) == (10, 10) else ""


def file_assets(spec):
    files = {}
    if spec.file_assets and spec.file_assets.is_dir():
        for path in sorted(spec.file_assets.rglob("*")):
            if path.is_file():
                rel = path.relative_to(spec.file_assets).as_posix()
                files[f"/ext/apps_assets/{spec.appid}/{rel}"] = base64.b64encode(path.read_bytes()).decode()
    return files


# ---------- Compiling ----------

def run(cmd, cwd=None):
    result = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, cwd=cwd)
    return result.returncode, result.stdout + result.stderr


def needs_build(obj, src):
    if not obj.exists():
        return True
    t = obj.stat().st_mtime
    dep = obj.with_suffix(".d")
    if not dep.exists():
        return True
    deps = dep.read_text().replace("\\\n", " ").split(":", 1)[-1].split()
    for d in deps + [str(src)]:
        p = Path(d)
        if not p.exists() or p.stat().st_mtime > t:
            return True
    return False


def compile_all(cc, flags, sources, obj_dir, warnings, log):
    """Compiles changed sources (header dependencies tracked); returns the object files."""
    obj_dir.mkdir(parents=True, exist_ok=True)
    objs, errors = [], []
    for src in sources:
        tag = re.sub(r"[^\w.-]", "_", str(src.relative_to(src.anchor)))[-80:]
        obj = obj_dir / (tag + ".o")
        objs.append(obj)
        if not needs_build(obj, src):
            continue
        code, out = run([*cc, *flags, *warnings, "-MMD", "-c", src, "-o", obj])
        if out.strip():
            log(out.rstrip())
        if code != 0:
            errors.append(src)
    if errors:
        raise BuildError("compile failed: " + ", ".join(str(e) for e in errors))
    return objs


def includes(paths):
    out = []
    for p in paths:
        out += ["-I", p]
    return out


def compile_runtime(kind, log):
    cc, flags = (WASM_CC, WASM_CFLAGS) if kind == "wasm" else (NATIVE_CC, NATIVE_CFLAGS)
    rt = compile_all(cc, flags + includes(RUNTIME_INCLUDES), RUNTIME_SOURCES, CACHE / f"{kind}-runtime", WARNINGS, log)
    u8 = compile_all(cc, flags + includes(RUNTIME_INCLUDES), U8G2_SOURCES, CACHE / f"{kind}-u8g2", [], log)
    return rt + u8


def app_flags(spec, gen):
    flags = includes([gen, *spec.include_paths, spec.app_dir] + RUNTIME_INCLUDES)
    flags += [f'-DAPPID="{spec.appid}"', f'-DFAP_VERSION="{spec.version}"', "-DFURI_EMULATOR=1"]
    flags += [f"-D{d}" for d in spec.cdefines]
    return flags


UNDEF_WASM = re.compile(r"undefined symbol: (\S+)")
UNDEF_NATIVE = re.compile(r"undefined reference to `([^']+)'")
ICON_NAME = re.compile(r"^[IA]_\w+$")


def prepare(spec, build_dir, kind, log):
    gen = build_dir / "gen"
    gen.mkdir(parents=True, exist_ok=True)
    icons = gen_icons(spec, gen)
    entry = gen_entry(spec, gen)
    cc, flags = (WASM_CC, WASM_CFLAGS) if kind == "wasm" else (NATIVE_CC, NATIVE_CFLAGS)
    sources = spec.sources + [gen / f"{spec.appid}_icons.c", entry]
    objs = compile_all(cc, flags + app_flags(spec, gen), sources, build_dir / f"obj-{kind}", WARNINGS, log)
    return gen, icons, objs


def build_wasm(spec, build_dir, log=print):
    """Compiles the app for the browser; returns (wasm bytes, metadata)."""
    rt = compile_runtime("wasm", log)
    gen, icons, objs = prepare(spec, build_dir, "wasm", log)
    link = [*WASM_CC, "-mexec-model=reactor", "-Wl,-z,stack-size=131072", "-Wl,--export=__stack_pointer",
            "-Wl,--export=malloc", "-Wl,--export=free"]
    raw = build_dir / f"{spec.appid}.raw.wasm"
    # Premier passage : la liste des symboles absents
    code, out = run([*link, "-o", raw, *objs, *rt])
    missing = sorted(set(UNDEF_WASM.findall(out))) if code else []
    icon_names = [m for m in missing if ICON_NAME.match(m)]
    extra = []
    if icon_names:
        placeholder = gen_placeholders(icon_names, gen)
        extra = compile_all(WASM_CC, WASM_CFLAGS + app_flags(spec, gen), [placeholder], build_dir / "obj-wasm", [], log)
    code, out = run([*link, "-Wl,--allow-undefined", "-o", raw, *objs, *extra, *rt])
    if code != 0:
        log(out)
        raise BuildError("link failed")
    final = build_dir / f"{spec.appid}.wasm"
    code, out = run(["wasm-opt", raw, "--asyncify", "--pass-arg=asyncify-imports@host.yield", "-O2", "-g", "-o", final])
    if code != 0:
        log(out)
        raise BuildError("wasm-opt (Binaryen) failed; is binaryen installed?")
    data = final.read_bytes()
    stubs = wasm_env_imports(data)
    data_missing = [m for m in missing if m not in stubs and m not in icon_names]
    meta = {
        "appid": spec.appid,
        "name": spec.name,
        "version": spec.version,
        "category": spec.category,
        "description": spec.description,
        "author": spec.author,
        "icon": fap_icon_bits(spec),
        "stubs": stubs,
        "placeholders": icon_names,
        "missing_data": data_missing,
        "assets": file_assets(spec),
        "built": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC"),
        "runtime": VERSION,
    }
    for name in sorted(stubs):
        log(f"note: {name}() is not emulated: it logs a message and returns 0")
    for name in icon_names:
        log(f"note: firmware icon {name} is not shipped with the emulator: drawn as a dotted frame")
    for name in data_missing:
        log(f"warning: {name} is missing: it reads as zeros in the emulator")
    data += custom_section("flipverse", json.dumps(meta, separators=(",", ":")).encode())
    final.write_bytes(data)
    return data, meta


def build_native(spec, build_dir, log=print):
    """Compiles the app with the native runner (ASan + UBSan); returns the executable."""
    rt = compile_runtime("native", log)
    gen, icons, objs = prepare(spec, build_dir, "native", log)
    runner = compile_all(NATIVE_CC, NATIVE_CFLAGS + includes(RUNTIME_INCLUDES), [EMU / "native" / "run.c"], CACHE / "native-runner", WARNINGS, log)
    exe = build_dir / spec.appid
    link = [*NATIVE_CC, "-fsanitize=address,undefined", "-o", exe]
    code, out = run([*link, *objs, *runner, *rt, "-lm"])
    if code == 0:
        return exe
    missing = sorted(set(UNDEF_NATIVE.findall(out)))
    icon_names = [m for m in missing if ICON_NAME.match(m)]
    funcs = [m for m in missing if m not in icon_names]
    extra_src = [gen_stubs(funcs, gen)]
    if icon_names:
        extra_src.append(gen_placeholders(icon_names, gen))
    extra = compile_all(NATIVE_CC, NATIVE_CFLAGS + app_flags(spec, gen) + ["-w"], extra_src, build_dir / "obj-native", [], log)
    code, out = run([*link, *objs, *extra, *runner, *rt, "-lm"])
    if code != 0:
        log(out)
        raise BuildError("link failed")
    return exe


# ---------- WebAssembly helpers ----------

def leb(n):
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        out.append(b | (0x80 if n else 0))
        if not n:
            return bytes(out)


def read_leb(data, pos):
    result = shift = 0
    while True:
        b = data[pos]
        pos += 1
        result |= (b & 0x7F) << shift
        shift += 7
        if not b & 0x80:
            return result, pos


def custom_section(name, payload):
    name_bytes = name.encode()
    body = leb(len(name_bytes)) + name_bytes + payload
    return b"\x00" + leb(len(body)) + body


def wasm_env_imports(data):
    """Functions imported from "env" (the ones the runtime lacks) and their result type."""
    pos, types, result = 8, [], {}
    valtype = {0x7F: "i32", 0x7E: "i64", 0x7D: "f32", 0x7C: "f64"}
    while pos < len(data):
        sid = data[pos]
        size, pos = read_leb(data, pos + 1)
        end = pos + size
        if sid == 1:
            count, p = read_leb(data, pos)
            for _ in range(count):
                p += 1  # 0x60
                n, p = read_leb(data, p)
                p += n
                m, p = read_leb(data, p)
                results = [valtype.get(data[p + i], "?") for i in range(m)]
                p += m
                types.append(results[0] if results else "void")
        elif sid == 2:
            count, p = read_leb(data, pos)
            for _ in range(count):
                n, p = read_leb(data, p)
                module = data[p:p + n].decode()
                p += n
                n, p = read_leb(data, p)
                name = data[p:p + n].decode()
                p += n
                kind = data[p]
                p += 1
                if kind == 0:
                    t, p = read_leb(data, p)
                    if module == "env":
                        result[name] = types[t]
                elif kind == 1:
                    p += 1
                    flags, p = read_leb(data, p)
                    _, p = read_leb(data, p)
                    if flags & 1:
                        _, p = read_leb(data, p)
                elif kind == 2:
                    flags, p = read_leb(data, p)
                    _, p = read_leb(data, p)
                    if flags & 1:
                        _, p = read_leb(data, p)
                elif kind == 3:
                    p += 2
        pos = end
    return result


# ---------- Page ----------

def page(payload):
    """The emulator page (emulator/web) with the runtime and the given apps inside."""
    template = (EMU / "web" / "index.html").read_text(encoding="utf-8")
    runtime_js = (EMU / "web" / "runtime.js").read_text(encoding="utf-8")
    data = json.dumps(payload, separators=(",", ":")).replace("</", "<\\/")
    return template.replace("/*__RUNTIME_JS__*/", runtime_js).replace("__EMULATOR_DATA__", data)


STANDALONE_HEAD = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
</head>
<body>
"""


def standalone(fragment):
    return STANDALONE_HEAD + fragment + "</body>\n</html>\n"


def app_payload(wasm, meta):
    return {**meta, "id": meta["appid"], "wasm": base64.b64encode(wasm).decode()}


# ---------- Commands ----------

def cmd_build(args):
    for spec in find_apps(args.app, args.appid):
        out = Path(args.out) if args.out else spec.app_dir / "dist" / "emulator"
        build_dir = spec.app_dir / "build" / "emulator" / spec.appid
        wasm, meta = build_wasm(spec, build_dir)
        out.mkdir(parents=True, exist_ok=True)
        (out / f"{spec.appid}.wasm").write_bytes(wasm)
        html = out / f"{spec.appid}.html"
        html.write_text(standalone(page({"mode": "dev", "apps": [app_payload(wasm, meta)], "sd": {}})), encoding="utf-8")
        print(f"built   {spec.appid}: {html} ({len(wasm) // 1024} KB of WebAssembly)")
        print(f"        open it in a browser, or drop {spec.appid}.wasm on any Flipverse emulator page")


def cmd_run(args):
    spec = find_apps(args.app, args.appid)[0]
    build_dir = spec.app_dir / "build" / "emulator" / spec.appid
    exe = build_native(spec, build_dir)
    sd = Path(args.sd) if args.sd else build_dir / "sd"
    for path, b64 in file_assets(spec).items():
        target = sd / path[len("/ext/"):]
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(base64.b64decode(b64))
    cmd = [exe, "--sd", sd]
    if args.time:
        cmd += ["--time", args.time]
    cmd += [str(s) for s in args.steps]
    sys.exit(subprocess.run([str(c) for c in cmd]).returncode)


class Watcher:
    """Rebuilds the app when one of its files changes; the page polls /__flipemu/state."""

    def __init__(self, spec):
        self.spec = spec
        self.build_dir = spec.app_dir / "build" / "emulator" / spec.appid
        self.version = 0
        self.wasm = b""
        self.meta = {}
        self.log = ""
        self.ok = False
        self.lock = threading.Lock()

    def snapshot(self):
        files = {}
        for path in self.spec.app_dir.rglob("*"):
            parts = set(path.relative_to(self.spec.app_dir).parts)
            if path.is_file() and not parts & {"build", "dist", ".git"}:
                files[path] = path.stat().st_mtime
        return files

    def build(self):
        lines = []
        try:
            self.spec = find_apps(self.spec.app_dir, self.spec.appid)[0]
            wasm, meta = build_wasm(self.spec, self.build_dir, log=lines.append)
            ok = True
        except BuildError as e:
            lines.append(f"error: {e}")
            wasm, meta, ok = self.wasm, self.meta, False
        with self.lock:
            self.version += 1
            self.wasm, self.meta, self.ok = wasm, meta, ok
            self.log = "\n".join(lines)
        stamp = time.strftime("%H:%M:%S")
        print(f"{stamp} build {self.version}: {'ok' if ok else 'FAILED'}")
        if not ok:
            print(self.log)

    def watch(self):
        seen = self.snapshot()
        while True:
            time.sleep(0.5)
            now = self.snapshot()
            if now != seen:
                seen = now
                self.build()


def cmd_serve(args):
    spec = find_apps(args.app, args.appid)[0]
    watcher = Watcher(spec)
    watcher.build()
    threading.Thread(target=watcher.watch, daemon=True).start()
    html = standalone(page({"mode": "serve", "apps": [], "sd": {}})).encode()

    class Handler(http.server.BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def send(self, code, body, kind):
            self.send_response(code)
            self.send_header("Content-Type", kind)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            path = self.path.split("?")[0]
            with watcher.lock:
                if path in ("/", "/index.html"):
                    self.send(200, html, "text/html; charset=utf-8")
                elif path == "/__flipemu/state":
                    state = {"version": watcher.version, "ok": watcher.ok, "log": watcher.log, "meta": watcher.meta}
                    self.send(200, json.dumps(state).encode(), "application/json")
                elif path == "/__flipemu/app.wasm":
                    self.send(200, watcher.wasm, "application/wasm")
                else:
                    self.send(404, b"not found", "text/plain")

    server = http.server.ThreadingHTTPServer((args.host, args.port), Handler)
    print(f"serving {spec.appid} on http://{args.host}:{args.port} (Ctrl+C to stop); saving a file rebuilds and reloads")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    for name, helptext in (("build", "build a browser page and a .wasm"), ("serve", "serve, rebuild and reload on save"),
                           ("run", "run natively with a key script")):
        p = sub.add_parser(name, help=helptext)
        p.add_argument("app", help="the app folder (with application.fam)")
        p.add_argument("--appid", help="which app, when application.fam has several")
        if name == "build":
            p.add_argument("--out", help="output folder (default: <app>/dist/emulator)")
        if name == "serve":
            p.add_argument("--port", type=int, default=8000)
            p.add_argument("--host", default="127.0.0.1")
        if name == "run":
            p.add_argument("--sd", help="folder used as the SD card")
            p.add_argument("--time", help='start time, "YYYY-MM-DD HH:MM:SS"')
            p.add_argument("steps", nargs="*", help="up down left right ok back long:KEY hold:KEY:MS wait:TICKS shot:FILE.png")
    args = parser.parse_args()
    try:
        {"build": cmd_build, "serve": cmd_serve, "run": cmd_run}[args.command](args)
    except BuildError as e:
        sys.exit(f"error: {e}")


if __name__ == "__main__":
    main()

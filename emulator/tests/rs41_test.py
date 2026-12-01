#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""
Checks the RS41 chain of Sonde Hunter. An encoder written here from the published frame format
(320 bytes, header 86 35 F4 40 93 DF 1A 60, 64-byte XOR whitening, CRC-16/CCITT blocks 0x79,
0x7C, 0x7B, bytes sent LSB first at 4800 baud) builds frames for positions all over the world,
turns them into the level durations a CC1101 would give, with timing jitter, either polarity,
noise between frames and bit errors, and the decoder of the app (src/rs41.c) must give back
the serial, frame number, GPS time, position and velocity, and reject the frames whose
checksums fail. The emulator's own encoder (runtime/sim_rs41.c) must produce the same bytes.
Run by `python3 emulator/build.py --test`, or alone: python3 emulator/tests/rs41_test.py

Without a recording of a real sonde this checks the decoder against our reading of the format;
Sonde Hunter stays experimental until a real flight confirms it.
"""

import math
import pathlib
import random
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
MASK = bytes.fromhex("96833E51B1490898" "3205590EF944C626" "2160C2EA795D6DA1" "5469470CDCE85CF1"
                     "F776827F0799A22C" "937C3063F5102E61" "D0BCB4B606AAF423" "786E3BAEBF7B4CC1")
HEADER = bytes.fromhex("10B6CA11229612F8")  # avant le masque
BIT_US = 1e6 / 4800


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else crc << 1
            crc &= 0xFFFF
    return crc


def encode(nb, serial, week, tow, ecef, vel, sats):
    f = bytearray(320)
    f[0:8] = HEADER
    f[0x38] = 0x0F

    def block(pos, ident, length):
        f[pos], f[pos + 1] = ident, length
        f[pos + 2 + length:pos + 4 + length] = crc16(f[pos + 2:pos + 2 + length]).to_bytes(2, "little")

    f[0x3B:0x3D] = nb.to_bytes(2, "little")
    f[0x3D:0x45] = serial.encode()
    block(0x39, 0x79, 0x28)
    block(0x65, 0x7A, 0x2A)
    f[0x95:0x97] = week.to_bytes(2, "little")
    f[0x97:0x9B] = tow.to_bytes(4, "little")
    block(0x93, 0x7C, 0x1E)
    block(0xB5, 0x7D, 0x59)
    for k in range(3):
        f[0x114 + 4 * k:0x118 + 4 * k] = ecef[k].to_bytes(4, "little", signed=True)
        f[0x120 + 2 * k:0x122 + 2 * k] = vel[k].to_bytes(2, "little", signed=True)
    f[0x126], f[0x127], f[0x128] = sats, 4, 15
    block(0x112, 0x7B, 0x15)
    block(0x12B, 0x76, 0x11)
    return bytes(b ^ MASK[i % 64] for i, b in enumerate(f))


def geodetic_to_ecef(lat, lon, h):
    a, e2 = 6378137.0, 6.69437999014e-3
    p, l = math.radians(lat), math.radians(lon)
    n = a / math.sqrt(1 - e2 * math.sin(p) ** 2)
    return ((n + h) * math.cos(p) * math.cos(l), (n + h) * math.cos(p) * math.sin(l), (n * (1 - e2) + h) * math.sin(p))


def enu_to_ecef(lat, lon, ve, vn, vu):
    p, l = math.radians(lat), math.radians(lon)
    return (-math.sin(l) * ve - math.sin(p) * math.cos(l) * vn + math.cos(p) * math.cos(l) * vu,
            math.cos(l) * ve - math.sin(p) * math.sin(l) * vn + math.cos(p) * math.sin(l) * vu,
            math.cos(p) * vn + math.sin(p) * vu)


def runs_of(bits, rnd, invert):
    """Bits -> (niveau, duree en us) d'un demodulateur, avec de la gigue sur chaque front."""
    out, i, t_prev = [], 0, 0.0
    while i < len(bits):
        j = i
        while j < len(bits) and bits[j] == bits[i]:
            j += 1
        t = j * BIT_US + rnd.gauss(0, 12)
        out.append((bits[i] ^ invert, max(20, int(t - t_prev))))
        t_prev, i = t, j
    return out


def main():
    rnd = random.Random(11)
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        exe = pathlib.Path(tmp) / "rs41_driver"
        cmd = ["gcc", "-std=gnu17", "-O1", "-funsigned-char", "-I", ROOT / "emulator" / "sdk", "-I", ROOT / "src",
               "-I", ROOT / "emulator" / "runtime", "-o", exe, ROOT / "emulator" / "tests" / "rs41_driver.c",
               ROOT / "src" / "rs41.c", ROOT / "emulator" / "runtime" / "sim_rs41.c", ROOT / "emulator" / "runtime" / "sim.c", "-lm"]
        subprocess.run([str(c) for c in cmd], check=True)
        proc = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)

        cases, runs = [], []
        corrupt = set()
        for k in range(40):
            lat, lon, alt = rnd.uniform(-70, 70), rnd.uniform(-180, 180), rnd.uniform(0, 35000)
            ve, vn, vu = rnd.uniform(-40, 40), rnd.uniform(-40, 40), rnd.uniform(-30, 8)
            x = [round(c * 100) for c in geodetic_to_ecef(lat, lon, alt)]
            v = [round(c * 100) for c in enu_to_ecef(lat, lon, ve, vn, vu)]
            unix = 1795000000 + 7 * k
            gps = unix - 315964800 + 18
            nb, serial = 100 + k, "S%07d" % rnd.randrange(10 ** 7)
            frame = encode(nb, serial, gps // 604800, (gps % 604800) * 1000, x, v, 9)
            # La trame de l'emulateur doit etre la meme, octet pour octet
            proc.stdin.write("encode %d %s %d %d %d %d %d %d %d %d 9\n" % (nb, serial, gps // 604800, (gps % 604800) * 1000, *x, *v))
            proc.stdin.flush()
            if proc.stdout.readline().strip() != frame.hex():
                failures.append("frame %d: the emulator's encoder differs" % k)
            bits = [rnd.getrandbits(1) for _ in range(rnd.randrange(50, 600))]  # bruit avant
            bits += [i & 1 for i in range(320)]  # preambule alterne
            start = len(bits)
            bits += [(frame[i // 8] >> (i % 8)) & 1 for i in range(320 * 8)]
            if k % 5 == 4:
                # Erreur dans le bloc de position : la trame passe, sa position non
                bits[start + 0x118 * 8 + 3] ^= 1
                corrupt.add(nb)
            if k % 7 == 6:
                # Erreur dans le bloc 0x79 : la trame est rejetee
                bits[start + 0x40 * 8 + 1] ^= 1
                corrupt.add(-nb)
            runs += runs_of(bits, rnd, invert=k % 3 == 1)
            cases.append((nb, serial, unix, lat, lon, alt, ve, vn, vu))

        proc.stdin.write("runs %d\n" % len(runs))
        proc.stdin.write("".join("%d %d\n" % r for r in runs))
        proc.stdin.flush()
        decoded = {}
        rejected = 0
        while True:
            line = proc.stdout.readline().split()
            if not line or line[0] == "end":
                break
            ok = line[1] == "1"
            if not ok:
                rejected += 1
                continue
            decoded[int(line[2])] = line
        proc.stdin.close()
        proc.wait()

        worst_m, worst_v = 0.0, 0.0
        for nb, serial, unix, lat, lon, alt, ve, vn, vu in cases:
            if -nb in corrupt:
                if nb in decoded:
                    failures.append("frame %d decoded although its 0x79 block is wrong" % nb)
                continue
            d = decoded.get(nb)
            if not d:
                failures.append("frame %d (%s) not decoded" % (nb, serial))
                continue
            _, _, _, ser, time_ok, got_unix, pos_ok, glat, glon, galt, gve, gvn, gvu, sats = d
            if ser != serial or time_ok != "1" or int(got_unix) != unix or (nb not in corrupt and sats != "9"):
                failures.append("frame %d: %s %s %s, want %s %d" % (nb, ser, time_ok, got_unix, serial, unix))
            if nb in corrupt:
                if pos_ok == "1":
                    failures.append("frame %d: position accepted with a bad CRC" % nb)
                continue
            dn = (float(glat) - lat) * 111320
            de = (float(glon) - lon + 540) % 360 - 180
            de *= 111320 * math.cos(math.radians(lat))
            err = math.sqrt(dn * dn + de * de + (float(galt) - alt) ** 2)
            verr = max(abs(float(gve) - ve), abs(float(gvn) - vn), abs(float(gvu) - vu))
            worst_m, worst_v = max(worst_m, err), max(worst_v, verr)
            if pos_ok != "1" or err > 3.0 or verr > 0.05:
                failures.append("frame %d: %s %s %s m, %s %s %s m/s; want %.5f %.5f %.1f, %.2f %.2f %.2f"
                                % (nb, glat, glon, galt, gve, gvn, gvu, lat, lon, alt, ve, vn, vu))

    if failures:
        print("rs41    FAILED")
        for f in failures[:10]:
            print("        " + f)
        sys.exit(1)
    print("rs41    %d frames in noise, both polarities: decoded within %.1f m and %.3f m/s, bad CRCs rejected, "
          "same bytes as the emulator's sonde: ok" % (len(cases), worst_m, worst_v))


if __name__ == "__main__":
    main()

#!/usr/bin/env python3

import struct, subprocess, tempfile
from pathlib import Path

here = Path(__file__).parent
K, W, H = 12, 72, 18

with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(["qlmanage", "-t", "-s", "1200", "-o", tmp, str(here / "akazias.svg")], check=True, capture_output=True)
    subprocess.run(["sips", "-s", "format", "bmp", f"{tmp}/akazias.svg.png", "--out", f"{tmp}/a.bmp"], check=True, capture_output=True)
    b = Path(f"{tmp}/a.bmp").read_bytes()
off, = struct.unpack_from("<I", b, 10)
w, h, _, bpp = struct.unpack_from("<iiHH", b, 18)
n, stride, flip = bpp // 8, (w * bpp // 8 + 3) & ~3, h > 0
h = abs(h)
def px(x, y):
    o = off + ((h - 1 - y) if flip else y) * stride + x * n
    return b[o + 2], b[o + 1], b[o]
out = []
for y in range(H):
    for x in range(W):
        s = [0, 0, 0]
        for j in range(K):
            for i in range(K):
                for c, v in enumerate(px(x * K + i, y * K + j)): s[c] += v
        r, g, bl = (v // (K * K) for v in s)
        out.append((r >> 3) << 11 | (g >> 2) << 5 | bl >> 3)
rows = [", ".join("0x%04X" % v for v in out[y * W:(y + 1) * W]) for y in range(H)]
(here.parent / "firmware" / "src" / "akazias.h").write_text(
    f"const uint8_t AKAZIAS_W = {W}, AKAZIAS_H = {H};\nconst uint16_t AKAZIAS[] PROGMEM = {{\n  " + ",\n  ".join(rows) + "\n};\n")

import zlib
big = b"".join(b"\x00" + b"".join(bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)) * 4 for v in out[y * W:(y + 1) * W]) for y in range(H) for _ in range(4))
ch = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
(here / "akazias-preview.png").write_bytes(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", W * 4, H * 4, 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(big)) + ch(b"IEND", b""))
print("ok", w, h, bpp)

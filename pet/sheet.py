#!/usr/bin/env python3

import runpy, struct, zlib
from pathlib import Path

here = Path(__file__).parent
ROOMS = runpy.run_path(str(here / "decor.py"))["ROOMS"]
K, W, H, GAP, COLS = 2, 320, 208, 8, 2

def sheet(path, cells):
    rows = (len(cells) + 1) // 2
    iw, ih = COLS * W * K + (COLS + 1) * GAP, rows * H * K + (rows + 1) * GAP
    img = [bytearray(b"\x1c\x1a\x26" * iw) for _ in range(ih)]
    for n, (rects, dim, asleep) in enumerate(cells):
        ox, oy = GAP + (n % COLS) * (W * K + GAP), GAP + (n // COLS) * (H * K + GAP)
        for x, y, w, h, c, mode, _ in rects:
            if mode == (2 if dim > 0.3 else 3) or (mode == 5 and (asleep or dim <= 0.3)):
                continue
            a = 0 if mode in (3, 5) else dim * 0.4 if mode == 4 else dim
            c = ((20, 26, 58) if dim else c) if mode == 1 else (int(c[0] * (1 - 0.75 * a)), int(c[1] * (1 - 0.73 * a)), int(c[2] * (1 - 0.6 * a)))
            x0, x1, y0, y1 = max(x, 0), min(x + w, W), max(y, 0), min(y + h, H)
            if x1 > x0:
                row = bytes(c) * ((x1 - x0) * K)
                for yy in range(y0 * K, y1 * K):
                    img[oy + yy][(ox + x0 * K) * 3:(ox + x1 * K) * 3] = row
    raw = b"".join(b"\x00" + bytes(r) for r in img)
    ch = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", iw, ih, 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(raw, 9)) + ch(b"IEND", b""))

sheet(here / "previews" / "rooms.png", [(r, 0, False) for _, r in ROOMS])
sheet(here / "previews" / "rooms-night.png", [(r, 0.62, False) for _, r in ROOMS] + [(ROOMS[0][1], 1, True)])

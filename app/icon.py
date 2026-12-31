#!/usr/bin/env python3

import struct, sys, zlib
from pathlib import Path

here = Path(__file__).parent
INK, EYE, PINK, AMBER = (28, 26, 38), (255, 201, 40), (255, 143, 177), (232, 135, 58)
CAT = ["#........#", "##......##", "#^#....#^#", "##########", "##########", "###o##o###", "###o##o###", "##########", "##########", ".########."]

def png(path, img):
    raw = b"".join(b"\x00" + bytes(v for p in row for v in p) for row in img)
    ch = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", len(img[0]), len(img), 8, 6, 0, 0, 0)) + ch(b"IDAT", zlib.compress(raw, 9)) + ch(b"IEND", b""))

def icon(size, shape, share):
    img = [[AMBER + (255,) if shape == "full" else (0, 0, 0, 0)] * size for _ in range(size)]
    r = size / 2 if shape == "round" else size * 0.22
    for y in range(size):
        for x in range(size):
            if shape in ("none", "full"): break
            dx, dy = max(r - x - 0.5, x + 0.5 - (size - r), 0), max(r - y - 0.5, y + 0.5 - (size - r), 0)
            if dx * dx + dy * dy <= r * r: img[y][x] = AMBER + (255,)
    k = max(1, round(size * share / 10))
    ox, oy = (size - 10 * k) // 2, (size - 10 * k) // 2
    for j, row in enumerate(CAT):
        for i, c in enumerate(row):
            col = {"#": INK, "o": EYE, "^": PINK}.get(c)
            if col:
                for y in range(oy + j * k, oy + (j + 1) * k): img[y][ox + i * k:ox + (i + 1) * k] = [col + (255,)] * k
    return img

png(here / "icon.png", icon(512, "square", 0.6))
if len(sys.argv) > 1:
    for size in (180, 192, 512): png(Path(sys.argv[1]) / f"icon-{size}.png", icon(size, "full", 0.6))
res = here / "android" / "app" / "src" / "main" / "res"
if res.exists():
    for name, dp in {"mdpi": 1, "hdpi": 1.5, "xhdpi": 2, "xxhdpi": 3, "xxxhdpi": 4}.items():
        png(res / f"mipmap-{name}" / "ic_launcher.png", icon(round(48 * dp), "square", 0.6))
        png(res / f"mipmap-{name}" / "ic_launcher_round.png", icon(round(48 * dp), "round", 0.5))
        png(res / f"mipmap-{name}" / "ic_launcher_foreground.png", icon(round(108 * dp), "none", 0.42))
    (res / "values" / "ic_launcher_background.xml").write_text('<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <color name="ic_launcher_background">#E8873A</color>\n</resources>\n')

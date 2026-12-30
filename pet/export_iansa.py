#!/usr/bin/env python3

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_pet as m
import family as fam

ROWS = [(0, 0), (0, 1), (0, 2), (0, 3), (0, 4), (0, 8), (1, 1), (1, 2), (1, 6)]
frames = []
for stage in ("baby", "young", "adult", "elder"):
    with fam.iansa(stage):
        sheets = [m.sheet(), m.extras()]
    for s, r in ROWS:
        row = sheets[s][r]
        frames += row + [m.Frame()] * (8 - len(row))

from collections import Counter
while True:
    use = Counter(c for f in frames for c in f.px.values())
    if len(use) <= 15:
        break
    rare = min(use, key=use.get)
    near = min((c for c in use if c != rare), key=lambda c: sum((u - v) ** 2 for u, v in zip(c, rare)))
    print("merge", rare, "->", near, f"({use[rare]} pixels)")
    for f in frames:
        for k, c in f.px.items():
            if c == rare:
                f.px[k] = near

palette = [None]
for f in frames:
    for c in f.px.values():
        if c not in palette:
            palette.append(c)
assert len(palette) <= 16, f"too many colours: {len(palette)}"
rgb565 = lambda c: ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)
out = ["#pragma once", "#include <Arduino.h>", "",
       f"#define IAN_STAGE {len(ROWS) * 8}", "",
       "const uint16_t IAN_PAL[16] = {" + ", ".join(
           f"0x{rgb565(c):04X}" if c else "0x0000" for c in palette + [None] * (16 - len(palette))) + "};", "",
       f"const uint8_t IAN_DATA[{len(frames)}][{m.CW // 2 * m.CH}] PROGMEM = {{"]
for f in frames:
    data = [palette.index(f.px.get((i - m.OX, j - m.OY))) << 4 | palette.index(f.px.get((i + 1 - m.OX, j - m.OY)))
            for j in range(m.CH) for i in range(0, m.CW, 2)]
    out.append("  {" + ",".join(map(str, data)) + "},")
out.append("};")
dest = Path(__file__).parent / "firmware" / "src" / "iansa.h"
dest.write_text("\n".join(out) + "\n")
m.write_png(Path(__file__).parent / "previews" / "iansa.png", [frames[k:k + 8] for k in range(2 * len(ROWS) * 8, 3 * len(ROWS) * 8, 8)], 1)
for n, stage in enumerate(("baby", "young", "adult", "elder")):
    part = frames[n * len(ROWS) * 8:(n + 1) * len(ROWS) * 8]
    fam.cells_png(Path(__file__).parent / "family" / f"iansa_{stage}.png", [part[k:k + 8] for k in range(0, len(part), 8)], m.CW, m.CH, m.OX, m.OY)
print("ok", len(frames), "poses,", len(palette) - 1, "colours ->", dest)

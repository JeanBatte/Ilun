#!/usr/bin/env python3

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_pet as m

frames = []
for stage in ("baby", "young", "adult", "elder"):
    m.set_stage(stage)
    rows = [r + [m.Frame()] * (8 - len(r)) for r in m.sheet() + m.extras()]
    frames += [f for r in rows for f in r]
m.set_stage("adult")

palette = [None]
for f in frames:
    for c in f.px.values():
        if c not in palette:
            palette.append(c)
assert len(palette) <= 16, f"too many colours: {len(palette)}"
rgb565 = lambda c: ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)

out = ["#pragma once", "#include <Arduino.h>", "",
       f"#define SPR_W {m.CW}", f"#define SPR_H {m.CH}", f"#define SPR_BYTES {m.CW // 2 * m.CH}",
       f"#define SPR_COUNT {len(frames)}", f"#define SPR_STAGE {len(frames) // 4}",
       f"#define SPR_WING {palette.index(m.WING)}", f"#define SPR_WING_DK {palette.index(m.WING_DK)}", "",
       "const uint16_t SPR_PAL[16] = {" + ", ".join(
           f"0x{rgb565(c):04X}" if c else "0x0000" for c in palette + [None] * (16 - len(palette))) + "};", "",
       "const uint8_t SPR_DATA[SPR_COUNT][SPR_BYTES] PROGMEM = {"]
for f in frames:
    data = []
    for j in range(m.CH):
        for i in range(0, m.CW, 2):
            a = palette.index(f.px.get((i - m.OX, j - m.OY)))
            b = palette.index(f.px.get((i + 1 - m.OX, j - m.OY)))
            data.append(a << 4 | b)
    out.append("  {" + ",".join(str(v) for v in data) + "},")
out.append("};")

dest = Path(__file__).parent / "firmware" / "src" / "sprites.h"
dest.parent.mkdir(parents=True, exist_ok=True)
dest.write_text("\n".join(out) + "\n")
print("ok", len(frames), "poses,", len(palette) - 1, "colours ->", dest)

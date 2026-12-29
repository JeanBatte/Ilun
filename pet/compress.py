#!/usr/bin/env python3

import re
from pathlib import Path

src = Path(__file__).parent / "firmware" / "src"
WIDTH = {"SPR": 64, "IAN": 64, "MARINE": 96, "ONDINE": 96}
total = [0, 0]
for name in ("sprites", "iansa", "family"):
    out, lines = [], iter((src / f"{name}.h").read_text().splitlines())
    for line in lines:
        m = re.match(r"const uint8_t (\w+)_DATA\[.*PROGMEM = \{", line)
        if not m:
            out.append(line)
            continue
        key, w, blob, at = m.group(1), WIDTH[m.group(1)], bytearray(), [0]
        for row in lines:
            if row.startswith("};"):
                break
            px = [v for b in map(int, re.findall(r"\d+", row)) for v in (b >> 4, b & 15)]
            total[0] += len(px) // 2
            for y in range(0, len(px), w):
                i = y
                while i < y + w:
                    j = i
                    while j < y + w and px[j] == px[i] and j - i < 16:
                        j += 1
                    blob.append((j - i - 1) << 4 | px[i])
                    i = j
            at.append(len(blob))
        total[1] += len(blob) + 4 * len(at)
        out += [f"const uint32_t {key}_AT[] PROGMEM = {{" + ",".join(map(str, at)) + "};",
                f"const uint8_t {key}_Z[] PROGMEM = {{" + ",".join(map(str, blob)) + "};"]
    (src / f"{name}_z.h").write_text("\n".join(out) + "\n")
print("ok", total[0], "bytes ->", total[1])

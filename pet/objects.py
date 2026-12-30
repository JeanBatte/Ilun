#!/usr/bin/env python3

from pathlib import Path

PALETTE = {
    "o": (84, 76, 115),
    "b": (127, 200, 232), "B": (74, 140, 190),
    "r": (232, 65, 46), "R": (170, 40, 40),
    "g": (88, 184, 90), "G": (50, 130, 70), "s": (150, 210, 120),
    "y": (255, 224, 102), "a": (255, 122, 26),
    "p": (255, 143, 177), "l": (201, 184, 255), "L": (150, 130, 220),
    "w": (255, 255, 255), "e": (28, 26, 38),
    "t": (206, 160, 104), "T": (156, 112, 68), "k": (60, 56, 76),
}

OBJECTS = {
    "fish": [
        "...oooo..o",
        "..obbbbooB",
        ".obebbbbBB",
        ".obbbwbbBo",
        "..obbbbooB",
        "...oooo..o",
    ],
    "chili": [
        "......sG.",
        ".....oso.",
        "...oorro.",
        "..orrrro.",
        ".orrwrro.",
        "orrrrro..",
        "oRrroo...",
        ".ooo.....",
    ],
    "broccoli": [
        "..ooooo..",
        ".ogggggo.",
        "oggGgggGo",
        "ogggggggo",
        "oGgggGggo",
        ".oogsgoo.",
        "...oso...",
        "...oso...",
        "...ooo...",
    ],
    "drop": [
        "...o...",
        "..obo..",
        "..obo..",
        ".obbbo.",
        ".obwbo.",
        "obwbbbo",
        "obbbbBo",
        ".obBBo.",
        "..ooo..",
    ],
    "butterfly1": [
        ".ll.o.o.ll.",
        "lLLl.w.lLLl",
        "lLLLlwlLLLl",
        ".lLLlwlLLl.",
        "..ll.w.ll..",
        "...........",
    ],
    "butterfly2": [
        "....o.o....",
        ".....w.....",
        ".lllLwLlll.",
        "lLLLlwlLLLl",
        ".lLLl.lLLl.",
        "..ll...ll..",
    ],
    "ball": [
        "..aaa..",
        ".aayaa.",
        "aayyyaa",
        "aaywyaa",
        "aayyyaa",
        ".aayaa.",
        "..aaa..",
    ],
    "tea": [
        "..w.w....",
        "...w.w...",
        "ooooooo..",
        "oyyyyyooo",
        "oyyyyyo.o",
        "oyyyyyooo",
        ".oyyyo...",
        "..ooo....",
    ],
    "turtle1": [
        "......oooooo....",
        "....ooGGgGGGoo..",
        "...oGGgGGGgGGGo.",
        ".oooGgGGgGGGgGGo",
        "osesoGGGGgGGGGGo",
        "ossssoooooooooo.",
        ".ooo.oso...oso..",
        ".....ooo...ooo..",
    ],
    "turtle2": [
        "......oooooo....",
        "....ooGGgGGGoo..",
        "...oGGgGGGgGGGo.",
        ".oooGgGGgGGGgGGo",
        "osesoGGGGgGGGGGo",
        "ossssoooooooooo.",
        ".ooo..oso.oso...",
        "......ooo.ooo...",
    ],
    "turtle_hide": [
        "................",
        "................",
        "......oooooo....",
        "....ooGGgGGGoo..",
        "...oGGgGGGgGGGo.",
        "...oGgGGgGGGgGGo",
        "...oGGGGGgGGGGGo",
        "....ooooooooooo.",
    ],
    "strawberry": [
        "..GsG..",
        ".GGGGG.",
        ".orrro.",
        "orrwrro",
        "orrrrro",
        "orwrrro",
        ".orrro.",
        "..ooo..",
    ],
    "crate": [
        "......oooooo......",
        ".....o......o.....",
        "..oooooooooooooo..",
        ".otttttttttttttto.",
        "otkokokoktttttttTo",
        "otkokokokttoototTo",
        "otkokokoktttttttTo",
        "otkokokokttoototTo",
        "otkokokoktttttttTo",
        "otkokokoktttttttTo",
        "otttttttttttttttTo",
        ".oTTTTTTTTTTTTTTo.",
        "..oooooooooooooo..",
    ],
    "heart": [
        ".pp.pp.",
        "pwppppp",
        "ppppppp",
        ".ppppp.",
        "..ppp..",
        "...p...",
    ],
}

for name, rows in OBJECTS.items():
    assert len({len(r) for r in rows}) == 1, f"uneven rows: {name}"
    assert all(c == "." or c in PALETTE for r in rows for c in r), f"unknown colour: {name}"

here = Path(__file__).parent
hexa = lambda c: "#%02x%02x%02x" % c
js = ["const OBJ_PAL = {" + ", ".join(f'{k}: "{hexa(v)}"' for k, v in PALETTE.items()) + "};",
      "const OBJ = {"]
js += [f"  {name}: {rows!r}," for name, rows in OBJECTS.items()] + ["};"]
(here / "objects.js").write_text("\n".join(js).replace("'", '"') + "\n")

rgb565 = lambda c: ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)
h = ["#pragma once", "#include <Arduino.h>", "",
     "struct Obj { uint8_t w, h; const char *px; };", "",
     "inline uint16_t objColor(char c) {", "  switch (c) {"]
h += [f"    case '{k}': return 0x{rgb565(v):04X};" for k, v in PALETTE.items()]
h += ["    default: return 0;", "  }", "}", ""]
h += [f'const Obj OBJ_{name.upper()} = {{{len(rows[0])}, {len(rows)}, "{"".join(rows)}"}};' for name, rows in OBJECTS.items()]
(here / "firmware" / "src" / "objects.h").write_text("\n".join(h) + "\n")
print("ok", len(OBJECTS), "objects")

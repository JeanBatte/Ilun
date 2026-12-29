#!/usr/bin/env python3

import struct, zlib
from pathlib import Path

here = Path(__file__).parent
NIGHT, PAPER, CREAM, INKC, EYE, PINK = (21, 19, 28), (239, 234, 255), (240, 230, 212), (28, 26, 38), (255, 201, 40), (255, 143, 177)
INDIGO, AMBER, FRAME = (46, 40, 68), (232, 135, 58), (44, 40, 58)

I = ["####", "####", ".##.", ".##.", ".##.", ".##.", ".##.", ".##.", ".##.", ".##.", "####", "####"]
L = ["##", "##", "##", "##", "##", "##", "##", "##", "##", "##", "##", "##"]
U = ["........"] * 4 + ["##....##"] * 6 + ["########", ".#######"]
N = ["........"] * 4 + ["#######.", "########"] + ["##....##"] * 6
i_ = ["......", ".##...", ".##...", "......", ".##...", ".##...", ".##...", ".##...", ".##...", ".##...", ".##...", ".##..."]

I_CAT = ["#....#", "######", "#o##o#", "######", "......", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##.."]
CAT = ["#........#", "##......##", "#^#....#^#", "##########", "##########", "###o##o###", "###o##o###", "##########", "##########", ".########."]

def glyph(g, ink, cat=None):
    return [[{"#": cat or ink, "o": EYE, "^": PINK}.get(c) for c in row] for row in g]

def line(glyphs, gap=2):
    h = max(len(g) for g in glyphs)
    out = [[] for _ in range(h)]
    for n, g in enumerate(glyphs):
        pad = h - len(g)
        for y in range(h):
            out[y] += (g[y - pad] if y >= pad else [None] * len(g[0])) + ([None] * gap if n < len(glyphs) - 1 else [])
    return out

def canvas(w, h, bg): return [[bg] * w for _ in range(h)]
def paste(img, grid, ox, oy, k):
    for y, row in enumerate(grid):
        for x, c in enumerate(row):
            if c:
                for yy in range(k): img[oy + y * k + yy][ox + x * k:ox + (x + 1) * k] = [c] * k
def rounded(img, x0, y0, w, h, r, c):
    for y in range(h):
        for x in range(w):
            dx, dy = max(r - x, x - (w - 1 - r), 0), max(r - y, y - (h - 1 - r), 0)
            if dx * dx + dy * dy <= r * r: img[y0 + y][x0 + x] = c
def png(path, img):
    raw = b"".join(b"\x00" + bytes(v for p in row for v in p) for row in img)
    ch = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", len(img[0]), len(img), 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(raw, 9)) + ch(b"IEND", b""))

CW, CH, K = 46, 22, 12
def cell(bg, grid):
    img = canvas(CW * K, CH * K, bg)
    paste(img, grid, (CW - len(grid[0])) // 2 * K, (CH - len(grid)) // 2 * K, K)
    return img

def beside(ink, cat):
    return line([glyph(CAT, ink, cat), glyph(["."] * 12, ink)] + [glyph(g, ink) for g in (I, L, U, N)])
def above(ink, cat):
    w = line([glyph(g, ink) for g in (I, L, U, N)])
    out = [[None] * len(w[0]) for _ in range(7)] + w
    for y, row in enumerate(glyph(CAT, ink, cat)):
        for x, c in enumerate(row):
            if c: out[y][9 + x] = c
    return out
def dotted(ink, cat):
    return line([glyph(I_CAT, ink, cat)] + [glyph(g, ink) for g in (L, U, N)])
def icons():
    img = canvas(CW * K, CH * K, FRAME)
    for n, (bg, cat) in enumerate(((CREAM, INKC), (INDIGO, INKC), (AMBER, INKC))):
        s = 14 * K
        x0, y0 = (CW * K - 3 * s - 2 * 2 * K) // 2 + n * (s + 2 * K), (CH * K - s) // 2
        rounded(img, x0, y0, s, s, s * 22 // 100, bg)
        paste(img, glyph(CAT, cat), x0 + 2 * K, y0 + 2 * K, K)
    return img

CELLS = [("a-dark", cell(NIGHT, beside(PAPER, PAPER))), ("a-light", cell(CREAM, beside(INKC, INKC))),
         ("b-indigo", cell(INDIGO, above(PAPER, INKC))), ("b-light", cell(CREAM, above(INKC, INKC))),
         ("c-dark", cell(NIGHT, dotted(PAPER, PAPER))), ("c-light", cell(CREAM, dotted(INKC, INKC))),
         ("icons", icons())]
M = 2 * K
sheet = canvas(2 * CW * K + 3 * M, 4 * CH * K + 5 * M, FRAME)
for n, (name, img) in enumerate(CELLS):
    png(here / f"ilun-{name}.png", img)
    x0, y0 = M + (n % 2) * (CW * K + M), M + (n // 2) * (CH * K + M)
    if n == 6: x0 = (len(sheet[0]) - CW * K) // 2
    for j, row in enumerate(img): sheet[y0 + j][x0:x0 + len(row)] = row
png(here / "proposals.png", sheet)

g = beside(PAPER, PAPER)
rows = ["".join(" " if c is None else "o" if c == EYE else "^" if c == PINK else "#" for c in row) for row in g]
(here.parent / "firmware" / "src" / "logo.h").write_text(
    "const uint8_t LOGO_W = %d, LOGO_H = %d;\nconst char LOGO[] PROGMEM =\n" % (len(rows[0]), len(rows))
    + "\n".join('  "%s"' % r for r in rows) + ";\n")
print("ok", len(sheet[0]), len(sheet))

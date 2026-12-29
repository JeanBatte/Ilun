#!/usr/bin/env python3

import math
import sys
from contextlib import contextmanager
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_pet as m

IANSA_COLORS = dict(
    FUR=(124, 130, 148), FUR_HI=(160, 166, 184), RIM=(58, 62, 82), BELLY=(176, 182, 200),
    WING=(72, 150, 236), WING_DK=(40, 96, 172), HORN=(232, 238, 248), HORN_DK=(150, 166, 194),
    EYE=(96, 232, 208), WHISK=(214, 220, 236), MOUTH=(58, 62, 82), GREY=(196, 200, 214),
)
IANSA_MARK = ([(24, 13), (23, 14), (23, 15), (24, 15), (24, 16), (23, 17)], (255, 224, 102))

IANSA_STAGES = {
    "baby": dict(horn=0.25, wing=0.4, body=(25, 22, 167), head=18, limbs=0.7, tail=0.6, grey=False, lid=False),
    "young": dict(horn=0.5, wing=0.65, body=(29, 26, 162), head=10, limbs=0.82, tail=0.8, grey=False, lid=False),
    "adult": dict(horn=0.7, wing=0.85, body=(32, 30, 158), head=5, limbs=0.9, tail=0.95, grey=False, lid=False),
    "elder": dict(horn=0.9, wing=0.85, body=(32, 30, 158), head=5, limbs=0.9, tail=0.95, grey=True, lid=True),
}

@contextmanager
def iansa(stage="adult"):
    saved = {k: getattr(m, k) for k in IANSA_COLORS}
    saved.update(ST=m.ST, MARK=m.MARK, ZOOM=m.ZOOM)
    rim = m.Frame.part.__defaults__
    try:
        for k, v in IANSA_COLORS.items():
            setattr(m, k, v)
        m.ST, m.MARK, m.ZOOM = IANSA_STAGES[stage], IANSA_MARK, 0.88
        m.Frame.part.__defaults__ = (IANSA_COLORS["RIM"],)
        yield
    finally:
        for k, v in saved.items():
            setattr(m, k, v)
        m.Frame.part.__defaults__ = rim

FINE_W, FINE_H, FINE_OY = 96, 108, 6
FINE_FOOT = 105
SKIN = (246, 208, 178)
SHADE = (226, 178, 150)
INK = (52, 40, 58)
LIPS = (196, 92, 96)
GLASSES = (70, 48, 56)
PAGE = (250, 246, 236)
BOOK = (70, 122, 172)
LEAF = (224, 132, 44)
DOLL = (250, 176, 160)
MARINE = dict(head_y=52, head_r=32, shoulder_y=88, hip_y=146, shoulder_w=16, hip_w=13, leg_gap=6, leg_r=4.4,
              arm_len=40, arm_r=4.2, hair=(70, 44, 38), hair_hi=(112, 74, 58), top=(190, 176, 234), legs=(62, 84, 150),
              shoes=PAGE, eye=INK, glasses=False, cheeks=False, style="long")
ONDINE = dict(head_y=110, head_r=29, shoulder_y=142, hip_y=172, shoulder_w=11, hip_w=12, leg_gap=6, leg_r=4.2,
              arm_len=20, arm_r=3.8, hair=(248, 222, 140), hair_hi=(255, 240, 190), top=(38, 170, 184), legs=(198, 112, 72),
              shoes=m.PINK, eye=(52, 104, 168), glasses=False, cheeks=True, style="pigtails")

@contextmanager
def fine():
    keys = ("PX", "CW", "CH", "OX", "OY", "GW", "GH")
    saved = {k: getattr(m, k) for k in keys}
    try:
        m.PX, m.CW, m.CH, m.OX, m.OY, m.GW, m.GH = 2, FINE_W, FINE_H, 0, FINE_OY, FINE_W, FINE_H - FINE_OY
        yield
    finally:
        for k, v in saved.items():
            setattr(m, k, v)

def cap(cx, cy, r, line):
    a = math.asin(max(-1, min(1, (line - cy) / r)))
    return [(cx + r * math.cos(t), cy + r * math.sin(t))
            for t in (math.pi - a + (math.pi + 2 * a) * k / 18 for k in range(19))]

def person(P, **kw):
    with fine():
        f = _person(P, **kw)
    f.grid = (FINE_W, FINE_H, 0, FINE_OY)
    return f

def _person(P, dy=0.0, arm_l=0.0, arm_r=0.0, blink=False, mouth="smile", feet=(0, 0), tilt=0.0, prop=None):
    f = m.Frame()
    body = m.shift(0, -dy)
    hy, hr, sy, hip, sw, hw = (P[k] for k in ("head_y", "head_r", "shoulder_y", "hip_y", "shoulder_w", "hip_w"))
    head = m.chain(m.rot(tilt, 96, hy + hr), body)
    H, HI, long_hair = P["hair"], P["hair_hi"], P["style"] == "long"
    sides = ((), (m.mirror_x,))

    def T(pts, *pre, t=body):
        tt = m.chain(*pre, t)
        return [tt(x, y) for x, y in pts]

    def poly(pts, *pre, t=body):
        return m.mask_poly(T(pts, *pre, t=t))

    def line(pts, r, *pre, t=body):
        return m.mask_line(T(pts, *pre, t=t), r)

    back = poly(m.ellipse(96, hy - 1, hr + (4 if long_hair else 5), hr + 4), t=head)
    if long_hair:
        back |= poly([(96 - hr - 3, hy), (96 + hr + 3, hy), (96 + hr - 2, hy + 62), (96 - hr + 2, hy + 62)], t=head)
        for pre in sides:
            for dx, yy, rx, ry in ((hr - 1, hy + 20, 8, 20), (hr, hy + 42, 9, 18), (hr - 3, hy + 58, 9, 13)):
                back |= poly(m.ellipse(96 - dx, yy, rx, ry), *pre, t=head)
    else:
        back |= poly([(96 - hr - 5, hy), (96 + hr + 5, hy), (96 + hr + 3, hy + hr + 14), (96 - hr - 3, hy + hr + 14)], t=head)
    f.part(back, H)
    for pre in sides:
        waves = [(96 - hr - 1, hy + 12), (96 - hr - 4, hy + 32), (96 - hr - 1, hy + 50), (96 - hr - 3, hy + 64)] if long_hair \
            else [(96 - hr - 2, hy + 10), (96 - hr - 3, hy + hr + 8)]
        f.fill(line(waves, 1.2, *pre, t=head), HI)

    for lift, pre in ((feet[0], ()), (feet[1], (m.mirror_x,))):
        lx = 96 - P["leg_gap"]
        f.part(line([(lx, hip - 2), (lx, 188 - lift)], P["leg_r"], *pre), P["legs"])
        f.part(poly(m.ellipse(lx - 2, 192 - lift, P["leg_r"] + 3, 4), *pre), P["shoes"])
        if not long_hair:
            f.part(poly(m.ellipse(lx - 0.5, 183 - lift, P["leg_r"] + 1.5, 5), *pre), P["shoes"])
            f.fill(poly(m.ellipse(lx - 0.5, 179 - lift, P["leg_r"] + 2, 2), *pre), PAGE)
        else:
            f.fill(line([(lx - P["leg_r"], 184 - lift), (lx + P["leg_r"], 184 - lift)], 1.2, *pre), P.get("cuff", (104, 128, 190)))

    f.part(poly([(91, hy + hr - 6), (101, hy + hr - 6), (101, sy + 3), (91, sy + 3)]), SKIN)
    f.part(poly([(96 - sw, sy), (96 + sw, sy), (96 + hw, hip), (96 - hw, hip)]), P["top"])
    if long_hair:
        f.fill(poly([(89, sy), (103, sy), (96, sy + 10)]), SKIN)
        for pre in sides:
            f.part(poly(m.ellipse(96 - sw - 2, sy + 10, 5, 18), *pre, t=head), H)
            f.fill(line([(96 - sw - 3, sy), (96 - sw - 2, sy + 22)], 1.1, *pre, t=head), HI)
    else:
        cx, cy0 = 48, int(sy // 2) + 5
        f.dots([(cx - 2, cy0), (cx - 1, cy0), (cx + 1, cy0), (cx + 2, cy0)] + [(cx + d, cy0 + 1) for d in range(-2, 3)]
               + [(cx + d, cy0 + 2) for d in range(-1, 2)] + [(cx, cy0 + 3)], PAGE, body, (cx, cy0))

    f.part(poly(m.ellipse(96, hy, hr, hr), t=head), SKIN)
    fringe = hy - hr * (0.52 if long_hair else 0.4)
    f.fill(poly(cap(96, hy, hr + 1, fringe), t=head), H)
    if long_hair:
        f.fill(poly([(96, hy - hr * 0.84), (88, fringe + 1), (104, fringe + 1)], t=head), SKIN)
    for pre in sides:
        f.fill(poly([(96 - hr - 1, fringe - 2), (96 - hr + 7, fringe - 2), (96 - hr + 4, hy + 16), (96 - hr - 1, hy + 16)], *pre, t=head), H)
        f.fill(line([(96 - hr * 0.3, hy - hr * 0.92), (96 - hr * 0.8, hy - hr * 0.45)], 1.2, *pre, t=head), HI)
    if not long_hair:
        for pre in sides:
            f.part(poly(m.ellipse(96 - hr + 3, hy + hr + 6, 6, 15), *pre, t=head), H)
            f.fill(line([(96 - hr + 2, hy + hr - 2), (96 - hr + 3, hy + hr + 16)], 1.1, *pre, t=head), HI)
            f.fill(poly(m.ellipse(96 - hr + 3, hy + hr - 7, 5.5, 2.6), *pre, t=head), m.PINK)

    cy = int(hy // 2)
    ey = cy - 2
    A = (48, cy)
    L, R = (38, 39, 40), (55, 56, 57)
    if P["glasses"]:
        frames = [(x, y) for x0 in (34, 52) for x in range(x0, x0 + 10) for y in range(ey - 2, ey + 6)]
        rims = [(x, y) for x, y in frames if x in (34, 43, 52, 61) or y in (ey - 2, ey + 5)]
        f.dots(frames, PAGE, head, A)
        f.dots(rims + [(x, ey + 1) for x in range(44, 52)] + [(x, ey) for x in (31, 32, 33, 62, 63, 64)], GLASSES, head, A)
    else:
        f.dots([(x, ey - 3) for x in (37, 38, 39, 40, 55, 56, 57, 58)], SHADE, head, A)
    if blink:
        f.dots([(x, ey + 2) for x in range(37, 42)] + [(x, ey + 2) for x in range(54, 59)] + [(36, ey + 1), (42, ey + 1), (53, ey + 1), (59, ey + 1)], INK, head, A)
    else:
        f.dots([(x, y) for x in L + R for y in range(ey, ey + 4)], P["eye"], head, A)
        f.dots([(39, ey + 1), (39, ey + 2), (56, ey + 1), (56, ey + 2)], INK, head, A)
        f.dots([(38, ey), (55, ey)], PAGE, head, A)
    f.dots([(47, ey + 6), (48, ey + 6)], SHADE, head, A)
    if P["cheeks"]:
        f.dots([(x, y) for x in (32, 33, 34, 35, 60, 61, 62, 63) for y in (ey + 6, ey + 7)], m.PINK, head, A)
    my = ey + 10
    if mouth == "open":
        f.dots([(x, y) for x in range(45, 51) for y in range(my - 1, my + 3)], (150, 44, 60), head, A)
        f.dots([(x, my + 2) for x in range(46, 50)], m.PINK, head, A)
    else:
        f.dots([(x, my) for x in range(44, 52)] + [(43, my - 1), (52, my - 1), (42, my - 2), (53, my - 2)], LIPS, head, A)
    if prop == "leaves":
        for k, (dx, ddy) in enumerate(((-22, -4), (-10, -13), (4, -11), (18, -3), (-3, -3), (12, -17), (-16, 6), (24, 8))):
            f.part(poly(m.ellipse(96 + dx, hy - hr + ddy + 6, 5, 3), m.rot(k * 40, 96 + dx, hy - hr + ddy + 6), t=head), LEAF if k % 2 else HI)

    for ang, pre in ((arm_l, ()), (arm_r, (m.mirror_x,))):
        ax = 96 - sw - 1
        r = m.rot(ang, ax + 2, sy + 4)
        if not long_hair:
            f.part(line([(ax, sy + 5), (ax - 3, sy + P["arm_len"] - 2)], P["arm_r"] + 0.6, r, *pre), P["top"])
        else:
            f.part(line([(ax, sy + 5), (ax - 4, sy + P["arm_len"])], P["arm_r"], r, *pre), SKIN)
        f.part(poly(m.ellipse(ax - 4.5, sy + P["arm_len"] + 5, P["arm_r"] + 0.4, P["arm_r"] + 0.4), r, *pre), SKIN)
    if prop == "book":
        f.part(poly([(74, sy + 20), (118, sy + 20), (118, sy + 46), (74, sy + 46)]), BOOK)
        f.fill(poly([(77, sy + 21), (115, sy + 21), (115, sy + 43), (77, sy + 43)]), PAGE)
        f.fill(line([(96, sy + 21), (96, sy + 43)], 1.1), BOOK)
        for yy in (sy + 26, sy + 31, sy + 36):
            for x0 in (81, 100):
                f.fill(line([(x0, yy), (x0 + 11, yy)], 0.9), SHADE)
    if prop == "doll":
        f.part(poly(m.ellipse(104, sy + 22, 7, 9)), PAGE)
        f.part(poly(m.ellipse(106, sy + 9, 7, 7)), DOLL)
        f.dots([(52, int(sy // 2) + 4), (54, int(sy // 2) + 4)], INK, body)
    return f

def marine(**kw):
    return person(MARINE, **kw)

def ondine(**kw):
    return person(ONDINE, **kw)

def marine_poses():
    return [("STAND", marine()), ("BLINK", marine(blink=True)),
            ("WALK_A", marine(feet=(8, 0), arm_l=18, arm_r=-18)), ("WALK_B", marine(feet=(0, 8), arm_l=-18, arm_r=18)),
            ("WAVE", marine(arm_r=118, mouth="open", tilt=3)), ("CHEER", marine(dy=12, arm_l=118, arm_r=118, mouth="open")),
            ("READ_A", marine(arm_l=-30, arm_r=-30, blink=True, prop="book")),
            ("READ_B", marine(arm_l=-30, arm_r=-30, prop="book", tilt=-3)),
            ("SWAY_A", marine(tilt=-7, blink=True, arm_l=16)), ("SWAY_B", marine(tilt=7, blink=True, arm_r=16)),
            ("PET", marine(arm_r=62, tilt=5, blink=True))]

def ondine_poses():
    return [("STAND", ondine()), ("BLINK", ondine(blink=True)),
            ("WALK_A", ondine(feet=(6, 0), arm_l=30, arm_r=-30)), ("WALK_B", ondine(feet=(0, 6), arm_l=-30, arm_r=30)),
            ("WAVE", ondine(arm_r=115, mouth="open", tilt=-4)), ("CHEER", ondine(dy=16, arm_l=115, arm_r=115, mouth="open")),
            ("LAUGH_A", ondine(tilt=-7, blink=True, mouth="open")), ("LAUGH_B", ondine(tilt=7, blink=True, mouth="open", dy=4)),
            ("DANCE_A", ondine(arm_l=115, arm_r=30, tilt=7, feet=(7, 0))), ("DANCE_B", ondine(arm_l=30, arm_r=115, tilt=-7, feet=(0, 7))),
            ("DANCE_C", ondine(dy=12, arm_l=115, arm_r=115, mouth="open", blink=True)),
            ("LEAVES", ondine(arm_l=115, arm_r=115, mouth="open", prop="leaves")),
            ("DOLL", ondine(arm_r=-34, prop="doll")), ("PET", ondine(arm_r=62, tilt=5, blink=True))]

def export(dest):
    rgb565 = lambda c: ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)
    out = ["#pragma once", "#include <Arduino.h>", "",
           f"#define FAM_W {FINE_W}", f"#define FAM_H {FINE_H}", f"#define FAM_BYTES {FINE_W // 2 * FINE_H}", f"#define FAM_FOOT {FINE_FOOT}", "",
           "enum FamilyPose : uint8_t { P_STAND, P_BLINK, P_WALK_A, P_WALK_B, P_WAVE, P_CHEER };"]
    for name, P, poses in (("MARINE", MARINE, marine_poses()), ("ONDINE", ONDINE, ondine_poses())):
        palette = [None]
        for _, f in poses:
            for c in f.px.values():
                if c not in palette:
                    palette.append(c)
        assert len(palette) <= 16, f"{name}: too many colours ({len(palette)})"
        out += ["", "enum : uint8_t { " + ", ".join(f"{name[0]}_{n}" + (" = 6" if k == 6 else "") for k, (n, _) in enumerate(poses) if k >= 6)
                + f", {name}_COUNT }};",
                f"#define {name}_TOP {palette.index(P['top'])}", f"#define {name}_LEGS {palette.index(P['legs'])}",
                f"#define {name}_SHOES {palette.index(P['shoes'])}",
                f"const uint16_t {name}_PAL[16] = {{" + ", ".join(f"0x{rgb565(c):04X}" if c else "0x0000" for c in palette + [None] * (16 - len(palette))) + "};",
                f"const uint8_t {name}_DATA[{name}_COUNT][FAM_BYTES] PROGMEM = {{"]
        for _, f in poses:
            data = []
            for j in range(FINE_H):
                for i in range(0, FINE_W, 2):
                    data.append(palette.index(f.px.get((i, j - FINE_OY))) << 4 | palette.index(f.px.get((i + 1, j - FINE_OY))))
            out.append("  {" + ",".join(map(str, data)) + "},")
        out.append("};")
    dest.write_text("\n".join(out) + "\n")

def cells_png(path, rows, cw, ch, ox, oy):
    import struct, zlib
    cols = max(len(r) for r in rows)
    raw = bytearray()
    for r in rows:
        for j in range(ch):
            raw.append(0)
            for c in range(cols):
                px = r[c].px if c < len(r) else {}
                for i in range(cw):
                    col = px.get((i - ox, j - oy))
                    raw += bytes(col) + b"\xff" if col else b"\x00\x00\x00\x00"
    chunk = lambda tag, data: struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", cols * cw, len(rows) * ch, 8, 6, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))

def scene(path, items, k=3, W=320, H=240, FLOOR=204):
    import struct, zlib
    img = [[(43, 36, 64)] * W for _ in range(H)]
    for y in range(FLOOR - 26, H):
        img[y] = [(74, 58, 94) if y < FLOOR + 4 else (28, 26, 38)] * W
    for f, cx, cell, flip in items:
        cw, ch, ox, oy = getattr(f, "grid", (m.CW, m.CH, m.OX, m.OY))
        foot = FINE_FOOT if hasattr(f, "grid") else 67
        for (i, j), c in f.px.items():
            ci = (cw - 1 - (i + ox)) if flip else (i + ox)
            x0, y0 = cx - cw * cell // 2 + ci * cell, FLOOR - 5 - foot * cell + (j + oy) * cell
            for y in range(max(0, y0), min(H, y0 + cell)):
                for x in range(max(0, x0), min(W, x0 + cell)):
                    img[y][x] = c
    raw = b"".join(b"\x00" + b"".join(bytes(c) * k for c in row) for row in img for _ in range(k))
    chunk = lambda tag, data: struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W * k, H * k, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))

if __name__ == "__main__":
    out = Path(__file__).parent
    rows = [[m.cat()]]
    with iansa("adult"):
        rows[0].append(m.cat())
    rows[0] += [marine(), ondine()]
    row = []
    for stage in ("baby", "young", "adult", "elder"):
        with iansa(stage):
            row.append(m.cat())
    rows.append(row)
    mp, op = [f for _, f in marine_poses()], [f for _, f in ondine_poses()]
    m.write_png(out / "previews" / "family.png", rows, 1)
    (out / "family").mkdir(exist_ok=True)
    cells_png(out / "family" / "marine.png", [mp], FINE_W, FINE_H, 0, FINE_OY)
    cells_png(out / "family" / "ondine.png", [op], FINE_W, FINE_H, 0, FINE_OY)
    scene(out / "previews" / "family_poses.png", [(f, 60 + 110 * (n % 7), 2, False) for n, f in enumerate(mp[:7])], 2, 780, 215, 208)
    scene(out / "previews" / "family_poses2.png", [(f, 60 + 110 * n, 2, False) for n, f in enumerate(mp[7:])]
          + [(f, 500 + 90 * n, 2, False) for n, f in enumerate(op[:3])], 2, 780, 215, 208)
    scene(out / "previews" / "family_poses3.png", [(f, 50 + 90 * n, 2, False) for n, f in enumerate(op[3:11])], 2, 780, 215, 208)
    scene(out / "previews" / "family_poses4.png", [(f, 50 + 90 * n, 2, False) for n, f in enumerate(op[11:])], 2, 780, 215, 208)

    with iansa("adult"):
        ia = m.cat()
    scene(out / "previews" / "family_scene.png", [(mp[10], 64, 2, False), (m.cat(blink=2), 142, 2, False), (ia, 200, 2, False), (op[4], 266, 2, True)])
    export(out / "firmware" / "src" / "family.h")
    print("ok", len(mp), "Marine poses,", len(op), "Ondine poses")

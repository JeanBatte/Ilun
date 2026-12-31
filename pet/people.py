#!/usr/bin/env python3

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_pet as m
import family as fa

OUT = Path(__file__).parent / "editor"
HAIRS = ("long", "bob", "short", "curly", "bun", "pigtails")
OUTFITS = ("tee", "sweater", "dress", "shorts")
MOTIFS = ("heart", "star", "stripes")
HATS = ("beanie", "cap", "crown", "bow", "flower")
ROLES = {n: (254, 10 + 9 * i, 1) for i, n in enumerate(("hair", "hair_hi", "SKIN", "SHADE", "top", "legs", "cuff", "shoes", "eye",
                                                        "top2", "hat", "hat2"))}
BODIES = {
    "tall": dict(head_y=52, head_r=32, shoulder_y=88, hip_y=146, shoulder_w=16, hip_w=13, leg_gap=6, leg_r=4.4, arm_len=40, arm_r=4.2),
    "small": dict(head_y=110, head_r=29, shoulder_y=142, hip_y=172, shoulder_w=11, hip_w=12, leg_gap=6, leg_r=4.2, arm_len=20, arm_r=3.8),
}
PLAIN = dict(hair_style=None, outfit="tee", motif=None, beard=False, glasses=False, cheeks=False, hat=None)
POSES = {
    "tall": [dict(), dict(blink=True), dict(feet=(8, 0), arm_l=18, arm_r=-18), dict(feet=(0, 8), arm_l=-18, arm_r=18),
             dict(arm_r=118, mouth="open", tilt=3), dict(dy=12, arm_l=118, arm_r=118, mouth="open"),
             dict(arm_l=-30, arm_r=-30, blink=True, prop="book"), dict(arm_l=-30, arm_r=-30, prop="book", tilt=-3),
             dict(tilt=-7, blink=True, arm_l=16), dict(tilt=7, blink=True, arm_r=16), dict(arm_r=62, tilt=5, blink=True)],
    "small": [dict(), dict(blink=True), dict(feet=(6, 0), arm_l=30, arm_r=-30), dict(feet=(0, 6), arm_l=-30, arm_r=30),
              dict(arm_r=115, mouth="open", tilt=-4), dict(dy=16, arm_l=115, arm_r=115, mouth="open"),
              dict(tilt=-7, blink=True, mouth="open"), dict(tilt=7, blink=True, mouth="open", dy=4),
              dict(arm_l=115, arm_r=30, tilt=7, feet=(7, 0)), dict(arm_l=30, arm_r=115, tilt=-7, feet=(0, 7)),
              dict(dy=12, arm_l=115, arm_r=115, mouth="open", blink=True), dict(arm_l=115, arm_r=115, mouth="open", prop="leaves"),
              dict(arm_r=-34, prop="doll"), dict(arm_r=62, tilt=5, blink=True)],
}
FRINGE = {"long": 0.52, "pigtails": 0.4, "bob": 0.42, "short": 0.58, "bun": 0.55, "curly": 0.5}
SHAPES = {
    "heart": [(-2, 0), (-1, 0), (1, 0), (2, 0)] + [(d, 1) for d in range(-2, 3)] + [(d, 2) for d in range(-1, 2)] + [(0, 3)],
    "star": [(0, -1), (0, 0), (-2, 1), (-1, 1), (0, 1), (1, 1), (2, 1), (-1, 2), (0, 2), (1, 2), (-1, 3), (1, 3)],
}

def figure(P, show, dy=0.0, arm_l=0.0, arm_r=0.0, blink=False, mouth="smile", feet=(0, 0), tilt=0.0, prop=None):
    f = m.Frame()
    body = m.shift(0, -dy)
    hy, hr, sy, hip, sw, hw = (P[k] for k in ("head_y", "head_r", "shoulder_y", "hip_y", "shoulder_w", "hip_w"))
    head = m.chain(m.rot(tilt, 96, hy + hr), body)
    H, HI, SKIN, SHADE = P["hair"], P["hair_hi"], P["SKIN"], P["SHADE"]
    style, outfit = P["hair_style"], P["outfit"]
    solid, front = "body" in show, "front" in show and style
    sides = ((), (m.mirror_x,))

    def T(pts, *pre, t=body):
        tt = m.chain(*pre, t)
        return [tt(x, y) for x, y in pts]

    def poly(pts, *pre, t=body):
        return m.mask_poly(T(pts, *pre, t=t))

    def line(pts, r, *pre, t=body):
        return m.mask_line(T(pts, *pre, t=t), r)

    if "back" in show and style:
        waves = []
        if style == "long":
            back = poly(m.ellipse(96, hy - 1, hr + 4, hr + 4), t=head)
            back |= poly([(96 - hr - 3, hy), (96 + hr + 3, hy), (96 + hr - 2, hy + 62), (96 - hr + 2, hy + 62)], t=head)
            for pre in sides:
                for dx, yy, rx, ry in ((hr - 1, hy + 20, 8, 20), (hr, hy + 42, 9, 18), (hr - 3, hy + 58, 9, 13)):
                    back |= poly(m.ellipse(96 - dx, yy, rx, ry), *pre, t=head)
            waves = [(96 - hr - 1, hy + 12), (96 - hr - 4, hy + 32), (96 - hr - 1, hy + 50), (96 - hr - 3, hy + 64)]
        elif style == "pigtails":
            back = poly(m.ellipse(96, hy - 1, hr + 5, hr + 4), t=head)
            back |= poly([(96 - hr - 5, hy), (96 + hr + 5, hy), (96 + hr + 3, hy + hr + 14), (96 - hr - 3, hy + hr + 14)], t=head)
            waves = [(96 - hr - 2, hy + 10), (96 - hr - 3, hy + hr + 8)]
        elif style == "bob":
            back = poly(m.ellipse(96, hy - 1, hr + 5, hr + 4), t=head)
            back |= poly([(96 - hr - 5, hy), (96 + hr + 5, hy), (96 + hr + 4, hy + hr), (96 - hr - 4, hy + hr)], t=head)
            for pre in sides:
                back |= poly(m.ellipse(96 - hr + 1, hy + hr - 2, 6, 6), *pre, t=head)
            waves = [(96 - hr - 2, hy + 8), (96 - hr - 2, hy + hr - 6)]
        elif style == "curly":
            back = set()
            for k in range(13):
                a = math.pi * (0.86 + 1.28 * k / 12)
                back |= poly(m.ellipse(96 + (hr + 2) * math.cos(a), hy + (hr + 2) * math.sin(a), 10, 10), t=head)
        else:
            back = poly(fa.cap(96, hy - 1, hr + 3, hy + 5), t=head)
            if style == "bun":
                back |= poly(m.ellipse(96, hy - hr - 7, 11, 10), t=head)
        f.part(back, H)
        for pre in sides:
            if waves:
                f.fill(line(waves, 1.2, *pre, t=head), HI)
        if style == "bun":
            f.fill(line([(90, hy - hr - 12), (96, hy - hr - 14), (102, hy - hr - 12)], 1.2, t=head), HI)
        if style == "curly":
            for k in range(1, 12, 2):
                a = math.pi * (0.86 + 1.28 * k / 12)
                f.fill(poly(m.ellipse(96 + (hr + 5) * math.cos(a), hy + (hr + 5) * math.sin(a), 2.4, 2.4), t=head), HI)

    if solid:
        for lift, pre in ((feet[0], ()), (feet[1], (m.mirror_x,))):
            lx = 96 - P["leg_gap"]
            f.part(line([(lx, hip - 2), (lx, 188 - lift)], P["leg_r"], *pre), SKIN if outfit == "shorts" else P["legs"])
            if outfit == "shorts":
                f.part(line([(lx, hip - 2), (lx, hip - 2 + (188 - hip) * 0.45)], P["leg_r"] + 0.8, *pre), P["legs"])
            f.part(poly(m.ellipse(lx - 2, 192 - lift, P["leg_r"] + 3, 4), *pre), P["shoes"])
            if outfit == "sweater":
                f.part(poly(m.ellipse(lx - 0.5, 183 - lift, P["leg_r"] + 1.5, 5), *pre), P["shoes"])
                f.fill(poly(m.ellipse(lx - 0.5, 179 - lift, P["leg_r"] + 2, 2), *pre), fa.PAGE)
            elif outfit == "tee":
                f.fill(line([(lx - P["leg_r"], 184 - lift), (lx + P["leg_r"], 184 - lift)], 1.2, *pre), P["cuff"])
        f.part(poly([(91, hy + hr - 6), (101, hy + hr - 6), (101, sy + 3), (91, sy + 3)]), SKIN)
        torso = poly([(96 - sw, sy), (96 + sw, sy), (96 + hw, hip), (96 - hw, hip)])
        if outfit == "dress":
            skirt = (188 - hip) * 0.55
            torso |= poly([(96 - hw, hip - 1), (96 + hw, hip - 1), (96 + hw + 9, hip + skirt), (96 - hw - 9, hip + skirt)])
        f.part(torso, P["top"])
        if outfit != "sweater":
            f.fill(poly([(89, sy), (103, sy), (96, sy + 10)]), SKIN)
        cx, cy0 = 48, int(sy // 2) + 5
        if P["motif"] in SHAPES:
            f.dots([(cx + a, cy0 + b) for a, b in SHAPES[P["motif"]]], P["top2"], body, (cx, cy0))
        if P["motif"] == "stripes":
            for yy in (sy + 10, sy + 20):
                f.fill(torso & poly([(40, yy), (152, yy), (152, yy + 5), (40, yy + 5)]), P["top2"])
    if front and style == "long":
        for pre in sides:
            f.part(poly(m.ellipse(96 - sw - 2, sy + 10, 5, 18), *pre, t=head), H)
            f.fill(line([(96 - sw - 3, sy), (96 - sw - 2, sy + 22)], 1.1, *pre, t=head), HI)

    if solid:
        f.part(poly(m.ellipse(96, hy, hr, hr), t=head), SKIN)
    if front:
        fringe = hy - hr * FRINGE[style]
        f.fill(poly(fa.cap(96, hy, hr + 1, fringe), t=head), H)
        if style == "long":
            f.fill(poly([(96, hy - hr * 0.84), (88, fringe + 1), (104, fringe + 1)], t=head), SKIN)
        if style == "curly":
            for k in range(-3, 4):
                f.fill(poly(m.ellipse(96 + k * 9, fringe + 1 + abs(k) * 2.2, 6, 6), t=head), H)
            for k in (-2, 0, 2):
                f.fill(poly(m.ellipse(96 + k * 9 - 2, fringe - 3 + abs(k) * 2.2, 2.2, 2.2), t=head), HI)
        else:
            low, wide = {"bob": (hy + hr - 6, 8), "short": (hy + 2, 5), "bun": (hy + 2, 5)}.get(style, (hy + 16, 7))
            for pre in sides:
                f.fill(poly([(96 - hr - 1, fringe - 2), (96 - hr + wide, fringe - 2), (96 - hr + wide - 3, low), (96 - hr - 1, low)], *pre, t=head), H)
                f.fill(line([(96 - hr * 0.3, hy - hr * 0.92), (96 - hr * 0.8, hy - hr * 0.45)], 1.2, *pre, t=head), HI)
        if style == "pigtails":
            for pre in sides:
                f.part(poly(m.ellipse(96 - hr + 3, hy + hr + 6, 6, 15), *pre, t=head), H)
                f.fill(line([(96 - hr + 2, hy + hr - 2), (96 - hr + 3, hy + hr + 16)], 1.1, *pre, t=head), HI)
                f.fill(poly(m.ellipse(96 - hr + 3, hy + hr - 7, 5.5, 2.6), *pre, t=head), m.PINK)

    if solid:
        cy = int(hy // 2)
        ey = cy - 2
        A = (48, cy)
        L, R = (38, 39, 40), (55, 56, 57)
        if P["glasses"]:
            frames = [(x, y) for x0 in (34, 52) for x in range(x0, x0 + 10) for y in range(ey - 2, ey + 6)]
            rims = [(x, y) for x, y in frames if x in (34, 43, 52, 61) or y in (ey - 2, ey + 5)]
            f.dots(frames, fa.PAGE, head, A)
            f.dots(rims + [(x, ey + 1) for x in range(44, 52)] + [(x, ey) for x in (31, 32, 33, 62, 63, 64)], fa.GLASSES, head, A)
        else:
            f.dots([(x, ey - 3) for x in (37, 38, 39, 40, 55, 56, 57, 58)], SHADE, head, A)
        if blink:
            f.dots([(x, ey + 2) for x in range(37, 42)] + [(x, ey + 2) for x in range(54, 59)] + [(36, ey + 1), (42, ey + 1), (53, ey + 1), (59, ey + 1)], fa.INK, head, A)
        else:
            f.dots([(x, y) for x in L + R for y in range(ey, ey + 4)], P["eye"], head, A)
            f.dots([(39, ey + 1), (39, ey + 2), (56, ey + 1), (56, ey + 2)], fa.INK, head, A)
            f.dots([(38, ey), (55, ey)], fa.PAGE, head, A)
        f.dots([(47, ey + 6), (48, ey + 6)], SHADE, head, A)
        if P["cheeks"]:
            f.dots([(x, y) for x in (32, 33, 34, 35, 60, 61, 62, 63) for y in (ey + 6, ey + 7)], m.PINK, head, A)
        my = ey + 10
        if P["beard"]:
            a = math.asin(0.36)
            f.fill(poly([(96 + (hr + 0.5) * math.cos(t), hy + (hr + 0.5) * math.sin(t)) for t in (a + (math.pi - 2 * a) * k / 18 for k in range(19))], t=head), H)
            f.fill(poly(m.ellipse(96, my * 2 + 1, 10, 5), t=head), SKIN)
        if mouth == "open":
            f.dots([(x, y) for x in range(45, 51) for y in range(my - 1, my + 3)], (150, 44, 60), head, A)
            f.dots([(x, my + 2) for x in range(46, 50)], m.PINK, head, A)
        else:
            f.dots([(x, my) for x in range(44, 52)] + [(43, my - 1), (52, my - 1), (42, my - 2), (53, my - 2)], fa.LIPS, head, A)
        if prop == "leaves":
            for k, (dx, ddy) in enumerate(((-22, -4), (-10, -13), (4, -11), (18, -3), (-3, -3), (12, -17), (-16, 6), (24, 8))):
                f.part(poly(m.ellipse(96 + dx, hy - hr + ddy + 6, 5, 3), m.rot(k * 40, 96 + dx, hy - hr + ddy + 6), t=head), fa.LEAF if k % 2 else HI)

        hat, HAT, HAT2 = P["hat"], P["hat"] and P["hat_a"], P["hat"] and P["hat_b"]
        if hat == "beanie":
            edge = hy - hr * 0.42
            dome = poly(fa.cap(96, hy, hr + 3, edge), t=head)
            f.part(dome, HAT)
            f.fill(dome & poly([(96 - hr - 6, edge - 7), (96 + hr + 6, edge - 7), (96 + hr + 6, edge + 1), (96 - hr - 6, edge + 1)], t=head), HAT2)
            f.part(poly(m.ellipse(96, hy - hr - 5, 6, 6), t=head), HAT2)
        if hat == "cap":
            edge = hy - hr * 0.5
            f.part(poly(m.ellipse(96 + hr * 0.6, edge - 1, hr * 0.75, 4), t=head), HAT2)
            f.part(poly(fa.cap(96, hy, hr + 2, edge), t=head), HAT)
            f.fill(poly(m.ellipse(96, hy - hr - 2, 3, 2), t=head), HAT2)
        if hat == "crown":
            top = hy - hr
            f.part(poly([(78, top + 6), (78, top - 15), (87, top - 5), (96, top - 16), (105, top - 5), (114, top - 15), (114, top + 6)], t=head), HAT)
            for dx in (-11, 0, 11):
                f.fill(poly(m.ellipse(96 + dx, top + 1, 2.6, 2.6), t=head), HAT2)
        if hat == "bow":
            bx, by = 96 + hr * 0.55, hy - hr * 0.8
            for s in (-1, 1):
                f.part(poly([(bx, by), (bx + s * 12, by - 8), (bx + s * 12, by + 8)], t=head), HAT)
            f.part(poly(m.ellipse(bx, by, 3.2, 3.2), t=head), HAT2)
        if hat == "flower":
            bx, by = 96 - hr * 0.62, hy - hr * 0.66
            for k in range(5):
                a = math.pi * 2 * k / 5 - math.pi / 2
                f.part(poly(m.ellipse(bx + 6 * math.cos(a), by + 6 * math.sin(a), 4.4, 4.4), t=head), HAT)
            f.fill(poly(m.ellipse(bx, by, 3.4, 3.4), t=head), HAT2)

        for ang, pre in ((arm_l, ()), (arm_r, (m.mirror_x,))):
            ax = 96 - sw - 1
            r = m.rot(ang, ax + 2, sy + 4)
            if outfit == "sweater":
                f.part(line([(ax, sy + 5), (ax - 3, sy + P["arm_len"] - 2)], P["arm_r"] + 0.6, r, *pre), P["top"])
            else:
                f.part(line([(ax, sy + 5), (ax - 4, sy + P["arm_len"])], P["arm_r"], r, *pre), SKIN)
            f.part(poly(m.ellipse(ax - 4.5, sy + P["arm_len"] + 5, P["arm_r"] + 0.4, P["arm_r"] + 0.4), r, *pre), SKIN)
        if prop == "book":
            f.part(poly([(74, sy + 20), (118, sy + 20), (118, sy + 46), (74, sy + 46)]), fa.BOOK)
            f.fill(poly([(77, sy + 21), (115, sy + 21), (115, sy + 43), (77, sy + 43)]), fa.PAGE)
            f.fill(line([(96, sy + 21), (96, sy + 43)], 1.1), fa.BOOK)
            for yy in (sy + 26, sy + 31, sy + 36):
                for x0 in (81, 100):
                    f.fill(line([(x0, yy), (x0 + 11, yy)], 0.9), SHADE)
        if prop == "doll":
            f.part(poly(m.ellipse(104, sy + 22, 7, 9)), fa.PAGE)
            f.part(poly(m.ellipse(106, sy + 9, 7, 7)), fa.DOLL)
            f.dots([(52, int(sy // 2) + 4), (54, int(sy // 2) + 4)], fa.INK, body)
    return f

def render(kind, show=("body",), **options):
    P = dict(BODIES[kind], hat_a=ROLES["hat"], hat_b=ROLES["hat2"])
    for part in (ROLES, PLAIN, options):
        P.update(part)
    with fa.fine():
        return [figure(P, show, **pose) for pose in POSES[kind]]

def over(frames, under):
    for f, u in zip(frames, under):
        f.px = {p: c for p, c in f.px.items() if u.px.get(p) != c}
    return frames

def sheet(job):
    kind, layer, name = job
    if layer == "base":
        frames = render(kind, outfit=name)
    elif layer == "hairb":
        frames = render(kind, ("back",), hair_style=name)
    elif layer == "hairf":
        frames = over(render(kind, ("body", "front"), hair_style=name), render(kind))
    elif layer == "motif":
        frames = over(render(kind, outfit="sweater", motif=name), render(kind, outfit="sweater"))
    elif layer == "hat":
        frames = over(render(kind, hat=name), render(kind))
    else:
        frames = over(render(kind, **{layer: True}), render(kind))
    fa.cells_png(OUT / f"fig_{kind}_{layer}{'_' + name if name else ''}.png", [frames], fa.FINE_W, fa.FINE_H, 0, fa.FINE_OY)
    return " ".join(str(part) for part in job if part)

def sheets(only=()):
    from multiprocessing import Pool
    jobs = [(kind, layer, name) for kind in BODIES for layer, names in (
        ("base", OUTFITS), ("hairb", HAIRS), ("hairf", HAIRS), ("motif", MOTIFS), ("hat", HATS), ("beard", (None,)), ("glasses", (None,)), ("cheeks", (None,)))
        for name in names if not only or layer in only or name in only]
    with Pool() as pool:
        for done in pool.imap_unordered(sheet, jobs):
            print("ok", done, flush=True)

if __name__ == "__main__":
    sheets(sys.argv[1:])

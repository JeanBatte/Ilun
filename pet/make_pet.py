#!/usr/bin/env python3

import math
import struct
import sys
import zlib
from pathlib import Path

FW, FH, PX = 192, 208, 4
GW, GH = FW // PX, FH // PX
OUT = 3
CW, CH = FW // OUT, FH // OUT
OX, OY = (CW - GW) // 2, CH - GH - 1

FUR = (28, 26, 38)
FUR_HI = (48, 44, 66)
RIM = (92, 83, 128)
BELLY = (62, 54, 90)
WING = (128, 72, 224)
WING_DK = (82, 44, 156)
HORN = (240, 226, 196)
HORN_DK = (176, 158, 118)
EYE = (255, 201, 40)
PUPIL = (16, 13, 24)
WHITE = (255, 255, 255)
PINK = (255, 143, 177)
WHISK = (150, 141, 186)
MOUTH = (150, 141, 186)

def rot(deg, cx, cy):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return lambda x, y: (cx + (x - cx) * c - (y - cy) * s, cy + (x - cx) * s + (y - cy) * c)

def shift(dx, dy):
    return lambda x, y: (x + dx, y + dy)

def squash(sx, sy, cx, cy):
    return lambda x, y: (cx + (x - cx) * sx, cy + (y - cy) * sy)

def mirror_x(x, y):
    return FW - x, y

def chain(*fs):
    def t(x, y):
        for f in fs:
            x, y = f(x, y)
        return x, y
    return t

def ellipse(cx, cy, rx, ry, n=36):
    return [(cx + rx * math.cos(2 * math.pi * i / n), cy + ry * math.sin(2 * math.pi * i / n))
            for i in range(n)]

def bezier(p0, p1, p2, n=10):
    return [((1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * p1[0] + t * t * p2[0],
             (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * p1[1] + t * t * p2[1])
            for t in (i / n for i in range(n + 1))]

def centers():
    for j in range(-OY, CH - OY):
        for i in range(-OX, CW - OX):
            yield i, j, (i + 0.5) * PX, (j + 0.5) * PX

def mask_poly(pts):
    out = set()
    n = len(pts)
    for i, j, x, y in centers():
        inside = False
        for k in range(n):
            (x1, y1), (x2, y2) = pts[k], pts[(k + 1) % n]
            if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
                inside = not inside
        if inside:
            out.add((i, j))
    return out

def mask_line(pts, r):
    out = set()
    for i, j, x, y in centers():
        for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
            dx, dy = x2 - x1, y2 - y1
            L = dx * dx + dy * dy
            t = 0 if L == 0 else max(0, min(1, ((x - x1) * dx + (y - y1) * dy) / L))
            if (x - x1 - t * dx) ** 2 + (y - y1 - t * dy) ** 2 <= r * r:
                out.add((i, j))
                break
    return out

class Frame:
    def __init__(self):
        self.px = {}

    def fill(self, mask, color):
        for p in mask:
            if -OX <= p[0] < CW - OX and -OY <= p[1] < CH - OY:
                self.px[p] = color

    def part(self, mask, color, rim=RIM):
        edge = {(i + a, j + b) for i, j in mask for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))} - mask
        self.fill(edge, rim)
        self.fill(mask, color)

    def tint(self, mask, color):
        for p in mask:
            if self.px.get(p) in (FUR, FUR_HI):
                self.px[p] = color

    def dots(self, cells, color, t, anchor=None):
        if not cells:
            return
        ax, ay = anchor or cells[0]
        x, y = t((ax + 0.5) * PX, (ay + 0.5) * PX)
        bx, by = math.floor(x / PX), math.floor(y / PX)
        sgn = -1 if t(1, 0)[0] < t(0, 0)[0] else 1
        self.fill({(bx + sgn * (i - ax), by + j - ay) for i, j in cells}, color)

def flip_cells(cells):
    return [(GW - 1 - i, j) for i, j in cells]

STAGES = {
    "baby": dict(horn=0.3, wing=0.45, body=(27, 23, 166), head=16, limbs=0.72, tail=0.65, grey=False, lid=False),
    "young": dict(horn=0.65, wing=0.75, body=(32, 29, 159), head=6, limbs=0.88, tail=0.85, grey=False, lid=False),
    "adult": dict(horn=1.0, wing=1.0, body=(36, 34, 154), head=0, limbs=1.0, tail=1.0, grey=False, lid=False),
    "elder": dict(horn=1.25, wing=1.0, body=(36, 34, 154), head=0, limbs=1.0, tail=1.0, grey=True, lid=True),
}
ST = STAGES["adult"]
MARK = None
COAT = None
COAT_A, COAT_B = (1, 136, 254), (1, 145, 254)

def coat_head(f, H):
    if COAT == "tabby":
        for a, b in (((96, 46), (96, 60)), ((84, 48), (87, 60)), ((108, 48), (105, 60)), ((47, 88), (60, 91)),
                     ((49, 99), (61, 99)), ((145, 88), (132, 91)), ((143, 99), (131, 99))):
            f.tint(mask_line(H([a, b]), 1.7), COAT_A)
    elif COAT == "tortie":
        f.tint(mask_poly(H(ellipse(70, 62, 22, 15))), COAT_A)
        f.tint(mask_poly(H(ellipse(130, 100, 15, 11))), COAT_B)
        f.tint(mask_poly(H(ellipse(122, 54, 11, 8))), COAT_B)
    elif COAT == "spots":
        for x, y, r in ((66, 58, 7), (120, 52, 6), (140, 84, 6), (56, 104, 5), (100, 66, 4)):
            f.tint(mask_poly(H(ellipse(x, y, r, r - 1))), COAT_A)
    elif COAT == "mask":
        f.tint(mask_poly(H(ellipse(96, 100, 31, 25))), COAT_A)
    elif COAT == "bicolor":
        f.tint(mask_poly(H(ellipse(96, 122, 30, 17))), COAT_B)
        f.tint(mask_line(H([(96, 54), (96, 104)]), 4.5), COAT_B)
    elif COAT == "patch":
        f.tint(mask_poly(H(ellipse(71, 91, 19, 17))), COAT_A)
        f.tint(mask_poly(H(ellipse(128, 52, 12, 8))), COAT_B)

def coat_body(f, P, rx, cy):
    if COAT == "tabby":
        for y in (cy - 9, cy + 2, cy + 13):
            f.tint(mask_line(P([(96 - rx, y), (96 - rx + 11, y + 2)]), 1.7), COAT_A)
            f.tint(mask_line(P([(96 + rx, y), (96 + rx - 11, y + 2)]), 1.7), COAT_A)
    elif COAT == "tortie":
        f.tint(mask_poly(P(ellipse(96 - rx + 9, cy - 5, 11, 10))), COAT_B)
        f.tint(mask_poly(P(ellipse(96 + rx - 10, cy + 8, 11, 9))), COAT_A)
    elif COAT == "spots":
        for dx, dy, r in ((-rx + 7, -8, 5), (rx - 8, -2, 5), (-rx + 10, 10, 4), (rx - 6, 14, 4)):
            f.tint(mask_poly(P(ellipse(96 + dx, cy + dy, r, r))), COAT_A)
    elif COAT == "patch":
        f.tint(mask_poly(P(ellipse(96 + rx - 9, cy + 4, 12, 13))), COAT_A)

def coat_tail(f, pts, w):
    if COAT == "tabby":
        for i in (3, 6, 9):
            f.tint(mask_line(pts[i:i + 2], w), COAT_A)
    elif COAT == "tortie":
        f.tint(mask_line(pts[5:9], w), COAT_A)
    elif COAT == "spots":
        for i in (4, 8):
            f.tint(mask_line(pts[i:i + 2], w * 0.7), COAT_A)
    elif COAT == "mask":
        f.tint(mask_line(pts[6:], w), COAT_A)
    elif COAT == "bicolor":
        f.tint(mask_line(pts[9:], w), COAT_B)

def coat_curl(f, P, bx, by, k):
    if COAT == "tabby":
        for dx in (-18, -2, 14, 28):
            f.tint(mask_line(P([(bx + dx * k, by - 23 * k), (bx + (dx + 3) * k, by - 9 * k)]), 1.7), COAT_A)
    elif COAT == "tortie":
        f.tint(mask_poly(P(ellipse(bx - 10 * k, by - 10 * k, 14 * k, 10 * k))), COAT_A)
        f.tint(mask_poly(P(ellipse(bx + 22 * k, by - 4 * k, 12 * k, 9 * k))), COAT_B)
    elif COAT == "spots":
        for dx, dy in ((-16, -12), (4, -16), (24, -8), (-2, 2)):
            f.tint(mask_poly(P(ellipse(bx + dx * k, by + dy * k, 5 * k, 4 * k))), COAT_A)
    elif COAT == "patch":
        f.tint(mask_poly(P(ellipse(bx + 16 * k, by - 8 * k, 15 * k, 11 * k))), COAT_A)
ACC = None
WINGS = HORNS = True
ZOOM = 1.0
GREY = (86, 82, 108)

SPECIES = "cat"
BEAK, BEAK_DK = (255, 170, 60), (214, 120, 36)
TAIL_PINK = (232, 150, 170)
WHISKERS = ("cat", "rabbit", "mouse")

def draw_tail(f, P, tr, grow, k, cat_tail):
    sp = SPECIES
    if sp == "cat":
        cat_tail()
    elif sp == "dog":
        f.part(mask_line(P(grow(bezier((120, 178), (154, 182), (158, 148), 10)), tr), 5.2 * (0.6 + 0.4 * k)), FUR)
    elif sp == "rabbit":
        f.part(mask_poly(P(grow(ellipse(134, 180, 10, 10)), tr)), BELLY)
    elif sp == "mouse":
        f.part(mask_line(P(grow(bezier((122, 184), (178, 200), (184, 146), 14)), tr), 1.3), TAIL_PINK)
    elif sp == "bird":
        f.part(mask_poly(P(grow([(118, 168), (158, 144), (166, 158), (174, 172), (166, 188), (120, 190)]), tr)), WING)
        for rib in ([(126, 178), (160, 156)], [(126, 182), (166, 176)]):
            f.fill(mask_line(P(grow(rib), tr), 1.6), WING_DK)
    elif sp == "iguana":
        tp = grow(bezier((120, 180), (182, 198), (188, 150), 14))
        f.part(mask_line(P(tp, tr), 3.4 * (0.6 + 0.4 * k)), FUR)
        f.part(mask_line(P(tp[:8], tr), 6.4 * (0.6 + 0.4 * k)), FUR)
        for a in (3, 6, 9, 12):
            f.fill(mask_line(P(tp[a:a + 1] * 2, tr), 2.2), BELLY)

def ears_back(f, H, ears):
    sp, d = SPECIES, 16 * ears
    for pre in ((), (mirror_x,)):
        if sp == "cat":
            f.part(mask_poly(H([(50, 72), (44 - d * 0.6, 22 + d), (84, 44)], pre)), FUR)
            f.fill(mask_poly(H([(55, 62), (50 - d * 0.6, 32 + d), (74, 47)], pre)), PINK)
        elif sp == "rabbit":
            r = (rot(-8 - 62 * ears, 72, 54),) + pre
            f.part(mask_poly(H(ellipse(71, 24, 11, 31), r)), FUR)
            f.fill(mask_poly(H(ellipse(71, 27, 5, 22), r)), PINK)
        elif sp == "mouse":
            f.part(mask_poly(H(ellipse(52 - d * 0.3, 46 + d * 0.8, 23, 23), pre)), FUR)
            f.fill(mask_poly(H(ellipse(53 - d * 0.3, 47 + d * 0.8, 14, 14), pre)), PINK)
    if sp == "bird":
        h = 1 - 0.6 * ears
        crest = [(86, 50), (80, 50 - 26 * h), (93, 50 - 12 * h), (99, 50 - 36 * h), (104, 50 - 12 * h), (116, 50 - 24 * h), (108, 50)]
        f.part(mask_poly(H(crest, ())), WING)
    elif sp == "iguana":
        top = lambda x: 86 - 43 * math.sqrt(max(0.0, 1 - ((x - 96) / 51) ** 2)) + 5
        pts = []
        for n in range(6):
            x0 = 63 + 11 * n
            pts += [(x0, top(x0)), (x0 + 6.5, top(x0 + 5.5) - 15 * (1 - 0.6 * ears))]
        pts += [(129, top(129)), (96, 60)]
        f.part(mask_poly(H(pts, ())), WING)

def ears_front(f, H, ears):
    sp = SPECIES
    if sp == "dog":
        for pre in ((), (mirror_x,)):
            f.part(mask_poly(H(ellipse(49, 88 + 7 * ears, 12, 27), (rot(9, 56, 62),) + pre)), WING)
        f.fill(mask_poly(H(ellipse(96, 109, 21, 14), ())), BELLY)
    elif sp == "iguana":
        for pre in ((), (mirror_x,)):
            f.fill(mask_poly(H(ellipse(58, 106, 6.5, 6.5), pre)), BELLY)

def nose(f, head):
    sp = SPECIES
    if sp == "dog":
        f.dots([(22, 25), (23, 25), (24, 25), (25, 25), (23, 26), (24, 26)], PUPIL, head, (23, 26))
    elif sp == "iguana":
        f.dots([(22, 26), (25, 26)], PUPIL, head, (23, 26))
    elif sp == "spider":
        f.dots([(18, 18), (20, 17), (27, 17), (29, 18)], EYE, head, (23, 26))
    elif sp != "bird":
        f.dots([(23, 26), (24, 26)], PINK, head)

def beak(f, head, is_open):
    if is_open:
        f.dots([(23, 25), (24, 25), (22, 26), (23, 26), (24, 26), (25, 26)], BEAK, head, (23, 26))
        f.dots([(23, 27), (24, 27)], (120, 30, 60), head, (23, 26))
        f.dots([(22, 28), (23, 28), (24, 28), (25, 28)], BEAK_DK, head, (23, 26))
    else:
        f.dots([(22, 26), (23, 26), (24, 26), (25, 26), (23, 27), (24, 27)], BEAK, head, (23, 26))
        f.dots([(23, 28), (24, 28)], BEAK_DK, head, (23, 26))

def set_stage(name):
    global ST
    ST = STAGES[name]

def scale_pts(pts, kx, ky, cx, cy):
    return [(cx + (x - cx) * kx, cy + (y - cy) * ky) for x, y in pts]

def eye_cells(x0, y0, look, blink):
    lx, ly = look
    if blink >= 2:
        return [(x0 + 1, y0 + 2), (x0 + 2, y0 + 2), (x0 + 3, y0 + 2), (x0, y0 + 3), (x0 + 4, y0 + 3)], [], []
    if blink >= 1:
        return [(x0 + c, y0 + 3) for c in range(5)], [], []
    rows = (range(1, 6) if ST["lid"] else range(6)) if blink < 0.5 else range(2, 5)
    iris = [(x0 + c, y0 + r) for r in rows for c in range(5)
            if not (r in (1 if ST["lid"] else 0, 5) and c in (0, 4))]
    pc = max(0, min(4, 2 + lx))
    top = max(0, min(2, 1 + ly))
    pupil = [(x0 + pc, y0 + r) for r in range(top, top + 4) if r in rows]
    hc = pc - 1 if pc > 0 else pc + 1
    shine = [(x0 + hc, y0 + top + 1)] if (top + 1) in rows else []
    return iris, pupil, shine

def cat(dy=0.0, squash_k=0.0, look=(0, 0), blink=0.0, mouth="smile",
        wing_l=0.0, wing_r=0.0, tail_a=0.0, arm_l=0.0, arm_r=0.0,
        head_tilt=0.0, head_dy=0.0, lean=0.0, ears=0.0, feet=(0, 0), flip=False, paw=None, tongue=False):
    f = Frame()
    last = (mirror_x,) if flip else ()
    body = chain(squash(1 + 0.08 * squash_k, 1 - 0.12 * squash_k, 96, 196),
                 rot(lean, 96, 196), shift(0, -dy), *(() if ZOOM == 1 else (squash(ZOOM, ZOOM, 96, 196),)), *last)
    head = chain(rot(head_tilt, 96, 120), shift(0, head_dy + ST["head"]), body)
    rx, ry, cy = ST["body"]
    k = ST["limbs"]

    def P(pts, *pre, t=body):
        tt = chain(*pre, t)
        return [tt(x, y) for x, y in pts]

    grow = lambda pts: pts if ST["tail"] == 1 and rx == 36 else \
        [(x + (rx - 36) * 0.72, y) for x, y in scale_pts(pts, ST["tail"], ST["tail"], 122, 178)]
    tp = grow(bezier((122, 178), (172, 190), (176, 160), 12))
    tr = rot(tail_a, 124, 178)
    def cat_tail():
        f.part(mask_line(P(tp, tr), 4.6 * (0.6 + 0.4 * k)), FUR)
        f.part(mask_poly(P(grow([(166, 162), (178, 140), (188, 164), (177, 158)]), tr)), WING)
    draw_tail(f, P, tr, grow, k, cat_tail)
    if SPECIES == "cat":
        coat_tail(f, P(tp, tr), 4.6 * (0.6 + 0.4 * k))

    wing = [(70, 126), (26, 88), (28, 108), (20, 122), (33, 124), (37, 136),
            (47, 133), (53, 144), (62, 140), (70, 144)]
    for ang, pre in ((wing_l, ()), (wing_r, (mirror_x,))) if WINGS else ():
        wr = chain(rot(ang, 70, 128), shift(0, ST["head"] * 1.3))
        small = lambda pts: scale_pts(pts, ST["wing"], ST["wing"], 70, 132)
        f.part(mask_poly(P(small(wing), wr, *pre)), WING)
        for rib in ([(68, 130), (38, 132)], [(68, 132), (54, 141)]):
            f.fill(mask_line(P(small(rib), wr, *pre), 1.6), WING_DK)

    if SPECIES == "spider":
        for side, (lift, pre) in enumerate(((feet[0], ()), (feet[1], (mirror_x,)))):
            w = tail_a * (0.5 if side else -0.5)
            for i in (0, 1):
                leg = [(96 - rx + 8, cy - 8 + 12 * i), (96 - rx - 15 + 7 * i, cy - 30 + 16 * i - lift + w * (1 - 2 * i)),
                       (96 - rx - 27 + 12 * i, 194 - lift)]
                f.part(mask_line(P(leg, *pre), 1.6 + 1.2 * k), FUR)

    for lift, pre in ((feet[0], ()), (feet[1], (mirror_x,))):
        f.part(mask_poly(P(ellipse(96 - rx * 5 / 9, 188 - lift, 14 * k, 7 * (0.5 + 0.5 * k)), *pre)), BEAK if SPECIES == "bird" else FUR)
    f.part(mask_poly(P(ellipse(96, cy, rx, ry))), FUR)
    f.fill(mask_poly(P(ellipse(96, cy + 6, rx * 5 / 9, ry * 23 / 34))), BELLY)
    for y, w in ((cy - 6, rx / 3), (cy + 4, rx * 4 / 9), (cy + 14, rx / 3)):
        f.fill(mask_line(P([(96 - w, y), (96 + w, y)]), 1.9), RIM)
    coat_body(f, P, rx, cy)

    for ang, pre in ((arm_l, ()), (arm_r, (mirror_x,)))[1 if paw else 0:]:
        f.part(mask_poly(P(ellipse(100 - rx, cy, 8 * k, 14 * k), rot(ang, 104 - rx, cy - 14 * k), *pre)), FUR)

    H = lambda pts, pre=(): P(pts, *pre, t=head)
    ears_back(f, H, ears)

    f.part(mask_poly(P(ellipse(96, 86, 51, 43), t=head)), FUR)
    f.fill(mask_poly(P(ellipse(78, 60, 16, 5), t=head)), FUR_HI)
    ears_front(f, H, ears)
    coat_head(f, H)

    for pre in ((), (mirror_x,)) if HORNS else ():
        horn = scale_pts([(73, 50), (69, 30), (74, 8), (81, 28), (85, 48)], 0.5 + 0.5 * ST["horn"], ST["horn"], 79, 50)
        f.part(mask_poly(P(horn, *pre, t=head)), HORN, HORN_DK)
    if ST["grey"]:
        f.fill(mask_poly(P(ellipse(96, 110, 19, 11), t=head)), GREY)

    if MARK:
        f.dots(MARK[0], MARK[1], head)
    for cells, colour in ACC or ():
        f.dots(cells, colour, head, (24, 15))

    for x0 in (16, 27):
        iris, pupil, shine = eye_cells(x0, 20, look, blink)
        c = (x0 + 2, 23)
        f.dots(iris, EYE, head, c)
        f.dots(pupil, PUPIL, head, c)
        f.dots(shine, WHITE, head, c)
    sp = SPECIES
    nose(f, head)
    if sp == "bird":
        beak(f, head, mouth == "open")
    elif mouth == "open":
        f.dots([(22, 28), (23, 28), (24, 28), (25, 28), (23, 29), (24, 29)], (120, 30, 60), head, (23, 26))
        f.dots([(22, 28), (25, 28)], WHITE, head, (23, 26))
        if sp == "dog":
            f.dots([(23, 29), (24, 29), (23, 30), (24, 30)], PINK, head, (23, 26))
    elif mouth == "sad":
        f.dots([(22, 28), (23, 28), (24, 28), (25, 28), (21, 29), (26, 29)], MOUTH, head, (23, 26))
    else:
        f.dots([(21, 27), (26, 27), (22, 28), (23, 28), (24, 28), (25, 28)], MOUTH, head, (23, 26))
        if sp == "rabbit":
            f.dots([(23, 29), (24, 29)], WHITE, head, (23, 26))
        elif sp == "spider":
            f.dots([(22, 29), (25, 29)], WHITE, head, (23, 26))
        elif sp == "iguana":
            f.dots([(20, 27), (27, 27), (19, 26), (28, 26)], MOUTH, head, (23, 26))
        elif sp != "dog":
            f.dots([(25, 29)], WHITE, head, (23, 26))
    if sp in WHISKERS:
        whisk = [(12, 25), (13, 25), (12, 27), (13, 27)] + ([(11, 24), (11, 28)] if ST["grey"] else [])
        f.dots(whisk, WHISK, head)
        f.dots(flip_cells(whisk), WHISK, head)
    if tongue and sp != "bird":
        f.dots([(22, 29), (23, 29), (22, 30)], PINK, head, (23, 26))
    if paw:
        tip = P([paw], t=head)[0]
        f.part(mask_line(P([(104 - rx, cy - 8 * k)]) + [tip], 7 * k), FUR)
        f.part(mask_poly(P(ellipse(paw[0], paw[1], 9 * k, 8 * k), t=head)), FUR)
    return f

def sheet():
    sin = lambda k, n: math.sin(2 * math.pi * k / n)
    rows = []

    rows.append([cat(), cat(squash_k=0.3, tail_a=5), cat(squash_k=0.5, tail_a=10, wing_l=5, wing_r=5),
                 cat(squash_k=0.3, tail_a=5, blink=1), cat(tail_a=-4), cat(wing_l=-4, wing_r=-4),
                 cat()])

    def run(k, flip):
        s_ = sin(k, 8)
        return cat(dy=6 * abs(s_), lean=7, look=(1, 0), feet=(9 * max(0, s_), 9 * max(0, -s_)),
                   arm_l=28 * s_, arm_r=-28 * s_, wing_l=14 * sin(k, 4), wing_r=14 * sin(k, 4),
                   tail_a=8 * s_, flip=flip)
    rows.append([run(k, False) for k in range(8)])
    rows.append([run(k, True) for k in range(8)])

    rows.append([cat(arm_r=a, mouth="open", head_tilt=t)
                 for a, t in ((110, -3), (150, 3), (110, -3), (150, 3))])

    rows.append([cat(squash_k=1.0, wing_l=-12, wing_r=-12),
                 cat(dy=24, wing_l=24, wing_r=24, mouth="open", feet=(-3, -3)),
                 cat(dy=44, wing_l=-18, wing_r=-18, mouth="open", arm_l=60, arm_r=60, feet=(-3, -3)),
                 cat(dy=22, wing_l=24, wing_r=24),
                 cat(squash_k=0.8, wing_l=-8, wing_r=-8)])

    fail = zip((0, .4, .8, 1, 1, 1, .5, 0), (0, 2, 4, 6, 6, 6, 3, 0),
               (0, -8, -16, -22, -22, -22, -10, 0), (0, 0, .6, 1, 1, .6, 0, 0))
    rows.append([cat(ears=e, head_dy=h, wing_l=w, wing_r=w, blink=b, squash_k=e * 0.6,
                     mouth="smile" if k == 7 else "sad", tail_a=-10 * e)
                 for k, (e, h, w, b) in enumerate(fail)])

    rows.append([cat(), cat(look=(-2, 0), head_tilt=-4), cat(look=(2, 0), head_tilt=4),
                 cat(arm_r=120, mouth="open"), cat(arm_r=150, mouth="open", dy=4),
                 cat(arm_l=130, arm_r=130, mouth="open", dy=10, wing_l=16, wing_r=16)])

    rows.append([cat(dy=d, wing_l=w, wing_r=w, look=(0, 1), arm_l=a, arm_r=-a,
                     feet=(-2, -2), tail_a=w / 3)
                 for d, w, a in ((8, 24, 20), (12, -20, -20), (16, 24, 20),
                                 (12, -20, -20), (8, 24, 20), (12, -20, -20))])

    rows.append([cat(arm_l=-115, look=l, head_tilt=t, blink=b)
                 for l, t, b in (((0, 0), 0, 0), ((1, -1), 3, 0), ((2, -1), 5, 0),
                                 ((1, -1), 3, 1), ((-1, -1), -3, 0), ((-2, -1), -5, 0))])

    gaze = []
    for k in range(16):
        sx, cy = math.sin(math.pi * k / 8), -math.cos(math.pi * k / 8)
        gaze.append(cat(look=(round(2 * sx), (cy > 0.3) - (cy < -0.3)),
                        lean=3 * sx, head_dy=2 * cy))
    rows += [gaze[:8], gaze[8:]]
    return rows

def curl(breath=0.0, yawn=False):
    f = Frame()
    zoom = () if ZOOM == 1 else (squash(ZOOM, ZOOM, 96, 196),)
    body = chain(*zoom)
    k = ST["body"][0] / 36
    lift = -6 if yawn else 0
    head = chain(squash(0.9, 0.9, 96, 86), rot(-9 if not yawn else -3, 96, 86), shift(-24 + (1 - k) * 10, 70 + lift + breath), *zoom)
    P = lambda pts, t=body: [t(x, y) for x, y in pts]
    bx, by = 116 - (1 - k) * 14, 172 + (1 - k) * 8

    f.part(mask_poly(P(ellipse(bx, by - breath, 44 * k, (25 + 2 * breath) * k))), FUR)
    f.fill(mask_poly(P(ellipse(bx + 6 * k, by - 12 * k - breath, 22 * k, 5 * k))), FUR_HI)
    coat_curl(f, P, bx, by - breath, k)
    wing = scale_pts([(bx - 2, by - 20), (bx + 30, by - 34), (bx + 27, by - 21), (bx + 36, by - 13), (bx + 22, by - 9), (bx + 6, by - 8)],
                     0.5 + 0.5 * ST["wing"], 0.5 + 0.5 * ST["wing"], bx + 8, by - 12)
    if WINGS:
        f.part(mask_poly(P([(x, y - breath) for x, y in wing])), WING)
    if WINGS:
        f.fill(mask_line(P([(wing[0][0] + 3, wing[0][1] + 4 - breath), (wing[3][0] - 4, wing[3][1] - 1 - breath)]), 1.6), WING_DK)

    tail = bezier((bx + 36 * k, by + 10 * k), (bx + 34 * k, 204), (bx - 30 * k, 192), 12)
    sp, tk = SPECIES, 0.6 + 0.4 * ST["limbs"]
    tx, ty = tail[-1]
    if sp == "cat":
        f.part(mask_line(P(tail), 4.4 * tk), FUR)
        f.part(mask_poly(P([(tx + 2, ty - 5), (tx - 14, ty - 2), (tx + 1, ty + 5)])), WING)
    elif sp == "dog":
        f.part(mask_line(P(tail[:8]), 5 * tk), FUR)
    elif sp == "rabbit":
        f.part(mask_poly(P(ellipse(bx + 40 * k, by + 8 * k, 9, 9))), BELLY)
    elif sp == "mouse":
        f.part(mask_line(P(tail), 1.3), TAIL_PINK)
    elif sp == "bird":
        f.part(mask_poly(P([(bx + 30 * k, by - 6 * k), (bx + 58 * k, by - 2 * k), (bx + 60 * k, by + 14 * k), (bx + 32 * k, by + 16 * k)])), WING)
    elif sp == "iguana":
        f.part(mask_line(P(tail), 3.4 * tk), FUR)
        f.part(mask_line(P(tail[:7]), 6 * tk), FUR)
    elif sp == "spider":
        for i in range(3):
            x = bx - 18 * k + 26 * k * i
            f.part(mask_line(P([(x, by - 12 * k - breath), (x + 10 * k, by - 34 * k - breath), (x + 22 * k, by + 20 * k)]), 1.6 + 1.2 * ST["limbs"]), FUR)
        f.part(mask_poly(P(ellipse(bx, by - breath, 44 * k, (25 + 2 * breath) * k))), FUR)

    H = lambda pts, pre=(): P(pts, chain(*pre, head))
    ears_back(f, H, 0.5)
    f.part(mask_poly(P(ellipse(96, 86, 51, 43), head)), FUR)
    f.fill(mask_poly(P(ellipse(78, 60, 16, 5), head)), FUR_HI)
    ears_front(f, H, 0.5)
    coat_head(f, H)
    for pre in ((), (mirror_x,)) if HORNS else ():
        horn = scale_pts([(73, 50), (69, 30), (74, 8), (81, 28), (85, 48)], 0.5 + 0.5 * ST["horn"], ST["horn"], 79, 50)
        f.part(mask_poly(P(horn, chain(*pre, head))), HORN, HORN_DK)
    if ST["grey"]:
        f.fill(mask_poly(P(ellipse(96, 110, 19, 11), head)), GREY)
    if MARK:
        f.dots(MARK[0], MARK[1], head)
    for cells, colour in ACC or ():
        f.dots(cells, colour, head, (24, 15))
    for x0 in (16, 27):
        iris, _, _ = eye_cells(x0, 20, (0, 0), 2 if yawn else 1)
        f.dots(iris, EYE, head, (x0 + 2, 23))
    nose(f, head)
    if sp == "bird":
        beak(f, head, yawn)
    elif yawn:
        f.dots([(c, r) for c in range(22, 26) for r in range(28, 32)], (120, 30, 60), head, (23, 26))
        f.dots([(22, 28), (25, 28)], WHITE, head, (23, 26))
        f.dots([(23, 31), (24, 31)], PINK, head, (23, 26))
    else:
        f.dots([(21, 27), (26, 27), (22, 28), (23, 28), (24, 28), (25, 28)], MOUTH, head, (23, 26))
    if sp in WHISKERS:
        whisk = [(12, 25), (13, 25), (12, 27), (13, 27)] + ([(11, 24), (11, 28)] if ST["grey"] else [])
        f.dots(whisk, WHISK, head)
        f.dots(flip_cells(whisk), WHISK, head)

    f.part(mask_poly(P(ellipse(bx - 22 * k, 191, 11 * k, 4.5))), FUR)
    return f

def extras():
    return [

        [cat(mouth="open", head_dy=2), cat(head_dy=5, blink=2),
         cat(mouth="open", head_dy=2), cat(head_dy=5, blink=2)],

        [curl(0), curl(1), curl(0, yawn=True),
         cat(blink=2, squash_k=1.4, head_dy=14, wing_l=30, wing_r=30, tail_a=-40, arm_l=-60, arm_r=-60, ears=0.5),
         cat(blink=2, squash_k=-0.8, head_dy=-6, wing_l=40, wing_r=40, tail_a=-20, arm_l=130, arm_r=130, mouth="open")],

        [cat(blink=2, head_tilt=t, tail_a=a, squash_k=0.2)
         for t, a in ((-4, 8), (0, 0), (4, -8), (0, 0))],

        [cat(ears=1, look=(-2, 0), mouth="sad", head_tilt=-4, wing_l=-15, wing_r=-15),
         cat(ears=1, look=(-2, 0), mouth="sad", head_tilt=-4, wing_l=-15, wing_r=-15, blink=0.6)],

        [cat(mouth="open", look=(0, -1), arm_l=120, arm_r=120),
         cat(mouth="open", look=(0, -1), arm_l=140, arm_r=140, dy=4)],

        [cat(mouth="open", wing_l=10, wing_r=10, squash_k=0.3),
         cat(mouth="open", wing_l=24, wing_r=24, head_dy=-2),
         cat(mouth="open", wing_l=18, wing_r=18, head_dy=-1, blink=0.6)],
        [cat(blink=2, head_tilt=-3, paw=(74, 128), tail_a=4),
         cat(blink=2, head_tilt=-5, paw=(80, 120), tongue=True, tail_a=6),
         cat(blink=2, head_tilt=-5, paw=(79, 117), tongue=True, tail_a=8),
         cat(blink=2, head_tilt=-5, paw=(80, 120), tongue=True, tail_a=6),
         cat(blink=2, head_tilt=-2, paw=(70, 108), tail_a=2, ears=0.3),
         cat(blink=2, head_tilt=3, paw=(64, 90), tail_a=-4, ears=0.6),
         cat(blink=2, head_tilt=5, paw=(62, 72), tail_a=-8, ears=0.8),
         cat(blink=2, head_tilt=1, paw=(68, 100), tail_a=-2, ears=0.4)],
    ]

def write_png(path, rows, scale=1):
    cols = max(len(r) for r in rows)
    w, h = cols * FW * scale, len(rows) * FH * scale
    step = OUT * scale
    empty = b"\x00\x00\x00\x00"
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        r, yy = divmod(y, FH * scale)
        j = yy // step - OY
        for c in range(cols):
            px = rows[r][c].px if c < len(rows[r]) else {}
            for xx in range(FW * scale):
                col = px.get((xx // step - OX, j))
                raw += bytes(col) + b"\xff" if col else empty

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))

if __name__ == "__main__":
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent
    write_png(out / "previews" / "preview.png", [[cat()]], 3)

    (out / "stages").mkdir(exist_ok=True)
    for stage in sys.argv[2:] or list(STAGES):
        set_stage(stage)
        base, ext = (out / "spritesheet.png", out / "extras.png") if stage == "adult" else \
                    (out / "stages" / f"{stage}.png", out / "stages" / f"{stage}_extras.png")
        rows, more = sheet(), extras()
        write_png(base, rows)
        write_png(ext, [r + [Frame()] * (8 - len(r)) for r in more])
        print("ok", stage, sum(len(r) for r in rows), "poses +", sum(len(r) for r in more), "extras")
    set_stage("adult")

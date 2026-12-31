#!/usr/bin/env python3

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import make_pet as m
import family as fa

OUT = Path(__file__).parent / "editor"
key = lambda k: (1, 10 + 9 * k, 254)
CAT = {n: key(i) for i, n in enumerate(("FUR", "FUR_HI", "RIM", "BELLY", "WING", "WING_DK", "HORN", "HORN_DK",
                                        "EYE", "WHISK", "MOUTH", "GREY"))}
MARK = key(13)
FIG = {n: (254, 10 + 9 * i, 1) for i, n in enumerate(("hair", "hair_hi", "SKIN", "SHADE", "top", "legs", "cuff", "shoes", "eye"))}
MARKS = {
    "bolt": [(24, 13), (23, 14), (23, 15), (24, 15), (24, 16), (23, 17)],
    "star": [(24, 13), (24, 14), (22, 15), (23, 15), (24, 15), (25, 15), (26, 15), (24, 16), (24, 17)],
    "moon": [(24, 13), (25, 13), (23, 14), (24, 14), (23, 15), (23, 16), (24, 16), (24, 17), (25, 17)],
    "heart": [(22, 13), (23, 13), (25, 13), (26, 13), (22, 14), (23, 14), (24, 14), (25, 14), (26, 14),
              (23, 15), (24, 15), (25, 15), (24, 16)],
    "diamond": [(24, 13), (23, 14), (24, 14), (25, 14), (22, 15), (23, 15), (24, 15), (25, 15), (26, 15),
                (23, 16), (24, 16), (25, 16), (24, 17)],
    "paw": [(22, 13), (24, 12), (26, 13), (23, 15), (24, 15), (25, 15), (23, 16), (24, 16), (25, 16), (24, 14)],
}
ACC_A, ACC_B = key(16), key(17)
box = lambda x0, x1, y0, y1: [(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)]
ring = lambda x0, x1, y0, y1: [p for p in box(x0, x1, y0, y1) if p[0] in (x0, x1) or p[1] in (y0, y1)]
ACCS = {
    "bow": ([(31, 9), (31, 10), (31, 11), (32, 10), (34, 10), (35, 9), (35, 10), (35, 11), (32, 9), (32, 11), (34, 9), (34, 11)], [(33, 10)]),
    "flower": ([(13, 11), (14, 11), (12, 12), (15, 12), (12, 13), (15, 13), (13, 14), (14, 14)], [(13, 12), (14, 12), (13, 13), (14, 13)]),
    "crown": (box(19, 28, 9, 10) + [(19, 8), (19, 7), (22, 8), (25, 8), (28, 8), (28, 7), (23, 7), (24, 7), (23, 8), (24, 8)], [(21, 10), (26, 10), (23, 6), (24, 6)]),
    "beanie": (box(21, 26, 7, 7) + box(19, 28, 8, 8) + box(17, 30, 9, 11), box(17, 30, 12, 12) + box(23, 24, 5, 6)),
    "glasses": (ring(15, 21, 19, 26) + ring(26, 32, 19, 26) + box(22, 25, 22, 22), []),
    "collar": (box(17, 30, 31, 32), [(23, 33), (24, 33), (23, 34), (24, 34)]),
    "scarf": (box(16, 31, 30, 32) + box(27, 29, 33, 36), box(16, 31, 31, 31) + [(27, 35), (28, 35), (29, 35)]),
}

COATS = ("tabby", "tortie", "spots", "mask", "bicolor", "patch")

def coats():
    for k, v in CAT.items():
        setattr(m, k, v)
    m.Frame.part.__defaults__ = (CAT["RIM"],)
    m.SPECIES, m.MARK, m.WINGS, m.HORNS = "cat", None, True, True
    for stage in m.STAGES:
        m.set_stage(stage)
        for name in COATS:
            m.COAT = name
            rows = cat_rows()
            for r in rows:
                for f in r:
                    f.px = {p: c for p, c in f.px.items() if c in (m.COAT_A, m.COAT_B)}
            fa.cells_png(OUT / f"coat_{name}_{stage}.png", rows, m.CW, m.CH, m.OX, m.OY)
        m.COAT = None
        print("ok coat", stage, flush=True)

def roles():
    (OUT / "roles.js").write_text("const ROLES = " + json.dumps({"cat": dict(CAT, MARK=MARK, COAT=m.COAT_A, COAT2=m.COAT_B, ACC=ACC_A, ACC2=ACC_B), "fig": FIG,
                                                                "marks": list(MARKS), "coats": list(COATS), "accs": list(ACCS)}) + ";\n")

def extra(job):
    kind, name, stage = job
    for k, v in CAT.items():
        setattr(m, k, v)
    m.Frame.part.__defaults__ = (CAT["RIM"],)
    m.SPECIES, m.MARK, m.COAT, m.ACC, m.WINGS, m.HORNS = "cat", None, None, None, kind != "acc", kind != "acc"
    m.set_stage(stage)
    if kind == "coat":
        m.COAT, keep = name, (m.COAT_A, m.COAT_B)
    elif kind == "mark":
        m.MARK, keep = (MARKS[name], MARK), (MARK,)
    else:
        m.ACC, keep = [(ACCS[name][0], ACC_A), (ACCS[name][1], ACC_B)], (ACC_A, ACC_B)
    rows = cat_rows()
    for r in rows:
        for f in r:
            f.px = {p: c for p, c in f.px.items() if c in keep}
    fa.cells_png(OUT / f"{kind}_{name}_{stage}.png", rows, m.CW, m.CH, m.OX, m.OY)
    return f"{kind} {name} {stage}"

def extras(names):
    from multiprocessing import Pool
    jobs = [(kind, name, stage) for kind, group in (("coat", COATS), ("mark", MARKS), ("acc", ACCS)) for name in group if name in names for stage in m.STAGES]
    with Pool() as pool:
        for done in pool.imap_unordered(extra, jobs):
            print("ok", done, flush=True)

def cat_rows():
    return [r + [m.Frame()] * (8 - len(r)) for r in m.sheet() + m.extras()]

SPECIES = ("cat", "dog", "rabbit", "mouse", "bird", "iguana", "spider")

def animal(job):
    sp, stage = job
    for k, v in CAT.items():
        setattr(m, k, v)
    m.Frame.part.__defaults__ = (CAT["RIM"],)
    m.SPECIES, m.MARK = sp, None
    m.set_stage(stage)
    for w in (0, 1):
        for h in (0, 1):
            m.WINGS, m.HORNS = bool(w), bool(h)
            fa.cells_png(OUT / f"{sp}_{stage}_{w}{h}.png", cat_rows(), m.CW, m.CH, m.OX, m.OY)
    return f"{sp} {stage}"

def animals():
    from multiprocessing import Pool
    with Pool() as pool:
        for done in pool.imap_unordered(animal, [(sp, st) for sp in SPECIES[1:] for st in m.STAGES]):
            print("ok", done, flush=True)

def main():
    if "animals" in sys.argv:
        return animals()
    if "extras" in sys.argv:
        extras(sys.argv[2:] if len(sys.argv) > 2 and sys.argv[1] == "extras" else list(COATS) + list(MARKS) + list(ACCS))
        return roles()
    if "coat" in sys.argv:
        coats()
        return roles()
    OUT.mkdir(exist_ok=True)
    ink = m.Frame.part.__defaults__
    for k, v in CAT.items():
        setattr(m, k, v)
    m.Frame.part.__defaults__ = (CAT["RIM"],)
    for stage in () if "fig" in sys.argv else m.STAGES:
        m.set_stage(stage)
        for w in (0, 1):
            for h in (0, 1):
                m.WINGS, m.HORNS, m.MARK = bool(w), bool(h), None
                fa.cells_png(OUT / f"cat_{stage}_{w}{h}.png", cat_rows(), m.CW, m.CH, m.OX, m.OY)
        m.WINGS = m.HORNS = True
        for name, cells in MARKS.items():
            m.MARK = (cells, MARK)
            rows = cat_rows()
            for r in rows:
                for f in r:
                    f.px = {p: c for p, c in f.px.items() if c == MARK}
            fa.cells_png(OUT / f"mark_{name}_{stage}.png", rows, m.CW, m.CH, m.OX, m.OY)
        print("ok", stage)
    m.MARK = None
    m.Frame.part.__defaults__ = ink
    fa.SKIN, fa.SHADE = FIG["SKIN"], FIG["SHADE"]
    for name, base, poses in (("tall", fa.MARINE, fa.marine_poses), ("small", fa.ONDINE, fa.ondine_poses)):
        for g in (0, 1):
            base.update({k: FIG[k] for k in ("hair", "hair_hi", "top", "legs", "cuff", "shoes", "eye")}, glasses=bool(g))
            fa.cells_png(OUT / f"fig_{name}_{g}.png", [[f for _, f in poses()]], fa.FINE_W, fa.FINE_H, 0, fa.FINE_OY)
        print("ok", name)
    if "fig" not in sys.argv:
        animals()
    coats()
    extras(list(ACCS))
    roles()

if __name__ == "__main__":
    main()

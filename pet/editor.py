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
}

COATS = ("tabby", "tortie")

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
    (OUT / "roles.js").write_text("const ROLES = " + json.dumps({"cat": dict(CAT, MARK=MARK, COAT=m.COAT_A, COAT2=m.COAT_B), "fig": FIG,
                                                                "marks": list(MARKS), "coats": list(COATS)}) + ";\n")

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
    roles()

if __name__ == "__main__":
    main()

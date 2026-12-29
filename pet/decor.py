#!/usr/bin/env python3

import re
from pathlib import Path

class Room(list):
    item = None

    def __init__(self, rects=()):
        super().__init__(r + (None,) for r in rects)

    def __iadd__(self, rects):
        self.extend(r + (self.item,) for r in rects)
        return self

def lum(room, name, x0, y0, w0, h0):
    for k, (x, y, w, h, c, mode, tag) in enumerate(room):
        if tag is None and mode in (3, 5) and x >= x0 and y >= y0 and x + w <= x0 + w0 and y + h <= y0 + h0:
            room[k] = (x, y, w, h, c, mode, name)

WALL, WALL_LO, MOULD = (240, 230, 212), (230, 218, 198), (252, 247, 236)
ACCENT, ACCENT_DK = (204, 116, 80), (178, 96, 66)
WOOD_DK, WOOD, WOOD_HI = (74, 52, 44), (150, 104, 68), (190, 140, 94)
FLOOR, FLOOR_DK = (198, 148, 98), (172, 124, 80)
RUG, RUG_HI = (190, 92, 84), (224, 136, 116)
INK, GREY, GREY_HI, WHITE = (34, 32, 38), (116, 114, 120), (168, 166, 170), (248, 246, 240)
GLOW1, GLOW2, GLOW3 = (255, 218, 120), (252, 230, 160), (247, 234, 192)
LAMP, HALO = (255, 176, 96), (150, 84, 46)
GUITAR, GUITAR_DK, BRASS, BRASS_HI = (200, 132, 70), (104, 66, 44), (214, 172, 84), (240, 208, 130)
SOFA, SOFA_DK, SOFA_HI, GREEN = (212, 198, 176), (188, 172, 150), (228, 216, 198), (86, 108, 88)
ORANGE, SMOKE, SMOKE_HI = (232, 148, 58), (112, 104, 102), (164, 154, 148)

R = Room([(0, 0, 320, 208, WALL, 0), (0, 152, 320, 18, WALL_LO, 0), (0, 150, 320, 2, MOULD, 0)])
R += [(0, 19, 40, 131, ACCENT, 0), (0, 152, 40, 18, ACCENT_DK, 0), (40, 19, 1, 151, WALL_LO, 0)]
R += [(0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)]

R += [(2, 108, 26, 40, HALO, 3), (6, 114, 18, 30, (206, 120, 64), 3), (10, 122, 10, 20, LAMP, 3),
      (8, 118, 14, 26, (232, 150, 96), 2), (10, 122, 10, 20, LAMP, 2), (13, 142, 4, 8, WOOD_DK, 0)]

R.item = "Guitare et trompette"
R += [(63, 40, 9, 9, GUITAR_DK, 0), (65, 49, 5, 40, GUITAR_DK, 0), (57, 84, 21, 14, GUITAR, 0), (53, 96, 29, 24, GUITAR, 0),
      (55, 94, 25, 4, GUITAR, 0), (63, 94, 9, 9, INK, 0), (61, 110, 13, 3, GUITAR_DK, 0), (67, 49, 1, 62, WHITE, 0),
      (91, 52, 3, 36, BRASS, 0), (89, 62, 7, 9, BRASS_HI, 0), (88, 88, 9, 4, BRASS, 0), (86, 92, 13, 3, BRASS_HI, 0), (90, 48, 5, 4, BRASS, 0)]

R.item = "Affiches et photo"
R += [(112, 56, 30, 40, WOOD, 0), (114, 58, 26, 36, INK, 0), (121, 62, 10, 9, GREY_HI, 0), (118, 71, 16, 13, GREY, 0), (117, 87, 20, 2, WHITE, 0), (120, 90, 14, 1, GREY_HI, 0),
      (186, 46, 32, 26, INK, 0), (188, 48, 28, 22, WHITE, 0), (191, 51, 22, 16, GREY, 0), (194, 54, 8, 10, INK, 0), (204, 58, 7, 9, GREY_HI, 0),
      (284, 34, 30, 52, ORANGE, 0), (294, 40, 7, 10, INK, 0), (291, 50, 13, 20, INK, 0), (287, 54, 22, 4, INK, 0), (292, 70, 4, 12, INK, 0), (299, 70, 4, 12, INK, 0), (284, 60, 30, 2, WHITE, 0)]

R.item = "Suspension"
R += [(154, 19, 9, 3, INK, 0), (158, 22, 1, 16, INK, 0), (155, 38, 7, 3, INK, 0), (151, 41, 15, 4, SMOKE, 0), (149, 45, 19, 14, SMOKE, 0), (151, 59, 15, 3, SMOKE, 0),
      (152, 46, 3, 10, SMOKE_HI, 0), (156, 48, 6, 7, GLOW1, 0)]

R.item = "Lampe d'ambiance"
R += [(236, 52, 32, 16, GLOW3, 0), (240, 68, 24, 14, GLOW2, 0), (245, 82, 14, 14, GLOW1, 0)]

R.item = None
R += [(0, 170, 320, 8, MOULD, 0), (0, 170, 320, 1, WALL_LO, 0),
      (0, 178, 320, 30, FLOOR, 0), (0, 178, 320, 1, FLOOR_DK, 0), (0, 188, 320, 1, FLOOR_DK, 0), (0, 198, 320, 1, FLOOR_DK, 0)]
R += [(x, y, 1, 10, FLOOR_DK, 0) for x, y in ((60, 178), (200, 178), (130, 188), (270, 188), (40, 198), (180, 198))]

R.item = "Buffet"
R += [(44, 144, 96, 36, WOOD, 0), (42, 142, 100, 3, WOOD_HI, 0), (76, 147, 1, 31, WOOD_DK, 0), (108, 147, 1, 31, WOOD_DK, 0),
      (58, 160, 6, 2, WOOD_DK, 0), (90, 160, 6, 2, WOOD_DK, 0), (120, 160, 6, 2, WOOD_DK, 0), (48, 180, 4, 5, WOOD_DK, 0), (132, 180, 4, 5, WOOD_DK, 0),
      (46, 124, 13, 18, WHITE, 0), (49, 127, 7, 5, INK, 0), (50, 134, 5, 5, INK, 0),
      (104, 134, 12, 8, ACCENT, 0), (120, 128, 5, 14, GREEN, 0), (121, 124, 3, 4, GREEN, 0), (128, 132, 9, 10, WHITE, 0)]

R.item = None
R += [(196, 98, 124, 54, SOFA, 0), (196, 96, 124, 3, SOFA_HI, 0), (258, 100, 1, 50, SOFA_DK, 0),
      (188, 152, 132, 28, SOFA_DK, 0), (188, 150, 132, 3, SOFA, 0), (188, 166, 132, 1, SOFA, 0),
      (182, 124, 16, 58, SOFA, 0), (182, 122, 16, 3, SOFA_HI, 0), (188, 182, 4, 5, WOOD_DK, 0),
      (292, 112, 26, 28, GREEN, 0), (272, 122, 20, 20, ACCENT, 0)]

R.item = "Tapis"
R += [(64, 188, 192, 16, RUG, 0), (70, 191, 180, 10, RUG_HI, 0), (78, 194, 164, 4, RUG, 0)]

KWALL, RED, RED_DK = (236, 228, 220), (200, 88, 56), (172, 70, 46)
TEAL, TEAL_DK, TEAL_HI, GLASS = (24, 140, 132), (14, 102, 98), (62, 178, 168), (150, 196, 190)
STEEL, STEEL_DK, SKY = (188, 192, 196), (150, 154, 160), (190, 222, 236)
TOM, TOM_LN, CABW, CABW_DK = (178, 86, 62), (146, 64, 46), (238, 232, 220), (206, 198, 182)
WATER, WATER_HI = (120, 170, 220), (160, 200, 238)
K = Room([(0, 0, 320, 208, KWALL, 0), (236, 19, 84, 151, RED, 0), (236, 19, 1, 151, RED_DK, 0),
     (0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)])

K += [(4, 28, 92, 112, WHITE, 0)] + [(8 + 30 * c, 32 + 36 * r, 26, 32, SKY, 1) for c in range(3) for r in range(3)]
K += [(2, 140, 96, 4, MOULD, 0), (14, 148, 76, 22, WHITE, 0)] + [(18 + 8 * k, 150, 1, 18, GREY_HI, 0) for k in range(9)]

K.item = "Frigo"
K += [(100, 36, 40, 136, STEEL_DK, 0), (102, 38, 36, 132, STEEL, 0), (102, 116, 36, 2, STEEL_DK, 0),
      (106, 44, 8, 6, WHITE, 0), (118, 42, 6, 8, ORANGE, 0), (128, 46, 6, 6, GREEN, 0), (108, 56, 6, 6, RED, 0), (120, 58, 10, 7, WHITE, 0),
      (110, 76, 18, 14, WHITE, 0), (112, 82, 14, 6, (120, 190, 110), 0), (116, 78, 6, 6, GREEN, 0), (122, 78, 4, 3, GLOW1, 0)]

K.item = "Vaisselier"
K += [(144, 30, 62, 142, TEAL_DK, 0), (146, 32, 58, 78, TEAL, 0), (149, 36, 24, 70, GLASS, 0), (178, 36, 24, 70, GLASS, 0),
      (149, 58, 24, 2, TEAL, 0), (178, 58, 24, 2, TEAL, 0), (149, 82, 24, 2, TEAL, 0), (178, 82, 24, 2, TEAL, 0),
      (152, 50, 18, 8, WHITE, 0), (181, 48, 18, 10, WHITE, 0), (183, 52, 14, 2, (70, 110, 170), 0), (152, 74, 16, 8, WOOD_HI, 0),
      (182, 72, 8, 10, WHITE, 0), (192, 74, 7, 8, GLOW1, 0), (153, 98, 16, 8, WHITE, 0), (182, 96, 16, 10, ORANGE, 0),
      (144, 110, 62, 4, TEAL_HI, 0), (146, 114, 58, 56, TEAL, 0), (149, 118, 24, 48, TEAL_DK, 0), (178, 118, 24, 48, TEAL_DK, 0),
      (151, 120, 20, 44, TEAL, 0), (180, 120, 20, 44, TEAL, 0), (172, 138, 3, 4, BRASS, 0), (176, 138, 3, 4, BRASS, 0)]

K.item = "Affiche"
K += [(210, 50, 24, 44, INK, 0), (212, 52, 20, 40, (40, 34, 30), 0), (218, 58, 8, 8, (120, 190, 70), 0), (216, 66, 10, 12, (120, 190, 70), 0),
      (224, 70, 5, 3, (120, 190, 70), 0), (214, 82, 16, 4, GLOW1, 0), (216, 87, 12, 2, GLOW1, 0)]

K.item = "Étagère et casseroles"
K += [(246, 46, 44, 24, WOOD, 0), (248, 48, 40, 9, WOOD_DK, 0), (248, 59, 40, 9, WOOD_DK, 0), (251, 50, 6, 7, WHITE, 0), (260, 51, 6, 6, TEAL, 0),
      (270, 50, 6, 7, GREY_HI, 0), (252, 61, 6, 7, GREY_HI, 0), (262, 61, 6, 7, WHITE, 0), (274, 61, 7, 7, INK, 0),
      (254, 70, 1, 10, GREY, 0), (249, 80, 11, 9, WATER, 0), (276, 70, 1, 12, GREY, 0), (269, 82, 15, 15, STEEL, 0), (272, 85, 9, 9, STEEL_DK, 0),
      (300, 40, 14, 6, STEEL_DK, 0), (296, 46, 22, 10, STEEL, 0)]

K.item = "Plan de travail"
K += [(238, 133, 82, 39, CABW, 0), (236, 128, 84, 5, WOOD_HI, 0), (264, 135, 1, 35, CABW_DK, 0), (292, 135, 1, 35, CABW_DK, 0),
      (240, 146, 22, 1, CABW_DK, 0), (240, 158, 22, 1, CABW_DK, 0), (247, 139, 8, 3, GREY, 0), (247, 151, 8, 3, GREY, 0), (247, 163, 8, 3, GREY, 0),
      (274, 139, 8, 3, GREY, 0), (302, 139, 8, 3, GREY, 0),
      (244, 116, 14, 12, (236, 226, 200), 0), (247, 114, 8, 2, INK, 0), (264, 108, 20, 20, INK, 0), (268, 112, 12, 6, GREY, 0),
      (294, 120, 20, 8, WHITE, 0), (298, 116, 6, 5, ORANGE, 0), (305, 115, 6, 6, GLOW1, 0)]

K.item = "Suspensions"
K += [(154, 19, 1, 6, INK, 0), (226, 19, 1, 6, INK, 0), (150, 25, 82, 2, INK, 0)]
for x in (160, 190, 220):
    K += [(x, 27, 1, 5, INK, 0), (x - 8, 32, 17, 3, INK, 0), (x - 5, 30, 11, 2, INK, 0), (x - 2, 35, 5, 6, GLOW2, 2), (x - 3, 35, 7, 7, GLOW1, 3)]

K.item = None
K += [(0, 170, 320, 8, MOULD, 0), (0, 178, 320, 30, TOM, 0), (0, 188, 320, 1, TOM_LN, 0), (0, 198, 320, 1, TOM_LN, 0)]
K += [(x + off, y, 1, 10, TOM_LN, 0) for y, off in ((178, 0), (188, 12), (198, 0)) for x in range(8, 320, 24)]
K += [(20, 196, 30, 8, WATER, 0), (22, 194, 26, 3, WATER_HI, 0), (27, 192, 16, 3, WOOD, 0)]

CREAM, CURT, CURT_DK = (244, 236, 214), (22, 120, 124), (14, 92, 98)
MARB, MARB_HI, SAGE, SAGE_DK, SAGE_HI = (40, 38, 44), (92, 90, 98), (150, 196, 162), (118, 166, 134), (182, 218, 190)
PINKS, PINKS_DK, PLANK, PLANK_LN = (238, 150, 200), (214, 122, 176), (196, 146, 96), (164, 116, 74)
TOY = [(232, 84, 60), (60, 170, 160), (250, 200, 60), (240, 130, 50), (90, 150, 220)]
SKY = (190, 222, 236)
planks = lambda c, ln: [(0, 178, 320, 30, c, 0), (0, 188, 320, 1, ln, 0), (0, 198, 320, 1, ln, 0)] + \
    [(x + off, y, 1, 10, ln, 0) for y, off in ((178, 0), (188, 30), (198, 12)) for x in range(20, 320, 64)]
O = Room([(0, 0, 320, 208, CREAM, 0), (0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)])

O += [(0, 26, 30, 110, WHITE, 0), (2, 30, 12, 50, SKY, 1), (16, 30, 12, 50, SKY, 1), (2, 84, 12, 48, SKY, 1), (16, 84, 12, 48, SKY, 1),
      (0, 136, 34, 30, WHITE, 0)] + [(4 + 7 * k, 140, 1, 24, GREY_HI, 0) for k in range(4)]
O += [(22, 22, 26, 148, CURT, 0)] + [(26 + 7 * k, 22, 2, 148, CURT_DK, 0) for k in range(3)] + [(20, 20, 30, 3, INK, 0)]

O.item = "Cheminée et étagère"
O += [(52, 84, 70, 8, MARB, 0), (54, 82, 66, 2, MARB_HI, 0), (56, 92, 62, 78, MARB, 0), (54, 92, 66, 4, MARB_HI, 0), (70, 110, 34, 60, (226, 216, 194), 0), (68, 108, 38, 2, MARB_HI, 0),
      (59, 100, 2, 66, MARB_HI, 0), (64, 120, 2, 30, (70, 68, 76), 0), (113, 100, 2, 66, MARB_HI, 0), (108, 126, 2, 30, (70, 68, 76), 0), (52, 166, 70, 4, MARB, 0), (70, 120, 3, 50, WOOD_HI, 0), (74, 116, 30, 54, WOOD_HI, 0)]
O += [(76 + 5 * k, 120 + (k % 2) * 3, 4, 12 - (k % 2) * 3, TOY[k % 5], 0) for k in range(5)] + [(76 + 5 * k, 140, 4, 12, TOY[(k + 2) % 5], 0) for k in range(5)]
O += [(72, 56, 34, 4, WOOD_HI, 0), (72, 60, 2, 22, WOOD_HI, 0), (104, 60, 2, 22, WOOD_HI, 0), (76, 72, 26, 3, TOY[0], 0), (74, 76, 30, 6, WOOD_HI, 0),
      (56, 62, 12, 20, WHITE, 0), (58, 66, 8, 2, INK, 0), (58, 70, 6, 2, INK, 0), (110, 60, 10, 22, (120, 40, 60), 0), (112, 64, 6, 6, WHITE, 0)]
O += [(74 + 6 * k, 46 + (k % 3) * 2, 6, 8, TOY[(k * 2) % 5], 0) for k in range(6)]

O.item = "Écureuil"
O += [(150, 40, 8, 8, ORANGE, 0), (146, 46, 10, 10, ORANGE, 0), (156, 36, 6, 14, (250, 200, 60), 0), (148, 38, 3, 3, ORANGE, 0), (146, 56, 4, 3, ORANGE, 0)]

O.item = None
O += [(186, 96, 134, 6, SAGE_HI, 0), (186, 102, 134, 46, SAGE, 0)] + [(194 + 12 * k, 104, 1, 40, SAGE_DK, 0) for k in range(11)]
O += [(180, 112, 8, 58, SAGE_DK, 0), (192, 112, 40, 26, WHITE, 0), (280, 108, 14, 16, WHITE, 0), (284, 104, 6, 6, WHITE, 0)]
O += [(196 + (k * 11) % 32, 115 + (k * 7) % 18, 5, 5, TOY[k % 5], 0) for k in range(7)]
O += [(188, 138, 132, 12, PINKS, 0), (188, 148, 132, 2, PINKS_DK, 0), (244, 126, 76, 22, WHITE, 0)]
O += [(248 + (k * 13) % 66, 129 + (k * 5) % 15, 5, 5, TOY[(k + 1) % 5], 0) for k in range(9)]
O += [(196, 128, 56, 20, (226, 224, 232), 0), (198, 130, 52, 16, (206, 204, 216), 0), (188, 150, 132, 22, SAGE, 0), (252, 152, 1, 18, SAGE_DK, 0),
      (188, 150, 132, 2, SAGE_HI, 0), (218, 158, 5, 5, WOOD_HI, 0), (284, 158, 5, 5, WOOD_HI, 0)]

O += [(0, 170, 320, 8, MOULD, 0)] + planks(PLANK, PLANK_LN)
O += [(8, 190, 96, 14, (232, 222, 204), 0), (14, 188, 84, 2, (232, 222, 204), 0), (20, 204, 72, 2, (214, 202, 182), 0),
      (60, 192, 22, 10, (240, 130, 80), 0), (66, 195, 6, 5, (200, 80, 150), 0), (30, 192, 18, 9, GREY_HI, 0), (26, 190, 8, 8, GREY_HI, 0), (44, 196, 8, 3, GREY, 0),
      (286, 194, 20, 8, WHITE, 0), (288, 191, 3, 5, TOY[0], 0), (293, 190, 3, 6, TOY[2], 0), (298, 191, 3, 5, TOY[4], 0)]

LEAF, LEAF_DK, LEAF_HI = (72, 128, 70), (50, 98, 56), (104, 160, 84)
BRICK, BRICK_DK, TILE, TILE_DK = (176, 92, 62), (138, 68, 48), (196, 112, 78), (156, 84, 60)
GRASS, GRASS_DK, GRASS_HI, STONE, STONE_LN = (96, 170, 72), (70, 140, 58), (130, 196, 92), (190, 184, 168), (150, 144, 130)
OLDW, OLDW_DK, BARK = (150, 146, 150), (112, 108, 114), (120, 92, 74)
J = Room([(0, 0, 320, 208, SKY, 1), (0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)])
J += [(40 + (k * 53) % 250, 24 + (k * 17) % 30, 2, 2, WHITE, 3) for k in range(9)]

J += [(96, 62, 224, 60, LEAF, 0)] + [(100 + 22 * k, 58 + (k % 3) * 3, 18, 8, LEAF, 0) for k in range(10)]
J += [(104 + (k * 37) % 208, 70 + (k * 11) % 40, 8, 5, LEAF_DK if k % 2 else LEAF_HI, 0) for k in range(16)]
J += [(96, 122, 150, 48, BRICK, 0), (96, 118, 150, 5, TILE, 0)] + [(96, 130 + 8 * k, 150, 1, BRICK_DK, 0) for k in range(5)]
J += [(104 + 20 * k + (r % 2) * 10, 122 + 8 * r, 1, 8, BRICK_DK, 0) for r in range(6) for k in range(7)]

J += [(246, 96, 74, 74, (236, 228, 204), 0), (244, 92, 76, 5, TILE, 0), (246, 150, 74, 20, (214, 208, 180), 0)]
J += [(214, 80, 3, 90, BARK, 0), (206, 70, 2, 40, BARK, 0), (222, 64, 2, 46, BARK, 0), (198, 84, 9, 2, BARK, 0), (224, 76, 10, 2, BARK, 0),
      (210, 96, 5, 2, BARK, 0), (230, 58, 2, 20, BARK, 0), (200, 62, 2, 24, BARK, 0)]

J.item = "Cabane"
J += [(262, 120, 40, 50, (226, 220, 196), 0), (258, 108, 48, 12, (96, 104, 120), 0), (264, 102, 36, 6, (96, 104, 120), 0), (270, 97, 24, 5, (96, 104, 120), 0),
      (268, 128, 12, 14, LEAF_HI, 0), (270, 130, 8, 10, (60, 80, 90), 0), (286, 136, 12, 34, (60, 170, 160), 0), (288, 140, 8, 10, (226, 220, 196), 0)]

J.item = "Cabanon"
J += [(0, 86, 92, 84, BRICK, 0)] + [(0, 96 + 9 * k, 92, 1, BRICK_DK, 0) for k in range(8)]
J += [(6 + 18 * k + (r % 2) * 9, 87 + 9 * r, 1, 9, BRICK_DK, 0) for r in range(9) for k in range(5)]
J += [(0, 56 + 6 * k, 20 + 16 * k, 6, TILE if k % 2 else TILE_DK, 0) for k in range(5)] + [(0, 84, 100, 4, OLDW_DK, 0)]
J += [(40, 100, 34, 70, (36, 30, 34), 0), (38, 98, 38, 3, OLDW_DK, 0), (46, 140, 10, 30, (70, 60, 60), 0), (58, 126, 3, 44, (160, 120, 70), 0),
      (4, 104, 28, 66, OLDW, 0), (7, 108, 22, 22, (196, 200, 196), 0), (7, 134, 22, 12, OLDW_DK, 0), (7, 150, 22, 16, OLDW_DK, 0), (4, 104, 28, 2, OLDW_DK, 0)]

J.item = None
J += [(0, 170, 320, 38, GRASS, 0), (0, 170, 320, 3, GRASS_DK, 0)]
J += [(6 + (k * 29) % 300, 176 + (k * 13) % 28, 5, 2, GRASS_HI if k % 2 else GRASS_DK, 0) for k in range(26)]
J += [(250, 176, 70, 32, STONE, 0), (250, 190, 70, 1, STONE_LN, 0), (284, 176, 1, 14, STONE_LN, 0), (268, 190, 1, 18, STONE_LN, 0), (304, 190, 1, 18, STONE_LN, 0)]
J += [(110, 160, 1, 14, GREY, 0), (106, 154, 9, 3, (90, 200, 220), 0), (109, 151, 3, 9, (90, 200, 220), 0),
      (150, 166, 14, 6, (200, 206, 214), 0), (154, 162, 6, 5, (200, 206, 214), 0)]

ATT, ATT_SH, BLIND, AUB, AUB_DK = (238, 236, 236), (212, 210, 216), (104, 112, 160), (72, 60, 88), (54, 44, 68)
DUV, DUV_SH, DARKW, DARKW_LN = (240, 232, 214), (214, 204, 184), (96, 66, 50), (70, 46, 36)
M = Room([(0, 0, 320, 208, ATT, 0), (0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)])
M += [(0, 19 + 7 * k, 150 - 16 * k, 7, ATT_SH, 0) for k in range(9)] + [(232 + 10 * k, 19 + 7 * k, 88 - 10 * k, 7, ATT_SH, 0) for k in range(8)]

M += [(30, 30, 66, 86, WHITE, 0), (28, 116, 70, 4, MOULD, 0), (40, 36, 46, 76, (226, 222, 214), 0), (43, 39, 40, 18, BLIND, 0),
      (43, 59, 19, 24, SKY, 1), (64, 59, 19, 24, SKY, 1), (43, 85, 19, 24, SKY, 1), (64, 85, 19, 24, SKY, 1), (84, 57, 1, 40, GREY_HI, 0)]

M.item = "Radiateur et chaise"
M += [(110, 124, 34, 44, WHITE, 0)] + [(116 + 7 * k, 126, 1, 40, GREY_HI, 0) for k in range(4)]
M += [(154, 104, 4, 66, WOOD, 0), (176, 104, 4, 66, WOOD, 0), (154, 108, 26, 4, WOOD, 0), (154, 122, 26, 4, WOOD, 0), (150, 142, 34, 5, (214, 170, 96), 0),
      (150, 147, 4, 23, WOOD, 0), (180, 147, 4, 23, WOOD, 0), (166, 102, 20, 44, (150, 164, 150), 0), (170, 100, 14, 4, (150, 164, 150), 0), (168, 112, 2, 30, (124, 140, 126), 0)]

M.item = "Lampe boule"
M += [(204, 96, 12, 12, INK, 0), (202, 99, 16, 6, INK, 0), (209, 108, 2, 22, INK, 0), (207, 92, 6, 4, INK, 0), (206, 106, 8, 3, GLOW1, 3), (200, 108, 20, 10, GLOW3, 3)]

M.item = None
M += [(222, 84, 98, 46, WHITE, 0), (222, 84, 98, 2, GREY_HI, 0), (264, 106, 50, 20, (196, 198, 210), 0), (268, 110, 42, 2, (172, 174, 190), 0),
      (196, 128, 124, 20, AUB, 0), (196, 146, 124, 3, AUB_DK, 0), (214, 114, 70, 22, DUV, 0), (206, 124, 40, 16, DUV, 0), (232, 108, 34, 8, DUV, 0),
      (222, 126, 30, 2, DUV_SH, 0), (250, 118, 2, 14, DUV_SH, 0), (236, 134, 34, 2, DUV_SH, 0),
      (192, 149, 128, 21, WHITE, 0), (192, 149, 128, 2, GREY_HI, 0), (252, 153, 1, 17, GREY_HI, 0), (270, 154, 30, 3, GREY_HI, 0), (206, 154, 30, 3, GREY_HI, 0)]

M += [(0, 170, 320, 8, MOULD, 0)] + planks(DARKW, DARKW_LN)

ST, ST_DK, ST_HI, DIRT, DIRT_DK = (124, 116, 108), (92, 86, 82), (150, 142, 132), (104, 88, 74), (82, 68, 58)
C = Room([(0, 0, 320, 208, ST, 0), (0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)])
C += [(0, 19 + 6 * k, 70 - 12 * k, 6, ST_DK, 0) for k in range(6)] + [(250 + 12 * k, 19 + 6 * k, 70 - 12 * k, 6, ST_DK, 0) for k in range(6)]
C += [(8 + (k * 47) % 300, 40 + (k * 29) % 120, 14, 1, ST_DK, 0) for k in range(22)] + [(16 + (k * 61) % 290, 46 + (k * 23) % 110, 1, 6, ST_DK, 0) for k in range(18)]
C += [(20 + (k * 53) % 280, 60 + (k * 31) % 90, 6, 2, ST_HI, 0) for k in range(10)]

C += [(132, 30, 40, 18, ST_DK, 0), (135, 33, 34, 12, SKY, 1), (146, 33, 1, 12, INK, 0), (158, 33, 1, 12, INK, 0)]
C += [(136 + 2 * k, 48 + 10 * k, 30, 10, ST_HI, 2) for k in range(3)]

C += [(206, 19, 1, 22, INK, 0), (204, 41, 5, 3, INK, 0), (203, 44, 7, 8, GLOW1, 0), (198, 40, 17, 16, GLOW3, 3), (203, 44, 7, 8, GLOW1, 3)]

C.item = "Escalier"
C += [(0, 150 - 14 * k, 44 - 10 * k, 14, ST_HI, 0) for k in range(4)] + [(0, 150 - 14 * k, 44 - 10 * k, 2, WHITE, 0) for k in range(4)] + [(0, 164, 54, 6, ST_HI, 0)]

C.item = "Casiers à bouteilles"
C += [(56, 96, 50, 74, WOOD_DK, 0)] + [(59 + 12 * c, 99 + 14 * r, 10, 12, (40, 30, 28), 0) for c in range(4) for r in range(5)]
C += [(61 + 12 * c, 103 + 14 * r, 6, 6, [(60, 110, 70), (120, 40, 50), (60, 110, 70), (200, 180, 120)][(c + r) % 4], 0) for c in range(4) for r in range(5) if (c * 3 + r) % 5]

C.item = "Étagère de bocaux"
C += [(226, 84, 60, 3, WOOD, 0), (226, 112, 60, 3, WOOD, 0), (226, 140, 60, 3, WOOD, 0), (226, 84, 3, 86, WOOD, 0), (283, 84, 3, 86, WOOD, 0)]
C += [(232 + 9 * k, 100 - (k % 2) * 3, 7, 12 + (k % 2) * 3, [(220, 120, 60), (170, 60, 70), (230, 200, 110), (120, 150, 80)][k % 4], 0) for k in range(5)]
C += [(232 + 9 * k, 128, 7, 12, [(170, 60, 70), (230, 200, 110), (220, 120, 60)][k % 3], 0) for k in range(5)] + [(232 + 9 * k, 126, 7, 2, WHITE, 0) for k in range(5)]
C += [(234, 152, 20, 18, (190, 160, 110), 0), (258, 156, 22, 14, (150, 120, 90), 0)]

C.item = "Tonneau et malle"
C += [(292, 130, 28, 40, WOOD, 0), (290, 136, 30, 3, INK, 0), (290, 160, 30, 3, INK, 0), (298, 130, 2, 40, WOOD_DK, 0), (308, 130, 2, 40, WOOD_DK, 0),
      (112, 146, 44, 24, (96, 70, 52), 0), (112, 144, 44, 4, (126, 94, 66), 0), (112, 154, 44, 2, BRASS, 0), (131, 152, 6, 7, BRASS_HI, 0)]
C += [(301, 124, 2, 2, GLOW1, 3), (306, 124, 2, 2, GLOW1, 3)]

C.item = None
C += [(0, 170, 320, 38, DIRT, 0), (0, 170, 320, 2, DIRT_DK, 0)] + [(10 + (k * 37) % 300, 178 + (k * 11) % 26, 8, 1, DIRT_DK, 0) for k in range(20)]

HILL, HILL_DK, TOWN, TOWN_DK, ROOF_C = (126, 160, 130), (98, 134, 110), (232, 222, 200), (200, 188, 168), (168, 96, 72)
RIVER, RIVER_HI, SLATE = (96, 150, 190), (150, 196, 222), (92, 100, 120)
T = Room([(0, 0, 320, 208, SKY, 1), (0, 0, 320, 17, WOOD_DK, 0), (0, 17, 320, 2, (104, 76, 60), 0)])
T += [(14 + (k * 67) % 296, 22 + (k * 19) % 44, 2, 2, WHITE, 3) for k in range(14)] + [(262, 30, 12, 12, GLOW3, 3), (266, 30, 8, 4, SKY, 3)]
T += [(40, 34, 34, 6, WHITE, 2), (48, 30, 18, 4, WHITE, 2), (200, 44, 40, 6, WHITE, 2), (210, 40, 20, 4, WHITE, 2)]

T += [(0, 92, 320, 40, HILL, 0)] + [(k * 40, 86 + (k * 5) % 7, 44, 8, HILL, 0) for k in range(8)] + [(10 + (k * 43) % 300, 98 + (k * 7) % 20, 12, 4, HILL_DK, 0) for k in range(14)]

T.item = "Tour Montjoie"
T += [(86, 58, 26, 52, (206, 196, 176), 0), (86, 54, 6, 5, (206, 196, 176), 0), (96, 54, 6, 5, (206, 196, 176), 0), (106, 54, 6, 5, (206, 196, 176), 0),
      (108, 58, 4, 52, TOWN_DK, 0), (92, 68, 4, 8, INK, 0), (100, 84, 4, 8, INK, 0), (92, 96, 4, 8, INK, 0), (100, 68, 4, 5, GLOW1, 3)]

T.item = "Clocher"
T += [(140, 70, 16, 44, TOWN, 0), (142, 60, 12, 10, SLATE, 0), (145, 50, 6, 10, SLATE, 0), (147, 42, 2, 8, SLATE, 0), (146, 40, 4, 1, SLATE, 0),
      (146, 78, 4, 8, INK, 0), (156, 92, 30, 22, TOWN, 0), (154, 86, 34, 7, SLATE, 0), (146, 78, 4, 8, GLOW1, 3)]

for k in range(12):
    x, h = 4 + k * 27 + (k % 3) * 2, 18 + (k * 7) % 12
    T.item = None
    T += [(x, 132 - h, 22, h, TOWN if k % 2 else TOWN_DK, 0), (x - 1, 128 - h, 24, 5, ROOF_C if k % 3 else SLATE, 0),
          (x + 4, 137 - h, 4, 5, INK, 2), (x + 13, 137 - h, 4, 5, INK, 2), (x + 4, 137 - h, 4, 5, GLOW1, 3), (x + 13, 137 - h, 4, 5, (60, 60, 80) if k % 2 else GLOW1, 3)]

T += [(0, 132, 320, 4, (170, 164, 150), 0), (0, 136, 320, 30, RIVER, 0)] + [(8 + (k * 41) % 300, 140 + (k * 7) % 24, 14, 1, RIVER_HI, 0) for k in range(16)]
T += [(30, 142, 70, 7, (60, 70, 96), 0), (34, 138, 40, 4, (176, 60, 50), 0), (80, 134, 14, 8, WHITE, 0), (84, 136, 6, 3, INK, 0), (28, 149, 74, 1, INK, 0),
      (206, 152, 84, 7, (44, 90, 80), 0), (212, 148, 50, 4, (220, 200, 120), 0), (270, 143, 14, 9, WHITE, 0), (274, 145, 6, 3, INK, 0), (204, 159, 88, 1, INK, 0),
      (86, 136, 4, 2, GLOW1, 3), (276, 145, 4, 2, GLOW1, 3)]

T += [(6, 118, 30, 60, BRICK, 0), (2, 112, 38, 7, ST_HI, 0), (10, 100, 9, 12, TILE, 0), (24, 104, 9, 8, TILE, 0)] + [(6, 128 + 10 * k, 30, 1, BRICK_DK, 0) for k in range(5)]
T += [(0, 166, 320, 6, TILE_DK, 0), (0, 172, 320, 36, TILE, 0)] + [(0, 181 + 9 * k, 320, 1, TILE_DK, 0) for k in range(3)]
T += [(x + (r % 2) * 8, 172 + 9 * r, 1, 9, TILE_DK, 0) for r in range(4) for x in range(4, 320, 16)]

def halo(cx, cy, rx, ry, c):
    return [(cx - rx, cy - ry // 2, 2 * rx, ry, c, 3), (cx - rx * 3 // 4, cy - ry * 3 // 4, rx * 3 // 2, ry * 3 // 2, c, 3), (cx - rx // 2, cy - ry, rx, 2 * ry, c, 3)]
def light(room, at, halos, zones, extra=()):
    room[at:at] = [h + (None,) for h in halos]
    for k, (x, y, w, h, c, mode, tag) in enumerate(room):
        if mode == 0 and k >= at and any(zx <= x + w / 2 < zx + zw and zy <= y + h / 2 < zy + zh for zx, zy, zw, zh in zones):
            room[k] = (x, y, w, h, c, 4, tag)
    room.item = None
    room += list(extra)
WARM = (255, 232, 170)

asleep_off = lambda rects: [r[:5] + (5,) for r in rects]
light(R, 9, asleep_off(halo(250, 74, 46, 40, (250, 238, 206)) + halo(158, 52, 30, 26, (246, 236, 208))),
      [(206, 34, 90, 84), (0, 96, 46, 60), (134, 36, 50, 40)], [(155, 47, 8, 9, GLOW1, 5)])
light(K, 5, halo(190, 80, 60, 50, (250, 240, 214)) + halo(290, 84, 34, 30, (226, 112, 70)),
      [(140, 24, 100, 150), (240, 40, 80, 100)], [(296, 56, 22, 4, LAMP, 3), (20, 196, 30, 8, (150, 196, 236), 3)])
light(O, 3, halo(287, 104, 44, 34, (255, 240, 200)) + halo(88, 62, 30, 22, (250, 236, 200)),
      [(236, 84, 84, 70), (56, 40, 68, 46)],
      [(280, 108, 14, 16, GLOW2, 3), (284, 104, 6, 6, GLOW2, 3), (283, 112, 8, 8, WHITE, 3)]
      + [(58 + 9 * k, 42 + (k % 2) * 3, 3, 3, [WARM, (255, 160, 150), (160, 220, 255)][k % 3], 3) for k in range(7)]
      + [(150 + (k * 23) % 90, 30 + (k * 13) % 40, 2, 2, (200, 255, 190), 3) for k in range(7)])
light(J, 3, [], [(96, 54, 224, 34), (254, 92, 56, 80), (34, 94, 46, 78)],
      [(96, 63, 224, 1, INK, 3)] + [(100 + 14 * k, 64 + (k % 2) * 2, 3, 4, [WARM, (255, 170, 120), WARM, (190, 230, 255)][k % 4], 3) for k in range(16)]
      + [(270, 130, 8, 10, GLOW1, 3), (288, 140, 8, 10, GLOW2, 3), (44, 104, 26, 30, (120, 84, 50), 3), (52, 108, 10, 12, LAMP, 3),
         (40, 28, 14, 14, GLOW3, 3), (38, 30, 18, 10, GLOW3, 3), (48, 30, 6, 6, (20, 26, 58), 3)])
light(M, 20, halo(210, 106, 48, 40, (255, 244, 214)), [(166, 70, 120, 90)], [(200, 108, 20, 8, GLOW2, 3), (57, 50, 12, 2, (60, 70, 110), 3)])
light(C, 3, halo(206, 56, 54, 44, (176, 160, 128)) + halo(206, 52, 30, 26, (204, 186, 146)), [(150, 24, 114, 150)], [(203, 44, 7, 8, GLOW1, 3)])
light(T, 3, [], [(0, 96, 44, 84)],
      [(18 + (k * 37) % 284, 138 + (k * 5) % 22, 6, 1, (240, 210, 130), 3) for k in range(18)]
      + [(34, 138, 3, 3, (255, 120, 90), 3), (212, 148, 3, 3, (140, 230, 160), 3), (12, 102, 5, 3, LAMP, 3)])

lum(R, "Suspension", 128, 26, 60, 52); lum(R, "Lampe d'ambiance", 204, 34, 92, 80)
lum(K, "Suspensions", 130, 26, 120, 108); lum(K, "Étagère et casseroles", 250, 50, 80, 70)
lum(O, "Cheminée et étagère", 58, 40, 60, 44)
lum(J, "Cabane", 258, 100, 50, 70); lum(J, "Cabanon", 0, 56, 100, 114)
lum(M, "Lampe boule", 162, 66, 96, 80)
OBJECTS = [list(dict.fromkeys(r[6] for r in room if r[6])) for room in (R, K, O, J, M, C, T)]
ROOMS = [("Salon", R), ("Cuisine", K), ("Chambre d'Ondine", O), ("Jardin", J), ("Chambre de maman", M), ("Cave", C), ("Toit", T)]
cells = lambda rects: ", ".join("{%d,%d,%d,%d,%d,%d,%d,%d}" % (x, y, w, h, *c, mode) for x, y, w, h, c, mode, _ in rects)
cells_js = lambda n, rects: ", ".join("[%d,%d,%d,%d,%d,%d,%d,%d,%d]" % (x, y, w, h, *c, mode, OBJECTS[n].index(tag) + 1 if tag else 0) for x, y, w, h, c, mode, tag in rects)

KEYS = [
    [("Murs", WALL, WALL_LO), ("Mur d'accent", ACCENT, ACCENT_DK), ("Canapé", SOFA, SOFA_DK, SOFA_HI), ("Sol", FLOOR, FLOOR_DK), ("Tapis", RUG, RUG_HI)],
    [("Murs", KWALL), ("Mur de couleur", RED, RED_DK), ("Vaisselier", TEAL, TEAL_DK, TEAL_HI), ("Sol", TOM, TOM_LN)],
    [("Murs", CREAM), ("Rideau", CURT, CURT_DK), ("Lit", SAGE, SAGE_DK, SAGE_HI), ("Drap", PINKS, PINKS_DK), ("Sol", PLANK, PLANK_LN)],
    [("Haie", LEAF, LEAF_DK, LEAF_HI), ("Pelouse", GRASS, GRASS_DK, GRASS_HI), ("Briques", BRICK, BRICK_DK)],
    [("Murs", ATT, ATT_SH), ("Drap", AUB, AUB_DK), ("Sol", DARKW, DARKW_LN)],
    [("Pierre", ST, ST_DK, ST_HI), ("Sol", DIRT, DIRT_DK)],
    [("Tuiles", TILE, TILE_DK), ("Fleuve", RIVER, RIVER_HI), ("Coteaux", HILL, HILL_DK)],
]
import json
DECOR_JS = "const Decor = {\n" \
    + "  NAMES: " + json.dumps([n for n, _ in ROOMS], ensure_ascii=False) + ",\n" \
    + "  DATA: [" + ",\n    ".join("[" + cells_js(n, r) + "]" for n, (_, r) in enumerate(ROOMS)) + "],\n" \
    + "  OBJECTS: " + json.dumps(OBJECTS, ensure_ascii=False) + ",\n" \
    + "  KEYS: " + json.dumps([[{"name": k[0], "tints": [list(c) for c in k[1:]]} for k in room] for room in KEYS], ensure_ascii=False) + ",\n" + r"""  hex: h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)),
  toHex: c => "#" + c.map(v => v.toString(16).padStart(2, "0")).join(""),
  rooms(choices) {
    return Decor.DATA.map((all, n) => {
      const mine = (choices || {})[n];
      if (!mine) return all;
      const removed = (mine.removed || []).map(name => Decor.OBJECTS[n].indexOf(name) + 1), rects = removed.length ? all.filter(r => !r[8] || !removed.includes(r[8])) : all;
      const map = new Map();
      Decor.KEYS[n].forEach((k, i) => {
        if (!mine[i]) return;
        const to = Decor.hex(mine[i]), from = k.tints[0];
        for (const t of k.tints) map.set(t[0] << 16 | t[1] << 8 | t[2], t.map((v, c) => Math.max(0, Math.min(255, Math.round(from[c] ? v * to[c] / from[c] : to[c])))));
      });
      return rects.map(r => { const c = map.get(r[4] << 16 | r[5] << 8 | r[6]); return c ? [r[0], r[1], r[2], r[3], c[0], c[1], c[2], r[7], r[8]] : r; });
    });
  },
  paint(g, rects, dim = 0, asleep = false, sky = null) {
    for (const [x, y, w, h, r, gr, b, mode] of rects) {
      if (mode === (dim > 0.3 ? 2 : 3) || (mode === 5 && (asleep || dim <= 0.3))) continue;
      const a = mode === 3 || mode === 5 ? 0 : mode === 4 ? dim * 0.4 : dim;
      g.fillStyle = mode === 1 ? (sky ? sky(r, gr, b) : dim > 0.3 ? "rgb(20,26,58)" : `rgb(${r},${gr},${b})`) : `rgb(${r * (1 - 0.75 * a) | 0},${gr * (1 - 0.73 * a) | 0},${b * (1 - 0.6 * a) | 0})`;
      g.fillRect(x, y, w, h);
    }
  },
};
"""
CPP = "struct Rc { int16_t x, y, w, h; uint8_t r, g, b, mode; };\n" \
    + "".join("static const Rc DECOR%d[] PROGMEM = {%s};\n" % (k, cells(r)) for k, (_, r) in enumerate(ROOMS)) \
    + "static const Rc *const DECORS[] = {" + ", ".join("DECOR%d" % k for k in range(len(ROOMS))) + "};\n" \
    + "static const uint16_t DECOR_N[] = {" + ", ".join(str(len(r)) for _, r in ROOMS) + "};\n" \
    + """for (uint16_t k = 0; k < DECOR_N[room]; k++) {
  Rc d;
  memcpy_P(&d, &DECORS[room][k], sizeof(d));
  if (d.mode == (dim > 0.3f ? 2 : 3) || (d.mode == 5 && (night || dim <= 0.3f)) || d.y >= yo + BAND || d.y + d.h <= yo) continue;
  float a = d.mode == 3 || d.mode == 5 ? 0 : d.mode == 4 ? dim * 0.4f : dim;
  rect(d.x, d.y, d.w, d.h, d.mode == 1 ? skyAt(night ? 0 : hr, d.r, d.g, d.b) : rgb(d.r * (1 - 0.75f * a), d.g * (1 - 0.73f * a), d.b * (1 - 0.6f * a)));
}
"""
here = Path(__file__).parent
(here / "decor.js").write_text(DECOR_JS)
(here / "firmware" / "src" / "decor.h").write_text(CPP)
print("ok", ", ".join("%s: %d" % (n, len(r)) for n, r in ROOMS))

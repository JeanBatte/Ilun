#pragma once
#include <Arduino.h>

struct Obj { uint8_t w, h; const char *px; };

inline uint16_t objColor(char c) {
  switch (c) {
    case 'o': return 0x526E;
    case 'b': return 0x7E5D;
    case 'B': return 0x4C77;
    case 'r': return 0xEA05;
    case 'R': return 0xA945;
    case 'g': return 0x5DCB;
    case 'G': return 0x3408;
    case 's': return 0x968F;
    case 'y': return 0xFF0C;
    case 'a': return 0xFBC3;
    case 'p': return 0xFC76;
    case 'l': return 0xCDDF;
    case 'L': return 0x941B;
    case 'w': return 0xFFFF;
    case 'e': return 0x18C4;
    case 't': return 0xCD0D;
    case 'T': return 0x9B88;
    case 'k': return 0x39C9;
    default: return 0;
  }
}

const Obj OBJ_FISH = {10, 6, "...oooo..o..obbbbooB.obebbbbBB.obbbwbbBo..obbbbooB...oooo..o"};
const Obj OBJ_CHILI = {9, 8, "......sG......oso....oorro...orrrro..orrwrro.orrrrro..oRrroo....ooo....."};
const Obj OBJ_BROCCOLI = {9, 9, "..ooooo...ogggggo.oggGgggGoogggggggooGgggGggo.oogsgoo....oso......oso......ooo..."};
const Obj OBJ_DROP = {7, 9, "...o.....obo....obo...obbbo..obwbo.obwbbboobbbbBo.obBBo...ooo.."};
const Obj OBJ_BUTTERFLY1 = {11, 6, ".ll.o.o.ll.lLLl.w.lLLllLLLlwlLLLl.lLLlwlLLl...ll.w.ll............."};
const Obj OBJ_BUTTERFLY2 = {11, 6, "....o.o.........w......lllLwLlll.lLLLlwlLLLl.lLLl.lLLl...ll...ll.."};
const Obj OBJ_BALL = {7, 7, "..aaa...aayaa.aayyyaaaaywyaaaayyyaa.aayaa...aaa.."};
const Obj OBJ_TEA = {9, 8, "..w.w.......w.w...ooooooo..oyyyyyooooyyyyyo.ooyyyyyooo.oyyyo.....ooo...."};
const Obj OBJ_TURTLE1 = {16, 8, "......oooooo........ooGGgGGGoo.....oGGgGGGgGGGo..oooGgGGgGGGgGGoosesoGGGGgGGGGGoossssoooooooooo..ooo.oso...oso.......ooo...ooo.."};
const Obj OBJ_TURTLE2 = {16, 8, "......oooooo........ooGGgGGGoo.....oGGgGGGgGGGo..oooGgGGgGGGgGGoosesoGGGGgGGGGGoossssoooooooooo..ooo..oso.oso.........ooo.ooo..."};
const Obj OBJ_TURTLE_HIDE = {16, 8, "......................................oooooo........ooGGgGGGoo.....oGGgGGGgGGGo....oGgGGgGGGgGGo...oGGGGGgGGGGGo....ooooooooooo."};
const Obj OBJ_STRAWBERRY = {7, 8, "..GsG...GGGGG..orrro.orrwrroorrrrroorwrrro.orrro...ooo.."};
const Obj OBJ_CRATE = {18, 13, "......oooooo...........o......o.......oooooooooooooo...otttttttttttttto.otkokokoktttttttTootkokokokttoototTootkokokoktttttttTootkokokokttoototTootkokokoktttttttTootkokokoktttttttTootttttttttttttttTo.oTTTTTTTTTTTTTTo...oooooooooooooo.."};
const Obj OBJ_HEART = {7, 6, ".pp.pp.pwpppppppppppp.ppppp...ppp.....p..."};

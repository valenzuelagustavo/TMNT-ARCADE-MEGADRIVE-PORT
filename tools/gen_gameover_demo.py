# -*- coding: utf-8 -*-
# Genera el cartel de GAME OVER que se ve delante de la DEMO del modo atracto (10/12), como en el arcade.
#
#   res/images/gameover/gameover_sign_demo.png   560x32 = 5 cuadros de 112x32 (14x4 tiles), una fila.
#
# Sale de res/sprites/gameover.png (las 5 variantes de color del cartel) pero INDEXADO SOBRE LA PALETA DE LAS
# TORTUGAS (PAL1, la de res/sprites/players/leo_new_13x13.png): durante la demo el nivel usa las 4 lineas de paleta y
# el cartel no puede pisar ninguna (el de la pantalla de GAME OVER rota sus colores en PAL3). Cada color de cada
# variante se cambia por el mas parecido de la paleta de las tortugas (distancia en Lab, con los niveles de la Mega
# Drive), y el efecto de colores se hace cambiando de CUADRO (SPR_setFrame) en vez de rotar la paleta.
# El indice 0 es transparente y el 1 el negro (igual en las dos paletas).
#
# Uso:  python3 tools/gen_gameover_demo.py      (desde la raiz del proyecto)
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "res", "sprites", "gameover.png")
TURTLE = os.path.join(ROOT, "res", "sprites", "players", "leo_new_13x13.png")
DST = os.path.join(ROOT, "res", "images", "gameover", "gameover_sign_demo.png")

FRAMES = 5
# A mano: los naranjas del cartel (ffa500 y ff845a) quedan mejor en el naranja de la tortuga (ff5700) que en el
# amarillo / marron que da la distancia (el cartel original alterna naranja y amarillo).
FORCE = {8: 15, 10: 15}
FW, FH = 112, 32


def md(c):                       # 0..255 -> como lo muestra la Mega Drive (nivel 0..7 escalado)
    return ((c >> 5) * 255) // 7


def lab(rgb):
    def lin(c):
        c = md(c) / 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = (lin(c) for c in rgb)
    x = (0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.9505
    y = 0.2126 * r + 0.7152 * g + 0.0722 * b
    z = (0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.089
    f = lambda t: t ** (1 / 3.0) if t > 0.008856 else 7.787 * t + 16 / 116.0
    fx, fy, fz = f(x), f(y), f(z)
    return (116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz))


def main():
    tp = Image.open(TURTLE).getpalette()[:48]
    tpal = [tuple(tp[3 * i:3 * i + 3]) for i in range(16)]
    tlab = [lab(c) for c in tpal]
    im = Image.open(SRC)
    assert im.mode == "P" and im.size == (FW * FRAMES, FH)
    sp = im.getpalette()
    px = im.load()
    remap = {0: 0, 1: 1}
    for i in range(2, 16):
        L = lab(tuple(sp[3 * i:3 * i + 3]))
        # 2..15: cualquier color de la tortuga menos el transparente y el negro
        best = min(range(2, 16), key=lambda k: sum((a - b) ** 2 for a, b in zip(L, tlab[k])))
        best = FORCE.get(i, best)
        remap[i] = best
        print("%2d %02x%02x%02x -> %2d %02x%02x%02x" % ((i,) + tuple(sp[3 * i:3 * i + 3]) + (best,) + tpal[best]))
    out = Image.new("P", im.size, 0)
    o = out.load()
    for y in range(FH):
        for x in range(FW * FRAMES):
            o[x, y] = remap[px[x, y]]
    out.putpalette(tp + [0] * (768 - len(tp)))
    out.info["transparency"] = 0
    out.save(DST, transparency=0)
    print("ok")


main()

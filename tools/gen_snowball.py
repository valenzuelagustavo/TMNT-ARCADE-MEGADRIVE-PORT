# -*- coding: utf-8 -*-
"""
gen_snowball.py (20/12) -- res/sprites/snowball_anim.png: la BOLA DE NIEVE que tira el foot soldier de hielo del nivel de
nieve (enemy.c, footIce) en lugar del shuriken. 3 cuadros de 16x16 (tira de 48x16, como shuriken_anim.png), misma
paleta de enemigos (PAL2). Colores (indices de la paleta unica):
    11 = blanco (cuerpo)   7 = celeste palido   9 = celeste   10 = azul hielo (contorno)
(7, 9 y 10 son los tres tonos del traje del foot de hielo y el 11 el blanco que se agrega: ver ICE_TONE_* en enemy.c.)
Una bola redonda de 12 px con luz arriba a la izquierda; los 3 cuadros giran unas motas celestes para que se vea rodar.
Uso: python3 tools/gen_snowball.py
"""
import math
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
WHITE, PALE, SKY, DEEP = 11, 7, 9, 10     # 11 = blanco puro (slot libre de PAL2 que prende footIce)
R = 6.2
CX = CY = 7.5


def frame(k):
    a = np.zeros((16, 16), np.uint8)
    ang0 = k * (2 * math.pi / 3) / 3           # las motas giran un tercio de su separacion por cuadro
    spots = [(ang0 + i * 2 * math.pi / 3, 0.55 + 0.1 * i) for i in range(3)]
    for y in range(16):
        for x in range(16):
            dx, dy = x - CX, y - CY
            d = math.hypot(dx, dy)
            if d > R:
                continue
            if d > R - 1.2:
                a[y, x] = DEEP                                    # contorno
                continue
            # luz arriba a la izquierda
            l = (-dx - dy) / (R * 1.4142)                          # -1 (sombra) .. 1 (luz)
            a[y, x] = WHITE if l > -0.12 else (PALE if l > -0.55 else SKY)
    # motas que giran (celeste) dentro de la bola
    for ang, rr in spots:
        x = int(round(CX + math.cos(ang) * R * rr)); y = int(round(CY + math.sin(ang) * R * rr))
        if a[y, x] not in (0, DEEP):
            a[y, x] = PALE if a[y, x] == WHITE else SKY
            if a[y, x] == PALE and x + 1 < 16 and a[y, x + 1] == WHITE:
                a[y, x + 1] = PALE
    return a


def main():
    ref = Image.open(os.path.join(SPR, 'shuriken_anim.png'))
    sheet = np.concatenate([frame(k) for k in range(3)], axis=1)
    out = Image.fromarray(sheet, 'P')
    out.putpalette(ref.getpalette())
    dst = os.path.join(SPR, 'snowball_anim.png')
    out.save(dst, transparency=0)
    print('->', os.path.relpath(dst, ROOT), sheet.shape[::-1])


if __name__ == '__main__':
    main()

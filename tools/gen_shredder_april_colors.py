# -*- coding: utf-8 -*-
"""
gen_shredder_april_colors.py (20/12) -- repinta a April dentro de res/sprites/shredder_lvl1.png (la hoja de Shredder del 1-2:
cuadros 0-1 del Rapto con April en brazos, y el cuadro 2 con April colgada) con LOS MISMOS COLORES que su sprite de la sala
(res/sprites/april_l12.png, PAL0): mono claro, amarillo dorado, pelo marron y piel.

La hoja tiene su propia paleta de 16 colores (PAL3), toda ocupada. Para no tocar los pixeles de Shredder se reciclan los
slots que solo usaba April o que tenian pixeles sueltos:
    slot 15 (amarillo (6,6,2): el mono de April; en Shredder solo la empunadura)  -> amarillo claro de April  (7,7,4)
    slot 12 (naranja: pelo + sombras del mono; 4 pixeles sueltos de Shredder)     -> dorado de April         (7,6,0)
    slot  3 (marron (4,2,1), 8 pixeles sueltos)                                   -> pelo marron de April    (4,2,0)
    slot 11 (granate (3,1,1), 2 pixeles sueltos)                                  -> piel de April           (7,5,4)
Los pixeles de la empunadura de Shredder (slot 15) pasan al 12 (dorado) y quedan casi igual. El slot 1 no se toca (el codigo
lo pisa con blanco para el HUD). Es idempotente: se puede correr dos veces.
Uso: python3 tools/gen_shredder_april_colors.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
DST = os.path.join(SPR, 'shredder_lvl1.png')
FW, FH = 72, 80


def main():
    ref = Image.open(os.path.join(SPR, 'april_l12.png'))
    rp = ref.getpalette()
    rc = lambda i: tuple(rp[i * 3:i * 3 + 3])
    PALE, GOLD, HAIR, SKIN = rc(15), rc(5), rc(6), rc(2)   # (7,7,4) (7,6,0) (4,2,0) (7,5,4)

    im = Image.open(DST)
    a = np.array(im)
    pal = im.getpalette()
    if tuple(pal[11 * 3:11 * 3 + 3]) == SKIN:
        print('ya esta repintada'); return

    def fr(r, c):
        return a[r * FH:(r + 1) * FH, c * FW:(c + 1) * FW]          # vista, no copia

    # 1. Pixeles sueltos y empunadura de Shredder, para liberar los slots (solo cuadros de Shredder: filas 0 y 1)
    top = a[:2 * FH]
    top[top == 11] = 3                                               # granate suelto -> marron (casi igual)
    top[top == 15] = 12                                              # empunadura amarilla -> dorada
    # 2. Pelo de April (slot 12 viejo = naranja) -> slot 3. El resto del naranja es sombra del mono (queda en 12 = dorado)
    ys, xs = np.mgrid[0:FH, 0:FW]
    for c in (0, 1):
        f = fr(2, c)
        f[(f == 12) & (ys <= 24) & (xs >= 25) & (xs <= 37)] = 3
        # cara: grises claros/blanco -> piel (los ojos, grises oscuros, quedan)
        face = (ys >= 18) & (ys <= 24) & (xs >= 26) & (xs <= 34)
        f[face & np.isin(f, (4, 7, 14))] = 11
        # manos: la izquierda baja (x 14..20, y 35..47) -> piel
        hand = (ys >= 35) & (ys <= 47) & (xs >= 14) & (xs <= 20)
        f[hand & np.isin(f, (4, 7, 14))] = 11
    # mano alzada (cuadro 1): piel tostada del slot 6 (compartido con la cara de Shredder) -> piel de April
    f = fr(2, 1)
    f[(f == 6) & (xs <= 22)] = 11
    f = fr(2, 2)
    f[(f == 12) & (xs >= 62)] = 3                                    # melena (cuadro 2)
    # lo que quedo en 12 dentro de las 3 celdas de April es sombra del mono; en las celdas de April el 15 es el mono
    # 3. Paleta
    for slot, col in ((15, PALE), (12, GOLD), (3, HAIR), (11, SKIN)):
        pal[slot * 3:slot * 3 + 3] = list(col)
    out = Image.fromarray(a, 'P')
    out.putpalette(pal)
    out.save(DST, transparency=0)
    print('->', os.path.relpath(DST, ROOT))


if __name__ == '__main__':
    main()

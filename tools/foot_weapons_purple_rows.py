# -*- coding: utf-8 -*-
"""
foot_weapons_purple_rows.py (09/11) -- al foot del MARTILLO y al de la LANZA les agrega, copiadas del
foot soldier PURPLE (foot_soldier_purple_13x13.png, celdas de 104x104 con los pies en (52, 96)):
  * salto del escalon (purple fila 18, 4 cuadros)           -> ENEMY_LEDGE_ANIM_HAMMER / _SPEAR
  * contra la pared (fila 22, 2 cuadros)                    -> HAMMER_ANIM_WALL / SPEAR_ANIM_WALL
  * baja por la pared + cae boca abajo y explota (fila 23, 9 cuadros: 0-1 baja, 2-8 explosion)
                                                            -> HAMMER_ANIM_WALL_SLIDE / SPEAR_ANIM_WALL_SLIDE
Las tres hojas comparten paleta con el purple, asi que los pixeles se copian tal cual (sin armas: en
el arcade sueltan el arma al morir). Los cuadros del purple llegan 90 px sobre los pies, mas de lo que
entraba en la celda del martillo (96 alto, pies en 88) y de la lanza (72 alto, pies en 64), asi que las
celdas pasan a 104 de alto con los pies en 96 (como el purple): el martillo 112x96 -> 112x104 (+8 arriba) y la
lanza 144x72 -> 144x104 (+32 arriba). Cambian enemies.res (14 13 / 18 13) y ENEMY_SPRITE_H_* / ENEMY_FOOT_OFFSET_*.
Filas nuevas: martillo 7, 8, 9; lanza 8, 9, 10 (las de antes, hasta la 6 / la 7, no se tocan).

IDEMPOTENTE: acepta la hoja vieja o la ya ampliada. Si se regenera la hoja con gen_foot_weapons_md.py,
correr esto DESPUES. La hoja MEGA del martillo (foot_hammer_mega.png) es un recoloreo de la del arcade
(gen_foot_mega_recolor.py) y las filas nuevas ya salen en la gama del purple: se le agregan sin recolorear;
a la del ARCADE (naranja) se le pasa el traje a naranja (ORANGE).
Uso: python3 tools/foot_weapons_purple_rows.py
"""
from pathlib import Path
import numpy as np
from PIL import Image
S = Path(__file__).resolve().parent.parent / 'res/sprites'
PW = PH = 104; PFX, PFY = 52, 96
NEW_H, NEW_FY = 104, 96
# (archivo, ancho de celda, alto viejo, pies y viejo, filas de base)
# lut: el martillo del ARCADE es NARANJA (el MEGA, morado: gen_foot_mega_recolor.py pasa 7->3, 9->2, 10->1),
# asi que al de arriba el traje del purple (1, 2, 3) se le pasa a la gama del naranja (10, 9, 7).
ORANGE = {1: 10, 2: 9, 3: 7}
SHEETS = [('foot_hammer_gen.png', 112, 96, 88, 7, ORANGE), ('foot_hammer_mega.png', 112, 96, 88, 7, None),
          ('foot_spear_gen.png', 144, 72, 64, 8, None)]
PURPLE_ROWS = [(18, 4), (22, 2), (23, 9)]        # (fila del purple, cuadros) -> filas nuevas, en este orden


def build(name, W, oldH, oldFY, base, lut=None):
    im = Image.open(S / name); a = np.array(im)
    if a.shape[0] == base * oldH:                                     # hoja vieja: sube los pies a 96
        pad = NEW_FY - oldFY
        out = np.zeros((base * NEW_H, a.shape[1]), np.uint8)
        for r in range(base):
            cells = a[r * oldH:(r + 1) * oldH]
            out[r * NEW_H + pad:r * NEW_H + pad + oldH] = cells
        a = out
    else:                                                              # ya ampliada: corta a la base
        assert a.shape[0] >= base * NEW_H and a.shape[0] % NEW_H == 0, (name, a.shape)
        a = a[:base * NEW_H]
    p = np.array(Image.open(S / 'foot_soldier_purple_13x13.png'))
    new = np.zeros((len(PURPLE_ROWS) * NEW_H, a.shape[1]), np.uint8)
    dx = W // 2 - PFX
    for i, (pr, n) in enumerate(PURPLE_ROWS):
        for c in range(n):
            src = p[pr * PH:(pr + 1) * PH, c * PW:(c + 1) * PW]
            ys, xs = np.nonzero(src)
            assert xs.min() + dx >= 0 and xs.max() + dx < W, (name, pr, c, 'no entra en ancho')
            v = src[ys, xs]
            if lut:
                v = np.array([lut.get(int(k), int(k)) for k in v], np.uint8)
            new[i * NEW_H + ys, c * W + xs + dx] = v
    out = np.vstack([a, new])
    o = Image.fromarray(out, 'P'); o.putpalette(im.getpalette())
    o.save(S / name, transparency=0, bits=4)
    print('%-22s %s -> %s  (celda %dx%d, pies (%d,%d), filas %d)' % (
        name, im.size, o.size, W, NEW_H, W // 2, NEW_FY, out.shape[0] // NEW_H))


if __name__ == '__main__':
    for s in SHEETS:
        build(*s)

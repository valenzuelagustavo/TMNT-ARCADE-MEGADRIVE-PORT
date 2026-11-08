# -*- coding: utf-8 -*-
"""
gen_turtles_arcade.py (08/11) -- paleta de las tortugas para GAME LEVEL = ARCADE
==============================================================================
Ray paso las hojas de las 4 tortugas y el HUD con la paleta del modo Arcade
(una sola paleta de 16 colores, PAL1: tortugas + HUD). Ademas de los colores,
reacomodo algunos indices para que esa paleta funcione:
  - Leo: la sombra de la mascara pasa del 11 al 4 (el 11 ahora es el magenta
    de Don).
  - Raph: rojo y naranja (14 / 15) intercambiados, y retoques en la fila 18.
  - HUD: la sombra del marco 2 -> 10, el "1UP" de Leo 11 -> 4 y el de Raph
    14 <-> 15.
Como PAL1 es una sola para las dos dificultades, las hojas quedan con los
indices de Ray en los dos modos y con la paleta de SIEMPRE embebida (NORMAL);
la del Arcade va en res/player.c (turtleArcadePal), que imprime este script.
  - Copia las 4 hojas y hud_1p.png de la carpeta de Ray (arreglando un indice
    255 suelto en la de Raph: es el 1, negro).
  - hud_2p/3p/4p: Ray mando solo el de 1P; se les aplica el mismo cambio de
    indices, fila por fila (cada fila de 32 px es una tortuga). Despues hay
    que correr tools/gen_hud4_shared.py (el HUD de 3-4 jugadores).
  - frames_hud.png (los retratos del HUD): el de Leo (fila 0) tambien 11 -> 4.
  - char_select_head.png: Ray la mando igual, no se toca.
Uso:  python3 tools/gen_turtles_arcade.py CARPETA_DE_RAY
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
PLY = ROOT / 'res/sprites/players'
HUD = ROOT / 'res/images/hud'
NAMES = ['leo', 'raph', 'don', 'mike']


def save(arr, pal, path):
    im = Image.fromarray(arr.astype(np.uint8), 'P')
    im.putpalette(pal)
    im.save(path, transparency=0, bits=4)


def main():
    src = Path(sys.argv[1])
    oldpal = Image.open(PLY / 'leo_new_13x13.png').getpalette()[:48]
    newpal = Image.open(src / 'leo_new_13x13.png').getpalette()[:48]
    for n in NAMES:
        f = '%s_new_13x13.png' % n
        a = np.array(Image.open(src / f))
        a[a == 255] = 1
        assert a.max() < 16, (n, a.max())
        save(a, oldpal, PLY / f)
        print(f, a.shape)
    # HUD: cambios de indice por fila sacados de hud_1p
    old1 = np.array(Image.open(HUD / 'hud_1p.png'))
    new1 = np.array(Image.open(src / 'hud_1p.png'))
    maps = []
    for r in range(4):
        o, w = old1[r * 32:(r + 1) * 32], new1[r * 32:(r + 1) * 32]
        m = {}
        for p, q in zip(o.ravel().tolist(), w.ravel().tolist()):
            assert m.setdefault(p, q) == q, (r, p, q, m[p])
        maps.append(m)
        print('fila', r, {p: q for p, q in m.items() if p != q})
    save(new1, oldpal, HUD / 'hud_1p.png')
    for k in (2, 3, 4):
        h = np.array(Image.open(HUD / ('hud_%dp.png' % k)))
        out = h.copy()
        for r in range(4):
            sl = slice(r * 32, (r + 1) * 32)
            for p, q in maps[r].items():
                out[sl][h[sl] == p] = q
        save(out, oldpal, HUD / ('hud_%dp.png' % k))
        print('hud_%dp.png' % k)
    fr = np.array(Image.open(HUD / 'frames_hud.png'))
    fr[0:32][fr[0:32] == 11] = 4
    save(fr, oldpal, HUD / 'frames_hud.png')
    print('frames_hud.png')
    print('static const u16 turtleArcadePal[16] = {')
    for i in range(16):
        r, g, b = newpal[i * 3:i * 3 + 3]
        print('    RGB24_TO_VDPCOLOR(0x%02X%02X%02X),' % (r, g, b))
    print('};')


if __name__ == '__main__':
    main()

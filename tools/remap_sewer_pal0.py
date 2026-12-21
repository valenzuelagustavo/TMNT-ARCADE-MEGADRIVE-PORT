#!/usr/bin/env python3
# =============================================================================
# remap_sewer_pal0.py (09/12) -- sprites en PAL0 de la cloaca, a la paleta NUEVA
# =============================================================================
# Con el fondo nuevo de la cloaca (bg_sewer_nuevo.png, ver gen_level3_1_bg.py)
# cambio la paleta de PAL0 (pal_sewer). Los sprites que se dibujan en PAL0 y
# estaban pintados con los indices de la paleta VIEJA se pasan aca a los
# indices nuevos (OLD_MD2NEW, el mismo mapa de gen_level3_1_bg.py) y se les
# pone la paleta nueva:
#   res/images/lvl_3_sewer/sewer_rat.png
#   res/images/lvl_3_sewer/sewer_gator_pal0.png
# (los sewer_hole_N.png NO pasan por aca: tools/gen_sewer_holes.py los saca del
# fondo, hay que volver a correrlo.)
# Es idempotente: si el PNG ya tiene la paleta nueva no lo toca. Ojo: si
# gen_sewer_rat.py / gen_sewer_gator.py pal0 se vuelven a correr, sacan los
# indices viejos de bg_sewer_md.png (que ahora es la paleta nueva): usar este
# script y no esos.
# (12/12) YA NO CORRER: con la paleta ajustada por el artista (gen_sewer_artista.py) pisaria los indices del cocodrilo y la rata.
# Uso: python3 tools/remap_sewer_pal0.py
# =============================================================================
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_3_sewer')
OLD_MD2NEW = {0: 0, 2: 1, 3: 3, 4: 2, 5: 4, 6: 9, 7: 8, 8: 6, 9: 7, 10: 10,
              11: 11, 12: 13, 13: 12, 15: 5}
OLD_PAL1 = (82, 66, 90)        # indice 1 de la paleta vieja (gris violeta)
FILES = ['sewer_rat.png', 'sewer_gator_pal0.png']


def main():
    new = Image.open(os.path.join(D, 'bg_sewer_md.png')).getpalette()[:768]
    for f in FILES:
        p = os.path.join(D, f)
        im = Image.open(p)
        assert im.mode == 'P'
        pal = im.getpalette()
        if tuple(pal[3:6]) != OLD_PAL1:
            print('%s: ya esta en la paleta nueva' % f)
            continue
        px = im.load()
        for y in range(im.height):
            for x in range(im.width):
                v = px[x, y]
                assert v in OLD_MD2NEW, '%s: indice %d sin equivalente' % (f, v)
                px[x, y] = OLD_MD2NEW[v]
        im.putpalette(new + [0] * (768 - len(new)))
        im.save(p, transparency=0)
        print('%s: remapeado' % f)


if __name__ == '__main__':
    main()

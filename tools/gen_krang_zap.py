#!/usr/bin/env python3
# =============================================================================
# gen_krang_zap.py (25/11) -- el chispazo del laser de Krang al tocar el piso, del arcade
# =============================================================================
# El arcade (krang_laser_animations[3], 0x00F7A6, area 9) lo hace con 4 cuadros de 48x32:
# 0 = chispita en cruz, 1 = vacio (parpadeo), 2 = circulo chico, 3 = circulo grande; secuencia
# [0,1,2,1,2,1,3,1,3,1,3,1,2] de 2 ticks cada uno (26 ticks). krang.c la reproduce.
# La fuente es el rip de tools/rip_arcade.py (lasers=0x00F760:4, area 9, color -1):
# tools/krang_zap_src/kl_lasers03.png (192x32, 4 celdas de 48x32).
#
# Salida: res/sprites/krang_zap_gen.png, 120x32 = 3 cuadros de 40x32 (0 chispa, 1 circulo chico,
# 2 circulo grande), cada uno centrado en la celda, en la paleta de Krang (PAL2):
# blanco y celeste claro -> 6 (blanco celeste), los azules -> 9 (azul acero). PAL2 no tiene azules
# saturados; es la misma gama del rayo de los ojos (krang_eyebeam).
#
# Uso: python3 tools/gen_krang_zap.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'tools', 'krang_zap_src', 'kl_lasers03.png')
OUT = os.path.join(ROOT, 'res', 'sprites', 'krang_zap_gen.png')
KB = os.path.join(ROOT, 'res', 'sprites', 'krang_boss_gen.png')
CW, CH = 40, 32
FRAMES = (0, 2, 3)          # celdas del rip: chispa, circulo chico, circulo grande
# (10/12) Indices de la paleta nueva del artista (tools/gen_krang_art.py): 13 blanco, 15 celeste 00c6ff (antes 6 y 9).
MAP = {(255, 255, 255): 13, (0, 255, 255): 13, (0, 197, 255): 15, (0, 164, 255): 15}


def main():
    src = np.array(Image.open(SRC).convert('RGBA'))
    pal = Image.open(KB).getpalette()[:48]
    out = np.zeros((CH, CW * len(FRAMES)), np.uint8)
    for n, f in enumerate(FRAMES):
        cell = src[:, 48 * f:48 * (f + 1)]
        ys, xs = np.nonzero(cell[:, :, 3])
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        h, w = y1 - y0, x1 - x0
        assert w <= CW and h <= CH, (f, w, h)
        ox, oy = (CW - w) // 2, (CH - h) // 2
        for y in range(h):
            for x in range(w):
                px = cell[y0 + y, x0 + x]
                if px[3]:
                    out[oy + y, n * CW + ox + x] = MAP[tuple(int(v) for v in px[:3])]
        print('cuadro %d: %dx%d' % (n, w, h))
    im = Image.fromarray(out, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(OUT, transparency=0)
    print('%s %dx%d' % (os.path.relpath(OUT, ROOT), out.shape[1], out.shape[0]))


if __name__ == '__main__':
    main()

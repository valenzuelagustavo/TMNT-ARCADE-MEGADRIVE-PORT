# -*- coding: utf-8 -*-
# =============================================================================
# gen_krang_bolt.py (10/12) -- los RAYOS de los ojos de Krang, del arcade
# =============================================================================
# El arcade dispara 5 rayos cortos que bajan en fila por la misma recta, en uno de 3 angulos (krang_laser_animations
# 0, 1 y 2 de la ROM, 0x00F760). La fuente es el rip de tools/rip_arcade.py (lasers=0x00F760:4, area 9, color -1):
# tools/krang_zap_src/kl_lasers00.png (angulo 0, el mas plano), 01 (45 grados) y 02 (el mas empinado), mirando a la
# IZQUIERDA como todo el arcade.
#
# Salida: res/sprites/krang_laserbolt_gen.png, 96x24 = 3 cuadros de 32x24 (cuadro N = angulo N), mirando a la DERECHA
# (espejados) y con el rayo centrado en la celda (krang.c lo dibuja centrado en su caja de ataque). Paleta de Krang
# (krang_boss_gen.png): blanco -> 13, celestes -> 15 (00c6ff).
#
# Uso: python3 tools/gen_krang_bolt.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'tools', 'krang_zap_src')
SPR = os.path.join(ROOT, 'res', 'sprites')
CW, CH = 32, 24
MAP = {(255, 255, 255): 13, (0, 255, 255): 13, (0, 197, 255): 15, (0, 164, 255): 15}


def main():
    pal = Image.open(os.path.join(SPR, 'krang_boss_gen.png')).getpalette()[:48]
    out = np.zeros((CH, CW * 3), np.uint8)
    for n in range(3):
        src = np.array(Image.open(os.path.join(SRC, 'kl_lasers%02d.png' % n)).convert('RGBA'))
        ys, xs = np.nonzero(src[:, :, 3])
        crop = src[ys.min():ys.max() + 1, xs.min():xs.max() + 1][:, ::-1]   # a la derecha
        h, w = crop.shape[:2]
        assert w <= CW and h <= CH, (n, w, h)
        ox, oy = n * CW + (CW - w) // 2, (CH - h) // 2
        for y in range(h):
            for x in range(w):
                px = crop[y, x]
                if px[3]:
                    out[oy + y, ox + x] = MAP[tuple(int(v) for v in px[:3])]
        print('angulo %d: %dx%d' % (n, w, h))
    im = Image.fromarray(out, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    path = os.path.join(SPR, 'krang_laserbolt_gen.png')
    im.save(path, transparency=0)
    print('%s %dx%d' % (os.path.relpath(path, ROOT), out.shape[1], out.shape[0]))


if __name__ == '__main__':
    main()

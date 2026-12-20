# -*- coding: utf-8 -*-
# =============================================================================
# gen_krang_grow.py (20/12) -- la ENTRADA de Krang por el portal (anim 8 de krang_boss_gen.png)
# =============================================================================
# En el arcade Krang no cae: se MATERIALIZA en el portal. Aparece como un punto rojo (el calzoncillo) en el medio del
# cuerpo y va creciendo hasta quedar de pie, con los pies en el piso, y recien ahi camina. Aca se simula con cuadros
# pre-escalados del cuadro normal (fila 0, columna 0): la fila 8 de la hoja (KRANG_ANIM_GROW de krang.h), 8 cuadros de
# la misma celda de 144x144. Cada cuadro es el normal achicado, con el MEDIO DEL CUERPO (el cerebro del cinturon) como
# punto fijo, que arranca un poco mas abajo (D_START) y termina en su lugar. Se achica por MODA de cada bloque (el
# indice de color que mas se repite), asi los cuadros chicos conservan el rojo del calzoncillo y no se llenan de ruido.
# El mismo costo de VRAM que antes: los cuadros son mas chicos que los de la hoja, no cambia el maximo de tiles.
#
# (20/12) Gustavo REDIBUJO los cuadros 0 a 6 a mano; esos cuadros (ya alineados en x: el cinturon centrado en x 71.5 como el
# cuadro normal, y el cuadro 7 = el normal exacto) viven en res/sprites/krang_grow_art.png (1152x144, misma paleta) y es
# lo que se pega en la fila 8. El calculo de abajo (cuadros achicados por moda) queda solo de respaldo si ese archivo no esta.
#
# Entrada/salida: res/sprites/krang_boss_gen.png (agrega o reemplaza la fila 8). Lo llama tools/gen_krang_art.py al final;
# tambien se puede correr solo:  python3 tools/gen_krang_grow.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, 'res', 'sprites', 'krang_grow_art.png')
SHEET = os.path.join(ROOT, 'res', 'sprites', 'krang_boss_gen.png')
C = 144
ROW = 8                                   # KRANG_ANIM_GROW
SCALES = (0.08, 0.16, 0.26, 0.38, 0.52, 0.66, 0.80, 0.92)
ANCHOR = (72, 72)                          # centro del cinturon en la celda (x, y) del cuadro normal
D_START = 12                               # el punto fijo arranca tantos px mas abajo (el video del arcade)


def shrink(src, s):
    """src: cuadro (C x C) de indices; devuelve el recorte escalado por moda: (alto, ancho) y el origen escalado de src."""
    ys, xs = np.nonzero(src)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    h, w = y1 - y0, x1 - x0
    nh, nw = max(1, int(round(h * s))), max(1, int(round(w * s)))
    out = np.zeros((nh, nw), np.uint8)
    for j in range(nh):
        ya, yb = y0 + int(j / s), y0 + max(int(j / s) + 1, int(round((j + 1) / s)))
        for i in range(nw):
            xa, xb = x0 + int(i / s), x0 + max(int(i / s) + 1, int(round((i + 1) / s)))
            blk = src[ya:min(yb, y1), xa:min(xb, x1)]
            v = blk[blk != 0]
            if v.size * 2 >= blk.size:                        # mas de la mitad con color
                out[j, i] = np.bincount(v).argmax()
    return out, (x0, y0)


def main():
    im = Image.open(SHEET)
    assert im.mode == 'P' and im.size[0] == 8 * C and im.size[1] in (8 * C, 9 * C), im.size
    pal = im.getpalette()
    a = np.array(im)[:8 * C]
    src = a[0:C, 0:C]
    body = np.zeros((9 * C, 8 * C), np.uint8)
    body[:8 * C] = a
    if os.path.exists(ART):
        art = Image.open(ART)
        assert art.mode == 'P' and art.size == (8 * C, C), art.size
        body[ROW * C:(ROW + 1) * C] = np.array(art)
        out = Image.fromarray(body, 'P')
        out.putpalette(pal)
        out.save(SHEET, transparency=0)
        print('krang_boss_gen.png: fila %d = krang_grow_art.png (dibujada a mano)' % ROW)
        return
    for n, s in enumerate(SCALES):
        sm, (ox, oy) = shrink(src, s)
        ax, ay = ANCHOR
        # donde cae el punto fijo en la celda: x fijo, y desde (ay + D_START) hasta ay
        fy = ay + int(round(D_START * (1.0 - s)))
        px = int(round(ax - (ax - ox) * s))
        py = int(round(fy - (ay - oy) * s))
        cell = np.zeros((C, C), np.uint8)
        h, w = sm.shape
        # recorta a la celda por si algun borde se sale
        sy0, sx0 = max(0, -py), max(0, -px)
        dy0, dx0 = max(0, py), max(0, px)
        hh, ww = min(h - sy0, C - dy0), min(w - sx0, C - dx0)
        cell[dy0:dy0 + hh, dx0:dx0 + ww] = sm[sy0:sy0 + hh, sx0:sx0 + ww]
        body[ROW * C:(ROW + 1) * C, n * C:(n + 1) * C] = cell
        print('cuadro %d: escala %.2f  %dx%d en (%d,%d)' % (n, s, w, h, px, py))
    out = Image.fromarray(body, 'P')
    out.putpalette(pal)
    out.save(SHEET, transparency=0)
    print('krang_boss_gen.png: %dx%d (fila %d = KRANG_ANIM_GROW)' % (out.size[0], out.size[1], ROW))


if __name__ == '__main__':
    main()

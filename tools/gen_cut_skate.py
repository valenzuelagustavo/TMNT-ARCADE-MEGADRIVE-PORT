#!/usr/bin/env python3
# =============================================================================
# gen_cut_skate.py (23/11) -- cutscene "las 4 tortugas en patineta" (SCENE_CUT_SKATE, Mega Mode, tras el jefe Mouser)
# =============================================================================
# Entrada : res/images/lvl_5_freeway/{leo,raph,don,mike}.png  (lienzos de 320x240 con la tortuga ya ubicada; las dejo como
#           estan, son el arte original)
# Salida  : res/images/lvl_5_freeway/cut_skate_{leo,raph,don,mike}.png  (una hoja por tortuga: NF cuadros en fila, cada
#           uno de la celda de la tortuga, 16 colores con el 0 transparente = una linea de paleta cada una)
#
# - Cada tortuga se recorta a su caja (bbox) y la celda es la caja redondeada a multiplo de 8. El cuadro NF-1 es la
#   tortuga a tamano real pegada arriba a la izquierda de la celda; los anteriores son la misma imagen reducida (vecino
#   mas cercano, sin mezclar colores) y centrada en el centro de la caja. El codigo mueve el sprite desde un punto de
#   fuga hasta su lugar final al ritmo de los cuadros (ver cut_scenes.c: showCutSkate).
# - Posiciones finales (esquina de la caja en la pantalla de 320x240) y capas: salen de calzar el ejemplo del pedido
#   (escala 1.0 las cuatro). Raph va por delante de Don y de Mike.
# Uso: python tools/gen_cut_skate.py   (desde la raiz del proyecto)
# =============================================================================
import os
import numpy as np
from PIL import Image

DIR = os.path.join('res', 'images', 'lvl_5_freeway')
NAMES = ['leo', 'raph', 'don', 'mike']
SCALES = [0.12, 0.20, 0.30, 0.40, 0.50, 0.62, 0.74, 0.85, 0.94, 1.0]
NF = len(SCALES)


def load(name):
    rgba = Image.open(os.path.join(DIR, name + '.png')).convert('RGBA')
    bb = rgba.getbbox()
    a = np.array(rgba.crop(bb))
    cols = []
    idx = np.zeros(a.shape[:2], dtype=np.uint8)
    for y in range(a.shape[0]):
        for x in range(a.shape[1]):
            if a[y, x, 3] < 128:
                continue
            c = tuple(int(v) for v in a[y, x, :3])
            if c not in cols:
                cols.append(c)
            idx[y, x] = cols.index(c) + 1
    assert len(cols) <= 15, (name, len(cols))
    return bb, idx, cols


def main():
    for n in NAMES:
        bb, idx, cols = load(n)
        h, w = idx.shape
        cw, ch = (w + 7) // 8 * 8, (h + 7) // 8 * 8
        sheet = np.zeros((ch, cw * NF), dtype=np.uint8)
        for k, s in enumerate(SCALES):
            tw, th = max(2, int(round(w * s))), max(2, int(round(h * s)))
            ys = np.minimum(h - 1, ((np.arange(th) + 0.5) * h / th).astype(int))
            xs = np.minimum(w - 1, ((np.arange(tw) + 0.5) * w / tw).astype(int))
            im = idx[np.ix_(ys, xs)]
            ox, oy = (w - tw) // 2, (h - th) // 2        # centrado en el centro de la caja
            sheet[oy:oy + th, k * cw + ox:k * cw + ox + tw] = im
        pal = [0, 0, 0]
        for c in cols:
            pal += list(c)
        pal += [0] * (768 - len(pal))
        out = Image.fromarray(sheet, 'P')
        out.putpalette(pal)
        path = os.path.join(DIR, 'cut_skate_%s.png' % n)
        out.save(path)
        print('%-5s caja x=%d y=%d  %dx%d  celda %dx%d (%dx%d tiles)  colores %d' %
              (n, bb[0], bb[1], w, h, cw, ch, cw // 8, ch // 8, len(cols)))


if __name__ == '__main__':
    main()

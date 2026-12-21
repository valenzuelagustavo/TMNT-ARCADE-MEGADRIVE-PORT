#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""scale_sprite_sheet.py (19/12) -- achica (o agranda) cada cuadro de una hoja de sprites indexada SIN cambiar el tamano de la hoja ni de los cuadros.

Cada cuadro (celda de CW x CH) se escala alrededor de un pivote (PX, PY) de la celda: asi los pies / el centro quedan donde estaban y el codigo
(posiciones, tiles del sprite, paleta) no cambia. El remuestreo se hace en RGBA y despues cada pixel va al color mas cercano de la paleta de la hoja
(alfa < 50% -> indice 0, transparente): no inventa colores.

Uso:  python tools/scale_sprite_sheet.py ENTRADA.png SALIDA.png CW CH PX PY ESCALA      (ej. 0.9 = 10% mas chico)
"""
import sys
import numpy as np
from PIL import Image


def main():
    src, dst = sys.argv[1], sys.argv[2]
    cw, ch, px, py = (int(v) for v in sys.argv[3:7])
    k = float(sys.argv[7])
    im = Image.open(src)
    assert im.mode == 'P', 'la hoja tiene que ser indexada'
    pal = np.array(im.getpalette()[:48], np.float32).reshape(16, 3)
    idx = np.array(im)
    H, W = idx.shape
    assert W % cw == 0 and H % ch == 0, 'la hoja no es multiplo de la celda'
    rgba = np.zeros((H, W, 4), np.uint8)
    rgba[..., :3] = pal[idx].astype(np.uint8)
    rgba[..., 3] = np.where(idx == 0, 0, 255)
    out = np.zeros_like(idx)
    for cy in range(0, H, ch):
        for cx in range(0, W, cw):
            cell = Image.fromarray(rgba[cy:cy + ch, cx:cx + cw], 'RGBA')
            # alfa premultiplicado: el borde transparente no tine los colores
            a = np.array(cell).astype(np.float32)
            a[..., :3] *= a[..., 3:4] / 255.0
            pre = Image.fromarray(a.astype(np.uint8), 'RGBA')
            # x' = px + (x - px) * k  ->  transformacion afin inversa (salida -> entrada): x = px + (x' - px) / k
            m = (1 / k, 0, px - px / k, 0, 1 / k, py - py / k)
            sm = np.array(pre.transform((cw, ch), Image.AFFINE, m, resample=Image.BILINEAR)).astype(np.float32)
            al = sm[..., 3]
            col = np.where(al[..., None] > 0, sm[..., :3] / np.maximum(al[..., None], 1) * 255.0, 0)
            d = ((col[:, :, None, :] - pal[None, None, 1:, :]) ** 2).sum(3)
            q = d.argmin(2).astype(np.uint8) + 1
            q[al < 128] = 0
            out[cy:cy + ch, cx:cx + cw] = q
    res = Image.fromarray(out, 'P')
    res.putpalette(im.getpalette())
    res.save(dst, transparency=0)
    print(dst, res.size, 'escala', k)


if __name__ == '__main__':
    main()

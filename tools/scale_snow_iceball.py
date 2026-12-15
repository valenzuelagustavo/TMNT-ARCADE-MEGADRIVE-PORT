#!/usr/bin/env python3
# (15/12) Escala las 4 celdas (96x64) de la esfera de hielo de Tora: snow_iceball_100.png (el original al 100 %) -> snow_iceball.png.
# Cada celda se achica alrededor de su centro (48,32), asi el codigo (ICE_CELL_CX/CY en tora.c) no cambia; la esfera pasa de radio 27 a
# 27 * factor (TORA_ICE_R en tora.h debe acompanar). Mismas 16 colores de la paleta (indice 0 = transparente), sin tramado.
# Uso: python3 tools/scale_snow_iceball.py [factor=0.9]
import sys, os
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_central_park')
F = float(sys.argv[1]) if len(sys.argv) > 1 else 0.9
CW, CH = 96, 64
src = Image.open(os.path.join(D, 'snow_iceball_100.png'))
pal = src.getpalette()[:48]
rgb = np.array(pal, dtype=float).reshape(16, 3)
rgba = src.convert('RGBA')
out = np.zeros((CH, CW * 4), dtype=np.uint8)
for f in range(4):
    cell = rgba.crop((f * CW, 0, (f + 1) * CW, CH))
    w, h = max(1, round(CW * F)), max(1, round(CH * F))
    # premultiplicado para que el borde transparente no ensucie los colores
    a = np.array(cell, dtype=float)
    al = a[..., 3:4] / 255.0
    pm = Image.fromarray(np.dstack([a[..., :3] * al, a[..., 3:4]]).astype(np.uint8), 'RGBA')
    sm = np.array(pm.resize((w, h), Image.BOX), dtype=float)
    alpha = sm[..., 3:4] / 255.0
    col = np.where(alpha > 0, sm[..., :3] / np.maximum(alpha, 1e-6), 0)
    dst = np.zeros((CH, CW), dtype=np.uint8)
    x0, y0 = CW // 2 - w // 2, CH // 2 - h // 2
    for y in range(h):
        for x in range(w):
            if alpha[y, x, 0] < 0.5: continue
            d = ((rgb[1:] - col[y, x]) ** 2).sum(axis=1)
            dst[y0 + y, x0 + x] = 1 + int(d.argmin())
    out[:, f * CW:(f + 1) * CW] = dst
im = Image.fromarray(out, 'P')
im.putpalette(src.getpalette())
im.info['transparency'] = 0
im.save(os.path.join(D, 'snow_iceball.png'), transparency=0)
print('snow_iceball.png: celdas %dx%d -> %dx%d (factor %.2f)' % (CW, CH, round(CW * F), round(CH * F), F))

#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_city_thaw.py (07/12) -- datos crudos de la cutscene "la ciudad vuelve a la normalidad" (SCENE_CUT_CITY).

Toma res/images/lvl_central_park/0{1,2,3}_snow.png (320x240, PLACEHOLDERS: la ciudad congelada -> intermedia ->
descongelada; el artista las va a reemplazar, basta con volver a correr este script) y arma:
  res/images/lvl_central_park/city/city_0.bin .. city_2.bin   40x28 tiles de 4 bpp, fila por fila (35.840 B c/u)
  res/images/lvl_central_park/city/city_pal.bin               3 paletas de 16 colores del VDP (96 B), indice 0 = negro
  res/images/lvl_central_park/city/city_preview.png           las 3 imagenes tal como quedan (control visual)

Se recortan 8 filas arriba y 8 abajo (240 -> 224 = 28 tiles: la altura de la pantalla NTSC).
Cada imagen se cuantiza a 9 bits (el color del VDP) y a 15 colores como maximo: el indice 0 queda libre (en un plano
es transparente y dejaria ver el backdrop), asi cada imagen usa su paleta (PAL0/PAL1/PAL2) en cada tile.
Los tiles NO se deduplican: el codigo (showCutCity, cut_scenes.c) los sube slot por slot para el fundido por tiles.
Uso:  python tools/gen_city_thaw.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'images', 'lvl_central_park')
OUT = os.path.join(SRC, 'city')
NAMES = ['01_snow.png', '02_snow.png', '03_snow.png']
CROP_TOP, H, W = 8, 224, 320
MAXC = 15


def q3(c):
    """canal 0..255 -> nivel 0..7 del VDP"""
    return int(round(c * 7 / 255.0))


def build(path):
    im = Image.open(path).convert('RGB')
    assert im.size == (W, 240), im.size
    a = np.array(im)[CROP_TOP:CROP_TOP + H].astype(np.int32)
    lv = np.vectorize(q3)(a)                              # H x W x 3 (0..7)
    key = lv[..., 0] * 64 + lv[..., 1] * 8 + lv[..., 2]
    cols, cnt = np.unique(key, return_counts=True)
    cols = [int(c) for c in cols]
    cnt = {c: int(n) for c, n in zip(cols, cnt)}

    def rgb(k):
        return np.array([k // 64, (k // 8) % 8, k % 8])
    merged = {}
    while len(cols) > MAXC:                                # se funde el color menos usado con su vecino mas cercano
        small = min(cols, key=lambda c: cnt[c])
        near = min((c for c in cols if c != small), key=lambda c: int(((rgb(c) - rgb(small)) ** 2).sum()))
        merged[small] = near
        cnt[near] += cnt[small]
        cols.remove(small)
    cols.sort(key=lambda c: -cnt[c])                      # los mas usados primero (indices 1..n)
    idx = {c: i + 1 for i, c in enumerate(cols)}
    for s, n in merged.items():
        while n in merged:
            n = merged[n]
        idx[s] = idx[n]
    pix = np.vectorize(lambda k: idx[int(k)])(key).astype(np.uint8)
    pal = [0] * 16
    for c, i in idx.items():
        if c in cols:
            r, g, b = rgb(c)
            pal[i] = int((b << 9) | (g << 5) | (r << 1))
    return pix, pal, len(cols), len(merged)


def tiles(pix):
    out = bytearray()
    for ty in range(H // 8):
        for tx in range(W // 8):
            t = pix[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            for y in range(8):
                for x in range(0, 8, 2):
                    out.append((int(t[y, x]) << 4) | int(t[y, x + 1]))
    return bytes(out)


def main():
    os.makedirs(OUT, exist_ok=True)
    pals = bytearray()
    prev = []
    for n, name in enumerate(NAMES):
        pix, pal, ncol, nmerged = build(os.path.join(SRC, name))
        with open(os.path.join(OUT, 'city_%d.bin' % n), 'wb') as f:
            f.write(tiles(pix))
        for w in pal:
            pals += bytes([w >> 8, w & 255])
        print('%s: %d colores%s' % (name, ncol, (' (%d fundidos)' % nmerged) if nmerged else ''))
        # imagen reconstruida (control visual)
        rgb = np.zeros((H, W, 3), np.uint8)
        for i in range(16):
            w = pal[i]
            rgb[pix == i] = [((w >> 1) & 7) * 255 // 7, ((w >> 5) & 7) * 255 // 7, ((w >> 9) & 7) * 255 // 7]
        prev.append(rgb)
    with open(os.path.join(OUT, 'city_pal.bin'), 'wb') as f:
        f.write(pals)
    Image.fromarray(np.concatenate(prev, 1)).save(os.path.join(OUT, 'city_preview.png'))
    print('listo: %s' % OUT)


if __name__ == '__main__':
    main()

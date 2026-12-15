#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_city_thaw.py (07/12) -- datos crudos de la cutscene "la ciudad vuelve a la normalidad" (SCENE_CUT_CITY).

Toma res/images/lvl_central_park/0{1,2,3}_cena.png (320x240, arte del artista, 14/12: la ciudad congelada -> intermedia ->
descongelada; los PLACEHOLDERS 0{1,2,3}_snow.png quedaron sin uso) y arma:
  res/images/lvl_central_park/city/city_0.bin .. city_2.bin   40x28 tiles de 4 bpp, fila por fila (35.840 B c/u)
  res/images/lvl_central_park/city/city_pal.bin               3 paletas de 16 colores del VDP (96 B), indice 0 = negro
  res/images/lvl_central_park/city/city_river.bin             (14/12) el RIO de la imagen 3 (03_rio.png): 40x3 tiles (filas 20..22 de la pantalla)
                                                              con los indices de la paleta de la imagen 3 (120 tiles = 3.840 B)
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
NAMES = ['01_cena.png', '02_cena.png', '03_cena.png']
RIVER = '03_rio.png'                 # (14/12) la tira del agua de la imagen 3 (320x240, solo 23 filas con pixeles)
RIVER_Y0 = 168                       # fila (de las 240) donde arranca el rio de 03_rio.png; la tira de tiles empieza en la fila 160 recortada = 168
RIVER_ROWS = 3                       # filas de tiles (24 px): recortadas 160..183
OPENINGS = [(66, 127), (205, 258)]   # columnas de las dos aberturas del muro donde se ve el rio (hueco = el pixel de la escena es el del rio)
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
    return pix, pal, len(cols), len(merged), key, idx


def tiles(pix, rows=None, ty0=0):
    """tiles de 4 bpp fila por fila; por defecto la imagen entera (28 filas de tiles)"""
    out = bytearray()
    for ty in range(ty0, ty0 + (rows or H // 8)):
        for tx in range(W // 8):
            t = pix[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            for y in range(8):
                for x in range(0, 8, 2):
                    out.append((int(t[y, x]) << 4) | int(t[y, x + 1]))
    return bytes(out)


RIVER_TY0 = (RIVER_Y0 - CROP_TOP) // 8        # fila de tiles recortada donde arranca la tira del rio (20)


def river_full(river):
    return river


def hollow_river(pix, key, idx):
    """(14/12) Hace HUECOS (indice 0) en la imagen 3 donde se ve el rio y arma la tira del rio con los indices de la paleta de esa imagen.
    Hueco = pixel dentro de una abertura del muro (OPENINGS) que es EXACTAMENTE el del rio en ese lugar. El muro de malla, los
    barrotes y el resto quedan opacos. Con scroll horizontal del plano del rio (BG_B) por fila de tile, el agua oscila detras."""
    r = Image.open(os.path.join(SRC, RIVER))
    ri = np.array(r)
    rrgb = np.array(r.convert('RGB')).astype(np.int32)
    assert ri.shape == (240, W), ri.shape
    lv = np.vectorize(q3)(rrgb)
    rkey = lv[..., 0] * 64 + lv[..., 1] * 8 + lv[..., 2]
    # la tira entera recortada (como la imagen): indices de la paleta de la imagen 3; 0 = sin agua
    riv = np.zeros((H, W), np.uint8)
    for y in range(240):
        for x in range(W):
            if ri[y, x] != 0:
                k = int(rkey[y, x])
                assert k in idx, ('el rio usa un color que no esta en la paleta de la imagen 3', k)
                if CROP_TOP <= y < CROP_TOP + H:
                    riv[y - CROP_TOP, x] = idx[k]
    # abajo de la ultima fila de agua el rio queda en 0: la imagen la cubre (fila de pared)
    out = pix.copy()
    nholes = 0
    for (x0, x1) in OPENINGS:
        for y in range(H):
            for x in range(x0, x1 + 1):
                if riv[y, x] != 0 and pix[y, x] == riv[y, x]:
                    out[y, x] = 0
                    nholes += 1
    return out, riv


def main():
    os.makedirs(OUT, exist_ok=True)
    pals = bytearray()
    prev = []
    for n, name in enumerate(NAMES):
        pix, pal, ncol, nmerged, key, idx = build(os.path.join(SRC, name))
        river = None
        if n == len(NAMES) - 1:
            pix, river = hollow_river(pix, key, idx)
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
        if river is not None:
            # el rio detras de los huecos (indice 0), sin corrimiento: tiene que verse IGUAL que la imagen original
            holes = pix == 0
            for i in range(16):
                w = pal[i]
                m = holes & (river == i)
                rgb[m] = [((w >> 1) & 7) * 255 // 7, ((w >> 5) & 7) * 255 // 7, ((w >> 9) & 7) * 255 // 7]
            with open(os.path.join(OUT, 'city_river.bin'), 'wb') as f:
                f.write(tiles(river_full(river), RIVER_ROWS, RIVER_TY0))
            print('rio: %d pixeles de hueco, %d tiles' % (int(holes.sum()), RIVER_ROWS * (W // 8)))
        prev.append(rgb)
    with open(os.path.join(OUT, 'city_pal.bin'), 'wb') as f:
        f.write(pals)
    Image.fromarray(np.concatenate(prev, 1)).save(os.path.join(OUT, 'city_preview.png'))
    print('listo: %s' % OUT)


if __name__ == '__main__':
    main()

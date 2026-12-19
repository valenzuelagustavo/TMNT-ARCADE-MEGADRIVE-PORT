#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_logo_morph.py (19/12) -- datos del efecto GENESIS <-> MD del menu de cantidad de jugadores (FULL con selector de idioma).

La palabra del logo ("GENESIS" en ingles, "MD" en espanol / portugues) se rompe en fragmentos, hacen un remolino y se arma la otra palabra.
Los fragmentos son SPRITES de 8x16 (1x2 tiles): solo se mueven. Genera:

  res/images/intro_tmnt/genesis/title_menu_base.png   title_menu_bg.png (EN) SIN la palabra            (fondo del menu en ingles)
  res/images/lang/md/title_menu_base.png              title_menu_bg.png (MD) SIN la palabra            (fondo del menu en ES / PT)
  res/images/intro_tmnt/genesis/logo_shards.png       hoja de 60 cuadros de 8x16: 0..38 = GENESIS, 39..59 = MD (paleta del menu, PAL0)
  src/logo_morph_data.h                               tabla de 39 casilleros (sprites): a cada uno le toca un fragmento de cada palabra
                                                       (o ninguno), la posicion de cada una y los parametros del remolino

Las posiciones estan en las coordenadas del menu en INGLES: el arte "MD" esta 1 px mas arriba (tools/gen_title_menu_md.py), asi que la palabra MD
se baja 1 px aca (MD_DY) y en el juego, con el fondo MD (ES / PT), todo se sube 1 px (logo_morph.c, lmYOff).
El movimiento (src/logo_morph_core.h) es de enteros con tablas: este script solo reparte fragmentos y sortea parametros (semilla fija).

Uso (desde la raiz del repo):  python tools/gen_logo_morph.py
"""
import math
import os
import random
import sys
from collections import deque

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = os.path.join(ROOT, 'res', 'images')
EN_PNG = os.path.join(IMG, 'intro_tmnt', 'genesis', 'title_menu_bg.png')
MD_PNG = os.path.join(IMG, 'lang', 'md', 'title_menu_bg.png')
EN_BASE = os.path.join(IMG, 'intro_tmnt', 'genesis', 'title_menu_base.png')
MD_BASE = os.path.join(IMG, 'lang', 'md', 'title_menu_base.png')
SHARDS = os.path.join(IMG, 'intro_tmnt', 'genesis', 'logo_shards.png')
OUT_H = os.path.join(ROOT, 'src', 'logo_morph_data.h')

TW, TH = 8, 16          # fragmento = sprite de 1x2 tiles
MD_DY = 1               # el arte MD esta 1 px mas arriba que el EN
CX, CY = 164, 106       # centro del remolino
RX, RY = 52, 22         # radio del remolino (alto: el VDP dibuja 20 sprites por linea como mucho)
SEED = 7


def components(img):
    """Componentes conexas (8 vecinos) de los pixeles != 0."""
    H, W = img.shape
    lab = np.zeros((H, W), np.int32)
    comps = []
    for y in range(H):
        for x in range(W):
            if img[y, x] and not lab[y, x]:
                n = len(comps) + 1
                lab[y, x] = n
                q = deque([(y, x)])
                pts = []
                while q:
                    cy, cx = q.popleft()
                    pts.append((cy, cx))
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            ny, nx = cy + dy, cx + dx
                            if 0 <= ny < H and 0 <= nx < W and img[ny, nx] and not lab[ny, nx]:
                                lab[ny, nx] = n
                                q.append((ny, nx))
                comps.append(pts)
    return comps


def word_mask(img):
    """La palabra: las componentes que viven debajo de TURTLES (empiezan en y >= 86) y encima del pie de pantalla (terminan antes de 150)."""
    m = np.zeros(img.shape, bool)
    for pts in components(img):
        ys = [p[0] for p in pts]
        if min(ys) >= 86 and max(ys) < 150:
            for y, x in pts:
                m[y, x] = True
    return m


def shards(img, mask):
    """Fragmentos de TWxTH sobre la grilla (origen elegido para usar menos casilleros): [(x, y, tile)] ordenados por (x, y)."""
    ys, xs = np.where(mask)
    best = None
    for oy in range(TH):
        for ox in range(TW):
            x0, y0 = int(xs.min()) - ox, int(ys.min()) - oy
            cnt = 0
            for gy in range(y0, int(ys.max()) + 1, TH):
                for gx in range(x0, int(xs.max()) + 1, TW):
                    if mask[max(gy, 0):gy + TH, max(gx, 0):gx + TW].any():
                        cnt += 1
            if best is None or cnt < best[0]:
                best = (cnt, x0, y0)
    _, x0, y0 = best
    out = []
    for gy in range(y0, int(ys.max()) + 1, TH):
        for gx in range(x0, int(xs.max()) + 1, TW):
            t = np.zeros((TH, TW), np.uint8)
            any_ = False
            for yy in range(TH):
                for xx in range(TW):
                    py, px = gy + yy, gx + xx
                    if 0 <= py < img.shape[0] and 0 <= px < img.shape[1] and mask[py, px]:
                        t[yy, xx] = img[py, px]
                        any_ = True
            if any_:
                out.append((gx, gy, t))
    out.sort(key=lambda s: (s[0], s[1]))
    return out


def save_indexed(arr, path, pal_img):
    im = Image.fromarray(arr.astype(np.uint8), 'P')
    im.putpalette(pal_img.getpalette())
    im.save(path, transparency=0)


def main():
    en_img, md_img = Image.open(EN_PNG), Image.open(MD_PNG)
    if en_img.getpalette()[:48] != md_img.getpalette()[:48]:
        sys.exit('ERROR: el menu EN y el MD no comparten paleta (PAL0)')
    en, md = np.array(en_img), np.array(md_img)
    en_m, md_m = word_mask(en), word_mask(md)
    base_en, base_md = en.copy(), md.copy()
    base_en[en_m] = 0
    base_md[md_m] = 0
    save_indexed(base_en, EN_BASE, en_img)
    save_indexed(base_md, MD_BASE, md_img)

    s_en = shards(en, en_m)
    s_md = [(x, y + MD_DY, t) for (x, y, t) in shards(md, md_m)]      # coordenadas del menu EN
    n = max(len(s_en), len(s_md))
    nf = len(s_en) + len(s_md)
    print('fragmentos GENESIS %d, MD %d -> %d sprites, %d cuadros' % (len(s_en), len(s_md), n, nf))

    # hoja de cuadros
    sheet = np.zeros((TH, TW * nf), np.uint8)
    for i, (_, _, t) in enumerate(s_en + s_md):
        sheet[:, i * TW:(i + 1) * TW] = t
    save_indexed(sheet, SHARDS, en_img)

    def slots(m):        # a cada palabra le toca un subconjunto repartido parejo de los n casilleros (izquierda con izquierda)
        return [int((i + 0.5) * n / m) for i in range(m)]
    words = [s_en, s_md]
    own = []             # own[w][slot] = (indice de fragmento, x, y) o None
    for w, lst in enumerate(words):
        d = {k: i for k, i in zip(slots(len(lst)), range(len(lst)))}
        own.append(d)
    first = [0, len(s_en)]                                  # primer cuadro de la hoja de cada palabra
    xr = [(min(s[0] for s in lst), max(s[0] for s in lst)) for lst in words]

    rnd = random.Random(SEED)
    rows = []
    for k in range(n):
        ph = rnd.randrange(256)
        rho = 0.35 + 0.65 * rnd.random()
        burst = 14 + 26 * rnd.random()
        jit = rnd.random()
        spin = 0.20 + 0.10 * rnd.random()                   # rad / cuadro
        dr = rnd.randint(0, 5)
        slot = dict(ph=ph, rx=int(round(rho * RX)), ry=int(round(rho * RY)),
                    spin=int(round(spin * 256 / (2 * math.pi) * 16)),      # unidades de 1/256 de vuelta, x16, por cuadro
                    jt=int(round(jit * 2)) | (int(round(jit * 1.5)) << 2),
                    tsw=40 + (k * 5) % 6)
        for w in (0, 1):
            i = own[w].get(k)
            if i is None:
                slot['f%d' % w] = 255
                slot['x%d' % w] = CX
                slot['y%d' % w] = CY
                slot['bx%d' % w] = slot['by%d' % w] = 0
            else:
                x, y, _ = words[w][i]
                vx, vy = x - CX, y - CY
                L = math.hypot(vx, vy) or 1.0
                slot['f%d' % w] = first[w] + i
                slot['x%d' % w] = x
                slot['y%d' % w] = y
                slot['bx%d' % w] = int(round(vx / L * burst))
                slot['by%d' % w] = int(round(vy / L * burst * 0.35))
            # demora al armarse la palabra w: de izquierda a derecha
            hx = slot['x%d' % w] if slot['f%d' % w] != 255 else xr[w][0]
            slot['dly%d' % w] = int(10 * (hx - xr[w][0]) / max(1, xr[w][1] - xr[w][0])) + dr
        rows.append(slot)

    L = []
    L.append('// logo_morph_data.h -- GENERADO por tools/gen_logo_morph.py (no editar a mano). (19/12) Ver src/logo_morph.c.')
    L.append('#ifndef LOGO_MORPH_DATA_H')
    L.append('#define LOGO_MORPH_DATA_H')
    L.append('#define LM_N        %d      // casilleros = sprites de 8x16' % n)
    L.append('#define LM_FRAMES   %d      // cuadros de la hoja logo_shard: 0..%d GENESIS, %d..%d MD' % (nf, len(s_en) - 1, len(s_en), nf - 1))
    L.append('#define LM_NONE     255     // la palabra no usa este casillero')
    L.append('#define LM_CX       %d' % CX)
    L.append('#define LM_CY       %d' % CY)
    L.append('typedef struct {')
    L.append('    s16 x[2], y[2];     // posicion del fragmento en la palabra 0 (GENESIS) / 1 (MD), en coordenadas del menu EN')
    L.append('    u8  f[2];           // cuadro de la hoja (LM_NONE: este casillero no tiene fragmento en esa palabra)')
    L.append('    s8  bx[2], by[2];   // empujon al romperse (pixeles), hacia afuera del centro')
    L.append('    u8  dly[2];         // demora al armarse la palabra (cuadros)')
    L.append('    u8  rx, ry, ph, spin, jt, tsw;   // remolino: radios, fase (1/256 de vuelta), giro (1/16 de unidad por cuadro), temblor, cuadro del cambio')
    L.append('} LMSlot;')
    L.append('static const LMSlot lmSlot[LM_N] = {')
    for r in rows:
        L.append('    {{%d,%d},{%d,%d},{%d,%d},{%d,%d},{%d,%d},{%d,%d},%d,%d,%d,%d,%d,%d},' % (
            r['x0'], r['x1'], r['y0'], r['y1'], r['f0'], r['f1'], r['bx0'], r['bx1'], r['by0'], r['by1'],
            r['dly0'], r['dly1'], r['rx'], r['ry'], r['ph'], r['spin'], r['jt'], r['tsw']))
    L.append('};')
    # tablas del movimiento (Q8: 256 = 1.0)
    def tab(name, typ, vals):
        L.append('static const %s %s[%d] = {' % (typ, name, len(vals)))
        for i in range(0, len(vals), 16):
            L.append('    ' + ','.join(str(v) for v in vals[i:i + 16]) + ',')
        L.append('};')
    T = 24
    smooth = lambda u: u * u * (3 - 2 * u)
    tab('lmSin', 's16', [int(round(256 * math.sin(i * 2 * math.pi / 256))) for i in range(256)])
    tab('lmSmooth', 's16', [int(round(256 * smooth(i / T))) for i in range(T)])        # 10..33: de la palabra al remolino
    tab('lmSinPi', 's16', [int(round(256 * math.sin(math.pi * i / T))) for i in range(T)])    # el empujon al romperse
    tab('lmEase', 's16', [int(round(256 * (1 - (1 - i / T) ** 3))) for i in range(T)])        # 52..: del remolino a la palabra nueva
    L.append('#endif')
    open(OUT_H, 'w', newline='\n').write('\n'.join(L) + '\n')
    print('ok:', os.path.relpath(OUT_H, ROOT))


if __name__ == '__main__':
    main()

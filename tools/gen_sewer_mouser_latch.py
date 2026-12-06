#!/usr/bin/env python3
"""(03/11) Mouser prendido del brazo, copiado de las 3 capturas del arcade.

Entrada: tools/latch_ref/ref0..2.png (la tortuga mordida + el Mouser, RGBA, 109x103;
la tortuga es Mike ANIM_MOUSER_BITE frames 0..2 con la compensacion REF_OFF).
Salida: res/sprites/sewer_mouser_latch.png, 3 frames de 48x40 en una fila,
en la paleta de sewer_mouser.png (PAL3 en la cloaca). El Mouser se recorta de
cada captura (componente conexa mas grande de colores "de Mouser") y se escribe
con su origen = esquina del recuadro. LATCH_OX/OY (coordenadas de la celda de
104x104 de la tortuga, sin espejar) los lee baxter.c.

(06/12) Segunda salida: res/sprites/baxter_rat_latch.png, el MISMO dibujo en la paleta de baxter_rat.png (el Mouser de la
nave de Baxter: bolas rojas en vez de azules, paleta propia en PAL3). Antes esos Mousers mordian con la pose del salto y no
se alineaban con el brazo de la tortuga (los de la cloaca si). La tabla BAXTER_IDX sale de comparar pixel a pixel
sewer_mouser.png con baxter_rat.png (misma geometria): 11 -> 15, 12 -> 3, 13 y 14 -> 14, 15 -> 1, 4 -> 4 y los dos que se
reparten segun el lugar (el 3: 1183 px al 5 marron y 327 al 4 rojo; el 10: 85 al 9 azul y 69 al 4) van al mayoritario.
"""
import sys, os
import numpy as np
from PIL import Image
from collections import deque

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
REF  = [os.path.join(ROOT, 'tools', 'latch_ref', 'ref%d.png' % i) for i in range(3)]
OFF  = [(29, 2), (36, 1), (33, 2)]          # captura = celda + OFF
OUT  = os.path.join(ROOT, 'res', 'sprites', 'sewer_mouser_latch.png')
PAL_SRC = os.path.join(ROOT, 'res', 'sprites', 'sewer_mouser.png')
OUT_BAX = os.path.join(ROOT, 'res', 'sprites', 'baxter_rat_latch.png')
PAL_BAX = os.path.join(ROOT, 'res', 'sprites', 'baxter_rat.png')
# indice de sewer_mouser.png -> indice de baxter_rat.png
BAXTER_IDX = {3: 5, 4: 4, 5: 5, 10: 9, 11: 15, 12: 3, 13: 14, 14: 14, 15: 1}
CW, CH = 48, 40

# color de la captura -> color de la paleta de sewer_mouser
MAP = {
    (255, 255, 255): (255, 255, 255),
    (192, 192, 192): (192, 192, 192),
    (146, 146, 146): (192, 192, 192),
    (96, 96, 96):    (96, 96, 96),
    (64, 64, 64):    (64, 64, 64),
    (0, 0, 115):     (0, 0, 115),
    (0, 0, 255):     (0, 0, 255),
    (199, 0, 0):     (199, 0, 0),
}

def component(mask):
    h, w = mask.shape
    seen = np.zeros_like(mask, bool)
    best = []
    for y in range(h):
        for x in range(w):
            if mask[y, x] and not seen[y, x]:
                q = deque([(y, x)]); seen[y, x] = True; cur = []
                while q:
                    cy, cx = q.popleft(); cur.append((cy, cx))
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            ny, nx = cy + dy, cx + dx
                            if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not seen[ny, nx]:
                                seen[ny, nx] = True; q.append((ny, nx))
                if len(cur) > len(best): best = cur
    return best

def main():
    pal_im = Image.open(PAL_SRC)
    pal = pal_im.getpalette()[:48]
    pal_rgb = [tuple(pal[i*3:i*3+3]) for i in range(16)]
    out = Image.new('P', (CW * 3, CH), 0)
    out.putpalette(pal_im.getpalette())
    ox_list = []
    for f in range(3):
        a = np.array(Image.open(REF[f]).convert('RGBA'))
        h, w = a.shape[:2]
        mask = np.zeros((h, w), bool)
        for y in range(h):
            for x in range(w):
                if a[y, x, 3] and tuple(int(v) for v in a[y, x, :3]) in MAP: mask[y, x] = True
        comp = component(mask)
        ys = [c[0] for c in comp]; xs = [c[1] for c in comp]
        x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
        assert x1 - x0 < CW and y1 - y0 < CH, (f, x0, x1, y0, y1)
        # Contorno negro propio del Mouser: negro pegado a la componente.
        ext = set(comp)
        for (cy, cx) in comp:
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    ny, nx = cy + dy, cx + dx
                    if 0 <= ny < h and 0 <= nx < w and a[ny, nx, 3] and tuple(int(v) for v in a[ny, nx, :3]) == (0, 0, 0):
                        ext.add((ny, nx))
        for (cy, cx) in ext:
            rgb = tuple(int(v) for v in a[cy, cx, :3])
            rgb = MAP.get(rgb, (0, 0, 0))
            idx = pal_rgb.index(rgb)
            px, py = cx - x0, cy - y0
            if 0 <= px < CW and 0 <= py < CH:
                out.putpixel((f * CW + px, py), idx)
        # esquina del recuadro en la celda de la tortuga
        ox_list.append((x0 - OFF[f][0], y0 - OFF[f][1]))
    out.save(OUT)
    # (06/12) la misma hoja en la paleta del Mouser de Baxter
    pal_bax = Image.open(PAL_BAX).getpalette()
    lut = np.zeros(256, np.uint8)
    for a_, b_ in BAXTER_IDX.items():
        lut[a_] = b_
    ob = Image.fromarray(lut[np.array(out)], 'P')
    ob.putpalette(pal_bax)
    ob.save(OUT_BAX)
    print('LATCH_OX/OY', ox_list)

main()

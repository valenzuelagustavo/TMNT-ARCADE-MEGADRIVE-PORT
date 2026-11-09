# -*- coding: utf-8 -*-
"""
gen_factory_window.py (09/11) -- las 3 ventanas de la fabrica ROTAS (factory_window, PAL0).
En el arcade (area 7) los soldiers de las ventanas (kind 15, window_soldier_drop) saltan rompiendo
el vidrio y la ventana queda dibujada rota (draw_tile_block). Aca: el recorte de cada ventana
del fondo (bg_factory.png, x 1021/1085/1149, y 0..63, celdas de 40x64) con un agujero
irregular en el vidrio (gris oscuro, indice 1) y los bordes de los pedazos claros (indice 5).
Cuadro k = ventana k. Se dibuja encima del fondo, pegada a la pared.
    python3 tools/gen_factory_window.py
"""
import os, math
import numpy as np
from PIL import Image, ImageDraw
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_7_factory')
bg = Image.open(os.path.join(D, 'bg_factory.png'))
a = np.array(bg)
WX = [1021, 1085, 1149]
W, H = 40, 64
GX0, GX1, GY0, GY1 = 6, 33, 6, 51          # el vidrio dentro de la celda
HOLE, EDGE, GLASS = 1, 5, 7
out = np.zeros((H, W * len(WX)), np.uint8)
for k, wx in enumerate(WX):
    cell = a[0:H, wx:wx + W].copy()
    m = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(m)
    cx, cy = (GX0 + GX1) / 2 + (k - 1) * 2, (GY0 + GY1) / 2 - 4 + k * 3
    pts = []
    for i in range(14):                      # estrella irregular (los pedazos que quedan)
        ang = 2 * math.pi * i / 14 + k * 0.4
        r = (17 if i % 2 == 0 else 9) + ((i * 7 + k * 5) % 5) - 2
        pts.append((cx + r * math.cos(ang) * 0.75, cy + r * math.sin(ang)))
    d.polygon(pts, fill=255)
    hole = np.array(m) > 0
    inside = np.zeros_like(hole); inside[GY0:GY1 + 1, GX0:GX1 + 1] = True
    hole &= inside
    edge = np.zeros_like(hole)
    for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        edge |= np.roll(np.roll(hole, dy, 0), dx, 1)
    edge &= ~hole & inside
    cell[hole] = HOLE
    cell[edge] = EDGE
    out[:, k * W:(k + 1) * W] = cell
im = Image.fromarray(out, 'P')
im.putpalette(bg.getpalette())
im.save(os.path.join(D, 'factory_window_gen.png'), transparency=0)
print('factory_window_gen.png', im.size)

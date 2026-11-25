# -*- coding: utf-8 -*-
"""
gen_dojo_exit_hole.py (25/11) -- el BURACO FINAL del dojo: la puerta secreta que se abre en el piso al
derrotar a Shogun (res/images/lvl_dojo/dojo_exit_hole.png, PAL0), desde "BURACO DOJO FINAL.png" del artista.
El original trae 8 cuadros de 104x41 px (el parche de piso hasta el hueco negro, mismo paralelogramo) con la
paleta del nivel (los mismos indices que DOJO_FINAL.png). Los cuadros se pisan unos px en x (el paralelogramo
esta inclinado), asi que cada uno se recorta por componente conexa. La hoja del juego los pone en celdas de
104x48 (multiplo de 8), con el cuadro arriba a la izquierda: la celda va en el mundo en (2315, 156), donde el
cuadro 0 coincide con el piso pintado de DOJO_FINAL.png (99,2 % de los pixeles).
    python3 tools/gen_dojo_exit_hole.py
"""
import os
from collections import deque
from PIL import Image
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'res', 'images', 'lvl_dojo')
src = Image.open(os.path.join(D, 'BURACO DOJO FINAL.png'))
sp = src.load()
W, H = src.size
XS = [43, 139, 223, 306, 393, 481, 568, 651]     # x de cada cuadro en la hoja
Y0, FW, FH = 44, 104, 41
CW, CH = 104, 48
out = Image.new('P', (CW * len(XS), CH), 0)
out.putpalette(src.getpalette())
po = out.load()
seen = [[False] * W for _ in range(H)]
for f, x0 in enumerate(XS):
    # componente conexa (8 vecinos) que contiene el pixel de arriba a la izquierda no transparente del cuadro
    start = None
    for y in range(Y0, Y0 + FH):
        for x in range(x0, x0 + FW):
            if sp[x, y] != 0:
                start = (x, y); break
        if start: break
    q = deque([start]); seen[start[1]][start[0]] = True
    pts = []
    while q:
        x, y = q.popleft(); pts.append((x, y))
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                nx, ny = x + dx, y + dy
                if 0 <= nx < W and 0 <= ny < H and not seen[ny][nx] and sp[nx, ny] != 0:
                    seen[ny][nx] = True; q.append((nx, ny))
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    assert max(xs) - min(xs) + 1 == FW and max(ys) - min(ys) + 1 == FH, (f, min(xs), max(xs), min(ys), max(ys))
    for x, y in pts:
        po[f * CW + (x - min(xs)), y - min(ys)] = sp[x, y]
out.save(os.path.join(D, 'dojo_exit_hole.png'), transparency=0)
print('dojo_exit_hole.png', out.size, len(XS), 'cuadros de', (CW, CH))

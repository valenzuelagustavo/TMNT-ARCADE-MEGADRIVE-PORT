# -*- coding: utf-8 -*-
"""
gen_dojo_hole.py (09/11) -- el BURACO por donde salen los foot soldiers del dojo
(res/images/lvl_dojo/dojo_hole.png, PAL0), desde "BURACO FOOT SOLDIER DOJO_FINAL.png" del artista.
El original trae 3 cuadros de distinto ancho (grietas, rotura, hueco completo) con la paleta del
nivel; la hoja del juego los pone en celdas de 40x24 (multiplo de 8) centrados por su caja.
    python3 tools/gen_dojo_hole.py
"""
import os
from PIL import Image
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'res', 'images', 'lvl_dojo')
src = Image.open(os.path.join(D, 'BURACO FOOT SOLDIER DOJO_FINAL.png'))
CW, CH = 40, 24
spans = [(0, 35), (48, 78), (88, 122)]
out = Image.new('P', (CW * len(spans), CH), 0)
out.putpalette(src.getpalette())
sp, px = src.load(), out.load()
for f, (a, b) in enumerate(spans):
    ys = [y for y in range(src.height) for x in range(a, b + 1) if sp[x, y] != 0]
    y0, y1 = min(ys), max(ys)
    ox = f * CW + (CW - (b - a + 1)) // 2
    oy = (CH - (y1 - y0 + 1)) // 2
    for y in range(y0, y1 + 1):
        for x in range(a, b + 1):
            px[ox + x - a, oy + y - y0] = sp[x, y]
out.save(os.path.join(D, 'dojo_hole.png'))
print('dojo_hole.png', out.size)

# -*- coding: utf-8 -*-
"""
gen_foot_arcade_pal.py (08/11) -- paleta de PAL2 del ARCADE MODE para los foot soldiers
Compara pixel a pixel la hoja del arcade (foot_<n>_sheet.png, 15 colores sacados de la ROM)
con la ya pasada a la paleta del juego (foot_<n>_sheet_md.png) y, por cada indice del juego,
imprime el color del arcade que mas cae ahi (para el morado y el naranja).
El resultado va a footArcadePal[] en src/enemy.c.
Uso: python3 tools/gen_foot_arcade_pal.py   (antes: tools/gen_foot_sheet_arcade.py <n> [--pal=...])
"""
from collections import Counter
from pathlib import Path
import numpy as np
from PIL import Image
D = Path(__file__).resolve().parent.parent / 'res/images/rip_arcade'
tot = {i: Counter() for i in range(1, 16)}
for n in ('purple', 'orange'):
    raw = Image.open(D / ('foot_%s/foot_%s_sheet.png' % (n, n))); md = Image.open(D / ('foot_%s/foot_%s_sheet_md.png' % (n, n)))
    p = raw.getpalette()[:48]; a = np.array(raw); b = np.array(md)
    for i in range(1, 16):
        for k, v in Counter(a[b == i].tolist()).items():
            tot[i]['%02X%02X%02X' % tuple(p[k * 3:k * 3 + 3])] += v
for i in range(1, 16):
    print(i, tot[i].most_common(3))

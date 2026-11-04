#!/usr/bin/env python3
"""(03/11) Hueco del piso de la fabrica de donde salen los Mousers (nivel 7-1).
3 poses de 24x16 (se abre: chico, mediano, completo; el completo mide 19x11 como
en la captura del arcade), negro puro (indice 15 de la paleta del blanco, PAL3,
la de sewer_mouser). Salida: res/images/lvl_7_factory/factory_hole.png (72x16)."""
import os
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
src = Image.open(os.path.join(ROOT, 'res', 'sprites', 'sewer_mouser.png'))
out = Image.new('P', (72, 16), 0)
out.putpalette(src.getpalette())
for f, (rx, ry) in enumerate(((4.5, 2.5), (7.5, 4.0), (9.5, 5.5))):
    cx, cy = f * 24 + 12, 8
    for y in range(16):
        for x in range(24):
            dx, dy = (x + 0.5 + f * 24) - cx, (y + 0.5) - cy
            if (dx / rx) ** 2 + (dy / ry) ** 2 <= 1.0:
                out.putpixel((f * 24 + x, y), 15)
out.save(os.path.join(ROOT, 'res', 'images', 'lvl_7_factory', 'factory_hole.png'))

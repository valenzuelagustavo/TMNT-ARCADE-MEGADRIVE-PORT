#!/usr/bin/env python3
# (13/11) foot_scale_throw_white.png: el cuadro grande de "llave hacia la pantalla" (foot_scale_throw.png, el del
# morado) con los indices de color de la paleta del BLANCO (PAL3: foot_soldier_white.palette), para el blanco de
# espada y el de cuchillo (en el juego van en PAL3; el morado y el naranja en PAL2, con otra paleta).
# Mapeo de indices (paleta del morado -> paleta del blanco):
#   2 (traje, tono medio) -> 3 (azul oscuro, el traje del blanco)
#   3 (traje, luz)        -> 12 (gris claro c0c0c0; otras pruebas: 4 azul vivo, 11 blanco, 14 gris oscuro)
#   5, 6, 7 (piel y manos: f3df8a, ffd642, f79c00) -> 6, 7, 8 (los mismos colores, un indice mas)
#   12, 13, 15 (grises y negro) quedan igual; 0 es transparente.
# Para cambiar la luz del traje, tocar MAP[3] y volver a correr:  python3 tools/gen_scale_throw_white.py
import os
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
MAP = {0: 0, 2: 3, 3: 12, 5: 6, 6: 7, 7: 8, 12: 12, 13: 13, 15: 15}
src = Image.open(os.path.join(SPR, 'foot_scale_throw.png'))
pal = Image.open(os.path.join(SPR, 'foot_soldier_white_mega.png')).getpalette()[:768]
out = Image.new('P', src.size, 0)
out.putpalette(pal)
px = [MAP[v] for v in src.getdata()]     # KeyError = un indice nuevo en el original: agregarlo a MAP
out.putdata(px)
out.save(os.path.join(SPR, 'foot_scale_throw_white.png'))
print('foot_scale_throw_white.png', out.size)

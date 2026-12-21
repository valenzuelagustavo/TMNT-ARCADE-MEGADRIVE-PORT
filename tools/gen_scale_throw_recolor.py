#!/usr/bin/env python3
# (13/11) Variantes de color del cuadro grande de "llave hacia la pantalla" (foot_scale_throw.png, el del morado):
# los mismos 3 cuadros con otros indices de la paleta del soldier que se tira. (El del naranja lo dibujo Gustavo a
# mano: foot_scale_throw_orange.png; sirve tambien para el de la pistola y el del abanico.)
#   foot_scale_throw_white.png   BLANCO (espada) y CUCHILLO: van en PAL3 con la paleta del blanco
#                                (foot_soldier_white.palette), se usa esa paleta en el PNG.
#   foot_scale_throw_yellow.png  AMARILLO (boomerang): PAL2, la misma paleta del morado (la del PNG original).
# Mapeos de indices (paleta del morado -> la del soldier):
#   BLANCO:   2 (traje medio) -> 3 (azul oscuro); 3 (luz) -> 12 (gris claro; pruebas: 4 azul vivo, 11 blanco, 14 gris
#             oscuro); piel/manos 5,6,7 -> 6,7,8 (mismos colores, un indice mas); 12, 13, 15 y 0 igual.
#   AMARILLO: 2 -> 7 (dorado f79c00); 3 -> 6 (amarillo ffd642); manos 7 -> 5 (crema f3df8a) y 5 -> 4 (fff7bd), como la
#             piel del amarillo (indices 4 y 5 de su hoja); 6, 12, 13, 15 y 0 igual.
# Para cambiar un color, tocar MAP_* y volver a correr:  python3 tools/gen_scale_throw_recolor.py
import os
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
src = Image.open(os.path.join(SPR, 'foot_scale_throw.png'))
white_pal  = Image.open(os.path.join(SPR, 'foot_soldier_white_mega.png')).getpalette()[:768]
purple_pal = src.getpalette()[:768]

MAP_WHITE  = {0: 0, 2: 3, 3: 12, 5: 6, 6: 7, 7: 8, 12: 12, 13: 13, 15: 15}
MAP_YELLOW = {0: 0, 2: 7, 3: 6, 5: 4, 6: 6, 7: 5, 12: 12, 13: 13, 15: 15}

for name, mp, pal in (('foot_scale_throw_white.png', MAP_WHITE, white_pal),
                      ('foot_scale_throw_yellow.png', MAP_YELLOW, purple_pal)):
    out = Image.new('P', src.size, 0)
    out.putpalette(pal)
    out.putdata([mp[v] for v in src.getdata()])   # KeyError = indice nuevo en el original: agregarlo al mapa
    out.save(os.path.join(SPR, 'soldiers' if name == 'foot_scale_throw_white.png' else '', name))   # (15/12) el blanco vive en res/sprites/soldiers/
    print(name, out.size)

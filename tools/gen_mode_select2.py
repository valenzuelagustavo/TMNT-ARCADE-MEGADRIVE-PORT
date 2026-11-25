# -*- coding: utf-8 -*-
"""
gen_mode_select2.py (25/11) -- pantalla de SELECCION DE MODO, version con el arte nuevo
=======================================================================================
Fuente: res/images/mode_select/TMNT PAINEL PIXEL_MODELO_15 CORES.png (320x939, indexado, indice 0 =
transparente + 15 colores). La hoja trae, de arriba a abajo:
  y   0..  7  tira de paleta
  y  15..238  maqueta de la pantalla (320x224)
  y 258..481  fondo 1 (TURTLES MD)
  y 501..724  fondo 2 (TMNT + cabeza de tortuga)   <- el que se usa
  y 741..769  banner "MODE SELECT"      (x  59..256, 198x29)
  y 782..923  panel MEGA MODE           (x  18..143, 126x142, con marco blanco)
              panel ARCADE MODE         (x 170..295, 126x142, con marco blanco)
En la maqueta: banner en (62,16), MEGA en (21,57), ARCADE en (173,57).

El fondo 2 es periodico: 68 px en x, 36 px en y y ademas por el vector (34,18) (las filas se
alternan medio periodo). Para el scroll infinito alcanza una celda de 136x72 (17x9 tiles = el
periodo en tiles) repetida por todo el plano.

Los recortes se amplian con transparencia hasta caer en la grilla de 8 px, de modo que quedan en
la MISMA posicion que en la maqueta al dibujarlos en (columna, fila) de tiles:
  ms2_banner.png  208x32   (26x4)   en tile (7, 2)    banner (pad 6 px a la izquierda)
  ms2_mega.png    136x144  (17x18)  en tile (2, 7)    panel MEGA (pad 5 px izq, 1 px arriba)
  ms2_arcade.png  136x144  (17x18)  en tile (21, 7)   panel ARCADE
  ms2_bg.png      136x72   (17x9)   celda del fondo
Todos con la MISMA paleta de 16 entradas (indice 0 = transparente), asi el codigo puede usar una
linea de paleta distinta para cada pieza (el panel elegido hace un flash tocando solo su linea).
(Los ms_*.png del arte anterior y tools/gen_mode_select.py quedan en el repo, sin usar.)

Uso (desde la raiz):  python tools/gen_mode_select2.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'mode_select')
SRC = os.path.join(D, 'TMNT PAINEL PIXEL_MODELO_15 CORES.png')

# (nombre, x0, y0, ancho, alto) sobre la hoja
CROPS = [
    ('ms2_banner', 53, 741, 208, 32),
    ('ms2_mega', 13, 781, 136, 144),
    ('ms2_arcade', 165, 781, 136, 144),
    ('ms2_bg', 0, 501, 136, 72),
]


def main():
    sheet = Image.open(SRC)
    assert sheet.mode == 'P' and sheet.size == (320, 939), 'la hoja no es la esperada'
    pal = sheet.getpalette()[:48]
    a = np.array(sheet)
    for name, x0, y0, w, h in CROPS:
        sub = a[y0:y0 + h, x0:x0 + w].copy()
        if name == 'ms2_bg':
            assert (sub != 0).all(), 'el fondo no deberia tener transparencia'
        out = Image.fromarray(sub, 'P')
        out.putpalette(pal + [0] * (768 - len(pal)))
        out.save(os.path.join(D, name + '.png'), transparency=0)
        print(name, out.size, 'tiles', (w // 8, h // 8), 'colores usados', sorted(set(sub.flatten().tolist())))


if __name__ == '__main__':
    main()

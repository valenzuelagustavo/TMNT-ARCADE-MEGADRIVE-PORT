# -*- coding: utf-8 -*-
"""
gen_mode_select.py (03/11) -- pantalla de SELECCION DE MODO (MEGA / ARCADE), conversion automatica
====================================================================================================
Fuente: res/images/mode_select/mode_select_src.png (1131x619, arte a todo color con el banner "SELECT
GAME MODE" y dos paneles: MODO MEGA y MODO ARCADE). CONVERSION AUTOMATICA: se recorta cada parte, se
achica y se cuantiza a los 15 colores + el indice 0 de una linea de paleta de la Mega Drive (3 bits por
canal). Mas adelante se puede cambiar por una version redibujada a mano: bastan tres PNG indexados con
estos mismos nombres y tamanos (el codigo no depende de la conversion).

Cada parte lleva SU paleta (PAL0 panel MEGA, PAL1 panel ARCADE, PAL2 banner), asi el codigo puede oscurecer
el panel NO elegido tocando solo su linea (src/scenes.c, showModeSelect). El indice 0 es el MISMO color en
las tres (el fondo): un pixel de indice 0 en BG deja ver el backdrop, que es el color 0 de PAL0.

Salida (res/images/mode_select/):
  ms_banner.png  240x32   (30x4 tiles)   banner "SELECT GAME MODE"                 -> PAL2
  ms_mega.png    144x144  (18x18 tiles)  panel MODO MEGA (marco cian)              -> PAL0
  ms_arcade.png  144x144  (18x18 tiles)  panel MODO ARCADE (marco rojo)            -> PAL1
  _to_delete/_mode_select_preview.png    la pantalla armada (3x), MEGA elegido, ARCADE oscurecido

Uso (desde la raiz):  python tools/gen_mode_select.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'mode_select')
SRC = os.path.join(D, 'mode_select_src.png')

BG_COLOR = (0, 0, 36)           # indice 0 de las tres lineas (3 bits: 0,0,1)
BANNER = (316, 10, 828, 80)     # recortes de la fuente
LEFT = (28, 88, 553, 608)
RIGHT = (588, 88, 1113, 608)
SIZES = {'banner': (240, 32), 'mega': (144, 144), 'arcade': (144, 144)}


def snap(v):
    """Un canal de 0..255 al nivel de 3 bits mas cercano, guardado como nivel*36 (rescomp hace >> 5)."""
    return int(round(v / 255.0 * 7)) * 36


def convert(img, size):
    im = img.resize(size, Image.LANCZOS)
    a = np.array(im).astype(np.int32)
    a = np.vectorize(snap)(a).astype(np.uint8)
    im = Image.fromarray(a, 'RGB')
    q = im.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = q.getpalette()[:45]
    idx = np.array(q).astype(np.uint8) + 1            # los 15 colores pasan a los indices 1..15
    out = Image.fromarray(idx, 'P')
    full = list(BG_COLOR) + [snap(c) for c in pal]
    full += [0] * (768 - len(full))
    out.putpalette(full)
    return out


def main():
    src = Image.open(SRC).convert('RGB')
    parts = {
        'banner': ('ms_banner.png', src.crop(BANNER)),
        'mega': ('ms_mega.png', src.crop(LEFT)),
        'arcade': ('ms_arcade.png', src.crop(RIGHT)),
    }
    res = {}
    for k, (name, im) in parts.items():
        res[k] = convert(im, SIZES[k])
        res[k].save(os.path.join(D, name))
        print('escrito', name, res[k].size)
    # Vista previa: pantalla 320x224 con MEGA elegido y ARCADE al ~45%
    scr = Image.new('RGB', (320, 224), BG_COLOR)

    def rgb(im, dim=1.0):
        p = im.getpalette()[:48]
        a = np.array(im)
        pal = np.array(p, np.float32).reshape(16, 3)
        if dim != 1.0:
            lv = np.round(pal / 36.0)
            pal = np.floor((lv * 9 + 10) / 20.0) * 36.0
        return Image.fromarray(pal.astype(np.uint8)[a], 'RGB')

    scr.paste(rgb(res['banner']), (40, 8))
    scr.paste(rgb(res['mega']), (8, 48))
    scr.paste(rgb(res['arcade'], 0.45), (168, 48))
    os.makedirs(os.path.join(ROOT, '_to_delete'), exist_ok=True)
    scr.resize((960, 672), Image.NEAREST).save(os.path.join(ROOT, '_to_delete', '_mode_select_preview.png'))
    # tiles unicos (cota del costo en VRAM / ROM)
    for k, im in res.items():
        a = np.array(im)
        h, w = a.shape
        tiles = {a[y:y + 8, x:x + 8].tobytes() for y in range(0, h, 8) for x in range(0, w, 8)}
        print(k, 'tiles unicos:', len(tiles), 'de', (h // 8) * (w // 8))


if __name__ == '__main__':
    main()

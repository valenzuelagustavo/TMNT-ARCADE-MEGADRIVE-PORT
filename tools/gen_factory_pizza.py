# -*- coding: utf-8 -*-
"""
OBSOLETO (12/11): la caja de pizza es UNA sola (pizza_box, paleta de las tortugas, tools/gen_pizza_box.py).
Su salida esta en res/sprites/_descartados/ y ya no se usa; este script queda de referencia.


gen_factory_pizza.py (03/11) -- la caja de PIZZA de la pelea con Granitor (Scene 7), en la paleta de la fabrica (PAL0)
=====================================================================================================================
Fuente: res/images/lvl_5_freeway/fw_pizza.png (160x48 = 4 cuadros de 40x48: cerrada, abriendo, abierta, abierta con
"ENERGY"). La fabrica no tiene grises limpios mas que los del fondo (bg_factory.png, PAL0): blanco 5, celeste claro 2,
gris 10 / 12 / 7, gris oscuro 1, amarillo 6.

Salida: res/images/lvl_7_factory/factory_pizza.png (160x48 indexado con la paleta del fondo) y la vista previa
_to_delete/_factory_pizza_preview.png (las dos cajas sobre la sala de Granitor, en la posicion de la captura del arcade).
Uso (desde la raiz):  python tools/gen_factory_pizza.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'images', 'lvl_5_freeway', 'fw_pizza.png')
BG = os.path.join(ROOT, 'res', 'images', 'lvl_7_factory', 'bg_factory.png')
OUT = os.path.join(ROOT, 'res', 'images', 'lvl_7_factory', 'factory_pizza.png')

# indice de fw_pizza -> indice de PAL0 de la fabrica (0 = transparente)
MAP = {0: 0, 2: 1, 8: 5, 9: 10, 10: 5, 12: 10, 13: 6, 15: 12}

# Posicion de las dos cajas (celda de 40x48, pies en la fila 46): ver PZ71_* en level7_1.c
BOXES = [(1748, 116), (1765, 140)]


def main():
    raise SystemExit('OBSOLETO: ver tools/gen_pizza_box.py (la caja de pizza es una sola, pizza_box)')


def _main_viejo():
    src = Image.open(SRC)
    a = np.array(src)
    out = np.zeros_like(a)
    for k, v in MAP.items():
        out[a == k] = v
    im = Image.fromarray(out, 'P')
    bg = Image.open(BG)
    im.putpalette(bg.getpalette()[:768])
    im.save(OUT)
    print('escrito', OUT, im.size)

    d = os.path.join(ROOT, '_to_delete')
    os.makedirs(d, exist_ok=True)
    room = bg.convert('RGBA')
    rgba = np.array(im.convert('RGBA')); rgba[:, :, 3] = np.where(out == 0, 0, 255).astype(np.uint8)
    cell = Image.fromarray(rgba).crop((0, 0, 40, 48))
    for cx, feet in BOXES:
        room.alpha_composite(cell, (cx, feet - 46))
    room.crop((1704, 0, 2024, 224)).resize((960, 672), Image.NEAREST).save(os.path.join(d, '_factory_pizza_preview.png'))


if __name__ == '__main__':
    main()

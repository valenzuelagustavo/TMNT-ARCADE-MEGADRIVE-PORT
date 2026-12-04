#!/usr/bin/env python3
# =============================================================================
# gen_sewer_ratking.py (03/12) -- el Rey Rata del final de The Sewer
# =============================================================================
# Fuente: res/images/lvl_3_sewer/ratking.png (74x90, indexada, paleta propia de
# 15 colores + transparente). El SPRITE de rescomp necesita multiplos de 8:
# se la pone en un lienzo de 80x96 (10x12 tiles) con los PIES ALINEADOS ABAJO
# (6 filas vacias arriba, 6 columnas vacias a la derecha). Misma paleta.
# Salida: res/images/lvl_3_sewer/ratking_pad.png (level3_1_far.res, PAL3).
#
# Uso: python3 tools/gen_sewer_ratking.py   (necesita Pillow)
# =============================================================================
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_3_sewer')


def main():
    src = Image.open(os.path.join(D, 'ratking.png'))
    assert src.mode == 'P'
    W = (src.width + 7) // 8 * 8          # multiplo de 8 (74 -> 80)
    H = (src.height + 7) // 8 * 8         # 90 -> 96
    out = Image.new('P', (W, H), 0)
    out.putpalette(src.getpalette())
    out.paste(src, (0, H - src.height))
    out.save(os.path.join(D, 'ratking_pad.png'), transparency=0)
    print('ratking_pad.png', out.size)


if __name__ == '__main__':
    main()

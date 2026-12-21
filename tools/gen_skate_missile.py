#!/usr/bin/env python3
# =============================================================================
# gen_skate_missile.py (20/11) -- el misil de los helicopteros violetas (skate, 6-1)
# =============================================================================
# El misil que dispara TRAAG (res/sprites/traag_missil_new.png, 2 frames de 80x16 mirando a la DERECHA),
# SIN girar (en el juego se espeja: la punta apunta a la IZQUIERDA) y remapeado a la paleta de los foot soldiers (PAL2:
# en el skate PAL3 es de los helicopteros). Mismo remapeo por color mas parecido (grilla de 3 bits por
# canal de la VDP) que tools/gen_sewer_missile.py.
#   res/sprites/skate_missile.png   2 frames de 80x16, la punta a la DERECHA (se espeja en el juego)
# Uso: python3 tools/gen_skate_missile.py
# =============================================================================
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
PAL_SRC = os.path.join(SPR, 'soldiers', 'foot_soldier_purple_13x13.png')   # = foot_soldier (PAL2)


def md(c):
    return tuple(round(v * 7 / 255) for v in c)


def main():
    pal = list(Image.open(PAL_SRC).getpalette()[:48])
    P = [tuple(pal[i * 3:i * 3 + 3]) for i in range(16)]
    src = Image.open(os.path.join(SPR, 'traag_missil_new.png'))
    assert src.mode == 'P'
    sp = src.getpalette()
    remap = {0: 0}
    for i in range(1, 16):
        c = md(sp[i * 3:i * 3 + 3])
        remap[i] = min(range(1, 16), key=lambda j: sum((a - b) ** 2 for a, b in zip(c, md(P[j]))))
    fw, fh = 80, 16
    n = src.width // fw
    out = Image.new('P', (fw * n, fh), 0)
    out.putpalette(pal)
    for k in range(n):
        f = src.crop((k * fw, 0, (k + 1) * fw, fh))
        f = f.point(lambda v: remap.get(v, 0))
        out.paste(f, (k * fw, 0))
    out.save(os.path.join(SPR, 'skate_missile.png'), transparency=0)
    print('res/sprites/skate_missile.png', out.size, {k: v for k, v in remap.items() if k})


if __name__ == '__main__':
    main()

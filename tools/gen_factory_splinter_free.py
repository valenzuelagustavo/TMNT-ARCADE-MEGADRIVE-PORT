# -*- coding: utf-8 -*-
# gen_factory_splinter_free.py (12/11) -- Splinter liberado (jefe de 7-1, la fabrica)
#
# Cuando Granitor cae, la soga baja a Splinter hasta el piso y se suelta. Para eso hacen falta dos
# sprites (el overlay de BG_A que lo dibuja atado no se puede mover en vertical):
#   splinter_tied_gen.png   40x80 (5x10 tiles), un solo cuadro: el cuerpo atado (cuadro 0 de
#                           splinter_tide_ts.png, el que genera gen_factory_splinter.py). Es el mismo
#                           dibujo que el overlay; baja como sprite mientras la soga se alarga.
#   splinter_free_gen.png   168x80: 3 cuadros de 56x80 (7x10 tiles) de Splinter parado moviendo los
#                           brazos, de splinter_free.png (150x74, 3 cuadros de 50x74). Cada cuadro va
#                           centrado en x (3 px a cada lado) y pegado ABAJO (los pies en la fila 79).
# Los colores se pasan a la paleta de las TORTUGAS (leo_new_13x13.png, PAL1), igual que en
# gen_factory_splinter.py (la paleta de splinter_free.png es la de splinter_tide.png).
#
# Uso:  python3 tools/gen_factory_splinter_free.py   (desde la raiz del proyecto)
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
D = os.path.join(ROOT, "res", "images", "lvl_7_factory")
PLAYER = os.path.join(ROOT, "res", "sprites", "players", "leo_new_13x13.png")
SRC_W, SRC_H, N = 50, 74, 3
CELL_W, CELL_H = 56, 80


def nearest(c, pal):
    return min(range(1, 16), key=lambda j: sum((a - b) ** 2 for a, b in zip(c, pal[j])))


def lv(p):
    return [tuple(v >> 5 for v in p[i * 3:i * 3 + 3]) for i in range(16)]


def main():
    pp = Image.open(PLAYER).getpalette()[:48]
    dpal = lv(pp)

    # --- cuerpo atado: cuadro 0 del tileset del overlay ---
    ts = Image.open(os.path.join(D, "splinter_tide_ts.png"))
    tied = ts.crop((0, 0, 40, 80))
    tied.save(os.path.join(D, "splinter_tied_gen.png"), transparency=0)

    # (23/11) Si existe splinter_free_pal.png (168x80, celdas finales con la paleta de Gustavo; ver
    # tools/gen_factory_splinter_pal.py) se usa tal cual.
    pal_src = os.path.join(D, "splinter_free_pal.png")
    if os.path.exists(pal_src):
        Image.open(pal_src).save(os.path.join(D, "splinter_free_gen.png"), transparency=0)
        print("ok (paleta de Gustavo)")
        return

    # --- Splinter libre ---
    src = Image.open(os.path.join(D, "splinter_free.png"))
    assert src.mode == "P" and src.size == (SRC_W * N, SRC_H), src.size
    spal = lv(src.getpalette()[:48])
    remap = [0] + [nearest(spal[i], dpal) for i in range(1, 16)]
    out = Image.new("P", (CELL_W * N, CELL_H), 0)
    out.putpalette(pp)
    q = out.load()
    px = src.load()
    ox, oy = (CELL_W - SRC_W) // 2, CELL_H - SRC_H
    for k in range(N):
        for y in range(SRC_H):
            for x in range(SRC_W):
                v = px[k * SRC_W + x, y]
                if v:
                    q[k * CELL_W + ox + x, oy + y] = remap[v]
    out.save(os.path.join(D, "splinter_free_gen.png"), transparency=0)
    print("ok")


if __name__ == "__main__":
    main()

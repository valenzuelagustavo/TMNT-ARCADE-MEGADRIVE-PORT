# -*- coding: utf-8 -*-
"""
gen_snow_boss.py (23/10) -- el jefe de Central Park (TORA) y su utileria
=======================================================================
Arte del artista (res/images/lvl_central_park/, la MISMA paleta en los tres:
va en PAL3):

  new_tora_spritesheet.png (03/11; reemplaza a Tora_Boss.png, el lobo)
                 filas: 0 camina (4), 1 espera la esfera / la lanza (2),
                 2 golpe cuerpo a cuerpo (2), 3 recibe un golpe (1),
                 4 muere (3). Mira a la DERECHA. Mismas ubicaciones que la hoja
                 vieja, el sprite es un poco mas chico. Las filas quedan a 3
                 filas de pixeles una de otra: segment() con ygap=2.
  new_ice_ball.png (03/11; reemplaza a ice_ball.png)
                 la esfera de hielo (0), agrietada (1), en pedazos (2),
                 esquirlas (3) y su sombra (la hecha por el artista).
  DISCO.png      la esfera que flota al final del nivel (3) y su sombra
                 (la fila de arriba es la muestra de colores).

Los cuadros vienen sueltos: se separan por los huecos y se pegan en grillas
parejas. Tora se ancla por el TORSO (mediana de los pixeles de la franja del
medio del cuerpo) en x 52 de la celda y por los pies en el borde de abajo.

Salidas (res/images/lvl_central_park/):
  snow_tora.png       celdas 104x104, una fila por animacion
  snow_iceball.png    96x64: 0 esfera, 1 agrietada, 2-3 se rompe (centrada)
  snow_iceshadow.png  56x24: la sombra (la que avisa donde cae)
  snow_disco.png      64x64: 3 cuadros
  snow_disco_sh.png   56x16: su sombra

Uso:  python3 tools/gen_snow_boss.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_central_park')


def segment(a, y_from=0, gap=3, minpx=30, ygap=None):
    """Filas de cuadros: lista de filas, cada una lista de (x0, x1, y0, y1)."""
    m = a != 0
    m[:y_from] = False
    rows = m.any(1)
    ygap = gap if ygap is None else ygap
    bands, y, H = [], 0, a.shape[0]
    while y < H:
        if rows[y]:
            y0 = y
            while y < H and rows[y]:
                y += 1
            if bands and y0 - bands[-1][1] <= ygap:
                bands[-1] = (bands[-1][0], y)
            else:
                bands.append((y0, y))
        y += 1
    out = []
    for y0, y1 in bands:
        cols = m[y0:y1].any(0)
        segs, x, W = [], 0, a.shape[1]
        while x < W:
            if cols[x]:
                x0 = x
                while x < W and cols[x]:
                    x += 1
                if segs and x0 - segs[-1][1] <= gap:
                    segs[-1] = (segs[-1][0], x)
                else:
                    segs.append((x0, x))
            x += 1
        fr = []
        for x0, x1 in segs:
            sub = m[y0:y1, x0:x1]
            if sub.sum() < minpx:
                continue
            ys = np.nonzero(sub.any(1))[0]
            fr.append((x0, x1, y0 + ys.min(), y0 + ys.max() + 1))
        out.append(fr)
    return out


def save(grid, pal, name):
    im = Image.fromarray(grid, 'P')
    im.putpalette(pal)
    im.save(os.path.join(D, name), transparency=0)
    print('%-20s %dx%d' % (name, im.size[0], im.size[1]))


def paste(cell, part, ax, ay):
    """Pega 'part' (indices, 0 transparente) con su punto (0,0) en (ax, ay)."""
    h, w = part.shape
    ch, cw = cell.shape
    assert 0 <= ax and ax + w <= cw and 0 <= ay and ay + h <= ch, (ax, ay, w, h, cw, ch)
    dst = cell[ay:ay + h, ax:ax + w]
    dst[part != 0] = part[part != 0]


def tora():
    src = Image.open(os.path.join(D, 'new_tora_spritesheet.png'))
    a = np.array(src)
    rows = segment(a, ygap=2)      # (03/11) hoja nueva: entre filas hay solo 3-4 px
    assert [len(r) for r in rows] == [4, 2, 2, 1, 3], [len(r) for r in rows]
    CW, CH, AX = 104, 104, 52
    grid = np.zeros((CH * len(rows), CW * 4), np.uint8)
    for r, row in enumerate(rows):
        for c, (x0, x1, y0, y1) in enumerate(row):
            part = a[y0:y1, x0:x1]
            h = y1 - y0
            band = (part[int(h * 0.35):int(h * 0.65)] != 0)
            xs = np.nonzero(band)[1]
            ax = int(np.median(xs)) if len(xs) else (x1 - x0) // 2
            cell = grid[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW]
            paste(cell, part, AX - ax, CH - h)
    # (19/12) Fila 5, cuadro 0: Tora AGACHADO (sale por la puerta de la perforadora, que es mas baja que el). Arte del artista
    # (tora_duck_src.png, RGBA con los colores de la paleta de la hoja): pies en la fila de abajo, el mismo corrimiento en X que
    # el cuadro 0 de la caminata (pies de x 25..73 -> 27..74, +18).
    duck = np.array(Image.open(os.path.join(D, 'tora_duck_src.png')).convert('RGBA')).astype(int)
    pal = np.array(src.getpalette()[:48]).reshape(16, 3)
    row = np.zeros((CH, CW * 4), np.uint8)
    for y, x in zip(*np.nonzero(duck[..., 3] > 0)):
        d = ((pal[1:] - duck[y, x, :3]) ** 2).sum(1)
        assert d.min() == 0, 'color fuera de la paleta en tora_duck_src.png'
        row[y + 16, x + 18] = d.argmin() + 1
    grid = np.vstack([grid, row])
    save(grid, src.getpalette()[:48], 'snow_tora.png')


def soft_shadow(W, H, rx, ry, ink=(2, 3, 4)):
    k0, k1, k2 = ink            # oscuro, medio, claro
    sh = np.zeros((H, W), np.uint8)
    cx, cy = (W - 1) / 2.0, (H - 1) / 2.0
    for y in range(H):
        for x in range(W):
            d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
            if d < 0.45:
                sh[y, x] = k0
            elif d < 0.72:
                sh[y, x] = k1 if (d > 0.6 and (x + y) & 1) else k0 if d < 0.6 else k1
            elif d < 0.92:
                sh[y, x] = k2 if (d > 0.84 and (x + y) & 1) else k1
            elif d < 1.0:
                sh[y, x] = k2
            elif d < 1.15 and (x + y) & 1:
                sh[y, x] = k2
    return sh


# (03/11) new_ice_ball.png: 4 cuadros y la sombra, en columnas fijas (la esquirla chica de
# la derecha del cuadro 2 queda a 4 px y la sombra a 4 px de las esquirlas: no se
# pueden separar por huecos). Cada cuadro se recorta a su caja y se centra en la celda.
ICE_COLS = [(0, 72), (72, 137), (137, 234), (234, 325)]
ICE_SHADOW_COLS = (325, 387)


def trim(a, x0, x1):
    sub = a[:, x0:x1]
    ys = np.nonzero(sub.any(1))[0]
    xs = np.nonzero(sub.any(0))[0]
    return sub[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def iceball():
    src = Image.open(os.path.join(D, 'new_ice_ball.png'))
    a = np.array(src)
    CW, CH = 96, 64
    grid = np.zeros((CH, CW * len(ICE_COLS)), np.uint8)
    for c, (x0, x1) in enumerate(ICE_COLS):
        part = trim(a, x0, x1)
        h, w = part.shape
        paste(grid[:, c * CW:(c + 1) * CW], part, (CW - w) // 2, (CH - h) // 2)
    pal = src.getpalette()[:48]
    save(grid, pal, 'snow_iceball.png')
    # La sombra es la del artista (56x17, un solo color): se centra en una celda de 56x24.
    sh = trim(a, *ICE_SHADOW_COLS)
    cell = np.zeros((24, 56), np.uint8)
    paste(cell, sh, (56 - sh.shape[1]) // 2, (24 - sh.shape[0]) // 2)
    save(cell, pal, 'snow_iceshadow.png')


def disco():
    # (23/10) El disco va en PAL0 (la del fondo, pal_snow), no en la del jefe:
    # con PAL3 parpadeaba junto con Tora cuando le queda poca vida. Sus
    # colores (grises, blanco y celeste) se pasan al color mas cercano de
    # pal_snow (bg_snow_md.png).
    src = Image.open(os.path.join(D, 'DISCO.png'))
    a = np.array(src)
    rows = segment(a, y_from=12)       # la fila 0-8 es la muestra de colores
    assert [len(r) for r in rows] == [3, 3], [len(r) for r in rows]
    bgp = Image.open(os.path.join(D, 'bg_snow_md.png')).getpalette()[:48]
    sp = src.getpalette()[:48]
    def near(i):
        if i == 0:
            return 0
        c = sp[i * 3:i * 3 + 3]
        return min(range(1, 16), key=lambda k: sum((c[j] - bgp[k * 3 + j]) ** 2 for j in range(3)))
    lut = np.array([near(i) for i in range(256 if a.max() > 15 else 16)], np.uint8)
    grid = np.zeros((64, 64 * 3), np.uint8)
    for c, (x0, x1, y0, y1) in enumerate(rows[0]):
        part = lut[a[y0:y1, x0:x1]]
        h, w = part.shape
        paste(grid[:, c * 64:(c + 1) * 64], part, (64 - w) // 2, 64 - h)
    save(grid, bgp, 'snow_disco.png')
    # Sombra: la misma elipse suave que la de las esferas (grises 46/91/163 de
    # pal_snow = indices 3, 4, 5).
    save(soft_shadow(56, 16, 26.5, 6.5, ink=(3, 4, 5)), bgp, 'snow_disco_sh.png')


if __name__ == '__main__':
    tora()
    iceball()
    # (12/12) Las sombras de Tora (horneada en la hoja) y de las esferas (snow_iceshadow) en negro con tramado completo.
    import gen_tora_shadow
    gen_tora_shadow.main()
    # (11/12) El disco (arte nuevo del artista, 56x48) y su sombra los genera tools/gen_snow_drill.py: este disco() viejo (64x64)
    # pisaria snow_disco.png con el formato anterior.
    # disco()

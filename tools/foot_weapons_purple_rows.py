# -*- coding: utf-8 -*-
"""
foot_weapons_purple_rows.py (09/11) -- a los demas foot soldiers les agrega, copiadas del foot soldier PURPLE
(foot_soldier_purple_13x13.png, celdas de 104x104 con los pies en (52, 96)) y pasadas a sus colores:
  * salto del escalon (purple fila 18, 4 cuadros)           -> ledge
  * contra la pared (fila 22, 2 cuadros)                    -> wall
  * baja por la pared + cae boca abajo y explota (fila 23, 9 cuadros: 0-1 baja, 2-8 explosion) -> slide
Tipos: martillo (arcade naranja / mega morado), lanza (morada), yellow (amarillo), gun y fan (naranja) y naranja
(solo la caida boca abajo: ya tenia pared y salto) y cuchillo (blanco).
Los sheets comparten la paleta del purple, salvo el blanco/cuchillo (otra paleta): el traje (indices 1, 2, 3) se pasa a la
gama de cada uno (LUT) y el resto de los indices se copia tal cual; en el cuchillo, al color mas cercano de su paleta
(las del blanco de espada). La mega del cuchillo es el recoloreo `whites` de gen_foot_mega_recolor.py aplicado a las filas nuevas.
Sin armas (en el arcade las sueltan).

Los cuadros del purple llegan 90 px sobre los pies y hasta 47 px a cada lado: las celdas pasan a 104 de alto con los
pies en 96 y, el cuchillo y el fan, a 96 de ancho (pies en 48). Las filas viejas se conservan (corridas, y
centradas si la celda se ensancha). Los sheets de gun y fan tenian 8 columnas y la caida boca abajo lleva 9 cuadros:
pasan a 9 columnas. Cambian enemies.res y ENEMY_SPRITE_* / ENEMY_FOOT_OFFSET_* de enemy.h.

Filas nuevas (ver enemy.h): martillo 7, 8, 9; lanza 8, 9, 10; cuchillo 10, 11, 12; yellow 15, 16, 17; gun y fan 9, 10, 11;
naranja 18 = baja por la pared (sus 2 cuadros de siempre) + explosion boca abajo.

IDEMPOTENTE: acepta la hoja vieja o la ya ampliada. Si se regenera una hoja con su generador
(gen_foot_weapons_md.py, gen_foot_orange_md.py...), correr esto DESPUES. La hoja MEGA del martillo y la del cuchillo son
recoloreos de la del arcade (gen_foot_mega_recolor.py): aca se les agregan las mismas filas sin recolorear.
Uso: python3 tools/foot_weapons_purple_rows.py
"""
from pathlib import Path
import numpy as np
from PIL import Image
S = Path(__file__).resolve().parent.parent / 'res/sprites'
NEW_H, NEW_FY = 104, 96
ORANGE = {1: 10, 2: 9, 3: 7}          # traje del purple (1, 2, 3) -> gama del naranja (arcade: martillo, gun, fan, naranja)
YELLOW = {1: 8, 2: 7, 3: 6}           # -> gama del amarillo
# fuente: (archivo, ancho de celda, alto, pies x, pies y, {fila nueva: (fila de la fuente, cuadros)})
PURPLE = ('soldiers/foot_soldier_purple_13x13.png', 104, 104, 52, 96, {'ledge': (18, 4), 'wall': (22, 2), 'slide': (23, 9)})


def nearest_lut(target_name, cmap):
    """Indice del purple -> indice de la paleta de 'target_name' (traje por cmap, el resto al color mas cercano)."""
    p = np.array(Image.open(S / PURPLE[0]).getpalette()[:48]).reshape(16, 3)
    t = np.array(Image.open(S / target_name).getpalette()[:48]).reshape(16, 3)
    lut = {}
    for i in range(1, 16):
        lut[i] = cmap[i] if i in cmap else 1 + int(np.argmin(((t[1:] - p[i]) ** 2).sum(1)))
    return lut


def whites(a):
    """El recoloreo de la mega del blanco/cuchillo (gen_foot_mega_recolor.py): borde 11 -> 12, 12 -> 13, 13 -> 14."""
    b = a.copy(); w = (a == 11)
    pad = np.pad(w, 1, constant_values=False)
    inner = pad[:-2, 1:-1] & pad[2:, 1:-1] & pad[1:-1, :-2] & pad[1:-1, 2:]
    b[w & ~inner] = 12; b[a == 12] = 13; b[a == 13] = 14
    return b


# mismo mapeo que uso Gustavo al pasar las filas del purple al blanco de espada (comparado pixel a pixel, mismas siluetas):
# trajes 1 -> 12, 2 y 3 -> 11, grises 12 -> 11, 13 -> 12, 14 -> 13; el resto, al color mas cercano.
KNIFE = nearest_lut('foot_soldier_knife_gen.png', {1: 12, 2: 11, 3: 11, 12: 11, 13: 12, 14: 13})
# hojas: (archivo, ancho viejo, alto viejo, pies y viejo, columnas, filas base, ancho nuevo, columnas nuevas, fuente, lut,
#         filas a agregar, [post: funcion que se le aplica a las filas nuevas])
SHEETS = [
    ('foot_hammer_gen.png',          112, 96, 88, 9, 7, 112, 9, PURPLE, ORANGE, ('ledge', 'wall', 'slide')),
    ('foot_hammer_mega.png',         112, 96, 88, 9, 7, 112, 9, PURPLE, None,   ('ledge', 'wall', 'slide')),
    ('foot_spear_gen.png',           144, 72, 64, 9, 8, 144, 9, PURPLE, None,   ('ledge', 'wall', 'slide')),
    ('foot_soldier_knife_gen.png',    80, 80, 72, 8, 10, 96, 9, PURPLE, KNIFE, ('ledge', 'wall', 'slide')),
    ('foot_soldier_knife_mega.png',   80, 80, 72, 8, 10, 96, 9, PURPLE, KNIFE, ('ledge', 'wall', 'slide'), whites),
    ('Foot_Soldier_Yellow_boomerang.png', 96, 96, 88, 9, 15, 96, 9, PURPLE, YELLOW, ('ledge', 'wall', 'slide')),
    ('foot_gun_gen.png',             144, 72, 64, 8, 9, 144, 9, PURPLE, ORANGE, ('ledge', 'wall', 'slide')),
    ('foot_fan_gen.png',              72, 72, 64, 8, 9, 96, 9, PURPLE, ORANGE, ('ledge', 'wall', 'slide')),
    ('Foot_Soldier_Orange_new.png',  104, 104, 96, 11, 18, 104, 11, PURPLE, ORANGE, ('slide_hybrid',)),
]


def source_cells(src, kind, lut):
    """Cuadros (lista de (ys, xs, valores) relativos a los pies) de la fila 'kind' de la fuente."""
    fn, cw, ch, fx, fy, rows = src
    a = np.array(Image.open(S / fn))
    r, n = rows[kind]
    out = []
    for c in range(n):
        cell = a[r * ch:(r + 1) * ch, c * cw:(c + 1) * cw]
        ys, xs = np.nonzero(cell)
        v = cell[ys, xs]
        if lut:
            v = np.array([lut.get(int(k), int(k)) for k in v], np.uint8)
        out.append((ys - fy, xs - fx, v))
    return out


def build(name, W0, H0, FY0, cols0, base, W1, cols1, src, lut, kinds, post=None):
    im = Image.open(S / name); a = np.array(im)
    is_old = a.shape[0] == base * H0 and a.shape[1] == cols0 * W0 and (H0 != NEW_H or W0 != W1 or cols0 != cols1)
    if is_old:                                                       # hoja vieja: pies a (W1/2, 96), mas columnas
        dx, dy = W1 // 2 - W0 // 2, NEW_FY - FY0
        assert dx >= 0 and dy >= 0
        out = np.zeros((base * NEW_H, cols1 * W1), np.uint8)
        for r in range(base):
            for c in range(cols0):
                cell = a[r * H0:(r + 1) * H0, c * W0:(c + 1) * W0]
                out[r * NEW_H + dy:r * NEW_H + dy + H0, c * W1 + dx:c * W1 + dx + W0] = cell
        a = out
    else:                                                            # ya ampliada: corta a la base
        assert a.shape[1] == cols1 * W1 and a.shape[0] >= base * NEW_H and a.shape[0] % NEW_H == 0, (name, a.shape)
        a = a[:base * NEW_H]
    new = np.zeros((len(kinds) * NEW_H, a.shape[1]), np.uint8)
    for i, kind in enumerate(kinds):
        if kind == 'slide_hybrid':                                   # naranja: sus 2 cuadros de bajada + explosion del purple
            cells = []
            for c in range(2):
                ys, xs = np.nonzero(a[17 * NEW_H:18 * NEW_H, c * W1:(c + 1) * W1])
                cells.append((ys - NEW_FY, xs - W1 // 2, a[17 * NEW_H + ys, c * W1 + xs]))
            cells += source_cells(src, 'slide', lut)[2:]
        else:
            cells = source_cells(src, kind, lut)
        assert len(cells) <= cols1, (name, kind)
        for c, (ys, xs, v) in enumerate(cells):
            ty, tx = ys + NEW_FY, xs + W1 // 2
            assert ty.min() >= 0 and ty.max() < NEW_H and tx.min() >= 0 and tx.max() < W1, (name, kind, c, ty.min(), ty.max(), tx.min(), tx.max())
            new[i * NEW_H + ty, c * W1 + tx] = v
    if post:
        new = post(new)
    out = np.vstack([a, new])
    o = Image.fromarray(out, 'P'); o.putpalette(im.getpalette())
    o.save(S / name, transparency=0, bits=4)
    print('%-34s %s -> %s  (celda %dx%d, pies (%d,%d), filas %d)' % (
        name, im.size, o.size, W1, NEW_H, W1 // 2, NEW_FY, out.shape[0] // NEW_H))


if __name__ == '__main__':
    for s in SHEETS:
        build(*s)

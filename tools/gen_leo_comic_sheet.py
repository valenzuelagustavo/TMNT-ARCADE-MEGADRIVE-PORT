#!/usr/bin/env python3
# (06/12) Hoja de Leo para el modo COMICS en el formato del juego (1040x3432, celdas de 104).
#
# El artista pinto la bandana de Leo con un indice propio: el gris oscuro de la bandana (indice 4 en la hoja
# del juego, el MISMO de las sombras y contornos de todas) pasa al indice 11 (en COMIC_LEO.act es azul; con
# la paleta vieja TUTLES es violeta). Pero su hoja (res/sprites/players/orig/leo_new_13x13_COMIC_artista.png,
# 1253x2258) tiene otra grilla y menos cuadros (103 contra 164), asi que no se puede usar directo.
#
# Aca se pasa su cambio a la hoja del juego (res/sprites/players/leo_new_13x13.png):
#   1) Cuadros que se emparejan con uno del artista (silueta casi igual, con desplazamiento de hasta 3 px): se copia
#      EXACTO donde el artista puso 11 sobre un pixel 4.
#   2) El resto (poses que su hoja no tiene): regla -> cada mancha 8-conexa de indice 4 que TOCA un pixel de
#      indice 9 (azul) pasa a 11, salvo las manchas grandes (>46 px o mas de 12x18: sombras del piso). Medida sobre los
#      cuadros emparejados: precision 0.94, recall 0.94 por pixel.
# Salida: res/sprites/players/leo_comic_13x13.png (paleta de COMIC_LEO.act, transparencia 0) y un informe.
# NO esta conectada al juego todavia (falta definir la paleta para 2 jugadores).
import os, sys
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
P = os.path.join(ROOT, 'res', 'sprites', 'players')
CELL = 104
S8 = np.ones((3, 3), int)
EXACT_MAX = 0.02    # puntaje maximo para copiar exacto

def crop(b):
    ys, xs = np.where(b != 0)
    return b[ys.min():ys.max() + 1, xs.min():xs.max() + 1], ys.min(), xs.min()

def cells(S):
    out = []
    for r in range(S.shape[0] // CELL):
        for c in range(S.shape[1] // CELL):
            blk = S[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL]
            if (blk != 0).any():
                out.append((r, c, blk))
    return out

def rule(cg):
    out = cg.copy()
    lab, n = ndi.label(cg == 4, structure=S8)
    for i in range(1, n + 1):
        comp = lab == i
        ys, xs = np.where(comp)
        # las manchas de bandana/rodilleras del artista miden como mucho 9x16 y 45 px: las mas grandes o muy
        # chatas (sombras del piso que rozan un pixel azul) NO se tocan
        if comp.sum() > 46 or ys.max() - ys.min() + 1 > 12 or xs.max() - xs.min() + 1 > 18:
            continue
        if ((cg == 9) & ndi.binary_dilation(comp, structure=S8)).any():
            out[comp] = 11
    return out

def best_match(cg, acr):
    best = None
    for ar, ac, cb, cn in acr:
        if abs(cn.shape[0] - cg.shape[0]) > 3 or abs(cn.shape[1] - cg.shape[1]) > 3:
            continue
        for dy in range(-3, 4):
            for dx in range(-3, 4):
                y0 = max(0, dy); x0 = max(0, dx)
                y1 = min(cg.shape[0], cn.shape[0] + dy); x1 = min(cg.shape[1], cn.shape[1] + dx)
                if y1 - y0 < 10 or x1 - x0 < 10:
                    continue
                gs = cg[y0:y1, x0:x1]; ns = cn[y0 - dy:y1 - dy, x0 - dx:x1 - dx]
                tot = max((gs != 0).sum(), (ns != 0).sum())
                diff = (gs != ns).sum() + abs(int((cg != 0).sum()) - int((cn != 0).sum()))
                score = diff / tot
                if best is None or score < best[0]:
                    best = (score, cb, dy, dx)
    return best

def main():
    G = np.array(Image.open(os.path.join(P, 'leo_new_13x13.png')))
    A = np.array(Image.open(os.path.join(P, 'orig', 'leo_new_13x13_COMIC_artista.png')))
    pal = Image.open(os.path.join(P, 'orig', 'leo_new_13x13_COMIC_artista.png')).getpalette()
    acr = []
    for r, c, b in cells(A):
        cb, _, _ = crop(b)
        acr.append((r, c, cb, np.where(cb == 11, 4, cb)))
    D = G.copy()
    n_exact = n_rule = 0
    px_exact = px_rule = 0
    rule_cells = []
    for r, c, b in cells(G):
        cg, gy, gx = crop(b)
        bm = best_match(cg, acr)
        new = cg.copy()
        if bm and bm[0] <= EXACT_MAX:
            _, cb, dy, dx = bm
            for y in range(cg.shape[0]):
                for x in range(cg.shape[1]):
                    yy, xx = y - dy, x - dx
                    if cg[y, x] == 4 and 0 <= yy < cb.shape[0] and 0 <= xx < cb.shape[1] and cb[yy, xx] == 11:
                        new[y, x] = 11
            n_exact += 1; px_exact += int((new == 11).sum())
        else:
            new = rule(cg)
            n_rule += 1; px_rule += int((new == 11).sum()); rule_cells.append((r, c))
        D[r * CELL + gy:r * CELL + gy + cg.shape[0], c * CELL + gx:c * CELL + gx + cg.shape[1]] = new
    im = Image.fromarray(D, 'P')
    im.putpalette(pal)
    im.save(os.path.join(P, 'leo_comic_13x13.png'), transparency=0)
    print('cuadros con contenido:', n_exact + n_rule)
    print('  copiados exactos del artista:', n_exact, '(%d px en 11)' % px_exact)
    print('  por regla (aproximados):', n_rule, '(%d px en 11)' % px_rule)
    print('filas/cols aproximadas:', rule_cells[:60])

if __name__ == '__main__':
    main()

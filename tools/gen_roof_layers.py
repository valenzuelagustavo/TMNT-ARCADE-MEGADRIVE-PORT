# -*- coding: utf-8 -*-
"""
gen_roof_layers.py (10/11) - fondos DE DOS CAPAS de la cinematica de April (escenas A y C)

Entrada (arte del artista, res/images/roof_april_scene/genesis/, paletas mejoradas):
  Escena A   tela 2_1.png  capa de ATRAS  (575x224: fondo 320x224 con barras negras + 3 cuadros del humo)
             tela 2_2.png  capa de ADELANTE (575x239: 15 filas de muestras arriba + lo mismo + 3 cuadros del fuego)
  Escena C   ...TELA STAGE 2_PARTE 2.png  capa de ATRAS  (la azotea, 320x224, + 7 cuadros)
             ...TELA STAGE 2_PARTE 1.png  capa de ADELANTE (humo y fuego, 224x224, + 7 cuadros)
Cada capa trae SU paleta (15 colores + el 0 transparente); las dos capas de una escena son
complementarias (donde una es transparente la otra no) y juntas pasan los 16 colores de un plano:
van en DOS planos (atras = BG_B con PAL0, adelante = BG_A con PAL2).

Salida (genesis/):
  roof_a_back.png  roof_a_front.png   256x224, indexados, paleta de cada capa, indice 0 = transparente
  roof_c_back.png  roof_c_front.png   320x224 y 224x224
  roof_a_back_anim.png ...            tiras de 8 px de ancho: cuadro k = N celdas de 8x8 apiladas
                                      (las celdas que CAMBIAN entre cuadros; en el fondo van en blanco)
  src/roof_cells.h                    coordenadas (x,y en tiles) de esas celdas, por capa
La entrada 0 de cada paleta se fuerza a NEGRO (es el color de backdrop del VDP: el wipe y los cortes
se ven sobre negro; el indice 0 de los planos es transparente, no usa ese color).

Uso: python3 tools/gen_roof_layers.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
G = os.path.join(ROOT, 'res', 'images', 'roof_april_scene', 'genesis')
CELLS_H = os.path.join(ROOT, 'src', 'roof_cells.h')


def load(name):
    im = Image.open(os.path.join(G, name))
    assert im.mode == 'P', name
    pal = im.getpalette()[:48]
    pal = pal + [0] * (48 - len(pal))
    return np.array(im), pal


def save(arr, pal, name):
    im = Image.fromarray(arr.astype(np.uint8), 'P')
    p = list(pal)
    p[0:3] = [0, 0, 0]
    im.putpalette(p)
    im.save(os.path.join(G, name))


def cells_of(a):
    h, w = a.shape
    return a.reshape(h // 8, 8, w // 8, 8).swapaxes(1, 2)        # (rows, cols, 8, 8)


def build(name, layers_k, nframes, hdr):
    """layers_k: lista de arrays HxW (la capa entera con el cuadro k puesto). Escribe
    el fondo (sin las celdas que cambian) y la tira de cuadros."""
    T = np.stack([cells_of(a) for a in layers_k])                  # (K, rows, cols, 8, 8)
    rows, cols = T.shape[1], T.shape[2]
    var = [(r, c) for r in range(rows) for c in range(cols)
           if (T[:, r, c] != T[0, r, c]).any()]
    static = layers_k[0].copy()
    for (r, c) in var:
        static[r * 8:r * 8 + 8, c * 8:c * 8 + 8] = 0
    strip = np.zeros((nframes * max(len(var), 1) * 8, 8), np.uint8)
    for k in range(nframes):
        for i, (r, c) in enumerate(var):
            y0 = (k * len(var) + i) * 8
            strip[y0:y0 + 8] = T[k, r, c]
    hdr.append('#define %s_N %d' % (name.upper(), len(var)))
    hdr.append('static const u8 %s_cells[%d] = {' % (name, max(2 * len(var), 2)))
    xs = []
    for (r, c) in var:
        xs.append('%d,%d' % (c, r))
    hdr.append('    ' + ', '.join(xs) + (' ' if xs else '0,0'))
    hdr.append('};')
    return static, strip


def main():
    hdr = ['// roof_cells.h - GENERADO por tools/gen_roof_layers.py (no editar a mano)',
           '// Celdas (x,y en tiles del plano) que se animan en cada capa de la cinematica de April.',
           '#ifndef _ROOF_CELLS_H_', '#define _ROOF_CELLS_H_', '']

    # ------------------------------------------------------------------ ESCENA A
    A1, pa1 = load('tela 2_1.png')            # atras
    A2, pa2 = load('tela 2_2.png')            # adelante
    assert A1.shape == (224, 575) and A2.shape == (239, 575)
    L1 = A1[0:224, 32:288].copy()
    L2 = A2[15:239, 32:288].copy()
    assert not ((L1 != 0) & (L2 != 0)).any() and ((L1 != 0) | (L2 != 0)).all(), 'capas A no complementarias'
    BX, BY, BW, BH = 187, 0, 69, 153          # caja de los cuadros dentro del fondo de 256x224
    def frames_a(A, r0):
        return [A[r0:r0 + BH, 352 + 77 * k:352 + 77 * k + BW] for k in range(3)]
    F1, F2 = frames_a(A1, 36), frames_a(A2, 51)
    # el fondo trae el cuadro 1 horneado dentro de la caja (verificacion de la alineacion)
    assert (L1[BY:BY + BH, BX:BX + BW] == F1[1]).all() and (L2[BY:BY + BH, BX:BX + BW] == F2[1]).all(), 'caja A mal alineada'
    for F in (F1, F2):
        pass
    def layer_k(L, F, k):
        a = L.copy(); a[BY:BY + BH, BX:BX + BW] = F[k]; return a
    for k in range(3):                         # y en cada cuadro las dos capas siguen siendo complementarias
        a, b = layer_k(L1, F1, k), layer_k(L2, F2, k)
        assert not ((a != 0) & (b != 0)).any() and ((a != 0) | (b != 0)).all(), 'cuadro %d de A' % k
    s, st = build('roof_a_back', [layer_k(L1, F1, k) for k in range(3)], 3, hdr)
    save(s, pa1, 'roof_a_back.png'); save(st, pa1, 'roof_a_back_anim.png')
    s, st = build('roof_a_front', [layer_k(L2, F2, k) for k in range(3)], 3, hdr)
    save(s, pa2, 'roof_a_front.png'); save(st, pa2, 'roof_a_front_anim.png')

    # ------------------------------------------------------------------ ESCENA C
    P1, pc1 = load('Arcade - Teenage Mutant Ninja Turtles - TELA STAGE 2_PARTE 1.png')   # adelante
    P2, pc2 = load('Arcade - Teenage Mutant Ninja Turtles - TELA STAGE 2_PARTE 2.png')   # atras
    s1 = P1[20:244, 515:739]                  # 224x224
    s2 = P2[20:244, 515:835]                  # 224x320
    assert not ((s1 != 0) & (s2[:, :224] != 0)).any()
    FW = 158
    def frames_c(P, r0):
        return [P[r0:r0 + 224, 13 + 166 * k:13 + 166 * k + FW] for k in range(7)]
    G1, G2 = frames_c(P1, 256), frames_c(P2, 256)         # P2: las filas de cuadro arrancan 8 mas abajo que 248
    for k in range(7):
        a = np.zeros((224, 224), np.uint8); a[:, :FW] = G1[k]; a[:, FW:] = s1[:, FW:]
        b = np.zeros((224, 320), np.uint8); b[:, :FW] = G2[k]; b[:, FW:] = s2[:, FW:]
        assert not ((a != 0) & (b[:, :224] != 0)).any() and ((a != 0) | (b[:, :224] != 0)).all(), 'cuadro %d de C' % k
    def layer_c(s, G_, k):
        a = s.copy(); a[:, :FW] = G_[k]; return a
    s, st = build('roof_c_back', [layer_c(s2, G2, k) for k in range(7)], 7, hdr)
    save(s, pc2, 'roof_c_back.png'); save(st, pc2, 'roof_c_back_anim.png')
    s, st = build('roof_c_front', [layer_c(s1, G1, k) for k in range(7)], 7, hdr)
    save(s, pc1, 'roof_c_front.png'); save(st, pc1, 'roof_c_front_anim.png')

    hdr += ['', '#endif', '']
    with open(CELLS_H, 'w', newline='\n') as f:
        f.write('\n'.join(hdr))
    print('listo: roof_a_*, roof_c_* y src/roof_cells.h')
    print('\n'.join(l for l in hdr if l.startswith('#define ROOF')))


if __name__ == '__main__':
    main()

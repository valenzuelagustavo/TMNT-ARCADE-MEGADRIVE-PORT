#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_cut_kiss.py (30/10) - cutscene "April besa a la tortuga" despues del garage (SCENE_CUT_KISS)
================================================================================================
Fuentes (res/images/lvl_4_garage/1500_1523/): 24 cuadros de 320x224 en dos capas
  1500_1523_TURTLES_NN.png  la tortuga (Leo) sobre fondo salmon, con la silueta negra (indice 15)
                            de donde va April, el globo (cuadros 5..10) y los corazones
  1500_1523_APRIL_NN.png    April (indice 0 = transparente)
Las dos capas son planos de 40x28 tiles: TURTLES en BG_B (PAL0, indices de color sin tocar: la
BANDANA y las munequeras de Leo son los indices 10 (claro) y 11 (oscuro) y el codigo los repinta
segun la tortuga que juega) y APRIL en BG_A (PAL1). El globo NO va en el plano: sale como sprite
(PAL2, una copia de la paleta de la tortuga) para que no cambie de color con la bandana; son los
pixeles que el cuadro 5 tiene de mas respecto del 1 ("I owe you one", azul con borde violeta: el
globo de esta escena en el arcade) y se pone donde esta en los cuadros.

Salidas (res/images/lvl_4_garage/kiss/):
  kiss_tiles.bin    tiles unicos (4bpp) de las dos capas y todos los cuadros; el 0 es vacio
  kiss_map.bin      mapa inicial (cuadro 1): BG_B (40x28 u16) y BG_A (40x28 u16); cada u16 =
                    (paleta << 13) | indice local de tile (el codigo le suma el tile base)
  kiss_delta.bin    para los cuadros 2..24, en orden: n tandas, n x (desplazamiento = fila * 64 + columna en el
                    plano de 64 de ancho, largo, largo x entrada u16) para BG_B y despues lo mismo para BG_A
                    (solo lo que cambia respecto del cuadro anterior; una tanda = entradas contiguas de una fila)
  kiss_pal_t.png / kiss_pal_a.png   paletas de 16 (PAL0 = tortuga, PAL1 = April)
  kiss_bubble.png   globo 64x32 con la paleta de la tortuga (PAL2)
  src/cut_kiss.h    constantes (generado)

(22/11) TORTUGAS DE ATRAS (2 y 4 jugadores): res/images/lvl_4_garage/kiss/player_2.png / player_3.png /
player_4.png (Mike, Don y Raph del arcade, ya recortadas por lo que les tapan Leo y April en el cuadro 1) salen
como SPRITES de prioridad baja detras de los dos planos:
  - los planos pasan a prioridad ALTA (bit 15 de cada entrada del mapa) y el fondo salmon de la capa de Leo pasa
    al indice 0 (transparente; el backdrop es PAL0[0] = salmon): las tortugas se ven por el fondo y Leo / April
    las tapan siempre (en los 24 cuadros Leo solo tapa MAS que en el cuadro 1: no quedan huecos);
  - kiss_back2/3/4.png: las 3 pasadas a la paleta del juego (verdes y amarillos de Leo) con la bandana y las
    munequeras/rodilleras como RAMPA de 3 tonos (claro, medio, oscuro) que el codigo repinta con la tortuga del
    jugador que corresponde: Mike y Don comparten PAL3 (ranuras 10-12 y 13-15), Raph va en PAL2 (ranuras 12-14;
    en PAL2 tambien esta el globo, indices 5/10/11, que no cambian);
  - posiciones medidas sobre la captura del arcade de 4 jugadores (calzan al pixel; la captura esta corrida 6 px
    a la derecha respecto de los cuadros 1500_1523).

Uso (desde la raiz del proyecto):  python tools/gen_cut_kiss.py
"""
import os
import struct
import numpy as np
from PIL import Image

SRC = 'res/images/lvl_4_garage/1500_1523/1500_1523_%s_%02d.png'
OUT = 'res/images/lvl_4_garage/kiss/'
NF = 24
TW, TH = 40, 28
BUB_FIRST, BUB_LAST = 4, 9            # indices de cuadro (0-based) con el globo en el arcade


def load(kind, i):
    im = Image.open(SRC % (kind, i))
    assert im.mode == 'P' and im.size == (320, 224)
    return np.array(im), im.getpalette()[:48]


# --- (22/11) tortugas de atras ---------------------------------------------------------------------------
# RGB de la fuente -> indice de la paleta fija (1..9 = negro + los indices 2..9 de kiss_pal_t: los verdes, el
# amarillo y el ocre del caparazon, el verde oliva de las lineas, el blanco y el gris)
BACK_FIXED = {
    (0, 0, 0): 1, (99, 90, 0): 7, (0, 115, 0): 2, (0, 156, 0): 3, (0, 189, 99): 4,
    (165, 148, 0): 6, (214, 198, 0): 5, (132, 132, 132): 9, (181, 189, 189): 9, (255, 255, 255): 8,
    (148, 107, 99): 9, (214, 156, 148): 9,      # el cinturon: no hay lugar para un marron, queda gris
    (255, 123, 123): 8,                         # 2 pixeles sueltos de Don
}
# rampas de la fuente (claro, medio, oscuro): bandana + munequeras + rodilleras
BACK_RAMP = {
    2: [(239, 231, 0), (198, 173, 0), (140, 115, 74)],      # Mike
    3: [(255, 0, 255), (214, 0, 173), (148, 0, 123)],       # Don
    4: [(255, 0, 0), (189, 0, 0), (148, 90, 0)],            # Raph
}
# posicion (en los cuadros 1500_1523), PAL y ranura del tono claro; los 3 tonos van seguidos
BACK_INFO = {2: (46, 62, 10, 3), 3: (74, 88, 13, 3), 4: (104, 59, 12, 2)}
# colores por defecto de la rampa (claro, oscuro) para la paleta del PNG y la vista previa: Mike, Don, Raph
BACK_DEF = {2: ((0xFF, 0x57, 0x00), (0xCC, 0x3C, 0x00)), 3: ((0x91, 0x24, 0xDA), (0x48, 0x00, 0x91)),
            4: ((0xCE, 0x00, 0x00), (0x92, 0x00, 0x00))}
BACK_PREVIEW_PAL = None


def build_backs(palT):
    """Pasa player_2/3/4.png a kiss_back2/3/4.png (indexadas, ancho y alto multiplos de 8, indice 0 transparente) y
    arma kiss_pal_b3.png (Mike + Don) y kiss_pal_b2.png (Raph + globo)."""
    global BACK_PREVIEW_PAL
    pt = np.array(palT).reshape(16, 3)
    pals = {3: [(0, 0, 0)] * 16, 2: [(0, 0, 0)] * 16}
    for k in pals:
        pals[k] = [(0, 0, 0), (0, 0, 0)] + [tuple(int(c) for c in pt[i]) for i in range(2, 10)] + [(0, 0, 0)] * 6
    pals[2][10] = tuple(int(c) for c in pt[10])         # el globo (PAL2): azul y violeta de Leo, sin repintar
    pals[2][11] = tuple(int(c) for c in pt[11])
    outs = []
    for n, (ox, oy, slot, palk) in sorted(BACK_INFO.items()):
        im = Image.open(OUT + 'player_%d.png' % n)
        a = np.array(im)
        p = np.array(im.getpalette()).reshape(-1, 3)
        h, w = a.shape
        H, W = (h + 7) // 8 * 8, (w + 7) // 8 * 8
        out = np.zeros((H, W), np.uint8)
        for y in range(h):
            for x in range(w):
                v = int(a[y, x])
                if v == 0:
                    continue
                c = tuple(int(t) for t in p[v])
                if c in BACK_RAMP[n]:
                    out[y, x] = slot + BACK_RAMP[n].index(c)
                else:
                    assert c in BACK_FIXED, ('color sin mapear', n, c)
                    out[y, x] = BACK_FIXED[c]
        L, Dk = BACK_DEF[n]
        M = tuple((u + v) // 2 for u, v in zip(L, Dk))
        for j, c in enumerate((L, M, Dk)):
            pals[palk][slot + j] = c
        # (los pixeles de la rampa de otra tortuga de la misma paleta: sus ranuras no se pisan)
        outs.append((n, out, palk))
    BACK_PREVIEW_PAL = None
    # vista previa: paleta combinada PAL3 (Mike + Don; Raph se pinta con la suya)
    prev = []
    for n, out, palk in outs:
        img = Image.fromarray(out, 'P')
        img.putpalette(sum((list(c) for c in pals[palk]), []) + [0] * (768 - 48))
        img.save(OUT + 'kiss_back%d.png' % n, transparency=0)
        ox, oy = BACK_INFO[n][0], BACK_INFO[n][1]
        prev.append((ox, oy, out, palk))
    for k, c in ((3, 'kiss_pal_b3.png'), (2, 'kiss_pal_b2.png')):
        im = Image.new('P', (16, 1))
        im.putpalette(sum((list(x) for x in pals[k]), []) + [0] * (768 - 48))
        im.putdata(list(range(16)))
        im.save(OUT + c)
    # la vista previa pinta cada tortuga con su paleta: se arma un indice "global" (paleta * 16 + indice)
    glob = np.array([c for k in (0, 1, 2, 3) for c in (pals[k] if k in pals else [(0, 0, 0)] * 16)], np.uint8)
    BACK_PREVIEW_PAL = glob
    res = []
    for ox, oy, out, palk in prev:
        res.append((ox, oy, np.where(out != 0, out.astype(np.int32) + 16 * palk, 0)))
    print('tortugas de atras:', [(n, o.shape) for n, o, _ in outs])
    return res


def main():
    os.makedirs(OUT, exist_ok=True)
    T, A = [], []
    palT = palA = None
    for i in range(1, NF + 1):
        t, pt = load('TURTLES', i)
        a, pa = load('APRIL', i)
        palT = palT or pt
        palA = palA or pa
        assert pt == palT and pa == palA
        T.append(t.copy())
        A.append(a.copy())

    # Globo del cuadro 5..10: se ubica y se quita de la capa (debajo esta lo del cuadro 1)
    d = (T[BUB_FIRST] != T[0])
    ys, xs = np.where(d)
    bx, by = int(xs.min()), int(ys.min())
    print('globo en los cuadros: caja', (bx, by, int(xs.max()), int(ys.max())))
    for i in range(BUB_FIRST, BUB_LAST + 1):
        dd = (T[i] != T[0])
        yy, xx = np.where(dd)
        fuera = ((xx < bx) | (xx > bx + 63) | (yy < by) | (yy > by + 31)).sum()
        assert fuera <= 2, (i, fuera)           # (el cuadro 6 trae un pixel suelto en x = 0)
        T[i] = T[0].copy()                      # (un pixel suelto del cuadro 6 tambien se va)
    # En los cuadros con globo la capa de April tiene un hueco (708 px de pelo y cara que el globo
    # tapaba en la captura): se rellena con el cuadro 1 (con el globo como sprite se ve el borde).
    for i in range(BUB_FIRST, BUB_LAST + 1):
        hole = (A[i] == 0) & (A[0] != 0)
        print('cuadro', i + 1, 'hueco de April rellenado:', int(hole.sum()), 'px')
        A[i][hole] = A[0][hole]
    # Ruido: un pixel en (256,112) de la capa de April cambia entre cuadros iguales
    for i in range(NF):
        A[i][112, 256] = A[0][112, 256]

    # (22/11) El fondo salmon (indice 1) de la capa de Leo pasa al indice 0 (transparente): el backdrop es PAL0[0]
    # = salmon y por ahi se ven las tortugas de atras (sprites). T0orig: el cuadro 1 original, para el globo.
    T0orig = T[0].copy()
    for i in range(NF):
        T[i] = np.where(T[i] == 1, 0, T[i]).astype(np.uint8)

    # --- tiles unicos ---
    tiles = [np.zeros((8, 8), np.uint8)]
    index = {tiles[0].tobytes(): 0}

    def tid(t):
        k = t.tobytes()
        if k not in index:
            index[k] = len(tiles)
            tiles.append(t.copy())
        return index[k]

    def tmap(img, pal):
        m = np.zeros((TH, TW), np.uint16)
        for ty in range(TH):
            for tx in range(TW):
                m[ty, tx] = 0x8000 | (pal << 13) | tid(img[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])   # (22/11) prioridad alta
        return m

    MT = [tmap(T[i], 0) for i in range(NF)]
    MA = [tmap(A[i], 1) for i in range(NF)]
    n = len(tiles)
    assert n < 2048
    print('tiles unicos:', n)

    with open(OUT + 'kiss_tiles.bin', 'wb') as f:
        for t in tiles:
            for row in t:
                for x in range(0, 8, 2):
                    f.write(bytes([(int(row[x]) << 4) | int(row[x + 1])]))
    with open(OUT + 'kiss_map.bin', 'wb') as f:
        f.write(MT[0].astype('>u2').tobytes())
        f.write(MA[0].astype('>u2').tobytes())
    dsz = 0
    with open(OUT + 'kiss_delta.bin', 'wb') as f:
        for i in range(1, NF):
            for L in (MT, MA):
                ch = [int(q) for q in np.flatnonzero((L[i] != L[i - 1]).ravel())]
                # (30/11) tandas de entradas contiguas de una misma fila: (desplazamiento en el plano de 64 de
                # ancho = fila * 64 + columna, largo, largo x entrada). El codigo escribe cada tanda con un solo
                # cambio de direccion del VDP y sin divisiones (antes: 1 division + 1 direccion por entrada).
                runs = []
                for q in ch:
                    if runs and q == runs[-1][1] + runs[-1][2] and q % TW != 0:
                        runs[-1][2] += 1
                    else:
                        runs.append([q, q, 1])
                f.write(struct.pack('>H', len(runs)))
                dsz += 2
                for _, q0, ln in runs:
                    f.write(struct.pack('>HH', (q0 // TW) * 64 + (q0 % TW), ln))
                    dsz += 4
                    for q in range(q0, q0 + ln):
                        f.write(struct.pack('>H', int(L[i].ravel()[q])))
                        dsz += 2
    print('delta bytes', dsz)

    # --- verificacion: reconstruir cada cuadro desde tiles + mapas + deltas ---
    raw = open(OUT + 'kiss_tiles.bin', 'rb').read()
    def tile_px(k):
        b = raw[k * 32:(k + 1) * 32]
        px = np.zeros((8, 8), np.uint8)
        for r in range(8):
            for c in range(4):
                v = b[r * 4 + c]
                px[r, c * 2] = v >> 4
                px[r, c * 2 + 1] = v & 15
        return px
    def render(m):
        out = np.zeros((224, 320), np.uint8)
        for ty in range(TH):
            for tx in range(TW):
                out[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] = tile_px(int(m[ty, tx]) & 0x1FFF)
        return out
    bm = open(OUT + 'kiss_map.bin', 'rb').read()
    cT = np.frombuffer(bm[:2240], '>u2').astype(np.uint16).copy()
    cA = np.frombuffer(bm[2240:], '>u2').astype(np.uint16).copy()
    dl = open(OUT + 'kiss_delta.bin', 'rb').read()
    off = 0
    for i in range(NF):
        if i > 0:
            for cur in (cT, cA):
                cnt = struct.unpack_from('>H', dl, off)[0]
                off += 2
                for _ in range(cnt):
                    o, ln = struct.unpack_from('>HH', dl, off)
                    off += 4
                    p = (o // 64) * TW + (o % 64)
                    assert o % 64 + ln <= TW
                    for k in range(ln):
                        cur[p + k] = struct.unpack_from('>H', dl, off)[0]
                        off += 2
        assert (render(cT.reshape(TH, TW)) == T[i]).all(), ('T', i)
        assert (render(cA.reshape(TH, TW)) == A[i]).all(), ('A', i)
    assert off == len(dl)
    print('verificado: los 24 cuadros se reconstruyen pixel a pixel')

    # --- paletas ---
    for name, pal in (('kiss_pal_t.png', palT), ('kiss_pal_a.png', palA)):
        im = Image.new('P', (16, 1))
        im.putpalette(pal + [0] * (768 - 48))
        im.putdata(list(range(16)))
        im.save(OUT + name)

    # --- globo: los pixeles que el cuadro 5 tiene de mas respecto del 1 (azul con borde violeta y
    # texto amarillo: el globo de ESTA escena en el arcade). Sprite 64x32 con la paleta de la
    # tortuga (los indices tal cual), que va en PAL2: no cambia con la bandana. ---
    t5 = np.array(Image.open(SRC % ('TURTLES', BUB_FIRST + 1)))
    box = np.zeros((32, 64), np.uint8)
    for yy in range(32):
        for xx in range(64):
            if t5[by + yy, bx + xx] != T0orig[by + yy, bx + xx]:
                box[yy, xx] = t5[by + yy, bx + xx]
    assert box.max() > 0 and 0 not in (box[box > 0]), 'indice 0 en el globo'
    im = Image.fromarray(box, 'P')
    im.putpalette(palT + [0] * (768 - 48))
    im.save(OUT + 'kiss_bubble.png', transparency=0)
    print('globo: indices usados', sorted(set(int(v) for v in box.ravel())), 'pixeles', int((box > 0).sum()))

    backs = build_backs(palT)

    with open('src/cut_kiss.h', 'w', newline='\r\n') as f:
        f.write('// GENERADO por tools/gen_cut_kiss.py -- NO EDITAR A MANO\n')
        f.write('#ifndef _CUT_KISS_H_\n#define _CUT_KISS_H_\n')
        f.write('#define KISS_TILES %d\n#define KISS_COLS %d\n#define KISS_ROWS %d\n#define KISS_FRAMES %d\n' % (n, TW, TH, NF))
        f.write('#define KISS_BUB_X %d\n#define KISS_BUB_Y %d\n' % (bx, by))
        f.write('#define KISS_BUB_FIRST %d\n#define KISS_BUB_LAST %d\n' % (BUB_FIRST, BUB_LAST))
        # tortugas de atras: posicion del sprite y ranura (en su paleta) del tono CLARO de la rampa (+1 medio, +2 oscuro)
        for n, (ox, oy, slot, pal) in sorted(BACK_INFO.items()):
            f.write('#define KISS_BACK%d_X %d\n#define KISS_BACK%d_Y %d\n#define KISS_BACK%d_SLOT %d\n#define KISS_BACK%d_PAL %d\n'
                    % (n, ox, n, oy, n, slot, n, pal))
        f.write('#endif\n')

    # --- vista previa: cuadros 1, 5, 11, 15, 19, 24 compuestos ---
    prev = Image.new('RGB', (960, 448))
    for k, i in enumerate((0, 4, 10, 14, 18, 23)):
        rgb = np.zeros((224, 320, 3), np.uint8)
        pt = np.array(palT).reshape(16, 3)
        pt[0] = pt[1]                       # (22/11) el indice 0 de la capa de Leo es el fondo salmon
        pa = np.array(palA).reshape(16, 3)
        rgb[:] = pt[T[i]]
        rgb[:] = pt[1]
        for (ox, oy, img) in backs:
            mk = img != 0
            rgb[oy:oy + img.shape[0], ox:ox + img.shape[1]][mk] = BACK_PREVIEW_PAL[img[mk]]
        mt = T[i] != 0
        rgb[mt] = pt[T[i]][mt]
        m = A[i] != 0
        rgb[m] = pa[A[i]][m]
        prev.paste(Image.fromarray(rgb), ((k % 3) * 320, (k // 3) * 224))
    prev.save(OUT + '_preview.png')


if __name__ == '__main__':
    main()

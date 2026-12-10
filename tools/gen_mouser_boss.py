#!/usr/bin/env python3
# (09/12) OBSOLETO: el jefe del 5-1 ahora es el Mouser Madre (tools/gen_mother_mouser.py). Correr ESTE script pisaria
# mouser_jump_shadow.png con la paleta del mech viejo.
# =============================================================================
# gen_mouser_boss.py (22/11) -- hoja y bola de fuego del JEFE MOUSER (Mega Mode, autopista 5-1)
# =============================================================================
# Entrada : res/images/lvl_5_freeway/mouser_boss.png   (312x624, 3 x 6 celdas de 104x104, mira a la IZQUIERDA,
#           17 indices con el 0 transparente = no entra en una linea de paleta de 16)
#             fila 0 camina (3) | fila 1 bola de fuego (3: abre, chispa, llamarada) | fila 2 boca abierta (3)
#             fila 3 golpeado   | fila 4 salto adelante               | fila 5 tirado (destruido)
# Salida  : res/images/lvl_5_freeway/mouser_boss_sheet.png  (misma grilla, 16 colores, con la SOMBRA)
#           res/images/lvl_5_freeway/mouser_fire.png        (la bola de fuego de Gustavo, fire_ball_boss.png, 2 cuadros de 32x32,
#                                                            pasada a la paleta del jefe)
#           res/images/lvl_5_freeway/mouser_boom.png        (la explosion de la autopista con la paleta del jefe)
#
# - Paleta: la hoja trae 17 indices (el 0 transparente + 16): se unen los colores casi iguales (el azul (4,30,133) de 25 px
#   al (2,28,103); los dos oliva (60,66,50) y (83,77,53) al marron (74,53,46); el azul (34,61,135) al (24,69,150)) para
#   liberar 3 lugares, y ahi entran los 3 colores nuevos de la bola de fuego (rojo oscuro y dos naranjas). Total: el 0
#   transparente + 15 colores = una linea de paleta (PAL2).
# - Sombra: elipse NEGRA con dithering (el (8,5,8) del contorno, ver tools/boss_shadow.py), centrada en la linea
#   del piso (FLOOR_Y), solo sobre pixeles transparentes. La fila del salto no la lleva: en el aire la sombra queda
#   en el piso y la pone el codigo (jump_shadow).
# - La bola de fuego se dibuja aca con los colores de la hoja (rojo, amarillo, blanco): mira a la izquierda.
# Uso: python tools/gen_mouser_boss.py   (desde la raiz del proyecto)
# =============================================================================
import os, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import boss_shadow

DIR = os.path.join('res', 'images', 'lvl_5_freeway')
SRC = os.path.join(DIR, 'mouser_boss.png')
OUT = os.path.join(DIR, 'mouser_boss_sheet.png')
OUT_FIRE = os.path.join(DIR, 'mouser_fire.png')
CW = CH = 104
FLOOR_Y = 100          # fila de la celda donde estan los pies (el codigo ancla el sprite a esta fila)
JUMP_ROW = 4
SHIFT_ROWS = (0, 1, 2, 4, 5)   # filas cuyos pies se llevan a FLOOR_Y
MERGE = {9: 6, 3: 2, 4: 2, 10: 12}   # indices de la hoja original -> el que queda
OUT_JSH = os.path.join(DIR, 'mouser_jump_shadow.png')
SH_SCALES = [1.0, 0.86, 0.72, 0.58]   # (23/11) tamano de la sombra del salto segun la altura (cuadro 0 = en el piso)
SH_CELL_W = 88                          # multiplo de 8 >= ancho maximo de la sombra (84)
SH_CELL_H = 8
SH_CX = 52                              # (23/11) centro de la sombra fija (= MB_CX del codigo: no se corre al espejar)
SH_W = 64                               # ancho de la sombra fija de las filas 0-3 (y cuadro 0 de la del salto)
FIRE_NEW = [(169, 29, 35), (232, 76, 20), (251, 150, 26)]   # rojo oscuro, naranja, naranja claro (la bola)
SRC_FIRE = os.path.join(DIR, 'fire_ball_boss.png')            # 64x32: 2 cuadros de 32x32, mira a la izquierda


def main():
    im = Image.open(SRC)
    assert im.mode == 'P' and im.size == (CW * 3, CH * 6), (im.mode, im.size)
    pal = im.getpalette()
    a = np.array(im, dtype=np.uint8)
    for k, v in MERGE.items():
        a[a == k] = v
    used = sorted(set(int(v) for v in np.unique(a)))
    assert 0 in used
    remap = {old: new for new, old in enumerate(used)}
    assert len(used) <= 16, len(used)
    a2 = np.vectorize(remap.get)(a).astype(np.uint8)
    newpal = []
    for old in used:
        newpal += pal[old * 3:old * 3 + 3]
    fireIdx = []
    for rgb in FIRE_NEW:
        fireIdx.append(len(newpal) // 3)
        newpal += list(rgb)
    assert len(newpal) // 3 <= 16, len(newpal) // 3
    # el contorno casi negro (8,5,8): para la sombra
    black = [i for i, o in enumerate(used) if tuple(pal[o * 3:o * 3 + 3]) == (8, 5, 8)][0]
    red = [i for i, o in enumerate(used) if tuple(pal[o * 3:o * 3 + 3]) == (255, 0, 0)][0]
    yel = [i for i, o in enumerate(used) if tuple(pal[o * 3:o * 3 + 3]) == (228, 255, 0)][0]
    wht = [i for i, o in enumerate(used) if tuple(pal[o * 3:o * 3 + 3]) == (232, 234, 238)][0]

    # (22/11b) los pies de cada cuadro de las filas 0,1,2,4,5 en la MISMA fila (FLOOR_Y): antes el cuadro mas alto
    # (caminando, boca abierta) quedaba hasta 7 px arriba de la sombra. La fila 3 (golpeado) ya toca el borde.
    for r in SHIFT_ROWS:
        for c in range(3):
            cell = a2[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW].copy()
            ys = np.nonzero((cell != 0).any(1))[0]
            if len(ys) == 0:
                continue
            d = FLOOR_Y - int(ys[-1])
            new = np.zeros_like(cell)
            if d >= 0: new[d:] = cell[:CH - d]
            else:      new[:CH + d] = cell[-d:]
            assert np.count_nonzero(new) == np.count_nonzero(cell), (r, c, d)
            a2[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW] = new

    sheet = boss_shadow.add(a2, CW, CH, idx=black, floor=FLOOR_Y, dither=True,
                            skip_rows=(JUMP_ROW,), w_min=44, w_max=84, h=5,
                            fixed_rows=(0, 1, 2, 3), cx_fixed=SH_CX, w_fixed=SH_W)   # (23/11) caminando no late ni se corre
    pad = newpal + [0] * (48 - len(newpal))
    out = Image.fromarray(sheet, 'P')
    out.putpalette(pad)
    out.save(OUT)

    # ---- sombra del salto: la MISMA elipse del piso (mismo alto, dithering y ancho que el de la celda 0,0 = caminando),
    # en varios tamanos. Se calcula con boss_shadow.add sobre un bloque falso de "pies" del ancho justo.
    art = a2[0:CH, 0:CW] != 0
    ys = np.nonzero(art.any(1))[0]
    feet = art[max(0, ys[-1] - boss_shadow.FEET_ROWS + 1):ys[-1] + 1]
    xs = np.nonzero(feet.any(0))[0]
    w0 = SH_W                                       # (23/11) la misma que la fija del piso
    jsh = np.zeros((SH_CELL_H, SH_CELL_W * len(SH_SCALES)), dtype=np.uint8)
    for k, sc in enumerate(SH_SCALES):
        w = int(round(w0 * sc))
        g = np.zeros((16, SH_CELL_W), dtype=np.uint8)
        fw = w - 2 * boss_shadow.SHADOW_PAD
        fx0 = (SH_CELL_W - fw) // 2
        g[0:10, fx0:fx0 + fw] = 1                    # "pies" falsos (se borran despues)
        g = boss_shadow.add(g, SH_CELL_W, 16, idx=black, floor=12, dither=True, w_min=w, w_max=w, h=5)
        g[0:10, :] = 0
        jsh[0:SH_CELL_H, k * SH_CELL_W:(k + 1) * SH_CELL_W] = g[8:8 + SH_CELL_H, :]   # la elipse (filas 10..14) en las filas 2..6
    jo = Image.fromarray(jsh, 'P')
    jo.putpalette(pad)
    jo.save(OUT_JSH)

    # ---- bola de fuego (fire_ball_boss.png de Gustavo): sus colores -> los mas cercanos de {rojo oscuro, naranja,
    # naranja claro, blanco}; el unico pixel suelto del indice 1 (no es parte del dibujo) queda transparente ----------
    fi = Image.open(SRC_FIRE)
    assert fi.mode == 'P' and fi.size == (64, 32), (fi.mode, fi.size)
    fa = np.array(fi, dtype=np.uint8)
    fp = fi.getpalette()
    targets = [(fireIdx[0], FIRE_NEW[0]), (fireIdx[1], FIRE_NEW[1]), (fireIdx[2], FIRE_NEW[2]), (wht, (232, 234, 238))]
    flut = np.zeros(256, dtype=np.uint8)
    for i in range(2, 14):
        rgb = fp[i * 3:i * 3 + 3]
        flut[i] = min(targets, key=lambda tt: sum((rgb[k] - tt[1][k]) ** 2 for k in range(3)))[0]
    fire = flut[fa]
    fo = Image.fromarray(fire, 'P')
    fo.putpalette(newpal + [0] * (48 - len(newpal)))
    fo.save(OUT_FIRE)
    # ---- explosion de la muerte: la de la autopista (fw_bomb_boom.png, PAL2 del nivel) pasada a la paleta del jefe,
    # que ocupa PAL2: crema -> blanco, amarillo y naranja -> amarillo, naranja-rojizo -> rojo ----------------------
    bm = Image.open(os.path.join(DIR, 'fw_bomb_boom.png'))
    b = np.array(bm, dtype=np.uint8)
    bp = bm.getpalette()
    lut = np.zeros(256, dtype=np.uint8)
    for i in range(256):
        if i == 0: continue
        rgb = bp[i * 3:i * 3 + 3]
        if rgb == [255, 247, 189]: lut[i] = wht
        elif rgb == [243, 223, 138]: lut[i] = yel
        elif rgb == [247, 156, 0]: lut[i] = yel
        elif rgb == [255, 115, 0]: lut[i] = red
        else: lut[i] = red
    bo = Image.fromarray(lut[b], 'P')
    bo.putpalette(pad)
    bo.save(os.path.join(DIR, 'mouser_boom.png'))
    print('ok', OUT, OUT_FIRE, OUT_JSH, 'w0', w0, 'colores', len(used), 'negro', black, 'rojo', red, 'amarillo', yel, 'blanco', wht)


if __name__ == '__main__':
    main()

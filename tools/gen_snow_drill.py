# -*- coding: utf-8 -*-
"""
gen_snow_drill.py (11/12) -- la PERFORADORA (capsula del taladro) y el DISCO nuevo del nivel de nieve
=====================================================================================================
Arte del artista (res/images/lvl_central_park/):

  PERFURADORA.png  los 8 cuadros de la punta del taladro saliendo de la nieve, la capsula cerrada y la capsula con la
                   puerta abierta. Usa EXACTAMENTE los indices de pal_snow (bg_snow_md.png): va en PAL0, sin remapear.
                   La capsula (y los cuadros 5-8 de la punta) vienen CORTADOS arriba: la mecha (la punta puntiaguda
                   con la rosca) no esta dibujada. La dibuja este script (apex()), continuando los colores y las
                   roscas del artista; la fila de arriba de la capsula abierta (5 filas mas que la cerrada) es el
                   empalme.
  DISCO.png        (nuevo, mas chico para ocupar menos VRAM) la esfera que flota (3 cuadros de 50x45) y su sombra
                   (3 de 50x12, iguales).

Salidas (res/images/lvl_central_park/):
  snow_drill.png        celdas de 80x192 (10x24 tiles), pies abajo. Filas 0 a 2 = la SUBIDA (14 cuadros cada una):
                        cuadros 0-3 = los de la punta del artista (1-4); del 4 al 27 la maquina entera (punta +
                        capsula CERRADA) sube del piso de a 6 px, recortada por la nieve; el ultimo es la capsula
                        completa. Fila 3 cuadro 0 = la capsula con el HUECO de la puerta transparente (el interior
                        va en snow_drill_inner, detras de todo).
  snow_drill_door.png   40x80, 13 cuadros: el panel de la puerta bajando de a 6 px dentro del hueco.
  snow_drill_inner.png  40x80: el interior oscuro del hueco.
  snow_disco.png        56x48, 3 cuadros (la esfera, pegada abajo)
  snow_disco_sh.png     56x16: su sombra (la del artista)
  src/snow_drill_gen.h  medidas para snow_drill.c (generado)

Uso:  python3 tools/gen_snow_drill.py
"""
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_central_park')
if len(sys.argv) > 1:
    D = sys.argv[1]
SRC = os.path.join(D, 'PERFURADORA.png')
DISCO = os.path.join(D, 'DISCO.png')

CW, CH = 80, 192              # celda de la maquina
APEX_T = 46                   # filas de la mecha dibujada
STEP = 6                      # px de subida por cuadro
DOOR_STEP = 6
DOOR_W, DOOR_H = 40, 80


def pal_snow():
    return Image.open(os.path.join(D, 'bg_snow_md.png')).getpalette()[:48]


def save(grid, name):
    im = Image.fromarray(grid, 'P')
    im.putpalette(pal_snow())
    im.save(os.path.join(D, name), transparency=0)
    print('%-22s %dx%d' % (name, im.size[0], im.size[1]))


# ---------------------------------------------------------------------------
# La mecha: un cono que sigue la capsula, con la rosca (arcos que suben a la derecha)
# ---------------------------------------------------------------------------
def apex(open_rows, T=APEX_T, cx=37.0, wj=47, gamma=0.9, rings=(14, 26, 38)):
    """T filas de mecha, de ancho wj (el de la primera fila de la capsula abierta) hasta la punta.
    Los colores salen de una fila de la capsula (de izquierda a derecha: borde, azul oscuro -> claro -> oscuro, gris)."""
    ref = open_rows[5][12:63]                  # una fila 'limpia' de la capsula (51 px)
    ap = np.zeros((T, open_rows.shape[1]), np.uint8)
    for i in range(T):                         # i = 0 es la fila de mas arriba
        d = T - i
        w = max(1, int(round(wj * (1 - ((d - 1) / float(T))) ** gamma)))
        left = int(round(cx - w / 2.0))
        for x in range(w):
            ap[i, left + x] = ref[min(len(ref) - 1, int((x + 0.5) / w * len(ref)))]
    mask = ap != 0
    out = ap.copy()
    for yc in rings:
        for i in range(T):
            d = T - i
            xs = np.nonzero(mask[i])[0]
            if len(xs) < 8:
                continue
            l, r = xs.min(), xs.max()
            c, hw = (l + r) / 2.0, (r - l) / 2.0
            for x in range(l + 2, r - 2):
                u = (x - c) / hw
                yg = yc - 0.4 * (x - cx) + 1.2 * (1 - u * u)
                if abs(d - yg) < 0.5:
                    out[i, x] = 3
                    if i + 1 < T and mask[i + 1, x]:
                        out[i + 1, x] = 12
                    if i - 1 >= 0 and mask[i - 1, x] and u < 0.3:
                        out[i - 1, x] = 5
    return out


def flood(m, y, x):
    """Region conexa (4 vecinos) de m desde (y, x)."""
    h, w = m.shape
    seen = np.zeros_like(m, bool)
    st = [(y, x)]
    while st:
        yy, xx = st.pop()
        if yy < 0 or xx < 0 or yy >= h or xx >= w or seen[yy, xx] or not m[yy, xx]:
            continue
        seen[yy, xx] = True
        st += [(yy + 1, xx), (yy - 1, xx), (yy, xx + 1), (yy, xx - 1)]
    return seen


def drill():
    a = np.array(Image.open(SRC))
    OPEN = a[151:291, 686:766].copy()                       # capsula abierta (140 filas)
    CLOSED = OPEN.copy()
    CLOSED[5:] = a[10:145, 686:766]                          # cerrada: mismas 5 filas de empalme + las suyas
    ap = apex(OPEN)
    OPENM = np.vstack([ap, OPEN])
    CLOSEDM = np.vstack([ap, CLOSED])
    MH = CLOSEDM.shape[0]                                    # 186
    # --- el hueco de la puerta: la region oscura de la capsula abierta
    interior = flood(OPENM == 3, APEX_T + 80, 30)
    for y in range(interior.shape[0]):                         # el piso del hueco: la fila de nieve no es parte del hueco
        if interior[y].sum() < 20:
            interior[y] = False
    ys, xs = np.nonzero(interior)
    iy0, iy1, ix0, ix1 = ys.min(), ys.max(), xs.min(), xs.max()
    print('hueco: filas %d-%d, columnas %d-%d (%dx%d)' % (iy0, iy1, ix0, ix1, iy1 - iy0 + 1, ix1 - ix0 + 1))
    # El piso (donde apoya la capsula): la fila mas baja que no es nieve
    notsnow = (CLOSEDM != 0) & (CLOSEDM != 1)
    base = np.nonzero(notsnow.any(1))[0].max()
    print('base de la capsula: fila', base, 'de', MH)
    OFFY = CH - MH                                           # la maquina entera, pegada abajo de la celda
    # --- los cuadros de la subida
    frames = []
    # (a) los 4 primeros de la punta del artista, apoyados en el piso (su base = fila 'base' de la celda)
    tips = [(57, 74), (131, 160), (213, 238), (284, 327)]
    tipcx = (ap[:, :].nonzero()[1].min() + ap[:, :].nonzero()[1].max()) / 2.0
    for x0, x1 in tips:
        sub = a[230:296, x0 - 4:x1 + 5]
        cell = np.zeros((CH, CW), np.uint8)
        nz = (sub != 0) & (sub != 1)
        if nz.any():
            yy = np.nonzero(nz.any(1))[0]
            xx = np.nonzero(nz.any(0))[0]
            by = yy.max()                                    # fila mas baja de la mecha (sin nieve)
            bcx = (xx.min() + xx.max()) / 2.0
        else:                                                # el 1ro es solo un poco de nieve
            by, bcx = sub.shape[0] - 8, sub.shape[1] / 2.0
        dy = (OFFY + base) - by
        dx = int(round(37 - bcx))
        for yy_ in range(sub.shape[0]):
            for xx_ in range(sub.shape[1]):
                v = sub[yy_, xx_]
                if v:
                    y, x = yy_ + dy, xx_ + dx
                    if 0 <= y < CH and 0 <= x < CW:
                        cell[y, x] = v
        frames.append(cell)
    # (b) la maquina subiendo: se recorta por el piso y la nieve tapa el corte
    snow_src = CLOSEDM[base - 14:]                           # la nieve de la base
    snowm = snow_src == 1
    h_first = 40                                             # alto visible del primer cuadro de la maquina
    vis = h_first
    while True:
        s = max(0, MH - vis - 0)                             # cuanto falta subir
        cell = np.zeros((CH, CW), np.uint8)
        if s > 0:
            # la maquina corrida s px hacia abajo, cortada en el piso (fila 'base' de la celda)
            for y in range(MH):
                yc = y + OFFY + s
                if yc > OFFY + base - 2 or yc >= CH or yc < 0:
                    continue
                cell[yc] = np.where(CLOSEDM[y] == 1, 0, CLOSEDM[y])
            # nieve alrededor del corte (solo la franja del ancho de la maquina + margen)
            row = cell[OFFY + base - 4]
            nzx = np.nonzero(row)[0]
            lo = max(0, (nzx.min() if len(nzx) else 20) - 12)
            hi = min(CW, (nzx.max() if len(nzx) else 60) + 12)
            for yy_ in range(snow_src.shape[0]):
                yc = OFFY + base - 14 + yy_
                if yc >= CH:
                    continue
                for x in range(lo, hi):
                    if snowm[yy_, x]:
                        cell[yc, x] = 1
        else:
            cell[OFFY:OFFY + MH] = CLOSEDM
        frames.append(cell)
        if s == 0:
            break
        vis += STEP
    n = len(frames)
    print('cuadros de la subida:', n)
    assert n <= 42, n
    # --- las filas de la hoja (14 por fila) y el cuadro del hueco abierto
    sheet = np.zeros((CH * 4, CW * 14), np.uint8)
    for i, f in enumerate(frames):
        r, c = divmod(i, 14)
        sheet[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW] = f
    hole = np.zeros((CH, CW), np.uint8)
    hole[OFFY:OFFY + MH] = OPENM
    hole_mask = np.zeros((CH, CW), bool)
    hole_mask[OFFY:OFFY + MH] = interior
    hole[hole_mask] = 0
    sheet[CH * 3:CH * 4, 0:CW] = hole
    save(sheet, 'snow_drill.png')
    # --- puerta: el panel (lo que la capsula cerrada muestra dentro del hueco) bajando
    panel = np.where(interior, CLOSEDM, 0)
    dx0 = ix0 - (DOOR_W - (ix1 - ix0 + 1)) // 2
    dy0 = iy0 - 1
    dframes = []
    d = 0
    while d <= (iy1 - iy0 + 1):
        cell = np.zeros((DOOR_H, DOOR_W), np.uint8)
        for y in range(iy0, iy1 + 1):
            ys_ = y - d
            for x in range(ix0, ix1 + 1):
                if interior[y, x] and ys_ >= iy0 and interior[ys_, x]:
                    v = CLOSEDM[ys_, x]
                    if v:
                        cell[y - dy0, x - dx0] = v
        dframes.append(cell)
        d += DOOR_STEP
    dsheet = np.zeros((DOOR_H, DOOR_W * len(dframes)), np.uint8)
    for i, f in enumerate(dframes):
        dsheet[:, i * DOOR_W:(i + 1) * DOOR_W] = f
    save(dsheet, 'snow_drill_door.png')
    # --- interior
    inner = np.zeros((DOOR_H, DOOR_W), np.uint8)
    for y in range(iy0, iy1 + 1):
        for x in range(ix0, ix1 + 1):
            if interior[y, x]:
                inner[y - dy0, x - dx0] = OPENM[y, x]
    save(inner, 'snow_drill_inner.png')
    # --- medidas para el codigo (relativas a la celda de la maquina)
    with open(os.path.join(ROOT, 'src', 'snow_drill_gen.h') if len(sys.argv) <= 1 else os.path.join(D, 'snow_drill_gen.h'), 'w') as f:
        f.write('// GENERADO por tools/gen_snow_drill.py -- no editar a mano\n')
        f.write('#ifndef _SNOW_DRILL_GEN_H_\n#define _SNOW_DRILL_GEN_H_\n\n')
        f.write('#define SDR_CELL_W        %d    // celda de la maquina\n' % CW)
        f.write('#define SDR_CELL_H        %d\n' % CH)
        f.write('#define SDR_RISE_FRAMES   %d    // cuadros de la subida (el ultimo es la capsula cerrada entera)\n' % n)
        f.write('#define SDR_ROW_FRAMES    14    // cuadros por fila de la hoja\n')
        f.write('#define SDR_BASE_Y        %d    // fila de la celda donde apoya la capsula (el piso)\n' % (OFFY + base))
        f.write('#define SDR_AXIS_X        37    // columna de la celda del eje de la capsula\n')
        f.write('#define SDR_DOOR_X        %d    // esquina de la puerta / interior respecto de la celda\n' % dx0)
        f.write('#define SDR_DOOR_Y        %d\n' % (OFFY + dy0))
        f.write('#define SDR_DOOR_FRAMES   %d    // cuadros de la puerta bajando (el ultimo ya no tapa nada)\n' % len(dframes))
        f.write('#define SDR_DOOR_FLOOR_Y  %d    // fila (de la celda) del piso del hueco\n' % (OFFY + iy1))
        f.write('#define SDR_DOOR_CX       %d    // columna (de la celda) del centro del hueco\n' % ((ix0 + ix1) // 2))
        f.write('\n#endif\n')
    print('hecho')


def disco():
    src = Image.open(DISCO)
    a = np.array(src)
    m = a != 0
    # 3 cuadros de esfera (filas 8-52) y 3 sombras (filas 58-69), 50 px de ancho cada uno
    cols = [(6, 55), (67, 116), (129, 178)]
    bgp = pal_snow()
    sp = src.getpalette()[:48]

    def near(i):
        if i == 0:
            return 0
        c = sp[i * 3:i * 3 + 3]
        return min(range(1, 16), key=lambda k: sum((c[j] - bgp[k * 3 + j]) ** 2 for j in range(3)))
    lut = np.array([near(i) for i in range(16)] + [0] * 240, np.uint8)
    DW, DH = 56, 48
    grid = np.zeros((DH, DW * 3), np.uint8)
    for c, (x0, x1) in enumerate(cols):
        part = lut[a[8:53, x0:x1 + 1]]
        h, w = part.shape
        ox = c * DW + (DW - w) // 2
        grid[DH - h:, ox:ox + w] = part
    save(grid, 'snow_disco.png')
    sh = lut[a[58:70, cols[0][0]:cols[0][1] + 1]]
    cell = np.zeros((16, 56), np.uint8)
    h, w = sh.shape
    cell[(16 - h) // 2:(16 - h) // 2 + h, (56 - w) // 2:(56 - w) // 2 + w] = sh
    save(cell, 'snow_disco_sh.png')


if __name__ == '__main__':
    drill()
    disco()

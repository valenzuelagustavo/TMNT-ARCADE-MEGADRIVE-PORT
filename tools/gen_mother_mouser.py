#!/usr/bin/env python3
# =============================================================================
# gen_mother_mouser.py (09/12) -- hoja del JEFE MOUSER MADRE (Mega Mode, autopista 5-1)
# =============================================================================
# Entrada : res/images/lvl_5_freeway/mother_mouser.png  (la hoja de Gustavo, 1651x1066, SIN grilla: cuadros sueltos en filas,
#           con los rotulos escritos adentro: Idle, Jump, Bite, Charge, ..., Death). Mira a la IZQUIERDA.
# Salida  : res/images/lvl_5_freeway/mother_mouser_sheet.png   (celdas de 112x112, 1 animacion por fila, 13 colores
#                                                               + el transparente = una linea de paleta, PAL2)
#           res/images/lvl_5_freeway/mouser_jump_shadow.png    (la sombra del salto en 4 tamanos, 88x8 cada uno)
#           res/images/lvl_5_freeway/mouser_boom.png           (la explosion de la autopista, fw_bomb_boom.png, con la paleta del jefe:
#                                                               crema -> blanco, los 3 naranjas/amarillos ya estan en la paleta)
#
# Como se leen los cuadros: en cada banda de filas del PNG (SECS) se cortan las columnas vacias; piezas separadas
# por 6 px o menos se unen (dedos, destellos). El indice es el orden de izquierda a derecha dentro de su banda.
#
# Filas de la hoja de salida (MB_ANIM_* de src/mouser_boss.c):
#   0 WALK   idle 0,1,2,4,6,7      (no hay ciclo de caminata: el cabeceo del Idle)
#   1 BITE   bite 0-3 (la cupula abierta, "Loop 4x"), 13 (cerrandose). Tambien es la boca abierta del SPAWN.
#   2 CHARGE charge run 1,2,3,4,5,7 (galope con la cupula abierta)
#   3 CHWIND charge bite 4,5,6      (agachado, juntando fuerza)
#   4 LEAP   jump 2,3,4,5,6,7,9     (agacha, sube, pico, cae, aterriza)
#   5 HURT   hitstun 0-3            (cara de dolor)
#   6 DEAD   death A 0-8 (chispas, la cupula se abre, se prende fuego) + death B 0-5 (la explosion)
#
# Anclaje: X = el centroide de los pixeles del cuadro va a la columna MB_CX (56); Y = el pie mas bajo va a FLOOR_Y (108)
# -- excepto LEAP (pies en LEAP_FLOOR_Y = 111, porque el pico del salto mide 111) y HURT/DEAD, que conservan la altura
# relativa a su banda del PNG (retroceso, explosion y escombros flotando). El codigo usa MB_FLOOR y MB_FLOOR_LEAP.
# La sombra: elipse negra con dithering centrada en FLOOR_Y (tools/boss_shadow.py), de ancho fijo en las filas donde
# el jefe esta parado; la del salto va aparte (mouser_jump_shadow).
# Uso: python tools/gen_mother_mouser.py   (desde la raiz del proyecto)
# =============================================================================
import os, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import boss_shadow

DIR = os.path.join('res', 'images', 'lvl_5_freeway')
SRC = os.path.join(DIR, 'mother_mouser.png')
OUT = os.path.join(DIR, 'mother_mouser_sheet.png')
OUT_JSH = os.path.join(DIR, 'mouser_jump_shadow.png')
SRC_BOOM = os.path.join(DIR, 'fw_bomb_boom.png')
OUT_BOOM = os.path.join(DIR, 'mouser_boom.png')
CW = CH = 112
CX = 56
FLOOR_Y = 108
LEAP_FLOOR_Y = 111
SH_SCALES = [1.0, 0.86, 0.72, 0.58]
SH_CELL_W = 88
SH_CELL_H = 8
SH_W = 60                      # ancho de la sombra fija del piso

# bandas de filas del PNG fuente (y0, y1) -> cuadros
SECS = {'idle': (58, 127), 'jump': (141, 251), 'bite': (288, 378), 'crun': (413, 494), 'cbite': (520, 610),
        'hit': (755, 844), 'deadA': (860, 959), 'deadB': (961, 1054)}

# (nombre de la fila, [(banda, indice)], anclaje Y, sombra: 'fixed' | 'follow' | None)
ROWS = [
    ('walk',   [('idle', i) for i in (0, 1, 2, 4, 6, 7)],                'feet', 'fixed'),
    ('bite',   [('bite', i) for i in (0, 1, 2, 3, 13)],                  'feet', 'fixed'),
    ('charge', [('crun', i) for i in (1, 2, 3, 4, 5, 7)],                'feet', 'follow'),
    ('chwind', [('cbite', i) for i in (4, 5, 6)],                        'feet', 'fixed'),
    ('leap',   [('jump', i) for i in (2, 3, 4, 5, 6, 7, 9)],             'leap', None),
    ('hurt',   [('hit', i) for i in (0, 1, 2, 3)],                       'band', 'fixed'),
    ('dead',   [('deadA', i) for i in range(9)] + [('deadB', i) for i in range(6)], 'band', 'dead'),
]


def find_frames(a):
    """{banda: [(x0, x1, y0, y1)]} (y de los pixeles opacos de ESA pieza)."""
    occ = a != 0
    out = {}
    for n, (y0, y1) in SECS.items():
        cs = occ[y0:y1 + 1].any(axis=0)
        segs, s = [], None
        for x in range(len(cs)):
            if cs[x] and s is None: s = x
            if not cs[x] and s is not None: segs.append((s, x - 1)); s = None
        if s is not None: segs.append((s, len(cs) - 1))
        m = []
        for s, e in segs:
            if m and s - m[-1][1] <= 6: m[-1] = (m[-1][0], e)
            else: m.append((s, e))
        fr = []
        for s, e in m:
            ys = np.nonzero(occ[y0:y1 + 1, s:e + 1].any(axis=1))[0]
            fr.append((s, e, y0 + int(ys.min()), y0 + int(ys.max())))
        out[n] = fr
    return out


def main():
    im = Image.open(SRC)
    assert im.mode == 'P' and im.size == (1651, 1066), (im.mode, im.size)
    pal = im.getpalette()
    a = np.array(im, dtype=np.uint8)
    frames = find_frames(a)
    # indices usados por los cuadros elegidos -> paleta compacta (0 = transparente)
    used = set()
    for _, picks, _, _ in ROWS:
        for band, i in picks:
            x0, x1, y0, y1 = frames[band][i]
            used |= set(int(v) for v in np.unique(a[y0:y1 + 1, x0:x1 + 1]))
    used.discard(0)
    order = sorted(used)
    assert len(order) <= 15, len(order)
    lut = np.zeros(256, dtype=np.uint8)
    newpal = [0, 0, 0]
    for n, old in enumerate(order, start=1):
        lut[old] = n
        newpal += pal[old * 3:old * 3 + 3]
    black = [n for n, old in enumerate(order, start=1) if tuple(pal[old * 3:old * 3 + 3]) == (0, 0, 0)][0]
    ncols = max(len(p) for _, p, _, _ in ROWS)
    sheet = np.zeros((CH * len(ROWS), CW * ncols), dtype=np.uint8)
    for r, (name, picks, anch, sh) in enumerate(ROWS):
        for c, (band, i) in enumerate(picks):
            x0, x1, y0, y1 = frames[band][i]
            by0, by1 = SECS[band]
            sub = lut[a[y0:y1 + 1, x0:x1 + 1]]
            # (los pixeles de otras piezas de la misma banda que caen dentro del recuadro se quedan: no se pisan)
            ys, xs = np.nonzero(sub)
            cx = int(round(xs.mean())) + x0           # centroide en X (coordenadas del PNG)
            ox = CX - (cx - x0)                        # columna de la celda donde va el borde izquierdo
            if anch == 'feet':   bottom = FLOOR_Y
            elif anch == 'leap': bottom = LEAP_FLOOR_Y
            else:                bottom = FLOOR_Y - (by1 - y1)     # conserva la altura respecto de la banda
            oy = bottom - (y1 - y0)
            w, h = x1 - x0 + 1, y1 - y0 + 1
            if ox < 0 or ox + w > CW or oy < 0 or oy + h > CH:
                print('AVISO', name, band, i, 'se sale de la celda: ox', ox, 'oy', oy, 'w', w, 'h', h)
                ox = min(max(ox, 0), CW - w); oy = min(max(oy, 0), CH - h)
            cell = sheet[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW]
            cell[oy:oy + h, ox:ox + w] = np.where(sub != 0, sub, cell[oy:oy + h, ox:ox + w])
    # sombras por fila
    for r, (name, picks, anch, sh) in enumerate(ROWS):
        if sh is None: continue
        rowg = sheet[r * CH:(r + 1) * CH, :].copy()
        kw = dict(idx=black, floor=FLOOR_Y, dither=True, h=5)
        if sh in ('fixed', 'dead'):
            s2 = boss_shadow.add(rowg, CW, CH, w_min=44, w_max=90, fixed_rows=(0,), cx_fixed=CX, w_fixed=SH_W, **kw)
        else:
            s2 = boss_shadow.add(rowg, CW, CH, w_min=60, w_max=96, **kw)
        if sh == 'dead':      # solo mientras esta de pie (death A); la explosion no lleva sombra
            nA = sum(1 for b, _ in picks if b == 'deadA')
            s2[:, nA * CW:] = rowg[:, nA * CW:]
        sheet[r * CH:(r + 1) * CH, :] = s2
    pad = newpal + [0] * (48 - len(newpal))
    o = Image.fromarray(sheet, 'P'); o.putpalette(pad); o.save(OUT)

    # sombra del salto: la misma elipse (mismo alto, dithering y ancho) en varios tamanos
    jsh = np.zeros((SH_CELL_H, SH_CELL_W * len(SH_SCALES)), dtype=np.uint8)
    for k, sc in enumerate(SH_SCALES):
        w = int(round(SH_W * sc))
        g = np.zeros((16, SH_CELL_W), dtype=np.uint8)
        fw = w - 2 * boss_shadow.SHADOW_PAD
        fx0 = (SH_CELL_W - fw) // 2
        g[0:10, fx0:fx0 + fw] = 1
        g = boss_shadow.add(g, SH_CELL_W, 16, idx=black, floor=12, dither=True, w_min=w, w_max=w, h=5)
        g[0:10, :] = 0
        jsh[0:SH_CELL_H, k * SH_CELL_W:(k + 1) * SH_CELL_W] = g[8:8 + SH_CELL_H, :]
    jo = Image.fromarray(jsh, 'P'); jo.putpalette(pad); jo.save(OUT_JSH)
    # explosion de la muerte (09/12): la de la autopista pasada a la paleta del jefe, por color (cada color de la fuente
    # tiene su igual en la paleta, salvo el crema (255,247,189) que va al blanco)
    bm = Image.open(SRC_BOOM)
    assert bm.mode == 'P' and bm.size == (512, 128), (bm.mode, bm.size)
    bp = bm.getpalette()
    ba = np.array(bm, dtype=np.uint8)
    pal_rgb = {tuple(newpal[i * 3:i * 3 + 3]): i for i in range(1, len(newpal) // 3)}
    white = pal_rgb[(255, 255, 255)]
    blut = np.zeros(256, dtype=np.uint8)
    for i in sorted(set(int(v) for v in np.unique(ba))):
        if i == 0: continue
        rgb = tuple(bp[i * 3:i * 3 + 3])
        blut[i] = white if rgb == (255, 247, 189) else pal_rgb[rgb]
    bo = Image.fromarray(blut[ba], 'P'); bo.putpalette(pad); bo.save(OUT_BOOM)
    print('ok', OUT, sheet.shape, 'colores', len(order) + 1, 'negro', black)


if __name__ == '__main__':
    main()

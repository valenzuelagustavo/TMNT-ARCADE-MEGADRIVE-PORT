#!/usr/bin/env python3
"""
(19/11) Genera las hojas del BAXTER-MOSCA (jefe del Garage en Mega Mode) a partir de
res/images/lvl_4_garage/Baxter Stockman final.png (hoja de 16 colores, indice 0 transparente).

El PNG fuente trae unos 120 cuadros sueltos. El script los separa solos (componentes con las alas
sueltas juntadas por dilatacion + corte por huecos de columnas) y numera por filas de izquierda a
derecha; la tabla ANIMS de abajo elige cuales entran (los ids salen de esa numeracion).

Salidas (en res/sprites/, paleta = la de la hoja):
  baxter_fly_gen.png       cuerpo: celdas de CW x CH, ancladas por el PELO (centroide del indice 8):
                           en (HX, HY) de cada celda. Los cuadros tirados se anclan por el centro de la
                           caja y el borde de abajo.
  baxter_fly_beam_h_gen.png  la mano amarilla HORIZONTAL (parte derecha de los cuadros de la fila de
                           pie, sin el cuerpo), celdas BH_W x BH_H.
  baxter_fly_beam_d_gen.png  la mano DIAGONAL (la pistola con el rayo que baja), celdas BD_W x BD_H.
  baxter_fly_bullet_gen.png  bala diagonal (cuadro 0), chispa (cuadro 1) y bala horizontal (cuadro 2), celdas de 16x16.
  src/baxter_fly_art.h     constantes (anclas, desplazamientos del rayo respecto del pelo).
"""
import json, sys
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

SRC = 'res/images/lvl_4_garage/Baxter Stockman final.png'
CW, CH = 112, 104          # celda del cuerpo (14 x 13 tiles)
HX, HY = 64, 44            # el pelo va aca dentro de la celda

im = Image.open(SRC)
a = np.array(im); a[:12, :] = 0        # la franja de la paleta de arriba a la izquierda
mask = a != 0
pal = im.getpalette()[:48]

# --- segmentacion -----------------------------------------------------------------------------
d = ndi.binary_dilation(mask, structure=ndi.generate_binary_structure(2, 2), iterations=9)
lab, _ = ndi.label(d)
boxes = []
for sl in ndi.find_objects(lab):
    ys, xs = sl; m = mask[sl]
    if m.sum() < 30: continue
    yy, xx = np.nonzero(m)
    boxes.append((int(ys.start + yy.min()), int(xs.start + xx.min()),
                  int(ys.start + yy.max() + 1), int(xs.start + xx.max() + 1)))
boxes.sort(key=lambda b: ((b[0] + b[2]) // 2 // 70, b[1]))
out = []
for (y0, x0, y1, x1) in boxes:
    sub = mask[y0:y1, x0:x1]; cols = sub.any(axis=0)
    runs = []; s = None
    for x, c in enumerate(cols):
        if c and s is None: s = x
        if not c and s is not None: runs.append([s, x]); s = None
    if s is not None: runs.append([s, len(cols)])
    m = [runs[0]]
    for r in runs[1:]:
        if r[0] - m[-1][1] < 6: m[-1][1] = r[1]
        else: m.append(r)
    for r in m:
        ss = sub[:, r[0]:r[1]]; rows = np.nonzero(ss.any(axis=1))[0]
        out.append((y0 + int(rows.min()), x0 + r[0], y0 + int(rows.max()) + 1, x0 + r[1]))
out.sort(key=lambda b: ((b[0] + b[2]) // 2 // 70, b[1]))
B = out
assert len(B) == 122, len(B)   # si el rip cambia, revisar los ids de ANIMS

def crop(i):
    y0, x0, y1, x1 = B[i]; return a[y0:y1, x0:x1]
def hair(i):
    y0, x0, y1, x1 = B[i]; s = a[y0:y1, x0:x1]; yy, xx = np.nonzero(s == 8)
    return float(xx.mean()), float(yy.mean())

# --- cuerpo -----------------------------------------------------------------------------------
# (nombre, [ids], modo)  modo (uno por cuadro o uno solo): 'h' = ancla por el pelo, 'x' = X por el pelo y
# pegado abajo, 'b' = caja centrada y pegada abajo
ANIMS = [
    # (20/11) vuelo: alas atras / arriba. El cuadro 14 (alas arriba) NO TIENE EL ARMA en las manos: se saco
    # (el juego alterna 11,12,13,12: baxter_fly.c flyFrame)
    ('FLY',    [11, 12, 13],        'h'),
    # rafaga en el aire: fogonazo (4,5,6) y el mismo cuadro sin fogonazo (7,8,9), alternados
    ('FIRE',   [4, 7, 5, 8, 6, 9],  'h'),
    ('WALK',   [26, 27, 30],        'h'),
    ('SHOOTG', [28, 29],            'h'),
    ('BEAMG',  [99, 100, 101],      'h'),
    ('BEAMA',  [94, 96],            'h'),
    ('HURT',   [116, 114, 115],     'h'),
    ('FALL',   [117, 118, 119, 120], 'xxxb'),  # x por el pelo y pegado abajo; el ultimo (120) por la caja
    ('DOWN',   [121],               'b'),
    ('DIVE',   [111, 112],          'h'),
]
NF = max(len(x[1]) for x in ANIMS)
sheet = np.zeros((len(ANIMS) * CH, NF * CW), np.uint8)
meta = []
for r, (nm, ids, mode) in enumerate(ANIMS):
    for c, i in enumerate(ids):
        f = crop(i); h, w = f.shape
        m1 = mode[c] if len(mode) == len(ids) else mode[0]
        if m1 == 'b':
            ox = CW // 2 - w // 2; oy = CH - h
        elif m1 == 'x':
            hx, hy = hair(i); ox = HX - int(round(hx)); oy = CH - h
        else:
            hx, hy = hair(i); ox = HX - int(round(hx)); oy = HY - int(round(hy))
        assert ox >= 0 and oy >= 0 and ox + w <= CW and oy + h <= CH, (nm, i, ox, oy, w, h)
        cell = sheet[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW]
        cell[oy:oy + h, ox:ox + w] = np.where(f != 0, f, cell[oy:oy + h, ox:ox + w])
        meta.append((nm, c, i, ox, oy, w, h))
def save(arr, path):
    o = Image.fromarray(arr, 'P'); o.putpalette(pal + [0] * (768 - len(pal)))
    o.info['transparency'] = 0; o.save(path, transparency=0)
save(sheet, 'res/sprites/baxter_fly_gen.png')

# --- mano horizontal ------------------------------------------------------------------------
BODY_RIGHT = 80          # el cuerpo de la fila de pie mide 80 px de ancho (cuadros 99-101)
beam_ids = [102, 103, 104, 105, 106, 107, 108]
pieces = []
for i in beam_ids:
    y0, x0, y1, x1 = B[i]; f = crop(i); hx, hy = hair(i)
    part = f[:, BODY_RIGHT:]
    rows = np.nonzero((part != 0).any(axis=1))[0]
    pieces.append((part[rows.min():rows.max() + 1], BODY_RIGHT - hx, (y0 + rows.min()) - (y0 + hy)))
BH_W = (max(p[0].shape[1] for p in pieces) + 7) // 8 * 8
dyMin = min(p[2] for p in pieces); dyMax = max(p[2] + p[0].shape[0] for p in pieces)
BH_H = (int(round(dyMax - dyMin)) + 7) // 8 * 8
bh = np.zeros((BH_H, BH_W * len(pieces)), np.uint8)
for k, (p, dx, dy) in enumerate(pieces):
    oy = int(round(dy - dyMin))
    bh[oy:oy + p.shape[0], k * BH_W:k * BH_W + p.shape[1]] = p
save(bh, 'res/sprites/baxter_fly_beam_h_gen.png')
BEAMH_DX = int(round(pieces[0][1]));   BEAMH_DY = int(round(dyMin))
BEAMH_LEN = [p[0].shape[1] for p in pieces]

# --- mano diagonal ----------------------------------------------------------------------------
dpieces = [87, 88, 89, 90, 91, 92, 93]
BD_W = (max(B[i][3] - B[i][1] for i in dpieces) + 7) // 8 * 8
BD_H = (max(B[i][2] - B[i][0] for i in dpieces) + 7) // 8 * 8
bd = np.zeros((BD_H, BD_W * len(dpieces)), np.uint8)
for k, i in enumerate(dpieces):
    f = crop(i); bd[0:f.shape[0], k * BD_W:k * BD_W + f.shape[1]] = f
save(bd, 'res/sprites/baxter_fly_beam_d_gen.png')
# la pistola de la pieza (arriba a la izquierda) se hace coincidir con la de la pose BEAMA (cuadro 94)
def gun_center(f, xmin=0, ymax=None, xmax=None):
    g = np.isin(f, [3, 4, 15]); g[:, :xmin] = False
    if ymax is not None: g[ymax:, :] = False
    if xmax is not None: g[:, xmax:] = False
    yy, xx = np.nonzero(g); return float(xx.mean()), float(yy.mean())
pgx, pgy = gun_center(crop(87), 0, 24, 26)
f94 = crop(94); hx94, hy94 = hair(94)
bgx, bgy = gun_center(f94, 48)
BEAMD_DX = int(round(bgx - pgx - hx94)); BEAMD_DY = int(round(bgy - pgy - hy94))
# el extremo (la mano) del rayo entero, desde el origen de la celda
f93 = crop(93); yy, xx = np.nonzero(f93 != 0)
BEAMD_TIP_X = int(xx.max()); BEAMD_TIP_Y = int(yy.max())
BEAMD_W = [B[i][3] - B[i][1] for i in dpieces]; BEAMD_H = [B[i][2] - B[i][0] for i in dpieces]
# la boca del arma (para las balas) respecto del pelo: el punto mas a la derecha de la pistola
def muzzle(i):
    f = crop(i); g = np.isin(f, [3, 4, 15]); yy, xx = np.nonzero(g)
    mx = xx.max(); sel = xx >= mx - 2
    hx, hy = hair(i)
    return int(round(mx - hx)), int(round(yy[sel].mean() - hy))
MZ_AIR = muzzle(4)        # pose de vuelo (FIRE), apunta hacia abajo
MZ_GND = muzzle(29)       # de pie (SHOOTG)

# --- bala ---------------------------------------------------------------------------------------
# (20/11) cuadro 2: la bala HORIZONTAL (id 24, 7x4) de la ametralladora de pie
bl = np.zeros((16, 48), np.uint8)
for k, i in enumerate([10, 19, 24]):
    f = crop(i); h, w = f.shape
    oy = (16 - h) // 2; ox = k * 16 + (16 - w) // 2
    bl[oy:oy + h, ox:ox + w] = f
save(bl, 'res/sprites/baxter_fly_bullet_gen.png')

# --- sombra (23/11): negra con dithering, la misma elipse que la de Bebop / Rocksteady / jefe Mouser ----------------
# Antes era el ovalo gris de las tortugas (jump_shadow, 2 sprites) y solo aparecia en el aire. Ahora es una sola elipse
# negra (el indice 15 = el negro de los contornos) que se ve SIEMPRE, tambien caminando: queda pegada a los pies.
# 5 cuadros de SH_CW x 8 (elipse en las filas 2..6, centrada en la linea del piso): 0 = tirado (ancha), 1 = de pie,
# 2..4 = se achica con la altura (baxter_fly.c shadowPlace). Paleta = la del cuerpo (PAL2).
import boss_shadow
SH_BLACK = 15
SH_CW, SH_CHH = 80, 8
SH_WIDTHS = [72, 60, 56, 52, 48]
shs = np.zeros((SH_CHH, SH_CW * len(SH_WIDTHS)), np.uint8)
for k, w in enumerate(SH_WIDTHS):
    g = np.zeros((16, SH_CW), np.uint8)
    fw = w - 2 * boss_shadow.SHADOW_PAD
    fx0 = (SH_CW - fw) // 2
    g[0:10, fx0:fx0 + fw] = 1                     # "pies" falsos (se borran despues)
    g = boss_shadow.add(g, SH_CW, 16, idx=SH_BLACK, floor=12, dither=True, w_min=w, w_max=w, h=5)
    g[0:10, :] = 0
    shs[:, k * SH_CW:(k + 1) * SH_CW] = g[8:8 + SH_CHH, :]
save(shs, 'res/sprites/baxter_fly_shadow_gen.png')

with open('src/baxter_fly_art.h', 'w') as fh:
    fh.write('// GENERADO por tools/gen_baxter_fly.py (19/11). No editar a mano.\n#ifndef _BAXTER_FLY_ART_H_\n#define _BAXTER_FLY_ART_H_\n')
    fh.write('#define BXF_CW %d\n#define BXF_CH %d\n#define BXF_HX %d   // el pelo, en la celda (cuerpo mirando a la derecha)\n#define BXF_HY %d\n' % (CW, CH, HX, HY))
    for r, (nm, ids, mode) in enumerate(ANIMS):
        fh.write('#define BXF_ANIM_%s %d\n#define BXF_N_%s %d\n' % (nm, r, nm, len(ids)))
    fh.write('#define BXF_BH_W %d\n#define BXF_BH_H %d\n#define BXF_BEAMH_DX %d   // celda de la mano horizontal, desde el pelo (mirando a la derecha)\n#define BXF_BEAMH_DY %d\n'
             % (BH_W, BH_H, BEAMH_DX, BEAMH_DY))
    fh.write('#define BXF_BEAMH_N %d\nstatic const u8 BXF_BEAMH_LEN[%d] = { %s };   // largo de cada cuadro (px)\n'
             % (len(pieces), len(pieces), ', '.join(map(str, BEAMH_LEN))))
    fh.write('#define BXF_BD_W %d\n#define BXF_BD_H %d\n#define BXF_BEAMD_DX %d   // origen de la celda del rayo diagonal, desde el pelo\n#define BXF_BEAMD_DY %d\n'
             % (BD_W, BD_H, BEAMD_DX, BEAMD_DY))
    fh.write('#define BXF_BEAMD_N %d\n#define BXF_BEAMD_TIP_X %d   // la mano del ultimo cuadro, desde el origen de la celda\n#define BXF_BEAMD_TIP_Y %d\n'
             % (len(dpieces), BEAMD_TIP_X, BEAMD_TIP_Y))
    fh.write('static const u8 BXF_BEAMD_TX[%d] = { %s };\nstatic const u8 BXF_BEAMD_TY[%d] = { %s };\n' % (
        len(dpieces), ', '.join(str(int(np.nonzero(crop(i) != 0)[1].max())) for i in dpieces),
        len(dpieces), ', '.join(str(int(np.nonzero(crop(i) != 0)[0].max())) for i in dpieces)))
    fh.write('// boca de la pistola, desde el pelo (mirando a la derecha): en vuelo (FIRE) y de pie (SHOOTG)\n#define BXF_MUZZLE_DX %d\n#define BXF_MUZZLE_DY %d\n#define BXF_MUZZLE_GDX %d\n#define BXF_MUZZLE_GDY %d\n'
             % (MZ_AIR[0], MZ_AIR[1], MZ_GND[0], MZ_GND[1]))
    fh.write('#endif\n')
print('ok', 'cuerpo', sheet.shape, 'beamH', bh.shape, 'beamD', bd.shape)
print('BEAMH dx,dy', BEAMH_DX, BEAMH_DY, 'len', BEAMH_LEN)
print('BEAMD dx,dy', BEAMD_DX, BEAMD_DY, 'tip', BEAMD_TIP_X, BEAMD_TIP_Y, 'gun piece', pgx, pgy, 'pose', bgx, bgy)
print('bullet boxes', [(B[i][3]-B[i][1], B[i][2]-B[i][0]) for i in (10,19,24)])
print('muzzle air', MZ_AIR, 'ground', MZ_GND)

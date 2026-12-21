# -*- coding: utf-8 -*-
"""
gen_factory_capsule.py (09/12) -- la CAPSULA DEL TALADRO de THE FACTORY, sacada de las capturas del arcade
(tools/factory_capsule_src/2589.png ... 2643.png, 320x224, una cada ~8 cuadros) y pasada a la paleta del nivel
(PAL0 = la de bg_factory.png: sus grises y el azul son los mismos del arcade).

Las capturas son exactas pixel a pixel: la pantalla tiembla +-2 px (el temblor del taladro) y se registra cada cuadro
contra el primero (2589, sin capsula) buscando el corrimiento en una franja fija del fondo. El fondo se resta con el
cuadro 2589: lo que cambia es la capsula. Zona de trabajo: x 127..206, filas 48..127 de la captura (la franja de
arriba la tapa el HUD; en el port el fondo va 16 filas mas arriba: fila del fondo = fila de la captura - 16).

Salidas (res/images/lvl_7_factory/):
  factory_capsule_gen.png       celdas de 80x80: fila 0 = 14 cuadros de la subida (el taladro sale del piso girando,
                                 collar con aletas, cuerpo con el ojo de buey, y el ultimo = capsula cerrada);
                                 fila 1 = cuadro 0: la capsula SIN la puerta (el hueco arqueado transparente)
  factory_capsule_door_gen.png  celdas de 40x64 (el hueco de la puerta, x 135 de la captura): 14 cuadros de la puerta
                                 bajando (6 px por cuadro, 0..78; la puerta del arcade baja 2 px por cuadro: uno cada 3);
                                 el ultimo ya no tapa nada
  factory_capsule_inner_gen.png 40x64: el interior oscuro del hueco (va detras de la puerta y de las abejas)
Capas (de adelante hacia atras): capsula sin puerta, puerta, abejas (adentro), interior. Ver factory_fx.c.

Hace falta numpy, PIL y scipy.   python3 tools/gen_factory_capsule.py   (desde la raiz del proyecto)
"""
import os
from collections import Counter

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "tools", "factory_capsule_src")
D = os.path.join(ROOT, "res", "images", "lvl_7_factory")

X0, X1, Y0, Y1 = 127, 207, 48, 128          # celda de la capsula (80x80) en la captura
DX0, DY0, DW, DH = 135, 48, 40, 64           # celda de la puerta (40x64) en la captura
BG = 2589                                    # sin capsula
CLOSED = 2626                                # capsula quieta con la puerta cerrada
OPEN = list(range(2638, 2644))               # puerta abierta; las abejas se mueven: la moda de cada pixel es el interior
RISE = list(range(2590, 2615, 2))            # 13 cuadros de la subida (+ CLOSED = 14)
DOOR_STEP = 6                                # px por cuadro de la puerta
DOOR_FRAMES = 14                             # 0, 6, ... 78: el ultimo no tapa nada
TOP_CAP = 2629                               # de aca sale la parte de arriba de la puerta (tapada por el HUD cuando esta cerrada)
TOP_CAP_DELTA = 18                           # cuanto habia bajado la puerta en 2629 (medido)


def lv(rgb):
    return tuple(int(v) >> 5 for v in rgb)


def load(f):
    return np.array(Image.open(os.path.join(SRC, "%d.png" % f)).convert("RGB")).astype(np.int32)


def register(a, ref):
    """Corrimiento (dx, dy) de la pantalla (temblor del taladro): s[y, x] = a[y + dy, x + dx]."""
    best = None
    for dy in (-2, 0, 2):
        for dx in (-2, 0, 2):
            s = np.roll(np.roll(a, -dy, 0), -dx, 1)
            e = np.abs(s[60:200, 250:300] - ref[60:200, 250:300]).sum()
            if best is None or e < best[0]:
                best = (e, s)
    return best[1]


def main():
    ref = load(BG)
    fr = {}
    for f in sorted(set([BG, CLOSED, TOP_CAP] + OPEN + RISE)):
        fr[f] = ref if f == BG else register(load(f), ref)
    cell = lambda f: fr[f][Y0:Y1, X0:X1]
    bgc = cell(BG)

    # --- paleta del nivel (PAL0) y pasaje a indices ------------------------------------------------------------
    bgim = Image.open(os.path.join(D, "bg_factory.png"))
    pal = bgim.getpalette()[:48]
    palv = [tuple(pal[i * 3:i * 3 + 3]) for i in range(16)]
    pal_lv = [lv(c) for c in palv]
    cache = {}

    def idx(rgb):
        key = tuple(int(v) for v in rgb)
        if key not in cache:
            l = lv(key)
            cache[key] = min(range(1, 16), key=lambda j: (sum((a - b) ** 2 for a, b in zip(l, pal_lv[j])), j))
        return cache[key]

    def to_idx(img, mask):
        out = np.zeros(mask.shape, np.uint8)
        for y, x in zip(*np.nonzero(mask)):
            out[y, x] = idx(img[y, x])
        return out

    # --- interior (puerta abierta): la moda de cada pixel entre los cuadros con las abejas ya afuera -------------
    st = np.stack([cell(f) for f in OPEN])
    key = st[..., 0] * 65536 + st[..., 1] * 256 + st[..., 2]
    mode = np.zeros(key.shape[1:], np.int64)
    for y in range(key.shape[1]):
        for x in range(key.shape[2]):
            mode[y, x] = Counter(key[:, y, x].tolist()).most_common(1)[0][0]
    op = np.stack([(mode >> 16) & 255, (mode >> 8) & 255, mode & 255], -1)
    cl = cell(CLOSED)

    # --- el hueco A: donde la puerta cerrada difiere del interior ------------------------------------------------
    Dm = np.abs(cl - op).sum(2) > 0
    Dm[:, 45:] = False
    Dm[:, :8] = False
    Dp = np.pad(Dm, ((2, 2), (0, 0)), mode="edge")            # el borde de arriba (fila 48) tambien cuenta
    lab, n = ndi.label(ndi.binary_closing(Dp, iterations=1))
    sizes = ndi.sum(Dp, lab, range(1, n + 1))
    keep = np.zeros_like(Dp)
    for i, s in enumerate(sizes, 1):
        if s >= 40:
            keep |= (lab == i)
    A = ndi.binary_fill_holes(keep)[2:-2]
    A[:, :8] = False
    A[:, 45:] = False
    # el hueco se pasa a coordenadas de la celda de la puerta
    cx = DX0 - X0
    cy = DY0 - Y0
    assert cy == 0 and cx == 8

    # --- 1) subida: cada cuadro = lo que cambia respecto del fondo ---------------------------------------------
    rise_frames = []
    for f in RISE + [CLOSED]:
        c = cell(f)
        m = np.abs(c - bgc).sum(2) > 0
        rise_frames.append(to_idx(c, m))
    # --- 2) la capsula sin puerta: la cerrada con el hueco transparente -----------------------------------------
    mcl = (np.abs(cl - bgc).sum(2) > 0) & ~A
    body_cut = to_idx(cl, mcl)

    # --- 3) interior y puerta -----------------------------------------------------------------------------------
    inner = np.zeros((DH, DW), np.uint8)
    inner_rgb = op[DY0 - Y0:DY0 - Y0 + DH, DX0 - X0:DX0 - X0 + DW]
    Ad = np.zeros((DH, DW), bool)
    Ad[:min(DH, 80), :] = A[0:DH, cx:cx + DW]
    inner = to_idx(inner_rgb, Ad)

    # la puerta entera como una columna alta: filas r' de la captura (r0..r1), con la parte de arriba sacada de TOP_CAP
    R_TOP = 16
    P_rgb = np.zeros((128, DW, 3), np.int32)
    P_ok = np.zeros((128, DW), bool)
    for y in range(0, DH):                       # filas 48.. de la captura = las del cuadro cerrado
        P_rgb[DY0 + y, :] = cl[y, cx:cx + DW]
        P_ok[DY0 + y, :] = Ad[y]
    t = fr[TOP_CAP]
    for y in range(DY0, DY0 + 30):               # lo de arriba de la fila 48 (r' < 48): del cuadro TOP_CAP (bajada TOP_CAP_DELTA)
        r = y - TOP_CAP_DELTA
        if r >= DY0 or r < R_TOP:
            continue
        row = t[y, DX0:DX0 + DW]
        opr = op[y - Y0, cx:cx + DW]
        door = (np.abs(row - opr).sum(1) > 0) & Ad[y - DY0]
        door &= ~(row[:, 2] > row[:, 0] + 30)    # lo azul son las abejas que asoman arriba de la puerta
        P_rgb[r, :] = row
        P_ok[r, :] = door

    door_frames = []
    for k in range(DOOR_FRAMES):
        dl = k * DOOR_STEP
        m = np.zeros((DH, DW), bool)
        img = np.zeros((DH, DW, 3), np.int32)
        for y in range(DH):
            r = DY0 + y - dl
            if r < R_TOP or r >= 128:
                continue
            ok = P_ok[r] & Ad[y]
            m[y] = ok
            img[y] = P_rgb[r]
        door_frames.append(to_idx(img, m))

    # --- salida ---------------------------------------------------------------------------------------------------
    def save(arr, path):
        im = Image.fromarray(arr, "P")
        im.putpalette(bgim.getpalette())
        im.save(path, transparency=0)
        print("%-32s %dx%d" % (os.path.basename(path), im.size[0], im.size[1]))

    cap = np.zeros((160, 80 * len(rise_frames)), np.uint8)
    for i, a in enumerate(rise_frames):
        cap[0:80, i * 80:(i + 1) * 80] = a
    cap[80:160, 0:80] = body_cut
    save(cap, os.path.join(D, "factory_capsule_gen.png"))

    dr = np.zeros((DH, DW * DOOR_FRAMES), np.uint8)
    for i, a in enumerate(door_frames):
        dr[:, i * DW:(i + 1) * DW] = a
    save(dr, os.path.join(D, "factory_capsule_door_gen.png"))
    save(inner, os.path.join(D, "factory_capsule_inner_gen.png"))


if __name__ == "__main__":
    main()

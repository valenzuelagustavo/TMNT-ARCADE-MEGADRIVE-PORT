#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Reconstruye las spritesheets de los Foot Soldiers a partir de los PNG ripeados
del arcade (carpeta "animations (1)").

Problema de los rips: las piezas (sprites hardware) que quedan fuera del lienzo
dan la vuelta en vertical (modulo H). Ej.: las botas aparecen ARRIBA y el cuerpo
abajo. Aqui se las vuelve a poner donde van (desplazandolas +H / -H y extendiendo
el lienzo) y se agrupan las animaciones por paleta (color) del soldado.

Uso:  python3 gen_footsoldier_sheets.py <carpeta_rips> <carpeta_salida>
"""
import sys, os, re, glob, json, shutil
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi

# --------------------------------------------------------------------------
# paletas clave (RGB hex) por tipo de soldado
GROUPS = [
    ("morado",          ["a400d5", "cd83ff"]),
    ("blanco_azulado",  ["00006a", "739cee"]),
    ("naranja",         ["c50000", "de7b00", "ff8300"]),
    ("rosa",            ["b40073", "ff00bd", "ff00ff"]),
    ("fucsia_azul",     ["bd0083", "ff00b4", "0000a4", "0000e6"]),
    ("amarillo",        ["947300", "ee9c00", "ffde00"]),
    ("granate",         ["620000", "7b0062"]),
]
GKEYS = {g: np.array([[int(c[i:i + 2], 16) for i in (0, 2, 4)] for c in cols], dtype=np.uint8)
         for g, cols in GROUPS}

SKIP = ("rocksteady", "rodney", "mouser", "rock_soldier")
# archivos sin nombre (unnamed__XXXX) que son soldados
UNNAMED_SOLDIERS = ["04D370", "055D0C", "0557CE", "056F98", "057094", "0576B6", "057C48"]
UNNAMED_OTHERS = ["057656", "057CC0"]           # siluetas negras (sombras)
WEAPON_PREFIX = ("axe_start", "boomerang_start", "knife_", "spear_start", "shuriken_start",
                 "gun_shot", "dynamite_", "rocket_start", "rolling_manhole")


def is_soldier_file(name):
    if name.startswith("unnamed__"):
        return name[9:15] in UNNAMED_SOLDIERS
    if any(k in name for k in SKIP):
        return False
    return (name.startswith("enemy_") or name.startswith("bomber_") or
            name.startswith("manhole_soldier") or name.startswith("window_soldier"))


def is_weapon_file(name):
    if name.startswith("unnamed__"):
        return name[9:15] in UNNAMED_OTHERS
    return name.startswith(WEAPON_PREFIX)


# --------------------------------------------------------------------------
def components(mask, grow=1):
    """Componentes conexas (8-vecinos) tras dilatar 'grow' px. Devuelve lab, objs."""
    m = ndi.binary_dilation(mask, structure=np.ones((3, 3)), iterations=grow) if grow else mask
    lab, n = ndi.label(m, structure=np.ones((3, 3)))
    lab = np.where(mask, lab, 0)
    return lab, n


def unwrap(arr, log):
    """arr: HxWx4 uint8. Devuelve (nuevo arr, extension_arriba, extension_abajo)."""
    H, W = arr.shape[:2]
    mask = arr[:, :, 3] > 0
    if not mask.any():
        return arr, 0, 0
    lab, n = components(mask, grow=1)
    objs = ndi.find_objects(lab)
    info = {}
    for i, s in enumerate(objs, start=1):
        if s is None:
            continue
        sub = lab[s] == i
        info[i] = dict(y0=s[0].start, y1=s[0].stop, x0=s[1].start, x1=s[1].stop, n=int(sub.sum()))
    # componentes que tocan el borde inferior / superior
    bot = [i for i, d in info.items() if d["y1"] == H and (lab[H - 1] == i).sum() >= 2]
    top = [i for i, d in info.items() if d["y0"] == 0 and (lab[0] == i).sum() >= 2]

    def band(i, rows):
        """rango x de las filas 'rows' (slice) del componente i"""
        cols = np.nonzero((lab[rows] == i).any(0))[0]
        return (int(cols.min()), int(cols.max())) if len(cols) else None

    feet = {b: band(b, slice(H - 8, H)) for b in bot}       # pies cortados por abajo
    moves = {}   # id -> dy
    for i, d in info.items():
        if i in bot:
            continue
        cx = (d["x0"] + d["x1"]) / 2.0
        # resto arriba -> continuacion de unos pies cortados por el borde inferior
        for b, fx in feet.items():
            if fx is None:
                continue
            strict = d["y0"] == 0 and d["x1"] >= fx[0] - 2 and d["x0"] <= fx[1] + 2
            if strict and d["n"] <= 900:
                moves[i] = +H
                break
    heads = {t: band(t, slice(0, 8)) for t in top if t not in moves and t not in bot}
    for i, d in info.items():
        if i in bot or i in moves or i in top:
            continue
        cx = (d["x0"] + d["x1"]) / 2.0
        # resto abajo -> continuacion de una cabeza cortada por el borde superior
        for t, hx in heads.items():
            if hx is None:
                continue
            strict = d["y1"] == H and d["x1"] >= hx[0] - 2 and d["x0"] <= hx[1] + 2
            if strict and d["n"] <= 900:
                moves[i] = -H
                break
    if not moves:
        return arr, 0, 0
    ext_top = ext_bot = 0
    for i, dy in moves.items():
        d = info[i]
        if dy > 0:
            ext_bot = max(ext_bot, d["y1"] + dy - H)
        else:
            ext_top = max(ext_top, -(d["y0"] + dy))
    H2 = H + ext_top + ext_bot
    out = np.zeros((H2, W, 4), dtype=np.uint8)
    moved = np.zeros((H, W), dtype=bool)
    for i, dy in moves.items():
        sel = lab == i
        ys, xs = np.nonzero(sel)
        out[ys + dy + ext_top, xs] = arr[ys, xs]
        moved |= sel
    keep = mask & ~moved
    ys, xs = np.nonzero(keep)
    out[ys + ext_top, xs] = arr[ys, xs]
    log.append("%d pieza(s) reubicadas (+%d abajo, +%d arriba)" % (len(moves), ext_bot, ext_top))
    return out, ext_top, ext_bot


def split_cells(arr):
    """Detecta el ancho de celda (todas las celdas iguales). Devuelve lista de (x0,x1)."""
    H, W = arr.shape[:2]
    mask = arr[:, :, 3] > 0
    lab, n = components(mask, grow=2)
    objs = ndi.find_objects(lab)
    big = []
    for i, s in enumerate(objs, start=1):
        if s is None:
            continue
        if (lab[s] == i).sum() >= 120:
            big.append((s[1].start, s[1].stop))
    if not big:
        return [(0, W)], True
    best = None
    for w in range(8, W + 1, 4):
        if W % w:
            continue
        ncell = W // w
        ok = True
        occupied = [False] * ncell
        for x0, x1 in big:
            c0, c1 = x0 // w, (x1 - 1) // w
            if c0 != c1:
                ok = False
                break
            occupied[c0] = True
        if ok and all(occupied):
            best = w
            break
    if best is None:
        return [(0, W)], False
    return [(c * best, (c + 1) * best) for c in range(W // best)], True


def classify_cell(sub):
    m = sub[:, :, 3] > 0
    if not m.any():
        return None
    rgb = sub[:, :, :3][m]
    scores = {}
    for g, keys in GKEYS.items():
        s = 0
        for k in keys:
            s += int((rgb == k).all(1).sum())
        scores[g] = s
    g = max(scores, key=scores.get)
    return g if scores[g] >= 12 else None


def crop_rows(arr):
    m = arr[:, :, 3] > 0
    rows = np.nonzero(m.any(1))[0]
    if len(rows) == 0:
        return arr, 0
    return arr[rows[0]:rows[-1] + 1], int(rows[0])


# --------------------------------------------------------------------------
def main(src, dst):
    files = sorted(glob.glob(os.path.join(src, "*.png")))
    os.makedirs(dst, exist_ok=True)
    manifest = {}
    report = []
    per_group = {g: [] for g, _ in GROUPS}
    weapons = []
    for f in files:
        name = os.path.basename(f)[:-4]
        sold = is_soldier_file(name)
        weap = is_weapon_file(name)
        if not (sold or weap):
            continue
        arr = np.array(Image.open(f).convert("RGBA"))
        H0, W0 = arr.shape[:2]
        log = []
        if sold:
            arr2, et, eb = unwrap(arr, log)
        else:
            arr2, et, eb = arr, 0, 0
        cells = [(0, arr2.shape[1])]
        ok = True
        if sold:
            cells, ok = split_cells(arr2)
        if not ok:
            log.append("AVISO: no se pudo detectar el ancho de celda")
        entry = dict(origen=os.path.basename(f), tam_orig=[W0, H0], celdas=len(cells),
                     ancho_celda=cells[0][1] - cells[0][0], reubicado=log)
        if weap:
            img = Image.fromarray(arr2)
            weapons.append((name, img))
            manifest[name] = entry
            continue
        # clasificar por celda
        cls = [classify_cell(arr2[:, x0:x1]) for x0, x1 in cells]
        cnt = {}
        for c in cls:
            if c:
                cnt[c] = cnt.get(c, 0) + 1
        if not cnt:
            report.append("SIN PALETA: " + name)
            continue
        major = max(cnt, key=cnt.get)
        cls = [c or major for c in cls]
        for g in sorted(set(cls)):
            idx = [i for i, c in enumerate(cls) if c == g]
            parts = [arr2[:, cells[i][0]:cells[i][1]] for i in idx]
            strip = np.concatenate(parts, axis=1)
            full, yoff = crop_rows(strip)
            nm = name if len(set(cls)) == 1 else name + "__parte_" + g
            per_group[g].append((nm, Image.fromarray(full), dict(entry, frames=len(idx), y_off=yoff,
                                                                   lienzo_h=strip.shape[0])))
    # escribir
    sheets = {}
    for g, items in per_group.items():
        if not items:
            continue
        gd = os.path.join(dst, g)
        os.makedirs(os.path.join(gd, "animaciones"), exist_ok=True)
        for nm, img, ent in items:
            img.save(os.path.join(gd, "animaciones", nm + ".png"))
            manifest.setdefault(g, {})[nm] = ent
        # hoja combinada: una fila por animacion
        gap = 4
        W = max(im.width for _, im, _ in items)
        Ht = sum(im.height + gap for _, im, _ in items)
        sheet = Image.new("RGBA", (W, Ht), (0, 0, 0, 0))
        y = 0
        rows = []
        for nm, im, ent in items:
            sheet.alpha_composite(im, (0, y))
            rows.append(dict(anim=nm, y=y, h=im.height, frames=ent["frames"],
                             ancho_celda=ent["ancho_celda"]))
            y += im.height + gap
        sheet.save(os.path.join(gd, "spritesheet_%s.png" % g))
        manifest.setdefault(g + "_filas", rows)
        # preview con etiquetas
        sc = 2
        PW = W * sc
        lab_h = 12
        P = Image.new("RGBA", (max(PW, 520), sum(im.height * sc + lab_h + 6 for _, im, _ in items)), (45, 60, 60, 255))
        d = ImageDraw.Draw(P)
        y = 0
        for nm, im, ent in items:
            d.text((2, y), nm, fill=(255, 255, 0, 255))
            P.alpha_composite(im.resize((im.width * sc, im.height * sc), Image.NEAREST), (0, y + lab_h))
            y += im.height * sc + lab_h + 6
        P.convert("RGB").save(os.path.join(gd, "_vista_previa.png"))
        sheets[g] = len(items)
    if weapons:
        wd = os.path.join(dst, "_armas_y_proyectiles")
        os.makedirs(wd, exist_ok=True)
        for nm, img in weapons:
            img.save(os.path.join(wd, nm + ".png"))
    with open(os.path.join(dst, "manifest.json"), "w", encoding="utf-8") as fh:
        json.dump(manifest, fh, indent=1, ensure_ascii=False)
    print("animaciones por tipo:", sheets)
    for r in report:
        print(r)
    # resumen de reubicaciones
    mv = [(n, e["reubicado"]) for g in per_group for (n, _, e) in per_group[g] if e["reubicado"]]
    print("%d animaciones con piezas reubicadas" % len(mv))
    return 0


if __name__ == "__main__":
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)
    sys.exit(main(sys.argv[1], sys.argv[2]))

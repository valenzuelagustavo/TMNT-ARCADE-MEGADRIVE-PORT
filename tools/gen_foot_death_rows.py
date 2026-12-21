#!/usr/bin/env python3
# (08/12) FILAS DE MUERTE de 11 cuadros para todos los foot soldiers (white, knife, yellow, gun, fan, hammer, spear).
#
# El morado y el naranja traen la muerte "del arcade" en 11 cuadros (enemy.c: deathFlyStep / deathFlyFinish):
#   0 cuerpo volando | 1 cuerpo tirado (25 ticks quieto) | 2-7 tirado con chispa / destello / anillo | 8 humo | 9 bola grande | 10 anillo
# Las demas hojas conservaban la fila vieja (cuadro 0 ya con chispa, sin "volando" ni "tirado": 4-6 cuadros, o 9 en el martillo y la
# lanza), asi que en el aire mostraban un cuadro de explosion y tirados congelaban el destello.
# Este script reemplaza la fila de muerte de cada hoja por la de 11 cuadros:
#   * white, knife, yellow, gun, fan: los 11 cuadros de la fila del NARANJA (rt/Foot_Soldier_Orange_new_sombra.png, fila 6)
#     recoloreados con los indices del traje de cada hoja. El mapa de indices sale de la fila de caida boca abajo, que es el
#     mismo dibujo en el naranja y en la otra hoja (se alinean y se cuentan los pares de indices); lo que no aparece ahi se busca
#     por color en la paleta de la hoja. gun y fan son del traje naranja y comparten paleta (PAL2): se copian tal cual.
#   * hammer, spear (traje morado, PAL2): se anteponen los cuadros 0 y 1 del morado (fila 5) a los 9 cuadros que ya traian.
# ALINEACION: un solo corrimiento por hoja (celda del donante -> celda de la hoja). white / knife / yellow: el de su fila de caida
# boca abajo (copia exacta, IoU 1.000, del naranja a (76, 88) de pies en la celda del blanco y a (0, -4) en la de 96x104);
# gun, fan, hammer, spear: el de la bola grande contra la que ya traian (IoU 1.000).
# Leer de: rt/ (yellow, gun, fan, hammer: generadas antes por gen_foot_rt_sheets.py) o de res/sprites (white, knife, spear: sin pasar
# por rt todavia). Escribe SIEMPRE en res/sprites/soldiers/ (no toca las hojas de Gustavo). Idempotente.
# Uso:  python3 tools/gen_foot_death_rows.py        (--check: solo informa)
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
RT = os.path.join(SPR, 'soldiers')      # (15/12) antes res/sprites/rt/
CHECK = '--check' in sys.argv
NF = 11
CLIP_MAX = 20


def pal_rgb(im):
    p = im.getpalette()[:48]
    return [tuple(p[i * 3:i * 3 + 3]) for i in range(16)]


def cells(a, cw, ch, row, n):
    return [a[row * ch:(row + 1) * ch, c * cw:(c + 1) * cw].copy() for c in range(n)]


def count_frames(a, cw, ch, row):
    n = 0
    for c in range(a.shape[1] // cw):
        if (a[row * ch:(row + 1) * ch, c * cw:(c + 1) * cw] > 0).any():
            n = c + 1
    return n


def best_shift(src, dst, rng=70):
    """(dy, dx) que lleva la mascara de src sobre la de dst con mas coincidencia (IoU)."""
    sy, sx = np.nonzero(src > 0)
    dm = dst > 0
    best = (-1, 0, 0)
    for dy in range(-rng, rng + 1):
        for dx in range(-rng, rng + 1):
            y, x = sy + dy, sx + dx
            ok = (y >= 0) & (y < dst.shape[0]) & (x >= 0) & (x < dst.shape[1])
            inter = int(dm[y[ok], x[ok]].sum())
            union = len(sy) + int(dm.sum()) - inter
            iou = inter / union if union else 0
            if iou > best[0]:
                best = (iou, dy, dx)
    return best


def paste(dst, src, dy, dx, what):
    H, W = dst.shape
    ys, xs = np.nonzero(src > 0)
    y, x = ys + dy, xs + dx
    out = (y < 0) | (y >= H) | (x < 0) | (x >= W)
    if out.sum() > CLIP_MAX:     # unos pocos pixeles pueden quedar afuera: la bola grande de la hoja blanca ya viene cortada por la celda
        raise SystemExit('%s: el cuadro no entra en la celda (dy %d dx %d, %d px afuera)' % (what, dy, dx, int(out.sum())))
    if out.any():
        print('    %s: %d px quedan fuera de la celda (como en la hoja original)' % (what, int(out.sum())))
    ok = ~out
    dst[y[ok], x[ok]] = src[ys[ok], xs[ok]]


def load_p(path):
    im = Image.open(path)
    assert im.mode == 'P', path
    return im, np.array(im)


def save_p(a, im, name):
    out = Image.fromarray(a, 'P')
    out.putpalette(im.getpalette()[:48])
    out.save(os.path.join(RT, name))


ORANGE_IM, ORANGE = load_p(os.path.join(RT, 'Foot_Soldier_Orange_new_sombra.png'))
PURPLE_IM, PURPLE = load_p(os.path.join(RT, 'foot_soldier_purple_13x13.png'))
OR_DEATH = cells(ORANGE, 104, 104, 6, NF)        # los 11 cuadros del naranja
OR_FACEDOWN = cells(ORANGE, 104, 104, 18, 8)     # caida boca abajo (8 primeros)
OR_FACEDOWN9 = cells(ORANGE, 104, 104, 18, 9)[8]   # y el anillo final (cuadro 8)
PU_DEATH = cells(PURPLE, 104, 104, 5, NF)

# (nombre, origen: 'rt'|'spr', cuadro, fila de muerte, fila boca abajo o None, donante)
JOBS = [
    ('foot_soldier_white_mega.png',                 'spr', (152, 96),  9, 13,   'orange'),
    ('foot_soldier_knife_mega.png',                 'spr', (96, 104),  7, 12,   'orange'),
    ('Foot_Soldier_Yellow_boomerang_sombra.png',    'rt',  (96, 104),  5, 17,   'orange'),
    ('foot_gun_gen_sombra.png',                     'rt',  (144, 104), 6, None, 'orange_same'),
    ('foot_fan_gen_sombra.png',                     'rt',  (96, 104),  6, None, 'orange_same'),
    ('foot_hammer_mega.png',                        'rt',  (112, 104), 5, None, 'purple_prepend'),
    ('foot_spear_gen.png',                          'spr', (144, 104), 6, None, 'purple_prepend'),
]


def nearest(rgb, pal):
    return min(range(1, 16), key=lambda j: sum((u - v) ** 2 for u, v in zip(pal[j], rgb)))


def color_map(tgt, tpal, cw, ch, fdrow):
    """indices del naranja -> indices del traje de la hoja destino."""
    pairs = {}
    nfd = min(8, count_frames(tgt, cw, ch, fdrow))
    tf = cells(tgt, cw, ch, fdrow, nfd)
    for k in range(nfd):
        sh = best_shift(OR_FACEDOWN[k], tf[k], 40)
        if sh[0] < 0.9:
            continue
        _, dy, dx = sh
        sy, sx = np.nonzero(OR_FACEDOWN[k] > 0)
        for y, x in zip(sy, sx):
            ty, tx = y + dy, x + dx
            if 0 <= ty < tf[k].shape[0] and 0 <= tx < tf[k].shape[1] and tf[k][ty, tx] > 0:
                key = (int(OR_FACEDOWN[k][y, x]), int(tf[k][ty, tx]))
                pairs[key] = pairs.get(key, 0) + 1
    cm = {}
    for (o, t), n in sorted(pairs.items(), key=lambda kv: -kv[1]):
        cm.setdefault(o, t)
    orp = pal_rgb(ORANGE_IM)
    used = set(int(v) for d in OR_DEATH for v in np.unique(d) if v)
    for o in sorted(used):
        if o not in cm:
            cm[o] = nearest(orp[o], tpal)
            print('    indice %d del naranja sin par en la caida: por color -> %d' % (o, cm[o]))
    return cm


# (08/12, 2) BLANCO: el mapa de la caida boca abajo no sirve para el cuerpo tirado (la espalda del naranja muestra otras partes del traje y
# quedaba gris / con manchas azules donde el blanco lleva blanco). Para el CUERPO (el cuadro 0 entero y, en los demas, los pixeles que
# son iguales a los del cuadro 1 "tirado" corrido unos pixeles) se usa un mapa por significado del traje, sacado de comparar el cuadro de pie del naranja con
# el del blanco (misma pose, IoU 0.88): capucha y pantalon (naranja 7 / 9) -> BLANCO 11, con el borde sombreado (9 pegado al rojo) -> 12;
# rojo 10 -> gris 12, rojo oscuro 11 -> 13; torso y brazos gris oscuro 14 -> azul marino 3; 13 -> 14; 12 -> 13; negro 15 -> 15;
# piel 5/6 -> 6; marron 8 -> 5. Lo que no es cuerpo (chispa, destello, anillo, humo, bola) sigue con el mapa por colores de siempre.
WHITE_BODY = ('foot_soldier_white_mega.png',)
BODY_MAP = {5: 6, 6: 6, 7: 11, 8: 5, 9: 11, 10: 12, 11: 13, 12: 13, 13: 14, 14: 3, 15: 15}


def white_body(f, ref, lut):
    out = lut[f].copy()
    if ref is None:
        body = np.ones(f.shape, bool)
    else:    # el cuerpo tirado de los cuadros 2..10 es el del cuadro 1 corrido unos pixeles (rigido): se busca el corrimiento
        cand = [(int(((f == np.roll(np.roll(ref, dy, 0), dx, 1)) & (f > 0)).sum()), dy, dx) for dy in range(-4, 5) for dx in range(-4, 5)]
        _, dy, dx = max(cand)
        body = (f == np.roll(np.roll(ref, dy, 0), dx, 1)) & (f > 0)
    near_red = np.zeros(f.shape, bool)
    for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        sh = np.roll(np.roll(f, dy, 0), dx, 1)
        near_red |= (sh == 10) | (sh == 11)
    m = np.zeros(256, np.uint8)
    for k, v in BODY_MAP.items():
        m[k] = v
    b = m[f]
    b[(f == 9) & near_red] = 12
    sel = body & (f > 0) & np.isin(f, list(BODY_MAP))
    out[sel] = b[sel]
    return out


for name, origin, (cw, ch), drow, fdrow, donor in JOBS:
    im, a = load_p(os.path.join(SPR if origin == 'spr' else RT, name))
    tpal = pal_rgb(im)
    nold = count_frames(a, cw, ch, drow)
    old = cells(a, cw, ch, drow, nold)
    frames = [d.copy() for d in (OR_DEATH if donor.startswith('orange') else PU_DEATH)]
    if fdrow is not None:
        n = count_frames(a, cw, ch, fdrow)
        fd = cells(a, cw, ch, fdrow, n)
        iou, dy, dx = best_shift(OR_FACEDOWN[7], fd[7], 70)
        how = 'caida boca abajo (cuadro 7)'
    else:
        big = max(range(nold), key=lambda k: int((old[k] > 0).sum()))
        iou, dy, dx = best_shift(frames[9], old[big], 70)
        how = 'bola grande (cuadro %d de la hoja)' % big
    print('%-42s fila %d: %2d cuadros -> %d | corrimiento por %s: IoU %.3f, (dy %d, dx %d)' % (name, drow, nold, NF, how, iou, dy, dx))
    if iou < 0.95:
        raise SystemExit('no coincide')
    if donor == 'orange':
        cm = color_map(a, tpal, cw, ch, fdrow)
        print('    mapa naranja->hoja:', {k: v for k, v in cm.items() if k != v})
        lut = np.zeros(256, np.uint8)
        for k, v in cm.items():
            lut[k] = v
        if name in WHITE_BODY:
            frames = [white_body(f, frames[1] if k else None, lut) for k, f in enumerate(frames)]
        else:
            frames = [lut[f] for f in frames]
    elif donor == 'orange_same':
        o = frames[9]
        sy, sx = np.nonzero(o > 0)
        same = np.mean([old[big][y + dy, x + dx] == o[y, x] for y, x in zip(sy, sx)])
        print('    pixeles de la bola grande con el mismo indice: %.3f' % same)
        if same < 0.99:
            raise SystemExit('los indices de la paleta no coinciden')
    if donor == 'purple_prepend':
        # el martillo y la lanza ya traian los cuadros 2..10 del morado: se anteponen el 0 y el 1 y el resto queda como estaba
        keep = old[-9:]
        newrow = []
        for k in (0, 1):
            c = np.zeros((ch, cw), np.uint8)
            paste(c, frames[k], dy, dx, name + ' cuadro %d' % k)
            newrow.append(c)
        newrow += keep
    else:
        newrow = []
        for k in range(NF):
            c = np.zeros((ch, cw), np.uint8)
            paste(c, frames[k], dy, dx, name + ' cuadro %d' % k)
            newrow.append(c)
    W = max(a.shape[1], NF * cw)
    b = np.zeros((a.shape[0], W), np.uint8)
    b[:, :a.shape[1]] = a
    b[drow * ch:(drow + 1) * ch, :] = 0
    for k, c in enumerate(newrow):
        b[drow * ch:(drow + 1) * ch, k * cw:(k + 1) * cw] = c
    print('    px por cuadro:', [int((c > 0).sum()) for c in newrow])
    # La caida boca abajo tiene que tener los 9 cuadros (2..8) para pasar al conteo a mano de 4 ticks: la blanca solo traia 8
    # (le faltaba el anillo final): se agrega el cuadro 8 del naranja, con el mismo corrimiento y mapa de colores.
    if fdrow is not None and donor == 'orange' and count_frames(a, cw, ch, fdrow) < 9:
        c = np.zeros((ch, cw), np.uint8)
        paste(c, lut[OR_FACEDOWN9], dy, dx, name + ' boca abajo, anillo')
        b[fdrow * ch:(fdrow + 1) * ch, 8 * cw:9 * cw] = c
        print('    boca abajo: se agrega el cuadro 8 (anillo final)')
    if not CHECK:
        os.makedirs(RT, exist_ok=True)
        save_p(b, im, name)

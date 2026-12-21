#!/usr/bin/env python3
# (07/12) HOJAS "RT" (runtime) de los foot soldiers y de la llave hacia la pantalla.
#
# Las hojas nuevas de Gustavo (*_sombra.png, foot_hammer_gen.png, foot_scale_*.png) traen la sombra en trama (dither)
# pero con los INDICES de la paleta en otro orden que el del juego: 7 y 8 cruzados (855b35 <-> f79c00) y, en el morado,
# 1 y 3 tambien (480091 <-> b66dff). rescomp no remapea: conserva el indice del PNG, y en pantalla el sprite se dibuja
# con la linea PAL2/PAL3 que carga enemy.c desde la hoja del morado (foot_soldier_purple_13x13.png) / del blanco
# (foot_soldier_white_mega.png). Con esos PNG tal cual, el marron y el naranja saldrian cruzados y el morado con la
# luz y la sombra al reves.
# Este script repinta cada hoja BUSCANDO CADA COLOR en la paleta del juego (por color, no por indice) y deja el
# resultado en res/sprites/soldiers/ (las hojas de Gustavo no se tocan). Un color que no este en la paleta es un error.
#   PAL2 (morado, naranja, amarillo, pistola, abanico, lanza, martillo): paleta de foot_soldier_purple_13x13.png
#   PAL3 (blanco, cuchillo):                                         paleta de foot_soldier_white_mega.png
# Ademas:
#   rt/foot_hammer_mega.png  El martillo del juego es el MORADO (el del arcade se logra con la paleta, footArcadePal).
#                            Gustavo solo redibujo con sombra en trama el naranja (foot_hammer_gen.png, que no se
#                            linkea): se lo pasa a la gama del morado (c70000->480091, ff7300->9124da, f79c00->b66dff)
#                            y los 20 px que en la hoja morada vieja eran f79c00 de verdad se respetan.
# (08/12) DESPUES de este script hay que correr tools/gen_foot_death_rows.py: reemplaza la fila de muerte (11 cuadros) en las hojas
#   rt de yellow, gun, fan y hammer (que este script regenera sin ella) y crea rt/ de white, knife y spear.
# Uso:  python3 tools/gen_foot_rt_sheets.py        (--check solo verifica, sin escribir)
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
RT = os.path.join(SPR, 'soldiers')      # (15/12) antes res/sprites/rt/
CHECK = '--check' in sys.argv


def pal_hex(im):
    p = im.getpalette()[:48]
    return ['%02x%02x%02x' % tuple(p[i * 3:i * 3 + 3]) for i in range(16)]


def load(name, base=SPR):
    return Image.open(os.path.join(base, name))


REF = {2: load('foot_soldier_purple_13x13.png', RT), 3: load('foot_soldier_white_mega.png')}
REF_PAL = {k: pal_hex(v) for k, v in REF.items()}
REF_RAW = {k: v.getpalette()[:48] for k, v in REF.items()}


def remap(im, group, extra=None):
    """Devuelve (imagen P con la paleta del grupo, {indice_viejo: indice_nuevo})."""
    src = pal_hex(im)
    ref = REF_PAL[group]
    a = np.array(im)
    lut = {}
    for i in sorted(set(int(v) for v in np.unique(a))):
        if i == 0:
            lut[0] = 0
            continue
        c = src[i]
        if extra and c in extra:
            c = extra[c]
        if c not in ref[1:]:
            raise SystemExit('color %s (indice %d) no esta en la paleta PAL%d' % (c, i, group))
        lut[i] = ref.index(c, 1)
    table = np.zeros(256, dtype=np.uint8)
    for k, v in lut.items():
        table[k] = v
    out = Image.fromarray(table[a], 'P')
    out.putpalette(REF_RAW[group])
    return out, lut


def compatible(im, group):
    a = np.array(im)
    src, ref = pal_hex(im), REF_PAL[group]
    return all(src[int(i)] == ref[int(i)] for i in np.unique(a) if i)


# (archivo de Gustavo, grupo de paleta, tamano de cuadro en px o None si no hay grilla de animaciones)
JOBS = [
    ('Foot_Soldier_Orange_new_sombra.png', 2, (104, 104)),
    ('Foot_Soldier_Yellow_boomerang_sombra.png', 2, (96, 104)),
    ('foot_gun_gen_sombra.png', 2, (144, 104)),
    ('foot_fan_gen_sombra.png', 2, (96, 104)),
    ('foot_scale_purple.png', 2, None),
    ('foot_scale_throw_orange.png', 2, None),
    ('foot_scale_throw_yellow.png', 2, None),
]
STRAY_MAX_PX = 30   # una celda con <= 30 px opacos y la de su izquierda vacia es una mancha suelta, no un cuadro


def clean_stray(out, cell):
    """Borra manchas sueltas (rescomp contaria la celda como un cuadro mas de la animacion y la fila crece)."""
    cw, ch = cell
    a = np.array(out)
    H, W = a.shape
    erased = []
    for r in range(H // ch):
        for c in range(1, W // cw):
            blk = a[r * ch:(r + 1) * ch, c * cw:(c + 1) * cw]
            n = int((blk > 0).sum())
            if 0 < n <= STRAY_MAX_PX and not (a[r * ch:(r + 1) * ch, (c - 1) * cw:c * cw] > 0).any():
                blk[:] = 0
                erased.append((r, c, n))
    res = Image.fromarray(a, 'P')
    res.putpalette(REF_RAW[2])
    return res, erased

# Ya vienen con los indices del juego: se linkean tal cual (solo se verifica).
AS_IS = [('foot_soldier_white_mega.png', 3), ('foot_soldier_knife_mega.png', 3), ('foot_scale_throw_white.png', 3),
         ('foot_spear_gen.png', 2), ('foot_spear_fx.png', 2), ('foot_soldier_purple_13x13.png', 2)]
IN_SOLDIERS = ('foot_scale_throw_white.png', 'foot_soldier_purple_13x13.png')   # (15/12) estas dos viven en res/sprites/soldiers/

if not CHECK:
    os.makedirs(RT, exist_ok=True)

for name, g in AS_IS:
    print('%-46s PAL%d  %s' % (name, g, 'OK (indices del juego, sin cambios)' if compatible(load(name, RT if name in IN_SOLDIERS else SPR), g)
                               else 'NO COINCIDE con la paleta del juego'))

for name, g, cell in JOBS:
    im = load(name)
    if im.size[0] % 8 or im.size[1] % 8:
        raise SystemExit(name + ': el tamano no es multiplo de 8')
    out, lut = remap(im, g)
    moved = {k: v for k, v in lut.items() if k != v}
    print('%-46s PAL%d  %s  indices movidos: %s' % (name, g, im.size, moved or 'ninguno'))
    if cell:
        out, erased = clean_stray(out, cell)
        if erased:
            print('    OJO: manchas sueltas borradas (fila, columna, px): %s -- limpiarlas tambien en la hoja de origen' % erased)
    if not CHECK:
        out.save(os.path.join(RT, name))

# Martillo morado con sombra en trama, a partir del naranja nuevo.
gen = load('foot_hammer_gen.png')
mega = load('foot_hammer_mega.png')
TO_PURPLE = {'c70000': '480091', 'ff7300': '9124da', 'f79c00': 'b66dff'}
out, lut = remap(gen, 2, TO_PURPLE)
ag, am = np.array(gen), np.array(mega)
amb = (ag > 0) & (am > 0) & (np.array(pal_hex(gen))[ag] == 'f79c00') & (np.array(pal_hex(mega))[am] == 'f79c00')
ao = np.array(out)
ao[amb] = REF_PAL[2].index('f79c00', 1)
out2 = Image.fromarray(ao, 'P')
out2.putpalette(REF_RAW[2])
print('%-46s PAL2  %s  (px f79c00 respetados: %d)' % ('rt/foot_hammer_mega.png', out2.size, int(amb.sum())))
if not CHECK:
    out2.save(os.path.join(RT, 'foot_hammer_mega.png'))

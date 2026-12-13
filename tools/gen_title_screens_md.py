#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_title_screens_md.py (13/12) -- la PRIMERA pantalla del titulo (banner que cae, logo, copyright y Konami) con "TURTLES MD".

Las ROM en espanol y portugues ya llevaban "TURTLES MD" en el menu de jugadores (lang/md/title_menu_bg.png,
tools/gen_title_menu_md.py) y en la seleccion de modo (lang/md/ms2_bg_h.png), pero la pantalla del titulo que va ANTES
(res/intro_tmnt.res: title_banner / title_logo / title_rest, intro_arcade.c) seguia con "TURTLES GENESIS" en los tres idiomas.

Hace lo mismo que gen_title_screens.py (reutiliza sus funciones y medidas) pero leyendo el arte del artista con el logo MD,
"res/images/intro_tmnt/TELA START _MD FINAL.png" (mismo formato 320x670; el logo MD tiene el mismo tamano que el de GENESIS),
y deja SOLO estas tres imagenes en res/images/lang/md/:
    title_banner.png   320x48    title_logo.png   320x96    title_rest.png   320x96
Comprueba que los colores 1..15 sean los mismos que los de las imagenes de Genesis (comparten PAL0 con el resto del titulo).
tools/gen_lang_res.py las usa para ES y PT (EN sigue con las de genesis/).

Uso: python tools/gen_title_screens_md.py
"""
import os, sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen_title_screens as gts

IMG = os.path.join(HERE, '..', 'res', 'images')
gts.SRC = os.path.join(IMG, 'intro_tmnt', 'TELA START _MD FINAL.png')
gts.OUT = os.path.join(IMG, 'lang', 'md')
BASE = os.path.join(IMG, 'intro_tmnt', 'genesis')

im = Image.open(gts.SRC)
a = np.array(im)
assert a.shape == (670, 320), a.shape
pal = im.getpalette()[:48]
bp = Image.open(os.path.join(BASE, 'title_logo.png')).getpalette()
for i in range(1, 16):
    assert pal[i * 3:i * 3 + 3] == bp[i * 3:i * 3 + 3], 'el indice %d tiene otro color que el de Genesis' % i
pal[0:3] = pal[gts.BLUE * 3:gts.BLUE * 3 + 3]          # el 0 pasa a ser el celeste
a = np.where(a == gts.BLUE, 0, a)
s1 = a[gts.S1_Y:gts.S1_Y + 224].copy()
s2 = a[gts.S2_Y:gts.S2_Y + 224]
assert not s1[:1].any() and (s1[1:121] == s2[1:121]).all(), 'las pantallas 1 y 2 no coinciden arriba'

os.makedirs(gts.OUT, exist_ok=True)
banner, bmask = gts.split_banner(s1)
gts.save('title_banner.png', banner, pal)
logo = np.where(bmask, 0, s1)
logo[:gts.LOGO_Y[0]] = 0
logo[gts.LOGO_Y[1]:] = 0
assert not np.where(bmask, 0, s1)[:gts.LOGO_Y[0]].any(), 'pixeles sueltos arriba'
gts.save('title_logo.png', logo[gts.LOGO_Y[0]:gts.LOGO_Y[1]], pal)
gts.save('title_rest.png', s1[gts.REST_Y[0]:gts.REST_Y[1]], pal)

# Cuanto cambia respecto de las de Genesis (tiles distintos: ver el presupuesto de VRAM de intro_arcade.c)
for n in ('title_banner.png', 'title_logo.png', 'title_rest.png'):
    g = np.array(Image.open(os.path.join(BASE, n)))
    m = np.array(Image.open(os.path.join(gts.OUT, n)))
    print('%-17s pixeles distintos respecto de Genesis: %d' % (n, int((g != m).sum())))

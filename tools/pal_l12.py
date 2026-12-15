# -*- coding: utf-8 -*-
"""
pal_l12.py (10/12) -- la paleta PAL2 del nivel 1-2 (la sala de April).
El artista repinto April y las llamas con una paleta propia (res/sprites/april_paleta_chamas_new.png y chamas_paleta_april.png): 15 colores,
6 de los cuales NO estan en la PAL2 de los foot soldiers (que usan 14 de los 15 slots). Como PAL2 es compartida, en el 1-2 se cambian SOLO
dos slots, los que mas pesan en el arte (el blanco y el amarillo del nucleo de las llamas):
    slot 4  crema (7,7,5)    -> blanco    (7,7,7)   VDP 0x0EEE
    slot 6  amarillo (7,6,2) -> amarillo  (7,6,0)   VDP 0x00CE
(src/enemy.c: enemySetFootPal12 / enemySheetPalette). Los demas colores del arte se llevan al slot de PAL2' de color igual (9 bits) o, si no
hay, al mas cercano (rosa -> naranja, malva -> gris oscuro, beige -> crema, gris -> gris claro: unos 500 pixeles de April, 256 de las llamas).
En el resto de los niveles PAL2 sigue siendo la de siempre: ahi esas llamas se ven con el crema y el amarillo palido de antes.
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
SLOT_WHITE, SLOT_YELLOW = 4, 6


def q9(c):
    return tuple(int(v) >> 5 for v in c)


def pal_of(im):
    p = im.getpalette()
    return [tuple(p[i * 3:i * 3 + 3]) for i in range(16)]


def pal2():
    """La PAL2 de siempre (la de los foot soldiers), en RGB de 8 bits."""
    return pal_of(Image.open(os.path.join(SPR, 'soldiers', 'foot_soldier_purple_13x13.png')))


def pal2_l12(src_pal):
    """PAL2 del 1-2: la de siempre con el blanco y el amarillo del arte nuevo (src_pal) en los slots 4 y 6."""
    p = list(pal2())
    p[SLOT_WHITE] = (255, 255, 255)
    p[SLOT_YELLOW] = src_pal[7]
    assert q9(src_pal[14]) == (7, 7, 7) and q9(src_pal[7]) == (7, 6, 0), 'el arte nuevo cambio: revisar los slots'
    return p


def remap(a, src_pal):
    """Pasa los indices de 'a' (paleta src_pal) a los de PAL2'. Devuelve (indices nuevos, PAL2', lista de aproximados)."""
    dst = pal2_l12(src_pal)
    m = np.zeros(16, np.uint8)
    approx = []
    for i in range(1, 16):
        ex = [j for j in range(1, 16) if q9(dst[j]) == q9(src_pal[i])]
        if ex:
            m[i] = ex[0]
            continue
        d = sorted((sum((x - y) ** 2 for x, y in zip(q9(src_pal[i]), q9(dst[j]))), j) for j in range(1, 16))
        m[i] = d[0][1]
        approx.append((i, q9(src_pal[i]), m[i], q9(dst[m[i]])))
    return m[a], dst, approx


def save(arr, pal, path):
    im = Image.fromarray(np.ascontiguousarray(arr), 'P')
    im.putpalette([v for c in pal for v in c] + [0] * (768 - 48))
    im.save(path, transparency=0)

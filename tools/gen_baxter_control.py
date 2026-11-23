#!/usr/bin/env python3
# =============================================================================
# gen_baxter_control.py (21/11) -- sprites de la PANTALLA DE CONTROL de Baxter (garage, Mega Mode)
# =============================================================================
# Entradas (res/images/lvl_4_garage/):
#   gun_control.png   36x24: 2 cuadros de 18x24 (normal / disparo), paleta de los foot soldiers (PAL2)
#   mira_baxter.png   64x31: 2 cuadros de 32x31 (apuntando blanca / disparo roja)
#   baxter_fly_control.png  320x240: la imagen (se usa tal cual, IMAGE bxc_overlay)
# Salidas (res/sprites/):
#   bxc_gun.png    2 cuadros de 24x24 (el cuadro de 18 va pegado a la IZQUIERDA de la celda), paleta original
#   bxc_orb.png    (21/11) la ESFERA que dispara la mira: 5 cuadros de 32x32, de grande a chica (30,24,18,12,6 px),
#                  en la paleta de la imagen (PAL3): borde rojo (8), relleno amarillo (9), centro blanco (14).
#   bxc_mira.png   2 cuadros de 32x32 (se agrega 1 fila vacia abajo), en la paleta de la IMAGEN
#                  (PAL3): el rojo y el blanco se pasan al indice mas parecido de esa paleta.
# Uso: python3 tools/gen_baxter_control.py
# =============================================================================
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
IMG = os.path.join(ROOT, 'res', 'images', 'lvl_4_garage')
SPR = os.path.join(ROOT, 'res', 'sprites')


def main():
    g = Image.open(os.path.join(IMG, 'gun_control.png'))
    assert g.mode == 'P' and g.size == (36, 24)
    out = Image.new('P', (48, 24), 0)
    out.putpalette(g.getpalette())
    for k in range(2):
        out.paste(g.crop((k * 18, 0, k * 18 + 18, 24)), (k * 24, 0))
    out.save(os.path.join(SPR, 'bxc_gun.png'), transparency=0)

    m = Image.open(os.path.join(IMG, 'mira_baxter.png'))
    assert m.mode == 'P' and m.size == (64, 31)
    ctl = Image.open(os.path.join(IMG, 'baxter_fly_control.png'))
    cp = ctl.getpalette()[:48]
    C = [tuple(cp[i * 3:i * 3 + 3]) for i in range(16)]
    mp = m.getpalette()
    # el rojo de la mira -> el rojo de la imagen (8); el blanco -> el casi blanco (14). (Por distancia de
    # color el rojo caia en un tostado: el rojo de la mira es rosado.)
    # (23/11) La imagen usa la paleta de Baxter-mosca: rojo 8 (255,24,0), amarillo 9 (255,198,0), casi blanco 14.
    RED, YEL, WHT = 8, 9, 14
    remap = {0: 0, 1: RED, 2: WHT}
    assert C[RED] == (255, 24, 0) and C[YEL] == (255, 198, 0) and C[WHT] == (255, 255, 222)
    mo = Image.new('P', (64, 32), 0)
    mo.putpalette(ctl.getpalette())
    mo.putdata([remap.get(v, 0) for v in m.getdata()] + [0] * 64)
    mo.save(os.path.join(SPR, 'bxc_mira.png'), transparency=0)
    # --- la esfera ---
    from PIL import ImageDraw
    ORB_D = (30, 24, 18, 12, 6)
    orb = Image.new('P', (32 * len(ORB_D), 32), 0)
    orb.putpalette(ctl.getpalette())
    dr = ImageDraw.Draw(orb)
    for i, d in enumerate(ORB_D):
        cx0 = i * 32 + 16
        def disc(r, col):
            dr.ellipse([cx0 - r, 16 - r, cx0 + r - 1, 16 - r + 2 * r - 1], fill=col)
        disc(d // 2, RED)
        if d >= 10: disc(max(1, d // 2 - 2), YEL)
        if d >= 6:  disc(max(1, d // 6), WHT)
    orb.save(os.path.join(SPR, 'bxc_orb.png'), transparency=0)
    print('bxc_orb.png', orb.size)
    print('bxc_gun.png', out.size, 'bxc_mira.png', mo.size, 'remap', remap)


if __name__ == '__main__':
    main()

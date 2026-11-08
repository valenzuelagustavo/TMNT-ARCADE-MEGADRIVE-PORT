# =============================================================================
# Proyectiles de los foot soldiers (cuchillo, bala del fusil, lanza) con los cuadros del
# ARCADE ripeados (res/images/rip_arcade/foot_*/foot_*_{knife,gun_shot,spear}_*.png).
# Espeja (el arcade mira a la izquierda), pasa los colores a la paleta de cada hoja (la que
# ya tiene el PNG) y alinea todos los cuadros por el ORIGEN del arcade (feet_x/feet_y del
# anims.json), asi el cuchillo/bala/lanza en vuelo y su impacto quedan en el mismo punto.
#   knife_proj_gen.png : celda 40x24  [0] vuelo [1..3] struck (3 ticks c/u)
#   foot_gun_fx.png    : celda 16x32  fila 0 vuelo | fila 1 struck 3f | fila 2 burst 3f
#   foot_spear_fx.png  : celda 96x40  [0] vuelo [1..4] struck (3 ticks c/u)
# Uso: python3 tools/gen_foot_projectiles_md.py
# =============================================================================
import json, os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
A = os.path.join(ROOT, 'res/images/rip_arcade')
S = os.path.join(ROOT, 'res/sprites')


def load(folder, name):
    im = Image.open(os.path.join(A, 'foot_%s/foot_%s_%s.png' % (folder, folder, name))).convert('RGBA')
    j = json.load(open(os.path.join(A, 'foot_%s/foot_%s_anims.json' % (folder, folder))))[name]
    cw, ch, n = j['cell_w'], j['cell_h'], j['frames']
    frames = [im.crop((i * cw, 0, (i + 1) * cw, ch)).transpose(Image.FLIP_LEFT_RIGHT) for i in range(n)]
    return frames, (cw - j['feet_x'], j['feet_y'])      # el origen en X tambien se espeja


def palette_of(path):
    im = Image.open(path)
    return im, np.array(im.getpalette()[:48], np.int32).reshape(-1, 3)


def quant(frame, pal, spear=False):
    a = np.array(frame)
    out = np.zeros(a.shape[:2], np.uint8)
    ramp = {4: 245, 12: 192, 13: 96, 14: 64, 15: 0}
    for y in range(a.shape[0]):
        for x in range(a.shape[1]):
            r, g, b, al = (int(v) for v in a[y, x])
            if al < 128: continue
            if spear:
                # el arcade la pinta azul: en la paleta de los enemigos no hay azul, va a la rampa de grises
                lum = (r * 30 + g * 59 + b * 11) // 100
                if b > r + 60: lum = 192 if g > 140 else 96             # caña: gris claro / oscuro
                elif lum >= 190: lum = 245                              # punta y brillos
                idx = min(ramp, key=lambda k: abs(ramp[k] - lum))
            else:
                d = ((pal[1:] - np.array([r, g, b])) ** 2).sum(1)
                idx = 1 + int(np.argmin(d))
            out[y, x] = idx
    return out


def place(sheet, arr, x0, y0):
    h, w = arr.shape
    sub = sheet[y0:y0 + h, x0:x0 + w]
    m = arr != 0
    sub[m] = arr[m]


def save(arr, ref, path, bak):
    if os.path.exists(path) and not os.path.exists(bak):
        os.makedirs(os.path.dirname(bak), exist_ok=True)
        open(bak, 'wb').write(open(path, 'rb').read())
    o = Image.fromarray(arr, 'P')
    o.putpalette(ref.getpalette())
    o.info['transparency'] = 0
    o.save(path, transparency=0, bits=4)


def build(name, folder_parts, cell, origin_row, cols_rows, spear=False, min_origin=None):
    ref, pal = palette_of(os.path.join(S, name))
    cw, ch = cell
    layout = []          # (frame, ox, oy, col, row)
    for part, col0, row in folder_parts:
        folder, anim = part
        frames, (ox, oy) = load(folder, anim)
        for i, f in enumerate(frames):
            layout.append((quant(f, pal, spear), ox, oy, col0 + i, row))
    # origen comun: lo bajo hasta que ningun cuadro quede cortado arriba
    O = origin_row
    for arr, ox, oy, _, _ in layout:
        O = max(O, oy)
    cols, rows = cols_rows
    sheet = np.zeros((rows * ch, cols * cw), np.uint8)
    for arr, ox, oy, c, r in layout:
        h, w = arr.shape
        x0 = c * cw + cw // 2 - ox
        y0 = r * ch + O - oy
        assert 0 <= O - oy and O - oy + h <= ch, (name, 'cuadro cortado', O, oy, h)
        assert cw // 2 - ox >= 0 and cw // 2 - ox + w <= cw, (name, 'ancho', ox, w)
        place(sheet, arr, x0, y0)
    save(sheet, ref, os.path.join(S, name), os.path.join(S, 'orig', name[:-4] + '_antes_arcade.png'))
    print('%-22s celda %dx%d  origen fila %d  %dx%d cuadros' % (name, cw, ch, O, cols, rows))


def main():
    # cuchillo: vuelo en la fila del centro (la mano) = 12, como antes
    build('knife_proj_gen.png', [(('knife', 'knife_start'), 0, 0), (('knife', 'knife_struck'), 1, 0)],
          (40, 24), 14, (4, 1))
    build('foot_gun_fx.png', [(('gun', 'gun_shot_start'), 0, 0), (('gun', 'gun_shot_struck'), 0, 1),
                              (('gun', 'gun_shot_burst'), 0, 2)], (16, 32), 24, (3, 3))
    build('foot_spear_fx.png', [(('spear', 'spear_start'), 0, 0), (('spear', 'spear_struck'), 1, 0)],
          (96, 40), 24, (5, 1), spear=True)


if __name__ == '__main__':
    main()

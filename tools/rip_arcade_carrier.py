# -*- coding: utf-8 -*-
"""
rip_arcade_carrier.py (08/11) -- los foot soldiers de la autopista que cargan el MISIL (kind 56,
anims 0x5C92A / 0x5C944) o la GOMA (kind 6A, anim 0x5C87A), sacados de la ROM del arcade con el
cuerpo y el objeto POR SEPARADO: en el arcade el cuerpo es UN sprite de 64x64 (codigos 0xC0, 0x1BF0,
0xD0, 0xE0, 0xF0, paleta 4 = el morado) y el misil / la goma son sprites de hardware aparte dentro
del mismo cuadro (misil: 2 de 32x32, codigos 0x10BC+0x1100 o 0x1104+0x1108, paleta 0xA; goma: uno de
64x64, codigo 0x13F0, paleta 9), con su propio desplazamiento. Despues el soldado tira el cohete
con start_shot (otro objeto) y sigue con las manos vacias (anim throw_low 0x54F36).

  python3 tools/rip_arcade_carrier.py [--port=DIR] [--zip=ROM]

Escribe en res/images/lvl_5_freeway/ (todo en la paleta del morado = PAL2):
  fw_thr_body.png    8x? celdas de 64x72 (pies en la fila 64, centrado), una fila por anim:
                       0 carga (C0, 1BF0)   1 apunta (D0)   2 tira (E0, F0, D40)   3 camina vacio (8)
  fw_thr_rocket.png  3 cuadros de 64x32: carga (y 74), carga (y 73), apunta
  fw_thr_tire.png    1 cuadro de 64x64
Posiciones relativas a los pies (x del borde izquierdo, y del borde de ARRIBA sobre los pies), mirando
a la izquierda: se imprimen al final y estan copiadas en level5_1.c (THR_*).
"""
import sys, struct
from pathlib import Path
import numpy as np
from PIL import Image
HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
src = open(HERE / 'rip_arcade.py', encoding='utf-8').read()
opts = [a for a in sys.argv[1:] if a.startswith('--')]
sys.argv = ['rip_arcade.py', 'x', 'x', '5', '-1'] + opts
exec(src[:src.index('out=Path(args[0])')])      # prog, draw_frame, frames_of, sprite_palettes...
pals = sprite_palettes(5)
prog = bytearray(prog)

def synth(sprites):
    """sprites = [(code, w, h, col, x, y)] -> direccion de un cuadro sintetico."""
    base = len(prog)
    lst = base + 16
    prog.extend(b'\0' * 16)
    for (code, size, col, x, y) in sprites:
        prog.extend(bytes([(size << 5) | ((code >> 8) & 0x1F), code & 0xFF, col, 0]) +
                    struct.pack('>hh', x, y))
    prog[base] = 1
    prog[base + 1] = len(sprites) - 1
    prog[base + 2:base + 6] = struct.pack('>I', lst)
    return base

def render(fa, objcol=-1):
    c = Image.new('RGBA', (320, 320), (0, 0, 0, 0))
    draw_frame(fa, objcol, pals, c, 160, 240)
    return c

S2, S4 = 3, 6          # codigos de tamano: 2x2 y 4x4 (W/H tablas del tool)
assert (W[S2], H[S2]) == (2, 2) and (W[S4], H[S4]) == (4, 4)

def body(code):
    return render(synth([(code, S4, 0x94 if code != 0xD40 else 0x84, -32, 58)]), 4 if code == 0xD40 else -1)

def cell(img, cw, ch, fx, fy):                  # recorte con los pies en (fx, fy)
    return img.crop((160 - fx, 240 - fy, 160 - fx + cw, 240 - fy + ch))

def tile_of(pairs, cw, ch, fx, fy, n):
    sheet = Image.new('RGBA', (cw * n, ch * len(pairs)), (0, 0, 0, 0))
    for r, row in enumerate(pairs):
        for k in range(n):
            sheet.alpha_composite(cell(row[min(k, len(row) - 1)], cw, ch, fx, fy), (k * cw, r * ch))
    return sheet

walk = [render(fa, 4) for fa, t in frames_of(0x547C6)]
rows = [[body(0xC0), body(0x1BF0)], [body(0xD0)], [body(0xE0), body(0xF0), body(0xD40)], walk[:8]]
sheet = tile_of(rows, 64, 72, 32, 64, 8)

# misil: 3 cuadros de 64x32; arriba-izquierda del primero (-24, 74) y del de apuntar (-40, 82)
def rocket(code_a, code_b, xa, ya):
    return render(synth([(code_a, S2, 0x8A, xa, ya), (code_b, S2, 0x8A, xa + 32, ya)]))
r0 = rocket(0x10BC, 0x1100, -24, 74)
r1 = rocket(0x10BC, 0x1100, -24, 73)
r2 = rocket(0x1104, 0x1108, -40, 82)
rk = Image.new('RGBA', (64 * 3, 32), (0, 0, 0, 0))
for k, (im, ox, oy) in enumerate(((r0, -24, 74), (r1, -24, 73), (r2, -40, 82))):
    rk.alpha_composite(im.crop((160 + ox, 240 - oy, 160 + ox + 64, 240 - oy + 32)), (k * 64, 0))
tire = render(synth([(0x13F0, S4, 0x99, 0, 0)]))
tr = tire.crop((160, 240, 160 + 64, 240 + 64))
# (el sprite de la goma se dibuja con su esquina de arriba-izquierda en (x, y) = (0, 0) -> y arriba)
tire = render(synth([(0x13F0, S4, 0x99, -32, 64)]))
tr = tire.crop((128, 176, 192, 240))

# --- a la paleta del morado (PAL2) -------------------------------------------------------------
fim = Image.open(ROOT / 'res/sprites/soldiers/foot_soldier_purple_13x13.png')
fp = fim.getpalette()[:48]
fpal = [tuple(fp[i * 3:i * 3 + 3]) for i in range(16)]
cache = {}
def to_idx(im):
    a = np.array(im)
    out = np.zeros(a.shape[:2], np.uint8)
    for y in range(a.shape[0]):
        for x in range(a.shape[1]):
            r, g, b, al = a[y, x]
            if al < 128 or (int(r), int(g), int(b)) == (90, 90, 90):   # (90,90,90) = la sombra del arcade
                continue
            key = (int(r), int(g), int(b))
            if key not in cache:
                cache[key] = min(range(1, 16), key=lambda j: sum((u - v) ** 2 for u, v in zip(fpal[j], key)))
            out[y, x] = cache[key]
    return out
def save(im, name):
    p = Image.fromarray(to_idx(im), 'P')
    p.putpalette(fim.getpalette())
    p.save(ROOT / 'res/images/lvl_5_freeway' / name)
save(sheet, 'fw_thr_body.png')
save(rk, 'fw_thr_rocket.png')
save(tr, 'fw_thr_tire.png')
print('listo: fw_thr_body (64x72, pies fila 64), fw_thr_rocket (64x32 x3), fw_thr_tire (64x64)')
print('misil: carga (-24,74) (-24,73), apunta (-40,82); goma: carga (-24,98), tira (-48,102)')
print({k: v for k, v in cache.items() if False})

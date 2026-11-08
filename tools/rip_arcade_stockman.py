# -*- coding: utf-8 -*-
"""
rip_arcade_stockman.py (08/11) -- la nave de BAXTER STOCKMAN sacada de la ROM del arcade
Mismo formato que rip_arcade_foot.py (cuadros de 10 bytes, sprites de 8 bytes del K051960).
Animaciones (tabla stockman_animations 0x015C70): 0 vuela (0x015C80), 1 suelta el Mouser
(0x015CD6), 2 golpeado (0x015D1E), 3 derrotado (0x015D34).
Paleta: los sprites usan los colores 10/11/12 del banco 3 del area; la paleta 12 la pisa el
pedido de paleta del jefe (stockman_palette 0x00C6C4, 16 colores, kind 0x043C).
Salida: res/images/rip_arcade/baxter/ (una tira por animacion, celdas iguales, pies = origen
del objeto, baxter_anims.json con la secuencia [cuadro, ticks] y _preview.png).
Uso: python3 tools/rip_arcade_stockman.py [area]
"""
import json, struct, sys
from pathlib import Path
from PIL import Image
ROOT = Path(__file__).resolve().parent.parent
PORT = Path.home() / 'mnt/Gustavo/Downloads/tmnt-port-1.0.5'
ZIP = Path.home() / 'mnt/mame/roms/tmnt.zip'
sys.path.insert(0, str(PORT / 'tools'))
import tmnt_rom as rom, tmnt_graphics as gfx
sets = rom.load_set(str(ZIP))
prog = rom.build_program(sets)
spr = gfx.sprites_for_chips(rom.build_sprites(sets), rom.build_proms(sets))
def s16(a): return struct.unpack('>h', prog[a:a + 2])[0]
def r16(a): return struct.unpack('>H', prog[a:a + 2])[0]
def r32(a): return struct.unpack('>I', prog[a:a + 4])[0]
def rgb555(v): return ((v & 31) * 255 // 31, ((v >> 5) & 31) * 255 // 31, ((v >> 10) & 31) * 255 // 31)
W = [1, 2, 1, 2, 4, 2, 4, 8]; H = [1, 1, 2, 2, 2, 4, 4, 8]
XO = [0, 1, 4, 5, 16, 17, 20, 21]; YO = [0, 2, 8, 10, 32, 34, 40, 42]
SIZES = 0x04716E
ANIMS = [('fly', 0x015C80), ('drop', 0x015CD6), ('hurt', 0x015D1E), ('defeated', 0x015D34)]

def area_palettes(area):
    bank = 3
    st = r32(0x009F56 + 4 * area); listed = r32(st + 4 * bank)
    count = (prog[0x0095D2 + bank] + 1) * 2
    pals = [[rgb555(r16(r32(listed + 4 * i) + 2 * c)) for c in range(16)] for i in range(count)]
    pals[12] = [rgb555(r16(0x00C6C4 + 2 * c)) for c in range(16)]      # paleta del jefe
    return pals

def frames_of(a):
    out = []
    while prog[a] != 0:
        out.append((a, prog[a])); a += 10 + (8 if s16(a + 8) >= 0 else 0)
    return out

def draw(fa, pals, canvas, ox, oy):
    last = prog[fa + 1]; sp = r32(fa + 2)
    for i in reversed(range(last + 1)):
        s = sp + 8 * i
        sc, code, col, flips = prog[s], prog[s + 1], prog[s + 2], prog[s + 3]
        x = s16(s + 4); y = s16(s + 6)
        sz = (sc & 0xE0) >> 5; w = W[sz]; h = H[sz]
        c = ((sc & 0x1F) << 8) | code
        c |= (col & 0x10) << 9
        pal = pals[col & 0x0F] if (col & 0x0F) < len(pals) else pals[0]
        fx = bool(flips & 0x80); fy = bool(flips & 0x40)
        if w >= 2: c &= ~1
        if h >= 2: c &= ~2
        if w >= 4: c &= ~4
        if h >= 4: c &= ~8
        if w >= 8: c &= ~0x10
        if h >= 8: c &= ~0x20
        X = ox + x; Y = oy - y
        for yy in range(h):
            for xx in range(w):
                cc = c + (XO[w - 1 - xx] if fx else XO[xx]) + (YO[h - 1 - yy] if fy else YO[yy])
                pens = gfx.sprite_pens(spr, cc)
                for py in range(16):
                    for px in range(16):
                        pen = pens[py][px] if isinstance(pens[0], (list, tuple)) else pens[py * 16 + px]
                        if pen == 0: continue
                        sx = X + xx * 16 + (15 - px if fx else px); sy = Y + yy * 16 + (15 - py if fy else py)
                        if 0 <= sx < canvas.width and 0 <= sy < canvas.height:
                            canvas.putpixel((sx, sy), pal[pen] + (255,))

def main():
    area = int(sys.argv[1]) if len(sys.argv) > 1 else 2
    pals = area_palettes(area)
    out = ROOT / 'res/images/rip_arcade/baxter'; out.mkdir(parents=True, exist_ok=True)
    info = {}; strips = []
    for name, addr in ANIMS:
        imgs = []; seq = []; seen = {}
        for fa, t in frames_of(addr):
            key = r32(fa + 2)
            if key not in seen:
                c = Image.new('RGBA', (256, 256), (0, 0, 0, 0)); draw(fa, pals, c, 128, 200)
                seen[key] = len(imgs); imgs.append(c)
            seq.append([seen[key], t])
        strips.append((name, addr, imgs, seq))
    # caja comun a TODAS las animaciones (misma celda, pies en el origen del objeto)
    x0 = y0 = 999; x1 = y1 = -1
    for _, _, imgs, _ in strips:
        for im in imgs:
            bb = im.getbbox()
            if bb: x0 = min(x0, bb[0]); y0 = min(y0, bb[1]); x1 = max(x1, bb[2]); y1 = max(y1, bb[3])
    fx = 128 - x0; fy = 200 - y0
    cw = max(128 - x0, x1 - 128) * 2; ch = fy + max(0, y1 - 200)
    cw = (cw + 7) // 8 * 8; ch = (ch + 7) // 8 * 8
    for name, addr, imgs, seq in strips:
        strip = Image.new('RGBA', (cw * len(imgs), ch), (0, 0, 0, 0))
        for i, im in enumerate(imgs):
            strip.paste(im.crop((128 - cw // 2, 200 - fy, 128 + cw // 2, 200 - fy + ch)), (i * cw, 0))
        strip.save(out / ('baxter_%s.png' % name))
        info[name] = {'rom_animation': hex(addr), 'cell_w': cw, 'cell_h': ch, 'feet_x': cw // 2, 'feet_y': fy,
                      'frames': len(imgs), 'sequence_[frame,ticks]': seq}
    json.dump(info, open(out / 'baxter_anims.json', 'w'), indent=1)
    rows = [Image.open(out / ('baxter_%s.png' % n)) for n, _ in ANIMS]
    pv = Image.new('RGBA', (max(r.width for r in rows) * 2, sum(r.height * 2 + 6 for r in rows)), (70, 70, 70, 255))
    y = 0
    for r in rows:
        r2 = r.resize((r.width * 2, r.height * 2), Image.NEAREST); pv.alpha_composite(r2, (0, y)); y += r2.height + 6
    pv.save(out / '_preview.png')
    print('celda %dx%d pies (%d,%d)' % (cw, ch, cw // 2, fy), {n: len(s) for n, _, s, _ in strips})

if __name__ == '__main__':
    main()

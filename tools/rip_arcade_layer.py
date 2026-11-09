# -*- coding: utf-8 -*-
"""
rip_arcade_layer.py (09/11) -- las CAPAS de fondo del arcade (K052109) desde la ROM, como se ripean los sprites.
Formato (decompilacion tmnt-port, symbols.txt "the layers' maps"): area_layers (ROM 01E5A0, 36 bytes por area)
da para la capa A y la B su mapa, sus bloques y el ancho del mapa en bytes. El mapa son filas de u16 (el
desplazamiento del bloque); cada bloque es 4x4 tiles: un byte de color y los 16 codigos (fila por fila). Las
filas del mapa van de abajo hacia arriba (draw_whole_layer: map -= map_width), 8 filas de 32 px.
Codigo del tile (MAME tmnt_tile_callback + los bancos del K052109, area_tile_banks ROM 00676E):
    code | ((attr & 3) << 8) | ((attr & 0x10) << 6) | (banco[(attr >> 2) & 3] << 11)
Color: paleta (attr >> 5) del banco de la capa (area_palettes 009F56: lista 1 = capa A, 2 = capa B).
    python3 tools/rip_arcade_layer.py AREA A|B SALIDA.png [--port=DIR] [--zip=ROM]
"""
import sys, struct
from pathlib import Path


def render(area, layer, port, zipf):
    sys.path.insert(0, str(Path(port) / 'tools'))
    import tmnt_rom as rom, tmnt_graphics as gfx
    from PIL import Image
    sets = rom.load_set(str(zipf))
    prog = rom.build_program(sets)
    tiles = gfx.tiles_for_chips(rom.build_tiles(sets))
    r8 = lambda a: prog[a]
    r16 = lambda a: struct.unpack('>H', prog[a:a + 2])[0]
    r32 = lambda a: struct.unpack('>I', prog[a:a + 4])[0]
    rgb = lambda v: ((v & 31) * 255 // 31, ((v >> 5) & 31) * 255 // 31, ((v >> 10) & 31) * 255 // 31)
    rec = 0x1E5A0 + 36 * area
    ax, ay, bx, by, amap, ablk, bmap, bblk = [r32(rec + 4 * i) for i in range(8)]
    aw, bw = r16(rec + 32), r16(rec + 34)
    mp, blk, w, y, lst = (amap, ablk, aw, ay, 1) if layer == 'A' else (bmap, bblk, bw, by, 2)
    plist = r32(r32(0x9F56 + 4 * area) + 4 * lst)
    pals = [[rgb(r16(r32(plist + 4 * i) + 2 * c)) for c in range(16)] for i in range(8)]
    tb = [r8(0x676E + 2 * area), r8(0x676E + 2 * area + 1)]
    bank = [tb[0] & 15, tb[0] >> 4, tb[1] & 15, tb[1] >> 4]
    ypage = (y >> 16) & 0xFF
    ncols = w // 2
    img = Image.new('RGBA', (ncols * 32, 256), (0, 0, 0, 0))
    px = img.load()
    cache = {}
    for br in range(8):
        mr = ypage * 8 - 1 - br
        for c in range(ncols):
            b = blk + r16(mp + mr * w + 2 * c)
            attr = r8(b)
            for tr in range(4):
                for tc in range(4):
                    full = r8(b + 1 + tr * 4 + tc) | ((attr & 3) << 8) | ((attr & 0x10) << 6) | (bank[(attr >> 2) & 3] << 11)
                    if full not in cache: cache[full] = gfx.tile_pens(tiles, full)
                    pens, p = cache[full], pals[attr >> 5]
                    for yy in range(8):
                        for xx in range(8):
                            if pens[yy][xx]:
                                px[c * 32 + tc * 8 + xx, br * 32 + tr * 8 + yy] = p[pens[yy][xx]] + (255,)
    return img


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    opts = dict(a[2:].split('=', 1) for a in sys.argv[1:] if a.startswith('--'))
    port = opts.get('port', str(Path.home() / 'Downloads/tmnt-port-1.0.5'))
    zipf = opts.get('zip', 'G:/mame/roms/tmnt.zip')
    im = render(int(args[0]), args[1], port, zipf)
    im.save(args[2]); print(args[2], im.size)

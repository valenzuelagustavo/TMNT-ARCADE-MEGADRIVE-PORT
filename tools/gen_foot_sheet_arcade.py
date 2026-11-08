# -*- coding: utf-8 -*-
"""
gen_foot_sheet_arcade.py (08/11) -- hoja completa de un foot soldier ripeado del arcade
=====================================================================================
Junta las tiras de tools/rip_arcade_foot.py (res/images/rip_arcade/foot_<color>/) en
UNA hoja indexada de 16 colores (indice 0 transparente):
  - celdas iguales de CELL_W x CELL_H con los pies en (FEET_X, FEET_Y);
  - una fila por animacion (el orden del json), los cuadros de izquierda a derecha;
  - paleta: los colores del arcade; si hay mas de 15 se juntan los pares mas
    parecidos empezando por los menos usados (los del cuerpo quedan exactos).
Salida: foot_<color>_sheet.png + foot_<color>_sheet.json (fila, cuadros, secuencia
[cuadro, ticks] del arcade) + foot_<color>_sheet_preview.png (con nombres).
Con --pal=PNG (08/11) usa en cambio la paleta de 16 colores de ese PNG (la del
juego): cada color del arcade va al mas parecido (indice 1..15) y la salida es
foot_<color>_sheet_md.png (+ _md.json / _md_preview.png).
Uso:  python3 tools/gen_foot_sheet_arcade.py orange [--pal=res/sprites/Foot_Soldier_Orange_new.png]
"""
import json, sys
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
ARGS = [a for a in sys.argv[1:] if not a.startswith('--')]
OPTS = dict(a[2:].split('=', 1) for a in sys.argv[1:] if a.startswith('--'))
NAME = ARGS[0] if ARGS else 'orange'
SUF = '_md' if 'pal' in OPTS else ''
D = ROOT / 'res/images/rip_arcade' / ('foot_' + NAME)


# Indices (de la paleta del juego) por color del arcade, donde no va el mas parecido.
OVERRIDE = {'orange': {
    (0xFF, 0x83, 0x00): 7,     # naranja claro -> F79C00 (el medio DE7B00 va a FF7300)
    (0xFF, 0xB4, 0x00): 6,     # brillo -> FFD642
    (0x5A, 0x5A, 0x5A): 14,    # grises: los 2 oscuros -> 404040,
    (0x62, 0x62, 0x62): 14,
    (0x83, 0x83, 0x83): 13,    #         el medio -> 606060,
    (0x9C, 0x9C, 0x9C): 12,    #         los claros -> C0C0C0
}, 'purple': {
    (0xA4, 0x00, 0xD5): 1,     # 3 morados -> los 3 del juego (480091 / 9124DA / B66DFF)
    (0xCD, 0x83, 0xFF): 2,
    (0xE6, 0x9C, 0xFF): 3,
    (0x5A, 0x5A, 0x5A): 14,    # grises como el naranja
    (0x62, 0x62, 0x62): 14,
    (0x83, 0x83, 0x83): 13,
    (0x9C, 0x9C, 0x9C): 12,
}}

# (08/11) los de arma comparten color de traje: martillo / pistola / hacha = naranja, lanza = morado.
for _k in ('hammer', 'gun', 'axe'): OVERRIDE[_k] = OVERRIDE['orange']
OVERRIDE['spear'] = OVERRIDE['purple']


def main():
    info = json.load(open(D / ('foot_%s_anims.json' % NAME)))
    names = list(info)
    fx = max(v['feet_x'] for v in info.values()); rx = max(v['cell_w'] - v['feet_x'] for v in info.values())
    fy = max(v['feet_y'] for v in info.values()); by = max(v['cell_h'] - v['feet_y'] for v in info.values())
    half = max(fx, rx); cw, ch = 2 * half, fy + by
    nmax = max(v['frames'] for v in info.values())
    sheet = Image.new('RGBA', (cw * nmax, ch * len(names)), (0, 0, 0, 0))
    meta = {'cell_w': cw, 'cell_h': ch, 'feet_x': half, 'feet_y': fy, 'rows': {}}
    for r, n in enumerate(names):
        v = info[n]
        strip = Image.open(D / ('foot_%s_%s.png' % (NAME, n))).convert('RGBA')
        for f in range(v['frames']):
            c = strip.crop((f * v['cell_w'], 0, (f + 1) * v['cell_w'], v['cell_h']))
            sheet.alpha_composite(c, (f * cw + half - v['feet_x'], r * ch + fy - v['feet_y']))
        meta['rows'][n] = {'row': r, 'frames': v['frames'], 'rom_animation': v['rom_animation'],
                           'sequence_[frame,ticks]': v['sequence_[frame,ticks]']}
    # paleta de 15 colores + transparente
    px = sheet.load(); cnt = {}
    for y in range(sheet.height):
        for x in range(sheet.width):
            p = px[x, y]
            if p[3]: cnt[p[:3]] = cnt.get(p[:3], 0) + 1
    groups = {c: [c] for c in cnt}; w = dict(cnt)
    def dist(a, b): return sum((i - j) ** 2 for i, j in zip(a, b))
    while len(w) > 15:
        ks = list(w)
        a, b = min(((x, y) for i, x in enumerate(ks) for y in ks[i + 1:]),
                   key=lambda p: dist(p[0], p[1]) * min(w[p[0]], w[p[1]]))
        keep, drop = (a, b) if w[a] >= w[b] else (b, a)
        w[keep] += w.pop(drop); groups[keep] += groups.pop(drop)
    pal = sorted(w, key=lambda c: -w[c])
    idx = {}
    for k, g in groups.items():
        for c in g: idx[c] = 1 + pal.index(k)
    if 'pal' in OPTS:
        gp = Image.open(ROOT / OPTS['pal']).getpalette()[:48]
        game = [tuple(gp[i:i + 3]) for i in range(0, 48, 3)]
        def near(c):   # distancia con peso de luminancia (verde > rojo > azul)
            return 1 + min(range(15), key=lambda i: 3 * (game[i + 1][0] - c[0]) ** 2 +
                           4 * (game[i + 1][1] - c[1]) ** 2 + 2 * (game[i + 1][2] - c[2]) ** 2)
        idx = {c: near(c) for c in cnt}
        # A mano donde el mas parecido aplasta el sombreado: el arcade tiene 3
        # naranjas y 5 grises, el juego 2 naranjas (+1 amarillo) y 3 grises.
        for c, i in OVERRIDE.get(NAME, {}).items():
            if c in idx: idx[c] = i
        pal = game[1:]
        groups = {}
        for c in cnt: groups.setdefault(game[idx[c]], []).append(c)
        for c, i in sorted(idx.items(), key=lambda x: -cnt[x[0]]):
            print('  #%02X%02X%02X (%6d px) -> %2d #%02X%02X%02X' % (c + (cnt[c], i) + game[i]))
    out = Image.new('P', sheet.size, 0); op = out.load()
    for y in range(sheet.height):
        for x in range(sheet.width):
            p = px[x, y]
            if p[3]: op[x, y] = idx[p[:3]]
    flat = ([v for v in game[0]] if 'pal' in OPTS else [255, 0, 255]) + [v for c in pal for v in c]
    out.putpalette(flat + [0] * (48 - len(flat)))
    out.save(D / ('foot_%s_sheet%s.png' % (NAME, SUF)), transparency=0, bits=4)
    meta['palette'] = ['#%02X%02X%02X' % c for c in [tuple(flat[0:3])] + pal]
    meta['merged'] = {'#%02X%02X%02X' % k: ['#%02X%02X%02X' % c for c in g if c != k]
                      for k, g in groups.items() if len(g) > 1}
    json.dump(meta, open(D / ('foot_%s_sheet%s.json' % (NAME, SUF)), 'w'), indent=1)
    # preview con nombres
    pv = Image.new('RGBA', (sheet.width + 150, sheet.height), (40, 60, 40, 255))
    out.info['transparency'] = 0
    pv.alpha_composite(out.convert('RGBA'), (150, 0)); d = ImageDraw.Draw(pv)
    for r, n in enumerate(names):
        d.text((4, r * ch + 4), '%d %s' % (r, n), fill=(255, 255, 255, 255))
    pv.save(D / ('foot_%s_sheet%s_preview.png' % (NAME, SUF)))
    print('hoja %dx%d, celdas %dx%d (%dx%d tiles), pies en (%d,%d), %d animaciones, %d colores (de %d)'
          % (sheet.width, sheet.height, cw, ch, cw // 8, ch // 8, half, fy, len(names), len(pal), len(cnt)))
    print('juntados:', meta['merged'])


if __name__ == '__main__':
    main()

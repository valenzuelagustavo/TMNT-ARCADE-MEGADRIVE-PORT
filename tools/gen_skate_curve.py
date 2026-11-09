# -*- coding: utf-8 -*-
"""
gen_skate_curve.py (09/11) -- la CURVA del final del skate, sacada de la capa A del arcade (area 6) y pegada al
final de la ruta del port (bg_skate_p.png -> bg_skate_road.png, que es lo que arma gen_level6_skate_cols.py).
En el arcade, mientras la camioneta recoge a las tortugas, la ruta da vueltas sobre su ultimo tramo y al irse
la camioneta sigue hasta la CURVA con la pared (capa A x 0xA0000.. en adelante; render: tools/rip_arcade_layer.py).
La ruta del port es la misma del arcade (misma paleta) corrida 16 px hacia arriba y con las lamparas y las rayas
en x_port = x_arcade + 60 (mod 512). Se toma el arcade desde x = CURVE_X0 (pasado a ese corrimiento la tira
empieza en la fase FASE = (CURVE_X0 + 60) % 512 de la ruta del port) hasta CURVE_X1.
Lo de abajo a la derecha de la curva es transparente (en el arcade se ve la capa B: aca el cielo).
El codigo (stage_bg: sbgCurveArm) empalma la tira cuando la columna que sigue de la ruta esta en esa fase.
    python3 tools/gen_skate_curve.py [--port=DIR] [--zip=ROM]
"""
import os, sys
from pathlib import Path
import numpy as np
from PIL import Image
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import rip_arcade_layer as ral
opts = dict(a[2:].split('=', 1) for a in sys.argv[1:] if a.startswith('--'))
PORT = opts.get('port', str(Path.home() / 'mnt/Gustavo/Downloads/tmnt-port-1.0.5'))
ZIP = opts.get('zip', str(Path.home() / 'mnt/mame/roms/tmnt.zip'))
D = HERE.parent / 'res/images/lvl_6_skate'
CURVE_X0, CURVE_X1, DY = 2564, 3244, 16
arc = ral.render(6, 'A', PORT, ZIP)
seg = np.array(arc)[DY:DY + 224, CURVE_X0:CURVE_X1]
road = Image.open(D / 'bg_skate_p.png')
pal = np.array(road.getpalette()[:48], np.int32).reshape(-1, 3)
out = np.zeros(seg.shape[:2], np.uint8)
for yy in range(seg.shape[0]):
    for xx in range(seg.shape[1]):
        r, g, b, a = (int(v) for v in seg[yy, xx])
        if a < 128: continue
        out[yy, xx] = 1 + int(((pal[1:] - (r, g, b)) ** 2).sum(1).argmin())
curve = Image.fromarray(out, 'P'); curve.putpalette(road.getpalette())
curve.save(D / 'skate_curve.png', transparency=0)
both = Image.new('P', (road.width + curve.width, road.height), 0); both.putpalette(road.getpalette())
both.paste(road, (0, 0)); both.paste(curve, (road.width, 0))
both.save(D / 'bg_skate_road.png', transparency=0)
print('curva', curve.size, 'ruta + curva', both.size, 'fase', (CURVE_X0 + 60) % 512, 'columnas de la ruta', road.width // 8)

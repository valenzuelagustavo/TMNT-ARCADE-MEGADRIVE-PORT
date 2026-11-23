#!/usr/bin/env python3
# (23/11) AHORA la fuente es baxter_fly_control_v3.png (el mismo arte repintado con la PALETA DE BAXTER-MOSCA: la del cuerpo de
# baxter_fly_gen.png, con el casi blanco en el indice 14 y el casi negro en el 15). El marco usa el indice 14.
# (21/11) Arma res/images/lvl_4_garage/baxter_fly_control.png (320x240, 16 colores, indice 0 = transparente)
# a partir de baxter_fly_control_v2.png (SOLO la parte de abajo, 240x83) + el marco de lineas blancas
# (generado aca, igual que el original: linea de arriba con marcas hacia arriba, laterales con marcas hacia afuera).
#   python3 tools/gen_baxter_control_v2.py [x0 y0 [salida]]
import sys
from PIL import Image
import numpy as np
SRC = 'res/images/lvl_4_garage/baxter_fly_control_v3.png'
OUT = 'res/images/lvl_4_garage/baxter_fly_control.png'
X0 = int(sys.argv[1]) if len(sys.argv) > 1 else 40      # x donde se pega el arte (centrado: (320-240)/2)
Y0 = int(sys.argv[2]) if len(sys.argv) > 2 else 157     # y donde se pega (igual que el original)
if len(sys.argv) > 3: OUT = sys.argv[3]
W, H = 320, 240
WHITE = 14                  # (23/11) casi blanco (255,255,222) de la paleta de Baxter-mosca (antes 15 en la paleta vieja)
src = Image.open(SRC)
assert src.mode == 'P' and src.size[0] == 240
a = np.zeros((H, W), np.uint8)
sa = np.array(src)
h = min(sa.shape[0], H - Y0)
a[Y0:Y0 + h, X0:X0 + sa.shape[1]] = sa[:h]
# --- marco (medidas del original, relativas al centro del arte: 170 -> X0 + 120 - 10 ... ver abajo) ---
cx = X0 + sa.shape[1] // 2                  # centro del arte
L, R = cx - 69, cx + 69                     # laterales (original: 101 y 239 con centro 170)
TOP = 64                                    # linea de arriba (fila)
for x in range(L + 9, R - 8):               # original: x 110..230 con L=101,R=239 -> L+9 .. R-9
    a[TOP, x] = WHITE
for x in range(L + 13, R - 8, 8):           # marcas hacia arriba cada 8 px (original: 114,122,...)
    a[TOP - 1, x] = WHITE
for y in range(73, Y0):                     # laterales hasta donde empieza el arte
    a[y, L] = WHITE
    a[y, R] = WHITE
for y in range(77, 150, 8):                 # marcas hacia afuera cada 8 px (original: y 77,85,...)
    a[y, L - 1] = WHITE
    a[y, R + 1] = WHITE
im = Image.fromarray(a, 'P')
im.putpalette(src.getpalette())
im.info['transparency'] = 0
im.save(OUT, transparency=0)
# conteo de tiles unicos (con espejos), como rescomp
def canon(t): return min(v.tobytes() for v in (t, t[:, ::-1], t[::-1, :], t[::-1, ::-1]))
u = {canon(a[y:y+8, x:x+8]) for y in range(0, H, 8) for x in range(0, W, 8)}
print('x0=%d y0=%d -> %d tiles unicos -> %s' % (X0, Y0, len(u), OUT))

# -*- coding: utf-8 -*-
# gen_factory_splinter_pal.py (23/11) -- Splinter de la fabrica (7-1) con la paleta de Gustavo
#
# Maestro: res/images/lvl_7_factory/splinter_pal_sheet.png (270x340, 16 colores con el 0 transparente): TODO el arte de
# Splinter repintado con la paleta de los foot soldiers blancos / Mousers (la franja de muestras de arriba a la izquierda
# no cuenta). Dentro del sheet:
#   (1, 15)      3 celdas de 72x64: los Mousers llevandose a Splinter (intro)   -> mousers_splinter_gen.png
#   (0, 73)      3 celdas de 56x80: Splinter suelto (las filas 0-15 de cada celda quedan vacias; ahi asoman los pies de
#                los Mousers de la fila de arriba)                               -> splinter_free_pal.png
#   (228, 5+80k) 4 cuadros de 38x75: Splinter atado (quieto + 3 de forcejeo)    -> splinter_tide_pal.png
# Despues corre tools/gen_factory_splinter.py (soga estirada, overlay de BG_A y soga de la franja del HUD) y
# tools/gen_factory_splinter_free.py (cuerpo atado y Splinter libre), que con estos *_pal.png ya NO pasan los colores a la
# paleta de las tortugas: usan la del maestro.
#
# En el juego va en PAL2 (la de los foot soldiers morados) desde que arranca Granitor (bossStart71 la carga: en la pelea no
# sale ningun foot soldier) y los Mousers del intro en PAL3, como siempre.
#
# Uso:  python3 tools/gen_factory_splinter_pal.py   (desde la raiz del proyecto)
import os
import subprocess
import sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
D = os.path.join(ROOT, "res", "images", "lvl_7_factory")


def main():
    sh = Image.open(os.path.join(D, "splinter_pal_sheet.png"))
    assert sh.mode == "P" and sh.size == (270, 340), (sh.mode, sh.size)
    pal = sh.getpalette()[:48]

    def save(img, name):
        o = Image.new("P", img.size, 0)
        o.putpalette(pal)
        o.paste(img, (0, 0))
        o.save(os.path.join(D, name), transparency=0)

    # intro
    save(sh.crop((1, 15, 1 + 72 * 3, 15 + 64)), "mousers_splinter_gen.png")
    # suelto: celdas finales de 56x80 (se limpia lo que se cuela de la fila de arriba)
    fr = sh.crop((0, 73, 168, 73 + 80))
    px = fr.load()
    for k in range(3):
        for y in range(16):
            for x in range(56):
                px[k * 56 + x, y] = 0
    save(fr, "splinter_free_pal.png")
    # atado: 4 cuadros de 38x75
    tide = Image.new("P", (38 * 4, 75), 0)
    for k in range(4):
        tide.paste(sh.crop((228, 5 + 80 * k, 228 + 38, 5 + 80 * k + 75)), (k * 38, 0))
    save(tide, "splinter_tide_pal.png")
    for tool in ("gen_factory_splinter.py", "gen_factory_splinter_free.py"):
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", tool)], cwd=ROOT)
        if r.returncode:
            raise SystemExit(tool + " fallo")
    print("ok")


if __name__ == "__main__":
    main()

# arcade_trace — medir el arcade corriendo su codigo decompilado

Herramientas para medir el comportamiento del arcade (saltos, golpes, velocidades...) con el port a PC
(`tmnt-port-1.0.5`, el codigo del arcade decompilado a C) en modo headless, frame a frame y sin emulador.
Hecho el 09/11 para el control del salto (ver DEVLOG).

1. Copiar el port a una carpeta de trabajo (`src_copy/`) y el ROM set `tmnt.zip` (MAME) a mano.
2. `trace_main.patch` es `ports/headless/main.c` + una funcion `trace_frame()` que, con `TRACE=1`, imprime por
   frame el objeto de la tortuga 1 (x, y, height, routine, state, jump_speed...). Aplicarlo sobre una copia como
   `trace_main.c` (el `#include "game.h"` va DESPUES de los demas: define un macro `music` que choca con
   `sound_chips.h`).
3. Compilar a mano con gcc (no hace falta cmake): todo `runtime/src/*.c` salvo las plataformas, `src/*.c`,
   `src/*/*.c` y `src/sound/*.c` (estos ultimos con `-Isrc/sound`, solo ellos), `-O1 -fno-strict-aliasing`,
   `-Iruntime/include -Iruntime/src -Isrc`. `extract_main.c` + `game_assets_extract()` saca los assets del ROM
   (`./extract tmnt.zip assets/`; el extractor python necesita el submodulo `tools/core`, que no viene).
4. `./trace --assets assets --script s.txt` con un script de controles (`tests/controls`, formato en
   `runtime/include/tmnt/script.h`): moneda en el frame 700, `press jump1` en el 760 y la tortuga 1 ya juega en el
   ~1650. `batch.py` arma scripts, corre y analiza (altura al apretar, estado del golpe, frames en el aire, dx).
5. 1500 frames tardan 0,3 s.

Resultados (jump_speed, height en 1/256 px; `height` entera = px):
- salto mantenido: 117,5 px / 62 frames; un toque de 2 frames: 57,5 px. La subida recta dura 16 frames SOLO con el
  boton apretado.
- golpe en el aire por ALTURA: < 56 px (Raph < 32) estado 11: sube ~28 px y avanza 2,5 px/f; 56-95 estado 9: 4 px/f,
  casi no sube; >= 96 estado 10: 2 px/f; la direccion solo da el lado al que mira. Cae con 0,25 px/f2. La X y la
  lane quedan bloqueadas durante el golpe.
`ksim3.py` simula nuestro integrador contra esas mediciones.

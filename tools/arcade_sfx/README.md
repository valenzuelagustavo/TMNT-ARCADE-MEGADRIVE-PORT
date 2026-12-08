# Renderizar un SFX del arcade a WAV (placa de sonido emulada del port de PC)

`snd.c` manda UN comando de sonido del arcade (los que el 68000 escribe en el latch 0A0008 con `queue_sound`, p. ej. 0x1A = el choque
de la camioneta, `exit_skateboard_crash_picture` en `src/scenes/area_exits.c` del port) a la placa de sonido emulada del
port de PC `tmnt-port-1.0.5` (Z80 decompilado + YM2151 + K007232 + uPD7759, mezclados como MAME) y graba N segundos a un WAV
16 bits mono (55930 Hz, la tasa del YM2151).

Cada comando se ve en el port: `grep -rn "queue_sound" src/` (el numero va en `sound = 0x..`) y el nombre del handler en
`sound_symbols.txt` (comando N = `fm_effect_handlers[N-1]` para los FM; los PCM en `src/sound/pcm_effects.c`).

## Compilar (una vez)
    pip install cmake                       # si no hay
    cp -r tmnt-port-1.0.5/{CMakeLists.txt,src,runtime,console,ports,tools,lan,tests} /tmp/tmntsrc
    cmake -S /tmp/tmntsrc -B /tmp/tmntb -DCMAKE_BUILD_TYPE=Release -DTMNT_REFERENCE_TOOLS=OFF
    make -C /tmp/tmntb -j4 tmnt_sound tmnt_runtime tmnt_extract tmnt_rom_set
    gcc -O2 -I/tmp/tmntsrc/runtime/include -I/tmp/tmntsrc/runtime/src -I/tmp/tmntsrc/src tools/arcade_sfx/snd.c -o snd \
        -Wl,--start-group /tmp/tmntb/libtmnt_{extract,rom_set,sound,runtime}.a -Wl,--end-group -lm
(el paquete 1.0.5 no trae tools/core: se saca el `include(.../reference.cmake)` con -DTMNT_REFERENCE_TOOLS=OFF.)

## Usar
    ./snd tmnt.zip assets_dir 0x1A 6 salida.wav
`tmnt.zip` es el set de MAME; la primera vez extrae los assets a `assets_dir`. Despues de un comando opcional se puede mandar un
segundo (`CMD2 FRAME`). El comando entra en el cuadro 2: el audio empieza ~0,6 s despues (el arranque del Z80); `gen_sfx_arcade.py`
recorta ese silencio.

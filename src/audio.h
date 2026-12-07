#ifndef TMNT_AUDIO_WRAP_H
#define TMNT_AUDIO_WRAP_H

// ---------------------------------------------------------------------------
// audio.h (07/12) -- envoltorio de res/audio.h (el que genera rescomp a partir de res/audio.res)
// ---------------------------------------------------------------------------
// Los .c de src/ que hacen #include "audio.h" llegan aca (src/ va antes que res/ en la ruta de busqueda); este archivo incluye el
// generado y, en la edicion LITE, UNIFICA SFX: los de abajo son el mismo sonido (o casi) y LITE guarda uno solo. Su entrada de
// audio.res se saca con tools/gen_lite_res.py (SFX_ALIAS, TIENE QUE COINCIDIR con esta lista: el script lo comprueba) y el codigo
// sigue usando el nombre de siempre. En FULL no cambia nada.
// OJO: los archivos de res/ (player.c, ...) que incluyen "audio.h" encuentran directo el generado (se busca primero en la carpeta
// del archivo): no usar ahi un nombre de esta lista.
// ---------------------------------------------------------------------------
#include "build_config.h"
#include "../res/audio.h"

#if TMNT_LITE
#define elevator_door_sfx  capsule_door_sfx       // el mismo audio (identico en el analisis de espectro y envolvente)
#define iron_ball_sfx      foot_soldier_explode   // explosion / golpe de ruido, espectro 0.99 igual
#define hydrant_sfx        hydrant_water_sfx      // el hidrante: chorro de agua, espectro 0.99 igual
#endif

#endif // TMNT_AUDIO_WRAP_H

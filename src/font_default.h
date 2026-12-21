#ifndef FONT_DEFAULT_H
#define FONT_DEFAULT_H

#include <genesis.h>
#include "lang_res.h"   // (16/12) LRESLAT: la fuente con acentos en la FULL con selector

// (23/11) La fuente por defecto de SGDK sin comprimir (res/font_raw_far.res): sube los tiles directo de la ROM,
// sin descomprimir en el heap como VDP_loadFont(&font_default, ...). Ver el comentario de font_raw_far.res.
extern const TileSet font_default_raw;
#define FONT_DEFAULT_LOAD()   VDP_loadFont(LRESLAT(font_default_raw), DMA)

#endif

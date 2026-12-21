#ifndef LANG_H
#define LANG_H

// ---------------------------------------------------------------------------
// lang.h (16/12) -- IDIOMA ELEGIDO AL INICIAR (solo la edicion FULL: TMNT_MULTILANG)
// ---------------------------------------------------------------------------
// Hasta ahora el idioma se elegia al COMPILAR (TMNT_LANG, src/text.h): una ROM por idioma. La edicion FULL
// puede llevar los tres idiomas adentro y preguntar despues del logo de SEGA (SCENE_LANGUAGE, lang_select.c):
// gameLang vale LANG_EN / LANG_ES / LANG_PT y los textos (L3 de text.h) y las imagenes con texto (globos,
// pantallas) se eligen con el en tiempo de ejecucion.
//
// LITE, MEGA5 y las ROM ES / PT (-DTMNT_LANG=1|2) siguen igual que siempre: un idioma fijo, sin selector.
// ---------------------------------------------------------------------------
#include "build_config.h"

#define LANG_EN 0
#define LANG_ES 1
#define LANG_PT 2
#define LANG_COUNT 3

#if TMNT_MULTILANG
extern u8 gameLang;          // LANG_EN / LANG_ES / LANG_PT (lang_select.c). Arranca en ingles.
// LSTATIC: en lugar de `static` en un array LOCAL (dentro de una funcion) cuyo inicializador depende del idioma (L3, LRES). En la FULL
// con selector se arma al entrar (puede usar valores de tiempo de ejecucion); en las demas ediciones es el `static const` de siempre.
#define LSTATIC
#else
#define LSTATIC static
#endif

#endif // LANG_H

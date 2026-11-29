#ifndef BUILD_CONFIG_H
#define BUILD_CONFIG_H

// ---------------------------------------------------------------------------
// build_config.h (01/11) -- EDICION del build: FULL (con mapper) o LITE (sin mapper)
// ---------------------------------------------------------------------------
// Una sola base de codigo, dos ediciones. La edicion sale del flag de SGDK
// ENABLE_BANK_SWITCH, que ponen los scripts de tools/mapper/:
//
//   build_rom_ssf.bat    -> -DENABLE_BANK_SWITCH=1 -> TMNT_FULL (mapper SSF, puede pasar de 4 MB)
//   build_rom_plain.bat  -> sin flag               -> TMNT_LITE (sin mapper, hasta 4 MB)
//
// LITE es para flash carts viejos / cartuchos sin mapper (Everdrive MD v2.6 y
// anteriores no arrancan con la cabecera SSF). El contenido "extra" que no
// entre en 4 MB se envuelve asi:
//
//   #if TMNT_FULL
//       ...escenarios nuevos, voice overs extra, etc...
//   #endif
//
// y sus recursos van en .res propios que el build LITE no incluye. Hoy las dos
// ediciones tienen el MISMO contenido (la ROM mide menos de 4 MB).
// ---------------------------------------------------------------------------
#include "genesis.h"

#if (ENABLE_BANK_SWITCH != 0)
  #define TMNT_FULL     1
  #define TMNT_LITE     0
  #define TMNT_EDITION  "FULL"
#else
  #define TMNT_FULL     0
  #define TMNT_LITE     1
  #define TMNT_EDITION  "LITE"
#endif

// (04/11) 1 = el juego arranca en la escena de prueba de Shadow/Highlight (src/sh_test.c) y
// START pasa al arranque normal. Dejar en 0 para publicar.
#ifndef TMNT_SH_TEST
#define TMNT_SH_TEST 0
#endif

// (25/11) 1 = build PARA TESTERS (tools/mapper/build_rom_tester.bat): en los niveles muestra arriba a la
// izquierda la carga de CPU ("C123 P187" = promedio y pico de los ultimos 30 cuadros, en %; mas de
// 100 = el cuadro no entra y se ve en camara lenta) y el menu dice "TESTER" junto a la version.
// Dejar en 0 para publicar: la ROM publica no cambia.
#ifndef TMNT_TESTER
#define TMNT_TESTER 0
#endif

// (29/11) IDIOMA de los textos (src/text.h): se elige al compilar con -DTMNT_LANG=1 (espanol) o 2
// (portugues); sin el flag es ingles, como siempre. Las ROM ES/PT tambien cambian las fuentes (acentos)
// y algunas imagenes (tools/gen_lang_res.py arma res/lang_assets.res segun el idioma).
#define TMNT_LANG_EN 0
#define TMNT_LANG_ES 1
#define TMNT_LANG_PT 2
#ifndef TMNT_LANG
#define TMNT_LANG TMNT_LANG_EN
#endif

#endif // BUILD_CONFIG_H

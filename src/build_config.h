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

// (12/12) Edicion MEGA5 (tools/mapper/build_rom_mega5.bat, -DTMNT_MEGA5=1 ademas de ENABLE_BANK_SWITCH=1): CON mapper SSF (TMNT_FULL = 1) pero
// con el tope en 5 MB (el tamano de la ROM que se publica para el Everdrive MD v2.6) y sin el contenido que ocupa de mas: sin modo ARCADE (ni
// selector de modo, ni la fila COLOR MODE de OPCIONES), sin hojas COMICS ni paleta MIRAGE, sin la intro cantada, sin la cutscene de la ciudad,
// sin los perfiles y con los SFX parecidos unificados. Conserva todo lo demas de FULL (voice over, nieve, dojo, skate, credito, iniciales).
//   TMNT_SLIM = recortes comunes de LITE y MEGA5 (los de LITE que son solo suyos siguen bajo `#if TMNT_LITE`).
#ifndef TMNT_MEGA5
#define TMNT_MEGA5 0
#endif
#if TMNT_MEGA5 && !TMNT_FULL
#error "TMNT_MEGA5 necesita el mapper SSF (ENABLE_BANK_SWITCH=1)"
#endif
#if TMNT_MEGA5
  #undef  TMNT_EDITION
  #define TMNT_EDITION  "MEGA5"
#endif
#define TMNT_SLIM     (TMNT_LITE || TMNT_MEGA5)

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

// (08/12) DIAGNOSTICO del cuelgue tras el game over (DEVLOG 321-322). 1 = hiscore.c NO toca la SRAM ni el bus del Z80 (hsSramIO y
// hsMedIO salen de una): la tabla queda siempre la de fabrica y no se guarda nada. Con 1 el cuelgue no se repitio en 5 pasadas
// (con la SRAM se colgaba 3 de 4), asi que la lectura paso al arranque. Por defecto 0 en todos los builds; compilar con
// -DTMNT_HS_NOSRAM=1 solo para repetir la prueba.
#ifndef TMNT_HS_NOSRAM
#define TMNT_HS_NOSRAM 0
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

// (16/12) IDIOMA ELEGIDO AL INICIAR (src/lang.h, lang_select.c): la edicion FULL lleva los tres idiomas adentro y pregunta despues
// del logo de SEGA. Solo FULL (ni LITE ni MEGA5) y solo si no se fijo un idioma al compilar (-DTMNT_LANG=1|2 sigue dando una ROM de
// un solo idioma). -DTMNT_MULTILANG=0 lo apaga. res/lang_multi.res (las imagenes ES / PT) solo entra en estas ROM.
#ifndef TMNT_MULTILANG
#define TMNT_MULTILANG (TMNT_FULL && !TMNT_MEGA5 && TMNT_LANG == TMNT_LANG_EN)   // (16/12) por defecto la FULL en ingles lleva los tres idiomas
#endif
#if TMNT_MULTILANG && (!TMNT_FULL || TMNT_MEGA5 || TMNT_LANG != TMNT_LANG_EN)
#error "TMNT_MULTILANG: solo la edicion FULL en ingles (sin -DTMNT_LANG ni MEGA5)"
#endif

#endif // BUILD_CONFIG_H

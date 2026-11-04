#ifndef SH_TEST_H
#define SH_TEST_H

#include <genesis.h>
#include "scenes.h"

// (04/11) Escena de PRUEBA del modo Shadow/Highlight del VDP (efectos tipo
// "fuego traslucido"). No forma parte del juego: se entra con TMNT_SH_TEST 1
// (src/build_config.h), que la corre antes del logo de SEGA. START sale al
// arranque normal.
SceneId showShTest(void);

#endif

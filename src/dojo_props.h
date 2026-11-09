#ifndef _DOJO_PROPS_H_
#define _DOJO_PROPS_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// UTILERIA DEL DOJO (5-2) -- 05/11
// ===========================================================================
// Tres cosas, todas en PAL0 (la del fondo): PAL2/PAL3 quedan para los enemigos.
//
//  HUECOS     Cuando los pies del que va adelante pasan el trigX de un hueco,
//             se abre (cuadro chico -> circulo negro) y de el sale un morado
//             saltando con los brazos arriba (stageSpawnHole). El hueco queda
//             abierto para siempre y la tortuga que lo pisa caminando se cae
//             (playerManholeFall, como las alcantarillas del 2-1 / 3-1).
//  CANDELABROS Parados, con la llama animada. Un golpe de tortuga los hace
//             saltar con el apagavelas: salen volando en X alejandose de la
//             tortuga y MATAN a los soldiers que cruzan (una vez cada uno), como
//             los parquimetros del 2-1. No bloquean el paso.
//  BAMBU      4 canas pegadas que salen del piso en ciclo: agujerito (aviso) ->
//             suben -> arriba -> bajan -> descanso. Si al subir hay una tortuga
//             parada encima (en el piso, no saltando) la golpean y la tumban.
//
// Sprites: tools/gen_dojo_props.py (dojo_candle / dojo_bamboo / dojo_hole,
// res/level_dojo.res). Las posiciones estan en las tablas de dojo_props.c.
// ===========================================================================
void dojoPropsInit(void);
void dojoPropsUpdate(Player** pls, u8 nPl, s16 camX);
void dojoPropsRelease(void);
// (08/11) Pelea con el jefe: con TRUE se abre una puerta visible cada 20 s y sale un soldier.
void dojoPropsBoss(bool on);
// (08/11) Pelea con el jefe: con TRUE se abre una puerta visible cada 20 s y sale un soldier.
void dojoPropsBoss(bool on);

#endif

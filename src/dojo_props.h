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
//  CANAS      (10/11) 5 lineas de 3 canas de bambu (una por punto), SOLO en el tramo
//             del fondo que marco Gustavo (x 914..1376): las 3 de una linea salen a
//             la vez (aviso -> suben -> arriba -> bajan -> descanso) y cada linea
//             sale en otro momento. Si al subir hay una tortuga parada encima (en el
//             piso, no saltando) la golpean y la tumban.
//
// Sprites: tools/gen_dojo_props.py (dojo_candle / dojo_hole), tools/gen_dojo_cane.py (dojo_cane),
// res/level_dojo.res. Las posiciones estan en las tablas de dojo_props.c.
// ===========================================================================
void dojoPropsInit(void);
void dojoPropsUpdate(Player** pls, u8 nPl, s16 camX);
void dojoPropsRelease(void);
s16  dojoPropsCamX(void);   // (10/11) camara del ultimo cuadro (la usa dojoWaveBusy)
// (10/11) Pelea con el jefe: con TRUE se abre UNA vez una puerta visible y salen 3 soldiers (no se
// vuelve a abrir). Con FALSE (el jefe murio) no sale nadie mas.
void dojoPropsBoss(bool on);
// (12/11) PARADAS OBLIGATORIAS: cada grupo de puertas y huecos es una parada (oleada STAGE_SPECIAL de
// level_dojo.c). dojoStopStart(k) arma sus puertas y huecos (salen solos, de a uno, respetando el
// tope de vivos); dojoStopPending() es TRUE mientras falte salir alguno: con los soldiers vivos
// mantiene clavada la camara. Los huecos/puertas que no son de ninguna parada siguen por posicion.
bool dojoStopStart(u8 k);
// (15/12) Se abre el hueco secreto del final (caja x0..x1, y0..y1 en el mundo): el candelabro que siga parado encima cae adentro
// pasados `delay` cuadros (en vez de quedar flotando sobre el hueco).
void dojoPropsHoleOpen(s16 x0, s16 x1, s16 y0, s16 y1, u8 delay);
bool dojoStopPending(void);

#endif

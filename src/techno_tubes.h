// ===========================================================================
// techno_tubes.h - boquillas de spray congelante del TECHNODROME (25/10, 10/11)
// ===========================================================================
// Arte: tools/gen_techno_tube.py (hoja del arcade "Enemies - Robot Enemies"),
// res/level8_1_far.res; PAL3 = paleta del foot soldier blanco (la del nivel).
//
// (10/11) REESCRITO como el arcade (objeto 0x2F de la escena 8, ver
// arcade_reverse_eng): en el piso de los triangulos hay 5 FILAS de boquillas,
// una cada 64 px (x = TT_ROW_X). Cada fila tiene sus boquillas escondidas en
// 5 lanes (parametro 0/2: lanes 24,48,72,96,120 desde el borde de abajo del
// piso; parametro 1: 12,36,60,84,108).
//   - DISPARO: una tortuga (en pie o saltando, sin estar en una reaccion de
//     golpe) a menos de 64 px A LA IZQUIERDA de la fila, en la lane de una de
//     sus boquillas (+-8), hace salir ESA boquilla. Una por fila a la vez.
//   - Sube 21 cuadros; a partir de ahi se la puede romper de un golpe; a los 31
//     cuadros tira UN solo chorro de 60 cuadros SIEMPRE HACIA LA IZQUIERDA; a
//     los 91 ya no se puede romper y se hunde en 21 (112 en total). Terminado
//     eso, la fila puede volver a disparar.
//   - (09/12) La boquilla de ABAJO de cada fila (la de lane mas grande) dispara y congela tambien a
//     la tortuga que pasa por el borde de abajo del piso (lane mayor que la suya): antes ahi no
//     llegaba ninguna (un tester pasaba "por debajo" sin que saliera ninguna boquilla).
//   - El chorro (los 72 px a la izquierda de la boquilla, +-8 de lane, hasta
//     ~70 px de alto: un saltito no lo esquiva) CONGELA a la tortuga
//     (playerFreezeHit, ANIM_FROZEN) y le saca TT_DMG barras.
//   - Si la tortuga la rompe (golpe cuando se puede), esa boquilla explota y la
//     fila ya no vuelve a disparar.
// PAL2 es la del hielo: los tubos solo se disparan cuando no queda ningun
// soldier vivo (parametro 'spawn'); ttBusy() frena la oleada siguiente.
// ===========================================================================
#ifndef _TECHNO_TUBES_H_
#define _TECHNO_TUBES_H_

#include <genesis.h>
#include "player.h"

#define TT_ROWS        5
#define TT_TRIG_DIST  64      // la tortuga dispara la fila a menos de esto a la izquierda

void ttInit(void);
// 'spawn' = TRUE mientras pueden dispararse boquillas nuevas (las que ya
// salieron terminan igual). laneB = lane del borde de abajo del piso (la de
// "lugar 0"); leadFeetX ya no se usa (queda por compatibilidad).
void ttUpdate(Player** pls, u8 nPl, s16 camX, s16 camY, s16 laneT, s16 laneB,
              s16 leadFeetX, bool spawn);
void ttRelease(void);
// TRUE mientras queda alguna boquilla afuera (el nivel no suelta la oleada
// siguiente hasta que no queda ninguna: comparten la paleta PAL2 con el hielo).
bool ttBusy(void);

#endif

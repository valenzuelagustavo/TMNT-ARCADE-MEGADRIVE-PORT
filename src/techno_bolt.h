// ===========================================================================
// techno_bolt.h - el RAYO del pod de la pared del TECHNODROME (10/11)
// ===========================================================================
// En el pasillo de arriba, en la pared de la derecha (cerca de los triangulos,
// x ~ TB_X), hay un pod que dispara un rayo hacia el piso (objeto 0x30 del
// arcade: apagado un rato al azar, prendido 60 cuadros). El rayo recorre el
// piso en el sentido de la profundidad (en pantalla, de la pared hacia abajo) y
// electrocuta (playerElectroHit) a la tortuga que lo toca. Arte:
// res/sprites/bolt_gen.png -> tools/gen_techno_bolt.py -> techno_bolt (PAL3).
//
// Arcade (arcade_reverse_eng): espera aleatoria entre 20 y 80 cuadros, prendido
// 60 cuadros (sonido 0x20), caja de ataque de +-12 px de ancho que va creciendo
// a lo largo de la profundidad (24, 58, 154, 188...) en los primeros cuadros.
// ===========================================================================
#ifndef _TECHNO_BOLT_H_
#define _TECHNO_BOLT_H_

#include <genesis.h>
#include "player.h"

#define TB_X          1392    // centro del pod / del rayo (mundo)
#define TB_TOP_Y        92    // donde empieza el rayo (debajo de la llama del pod, mundo)
#define TB_ON_T         60    // cuadros prendido
#define TB_HIT_DX       18    // media tortuga + media del rayo
#define TB_DMG           2    // barras por descarga

void tbInit(void);
// Una vez por cuadro. 'run' = FALSE apaga todo (otra fase del nivel).
// laneT = lane del borde de arriba del piso (de ahi crece el rayo).
void tbUpdate(Player** pls, u8 nPl, s16 camX, s16 camY, s16 laneT, bool run);
void tbRelease(void);

#endif

#ifndef _GLASS_FALL_H_
#define _GLASS_FALL_H_

#include <genesis.h>

// ===========================================================================
// VIDRIOS QUE CAEN (30/11): cuando se rompe una ventana (2-1 y fabrica) un sprite de pedazos de vidrio
// (48x48, un gris del fondo, PAL0) sale de la ventana en la direccion del foot soldier, cae con gravedad,
// parpadea y desaparece (GF_LIFE cuadros). Hasta GF_SLOTS a la vez; si no hay VRAM o lugar, no se muestra.
//   glassFallStart   centro de la ventana (mundo), dir = la del soldier (-1 izquierda); def = glass_fall_21 / _71
//   glassFallUpdate  una vez por frame con la camara del nivel (sx = x - camX, sy = y - camY)
//   glassFallRelease al salir del nivel
// ===========================================================================
void glassFallStart(const SpriteDefinition* def, s16 cx, s16 cy, s8 dir);
void glassFallUpdate(s16 camX, s16 camY);
void glassFallRelease(void);

#endif

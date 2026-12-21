#ifndef _HURRY_H_
#define _HURRY_H_

#include <genesis.h>

// ===========================================================================
// "HURRY UP!" (06/12) -- aviso de que hay que avanzar, para TODOS los niveles
// ===========================================================================
// Si la camara NO se mueve durante HURRY_CAM_STILL_SECS segundos aparece el cartel
// (sprite hurry_sheet, 5 cuadros animados, paleta de las tortugas PAL1) en la esquina
// superior derecha, debajo del HUD. Desaparece en cuanto la camara se mueve otra vez.
// (09/12) Tampoco sale con enemigos a la vista (enemyAnyOnScreen): la camara trabada por una oleada no lo muestra;
// los 6 s cuentan desde que el ultimo enemigo muere o sale de pantalla.
// Antes vivia solo en scenes.c (1-1); ahora lo usan el 1-1, el 1-2, el 2-1, el
// Technodrome y el motor de niveles (stage_level.c: 3-1, 4-1, 5-1, 6-1, 7-1, snow, dojo).
// Sin cartel: el 9-1 (camara fija, el jefe final) y el skate (autoScrollQ: el fondo corre
// solo, la camara no avanza nunca).
//
// Uso en cada nivel:
//   hurryReset()                          al empezar (antes del bucle; el SPR_reset de la
//                                         escena anterior ya se llevo el sprite)
//   hurryUpdate(camX, camY, active)       una vez por frame, despues de mover la camara.
//                                         active = FALSE en el jefe y en las cutscenes: el
//                                         cartel se esconde y el contador vuelve a 0.
//   hurryRelease()                        al terminar el nivel
// ===========================================================================
#define HURRY_CAM_STILL_SECS  6
#define HURRY_X               256
#define HURRY_Y               56      // (06/12) antes 40: un poco mas abajo

void hurryReset(void);
void hurryUpdate(s16 camX, s16 camY, bool active);
void hurryRelease(void);

#endif

#ifndef _PLAYER_BADGE_H_
#define _PLAYER_BADGE_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// GLOBO "nUP" AL EMPEZAR EL NIVEL (12/11)
// ===========================================================================
// Al empezar cada nivel, cada tortuga PARPADEA (el mismo parpadeo visual de
// revivir, sin invulnerabilidad) y arriba de su cabeza aparece su globo
// "1UP".."4UP" (res/images/hud/char_select_badge.png, el de la seleccion de
// personaje: fila = jugador, cuadro = tortuga, ya viene con la paleta de las
// tortugas = PAL1). Dura PB_SECS segundos y se saca solo.
//
// Uso en cada nivel:
//   playerBadgeReset()                       al empezar (antes del bucle,
//                                            junto a idleMissileReset)
//   playerBadgeUpdate(pls, nPl, camX, camY)  una vez por frame, con la camara
//                                            FINAL del frame y justo antes de
//                                            SPR_update (camY = stageCamY o la
//                                            Y de camara del nivel)
// Los sprites se sueltan solos con el SPR_reset del cambio de escena. Si no
// entran en la VRAM de sprites (modo 4 jugadores) ese globo se saltea.
// ===========================================================================
#define PB_SECS   2

void playerBadgeReset(void);
void playerBadgeUpdate(Player** pls, u8 nPl, s16 camX, s16 camY);

#endif

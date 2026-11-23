#ifndef _BAXTER_BOOM_H_
#define _BAXTER_BOOM_H_

#include <genesis.h>

// ===========================================================================
// LA EXPLOSION DE BAXTER (fw_bomb_boom, 128x128 armada con 4 cuartos de 64x64) como modulo suelto (20/11).
// Una sola a la vez. La usa la dinamita (enemy.c). Parecida a la de level5_1/level6_1/idle_missile, que
// tienen su propia copia.
//
//   baxBoomStart(cx, cy, pal, camX, camY)  cx, cy = CENTRO en mundo. FALSE si no hay VRAM (no se crea nada).
//   baxBoomUpdate(camX, camY)              una vez por cuadro; se libera sola al terminar
//   baxBoomRelease()                       la suelta ya
//   baxBoomForget()                        olvida los punteros (despues de un SPR_reset)
// ===========================================================================
#define BAXBOOM_FRAMES   8
#define BAXBOOM_TICKS    4
#define BAXBOOM_TOTAL    (BAXBOOM_FRAMES * BAXBOOM_TICKS)   // cuadros que dura
#define BAXBOOM_SIZE     128                                // ancho/alto del conjunto

bool baxBoomStart(s16 cx, s16 cy, u8 pal, s16 camX, s16 camY);
// (22/11) con otra hoja de la misma forma que fw_bomb_boom (el jefe Mouser: su paleta)
bool baxBoomStartDef(const SpriteDefinition* def, s16 cx, s16 cy, u8 pal, s16 camX, s16 camY);
void baxBoomUpdate(s16 camX, s16 camY);
void baxBoomRelease(void);
void baxBoomForget(void);
bool baxBoomActive(void);

#endif

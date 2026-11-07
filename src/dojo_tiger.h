#ifndef _DOJO_TIGER_H_
#define _DOJO_TIGER_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// PORTA TIGRE -- el tigre camuflado en las puertas del Dojo (5-2) -- 07/11
// ===========================================================================
// Recreado del video de NES. Arte: tools/gen_dojo_tiger.py (PORTA TIGRE.png),
// recursos en res/level_dojo_far.res. Las puertas son las 2 del fondo que el
// artista redibujo con el tigre pintado (calzan EXACTO con el arte: x 1319 y
// 1561, y 31, 78x80): el sprite de la puerta se dibuja encima del fondo.
//
//   PINTADO   la puerta con el tigre pintado (respira: 2 cuadros). Cuando los
//             pies del que va adelante pasan DOOR_X - TG_TRIG_DX se activa.
//   PARPADEO  se saca la puerta pintada y el tigre queda como SILUETA blanca /
//             gris que parpadea (TG_FLASH_T frames: el aviso).
//   AGAZAPADO el tigre aparece agazapado en la puerta (TG_CROUCH_T frames).
//   SALTO     sale de la puerta en arco hacia la tortuga mas cercana y cae al
//             piso en SU lane (la sombra queda en el piso).
//   CORRE     corre cruzando la pantalla (TG_RUN_PX px/f). Si tiene una tortuga
//             adelante a tiro y en su lane, SALTA en arco (embiste). Tocar al
//             tigre (corriendo o saltando, sin estar saltando uno) saca barras
//             y derriba. Sale de pantalla y desaparece.
//   GOLPES    aguanta TG_HP: al recibir un golpe parpadea naranja / verde
//             (cambio de paleta, PAL3) y sigue corriendo (no se frena).
//   MUERTE    se frena, parpadea en llamas (dojo_tflame) y desaparece.
// Cada puerta suelta un solo tigre y queda lisa (la pintura no vuelve).
// ===========================================================================

#define TG_N              2
#define TG_DOOR_Y        31       // arriba de la puerta (mundo = pantalla, camara Y = 0)
#define TG_DOOR_W        78
#define TG_DOOR_H        80
#define TG_TRIG_DX      230       // se activa con los pies del que va adelante a esto de la puerta
#define TG_SIL_DX         7       // silueta / tigre agazapado dentro de la puerta (celda de 64: -1)
#define TG_SIL_DY        18       // (celda de 64x64: bbox en (1,3), el tigre en (8,21))
#define TG_CROUCH_CX     39       // centro del tigre agazapado, desde el borde izquierdo de la puerta
#define TG_CROUCH_FEET  110       // pies del tigre agazapado (Y)

#define TG_BREATH_T      40       // frames por cuadro de la puerta pintada
#define TG_FLASH_T      110       // parpadeo de siluetas
#define TG_FLASH_STEP     8
#define TG_CROUCH_T      14

#define TG_LEAP_T        26       // salto de la puerta
#define TG_LEAP_DX       96       // cae a esto del centro de la puerta
#define TG_LEAP_PEAK     24
#define TG_RUN_PX         3       // px/f corriendo
#define TG_RUN_TICKS      5       // frames por cuadro de la corrida
#define TG_POUNCE_NEAR   92       // embiste si la tortuga esta a menos de esto adelante
#define TG_POUNCE_MIN    36
#define TG_POUNCE_DY     12
#define TG_POUNCE_T      24
#define TG_POUNCE_DX    110
#define TG_POUNCE_PEAK   30
#define TG_POUNCE_CD     70
#define TG_EXIT_MARGIN   90       // desaparece a esto fuera de pantalla

#define TG_HIT_HALF_W    30       // lo que le pega a la tortuga (X) y lo que se le puede pegar
#define TG_HIT_DY        10
#define TG_HIT_Z         28       // por encima de esto no toca (salta alto)
#define TG_RUN_DMG        1
#define TG_POUNCE_DMG     2
#define TG_BODY_HALF_W   34
#define TG_BODY_H        46

#define TG_HP             5
#define TG_SPECIAL_DMG    5
#define TG_JUMPKICK_DMG   2
#define TG_INVULN        10
#define TG_FLASH_HIT     40       // frames parpadeando de color tras un golpe
#define TG_SCORE          2

#define TG_DEATH_SLIDE   16       // frenado
#define TG_DEATH_BLINK_AT 24
#define TG_DEATH_END     70

void dojoTigerInit(void);
void dojoTigerUpdate(Player** pls, u8 nPl, s16 camX, s16 leadFeetX);
void dojoTigerRelease(void);

#endif

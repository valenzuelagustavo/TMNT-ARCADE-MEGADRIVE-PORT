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
//   PINTADO   la puerta con el tigre pintado (quieta, cuadro 0; (12/11) ya no respira). (07/11) Lo
//             activa una OLEADA del nivel (level_dojo.c, dojoTigerStart): la
//             camara queda clavada con la puerta en pantalla hasta matarlo.
//   PARPADEO  se saca la puerta pintada y el tigre queda como SILUETA blanca /
//             gris que parpadea (TG_FLASH_T frames: el aviso).
//   AGAZAPADO el tigre aparece agazapado en la puerta (TG_CROUCH_T frames).
//   SALTO     sale de la puerta en arco hacia la tortuga mas cercana y cae al
//             piso en SU lane (la sombra queda en el piso).
//   CORRE     corre cruzando la pantalla (TG_RUN_PX px/f). Si tiene una tortuga
//             adelante a tiro y en su lane, SALTA en arco (embiste). Tocar al
//             tigre (corriendo o saltando, sin estar saltando uno) saca barras
//             y derriba. (07/11) Al salir de pantalla espera TG_REENTER_T y
//             VUELVE a entrar por el mismo lado corriendo hacia el otro
//             extremo (en la lane de la tortuga mas cercana), hasta que lo maten.
//   GOLPES    (07/11) aguanta TG_HP GOLPES (cada golpe cuenta 1, sea cual
//             sea). Al recibir uno parpadea naranja / verde (cambio de paleta,
//             PAL3), RETROCEDE (TG_KNOCK_T frames; si estaba en el aire cae) y sigue corriendo en la
//             direccion que iba. (20/12) Aguanta el doble (10), retrocede ~3 veces mas lejos (~88 px) y,
//             si el retroceso lo saca de la camara, vuelve a entrar por otro punto del eje Y (como si
//             hubiera salido corriendo). Si recibe DOS GOLPES SEGUIDOS (TG_COMBO_T) al terminar de
//             retroceder SALTA sobre la tortuga que lo golpeo (la sobrevuela y cae del otro lado,
//             intocable en el aire), sigue corriendo hasta salir de la camara y vuelve por otro Y.
//             Los saltos (de la puerta y la embestida) son mas altos (TG_LEAP_PEAK / TG_POUNCE_PEAK ~80):
//             pasan por encima de una tortuga parada.
//   MUERTE    se frena, parpadea en llamas (dojo_tflame) y desaparece.
// Cada puerta suelta un solo tigre y queda lisa (la pintura no vuelve).
// ===========================================================================

#define TG_N              2
#define TG_DOOR_Y        31       // arriba de la puerta (mundo = pantalla, camara Y = 0)
#define TG_DOOR_W        78
#define TG_DOOR_H        80
#define TG_DOOR0_X     1319       // borde izquierdo de las puertas (= el arte)
#define TG_DOOR1_X     1561
#define TG_TRIG_DX      100       // la oleada se dispara con el que va adelante a esto de la puerta
#define TG_LOCK_DX      121       // camara clavada en DOOR_X - esto (la puerta en el medio)
#define TG_SIL_DX         7       // silueta / tigre agazapado dentro de la puerta (celda de 64: -1)
#define TG_SIL_DY        18       // (celda de 64x64: bbox en (1,3), el tigre en (8,21))
#define TG_CROUCH_CX     39       // centro del tigre agazapado, desde el borde izquierdo de la puerta
#define TG_CROUCH_FEET  110       // pies del tigre agazapado (Y)

#define TG_BREATH_T      40       // frames por cuadro de la puerta pintada
#define TG_FLASH_T      110       // parpadeo de siluetas
#define TG_FLASH_STEP     8
#define TG_CROUCH_T      14

#define TG_LEAP_T        30       // salto de la puerta (20/12: antes 26, el arco es mas alto)
#define TG_LEAP_DX       96       // cae a esto del centro de la puerta
#define TG_LEAP_PEAK     80       // (20/12) antes 24: ahora pasa por encima de una tortuga parada
#define TG_RUN_PX         3       // px/f corriendo
#define TG_RUN_TICKS      5       // frames por cuadro de la corrida
#define TG_POUNCE_NEAR   92       // embiste si la tortuga esta a menos de esto adelante
#define TG_POUNCE_MIN    36
#define TG_POUNCE_DY     12
#define TG_POUNCE_T      30       // (20/12) antes 24
#define TG_POUNCE_DX    110
#define TG_POUNCE_PEAK   80       // (20/12) antes 30
#define TG_POUNCE_CD     70
#define TG_EXIT_MARGIN   90       // sale de escena a esto fuera de pantalla
#define TG_REENTER_T     45       // frames afuera antes de volver a entrar
#define TG_REENTER_X     60       // vuelve a aparecer a esto fuera del borde
#define TG_REENTER_DY    28       // (20/12) vuelve a entrar en un Y al menos a esto del Y por el que salio
#define TG_WATCH_T      300       // (12/11) cuadros con enemigos vivos pero ninguno a la vista antes de sacarlos
#define TG_WATCH_MARGIN 64        // ... y cuanto afuera de la pantalla todavia cuenta como "a la vista"
#define TG_CROUCH_RETRY 150       // sin VRAM para el tigre: reintenta hasta esto y se rinde

#define TG_HIT_HALF_W    30       // lo que le pega a la tortuga (X) y lo que se le puede pegar
#define TG_HIT_DY        10
#define TG_HIT_Z         28       // por encima de esto no toca (salta alto)
#define TG_RUN_DMG        1
#define TG_POUNCE_DMG     2
#define TG_BODY_HALF_W   34
#define TG_BODY_H        46

#define TG_HP            10       // (20/12) antes 5: aguanta el doble de golpes
#define TG_KNOCK_T       22       // (07/11) retroceso al recibir un golpe (20/12: antes 14)
#define TG_KNOCK_V0       8       // px/f al empezar (frena hasta 0: ~88 px; antes 4 = ~28 px)
#define TG_COMBO_T       90       // (20/12) dos golpes dentro de esto = "seguidos": contraataca saltando sobre la tortuga
#define TG_COUNTER_BEYOND 44      // cae a esto pasando la tortuga que lo golpeo
#define TG_COUNTER_TMAX  44       // duracion maxima del salto de contraataque
#define TG_INVULN        10
#define TG_FLASH_HIT     40       // frames parpadeando de color tras un golpe
#define TG_SCORE          2

#define TG_DEATH_SLIDE   16       // frenado
#define TG_DEATH_BLINK_AT 24
#define TG_DEATH_END     70

void dojoTigerInit(void);
void dojoTigerUpdate(Player** pls, u8 nPl, s16 camX);
// (07/11) La oleada del nivel activa la puerta 'door' (0 / 1). Siempre TRUE.
bool dojoTigerStart(u8 door);
// Tigres activados que siguen en juego (la camara no se suelta).
u16  dojoTigerAlive(void);
bool dojoTigerGone(u8 door);   // (10/11) ya murio (el 2do tigre frena los huecos del piso)
void dojoTigerRelease(void);
// (17/12) Puerta pintada y silueta (cuadros fijos que SGDK no vuelve a subir) de los tigres dormidos / en el aviso: las
// devuelve en 'out' (hasta 2 por tigre) para que dojo_props.c (propsHeal) les pida volver a subir los tiles por si una
// subida se perdio. Antes (29/11) se las soltaba y recreaba: pedia VRAM de nuevo y parpadeaban.
u8 dojoTigerFixedSprites(Sprite** out);

#endif

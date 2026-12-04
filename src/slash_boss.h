#ifndef _SLASH_BOSS_H_
#define _SLASH_BOSS_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// SLASH, JEFE DE LA CLOACA (04/12) -- pelea nueva entre Baxter y la escena final del 3-1 (The Sewer)
// ===========================================================================
// Al caer Baxter (y sus Mousers) una SOMBRA entra nadando por el agua desde la derecha hasta el centro, emerge,
// sale con un salto y cae en el centro de la PLATAFORMA (el piso de arriba, el seco). Slash pelea solo ahi: nunca baja
// al agua. Hoja res/sprites/players/slash_new_13x13.png (celdas de 104x104 que miran a la DERECHA, 8 filas; la 13x13 de
// las tortugas), SPRITE slash_boss en level3_1_far.res, paleta propia en PAL3 (la de Baxter, que ya no esta).
//   fila 0 emerge (4)   1 idle (3)   2 espada (3)   3 brazo (3)   4 bola (4)   5 caminar (4)   6 bloqueo (1)   7 golpeado (1)
// Patron (inspirado en la pelea de SNES; los tiempos van en las constantes de slash_boss.c):
//   - CAMINA hacia la tortuga mas cercana que este en la plataforma (despacio: 4 cuadros de caminata, uno cada 10).
//   - ESPADA (fila 2): cerca y alineada; levanta el brazo (aviso), tajo con avance, derriba.
//   - BRAZO (fila 3): zarpazo rapido y corto, le saca una barra.
//   - BOLA RODANTE (fila 4): se enrosca, se alinea y cruza la plataforma rodando; lastima y manda a volar.
//   - BOLA DESDE ARRIBA (fila 4): salta fuera de la pantalla; su SOMBRA marca el lugar (sigue a la tortuga y despues se
//     clava) y cae encima: onda de choque que derriba a los que esten en el piso.
//   - BLOQUEO (fila 6): al recibir un golpe a veces se cubre y no recibe dano (enfriamiento de SL_BLOCK_CD cuadros).
//   - GRANADAS: si alguna tortuga esta en el AGUA (piso de abajo) tira una granada (brazo con la granada en la mano)
//     que SIGUE a la tortuga hasta caer: la explosion en el agua no se esquiva (tampoco saltando). Penaliza bajar.
//   - Dos golpes seguidos dentro de SL_COMBO_T lo hacen huir con una bola (no se lo puede trabar).
// Muerte: queda golpeado, parpadea, salta al agua hecho bola y se hunde (emerge al reves).
// Todo (golpes que da y recibe, granadas, explosiones) pasa por slUpdate: el nivel solo lo crea, lo actualiza y pregunta
// si ya se fue. No hay barra de vida en pantalla (como el resto de los jefes de este port).
// ===========================================================================

#define SL_HP           40        // golpes (patada 2, especial 4); diffBossHp lo escala por jugadores
#define SL_VRAM_RESERVE 96        // tiles libres que tienen que quedar, ademas de la hoja de Slash (granada, sombras, explosiones)

typedef enum {
    SL_INACTIVE, SL_SWIM, SL_EMERGE, SL_LEAP_IN, SL_WALK, SL_SWORD, SL_ARM, SL_THROW,
    SL_ROLL_WIND, SL_ROLL, SL_DIVE_UP, SL_DIVE_WAIT, SL_DIVE_DOWN, SL_LAND,
    SL_BLOCK, SL_HURT, SL_DYING, SL_SINK, SL_GONE
} SlState;

void slInit(void);
bool slVramFits(void);
// camX = camara; laneMin/laneMax = carriles (pies) de la plataforma; platL/platR = X de mundo hasta donde llega la
// plataforma (a la derecha del 3-1 termina en una diagonal: Slash se mueve entre las dos; el centro es donde cae);
// waterLane = carril por donde nada; waterTop = primer carril del agua (las tortugas con pies >= waterTop estan en el
// agua); music = tema del jefe (arranca al entrar)
void slSpawn(s16 camX, s16 laneMin, s16 laneMax, s16 platL, s16 platR, s16 waterLane, s16 waterTop,
             const u8* music, u16 musicVol);
void slUpdate(Player** pls, u8 nPl, s16 camX);
bool slIsDying(void);     // muriendo o ya fuera
bool slIsGone(void);
void slRelease(void);

#endif

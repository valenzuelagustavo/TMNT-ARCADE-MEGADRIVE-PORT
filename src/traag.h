#ifndef _TRAAG_H_
#define _TRAAG_H_

#include <genesis.h>
#include "traag_res.h"   // traag_boss, traag_missil, traag_explosao (rescomp)
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// GENERAL TRAAG -- jefe de la Scene 8 (el Technodrome) (27/09; 08/11 arcade)
// ===========================================================================
// (08/11) Rearmado con los datos del ARCADE (decompilacion tmnt-port 1.0.5,
// src/objects/rock_soldiers.c: "rock_soldier_technodrome", kind 1D) y sus
// cuadros sacados de la ROM (tools/rip_arcade.py + tools/gen_traag_arcade.py).
//
//   Entra por la puerta AGACHADO, despues va eligiendo MOVIDAS al azar con
//   las probabilidades del arcade segun lo que hizo antes (traagNextMove):
//     CAMINA     hacia una tortuga al azar (re-apunta cada 16 frames), un
//                tiempo al azar (24..128 frames)
//     SIGUE      camina igual, sin elegir otra tortuga
//     PARADO     24..48 frames
//     BURLA      los brazos arriba (76 frames)
//   Al terminar una movida, si tiene una tortuga ADELANTE a 70 px o mas y en
//   su lane, 1 de cada 4 veces DISPARA el MISIL (uno a la vez). (08/11) El
//   misil es el de antes: sale del cano, sube un poco y cae en arco hacia
//   adelante; revienta al tocar el piso y la explosion voltea.
//   CULATAZO   con una tortuga CERCA (60 px a los lados, 12 de lane) tira
//              cada frame una chance (de 64) que depende de los jugadores, de
//              los culatazos seguidos y de si esta debil (menos de 20 golpes):
//              se da vuelta y pega (5 variantes de tiempos, 3 cajas: arriba
//              adelante, al medio y abajo pegado al cuerpo). (14/11) Se lo puede
//              interrumpir en CUALQUIER cuadro del culatazo y no hay anti-trabado, como en el arcade.
//   GOLPEADO   cada golpe lo deja 28 frames en el cuadro amarillo, sin recibir
//              dano, y 8 mas sin poder ser golpeado. Despues sigue con otra
//              movida (y los culatazos vuelven a su chance mas alta).
//   DERROTADO  100 frames amarillo, explosiones en cadena, queda el
//              montoncito, y a los 370 frames se va.
// ===========================================================================

// Filas de la hoja (traag_res.res)
#define TRAAG_ANIM_STAND    0
#define TRAAG_ANIM_CROUCH   1
#define TRAAG_ANIM_WALK     2
#define TRAAG_ANIM_TAUNT    3
#define TRAAG_ANIM_FIRE     4
#define TRAAG_ANIM_BLOW     5
#define TRAAG_ANIM_STRUCK   6
#define TRAAG_ANIM_DEFEAT   7

#define TRAAG_FRAME_W       160
#define TRAAG_FRAME_H       112
#define TRAAG_FOOT_X         80
// (08/11) Las suelas llegan a la fila 102 de la celda (el origen del arcade es
// la 96): con 96 se lo veia una lane mas abajo de donde estaba y la tortuga
// alineada a ojo no le pegaba.
#define TRAAG_FOOT_OFFSET   102
// Arcade (body_boxes + 0x7C): medio ancho 10, alto 90. (11/12) Igual que el arcade (era 24: le pegaban 14 px mas lejos).
#define TRAAG_BODY_HALF_W    10     // hurtbox
#define TRAAG_BODY_H         90
#define TRAAG_HIT_DY_UP       5     // lane de la tortuga respecto de la suya
#define TRAAG_HIT_DY_DOWN     7
// (10/11) En el AIRE (patada en salto) el jefe casi no recibia golpes: la tortuga
// no puede alinear la lane con la misma precision mientras vuela, y el cuerpo
// (90) se quedaba corto para la patada alta. Para el que salta, mas margen.
#define TRAAG_AIR_DY_UP      14
#define TRAAG_AIR_DY_DOWN    16
#define TRAAG_AIR_BODY_H    124

// (14/11, rama bosses-arcade-exact) Arcade (rock_soldier_technodrome_start, ROM health_bars 0x28): 40 golpes + 1 por
// jugador en juego, sin escalar por dificultad. CADA golpe resta 1 (rock_soldier_struck): el especial y la patada
// voladora ya no restan 5 y 2.
#define TRAAG_HP             40
#define TRAAG_HITS_PER_PLAYER 1

// Caminata (Q8). Arcade: 1 px/f en X y 3 en lane, un frame si y otro no;
// aca X a la mitad (0,5 px/f) y lane a un cuarto (0,75 px/f).
#define TRAAG_MIN_DIST       20     // no se mete encima de la tortuga en X
#define TRAAG_AIM_EVERY      16

// Decisiones (arcade)
#define TRAAG_CLOSE_DX       60     // tortuga "cerca": a los lados ...
#define TRAAG_CLOSE_DY       12     // ... y en lane
#define TRAAG_AHEAD_DX       70     // misil: tortuga adelante a esto o mas ...
#define TRAAG_AHEAD_DY       11     // ... y en lane
#define TRAAG_FIRE_IN_16      4     // 4 de 16 al terminar una movida

// Culatazo
#define TRAAG_BLOW_DY         7     // lane que alcanza
#define TRAAG_BLOW_DMG        1
#define TRAAG_TURTLE_HALF_W  10     // la tortuga, para las cajas
#define TRAAG_TURTLE_H       56

// Golpeado
#define TRAAG_STRUCK_T       28
#define TRAAG_HIT_DELAY       8
// (14/11) Sin rachas ni "armadura" anti-trabado: en el arcade se lo interrumpe en cualquier cuadro del culatazo.

// Misil
#define MAX_TRAAG_MISSILES    2
#define MAX_TRAAG_EXPLOSIONS  2
#define TRAAG_MIS_DX         66     // sale del cano: delante de los pies ...
#define TRAAG_MIS_Z          62     // ... a esta altura
#define TRAAG_MIS_SPAWN_STEP  1     // sale con el fogonazo (cuadro 1 del disparo)
#define TRAAG_BOMB_XQ       352     // 1,375 px/f hacia adelante (como antes)
#define TRAAG_BOMB_VQ       373     // 1,46 px/f para arriba al salir
#define TRAAG_BOMB_GRAV_Q    27     // 0,104 px/f2
#define TRAAG_EXPL_HIT_T      8     // (las explosiones de la muerte no lastiman)
#define TRAAG_EXPL_HALF_W    36
#define TRAAG_EXPL_TOL_Y     16
#define TRAAG_EXPL_DMG        1
// Explosion: la de Baxter (128x128, cuartos de 64x64).
#define TRAAG_BOOM_HALF      64
#define TRAAG_BOOM_FRAMES     8
#define TRAAG_BOOM_TICKS      5

// Derrota (arcade: 100 frames, 10 explosiones cada 12, el montoncito a los
// 172 y 150 frames de escombros)
#define TRAAG_DEFEAT_WAIT   100
#define TRAAG_DEFEAT_HEAP   172
#define TRAAG_DEFEAT_END    370
#define TRAAG_DBOOMS          6
#define TRAAG_DBOOM_GAP      20
#define TRAAG_DBOOM_DZ       64

// Entrada
#define TRAAG_ENTER_X        60     // camina hasta esto antes del borde derecho
#define TRAAG_ENTER_Q       128

typedef enum {
    TRAAG_INACTIVE, TRAAG_ENTER, TRAAG_STAND, TRAAG_WALK, TRAAG_WALK_ON,
    TRAAG_TAUNT, TRAAG_FIRE, TRAAG_BLOW, TRAAG_STRUCK, TRAAG_DEATH, TRAAG_GONE
} TraagState;

// Tope caminable por X de mundo (para no meterse en la pared).
typedef s16 (*TraagTopAtFn)(s16 worldX);

typedef struct { u8 f, t; } TraagStep;

typedef struct {
    Sprite*          sprite;
    TraagState       state;
    s16              xq, yq;       // centro / pies, en 1/4 px (mundo)
    s16              camX, camY;
    s8               dir;
    s16              hp, hpMax;
    // animacion a mano (tiempos del arcade)
    const TraagStep* seq;
    u8               seqN, step, stepT;
    bool             seqLoop, seqDone;
    u8               row;
    u16              timer;
    u8               moveT;        // lo que le queda a la movida
    u8               invuln;       // hit_delay del arcade
    u8               accX, accY;
    s16              vx, vy;       // Q8 por frame (con signo)
    u8               tgt;          // tortuga a la que camina
    u8               blows;        // culatazos seguidos (0..3)
    u8               blowV;        // variante del culatazo
    u8               hitMask;      // tortugas ya golpeadas por este culatazo
    bool             fired;
    BossFlash        flashLow;     // parpadeo de vida baja
    s16              arenaLeft, arenaRight;
    s16              laneTop, laneBot;
    TraagTopAtFn     topAt;
    u16              enterHold;    // (29/10) frames agachado en la puerta
} Traag;

void traagInit(Traag* g);
// (29/10) Entrada por la PUERTA del fondo (como en el arcade): aparece
// agachado en el hueco (x, pies en footY, de mundo) `hold` frames y da los
// pasos que le faltan hasta su lugar.
void traagSpawnDoor(Traag* g, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                    TraagTopAtFn topAt, s16 x, s16 footY, u16 hold);
// Arena en X de mundo (la camara esta clavada) y franja de pies. Entra
// caminando desde la derecha. Carga PAL3.
void traagSpawn(Traag* g, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                TraagTopAtFn topAt);
void traagUpdate(Traag* g, Player** pls, u8 nPl, s16 camX, s16 camY);
bool traagCanBeHit(const Traag* g);
bool traagIsDying(const Traag* g);
bool traagIsGone(const Traag* g);
// Golpe de las tortugas. Devuelve TRUE si lo mato (killer = indice).
bool traagPlayerHits(Traag* g, Player** pls, u8 nPl, s8* killer);
void traagRelease(Traag* g);

// Misiles y explosiones (estado de modulo; traagInit las limpia).
void traagMissileUpdate(Player** pls, u8 nPl, s16 camX, s16 camY);
void traagMissileReleaseAll(void);

#endif

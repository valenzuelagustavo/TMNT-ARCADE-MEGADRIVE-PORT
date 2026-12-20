#ifndef _KRANG_H_
#define _KRANG_H_

#include <genesis.h>
#include "final_bosses.h"   // krang_boss, krang_fist, krang_head, krang_flame, krang_laserbolt, krang_eyeglow, krang_zap, krang_boom, krang_inv_bubble
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// KRANG (el cuerpo androide) — primer jefe de la sala final (9-1) (06/10)
// ===========================================================================
// Hoja krang_boss (tools/gen_krang_art.py): celdas de 144x144, pies en el borde de abajo, mira a la DERECHA. PAL2.
//
// (10/12) REHECHO con la logica del arcade, rutina por rutina: tmnt-port-1.0.5 (src/objects/krang.c, helpers.c,
// engine/sprites.c check_attacks) y los numeros de la ROM (tmnt.zip: animaciones 0x00EC98, cajas 0x053756, tablas
// 0x00E4FE / 0x00E700 / 0x00E750 / 0x00E790 / 0x00EA9E / 0x00EB1E / 0x00E48A / 0x010F1C). Ver
// arcade_reverse_eng/BOSSES_ARCADE_DATA.md. Todo en cuadros de 60 Hz y px de pantalla (la sala es 1:1 con el arcade).
//
//   ENTRADA    (la nuestra) cae del techo; al tocar el piso hace la pose de entrada del arcade (anim 2, 112
//              cuadros) sin que se le pueda pegar, y elige movida con la fila 0 (caminar).
//   CAMINAR    tres tramos (caminar hacia un objetivo AL AZAR / seguir / correr) de 24..128 cuadros. Cada 16
//              cuadros apunta al objetivo en una de 16 direcciones (2 px o 3 px corriendo, cada 2 cuadros = 1 y
//              1,5 px/cuadro, en diagonal normalizado) y mira para donde se mueve. Cada cuadro, con una tortuga
//              CERCA (|dy| < 11, |dx| < 58), 9 de 16 ataca: mitad patada, mitad lasers empinados.
//   FIN TRAMO  con una tortuga ADELANTE (|dy| < 11, del lado que mira, |dx| >= 62): 3/8 lasers medios, 3/8 lasers
//              lejos, 2/8 puno. Si no, dado de 16 contra krang_move_chances[tramo]: caminar / seguir / correr / pose.
//   POSE       anim 7, 44 cuadros (golpeable); despues lo mismo que el fin de un tramo.
//   PATADA     anim 4, 30 cuadros; dos cajas (cuadros 2-5 y 6-13). Despues: a caminar.
//   LASERS     apunta 12 cuadros (8 con menos de 30 golpes); dispara 5 RAYOS que salen de a uno cada 2 cuadros por
//              la misma recta (3 angulos), vuelan hasta el piso y el primero deja la chispa. Intocable desde que
//              dispara hasta que sale el ultimo; despues 20 cuadros quieto (golpeable) y a caminar.
//   PUNO       anim 6 (14 cuadros, golpeable) y el brazo estirado; el puno queda 8 cuadros en el brazo y despues
//              cruza la pantalla a 6,5 px/cuadro. Krang es intocable hasta que el puno sale de pantalla.
//   GOLPEADO   cada golpe resta 1; 32 cuadros intocable + 12 de hit_delay ya moviendose. Corta cualquier cosa.
//   MUERTE     shock 140 cuadros, cuerpo amarillo y 10 explosiones cada 14; queda la cabeza flotando, dice
//              "I'm invincible!" (200), baja un poco y se va volando a 5 px/cuadro.
// ===========================================================================

#define KRANG_ANIM_IDLE     0
#define KRANG_ANIM_WALK     1
#define KRANG_ANIM_KICK     2
#define KRANG_ANIM_LASER    3
#define KRANG_ANIM_ARM      4
#define KRANG_ANIM_TAUNT    5
#define KRANG_ANIM_HURT     6
#define KRANG_ANIM_DEATH    7
#define KRANG_ANIM_GROW     8     // (20/12) la entrada por el portal: 8 cuadros del normal achicados (tools/gen_krang_grow.py)

#define KRANG_FRAME_W     144
#define KRANG_FOOT_OFFSET 144
// (10/12) krang_eyeglow (16x16): el brillo de los ojos al apuntar los lasers, esquina en la celda mirando a la derecha
// (lo calcula tools/gen_krang_art.py).
#define KRANG_GLOW_X       79
#define KRANG_GLOW_Y       31
#define KRANG_MOUTH_DY    112   // (23/10) donde va la punta del globo, sobre los pies

// Golpes que aguanta (krang_appear_setup, ROM health_bars 0x34): 52 + 2 por jugador.
#define KRANG_HP           52
#define KRANG_HITS_PER_PLAYER 2

// Profundidad de los golpes de las tortugas contra Krang: la del ataque de la tortuga (4) + la de Krang (9, krang_stats).
#define KRANG_HIT_DY       13
// Profundidad de los ataques de Krang contra las tortugas: la del ataque + la de la tortuga (4).
#define KRANG_KICK_DY      12     // patada (8 + 4)
#define KRANG_FIST_DY      14     // puno (10 + 4)
#define KRANG_BOLT_DY      12     // rayos y chispa (8 + 4)
#define KRANG_TURTLE_HALF_W 12    // media caja de cuerpo de la tortuga que usa el arcade
#define KRANG_TURTLE_H     58     // alto de la tortuga para los ataques que miran la altura (PLAYER_HURT_Y0)

// Decisiones (krang_find_close_turtle / krang_find_turtle_in_front), centro a centro en pantalla
#define KRANG_CLOSE_DY     11     // |dy| < 11
#define KRANG_CLOSE_DX     58     // |dx| < 58
#define KRANG_FRONT_DX     62     // dx >= 62 del lado que mira
#define KRANG_CLOSE_KEEP    7     // con tortuga cerca: dado de 16 < 7 sigue caminando (9/16 ataca)

// Tiempos (cuadros) de las animaciones del arcade
#define KRANG_APPEAR_T    112     // anim 2
#define KRANG_POSE_T       44     // anim 7: 8 + 14 + 8 + 14
#define KRANG_KICK_T       30     // anim 4: 2 + 4 + 8 + 16
#define KRANG_AIM_T        12     // anim 5
#define KRANG_AIM_WEAK_T    8     // anim 15 (menos de KRANG_AIM_WEAK_HITS golpes)
#define KRANG_AIM_WEAK_HITS 30
#define KRANG_LASER_END_T  20     // quieto despues del ultimo rayo
#define KRANG_PUNCH_PREP_T 14     // anim 6: 5 + 8 + 1
#define KRANG_HURT_TICKS   32     // anim 8: 8 x 4
#define KRANG_HIT_DELAY    12
#define KRANG_WALK_FRAME   12     // ticks por cuadro de nuestra caminata (7 cuadros)

// Patada: anim 4, cajas (x, y, ancho, alto, prof): cuadros 2-5 (-12, 56, 9, 24, 8), cuadros 6-13 (-40, 60, 12, 26, 8).
// En px delante del centro de Krang contra el centro de la tortuga (ancho + media caja de la tortuga 12), y en altura.
#define KRANG_KICK_F1_T     2
#define KRANG_KICK_F2_T     6
#define KRANG_KICK_W2_END  14
#define KRANG_KICK_W1_MIN  (-9)
#define KRANG_KICK_W1_MAX   33
#define KRANG_KICK_W2_MIN   16
#define KRANG_KICK_W2_MAX   64
#define KRANG_KICK_W1_TOP   80    // 56 + 24
#define KRANG_KICK_W2_TOP   86    // 60 + 26
#define KRANG_KICK_DMG      2

// Rayos (krang_lasers_fire / krang_laser_*): 5, con delay 8,6,4,2,0; nacen 22 px delante y a 102 px (angulo 0) o
// 94 px (1 y 2) de altura, 2 px mas al fondo. Caja de ataque (0, 8, 4, 4, 8): centro 8 px arriba del rayo.
#define KRANG_BOLTS         5
#define KRANG_BOLT_X0      22
#define KRANG_BOLT_HALF_W   4
#define KRANG_BOLT_ATK_Y    8
#define KRANG_BOLT_ATK_H    4
#define KRANG_BOLT_DMG      2
#define KRANG_SPARK_T      26     // anim 3 de los lasers: 13 pasos de 2 cuadros
#define KRANG_SPARK_HURT_T 14     // los primeros 7 pasos pegan

// Puno (krang_start_fist / krang_fist_*): nace 69 px delante, a 50 px de altura y 2 px al fondo; 8 cuadros quieto en
// el brazo (anim 0) y despues vuela a 0x680 con su caja (0, 2, 10, 5, 10).
#define KRANG_FIST_DX      69
#define KRANG_FIST_Z       50
#define KRANG_FIST_HOLD     8
#define KRANG_FIST_Q     1664     // 6,5 px/cuadro
#define KRANG_FIST_HALF_W  10
#define KRANG_FIST_ATK_Y    2
#define KRANG_FIST_ATK_H    5
#define KRANG_FIST_DMG      2

// Entrada (la nuestra) y muerte (krang_explode / krang_escape)
// (20/12) ENTRADA por el portal (como el arcade: se materializa y crece, no cae del techo): cada cuadro de la anim 8
// dura KRANG_GROW_TICK; despues queda de pie KRANG_GROW_HOLD cuadros con el cuadro normal y recien ahi "I'm invincible!".
#define KRANG_GROW_FRAMES   8
#define KRANG_GROW_TICK     7
#define KRANG_GROW_HOLD    10
#define KRANG_SHOCK_T     140     // krang_explode_start: timer 0x8C
#define KRANG_YELLOW_T     96     // anim 9, cuadro 0
#define KRANG_BOOMS        10     // explosiones, una cada KRANG_BOOM_GAP
#define KRANG_BOOM_GAP     14
#define KRANG_BOOM_SLOTS    4     // explosiones a la vez (cada una dura 32 cuadros)
#define KRANG_BOOM_FRAMES   8
#define KRANG_BOOM_TICKS    4
#define KRANG_BOOM_HALF    64
#define KRANG_BOOM_DZ      40     // centro de la explosion sobre su punto
#define KRANG_TALK_T      200     // anim 10
#define KRANG_HOVER_Z      64     // krang_hover: 64 px + la ola de krang_hover_heights (0..32)
#define KRANG_DIP_VQ      640     // 0x280, baja 0x20 por cuadro
#define KRANG_FLY_VQ     1280     // 0x500 = 5 px/cuadro
#define KRANG_FLY_TOP     240     // 0xF000
#define KRANG_FLAME_DY     26     // (18/11) el fueguito nace a esta altura dentro de la celda de la cabeza

typedef enum {
    KRANG_INACTIVE, KRANG_GROW, KRANG_APPEAR, KRANG_WALK, KRANG_KICK, KRANG_LASER,
    KRANG_ARM, KRANG_HURT, KRANG_DEATH, KRANG_HEAD, KRANG_GONE
} KrangState;

// Tramos de la caminata (columna de krang_move_chances) y la pose
#define KRANG_MV_WALK  0
#define KRANG_MV_ON    1
#define KRANG_MV_RUN   2
#define KRANG_MV_POSE  3

typedef struct {
    Sprite*    sprite;
    Sprite*    head;
    Sprite*    headShadow;
    Sprite*    headFlame;    // (18/11) el fueguito bajo la cabeza que escapa
    KrangState state;
    s32        x8, y8;       // centro / pies, en 1/256 px (mundo)
    s16        z;            // altura (la caida de la entrada)
    s16        vz;
    s32        hz8, hv8;     // altura y velocidad de la cabeza (1/256 px)
    s16        camX, camY;
    s8         dir;
    s16        hp, hpMax;    // golpes que quedan / al aparecer (52 + 2 por jugador)
    u16        timer;        // cuadros en el estado (o en la fase del estado)
    u16        fc;           // contador de cuadros propio (frame_count del arcade)
    u16        walkT;        // reloj de la anim de caminar (se reinicia al empezar a caminar hacia un objetivo)
    s16        vx, vy;       // velocidad del tramo, por paso (1/256 px); se mueve en cuadros pares
    u8         vuln;         // flags & 2 del arcade: se le puede pegar
    u8         hitDelay;
    u8         mv, mvT;      // tramo (KRANG_MV_*) y move_time
    u8         target;       // jugador al que va
    u8         posedLast;
    u8         phase;        // fase dentro de LASER / ARM / DEATH / HEAD
    u8         laserAngle;   // 0 lejos, 1 medio, 2 empinado
    u8         booms;        // explosiones ya lanzadas
    u8         hitMask;      // jugadores ya alcanzados por la patada
    u8         weak;         // paleta "debil" puesta (colour 6 del arcade)
    s16        arenaL, arenaR, laneT, laneB;
} Krang;

void krangInit(Krang* k);
// Cae en (x, lane media) de mundo. Carga PAL2.
void krangSpawn(Krang* k, s16 x, s16 arenaL, s16 arenaR, s16 laneT, s16 laneB);
void krangUpdate(Krang* k, Player** pls, u8 nPl, s16 camX, s16 camY);
bool krangPlayerHits(Krang* k, Player** pls, u8 nPl, s8* killer);
bool krangIsDying(const Krang* k);   // muriendo o ya cabeza
bool krangIsGone(const Krang* k);    // la cabeza ya se fue
void krangRelease(Krang* k);
// (23/10) TRUE una sola vez, en el cuadro en que Krang toca el piso al entrar: ahi level9_1 arranca el
// "I'm invincible!" (bossVoStart) y despues el tema. El globo lo pone krang.c.
bool krangJustLanded(void);

// Puno, rayos, chispa y explosiones (estado de modulo; krangInit los limpia). krangShotsUpdate tambien avanza las
// explosiones.
void krangShotsUpdate(Player** pls, u8 nPl, s16 camX, s16 camY);
void krangShotsReleaseAll(void);
// TRUE mientras la sala tiene que verse blanca (explosion del cuerpo).
bool krangWhiteFlash(void);

#endif

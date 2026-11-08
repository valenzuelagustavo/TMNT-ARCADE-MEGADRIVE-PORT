#ifndef _TRAAG_H_
#define _TRAAG_H_

#include <genesis.h>
#include "traag_res.h"   // traag_boss, traag_missil, traag_explosao (rescomp)
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// GENERAL TRAAG — jefe de la Scene 8 (el Technodrome) (27/09)
// ===========================================================================
// Base portada del proyecto del companero (Ray Project, src/traag.c).
// Mismo esqueleto que Granitor (granitor.c): N jugadores, un golpe por swing,
// culatazo que derriba. Vive en un nivel con camara vertical (camY).
// Pelea (05/10):
//   QUIETO (40)   alineado con la tortuga y cerca -> culatazo; si no, camina.
//   CAMINA        la persigue (lane exacta, hasta TRAAG_MIN_DIST). Alineado
//                 y cerca -> culatazo; alineado y lejos -> 2/3 BOMBA.
//   CULATAZO (23) pega en el frame del impacto y derriba.
//   BOMBA         la tira con el brazo en arco hacia adelante; revienta al
//                 tocar el piso y voltea al que este cerca. Despues RECARGA.
//   Solo recibe dano quieto o caminando. Sin caida ni contraataque.
//   MUERTE (parpadea, se quiebra, queda un montoncito), con EXPLOSIONES en
//   cadena sobre el cuerpo como Granitor (22/10).
// ===========================================================================

#define TRAAG_ANIM_IDLE1    0
#define TRAAG_ANIM_IDLE2    1
#define TRAAG_ANIM_WALK     2
#define TRAAG_ANIM_FIRE     3
#define TRAAG_ANIM_PUNCH    4
#define TRAAG_ANIM_DAMAGE   5

#define TRAAG_DMG_FLASH     0
#define TRAAG_DMG_BREAK     1
#define TRAAG_DMG_PILE      2

#define TRAAG_FRAME_W       144
#define TRAAG_FRAME_H       144
// (21/10) Las botas llegan a la fila 142 de la celda: con 130 los pies logicos
// quedaban 12 px arriba de los que se ven (mismo caso que Granitor, 18/10) y
// la tortuga parada a su misma altura estaba en otra lane.
#define TRAAG_FOOT_OFFSET   142
#define TRAAG_BODY_HALF_W    24     // hurtbox (como la tortuga, un poco mas ancho)
#define TRAAG_BODY_H         80

#define TRAAG_HP             40
#define TRAAG_SPECIAL_DMG     5
#define TRAAG_JUMPKICK_DMG    2

// Movimiento (Q8: 256 = 1 px por frame)
#define TRAAG_WALK_Q        149     // 0,58 px/f
#define TRAAG_MIN_DIST       25     // persiguiendo se acerca hasta aca
#define TRAAG_WALK_MAX      240     // tope de una caminata sin decidir
#define TRAAG_IDLE_T         40

// Decisiones (centro a centro)
#define TRAAG_ALIGN_DY        2     // "alineado": lane a +-2 px
#define TRAAG_NEAR_DX        57     // culatazo a esta distancia o menos
#define TRAAG_FAR_DX         87     // bomba mas lejos que esto

// Culatazo
#define TRAAG_PUNCH_T        23
#define TRAAG_PUNCH_HIT_T     4     // frames que pega desde el impacto
#define TRAAG_PUNCH_HIT_DX   64
#define TRAAG_PUNCH_HIT_W    40
#define TRAAG_HIT_DY_UP       5     // lane de la tortuga respecto de la suya
#define TRAAG_HIT_DY_DOWN     7
#define TRAAG_PUNCH_DMG       1
// (07/11) Pegado al cuerpo el culatazo no te daba (la caja empezaba 24 px
// delante del centro y Traag se acerca hasta TRAAG_MIN_DIST = 25) y se lo
// trababa a golpes. Ahora el culatazo tambien pega a la tortuga encima de el:
// desde TRAAG_PUNCH_BACK px DETRAS de su centro hasta el borde de adelante de
// la caja. Y decide pegar con la tortuga en la lane desde la que ella le
// puede pegar (TRAAG_HIT_DY_UP/DOWN), no solo con +-TRAAG_ALIGN_DY.
#define TRAAG_PUNCH_BACK     16

// Bomba
#define TRAAG_GUN_DX         54     // el brazo delante del centro
#define TRAAG_GUN_DY         88     // altura del brazo sobre los pies (21/10: 76 + 12, ver FOOT_OFFSET)
#define TRAAG_THROW_T        20     // tira (frame 0) ...
#define TRAAG_RELOAD_T       26     // ... y recarga (frame 1)
#define TRAAG_BOMB_XQ       352     // 1,375 px/f hacia adelante
#define TRAAG_BOMB_VQ       373     // 1,46 px/f para arriba al salir
#define TRAAG_BOMB_GRAV_Q    27     // 0,104 px/f2
#define MAX_TRAAG_MISSILES    2
#define MAX_TRAAG_EXPLOSIONS  2
#define TRAAG_EXPL_TICKS      4     // por frame de la explosion
#define TRAAG_EXPL_HIT_T      8     // alcanza solo al principio
#define TRAAG_EXPL_HALF_W    36     // (21/10) la explosion es mas grande (era 24)
#define TRAAG_EXPL_TOL_Y     16
#define TRAAG_EXPL_DMG        1     // voltea

#define TRAAG_HURT_TICKS     12
// (21/10) Feedback: se lo trababa a golpes. Despues de TRAAG_COUNTER_HITS
// golpes seguidos (sin pasar TRAAG_CHAIN_RESET_T frames entre uno y otro),
// al salir del golpeado CONTRAATACA con el culatazo (arranca ya levantando el
// arma, TRAAG_COUNTER_SKIP frames adelantado) y mientras dura no se le puede
// pegar.
#define TRAAG_COUNTER_HITS    2
#define TRAAG_CHAIN_RESET_T  90
#define TRAAG_COUNTER_SKIP    6
// Explosion del misil: la de Baxter (128x128, cuartos de 64x64).
#define TRAAG_BOOM_HALF      64
#define TRAAG_BOOM_FRAMES     8
#define TRAAG_BOOM_TICKS      5
#define TRAAG_DEATH_BLINK     4
#define TRAAG_DEATH_BREAK_T  30
#define TRAAG_DEATH_PILE_T   70
// (22/10) Explosiones de la muerte (como Granitor): TRAAG_DBOOMS en cadena,
// una cada TRAAG_DBOOM_GAP cuadros, centradas TRAAG_DBOOM_DZ px sobre los
// pies (el pecho) con un corrimiento cada una. Sin dano.
#define TRAAG_DBOOMS          5
#define TRAAG_DBOOM_GAP      20
#define TRAAG_DBOOM_DZ       64

typedef enum {
    TRAAG_INACTIVE, TRAAG_ENTER, TRAAG_IDLE, TRAAG_WALK,
    TRAAG_FIRE, TRAAG_PUNCH, TRAAG_HURT, TRAAG_DEATH, TRAAG_GONE
} TraagState;

// Tope caminable por X de mundo (para no meterse en la pared).
typedef s16 (*TraagTopAtFn)(s16 worldX);

typedef struct {
    Sprite*       sprite;
    TraagState    state;
    s16           xq, yq;       // centro / pies, en 1/4 px (mundo)
    s16           camX, camY;
    s8            dir;
    s16           hp;
    u8            anim;
    u16           timer;
    u8            flash;        // golpe: parpadeo corto
    u8            invuln;
    u8            accX, accY;   // restos Q8 de la caminata
    u8            dPhase, blinks;
    u8            chain;        // (21/10) golpes seguidos recibidos
    u16           chainT;       // frames desde el ultimo golpe
    BossFlash     flashLow;     // parpadeo de vida baja
    s16           arenaLeft, arenaRight;
    s16           laneTop, laneBot;
    TraagTopAtFn  topAt;
    u16           enterHold;    // (29/10) frames que se queda quieto al salir por la puerta
} Traag;

void traagInit(Traag* g);
// (29/10) Entrada por la PUERTA del fondo (como en el arcade): en vez de caminar
// desde afuera de la pantalla, aparece parado en el hueco (x, pies en footY, de
// mundo), se queda `hold` frames en la pose de caminar y da los pasos que le
// faltan hasta su lugar. Misma firma que traagSpawn + donde aparece.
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

// Bombas y explosiones (estado de modulo; traagInit las limpia).
void traagMissileUpdate(Player** pls, u8 nPl, s16 camX, s16 camY);
void traagMissileReleaseAll(void);

#endif

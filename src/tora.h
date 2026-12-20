#ifndef _TORA_H_
#define _TORA_H_

#include <genesis.h>
#include "level_snow_far.h" // snow_tora, snow_iceball, snow_iceshadow (rescomp, FAR)
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// TORA — jefe de la Scene 3-1 (Central Park con nieve) (23/10)
// ===========================================================================
// Arte: tools/gen_snow_boss.py (Tora_Boss.png). Celda 104x104, pies en el
// borde de abajo, centro en x 52, mira a la DERECHA. PAL3 (la comparte con
// las esferas de hielo y el disco del final).
// Pelea (pedido de Gustavo):
//   PERSIGUE  va hacia la tortuga mas cercana y, alineado y cerca, le pega
//             cuerpo a cuerpo (TORA_PUNCH_DMG, derriba).
//   CORRIDA   cada TORA_DASH_EVERY(+RND) frames corre rapido al extremo de la
//             arena mas lejos de la tortuga,
//   ATRAPA    levanta los brazos: cae del cielo una esfera de hielo y queda
//             sobre sus manos,
//   LANZA     la tira en arco (~media pantalla, hacia la lane de la tortuga;
//             la sombra avisa donde cae). Si pega: TORA_BALL_DMG barras.
//   Recibe dano siempre (menos entrando y muriendo); solo se frena (HURT)
//   persiguiendo o pegando: corriendo, atrapando y lanzando no (super armor).
//   ANTI-TRABADO: pasada la racha de golpes, el siguiente lo absorbe y se va
//   corriendo a lanzar.
//   MUERTE    las 3 poses de la fila 4, parpadea y desaparece.
//
// ESFERAS DE HIELO (modulo toraIce*): las del jefe y las que llueven del cielo
// en dos tramos del nivel (level_snow.c). Las que llueven primero muestran la
// SOMBRA (parpadea) y despues caen; si aplastan a una tortuga le sacan
// TORA_RAIN_DMG barras (TORA_RAIN_DMG_ARCADE en ARCADE). Al tocar el piso se
// rompen (cuadros 1-2).
// ===========================================================================

#define TORA_FRAME_W       104
#define TORA_FRAME_H       104
#define TORA_CX             52

#define TORA_ANIM_WALK       0
#define TORA_ANIM_THROW      1     // 0 manos arriba (espera la esfera), 1 la lanza
#define TORA_ANIM_PUNCH      2
#define TORA_ANIM_HURT       3
#define TORA_ANIM_DEATH      4
#define TORA_ANIM_DUCK       5     // (19/12) cabeza agachada, 4 cuadros de caminata (como la WALK): sale por la puerta de la perforadora (mas baja que el)

// Hurtbox (sobre los pies)
#define TORA_BODY_HALF_W    20
#define TORA_BODY_TOP       82
#define TORA_BODY_BOT        8
#define TORA_BODY_TOP_AIR  100
#define TORA_HIT_DY_UP      10
#define TORA_HIT_DY_DOWN    10

#define TORA_HP             56     // (24/10) 34 -> 56: moria muy rapido
#define TORA_SPECIAL_DMG     5
#define TORA_JUMPKICK_DMG    2

// Movimiento (Q8)
#define TORA_WALK_Q        230     // 0,9 px/f
#define TORA_LANE_Q        170
#define TORA_DASH_PX         4     // px/f corriendo
#define TORA_MIN_DIST       30
#define TORA_ENTER_DX       70
#define TORA_WALK_TICKS      9     // frames por cuadro caminando
#define TORA_DASH_TICKS      4     // corriendo     // entra desde el borde derecho hasta aca adentro

// Golpe cuerpo a cuerpo
#define TORA_NEAR_DX        52
#define TORA_ALIGN_DY        6
#define TORA_PUNCH_WIND     12     // cuadro 0
#define TORA_PUNCH_T        28     // total
#define TORA_PUNCH_HIT_T     4
#define TORA_PUNCH_HIT_DX   38
#define TORA_PUNCH_HIT_W    26
#define TORA_PUNCH_DMG       1
#define TORA_PUNCH_CD       36

// Corrida + esfera
#define TORA_DASH_EVERY    200
#define TORA_DASH_RND       90
#define TORA_EDGE_IN        28     // se para a esto del borde de la arena
#define TORA_CATCH_LANE    194     // (23/10) atrapa adelante: la esfera en alto queda debajo del HUD
#define TORA_HUD_BOTTOM     32     // filas 0-3: el HUD
#define TORA_HOLD_Z        105     // centro de la esfera sobre los pies (en las manos). (19/12) 117 -> 105: Tora y la esfera al 90 % (res/level_snow_far.res, _s90): manos a 84 px + radio 22
#define TORA_HOLD_DX         3
#define TORA_HOLD_T         20     // con la esfera arriba antes de lanzarla
#define TORA_THROW_T        24     // pose de lanzar
#define TORA_THROW_MIN     110     // alcance del arco
#define TORA_THROW_MAX     180
#define TORA_THROW_AIR      26     // frames de vuelo (24/10: 44 -> 26, mas rapida)
#define TORA_BALL_DMG        2

// (24/10) Al llegar se queda quieto y dice "Time to put you on ice!" (el
// nivel arranca tora_vo con bossVoStart al ver toraJustArrived) con su globo
// (tora_ice_bubble, 96x32, PAL1) sobre la cabeza. No recibe dano mientras.
#define TORA_TAUNT_MIN      40     // minimo quieto (si no hay voz)
#define TORA_TAUNT_MAX     150     // tope
#define TORA_SAY_TAIL_X     71     // la punta del globo, en x del globo
#define TORA_SAY_W          96
#define TORA_SAY_H          32
#define TORA_SAY_DY         81     // la boca, sobre los pies (19/12: 90 -> 81, Tora al 90 %)
#define TORA_SAY_TOP_MIN    34     // debajo del HUD
#define TORA_HURT_TICKS     12
#define TORA_STREAK_MAX      2    // (07/11: 4 -> 2, feedback)
#define TORA_STREAK_RESET   50
#define TORA_DEATH_STEP     12     // frames por pose de la muerte
#define TORA_DEATH_BLINK     6

// Esferas
#define TORA_ICE_MAX         3
#define TORA_ICE_R          22     // radio: apoyada en el piso, centro a esto (15/12: 27 -> 25, la esfera al 90 %: tools/scale_snow_iceball.py; 19/12: 25 -> 22, otra vez al 90 %)
#define TORA_ICE_SKY_Z     210
#define TORA_ICE_WARN       44     // la sombra sola, avisando
#define TORA_ICE_HIT_DX     21
#define TORA_ICE_HIT_DY     10
#define TORA_ICE_HIT_Z      45     // borde de abajo por debajo de esto: pega
// (20/12) A la tortuga EN EL AIRE tambien le pega: la esfera se cruza con su torso (pies + 23 .. pies + 58, como en dojo_scorpion.c).
#define TORA_ICE_AIR_BOT    23
#define TORA_ICE_AIR_TOP    58
#define TORA_RAIN_DMG        2
#define TORA_RAIN_DMG_ARCADE 3

typedef enum {
    TORA_INACTIVE, TORA_ENTER, TORA_TAUNT, TORA_CHASE, TORA_PUNCH, TORA_DASH,
    TORA_CATCH, TORA_THROW, TORA_HURT, TORA_DEATH, TORA_GONE
} ToraState;

typedef s16 (*ToraTopAtFn)(s16 worldX);

typedef struct {
    Sprite*     sprite;
    ToraState   state;
    s16         xq, yq;       // pies (mundo), 1/4 px
    s16         camX;
    s8          dir;
    s16         hp;
    u8          anim;
    u16         walkT;        // (23/10) caminata a mano
    u16         timer;
    u16         dashT;        // frames hasta la proxima corrida
    s16         dashTo;       // x de destino de la corrida
    u8          flash, invuln;
    u8          accX, accY;
    u8          streak, streakT;
    u8          punchCd;
    u8          blinks;
    bool        arrived;      // (24/10) un frame: recien llego (la voz)
    s16         enterToX;     // (11/12) donde termina de entrar (x de los pies, mundo)
    s16         enterToY;     // (13/12) carril (y de los pies, mundo) al que baja mientras entra; no sube nunca
    u8          doorWait;     // (11/12) frames quieto (caminando en el lugar) antes de empezar a entrar
    s16         duckX;        // (19/12) sale por la puerta: va agachado hasta que sus pies pasan de esta X (mundo); S16_MIN = nunca
    Sprite*     say;          // (24/10) el globo
    s8          ball;         // esfera que tiene en las manos (-1 ninguna)
    BossFlash   flashLow;
    s16         arenaLeft, arenaRight, laneTop, laneBot;
    ToraTopAtFn topAt;
} Tora;

void toraInit(Tora* t);
// Arena en X de mundo (camara clavada) y franja de pies. Carga PAL3.
void toraSpawn(Tora* t, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
               ToraTopAtFn topAt);
// (11/12) Igual, pero entra desde (startX, startY) (la puerta de la perforadora): se queda 'wait' frames caminando en el
// lugar (asoma por el hueco) y despues camina hasta toX, bajando (1 px cada 2 cuadros) hasta toY si esta mas abajo que startY.
void toraSpawnAt(Tora* t, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                 ToraTopAtFn topAt, s16 startX, s16 startY, s16 toX, s16 toY, u8 wait);
// TRUE mientras sigue asomando por la puerta (quieto).
bool toraDoorWaiting(const Tora* t);
void toraUpdate(Tora* t, Player** pls, u8 nPl, s16 camX);
bool toraIsDying(const Tora* t);
bool toraIsGone(const Tora* t);
// (24/10) TRUE el frame en que termina de entrar (arranca la voz).
bool toraJustArrived(const Tora* t);
bool toraPlayerHits(Tora* t, Player** pls, u8 nPl, s8* killer);
void toraRelease(Tora* t);

// Esferas de hielo (estado de modulo).
void toraIceInit(void);
// Carga en PAL3 la paleta del jefe (esferas y disco la usan).
void toraLoadPal(void);
// Lluvia: la sombra aparece en (x, lane) y a TORA_ICE_WARN cae la esfera.
bool toraIceRain(s16 x, s16 lane);
void toraIceUpdate(Player** pls, u8 nPl, s16 camX);
u16  toraIceAlive(void);
void toraIceReleaseAll(void);

#endif

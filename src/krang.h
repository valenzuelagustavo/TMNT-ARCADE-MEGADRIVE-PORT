#ifndef _KRANG_H_
#define _KRANG_H_

#include <genesis.h>
#include "final_bosses.h"   // krang_boss, krang_fist, krang_head, krang_flame, krang_eyebeam, krang_zap, krang_boom, krang_inv_bubble
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// KRANG (el cuerpo androide) — primer jefe de la sala final (9-1) (06/10)
// ===========================================================================
// Hoja krang_boss (tools/gen_final_bosses.py): celdas de 144x144, pies en el
// borde de abajo, mira a la DERECHA. Se dibuja con PAL2.
//
// Pelea (la del remake de PC, grupo "krang" de codigostage6-2):
//   ENTRA      cae del techo y saca pecho (burla).
//   QUIETO 12  mira a la tortuga mas cercana: alineado y cerca -> patada; si
//              no, camina.
//   CAMINA     la persigue (lane exacta, hasta 25 px), sin tope de tiempo.
//              Ataca recien despues de 8 ticks caminando (la ventana para
//              pegarle).
//              Alineado y cerca: 50% patada / 50% rayo. Alineado y lejos con
//              el brazo cargado: PUNO COHETE (y el brazo queda descargado).
//   PATADA 34  pega desde el ultimo frame y derriba.
//   RAYO 44    la antena junta energia y de los OJOS salen dos laser finos en
//              diagonal (45 grados) hasta el piso, delante suyo; el que esta
//              en su lane donde el rayo baja cae. (13/10: antes caia un
//              relampago del techo, que no es lo del arcade.)
//   PUNO 48    se agacha y dispara el puno a 4,75 px/f por la lane.
//   BURLA 54   saca pecho, intocable.
//   Tras patada o rayo se recarga el brazo. Despues de cada accion: si la
//   tortuga quedo en el piso, burla; si no, vuelve a caminar (o burla al
//   azar si quedo lejos).
//   Solo recibe dano QUIETO o CAMINANDO. Parpadea con poca vida.
//   MUERE 240  grita, se electrocuta y estalla: el cuerpo desaparece en la
//              explosion de BAXTER (4 seguidas: la primera justo donde estaba
//              y las otras alrededor, con flash blanco de la sala). Del pecho
//              sale la CABEZA, que flota hablando unos 4 s y se escapa.
// ===========================================================================

#define KRANG_ANIM_IDLE     0
#define KRANG_ANIM_WALK     1
#define KRANG_ANIM_KICK     2
#define KRANG_ANIM_LASER    3
#define KRANG_ANIM_ARM      4
#define KRANG_ANIM_TAUNT    5
#define KRANG_ANIM_HURT     6
#define KRANG_ANIM_DEATH    7

#define KRANG_FRAME_W     144
#define KRANG_FOOT_OFFSET 144
#define KRANG_MOUTH_DY    112   // (23/10) donde va la punta del globo, sobre los pies
// (21/10) 20 -> 26: con 20 la patada voladora le tocaba el brazo/costado y no
// pasaba nada (el torso del arte, sin los brazos, mide ~52 px).
#define KRANG_BODY_HALF_W  26
#define KRANG_BODY_H      110

// (14/11, rama bosses-arcade-exact) Arcade (krang_appear_setup, ROM health_bars 0x34): 52 golpes + 2 por jugador en
// juego, sin escalar por dificultad. CADA golpe resta 1 (krang_struck): el especial y la patada voladora ya no
// restan 5 y 2.
#define KRANG_HP           52
#define KRANG_HITS_PER_PLAYER 2
// (14/11) Golpeado (arcade): anim de golpe de 32 cuadros (krang_recoil espera a que termine) y despues 12 mas
// de hit_delay sin poder pegarle: 44 en total. Antes eran 30.
#define KRANG_HURT_TICKS   32
#define KRANG_HIT_DELAY    12
// (14/11) Sin anti-trabado (rachas, contraataque, retroceso): no existe en el arcade.

// Movimiento (Q8: 256 = 1 px por frame)
#define KRANG_WALK_Q      256     // 1 px/f (25/11: arcade, krang_walk_speeds; antes 213 = 0,83)
// (25/11) CORRIDA (arcade: krang_charge, krang_charge_speeds = 768 cada 2 cuadros = 1,5 px/f). Sale como en el arcade
// (krang_pick_move / krang_move_chances 0x00E4FE): la caminata va en TRAMOS de KRANG_MOVE_TIMES cuadros y al terminar cada
// uno se tira un dado de 16 contra la fila del tramo que acaba de terminar (ver krang.c, kMvChance): despues de
// caminar sigue caminando; despues de seguir caminando puede correr (6/16); despues de correr puede seguir
// corriendo (3/16) o hacer la pose (5/16). Un ataque o un golpe reinicia a "caminar".
#define KRANG_RUN_Q       384     // 1,5 px/f
#define KRANG_MV_WALK       0     // tramos: caminar / seguir caminando / correr (Krang.mv)
#define KRANG_MV_ON         1
#define KRANG_MV_RUN        2
#define KRANG_WALK_FRAME   12     // ticks por frame de la caminata
#define KRANG_MIN_DIST     25
#define KRANG_TURN_DZ      15     // zona muerta para darse vuelta
#define KRANG_IDLE_T       12
#define KRANG_WALK_REACT    8     // camina al menos esto antes de atacar

// Decisiones (centro a centro)
#define KRANG_ALIGN_DY      3
#define KRANG_NEAR_DX      57
#define KRANG_FAR_DX       87

// Patada (25/11): tiempos y cajas del arcade (anim 4 de krang_animations, 30 ticks):
// frame 0 hasta t<2, frame 1 hasta t<6, frame 2 desde t>=6. El arcade pega en dos
// ventanas con cajas distintas (medidas en el ROM, en px delante del centro):
//   t 2..5   (pierna recogida, pega cerca y un poco detras): [-9, 33]
//   t 6..13  (pierna extendida): [16, 64]
// y tolera KRANG_KICK_DY de lane (profundidad del ataque 8 + la de la tortuga 4).
// Cada tortuga se come como mucho un golpe por patada (hitMask).
#define KRANG_KICK_T       30
#define KRANG_KICK_F1_T     2
#define KRANG_KICK_F2_T     6
#define KRANG_KICK_W1_END   6     // ventana 1: t 2..5
#define KRANG_KICK_W2_END  14     // ventana 2: t 6..13
#define KRANG_KICK_W1_MIN  (-9)
#define KRANG_KICK_W1_MAX   33
#define KRANG_KICK_W2_MIN   16
#define KRANG_KICK_W2_MAX   64
#define KRANG_KICK_DY       12
// (07/11) Al patear se da vuelta hacia la tortuga sin zona muerta; la patada pega
// tambien a la que esta encima (ventana 1 llega 9 px detras del centro).
#define KRANG_HIT_DY        5
#define KRANG_KICK_DMG      2

// Laser de los ojos (13/10). krang_eyebeam: tramos de 40x32 a 45 grados que
// siguen el arranque del rayo dibujado en el frame 2 de la anim de laser
// (ojos a 108 px de los pies, 12 px delante del centro). Tres tramos bajan
// de 96 px de altura (24 px delante) hasta el piso (120 px delante).
#define KRANG_LASER_T      44
#define KRANG_BOLT_AT      24     // el laser sale en el ultimo frame
#define KRANG_BEAM_SEGS     3
#define KRANG_BEAM_SEG_H   32
#define KRANG_BEAM_X0      24     // borde del primer tramo, delante del centro
#define KRANG_BEAM_TOP     96     // altura del primer tramo sobre los pies
#define KRANG_BEAM_SEG_W   40
#define KRANG_BEAM_GROW     2     // ticks entre tramo y tramo (va bajando)
#define KRANG_BEAM_LIFE    20     // KRANG_LASER_T - KRANG_BOLT_AT
#define KRANG_BEAM_ZAP_T   26     // el chispazo del piso dura 13 pasos x 2 ticks (arcade), aunque el rayo ya termino
#define KRANG_BEAM_LAND   120     // donde toca el piso, delante del centro
#define KRANG_BEAM_HIT_MIN 40     // de aca en adelante el rayo ya esta a la
#define KRANG_BEAM_HIT_MAX 132    // altura de una tortuga
#define KRANG_BOLT_DY       6
#define KRANG_BOLT_DMG      2
// (21/10) El laser tiene PRIORIDAD sobre la patada voladora: desde que se le
// prenden los ojos (frame 1 de la anim, KRANG_LASER_EYES_T) hasta el final,
// la tortuga que le llega con la patada a la CABEZA (franja KRANG_HEAD_TOP..
// KRANG_HEAD_BOT sobre los pies) recibe el rayo y el no.
#define KRANG_LASER_EYES_T 12
#define KRANG_HEAD_TOP    124
#define KRANG_HEAD_BOT     84

// Puno cohete
#define KRANG_ARM_T        48
#define KRANG_FIST_AT      36     // sale en el ultimo frame
#define KRANG_FIST_DX      71     // la punta del puno delante del centro
#define KRANG_FIST_DZ      62     // altura sobre los pies
#define KRANG_FIST_Q     1664     // 6,5 px/f (25/11: arcade, x_speed 0x680; antes 1216 = 4,75)
#define KRANG_FIST_HALF_W  14
#define KRANG_FIST_DY       3
#define KRANG_FIST_DMG      2

#define KRANG_TAUNT_T      54

// Entrada y muerte
#define KRANG_DROP_Z      200
#define KRANG_DEATH_T     240
#define KRANG_HEAD_DZ      70     // la cabeza sale a esta altura
#define KRANG_HEAD_FLOAT  240     // flota hablando
#define KRANG_FLAME_DY     26     // (18/11) el fueguito nace a esta altura dentro de la celda de la cabeza
#define KRANG_HEAD_UP_Q   512     // 2 px/f al escaparse

// Explosion del cuerpo (13/10): la de Baxter (krang_boom, en PAL2), cuatro
// una detras de la otra. La primera en el centro del cuerpo; las otras
// alrededor (offsets en krang.c). Flash blanco de la sala con la primera y
// con la tercera (krangWhiteFlash, lo aplica level9_1.c).
#define KRANG_BOOMS         4
#define KRANG_BOOM_GAP     14     // ticks entre una y otra
#define KRANG_BOOM_FRAMES   8
#define KRANG_BOOM_TICKS    4     // 8 x 4 = ~0,5 s cada una
#define KRANG_BOOM_HALF    64
#define KRANG_BOOM_DZ      56     // centro de la primera sobre los pies

typedef enum {
    KRANG_INACTIVE, KRANG_DROP, KRANG_IDLE, KRANG_WALK, KRANG_KICK, KRANG_LASER,
    KRANG_ARM, KRANG_TAUNT, KRANG_HURT, KRANG_DEATH, KRANG_HEAD, KRANG_GONE
} KrangState;

typedef struct {
    Sprite*    sprite;
    Sprite*    head;
    Sprite*    headShadow;
    Sprite*    headFlame;    // (18/11) el fueguito bajo la cabeza que escapa
    KrangState state;
    s16        xq, yq;       // centro / pies, en 1/4 px (mundo)
    s16        z;            // altura (la caida de la entrada, la cabeza)
    s16        vz;
    s16        camX, camY;
    s8         dir;
    s16        hp, hpMax;    // (14/11) hpMax = golpes al aparecer (52 + 2 por jugador)
    u16        timer;
    u8         flash, invuln;
    u8         accX, accY;
    u8         armReady;
    u8         mv, mvT;      // (25/11) tramo de la caminata (KRANG_MV_*) y cuadros que le quedan
    u8         hitMask;      // jugadores ya alcanzados por la patada
    BossFlash  flashLow;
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
// (23/10) TRUE una sola vez, en el cuadro en que Krang toca el piso al
// entrar: ahi level9_1 arranca el "I'm invincible!" (bossVoStart) y despues
// el tema. El globo lo pone krang.c.
bool krangJustLanded(void);

// Puno, laser de los ojos y explosiones (estado de modulo; krangInit los
// limpia). krangShotsUpdate tambien avanza las explosiones.
void krangShotsUpdate(Player** pls, u8 nPl, s16 camX, s16 camY);
void krangShotsReleaseAll(void);
// TRUE mientras la sala tiene que verse blanca (explosion del cuerpo).
bool krangWhiteFlash(void);

#endif

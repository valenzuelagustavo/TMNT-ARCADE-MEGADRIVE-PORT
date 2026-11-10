#ifndef _SHOGUN_H_
#define _SHOGUN_H_

#include <genesis.h>
#include "level_dojo_far.h"   // dojo_shogun, dojo_head, dojo_head_sh, dojo_boom_big (rescomp, FAR)
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// SHOGUN -- jefe de la Scene 5-2 (el Dojo) (07/11)
// ===========================================================================
// Arte: tools/gen_dojo_boss.py (SHOGUN.png). Celda 128x128, pies en el borde de
// abajo, MIRA A LA DERECHA. OJO: el centro de las piernas esta en x 30 y no en
// el medio de la celda; al espejar el cuerpo se corre (ver shogunRender). PAL3.
//
// Pelea (recreada del video de NES):
//   PERSIGUE  camina hacia la tortuga mas cercana y, a tiro de lanza y en su
//             lane, ataca: levanta la lanza (SHOGUN_WIND, aviso) y baja el
//             golpe (SHOGUN_SPEAR_DMG barras, derriba). La lanza llega lejos.
//   CABEZA    pasados SHOGUN_HEAD_T frames de pelea (~15 s) se le SEPARA la
//             cabeza: sale volando y empieza a LEVITAR en un 8 (simbolo de infinito)
//             por toda la arena. (10/11) Despues de SHOGUN_ORBIT_LOOPS vueltas
//             completas, si el jefe sigue vivo, VUELVE al cuello y se pega: el cuerpo
//             se cura SHOGUN_HEAL_PCT % de su vida y a los ~15 s se vuelve a separar. La cabeza NO se puede golpear pero si lastima
//             (SHOGUN_HEAD_DMG): se esquiva saltando. Solo el cuerpo recibe
//             dano. Sin cabeza el cuerpo camina mas rapido y ataca mas seguido.
//   APARECE   (07/11) ya adentro de la arena, quieto, titilando cada vez menos
//             (SHOGUN_APPEAR_T) hasta quedar solido; ahi empieza la pelea.
//   Recibe dano siempre (menos apareciendo, separandose y muriendo); solo se
//   frena (HURT) persiguiendo o alzando la lanza. ANTI-TRABADO: pasada la
//   racha de golpes (SHOGUN_STREAK_MAX), el siguiente lo absorbe y, al azar,
//   contraataca de inmediato o RETROCEDE (SHOGUN_BACK_T frames alejandose).
//   MUERTE    los 3 cuadros de la fila 3 con EXPLOSIONES EN CADENA sobre el
//             cuerpo (07/11, como Granitor: SHOGUN_BOOMS, una cada
//             SHOGUN_BOOM_GAP frames), parpadea y desaparece (la cabeza cae al
//             piso y se va con el).
// Vida: SHOGUN_HP, escalada por diffBossHp (como Tora / Granitor).
// ===========================================================================

#define SHOGUN_FRAME_W    128
#define SHOGUN_FRAME_H    128
#define SHOGUN_CX          30     // centro de las piernas en la celda

#define SHOGUN_ANIM_WALK    0
#define SHOGUN_ANIM_ATTACK  1     // 0 lanza alzada, 1 golpe
#define SHOGUN_ANIM_HURT    2
#define SHOGUN_ANIM_DEATH   3
#define SHOGUN_ANIM_HEADLESS 4    // se suma a WALK / ATTACK / HURT

// Hurtbox (sobre los pies)
#define SHOGUN_BODY_HALF_W  20
#define SHOGUN_BODY_TOP     88
#define SHOGUN_BODY_BOT      8
#define SHOGUN_BODY_TOP_AIR 104
#define SHOGUN_HIT_DY_UP    10
#define SHOGUN_HIT_DY_DOWN  10

#define SHOGUN_HP           48    // entre Granitor (40) y Tora (56)
#define SHOGUN_SPECIAL_DMG   5
#define SHOGUN_JUMPKICK_DMG  2

// Movimiento (Q8)
#define SHOGUN_WALK_Q      200    // 0,8 px/f con cabeza
#define SHOGUN_WALK_HL_Q   290    // 1,1 px/f sin cabeza
#define SHOGUN_LANE_Q      160
#define SHOGUN_MIN_DIST     44    // no se acerca mas que esto
#define SHOGUN_ENTER_DX     60    // aparece a esto del borde derecho de la arena
#define SHOGUN_APPEAR_T     90    // (07/11) frames titilando hasta quedar solido
#define SHOGUN_APPEAR_STEP   8    // ciclo del titileo (se ve cada vez mas parte del ciclo)
#define SHOGUN_WALK_TICKS   10    // frames por cuadro caminando
#define SHOGUN_WALK_HL_TICKS 7

// Lanza
#define SHOGUN_ATK_DX       76    // empieza a atacar a esta distancia en X
#define SHOGUN_ALIGN_DY      7    // y a esta en lane
#define SHOGUN_WIND         22    // lanza alzada (aviso)
#define SHOGUN_HIT_T         7    // frames con la hoja pegando, desde el golpe
#define SHOGUN_ATK_T        46    // total
#define SHOGUN_HIT_DX       60    // centro del golpe, delante de los pies
#define SHOGUN_HIT_W        34    // medio ancho
#define SHOGUN_SPEAR_DMG     2
#define SHOGUN_CD           34    // espera entre ataques con cabeza
#define SHOGUN_CD_HL        18    // sin cabeza

#define SHOGUN_HURT_TICKS   12
#define SHOGUN_STREAK_MAX    2    // (07/11: 4 -> 2, feedback)
#define SHOGUN_STREAK_RESET 50
#define SHOGUN_BACK_T       26    // (07/11) retroceso del anti-trabado
#define SHOGUN_BACK_PX       3    // px/f
#define SHOGUN_DEATH_STEP   12    // frames por cuadro de la muerte
#define SHOGUN_DEATH_BLINK   6
#define SHOGUN_BOOMS          5    // (08/11) explosiones en cadena al morir (como Granitor)
#define SHOGUN_BOOM_GAP      14    // frames entre una y la siguiente
#define SHOGUN_BOOM_FRAMES    8    // cuadros de cada explosion
#define SHOGUN_BOOM_TICKS     4    // frames por cuadro
#define SHOGUN_BOOM_HALF     64    // lado de cada cuarto (la explosion es 128x128)
#define SHOGUN_GONE_WAIT    45    // frames despues de desaparecer, antes de ganar

// Cabeza
#define SHOGUN_HEAD_T      900    // frames de pelea hasta que se separa (~15 s)
#define SHOGUN_SPLIT_T      44    // el cuerpo se queda "golpeado" y la cabeza sale
#define SHOGUN_NECK_Z       84    // altura del centro de la cabeza pegada
#define SHOGUN_HEAD_RISE_Z 110    // tope de la subida (se recorta debajo del HUD)
#define SHOGUN_ORBIT_Z      62    // altura de vuelo
#define SHOGUN_ORBIT_STEP    4    // angulo (0..1023) por frame: ~256 frames la vuelta del 8
#define SHOGUN_ORBIT_LOOPS   4    // (10/11) vueltas completas al 8 antes de volver al cuerpo
#define SHOGUN_ORBIT_A0    256    // angulo inicial: el cruce del 8 (centro de la arena)
#define SHOGUN_ORBIT_DZ     18    // el 8 tambien sube/baja: +-18 px de altura (contra la lane)
#define SHOGUN_RETURN_SPEED  4    // px/f volviendo al cuello (se suma d/10)
#define SHOGUN_HEAL_PCT     30    // % de la vida maxima que cura al pegarse de nuevo
#define SHOGUN_ORBIT_MARGIN 26    // el circulo queda a esto de los bordes de la arena
#define SHOGUN_HEAD_HOME     3    // px/f yendo hacia el circulo
#define SHOGUN_HEAD_HIT_DX  18
#define SHOGUN_HEAD_HIT_DY  10
#define SHOGUN_HEAD_DMG      1
#define SHOGUN_HEAD_CD      50    // frames sin lastimar a la misma tortuga
#define SHOGUN_HEAD_BLINK    6    // frames por cuadro del titileo
#define SHOGUN_HUD_BOTTOM   32    // filas 0-3: el HUD (no se dibuja nada arriba)

typedef enum {
    SHOGUN_INACTIVE, SHOGUN_ENTER, SHOGUN_CHASE, SHOGUN_ATTACK, SHOGUN_HURT,
    SHOGUN_SPLIT, SHOGUN_DEATH, SHOGUN_GONE
} ShogunState;

typedef enum { HEAD_NONE, HEAD_RISE, HEAD_ORBIT, HEAD_RETURN, HEAD_DROP, HEAD_DONE } ShogunHeadState;

typedef struct {
    Sprite*     sprite;
    Sprite*     head;
    Sprite*     headSh;
    ShogunState state;
    s16         xq, yq;       // pies (mundo), 1/4 px
    s16         camX;
    s8          dir;
    s16         hp;
    u8          anim;
    u16         walkT;
    u16         timer;
    u16         fightT;       // frames de pelea con cabeza (cuenta hasta SHOGUN_HEAD_T)
    u8          flash, invuln;
    u8          accX, accY;
    u8          streak, streakT;
    u8          atkCd;
    u8          backT;        // (07/11) frames que le quedan retrocediendo
    u8          blinks;
    u16         goneT;
    bool        headless;
    BossFlash   flashLow;
    // cabeza
    ShogunHeadState headState;
    s16         hx, hl, hz;   // centro en X de mundo, lane, altura
    u16         headT;
    u16         orbitA;       // 0..1023
    u8          headCd[2];
    s16         arenaLeft, arenaRight, laneTop, laneBot;
} Shogun;

void shogunInit(Shogun* s);
// Arena en X de mundo (camara clavada) y franja de pies. Carga PAL3.
void shogunSpawn(Shogun* s, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot);
void shogunUpdate(Shogun* s, Player** pls, u8 nPl, s16 camX);
bool shogunIsDying(const Shogun* s);
// TRUE cuando ya desaparecio y paso SHOGUN_GONE_WAIT (el nivel se gana).
bool shogunIsFinished(const Shogun* s);
bool shogunPlayerHits(Shogun* s, Player** pls, u8 nPl, s8* killer);
void shogunRelease(Shogun* s);

#endif

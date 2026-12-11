#ifndef _BEBOP_H_
#define _BEBOP_H_

#include <genesis.h>
#include "boss_flash.h"
#include "enemies.h"     // bebop_boss, bebop_shot_spr (SPRITE)
#include "player.h"

// ===========================================================================
// BEBOP — jefe del nivel 2-1 (la calle, frente al auto quemado) y, desde el
// 26/09, tambien de la Scene 4 (el garage; ver BebopArena) y sub-jefe de la fabrica
// ===========================================================================
// ENTRADA (24/09, sobre la captura marcada): cae desde ARRIBA de la pantalla en diagonal hacia la derecha, apoya un
// pie en el TECHO DEL AUTO del fondo, se sostiene ahi un instante y pega el segundo salto hasta la calle. Recien ahi
// empieza la pelea. (El arcade hace lo mismo: cae a su piso de 40 px, pose de 16 cuadros, salta hacia adelante.)
//
// CONDUCTA (11/12, rehecha con la logica del arcade: tmnt-port-1.0.5 objects/states.c enemy_bebop_* y
// enemy_boss_attack_move / react_move, y los numeros de la ROM: bebop_attacks 0x0505E2, bebop_far_moves 0x050602,
// bebop_health 0x054756 / _2 0x054776, animaciones 0x05A430.., cajas body_boxes 0x053756. Ver
// arcade_reverse_eng/BOSSES_ARCADE_DATA.md seccion 9.)
//   PENSAR (cada cuadro): objetivo = la tortuga mas cercana (se revisa cada 16 cuadros). Si no esta en pleno golpe:
//     a 40 px o mas, el ataque de su PLAN (dado de 100 cada cuadro): plan 0 y 3 DISPARO (|dy| <= 6, dx <= 192, 40%),
//     plan 1 GOLPE (dy <= 6, dx <= 44, 40%), plan 2 EMBESTIDA (dy <= 16, dx <= 128, 30%); a menos de 40 px y |dy| < 5,
//     GOLPE siempre. Si no ataca, sigue su movida; cuando se le acaba, otro plan (dado de 100):
//       40% plan 0: 240 cuadros hacia un punto 80 px delante de la tortuga (de su lado), apuntando cada 4 cuadros
//                   (x hasta 1 px/cuadro, 0,5 a menos de 80 px; y hasta 2, 1 con |dy| <= 2)
//       35% plan 1: 240 cuadros hacia 48 px delante de ella a 1,5 px/cuadro mientras |dy| > 4; alineado se planta
//       10% plan 2: 240 cuadros: primero a su lane (1 px/cuadro) y despues hacia ella (0,5 o 1 a 80 px o mas)
//       15% plan 3: 120 cuadros parado mirandola, en una de sus poses
//   GOLPE      7 cuadros de 1 tick + 3 de demora cada uno (37 en total); pega en el 5to (bajo, 32..48 px de alto) y el
//              6to (alto, 64..80: le pega a la que salta); adelante -4..52 px del centro, profundidad 10. Vuela.
//   EMBESTIDA  30 cuadros preparandose y a 3,5 px/cuadro hasta la pared, siguiendo la lane (2 px/cuadro); pega en
//              -20..36 px, alto 16..48, profundidad 8. Intocable toda la embestida. Despues, plan 0.
//   DISPARO    tres aros a los 20, 32 y 44 cuadros: nacen 54 px adelante a 7 de altura, 4 px/cuadro, atraviesan
//              a las tortugas (pegan una vez a cada una, golpe liviano) hasta salir de pantalla.
//   GOLPEADO   cada golpe le saca "vida" (2 el comun, 6 la patada voladora, 7 el especial); al agotarla cae y la
//              recupera, y cada caida le saca 3 barras (1 la patada). Golpe de frente: 18 cuadros; por la espalda,
//              48 trastabillando; en los dos devuelve un golpe RAPIDO (1 de demora, avanzando 0,5 px/cuadro).
//              Intocable desde el golpe hasta ese contragolpe (con 2+ tortugas, hasta que termina).
//   CAIDA      sale despedido hacia atras (4 px/cuadro, salto de 8 px), desliza, 20 cuadros tirado, se levanta (24)
//              y contragolpea.
//   MUERTE     el mismo vuelo, tirado, parpadea 120 cuadros y desaparece -> BEBOP_GONE (termina el nivel).
//   PARPADEO   con 6 barras o menos, cada 4 cuadros.
//
// El arte mira a la DERECHA -> SPR_setHFlip cuando dir < 0. La celda es de 112x120 con los PIES en el borde inferior,
// asi que b->x es el BORDE IZQUIERDO del frame y el centro del cuerpo es b->x + BEBOP_FRAME_W/2.
// ===========================================================================

// --- Filas del spritesheet (ver tools/gen_bebop_sheet.py) ---
#define BEBOP_ANIM_IDLE      0   // 3f
#define BEBOP_ANIM_TAUNT     1   // 3f, estira los brazos
#define BEBOP_ANIM_WALK      2   // 6f
#define BEBOP_ANIM_CHARGE    3   // 4f, la embestida
#define BEBOP_ANIM_UPPER     4   // 5f: 0-2 arranque, 3-4 el golpe
#define BEBOP_ANIM_SHOOT     5   // 5f: 0-1 parado, 2-4 agachado
#define BEBOP_ANIM_HURT      6   // 6f: 0-1 golpe, 2 tirado, 3-5 se levanta

#define BEBOP_HURT_FR_HIT     0
#define BEBOP_HURT_FR_DOWN    2
#define BEBOP_HURT_FR_GETUP   3

// --- Geometria del frame ---
#define BEBOP_FRAME_W       112
#define BEBOP_FRAME_H       120
#define BEBOP_FOOT_OFFSET   120   // los pies son el borde inferior de la celda
// (11/12) Caja de cuerpo del arcade (body_boxes, todos sus cuadros de pie): media ancho 14, alto 68.
#define BEBOP_BODY_HALF_W    14
#define BEBOP_BODY_H         68
// Profundidad para pegarle: la del golpe de la tortuga (4) + la de Bebop (4).
#define BEBOP_HIT_DY_UP       8
#define BEBOP_HIT_DY_DOWN     8

// --- Dano que recibe (el nivel pasa 1 el golpe comun, 2 la patada voladora, BEBOP_SPECIAL_DMG el especial) ---
#define BEBOP_SPECIAL_DMG     5
#define BEBOP_JUMPKICK_DMG    2
// turtle_attack_damages del arcade: (vida, barras por caida). Comun 0x302, patada 0x106, especial 0x307.
#define BEBOP_DMG_NORMAL_LO   2
#define BEBOP_DMG_NORMAL_HI   3
#define BEBOP_DMG_KICK_LO     6
#define BEBOP_DMG_KICK_HI     1
#define BEBOP_DMG_SPECIAL_LO  7
#define BEBOP_DMG_SPECIAL_HI  3
#define BEBOP_WEAK_BARS       6   // enemy_flash_when_weak: parpadea con 6 barras o menos
// Lo que le sacan sus golpes a la tortuga (barras nuestras)
#define BEBOP_CONTACT_DMG     1   // golpe y embestida (vuelan)
#define BEBOP_SHOT_DMG        1   // cada aro

// --- La arena: el ultimo tramo de la calle, con la camara clavada ----------
// X del CENTRO del cuerpo. El izquierdo lo pone el auto (mas alla se lo comeria el dibujo) y el derecho, la pared.
#define BEBOP_X_MIN        2300
#define BEBOP_X_MAX        2520
// (30/11) Igualan lo que puede pisar la tortuga (LVL21_WALK_Y_MAX = 634); el tope de arriba lo da la tabla.
#define BEBOP_LANE_TOP      480
#define BEBOP_LANE_BOTTOM   634

// --- Entrada: las dos parabolas de la captura ------------------------------
#define BEBOP_CAR_X        2342   // pie sobre el techo del auto (centro del cuerpo)
#define BEBOP_CAR_Y         483
#define BEBOP_LAND_X       2415   // donde apoya en la calle y arranca la pelea
#define BEBOP_LAND_Y        565
#define BEBOP_FALL_FROM_DX  (-60) // arranca esos px a la izquierda del auto...
#define BEBOP_FALL_FROM_DZ  140   // ...y esa altura por encima (fuera de cuadro)
#define BEBOP_FALL_TICKS     34   // duracion de la caida al auto
#define BEBOP_CAR_HOLD       26   // frames apoyado en el auto
#define BEBOP_JUMP_TICKS     26   // duracion del salto auto -> calle
#define BEBOP_JUMP_APEX      26   // cuanto se eleva en ese salto

// --- PENSAR (enemy_bebop_think) ---
#define BEBOP_RETARGET_T     16
#define BEBOP_FAR_DX         40   // a esta distancia o mas: el ataque del plan
#define BEBOP_NEAR_DY         5   // mas cerca: golpe si |dy| < 5
#define BEBOP_STAND_T       120
#define BEBOP_WALK_MOVE_T   240
#define BEBOP_AIM_T           4   // las caminatas apuntan cada 4 cuadros
#define BEBOP_FRONT_DX       80   // plan 0: 0x50 delante de la tortuga
#define BEBOP_CLOSE_DX       48   // plan 1: 0x30
#define BEBOP_FRONT_Q       512   // 0x200 (x a la mitad)
#define BEBOP_CLOSE_Q       384   // 0x180
#define BEBOP_LEVEL_Q       256   // 0x100 (y del plan 2; x 0x80 / 0x100)
#define BEBOP_WALK_TICKS      6   // ticks por frame de la caminata (anim de 6 x 6 del arcade)

// --- GOLPE (enemy_bebop_punch, anim 0x05A9BE) ---
#define BEBOP_PUNCH_DELAY     3   // punch_delay: ticks que se suman a cada cuadro
#define BEBOP_PUNCH_DELAY_FAST 1  // al contragolpear (y avanza)
#define BEBOP_PUNCH_LUNGE_Q 128   // 0x80
#define BEBOP_PUNCH_FWD_C    24   // caja (-24, y, 16, 8, 6): centro 24 px adelante
#define BEBOP_PUNCH_HALF_W   16
#define BEBOP_PUNCH_LOW_Y    40   // cuadro 5: 40 +- 8
#define BEBOP_PUNCH_HIGH_Y   72   // cuadro 6: 72 +- 8
#define BEBOP_PUNCH_ATK_H     8
#define BEBOP_PUNCH_DY       10   // 6 + 4

// --- EMBESTIDA (enemy_bebop_charge, anim 0x05A930) ---
#define BEBOP_WINDUP_T       30
#define BEBOP_CHARGE_Q      896   // 0x380
#define BEBOP_CHARGE_VY_Q   512   // sigue la lane a 0x200 con |dy| >= 3
#define BEBOP_CHARGE_FWD_C    8   // caja (-8, 32, 16, 16, 4)
#define BEBOP_CHARGE_HALF_W  16
#define BEBOP_CHARGE_Y       32
#define BEBOP_CHARGE_ATK_H   16
#define BEBOP_CHARGE_DY       8   // 4 + 4
#define BEBOP_CHARGE_TICKS    4   // ticks por frame de la embestida (orden 0,1,3,2)

// --- DISPARO (enemy_bebop_shoot, bebop_shot) ---
#define BEBOP_SHOT_FIRST     20
#define BEBOP_SHOT_EVERY     12
#define BEBOP_SHOT_RINGS      3
#define BEBOP_SHOT_X0        54   // bebop_shot_record: 54 adelante, altura 7
#define BEBOP_SHOT_Z0         7
#define BEBOP_SHOT_ATK_Y     32   // anim del aro: (0, 32, 4, 4..24, 6): centro 39 px, crece cada 8 cuadros
#define BEBOP_SHOT_HALF_W     4
#define BEBOP_SHOT_DY        10   // 6 + 4
#define BEBOP_SHOT_Q       1024   // 0x400
#define BEBOP_SHOT_GROW       8
#define BEBOP_SHOT_FRAMES     5   // tamanos del aro en nuestra hoja (bebop_shot_gen)
#define MAX_BEBOP_SHOTS       6
#define BEBOP_SHOT_W         16   // celda del aro (un aro solo, centrado)
#define BEBOP_SHOT_H         40
#define BEBOP_SHOT_MARGIN    40   // px fuera de pantalla antes de liberarlo
#define BEBOP_SHOT_VIS_Z     45   // el aro se dibuja a la altura del cano (cuadro agachado del arte)
// La tortuga para los ataques de Bebop: media caja de cuerpo 12 y alto 58 (ver krang.h)
#define BEBOP_TURTLE_HALF_W  12
#define BEBOP_TURTLE_H       58

// --- GOLPEADO / CAIDA / MUERTE (enemy_bebop_flinch, _knocked_down, _defeated; arco 0x050D98) ---
#define BEBOP_FLINCH_T       18   // anim 6, 6, 6
#define BEBOP_STAGGER_T      48   // por la espalda
#define BEBOP_ARC_VX_Q     1024   // hacia atras
#define BEBOP_ARC_DRAG_Q     16
#define BEBOP_ARC_VZ_Q      512
#define BEBOP_ARC_GRAV_Q     64
#define BEBOP_ARC_VZ_MIN  (-1024)
#define BEBOP_KD_SLIDE_T      6   // anim kd_fall
#define BEBOP_KD_LIE_T       20
#define BEBOP_GETUP_T        24   // anim kd_lie: 8, 8, 8
#define BEBOP_DEAD_SLIDE_T    8
#define BEBOP_DEAD_HOLD     120   // parpadeando antes de desaparecer

// Flash por vida baja: alterna la paleta normal con una "quemada" (cada canal x2), cada 4 cuadros.
#define BEBOP_FLASH_TICKS     BOSS_FLASH_TICKS

// --- ARENA (26/09) -----------------------------------------------------------
typedef s16 (*BebopLaneFn)(s16 worldX);
typedef struct {
    s16 xMin, xMax;          // CENTRO del cuerpo (mundo)
    s16 laneTop, laneBot;    // tope de seguridad de la franja (pies)
    BebopLaneFn topAt;       // franja real por X (NULL = laneTop/laneBot)
    BebopLaneFn botAt;
    s16 carX, carY;          // primer apoyo de la entrada (centro, pies)
    s16 landX, landY;        // donde apoya y arranca la pelea
    u8  startOnCar;          // TRUE: aparece YA parado en el apoyo (sin caida)
    u16 carHold;             // frames en el apoyo (0 = BEBOP_CAR_HOLD)
    // (03/10) Parpadeo de vida baja: 0 = cambia los colores de PAL3 (el 2-1, donde PAL3 es solo suya). Si no, la
    // LINEA a la que pasa el sprite en la fase "quemada" (el nivel carga ahi la paleta quemada, boss_flash.h).
    u8  flashPal;
    // (26/11) 1 = en la entrada usa la profundidad por lane (para salir por delante de la capsula de la fabrica).
    u8  entryInFront;
} BebopArena;

typedef enum {
    BEBOP_INACTIVE = 0,
    BEBOP_FALL,        // cayendo hacia el auto
    BEBOP_ON_CAR,      // apoyado en el techo del auto
    BEBOP_JUMP_DOWN,   // salto del auto a la calle
    BEBOP_IDLE,        // (11/12) PENSANDO: su movida del plan (parado, caminando)
    BEBOP_WALK,        // (sin uso desde el 11/12: las caminatas son movidas de BEBOP_IDLE)
    BEBOP_WINDUP,      // preparando la embestida
    BEBOP_CHARGE,
    BEBOP_UPPER,       // golpe (tambien el contragolpe)
    BEBOP_SHOOT,
    BEBOP_HURT,        // golpeado de frente o por la espalda
    BEBOP_DOWN,        // la caida (vuelo, desliza, tirado)
    BEBOP_GETUP,
    BEBOP_DUO_MOVE,    // (12/10) choque con Rocksteady: va a su borde
    BEBOP_DUO_WAIT,    // (12/10) ... y espera ahi mirando al otro
    BEBOP_DEAD,        // cayendo muerto / parpadeando
    BEBOP_GONE         // termino: el nivel puede cerrar
} BebopState;

typedef struct {
    Sprite*    sprite;
    BebopState state;
    s16        x, y;          // x = borde IZQUIERDO del frame; y = pies (lane)
    s16        z;             // altura visual sobre la lane (entrada, vuelos)
    s8         dir;           // 1 mira a la derecha, -1 a la izquierda
    s16        hp;            // (11/12) BARRAS que le quedan (0 = muerto)
    u8         health;        // (11/12) "vida" de la barra en curso: al agotarse, cae
    u8         anim;
    u16        timer;         // entrada: cuenta hacia abajo; pelea: frames en el estado
    u8         frameTick;
    u8         frame;
    u8         chargeHit;     // (duo) ya conecto esta embestida
    u8         combo;         // (sin uso desde el 11/12)
    u8         kdHits;        // (sin uso desde el 11/12)
    u8         flashTick;
    u8         flashOn;
    u16        armorTimer;    // (sin uso desde el 11/12)
    s16        fromX, fromY;  // origen de la parabola en curso (entrada)
    s16        cameraOffsetX;
    s16        cameraOffsetY;
    const BebopArena* arena;  // escenario de la pelea
    u8         accX, accY;    // restos Q8 del movimiento (fraccion, 0..255)
    s8         slideDir;      // hacia donde desliza al caer
    // (12/10) Embestida DOBLE del garage (ver bebopDuo*)
    s16        duoX, duoY;
    s8         duoDir;
    u8         duo;
    // (11/12) logica del arcade
    u8         vuln;          // flags & 2: se le puede pegar
    u8         plan;          // 0..3 (bebop_far_moves)
    u8         mvT;           // move_time de la movida en curso (0 = elegir otra)
    u8         mvStarted;     // la movida ya arranco (state 0 del arcade hecho)
    u8         aimT;          // cuadros hasta el proximo apunte de la caminata
    u8         retargetT;
    u8         target;        // jugador al que mira
    u8         punchDelay;
    u8         strikeBack;    // el golpe en curso es un contragolpe
    u8         behind;        // golpeado por la espalda (trastabilla)
    u8         hitMask;       // jugadores ya alcanzados por el ataque en curso
    u8         phase;         // fase dentro de DOWN / DEAD
    u8         fc;            // frame_count propio (parpadeos)
    s16        vx, vy;        // velocidad en curso (Q8 por cuadro)
    s16        vz;            // vuelo (Q8)
    u8         accZ;
    u8         blink;         // muerto: oculto en este cuadro
    s16        attackerCX;    // centro X de la tortuga del ultimo golpe
} Bebop;

void bebopInit(Bebop* b);
// Arranca la entrada: cae desde arriba hacia el techo del auto (arena del 2-1).
void bebopSpawn(Bebop* b);
// Lo mismo en otra arena (la estructura tiene que vivir mientras dure la pelea).
void bebopSpawnArena(Bebop* b, const BebopArena* arena);
// Un frame de jefe: IA, animacion, proyectiles y golpes CONTRA los jugadores.
void bebopUpdate(Bebop* b, Player** pls, u8 nPl, s16 camX, s16 camY);
// Golpe del jugador. Devuelve TRUE si el golpe lo mato. bebopDamageFrom dice de donde vino (centro X de la tortuga):
// por la espalda trastabilla en vez del golpe de frente.
bool bebopDamage(Bebop* b, s16 dmg);
bool bebopDamageEx(Bebop* b, s16 dmg, bool special);
bool bebopDamageFrom(Bebop* b, s16 dmg, s16 attackerCX);
bool bebopCanBeHit(const Bebop* b);
bool bebopIsActive(const Bebop* b);
bool bebopIsGone(const Bebop* b);
s16  bebopGetCenterX(const Bebop* b);
s16  bebopGetCenterY(const Bebop* b);
s16  bebopHp(const Bebop* b);
void bebopRelease(Bebop* b);
// Pool de disparos (estado de MODULO, no del jefe): bebopInit ya lo limpia.
void bebopShotInit(void);
void bebopShotReleaseAll(void);

// ---------------------------------------------------------------------------
// (12/10) EMBESTIDA DOBLE (garage): Bebop y Rocksteady se separan a los dos bordes, se preparan juntos, embisten uno
// contra el otro, CHOCAN y salen despedidos, quedan sentados y se levantan. La jugada la arma el nivel (level4_1.c,
// level7_1.c); aca solo los pasos.
// ---------------------------------------------------------------------------
#define BEBOP_DUO_WINDUP_T   32   // amague (el mismo que el de Rocksteady)
#define BEBOP_DUO_SLIDE_F    26   // despedido: sentado deslizando ...
#define BEBOP_DUO_KD_T       52   // ... y sentado hasta aca
#define BEBOP_DUO_SLIDE_Q   922   // 3,6 px/f (medido)
#define BEBOP_DUO_WALK_Q    427   // yendo al borde
bool bebopDuoFree(const Bebop* b);
void bebopDuoGo(Bebop* b, s16 cx, s16 lane, s8 dir);
bool bebopDuoActive(const Bebop* b);
bool bebopDuoWaiting(const Bebop* b);
void bebopDuoCharge(Bebop* b);
bool bebopDuoCharging(const Bebop* b);
void bebopDuoBump(Bebop* b, s8 slideDir);
void bebopDuoCancel(Bebop* b);

#endif

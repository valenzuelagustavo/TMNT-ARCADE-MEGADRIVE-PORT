#ifndef _DOJO_SCORPION_H_
#define _DOJO_SCORPION_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// ESCORPION -- el enemigo nuevo del Dojo (5-2) -- 27/11
// ===========================================================================
// Arte: tools/gen_dojo_scorpion.py (res/images/lvl_dojo/ESCORPIAO.png), recursos en
// res/level_dojo_far.res (sprite) y res/level_dojo.res (paleta). Mira a la DERECHA en el arte
// (se espeja con HFlip); cada cuadro trae su sombra y comparten el punto de apoyo (el centro de
// la sombra = x, lane).
//
//   CAMINA    2 cuadros. Va hacia la tortuga mas cercana (y a su lane +-SC_LANE_OFF: cada uno
//             por una lane distinta para no encimarse) y se frena a SC_STANDOFF px.
//   LATIGAZO  (cola en alto -> cayendo -> estirada) a SC_WHIP_NEAR px o menos y en su lane: el
//             golpe de la cola estirada TIRA VOLANDO a la tortuga (playerHitBarsFly).
//   DISPARO   mas lejos (SC_SHOOT_MIN..MAX) y en su lane: la cola carga una bola de fuego y
//             suelta la BALA (dojo_scbullet), que viaja recta por su lane.
//   GOLPES    aguanta SC_HP golpes. Cada golpe lo manda para atras SC_KNOCK_T cuadros (~90 px,
//             mas que el alcance de cualquier golpe de las tortugas: no se encadenan) con el
//             cuadro de "golpeado" y es invulnerable hasta que termina de retroceder. Suena
//             baxter_hit_sfx (el mismo que cuando se le pega a los robots del latigo, robot.c).
//   MUERTE    explosion grande (dojo_scboom) y desaparece (sin VRAM: parpadea con llamas).
//
// OLEADA: SC_LIVE a la vez, entran por la DERECHA; cada muerte repone otro hasta matar SC_TOTAL.
// La camara queda clavada hasta que murio el ultimo (dojoScorpionAlive). Usa PAL3 mientras dura
// (guarda y devuelve lo que tenia: los soldiers la cargan al nacer; no hay soldiers en la oleada).
// ===========================================================================

#define SC_TOTAL          4       // escorpiones que hay que matar
#define SC_LIVE           2       // a la vez
#define SC_SLOTS          3       // estructuras (un muerto que se esta yendo ocupa una)

#define SC_CELL_W       176       // celda del sprite: centro X = punto de apoyo
#define SC_CELL_H       112       // y la ultima fila = la de abajo de la sombra
#define SC_FEET_OFF       4       // de la lane (centro de la sombra) hasta la fila de abajo de la celda

#define SC_HP             4
#define SC_SCORE          2
#define SC_BODY_HALF_W   36
#define SC_BODY_H        56
#define SC_HIT_DY        10       // tolerancia de lane de los golpes de las tortugas

#define SC_WALK_Q         4       // avance: SC_WALK_Q / 4 px por cuadro (27/11: 3 -> 4, camina mas rapido)
#define SC_WALK_TICKS     7       // cuadros por cuadro de la caminata (27/11: 9 -> 7, acompana la velocidad)
#define SC_ENTER_PX       2       // px/f entrando
#define SC_ENTER_STOP    52       // deja de "entrar" cuando esta a esto adentro del borde derecho
#define SC_STANDOFF      46       // se frena a esta distancia de la tortuga
#define SC_LANE_OFF       8       // lane propia respecto de la tortuga (+-)
#define SC_EDGE_MARGIN   20       // no sale de pantalla (ya entrado) por esto

#define SC_WHIP_NEAR     78       // empieza el latigazo a esta distancia o menos
#define SC_WHIP_DL       14       // ... con la tortuga en su lane +-esto
#define SC_WHIP_T0       12       // cuadros: cola en alto
#define SC_WHIP_T1        8       // cola cayendo
#define SC_WHIP_T2       18       // cola estirada (el golpe va en los primeros SC_WHIP_HIT_T)
#define SC_WHIP_HIT_T    10
#define SC_WHIP_X0       14       // la cola pega entre x + dir*X0 y x + dir*X1
#define SC_WHIP_X1       92
#define SC_WHIP_DMG       2
#define SC_ATK_CD        60

#define SC_SHOOT_MIN    100
#define SC_SHOOT_MAX    270
#define SC_SHOOT_DL      10
#define SC_SHOOT_WIND    30       // cuadros cargando la bola
#define SC_SHOOT_REC     16       // cuadros quieto despues de soltarla
#define SC_SHOOT_CD      70
#define SC_FIRE_DX       24       // la bola de la cola, respecto de x (hacia donde mira) y a que altura
#define SC_FIRE_Z        53

#define SC_BUL_N          3
#define SC_BUL_SPD        4
#define SC_BUL_Z_END     30       // baja desde la bola hasta esta altura y sigue recto
#define SC_BUL_HALF_W    12
#define SC_BUL_DMG        1

#define SC_KNOCK_T       18       // retroceso: V0 baja a 0 (suma ~90 px)
#define SC_KNOCK_V0      11
#define SC_INVULN        26

#define SC_DEATH_BLINK   24       // (sin VRAM para la explosion: parpadea con llamas como el tigre)
#define SC_DEATH_END     70
// (27/11) Muerte: EXPLOSION GRANDE (dojo_scboom, 4 cuartos de 64x64 como la de Granitor/Shogun)
#define SC_BOOM_FRAMES    8
#define SC_BOOM_TICKS     4
#define SC_BOOM_HALF     64       // cada cuarto
#define SC_BOOM_UP       30       // altura del centro sobre los pies (la lane)
#define SC_DEATH_HIDE    10       // el escorpion se esconde cuando la explosion ya lo tapa
#define SC_DEATH_END_BOOM (SC_BOOM_FRAMES * SC_BOOM_TICKS + 2)
#define SC_RESPAWN_T     40       // cuadros desde que muere uno hasta que entra el siguiente
#define SC_SPAWN_GAP     24       // separacion entre los dos primeros
#define SC_VRAM_GIVEUP  360       // sin VRAM para el siguiente y ninguno en juego: se lo saltea

void dojoScorpionInit(void);
void dojoScorpionUpdate(Player** pls, u8 nPl, s16 camX);
// La oleada del nivel (STAGE_SPECIAL) arma la pelea. Siempre TRUE.
bool dojoScorpionStart(void);
// != 0 mientras falte matar a alguno (la camara no se suelta).
u16  dojoScorpionAlive(void);
void dojoScorpionRelease(void);

#endif

#ifndef _ROBOT_H_
#define _ROBOT_H_

#include <genesis.h>
#include "level1.h"      // robot_whip, whip_waves (SPRITE, comparten PAL2)
#include "level1_far.h"      // (30/11) sprites mudados a FAR
#include "player.h"      // el robot interactúa con el/los jugador(es)

// ===========================================================================
// ROBOT DEL LÁTIGO — mini-jefe del final del nivel 1
// ===========================================================================
// Enemigo único con máquina de estados propia. Aparece saliendo del suelo unos
// tiles antes de la pared final.
//
// (11/10) REVISADO CON EL VIDEO (gameplayARCADE/tmnt.avi, frames 4990-6150;
// camara fija, robot seguido frame a frame por diferencia contra el fondo):
//   RUEDA      a ~2,75 px/f (no 2), con la anim de rodar [12]. Cruza a la
//              tortuga y se da vuelta en el borde de la pantalla.
//   DERRAPA    las chispas rosas de la rueda (anim [3]) salen al FRENAR, no al
//              arrancar: ~18 frames patinando hasta parar.
//   ATACA      plantado y mirando a la tortuga: LATIGO si esta cerca y en su
//              lane, LASER si esta lejos (en el video tira el laser cuando la
//              tortuga esta a distancia o saltando).
//   LASER      el rayo sale recien con el ultimo frame de la anim [9] (aro,
//              rulo, flecha, rayo) y viaja a 8 px/f (no 3,5).
//   GOLPEADO   sale DESPEDIDO: arco hacia atras de ~30 frames (~2,5 px/f, unos
//              20 px de alto) con la anim [10], queda tirado un instante y
//              vuelve a rodar hacia la tortuga. El golpe final es el mismo
//              arco y explota en el piso (anim [11]).
//   GLOBO      "Do not resist us" al enganchar a la tortuga con el latigo
//              (video: frames 5171-5240), arriba de su cabeza con la cola
//              apuntandole; dura lo que el agarre (tope ROBOT_BUBBLE_T).
//   Se le puede pegar SIEMPRE salvo saliendo del suelo, despedido, con una
//   tortuga enganchada o
//   explotando (en el video casi todos los golpes entran con el robot
//   frenado o atacando, no rodando).
// Lo de abajo es la version anterior (05/10), que queda como referencia:
//   CORRE (120)   a 2 px/f de un lado al otro, cruzando a la tortuga: se da
//                 vuelta al salir de camara o al quedar ROBOT_FLEE_BEHIND px
//                 detras de ella. Va un poco por encima de su lane. Es el
//                 UNICO momento en que se le puede pegar.
//   FRENA (48)    mira a la tortuga y se alinea en su lane.
//   ATACA         50% LÁTIGO (si engancha, electrocuta hasta que la tortuga
//                 zafa) y 50% LÁSER. Despues vuelve a correr.
//   GOLPEADO (24) retrocede y vuelve a correr.
// El látigo está integrado en el sprite del robot (la animación de
// lanzamiento lo estira); ya NO se usa un sub-sprite para él.
// El LÁSER sí es un sub-sprite (whip_waves) que atraviesa el escenario.
// Comparte la paleta de los foot soldiers (PAL2).
//
// El frame del robot es GRANDE y NO cuadrado: 184x80 (23x10 tiles). El cuerpo
// vive en la parte IZQUIERDA del frame (centro ~x28) y el látigo se extiende
// hacia la derecha; al mirar a la izquierda se espeja y hay que compensar la X.
// ===========================================================================

// --- Índices de animación de robot_whip (filas del spritesheet) ---
#define ROBOT_ANIM_APPEAR      0   // Sale del suelo con el taladro (inmune)
#define ROBOT_ANIM_IDLE        1   // Quieto
#define ROBOT_ANIM_TURN        2   // Cambio de dirección (3f, termina mirando a la derecha)
#define ROBOT_ANIM_WALK        3   // Arranque del desplazamiento (humito de fricción)
#define ROBOT_ANIM_WHIP_WINDUP 4   // Previa al látigo (9f, SIEMPRE antes de lanzar)
#define ROBOT_ANIM_WHIP_THROW  5   // Lanzamiento (se estira 30->110; se reproduce al revés para recoger)
#define ROBOT_ANIM_CAUGHT      6   // Atrapó a la tortuga (3f)
#define ROBOT_ANIM_ELECTRO_A   7   // Látigo electrificado
#define ROBOT_ANIM_ELECTRO_B   8   // Variación del látigo electrificado (se alterna con 6/7)
#define ROBOT_ANIM_LASER       9   // Dispara el láser (spawnea el proyectil)
#define ROBOT_ANIM_HURT       10   // Golpeado por el jugador
#define ROBOT_ANIM_DESTROY    11   // Destruido: explota y desaparece
#define ROBOT_ANIM_WALK_LONG  12   // Desplazamiento largo (continúa tras ROBOT_ANIM_WALK)

// --- Sub-sprite del LÁSER (whip_waves): sólo se usa su animación de láser ---
#define WHIP_ANIM_LASER        4

// ---------------------------------------------------------------------------
// Geometría del frame (184x80). El cuerpo está a la izquierda; centro ~x28.
// ---------------------------------------------------------------------------
#define ROBOT_FRAME_W         184
#define ROBOT_FRAME_H          80
#define ROBOT_BODY_CX          28   // X (frame-local) del centro del cuerpo (sin espejar)
#define ROBOT_FOOT_OFFSET      72   // Pies ~72px por debajo del tope del frame
#define WHIP_SPRITE_W          96   // Ancho de la CELDA del sub-sprite del láser (whip_waves, 96x16)
// (18/11) Cada rayo es el cuadro 0 de la anim LASER: 32 px de linea (los cuadros 1 y 2 miden 64 y 96 y
// son del laser unico viejo: con la rafaga de 3 rayos cada 4 frames (32 px) se solapaban y formaban
// una linea de ~160 px). En la celda de 96 la linea ocupa los 32 px de la IZQUIERDA (HFlip: los de la derecha).
#define ROBOT_BOLT_W           32   // largo de cada rayo (px)
#define ROBOT_BOLT_MUZZLE      33   // del centro del cuerpo a donde nace el rayo (el aro de la punta del arma, medido en robot_whip anim 9)
// Ancho de pantalla, para cortar el laser cuando SALE DE CAMARA (ver abajo).
#define ROBOT_SCREEN_W        320

// ---------------------------------------------------------------------------
// Vida y daño
// ---------------------------------------------------------------------------
// Cinco golpes: cualquier golpe de la tortuga (comun, patada o especial) le
// saca uno.
#define ROBOT_HP              12   // (08/11) ROM: salud 0x0C
#define ROBOT_SPECIAL_DMG      7   // (08/11) golpe normal 2, especial ~7 (ROM)
#define ROBOT_NORMAL_DMG       2
// (20/11) Feedback de un video: en el arcade estos robots mueren con DOS patadas voladoras (12 de salud: 6 cada una).
// Antes la patada voladora pegaba como un golpe comun (2): 6 patadas.
#define ROBOT_KICK_DMG         6
#define ROBOT_BOLTS            3   // (08/11) rayos por disparo (ROM)
#define ROBOT_BOLT_GAP         4   // frames entre rayos

// ---------------------------------------------------------------------------
// Movimiento. r->x es el CENTRO del cuerpo (mundo).
// La cámara queda fija cerca del final (~1056), arena visible ~1056..1376.
// ---------------------------------------------------------------------------
#define ROBOT_LANE_TOP       142
#define ROBOT_LANE_BOTTOM    200
#define ROBOT_MIN_X         1000   // tope de seguridad (el empuje lo puede sacar de cuadro)
#define ROBOT_MAX_X         1300
#define ROBOT_FLEE_T         180   // (08/11) ROM: rush de hasta 180 frames ...
#define ROBOT_FLEE_Q         768   // ... a 3 px/f (ROM)
#define ROBOT_FLEE_LANE_Q     32   // corrige la lane a 0,125 px/f ...
#define ROBOT_FLEE_LANE_DY    10   // ... quedando estos px por ENCIMA de la tortuga
#define ROBOT_FLEE_BEHIND     56   // frena al pasarse esto de la tortuga (ROM 0x50 = 80; 18/11: 56, rodaba de mas y se iba de pantalla)
// (18/11) Frena cuando el centro del cuerpo llega a esta distancia del borde de pantalla: el derrape lo
// lleva ~36 px mas (3 px/f bajando a 0 en 24 frames) y queda adentro, en vez de salir de camara.
#define ROBOT_EDGE_MARGIN     64
// Tope de pantalla (centro del cuerpo) para el empuje del golpe y el derrape.
#define ROBOT_SCREEN_PAD      24
#define ROBOT_BRAKE_T         48   // frena mirando a la tortuga ...
#define ROBOT_SKID_T          24   // (08/11) frena a 0,125 px/f2 desde 3 px/f = 24 f;   // (11/10) los primeros frames del freno: derrapa con chispas
#define ROBOT_BRAKE_Q        256   // ... alineandose a 1 px/f
#define ROBOT_WALK_START_TICKS 24  // anim de arranque [3] antes de pasar a [12]
#define ROBOT_HURT_T          30   // (11/10) golpeado: arco hacia atras ...
#define ROBOT_HURT_Q         640   // ... a 2,5 px/f ...
#define ROBOT_HURT_PEAK       20   // ... y estos px de alto
#define ROBOT_DOWN_T          14   // tirado en el piso antes de volver a rodar
// (21/10) Feedback: arrinconado contra el borde, apenas se levantaba ya se lo
// podia volver a golpear y moria sin llegar a hacer nada. Al levantarse queda
// invulnerable (titilando) estos frames.
#define ROBOT_INVULN_T        50
#define ROBOT_WHIP_PICK_DX   100   // a esto o menos (y alineado): prefiere el latigo
#define ROBOT_WHIP_PICK_DY    24
#define ROBOT_SPAWN_CENTER  1256   // centro de mundo donde emerge
#define ROBOT_SPAWN_TRIGGER 1200   // el jugador supera este worldX -> aparece
#define ROBOT_SPAWN_Y        150   // lane de pies al aparecer (1 jugador / robot #1)
#define ROBOT_SPAWN_Y2       195   // lane de pies del 2do robot (modo 2 jugadores),
                                   // mismo eje X que el #1 pero distinto Y
// Un robot por jugador (1-2), mismo eje X.
#define LEVEL1_MAX_ROBOTS      2

// ---------------------------------------------------------------------------
// Ataques
// ---------------------------------------------------------------------------
// Al terminar de frenar: 50% latigo, 50% laser.
// Alcance del látigo MEDIDO sobre robot_whip.png (celda 184x80, cuerpo a la
// izquierda, centro en ROBOT_BODY_CX=28). Alcance = X de la punta − 28.
//   fila [5] THROW, 11 frames: punta en 79,87,95…159 → alcance 51,59,67…131
#define ROBOT_WHIP_REACH_MIN  51   // alcance del látigo en el primer frame del throw
#define ROBOT_WHIP_STEP        8   // px de alcance que suma cada frame del throw
#define ROBOT_WHIP_REACH_MAX 131   // alcance máximo
#define ROBOT_WHIP_TOL_Y       7   // |dy| máx para poder atrapar

// --- Enganche: que el cable TERMINE en la tortuga ------------------------------
// Las filas [6] CAUGHT y [7]/[8] ELECTRO_A/B son 4 VARIANTES DE LARGO del
// mismo cable tenso (punta − 28): 37, 69, 101 y 133 px. Se elige la variante
// mas cercana a la distancia real, se congela ese frame y se le pega un tiron
// a la tortuga para que la punta caiga justo sobre su cuerpo.
#define ROBOT_WHIP_GRAB_R0    37
#define ROBOT_WHIP_GRAB_R1    69
#define ROBOT_WHIP_GRAB_R2   101
#define ROBOT_WHIP_GRAB_R3   133
#define ROBOT_WHIP_GRAB_N      4   // variantes de largo de CAUGHT/ELECTRO
// px que la punta entra en el cuerpo de la tortuga (0 = justo en su centro).
#define ROBOT_WHIP_GRAB_INSET  8
// Frames que se muestra la pose CAUGHT congelada antes de la electrocución.
#define ROBOT_CAUGHT_FRAMES   12
#define ROBOT_THROW_TICKS      2   // ticks por frame del lanzamiento/recogida (18/11: 3 -> 2, latigo mas rapido)

// Láser (sub-sprite, horizontal a la altura del robot)
#define ROBOT_LASER_T         66   // dura la pose del disparo
#define ROBOT_LASER_Q       2048   // (11/10) 8 px/f, medido en el video
#define ROBOT_LASER_DMG        1   // barras de vida al impactar
#define ROBOT_LASER_TOL_Y      5
// (06/11) Y del sub-sprite del rayo (whip_waves, 96x16) respecto al TOPE del frame del
// robot (celda 184x80). En el ultimo cuadro de la anim [9] la punta del arma / el rayo
// estan en la fila ~32 de la celda (medido sobre robot_whip.png) y la linea del rayo
// dentro de whip_waves es la fila 7 (6..8): 32 - 7 = 25. Con 40 (antes) salia unos 15 px
// mas abajo que la punta del arma.
#define ROBOT_LASER_DY        25
#define ROBOT_LASER_FIRE_DELAY 8   // frames de la anim [9] antes de soltar el rayo

// (11/10) Globo "Do not resist us" (robot_resist_bubble, 64x32, PAL1).
#define ROBOT_BUBBLE_W        64
#define ROBOT_BUBBLE_H        32
#define ROBOT_BUBBLE_TAIL_X   39   // X de la cola dentro del globo (medida en el PNG)
#define ROBOT_BUBBLE_DY       92   // borde de arriba: pies - esto
#define ROBOT_BUBBLE_T        96   // frames maximos en pantalla
#define ROBOT_BUBBLE_MIN_Y    34   // no se mete en el HUD
// (17/12) La voz "Do not resist us" suena UNA sola vez por tanda (aunque salgan 3 robots) y su globo sale con ella.
#define ROBOT_SAY_T          72    // frames con el globo de la voz (la voz dura ~1,08 s)
#define ROBOT_SAY_WAIT       90    // frames que espera VRAM para mostrarlo; si no entra, no sale
#define ROBOT_SAY_GROUP_T   480    // otra voz solo si pasaron tantos frames desde la ultima (~8 s)
#define ROBOT_BUBBLE_TILES   32    // 64x32 px

// Electrocución del agarre: 1 barra cada 2 segundos.
#define ROBOT_ELECTRO_SECONDS  2

typedef enum {
    ROBOT_INACTIVE,   // todavía no apareció
    ROBOT_APPEAR,     // saliendo del suelo (inmune)
    ROBOT_FLEE,       // corre de un lado al otro, cruzando a la tortuga
    ROBOT_BRAKE,      // frena, mira a la tortuga y se alinea
    ROBOT_WINDUP,     // preparando el látigo (antes de lanzar)
    ROBOT_THROW,      // lanzando el látigo (se estira)
    ROBOT_RETRACT,    // recogiendo el látigo (throw al revés, no enganchó)
    ROBOT_GRAB,       // atrapó a la tortuga (electrocución)
    ROBOT_LASER,      // disparando el láser
    ROBOT_HURT,       // golpeado (retrocede)
    ROBOT_DEAD,       // explotando
    ROBOT_GONE        // destruido y removido
} RobotState;

typedef struct {
    Sprite*     sprite;
    RobotState  state;
    s16         x;             // X de MUNDO del CENTRO del cuerpo
    s16         y;             // Y = pies
    s16         cameraOffsetX;
    s8          dir;           // -1 mira izquierda / +1 mira derecha
    s8          hurtDir;       // -1/+1: sentido del retroceso al ser golpeado
    s16         hp;
    s16         z;             // (11/10) altura del arco al salir despedido
    bool        dying;         // (11/10) el arco es el del golpe final
    u8          invuln;        // (21/10) frames invulnerable al levantarse (titila)
    u8          anim;          // anim actual (evita re-setear)
    u16         timer;         // frames desde que arranco el estado
    u8          accX, accY;    // restos Q8 del movimiento
    u16         drainTimer;    // acumulador del drenaje de electrocución
    u8          electroTgl;    // alterna anims de electrocución
    u8          grabFrame;     // frame congelado de la electro (según distancia)

    // Lanzamiento/recogida del látigo (control manual de frames)
    u8          throwFrame;    // frame actual del throw
    u8          throwFrames;   // cantidad de frames del throw (de la sheet)
    u8          throwTick;     // contador de ticks por frame

    // (11/10) Globo "Do not resist us"
    Sprite*     bubble;
    u16         bubbleT;
    u8          bubbleSay;     // (17/12) 1 = el globo acompana a la voz del robot al salir del suelo (no al agarre)
    u8          sayWait;       // (17/12) frames que le quedan para conseguir VRAM y mostrar el globo de la voz

    // Proyectil LÁSER (vida independiente)
    // (08/11) ROM: 3 rayos, uno cada 4 frames
    Sprite*     laserSpr[ROBOT_BOLTS];
    bool        laserActive[ROBOT_BOLTS];
    s16         laserX[ROBOT_BOLTS], laserY[ROBOT_BOLTS];
    s8          laserDir[ROBOT_BOLTS];
    u8          laserAcc[ROBOT_BOLTS];
    u8          boltsLeft, boltTick;
    bool        laserFired;      // ya disparo en este ROBOT_LASER

    // (08/11) Limites propios (el 1-1 usa los ROBOT_MIN_X/MAX_X/LANE_* de arriba;
    // la autopista, donde tambien sale el Roadkill Rodney, los pone con robotSetBounds).
    s16         minX, maxX;
    s16         laneTop, laneBottom;
} Robot;

void robotSetBounds(Robot* r, s16 minX, s16 maxX, s16 laneTop, s16 laneBottom);

// ---------------------------------------------------------------------------
// API pública
// ---------------------------------------------------------------------------
void robotInit(Robot* r);
void robotSpawn(Robot* r, s16 centerX, s16 spawnY);
void robotUpdate(Robot* r, s16 cameraX, Player* p1, Player* p2, bool twoPlayers, u16 fps);

// (14/09) Version de N jugadores (1..4). La de arriba es un envoltorio.
void robotUpdateN(Robot* r, s16 cameraX, Player** pls, u8 nPl, u16 fps);
bool robotIsActive(const Robot* r);
bool robotCanBeHit(const Robot* r);
s16  robotGetCenterX(const Robot* r);
s16  robotGetCenterY(const Robot* r);
void robotDamage(Robot* r, s16 dmg, s16 attackerX);
// (20/11) Dano que le hace el ataque ACTIVO de 'p': especial ROBOT_SPECIAL_DMG, patada voladora ROBOT_KICK_DMG, resto 1
// (se pasa tal cual a robotDamage, que lo traduce a ROBOT_NORMAL_DMG).
s16 robotDamageFor(const Player* p);

#endif

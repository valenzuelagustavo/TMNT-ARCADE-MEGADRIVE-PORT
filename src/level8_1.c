// ===========================================================================
// level8_1.c - Scene 8: el TECHNODROME (27/09)
// ===========================================================================
// Sexto nivel con arte del proyecto del companero (Ray Project): una L enorme
// de 4672x2816 px. Arriba un pasillo, despues un POZO en diagonal a 45 grados
// y abajo la sala donde espera el General Traag. El pozo se baja en ASCENSOR:
//
//   ARRIBA   camara solo en X (camY fija). Oleadas de foot soldiers con la
//            camara trabada, como siempre. Al final del pasillo esta el
//            ascensor: cuando TODAS las tortugas en juego se paran encima un
//            momento, arranca.
//   VIAJE    el ascensor baja en diagonal y la camara con el (4 px por frame
//            en X y en Y): en pantalla el ascensor queda quieto y el pozo
//            pasa. Las tortugas viajan encima, sin poder bajarse.
//   ABAJO    camY fija otra vez; una oleada al llegar y, al fondo de la sala,
//            Traag (traag.c).
//
// PLANOS
//   BG_B  el mapa (4672x2816, 2316 tiles unicos) streameado en 2D por
//         stage_bg.c (sbgInitRaw2D): ventana de 42x29 celdas que sigue a la
//         camara en los dos ejes sobre el plano circular de 64x32. El indice
//         0 del mapa es el vacio: se ve el color de fondo (negro).
//   BG_A  filas 0-3: el HUD. Filas 12-27: el ASCENSOR (techno_elevator.png,
//         320x128) dibujado en columnas de PANTALLA, con el scroll fino de
//         su X (se redibuja cuando cruza un tile). Su Y en pantalla nunca
//         cambia: 96 arriba, 96 durante el viaje (baja con la camara) y 96
//         abajo. El mapa original lo traia dibujado en su lugar de arranque;
//         tools/gen_level8_1.py lo borra (ver ahi).
//
// Musica: music_technodrome, "17 - The Technodrome (Scene 5)"; con Traag, music_boss.
//
// (18/10) Como en el arcade (video, seg_06):
//   - ANIMACION DE PALETA del mapa (techPal*): los rojos y el rosa/violeta
//     "respiran" (oscuro <-> encendido), el amarillo titila en ambar, las
//     lucecitas cian de los paneles cambian de color y el azul late. El gris
//     del piso y de las paredes no se toca.
//   - OLEADAS nuevas: blancos de espada al entrar, blancos + lanzas entre las
//     columnas, blancos del cuchillo (en el arcade son los del monociclo, que
//     no tienen arte), morados y lanzas al final del pasillo; abajo los del
//     fusil antes de Traag. Los proyectiles ya saben de camara vertical
//     (stageCamY), asi que las lanzas se tiran y los fusiles disparan.
//   - COLUMNAS con laser arriba y BOLAS en el viaje: techno_hazards.c.
//   PAL3 es la paleta del foot soldier BLANCO (blancos, cuchillos, columnas,
//   laser y bolas) hasta que entra Traag, que carga la suya.
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "cpu_meter.h"   // (25/11) medidor de CPU de la build de testers
#include "heap_guard.h"   // (30/11) heapGuardFix cada cuadro
#include "scene_players.h"   // (01/12) pool compartido de Player (fuera de la pila)
#include "difficulty.h"  // (20/10) foot soldiers extra por oleada
#include "idle_missile.h"   // (14/10) modo ARCADE: el misil al que se queda quieto
#include "hurry.h"           // (06/12) cartel HURRY UP! (todos los niveles)
#include "player_badge.h"   // (12/11) globo "nUP" + parpadeo al empezar el nivel
#include "level8_1.h"          // pal_techno, techno_tiles/map, techno_elevator
#include "level1.h"            // hud_font
#include "level1_far.h"      // (30/11) sprites mudados a FAR
#include "enemies.h"           // foot_soldier (paleta)
#include "player.h"
#include "hud.h"
#include "enemy.h"
#include "stage_bg.h"
#include "stage_level.h"   // (14/11) stageShakeStep/Clear
#include "traag.h"
#include "robot.h"            // (18/11) los 3 robots del latigo antes de Traag
#include "techno_hazards.h"   // (18/10) columnas con laser y bolas del ascensor
#include "techno_tubes.h"     // (25/10) tubos de spray congelante (zona de los triangulos)
#include "techno_bolt.h"      // (10/11) rayo del pod de la pared (zona de los triangulos)
#include "techno_lasers.h"    // (30/10) las 3 barras laser de la puerta (electrocutan)
#include "pause_menu.h"
#include "audio.h"
#include "boss_vo.h"           // (25/11) bossVoPizzaTime
#include "pizza_far.h"        // (14/11) pizza_box: la caja de pizza de la pelea con Traag (PAL1)
#include "sfx_mix.h"

#ifndef IS_PAL_SYSTEM
#define IS_PAL_SYSTEM IS_PALSYSTEM
#endif

extern u8 cantidadJugadores;

#define SCREEN_W            320
#define HUD_ROWS              4
#define ROWS                 28

// --- Mapa ------------------------------------------------------------------
#define L8_MAP_W            584          // tiles
#define L8_MAP_H            352
#define L8_W               (L8_MAP_W * 8)    // 4672
#define L8_BG_SLOTS         512          // >= 487, el peor caso medido en el recorrido
#define L8_BACKDROP          11          // PAL0[11]: negro

// --- Arriba ------------------------------------------------------------------
#define L8_TOP_CAM_Y         32
#define L8_TOP_CAM_MAX_X   1348          // la camara no pasa de aca arriba
#define L8_TOP_LANE_T       128          // pies (mundo)
#define L8_TOP_LANE_B       248

// --- Ascensor ------------------------------------------------------------------
#define L8_ELEV_X0         1408          // esquina (mundo), donde lo dibujaba el mapa
#define L8_ELEV_Y0          128
#define L8_ELEV_W           320
#define L8_ELEV_H           128
#define L8_ELEV_ROW          12          // fila de pantalla (siempre la misma)
// (10/10) El piso del ascensor es un PARALELOGRAMO a 45 grados (medido en
// techno_elevator.png): en la fila local y (pies - elevY) va de
// x = L8_FLOOR_L0 - y a x = L8_FLOOR_R0 - y. Antes la zona de "parado
// encima" era un rectangulo chico (x 40..264, y 48..108): parado en la
// mitad de arriba del ascensor (pies a menos de 48 px de su borde, lo mas
// natural al entrar por el pasillo) no contaba, el ascensor no arrancaba
// nunca y la pantalla quedaba trabada sin ninguna pista de por que.
#define L8_FLOOR_L0         126
#define L8_FLOOR_R0         317
#define L8_FLOOR_T            4          // filas de pies validas (local)
#define L8_FLOOR_B          120
#define L8_FLOOR_MARGIN      12          // pies a esto del borde, como minimo
#define L8_ARM_FRAMES        36          // todos encima este tiempo -> arranca
#define L8_RIDE_SPEED         4
#define L8_RIDE_SLOW        160          // (18/10) px finales en los que frena
// (18/10) Mientras baja el ascensor suena elevator_tecnodrome_sfx en LOOP por
// CH2 (en el viaje no hay soldiers ni golpes que lo necesiten). Si algo le
// pisa el canal (un golpe al aire, el jingle de pausa va por CH3), se vuelve
// a disparar en el cuadro siguiente. Se corta al llegar abajo o al salir.
// (18/10) En el canal de las VOCES (CH2) con prioridad baja: una voz lo corta
// y el viaje lo relanza al terminar; los golpes (CH3) no lo tocan.
#define L8_ELEV_SFX_CH     SOUND_PCM_CH2
#define L8_ELEV_SFX_PRIO    6          // < 8: hasta los gritos de las tortugas lo cortan
static void elevSfxPlay(void) {
    XGM2_playPCMEx(elevator_tecnodrome_sfx, sizeof(elevator_tecnodrome_sfx),
                   L8_ELEV_SFX_CH, L8_ELEV_SFX_PRIO, TRUE, TRUE);   // (18/10) halfRate: va a 6650 Hz (audio.res)
}

// --- Abajo -------------------------------------------------------------------
#define L8_BOT_CAM_Y       2592          // 2816 - 224
#define L8_BOT_CAM_MAX_X   (L8_W - SCREEN_W)   // 4352
#define L8_BOT_LANE_T      2696
#define L8_BOT_LANE_B      2808
#define L8_BOSS_FEET_X     4420
// (14/11) PARED en diagonal (45 grados) de la sala de Traag: el borde del piso, medido en la captura
// con la camara trabada (4352, 2592), es x - y = 1859 en el mundo (a la altura de la puerta, y 2740,
// da x 4599: justo el hueco por el que sale Traag). Los pies no pasan de ahi (L8_BOT_WALL_M de margen).
#define L8_BOT_WALL_C     1859
#define L8_BOT_WALL_M        6
// (29/10) LA PUERTA por la que entra Traag (en el arcade la revienta de un
// golpe desde adentro). El mapa trae el hueco ya abierto (tools/gen_techno_door.py)
// y la puerta cerrada es un sprite encima, que se cambia por la que sale
// volando cuando entra el jefe. Coordenadas de mundo (esquina de la celda).
#define L8_DOOR_X          4580          // puerta cerrada (48x144)
#define L8_DOOR_Y          2615
#define L8_DOOR_SHOW_X     4000          // camara desde la que se crea el sprite
#define L8_DOORFLY_X       4536          // puerta volando (64x96): sale del hueco ...
#define L8_DOORFLY_Y       2644          // ... a esta altura (no cambia)
#define L8_DOORFLY_W         64
#define L8_DOORFLY_SPD        6          // px por frame hacia la izquierda
// (30/11) La puerta que vuela PEGA a las tortugas (feedback de testers): golpe duro que derriba, una vez por tortuga.
#define L8_DOORFLY_LANE    2740          // lane (pies) por la que cruza la sala: el borde de abajo de la puerta
#define L8_DOORFLY_TOL_Y     20          // |dy| de lane para pegar
#define L8_DOORFLY_REACH     (L8_DOORFLY_W / 2 + 6)   // |dx| del centro de la puerta al centro de la tortuga
#define L8_DOORFLY_BARS       2
#define L8_BOSS_DOOR_X     4594          // Traag aparece parado en el hueco (centro)
#define L8_BOSS_DOOR_Y     2740          // ... con los pies a esta altura
#define L8_BOSS_DOOR_HOLD    50          // frames quieto (la puerta cruza la sala)
#define L8_LASER_DELAY       70          // (30/10) frames desde el golpe hasta que aparecen las barras (estimado)
// (10/11) Final: muerto Traag las barras desaparecen y las tortugas caminan a la puerta y entran.
#define L8_END_X           4592          // boca de la puerta (pies, mundo)
#define L8_END_Y           2738
#define L8_END_IN_X        4616          // adentro del hueco (hacia arriba a la derecha): ahi se esconden
#define L8_END_IN_Y        2724
#define L8_END_MAX_T        480          // tope (por si alguna se traba)
// (18/10) Bolas en el viaje: dejan de salir cuando faltan ~360 px de bajada
// (las que ya salieron terminan de cruzar el ascensor).
#define L8_BALLS_STOP_Y   (L8_BOT_CAM_Y - 360)

// --- Juego -------------------------------------------------------------------
#define CAM_DEAD_ZONE_RIGHT 120
#define CAM_MAX_SPEED_X       4
#define FOOT_DX  (PLAYER_SPRITE_W / 2)
#define L8_MAX_ALIVE_1P       3
// (04/12) 2P 2 -> 3 (pedido de Gustavo).
#define L8_MAX_ALIVE_2P       3

// (11/11) ESPACIAR LAS ENTRADAS (ver STAGE_SPAWN_GAP en stage_level.c): un soldier por vez y con
// la cola de DMA del cuadro baja; si nunca baja, pasados SPAWN_FORCE cuadros entra igual.
#define SPAWN_GAP        20
#define SPAWN_DMA_MAX  3000
#define SPAWN_FORCE      30
static u8 spawnCd, spawnDmaWait;
static bool spawnGate(void) {
    if (spawnCd) return FALSE;
    if (DMA_getQueueTransferSize() > SPAWN_DMA_MAX && spawnDmaWait < SPAWN_FORCE) { spawnDmaWait++; return FALSE; }
    return TRUE;
}
static void spawnDone(void) { spawnCd = SPAWN_GAP; spawnDmaWait = 0; }
#define L8_START_X           40
// ---------------------------------------------------------------------------
// (14/11) LA PIZZA de la pelea con Traag + su "CRUSH THE TURTLES!"
// ---------------------------------------------------------------------------
// Pizza: una caja tirada arriba a la izquierda de la sala donde se traba la camara (captura del
// arcade: cuadro 0 de esa pantalla = mundo 4352 x 2592; la caja ocupa x 9-43, y 132-147 de la
// pantalla). Aparece cuando entra Traag y queda hasta que una tortuga la toca: recupera toda la
// vida, se abre con "ENERGY" y desaparece (mismo esquema que level7_1.c y level5_1.c, sprite
// pizza_box en PAL1).
#define L8_PZ_X          4357    // celda de 40x48 (mundo): la caja queda en la pantalla x 9-41
#define L8_PZ_FEET       2738    // pies de la caja (mundo): pantalla y 146
#define L8_PZ_FEET_DY      46    // la caja apoya en la fila 46 de la celda
#define L8_PZ_BOX_X0        4
#define L8_PZ_BOX_X1       35
#define L8_PZ_PICK_DX      14
#define L8_PZ_PICK_DY      14
#define L8_PZ_OPEN_T        8
#define L8_PZ_SHOW_T       68
enum { PZ8_OFF = 0, PZ8_WAIT, PZ8_OPEN, PZ8_DONE };
static u8 pz8St; static u16 pz8T; static Sprite* pz8Spr; static bool pz8On;

static void pizzaInit8(void) { pz8St = PZ8_OFF; pz8T = 0; pz8Spr = NULL; pz8On = FALSE; }
static void pizzaRelease8(void) { if (pz8Spr) { SPR_releaseSprite(pz8Spr); pz8Spr = NULL; } }

static void pizzaUpdate8(Player** pls, u8 nPl, s16 camX, s16 camY) {
    if (!pz8On || pz8St == PZ8_DONE) return;
    if (!pz8Spr) {
        if (!sprVramFits(pizza_box.maxNumTile)) return;   // se reintenta
        pz8Spr = SPR_addSprite(&pizza_box, -128, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!pz8Spr) return;
        SPR_setAutoAnimation(pz8Spr, FALSE);
        pz8St = PZ8_WAIT;
        // (25/11) aparece la caja: "Pizza time!"
        bossVoPizzaTime();
    }
    if (pz8St == PZ8_WAIT) {
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || p->state == STATE_KO) continue;
            if (!cpuAllyMayEat(p)) continue;   // (03/12) co-op CPU: solo con la barra baja
            s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
            if (fx < L8_PZ_X + L8_PZ_BOX_X0 - L8_PZ_PICK_DX || fx > L8_PZ_X + L8_PZ_BOX_X1 + L8_PZ_PICK_DX) continue;
            s16 dy = (s16)(p->y - L8_PZ_FEET);
            if ((dy < 0 ? -dy : dy) > L8_PZ_PICK_DY) continue;
            p->health = PLAYER_MAX_HEALTH;                // toda la vida
            XGM2_playPCMEx(get_pizza_sfx, sizeof(get_pizza_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            pz8St = PZ8_OPEN; pz8T = 0;
            break;
        }
    } else if (pz8St == PZ8_OPEN) {
        if (++pz8T >= 2 * L8_PZ_OPEN_T + L8_PZ_SHOW_T) {
            pizzaRelease8();
            pz8St = PZ8_DONE;
            return;
        }
    }
    s16 f = 0;
    if (pz8St == PZ8_OPEN) f = (pz8T < L8_PZ_OPEN_T) ? 1 : (pz8T < 2 * L8_PZ_OPEN_T) ? 2 : 3;
    SPR_setAnimAndFrame(pz8Spr, 0, f);
    SPR_setPosition(pz8Spr, (s16)(L8_PZ_X - camX), (s16)(L8_PZ_FEET - L8_PZ_FEET_DY - camY));
    SPR_setDepth(pz8Spr, (s16)(-L8_PZ_FEET));
}

// "Crush the turtles!": la primera vez a los ~5 s de que entra Traag y despues cada 10-15 s
// (voz por CH2 con prioridad 15, como las otras voces de los niveles).
#define L8_CRUSH_FIRST   300
#define L8_CRUSH_MIN     600
#define L8_CRUSH_RND     300
#define L8_CLEAR_SECS         5
#define VOL_MUSIC            90
#define L8_DMA_QUEUE        200          // (10/10) entradas de la cola de DMA en este nivel
#define L8_SPAWN_GIVEUP     180          // (10/10) 3 s sin VRAM para el siguiente -> se saltea
#define L8_OFF_MARGIN        96          // (10/10) fuera de pantalla por mas de esto...
#define L8_OFF_GIVEUP       360          // ...durante 6 s -> se saca

typedef enum { PH_TOP, PH_RIDE, PH_BOTTOM } TechnoPhase;

// ---------------------------------------------------------------------------
// OLEADAS (morados y, desde el 06/10, los de la LANZA, como en el remaster:
// tres en cada una de las dos ultimas de arriba). Nada que tire proyectiles:
// los shurikens y la lanza tirada no saben de camara vertical, asi que los de
// la lanza de aca no la tiran (pelean con la estocada). Arriba se disparan
// por los pies del lider; la de abajo, al llegar el ascensor.
// ---------------------------------------------------------------------------
// (18/10) Rehechas siguiendo el arcade (ver el encabezado). Las columnas
// estan entre x 520 y 1240 (techno_hazards.c): las oleadas 2 a 5 se pelean
// entre los lasers.
#define P ENEMY_TYPE_FOOT_SOLDIER
#define S ENEMY_TYPE_FOOT_SOLDIER_SPEAR
#define W ENEMY_TYPE_FOOT_SOLDIER_WHITE
#define K ENEMY_TYPE_FOOT_SOLDIER_KNIFE
#define G ENEMY_TYPE_FOOT_SOLDIER_GUN
#define TW_MAX 6
// (23/10) side = L8_SIDE_DOOR: sale por el HUECO DE PUERTA de la pared de
// arriba (el negro del mapa en x 768-799, y 48-110), caminando hacia afuera
// con los ultimos cuadros de ENEMY_ANIM_BREAK_DOOR (como los de los
// ascensores del 1-1, initEnemyElevatorSpawn). De a uno, cada L8_DOOR_GAP.
#define L8_SIDE_DOOR    2
#define L8_DOOR_CX    784          // centro del hueco (mundo)
#define L8_DOOR_GAP    45          // cuadros entre uno y el siguiente
// (14/11) La puerta del hueco (sprite techno_door_foots, 32x64, 5 cuadros): cerrada hasta que arranca la
// oleada de la puerta; se abre UNA vez (con capsule_door_sfx, como la capsula del taladro) y se descarta.
// Recien entonces salen los foots. Mundo: esquina de arriba a la izquierda del hueco.
#define L8_FDOOR_X        768
#define L8_FDOOR_Y         48
#define L8_FDOOR_SHOW_X   400          // camara desde la que se crea (el hueco entra en pantalla en ~448)
#define L8_FDOOR_LEAD      12          // cuadros con la puerta cerrada desde que suena el sonido
#define L8_FDOOR_STEP      12          // cuadros de reloj por cuadro de animacion (1..4)
#define L8_FDOOR_HOLD      16          // cuadros con la puerta abierta antes de descartarla y soltar al 1ro
#define D L8_SIDE_DOOR
// (14/11) Columnas con laser (techno_hazards.c, x 560/614/668): al llegar a L8_PIL_TRIG (pies del lider) la
// camara se traba en L8_PIL_LOCK (las 3 a la vista) hasta que las 3 estan rotas (thPillarsAllDead); despues
// se destraba y la oleada de la puerta (x 760) la vuelve a trabar en 632.
#define L8_PIL_TRIG   500
#define L8_PIL_LOCK   380
typedef struct { s16 trigX, lockX; u8 n; s8 side[TW_MAX]; u8 type[TW_MAX]; } TechnoWave;
static const TechnoWave topWaves[] = {
    {  200,    0, 3, { +1, -1, +1 },             { W, W, W } },
    // (14/11) Zona de las columnas con laser: la 1ra oleada de la zona (x 540, 4 blancos) y la de x 820
    // (blancos y lanzas) se sacaron por rendimiento. La camara se traba en L8_PIL_LOCK mientras haya
    // columnas en pie (ver L8_PIL_*, mas abajo) y despues salen los 3 morados por la puerta.
    // (23/10) 3 morados por el hueco de la puerta (14/11: camara en 632, que solo deja ver la ultima
    // columna; la puerta queda en x 136-167 de pantalla).
    {  760,  632, 3, { D, D, D },                { P, P, P } },
    // {  820,  640, 4, { -1, +1, +1, -1 },         { W, S, W, S } },   // (14/11) desactivada
    // (26/10) Las oleadas de x 1080 (blancos del cuchillo + morados) y x 1300
    // (morados + lanzas) se sacaron: de x 1040 a 1390 (el piso de los
    // triangulos) esta la zona de los TUBOS de spray congelante, y sin
    // soldiers PAL2 queda libre para la paleta del hielo (techno_tubes.c).
    { 1460, 1348, 4, { +1, +1, -1, +1 },         { S, P, P, S } },
};
#define TOP_WAVES ((s16)(sizeof(topWaves) / sizeof(topWaves[0])))
// Abajo: al llegar el ascensor, los del fusil (y dos del cuchillo, que en el
// arcade son los del monociclo); con la camara al fondo, lanzas y morados.
static const TechnoWave botWaves[] = {
    {    0,    0, 6, { +1, +1, -1, +1, -1, +1 }, { G, G, K, G, K, G } },
    { 4200, 4352, 4, { +1, -1, +1, +1 },         { S, P, S, P } },
};
#define BOT_WAVES ((s16)(sizeof(botWaves) / sizeof(botWaves[0])))
#undef P
#undef S
#undef W
#undef K
#undef G
#undef D

// ---------------------------------------------------------------------------
// (18/11) TRES ROBOTS DEL LATIGO justo antes de Traag (robot.c, el de 1-1 / 5-1 / 7-1). Salen cuando se
// limpio la ultima oleada y la camara llego al fondo de la sala; la camara queda trabada y Traag no
// entra hasta que los 3 estan destruidos. PAL3 es la del foot blanco (la misma que usa el robot).
// ---------------------------------------------------------------------------
#define L8_ROB_N          3
#define L8_ROB_GAP       30          // cuadros entre uno y el siguiente
#define L8_ROB_GIVEUP   180          // sin VRAM para el siguiente tanto tiempo -> se saltea
#define L8_ROB_MIN_DX    40          // tope izquierdo de su recorrido: borde de pantalla + esto
#define L8_ROB_MAX_X   4540          // tope derecho (la pared en diagonal del fondo, ver L8_BOT_WALL)
#define L8_ROB_SPAWN_DX 210          // 1er robot: borde izquierdo de pantalla + esto (los otros, 40 menos cada uno)
static Robot rob8[L8_ROB_N];

// (17/12) Los mismos 3 robots, ARRIBA, despues de la oleada de la puerta de los foots (topWaves[L8_ROB_TOP_WAVE], x 760): cuando
// caen los 3 morados que salen por el hueco la camara sigue trabada y salen los robots; recien cuando se destruyen los 3 se suelta.
// Las lanes son las de arriba (L8_TOP_LANE_T / _B) y el tope derecho es el borde de pantalla (la camara esta quieta).
#define L8_ROB_TOP_WAVE     1        // indice en topWaves de la oleada de la puerta
#define L8_ROB_TOP_START   40        // cuadros entre que cae el ultimo foot y sale el 1er robot
#define L8_ROB_TOP_MAX_PAD 24        // tope derecho de arriba: borde derecho de pantalla - esto

static bool rob8Spawn(u8 i, s16 camX, bool top) {
    if (!sprVramFits(robot_whip.maxNumTile)) return FALSE;
    static const s16 laneBot[L8_ROB_N] = { 2716, 2756, 2796 };
    static const s16 laneTop[L8_ROB_N] = {  148,  188,  228 };
    robotInit(&rob8[i]);
    if (top)
        robotSetBounds(&rob8[i], (s16)(camX + L8_ROB_MIN_DX), (s16)(camX + SCREEN_W - L8_ROB_TOP_MAX_PAD),
                       L8_TOP_LANE_T, L8_TOP_LANE_B);
    else
        robotSetBounds(&rob8[i], (s16)(camX + L8_ROB_MIN_DX), L8_ROB_MAX_X, L8_BOT_LANE_T, L8_BOT_LANE_B);
    robotSpawn(&rob8[i], (s16)(camX + L8_ROB_SPAWN_DX - i * 40), top ? laneTop[i] : laneBot[i]);
    return TRUE;
}

static bool rob8AnyActive(void) {
    for (u8 i = 0; i < L8_ROB_N; i++) if (robotIsActive(&rob8[i])) return TRUE;
    return FALSE;
}

static void rob8Update(Player** pls, u8 nPl, s16 camX, u16 fps) {
    for (u8 i = 0; i < L8_ROB_N; i++) {
        if (!robotIsActive(&rob8[i])) continue;
        robotUpdateN(&rob8[i], camX, pls, nPl, fps);
        if (!robotCanBeHit(&rob8[i])) continue;
        s16 rx = robotGetCenterX(&rob8[i]), ry = robotGetCenterY(&rob8[i]);
        for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHits(pls[k], rx, ry)) continue;
            robotDamage(&rob8[i], robotDamageFor(pls[k]),
                        (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2));
            if (rob8[i].state == ROBOT_DEAD) addPlayerScore(pls[k], 5);
            break;
        }
    }
}

static void rob8Release(void) {
    for (u8 i = 0; i < L8_ROB_N; i++) {
        if (rob8[i].sprite) { SPR_releaseSprite(rob8[i].sprite); rob8[i].sprite = NULL; }
        for (u8 b = 0; b < ROBOT_BOLTS; b++)
            if (rob8[i].laserSpr[b]) { SPR_releaseSprite(rob8[i].laserSpr[b]); rob8[i].laserSpr[b] = NULL; }
        if (rob8[i].bubble) { SPR_releaseSprite(rob8[i].bubble); rob8[i].bubble = NULL; }
        rob8[i].state = ROBOT_INACTIVE;
    }
}

static const SbgBlk2D technoMap = {
    (const u32*) techno_tiles,
    (const u16*) techno_blocks,         // (18/10) por bloques: tools/pack_techno_map.py
    (const u8*)  techno_bidx,
    L8_MAP_W, L8_MAP_H,
    &pal_techno,
};

// ---------------------------------------------------------------------------
// Ascensor en BG_A (columnas de pantalla + scroll fino)
// ---------------------------------------------------------------------------
static u16 elevVram;
static s16 elevOc;                 // columna de pantalla de su borde (tiles), 0x7FFF = sin dibujar
static bool elevDrawn;
// (10/10) Filas del ascensor YA ARMADAS (atributos resueltos) con 41 celdas
// vacias a cada lado: la ventana de 41 columnas que va a pantalla es un
// puntero dentro de la fila, sin calcular nada. Antes se rearmaban las 16
// filas celda por celda y se escribian por CPU en pleno cuadro cada vez que
// el ascensor cruzaba un tile (cada 2 cuadros caminando abajo): lentitud y
// cortes en pantalla.
#define ELEV_PAD   41
#define ELEV_BUF_W (ELEV_PAD + 40 + ELEV_PAD + 1)
static u16 elevBuf[L8_ELEV_H / 8][ELEV_BUF_W];

static void elevBuild(void) {
    const TileMap* tm = techno_elevator.tilemap;
    for (u16 r = 0; r < L8_ELEV_H / 8; r++) {
        for (u16 c = 0; c < ELEV_BUF_W; c++) elevBuf[r][c] = 0;
        if (r >= tm->h) continue;
        for (u16 lx = 0; lx < tm->w && lx < 40; lx++) {
            u16 e = tm->tilemap[(u32)r * tm->w + lx];
            u16 idx = e & TILE_INDEX_MASK;
            if (idx)
                elevBuf[r][ELEV_PAD + lx] = (u16)((e & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                                     | TILE_ATTR(PAL0, FALSE, FALSE, FALSE) | (elevVram + idx));
        }
    }
}

static void elevClear(void) {
    if (!elevDrawn) return;
    VDP_clearTileMapRect(BG_A, 0, L8_ELEV_ROW, 41, L8_ELEV_H / 8);
    elevDrawn = FALSE;
}

// oc = columna de pantalla del borde izquierdo (-40..39). Pantalla col c =
// ascensor col c - oc = elevBuf[r][ELEV_PAD + c - oc].
static void elevBlit(s16 oc, TransferMethod tm) {
    for (u16 r = 0; r < L8_ELEV_H / 8; r++)
        VDP_setTileMapDataRow(BG_A, &elevBuf[r][ELEV_PAD - oc], (u16)(L8_ELEV_ROW + r),
                              0, 41, tm);
    elevDrawn = TRUE;
}

// sx = X del ascensor en pantalla. Devuelve el scroll fino para BG_A.
static s16 elevUpdate(s16 sx, TransferMethod tm) {
    if (sx <= -L8_ELEV_W || sx >= SCREEN_W) {
        elevClear();
        elevOc = 0x7FFF;
        return 0;
    }
    s16 oc = (s16)(sx >> 3);            // piso (sx puede ser negativo)
    if (oc != elevOc || !elevDrawn) {
        elevBlit(oc, tm);
        elevOc = oc;
    }
    return (s16)(sx & 7);
}

// Scroll por fila de tile. static: van por DMA_QUEUE.
static s16 scrA[ROWS], scrB[ROWS];

static void applyScroll(s16 camX, s16 camY, s16 elevFine, TransferMethod tm) {
    s16 sh = stageShakeStep();                  // (14/11) vibracion (llave contra la pantalla)
    for (u16 r = 0; r < ROWS; r++) {
        scrB[r] = (s16)(-camX + ((r < HUD_ROWS) ? 0 : sh));
        scrA[r] = (r < HUD_ROWS) ? 0 : (s16)(elevFine + sh);
    }
    VDP_setHorizontalScrollTile(BG_A, 0, scrA, ROWS, tm);
    VDP_setHorizontalScrollTile(BG_B, 0, scrB, ROWS, tm);
    if (tm == DMA_QUEUE) VDP_setVerticalScrollVSync(BG_B, (s16)(camY & 255));
    else                 VDP_setVerticalScroll(BG_B, (s16)(camY & 255));
}

// ---------------------------------------------------------------------------
// Helpers de jugadores
// ---------------------------------------------------------------------------
// Bordes del piso del ascensor (X de MUNDO del sprite, no de los pies) a la
// altura de los pies de 'p'.
static s16 padLeftX(const Player* p, s16 ex, s16 ey) {
    return (s16)(ex + L8_FLOOR_L0 - (p->y - ey) + L8_FLOOR_MARGIN - FOOT_DX);
}
static s16 padRightX(const Player* p, s16 ex, s16 ey) {
    return (s16)(ex + L8_FLOOR_R0 - (p->y - ey) - L8_FLOOR_MARGIN - FOOT_DX);
}

// (14/11) Tope derecho (X de MUNDO del sprite) de la sala de Traag a la altura de los pies de 'p'.
static s16 botWallRightX(const Player* p) {
    return (s16)(p->y + L8_BOT_WALL_C - L8_BOT_WALL_M - FOOT_DX);
}

static bool onPad(const Player* p, s16 ex, s16 ey) {
    s16 ly = (s16)(p->y - ey);
    if (ly < L8_FLOOR_T || ly > L8_FLOOR_B) return FALSE;
    return p->x >= padLeftX(p, ex, ey) && p->x <= padRightX(p, ex, ey);
}

// Durante el viaje: encima del ascensor, sin poder bajarse. Los bordes
// dependen de la Y, asi que se recalculan cada cuadro y se corrige la X
// (moverse en Y contra un borde diagonal te dejaria afuera).
static void clampToPad(Player* p, s16 ex, s16 ey) {
    setPlayerLane(p, (s16)(ey + L8_FLOOR_T), (s16)(ey + L8_FLOOR_B));
    s16 l = padLeftX(p, ex, ey), r = padRightX(p, ex, ey);
    setPlayerLeftBound(p, l);
    setPlayerRightBound(p, r);
    if (p->x < l) p->x = l;
    if (p->x > r) p->x = r;
}

// Cuenta para arrancar el ascensor: en juego y con cuerpo (los que estan
// fuera de juego esperando continue, o sin sprite, no frenan a nadie).
static bool countsForElevator(const Player* p) {
    return !isPlayerGameOver(p) && p->sprite != NULL;
}

static void drawPlayers(Player** pls, u8 nPl, s16 camX, s16 camY) {
    for (u8 k = 0; k < nPl; k++)
        if (pls[k]->sprite)
            playerSetSpritePos(pls[k], pls[k]->x - camX,
                            pls[k]->y - PLAYER_FOOT_OFFSET - playerDrawZ(pls[k]) - camY);
}

// (23/10) El que sale por el hueco de la puerta: un morado que aparece en la
// puerta con los pies en el borde de arriba de la franja y camina hacia
// afuera (los 2 ultimos cuadros de BREAK_DOOR), despues pelea como siempre.
static void spawnDoorEnemy(Enemy* e, s16 laneT, s16 laneB) {
    initEnemyElevatorSpawn(e, L8_DOOR_CX, PAL2);
    e->y = (s16)(laneT + 2);
    setEnemyBounds(e, laneT, laneB, 0, 0, L8_W);
}

static void spawnWaveEnemy(Enemy* e, s8 side, u8 type, s16 camX, s16 laneT, s16 laneB) {
    s16 x = (side < 0) ? (s16)(camX - enemySpriteW(type)) : (s16)(camX + SCREEN_W);
    s16 span = (s16)(laneB - laneT - 16);
    s16 y = (s16)(laneT + 8 + ((span > 0) ? (s16)(random() % (u16)span) : 0));
    if (type != ENEMY_TYPE_FOOT_SOLDIER) {
        // (18/10) Los blancos (espada y cuchillo) van en PAL3. Con stageCamY
        // los proyectiles ya se dibujan bien: la lanza se tira otra vez.
        u8 pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE ||
                 type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        initEnemyWalkInSpawn(e, x, y, (s8)((side < 0) ? 1 : -1), pl, type);
    }
    else if (side < 0) initEnemySomersaultSpawn(e, x, y, 1, PAL2, type);
    else               initEnemyKickSpawn(e, x, y, -1, PAL2, type);
    setEnemyBounds(e, laneT, laneB, 0, 0, L8_W);
}

// ---------------------------------------------------------------------------
// (18/10) ANIMACION DE PALETA del mapa (PAL0), medida en el video del arcade
// ---------------------------------------------------------------------------
// En el arcade, con la camara quieta, cambian solo algunos colores:
//   - los bloques rojos del pozo y las luces rojas: rampa de brillo de 8
//     niveles ida y vuelta, 6 frames por paso (84 frames la vuelta);
//   - el panel azul del piso: la misma rampa en azules;
//   - las lucecitas de los paneles de la pared: 6 colores, 5 frames cada uno.
// En el mapa de Ray esos detalles quedaron en pocos indices: 3 y 10 (rojos),
// 6 (rosa/violeta: triangulos del piso y bloques del pozo), 4 (amarillo: las
// rayas de los paneles y de la rampa), 9 (cian: los displays) y 12 (azul).
// Los grises del piso y las paredes (5, 7, 13, 14, 15) y el resto no cambian.
#define TP_PULSE_T     6               // frames por paso de la rampa
#define TP_LAMP_T      5               // frames por color de las lucecitas
// (14/11) Parpadeo del techo (franja de arriba del mapa y algo del pozo): los indices 7 (#CECECE) y 2
// (#001063) se INTERCAMBIAN cada TP_SWAP_T frames (solo caen en esos detalles: ~21 mil y ~19 mil px de
// todo el mapa, casi todo en la fila 0 de bloques).
#define TP_SWAP_T     12               // frames por estado del intercambio
#define TP_SWAP_ON     0               // (14/11) DESACTIVADO: se veia mal (1 = el intercambio 7 <-> 2 prendido)
static u16 tpBase[16];
static u16 tpCur[16];
static u16 tpT;

// Escala un color de la VDP (0BBB0GGG0RRR0) por num/8.
static u16 tpScale(u16 c, u16 num) {
    u16 r = (u16)(((c >> 1) & 7) * num / 8);
    u16 g = (u16)(((c >> 5) & 7) * num / 8);
    u16 b = (u16)(((c >> 9) & 7) * num / 8);
    return (u16)((b << 9) | (g << 5) | (r << 1));
}

static const u16 tpYellow[4] = {        // ambar que titila (ida y vuelta)
    RGB24_TO_VDPCOLOR(0xFFFF9C), RGB24_TO_VDPCOLOR(0xFFD600),
    RGB24_TO_VDPCOLOR(0xFFAD00), RGB24_TO_VDPCOLOR(0xFFD600),
};
static const u16 tpLamp[6] = {          // las lucecitas de los paneles
    RGB24_TO_VDPCOLOR(0x00FFFF), RGB24_TO_VDPCOLOR(0x00FF8C),
    RGB24_TO_VDPCOLOR(0xFFEF94), RGB24_TO_VDPCOLOR(0xFF00A5),
    RGB24_TO_VDPCOLOR(0xFFD600), RGB24_TO_VDPCOLOR(0x0000CE),
};

static void techPalInit(void) {
    for (u16 i = 0; i < 16; i++) tpBase[i] = tpCur[i] = pal_techno.data[i];
    tpT = 0;
}

static void techPalStep(void) {
    tpT++;
    u16 st = (u16)((tpT / TP_PULSE_T) % 14);
    u16 lv = (st < 8) ? st : (u16)(14 - st);            // 0..7..1
    u16 num = (u16)(3 + (5 * lv + 3) / 7);              // 3/8 .. 8/8
    u16 nc[16];
    for (u16 i = 0; i < 16; i++) nc[i] = tpBase[i];
    nc[3]  = tpScale(tpBase[3], num);
    nc[10] = tpScale(tpBase[10], num);
    nc[6]  = tpScale(tpBase[6], num);
    nc[12] = tpScale(tpBase[12], (u16)(11 - num));       // el azul late a contramano
    nc[4]  = tpYellow[(tpT / TP_LAMP_T) & 3];
    nc[9]  = tpLamp[(tpT / TP_LAMP_T) % 6];
#if TP_SWAP_ON
    if ((tpT / TP_SWAP_T) & 1) { nc[7] = tpBase[2]; nc[2] = tpBase[7]; }   // (14/11) 7 <-> 2
#endif
    bool ch = FALSE;
    for (u16 i = 0; i < 16; i++)
        if (nc[i] != tpCur[i]) { tpCur[i] = nc[i]; ch = TRUE; }
    if (ch) PAL_setColors(0, tpCur, 16, DMA_QUEUE);
}

// ===========================================================================
// La escena
// ===========================================================================
SceneId showScene81() {
    clearScene();

    const u8  nPlSetup  = numJugadores();
    const u16 barBlocks = (u16)2 * HUD_VRAM_PER_PLAYER;
    const u16 elevTiles = techno_elevator.tileset->numTile;

    // VRAM: HUD | ascensor | cache del mapa | columnas/laser (18/10) | sprites.
    SPR_initEx((u16)(TILE_FONT_INDEX - (TILE_USER_INDEX + barBlocks + elevTiles
                                        + L8_BG_SLOTS + TH_VRAM_TILES)));

    // (10/10) Cola de DMA mas grande mientras dura el nivel: los tiles del
    // mapa que entran (sobre todo bajando en el ascensor) van por ahi, uno por
    // entrada. Se vuelve al default al salir.
    DMA_setMaxQueueSize(L8_DMA_QUEUE);

    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setScrollingMode(HSCROLL_TILE, VSCROLL_PLANE);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(L8_BACKDROP);

    u8   nPl = nPlSetup;
    bool dosJugadores = (nPl >= 2);
    s16  cameraX = 0;
    s16  cameraY = L8_TOP_CAM_Y;
    s16  elevX = L8_ELEV_X0, elevY = L8_ELEV_Y0;
    TechnoPhase phase = PH_TOP;

    u16 hudVram = TILE_USER_INDEX;
    elevVram = (u16)(TILE_USER_INDEX + barBlocks);
    VDP_loadTileSet(techno_elevator.tileset, elevVram, DMA);
    elevBuild();
    elevDrawn = FALSE;
    elevOc = 0x7FFF;
    sbgInitRaw2D(&technoMap, BG_B, PAL0, (u16)(elevVram + elevTiles), L8_BG_SLOTS,
                 cameraX, cameraY);
    thInit((u16)(elevVram + elevTiles + L8_BG_SLOTS), thTechnoPillars, TH_TECHNO_PILLARS, 110);
    ttInit();                  // (25/10)
    tbInit();                  // (10/11)
    // (26/10) El hielo de la tortuga congelada va en PAL2 con su propia paleta;
    // al romperse PAL2 vuelve a la de los soldiers.
    playerSetFreezePalette(pal_frozen.data, PAL2, enemySheetPalette());
    techPalInit();
    stageCamY = cameraY;
    stageShakeClear();
    s16 elevFine = elevUpdate((s16)(elevX - cameraX), DMA);
    applyScroll(cameraX, cameraY, elevFine, DMA);

    hudSetPlane(BG_A);
    hudInit();

    // (01/12) Pool compartido en RAM fija, no en la pila (ver scene_players.h): 672 B menos de pila.
    memset(scenePlayers, 0, sizeof(scenePlayers));
    Player* pls[MAX_PLAYERS] = { &scenePlayers[0], &scenePlayers[1] };
    static const u8 frac[MAX_PLAYERS] = { 40, 65 };
    for (u8 k = 0; k < nPl; k++) {
        s16 y = (s16)(L8_TOP_LANE_T + ((L8_TOP_LANE_B - L8_TOP_LANE_T) * frac[k]) / 100);
        initPlayer(pls[k], playerChar(k), playerJoy(k), PAL1, L8_START_X, y);
        setPlayerLane(pls[k], L8_TOP_LANE_T, L8_TOP_LANE_B);
        setPlayerEndWall(pls[k], 0, 0);
        setPlayerLeftBound(pls[k], cameraX);
        setPlayerRightBound(pls[k], cameraX + SCREEN_W - PLAYER_SPRITE_W);
        setPlayerCamera(pls[k], cameraX);
    }

    VDP_loadFont(LRESLAT(hud_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL1);

    p2JoinReset();
    static HudPlayer huds[MAX_PLAYERS];
    static ContPlayer conts[MAX_PLAYERS];
    contResetAll(conts);
    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    for (u8 k = 0; k < nPl; k++)
        hudPlayerInit(&huds[k], pls[k], hudPlayerCol(k),
                      (u16)(hudVram + k * HUD_VRAM_PER_PLAYER));

    resetEnemyAI(cantidadJugadores);
    shurikenInit();                    // (18/10) lanzas, balas y cuchillos
    Enemy* const enemies = enemyPoolAcquire();   // (25/11) pool COMPARTIDO: antes 5 x 1136 B de BSS permanente (heap)
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].state  = ENEMY_STATE_INACTIVE;
        enemies[i].sprite = NULL;
    }
    u16 maxAlive = dosJugadores ? L8_MAX_ALIVE_2P : L8_MAX_ALIVE_1P;
    spawnCd = 0; spawnDmaWait = 0;                    // (11/11)
    static u16 offTime[MAX_ENEMIES];
    for (u16 i = 0; i < MAX_ENEMIES; i++) offTime[i] = 0;

    static Traag traag;
    traagInit(&traag);
    for (u8 i = 0; i < L8_ROB_N; i++) robotInit(&rob8[i]);   // (18/11)
    u8   robSt = 0;                    // (18/11) robots del latigo: 0 sin salir, 1 en pelea, 2 destruidos
    u8   robSpawned = 0;
    u16  robCd = 0, robWait = 0;
    u8   robTopSt = 0;                 // (17/12) robots de la puerta de los foots (arriba): 0 sin salir, 1 en pelea, 2 destruidos
    bool bossStarted = FALSE;
    u8   bossMusicDelay = 0;     // (16/11) frames hasta arrancar el tema del jefe (tras el XGM2_stop)
    u8   bossDoorSfxDelay = 0;   // (16/11) frames hasta el portazo (capsule_door_sfx)
    u16  crushCd = 0;                  // (14/11) cuenta atras del "crush the turtles"
    pizzaInit8();                      // (14/11) la pizza de la pelea con Traag
    Sprite* doorSpr = NULL;            // (29/10) la puerta cerrada del fondo
    Sprite* doorFly = NULL;            // (29/10) la puerta ya volando
    s16     doorFlyX = 0;
    u8      doorHitMask = 0;           // (30/11) tortugas que ya se llevaron el golpe de la puerta
    u16     laserDelay = 0;            // (30/10) cuenta atras para que aparezcan los laseres

    const TechnoWave* wave = NULL;     // oleada en curso
    s16 topIdx      = -1;              // ultima oleada de arriba disparada
    s16 botIdx      = -1;              // (18/10) idem abajo
    bool botFired   = FALSE;
    u8  waveSpawned = 0;
    u8  waveTot     = 0;               // (20/10) n + extra de la dificultad
    s16 camLockX    = -1;
    bool pilHold    = FALSE;           // (14/11) camara trabada por las columnas
    bool pilDone    = FALSE;           // (14/11) ya se rompieron las 3
    u8  arm         = 0;               // frames con todos encima del ascensor
    u16 spawnWait   = 0;               // (10/10) frames sin poder hacer entrar al siguiente
    u16 doorCd      = 0;               // (23/10) espera entre los que salen por la puerta
    Sprite* footDoor = NULL;           // (14/11) la puerta animada del hueco de los foots
    u8  footDoorSt  = 0;               // 0 sin crear, 1 cerrada, 2 abriendose, 3 ya descartada
    u16 footDoorT   = 0;
    u16 rideAcc     = 0;               // (18/10) fraccion de px del viaje (Q8)

    // Revelado: PAL0 el mapa, PAL1 las tortugas, PAL2 los soldiers, PAL3 la
    // del blanco (18/10: blancos, columnas, laser y bolas; Traag la pisa al
    // entrar).
    u16 target[64];
    for (u16 i = 0; i < 16; i++) {
        target[i]      = pal_techno.data[i];
        target[16 + i] = playerSheetPalette()[i];
        target[32 + i] = enemySheetPalette()[i];
        target[48 + i] = foot_soldier_white_mega.palette->data[i];
    }
    for (u8 k = 0; k < nPl; k++) updatePlayer(pls[k]);
    drawPlayers(pls, nPl, cameraX, cameraY);
    SPR_update();

    XGM2_setLoopNumber(-1);
    playMusicVol(music_technodrome, VOL_MUSIC);

    static const u16 black[64] = { 0 };
    PAL_setColors(0, black, 64, DMA);
    PAL_fadeInAll(target, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    bool running = TRUE;
    bool allOut  = FALSE;
    bool win     = FALSE;
    SceneId jump = PAUSE_NO_JUMP;
    bool endWalk = FALSE;                  // (10/11) Traag muerto: las tortugas entran por la puerta
    u8   endPh[4] = { 0, 0, 0, 0 };        // 0 camina a la boca, 1 camina adentro, 2 ya entro
    bool endOut[4] = { FALSE, FALSE, FALSE, FALSE };   // (10/11) estaba fuera de juego al terminar
    u16  endT = 0;
    pauseReset();
    idleMissileReset();
    hurryReset();
    playerBadgeReset();   // (12/11)
    while (running) {
        jump = pausePoll(pls, nPl);
        if (jump != PAUSE_NO_JUMP) break;

        // --- Jugadores -----------------------------------------------------
        if (!endWalk) {
            for (u8 k = 0; k < nPl; k++) updatePlayer(pls[k]);
        } else {
            // (10/11) Final: caminan solas a la boca de la puerta, siguen hacia adentro y se esconden.
            endT++;
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                // (10/11) El que estaba fuera y vuelve a entrar con el continue mientras
                // termina el nivel (el continue sigue andando): camina a la puerta como los demas.
                if (endPh[k] >= 2 && endOut[k] && !isPlayerGameOver(p)) {
                    endOut[k] = FALSE; endPh[k] = 0;
                    p->state = STATE_IDLE; p->jumpZ = 0; p->jumpZq = 0;
                }
                if (endPh[k] >= 2) continue;
                if (isPlayerGameOver(p)) { endPh[k] = 2; endOut[k] = TRUE; continue; }
                s16 ox = (s16)(-10 * k), oy = (s16)(6 * k);        // la 2da un poco atras
                if (endPh[k] == 0) {
                    if (playerCutsceneWalkTo(p, (s16)(L8_END_X + ox - FOOT_DX), (s16)(L8_END_Y + oy)))
                        endPh[k] = 1;
                } else if (playerCutsceneWalkTo(p, (s16)(L8_END_IN_X + ox - FOOT_DX), (s16)(L8_END_IN_Y + oy))
                           || endT > L8_END_MAX_T) {
                    endPh[k] = 2;
                    if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);   // entro
                }
            }
        }
        idleMissileUpdate(pls, nPl, cameraX, cameraY);   // (14/10) modo ARCADE

        s16 leadX = scenePlayers[0].x;
        {
            bool any = FALSE;
            for (u8 k = 0; k < nPl; k++) {
                if (isPlayerGameOver(pls[k])) continue;
                if (!any || pls[k]->x > leadX) leadX = pls[k]->x;
                any = TRUE;
            }
        }
        s16 leadFeetX = (s16)(leadX + FOOT_DX);

        u16 alive = 0;
        for (u16 i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].state != ENEMY_STATE_INACTIVE) alive++;

        // --- Fases ------------------------------------------------------------
        if (phase == PH_TOP) {
            s16 leadScreenX = (s16)(leadX - cameraX);
            if (leadScreenX > CAM_DEAD_ZONE_RIGHT) {
                s16 nc = (s16)(cameraX + (leadScreenX - CAM_DEAD_ZONE_RIGHT));
                if (nc - cameraX > CAM_MAX_SPEED_X) nc = (s16)(cameraX + CAM_MAX_SPEED_X);
                if (camLockX >= 0 && nc > camLockX) nc = camLockX;
                if (nc > L8_TOP_CAM_MAX_X) nc = L8_TOP_CAM_MAX_X;
                if (nc > cameraX) cameraX = nc;
            }
            // Oleadas de arriba.
            // (26/10) La oleada siguiente espera a que no quede tubo ni tortuga
            // congelada: el hielo usa PAL2, la paleta de los soldiers.
            bool iceBusy = ttBusy();
            for (u8 k = 0; k < nPl; k++) if (playerIsFrozen(pls[k])) iceBusy = TRUE;
            if ((wave == NULL || waveSpawned >= waveTot) && topIdx + 1 < TOP_WAVES &&
                !iceBusy && leadFeetX >= topWaves[topIdx + 1].trigX) {
                topIdx++;
                wave = &topWaves[topIdx];
                waveSpawned = 0;
                waveTot = (u8)(wave->n + diffWaveExtra(wave->n));
                camLockX = wave->lockX;
                if (camLockX < cameraX) camLockX = cameraX;
            }
            // (14/11) Columnas: traba la camara y la suelta cuando estan las 3 rotas.
            if (!pilDone) {
                if (!pilHold && leadFeetX >= L8_PIL_TRIG) {
                    pilHold = TRUE;
                    camLockX = L8_PIL_LOCK;
                    if (camLockX < cameraX) camLockX = cameraX;
                } else if (pilHold && thPillarsAllDead()) {
                    pilHold = FALSE;
                    pilDone = TRUE;
                    camLockX = -1;
                }
            }
            bool wavesDone = (topIdx == TOP_WAVES - 1 && wave && waveSpawned >= waveTot &&
                              alive == 0);
            // El ascensor arranca con todos los que siguen en juego encima.
            bool all = wavesDone;
            u8 inGame = 0;
            for (u8 k = 0; k < nPl && all; k++) {
                if (!countsForElevator(pls[k])) continue;
                inGame++;
                if (!onPad(pls[k], elevX, elevY)) all = FALSE;
            }
            if (all && inGame) {
                if (++arm >= L8_ARM_FRAMES) {
                    phase = PH_RIDE;
                    for (u8 k = 0; k < nPl; k++) clampToPad(pls[k], elevX, elevY);
                    elevSfxPlay();
                }
            } else {
                arm = 0;
            }
            if (phase == PH_TOP) {
                for (u8 k = 0; k < nPl; k++) {
                    setPlayerLane(pls[k], L8_TOP_LANE_T, L8_TOP_LANE_B);
                    setPlayerLeftBound(pls[k], cameraX);
                    // A la derecha del pasillo solo esta el ascensor (su
                    // borde derecho es diagonal: depende de la Y).
                    s16 rb = (s16)(cameraX + SCREEN_W - PLAYER_SPRITE_W);
                    s16 padR = padRightX(pls[k], elevX, elevY);
                    setPlayerRightBound(pls[k], (rb < padR) ? rb : padR);
                }
            }
        } else if (phase == PH_RIDE) {
            if (!XGM2_isPlayingPCM(1 << L8_ELEV_SFX_CH)) elevSfxPlay();
            // (18/10) Frena al llegar: en los ultimos L8_RIDE_SLOW px la
            // velocidad baja en proporcion a lo que falta (Q8, minimo 0,5 px/f).
            s16 left = (s16)(L8_BOT_CAM_Y - cameraY);
            u16 vq = (u16)L8_RIDE_SPEED << 8;
            if (left < L8_RIDE_SLOW) {
                vq = (u16)(((u32)left << 8) * L8_RIDE_SPEED / L8_RIDE_SLOW);
                if (vq < 128) vq = 128;
            }
            rideAcc = (u16)(rideAcc + vq);
            s16 s = (s16)(rideAcc >> 8);
            rideAcc &= 0xFF;
            if (s > left) s = left;
            elevX += s; elevY += s;
            cameraX += s; cameraY += s;
            for (u8 k = 0; k < nPl; k++) {
                pls[k]->x += s;
                pls[k]->y += s;
                clampToPad(pls[k], elevX, elevY);
            }
            if (cameraY >= L8_BOT_CAM_Y) {
                phase = PH_BOTTOM;
                XGM2_stopPCM(L8_ELEV_SFX_CH);
                botIdx = 0;
                wave = &botWaves[0];
                botFired = TRUE;
                waveSpawned = 0;
                waveTot = (u8)(wave->n + diffWaveExtra(wave->n));
                camLockX = cameraX;
            }
        } else {
            s16 leadScreenX = (s16)(leadX - cameraX);
            if (leadScreenX > CAM_DEAD_ZONE_RIGHT) {
                s16 nc = (s16)(cameraX + (leadScreenX - CAM_DEAD_ZONE_RIGHT));
                if (nc - cameraX > CAM_MAX_SPEED_X) nc = (s16)(cameraX + CAM_MAX_SPEED_X);
                if (camLockX >= 0 && nc > camLockX) nc = camLockX;
                if (nc > L8_BOT_CAM_MAX_X) nc = L8_BOT_CAM_MAX_X;
                if (nc > cameraX) cameraX = nc;
            }
            // (18/10) Oleadas de abajo despues de la de llegada.
            if (botIdx >= 0 && (wave == NULL || waveSpawned >= waveTot) && alive == 0 &&
                botIdx + 1 < BOT_WAVES && leadFeetX >= botWaves[botIdx + 1].trigX) {
                botIdx++;
                wave = &botWaves[botIdx];
                waveSpawned = 0;
                waveTot = (u8)(wave->n + diffWaveExtra(wave->n));
                camLockX = wave->lockX;
                if (camLockX < cameraX) camLockX = cameraX;
            }
            for (u8 k = 0; k < nPl; k++) {
                setPlayerLane(pls[k], L8_BOT_LANE_T, L8_BOT_LANE_B);
                // A la izquierda del ascensor esta el pozo (borde diagonal).
                s16 lb = padLeftX(pls[k], elevX, elevY);
                setPlayerLeftBound(pls[k], (cameraX > lb) ? cameraX : lb);
                s16 rbB = (s16)(cameraX + SCREEN_W - PLAYER_SPRITE_W);
                if (!endWalk) {
                    // (14/11) la pared diagonal: tambien al subir contra ella (si no, la Y que cambia
                    // te deja del otro lado), igual que el borde del ascensor.
                    s16 wr = botWallRightX(pls[k]);
                    if (wr < rbB) rbB = wr;
                    if (pls[k]->x > wr) pls[k]->x = wr;
                }
                setPlayerRightBound(pls[k], rbB);
            }
        }
        for (u8 k = 0; k < nPl; k++) setPlayerCamera(pls[k], cameraX);
        // (06/12) "HURRY UP!": no en el viaje del ascensor, ni con Traag, ni en la salida final.
        hurryUpdate(cameraX, cameraY, phase != PH_RIDE && !bossStarted && !endWalk && !win);

        // --- P2 que se suma en plena partida (no durante el viaje) ------------
        if (nPl == 1 && phase != PH_RIDE) {
            u8 ch2 = p2JoinPoll(hudPlayerCol(1));
            if (ch2 != 0xFF) {
                cantidadJugadores = 2;
                initPlayer(&scenePlayers[1], ch2, playerJoy(1), PAL1,
                           (s16)(getPlayerWorldX(&scenePlayers[0]) - 48), getPlayerY(&scenePlayers[0]));
                setPlayerLane(&scenePlayers[1], phase == PH_TOP ? L8_TOP_LANE_T : L8_BOT_LANE_T,
                              phase == PH_TOP ? L8_TOP_LANE_B : L8_BOT_LANE_B);
                setPlayerEndWall(&scenePlayers[1], 0, 0);
                setPlayerCamera(&scenePlayers[1], cameraX);
                setPlayerLeftBound(&scenePlayers[1], cameraX);
                setPlayerRightBound(&scenePlayers[1], cameraX + SCREEN_W - PLAYER_SPRITE_W);
                hudPlayerInit(&huds[1], &scenePlayers[1], hudPlayerCol(1),
                              (u16)(hudVram + HUD_VRAM_PER_PLAYER));
                nPl          = 2;
                dosJugadores = TRUE;
                maxAlive     = L8_MAX_ALIVE_2P;
                resetEnemyAI(2);
            }
        }
        for (u8 k = 0; k < nPl; k++) hudPlayerUpdate(&huds[k]);

        // (10/11) Con Traag ya muerto (endWalk) el continue vuelve a andar: antes quedaba
        // congelado a mitad de la seleccion de tortuga y el nivel terminaba encima.
        bool dying = bossStarted && traagIsDying(&traag) && !endWalk;
        if (!dying && continueStepAll(conts, pls, huds, nPl, fps)) { allOut = TRUE; break; }

        // --- (14/11) La puerta de los foots ---------------------------------------
        // Se crea al acercarse la camara (oculta hasta que el hueco entra en pantalla). Al arrancar la
        // oleada de la puerta suena capsule_door_sfx y se abre una vez: LEAD cerrada, despues los cuadros
        // 1-4 de a STEP, HOLD abierta; se descarta y recien ahi sale el 1ro (ver footDoorSt en el spawn).
        // Sin VRAM no se crea y los foots salen directo. Al irse del tramo de arriba se suelta.
        if (footDoorSt < 3) {
            bool doorWave = (phase == PH_TOP && wave && wave->side[0] == L8_SIDE_DOOR);
            if (phase != PH_TOP) {
                if (footDoor) { SPR_releaseSprite(footDoor); footDoor = NULL; }
                footDoorSt = 3;
            } else {
                if (footDoorSt == 0 && (cameraX >= L8_FDOOR_SHOW_X || doorWave)) {
                    footDoor = SPR_addSpriteSafe(&techno_door_foots, 0, -256,
                                                 TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                    if (footDoor) {
                        SPR_setDepth(footDoor, SPR_MAX_DEPTH);   // detras de todos
                        SPR_setFrame(footDoor, 0);
                        footDoorSt = 1;
                    } else if (doorWave) {
                        footDoorSt = 3;                          // sin VRAM: sale sin animacion
                        // (10/12) pero con el sonido de la puerta (antes salian en silencio)
                        XGM2_playPCMEx(elevator_door_sfx, sizeof(elevator_door_sfx),
                                       SOUND_PCM_CH3, 15, TRUE, FALSE);
                    }
                }
                if (footDoorSt == 1 && doorWave) {
                    footDoorSt = 2;
                    footDoorT  = 0;
                    // (10/12) Reporte de un tester: "las puertas no parecian tener sonido". capsule_door_sfx es el WAV
                    // mas bajo de todos (pico 4424/32767); se usa la misma toma amplificada de las puertas de los
                    // ascensores del 1-1 (elevator_door_sfx, x5,9: ver audio.res).
                    XGM2_playPCMEx(elevator_door_sfx, sizeof(elevator_door_sfx),
                                   SOUND_PCM_CH3, 15, TRUE, FALSE);
                }
                if (footDoorSt == 2) {
                    footDoorT++;
                    u16 fr = 0;
                    if (footDoorT >= L8_FDOOR_LEAD) {
                        fr = (u16)(1 + (footDoorT - L8_FDOOR_LEAD) / L8_FDOOR_STEP);
                        if (fr > 4) fr = 4;
                    }
                    SPR_setFrame(footDoor, (s16)fr);
                    if (footDoorT >= L8_FDOOR_LEAD + 4 * L8_FDOOR_STEP + L8_FDOOR_HOLD) {
                        SPR_releaseSprite(footDoor);
                        footDoor = NULL;
                        footDoorSt = 3;
                    }
                }
                if (footDoor) {      // mismo cuidado que doorSpr: la X del VDP da la vuelta
                    s16 fdx = (s16)(L8_FDOOR_X - cameraX);
                    if (fdx >= SCREEN_W || fdx <= -32) {
                        SPR_setVisibility(footDoor, HIDDEN);
                    } else {
                        SPR_setVisibility(footDoor, VISIBLE);
                        SPR_setPosition(footDoor, fdx, (s16)(L8_FDOOR_Y - cameraY));
                    }
                }
            }
        }

        // --- Hacer entrar a los de la oleada en curso ------------------------
        if (doorCd) doorCd--;
        if (spawnCd) spawnCd--;                      // (11/11)
        if (wave && phase != PH_RIDE) {
            s16 lt = (phase == PH_TOP) ? L8_TOP_LANE_T : L8_BOT_LANE_T;
            s16 lb = (phase == PH_TOP) ? L8_TOP_LANE_B : L8_BOT_LANE_B;
            while (waveSpawned < waveTot && alive < maxAlive) {
                u8 we = (u8)(waveSpawned % wave->n);   // los extra repiten la tabla
                u16 i;
                for (i = 0; i < MAX_ENEMIES; i++)
                    if (enemies[i].state == ENEMY_STATE_INACTIVE) break;
                if (i >= MAX_ENEMIES) break;
                if (!sprVramFits(enemySheetDef(wave->type[we])->maxNumTile)) {
                    // (10/10) Red de seguridad: si el que sigue no entra en
                    // VRAM por L8_SPAWN_GIVEUP cuadros, se saltea. Sin esto la
                    // oleada nunca "terminaba", la camara quedaba trabada y el
                    // ascensor no arrancaba.
                    if (++spawnWait >= L8_SPAWN_GIVEUP) { spawnWait = 0; waveSpawned++; }
                    break;
                }
                spawnWait = 0;
                if (!spawnGate()) break;            // (11/11) de a uno
                // (18/10) Abajo todos entran por la DERECHA: el jugador tiene
                // que avanzar.
                s8 sd = (phase == PH_BOTTOM) ? 1 : wave->side[we];
                if (sd == L8_SIDE_DOOR) {
                    if (doorCd || footDoorSt == 1 || footDoorSt == 2) break;   // de a uno; (14/11) esperan a la puerta
                    spawnDoorEnemy(&enemies[i], lt, lb);
                    doorCd = L8_DOOR_GAP;
                } else {
                    spawnWaveEnemy(&enemies[i], sd, wave->type[we], cameraX, lt, lb);
                }
                spawnDone();
                waveSpawned++;
                alive++;
            }
            // (17/12) con la oleada de la puerta limpia, la camara sigue trabada hasta que caen los 3 robots de arriba
            const bool robTopHold = (phase == PH_TOP && topIdx == L8_ROB_TOP_WAVE && robTopSt != 2);
            if (waveSpawned >= waveTot && alive == 0 && !pilHold && robSt != 1 && !robTopHold) camLockX = -1;
        }

        // (18/10) La Y de camara para lo que dibuja enemy.c (soldiers y sus
        // proyectiles) y player.c.
        stageCamY = cameraY;

        // --- (17/12) Los 3 robots del latigo despues de la oleada de la puerta de los foots (arriba) ---------
        // Salen al caer el ultimo morado de la puerta; la camara queda quieta y se suelta cuando los 3 estan destruidos
        // (ver robTopHold en el spawn de la oleada). Mismo pool y misma logica que los de antes de Traag (mas abajo).
        if (phase == PH_TOP && robTopSt == 0 && topIdx == L8_ROB_TOP_WAVE && wave == &topWaves[L8_ROB_TOP_WAVE] &&
            waveSpawned >= waveTot && alive == 0 && !pilHold) {
            robTopSt = 1;
            camLockX = cameraX;
            robCd = L8_ROB_TOP_START; robWait = 0; robSpawned = 0;
        }
        if (robTopSt == 1) {
            camLockX = cameraX;
            if (robCd) robCd--;
            if (robSpawned < L8_ROB_N && !robCd) {
                if (rob8Spawn(robSpawned, cameraX, TRUE)) {
                    robSpawned++; robWait = 0; robCd = L8_ROB_GAP;
                } else if (++robWait >= L8_ROB_GIVEUP) {
                    robSpawned++; robWait = 0;       // sin VRAM: se saltea ese
                }
            }
            rob8Update(pls, nPl, cameraX, fps);
            if (robSpawned >= L8_ROB_N && !rob8AnyActive()) {
                robTopSt = 2;
                rob8Release();                       // el pool lo reusan los robots de abajo
                robSpawned = 0;
                camLockX = -1;
            }
        }

        // --- (18/11) Los 3 robots del latigo antes de Traag --------------------------------
        // Salen al limpiar la ultima oleada con la camara ya al fondo; camara trabada hasta que caen
        // los 3 (el boss no arranca antes: ver robSt en la condicion de Traag).
        if (phase == PH_BOTTOM && robSt == 0 && botIdx == BOT_WAVES - 1 && botFired &&
            waveSpawned >= waveTot && alive == 0 && cameraX >= L8_BOT_CAM_MAX_X) {
            robSt = 1;
            camLockX = cameraX;
            robCd = 0; robWait = 0;
        }
        if (robSt == 1) {
            camLockX = cameraX;
            if (robCd) robCd--;
            if (robSpawned < L8_ROB_N && !robCd) {
                if (rob8Spawn(robSpawned, cameraX, FALSE)) {
                    robSpawned++; robWait = 0; robCd = L8_ROB_GAP;
                } else if (++robWait >= L8_ROB_GIVEUP) {
                    robSpawned++; robWait = 0;       // sin VRAM: se saltea ese (como las oleadas)
                }
            }
            rob8Update(pls, nPl, cameraX, fps);
            if (robSpawned >= L8_ROB_N && !rob8AnyActive()) robSt = 2;
        }

        // --- Foot soldiers -----------------------------------------------------
        enemySetScreenWalls((camLockX >= 0 && cameraX >= camLockX) || cameraX >= L8_BOT_CAM_MAX_X);   // (12/11)
        separateEnemies(enemies, MAX_ENEMIES);
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state == ENEMY_STATE_INACTIVE) continue;
            setEnemyCamera(e, cameraX);
            updateEnemyN(e, pls, nPl);
            if (e->state == ENEMY_STATE_INACTIVE) continue;
            // (10/10) Red de seguridad: uno que quedo lejos de la pantalla
            // mucho tiempo (trabado contra algo) se saca, para que la oleada
            // pueda terminar y la camara se destrabe.
            {
                s16 sx = (s16)(e->x - cameraX);
                if (sx < -L8_OFF_MARGIN || sx > SCREEN_W + L8_OFF_MARGIN) {
                    if (++offTime[i] >= L8_OFF_GIVEUP) {
                        if (e->sprite) SPR_releaseSprite(e->sprite);
                        e->sprite = NULL;
                        e->state  = ENEMY_STATE_INACTIVE;
                        offTime[i] = 0;
                        continue;
                    }
                } else offTime[i] = 0;
            }
            if (e->sprite && !enemyHeldFootDrawn(e))   // (02/12) el foot que sujeta lo ubica la tortuga
                SPR_setPosition(e->sprite, e->x - cameraX + enemyShakeX(e),
                                e->y - e->footOffset - e->jumpZ - cameraY);
        }
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;
            Player* att = NULL;
            bool    knock = FALSE;   // (13/11) patada voladora: derriba
            s16 dmg = 0;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerAttackHitsEnemy(pls[k], &enemies[i])) continue;   // (02/10) hurtbox por tipo
                dmg = enemyPlayerDamage(&enemies[i], pls[k], &knock); att = pls[k];
                break;
            }
            if (dmg > 0) {
                damageEnemy(&enemies[i], dmg);          // (16/10) suena hit_foot adentro

                if (knock && enemies[i].state == ENEMY_STATE_HURT) enemyKnockdown(&enemies[i], att);   // (13/11)
                if (att && enemies[i].state == ENEMY_STATE_DEAD) {
                    // (08/11) sin sfxBoom: la explosion suena al caer (enemyDeathPush)
                    addPlayerScore(att, 1);
                    // (27/09) El golpe que lo mata lo lanza (ver ENEMY_DEATH_PUSH).
                    enemyDeathPush(&enemies[i], (s16)(att->x + PLAYER_SPRITE_W / 2),
                                   getPlayerDir(att), isPlayerSpecialAttack(att));
                }
            }
        }
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state != ENEMY_STATE_ATTACK) continue;
            for (u8 k = 0; k < nPl; k++) {
                if (!enemyCanHitPlayer(e, pls[k])) continue;   // (15/10)
                if (!enemyTryHitPlayerBox(e, getPlayerHurtX(pls[k]), getPlayerY(pls[k]),
                                          PLAYER_BODY_HALF_W)) continue;
                enemyHitPlayerSfx(e);   // (15/12) hit_turtles, o la cuchillada del arcade
                enemyDamagePlayer(e, pls[k]);
                break;
            }
        }

        // --- (18/10) Lanzas, balas y cuchillos ----------------------------------
        shurikenUpdate(cameraX);
        for (u8 k = 0; k < nPl; k++)
            if (shurikenBreakByPlayerAttack(pls[k]))   // (08/12) romper en el aire: el golpe de los robots del latigo
                XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx),
                               SOUND_PCM_CH3, 15, TRUE, FALSE);
        {
            s16 hitX = 0;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerCanBeHit(pls[k])) continue;
                if (!shurikenCheckHitPlayer(getPlayerWorldX(pls[k]), getPlayerY(pls[k]), &hitX))
                    continue;
                shurikenHitPlayerSfx();   // (15/12) hit_turtles, o la cuchillada del arcade si es el cuchillo
                if (shurikenLastHitLight()) damagePlayerLight(pls[k], hitX);   // (01/11) shuriken y cuchillo: reaccion liviana
                else                        damagePlayer(pls[k], hitX);
            }
        }

        // --- (18/10) Columnas con laser (arriba) y bolas (viaje) ----------------
        thPillarsUpdate(pls, nPl, cameraX, cameraY);
        thBallsUpdate(pls, nPl, cameraX, cameraY, elevX, elevY,
                      phase == PH_RIDE && cameraY < L8_BALLS_STOP_Y);
        // (25/10) Tubos de spray congelante en el piso de los triangulos
        // (solo arriba; al arrancar el ascensor se sueltan).
        if (phase == PH_TOP)
            ttUpdate(pls, nPl, cameraX, cameraY, L8_TOP_LANE_T, L8_TOP_LANE_B, leadFeetX,
                     alive == 0 && (wave == NULL || waveSpawned >= waveTot));
        else
            ttRelease();
        // (10/11) Rayo del pod de la pared (solo arriba, mientras se ve).
        tbUpdate(pls, nPl, cameraX, cameraY, L8_TOP_LANE_T, phase == PH_TOP);

        // --- (29/10) La puerta del fondo -----------------------------------------
        // Cerrada (sprite sobre el hueco que trae el mapa) mientras se pelea con
        // la ultima oleada; el sprite se crea cuando la camara se acerca. Sin
        // VRAM no se crea y queda el hueco abierto (no pasa nada mas).
        if (!bossStarted && !doorSpr && phase == PH_BOTTOM && cameraX >= L8_DOOR_SHOW_X) {
            doorSpr = SPR_addSprite(&techno_door_closed, 0, -256,
                                    TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (doorSpr) SPR_setDepth(doorSpr, SPR_MAX_DEPTH);   // detras de todos
        }
        // (03/11) BUG: el sprite se crea con la camara en 4000, cuando la puerta
        // todavia esta a 580 px de la pantalla; la X de un sprite del VDP es de
        // 9 bits, asi que pasados ~464 px "da la vuelta" y aparecia un fantasma
        // de la puerta en la esquina izquierda hasta que la camara la alcanzaba.
        // Solo se muestra cuando de verdad entra en pantalla.
        if (doorSpr) {
            s16 dx = (s16)(L8_DOOR_X - cameraX);
            if (dx >= SCREEN_W || dx <= -48) {
                SPR_setVisibility(doorSpr, HIDDEN);
            } else {
                SPR_setVisibility(doorSpr, VISIBLE);
                SPR_setPosition(doorSpr, dx, (s16)(L8_DOOR_Y - cameraY));
            }
        }

        // --- Jefe: Traag -------------------------------------------------------
        if (!bossStarted && phase == PH_BOTTOM && botFired && botIdx == BOT_WAVES - 1 &&
            waveSpawned >= waveTot && robSt == 2 &&
            alive == 0 && cameraX >= L8_BOT_CAM_MAX_X && leadFeetX >= L8_BOSS_FEET_X) {
            bossStarted = TRUE;
            pz8On = TRUE;                  // (14/11) aparece la pizza
            crushCd = L8_CRUSH_FIRST;
            // (16/11) Reporte (0.5.3+, hard y emu): al tirar la puerta Traag el audio se
            // "desarma" (ruido). Antes aca se hacia en UN frame: XGM2_play(tema del jefe) +
            // PCM del portazo + spawn de sprites (DMA). El XGM2_play lo procesa el Z80 en su
            // ciclo y un PCM disparado en el mismo frame lo puede pisar (mismo riesgo que ya
            // documenta boss_vo.c); con la DMA frenando al Z80 en ese frame, peor. Ahora se
            // corta el tema del nivel y el tema del jefe entra 2 frames despues y el portazo
            // a los 8 (como la voz de los jefes con boss_vo).
            XGM2_stop();
            bossMusicDelay   = 2;
            bossDoorSfxDelay = 8;
            // (29/10) Traag revienta la puerta y sale por el hueco. Primero se
            // suelta la puerta cerrada (su VRAM), despues entra Traag y al final,
            // si queda lugar, la puerta volando.
            if (doorSpr) { SPR_releaseSprite(doorSpr); doorSpr = NULL; }
            traagSpawnDoor(&traag, (s16)(cameraX + 24), (s16)(cameraX + SCREEN_W - 24),
                           L8_BOT_LANE_T, L8_BOT_LANE_B, NULL,
                           L8_BOSS_DOOR_X, L8_BOSS_DOOR_Y, L8_BOSS_DOOR_HOLD);
            doorFly = SPR_addSpriteSafe(&techno_door_fly, 0, -256,
                                        TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (doorFly) SPR_setDepth(doorFly, SPR_MAX_DEPTH);
            doorFlyX = L8_DOORFLY_X;
            doorHitMask = 0;
            laserDelay = L8_LASER_DELAY;
        }
        if (bossMusicDelay && --bossMusicDelay == 0) {
            XGM2_setLoopNumber(-1);        // SIEMPRE antes del play (el driver lo latchea)
            playMusicVol(music_boss, VOL_MUSIC);
        }
        if (bossDoorSfxDelay && --bossDoorSfxDelay == 0)          // (10/12) la toma amplificada (ver la de los foots)
            XGM2_playPCMEx(elevator_door_sfx, sizeof(elevator_door_sfx),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
        // (30/10) Las tres barras laser del hueco (electrocutan, ver techno_lasers.h).
        if (laserDelay) { if (--laserDelay == 0) tlStart(); }
        tlUpdate(pls, nPl, cameraX, cameraY);
        if (doorFly) {
            doorFlyX = (s16)(doorFlyX - L8_DOORFLY_SPD);
            if (doorFlyX + L8_DOORFLY_W <= cameraX) {       // salio por la izquierda
                SPR_releaseSprite(doorFly);
                doorFly = NULL;
            } else {
                s16 fx = (s16)(doorFlyX - cameraX);       // (03/11) mismo cuidado que doorSpr
                if (fx >= SCREEN_W) {
                    SPR_setVisibility(doorFly, HIDDEN);
                } else {
                    SPR_setVisibility(doorFly, VISIBLE);
                    SPR_setPosition(doorFly, fx, (s16)(L8_DOORFLY_Y - cameraY));
                }
                // (30/11) Golpe a las tortugas que cruza (tambien en el aire: la puerta es alta).
                s16 dcx = (s16)(doorFlyX + L8_DOORFLY_W / 2);
                for (u8 k = 0; k < nPl; k++) {
                    if (doorHitMask & (1 << k)) continue;
                    Player* p = pls[k];
                    if (isPlayerGameOver(p) || !playerCanBeHitAir(p)) continue;
                    s16 dyl = (s16)(getPlayerY(p) - L8_DOORFLY_LANE);
                    if (dyl < 0) dyl = (s16)-dyl;
                    if (dyl > L8_DOORFLY_TOL_Y) continue;
                    s16 dxl = (s16)(getPlayerHurtCX(p) - dcx);
                    if (dxl < 0) dxl = (s16)-dxl;
                    if (dxl > L8_DOORFLY_REACH) continue;
                    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                    playerHitBarsKnockdownAir(p, (s16)(doorFlyX + L8_DOORFLY_W), L8_DOORFLY_BARS);   // sale hacia donde va la puerta
                    doorHitMask |= (u8)(1 << k);
                }
            }
        }
        if (bossStarted) {
            traagUpdate(&traag, pls, nPl, cameraX, cameraY);
            // (14/11) La voz de Traag, cada tanto mientras pelea (no al morir).
            if (!traagIsDying(&traag) && !traagIsGone(&traag)) {
                if (crushCd) crushCd--;
                else {
                    XGM2_playPCMEx(crush_the_turtles_vo, sizeof(crush_the_turtles_vo),
                                   SOUND_PCM_CH2, 15, TRUE, FALSE);
                    crushCd = (u16)(L8_CRUSH_MIN + (random() % L8_CRUSH_RND));
                }
            }
            pizzaUpdate8(pls, nPl, cameraX, cameraY);
            traagMissileUpdate(pls, nPl, cameraX, cameraY);
            s8 killer = -1;
            if (traagPlayerHits(&traag, pls, nPl, &killer) && killer >= 0)
                addPlayerScore(pls[(u8)killer], 5);
            // (10/11) Las barras desaparecen apenas Traag empieza a morir.
            if (traagIsDying(&traag)) { laserDelay = 0; if (tlActive()) tlEnd(); }
            if (traagIsGone(&traag) && !endWalk) {
                endWalk = TRUE; endT = 0;
                for (u8 k = 0; k < nPl; k++) {
                    if (isPlayerGameOver(pls[k])) continue;   // (10/11) el caido no se toca
                    pls[k]->state = STATE_IDLE;
                    pls[k]->jumpZ = 0; pls[k]->jumpZq = 0;
                }
            }
            if (endWalk) {
                bool all = TRUE, anySel = FALSE;
                for (u8 k = 0; k < nPl; k++) {
                    if (endPh[k] < 2) all = FALSE;
                    if (conts[k].state == CONT_SELECTING) anySel = TRUE;   // (10/11) eligiendo tortuga: esperarlo
                }
                if ((all && !anySel) || endT > L8_END_MAX_T + 660) { win = TRUE; running = FALSE; }
            }
        }

        // --- Fondo, ascensor y sprites -----------------------------------------
        if (!PAL_isDoingFade()) techPalStep();     // (18/10)
        sbgUpdate2D(cameraX, cameraY);
        elevFine = elevUpdate((s16)(elevX - cameraX), DMA_QUEUE);
        applyScroll(cameraX, cameraY, elevFine, DMA_QUEUE);
        drawPlayers(pls, nPl, cameraX, cameraY);

        playerBadgeUpdate(pls, nPl, cameraX, cameraY);   // (12/11)
        cpuMeterTick(BG_A);   // (25/11) medidor de CPU de la build de testers
        heapGuardFix();   // (30/11) cada cuadro: si la pila piso el fin del heap, el siguiente MEM_alloc no se la lleva (heap_guard.h; reporte: ILLEGAL INSTRUCTION en el ascensor del Technodrome)
        SPR_update();
        SYS_doVBlankProcess();
    }

    if (win && !allOut) {
        for (u8 k = 0; k < nPl; k++) playerPersistSave(pls[k]);
        XGM2_stop();
        XGM2_setLoopNumber(0);
        playMusicVol(music_scene_clear, VOL_MUSIC);
        u16 hold = (IS_PAL_SYSTEM ? 50 : 60) * L8_CLEAR_SECS;
        while (hold > 0) { hold--; SYS_doVBlankProcess(); }
        XGM2_stop();
        XGM2_setLoopNumber(-1);
    }

    if (phase == PH_RIDE) XGM2_stopPCM(L8_ELEV_SFX_CH);   // salio en pleno viaje
    thRelease();               // (18/10)
    ttRelease();               // (25/10)
    tbRelease();               // (10/11)
    shurikenReleaseAll();
    stageCamY = 0;
    if (doorSpr) { SPR_releaseSprite(doorSpr); doorSpr = NULL; }   // (29/10)
    if (doorFly) { SPR_releaseSprite(doorFly); doorFly = NULL; }
    if (footDoor) { SPR_releaseSprite(footDoor); footDoor = NULL; }   // (14/11)
    tlEnd();                                                       // (30/10)
    traagRelease(&traag);
    rob8Release();                                                 // (18/11)
    pizzaRelease8();                                               // (14/11)
    DMA_setMaxQueueSizeToDefault();
    VDP_setTextPriority(0);
    VDP_setTextPalette(PAL0);
    VDP_setTextPlane(BG_A);
    hurryRelease();
    clearScene();          // tambien vuelve el scroll a modo plano
    if (jump != PAUSE_NO_JUMP) return jump;
    if (win && !allOut) return SCENE_9_1;   // (18/10) 6-1 -> 6-2, sin titulo
    return SCENE_GAME_OVER;
}

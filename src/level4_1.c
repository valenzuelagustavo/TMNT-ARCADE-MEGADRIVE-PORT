// ===========================================================================
// level4_1.c - Scene 4: el ESTACIONAMIENTO (garage) (26/09; fondo y props 01/10)
// ===========================================================================
// El motor es stage_level.c, el mismo de la cloaca: aca van los datos, los
// PROPS del estacionamiento y los dos jefes.
//
// FONDO (01/10): bg_garage_new.png, armado por
// tools/gen_level4_1_bg.py (ver el encabezado del script). Mismo encuadre que
// el de Ray mas 16 px de piso abajo: la camara baja hasta ahi (camYMax). El
// AUTO estacionado y la PUERTA del ascensor estan pintados en el fondo; cuando
// tienen que moverse se cambia esa region del fondo por otra variante
// (sbgSetVariant): asi no ocupan VRAM de sprites mientras estan quietos.
//
// PROPS (ubicados segun bg_garage_new_assets_ubication.png):
//   - Cartel "20 MPH": (14/10) al golpearlo sale disparado como los
//     parquimetros del 2-1: arrancado de raiz, se arrastra en X alejandose de
//     la tortuga hasta salir de camara y mata a los soldiers que cruza
//     (garage_sign20_fly, tools/gen_garage_sign_fly.py). Antes quedaba
//     torcido (frame 1, que ya no se usa).
//   - Cartel "ONE WAY": al golpearlo da una vuelta entera y vuelve al frame 0.
//     Se puede volver a golpear.
//   - Conos: al golpearlos salen volando en X hacia donde los empujo el golpe
//     hasta salir de camara. Les pegan a los foot soldiers que cruzan.
//   - Barriles explosivos: al golpearlos se prende la mecha (frames 1..4, dos
//     vueltas) y explotan (la explosion del misil del sewer). La explosion
//     lastima a las tortugas y mata a los soldiers que agarra.
//   - El AUTO: cuando una tortuga se le acerca, sale del lugar POR DELANTE de
//     todo (el sprite reemplaza al dibujo del fondo) hacia abajo del nivel,
//     hasta salir de camara. Si atropella a una tortuga, la tira y le saca
//     vida.
// Los props son sprites que existen solo cerca de camara (como los
// parquimetros del 2-1), con la paleta del fondo (PAL0).
//
// JEFES: al llegar al fondo se abre la PERSIANA del ascensor y salen BEBOP y
// ROCKSTEADY. Juntos son 210 + 169 tiles de sprites: con una tortuga entran
// los dos a la vez; con dos tortugas no hay VRAM, asi que Rocksteady espera
// en el ascensor y sale cuando hay lugar (en la practica, cuando cae Bebop).
// (03/10) Bebop y Rocksteady comparten PALETA (las hojas nuevas):
// los dos se dibujan en PAL3 (la carga Bebop al salir), con April. El
// parpadeo de vida baja NO toca PAL3: al salir Bebop se carga en PAL2 la
// version quemada de la paleta compartida (en las peleas con jefes nunca hay
// foot soldiers) y el jefe con poca vida pasa SU sprite a PAL2 cada 4 frames
// (flashPal de las arenas, boss_flash.h). Asi parpadea solo ese jefe.
//
// Musica (01/10): "11 - Parking Garage (Scene 2-3)" (music_garage).
// Al ganar: Scene 5 (la autopista).
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "level4_1.h"          // pal_garage, bg_garage_*, garage_* (rescomp)
#include "level4_1_far.h"      // (25/10) garage_capsule, cork_bubble (FAR)
#include "level4_1_bg.h"       // regiones y posiciones (generado)
#include "stage_level.h"
#include "enemy.h"             // ENEMY_TYPE_*, sprVramFits
#include "bebop.h"
#include "rocksteady.h"
#include "baxter_fly.h"      // (19/11) jefe del garage en Mega Mode (reemplaza a Bebop+Rocksteady)
#include "audio.h"
#include "boss_vo.h"           // (01/10)
#include "garage_van.h"        // (30/10) la camioneta de las tortugas
#include "props_2_1.h"         // (12/10) pizza_time_bubble (el globo del 2-1)
#include "pizza_far.h"        // (12/11) pizza_box: la caja de pizza de todos los niveles (PAL1, la de las tortugas)
#include "sfx_mix.h"

#define SCREEN_W            320
#define LVL41_W            1288
#define LVL41_CAM_MAX_X    (LVL41_W - SCREEN_W)     // 968
#define LVL41_WALK_Y_MIN    128
#define LVL41_WALK_Y_MAX    232      // (01/10) 16 px mas de piso que el de Ray
#define LVL41_CAM_Y_MAX      16

static const SbgRaw garage41 = {
    (const u32*) bg_garage_tiles,
    (const u16*) bg_garage_map,
    LVL41_BG_W, LVL41_BG_ROWS,
    &pal_garage,
};

static const SbgRegion garageRegs[3] = {
    { LVL41_REG_CAR_C0, LVL41_REG_CAR_R0, LVL41_REG_CAR_W, LVL41_REG_CAR_H,
      LVL41_REG_CAR_NVAR, (const u16*) bg_garage_var + LVL41_REG_CAR_OFF },
    { LVL41_REG_DOOR_C0, LVL41_REG_DOOR_R0, LVL41_REG_DOOR_W, LVL41_REG_DOOR_H,
      LVL41_REG_DOOR_NVAR, (const u16*) bg_garage_var + LVL41_REG_DOOR_OFF },
    // (31/10) las puertas traseras de la camioneta TCRI (truck_door.png)
    { LVL41_REG_TRUCK_C0, LVL41_REG_TRUCK_R0, LVL41_REG_TRUCK_W, LVL41_REG_TRUCK_H,
      LVL41_REG_TRUCK_NVAR, (const u16*) bg_garage_var + LVL41_REG_TRUCK_OFF },
};

// ---------------------------------------------------------------------------
// OLEADAS
// ---------------------------------------------------------------------------
// (12/10) Del video del arcade (gameplayARCADE/tmnt.avi, 612-730 s): la camara
// del arcade es la del port + 202 px (mismo fondo, escala 1:1). Ver
// claude/garage-arcade-oleadas-12-10.md. BK = bajan del fondo del piso: los
// morados de la caja del camion (x ~380) y los del fusil del hueco que deja el
// auto al irse (x ~750).
// (31/10) Los dos morados de la camioneta TCRI ya no bajan "del fondo": la
// oleada de x 415 trae el actor SP_TRUCK, que abre las puertas traseras y los
// suelta de la caja (ver LA CAMIONETA TCRI, mas abajo).
#define SP_TRUCK (STAGE_SPECIAL + 0)
#define P ENEMY_TYPE_FOOT_SOLDIER
#define O ENEMY_TYPE_FOOT_SOLDIER_ORANGE
#define G ENEMY_TYPE_FOOT_SOLDIER_GUN
#define S ENEMY_TYPE_FOOT_SOLDIER_SPEAR
#define W ENEMY_TYPE_FOOT_SOLDIER_WHITE
#define Y ENEMY_TYPE_FOOT_SOLDIER_YELLOW
#define BK STAGE_FROM_BACK
#define BD STAGE_FROM_BACK_DOWN
static const StageWave waves41[] = {
    {    0,   0, 3, { W, W, W },          { BK, +1, +1 },        { 286, 0, 0 } },
    {  250,  70, 3, { S, S, S },          { +1, +1, +1 },        { 0 } },
    {  296, 116, 3, { O, O, O },          { +1, +1, -1 },        { 0 } },
    // (18/11) La camioneta suelta primero a 3 morados que saltan de la caja (ver LA CAMIONETA TCRI); los
    // blancos entran por la derecha recien cuando los 3 cayeron (lvl41WaveBusy retiene la oleada siguiente).
    {  415, 235, 1, { SP_TRUCK },         { 0 },                 { 0 } },
    {  415, 235, 2, { W, W },             { +1, +1 },            { 0 } },
    {  520, 340, 3, { P, P, P },          { +1, +1, -1 },        { 0 } },
    {  700, 520, 2, { W, W },             { +1, +1 },            { 0 } },
    // (18/11b) 3 de la pistola (antes 4) que salen de atras de la camioneta verde y BAJAN en fila hasta formar una
    // "pared" delante del jugador (x separadas ~45 px, de a uno); el blanco entra por la derecha.
    {  790, 584, 4, { G, G, G, W },       { BD, BD, BD, +1 },    { 735, 780, 825, 0 } },
    {  823, 643, 1, { O },                { +1 },                { 0 } },
    {  899, 719, 2, { G, W },             { +1, +1 },            { 0 } },
    // (18/11b) PELEA LARGA antes de Bebop y Rocksteady: .fillFrom = 7 (la de la pistola, x 790) y .fillTotal = 30:
    // de ahi en adelante se sueltan 30 soldiers en total, a medida que mueren (tope de 4 vivos). Esta ultima
    // repite sus 8 entradas en este orden hasta completarlos: tipos y lados alternados.
    { 1009, 829, 8, { G, P, W, O, Y, P, W, O }, { +1, -1, +1, -1, -1, +1, -1, +1 }, { 0 } },
};
#undef P
#undef O
#undef G
#undef S
#undef W
#undef Y
#undef BK
#undef BD

// ===========================================================================
// PROPS
// ===========================================================================
typedef enum { PK_SIGN20, PK_ONEWAY, PK_CONE, PK_BARREL } PropKind;

typedef struct {
    u8  kind;
    s16 x;          // borde izquierdo de la celda del sprite (mundo)
    s16 base;       // borde de abajo de la celda = la base del prop (pies)
} PropDef;

// Posiciones medidas sobre bg_garage_new_assets_ubication.png (esquina del
// arte por coincidencia de pixeles) menos el relleno de la celda.
static const PropDef propDefs[] = {
    { PK_ONEWAY, 269, 227 },
    { PK_CONE,   304, 152 },
    { PK_CONE,   339, 186 },
    { PK_CONE,   378, 227 },
    { PK_BARREL, 460, 152 },
    { PK_SIGN20, 931, 205 },
    { PK_BARREL, 958, 157 },
};
#define N_PROPS (sizeof(propDefs) / sizeof(propDefs[0]))

typedef struct {
    const SpriteDefinition* def;
    s16 w, h;           // celda
    s16 hitDx;          // centro de la hurtbox respecto de x
    s16 halfW, bodyH;   // hurtbox (contra playerAttackHitsBox)
} PropInfo;

static const PropInfo propInfo[4] = {
    { &garage_sign20, 48, 96, 22, 10, 90 },
    { &garage_oneway, 56, 96, 25, 10, 90 },
    { &garage_cone,   24, 32, 12,  9, 24 },
    { &garage_barrel, 32, 64, 16, 13, 56 },
};

typedef enum { PS_IDLE, PS_ANIM, PS_FLY, PS_FUSE, PS_BOOM, PS_DONE, PS_GONE,
               PS_HIT } PropState;

#define PROP_HIT_COOLDOWN   16   // frames entre golpes (un swing pega una vez)
#define ONEWAY_TICKS         3   // ticks por frame de la vuelta del cartel
#define ONEWAY_FRAMES        8
#define CONE_SPEED           6   // px/frame del cono golpeado
#define CONE_ENEMY_DMG       2
#define BARREL_FUSE_TICKS    5   // ticks por frame de la mecha
#define BARREL_FUSE_LOOPS    3   // (18/11b) antes 2: la mecha tarda un poco mas en explotar
#define BOOM_TICKS           5   // (18/11b) ticks por frame de la explosion grande (8 frames)
#define BOOM_FRAMES          8
#define BOOM_RADIUS_X       40   // alcance de la explosion (centro a centro)
#define BOOM_RADIUS_Y       22   // en profundidad
#define BOOM_PLAYER_BARS     2
#define PROP_ARM_MARGIN     16   // px que tiene que asomar para existir
// (14/10) Cartel "20 MPH" arrancado: los mismos tiempos que el parquimetro del
// 2-1 (METER_HIT_TICKS, METER_SPEED, METER_FLY_HALF_W/TOL_Y).
#define SIGN_POLE_X         14   // poste dentro de garage_sign20 (frame 0)
#define SIGN_FLY_W          96   // celda de garage_sign20_fly
#define SIGN_FLY_H          96
#define SIGN_FLY_FOOT_X     80   // pie del poste en garage_sign20_fly (sin espejar)
#define SIGN_HIT_TICKS      10   // frames mostrando "recibe el golpe"
#define SIGN_SPEED           5   // px/frame volando
#define SIGN_FLY_HALF_W     20   // caja del que vuela contra los soldiers
#define SIGN_FLY_TOL_Y      20

typedef struct {
    Sprite* spr;
    Sprite* bq[4];      // (18/11b) la explosion del barril: 4 cuartos de 64x64 (ver propBoomCreate)
    u8      bqAnim[4];
    u8      bqLock;     // sumo 1 a sprDefragLock
    s16     x;          // X actual (el cono se mueve)
    u8      state;
    u8      cool;
    u16     timer;
    s8      dir;
    s8      owner;      // tortuga que lo golpeo (puntaje)
    u8      hitMask;    // soldiers (cono/explosion) o tortugas (explosion) ya golpeados
    u8      plMask;
} Prop;

static Prop props[N_PROPS];

// ---------------------------------------------------------------------------
// El auto
// ---------------------------------------------------------------------------
typedef enum { CAR_PARKED, CAR_WAIT, CAR_DRIVE, CAR_GONE } CarState;
#define CAR_TRIG_DX         20   // pies del lider a esta X del borde del auto
#define CAR_ACCEL_Q         48   // Q8 por frame
#define CAR_VMAX_Q        1536   // 6 px/frame
#define CAR_DEPTH        (-2000) // por delante de todo (menos el HUD)
#define CAR_HIT_TOP         55   // franja de pies que atropella, desde el tope
#define CAR_HIT_BOT        100   // del sprite (la parte de abajo del auto)
#define CAR_HIT_X0           8
#define CAR_HIT_X1         168
#define CAR_BARS             3
#define CAR_DX_NUM          27   // avance en X por cada 32 en Y
#define LVL41_CAR_TAIL_END_X 720 // borde derecho de las celdas de la cola del camion con prioridad (642 + 81 = 723, menos la celda parcial)

static struct {
    u8      state;
    Sprite* spr[2];
    s32     xq, yq;     // Q8, esquina sup. izq.
    s32     vq;
    u8      hitMask;
    bool    tailPrio;   // (18/11) la cola del camion (variante 1 del hueco) esta por encima del auto
} car;

// (18/11b) soldiers decorativos que arrolla el auto (ver mas abajo, "VISUAL")
#define CARV_N        3
#define CARV_FALL_T  48      // los 6 cuadros x 8 de la muerte del morado
#define CARV_PUSH_T  18      // cuadros que vuela hacia adelante
#define CARV_PUSH_PX  3      // px/f
#define CARV_VZ0      7      // impulso hacia arriba (cae 1 px/f por cuadro)
#define CARV_OFFSCR  32      // arrancan esto pasada la pantalla (centro del cuerpo)

static struct {
    Sprite* s;
    u8      st;              // 0 libre, 1 camina, 2 volando
    s32     xq, vxq;         // centro del cuerpo (mundo), Q8
    s16     y;               // pies
    s16     z, vz;
    u16     t;
} carv[CARV_N];

static void carVictimsRelease(void);

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------
static s16 a16(s16 v) { return (v < 0) ? (s16)-v : v; }

static void propBoomRelease(Prop* p);

static void propRelease(Prop* p) {
    if (p->spr)  { SPR_releaseSprite(p->spr);  p->spr  = NULL; }
    propBoomRelease(p);
}

// (18/11b) La explosion del barril es la GRANDE de Baxter (garage_boom_big, tools/gen_garage_boom_big.py): 8
// cuadros de 128x128 partidos en 4 cuartos de 64x64 (un Sprite por cuarto; la anim es el cuarto y el frame
// el de la explosion). Como en baxter.c se arma con la VRAM que haya, compartiendo tiles entre cuartos:
//   FULL 256 tiles (los 4 con arte propio) / HALF 128 (los de la derecha, espejo de los de la izquierda)
//   / QUARTER 64 (uno y sus 3 espejos). Los espejos apuntan a la VRAM de su dueno: mientras dura, nadie
//   puede desfragmentar (sprDefragLock, contador).
static Sprite* boomMaster41(u16 anim) {
    Sprite* s = SPR_addSpriteEx(&garage_boom_big, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE),
                                SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |
                                SPR_FLAG_AUTO_TILE_UPLOAD | SPR_FLAG_DISABLE_DELAYED_FRAME_UPDATE);
    if (s) { SPR_setAutoAnimation(s, FALSE); SPR_setAnimAndFrame(s, (s16)anim, 0); }
    return s;
}
static Sprite* boomMirror41(const Sprite* m, u16 anim, bool hf, bool vf) {
    if (!m) return NULL;
    Sprite* s = SPR_addSpriteEx(&garage_boom_big, -128, -128,
                                TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, m->attribut & TILE_INDEX_MASK),
                                SPR_FLAG_AUTO_VISIBILITY);
    if (s) { SPR_setAutoAnimation(s, FALSE); SPR_setAnimAndFrame(s, (s16)anim, 0); SPR_setHFlip(s, hf); SPR_setVFlip(s, vf); }
    return s;
}
static void propBoomRelease(Prop* p) {
    for (u16 q = 0; q < 4; q++)
        if (p->bq[q]) { SPR_releaseSprite(p->bq[q]); p->bq[q] = NULL; }
    if (p->bqLock) { if (sprDefragLock) sprDefragLock--; p->bqLock = 0; }
}
static void propBoomCreate(Prop* p) {
    Sprite** sp = p->bq;
    const u16 T = garage_boom_big.maxNumTile;
    p->bqLock = 1; sprDefragLock++;
    if (SPR_getFreeVRAM() >= 4 * T) {                              // FULL
        for (u16 q = 0; q < 4; q++) { p->bqAnim[q] = (u8)q; sp[q] = boomMaster41(q); }
        if (sp[0] && sp[1] && sp[2] && sp[3]) return;
        for (u16 q = 0; q < 4; q++) if (sp[q]) { SPR_releaseSprite(sp[q]); sp[q] = NULL; }
    }
    if (SPR_getFreeVRAM() >= 2 * T) {                              // HALF
        sp[0] = boomMaster41(0);
        sp[2] = boomMaster41(2);
        if (sp[0] && sp[2]) {
            sp[1] = boomMirror41(sp[0], 0, TRUE, FALSE);
            sp[3] = boomMirror41(sp[2], 2, TRUE, FALSE);
            p->bqAnim[0] = p->bqAnim[1] = 0;
            p->bqAnim[2] = p->bqAnim[3] = 2;
            return;
        }
        for (u16 q = 0; q < 4; q++) if (sp[q]) { SPR_releaseSprite(sp[q]); sp[q] = NULL; }
    }
    sp[0] = boomMaster41(0);                                       // QUARTER
    if (!sp[0]) return;                                            // sin VRAM: sin dibujo (el dano y el sonido siguen)
    sp[1] = boomMirror41(sp[0], 0, TRUE,  FALSE);
    sp[2] = boomMirror41(sp[0], 0, FALSE, TRUE);
    sp[3] = boomMirror41(sp[0], 0, TRUE,  TRUE);
    for (u16 q = 0; q < 4; q++) p->bqAnim[q] = 0;
}

static void pizzaInit41(void);
static void pizzaRelease41(void);

// ===========================================================================
// LA CAMIONETA TCRI (31/10)
// ===========================================================================
// En el arcade (oleada de x ~415) la camioneta gris abre las puertas traseras
// y de la caja salen dos morados. El fondo trae las puertas como una REGION
// VARIABLE (LVL41_REG_TRUCK: 0 cerradas, 1..N girando, N = truck_door.png);
// el actor SP_TRUCK de la oleada las abre cuadro a cuadro y, con la caja ya
// a la vista, suelta los dos soldiers con STAGE_FROM_TRUCK (parados en la
// caja, bajan caminando al piso). Mientras dura cuenta como "vivo": la camara
// no se suelta antes de que salgan los dos.
// (18/11) Ahora salen TRES morados que SALTAN de la caja (frame agachado, los tres juntos; despues el
// cuadro del salto con un arco alto, separandose, y caen al piso: enemy.c, initEnemyVanJumpSpawn). Se cargan
// escondidos mientras se abren las puertas y aparecen juntos con la caja abierta. La oleada de los blancos
// espera a que los 3 mueran (lvl41WaveBusy).
#define TRUCK_STEP_TICKS    3     // frames por cuadro de la apertura (18/11: 5 -> 3; ademas sbgSetVariant ya no re-sube los tiles iguales)
#define TRUCK_WAIT_OPEN     6     // abierta del todo, antes de que aparezcan agachados
#define TRUCK_LANE_Y      132     // piso donde llegan (el de siempre de los BK)
#define TRUCK_N_OUT         3
// (23/11) Los 3 morados se cargan (escondidos, de a uno por cuadro) ANTES de que salten las puertas: cargar una hoja
// de soldier (sprVramFits, a veces desfragmenta VRAM) en el mismo cuadro que un paso de la puerta (~50 tiles por CPU)
// trababa la apertura. Tope de cuadros de espera por si no hay VRAM (despues siguen cargando como antes).
#define TRUCK_PRELOAD_MAX  24
static const s16 truckOutX[TRUCK_N_OUT] = { 365, 377, 389 };   // centro del cuerpo (mundo), juntos en la caja
static const s16 truckOutVx[TRUCK_N_OUT] = { -288, 0, 288 };   // px/f en Q8 durante el salto: izquierda, recto, derecha
enum { TRK_IDLE = 0, TRK_OPENING, TRK_OUT, TRK_DONE };
static u8 trkState, trkFrame, trkT, trkOut;
// (24/11) Cuantos morados salen de la caja y cuantos cuadros se espera a cargarlos. Con 4 jugadores el tope de vivos
// del nivel es 2 (STAGE_MAX_ALIVE_2P) y los 3 escondidos nunca entraban juntos: el 3ro no se cargaba, no salia ninguno
// y el nivel quedaba trabado con las puertas abiertas. Ahora salen tantos como entren (1 a 3) y, si algo falta (tope,
// VRAM), pasados TRUCK_STALL_MAX cuadros salen los que ya estan cargados (o ninguno, sin trabar el nivel).
#define TRUCK_STALL_MAX   300
static u8  trkNeed;
static u16 trkStall;
static bool trkWatch;             // (18/11) salieron los 3: la oleada siguiente espera a que no quede ninguno vivo

static bool endCleared41;   // (19/12) ver endClear41

static void lvl41Init(void) {
    for (u16 i = 0; i < N_PROPS; i++) {
        props[i].spr = NULL;
        for (u16 q = 0; q < 4; q++) props[i].bq[q] = NULL;
        props[i].bqLock = 0;
        props[i].x = propDefs[i].x;
        props[i].state = PS_IDLE;
        props[i].cool = 0;
        props[i].timer = 0;
        props[i].hitMask = props[i].plMask = 0;
        props[i].owner = -1;
    }
    car.state = CAR_PARKED;
    car.tailPrio = FALSE;
    car.spr[0] = car.spr[1] = NULL;
    car.hitMask = 0;
    for (u16 i = 0; i < CARV_N; i++) { carv[i].s = NULL; carv[i].st = 0; }
    pizzaInit41();
    endCleared41 = FALSE;
    trkState = TRK_IDLE;
    trkOut = 0;
    trkWatch = FALSE;
}

static void lvl41Release(void) {
    for (u16 i = 0; i < N_PROPS; i++) propRelease(&props[i]);
    for (u16 k = 0; k < 2; k++)
        if (car.spr[k]) { SPR_releaseSprite(car.spr[k]); car.spr[k] = NULL; }
    carVictimsRelease();
    pizzaRelease41();
}

// Frame que tiene que mostrar el prop segun su estado.
static s16 propFrame(const Prop* p, u8 kind) {
    switch (kind) {
    case PK_SIGN20: return (p->state == PS_DONE) ? 1 : 0;
    case PK_ONEWAY: return (p->state == PS_ANIM)
                           ? (s16)((p->timer / ONEWAY_TICKS) % ONEWAY_FRAMES) : 0;
    case PK_BARREL: return (p->state == PS_FUSE)
                           ? (s16)(1 + (p->timer / BARREL_FUSE_TICKS) % 4) : 0;
    default:        return 0;
    }
}

// Crea o suelta el sprite segun si el prop asoma en camara.
static void propArm(Prop* p, const PropInfo* in, u8 kind, s16 camX, s16 base) {
    if (p->state == PS_GONE || p->state == PS_BOOM) return;
    if (kind == PK_SIGN20 && (p->state == PS_HIT || p->state == PS_FLY)) return;
    bool near = (p->x + in->w > camX + PROP_ARM_MARGIN) &&
                (p->x < camX + SCREEN_W - PROP_ARM_MARGIN);
    // Uno que se esta moviendo o animando no se suelta por estar en el borde.
    if (p->state == PS_FLY || p->state == PS_ANIM || p->state == PS_FUSE) near = TRUE;
    if (!near) {
        if (p->spr) { SPR_releaseSprite(p->spr); p->spr = NULL; }
        return;
    }
    if (!p->spr) {
        if (!sprVramFits(in->def->maxNumTile)) return;
        p->spr = SPR_addSprite(in->def, 0, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
        if (!p->spr) return;
        SPR_setAutoAnimation(p->spr, FALSE);
    }
    SPR_setFrame(p->spr, propFrame(p, kind));
    SPR_setPosition(p->spr, (s16)(p->x - camX), (s16)(base - in->h - stageCamY));
    SPR_setDepth(p->spr, -base);
}

// Golpe de alguna tortuga: devuelve su indice (o -1).
// (10/12) Ralentizaciones: 'atk' = bit k si la tortuga k esta golpeando (isPlayerAttackActive). La que no golpea da FALSE
// en playerAttackHitsBox (sin efectos): no se la prueba.
static s8 propHitBy(Player** pls, u8 nPl, u8 atk, s16 cx, s16 base, const PropInfo* in) {
    for (u8 k = 0; k < nPl; k++)
        if ((atk & (1 << k)) && playerAttackHitsBox(pls[k], cx, base, in->halfW, in->bodyH)) return (s8)k;
    return -1;
}

static void sfxHit(void) {
    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

// La explosion del barril: tortugas y soldiers a tiro, una vez cada uno.
static void barrelBlast(Prop* p, s16 cx, s16 base, Player** pls, u8 nPl) {
    for (u8 k = 0; k < nPl; k++) {
        if (p->plMask & (1 << k)) continue;
        if (!playerCanBeHit(pls[k])) continue;
        s16 pcx = getPlayerHurtCX(pls[k]);   // (02/10) centro de la hurtbox
        if (a16((s16)(pcx - cx)) > BOOM_RADIUS_X + PLAYER_BODY_HALF_W) continue;
        if (a16((s16)(getPlayerY(pls[k]) - base)) > BOOM_RADIUS_Y) continue;
        playerHitBarsKnockdown(pls[k], cx, BOOM_PLAYER_BARS);
        p->plMask |= (u8)(1 << k);
    }
    Enemy* en = stageEnemies();
    if (!en) return;
    for (u16 i = 0; i < MAX_ENEMIES && i < 8; i++) {
        if (p->hitMask & (1 << i)) continue;
        if (!enemyCanBeHit(&en[i])) continue;
        if (a16((s16)(getEnemyCenterX(&en[i]) - cx)) > BOOM_RADIUS_X + enemyBodyHalfW(&en[i])) continue;
        if (a16((s16)(getEnemyCenterY(&en[i]) - base)) > BOOM_RADIUS_Y) continue;
        damageEnemy(&en[i], (s16)(en[i].hp > 0 ? en[i].hp : ENEMY_HP));
        p->hitMask |= (u8)(1 << i);
        // (30/11) Arcade: matar soldiers con un prop NO da puntos (el punto es por golpear el objeto).
    }
}

// (14/10) El cartel "20 MPH" arrancado (PS_HIT / PS_FLY). Como el parquimetro
// del 2-1: el arte mira a la izquierda y se espeja cuando sale a la derecha.
static void signPlace(Prop* p, s16 camX, s16 base) {
    if (!p->spr) return;
    s16 poleX = (s16)(p->x + SIGN_POLE_X);
    s16 foot  = (p->dir > 0) ? (s16)(SIGN_FLY_W - 1 - SIGN_FLY_FOOT_X) : SIGN_FLY_FOOT_X;
    SPR_setPosition(p->spr, (s16)(poleX - foot - camX), (s16)(base - SIGN_FLY_H - stageCamY));
    SPR_setDepth(p->spr, -base);
}

static void signLaunch(Prop* p, Player* by, s16 base, s16 camX) {
    s16 poleX = (s16)(p->x + SIGN_POLE_X);
    s16 pcx   = (s16)(getPlayerWorldX(by) + PLAYER_SPRITE_W / 2);
    p->dir = (poleX > pcx) ? 1 : (poleX < pcx) ? -1 : ((getPlayerDir(by) >= 0) ? 1 : -1);
    // Cambia al sprite grande (el parado se suelta en el acto). Sin lugar en
    // VRAM queda torcido, como antes.
    if (p->spr) { SPR_releaseSprite(p->spr); p->spr = NULL; }
    if (!sprVramFits(garage_sign20_fly.maxNumTile)) { p->state = PS_DONE; return; }
    p->spr = SPR_addSprite(&garage_sign20_fly, 0, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (!p->spr) { p->state = PS_DONE; return; }
    SPR_setAutoAnimation(p->spr, FALSE);
    SPR_setFrame(p->spr, 0);
    SPR_setHFlip(p->spr, p->dir > 0);
    p->state   = PS_HIT;
    p->timer   = SIGN_HIT_TICKS;
    p->hitMask = 0;
    signPlace(p, camX, base);
}

// Devuelve FALSE cuando ya salio de camara (queda en PS_GONE).
static bool signFly(Prop* p, Player** pls, u8 nPl, s16 camX, s16 base) {
    if (p->state == PS_HIT) {
        if (p->timer) p->timer--;
        if (!p->timer) {
            p->state = PS_FLY;
            if (p->spr) SPR_setFrame(p->spr, 1);
        }
        signPlace(p, camX, base);
        return TRUE;
    }
    p->x = (s16)(p->x + p->dir * SIGN_SPEED);
    s16 poleX = (s16)(p->x + SIGN_POLE_X);
    // Se suelta apenas sale ENTERO de pantalla: mas alla la X del sprite da la
    // vuelta en el VDP (9 bits) y reapareceria del otro lado.
    s16 foot = (p->dir > 0) ? (s16)(SIGN_FLY_W - 1 - SIGN_FLY_FOOT_X) : SIGN_FLY_FOOT_X;
    s16 sl   = (s16)(poleX - foot - camX);
    if (sl >= SCREEN_W || sl + SIGN_FLY_W <= 0) {
        propRelease(p);
        p->state = PS_GONE;
        return FALSE;
    }
    // Arrasa con los soldiers que cruza (un golpe por soldier, los mata).
    Enemy* en = stageEnemies();
    for (u16 e = 0; en && e < MAX_ENEMIES && e < 8; e++) {
        if (p->hitMask & (1 << e)) continue;
        if (!enemyCanBeKilledByProp(&en[e])) continue;   // (18/11) tambien mata en HURT / invencible
        if (a16((s16)(getEnemyCenterX(&en[e]) - poleX)) > SIGN_FLY_HALF_W + enemyBodyHalfW(&en[e])) continue;
        if (a16((s16)(getEnemyCenterY(&en[e]) - base)) > SIGN_FLY_TOL_Y) continue;
        p->hitMask |= (u8)(1 << e);
        en[e].invincible = 0;
        damageEnemy(&en[e], (s16)(en[e].hp > 0 ? en[e].hp : ENEMY_HP));
        if (en[e].state == ENEMY_STATE_DEAD) {
            enemyDeathPush(&en[e], (s16)(getEnemyCenterX(&en[e]) - p->dir), p->dir, FALSE);
        }
    }
    signPlace(p, camX, base);
    return TRUE;
}

static void propsUpdate(Player** pls, u8 nPl, s16 camX) {
    u8 atk = 0;                                   // (10/12) ver propHitBy
    for (u8 k = 0; k < nPl; k++) if (isPlayerAttackActive(pls[k])) atk |= (u8)(1 << k);
    for (u16 i = 0; i < N_PROPS; i++) {
        Prop* p = &props[i];
        const u8 kind = propDefs[i].kind;
        const PropInfo* in = &propInfo[kind];
        const s16 base = propDefs[i].base;
        if (p->state == PS_GONE) continue;
        if (p->cool) p->cool--;

        s16 cx = (s16)(p->x + in->hitDx);

        // --- Golpe de una tortuga ---
        if (atk && p->spr && !p->cool &&
            (p->state == PS_IDLE || (kind == PK_ONEWAY && p->state == PS_ANIM))) {
            s8 k = propHitBy(pls, nPl, atk, cx, base, in);
            if (k >= 0) {
                p->cool  = PROP_HIT_COOLDOWN;
                p->owner = k;
                // (30/11) Arcade: golpear cono / barril / parquimetro (cartel 20 MPH) da +1.
                if (kind != PK_ONEWAY) addPlayerScore(pls[(u8)k], 1);
                // (25/11) Los carteles (20 MPH y ONE WAY) suenan como el golpe a Baxter de la cloaca
                // (baxter_hit_sfx); conos y barriles siguen con el golpe comun.
                if (kind == PK_SIGN20 || kind == PK_ONEWAY)
                    XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                else
                    sfxHit();
                switch (kind) {
                case PK_SIGN20: signLaunch(p, pls[(u8)k], base, camX); break;
                case PK_ONEWAY: p->state = PS_ANIM; p->timer = 0; break;
                case PK_CONE: {
                    s16 pcx = (s16)(getPlayerWorldX(pls[(u8)k]) + PLAYER_SPRITE_W / 2);
                    p->dir = (cx >= pcx) ? 1 : -1;
                    p->state = PS_FLY;
                    p->hitMask = 0;
                    break;
                }
                case PK_BARREL: p->state = PS_FUSE; p->timer = 0; break;
                }
            }
        }

        // --- Lo que hace cada uno ---
        switch (p->state) {
        case PS_ANIM:          // ONE WAY: una vuelta entera y vuelve al 0
            if (++p->timer >= ONEWAY_TICKS * ONEWAY_FRAMES) { p->state = PS_IDLE; p->timer = 0; }
            break;
        case PS_HIT:           // cartel 20 MPH: recibe el golpe
            signFly(p, pls, nPl, camX, base);
            continue;
        case PS_FLY: {         // cono: derecho en X hasta salir de camara
            if (kind == PK_SIGN20) {           // (14/10) el cartel arrancado
                signFly(p, pls, nPl, camX, base);
                continue;
            }
            p->x = (s16)(p->x + p->dir * CONE_SPEED);
            cx = (s16)(p->x + in->hitDx);
            Enemy* en = stageEnemies();
            for (u16 e = 0; en && e < MAX_ENEMIES && e < 8; e++) {
                if (p->hitMask & (1 << e)) continue;
                if (!enemyCanBeHit(&en[e])) continue;
                if (a16((s16)(getEnemyCenterX(&en[e]) - cx)) > in->halfW + enemyBodyHalfW(&en[e])) continue;
                if (a16((s16)(getEnemyCenterY(&en[e]) - base)) > 14) continue;
                damageEnemy(&en[e], CONE_ENEMY_DMG);    // (16/10) suena hit_foot adentro
                p->hitMask |= (u8)(1 << e);
                if (en[e].state == ENEMY_STATE_DEAD) {
                    sfxBoom(15);
                }
            }
            if (p->x + in->w < camX - 8 || p->x > camX + SCREEN_W + 8) {
                propRelease(p);
                p->state = PS_GONE;
                continue;
            }
            break;
        }
        case PS_FUSE:          // barril: la mecha, dos vueltas, y explota
            if (++p->timer >= BARREL_FUSE_TICKS * 4 * BARREL_FUSE_LOOPS) {
                if (p->spr) { SPR_releaseSprite(p->spr); p->spr = NULL; }
                p->state = PS_BOOM;
                p->timer = 0;
                p->plMask = p->hitMask = 0;
                // (18/11b) La explosion grande de Baxter (antes la del TNT, 64x64), en PAL0.
                propBoomCreate(p);
                for (u16 q = 0; q < 4; q++)
                    if (p->bq[q]) SPR_setDepth(p->bq[q], (s16)(-base - 1));
                sfxBoom(15);
            }
            break;
        case PS_BOOM: {
            barrelBlast(p, cx, base, pls, nPl);
            s16 f = (s16)(p->timer / BOOM_TICKS);
            if (f >= BOOM_FRAMES) { propRelease(p); p->state = PS_GONE; continue; }
            // lienzo de 128x128 centrado en x del barril y a media altura del cuerpo
            for (u16 q = 0; q < 4; q++) {
                if (!p->bq[q]) continue;
                SPR_setAnimAndFrame(p->bq[q], p->bqAnim[q], f);
                SPR_setPosition(p->bq[q], (s16)(cx - 64 - camX + (q & 1) * 64),
                                (s16)(base - 36 - 64 - stageCamY + (q >> 1) * 64));
            }
            p->timer++;
            continue;
        }
        default: break;
        }

        propArm(p, in, kind, camX, base);
    }
}

// ---------------------------------------------------------------------------
// El auto
// ---------------------------------------------------------------------------
static void carPlace(s16 camX) {
    s16 sx = (s16)((car.xq >> 8) - camX);
    s16 sy = (s16)((car.yq >> 8) - stageCamY);
    for (u16 k = 0; k < 2; k++)
        if (car.spr[k]) SPR_setPosition(car.spr[k], (s16)(sx + k * 88), sy);
}

// ---------------------------------------------------------------------------
// (18/11b) VISUAL: soldiers que el auto arrolla al salir
// ---------------------------------------------------------------------------
// Mientras el auto sale entran caminando por la DERECHA tres morados que el auto choca y manda a volar
// (la muerte del morado, anim EXPLODE). Son solo decoracion: no son Enemy (no cuentan para las oleadas,
// no se les puede pegar ni lastiman) y si no hay VRAM para el sprite simplemente no salen.
// Se calcula de antemano por donde va a pasar el auto (la misma cuenta de CAR_DRIVE) para que cada uno
// llegue a su lane justo cuando la franja de atropello lo alcanza; la velocidad sale de la distancia
// desde afuera de la pantalla.
static void carVictimsRelease(void) {
    for (u16 i = 0; i < CARV_N; i++) {
        if (carv[i].s) { SPR_releaseSprite(carv[i].s); carv[i].s = NULL; }
        carv[i].st = 0;
    }
}

static void carVictimsStart(s16 camX) {
    static const u8  T[CARV_N]  = { 24, 30, 35 };      // cuadro en que el auto pasa por su lane
    static const s16 DX[CARV_N] = { 110, 70, 95 };     // donde lo agarra, desde el borde izquierdo del auto
    s32 x = (s32)LVL41_CAR_X << 8, y = (s32)LVL41_CAR_Y << 8, v = 0;
    u8 f = 0;
    for (u8 i = 0; i < CARV_N; i++) {
        while (f < T[i]) {
            f++;
            if (v < CAR_VMAX_Q) v += CAR_ACCEL_Q;
            y += v;
            x += (v * CAR_DX_NUM) >> 5;
        }
        if (!sprVramFits(foot_soldier.maxNumTile)) continue;
        Sprite* s = SPR_addSprite(&foot_soldier, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!s) continue;
        s16 lane = (s16)((y >> 8) + (CAR_HIT_TOP + CAR_HIT_BOT) / 2);
        if (lane > LVL41_WALK_Y_MAX) lane = LVL41_WALK_Y_MAX;
        s16 tx = (s16)((x >> 8) + DX[i]);                       // donde lo alcanza el auto
        s16 x0 = (s16)(tx + T[i]);                              // como minimo 1 px/f
        if (x0 < camX + SCREEN_W + CARV_OFFSCR) x0 = (s16)(camX + SCREEN_W + CARV_OFFSCR);
        carv[i].s   = s;
        carv[i].st  = 1;
        carv[i].xq  = (s32)x0 << 8;
        carv[i].vxq = -(((s32)(x0 - tx) << 8) / T[i]);
        carv[i].y   = lane;
        carv[i].z = carv[i].vz = 0;
        carv[i].t   = 0;
        SPR_setAnim(s, ENEMY_ANIM_WALK);
        SPR_setAnimationLoop(s, TRUE);
        SPR_setHFlip(s, TRUE);                                  // mira hacia la izquierda (hacia las tortugas)
        SPR_setDepth(s, (s16)(-lane));
    }
}

static void carVictimsUpdate(s16 camX) {
    for (u16 i = 0; i < CARV_N; i++) {
        if (!carv[i].st) continue;
        if (carv[i].st == 1) {
            if (car.state != CAR_DRIVE) {                       // el auto ya se fue: sin chocar, no queda nada
                SPR_releaseSprite(carv[i].s); carv[i].s = NULL; carv[i].st = 0;
                continue;
            }
            carv[i].xq += carv[i].vxq;
            s16 cx = (s16)(car.xq >> 8), cy = (s16)(car.yq >> 8);
            s16 px = (s16)(carv[i].xq >> 8);
            if (px >= cx + CAR_HIT_X0 && px <= cx + CAR_HIT_X1 &&
                carv[i].y >= cy + CAR_HIT_TOP && carv[i].y <= cy + CAR_HIT_BOT) {
                carv[i].st = 2;
                carv[i].t  = 0;
                carv[i].vz = CARV_VZ0;
                SPR_setAnim(carv[i].s, ENEMY_ANIM_EXPLODE);
                SPR_setAnimationLoop(carv[i].s, FALSE);
                sfxHit();
            }
        } else {
            if (++carv[i].t >= CARV_FALL_T) {
                SPR_releaseSprite(carv[i].s); carv[i].s = NULL; carv[i].st = 0;
                continue;
            }
            if (carv[i].t <= CARV_PUSH_T) carv[i].xq += (s32)CARV_PUSH_PX << 8;   // el auto lo manda hacia la derecha
            if (carv[i].z > 0 || carv[i].vz > 0) {
                carv[i].z  = (s16)(carv[i].z + carv[i].vz);
                carv[i].vz--;
                if (carv[i].z < 0) { carv[i].z = 0; carv[i].vz = 0; }
            }
        }
        SPR_setPosition(carv[i].s, (s16)((carv[i].xq >> 8) - ENEMY_SPRITE_W_PURPLE / 2 - camX),
                        (s16)(carv[i].y - ENEMY_FOOT_OFFSET_PURPLE - carv[i].z - stageCamY));
    }
}

static void carUpdate(Player** pls, u8 nPl, s16 camX) {
    switch (car.state) {
    case CAR_PARKED: {
        // Una tortuga en juego se le acerco: arranca.
        for (u8 k = 0; k < nPl; k++) {
            if (isPlayerGameOver(pls[k])) continue;
            s16 fx = (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2);
            if (fx >= LVL41_CAR_X + CAR_TRIG_DX && fx <= LVL41_CAR_X + 176) {
                car.state = CAR_WAIT;
                break;
            }
        }
        if (car.state != CAR_WAIT) break;
    }   // fallthrough
    case CAR_WAIT: {
        // Las dos mitades juntas (286 tiles): si no entran, sigue
        // estacionado (en el fondo) y se reintenta el frame que viene.
        u16 need = (u16)(garage_car_l.maxNumTile + garage_car_r.maxNumTile);
        if (SPR_getFreeVRAM() < need || !sprVramFits(garage_car_l.maxNumTile)) break;
        car.spr[0] = SPR_addSprite(&garage_car_l, 0, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
        car.spr[1] = car.spr[0] ? SPR_addSprite(&garage_car_r, 0, -128,
                                                TILE_ATTR(PAL0, FALSE, FALSE, FALSE)) : NULL;
        if (!car.spr[0] || !car.spr[1]) {
            for (u16 k = 0; k < 2; k++)
                if (car.spr[k]) { SPR_releaseSprite(car.spr[k]); car.spr[k] = NULL; }
            break;
        }
        for (u16 k = 0; k < 2; k++) SPR_setDepth(car.spr[k], CAR_DEPTH);
        car.xq = (s32)LVL41_CAR_X << 8;
        car.yq = (s32)LVL41_CAR_Y << 8;
        car.vq = 0;
        car.hitMask = 0;
        carPlace(camX);
        // (18/11) El lugar queda vacio pero la COLA del camion verde sigue tapando al auto (variante 1,
        // prioridad alta: se dibuja por encima de los sprites); cuando el auto la pasa (variante 2, ver
        // CAR_DRIVE) deja de tapar, para no esconder a una tortuga que camine por ahi.
        sbgSetVariant(LVL41_REG_CAR, 1);
        car.tailPrio = TRUE;
        car.state = CAR_DRIVE;
        carVictimsStart(camX);               // (18/11b) los que entran por la derecha y arrolla
        // (16/10) El auto arrancando ("car.wav" del arcade), una sola vez.
        XGM2_playPCMEx(car_sfx, sizeof(car_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
        break;
    }
    case CAR_DRIVE: {
        // Sale en diagonal hacia abajo a la derecha (hacia la camara),
        // acelerando: el curso marcado sobre la captura va a
        // ~40 grados de la vertical (dx/dy ~ 27/32), que es para donde
        // apunta el auto.
        if (car.vq < CAR_VMAX_Q) car.vq += CAR_ACCEL_Q;
        car.yq += car.vq;
        car.xq += (car.vq * CAR_DX_NUM) >> 5;
        s16 cx = (s16)(car.xq >> 8), cy = (s16)(car.yq >> 8);
        if (car.tailPrio && cx >= LVL41_CAR_TAIL_END_X) {
            sbgSetVariant(LVL41_REG_CAR, 2);
            car.tailPrio = FALSE;
        }
        // Atropella: pies dentro de la franja de abajo del auto.
        for (u8 k = 0; k < nPl; k++) {
            if (car.hitMask & (1 << k)) continue;
            if (!playerCanBeHit(pls[k])) continue;
            s16 pcx = (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2);
            s16 py  = getPlayerY(pls[k]);
            if (pcx < cx + CAR_HIT_X0 || pcx > cx + CAR_HIT_X1) continue;
            if (py < cy + CAR_HIT_TOP || py > cy + CAR_HIT_BOT) continue;
            playerHitBarsKnockdown(pls[k], (s16)(cx + 88), CAR_BARS);
            car.hitMask |= (u8)(1 << k);
            sfxHit();
        }
        if (cy - stageCamY > 224 || cx - camX > SCREEN_W) {   // salio de camara
            for (u16 k = 0; k < 2; k++)
                if (car.spr[k]) { SPR_releaseSprite(car.spr[k]); car.spr[k] = NULL; }
            car.state = CAR_GONE;
            break;
        }
        carPlace(camX);
        break;
    }
    default: break;
    }
}

// ---------------------------------------------------------------------------
// (12/10) PIZZA TIME! (arcade, cuadros 6766-6900 del tramo del garage)
// ---------------------------------------------------------------------------
// Limpia la ultima oleada y con la camara ya en el tope, una caja de pizza
// entra DESLIZANDOSE desde el borde derecho por el piso y se frena; ahi sale
// el globo "Pizza time!" con la voz. La tortuga que la toca recupera toda la
// vida: la caja se abre con "ENERGY" y desaparece (igual que la del 2-1, con
// su hoja pasada a la paleta del garage: garage_pizza, PAL0).
#define PZ41_TRIG_CAM     900    // camara desde la que sale
#define PZ41_STOP_X      1226    // celda (mundo) donde se frena
#define PZ41_FEET         168    // pies de la caja (mundo)
#define PZ41_CELL_H        48
#define PZ41_FEET_DY       46    // la caja apoya en la fila 46 de la celda
#define PZ41_BOX_X0         4    // la caja dentro de la celda de 40
#define PZ41_BOX_X1        35
#define PZ41_SLIDE_Q      384    // 1,5 px/f deslizando
#define PZ41_PICK_DX       14
#define PZ41_PICK_DY       14
#define PZ41_OPEN_TICKS     8
#define PZ41_SHOW_TICKS    68
#define PZ41_BUB_DX       (-56)  // el globo arriba a la izquierda de la caja (arcade)
#define PZ41_BUB_DY      (-10)
#define PZ41_BUB_T         64
enum { PZ_OFF = 0, PZ_SLIDE, PZ_WAIT, PZ_OPEN, PZ_DONE };
static u8      pzState;
static s16     pzX;
static u8      pzAcc;
static u16     pzTick;
static Sprite* pzSpr;
static u8      pzBubSt;      // 0 todavia no, 1 en pantalla, 2 ya fue
static u16     pzBubT;
static Sprite* pzBub;

static void pizzaInit41(void) {
    pzState = PZ_OFF; pzX = 0; pzAcc = 0; pzTick = 0; pzSpr = NULL;
    pzBubSt = 0; pzBubT = 0; pzBub = NULL;
}

static void pizzaRelease41(void) {
    if (pzSpr) SPR_releaseSprite(pzSpr);
    if (pzBub) SPR_releaseSprite(pzBub);
    pzSpr = pzBub = NULL;
}

static void pizzaUpdate41(Player** pls, u8 nPl, s16 camX) {
    if (pzState == PZ_DONE) return;
    if (pzState == PZ_OFF) {
        // Con la camara ya cerca del tope (y la ultima oleada limpia: hasta
        // entonces la camara queda clavada mas atras) y nadie vivo. Entra
        // desde el borde derecho del NIVEL: se la ve llegar mientras la camara
        // termina de abrirse, como en el arcade (antes de que se abra el
        // ascensor).
        if (camX < PZ41_TRIG_CAM) return;
        Enemy* en = stageEnemies();
        for (u16 i = 0; i < MAX_ENEMIES; i++)
            if (en[i].state != ENEMY_STATE_INACTIVE) return;
        if (!sprVramFits(pizza_box.maxNumTile)) return;
        pzSpr = SPR_addSprite(&pizza_box, 0, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!pzSpr) return;
        SPR_setAutoAnimation(pzSpr, FALSE);
        pzState = PZ_SLIDE;
        pzX = LVL41_W;
        pzAcc = 0;
        bossVoPizzaTime();                // (20/12) la voz apenas entra la caja en camara (antes, recien al frenar)
    }

    if (pzState == PZ_SLIDE) {
        u16 t = (u16)(pzAcc + PZ41_SLIDE_Q);
        pzAcc = (u8)(t & 0xFF);
        pzX = (s16)(pzX - (s16)(t >> 8));
        if (pzX <= PZ41_STOP_X) {
            pzX = PZ41_STOP_X; pzState = PZ_WAIT;
        }
    }
    // (20/12) El globo, una vez, apenas entra la caja en camara (antes esperaba a que frenara) y acompana a la caja.
    if ((pzState == PZ_SLIDE || pzState == PZ_WAIT) && pzBubSt == 0 && sprVramFits(LRES(pizza_time_bubble)->maxNumTile)) {
        pzBub = SPR_addSprite(LRES(pizza_time_bubble), 0, -128, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (pzBub) {
            SPR_setDepth(pzBub, SPR_MIN_DEPTH);
            pzBubSt = 1; pzBubT = 0;
        }
    }
    if (pzState == PZ_WAIT) {
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || p->state == STATE_KO) continue;
            if (!cpuAllyMayEat(p)) continue;   // (03/12) co-op CPU: solo con la barra baja
            s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
            if (fx < pzX + PZ41_BOX_X0 - PZ41_PICK_DX || fx > pzX + PZ41_BOX_X1 + PZ41_PICK_DX) continue;
            if (a16((s16)(p->y - PZ41_FEET)) > PZ41_PICK_DY) continue;
            p->health = PLAYER_MAX_HEALTH;        // toda la vida
            // (16/10) "get pizza" del arcade.
            XGM2_playPCMEx(get_pizza_sfx, sizeof(get_pizza_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            pzState = PZ_OPEN; pzTick = 0;
            break;
        }
    } else if (pzState == PZ_OPEN) {
        if (++pzTick >= 2 * PZ41_OPEN_TICKS + PZ41_SHOW_TICKS) {
            pizzaRelease41();
            pzState = PZ_DONE;
            return;
        }
    }

    if (pzBubSt == 1) {
        if (++pzBubT >= PZ41_BUB_T) {
            SPR_releaseSprite(pzBub); pzBub = NULL; pzBubSt = 2;
        } else {
            s16 by = (s16)(PZ41_FEET - PZ41_FEET_DY + PZ41_BUB_DY - stageCamY);
            SPR_setPosition(pzBub, (s16)(pzX + PZ41_BUB_DX - camX), by);
        }
    }
    if (pzSpr) {
        s16 f = 0;
        if (pzState == PZ_OPEN)
            f = (pzTick < PZ41_OPEN_TICKS) ? 1 : (pzTick < 2 * PZ41_OPEN_TICKS) ? 2 : 3;
        SPR_setAnimAndFrame(pzSpr, 0, f);
        SPR_setPosition(pzSpr, (s16)(pzX - camX), (s16)(PZ41_FEET - PZ41_FEET_DY - stageCamY));
        SPR_setDepth(pzSpr, (s16)(-PZ41_FEET));
    }
}

// La oleada llega al SP_TRUCK: empieza a abrir. Si ya se habia hecho (la oleada
// se repite), las puertas siguen abiertas y salen otros dos.
static void truckNeedInit(void) {
    u16 cap = stageMaxAlive();      // tope de vivos en curso (stage_level.c)
    trkNeed = (u8)((cap >= TRUCK_N_OUT) ? TRUCK_N_OUT : (cap ? cap : 1));
    trkStall = 0;
}

static bool lvl41Special(u8 type, s8 side, s16 x, s16 camX) {
    (void)side; (void)x; (void)camX;
    if (type != SP_TRUCK) return TRUE;
    if (trkState == TRK_IDLE) {
        // (13/11) Como double_door_wait del arcade: las puertas saltan de
        // golpe (el primer cuadro ya, sin esperar) y suena el portazo (efecto
        // 0x3F del arcade: el golpe pesado, el mismo de los aterrizajes de
        // los jefes; aca krang_drop_sfx).
        // (23/11) Ahora el portazo y el primer cuadro salen en truckUpdate41 cuando ya estan cargados los 3
        // morados (3 cuadros de espera, ~50 ms).
        trkState = TRK_OPENING;
        trkOut = 0;
        trkFrame = 0;
        trkT = 0;
        truckNeedInit();
    } else if (trkState == TRK_DONE) {
        trkState = TRK_OUT;
        trkOut = 0;
        trkT = 0;
        truckNeedInit();
    }
    return TRUE;
}

static u16 lvl41SpecialAlive(void) {
    return (u16)((trkState == TRK_OPENING || trkState == TRK_OUT) ? 1 : 0);
}

// (18/11) La oleada de los blancos no se dispara mientras la camioneta abre / suelta a los 3 morados ni
// mientras quede alguno vivo (despues de eso, como siempre).
static bool lvl41WaveBusy(void) {
    if (trkState == TRK_OPENING || trkState == TRK_OUT) return TRUE;
    if (trkWatch) {
        if (stageAliveEnemies() == 0) trkWatch = FALSE;
        else return TRUE;
    }
    return FALSE;
}

// Carga (escondido) al siguiente morado. Sin lugar / sin VRAM devuelve FALSE y se reintenta el cuadro siguiente.
static void truckSpawnNext(void) {
    if (trkOut >= trkNeed) return;
    // con menos de 3: 1 = el del medio; 2 = uno a cada lado
    const u8 k = (trkNeed >= 3) ? trkOut : (trkNeed == 2) ? (u8)(trkOut ? 2 : 0) : 1;
    if (stageSpawnTruckJumper(ENEMY_TYPE_FOOT_SOLDIER, truckOutX[k], TRUCK_LANE_Y, truckOutVx[k]))
        trkOut++;
}

// Los 3 cargados: aparecen juntos, agachados, y saltan.
static void truckGo(void) {
    Enemy* en = stageEnemies();
    for (u16 i = 0; en && i < MAX_ENEMIES; i++) enemyVanGo(&en[i]);
    trkWatch = TRUE;
}

static void truckUpdate41(void) {
    if (trkState == TRK_OPENING) {
        if (trkFrame == 0) {
            // (23/11) carga previa: un morado por cuadro; las puertas saltan en un cuadro SIN carga
            if (trkOut < trkNeed && trkT < TRUCK_PRELOAD_MAX) { truckSpawnNext(); trkT++; return; }
            trkFrame = 1;
            sbgSetVariant(LVL41_REG_TRUCK, trkFrame);
            XGM2_playPCMEx(krang_drop_sfx, sizeof(krang_drop_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
            trkT = TRUCK_STEP_TICKS;
            return;
        }
        truckSpawnNext();                      // (si no alcanzo la VRAM antes) se siguen cargando mientras abre
        if (trkOut < trkNeed && trkStall < TRUCK_STALL_MAX) trkStall++;
        if (trkT) { trkT--; return; }
        trkFrame++;
        sbgSetVariant(LVL41_REG_TRUCK, trkFrame);
        if (trkFrame >= LVL41_REG_TRUCK_NVAR) {
            trkState = TRK_OUT;
            trkT = TRUCK_WAIT_OPEN;
        } else {
            trkT = TRUCK_STEP_TICKS;
        }
    } else if (trkState == TRK_OUT) {
        truckSpawnNext();
        if (trkOut < trkNeed && trkStall < TRUCK_STALL_MAX) trkStall++;
        if (trkT) { trkT--; return; }
        if (trkOut >= trkNeed || trkStall >= TRUCK_STALL_MAX) {   // cargados (o se acabo la espera) y la caja abierta
            if (trkOut) truckGo();             // salen los que haya; ninguno = no se traba el nivel
            trkState = TRK_DONE;
        }
    }
}

static void lvl41Update(Player** pls, u8 nPl, s16 camX) {
    carUpdate(pls, nPl, camX);
    carVictimsUpdate(camX);
    propsUpdate(pls, nPl, camX);
    pizzaUpdate41(pls, nPl, camX);
    truckUpdate41();
}

// ===========================================================================
// JEFES: la persiana del ascensor, Bebop y Rocksteady
// ===========================================================================
static s16 lvl41BotAt(s16 x) { (void)x; return LVL41_WALK_Y_MAX; }

static const BebopArena arena41 = {
    LVL41_CAM_MAX_X + 48, LVL41_CAM_MAX_X + SCREEN_W - 48,   // centro del cuerpo
    LVL41_WALK_Y_MIN + 4, LVL41_WALK_Y_MAX,
    stageWalkTopAt, lvl41BotAt,
    1106, 114,          // parado en el piso del ascensor
    1100, 172,          // salta al estacionamiento
    TRUE, 50,
    PAL2                // parpadeo: el sprite pasa a PAL2 (quemada)
};

// Rocksteady sale caminando del ascensor (el borde izquierdo del frame de
// 104 px: centro 1106 - 52) y baja a pelear.
static const RocksteadyArena rockArena41 = {
    LVL41_WALK_Y_MIN + 4, LVL41_WALK_Y_MAX - 4,
    LVL41_CAM_MAX_X - 40, LVL41_CAM_MAX_X + SCREEN_W - 64,
    1054, 118,
    176, 40,
    PAL3,       // (03/10) paleta compartida con Bebop
    0,          // vida: ROCKSTEADY_HP (01/10: igual que Bebop, antes 80 aca)
    PAL2        // (03/10) parpadeo: el sprite pasa a PAL2 (quemada)
};

#define DOOR_STEP_TICKS      3   // (12/10) ticks por paso: la puerta se abre por la
                                 // mitad en 6 pasos (~18 f, como el arcade)
#define ROCK_AFTER_BEBOP    70   // frames despues de Bebop (ya salto del ascensor)
#define ROCK_VRAM_RESERVE   24   // aire para las balas y el disparo de Bebop

typedef enum { DOOR_CLOSED, DOOR_OPENING, DOOR_OPEN } DoorState;
static Bebop      bebop;
static Rocksteady rock;
static BaxterFly  bxfly;          // (19/11) Mega Mode
static bool       flyMode;        // (19/11) dificultad != ARCADE: pelea Baxter-mosca
static bool       bxfOut;
static u8   doorState;
static u16  doorTimer;
static u16  doorStep;
static bool bebopOut;
// (03/12) El ascensor NO se abre hasta que no quede ningun soldier vivo: Bebop carga su paleta "quemada" en PAL2, la de
// los foot soldiers, y los que seguian vivos quedaban con los colores cambiados (tester: "Clown Foot Soldiers"). Red de
// seguridad: a los DOOR_CLEAR_GIVEUP cuadros (30 s) los que sobren se sacan sin explosion para no trabar el nivel.
static bool doorPending;
static u16  doorClear;
#define DOOR_CLEAR_GIVEUP 1800
static bool rockOut;
static u16  rockWait;

// (03/10) APRIL atada adentro del ascensor (los 2 frames nuevos de april.png,
// anim 1 de april_gen.png; ver tools/gen_april_sheet.py). Aparece cuando la
// persiana ya subio por encima de su cabeza y se queda hasta el final del
// nivel, al fondo (detras de los jefes, que salen del mismo ascensor, y de
// las tortugas). Paleta compartida con los jefes: PAL3.
#define APRIL41_X          1117  // centro de los pies (mundo): lado derecho del interior
#define APRIL41_Y           116  // pies (mundo): piso del ascensor
#define APRIL41_SHOW_STEP     4  // (12/10) paso de la puerta que ya le destapa la cabeza
#define APRIL41_FEET_X       15  // ancla de la celda de 32x64 (gen_april_sheet.py)
#define APRIL41_FEET_Y       79  // (12/10) celdas de 32x80
#define APRIL41_DEPTH      -100  // detras de cualquiera con pies en y >= 100
#define APRIL_ANIM_TIED       1
#define APRIL_ANIM_RELEASE    2  // (12/10) parada con las sogas cayendo (2 frames)
#define APRIL_ANIM_WAVE       3  // (12/10) saludando (del video del arcade)
#define APRIL_ANIM_STAND      0
// (12/10) Al ganar: se sacude atada, se le caen las sogas, se para y saluda
// con el brazo en alto (arcade: queda saludando hasta que llega la van).
#define APR_STRUGGLE_T       36  // sacudiendose (frames atada cada 4)
#define APR_DROP_F            8  // cada frame de las sogas cayendo
#define APR_STAND_F           8  // parada antes de saludar
#define APR_WAVE_HOLD        90  // saludando antes de cerrar el nivel
enum { APR_TIED = 0, APR_STRUGGLE, APR_DROP, APR_STAND, APR_WAVE };
static u8  aprState;
static u16 aprT;
static Sprite* aprilSpr;
static bool    aprHidden41;     // (30/10) la camioneta la tapo: no se vuelve a crear

// ---------------------------------------------------------------------------
// (12/10) EMBESTIDA DOBLE (arcade, cuadros 8580-8720 del tramo del garage)
// ---------------------------------------------------------------------------
// Se separan a los dos bordes de la arena en la misma lane, amagan juntos ~32
// frames, embisten uno contra el otro a ~3,5 px/f (la tortuga del medio se
// come los dos golpes), chocan y salen despedidos ~100 px hacia atras,
// sentados ~50 frames, y se levantan. En el video pasa una vez, a los ~27 s de
// pelea; aca la primera a los DUO_FIRST_T y despues cada DUO_EVERY_T. Si a
// alguno le pegan mientras va a su borde, se suspende y se reintenta despues.
// El choque NO les saca vida (en el video no se ve la barra de los jefes).
#define DUO_FIRST_T    1560     // ~26 s con los dos en pelea
#define DUO_EVERY_T    2700     // ~45 s entre una y otra
#define DUO_RETRY_T     600     // suspendida: reintenta a los ~10 s
#define DUO_MOVE_MAX    360     // tope para llegar a los bordes
#define DUO_LEFT_CX    (LVL41_CAM_MAX_X + 56)               // centro del cuerpo
#define DUO_RIGHT_CX   (LVL41_CAM_MAX_X + SCREEN_W - 52)
#define DUO_LANE_MIN   (LVL41_WALK_Y_MIN + 8)
#define DUO_LANE_MAX   (LVL41_WALK_Y_MAX - 8)
#define DUO_HIT_DX      44      // centro a centro: chocan
#define DUO_HIT_DY      12
enum { DUO_IDLE = 0, DUO_MOVING, DUO_CHARGING };
static u8  duoSt;
static u16 duoT, duoNext;

static void duoInit41(void) { duoSt = DUO_IDLE; duoT = 0; duoNext = DUO_FIRST_T; }

static void duoCancel41(Bebop* b, Rocksteady* r) {
    bebopDuoCancel(b);
    rocksteadyDuoCancel(r);
    duoSt = DUO_IDLE; duoT = 0; duoNext = DUO_RETRY_T;
}

static void duoUpdate41(Bebop* b, Rocksteady* r) {
    bool bAlive = (bool)(b->hp > 0 && b->state != BEBOP_DEAD && b->state != BEBOP_GONE);
    bool rAlive = (bool)(r->hp > 0 && r->state != ROCKSTEADY_DEAD && r->state != ROCKSTEADY_GONE);
    if (!bAlive || !rAlive) {
        if (duoSt == DUO_MOVING) duoCancel41(b, r);
        duoSt = DUO_IDLE;
        return;
    }
    if (duoT < 0xFFFF) duoT++;
    s16 bcx = bebopGetCenterX(b), rcx = rocksteadyGetCenterX(r);
    switch (duoSt) {
    case DUO_IDLE: {
        if (duoT < duoNext || !bebopDuoFree(b) || !rocksteadyDuoFree(r)) break;
        s16 lane = (s16)((b->y + r->y) / 2);
        if (lane < DUO_LANE_MIN) lane = DUO_LANE_MIN;
        if (lane > DUO_LANE_MAX) lane = DUO_LANE_MAX;
        bool bLeft = (bool)(bcx <= rcx);
        bebopDuoGo(b, bLeft ? DUO_LEFT_CX : DUO_RIGHT_CX, lane, bLeft ? 1 : -1);
        rocksteadyDuoGo(r, bLeft ? DUO_RIGHT_CX : DUO_LEFT_CX, lane, bLeft ? -1 : 1);
        duoSt = DUO_MOVING; duoT = 0;
        break;
    }
    case DUO_MOVING:
        if (!bebopDuoActive(b) || !rocksteadyDuoActive(r) || duoT > DUO_MOVE_MAX) {
            duoCancel41(b, r);
            break;
        }
        if (bebopDuoWaiting(b) && rocksteadyDuoWaiting(r)) {
            bebopDuoCharge(b);
            rocksteadyDuoCharge(r);
            duoSt = DUO_CHARGING; duoT = 0;
        }
        break;
    case DUO_CHARGING:
        if (!bebopDuoCharging(b) || !rocksteadyDuoCharging(r)) {
            // Uno se freno (borde): el otro termina su embestida solo.
            b->duo = 0; r->duo = 0;
            duoSt = DUO_IDLE; duoT = 0; duoNext = DUO_EVERY_T;
            break;
        }
        if (b->state == BEBOP_CHARGE && r->state == ROCKSTEADY_CHARGE &&
            a16((s16)(bcx - rcx)) <= DUO_HIT_DX && a16((s16)(b->y - r->y)) <= DUO_HIT_DY) {
            bebopDuoBump(b, (s8)((bcx < rcx) ? -1 : 1));
            rocksteadyDuoBump(r, (s8)((rcx < bcx) ? -1 : 1));
            XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);
            duoSt = DUO_IDLE; duoT = 0; duoNext = DUO_EVERY_T;
        }
        break;
    }
}

static bool bossDying41(void);

// ---------------------------------------------------------------------------
// (25/10) LA SALIDA: LA CAPSULA DEL TALADRO (reemplaza el cierre con April
// saludando). Cuando caen los dos jefes y April ya se solto y saluda, el piso
// tiembla y sale la capsula del taladro (garage_capsule, 17 cuadros sacados del
// arcade: tools/gen_drill_capsule.py), girando, mientras la tortuga dice "Oh,no.
// it's that overgrown cork-screw again". Cuando termino de salir se queda un
// momento y el nivel se cierra.
//   - La capsula es un SPRITE en el lado derecho de la arena (lejos de la
//     puerta del ascensor y de April), con el piso en CAP_LANE; la tapa el HUD.
//   - PAL2 (los jefes ya no estan) lleva sus 8 grises.
//   - Sin VRAM para el sprite: se cierra como antes (sin capsula).
// ---------------------------------------------------------------------------
#define CAP_WORLD_CX    (LVL41_CAM_MAX_X + 250)   // centro de la capsula (la camara queda clavada)
#define CAP_LANE        176     // piso (mundo): profundidad = -CAP_LANE
#define CAP_CELL_W      104
#define CAP_CELL_H      184
#define CAP_FRAMES       17
#define CAP_FRAME_TICKS   9     // frames de juego por cuadro
#define CAP_WAIT_T       40     // April ya saluda: respiro antes de que tiemble
#define CAP_VRAM_T      120     // espera maxima por VRAM libre para el sprite
#define CAP_BUB_T        80     // el globo dura hasta que la capsula ya es grande
#define CAP_BUB_TAIL     99     // x de la punta del globo (cork_bubble, 128x32)
#define CAP_BUB_DY       70     // de los pies al borde de abajo del globo
#define CAP_HOLD_T       70     // entera, quieta, antes de cerrar el nivel
enum { CAP_IDLE = 0, CAP_WAIT, CAP_RISE, CAP_HOLD };
// (30/10) 0 = NO sale la capsula del taladro: al terminar el garage va directo
// la camioneta de las tortugas (garage_van.c), como en el arcade. 1 = la de antes.
#define LVL41_CAPSULE   0
static u8      capSt;
static u16     capT;
static Sprite* capSpr;
static Sprite* capBub;
static bool    capDone41;       // (30/10) la capsula termino: sigue la camioneta (garage_van.c)

static void capsuleRelease41(void) {
    if (capSpr) { SPR_releaseSprite(capSpr); capSpr = NULL; }
    if (capBub) { SPR_releaseSprite(capBub); capBub = NULL; }
}

// TRUE cuando la secuencia termino (o no se puede hacer: sin VRAM).
static bool capsuleUpdate41(Player** pls, u8 nPl, s16 camX) {
    (void)nPl;
    if (capSt == CAP_IDLE) {
        // April ya saluda (o no hay April)
        if (aprilSpr && aprState != APR_WAVE) return FALSE;
        capSt = CAP_WAIT;
        capT = 0;
    }
    if (capSt == CAP_WAIT) {
        capT++;
        if (capT < CAP_WAIT_T) return FALSE;
        if (!sprVramFits(garage_capsule.maxNumTile) ||
            SPR_getFreeVRAM() < garage_capsule.maxNumTile) {
            return (bool)(capT >= CAP_WAIT_T + CAP_VRAM_T);   // se cierra sin capsula
        }
        PAL_setPalette(PAL2, garage_capsule.palette->data, DMA);
        capSpr = SPR_addSpriteSafe(&garage_capsule, 0, -CAP_CELL_H,
                                   TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!capSpr) return TRUE;
        SPR_setAutoAnimation(capSpr, FALSE);
        SPR_setAnimAndFrame(capSpr, 0, 0);
        SPR_setDepth(capSpr, (s16)(-CAP_LANE));
        if (sprVramFits(LRES(cork_bubble)->maxNumTile)) {
            capBub = SPR_addSprite(LRES(cork_bubble), 0, -64, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
            if (capBub) SPR_setDepth(capBub, SPR_MIN_DEPTH);
        }
        XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        capSt = CAP_RISE;
        capT = 0;
    }

    // --- Posiciones (la camara esta clavada, pero igual se sigue camX) ---
    if (capSpr) {
        SPR_setPosition(capSpr, (s16)(CAP_WORLD_CX - CAP_CELL_W / 2 - camX),
                        (s16)(CAP_LANE - CAP_CELL_H - stageCamY));
    }

    if (capSt == CAP_RISE) {
        u16 f = (u16)(capT / CAP_FRAME_TICKS);
        if (f >= CAP_FRAMES) {
            f = CAP_FRAMES - 1;
            capSt = CAP_HOLD;
            capT = 0;
        } else {
            capT++;
            stageShake(2);                       // el piso tiembla mientras sale
        }
        SPR_setAnimAndFrame(capSpr, 0, (s16)f);
        if (capBub) {
            if (capT >= CAP_BUB_T) {
                SPR_releaseSprite(capBub); capBub = NULL;
            } else {
                Player* p = pls[0];
                s16 bx = (s16)(p->x + PLAYER_SPRITE_W / 2 - camX - CAP_BUB_TAIL);
                if (bx < 4) bx = 4;
                if (bx > 320 - 128 - 4) bx = 320 - 128 - 4;
                s16 by = (s16)(p->y - stageCamY - CAP_BUB_DY - 32);
                if (by < 36) by = 36;
                SPR_setPosition(capBub, bx, by);
            }
        }
        return FALSE;
    }

    // CAP_HOLD
    if (capBub) { SPR_releaseSprite(capBub); capBub = NULL; }
    return (bool)(++capT >= CAP_HOLD_T);
}

// ===========================================================================
// (21/11) PANTALLA DE CONTROL DE BAXTER (solo Mega Mode), antes de la pelea con Baxter-mosca
// ===========================================================================
// Idea de Gustavo. Al llegar al final (cuando antes se abria el ascensor) -> flash BLANCO de todo el nivel; al
// volver la imagen se ve baxter_fly_control.png (BG_A con PRIORIDAD ALTA: tapa a los sprites; fija en pantalla
// con stageAOffX/Y; su paleta de 16 colores va en PAL3: el ascensor sigue CERRADO, asi April no carga la suya),
// con una pistola (bxc_gun, 2 cuadros: normal / disparo) en cada costado (la derecha espejada) y la mira
// (bxc_mira, 2 cuadros: apuntando / disparo) que sigue a una tortuga y, cuando se posa encima, dispara (la
// tortuga que esta en la mira se lleva el dano). Entran soldiers MORADOS (hasta BXC_FOOTS_MAX): la llave de la
// tortuga va SIEMPRE hacia la pantalla (scaleThrowForce) y cada impacto (scaleThrowHits) le saca vida a Baxter.
// Con BXC_HITS impactos: explosiones y flashes, un flash general en el que desaparece la imagen, y recien ahi se
// abre el ascensor y sigue la pelea de siempre. El grito y el tema del jefe suenan al empezar la fase.
//
// VRAM: la imagen son 207 tiles: se los reserva con un sprite OCULTO (como la base de los helicopteros del 6-1);
// la desfragmentacion queda habilitada (se re-dibuja la imagen si el bloque se mueve). Los soldiers solo entran si despues queda lugar para el cuadro grande de la
// llave (BXC_FOOT_RESERVE): con 2 tortugas pueden ser 1-2 a la vez, no 3.
// ===========================================================================
enum { BXC_OFF = 0, BXC_FLASH_IN, BXC_RUN, BXC_DYING, BXC_FLASH_OUT, BXC_DONE };
#define BXC_HITS           6      // impactos de soldiers contra la pantalla
#define BXC_FOOTS_MAX      3      // morados a la vez (si la VRAM da)
#define BXC_FOOT_GAP      70      // cuadros entre una entrada y la siguiente
#define BXC_FOOT_RESERVE 162      // VRAM libre que tiene que quedar: cuadro grande de la llave (224) - el soldier (62)
#define BXC_UP_T           6      // flash: cuadros hasta el blanco
#define BXC_HOLD_T         3      // ... cuadros en blanco (ahi se arma/desarma todo)
#define BXC_DOWN_T        14      // ... cuadros de vuelta
#define BXC_OUT_UP_T       8      // flash final: cuadros hasta el blanco
#define BXC_OUT_DOWN_T    16
#define BXC_DIE_T        120      // cuadros de explosiones y flashes antes del flash final
#define BXC_BOOM_MAX       5
#define BXC_BOOM_T        42
#define BXC_MIRA_QX      360      // velocidad de la mira (Q8): 1,4 px/f en X ... (02/12: era 480 = 1,9; ~75%)
#define BXC_MIRA_QY      264      // ... y 1,0 px/f en Y (era 352 = 1,4)
// (02/12) RODEOS: al empezar a buscar (arranque y despues de cada disparo) la mira, con BXC_DETOUR_PCT % de
// probabilidad, va primero a un punto senuelo corrido respecto de la tortuga durante BXC_DETOUR_MIN..+VAR cuadros
// y recien despues la persigue de verdad. Mientras dura no se posa ni dispara.
#define BXC_DETOUR_PCT    60
#define BXC_DETOUR_MIN    30
#define BXC_DETOUR_VAR    30
#define BXC_DETOUR_DX     50      // corrimiento en X: 50..99 px (lado al azar)
#define BXC_DETOUR_DY     16      // en lane: 16..31 px
#define BXC_LOCK_T        20      // cuadros encima de la tortuga antes de disparar
#define BXC_FIRE_T        10      // cuadros con el cuadro de disparo
#define BXC_COOL_T        55      // pausa despues del disparo
#define BXC_LOCK_DX        5
#define BXC_LOCK_DY        4
#define BXC_HIT_DX        18      // la tortuga esta "en el target" al disparar
#define BXC_HIT_DY        12
#define BXC_HIT_Z         24      // saltando mas alto que esto, se salva
#define BXC_MIRA_DMG       2
#define BXC_ORB_FRAMES     5      // cuadros de bxc_orb (de grande a chica)
#define BXC_ORB_STEP       4      // cuadros de juego por cuadro de la esfera: vuela BXC_ORB_FRAMES*BXC_ORB_STEP = 20
#define BXC_GUNS           0      // 1 = pistolas en los costados (bxc_gun)
#define BXC_GUN_Y        200      // pantalla (la imagen sube 16 px: 240 -> 224)
#define BXC_GUN_LX        40
#define BXC_GUN_RX       (320 - 40 - 24)
#define BXC_ALIGN_UP      16      // la imagen es de 240 lineas y la pantalla de 224: se muestra pegada ABAJO

static u8      bxcSt;
static u16     bxcT;
static Sprite* bxcCarrier;
static u16     bxcTile;
static Sprite* bxcGun[2];
static Sprite* bxcMira;
static Sprite* bxcOrb;                       // (21/11) la esfera que dispara la mira
static bool    bxcOrbOn;
static u8      bxcOrbT, bxcBlinkT;
static s16     bxcOrbX, bxcOrbY;             // adonde cae (X de mundo, lane): se fija al disparar
static u16     bxcSave[64], bxcTgt[64], bxcWhite[64], bxcCur[64];
static u8      bxcHits, bxcSeen, bxcBlink, bxcSide;
static u16     bxcFootT;
static u16     bxcStall;
static s16     bxcMx, bxcMy;                  // la mira: X de mundo y lane (piso)
static u8      bxcAccX, bxcAccY, bxcLock, bxcFire, bxcCool;
static u8      bxcDetour, bxcSeekNew;           // (02/12) cuadros de rodeo que quedan / hay que decidir un rodeo nuevo
static s8      bxcDetDx, bxcDetDy;
static struct { Sprite* s; s16 x, y; u16 t; } bxcBoom[BXC_BOOM_MAX];

static s16 bxcAbs(s16 v) { return (s16)(v < 0 ? -v : v); }

static void bxcReset(void) {
    bxcSt = BXC_OFF; bxcT = 0;
    bxcCarrier = NULL; bxcMira = NULL; bxcGun[0] = bxcGun[1] = NULL;
    bxcOrb = NULL; bxcOrbOn = FALSE; bxcOrbT = 0; bxcBlinkT = 0;
    for (u16 i = 0; i < BXC_BOOM_MAX; i++) bxcBoom[i].s = NULL;
    for (u16 i = 0; i < 64; i++) bxcWhite[i] = 0x0EEE;
    bxcHits = bxcSeen = bxcBlink = bxcSide = 0;
    scaleThrowForce = FALSE;
}

// Mezcla de dos juegos de 64 colores (por canal, valores 0..14): t / n de a hacia b.
static void bxcMix(const u16* a, const u16* b, u16 t, u16 n) {
    for (u16 i = 0; i < 64; i++) {
        u16 out = 0;
        for (u16 sh = 0; sh < 12; sh += 4) {
            s16 va = (s16)((a[i] >> sh) & 0xE), vb = (s16)((b[i] >> sh) & 0xE);
            s16 v = (s16)(va + (s16)(((vb - va) * (s16)t) / (s16)n));
            out = (u16)(out | (u16)((v & 0xE) << sh));
        }
        bxcCur[i] = out;
    }
    PAL_setColors(0, bxcCur, 64, CPU);
}

static void bxcFlashOn(u8 frames) {
    PAL_setColors(0, bxcWhite, 64, CPU);
    bxcBlink = frames;
}

static void bxcBoomAt(s16 cx, s16 cy) {
    sfxBoom(15);
    for (u16 i = 0; i < BXC_BOOM_MAX; i++) {
        if (bxcBoom[i].s) continue;
        if (!sprVramFits(explosion_sprite.maxNumTile)) return;
        bxcBoom[i].s = SPR_addSprite(&explosion_sprite, -64, -64, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
        if (!bxcBoom[i].s) return;
        bxcBoom[i].x = (s16)(cx - 32); bxcBoom[i].y = (s16)(cy - 32); bxcBoom[i].t = 0;
        SPR_setDepth(bxcBoom[i].s, SPR_MIN_DEPTH);
        SPR_setPosition(bxcBoom[i].s, bxcBoom[i].x, bxcBoom[i].y);
        return;
    }
}

static void bxcBoomsUpdate(void) {
    for (u16 i = 0; i < BXC_BOOM_MAX; i++) {
        if (!bxcBoom[i].s) continue;
        if (++bxcBoom[i].t >= BXC_BOOM_T) { SPR_releaseSprite(bxcBoom[i].s); bxcBoom[i].s = NULL; }
    }
}

static void bxcTeardown(void) {
    for (u16 i = 0; i < BXC_BOOM_MAX; i++)
        if (bxcBoom[i].s) { SPR_releaseSprite(bxcBoom[i].s); bxcBoom[i].s = NULL; }
    if (bxcMira) { SPR_releaseSprite(bxcMira); bxcMira = NULL; }
    if (bxcOrb) { SPR_releaseSprite(bxcOrb); bxcOrb = NULL; }
    bxcOrbOn = FALSE;
    for (u16 k = 0; k < 2; k++) if (bxcGun[k]) { SPR_releaseSprite(bxcGun[k]); bxcGun[k] = NULL; }
    if (bxcCarrier) {
        VDP_clearPlane(BG_A, TRUE);
        SPR_releaseSprite(bxcCarrier); bxcCarrier = NULL;
    }
    stageAOffX = 0; stageAOffY = 0;
    scaleThrowForce = FALSE;
}

// (21/11) Reserva el bloque de VRAM de la imagen ANTES del flash (si no hay lugar, la fase se saltea sin
// flash). El sprite oculto es una copia en RAM de una definicion cualquiera con maxNumTile = tiles de la
// imagen: reserva EXACTAMENTE eso (antes pedia 224 + pistolas + mira juntos, en un solo bloque: no entraba).
static SpriteDefinition bxcCarDef;
static bool bxcReserve(void) {
    u16 need = bxc_overlay.tileset->numTile;
    if (!sprVramFits(need) && SPR_getFreeVRAM() >= need && !sprDefragLock) {
        SPR_defragVRAM();                     // sprVramFits no defragmenta si lo hizo hace < 30 cuadros
        hudHealSoon();
    }
    if (SPR_getLargestFreeVRAMBlock() < need) return FALSE;
    memcpy(&bxcCarDef, &foot_scale_throw, sizeof(SpriteDefinition));
    bxcCarDef.maxNumTile = need;
    bxcCarrier = SPR_addSpriteEx(&bxcCarDef, -300, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE),
                                 SPR_FLAG_AUTO_VRAM_ALLOC);
    if (!bxcCarrier) return FALSE;
    SPR_setVisibility(bxcCarrier, HIDDEN);
    bxcTile = (u16)(bxcCarrier->attribut & TILE_INDEX_MASK);
    return TRUE;
}

// (21/11) Dibuja la imagen (mapa + tiles) donde esta el bloque reservado.
static void bxcDrawOverlay(void) {
    VDP_drawImageEx(BG_A, &bxc_overlay, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, bxcTile), 0, 0, FALSE, TRUE);
}

// (21/11) La desfragmentacion de SGDK (SPR_defragVRAM) cambia el indice del bloque del sprite oculto pero NO
// mueve los tiles que cargue a mano: si cambio, se vuelve a dibujar la imagen en el lugar nuevo. Antes se bloqueaba
// la desfragmentacion y, con los sprites chicos de golpes/chispas en medio, ya no habia 224 tiles seguidos para
// otro soldier: despues de los dos primeros no salian mas.
static void bxcCheckMoved(void) {
    if (!bxcCarrier) return;
    u16 now = (u16)(bxcCarrier->attribut & TILE_INDEX_MASK);
    if (now == bxcTile) return;
    bxcTile = now;
    bxcDrawOverlay();
}

// Arma todo en el pico del flash (el bloque de la imagen ya esta reservado).
static bool bxcSetup(s16 camX) {
    if (!bxcCarrier) return FALSE;
    VDP_clearPlane(BG_A, TRUE);
    bxcDrawOverlay();
    memcpy(bxcTgt, bxcSave, sizeof(bxcSave));
    memcpy(&bxcTgt[48], bxc_overlay.palette->data, 16 * sizeof(u16));
    stageAOffX = camX; stageAOffY = (s16)(stageCamY - BXC_ALIGN_UP);
    // (21/11) pistolas laterales DESACTIVADAS (casi no se notaban): BXC_GUNS = 1 las vuelve a poner (36 tiles)
#if BXC_GUNS
    for (u16 k = 0; k < 2; k++) {
        bxcGun[k] = SPR_addSprite(&bxc_gun, (k ? BXC_GUN_RX : BXC_GUN_LX), BXC_GUN_Y,
                                  TILE_ATTR(PAL2, TRUE, FALSE, (bool)k));
        if (bxcGun[k]) { SPR_setAutoAnimation(bxcGun[k], FALSE); SPR_setDepth(bxcGun[k], SPR_MIN_DEPTH); }
    }
#endif
    bxcMira = SPR_addSprite(&bxc_mira, -64, -64, TILE_ATTR(PAL3, TRUE, FALSE, FALSE));
    if (bxcMira) { SPR_setAutoAnimation(bxcMira, FALSE); SPR_setDepth(bxcMira, SPR_MIN_DEPTH); }
    bxcOrb = SPR_addSprite(&bxc_orb, -64, -64, TILE_ATTR(PAL3, TRUE, FALSE, FALSE));
    if (bxcOrb) { SPR_setAutoAnimation(bxcOrb, FALSE); SPR_setDepth(bxcOrb, SPR_MIN_DEPTH); SPR_setVisibility(bxcOrb, HIDDEN); }
    bxcOrbOn = FALSE; bxcBlinkT = 0;
    bxcMx = (s16)(camX + SCREEN_W / 2); bxcMy = 184;
    bxcAccX = bxcAccY = 0; bxcLock = bxcFire = 0; bxcCool = 40;
    bxcDetour = 0; bxcSeekNew = TRUE;
    bxcFootT = BXC_FOOT_GAP / 2; bxcStall = 0;
    bxcHits = 0; scaleThrowHits = 0; bxcSeen = 0;
    scaleThrowForce = TRUE;
    return TRUE;
}

static void bxcMira_update(Player** pls, u8 nPl, s16 camX) {
    // la tortuga a seguir: la mas cercana a la mira
    Player* tg = NULL; s16 best = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = (s16)(bxcAbs((s16)(getPlayerHurtCX(pls[k]) - bxcMx)) + bxcAbs((s16)(getPlayerY(pls[k]) - bxcMy)));
        if (d < best) { best = d; tg = pls[k]; }
    }
    if (bxcFire) bxcFire--;
    if (bxcCool) bxcCool--;
    if (tg && !bxcFire && !bxcCool) {
        s16 tx = getPlayerHurtCX(tg), ty = getPlayerY(tg);
        if (bxcSeekNew) {                           // (02/12) empieza una busqueda: a veces, rodeo primero
            bxcSeekNew = FALSE;
            if ((u8)(random() % 100) < BXC_DETOUR_PCT) {
                bxcDetour = (u8)(BXC_DETOUR_MIN + random() % BXC_DETOUR_VAR);
                bxcDetDx  = (s8)((random() & 1) ? (BXC_DETOUR_DX + random() % 50) : -(BXC_DETOUR_DX + random() % 50));
                bxcDetDy  = (s8)((random() & 1) ? (BXC_DETOUR_DY + random() % 16) : -(BXC_DETOUR_DY + random() % 16));
            } else bxcDetour = 0;
        }
        s16 rx = tx, ry = ty;                       // la tortuga de verdad (para posarse)
        if (bxcDetour) {                            // apunta al senuelo, dentro de la pantalla y de la lane
            bxcDetour--;
            tx = (s16)(tx + bxcDetDx); ty = (s16)(ty + bxcDetDy);
            if (tx < camX + 16) tx = (s16)(camX + 16);
            if (tx > camX + SCREEN_W - 16) tx = (s16)(camX + SCREEN_W - 16);
            if (ty < LVL41_WALK_Y_MIN) ty = LVL41_WALK_Y_MIN;
            if (ty > LVL41_WALK_Y_MAX) ty = LVL41_WALK_Y_MAX;
        }
        u16 t = (u16)(bxcAccX + BXC_MIRA_QX); bxcAccX = (u8)(t & 0xFF); s16 vx = (s16)(t >> 8);
        t = (u16)(bxcAccY + BXC_MIRA_QY);     bxcAccY = (u8)(t & 0xFF); s16 vy = (s16)(t >> 8);
        if (bxcMx < tx) bxcMx = (s16)((tx - bxcMx < vx) ? tx : bxcMx + vx);
        else if (bxcMx > tx) bxcMx = (s16)((bxcMx - tx < vx) ? tx : bxcMx - vx);
        if (bxcMy < ty) bxcMy = (s16)((ty - bxcMy < vy) ? ty : bxcMy + vy);
        else if (bxcMy > ty) bxcMy = (s16)((bxcMy - ty < vy) ? ty : bxcMy - vy);
        if (!bxcDetour && bxcAbs((s16)(rx - bxcMx)) <= BXC_LOCK_DX && bxcAbs((s16)(ry - bxcMy)) <= BXC_LOCK_DY) {
            if (++bxcLock >= BXC_LOCK_T) {          // se posa encima: dispara
                bxcLock = 0; bxcFire = BXC_FIRE_T; bxcCool = BXC_COOL_T; bxcSeekNew = TRUE;
                sfxBebopGun(14);
                // (21/11) sale la ESFERA: cae donde estaba la mira y recien al llegar lastima (se puede esquivar)
                bxcOrbOn = TRUE; bxcOrbT = 0; bxcOrbX = bxcMx; bxcOrbY = bxcMy;
            }
        } else if (bxcLock) bxcLock--;
    }
    if (bxcMx < camX + 16) bxcMx = (s16)(camX + 16);
    if (bxcMx > camX + SCREEN_W - 16) bxcMx = (s16)(camX + SCREEN_W - 16);
    if (bxcMy < LVL41_WALK_Y_MIN) bxcMy = LVL41_WALK_Y_MIN;
    if (bxcMy > LVL41_WALK_Y_MAX) bxcMy = LVL41_WALK_Y_MAX;
    if (bxcMira) {
        // cuadro 0 = buscando; cuadro 1 = ya lo tiene en la mira. Parpadea CADA cuadro: se ve "transparente".
        SPR_setFrame(bxcMira, (bxcLock || bxcFire) ? 1 : 0);
        SPR_setPosition(bxcMira, (s16)(bxcMx - camX - 16), (s16)(bxcMy - stageCamY - 12 - 16));
        bxcBlinkT++;
        SPR_setVisibility(bxcMira, (bxcBlinkT & 1) ? HIDDEN : VISIBLE);
    }
    for (u16 k = 0; k < 2; k++) if (bxcGun[k]) SPR_setFrame(bxcGun[k], bxcFire ? 1 : 0);
}

// (21/11) El primero (sin otros vivos) pide lugar para su cuadro grande de la llave; los siguientes solo un
// margen chico (la animacion grande es "si entra", si no se cuenta igual). Si pasan BXC_STALL_T cuadros sin poder
// salir ninguno, se pide solo el lugar del soldier: que la fase nunca se quede sin soldiers.
#define BXC_FOOT_SLACK    24
#define BXC_STALL_T      150
// (21/11) La esfera: de grande a chica sobre el punto fijado al disparar. Al terminar, si hay una tortuga ahi, la lastima.
static void bxcOrbUpdate(Player** pls, u8 nPl, s16 camX) {
    if (!bxcOrbOn) return;
    u8 f = (u8)(bxcOrbT / BXC_ORB_STEP);
    if (f >= BXC_ORB_FRAMES) {                       // impacto
        bxcOrbOn = FALSE;
        if (bxcOrb) SPR_setVisibility(bxcOrb, HIDDEN);
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !playerCanBeHit(p)) continue;
            if (bxcAbs((s16)(getPlayerHurtCX(p) - bxcOrbX)) > BXC_HIT_DX) continue;
            if (bxcAbs((s16)(getPlayerY(p) - bxcOrbY)) > BXC_HIT_DY) continue;
            if (getPlayerJumpZ(p) > BXC_HIT_Z) continue;
            sfxHit();
            playerHitProjectile(p, bxcOrbX, BXC_MIRA_DMG);
        }
        return;
    }
    if (bxcOrb) {
        SPR_setFrame(bxcOrb, f);
        SPR_setPosition(bxcOrb, (s16)(bxcOrbX - camX - 16), (s16)(bxcOrbY - stageCamY - 12 - 16));
        SPR_setVisibility(bxcOrb, VISIBLE);
    }
    bxcOrbT++;
}

static void bxcFoots(void) {
    if (bxcFootT < BXC_FOOT_GAP) { bxcFootT++; return; }
    u16 alive = stageAliveEnemies();
    if (alive >= BXC_FOOTS_MAX) return;
    u16 need = foot_soldier.maxNumTile;
    if (bxcStall < BXC_STALL_T) need = (u16)(need + (alive == 0 ? BXC_FOOT_RESERVE : BXC_FOOT_SLACK));
    if (!sprVramFits(need) ||
        !stageSpawnEnemyAt(ENEMY_TYPE_FOOT_SOLDIER, (s8)((bxcSide++ & 1) ? 1 : -1), 0, 0)) {
        if (bxcStall < 0xFFFF) bxcStall++;
        return;
    }
    bxcFootT = 0; bxcStall = 0;
}

// (11/12) Reporte de testers: la persiana del ascensor (con April adentro) se abria en silencio. El mismo sonido que las
// puertas del ascensor del Technodrome (elevator_door_sfx: el de la capsula con +15 dB), una vez al empezar a abrir.
static void doorOpenSfx(void) {
    XGM2_playPCMEx(elevator_door_sfx, sizeof(elevator_door_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

static void bxcStartDoor(void) {
    bxcSt = BXC_DONE;
    doorState = DOOR_OPENING;              // ahora si: se abre el ascensor (y sale April)
    doorOpenSfx();
    doorTimer = 0;
    doorStep  = 0;
}

static void bxcUpdate(Player** pls, u8 nPl, s16 camX) {
    bxcCheckMoved();                  // por si algun sprVramFits desfragmento (frame anterior)
    if (bxcCarrier) { stageAOffX = camX; stageAOffY = (s16)(stageCamY - BXC_ALIGN_UP); }
    bxcBoomsUpdate();
    switch (bxcSt) {
    case BXC_FLASH_IN: {
        if (bxcT == 0) {
            if (!bxcReserve()) { bxcStartDoor(); break; }    // sin VRAM: sin fase (y sin flash)
            PAL_getColors(0, bxcSave, 64);
        }
        if (bxcT < BXC_UP_T) bxcMix(bxcSave, bxcWhite, (u16)(bxcT + 1), BXC_UP_T);
        else if (bxcT == BXC_UP_T + 1) {
            if (!bxcSetup(camX)) {               // (no deberia pasar)
                bxcTeardown();
                PAL_setColors(0, bxcSave, 64, CPU);
                bxcStartDoor();
                break;
            }
        } else if (bxcT >= BXC_UP_T + BXC_HOLD_T) {
            u16 u = (u16)(bxcT - (BXC_UP_T + BXC_HOLD_T) + 1);
            bxcMix(bxcWhite, bxcTgt, u, BXC_DOWN_T);
            if (u >= BXC_DOWN_T) { bxcSt = BXC_RUN; bxcT = 0; break; }
        }
        bxcT++;
        break;
    }
    case BXC_RUN: {
        bxcFoots();
        bxcCheckMoved();              // ... y si lo hizo este mismo frame (el spawn), en el mismo lote de DMA
        bxcMira_update(pls, nPl, camX);
        bxcOrbUpdate(pls, nPl, camX);
        if (bxcBlink && --bxcBlink == 0) PAL_setColors(0, bxcTgt, 64, CPU);
        if (scaleThrowHits != bxcSeen) {              // llego un soldier a la pantalla
            bxcHits = (u8)(bxcHits + (u8)(scaleThrowHits - bxcSeen));
            bxcSeen = scaleThrowHits;
            XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);
            bxcFlashOn(2);
            if (bxcHits >= BXC_HITS) {
                bxcSt = BXC_DYING; bxcT = 0;
                if (bxcMira) SPR_setVisibility(bxcMira, HIDDEN);
                if (bxcOrb) SPR_setVisibility(bxcOrb, HIDDEN);
                bxcOrbOn = FALSE;
                for (u16 k = 0; k < 2; k++) if (bxcGun[k]) SPR_setFrame(bxcGun[k], 0);
            }
        }
        break;
    }
    case BXC_DYING: {
        if (bxcBlink && --bxcBlink == 0) PAL_setColors(0, bxcTgt, 64, CPU);
        if ((bxcT & 7) == 0) bxcBoomAt((s16)(70 + random() % 180), (s16)(70 + random() % 120));
        bool late = (bool)(bxcT > BXC_DIE_T - 36);
        if (!bxcBlink && (bxcT & (late ? 3 : 15)) == 2) bxcFlashOn(2);
        if (++bxcT >= BXC_DIE_T) { bxcSt = BXC_FLASH_OUT; bxcT = 0; }
        break;
    }
    case BXC_FLASH_OUT: {
        if (bxcT < BXC_OUT_UP_T) bxcMix(bxcTgt, bxcWhite, (u16)(bxcT + 1), BXC_OUT_UP_T);
        else if (bxcT == BXC_OUT_UP_T + 1) {
            bxcTeardown();                         // la imagen desaparece en el blanco
            stageDismissEnemies();
            PAL_setColors(0, bxcWhite, 64, CPU);
        } else if (bxcT >= BXC_OUT_UP_T + BXC_HOLD_T) {
            u16 u = (u16)(bxcT - (BXC_OUT_UP_T + BXC_HOLD_T) + 1);
            bxcMix(bxcWhite, bxcSave, u, BXC_OUT_DOWN_T);
            if (u >= BXC_OUT_DOWN_T) { bxcStartDoor(); break; }
        }
        bxcT++;
        break;
    }
    default: break;
    }
}

static void bossInit41(void) {
    bebopInit(&bebop);
    rocksteadyInit(&rock);
    rocksteadyBulletInit();
    flyMode = (bool)(dificultad != DIFICULTAD_ARCADE);   // (19/11)
    bxcReset();                                           // (21/11)
    bxfOut  = FALSE;
    bxfInit(&bxfly);
    doorState = DOOR_CLOSED;
    doorTimer = doorStep = 0;
    bebopOut = rockOut = FALSE;
    doorPending = FALSE; doorClear = 0;
    rockWait = 0;
    aprilSpr = NULL;
    aprHidden41 = FALSE;
    aprState = APR_TIED;
    aprT = 0;
    capSt = CAP_IDLE;
    capT = 0;
    capSpr = NULL;
    capBub = NULL;
    capDone41 = FALSE;
    vanInit();
    duoInit41();
}

static void aprilUpdate41(s16 camX) {
    if (aprHidden41) return;
    if (!aprilSpr) {
        if (doorState == DOOR_CLOSED || doorStep < APRIL41_SHOW_STEP) return;
        // la paleta compartida en PAL3 (Bebop la vuelve a cargar al salir)
        PAL_setPalette(PAL3, april_garage.palette->data, DMA);
        aprilSpr = SPR_addSpriteSafe(&april_garage, 0, 0,
                                     TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!aprilSpr) return;
        SPR_setAnim(aprilSpr, APRIL_ANIM_TIED);
        SPR_setDepth(aprilSpr, APRIL41_DEPTH);
    }
    // (12/10) La liberacion (la arranca bossUpdate41 con aprState = APR_STRUGGLE).
    if (aprState != APR_TIED) {
        aprT++;
        switch (aprState) {
        case APR_STRUGGLE:
            SPR_setAutoAnimation(aprilSpr, FALSE);
            SPR_setAnimAndFrame(aprilSpr, APRIL_ANIM_TIED, (aprT >> 2) & 1);
            if (aprT >= APR_STRUGGLE_T) { aprState = APR_DROP; aprT = 0; }
            break;
        case APR_DROP:
            SPR_setAnimAndFrame(aprilSpr, APRIL_ANIM_RELEASE, (aprT < APR_DROP_F) ? 0 : 1);
            if (aprT >= 2 * APR_DROP_F) { aprState = APR_STAND; aprT = 0; }
            break;
        case APR_STAND:
            SPR_setAnimAndFrame(aprilSpr, APRIL_ANIM_STAND, 0);
            if (aprT >= APR_STAND_F) { aprState = APR_WAVE; aprT = 0; }
            break;
        default:
            SPR_setAnimAndFrame(aprilSpr, APRIL_ANIM_WAVE, 0);
            break;
        }
    }
    SPR_setPosition(aprilSpr, (s16)(APRIL41_X - APRIL41_FEET_X - camX),
                    (s16)(APRIL41_Y - APRIL41_FEET_Y - stageCamY));
}

static void bossStart41(s16 camX, s16 levelW) {
    (void)camX; (void)levelW;
    if (flyMode) {
        // (21/11) Mega Mode: primero la PANTALLA DE CONTROL (ascensor cerrado); el grito y el tema del jefe
        // suenan ya (antes, al abrirse la puerta).
        bossVoStart(yippee_vo, sizeof(yippee_vo), music_boss, 80);
        bossMusicSetBosses(1);          // el tema se corta con su muerte
        bxcSt = BXC_FLASH_IN; bxcT = 0;
        return;
    }
    doorPending = TRUE;                    // (03/12) la persiana se abre cuando no quede ningun soldier (ver bossUpdate41)
    doorClear = 0;
}

static void bebopHits(Player** pls, u8 nPl) {
    if (!bebopCanBeHit(&bebop)) return;
    s16 bcx = bebopGetCenterX(&bebop);
    s16 by  = bebopGetCenterY(&bebop);
    for (u8 k = 0; k < nPl; k++) {
        if (!playerAttackHitsBoss(pls[k], bcx, by, BEBOP_BODY_HALF_W, BEBOP_BODY_H,
                                  BEBOP_HIT_DY_UP, BEBOP_HIT_DY_DOWN))
            continue;
        s16 dmg = isPlayerSpecialAttack(pls[k]) ? BEBOP_SPECIAL_DMG
                : (isPlayerJumpKicking(pls[k]) ? BEBOP_JUMPKICK_DMG : 1);
        // (24/10) Golpe al jefe: boss_hit (como Rocksteady y Tora); (27/11) ahora boss_hit_v2.
        XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        if (bebopDamageFrom(&bebop, dmg, getPlayerHurtCX(pls[k]))) addPlayerScore(pls[k], 5);
        break;
    }
}

static void rockHits(Player** pls, u8 nPl) {
    if (rocksteadyCanBeHit(&rock)) {
        s16 bcx = rocksteadyGetCenterX(&rock);
        s16 by  = rocksteadyGetCenterY(&rock);
        for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHitsBoss(pls[k], bcx, by, ROCKSTEADY_BODY_HALF_W,
                                      ROCKSTEADY_BODY_H, RS_HIT_DY_UP, RS_HIT_DY_DOWN)) continue;
            rocksteadyDamage(&rock, isPlayerSpecialAttack(pls[k]) ? ROCKSTEADY_SPECIAL_DMG
                                  : (isPlayerJumpKicking(pls[k]) ? ROCKSTEADY_JUMPKICK_DMG : 1));
            XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            if (rock.state == ROCKSTEADY_DEAD) addPlayerScore(pls[k], 5);
            break;
        }
    }
    // Sus balas (filtran por altura: con el antiaereo le pegan al que salta).
    s16 hitX = 0;
    for (u8 k = 0; k < nPl; k++) {
        if (!playerCanBeHitAir(pls[k])) continue;
        if (!rocksteadyBulletCheckHitPlayer(getPlayerWorldX(pls[k]), getPlayerY(pls[k]),
                                           getPlayerJumpZ(pls[k]), &hitX)) continue;
        sfxHit();
        playerHitProjectile(pls[k], hitX, ROCKSTEADY_BULLET_DMG);
    }
}

// (19/12) Al caer los jefes (antes de la capsula y de la camioneta) se sueltan la pizza y los props (barriles, etc.) que sigan en
// pantalla. Con 2 jugadores la camioneta (garage_van.c, ~411 tiles seguidos) entra por muy poco: en el emulador, con la pizza (24
// tiles) y un barril (32) todavia cargados quedaban 392 libres con el bloque mas grande en 103 y la camioneta no aparecia (reporte
// "volvemos a tener el problema de la camioneta" en coop con CPU; el 18/12 se probo con los props ya liberados a mano).
static void endClear41(void) {
    if (endCleared41) return;
    endCleared41 = TRUE;
    pizzaRelease41();
    pzState = PZ_DONE;
    for (u16 i = 0; i < N_PROPS; i++) { propRelease(&props[i]); props[i].state = PS_GONE; }
}

static bool bossUpdate41(Player** pls, u8 nPl, s16 camX) {
    // (21/11) pantalla de control: el ascensor sigue cerrado hasta que termina
    if (flyMode && bxcSt != BXC_OFF && bxcSt != BXC_DONE) { bxcUpdate(pls, nPl, camX); return FALSE; }
    // (03/12) Primero los soldiers; recien sin ninguno vivo se abre la persiana (ya no entran mas).
    if (doorPending) {
        if (stageAliveEnemies() > 0) {
            if (++doorClear < DOOR_CLEAR_GIVEUP) return FALSE;
            stageDismissEnemies();
        }
        doorPending = FALSE;
        doorState = DOOR_OPENING;          // primero se abre la persiana
        doorOpenSfx();
        doorTimer = 0;
        doorStep  = 0;
    }
    // --- La persiana: sube de a 8 px (variantes 1..N de la region) ---
    if (doorState == DOOR_OPENING) {
        if (++doorTimer >= DOOR_STEP_TICKS) {
            doorTimer = 0;
            doorStep++;
            sbgSetVariant(LVL41_REG_DOOR, doorStep);
            if (doorStep >= LVL41_REG_DOOR_NVAR) doorState = DOOR_OPEN;
        }
    }
    aprilUpdate41(camX);

    // --- Bebop, apenas termina de abrir ---
    if (doorState == DOOR_OPEN && flyMode && !bxfOut) {
        // (19/11) MEGA MODE: Baxter-mosca en vez de Bebop y Rocksteady (src/baxter_fly.c).
        bxfOut = TRUE;
        bxfSpawn(&bxfly, camX, (s16)(LVL41_WALK_Y_MIN + 4), LVL41_WALK_Y_MAX);
    }
    if (doorState == DOOR_OPEN && !flyMode && !bebopOut) {
        bebopOut = TRUE;
        // (01/10) Grito completo y con prioridad; el tema del jefe entra
        // cuando termina (boss_vo.h). Hasta ahi sigue el del garage.
        bossVoStart(boss_scream_bebop_vo, sizeof(boss_scream_bebop_vo),
                    music_boss, 80);
        bossMusicSetBosses(2);          // (13/11) el tema se corta con la muerte del 2do jefe
        bebopSpawnArena(&bebop, &arena41);
        // PAL2 (ya sin soldiers): la paleta compartida "quemada", para el
        // parpadeo de vida baja de los dos jefes.
        bossFlashLoadLine(PAL2, bebop_boss.palette->data);
    }

    // --- Rocksteady: cuando Bebop ya salto del ascensor Y hay VRAM ---
    if (!flyMode && bebopOut && !rockOut) {
        if (rockWait < ROCK_AFTER_BEBOP) rockWait++;
        else if (sprVramFits((u16)(rocksteady_boss.maxNumTile + ROCK_VRAM_RESERVE)) &&
                 SPR_getFreeVRAM() >= rocksteady_boss.maxNumTile + ROCK_VRAM_RESERVE) {
            rockOut = TRUE;
            // PAL3 ya tiene la paleta compartida (la cargo Bebop)
            rocksteadySpawnArena(&rock, &rockArena41);
        }
    }

    if (bxfOut) bxfUpdate(&bxfly, pls, nPl, camX);
    if (bebopOut) {
        bebopUpdate(&bebop, pls, nPl, camX, stageCamY);
        bebopHits(pls, nPl);
    }
    if (rockOut) {
        rocksteadyUpdateN(&rock, camX, pls, nPl);
        rocksteadyBulletUpdate(camX);
        rockHits(pls, nPl);
    }

    if (bebopOut && rockOut) duoUpdate41(&bebop, &rock);

    // (12/10) Cayeron los dos: April se suelta, se para y saluda. El nivel
    // termina cuando se fueron los dos y ella ya saludo un rato.
    bool bothGone = flyMode ? (bool)(bxfOut && bxfIsGone(&bxfly))
                            : (bool)(bebopOut && bebopIsGone(&bebop) &&
                                     rockOut && rock.state == ROCKSTEADY_GONE);
    if (aprState == APR_TIED && bossDying41()) { aprState = APR_STRUGGLE; aprT = 0; }
    if (!bothGone) return FALSE;
    endClear41();
    // (25/10) Ya no se cierra con April saludando: sale la capsula del taladro.
    // (30/10) Despues de la capsula llega la camioneta de las tortugas: entra
    // por la izquierda, abren la puerta, suben, vibra y sale por la derecha
    // (garage_van.c). April desaparece cuando la camioneta la tapa.
    if (!capDone41) {
        if (LVL41_CAPSULE) {
            if (!capsuleUpdate41(pls, nPl, camX)) return FALSE;
            capsuleRelease41();           // la camioneta usa su VRAM y su paleta (PAL2)
        } else {
            // Sin capsula: April saluda un momento y llega la camioneta.
            if (aprilSpr && aprState != APR_WAVE) return FALSE;
            if (++capT < CAP_WAIT_T) return FALSE;
        }
        capDone41 = TRUE;
    }
    bool vanDone = vanUpdate(pls, nPl, camX);
    if (aprilSpr && vanAprilCovered()) {
        SPR_releaseSprite(aprilSpr);
        aprilSpr = NULL;
        aprHidden41 = TRUE;
    }
    return vanDone;
}

static bool bossDying41(void) {
    if (flyMode) return (bool)(bxfOut && bxfIsDying(&bxfly));
    bool bDown = bebopOut && (bebop.state == BEBOP_DEAD || bebop.state == BEBOP_GONE);
    bool rDown = rockOut && (rock.state == ROCKSTEADY_DEAD || rock.state == ROCKSTEADY_GONE);
    return bDown && rDown;
}

static void bossRelease41(void) {
    bxcTeardown();                   // (21/11)
    bxfRelease(&bxfly);
    bebopRelease(&bebop);
    rocksteadyBulletReleaseAll();
    if (rock.sprite) { SPR_releaseSprite(rock.sprite); rock.sprite = NULL; }
    rock.state = ROCKSTEADY_INACTIVE;
    if (aprilSpr) { SPR_releaseSprite(aprilSpr); aprilSpr = NULL; }
    capsuleRelease41();
    capSt = CAP_IDLE;
    vanRelease();                    // (30/10)
}

static const StageLevel level41 = {
    .bgRaw        = &garage41,
    .bgRegions    = garageRegs,
    .nBgRegions   = 3,
    .fg           = NULL,
    .camYMax      = LVL41_CAM_Y_MAX,
    // (31/10) LVL41_BG_WORST ahora es el peor caso EXACTO (una variante por
    // region a la vez; antes sumaba todas y tenia ~49 de holgura sin querer):
    // 64 de margen dejan el cache del tamano de siempre (672 -> 675).
    .bgSlots      = LVL41_BG_WORST + 64,
    .maxAlive1P   = 4,               // (18/11) tope pedido: nunca mas de 4 foots a la vez (antes 5: VRAM medida con rescomp: tortuga 64 + soldier 53-62 tiles)
    .maxAlive2P   = 4,
    // (18/12) HUD compacto (-28 tiles de sprites, ver hudCompact en hud.h). Con 2 jugadores la camioneta final
    // (garage_van.c) pide 468 tiles SEGUIDOS (desde el 19/12 411, ver endClear41 y gen_garage_van.py) de VRAM de sprites y con el HUD normal quedaban ~452: nunca
    // entraba y el nivel cerraba sin ella. Con el compacto quedan ~480 (medido en emulador: 56 sprites max, 15 por linea).
    .compactHud   = TRUE,
    .levelW       = LVL41_W,
    // (18/11) Al empezar, las tortugas saltan desde la marca del piso (rombo oscuro abajo a la
    // izquierda del fondo). Pies en coordenadas de mundo; ajustar si no cae justo sobre la marca.
    .enterJump    = TRUE,
    .enterFeetX   = 31,
    .enterFeetY   = 186,
    .walkTop      = NULL,           // franja pareja: walkYMin
    .walkCols     = 0,
    .walkYMin     = LVL41_WALK_Y_MIN,
    .walkYMax     = LVL41_WALK_Y_MAX,
    .waves        = waves41,
    .nWaves       = sizeof(waves41) / sizeof(waves41[0]),
    .bossFeetX    = 1060,
    .fillTotal    = 30,              // (18/11b) ver waves41: pelea larga, hay que matar 30 antes de Bebop
    .fillFrom     = 7,
    .music        = music_garage,
    .musicVol     = 80,
    .bossMusic    = music_boss,
    .bossMusicVol = 80,
    .bossMusicByVo = TRUE,      // lo arranca el grito de Bebop (bossVoStart)
    .bossInit     = bossInit41,
    .bossStart    = bossStart41,
    .bossUpdate   = bossUpdate41,
    .bossDying    = bossDying41,
    .bossRelease  = bossRelease41,
    .levelInit    = lvl41Init,
    .levelUpdate  = lvl41Update,
    .levelRelease = lvl41Release,
    .specialSpawn = lvl41Special,        // (31/10) la camioneta TCRI
    .specialAlive = lvl41SpecialAlive,
    .waveBusy     = lvl41WaveBusy,        // (18/11) los blancos esperan a los 3 morados de la camioneta
    .nextScene    = SCENE_CUT_KISS,   // (30/10) garage (3-2) -> April besa a la tortuga -> titulo de la SCENE 4
};

SceneId showScene41() {
    return stageLevelRun(&level41);
}

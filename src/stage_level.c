// ===========================================================================
// stage_level.c — nivel generico de scroll horizontal. Ver stage_level.h.
// ===========================================================================
// Nacio como src/level3_1.c (la cloaca) y se partio en dos el 26/09 al llegar
// la Scene 4: aca queda el motor; en cada levelN_M.c, los datos y el jefe.
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "stage_level.h"
#include "idle_missile.h"   // (14/10) modo ARCADE: el misil al que se queda quieto
#include "hurry.h"           // (06/12) cartel HURRY UP! (todos los niveles)
#include "player_badge.h"   // (12/11) globo "nUP" + parpadeo al empezar el nivel
#include "level1.h"            // hud_font
#include "enemies.h"           // foot_soldier (paleta)
#include "hud.h"
#include "enemy.h"
#include "difficulty.h"      // (20/10) foot soldiers extra por oleada
#include "stage_bg.h"
#include "pause_menu.h"
#include "audio.h"
#include "boss_vo.h"           // (01/10) voz de entrada de los jefes
#include "heap_guard.h"        // (24/11) repara el fin del heap si la pila lo piso
#include "cpu_meter.h"        // (25/11) medidor de CPU de la build de testers
#include "sfx_mix.h"

#ifndef IS_PAL_SYSTEM
#define IS_PAL_SYSTEM IS_PALSYSTEM
#endif

extern u8 cantidadJugadores;

#define SCREEN_W            320
#define STAGE_HUD_ROWS        4     // filas de BG_A que no scrollean (HUD)
#define STAGE_VRAM_WAIT      30     // (06/10) sin VRAM y sin nadie vivo: se cambia por un morado
#define STAGE_VRAM_SKIP     150     // ... y si ni el morado entra, se saltea
// (11/12) Reporte de un tester (0.8.0, final del 2-2): mato a todos, la camara quedo quieta, el cartel HURRY y Baxter
// nunca aparecio. El jefe sale solo con la ultima oleada TERMINADA (todos soltados y ninguno vivo); con el cartel en
// pantalla no habia ningun soldier a la vista, asi que quedaba uno vivo FUERA de la pantalla que no entraba (o uno que
// no se pudo crear y se reintentaba para siempre). Red de seguridad: con soldiers vivos y ninguno a la vista durante
// STAGE_OFF_PULL_T se los trae al borde de la pantalla; si a los STAGE_OFF_DROP_T sigue sin verse ninguno, se los saca.
#define STAGE_OFF_PULL_T    300     // 5 s
#define STAGE_OFF_DROP_T    600     // 10 s
#define STAGE_SPAWN_FAIL_SKIP 150   // sin sprite (SGDK no se lo dio) y sin nadie vivo: se saltea ese soldier
#define STAGE_ROWS           28
#define CAM_DEAD_ZONE_RIGHT 120
#define CAM_MAX_SPEED_X       4
#define FOOT_DX  (PLAYER_SPRITE_W / 2)
#define STAGE_MAX_ALIVE_1P    3     // presupuesto de VRAM de sprites (como el 2-1)
#define STAGE_MAX_ALIVE_2P    2
#define STAGE_START_X        40

// (20/10) Oleadas con foot soldiers EXTRA (difficulty.h): despues de las
// entradas de la tabla se repiten sus SOLDIERS (los actores especiales del
// nivel no) desde el primero.
__attribute__((noinline)) static u8 waveSoldiers(const StageWave* w) {
    u8 c = 0;
    for (u8 k = 0; k < w->n; k++) if (w->type[k] < STAGE_SPECIAL) c++;
    return c;
}
__attribute__((noinline)) static u8 waveEntry(const StageWave* w, u8 idx) {
    if (idx < w->n) return idx;
    u8 ns = waveSoldiers(w);
    if (!ns) return 0;
    u8 want = (u8)((idx - w->n) % ns);
    for (u8 k = 0; k < w->n; k++) {
        if (w->type[k] >= STAGE_SPECIAL) continue;
        if (want-- == 0) return k;
    }
    return 0;
}
// (18/10) Entrada cayendo despues de la intro (ver introStep): desde esta
// altura, escalonados, y derivando 1 px por frame a la derecha estos frames.
#define STAGE_DROP_Z        190
#define STAGE_DROP_STAGGER   36
#define STAGE_DROP_BACK      40     // arrancan esto mas a la izquierda...
#define STAGE_DROP_TICKS     40     // ...y derivan 1 px/f a la derecha
// (18/11) Entrada saltando desde una marca del piso (L->enterJump, el garage).
#define STAGE_ENTER_VX        1     // deriva a la derecha mientras estan en el aire (px/f)
#define STAGE_ENTER_LEFT     48     // la marca queda a la izquierda del limite normal: se relaja mientras entran
#define STAGE_CLEAR_SECS      5
#define VOL_MUSIC_CLEAR      80

static const StageLevel* cur;       // el nivel en curso

// (29/09) Camara vertical: ver camYMin en stage_level.h. stageCamY (player.h)
// es la que restan al dibujar todos los sprites del mundo.
#define STAGE_CAMY_FEET_TOP  128    // la tortuga mas alta, a esta Y de pantalla
#define STAGE_CAMY_FEET_BOT  216    // la mas baja, nunca por debajo de esta
#define STAGE_CAMY_SPEED       1    // px por frame
// (01/10) Tambien hacia ABAJO: camYMax > 0 (el garage tiene 16 px de piso
// debajo de la pantalla; la fila 0 de la imagen sigue siendo y = 0).
static inline bool camYOn(void) { return cur && (cur->camYMin < 0 || cur->camYMax > 0); }

// A donde quiere ir la camara: la tortuga mas ALTA (menor Y de pies) cerca de
// STAGE_CAMY_FEET_TOP en pantalla -- arriba de la vereda se ve el techo --,
// sin dejar a la mas BAJA por debajo de STAGE_CAMY_FEET_BOT.
s16 stageCamYForce = STAGE_CAMY_FREE;   // (03/12) ver stage_level.h

static s16 camYTarget(Player** pls, u8 nPl) {
    s16 top = 0x7FFF, bot = -0x7FFF;
    if (stageCamYForce != STAGE_CAMY_FREE) return stageCamYForce;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k]) || !pls[k]->sprite) continue;
        s16 y = pls[k]->y;
        if (y < top) top = y;
        if (y > bot) bot = y;
    }
    if (top == 0x7FFF) return stageCamY;
    s16 t = (s16)(top - STAGE_CAMY_FEET_TOP);
    s16 need = (s16)(bot - STAGE_CAMY_FEET_BOT);
    if (t < need) t = need;
    if (t < cur->camYMin) t = cur->camYMin;
    if (t > cur->camYMax) t = cur->camYMax;
    return t;
}

// Scroll vertical de los dos planos: la fila de la imagen que queda arriba.
// (21/10) Corrimiento extra de BG_A (ver stage_level.h).
s16 stageAOffX, stageAOffY;

static void camYApply(bool now) {
    s16 vs = (s16)(stageCamY - cur->camYMin);
    s16 vsA = cur->far ? vs : (s16)((vs - stageAOffY) & 0xFF);   // (21/10) plano de 256 px
    if (now) {
        VDP_setVerticalScroll(BG_A, vsA);
        VDP_setVerticalScroll(BG_B, vs);
    } else {
        VDP_setVerticalScrollVSync(BG_A, vsA);
        VDP_setVerticalScrollVSync(BG_B, vs);
    }
    pauseSetVScroll(vsA);
}

// ---------------------------------------------------------------------------
// Caminable
// ---------------------------------------------------------------------------
// (01/10) Los foot soldiers del nivel en curso (MAX_ENEMIES), para los props
// del nivel que les pegan (conos y barriles del garage).
static Enemy* stageEnemyList;
Enemy* stageEnemies(void) { return stageEnemyList; }
u8 stageScriptMask = 0;           // (23/10) ver stage_level.h
static u16 stageMaxAliveV = 3;      // (12/10) el tope de vivos en curso

// (11/11) ESPACIAR LAS ENTRADAS. Cada soldier que entra sube de golpe los tiles de su primer cuadro
// (hasta ~2-3 KB con las hojas del arcade) y, si entran varios juntos, todos animan en fase y
// siguen subiendo cuadros a la vez. En consola real el VBlank de NTSC es corto (~7 KB) y la cola de
// DMA que se pasa de ahi termina en pantalla: tiles rotos, paletas con puntitos, ralentizaciones.
// (En el emulador el DMA no cuesta tiempo, por eso no se veia.) Ahora entra UNO cada
// STAGE_SPAWN_GAP cuadros y solo con la cola de DMA del cuadro baja (STAGE_SPAWN_DMA_MAX bytes);
// si el cuadro nunca baja, pasados STAGE_SPAWN_FORCE cuadros entra igual (no se traba el nivel).
#define STAGE_SPAWN_GAP       20
#define STAGE_SPAWN_DMA_MAX   3000
#define STAGE_SPAWN_FORCE     30
static u8 stageSpawnCd;
static u8 stageSpawnWait;
static bool spawnGate(void) {
    if (stageSpawnCd) return FALSE;
    if (DMA_getQueueTransferSize() > STAGE_SPAWN_DMA_MAX && stageSpawnWait < STAGE_SPAWN_FORCE) {
        stageSpawnWait++;
        return FALSE;
    }
    return TRUE;
}
static void spawnDone(void) { stageSpawnCd = STAGE_SPAWN_GAP; stageSpawnWait = 0; }

// (21/10) Tope de vivos del nivel en curso (ver maxAlive1P/2P en stage_level.h).
static u16 aliveCap(bool dos) {
    u16 v = dos ? (cur->maxAlive2P ? cur->maxAlive2P : STAGE_MAX_ALIVE_2P)
                : (cur->maxAlive1P ? cur->maxAlive1P : STAGE_MAX_ALIVE_1P);
    return (v > MAX_ENEMIES) ? MAX_ENEMIES : v;
}
u16 stageLastDma;                   // (17/12) bytes de DMA encolados en el cuadro anterior (ver stage_level.h)
static s16 stageCamXv;              // (12/10) la camara en curso (para los actores)
static s16 stageSpawnY;             // (12/10) y de STAGE_JUMP_IN / STAGE_IN_PLACE
static s16 stageTruckVxQ;            // (18/11) velocidad en X (Q8) del que salta de la camioneta (STAGE_FROM_TRUCK_JUMP)
static s16 stageProg;               // (12/10) avance del fondo (autoScrollQ), tope 32000
static u16 stageScroll;             // (12/10) el scroll que se ve (u16: da la vuelta)
static u8  stageProgAcc;
static u8  stageVisAcc;             // (14/10) resto del scroll que se ve (autoScrollVisQ)
s16 stageProgress(void) { return stageProg; }

// (14/11) Voltereta contra la pared: tramos del nivel + el tope caminable.
static s8 stageWallProbe(const Player* p, s16 feetX) {
    if (!cur || !cur->flipSpans) return 0;
    return playerWallBySpans(p, feetX, cur->flipSpans, cur->flipN, stageWalkTopAt);
}

static bool stageEnemyWall(s16 frontX, s16 feetY) {
    if (!cur || !cur->flipSpans) return FALSE;
    return playerWallAtFront(frontX, feetY, cur->flipSpans, cur->flipN, stageWalkTopAt);
}

s16 stageWalkTopBase(s16 fx) {
    if (!cur || !cur->walkTop) return cur ? cur->walkYMin : 0;
    s16 c = (s16)(fx >> 3);
    if (c < 0) c = 0;
    if (c >= (s16)cur->walkCols) c = (s16)(cur->walkCols - 1);
    return (s16)cur->walkTop[c];
}

// (11/12) El obstaculo suelto (ver stage_level.h).
static bool stSolidOn;
static s16  stSolidX0, stSolidX1, stSolidTop;
void stageSolidSet(s16 x0, s16 x1, s16 top) { stSolidX0 = x0; stSolidX1 = x1; stSolidTop = top; stSolidOn = TRUE; }
void stageSolidClear(void) { stSolidOn = FALSE; }

s16 stageWalkTopAt(s16 fx) {
    s16 t = stageWalkTopBase(fx);
    if (stSolidOn && fx >= stSolidX0 && fx <= stSolidX1 && stSolidTop > t) t = stSolidTop;
    return t;
}

// Revierte lo justo (primero la Y, despues la X) si el paso dejo los pies por
// encima del tope de su columna. Nunca teletransporta.
static void clampWalk(s16* x, s16* y, s16 px, s16 py, s16 footDx) {
    if (*y >= stageWalkTopAt(*x + footDx)) return;
    if (py >= stageWalkTopAt(*x + footDx)) { *y = py; return; }
    if (*y >= stageWalkTopAt(px + footDx)) { *x = px; return; }
    *x = px;
    *y = py;
    s16 t = stageWalkTopAt(*x + footDx);   // red de seguridad
    if (*y < t) *y = t;
}

// ---------------------------------------------------------------------------
// ESCALON (28/09, sewer). Tiene la misma idea que la cornisa del 2-1: la 'y'
// es PROFUNDIDAD, y la cara del escalon es una banda de profundidad donde no
// se puede estar parado.
//   - Parado arriba y caminando hacia abajo: al pasarse del borde se deja
//     caer al piso de abajo (playerFallTo: el sprite no salta, baja con la
//     gravedad del salto).
//   - Parado abajo y caminando hacia arriba: el escalon frena. Hay que
//     saltar y, en el aire, apretar arriba hasta pasar el borde.
//   - Al aterrizar dentro de la banda: si quedo a LEDGE_SNAP px del borde de
//     arriba se lo sube (no perder el salto por nada); si no, cae abajo.
// Los soldiers no saltan: cuando su 'y' cruza la banda se la pasa de una al
// otro piso y se compensa con un desplazamiento VISUAL (eStepZ) que vuelve a
// 0 de a pocos px por frame: se los ve bajar o trepar el escalon.
// ---------------------------------------------------------------------------
#define LEDGE_SNAP        6
// (19/11) REGLA DEL ARCADE para el salto a la plataforma/escalon (turtle_raise_floor): en el aire,
// el que entra a la cara del escalon con altura >= LEDGE_MOUNT_Z (~8 px) SUBE y apoya arriba (si
// la altura no alcanza al piso de arriba, lo "clava" ahi; si sobra, sigue en el aire y cae encima).
// Con menos altura la cara lo frena como en el suelo. Antes, un salto "a medias" aterrizaba DENTRO
// de la banda y caia de vuelta al piso de abajo (el rebote que reportan los jugadores).
#define LEDGE_MOUNT_Z     8
#define LEDGE_Z_DOWN      3     // px por frame que baja un soldier
#define LEDGE_Z_UP        2     // px por frame que trepa

// (29/09) Durante la pelea con el JEFE el escalon no existe: la franja vuelve
// a ser una sola, como antes del 28/09 (el escalon no
// tiene que afectar la pelea del jefe). Se apaga al arrancar el jefe y vuelve
// a prenderse en cada stageLevelRun.
static bool ledgeOff;
void stageLedgeOff(void) { ledgeOff = TRUE; }   // (03/12)
static inline bool ledgeOn(void) {
    return cur && !ledgeOff && cur->ledgeBot > cur->ledgeTop;
}
static inline bool inLedge(s16 y) {
    return (y > cur->ledgeTop && y < cur->ledgeBot);
}
// (18/10) Pies dentro del tramo del escalon (ver ledgeX0/X1).
static inline bool ledgeAtX(s16 fx) {
    if (cur->ledgeX1 <= cur->ledgeX0) return TRUE;
    return (fx >= cur->ledgeX0 && fx < cur->ledgeX1);
}
// (18/10) Arriba de una plataforma de tramo: lo que se pasa de los costados en
// diagonal (a esta profundidad). 0 = adentro; <0 se paso a la izquierda.
static s16 ledgeTopOut(s16 fx, s16 y) {
    if (cur->ledgeX1 <= cur->ledgeX0 || y > cur->ledgeTop || !ledgeAtX(fx)) return 0;
    s16 d  = (s16)(cur->ledgeTop - y);
    s16 xl = (s16)(cur->ledgeX0 + cur->ledgeInset - d);
    s16 xr = (s16)(cur->ledgeX1 - cur->ledgeInset + d);
    if (fx < xl) return (s16)(fx - xl);
    if (fx >= xr) return (s16)(fx - xr + 1);
    return 0;
}

// Una Y de pies valida en el suelo: la de la banda va al piso mas cercano.
static s16 ledgeSnap(s16 y) {
    if (!ledgeOn() || !inLedge(y)) return y;
    return (y - cur->ledgeTop <= cur->ledgeBot - y) ? cur->ledgeTop : cur->ledgeBot;
}

// (12/11) *fall = "cayendo al piso de abajo": desde que playerFallTo lo manda a 'lb' hasta que
// pisa. En el aire el carril puede subir (apretando ARRIBA) y volver a meterse en la banda: el
// aterrizaje caia otra vez adentro, playerFallTo lo mandaba abajo con otro saltito
// (PLAYER_DROP_HOP_Q) y asi en bucle ("pequenos rebotes" hasta soltar ARRIBA; mismo bug que el
// 2-1). Mientras cae, si el carril quedo por encima de 'lb' dentro del tramo del escalon, se lo
// devuelve a 'lb' (playerFallTo suma la diferencia a la altura: el sprite no salta).
static void ledgePlayer(Player* p, s16 prevX, s16 prevY, bool* wasAir, bool* fall, bool* mount) {
    if (!ledgeOn()) { *fall = FALSE; *mount = FALSE; return; }
    const s16 lt = cur->ledgeTop, lb = cur->ledgeBot;
    // (18/10) Fuera del tramo del escalon (plataforma de la fabrica) la banda
    // es piso comun: solo cuenta con los pies dentro de [ledgeX0, ledgeX1).
    bool at = ledgeAtX((s16)(p->x + FOOT_DX));
    if (!isPlayerJumping(p)) {
        *mount = FALSE;
        if (*wasAir) {                              // aterrizo este frame
            bool wasFall = *fall;
            *fall = FALSE;
            if (at && inLedge(p->y)) {
                if (wasFall) p->y = lb;             // (04/12) venia cayendo del escalon y apreto ARRIBA justo al tocar: se queda abajo
                else if (p->y <= lt + LEDGE_SNAP) p->y = lt;
                else { playerFallTo(p, lb); *fall = TRUE; }
            }
        } else if (at && prevY <= lt && p->y > lt) {    // se paso del borde
            playerFallTo(p, lb);
            *fall = TRUE;
        } else if (at && prevY >= lb && p->y < lb) {    // contra el escalon
            p->y = lb;
        } else if (at && inLedge(p->y)) {
            if (!ledgeAtX((s16)(prevX + FOOT_DX))) p->x = prevX;   // (18/10) contra el costado
            else p->y = ledgeSnap(p->y);                        // red de seguridad
        }
        // (18/10) Arriba, los costados en diagonal son pared.
        s16 out = ledgeTopOut((s16)(p->x + FOOT_DX), p->y);
        if (out) p->x = (s16)(p->x - out);
    } else if (*fall && at && p->y < lb) {
        playerFallTo(p, lb);                        // (12/11) cayendo: el carril no vuelve a subir
    } else {
        // (19/11) En el aire, sin estar cayendo. 'mount' = subiendo a la plataforma: el carril ya
        // entro a la cara del escalon desde abajo con altura suficiente y el salto SIGUE su arco
        // (se ve la animacion entera) hasta que la altura alcanza al piso de arriba o empieza a
        // caer; ahi apoya arriba. De costado (Factory) cuenta el borde mas cercano.
        if (!*mount && at && inLedge(p->y)) {
            bool below;
            // (09/12) ENTRA DE COSTADO: el frame anterior estaba fuera del tramo (en el piso de al lado de la plataforma), asi
            // que nunca estuvo arriba. Antes se decidia por el borde mas cercano: con la profundidad en la mitad de atras de la
            // cara (y < ~115) contaba como "ya arriba que se paso del borde" y lo mandaba al piso de abajo de golpe (se veia
            // como una pared invisible en el lado izquierdo de la plataforma NFP-1 del 7-1 y no se podia subir saltando).
            const bool sideIn = !ledgeAtX((s16)(prevX + FOOT_DX));
            if (sideIn)           below = TRUE;
            else if (prevY >= lb) below = TRUE;
            else if (prevY <= lt) below = FALSE;
            else                  below = ((s16)(p->y - lt) > (s16)(lb - p->y));
            if (!below) {
                playerFallTo(p, lb);                // se paso del borde de arriba: cae abajo
                *fall = TRUE;
            } else if (p->jumpZ >= LEDGE_MOUNT_Z) {
                *mount = TRUE;
            } else if (sideIn) {
                p->x = prevX;                       // (09/12) de costado y muy bajo: la pared lo frena, no lo manda adelante
            } else {
                p->y = lb;                          // muy bajo: la cara lo frena
            }
        }
        if (*mount) {
            if (!at || p->y >= lb) {
                *mount = FALSE;                     // se bajo o salio del tramo: reglas comunes
            } else {
                s16 dy = (p->y > lt) ? (s16)(p->y - lt) : 0;
                s16 nz = (s16)(p->jumpZ - dy);      // altura sobre el piso de arriba
                if (nz > 0 || p->jumpVq > 0) {      // ya llego (o empieza a caer): apoya arriba
                    if (p->y > lt) p->y = lt;
                    if (nz > 0) {
                        p->jumpZ  = nz;
                        p->jumpZq = (s32)nz << PLAYER_JUMP_Q;
                    } else {
                        p->jumpZ  = 0;
                        p->jumpZq = 0;
                        if (p->jumpVq < PLAYER_APEX_BAND_Q) p->jumpVq = PLAYER_APEX_BAND_Q;   // aterriza
                    }
                    *mount = FALSE;
                }
            }
        }
    }
    *wasAir = isPlayerJumping(p);
}

// (19/11) CAIDA POR LOS COSTADOS de la plataforma (Factory). Antes eran pared: el costado en
// diagonal empujaba hacia adentro (ledgeTopOut) y fuera del tramo el recorte (clampWalk) frenaba
// la X porque a esas profundidades el piso de afuera no existe: no se podia bajar caminando ni
// saltando por la esquina. Ahora, parado ARRIBA (prevY <= ledgeTop) y pasando el borde:
//   - por la diagonal (dentro del tramo): cae al piso de abajo del frente (ledgeBot);
//   - saliendo del tramo: cae al piso de afuera, que empieza en stageWalkTopAt de esa columna.
// Se llama ANTES de clampWalk con la posicion pedida; playerFallTo conserva la posicion en
// pantalla (suma la diferencia a la altura), asi se ve caer, tanto caminando como en el aire.
static void ledgeSideDrop(Player* p, s16 prevX, s16 prevY, bool* fall) {
    if (!ledgeOn() || cur->ledgeX1 <= cur->ledgeX0) return;
    if (prevY > cur->ledgeTop || p->y > cur->ledgeTop) return;
    s16 pfx = (s16)(prevX + FOOT_DX), fx = (s16)(p->x + FOOT_DX);
    if (!ledgeAtX(pfx) || ledgeTopOut(pfx, prevY) != 0) return;     // no estaba sobre la plataforma
    s16 target;
    if (!ledgeAtX(fx)) {
        target = stageWalkTopAt(fx);                // el piso de afuera
        if (target <= p->y) return;
    } else if (ledgeTopOut(fx, p->y) != 0) {
        target = cur->ledgeBot;                     // paso la diagonal del frente
    } else {
        return;
    }
    playerFallTo(p, target);
    *fall = TRUE;
}

static s16 eStepZ[MAX_ENEMIES];

// (28/10) SALTO DEL ESCALON. Antes el soldier cruzaba la banda de golpe y su sprite se deslizaba
// (eStepZ) hasta el piso nuevo, caminando. Ahora, si el tipo tiene la fila de salto (enemy.h,
// enemyLedgeJumpAnim), al cruzar baja/sube SALTANDO: cuadro 0 parado, 1 inicio del salto, 2 en el
// aire (el arco sube y baja), 3 aterrizaje. La posicion logica (e->y) cambia de piso en el acto,
// como antes; lo que se anima es el desplazamiento visual eStepZ. Si en medio del salto el soldier
// empieza a atacar, lo golpean, etc. (deja de caminar), el salto se corta y eStepZ decae como antes.
#define LJ_PRE       3      // cuadros parado antes de despegar
#define LJ_START     4      // inicio del salto
#define LJ_AIR      14      // en el aire (hasta tocar el piso nuevo)
#define LJ_LAND      6      // aterrizaje
#define LJ_MOVE_END (LJ_PRE + LJ_START + LJ_AIR)
#define LJ_N        (LJ_MOVE_END + LJ_LAND)
#define LJ_PEAK_DOWN  8     // px extra de arco al bajar (el arte ya trae el vuelo)
#define LJ_PEAK_UP_PAD 8    // al subir: medio escalon + esto
#define LJ_MIN_STEP  12     // escalones mas chicos que esto no se saltan
static u8  ljT[MAX_ENEMIES];     // 0 = sin salto; 1..LJ_N = cuadro del salto
static s16 ljV0[MAX_ENEMIES];    // eStepZ al arrancar
static s16 ljPeak[MAX_ENEMIES];
static s16 ljAnim[MAX_ENEMIES];
static u8  ljUp[MAX_ENEMIES];    // (03/12) 1 = el salto SUBE (step < 0): cuadro de aire de "subiendo"

static inline s16 ljAbs(s16 v) { return (v < 0) ? (s16)-v : v; }

static void ledgeJumpStart(Enemy* e, u16 i, s16 step) {
    if (ljT[i]) return;
    if (e->state != ENEMY_STATE_PATROL && e->state != ENEMY_STATE_CHASE) return;
    s16 a = enemyLedgeJumpAnim(e);
    if (a < 0 || ljAbs(step) < LJ_MIN_STEP) return;
    ljT[i]    = 1;
    ljV0[i]   = eStepZ[i];
    ljPeak[i] = (step > 0) ? LJ_PEAK_DOWN : (s16)(ljAbs(step) / 2 + LJ_PEAK_UP_PAD);
    ljAnim[i] = a;
    ljUp[i]   = (step < 0) ? 1 : 0;
}

// (19/11) tgtY = 'y' del objetivo del soldier (el mismo que persigue la IA).
static void ledgeEnemy(Enemy* e, u16 i, s16 prevY, s16 tgtY) {
    if (!ledgeOn()) return;
    s16 fx = getEnemyCenterX(e);
    if (ledgeAtX(fx) && inLedge(e->y)) {
        s16 to;
        bool cross = TRUE;
        if (prevY <= cur->ledgeTop)      to = cur->ledgeBot;   // baja
        else if (prevY >= cur->ledgeBot) to = cur->ledgeTop;   // sube
        else { to = ledgeSnap(e->y); cross = FALSE; }
        // (19/11) ANTI-TRABA en el borde. Caminando, el soldier solo cambia de piso si su objetivo
        // esta en el OTRO piso (como en el arcade, donde solo hace el salto del escalon cuando el
        // piso del objetivo difiere del suyo). Antes cruzaba la banda por cualquier paso de 'y':
        // con el objetivo en una lane de la banda fuera del tramo (Factory) subia y bajaba cada
        // cuadro y el empuje de los costados lo clavaba en el borde. Si no corresponde cruzar, se
        // queda en su borde y sigue en X.
        bool hold = FALSE;
        if (cross && e->jumpZ == 0 && e->thrown == 0 &&
            (e->state == ENEMY_STATE_PATROL || e->state == ENEMY_STATE_CHASE)) {
            bool tgtTop = (tgtY <= cur->ledgeTop);
            if ((to == cur->ledgeBot && tgtTop) || (to == cur->ledgeTop && !tgtTop)) {
                e->y = (to == cur->ledgeBot) ? cur->ledgeTop : cur->ledgeBot;   // se queda en su borde
                hold = TRUE;
            }
        }
        if (!hold) {
            s16 step = (s16)(to - e->y);
            // Mismo lugar en pantalla: y - z se conserva.
            eStepZ[i] = (s16)(eStepZ[i] + step);
            e->y = to;
            if (cross) {
                if (ljT[i]) ljT[i] = 0;            // cruzo de nuevo en pleno salto: decae a la antigua
                else ledgeJumpStart(e, i, (s16)(to - prevY));
            }
        }
    }
    s16 out = ledgeTopOut(fx, e->y);                // (18/10) costados de arriba
    if (out) e->x = (s16)(e->x - out);
    if (ljT[i]) return;                             // el salto maneja eStepZ (ledgeJumpStep)
    if (eStepZ[i] > 0) eStepZ[i] = (eStepZ[i] > LEDGE_Z_DOWN) ? eStepZ[i] - LEDGE_Z_DOWN : 0;
    else if (eStepZ[i] < 0) eStepZ[i] = (eStepZ[i] < -LEDGE_Z_UP) ? eStepZ[i] + LEDGE_Z_UP : 0;
}

// Un cuadro del salto (despues de ledgeEnemy y de updateEnemyN): fija eStepZ y el cuadro del sprite.
static void ledgeJumpStep(Enemy* e, u16 i) {
    if (!ljT[i]) return;
    if (!e->sprite || (e->state != ENEMY_STATE_PATROL && e->state != ENEMY_STATE_CHASE)) {
        ljT[i] = 0;                                 // dejo de caminar: eStepZ decae por lo comun
        return;
    }
    s16 t = (s16)(ljT[i] - 1);
    s16 z = 0;
    u8  fr;
    if (t < LJ_PRE) {
        z = ljV0[i]; fr = 0;
    } else {
        if (t < LJ_PRE + LJ_START) fr = 1;
        else if (t < LJ_MOVE_END)  fr = 2;
        else                       fr = 3;
        if (t < LJ_MOVE_END) {
            s32 w = LJ_MOVE_END - LJ_PRE;           // ventana del vuelo
            s32 k = t - LJ_PRE;                     // 0..w-1
            // lineal del piso viejo al nuevo + arco parabolico
            z = (s16)(((s32)ljV0[i] * (w - k)) / w + ((s32)ljPeak[i] * 4 * k * (w - k)) / (w * w));
        }
    }
    eStepZ[i] = z;
    // (03/12) La pose (los 3 cuadros del blanco de espada, el cuadro de aire de cada tipo) vive en enemy.c: la
    // comparte la trepada a la cornisa del 2-1 (enemyLedgeJumpPose).
    enemyLedgeJumpPose(e, fr, ljUp[i] != 0);
    if (++ljT[i] > LJ_N) { ljT[i] = 0; eStepZ[i] = 0; }
}

// ---------------------------------------------------------------------------
// Primer plano (BG_A, prioridad alta, sin las filas del HUD)
// ---------------------------------------------------------------------------
static u16 fgVram;
// (04/12) Aca estaba el MODO LIVIANO de 3-4 jugadores (sin primer plano, sin fgTop y sin capa lejana):
// se fue con el multitap.
static s16 fgColRight, fgColLeft;
static u16 fgBuf[32];

// (18/10) Overlay (ver ovW en stage_level.h): tiles propios en ovVram.
static u16 ovVram;
static u16 ovPalNow;                // (23/11) linea de paleta actual del overlay

static u16 extraVram;
u16 stageExtraVram(void) { return extraVram; }

// (18/10) Temblor: +-STAGE_SHAKE_AMP px alternando cada 2 cuadros.
#define STAGE_SHAKE_AMP 3
static u8 shakeT;
static u8 shakeAmp = STAGE_SHAKE_AMP;
void stageShakeAmp(u8 frames, u8 amp) {
    u8 prev = shakeT;
    if (frames > shakeT) shakeT = frames;
    if (!prev || amp > shakeAmp) shakeAmp = amp;
}
void stageShake(u8 frames) { stageShakeAmp(frames, STAGE_SHAKE_AMP); }
static s16 shakeX(void) {
    if (!shakeT) return 0;
    return ((shakeT >> 1) & 1) ? (s16)shakeAmp : -(s16)shakeAmp;
}
// (14/11) Para los niveles con scroll propio (1-1, 1-2, 2-1, 8-1): da el corrimiento
// de ESTE frame y avanza el temblor. Se llama una vez por cuadro, al aplicar el scroll.
s16 stageShakeStep(void) {
    s16 sh = shakeX();
    if (shakeT) shakeT--;
    return sh;
}
void stageShakeClear(void) { shakeT = 0; }

// (09/11) Temblor del TALADRO, el mismo de la capsula del 1-2 (tablas shake_x del arcade,
// ROM 030652): un paso cada 2 frames, ciclo de 8 con +-2 px que suma 0. Mientras esta
// prendido manda sobre stageShake. stageShakeNow() da el corrimiento que va a usar el
// scroll de ESTE frame (levelUpdate corre antes que applyScroll): los sprites pegados al
// fondo (la capsula) se lo suman para temblar junto con el.
static bool drillShakeOn;
static u16  drillShakeT;
static const s8 drillShakeTbl[8] = { 2, 0, 2, 0, 0, 0, 2, 0 };
void stageDrillShake(bool on) { drillShakeOn = on; }
s16 stageShakeNow(void) {
    if (drillShakeOn) return (s16)(drillShakeTbl[(drillShakeT >> 1) & 7] - 1);
    return shakeX();
}

void stageOverlayFrame(const u32* tiles) {
    if (cur && cur->ovW) VDP_loadTileData(tiles, ovVram, (u16)(cur->ovW * cur->ovH), DMA_QUEUE);
}

// (12/11) Overlay en blanco: 5 tiles por vez desde un bloque de ceros en la pila (CPU: se sube ya,
// no hay que dejar el bloque vivo hasta el VBlank como en DMA_QUEUE).
void stageOverlayClear(void) {
    if (!cur || !cur->ovW) return;
    // (24/11) const (ROM, sin RAM): antes 160 bytes de ceros en la pila.
    static const u32 z[8 * 5] = { 0 };
    const u16 n = (u16)(cur->ovW * cur->ovH);
    for (u16 i = 0; i < n; i += 5) {
        u16 c = (u16)(n - i); if (c > 5) c = 5;
        VDP_loadTileData(z, (u16)(ovVram + i), c, CPU);
    }
}

// (23/11) Cambia la linea de paleta del overlay en vivo: las columnas que ya estan dibujadas en el plano se reescriben
// (las demas salen con la paleta nueva cuando fgDrawCol las dibuje).
void stageOverlaySetPal(u16 pal) {
    ovPalNow = pal;
    if (!cur || !cur->ovW) return;
    for (s16 c = cur->ovCol; c < (s16)(cur->ovCol + cur->ovW); c++) {
        if (c < fgColLeft || c > fgColRight) continue;
        for (u16 r = cur->ovRow; r < (u16)(cur->ovRow + cur->ovH); r++) {
            u16 v = (u16)(TILE_ATTR(pal, FALSE, FALSE, FALSE)
                          | (ovVram + (r - cur->ovRow) * cur->ovW + (u16)(c - cur->ovCol)));
            VDP_setTileMapXY(BG_A, v, (u16)(c & 63), r);
        }
    }
}

static void fgDrawCol(s16 col) {
    // (18/10) Sin primer plano (o en modo liviano) solo se dibuja el overlay.
    const TileMap* tm = cur->fg ? cur->fg->tilemap : NULL;
    // Con camara vertical el HUD va en WINDOW: se dibujan TODAS las filas.
    const u16 r0 = camYOn() ? 0 : STAGE_HUD_ROWS;
    const u16 r1 = camYOn() ? 32 : STAGE_ROWS;
    const bool ov = cur->ovW && col >= cur->ovCol && col < (s16)(cur->ovCol + cur->ovW);
    // (26/11) Sin multiplicaciones de 32 bits por fila (en el 68000 cada (u32)r * w era una llamada a
    // __mulsi3, ~28 por columna nueva): un puntero que baja de a una fila del mapa (paso en bytes) y el
    // indice del overlay que suma ovW. Mismo resultado que antes, celda por celda.
    const u16* pp = NULL;                    // celda (col, r) del primer plano; solo si hay datos en esa columna
    s16 stepB = 0;
    u16 rEnd = r0;                           // las filas r0 <= r < rEnd tienen primer plano
    if (tm && col >= 0 && col < (s16)tm->w && r0 < tm->h) {
        stepB = (s16)(tm->w << 1);
        pp    = tm->tilemap + (u32)r0 * tm->w + (u16)col;
        rEnd  = (tm->h < r1) ? tm->h : r1;
    }
    const u16 fgAttr = (u16)(TILE_ATTR(PAL0, TRUE, FALSE, FALSE) + fgVram);
    const u16 ovAttr = (u16)TILE_ATTR(ovPalNow, FALSE, FALSE, FALSE);
    const u16 ovR0 = cur->ovRow, ovR1 = (u16)(cur->ovRow + cur->ovH);
    u16 ovIdx = 0;
    if (ov) {
        ovIdx = (u16)(ovVram + (u16)(col - cur->ovCol));
        if (r0 > ovR0) ovIdx = (u16)(ovIdx + (u16)((r0 - ovR0) * cur->ovW));   // el overlay empieza arriba del HUD
    }
    u16* d = fgBuf;
    for (u16 r = r0; r < r1; r++) {
        u16 v = 0;
        if (ov && r >= ovR0 && r < ovR1) {
            v = (u16)(ovAttr | ovIdx);       // (23/11) ovPal
            ovIdx = (u16)(ovIdx + cur->ovW);
        } else if (r < rEnd) {
            u16 e   = *pp;
            u16 idx = e & TILE_INDEX_MASK;
            if (idx)   // tile 0 = vacio (rescomp lo deja primero)
                v = (u16)((e & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK)) | (u16)(fgAttr + idx));
        }
        if (pp) pp = (const u16*)((const u8*)pp + stepB);
        *d++ = v;
    }
    VDP_setTileMapDataRect(BG_A, fgBuf, (u16)(col & 63), r0, 1, (u16)(r1 - r0), 1, CPU);
}

static void fgUpdate(s16 camX) {
    if (!cur->fg && !cur->ovW) return;
    s16 wantL = (s16)(camX >> 3);
    s16 wantR = (s16)(wantL + SBG_WIN_COLS - 1);
    while (fgColRight < wantR) fgDrawCol(++fgColRight);
    while (fgColLeft > wantL)  fgDrawCol(--fgColLeft);
    if (fgColLeft < wantL) fgColLeft = wantL;
    if (fgColRight > wantR) fgColRight = wantR;
}

// (21/10) Relleno de BG_A (aPat): el plano entero, una sola vez.
static void aPatFill(void) {
    const u16 attr = TILE_ATTR(PAL0, cur->aPatHigh, FALSE, FALSE);
    for (u16 r = 0; r < 32; r++) {
        u16 row[64];
        const u8* pr = cur->aPat + (u32)(r % cur->aPatH) * cur->aPatW;
        for (u16 c = 0; c < 64; c++) {
            u8 k = pr[c % cur->aPatW];
            row[c] = k ? (u16)(attr | (extraVram + k - 1)) : 0;
        }
        VDP_setTileMapDataRect(BG_A, row, 0, r, 64, 1, 64, CPU);
    }
}

// Tramos del primer plano en la franja del HUD (filas 0-3), como sprites de
// 8x32 que scrollean con la camara. Fuera de pantalla se ocultan (una X muy
// negativa da la vuelta en la VDP).
#define STAGE_FGTOP_MAX 16
static Sprite* fgTopSpr[STAGE_FGTOP_MAX];
static s16 fgTopKeyX, fgTopKeyY;
static bool fgTopKeyOk;
static u16 fgTopVis;                       // bit i = el tramo i esta VISIBLE ahora

// Tiles por frame de fgTop (todos los frames miden lo mismo).
static u16 fgTopTilesPerFrame(void) {
    return (u16)((cur->fgTop->w >> 3) * (cur->fgTop->h >> 3));
}
// VRAM de planos que piden los frames compartidos de fgTop (0 si no hay).
static u16 fgTopSharedTiles(const StageLevel* L) {
    if (!L->fgTop || !L->fgTopF) return 0;
    return (u16)(L->fgTopFrames * ((L->fgTop->w >> 3) * (L->fgTop->h >> 3)));
}

static void fgTopInit(u16 sharedVram) {
    for (u16 i = 0; i < STAGE_FGTOP_MAX; i++) fgTopSpr[i] = NULL;
    fgTopKeyOk = FALSE; fgTopVis = 0;      // (09/12) cache de fgTopUpdate
    if (!cur->fgTop) return;
    const u16 tpf = fgTopTilesPerFrame();
    if (cur->fgTopF) {
        // Cada frame DISTINTO se carga una sola vez; los sprites apuntan ahi.
        const Animation* an = cur->fgTop->animations[0];
        for (u16 f = 0; f < cur->fgTopFrames && f < an->numFrame; f++)
            VDP_loadTileSet(an->frames[f]->tileset, (u16)(sharedVram + f * tpf), DMA);
    }
    for (u16 i = 0; i < cur->fgTopN && i < STAGE_FGTOP_MAX; i++) {
        // Prioridad BAJA: el texto del HUD (prioridad alta) queda encima.
        Sprite* s;
        if (cur->fgTopF) {
            u16 f = cur->fgTopF[i];
            s = SPR_addSpriteEx(cur->fgTop, 0, 0,
                                TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                               (u16)(sharedVram + f * tpf)),
                                SPR_FLAG_AUTO_VISIBILITY);
            if (!s) continue;
            SPR_setAutoAnimation(s, FALSE);
            SPR_setAnimAndFrame(s, 0, (s16)f);
        } else {
            s = SPR_addSprite(cur->fgTop, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!s) continue;
            SPR_setAutoAnimation(s, FALSE);
            SPR_setAnimAndFrame(s, 0, (s16)i);
        }
        SPR_setDepth(s, SPR_MIN_DEPTH + 1);
        SPR_setVisibility(s, HIDDEN);
        fgTopSpr[i] = s;
    }
    hudFramesToFront();
}

// (09/12) Ralentizaciones: este barrido corria CADA cuadro llamando a SPR_setVisibility (y SPR_setPosition) de hasta 16 tramos
// aunque nada cambiara (medido en la fabrica 2P: ~2% del cuadro). Ahora: si ni la camara ni la camara vertical se movieron
// desde el cuadro anterior no se toca ningun sprite, y SPR_setVisibility solo se llama cuando el tramo cambia de visible a oculto.
// fgTopInit() deja la cache vacia (fgTopKey/fgTopVis).
static void fgTopUpdate(s16 camX) {
    const s16 vy = camYOn() ? (s16)(cur->camYMin - stageCamY) : 0;
    if (fgTopKeyOk && camX == fgTopKeyX && vy == fgTopKeyY) return;
    fgTopKeyOk = TRUE; fgTopKeyX = camX; fgTopKeyY = vy;
    for (u16 i = 0; i < STAGE_FGTOP_MAX; i++) {
        Sprite* s = fgTopSpr[i];
        if (!s) continue;
        s16 sx = (s16)(cur->fgTopX[i] - camX);
        bool vis = (sx > -8) && (sx < SCREEN_W);
        const bool was = (bool)((fgTopVis >> i) & 1);
        if (vis != was) {
            SPR_setVisibility(s, vis ? VISIBLE : HIDDEN);
            if (vis) fgTopVis |= (u16)(1u << i); else fgTopVis &= (u16)~(1u << i);
        }
        // Con camara vertical el frame arranca en la fila 0 de la imagen.
        if (vis) SPR_setPosition(s, sx, vy);
    }
}

// Capa lejana (BG_B, PAL3, baja prioridad): entera en VRAM, filas 4-27 del
// plano (0-3 son del HUD), envuelve cada farW columnas.
static void farDraw(u16 vram) {
    const TileMap* tm = cur->far->tilemap;
    for (u16 r = STAGE_HUD_ROWS; r < STAGE_ROWS; r++) {
        u16 sr = (u16)(r + cur->farRowShift);
        for (u16 c = 0; c < 64; c++) {
            u16 v = 0;
            if (sr < tm->h) {
                u16 e = tm->tilemap[(u32)sr * tm->w + (c % tm->w)];
                v = (u16)((e & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                          | TILE_ATTR(cur->farPal0 ? PAL0 : PAL3, FALSE, FALSE, FALSE)
                          | (vram + (e & TILE_INDEX_MASK)));
            }
            fgBuf[c & 31] = v;
            if ((c & 31) == 31)
                VDP_setTileMapDataRect(BG_B, fgBuf, (u16)(c - 31), r, 32, 1, 32, CPU);
        }
    }
}

// ---------------------------------------------------------------------------
// (22/10) Bandas de parallax en BG_B (ver StageBands en stage_level.h)
// ---------------------------------------------------------------------------
static u16 bandVram;
static s16 bandL[STAGE_MAX_BANDS], bandR[STAGE_MAX_BANDS];
static s16 bandRowScr[STAGE_ROWS];      // scroll de BG_B por fila (sin el temblor)
static u16 bandBuf[32];

// (22/10) Cache de tiles de las bandas (StageBands.slots > 0).
#define BAND_NONE          0xFFFF
#define BAND_MAX_TILES     512
#define BAND_MAX_SLOTS     320
#define BAND_QUEUE_NEED     24          // lugar en la cola de DMA para una columna
static u16  bandTileSlot[BAND_MAX_TILES];
static u16  bandSlotRef[BAND_MAX_SLOTS];
static u16  bandFree[BAND_MAX_SLOTS];
static u16  bandFreeTop;
static bool bandCache;
static bool bandNow;                    // arranque: todo inmediato (pantalla en negro)

static u16 bandAcquire(u16 idx) {
    if (idx >= BAND_MAX_TILES) return BAND_NONE;
    u16 s = bandTileSlot[idx];
    if (s != BAND_NONE) { bandSlotRef[s]++; return s; }
    if (!bandFreeTop) return BAND_NONE;             // sin lugar: celda vacia
    s = bandFree[--bandFreeTop];
    bandTileSlot[idx] = s;
    bandSlotRef[s] = 1;
    VDP_loadTileData(cur->bands->tiles + (u32)idx * 8, (u16)(bandVram + s), 1,
                     bandNow ? DMA : DMA_QUEUE);
    return s;
}

static void bandRelease(u16 idx) {
    if (idx >= BAND_MAX_TILES) return;
    u16 s = bandTileSlot[idx];
    if (s == BAND_NONE) return;
    if (--bandSlotRef[s] == 0) {
        bandTileSlot[idx] = BAND_NONE;
        bandFree[bandFreeTop++] = s;
    }
}

static s16 bandX(const StageBand* b, s16 camX) {
    return (s16)(((s32)camX * b->num) / b->den);
}

static void bandDrawCol(const StageBand* b, s16 col) {
    u16 c = (u16)((col < 0) ? 0 : col) % b->w;
    const u16* m = b->map + c;
    for (u16 r = 0; r < b->rows; r++) {
        u16 e   = *m;
        u16 idx = (u16)(e & SBG_RAW_INDEX_MASK);
        u16 v   = 0;
        if (idx) {
            u16 t = bandCache ? bandAcquire(idx) : idx;
            if (t != BAND_NONE)
                v = (u16)(((e >> SBG_RAW_FLIP_SHIFT) & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                          | TILE_ATTR(PAL0, FALSE, FALSE, FALSE) | (bandVram + t));
        }
        bandBuf[r] = v;
        m += b->w;
    }
    VDP_setTileMapDataRect(BG_B, bandBuf, (u16)(col & 63), b->row0, 1, b->rows, 1,
                           bandNow ? CPU : DMA_QUEUE_COPY);
}

// Suelta los tiles de una columna que salio (solo con cache).
static void bandDropCol(const StageBand* b, s16 col) {
    if (!bandCache) return;
    u16 c = (u16)((col < 0) ? 0 : col) % b->w;
    const u16* m = b->map + c;
    for (u16 r = 0; r < b->rows; r++) {
        u16 idx = (u16)(*m & SBG_RAW_INDEX_MASK);
        if (idx) bandRelease(idx);
        m += b->w;
    }
}

static bool bandQueueOk(void) {
    return bandNow || (DMA_getQueueSize() + BAND_QUEUE_NEED < DMA_getMaxQueueSize());
}

// Trae las columnas que entraron en cada banda (y suelta las que salieron) y
// arma el scroll por fila. Si la cola de DMA esta llena, la columna nueva
// espera al cuadro siguiente (entra por el borde, fuera de pantalla).
// (10/12) Ralentizaciones: con la camara quieta (las peleas) la banda no cambia: si su X es la del cuadro anterior y sus columnas
// estan todas dibujadas, no se toca nada (bandRowScr de esa banda ya tiene ese valor). Las filas fuera de las bandas quedan en 0
// desde bandsInit (antes se ponian en 0 todas las filas en cada cuadro). Mismo resultado.
static s16 bandLastX[STAGE_MAX_BANDS];
static void bandsUpdate(s16 camX) {
    const StageBands* bs = cur->bands;
    for (u16 k = 0; k < bs->n && k < STAGE_MAX_BANDS; k++) {
        const StageBand* b = &bs->band[k];
        s16 x = bandX(b, camX);
        s16 wantL = (s16)(x >> 3);
        s16 wantR = (s16)(wantL + SBG_WIN_COLS - 1);
        if (x == bandLastX[k] && bandL[k] == wantL && bandR[k] == wantR) continue;
        bandLastX[k] = x;
        // primero se sueltan las que salieron (liberan lugar en el cache)
        while (bandL[k] < wantL && bandL[k] <= bandR[k]) bandDropCol(b, bandL[k]++);
        while (bandR[k] > wantR && bandR[k] >= bandL[k]) bandDropCol(b, bandR[k]--);
        if (bandL[k] > bandR[k]) { bandL[k] = wantL; bandR[k] = (s16)(wantL - 1); }
        while (bandR[k] < wantR && bandQueueOk()) bandDrawCol(b, ++bandR[k]);
        while (bandL[k] > wantL && bandQueueOk()) bandDrawCol(b, --bandL[k]);
        {
            const u16 r1 = (u16)(b->row0 + b->rows);
            const s16 v  = (s16)-x;
            for (u16 r = b->row0; r < r1 && r < STAGE_ROWS; r++) bandRowScr[r] = v;
        }
    }
}

static void bandsInit(s16 camX) {
    const StageBands* bs = cur->bands;
    bandCache = (bs->slots != 0);
    bandNow   = TRUE;
    if (bandCache) {
        u16 n = (bs->slots > BAND_MAX_SLOTS) ? BAND_MAX_SLOTS : bs->slots;
        for (u16 i = 0; i < BAND_MAX_TILES; i++) bandTileSlot[i] = BAND_NONE;
        for (u16 i = 0; i < n; i++) { bandFree[i] = (u16)(n - 1 - i); bandSlotRef[i] = 0; }
        bandFreeTop = n;
    } else {
        VDP_loadTileData(bs->tiles, bandVram, bs->nTiles, DMA);
    }
    for (u16 k = 0; k < STAGE_MAX_BANDS; k++) {
        s16 l = (k < bs->n) ? (s16)(bandX(&bs->band[k], camX) >> 3) : 0;
        bandL[k] = l;
        bandR[k] = (s16)(l - 1);
        bandLastX[k] = 0x7FFF;                         // (10/12) fuerza el primer bandsUpdate
    }
    for (u16 r = 0; r < STAGE_ROWS; r++) bandRowScr[r] = 0;   // (10/12) filas sin banda: 0 (antes en cada bandsUpdate)
    bandsUpdate(camX);
    bandNow = FALSE;
}

// Scroll por fila de tile. static: van por DMA_QUEUE.
static s16 scrA[STAGE_ROWS], scrB[STAGE_ROWS];

// (09/11) Con el fondo corriendo solo la capa lejana avanza por diferencias: (u16)camX / dv
// saltaba cuando el scroll u16 daba la vuelta (65536 no es multiplo de 3).
static u16 farAccX, farRem, farLast;

// (02/12) Oleaje del agua: seno de +-2 px en 32 pasos (ver StageLevel.waveAmp).
static const s8 waveTab[32] = {
     0,  0,  1,  1,  1,  2,  2,  2,  2,  2,  1,  1,  1,  0,  0,  0,
     0,  0, -1, -1, -1, -2, -2, -2, -2, -2, -1, -1, -1,  0,  0,  0 };
static u16 waveT;

// (10/12) Ralentizaciones: waveTab ya multiplicada por la amplitud del nivel (w * amp / 2, la MISMA cuenta que se hacia en
// cada fila de agua de cada cuadro, con una multiplicacion por fila). Se arma una vez por amplitud.
static s16 waveTabS[32];
static u8  waveTabAmp;        // amplitud con la que esta armada (0 = todavia no)

// Suma el oleaje a scrB en las filas [r0, r1) (r1 recortado a STAGE_ROWS). Filas pares a un lado, impares al otro; las
// parejas desfasadas para que no se vea una rejilla.
static void waveAddRows(s16 r0, s16 r1, u8 amp) {
    if (amp != waveTabAmp) {
        for (u16 i = 0; i < 32; i++) waveTabS[i] = (s16)((s16)waveTab[i] * (s16)amp / 2);
        waveTabAmp = amp;
    }
    if (r1 > STAGE_ROWS) r1 = STAGE_ROWS;
    const u16 t = (u16)(waveT >> 1);
    for (s16 r = r0; r < r1; r++) {
        s16 w = waveTabS[(u16)((t + (u16)(((u16)r >> 1) * 3)) & 31)];
        scrB[r] = (s16)(scrB[r] + ((r & 1) ? w : (s16)-w));
    }
}

static s16 scrKX, scrKFar, scrKSh, scrKAOff;     // (09/12) ver applyScroll
static u8  scrKCy, scrSame = 0xFF, scrAge;
static void applyScroll(s16 camX, TransferMethod tm) {
    s16 farX = 0;
    if (cur->far) {
        u16 dv = cur->farDiv ? cur->farDiv : 1;
        if (cur->autoScrollQ) {
            u16 dx = (u16)((u16)camX - farLast);
            farLast = (u16)camX;
            farRem  = (u16)(farRem + dx);
            farAccX = (u16)(farAccX + farRem / dv);
            farRem  = (u16)(farRem % dv);
            farX = (s16)-(s16)farAccX;
        } else farX = (s16)-(camX / (s16)dv);
    }
    // (02/12) Oleaje: primera fila de PANTALLA que ya es agua (la imagen se ve corrida vs = stageCamY - camYMin;
    // se toleran 4 px de la orilla). Sin oleaje: waveR0 fuera de pantalla.
    // (07/12) Tambien con bandas (el rio del 3-1): waveRows limita las filas que ondulan.
    s16 waveR0 = STAGE_ROWS, waveR1 = STAGE_ROWS;
    if (cur->waveAmp && !cur->far) {
        waveT++;
        s16 vsw = (s16)(stageCamY - cur->camYMin);
        s16 r0 = (s16)((cur->waveBgY - 4 - vsw + 7) >> 3);
        waveR0 = (r0 < STAGE_HUD_ROWS) ? STAGE_HUD_ROWS : r0;
        if (cur->waveRows) waveR1 = (s16)(waveR0 + cur->waveRows);
    }
    s16 sh = stageShakeNow();
    if (drillShakeOn) drillShakeT++;
    if (shakeT) shakeT--;
    // (09/12) Ralentizaciones: si el scroll es el mismo que el del cuadro anterior (camara quieta en una pelea, sin temblor
    // ni oleaje ni bandas) no se rearman las 2 tablas ni se vuelven a encolar los 2 DMA de 28 palabras. Para no depender de
    // que el DMA encolado del cuadro anterior no se haya perdido (cola llena) se reenvia 3 cuadros seguidos tras el ultimo
    // cambio, y despues 1 de cada 32. scrSame = 0xFF: nada enviado todavia (la tabla puede ser de otra escena).
    {
        const u8 cy = (u8)camYOn();
        const bool same = (scrSame != 0xFF) && !cur->bands && waveR0 >= STAGE_ROWS &&
                          camX == scrKX && farX == scrKFar && sh == scrKSh && stageAOffX == scrKAOff && cy == scrKCy;
        if (same) {
            if (scrSame >= 3) { if (++scrAge & 31) return; }
            else scrSame++;
        } else {
            scrKX = camX; scrKFar = farX; scrKSh = sh; scrKAOff = stageAOffX; scrKCy = cy;
            scrSame = 0; scrAge = 0;
        }
    }
    if (cur->bands) {
        // (09/12) Camino rapido de los niveles con bandas: mismas cuentas que el bucle de abajo, con punteros y sin preguntar por
        // cada fila que modo es. (El HUD, filas 0..STAGE_HUD_ROWS-1, no tiembla.)
        // (10/12) Ralentizaciones: desde el 07/12 la nieve tiene el oleaje del rio y ya no entraba aca (iba por el bucle de abajo,
        // fila por fila, preguntando el modo y con una multiplicacion por fila de agua). Ahora el oleaje se suma despues, solo en
        // sus filas [waveR0, waveR1), con la misma cuenta que el bucle de abajo. Mismo resultado.
        const s16 a0 = (s16)-camX;
        const s16 a1 = (s16)(a0 + sh);
        s16* pa = scrA; s16* pb = scrB; const s16* pr = bandRowScr;
        for (u16 r = STAGE_HUD_ROWS; r; r--) { *pa++ = a0; *pb++ = *pr++; }
        for (u16 r = (u16)(STAGE_ROWS - STAGE_HUD_ROWS); r; r--) { *pa++ = a1; *pb++ = (s16)(*pr++ + sh); }
        if (waveR0 < STAGE_ROWS) waveAddRows(waveR0, waveR1, cur->waveAmp);
    } else if (!cur->far) {
        // (10/12) Ralentizaciones: camino rapido del fondo normal (la cloaca del 2-2, que con el oleaje rearma las tablas
        // TODOS los cuadros): las mismas cuentas que el bucle de abajo, sin preguntar el modo ni el oleaje fila por fila.
        const s16 a0 = (s16)-camX;
        const s16 a1 = (s16)(a0 + sh);
        const s16 aHud  = camYOn() ? (s16)(a0 + stageAOffX) : 0;    // el HUD no tiembla
        const s16 aRest = (s16)(a1 + stageAOffX);
        s16* pa = scrA; s16* pb = scrB;
        for (u16 r = STAGE_HUD_ROWS; r; r--) { *pa++ = aHud; *pb++ = a0; }
        for (u16 r = (u16)(STAGE_ROWS - STAGE_HUD_ROWS); r; r--) { *pa++ = aRest; *pb++ = a1; }
        if (waveR0 < STAGE_ROWS) waveAddRows(waveR0, waveR1, cur->waveAmp);
    } else
    for (u16 r = 0; r < STAGE_ROWS; r++) {
        s16 rs = (r < STAGE_HUD_ROWS) ? 0 : sh;     // el HUD no tiembla
        if (cur->bands) {
            // (22/10) Parallax: el frente con la camara, BG_B por banda. El HUD
            // va en WINDOW (tapa las filas 0-3 de BG_A).
            scrA[r] = (s16)(-camX + rs);
            scrB[r] = (s16)(bandRowScr[r] + rs);
            if ((s16)r >= waveR0 && (s16)r < waveR1) {      // (07/12) oleaje del rio (ver arriba)
                s16 w = waveTab[(u16)(((waveT >> 1) + (u16)((r >> 1) * 3)) & 31)];
                w = (s16)(w * cur->waveAmp / 2);
                scrB[r] = (s16)(scrB[r] + ((r & 1) ? w : (s16)-w));
            }
        } else if (cur->far) {
            scrA[r] = (s16)(-camX + rs);
            scrB[r] = (r < STAGE_HUD_ROWS) ? 0 : (s16)(farX + rs);
        } else {
            scrB[r] = (s16)(-camX + rs);
            if ((s16)r >= waveR0 && (s16)r < waveR1) {
                // filas pares a un lado, impares al otro; las parejas desfasadas para que no se vea una rejilla
                s16 w = waveTab[(u16)(((waveT >> 1) + (u16)((r >> 1) * 3)) & 31)];
                w = (s16)(w * cur->waveAmp / 2);
                scrB[r] = (s16)(scrB[r] + ((r & 1) ? w : (s16)-w));
            }
            scrA[r] = (r < STAGE_HUD_ROWS && !camYOn()) ? 0 : (s16)(-camX + rs + stageAOffX);
        }
    }
    VDP_setHorizontalScrollTile(BG_A, 0, scrA, STAGE_ROWS, tm);
    VDP_setHorizontalScrollTile(BG_B, 0, scrB, STAGE_ROWS, tm);
}

// ---------------------------------------------------------------------------
// Spawn de un soldier de oleada: entra por el borde de la camara, por la
// izquierda con la voltereta y por la derecha con la patada (spawns del 1-1).
// ---------------------------------------------------------------------------
// (12/10) SALPICON del agua (sewer): efecto suelto, 4 frames.
#define STAGE_SPLASH_MAX     2
#define STAGE_SPLASH_TICKS   5
#define STAGE_SPLASH_FRAMES  4
#define STAGE_SPLASH_W      64
#define STAGE_SPLASH_H      48
// El que sale del agua: patada de entrada saltando para arriba desde la
// lane del canal (el arco lo hace el SPAWNING de la patada, ver enemy.c).
#define STAGE_WATER_V0_Q   (-1024)  // 4 px/f hacia arriba (gravedad 0,25: apice ~32 px)
static struct { Sprite* spr; s16 x, y; u8 fr, tick; } splash[STAGE_SPLASH_MAX];

static void splashInit(void) {
    for (u16 i = 0; i < STAGE_SPLASH_MAX; i++) splash[i].spr = NULL;
}
static void splashRelease(void) {
    for (u16 i = 0; i < STAGE_SPLASH_MAX; i++)
        if (splash[i].spr) { SPR_releaseSprite(splash[i].spr); splash[i].spr = NULL; }
}
static void splashAt(s16 x, s16 y) {
    for (u16 i = 0; i < STAGE_SPLASH_MAX; i++) {
        if (splash[i].spr) continue;
        Sprite* s = SPR_addSprite(&water_splash, -80, -80, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!s) return;                        // sin VRAM: sale igual, sin salpicon
        // Los colores del agua estan en la paleta del blanco (PAL3, que hasta
        // el jefe es de los blancos; con capa lejana no hay agua).
        if (!cur->far) PAL_setPalette(PAL3, foot_soldier_white_mega.palette->data, DMA_QUEUE);
        SPR_setAutoAnimation(s, FALSE);
        SPR_setFrame(s, 0);
        splash[i].spr = s; splash[i].x = x; splash[i].y = y;
        splash[i].fr = 0; splash[i].tick = 0;
        return;
    }
}
static void splashUpdate(s16 camX) {
    for (u16 i = 0; i < STAGE_SPLASH_MAX; i++) {
        if (!splash[i].spr) continue;
        if (++splash[i].tick >= STAGE_SPLASH_TICKS) {
            splash[i].tick = 0;
            if (++splash[i].fr >= STAGE_SPLASH_FRAMES) {
                SPR_releaseSprite(splash[i].spr); splash[i].spr = NULL; continue;
            }
            SPR_setFrame(splash[i].spr, splash[i].fr);
        }
        SPR_setPosition(splash[i].spr, (s16)(splash[i].x - camX - STAGE_SPLASH_W / 2),
                        (s16)(splash[i].y - STAGE_SPLASH_H + 6 - stageCamY));
        SPR_setDepth(splash[i].spr, (s16)(-(splash[i].y) - 2));
    }
}

static void spawnWaveEnemy(Enemy* e, u8 type, s8 side, s16 camX, s16 atX) {
    s16 w  = enemySpriteW(type);
    if (side == STAGE_IN_WATER) {
        // (12/10) Sale del AGUA como en el arcade: salpicon y un salto para
        // arriba (la patada de entrada) hasta caer en el canal.
        s16 y  = ledgeSnap((s16)(cur->walkYMax - 6));
        s8  d  = (atX < camX + SCREEN_W / 2) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        if (type == ENEMY_TYPE_FOOT_SOLDIER) {
            // (02/12) Sale del agua con el cuadro JUMP_UP (en el arcade no patea); sin la fila, la patada de siempre.
            initEnemyWaterJumpSpawn(e, (s16)(atX - w / 2), y, d, pl, type);
            e->jumpZq  = 1 << 8;
            e->jumpZ   = 1;
            e->jumpVel = STAGE_WATER_V0_Q;
        } else {
            initEnemyWalkInSpawn(e, (s16)(atX - w / 2), y, d, pl, type);
        }
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        // (13/10) El salpicon DESPUES del soldier: antes se pedia primero y
        // podia quedarse con la VRAM que sprVramFits habia visto libre para
        // el soldier -> el soldier quedaba sin sprite y la oleada trabada.
        if (e->sprite) {
            splashAt(atX, y);
            // (27/11) El chorro de agua (hydrant_water) al salir del agua. CH2 prio 10, como en el
            // hidrante de 2-1: las voces (15) y las explosiones (12) lo cortan; si CH2 esta
            // ocupado por algo mas fuerte, prueba por CH3 (donde un golpe lo corta).
            if (!XGM2_playPCMEx(hydrant_water_sfx, sizeof(hydrant_water_sfx), SOUND_PCM_CH2, 10, TRUE, FALSE))
                XGM2_playPCMEx(hydrant_water_sfx, sizeof(hydrant_water_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
        }
        return;
    }
    if (side == STAGE_JUMP_IN || side == STAGE_IN_PLACE) {
        // (12/10) Desde un actor del nivel (ver stage_level.h).
        s16 y  = ledgeSnap(stageSpawnY);
        s8  d  = (atX < camX + SCREEN_W / 2) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        if (side == STAGE_JUMP_IN) {
            // (22/11d) Los que bajan del auto de la autopista saltan con la animacion del salto del escalon (todos los
            // tipos): agachado, en el aire con arco hacia el centro de la pantalla y aterrizaje.
            initEnemyCarJumpSpawn(e, (s16)(atX - w / 2), y, STAGE_CAR_JUMP_Z, d, pl, type,
                                  (s16)(d * STAGE_CAR_JUMP_VX_Q), STAGE_CAR_JUMP_V0_Q);
        } else {
            initEnemyWalkInSpawn(e, (s16)(atX - w / 2), y, d, pl, type);
        }
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        return;
    }
    if (side == STAGE_FROM_TRUCK) {
        // (31/10) De la caja de la camioneta TCRI (garage): ver stage_level.h.
        s16 y  = ledgeSnap(stageSpawnY);
        s8  d  = (atX < camX + SCREEN_W / 2) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        initEnemyTruckSpawn(e, (s16)(atX - w / 2), y, STAGE_TRUCK_DROP_Z, d, pl, type);
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        return;
    }
    if (side == STAGE_FROM_TRUCK_JUMP) {
        // (18/11) De la caja de la camioneta TCRI, saltando: ver stage_level.h.
        s16 y  = ledgeSnap(stageSpawnY);
        s8  d  = (atX < camX + SCREEN_W / 2) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        initEnemyVanJumpSpawn(e, (s16)(atX - w / 2), y, STAGE_TRUCK_DROP_Z, d, pl, type, stageTruckVxQ);
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        return;
    }
    if (side == STAGE_PIPE_L || side == STAGE_PIPE_R) {
        // (02/12) Colgado de las tuberias del primer plano (sewer): ver stage_level.h.
        s8  d  = (side == STAGE_PIPE_L) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        s16 y  = ledgeSnap((s16)(STAGE_PIPE_LANE_MIN + (s16)(random() % STAGE_PIPE_LANE_SPAN)));
        s16 startC = (d > 0) ? (s16)(camX - 24) : (s16)(camX + SCREEN_W + 24);
        if (type == ENEMY_TYPE_FOOT_SOLDIER) {
            s16 tgt = atX ? atX : (s16)(camX + SCREEN_W / 2 - d * 32);
            initEnemyPipeHangSpawn(e, (s16)(startC - w / 2), y, d, pl, type, (s16)(y - STAGE_PIPE_Z_OFF), tgt);
        } else {
            initEnemyWalkInSpawn(e, (s16)(startC - w / 2), y, d, pl, type);
        }
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        return;
    }
    if (side == STAGE_FROM_BACK_DOWN) {
        // (18/11b) Sale de atras (fondo del piso) y baja derecho hasta una lane comun (ver stage_level.h).
        s16 y    = ledgeSnap((s16)(stageWalkTopAt(atX) + 4));
        s16 lane = ledgeSnap((s16)(cur->walkYMin + (s16)(((s32)(cur->walkYMax - cur->walkYMin) * STAGE_BACKDOWN_LANE_PCT) / 100)));
        if (lane < y) lane = y;
        s8  d  = (atX < camX + SCREEN_W / 2) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        initEnemyWalkDownSpawn(e, (s16)(atX - w / 2), y, lane, d, pl, type);
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        return;
    }
    if (side == STAGE_FROM_BACK) {
        // (12/10) Desde el FONDO del piso (garage): el morado baja de un salto
        // (como del agua, sin salpicon); los demas salen caminando hacia el
        // centro de la pantalla.
        s16 y  = ledgeSnap((s16)(stageWalkTopAt(atX) + 4));
        s8  d  = (atX < camX + SCREEN_W / 2) ? 1 : -1;
        u8  pl = (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        if (type == ENEMY_TYPE_FOOT_SOLDIER) {
            initEnemyKickSpawn(e, (s16)(atX - w / 2), y, d, pl, type);
            e->jumpZq  = 1 << 8;
            e->jumpZ   = 1;
            e->jumpVel = STAGE_WATER_V0_Q;
        } else {
            initEnemyWalkInSpawn(e, (s16)(atX - w / 2), y, d, pl, type);
        }
        setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
        return;
    }
    s16 x  = (side < 0) ? (s16)(camX - w) : (s16)(camX + SCREEN_W);
    s16 fx = (s16)((side < 0) ? camX + 24 : camX + SCREEN_W - 24);
    s16 top = stageWalkTopAt(fx);
    s16 span = (s16)(cur->walkYMax - 8 - (top + 8));
    s16 y = (s16)(top + 8 + ((span > 0) ? (s16)(random() % (u16)span) : 0));
    y = ledgeSnap(y);
    // (29/09) Solo el MORADO tiene voltereta y patada de entrada. El naranja
    // no tiene la anim 15: con la voltereta aparecia de golpe o con pixeles
    // basura. El naranja, el blanco y los de arma (06/10) entran CAMINANDO.
    if (type != ENEMY_TYPE_FOOT_SOLDIER) {
        initEnemyWalkInSpawn(e, x, y, (s8)((side < 0) ? 1 : -1),
                             (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2, type);
    }
    else if (side < 0) initEnemySomersaultSpawn(e, x, y, 1, PAL2, type);
    else               initEnemyKickSpawn(e, x, y, -1, PAL2, type);
    setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
}

u16 stageMaxAlive(void) { return stageMaxAliveV; }

u16 stageAliveEnemies(void) {
    u16 n = 0;
    if (!stageEnemyList) return 0;
    for (u16 i = 0; i < MAX_ENEMIES; i++)
        if (stageEnemyList[i].state != ENEMY_STATE_INACTIVE) n++;
    return n;
}

// (21/11) Saca a todos los soldiers vivos sin explosion (como el corte de forceEndX).
void stageDismissEnemies(void) {
    if (!stageEnemyList) return;
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        if (stageEnemyList[i].state == ENEMY_STATE_INACTIVE) continue;
        if (stageEnemyList[i].sprite) { SPR_releaseSprite(stageEnemyList[i].sprite); stageEnemyList[i].sprite = NULL; }
        stageEnemyList[i].thrown = 0;
        stageEnemyList[i].state = ENEMY_STATE_INACTIVE;
    }
}

// (20/12) Ubica en pantalla un soldier recien creado por fuera del bucle de soldiers (con la misma cuenta que ese bucle): ver
// stageSpawnEnemyAt.
static void stagePlaceNew(Enemy* e) {
    if (!e->sprite || !stageEnemyList) return;
    const u16 i = (u16)(e - stageEnemyList);
    setEnemyCamera(e, stageCamXv);
    SPR_setPosition(e->sprite, e->x - stageCamXv,
                    e->y - e->footOffset - e->jumpZ - ((i < MAX_ENEMIES) ? eStepZ[i] : 0) - cur->skateLift - stageCamY);
    SPR_setHFlip(e->sprite, (e->dir < 0));
    SPR_setDepth(e->sprite, -(e->y));
}

bool stageSpawnEnemyAt(u8 type, s8 side, s16 x, s16 y) {
    if (!cur || !stageEnemyList) return FALSE;
    // STAGE_IN_PLACE reemplaza a un actor que ya estaba peleando (el del
    // misil): no espera lugar en el tope de vivos.
    if (side != STAGE_IN_PLACE && stageAliveEnemies() >= stageMaxAliveV) return FALSE;
    if (side != STAGE_IN_PLACE && !spawnGate()) return FALSE;     // (11/11) espaciadas
    u16 i;
    for (i = 0; i < MAX_ENEMIES; i++)
        if (stageEnemyList[i].state == ENEMY_STATE_INACTIVE) break;
    if (i >= MAX_ENEMIES) return FALSE;
    if (!sprVramFits(enemySheetDef(type)->maxNumTile)) return FALSE;
    eStepZ[i] = 0; ljT[i] = 0;
    stageSpawnY = y;
    spawnWaveEnemy(&stageEnemyList[i], type, side, stageCamXv, x);
    if (!stageEnemyList[i].sprite) {            // (13/10) sin sprite: no salio
        stageEnemyList[i].state = ENEMY_STATE_INACTIVE;
        return FALSE;
    }
    // (31/10) levelUpdate corre DESPUES del bucle de soldiers: sin esto el
    // sprite nuevo se veria un cuadro en su posicion cruda (de mundo, en el
    // piso) antes de que su primer update lo suba a la caja.
    // (09/11) Tambien STAGE_FROM_BACK (las puertas del dojo): un soldier aparecia un cuadro
    // abajo a la izquierda (su x de mundo sin la camara).
    // (20/12) Para TODOS los lados (antes solo camioneta / puertas / caños): en la autopista el morado en que se convierte el del
    // misil (STAGE_IN_PLACE), los del auto que entran por la izquierda y los que saltan del auto se veian un cuadro abajo / a la
    // derecha (SPR_addSprite de initEnemy los crea en su x, y de MUNDO).
    stagePlaceNew(&stageEnemyList[i]);
    if (side != STAGE_IN_PLACE) spawnDone();
    return TRUE;
}

// (18/11) El que salta de la caja de la camioneta: vxQ = velocidad en X (Q8, con signo).
bool stageSpawnTruckJumper(u8 type, s16 x, s16 y, s16 vxQ) {
    stageTruckVxQ = vxQ;
    return stageSpawnEnemyAt(type, STAGE_FROM_TRUCK_JUMP, x, y);
}

// (23/10) Un morado que sale por una ALCANTARILLA con la tapa (la anim 17,
// como en el 2-1: initEnemyManholeSpawn) en el agujero de centro
// (holeX, holeY) de mundo, y la tira hacia 'dir'. Las mismas cuentas del 2-1:
// el frame de 64 px centrado en el agujero y la lane FINAL, por delante de la
// boca (ENEMY_MANHOLE_HOP_DROP). FALSE = ahora no (tope de vivos, sin lugar o
// sin VRAM): se reintenta despues.
#define STAGE_MANHOLE_DY  10
bool stageSpawnManhole(s16 holeX, s16 holeY, s8 dir) {
    if (!cur || !stageEnemyList) return FALSE;
    if (stageAliveEnemies() >= stageMaxAliveV) return FALSE;
    if (!spawnGate()) return FALSE;                               // (11/11)
    u16 i;
    for (i = 0; i < MAX_ENEMIES; i++)
        if (stageEnemyList[i].state == ENEMY_STATE_INACTIVE) break;
    if (i >= MAX_ENEMIES) return FALSE;
    if (!sprVramFits(foot_soldier.maxNumTile)) return FALSE;
    Enemy* e = &stageEnemyList[i];
    eStepZ[i] = 0; ljT[i] = 0;
    initEnemyManholeSpawn(e, (s16)(holeX - ENEMY_SPRITE_W_PURPLE / 2),
                          (s16)(holeY + STAGE_MANHOLE_DY + ENEMY_MANHOLE_HOP_DROP), dir, PAL2);
    if (!e->sprite) { e->state = ENEMY_STATE_INACTIVE; return FALSE; }
    setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
    stagePlaceNew(e);                                             // (20/12)
    spawnDone();
    return TRUE;
}

// (09/11) Para las entradas propias de un nivel (ventanas, el que tira dinamita): un
// soldier libre con lugar en el tope de vivos y VRAM para la hoja de 'type'. El nivel lo
// inicia (initEnemy*Spawn) y llama a stageClaimDone. NULL = ahora no (se reintenta).
// (09/11) Vuelve a arrancar la musica del nivel (la capsula del taladro la corta).
// (03/12) El tema del nivel: musicMega si el nivel lo tiene y se juega en Mega Mode; si no, music.
// (07/12) Eleccion de la PAUSA (ver pause_menu.c): FALSE = el tema de Mega Mode (el de siempre en Mega), TRUE = el del ARCADE.
static bool musicArcadeChoice = FALSE;
static const u8* levelMusic(const StageLevel* L) {
    return (L->musicMega && gameMode == GAME_MODE_MEGA && !musicArcadeChoice) ? L->musicMega : L->music;
}
bool stageMusicChoiceAvail(void) {
#if TMNT_LITE
    return FALSE;   // (07/12) LITE: el tema del Arcade (The Sewers) no esta en la ROM, solo el de Mega Mode (tools/gen_lite_res.py)
#endif
    if (!cur || !cur->musicMega || gameMode != GAME_MODE_MEGA || !bgmEnabled) return FALSE;
    const u8* t = musicLastTrack();
    return (bool)(t == cur->music || t == cur->musicMega);      // suena el tema del nivel (no el del jefe ni otro)
}
bool stageMusicChoiceArcade(void) { return musicArcadeChoice; }
void stageMusicChoiceToggle(void) { musicArcadeChoice = (bool)!musicArcadeChoice; }
void stageMusicChoiceApply(void) { if (cur && cur->music) playMusicVol(levelMusic(cur), cur->musicVol); }
void stageResumeMusic(void) { if (cur && cur->music) playMusicVol(levelMusic(cur), cur->musicVol); }

Enemy* stageClaimEnemy(u8 type) {
    if (!cur || !stageEnemyList) return NULL;
    if (stageAliveEnemies() >= stageMaxAliveV) return NULL;
    if (!spawnGate()) return NULL;                                // (11/11)
    u16 i;
    for (i = 0; i < MAX_ENEMIES; i++)
        if (stageEnemyList[i].state == ENEMY_STATE_INACTIVE) break;
    if (i >= MAX_ENEMIES) return NULL;
    if (!sprVramFits(enemySheetDef(type)->maxNumTile)) return NULL;
    eStepZ[i] = 0; ljT[i] = 0;
    return &stageEnemyList[i];
}

bool stageClaimDone(Enemy* e) {
    if (!e->sprite) { e->state = ENEMY_STATE_INACTIVE; return FALSE; }
    setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
    stagePlaceNew(e);                                             // (20/12)
    spawnDone();                                                  // (11/11)
    return TRUE;
}

// (05/11) Igual, pero de un hueco del piso: sin tapa y en la lane del hueco.
bool stageSpawnHole(s16 holeX, s16 holeY, s8 dir) {
    if (!cur || !stageEnemyList) return FALSE;
    if (stageAliveEnemies() >= stageMaxAliveV) return FALSE;
    if (!spawnGate()) return FALSE;                               // (11/11)
    u16 i;
    for (i = 0; i < MAX_ENEMIES; i++)
        if (stageEnemyList[i].state == ENEMY_STATE_INACTIVE) break;
    if (i >= MAX_ENEMIES) return FALSE;
    if (!sprVramFits(foot_soldier.maxNumTile)) return FALSE;
    Enemy* e = &stageEnemyList[i];
    eStepZ[i] = 0; ljT[i] = 0;
    if (!initEnemyHoleSpawn(e, (s16)(holeX - ENEMY_SPRITE_W_PURPLE / 2), holeY, dir, PAL2)) {
        if (e->sprite) { SPR_releaseSprite(e->sprite); e->sprite = NULL; }
        e->state = ENEMY_STATE_INACTIVE;
        return FALSE;
    }
    if (!e->sprite) { e->state = ENEMY_STATE_INACTIVE; return FALSE; }
    setEnemyBounds(e, cur->walkYMin, cur->walkYMax, 0, 0, cur->levelW);
    stagePlaceNew(e);                                             // (20/12)
    spawnDone();
    return TRUE;
}

// ===========================================================================
// El nivel
// ===========================================================================
u16 heapGuardHits;

SceneId stageLevelRun(const StageLevel* L) {
    cur = L;
    heapGuardFix();                     // (24/11) ver heap_guard.h
    cpuMeterReset();
    clearScene();

    const u8  nPlSetup  = numJugadores();
    const u16 barBlocks = (u16)2 * HUD_VRAM_PER_PLAYER;
    // En la variante con capa lejana, su tileset ocupa el lugar del primer plano.
    const Image* extra  = L->far ? L->far : L->fg;
    const u16 fgTiles   = extra ? extra->tileset->numTile : 0;
    const u16 topTiles  = fgTopSharedTiles(L);
    const bool camV = (L->camYMin < 0 || L->camYMax > 0);
    const VDPPlane hudPl = L->far ? BG_B : ((camV || L->bands) ? WINDOW : BG_A);
    // (22/10) parallax: VRAM de las bandas (enteras o el cache)
    const u16 bandTiles = !L->bands ? 0
                        : (L->bands->slots ? L->bands->slots : L->bands->nTiles);
    const VDPPlane bgPl  = (L->far || L->bands) ? BG_A : BG_B;
    const s16 camMaxX   = (s16)(L->levelW - SCREEN_W);

    // VRAM: HUD | primer plano | bandas | cache del fondo | overlay | sprites.
    const u16 ovTiles   = (u16)(L->ovW * L->ovH);   // (18/10) overlay
    SPR_initEx((u16)(TILE_FONT_INDEX - (TILE_USER_INDEX + barBlocks + fgTiles
                                        + bandTiles + topTiles + L->bgSlots
                                        + ovTiles + L->extraTiles)));
    shakeT = 0;
    drillShakeOn = FALSE; drillShakeT = 0;
    stageCamY = 0;
    stageAOffX = 0; stageAOffY = 0;    // (21/10)

    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setScrollingMode(HSCROLL_TILE, VSCROLL_PLANE);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    if (camV || L->bands) {
        // HUD en WINDOW: las 4 filas de arriba, fijas, tapando a BG_A.
        VDP_clearPlane(WINDOW, TRUE);
        VDP_setWindowHPos(FALSE, 0);
        VDP_setWindowVPos(FALSE, STAGE_HUD_ROWS);
    }
    VDP_setBackgroundColor((u8)L->backdrop);   // 0 = PAL0[0]: los rips lo usan como color

    u8   nPl = nPlSetup;
    bool dosJugadores = (nPl >= 2);
    s16  cameraX = 0;

    u16 hudVram = TILE_USER_INDEX;
    fgVram = (u16)(TILE_USER_INDEX + barBlocks);
    bandVram = (u16)(fgVram + fgTiles);        // (22/10)
    ovVram = (u16)(fgVram + fgTiles + bandTiles + topTiles + L->bgSlots);
    ovPalNow = L->ovPal ? L->ovPal : PAL1;     // (23/11)
    extraVram = (u16)(ovVram + ovTiles);       // (18/10)
    if (extra) VDP_loadTileSet(extra->tileset, fgVram, DMA);
    if (L->far) farDraw(fgVram);
    // (12/10) Fondo que corre solo: la imagen se repite en X.
    stageProg = 0; stageProgAcc = 0; stageScroll = 0; stageVisAcc = 0;
    farAccX = 0; farRem = 0; farLast = 0;      // (09/11) ver applyScroll
    sbgSetWrap(L->autoScrollQ != 0);
    playerSkateLift = (s16)(L->skateLift - L->skatePlayerDrop);   // (10/11)
    enemySkateMode  = (bool)(L->skateLift != 0);
    sbgSetRegions(L->bgRegions, L->nBgRegions);   // (01/10) NULL/0 casi siempre
    if (L->bgRaw)
        sbgInitRaw(L->bgRaw, bgPl, PAL0,
                   (u16)(fgVram + fgTiles + bandTiles + topTiles), L->bgSlots, cameraX);
    else
        sbgInit(L->bg, bgPl, PAL0,
                (u16)(fgVram + fgTiles + bandTiles + topTiles), L->bgSlots, cameraX);
    fgColLeft  = 0;
    fgColRight = -1;
    fgUpdate(cameraX);
    if (L->bands) bandsInit(cameraX);          // (22/10) parallax
    if (L->aPat && !L->fg && !L->ovW && !L->far && !L->bands) aPatFill();   // (21/10) la nieve
    scrSame = 0xFF;                    // (09/12) la tabla de scroll del nivel anterior no vale (ver applyScroll)
    applyScroll(cameraX, DMA);

    hudSetPlane(hudPl);
    hudCompact = L->compactHud;      // (18/12)
    hudInit();
    fgTopInit((u16)(fgVram + fgTiles + bandTiles));

    // (24/11) STATIC: 4 Player en el stack eran ~700 bytes de los 2,5 KB (STACK_SIZE 0xA00) que tiene SGDK, y
    // stageLevelRun es el fondo de la pila de TODOS los niveles (nivel + jefe + SPR_update + interrupciones encima).
    // Un pico que pase de 2,5 KB pisa el fin del heap y despues un MEM_alloc (descompresion) devuelve un bloque
    // que se superpone con la pila (crash "Line 1111" en la autopista Mega, MiSTer; mismo sindrome que el de los
    // creditos del 23/11). Cuesta ~700 bytes menos de heap, pero stageLevelRun no es reentrante y initPlayer
    // reinicializa a cada tortuga en uso.
    static Player p1, p2;
    Player* pls[MAX_PLAYERS] = { &p1, &p2 };
    for (u8 k = 0; k < nPl; k++) {
        // Lanes repartidas en la franja (arriba de todo nadie queda comodo).
        s16 top = stageWalkTopAt(STAGE_START_X + FOOT_DX);
        s16 span = (s16)(L->walkYMax - top);
        static const u8 frac[MAX_PLAYERS] = { 40, 65 };   // % de la franja
        s16 y = ledgeSnap((s16)(top + (span * frac[k]) / 100));
        initPlayer(pls[k], playerChar(k), playerJoy(k), PAL1, STAGE_START_X, y);
        setPlayerLane(pls[k], L->walkYMin, L->walkYMax);
        setPlayerEndWall(pls[k], 0, 0);
        setPlayerLeftBound(pls[k], cameraX);
        setPlayerRightBound(pls[k], cameraX + SCREEN_W - PLAYER_SPRITE_W);
        setPlayerCamera(pls[k], cameraX);
    }
    playerSetWallProbe((L->flipSpans && L->flipN) ? stageWallProbe : NULL);   // (14/11)
    enemySetWallProbe((L->flipSpans && L->flipN) ? stageEnemyWall : NULL);    // (14/11) los soldiers contra la misma pared
    enemySetOpenRight(L->autoScrollQ != 0);                                   // (15/11) skate: sin pared invisible a la derecha

    VDP_loadFont(LRESLAT(hud_font), DMA);
    VDP_setTextPlane(hudPl);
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
    shurikenInit();
    boomerangInit();
    splashInit();
    Enemy* const enemies = enemyPoolAcquire();   // (25/11) pool COMPARTIDO: antes 5 x 1136 B de BSS permanente (heap)
    stageEnemyList = enemies;
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].state  = ENEMY_STATE_INACTIVE;
        enemies[i].sprite = NULL;
        eStepZ[i] = 0; ljT[i] = 0;
    }
    bool plWasAir[MAX_PLAYERS] = { FALSE, FALSE };
    bool plMount[MAX_PLAYERS]  = { FALSE, FALSE };   // (19/11) ver ledgePlayer
    bool plFall[MAX_PLAYERS]   = { FALSE, FALSE };   // (12/11) ver ledgePlayer
    u16 maxAlive = aliveCap(dosJugadores);
    stageMaxAliveV = maxAlive;

    stageScriptMask = 0;               // (23/10)
    stageSpawnCd = 0; stageSpawnWait = 0;   // (11/11)
    if (L->bossInit) L->bossInit();
    if (L->levelInit) L->levelInit();
    bool bossStarted = FALSE;
    ledgeOff = FALSE;

    s16 waveIdx     = -1;       // ultima oleada disparada
    bool forceEnd   = FALSE;    // (09/11) ver StageLevel.forceEndX
    u8  waveSpawned = 0;
    u8  fillSpawned = 0;        // (18/11b) soldiers soltados desde L->fillFrom (ver StageLevel.fillTotal)
    u8  waveTot     = 0;        // (20/10) entradas + extra de la dificultad
    u16 vramWait    = 0;        // frames sin VRAM para el siguiente de la oleada
    u16 spawnFail   = 0;        // (11/12) frames seguidos en que el soldier no consiguio sprite
    u16 offWatch    = 0;        // (11/12) frames con soldiers vivos y ninguno en pantalla
    s16 camLockX    = -1;       // -1 = camara libre

    // Revelado: PAL0 el fondo, PAL1 las tortugas, PAL2 los foot soldiers,
    // PAL3 en negro (la carga el jefe al entrar).
    static u16 target[64];            // (24/11) static: ver p1..p4
    for (u16 i = 0; i < 16; i++) {
        target[i]      = L->bgRaw ? L->bgRaw->pal->data[i] : L->bg->palette->data[i];
        target[16 + i] = playerSheetPalette()[i];
        target[32 + i] = enemySheetPalette()[i];
        target[48 + i] = L->pal3 ? L->pal3[i]
                       : ((L->far && !L->farPal0) ? L->far->palette->data[i] : 0);
    }
    for (u8 k = 0; k < nPl; k++) updatePlayer(pls[k]);   // coloca los sprites
    if (camYOn()) {
        stageCamY = camYTarget(pls, nPl);
        camYApply(TRUE);
        for (u8 k = 0; k < nPl; k++)
            if (pls[k]->sprite)
                playerSetSpritePos(pls[k], pls[k]->x - cameraX,
                                pls[k]->y - PLAYER_FOOT_OFFSET - playerDrawZ(pls[k]) - stageCamY);
        fgTopUpdate(cameraX);
    }
    // (18/10) Intro: las tortugas no estan hasta que termina.
    if (L->introStep || L->enterJump) {
        for (u8 k = 0; k < nPl; k++)
            if (pls[k]->sprite) SPR_setVisibility(pls[k]->sprite, HIDDEN);
        if (L->introBegin) L->introBegin(target);
    }
    SPR_update();

    XGM2_setLoopNumber(-1);
    playMusicVol(levelMusic(L), L->musicVol);

    static const u16 black[64] = { 0 };
    PAL_setColors(0, black, 64, DMA);
    PAL_fadeInAll(target, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    // (18/10) Intro y entrada cayendo de un salto desde la izquierda.
    u16 dropTicks = 0;
    if (L->introStep) {
        while (L->introStep(cameraX)) {
            heapGuardFix();
            SPR_update();
            SYS_doVBlankProcess();
        }
        for (u8 k = 0; k < nPl; k++) {
            if (!L->dropStraight) pls[k]->x = (s16)(pls[k]->x - STAGE_DROP_BACK);
            if (pls[k]->sprite) SPR_setVisibility(pls[k]->sprite, VISIBLE);
            if (L->dropFrozen) playerDropInHold(pls[k], (s16)(STAGE_DROP_Z + k * STAGE_DROP_STAGGER));
            else           playerDropIn(pls[k], (s16)(STAGE_DROP_Z + k * STAGE_DROP_STAGGER));
            updatePlayer(pls[k]);
        }
        dropTicks = L->dropStraight ? 0 : STAGE_DROP_TICKS;
    }

    // (18/11) Entrada saltando desde la marca del piso: aparecen sobre la marca (cada uno un
    // poco corrido para no pisarse) y saltan hacia la derecha. El limite izquierdo se relaja
    // hasta que aterrizan (la marca esta a la izquierda del borde normal de la pantalla).
    bool enterActive = FALSE;
    if (L->enterJump && !L->introStep) {
        static const s8 offX[MAX_PLAYERS] = { 0, 12 };
        static const s8 offY[MAX_PLAYERS] = { 0, -12 };
        for (u8 k = 0; k < nPl; k++) {
            s16 fy = (s16)(L->enterFeetY + offY[k]);
            if (fy < L->walkYMin) fy = L->walkYMin;
            if (fy > L->walkYMax) fy = L->walkYMax;
            pls[k]->x = (s16)(L->enterFeetX + offX[k] - FOOT_DX);
            pls[k]->y = fy;
            setPlayerLeftBound(pls[k], (s16)(cameraX - STAGE_ENTER_LEFT));
            if (pls[k]->sprite) SPR_setVisibility(pls[k]->sprite, VISIBLE);
            playerJumpIn(pls[k]);
            updatePlayer(pls[k]);
        }
        enterActive = TRUE;
    }

    bool running = TRUE;
    bool allOut  = FALSE;
    bool win     = FALSE;
    SceneId jump = PAUSE_NO_JUMP;
    pauseReset();
    idleMissileReset();
    hurryReset();
    playerBadgeReset();   // (12/11)
    bossVoReset();
    while (running) {
        jump = pausePoll(pls, nPl);
        if (jump != PAUSE_NO_JUMP) break;
        bossVoUpdate();   // (01/10) el tema del jefe entra cuando termina su voz

        // --- Jugadores -----------------------------------------------------
        for (u8 k = 0; k < nPl; k++) {
            // (23/10) Cayendo por una alcantarilla (Central Park): la
            // secuencia corre sola, sin input (como en el 2-1).
            if (playerInManhole(pls[k])) { playerManholeStep(pls[k]); continue; }
            if (stageScriptMask & (1 << k)) continue;     // (23/10) lo mueve el nivel
            s16 prevX = pls[k]->x, prevY = pls[k]->y;
            // (10/12) Ralentizaciones: updatePlayer no ubica el sprite (ver playerDeferPlace en player.h): lo pisaba siempre
            // el bucle de despues de la camara ("se lo reubica"), con las mismas cuentas. Una ubicacion menos por tortuga.
            playerDeferPlace = TRUE;
            updatePlayer(pls[k]);
            playerDeferPlace = FALSE;
            ledgeSideDrop(pls[k], prevX, prevY, &plFall[k]);   // (19/11) antes del recorte
            clampWalk(&pls[k]->x, &pls[k]->y, prevX, prevY, FOOT_DX);
            ledgePlayer(pls[k], prevX, prevY, &plWasAir[k], &plFall[k], &plMount[k]);
        }
        // (18/10) Deriva de la entrada cayendo (despues de la intro).
        if (dropTicks > 0) {
            dropTicks--;
            for (u8 k = 0; k < nPl; k++)
                if (isPlayerJumping(pls[k])) pls[k]->x = (s16)(pls[k]->x + 1);
        }
        // (18/11) Deriva de la entrada saltando; al aterrizar todos se restaura el limite normal.
        if (enterActive) {
            bool air = FALSE;
            for (u8 k = 0; k < nPl; k++)
                if (isPlayerJumping(pls[k])) { pls[k]->x = (s16)(pls[k]->x + STAGE_ENTER_VX); air = TRUE; }
            if (!air) {
                enterActive = FALSE;
                for (u8 k = 0; k < nPl; k++)
                    if (pls[k]->x < cameraX) pls[k]->x = cameraX;
            }
        }
        // (14/10) Modo ARCADE: quieto 7 s con la camara parada -> misil. En la
        // patineta no (la camara no se mueve nunca: corre el fondo).
        if (!L->autoScrollQ && !stageScriptMask) idleMissileUpdate(pls, nPl, cameraX, stageCamY);

        // --- Camara: dead-zone a la derecha, nunca vuelve -------------------
        s16 leadX = p1.x;
        {
            bool any = FALSE;
            for (u8 k = 0; k < nPl; k++) {
                if (isPlayerGameOver(pls[k])) continue;
                if (!any || pls[k]->x > leadX) leadX = pls[k]->x;
                any = TRUE;
            }
        }
        s16 leadScreenX = leadX - cameraX;
        if (leadScreenX > CAM_DEAD_ZONE_RIGHT) {
            s16 nc = cameraX + (leadScreenX - CAM_DEAD_ZONE_RIGHT);
            if (nc - cameraX > CAM_MAX_SPEED_X) nc = cameraX + CAM_MAX_SPEED_X;
            if (camLockX >= 0 && nc > camLockX) nc = camLockX;
            if (nc > camMaxX) nc = camMaxX;
            if (nc > cameraX) cameraX = nc;
        }
        // (29/09) Camara vertical: se acerca de a STAGE_CAMY_SPEED px.
        if (camYOn()) {
            s16 t = camYTarget(pls, nPl);
            if (stageCamY < t) stageCamY = (s16)((t - stageCamY > STAGE_CAMY_SPEED) ? stageCamY + STAGE_CAMY_SPEED : t);
            else if (stageCamY > t) stageCamY = (s16)((stageCamY - t > STAGE_CAMY_SPEED) ? stageCamY - STAGE_CAMY_SPEED : t);
            camYApply(FALSE);
        }
        // (06/12) "HURRY UP!": no con el jefe, ni en los scripts del nivel, ni en el skate (el fondo corre solo).
        hurryUpdate(cameraX, stageCamY, !bossStarted && !stageScriptMask && !L->autoScrollQ &&
                    !(L->specialAlive && L->specialAlive() > 0));   // (09/12) ni con actores en juego (capsula, Rodney...)
        for (u8 k = 0; k < nPl; k++) {
            setPlayerCamera(pls[k], cameraX);
            setPlayerLeftBound(pls[k], enterActive ? (s16)(cameraX - STAGE_ENTER_LEFT) : cameraX);
            setPlayerRightBound(pls[k], cameraX + SCREEN_W - PLAYER_SPRITE_W);
            // updatePlayer ya lo dibujo, pero antes del recorte de la pared y
            // del movimiento de camara de este frame: se lo reubica.
            if (pls[k]->sprite)
                playerSetSpritePos(pls[k], pls[k]->x - cameraX,
                                pls[k]->y - PLAYER_FOOT_OFFSET - playerDrawZ(pls[k]) - stageCamY);
        }

        // --- P2 que se suma en plena partida --------------------------------
        if (nPl == 1) {
            u8 ch2 = p2JoinPoll(hudPlayerCol(1));
            if (ch2 != 0xFF) {
                cantidadJugadores = 2;
                initPlayer(&p2, ch2, playerJoy(1), PAL1,
                           (s16)(getPlayerWorldX(&p1) - 48), getPlayerY(&p1));
                setPlayerLane(&p2, L->walkYMin, L->walkYMax);
                setPlayerEndWall(&p2, 0, 0);
                setPlayerCamera(&p2, cameraX);
                setPlayerLeftBound(&p2, cameraX);
                setPlayerRightBound(&p2, cameraX + SCREEN_W - PLAYER_SPRITE_W);
                hudPlayerInit(&huds[1], &p2, hudPlayerCol(1),
                              (u16)(hudVram + HUD_VRAM_PER_PLAYER));
                nPl          = 2;
                dosJugadores = TRUE;
                maxAlive     = aliveCap(TRUE);
                stageMaxAliveV = maxAlive;
                resetEnemyAI(2);
            }
        }
        for (u8 k = 0; k < nPl; k++) hudPlayerUpdate(&huds[k]);

        // Continues (con el jefe muriendo no se evaluan).
        bool dying = (bossStarted && L->bossDying && L->bossDying());
        if (!dying && continueStepAll(conts, pls, huds, nPl, fps)) { allOut = TRUE; break; }

        // --- Oleadas --------------------------------------------------------
        if (stageSpawnCd) stageSpawnCd--;     // (11/11)
        u16 alive = 0;
        for (u16 i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].state != ENEMY_STATE_INACTIVE) alive++;
        if (L->specialAlive) alive += L->specialAlive();   // (12/10) actores del nivel
        stageCamXv = cameraX;

        s16 leadFeetX = leadX + FOOT_DX;
        // (12/10) Con el fondo corriendo solo, el avance manda (no los pies).
        if (L->autoScrollQ) {
            u16 t = (u16)(stageProgAcc + L->autoScrollQ);
            stageProgAcc = (u8)(t & 0xFF);
            if (stageProg < 32000) stageProg = (s16)(stageProg + (s16)(t >> 8));
            // (14/10) Lo que se ve puede correr mas rapido que el avance.
            u16 v = (u16)(stageVisAcc + (L->autoScrollVisQ ? L->autoScrollVisQ : L->autoScrollQ));
            stageVisAcc = (u8)(v & 0xFF);
            stageScroll = (u16)(stageScroll + (v >> 8));
            leadFeetX = stageProg;
        }
        // (09/11) Tope de avance (forceEndX): se corta todo y sigue el final.
        if (L->forceEndX && L->autoScrollQ && !forceEnd && stageProg >= L->forceEndX) {
            forceEnd = TRUE;
            for (u16 i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].state == ENEMY_STATE_INACTIVE) continue;
                // (20/11) a la vista: explota donde esta (antes solo desaparecia)
                s16 bcx = (s16)(getEnemyCenterX(&enemies[i]) - cameraX);
                bool boomIt = (bool)(L->levelEnemyBoom && enemies[i].sprite && bcx > -24 && bcx < 344);
                s16 bfy = (s16)(enemies[i].y - enemies[i].jumpZ - eStepZ[i] - L->skateLift);
                if (enemies[i].sprite) { SPR_releaseSprite(enemies[i].sprite); enemies[i].sprite = NULL; }
                enemies[i].state = ENEMY_STATE_INACTIVE;
                if (boomIt) L->levelEnemyBoom(bcx, bfy);
            }
            alive = 0;
            if (L->levelDismiss) L->levelDismiss();
        }
        if (!forceEnd && (waveIdx < 0 || waveSpawned >= waveTot) &&
            waveIdx + 1 < (s16)L->nWaves &&
            leadFeetX >= L->waves[waveIdx + 1].trigX &&
            !(L->waveBusy && L->waveBusy())) {
            waveIdx++;
            waveSpawned = 0;
            waveTot = (u8)(L->waves[waveIdx].n +
                           ((L->noWaveExtra2P && nPl >= 2) ? 0 : diffWaveExtra(waveSoldiers(&L->waves[waveIdx]))));
            if (L->waveCap2P && nPl >= 2) {            // (18/12) ver StageLevel.waveCap2P
                const u8 cap = L->waveCap2P(waveIdx);
                if (cap && waveTot > cap) waveTot = cap;
            }
            if (L->waveCap) {                          // (20/12) ver StageLevel.waveCap
                const u8 cap = L->waveCap(waveIdx);
                if (cap && waveTot > cap) waveTot = cap;
            }
            // (18/11b) ultima oleada: se completa el total de la pelea larga
            if (L->fillTotal && waveIdx == (s16)L->nWaves - 1 && fillSpawned < L->fillTotal &&
                (u16)fillSpawned + waveTot < L->fillTotal)
                waveTot = (u8)(L->fillTotal - fillSpawned);
            camLockX = L->waves[waveIdx].lockX;
            if (camLockX < cameraX) camLockX = cameraX;
        }
        if (waveIdx >= 0 && !forceEnd) {
            const StageWave* w = &L->waves[waveIdx];
            // (26/11) tope propio de esta oleada (solo baja el del nivel): ver StageLevel.waveAliveCap
            u16 waveMax = maxAlive;
            if (L->waveAliveCap) {
                const u16 c = L->waveAliveCap(waveIdx);
                if (c && c < waveMax) waveMax = c;
            }
            while (waveSpawned < waveTot && alive < waveMax) {
                u8 we = waveEntry(w, waveSpawned);
                u16 i;
                for (i = 0; i < MAX_ENEMIES; i++)
                    if (enemies[i].state == ENEMY_STATE_INACTIVE) break;
                if (i >= MAX_ENEMIES) break;
                // (29/09) Sin VRAM de sprites para su sheet, espera (con la
                // camara vertical de la cloaca el presupuesto quedo justo): un
                // soldier sin sprite no se puede animar.
                // (06/10) Con 4 jugadores la VRAM puede no alcanzar NUNCA (ni con
                // la pantalla vacia): la camara quedaba clavada para siempre.
                // Si no hay nadie vivo y el que toca no entra en medio segundo
                // (lo que tardan en irse misiles y explosiones), sale un morado
                // (la hoja mas chica); si tampoco entra, a los 2,5 s se lo
                // saltea. La oleada nunca se traba.
                u8 ty = w->type[we];
                if (ty < STAGE_SPECIAL && !spawnGate()) break;      // (11/11) de a uno
                if (ty >= STAGE_SPECIAL) {
                    // (12/10) Actor del nivel: no ocupa lugar de soldier.
                    if (L->specialSpawn &&
                        !L->specialSpawn(ty, w->side[we], w->x[we], cameraX)) {
                        // Todavia no: se reintenta. (18/10) Pero si no hay
                        // nadie vivo y no arranca nunca (sin VRAM con 4
                        // jugadores), la camara quedaba clavada para siempre
                        // sin enemigos: a los STAGE_VRAM_SKIP frames se lo
                        // saltea (con su reemplazo, si el nivel tiene uno).
                        if (alive > 0) { vramWait = 0; break; }
                        if (++vramWait < STAGE_VRAM_SKIP) break;
                        vramWait = 0;
                        if (L->specialFallback)
                            L->specialFallback(ty, w->side[we], w->x[we], cameraX);
                    }
                    vramWait = 0;
                    waveSpawned++;
                    continue;
                }
                if (!sprVramFits(enemySheetDef(ty)->maxNumTile)) {
                    if (alive > 0) { vramWait = 0; break; }
                    vramWait++;
                    if (vramWait < STAGE_VRAM_WAIT) break;
                    ty = ENEMY_TYPE_FOOT_SOLDIER;
                    if (!sprVramFits(enemySheetDef(ty)->maxNumTile)) {
                        if (vramWait < STAGE_VRAM_SKIP) break;
                        vramWait = 0;
                        waveSpawned++;
                        continue;
                    }
                }
                vramWait = 0;
                eStepZ[i] = 0; ljT[i] = 0;
                spawnWaveEnemy(&enemies[i], ty, w->side[we], cameraX, w->x[we]);
                // (13/10) Si SGDK no le dio el sprite (VRAM fragmentada, o la
                // tomo otra cosa en el medio), no cuenta: se reintenta. Un
                // soldier sin sprite no se actualiza nunca (updateEnemyN sale
                // de una) y trababa la oleada para siempre.
                if (!enemies[i].sprite) {
                    enemies[i].state = ENEMY_STATE_INACTIVE;
                    // (11/12) ... pero sin tope eso podia repetirse para siempre (la oleada nunca termina y el jefe
                    // no sale): sin nadie vivo, a los STAGE_SPAWN_FAIL_SKIP frames se lo saltea.
                    if (alive == 0 && ++spawnFail >= STAGE_SPAWN_FAIL_SKIP) { spawnFail = 0; waveSpawned++; continue; }
                    break;
                }
                spawnFail = 0;
                waveSpawned++;
                alive++;
                if (L->fillTotal && waveIdx >= (s16)L->fillFrom && fillSpawned < 255) fillSpawned++;   // (18/11b)
                spawnDone();                                        // (11/11)
            }
            // (22/10) 'alive' se conto al principio del cuadro: un actor que
            // arranco recien (el tractor del 3-1) todavia no estaba y la camara
            // se soltaba en el acto. Se vuelve a preguntar por los actores.
            if (waveSpawned >= waveTot && alive == 0 &&
                !(L->specialAlive && L->specialAlive())) camLockX = -1;   // limpia
        }

        // (11/12) Red de seguridad: soldiers vivos que no se ven (ver STAGE_OFF_PULL_T).
        {
            u16 soldiers = 0;
            for (u16 i = 0; i < MAX_ENEMIES; i++)
                if (enemies[i].state != ENEMY_STATE_INACTIVE) soldiers++;
            if (soldiers && !bossStarted && !forceEnd && !stageScriptMask && !L->autoScrollQ &&
                !enemyAnyOnScreen(cameraX) && !(L->specialAlive && L->specialAlive())) {
                offWatch++;
                if (offWatch == STAGE_OFF_PULL_T) {
                    // Al borde mas cercano, adentro (el centro a 24 px del borde), en su lane.
                    for (u16 i = 0; i < MAX_ENEMIES; i++) {
                        Enemy* e = &enemies[i];
                        if (e->state == ENEMY_STATE_INACTIVE) continue;
                        s16 cx = (s16)(e->x + 48);
                        if (cx < cameraX)                  e->x = (s16)(cameraX + 24 - 48);
                        else if (cx >= cameraX + SCREEN_W) e->x = (s16)(cameraX + SCREEN_W - 24 - 48);
                        if (e->y < e->laneTop)    e->y = e->laneTop;
                        if (e->y > e->laneBottom) e->y = e->laneBottom;
                    }
                } else if (offWatch >= STAGE_OFF_DROP_T) {
                    // Ni asi: se van (como si los hubieran matado), para que la oleada termine.
                    for (u16 i = 0; i < MAX_ENEMIES; i++) {
                        if (enemies[i].state == ENEMY_STATE_INACTIVE) continue;
                        if (enemies[i].sprite) { SPR_releaseSprite(enemies[i].sprite); enemies[i].sprite = NULL; }
                        enemies[i].state = ENEMY_STATE_INACTIVE;
                    }
                    offWatch = 0;
                }
            } else {
                offWatch = 0;
            }
        }

        splashUpdate(cameraX);

        // --- Foot soldiers ---------------------------------------------------
        enemySetScreenWalls(cameraX >= camMaxX || (camLockX >= 0 && cameraX >= camLockX));   // (12/11)
        separateEnemies(enemies, MAX_ENEMIES);
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state == ENEMY_STATE_INACTIVE) continue;
            // (13/10) Red de seguridad: activo pero sin sprite = colgado.
            if (!e->sprite) { e->state = ENEMY_STATE_INACTIVE; continue; }
            s16 prevEX = e->x, prevEY = e->y;
            setEnemyCamera(e, cameraX);
            updateEnemyN(e, pls, nPl);
            if (e->state == ENEMY_STATE_INACTIVE) continue;
            clampWalk(&e->x, &e->y, prevEX, prevEY, (s16)(getEnemyCenterX(e) - e->x));
            ledgeEnemy(e, i, prevEY, (e->target < nPl) ? getPlayerY(pls[e->target]) : prevEY);
            ledgeJumpStep(e, i);
            if (e->sprite && !enemyHeldFootDrawn(e))   // (02/12) el foot que sujeta lo ubica la tortuga
                SPR_setPosition(e->sprite, e->x - cameraX + enemyShakeX(e),
                                e->y - e->footOffset - e->jumpZ - eStepZ[i] - L->skateLift - stageCamY);
        }

        // Golpe del jugador al soldier.
        // (10/12) Ralentizaciones: mascara de quienes estan golpeando (como en el 2-1). El que no golpea da FALSE con cada
        // soldier (playerAttackHitsEnemy no tiene efectos en ese caso): no se lo prueba, y sin nadie golpeando no se recorre.
        // (Fuera ex / ey: no se usaban.)
        u8 atkMask = 0;
        for (u8 k = 0; k < nPl; k++) if (isPlayerAttackActive(pls[k])) atkMask |= (u8)(1 << k);
        for (u16 i = 0; atkMask && i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;
            Player* att = NULL;
            bool    knock = FALSE;   // (13/11) patada voladora: derriba
            s16 dmg = 0;
            for (u8 k = 0; k < nPl; k++) {
                if (!(atkMask & (1 << k))) continue;                          // (10/12) no esta golpeando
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

        // Golpe del soldier al jugador.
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

        // Shurikens del naranja.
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

        // Boomerangs del amarillo (29/09).
        // (08/12) Roto en el aire por un golpe: el de los robots del latigo; si le pega a una tortuga, el golpe comun.
        u8 boomEv = boomerangStep(pls, nPl, cameraX, stageCamY);
        if (boomEv & BOOM_EV_BROKE)
            XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
        else if (boomEv)
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);

        // --- Lo propio del nivel (29/09: los misiles del agua del sewer) -----
        if (L->levelUpdate) L->levelUpdate(pls, nPl, cameraX);

        // --- Jefe ------------------------------------------------------------
        bool wavesDone = (L->nWaves == 0) || forceEnd ||
                         (waveIdx == (s16)L->nWaves - 1 &&
                          waveSpawned >= waveTot && alive == 0);
        if (!bossStarted && wavesDone && cameraX >= camMaxX &&
            leadFeetX >= L->bossFeetX) {
            bossStarted = TRUE;
            if (!L->ledgeInBoss) ledgeOff = TRUE;    // (29/09) con el jefe, sin escalon (03/12: salvo ledgeInBoss, el Sewer)
            if (L->bossStart) {
                // (01/10) Con bossMusicByVo el nivel arranca el tema el mismo,
                // despues de la voz del jefe (bossVoStart).
                if (L->bossMusic && !L->bossMusicByVo) {
                    XGM2_setLoopNumber(-1);
                    playMusicVol(L->bossMusic, L->bossMusicVol);
                }
                L->bossStart(cameraX, L->levelW);
            }
        }
        if (bossStarted) {
            if (!L->bossUpdate || L->bossUpdate(pls, nPl, cameraX)) {
                win = TRUE;
                running = FALSE;
            }
        }

        // --- Fondo -----------------------------------------------------------
        {
            // (12/10) Con el fondo corriendo solo se pasa el scroll u16 tal
            // cual (stage_bg lo trata como u16 con la imagen repetida).
            s16 bgX = L->autoScrollQ ? (s16)stageScroll : cameraX;
            sbgUpdate(bgX);
            fgUpdate(cameraX);
            fgTopUpdate(cameraX);
            if (L->bands) bandsUpdate(bgX);    // (22/10) parallax
            applyScroll(bgX, DMA_QUEUE);
        }

        playerBadgeUpdate(pls, nPl, cameraX, stageCamY);   // (12/11)
        heapGuardFix();                 // (24/11) ver heap_guard.h
        cpuMeterTick(hudPl);
        sprUpdateSafe();                // (20/12) SPR_update sin cuadros "de otro sprite" (enemy.h)
        stageLastDma = DMA_getQueueTransferSize();   // (17/12) lo pide dojo_props (reparacion de sprites fijos)
        SYS_doVBlankProcess();
    }

    if (win && !allOut) {
        for (u8 k = 0; k < nPl; k++) playerPersistSave(pls[k]);
        // (20/11) noClearMusic: la musica (el stage clear del skate) NO se toca: sigue por la cutscene (ver clearSceneEx abajo)
        // (28/11) victoryMusic: el Cowabunga ya arranco music_scene_clear2; igual que noClearMusic, no se pisa con el jingle
        // ni se espera: sigue por la cutscene (cada una la deja terminar o la apaga con su fundido)
        const bool keepClr = (bool)(L->noClearMusic || victoryMusic);
        if (!keepClr) { XGM2_stop(); XGM2_setLoopNumber(0); }
        if (!keepClr) {            // (09/11) el skate salta directo a la cutscene
            playMusicVol(music_scene_clear, VOL_MUSIC_CLEAR);
            u16 hold = (IS_PAL_SYSTEM ? 50 : 60) * STAGE_CLEAR_SECS;
            while (hold > 0) { hold--; SYS_doVBlankProcess(); }
            XGM2_stop();
        }
        if (!keepClr) XGM2_setLoopNumber(-1);
    }

    stageScriptMask = 0;
    hurryRelease();
    shurikenReleaseAll();
    boomerangReleaseAll();
    splashRelease();
    sbgSetWrap(FALSE);                 // (12/10)
    playerSkateLift = 0;
    enemySkateMode  = FALSE;
    if (L->levelRelease) L->levelRelease();
    if (L->bossRelease) L->bossRelease();
    VDP_setTextPriority(0);
    VDP_setTextPalette(PAL0);
    VDP_setTextPlane(BG_A);
    clearSceneEx((bool)(win && !allOut && (L->noClearMusic || victoryMusic)));   // tambien vuelve el scroll a modo plano y el HUD a BG_A
                                                               // (20/11) con noClearMusic la musica sigue a la cutscene
    stageCamY = 0;
    stageAOffX = 0; stageAOffY = 0;    // (21/10)
    pauseSetVScroll(0);
    cur = NULL;
    if (jump != PAUSE_NO_JUMP) return jump;
    if (win && !allOut) return L->nextScene;
    return SCENE_GAME_OVER;
}

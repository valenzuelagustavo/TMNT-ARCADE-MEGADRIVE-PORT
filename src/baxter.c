#include "baxter.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "boss_vo.h"
#include "difficulty.h"  // (20/10) vida segun jugadores
#include "audio.h"    // hit_turtles, foot_soldier_explode, mouser_hit_sfx
#include "enemy.h"    // sprVramFits / sprDefragLock (30/09)
#include "sfx_mix.h"

// (03/11) Hojas de la cloaca (res/level3_1.res), para el Mouser prendido.
extern const SpriteDefinition sewer_mouser;
extern const SpriteDefinition sewer_mouser_latch;

// ===========================================================================
// BAXTER + RATAS — ver baxter.h
// ===========================================================================
// La nave vuela en una Lissajous sobre la arena y suelta un Mouser cada
// BAXTER_DROP_T; no ataca. Los Mousers persiguen (los dos primeros) o
// deambulan, y saltan a morder: se PRENDEN de la tortuga hasta que zafa.
// ===========================================================================

static s16 xabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 xclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

// Seno de tabla: fase 0..255 = una vuelta, resultado -256..256.
static const u8 bxQuarter[65] = {
    0, 6, 13, 19, 25, 31, 38, 44, 50, 56, 62, 68, 74, 80, 86, 92, 98, 104,
    109, 115, 121, 126, 132, 137, 142, 147, 152, 157, 162, 167, 172, 177, 181,
    185, 190, 194, 198, 202, 206, 209, 213, 216, 220, 223, 226, 229, 231, 234,
    237, 239, 241, 243, 245, 247, 248, 250, 251, 252, 253, 254, 255, 255, 255,
    255, 255
};
// (12/10) Sin uso desde el vuelo por grilla (era de la Lissajous).
static s16 bxSin(u8 ph) {
    u8 q = (u8)(ph & 63);
    switch (ph >> 6) {
        case 0:  return (s16)bxQuarter[q];
        case 1:  return (s16)bxQuarter[64 - q];
        case 2:  return (s16)-bxQuarter[q];
        default: return (s16)-bxQuarter[64 - q];
    }
}

static s16 bxStep(u8* acc, u16 q) {
    u16 t = (u16)(*acc + q);
    *acc = (u8)(t & 0xFF);
    return (s16)(t >> 8);
}

// El jugador EN JUEGO mas cercano en X; si no queda ninguno, el P1.
static Player* nearestPlayer(Player** pls, u8 nPl, s16 x) {
    Player* best = pls[0];
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = xabs((s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2 - x));
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

// ---------------------------------------------------------------------------
// RATAS (MOUSERS)
// ---------------------------------------------------------------------------
typedef enum {
    RAT_INACTIVE, RAT_FALL, RAT_WALK, RAT_PAUSE, RAT_JUMP, RAT_LATCH,
    RAT_HURT, RAT_DEAD, RAT_BOOM,
    RAT_LEDGE                     // (16/12) salto entre los dos pisos del escalon (cloaca)
} RatState;

typedef struct {
    Sprite*  sprite;
    RatState state;
    s16      x;            // centro (mundo)
    s16      y;            // pies (lane)
    s16      z;            // altura (caida y salto), solo visual
    s16      zThrow;       // (18/10) altura al salir despedida: cae en arco desde ahi
    s8       dir;
    u16      timer;
    u8       accX, accY, accZ;
    s16      landY;        // lane donde aterriza al caer de la nave
    s16      goX, goY;     // destino al deambular
    u8       chaser;       // persigue a la tortuga (las dos primeras)
    u8       anim;
    Player*  victim;       // a quien esta mordiendo
    u16      drain;        // frames hasta la proxima barra que saca
    Sprite*  boomSprite;
    const SpriteDefinition* boomDef;   // (13/10) la de Baxter o la de la cloaca
    Sprite*  latchSprite;              // (03/11) Mouser prendido del brazo (3 poses)
    const SpriteDefinition* latchDef;  //   NULL: usa la pose del salto de siempre
    u8       boomFrame;
    u8       boomTick;
    u8       arcade;       // (09/11) Mouser de la cloaca / fabrica: IA del arcade (ratArcadeMove)
    u8       aiPh;         //   fase: RA_CHASE / RA_CREEP / RA_SIT / RA_BACK
    u16      aiT;
    u8       fierce;       // (22/11b) Mouser del jefe: caza a la tortuga sin parar (mas rapido, nunca se sienta)
    u16      leapQ;        // (22/11) salto del jefe Mouser: avance horizontal (Q8) mientras cae; 0 = cae derecho
    s16      ly0, ly1;     // (16/12) RAT_LEDGE: Y de pies de salida y de llegada
    u8       lgUp;         //   1 = sube al piso de arriba
    u8       lgCd;         //   cuadros sin volver a cruzar el escalon despues de aterrizar
    u8       landSfx;      // (27/11) suena mouser_landing al tocar el piso (30/11: TODOS los Mousers que caen: huecos, nave de Baxter, salto del jefe)
} BaxterRat;

static BaxterRat rats[MAX_BAXTER_RATS];
static s16 ratLaneTop, ratLaneBot;
// (16/12) ESCALON de la cloaca (ver stage_level.c): pies <= ratLedgeTop = piso de arriba, >= ratLedgeBot = piso de abajo; la banda de
// en medio es la cara del escalon, donde no se puede estar parado. Antes los Mousers la cruzaban caminando como si el terreno fuera
// plano; ahora saltan (baja / sube). 0 = sin escalon (los demas niveles).
static s16 ratLedgeTop, ratLedgeBot;
#define RAT_LEDGE_T        18     // duracion del salto entre pisos (cuadros)
#define RAT_LEDGE_HOP_DN   10     // altura extra del arco al bajar
#define RAT_LEDGE_HOP_UP   14     // ... y al subir
#define RAT_LEDGE_CD       24     // despues de aterrizar no vuelve a cruzar por un rato (evita el vaiven si la tortuga esta en el aire sobre la cara)
static s16 ratArenaL, ratArenaR;

// ALTURAS DE VUELO: todo es la Y del BORDE DE ARRIBA del frame (72 px), en
// mundo. El piso de la arena (laneBot de baxterSpawn) fija el tope, asi la
// nave baja por encima del agua del canal.
// (14/10) Las alturas se miden EN PANTALLA (la camara de la cloaca sube y
// baja con las tortugas): arriba de todo el borde de la nave queda justo
// debajo del HUD y abajo de todo la nave toca el agua, como en el arcade
// (antes eran Y de mundo fijas, 44..152, y con la camara arriba volaba solo
// por la mitad de abajo de la pantalla).
#define BAXTER_SCR_TOP      26      // fila de arriba: borde de la nave en pantalla
#define BAXTER_SCR_BOT     146      // fila de abajo (la nave termina en 218)
#define BAXTER_Y_MIN   ((s16)(stageCamY + BAXTER_SCR_TOP))
static s16 bxYMaxW(void) { return (s16)(stageCamY + BAXTER_SCR_BOT); }
#define bxYMax bxYMaxW()

void baxterRatInitAll(void) {
    ratLedgeTop = ratLedgeBot = 0;       // (16/12)
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        rats[i].state      = RAT_INACTIVE;
        rats[i].sprite     = NULL;
        rats[i].boomSprite = NULL;
        rats[i].latchSprite = NULL;
        rats[i].latchDef   = NULL;
        rats[i].victim     = NULL;
        rats[i].boomDef    = &rat_boom;
        rats[i].arcade     = 0;
    }
}

// Ratas que todavia tienen algo en pantalla (vivas O explotando). La usa el
// fin de la pelea: sin esto el nivel terminaba con la explosion de una rata a
// medio hacer y quedaba congelada durante el jingle.
u16 baxterRatBusyCount(void) {
    u16 n = 0;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++)
        if (rats[i].state != RAT_INACTIVE) n++;
    return n;
}

u16 baxterRatAliveCount(void) {
    u16 n = 0;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++)
        if (rats[i].state != RAT_INACTIVE && rats[i].state != RAT_BOOM &&
            rats[i].state != RAT_DEAD) n++;
    return n;
}

static u16 ratChaserCount(void) {
    u16 n = 0;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++)
        if (rats[i].chaser && rats[i].state != RAT_INACTIVE &&
            rats[i].state != RAT_BOOM && rats[i].state != RAT_DEAD &&
            rats[i].state != RAT_HURT) n++;
    return n;
}

static void ratSetAnim(BaxterRat* r, u8 a, bool loop) {
    if (r->anim == a || !r->sprite) return;
    r->anim = a;
    SPR_setAutoAnimation(r->sprite, TRUE);
    SPR_setAnim(r->sprite, a);
    SPR_setAnimationLoop(r->sprite, loop);
}

// Caminatas de DOS filas (frente 0-1, costado 2-3): cada fila corre una vez y
// se pasa a la otra. 'base' es la primera fila (FRONT_A / SIDE_A).
static void ratSetWalk2(BaxterRat* r, u8 base) {
    if (r->anim == base || r->anim == (u8)(base + 1)) return;
    ratSetAnim(r, base, FALSE);
}

// Un frame de las caminatas de dos filas: al terminar una mitad, la otra.
static void ratWalk2Step(BaxterRat* r) {
    if (!r->sprite) return;
    u8 a = r->anim;
    if (a != RAT_ANIM_FRONT_A && a != RAT_ANIM_FRONT_B &&
        a != RAT_ANIM_SIDE_A  && a != RAT_ANIM_SIDE_B) return;
    if (!SPR_isAnimationDone(r->sprite)) return;
    ratSetAnim(r, (u8)(a ^ 1), FALSE);     // A <-> B (filas pares/impares)
}

static void ratRender(BaxterRat* r, s16 camX) {
    if (!r->sprite) return;
    SPR_setHFlip(r->sprite, (r->dir < 0));
    SPR_setPosition(r->sprite, r->x - camX - RAT_FRAME_W / 2, r->y - 36 - r->z - stageCamY);
    SPR_setDepth(r->sprite, (r->state == RAT_LATCH) ? (s16)(-(r->y) - 2) : (s16)-(r->y));
}

static void ratStartBoom(BaxterRat* r, s16 camX) {
    r->state     = RAT_BOOM;
    r->boomFrame = 0;
    r->boomTick  = 0;
    r->timer     = 0;
    if (r->sprite) { SPR_releaseSprite(r->sprite); r->sprite = NULL; }
    if (!r->boomSprite)
        r->boomSprite = SPR_addSprite(r->boomDef ? r->boomDef : &rat_boom, -40, -40,
                                      TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (r->boomSprite) {
        SPR_setAutoAnimation(r->boomSprite, FALSE);
        SPR_setAnimAndFrame(r->boomSprite, 0, 0);
        SPR_setPosition(r->boomSprite, r->x - camX - 16, r->y - 36 - stageCamY);
        SPR_setDepth(r->boomSprite, -(r->y));
    }
}

// (03/11) MOUSER PRENDIDO DEL BRAZO, como el arcade (3 capturas): la tortuga
// muestra ANIM_MOUSER_BITE (frame = heldFrame, avanza con el mash) y el Mouser
// es un sprite aparte (sewer_mouser_latch / baxter_rat_latch, 48x40, 3 frames) pegado a la celda
// de la tortuga. LATCH_OX/OY = esquina del Mouser en la celda de 104x104 sin
// espejar (de tools/gen_sewer_mouser_latch.py, medidas sobre Mike); CHAR_DX =
// cuanto se corre el arte de la mordida en cada hoja (Leo y Don lo dibujan
// 12/8/5 px mas a la derecha que Mike y Raph). El arte mira a la IZQUIERDA:
// con la rata a la derecha todo se espeja (la celda se espeja entera: la
// esquina izquierda del sprite espejado queda en 56 - ox).
static const s16 latchOX[3] = { -18, -15, -5 };
static const s16 latchOY[3] = {  21,  50, 53 };
static const s16 latchCharDX[4][3] = { { 12, 8, 5 }, { 0, 0, 0 }, { 12, 8, 5 }, { 0, 0, 0 } };

static void ratLatchOff(BaxterRat* r) {
    if (r->latchSprite) { SPR_releaseSprite(r->latchSprite); r->latchSprite = NULL; }
    if (r->sprite) SPR_setVisibility(r->sprite, VISIBLE);
}

// TRUE si dibujo el Mouser prendido; FALSE: se queda con la pose del salto.
static bool ratLatchShow(BaxterRat* r, Player* p) {
    if (!r->latchDef || !playerHasBiteAnim(p)) return FALSE;
    if (!r->latchSprite) {
        if (!sprVramFits(r->latchDef->maxNumTile)) return FALSE;
        r->latchSprite = SPR_addSprite(r->latchDef, -64, -64,
                                       TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!r->latchSprite) return FALSE;
        SPR_setAutoAnimation(r->latchSprite, FALSE);
        if (r->sprite) SPR_setVisibility(r->sprite, HIDDEN);
    }
    bool flip = (r->dir < 0);                 // rata a la derecha
    playerMouserFace(p, flip);
    u8 f = (u8)(p->heldFrame % 3);
    u8 c = (p->charIndex < 4) ? p->charIndex : 0;
    s16 ox = (s16)(latchOX[f] + latchCharDX[c][f]);
    s16 cx = (s16)(p->x - p->cameraOffsetX);
    s16 cy = (s16)(p->y - PLAYER_FOOT_OFFSET - stageCamY);
    SPR_setFrame(r->latchSprite, f);
    SPR_setHFlip(r->latchSprite, flip);
    SPR_setPosition(r->latchSprite, (s16)(cx + (flip ? (56 - ox) : ox)), (s16)(cy + latchOY[f]));
    SPR_setDepth(r->latchSprite, (s16)(-(p->y) - 2));   // por delante de la tortuga
    return TRUE;
}

// Suelta a la tortuga si la estaba mordiendo.
static void ratLetGo(BaxterRat* r) {
    ratLatchOff(r);
    if (r->victim && playerIsGrabbed(r->victim)) playerReleaseGrab(r->victim);
    r->victim = NULL;
}

static void ratKill(BaxterRat* r) {
    ratLetGo(r);
    if (r->state == RAT_LEDGE) r->y = r->ly1;   // (16/12) a medio salto: cae donde iba
    r->state = RAT_DEAD;
    r->timer = 0;
    r->z     = 0;
    ratSetAnim(r, RAT_ANIM_DEAD, FALSE);   // tirada en el piso hasta explotar
    sfxBoom(12);
}

// Golpeada: sale despedida y despues muere (un golpe la mata).
static void ratFling(BaxterRat* r, s8 dir) {
    ratLetGo(r);
    r->state = RAT_HURT;
    r->timer = 0;
    r->dir   = (s8)-dir;                 // mira hacia quien le pego
    r->accX  = 0;
    r->zThrow = (r->z > 0) ? r->z : 0;   // (18/10) desde el brazo: cae en arco
    ratSetAnim(r, RAT_ANIM_HURT, FALSE);
}

static bool ratCanBeHit(const BaxterRat* r) {
    return (r->state == RAT_WALK || r->state == RAT_PAUSE || r->state == RAT_JUMP);
}

static void ratPickSpot(BaxterRat* r) {
    s16 w = (s16)(ratArenaR - ratArenaL - 40);
    s16 h = (s16)(ratLaneBot - ratLaneTop);
    r->goX = (s16)(ratArenaL + 20 + ((w > 0) ? (s16)(random() % (u16)w) : 0));
    r->goY = (s16)(ratLaneTop + ((h > 0) ? (s16)(random() % (u16)h) : 0));
}

static void ratToWalk(BaxterRat* r) {
    r->state = RAT_WALK;
    r->timer = 0;
    r->z = 0;
    r->leapQ = 0;                                   // (22/11)
    // (fierce se queda: lo pone baxterRatSpawnLeap y la rata no cambia de duenio hasta morir)
    if (!r->chaser) ratPickSpot(r);
    ratSetWalk2(r, RAT_ANIM_SIDE_A);
}

// Sale de la panza de la nave y baja derecho.
// (27/11) El golpe del Mouser al aterrizar (mouser_landing_sfx): CH2 prio 9 (por debajo de las explosiones, 12, y las
// voces, 15; por encima de los loops, 6); si CH2 esta ocupado con algo mas fuerte, prueba por CH3.
static void ratLandSfx(void) {
    if (!XGM2_playPCMEx(mouser_landing_sfx, sizeof(mouser_landing_sfx), SOUND_PCM_CH2, 9, TRUE, FALSE))
        XGM2_playPCMEx(mouser_landing_sfx, sizeof(mouser_landing_sfx), SOUND_PCM_CH3, 9, TRUE, FALSE);
}

static void ratSpawnFromShip(s16 x, s16 shipTop, s16 groundY) {
    // Tambien la VRAM de sprites: sin lugar para la rata (y despues su
    // explosion), no sale.
    if (!sprVramFits(baxter_rat.maxNumTile)) return;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        BaxterRat* r = &rats[i];
        if (r->state != RAT_INACTIVE) continue;
        r->sprite = SPR_addSprite(&baxter_rat, -60, -60,
                                  TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!r->sprite) return;
        r->state = RAT_FALL;
        r->boomDef = &rat_boom;
        r->latchDef = &baxter_rat_latch; r->latchSprite = NULL;   // (06/12) las de la nave: ahora mordida alineada (antes (03/11) pose del salto)
        r->x     = x;
        // (14/10) Sale de la PORTEZUELA (la panza de la nave) y cae derecho a
        // una lane por debajo de ella: antes la lane era al azar en toda la
        // franja y, con la nave baja, la rata aparecia de golpe mas arriba
        // ("salen de arriba del nivel").
        s16 belly = (s16)(shipTop + BAXTER_FRAME_H - 12);
        // (17/11) La nave vuela alto: la rata cae derecho hasta el piso, a una lane cerca de la SOMBRA
        // (groundY), no en cualquier lane por debajo de la panza.
        s16 lo = (s16)(groundY - 24);
        if (lo < belly + 4) lo = (s16)(belly + 4);
        if (lo < ratLaneTop) lo = ratLaneTop;
        if (lo > ratLaneBot) lo = ratLaneBot;
        s16 span = (s16)(ratLaneBot - lo);
        if (span > 40) span = 40;
        r->landY = (s16)(lo + ((span > 0) ? (s16)(random() % (u16)(span + 1)) : 0));
        r->y     = r->landY;
        r->z     = (s16)(r->landY - belly);
        if (r->z < 0) r->z = 0;
        r->dir   = -1;
        r->timer = 0;
        r->accX = r->accY = r->accZ = 0;
        r->anim  = 0xFF;
        r->victim = NULL;
        r->chaser = (ratChaserCount() < RAT_CHASERS) ? 1 : 0;
        r->leapQ = 0; r->fierce = 0;           // (22/11)
        r->landSfx = 1;                        // (30/11) los de la nave de Baxter (final de la cloaca) tambien suenan al aterrizar
        ratSetAnim(r, RAT_ANIM_JUMP, FALSE);   // baja en la pose del salto
        if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
        return;
    }
}

// (13/10) Una rata que no viene de la nave: los Mousers que salen de los
// huecos de la pared de la cloaca. Aparece en (x, landY) a 'fallZ' de altura
// (la boca del hueco) y cae en la pose del salto. def/boomDef: su hoja y su
// explosion (en la cloaca, pasadas a la paleta del blanco).
bool baxterRatSpawnAt(const SpriteDefinition* def, const SpriteDefinition* boomDef,
                      s16 x, s16 landY, s16 fallZ, bool landSfx) {
    if (!sprVramFits(def->maxNumTile)) return FALSE;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        BaxterRat* r = &rats[i];
        if (r->state != RAT_INACTIVE) continue;
        r->sprite = SPR_addSprite(def, -60, -60, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!r->sprite) return FALSE;
        r->state   = RAT_FALL;
        r->boomDef = boomDef;
        r->latchSprite = NULL;
        r->latchDef = (def == &sewer_mouser) ? &sewer_mouser_latch : NULL;   // (03/11)
        r->x = x; r->y = landY; r->landY = landY;
        r->z = (fallZ > 0) ? fallZ : 0;
        r->dir = -1; r->timer = 0;
        r->accX = r->accY = r->accZ = 0;
        r->anim = 0xFF; r->victim = NULL;
        // (03/11) Los Mousers de la cloaca y la fabrica SIEMPRE persiguen a la
        // tortuga (antes solo las dos primeras: el resto deambulaba por
        // puntos al azar y se quedaba caminando perdido). Las ratas de la nave
        // de Baxter siguen con RAT_CHASERS.
        r->chaser = 1;
        r->leapQ = 0; r->fierce = 0;       // (22/11)
        r->landSfx = landSfx ? 1 : 0;      // (27/11)
        r->arcade = 1;                     // (09/11)
        r->aiPh = 0; r->aiT = (u16)(random() % 240); r->goX = 0x7FFF;   // RA_CHASE
        // (16/10) Primero sale del hueco caminando (fila 8, 3 poses a mano) y
        // recien despues cae en la pose del salto (ver RAT_FALL).
        ratSetAnim(r, RAT_ANIM_EMERGE, FALSE);
        if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
        return TRUE;
    }
    return FALSE;
}

// (22/11) Mouser que SALTA de la boca del jefe Mouser (Mega Mode, mouser_boss.c): sale ya en la pose del
// salto (sin la animacion del hueco) desde (x, landY) a 'z' de altura, avanzando 'dir' * vxQ (Q8) mientras
// cae; al tocar el piso pasa a la IA de siempre (persigue a la tortuga). FALSE si no hay VRAM / lugar.
bool baxterRatSpawnLeap(const SpriteDefinition* def, const SpriteDefinition* boomDef,
                        s16 x, s16 landY, s16 z, s8 dir, u16 vxQ) {
    if (!sprVramFits(def->maxNumTile)) return FALSE;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        BaxterRat* r = &rats[i];
        if (r->state != RAT_INACTIVE) continue;
        r->sprite = SPR_addSprite(def, -60, -60, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!r->sprite) return FALSE;
        r->state   = RAT_FALL;
        r->boomDef = boomDef;
        r->latchSprite = NULL;
        r->latchDef = (def == &sewer_mouser) ? &sewer_mouser_latch : NULL;
        r->x = x; r->y = landY; r->landY = landY;
        r->z = (z > 0) ? z : 1;
        r->dir = dir; r->timer = 0;
        r->accX = r->accY = r->accZ = 0;
        r->anim = 0xFF; r->victim = NULL;
        r->chaser = 1;
        r->landSfx = 1;                    // (30/11) el salto del jefe Mouser suena igual que los de la cloaca
        r->arcade = 1;
        r->aiPh = 0; r->aiT = (u16)(random() % 240); r->goX = 0x7FFF;
        r->leapQ = vxQ; r->fierce = 1;
        ratSetAnim(r, RAT_ANIM_JUMP, FALSE);
        if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
        return TRUE;
    }
    return FALSE;
}

void baxterRatSetArena(s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot) {
    ratArenaL = arenaLeft; ratArenaR = arenaRight;
    ratLaneTop = laneTop;  ratLaneBot = laneBot;
    ratLedgeTop = ratLedgeBot = 0;       // (16/12) el nivel que tenga escalon lo pone despues (baxterRatSetLedge)
}

void baxterRatSetLedge(s16 top, s16 bot) { ratLedgeTop = top; ratLedgeBot = bot; }

// (16/12) El Mouser (WALK) acaba de mover su Y de yPrev a r->y: si entro a la cara del escalon, en vez de caminarla salta al otro
// piso (usa la fila del salto de ataque). Solo donde hay vereda (el tope del terreno en esa X es el de arriba): mas alla, en el
// tramo diagonal del fondo del canal, no hay dos pisos.
static void ratLedgeCheck(BaxterRat* r, s16 yPrev, BaxterTopAtFn topAt) {
    const s16 lt = ratLedgeTop, lb = ratLedgeBot;
    if (lb <= lt) return;
    if (topAt && topAt(r->x) > lt) return;                 // sin piso de arriba en esta X
    if (r->y <= lt || r->y >= lb) return;                  // sigue en un piso
    if (r->lgCd) { r->y = (yPrev <= lt) ? lt : lb; return; }   // recien aterrizo: se queda en el borde
    const bool down = (yPrev <= lt);
    r->state = RAT_LEDGE;
    r->timer = 0;
    r->lgUp  = down ? 0 : 1;
    r->ly0   = down ? lt : lb;
    r->ly1   = down ? lb : lt;
    r->y     = r->ly0;
    r->z     = 0;
    r->leapQ = 0;
    ratSetAnim(r, RAT_ANIM_JUMP, FALSE);
    if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
}

static void ratStartJump(BaxterRat* r, s8 dir) {
    r->state = RAT_JUMP;
    r->dir   = dir;
    r->timer = 0;
    r->accX  = 0;
    r->anim  = 0xFF;
    ratSetAnim(r, RAT_ANIM_JUMP, FALSE);
    if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
}

// ---------------------------------------------------------------------------
// (09/11) IA DEL MOUSER DEL ARCADE (kind 4E, enemy_mouser_*): corre hacia su tortuga a 0xC0
// (0,75 px/f) apuntando cada 8 frames, un rato al azar (< 240 frames) o hasta quedar a 0x3E;
// ahi se arrima de costado a 0x80 (0,5 px/f) hasta 0x20 al lado y muerde (salta) a 0x30 o
// menos; si se le acaba el rato se sienta 120 frames y vuelve a correr. Con la tortuga en el
// piso se aleja 32 frames y se queda sentada esperando. Las ratas de la nave de Baxter siguen
// con lo suyo (no son Mousers).
// ---------------------------------------------------------------------------
enum { RA_CHASE = 0, RA_CREEP, RA_SIT, RA_BACK };
#define RA_CHASE_Q    192
#define RA_CREEP_Q    128
#define RA_CLOSE_DX    62
#define RA_SIDE_DX     32
#define RA_BITE_DX     48
#define RA_SIT_T      120
#define RA_BACK_T      32

static void ratSit(BaxterRat* r, u16 t) {
    r->aiPh = RA_SIT; r->aiT = t;
    ratSetAnim(r, RAT_ANIM_SIDE_A, FALSE);
    if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
    r->anim = 0xFF;
}

static void ratMoveTo(BaxterRat* r, s16 gx, s16 gy, u16 q) {
    s16 sx = bxStep(&r->accX, q);
    s16 sy = bxStep(&r->accY, q);
    if (gx > r->x)      { r->x += (gx - r->x < sx) ? gx - r->x : sx; }
    else if (gx < r->x) { r->x -= (r->x - gx < sx) ? r->x - gx : sx; }
    if (gy > r->y)      r->y += (gy - r->y < sy) ? gy - r->y : sy;
    else if (gy < r->y) r->y -= (r->y - gy < sy) ? r->y - gy : sy;
    if (gy < r->y - 8 && xabs(gx - r->x) < 8) ratSetAnim(r, RAT_ANIM_WALK_UP, TRUE);
    else                                      ratSetWalk2(r, RAT_ANIM_SIDE_A);
    ratWalk2Step(r);
}

static bool ratNoRetreat;                        // (03/12) ver baxterRatNoRetreat (baxter.h)
void baxterRatNoRetreat(bool on) { ratNoRetreat = on; }

static void ratArcadeMove(BaxterRat* r, Player* tgt) {
    const u16 qChase = r->fierce ? 352 : RA_CHASE_Q, qCreep = r->fierce ? 256 : RA_CREEP_Q;   // (22/11b)
    s16 px = (s16)(getPlayerWorldX(tgt) + PLAYER_SPRITE_W / 2), py = getPlayerY(tgt);
    s16 dX = (s16)(px - r->x), dY = (s16)(py - r->y);
    s8  side = (r->x >= px) ? 1 : -1;            // de que lado de la tortuga esta
    const bool canHit = playerCanBeHitRaw(tgt);   // (01/12) Raw: con el codigo de invencibilidad no se retiran
    // (23/11) Los Mousers del jefe NO se retiran: "down" (la tortuga no se puede golpear: saltando, con
    // invulnerabilidad, en un especial...) hacia que retrocedieran y se quedaran sentados mientras jugaba, que es
    // justo cuando mas hay que perseguirla. Ahora siguen pegados a ella y solo muerden cuando se puede.
    bool down = !canHit && !playerIsGrabbed(tgt);
    const bool noRetreat = (bool)(r->fierce || ratNoRetreat);   // (03/12) con Baxter tampoco se retiran
    if (noRetreat) down = FALSE;
    // Muerde: en su lane y a 0x30 o menos.
    if (!down && (canHit || !noRetreat) && r->aiPh != RA_SIT && xabs(dY) <= RAT_ATK_DY + 1 && xabs(dX) <= RA_BITE_DX &&
        !playerIsGrabbed(tgt)) {
        ratStartJump(r, (dX >= 0) ? 1 : -1);
        return;
    }
    if (down && r->aiPh != RA_BACK && r->aiPh != RA_SIT) { r->aiPh = RA_BACK; r->aiT = RA_BACK_T; }
    switch (r->aiPh) {
    case RA_CHASE:
        // Apunta cada 8 frames (goX/goY) y va derecho a 0,75 px/f.
        if (r->fierce || (r->aiT & 7) == 0 || r->goX == 0x7FFF) { r->goX = px; r->goY = py; }
        r->dir = (dX >= 0) ? 1 : -1;
        ratMoveTo(r, r->goX, r->goY, qChase);
        if (xabs(dX) < RA_CLOSE_DX) { r->aiPh = RA_CREEP; break; }
        if (r->fierce) break;                        // (22/11b) los del jefe nunca se sientan
        if (r->aiT) r->aiT--; else ratSit(r, RA_SIT_T);
        break;
    case RA_CREEP:
        r->dir = (dX >= 0) ? 1 : -1;
        ratMoveTo(r, (s16)(px + side * RA_SIDE_DX), py, qCreep);
        if (xabs(dX) > RA_CLOSE_DX + 40) { r->aiPh = RA_CHASE; r->aiT = (u16)(random() % 240); r->goX = 0x7FFF; }
        break;
    case RA_BACK:
        r->dir = (s8)side;                           // se aleja de la tortuga
        ratMoveTo(r, (s16)(r->x + side * 8), r->y, qChase);
        if (r->aiT) r->aiT--; else ratSit(r, 1);
        break;
    default:                                         // RA_SIT
        r->dir = (dX >= 0) ? 1 : -1;
        if (down) break;                             // espera a que se levante
        if (r->fierce) r->aiT = 0;
        if (r->aiT) r->aiT--;
        else { r->aiPh = RA_CHASE; r->aiT = (u16)(random() % 240); r->goX = 0x7FFF; }
        break;
    }
}

void baxterRatUpdateAll(Player** pls, u8 nPl, s16 camX, BaxterTopAtFn topAt) {
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        BaxterRat* r = &rats[i];
        if (r->state == RAT_INACTIVE) continue;
        r->timer++;
        const s16 yPrev = r->y;       // (16/12) para detectar que entro a la cara del escalon
        if (r->lgCd) r->lgCd--;
    switch (r->state) { case RAT_WALK: case RAT_PAUSE: case RAT_JUMP: case RAT_LATCH: case RAT_HURT: cpuAllyTarget(r->x, r->y, 0); break; default: break; }   // (03/12) co-op CPU

        switch (r->state) {

        case RAT_FALL:
            if (r->anim == RAT_ANIM_EMERGE) {       // saliendo del hueco
                u16 f = (u16)(r->timer / RAT_EMERGE_TICKS);
                if (f < 3) {
                    if (r->sprite) SPR_setFrame(r->sprite, (s16)f);
                    break;
                }
                ratSetAnim(r, RAT_ANIM_JUMP, FALSE);
                if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
            }
            if (r->leapQ) r->x = (s16)(r->x + r->dir * bxStep(&r->accX, r->leapQ));   // (22/11)
            r->z -= bxStep(&r->accZ, RAT_FALL_Q);
            if (r->z <= 0) {
                if (r->landSfx) { r->landSfx = 0; ratLandSfx(); }   // (27/11)
                ratToWalk(r);
            }
            break;

        case RAT_WALK:
        case RAT_PAUSE: {
            Player* tgt = nearestPlayer(pls, nPl, r->x);
            if (r->arcade) { r->state = RAT_WALK; ratArcadeMove(r, tgt); break; }   // (09/11)
            s16 dX = (s16)(getPlayerWorldX(tgt) + PLAYER_SPRITE_W / 2 - r->x);
            s16 dY = (s16)(getPlayerY(tgt) - r->y);
            // Ataque: alineada con la tortuga y cerca -> salto con mordida.
            if (xabs(dY) <= RAT_ATK_DY && xabs(dX) <= RAT_ATK_DX &&
                !playerIsGrabbed(tgt) && playerCanBeHit(tgt)) {
                ratStartJump(r, (dX >= 0) ? 1 : -1);
                break;
            }
            if (r->state == RAT_PAUSE) {
                if (r->timer >= RAT_PAUSE_T) ratToWalk(r);
                break;
            }
            s16 gx, gy;
            if (r->chaser) {
                // Se pone en su lane y se acerca hasta RAT_ATK_DX.
                gx = (xabs(dX) > RAT_ATK_DX) ? (s16)(r->x + dX) : r->x;
                gy = (s16)(r->y + dY);
            } else {
                gx = r->goX; gy = r->goY;
            }
            s16 sx = bxStep(&r->accX, RAT_WALK_Q);
            s16 sy = bxStep(&r->accY, RAT_WALK_Q);
            if (gx > r->x)      { r->x += (gx - r->x < sx) ? gx - r->x : sx; r->dir = 1; }
            else if (gx < r->x) { r->x -= (r->x - gx < sx) ? r->x - gx : sx; r->dir = -1; }
            if (gy > r->y)      r->y += (gy - r->y < sy) ? gy - r->y : sy;
            else if (gy < r->y) r->y -= (r->y - gy < sy) ? r->y - gy : sy;
            if (r->chaser) r->dir = (dX >= 0) ? 1 : -1;
            if (!r->chaser && r->x == gx && r->y == gy) {
                r->state = RAT_PAUSE;           // llego: se queda quieta un rato
                r->timer = 0;
                ratSetAnim(r, RAT_ANIM_SIDE_A, FALSE);
                if (r->sprite) { SPR_setAutoAnimation(r->sprite, FALSE); SPR_setFrame(r->sprite, 0); }
                r->anim = 0xFF;
                break;
            }
            // Hacia arriba (fila 4) SOLO si va hacia arriba; si no, la
            // caminata de costado (filas 2-3).
            if (gy < r->y - 8 && xabs(gx - r->x) < 8) ratSetAnim(r, RAT_ANIM_WALK_UP, TRUE);
            else                                      ratSetWalk2(r, RAT_ANIM_SIDE_A);
            ratWalk2Step(r);
            break;
        }

        case RAT_JUMP: {
            // Salta hacia adelante: la primera mitad sube y la segunda baja y
            // muerde. La fila del salto (7 frames) repartida en lo que dura.
            r->x += r->dir * bxStep(&r->accX, RAT_JUMP_Q);
            u16 t = r->timer;
            r->z = (s16)((4 * RAT_JUMP_H * t * (RAT_JUMP_T - t)) / (RAT_JUMP_T * RAT_JUMP_T));
            if (r->z < 0) r->z = 0;
            if (r->sprite) {
                u16 f = (u16)((t * RAT_JUMP_FRAMES) / (RAT_JUMP_T + 1));
                if (f >= RAT_JUMP_FRAMES) f = RAT_JUMP_FRAMES - 1;
                SPR_setFrame(r->sprite, (s16)f);
            }
            if (t >= RAT_JUMP_T / 2) {
                for (u8 k = 0; k < nPl; k++) {
                    Player* p = pls[k];
                    if (!playerCanBeHit(p) || playerIsGrabbed(p)) continue;
                    if (xabs(getPlayerHurtCX(p) - r->x) > RAT_BITE_DX) continue;
                    if (xabs(getPlayerY(p) - r->y) > RAT_BITE_DY) continue;
                    playerMouserGrab(p);     // (18/10) mordida del brazo (mash)
                    if (!playerIsGrabbed(p)) continue;
                    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles),
                                   SOUND_PCM_CH3, 15, TRUE, FALSE);
                    r->state  = RAT_LATCH;
                    r->victim = p;
                    r->drain  = RAT_DRAIN_T;
                    r->timer  = 0;
                    break;
                }
                if (r->state == RAT_LATCH) break;
            }
            if (t >= RAT_JUMP_T) {
                // (09/11) El Mouser del arcade, si erra, aterriza y espera 16 frames.
                if (r->arcade) { r->state = RAT_WALK; r->z = 0; ratSit(r, 16); }
                else ratToWalk(r);
            }
            break;
        }

        case RAT_LEDGE: {
            // (16/12) Salto de un piso al otro: la Y de pies va de ly0 a ly1 mientras sube un arco (la hoja ya lo dibuja con la
            // fila del salto) y avanza un poco hacia donde mira. Mientras vuela no se la puede golpear.
            u16 t = r->timer;
            if (t >= RAT_LEDGE_T) {
                r->y = r->ly1; r->z = 0;
                if (!r->lgUp) ratLandSfx();
                r->lgCd = RAT_LEDGE_CD;
                r->state = RAT_WALK;
                r->anim = 0xFF;
                break;
            }
            r->y = (s16)(r->ly0 + (s16)(((s32)(r->ly1 - r->ly0) * (s32)t) / RAT_LEDGE_T));
            { s16 hop = r->lgUp ? RAT_LEDGE_HOP_UP : RAT_LEDGE_HOP_DN;
              r->z = (s16)((4 * hop * (s16)t * (s16)(RAT_LEDGE_T - t)) / (RAT_LEDGE_T * RAT_LEDGE_T)); }
            r->x += r->dir * bxStep(&r->accX, 256);
            if (r->sprite) {
                u16 f = (u16)((t * RAT_JUMP_FRAMES) / (RAT_LEDGE_T + 1));
                if (f >= RAT_JUMP_FRAMES) f = RAT_JUMP_FRAMES - 1;
                SPR_setFrame(r->sprite, (s16)f);
            }
            break;
        }

        case RAT_LATCH: {
            // Prendida de la tortuga: le saca una barra cada RAT_DRAIN_T. Se
            // suelta cuando la tortuga zafa (mash) o cae.
            Player* p = r->victim;
            if (!p || !playerIsGrabbed(p)) {
                // (18/10) La tortuga se la saco de encima: sale despedida
                // hacia AFUERA (el lado de la rata, -dir), cae del brazo al
                // piso en arco y muere. Antes salia con +dir, atravesando a
                // la tortuga.
                r->victim = NULL;
                ratFling(r, (s8)-r->dir);
                // (23/10) Sacarsela de encima tambien es pegarle: el mismo
                // golpe de los robots del latigo y los helicopteros.
                XGM2_playPCMEx(mouser_hit_sfx, sizeof(mouser_hit_sfx),
                               SOUND_PCM_CH3, 15, TRUE, FALSE);
                break;
            }
            r->x = (s16)(getPlayerHurtCX(p) - r->dir * RAT_LATCH_DX);
            r->y = getPlayerY(p);
            r->z = RAT_LATCH_Z;
            if (!ratLatchShow(r, p) && r->sprite)
                SPR_setFrame(r->sprite, RAT_JUMP_FRAMES - 1);
            if (--r->drain == 0) { r->drain = RAT_DRAIN_T; playerElectroDrain(p); }
            break;
        }

        case RAT_HURT:
            // Despedida hacia atras y despues muere.
            r->x -= r->dir * bxStep(&r->accX, RAT_FLING_Q);
            if (r->zThrow > 0 && r->timer < RAT_HURT_T) {
                // (18/10) Arrojada desde el brazo: baja de zThrow a 0 con un
                // saltito de RAT_THROW_H en el medio.
                s16 t = (s16)r->timer;
                r->z = (s16)((r->zThrow * (RAT_HURT_T - t)) / RAT_HURT_T
                             + (4 * RAT_THROW_H * t * (RAT_HURT_T - t)) / (RAT_HURT_T * RAT_HURT_T));
            } else {
                r->z = 0;
            }
            if (r->timer >= RAT_HURT_T) ratKill(r);
            break;

        case RAT_DEAD:
            if (r->timer > RAT_DEAD_T) ratStartBoom(r, camX);
            break;

        case RAT_BOOM:
            if (++r->boomTick >= 4) {
                r->boomTick = 0;
                if (r->boomFrame < 6) {
                    r->boomFrame++;
                    if (r->boomSprite) SPR_setFrame(r->boomSprite, r->boomFrame);
                }
            }
            if (r->boomSprite)
                SPR_setPosition(r->boomSprite, r->x - camX - 16, r->y - 36 - stageCamY);
            if (r->timer > 44) {
                if (r->boomSprite) { SPR_releaseSprite(r->boomSprite); r->boomSprite = NULL; }
                r->state = RAT_INACTIVE;
            }
            continue;

        default:
            break;
        }

        // (16/12) Escalon: la Y que acaba de mover el paso de arriba, a la cara del escalon -> salta (o se queda en el borde).
        if (ratLedgeBot > ratLedgeTop) {
            if (r->state == RAT_WALK && r->y != yPrev) ratLedgeCheck(r, yPrev, topAt);
            else if ((r->state == RAT_PAUSE || r->state == RAT_JUMP) && r->y > ratLedgeTop && r->y < ratLedgeBot &&
                     (!topAt || topAt(r->x) <= ratLedgeTop))   // por si quedo adentro (la tortuga estaba en el aire sobre la cara)
                r->y = (r->y - ratLedgeTop <= ratLedgeBot - r->y) ? ratLedgeTop : ratLedgeBot;
        }

        // Dentro de la arena y fuera de la pared de la cloaca.
        r->x = xclamp(r->x, (s16)(camX + 20), (s16)(camX + 300));
        s16 top = ratLaneTop;
        if (topAt) { s16 t = topAt(r->x); if (t > top) top = t; }
        if (r->state != RAT_FALL && r->state != RAT_LATCH)
            r->y = xclamp(r->y, top, ratLaneBot);
        ratRender(r, camX);
    }
}

void baxterRatPlayerHits(Player** pls, u8 nPl) {
    // (10/12) Ralentizaciones: sin un golpe en curso playerAttackHitsBox da FALSE (y no hace nada) por cada par Mouser x
    // tortuga, todos los cuadros del 2-2 y del jefe Baxter. Se prueba solo a las que estan golpeando.
    u8 atk = 0;
    for (u8 k = 0; k < nPl; k++) if (isPlayerAttackActive(pls[k])) atk |= (u8)(1 << k);
    if (!atk) return;
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        BaxterRat* r = &rats[i];
        if (!ratCanBeHit(r)) continue;
        for (u8 k = 0; k < nPl; k++) {
            if (!(atk & (1 << k))) continue;
            if (!playerAttackHitsBox(pls[k], r->x, r->y, RAT_HALF_W, RAT_BODY_H))
                continue;
            // (16/10) Golpe a un Mouser: el sonido propio del arcade (el
            // mismo de los robots del latigo y los helicopteros).
            XGM2_playPCMEx(mouser_hit_sfx, sizeof(mouser_hit_sfx),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
            s16 px = (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2);
            ratFling(r, (px <= r->x) ? 1 : -1);
            addPlayerScore(pls[k], 1);
            break;
        }
    }
}

void baxterRatReleaseAll(void) {
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++) {
        ratLetGo(&rats[i]);
        if (rats[i].latchSprite) { SPR_releaseSprite(rats[i].latchSprite); rats[i].latchSprite = NULL; }
        if (rats[i].sprite)     { SPR_releaseSprite(rats[i].sprite);     rats[i].sprite = NULL; }
        if (rats[i].boomSprite) { SPR_releaseSprite(rats[i].boomSprite); rats[i].boomSprite = NULL; }
        rats[i].state = RAT_INACTIVE;
    }
}

// ---------------------------------------------------------------------------
// LA NAVE
// ---------------------------------------------------------------------------
void baxterInit(Baxter* b) {
    memset(b, 0, sizeof(Baxter));
    b->sprite     = NULL;
    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++) b->boomSprite[q] = NULL;
    b->state      = BAXTER_INACTIVE;
    b->hp         = diffBossHp(BAXTER_HP);
    diffBossTrack(&b->hp);
    b->anim       = 0xFF;
}

static void bxPlace(Baxter* b);
static void bxShadowRelease(Baxter* b);
static void bxShadowPlace(Baxter* b, s16 camX);
void baxterSpawn(Baxter* b, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot) {
    if (!b->sprite)
        b->sprite = SPR_addSprite(&baxter_boss, -80, -80,
                                  TILE_ATTR(PAL3, TRUE, FALSE, FALSE));
    // La paleta de la nave, las ratas y las explosiones (es una sola).
    PAL_setPalette(PAL3, baxter_boss.palette->data, DMA);
    b->arenaLeft  = arenaLeft;
    b->arenaRight = arenaRight;
    ratLaneTop = laneTop;
    ratLaneBot = laneBot;
    ratArenaL  = arenaLeft;
    ratArenaR  = arenaRight;
    b->cx = (s16)((arenaLeft + arenaRight) / 2);
    b->cy = (s16)((BAXTER_Y_MIN + bxYMax) / 2);
    b->state = BAXTER_ENTER;
    b->phase = BAXTER_PH_FLY;
    b->hp    = diffBossHp(BAXTER_HP);
    diffBossTrack(&b->hp);
    // (08/11) Arcade: entra por la derecha de la arena, a media profundidad.
    b->axq   = (s32)(BAXTER_AX_CENTER + (arenaRight + 40 - b->cx)) << 8;
    b->adq   = (s32)32 << 8;       // el arcade lo spawnea en y 32 (abajo, sobre el agua)
    b->phaseT = 0; b->bob = 0; b->target = -1;
    b->timer = 0;
    b->flightT = 0;
    b->dropT   = 0;
    b->hurtFlash = 0;
    b->invuln = 0;
    b->anim = 0xFF; b->animT = 0xFF;
    bxPlace(b);
    if (b->sprite) {
        SPR_setAutoAnimation(b->sprite, FALSE);
        SPR_setAnimAndFrame(b->sprite, BAXTER_ANIM_FLY, 0);
        SPR_setHFlip(b->sprite, FALSE);       // el arte de la hoja ya mira como el arcade
    }
}

bool baxterIsGone(const Baxter* b)   { return b->state == BAXTER_GONE; }
bool baxterCanBeHit(const Baxter* b) {
    return (b->state == BAXTER_FLY && b->phase != BAXTER_PH_HURT && b->phase != BAXTER_PH_LEAVE);
}

// Junta los 4 cuartos de la explosion alrededor del centro de la nave.
static void baxterBoomPlace(Baxter* b, s16 camX) {
    s16 cx = (s16)(b->x - camX - BAXTER_BOOM_HALF);
    s16 cy = (s16)(b->y + BAXTER_FRAME_H / 2 - stageCamY - BAXTER_BOOM_HALF);
    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++)
        if (b->boomSprite[q])
            SPR_setPosition(b->boomSprite[q],
                            (s16)(cx + (q & 1) * BAXTER_BOOM_HALF),
                            (s16)(cy + (q >> 1) * BAXTER_BOOM_HALF));
}

static void baxterBoomRelease(Baxter* b) {
    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++)
        if (b->boomSprite[q]) { SPR_releaseSprite(b->boomSprite[q]); b->boomSprite[q] = NULL; }
}

// (30/09) La explosion va en CUATRO sprites de 64x64 (cuartos del lienzo de
// 128x128, ver BAXTER_BOOM_PARTS y tools/gen_baxter_boom.py). Antes era uno
// solo declarado de 48x72 sobre una tira que no es una grilla: se veian
// tajadas sueltas de la explosion.
//
// VRAM: los 4 cuartos distintos son 4 x 64 = 256 tiles, y en la cloaca (con la
// camara vertical quedan 382 para sprites) al morir Baxter hay ~210 libres con
// una tortuga y ~70 con dos. Asi que la explosion se arma con lo que haya,
// COMPARTIENDO tiles entre cuartos (los que comparten apuntan al mismo bloque
// de VRAM, sin subir tiles propios, y se dibujan espejados):
//   FULL    256 tiles  los 4 cuartos con su propio arte
//   HALF    128        los 2 de la izquierda con su arte; los de la derecha
//                      son su espejo horizontal
//   QUARTER  64        el de arriba a la izquierda y sus 3 espejos
// Se prueba en ese orden; si ni el QUARTER entra, no hay explosion (el sonido
// y el final de la pelea siguen igual).
static Sprite* boomMaster(u16 anim) {
    Sprite* s = SPR_addSpriteEx(&baxter_boom, -128, -128,
                                TILE_ATTR(PAL3, TRUE, FALSE, FALSE),
                                SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |
                                SPR_FLAG_AUTO_TILE_UPLOAD |
                                SPR_FLAG_DISABLE_DELAYED_FRAME_UPDATE);
    if (s) {
        SPR_setAutoAnimation(s, FALSE);
        SPR_setAnimAndFrame(s, (s16)anim, 0);
        SPR_setDepth(s, SPR_MIN_DEPTH);
    }
    return s;
}

// Un cuarto que reusa los tiles de 'm' (mismo anim y frame), espejado.
static Sprite* boomMirror(const Sprite* m, u16 anim, bool hflip, bool vflip) {
    if (!m) return NULL;
    u16 idx = m->attribut & TILE_INDEX_MASK;
    Sprite* s = SPR_addSpriteEx(&baxter_boom, -128, -128,
                                TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, idx),
                                SPR_FLAG_AUTO_VISIBILITY);
    if (s) {
        SPR_setAutoAnimation(s, FALSE);
        SPR_setAnimAndFrame(s, (s16)anim, 0);
        SPR_setHFlip(s, hflip);
        SPR_setVFlip(s, vflip);
        SPR_setDepth(s, SPR_MIN_DEPTH);
    }
    return s;
}

static void baxterBoomRelease(Baxter* b);

static void baxterBoomCreate(Baxter* b) {
    Sprite** sp = b->boomSprite;
    // Los espejos apuntan a la VRAM de su dueno: mientras dure la explosion
    // nadie puede desfragmentar (moveria al dueno y no a los espejos).
    sprDefragLock = 1;
    const u16 T = baxter_boom.maxNumTile;
    // FULL
    if (SPR_getFreeVRAM() >= 4 * T) {
        for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++) {
            b->boomAnim[q] = (u8)q;
            sp[q] = boomMaster(q);
        }
        if (sp[0] && sp[1] && sp[2] && sp[3]) return;
        baxterBoomRelease(b);
    }
    // HALF: izquierda con arte propio, derecha espejada
    if (SPR_getFreeVRAM() >= 2 * T) {
        sp[0] = boomMaster(0);
        sp[2] = boomMaster(2);
        if (sp[0] && sp[2]) {
            sp[1] = boomMirror(sp[0], 0, TRUE, FALSE);
            sp[3] = boomMirror(sp[2], 2, TRUE, FALSE);
            b->boomAnim[0] = b->boomAnim[1] = 0;
            b->boomAnim[2] = b->boomAnim[3] = 2;
            return;
        }
        baxterBoomRelease(b);
    }
    // QUARTER: arriba a la izquierda y sus tres espejos
    sp[0] = boomMaster(0);
    if (!sp[0]) return;
    sp[1] = boomMirror(sp[0], 0, TRUE,  FALSE);
    sp[2] = boomMirror(sp[0], 0, FALSE, TRUE);
    sp[3] = boomMirror(sp[0], 0, TRUE,  TRUE);
    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++) b->boomAnim[q] = 0;
}

// ---------------------------------------------------------------------------
// (18/11) EXPLOSIONES EXTRA de la muerte (como las de Granitor, granitor.c): ademas de la grande del
// centro explotan BAXTER_XBOOMS mas alrededor de la nave, una cada BAXTER_XBOOM_GAP cuadros, cada una
// con su sonido. La VRAM de la cloaca no da para 4 explosiones llenas: las extra usan HALF (128 tiles)
// o QUARTER (64: un cuarto y sus 3 espejos); si ni el QUARTER entra, esa no se ve (suena igual).
// state: 0 libre, 1 esperando su turno, 2 explotando.
// ---------------------------------------------------------------------------
#define BAXTER_XBOOMS         4
#define BAXTER_XBOOM_GAP     14
#define BAXTER_XBOOM_TICKS    5     // ticks por frame de las extra (la central usa BAXTER_BOOM_TICKS)
static struct {
    u8      state;
    u8      wait;
    u8      frame, tick;
    Sprite* s[BAXTER_BOOM_PARTS];
    u8      anim[BAXTER_BOOM_PARTS];
} xb[BAXTER_XBOOMS];
static const s8 xbOff[BAXTER_XBOOMS][2] = { { -26, -20 }, { 24, 14 }, { 6, -32 }, { -16, 24 } };

static void xbRelease(u16 i) {
    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++)
        if (xb[i].s[q]) { SPR_releaseSprite(xb[i].s[q]); xb[i].s[q] = NULL; }
}

static void xbReleaseAll(void) {
    for (u16 i = 0; i < BAXTER_XBOOMS; i++) { xbRelease(i); xb[i].state = 0; }
}

static void xbStart(u16 i) {
    Sprite** sp = xb[i].s;
    const u16 T = baxter_boom.maxNumTile;
    xb[i].state = 2;
    xb[i].frame = 0;
    xb[i].tick  = 0;
    sfxBoom(15);
    if (SPR_getFreeVRAM() >= 2 * T) {                       // HALF
        sp[0] = boomMaster(0);
        sp[2] = boomMaster(2);
        if (sp[0] && sp[2]) {
            sp[1] = boomMirror(sp[0], 0, TRUE, FALSE);
            sp[3] = boomMirror(sp[2], 2, TRUE, FALSE);
            xb[i].anim[0] = xb[i].anim[1] = 0;
            xb[i].anim[2] = xb[i].anim[3] = 2;
            return;
        }
        xbRelease(i);
    }
    if (SPR_getFreeVRAM() < T) return;                      // ni el QUARTER entra: no se ve
    sp[0] = boomMaster(0);                                  // QUARTER
    if (!sp[0]) return;
    sp[1] = boomMirror(sp[0], 0, TRUE,  FALSE);
    sp[2] = boomMirror(sp[0], 0, FALSE, TRUE);
    sp[3] = boomMirror(sp[0], 0, TRUE,  TRUE);
    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++) xb[i].anim[q] = 0;
}

// Avanza las extra. TRUE si queda alguna esperando o explotando.
static bool xbUpdate(Baxter* b, s16 camX) {
    bool live = FALSE;
    for (u16 i = 0; i < BAXTER_XBOOMS; i++) {
        if (!xb[i].state) continue;
        if (xb[i].state == 1) {
            if (xb[i].wait) { xb[i].wait--; live = TRUE; continue; }
            xbStart(i);
        } else if (++xb[i].tick >= BAXTER_XBOOM_TICKS) {
            xb[i].tick = 0;
            if (++xb[i].frame >= BAXTER_BOOM_FRAMES) {
                xbRelease(i);
                xb[i].state = 0;
                continue;
            }
            for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++)
                if (xb[i].s[q]) SPR_setAnimAndFrame(xb[i].s[q], xb[i].anim[q], xb[i].frame);
        }
        live = TRUE;
        s16 cx = (s16)(b->x + xbOff[i][0] - camX - BAXTER_BOOM_HALF);
        s16 cy = (s16)(b->y + BAXTER_FRAME_H / 2 + xbOff[i][1] - stageCamY - BAXTER_BOOM_HALF);
        for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++)
            if (xb[i].s[q])
                SPR_setPosition(xb[i].s[q], (s16)(cx + (q & 1) * BAXTER_BOOM_HALF),
                                            (s16)(cy + (q >> 1) * BAXTER_BOOM_HALF));
    }
    return live;
}

static void baxterKill(Baxter* b) {
    bossMusicDeath();                  // (13/11) se corta el tema del jefe
    b->hp    = 0;
    b->state = BAXTER_DEAD;
    b->boomFrame = 0;
    b->boomTick  = 0;
    if (b->sprite) { SPR_releaseSprite(b->sprite); b->sprite = NULL; }
    bxShadowRelease(b);
    baxterBoomCreate(b);
    baxterBoomPlace(b, b->camX);
    sfxBoom(15);
    for (u16 i = 0; i < BAXTER_XBOOMS; i++) {                // (18/11) explosiones extra escalonadas
        for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++) xb[i].s[q] = NULL;
        xb[i].state = 1;
        xb[i].wait  = (u8)((i + 1) * BAXTER_XBOOM_GAP);
    }
    // Con la nave explotan todas las ratas (tambien la que muerde).
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++)
        if (rats[i].state != RAT_INACTIVE && rats[i].state != RAT_BOOM &&
            rats[i].state != RAT_DEAD)
            ratKill(&rats[i]);
}

bool baxterPlayerHits(Baxter* b, Player** pls, u8 nPl, s8* killer) {
    if (!baxterCanBeHit(b) || b->invuln) return FALSE;
    for (u8 k = 0; k < nPl; k++) {
        s16 dl = (s16)(getPlayerY(pls[k]) - b->gy);            // (17/11) lane de la sombra
        if (dl > BAXTER_HIT_LANE || dl < -BAXTER_HIT_LANE) continue;
        if (!playerAttackHitsFlying(pls[k], b->x, b->y, (s16)(b->y + BAXTER_BODY_H),
                                    BAXTER_HALF_W))
            continue;
        // Cualquier golpe saca uno. (23/10) Con su sonido propio (baxter_hit).
        XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        b->hp -= CHEAT_DMG(1);   // (30/11) codigo de prueba
        b->hurtFlash = BAXTER_INVULN;
        b->invuln    = BAXTER_INVULN;
        b->phase     = BAXTER_PH_HURT;     // (08/11) sacudon de 30 cuadros
        b->phaseT    = 0;
        if (b->hp <= 0) {
            baxterKill(b);
            if (killer) *killer = (s8)k;
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// (08/11) IA DEL ARCADE (objects/stockman.c). Ver el bloque de baxter.h.
// ---------------------------------------------------------------------------
// 16 direcciones, Q8 (x, y de profundidad): dir 0 = derecha, 4 = abajo,
// 8 = izquierda, 12 = arriba.
static const s16 bxDirX[16] = {  512,  474,  362,  196,    0, -196, -362, -474,
                                -512, -474, -362, -196,    0,  196,  362,  474 };
static const s16 bxDirY[16] = {    0,  294,  543,  711,  768,  711,  543,  294,
                                   0, -294, -543, -711, -768, -711, -543, -294 };
static const u8 bxDropTimes[8]  = { 96, 64, 32, 24, 20, 16, 14, 12 };
static const u8 bxFlyMoves[4]   = { 6, 7, 8, 9 };    // enemigos en pantalla maximos
static const u8 bxFlySeq[8]     = { 0, 1, 2, 3, 2, 3, 2, 3 };
static const u8 bxClawFrame[7]  = { 0, 1, 2, 1, 2, 3, 0 };
static const u8 bxClawEnd[7]    = { 3, 7, 11, 15, 19, 22, 25 };   // acumulado de ticks
static const u8 bxShake[4]      = { 5, 8, 2, 7 };

static void bxRollDrop(Baxter* b) {
    s16 t = (s16)bxDropTimes[random() & 7] - (s16)(diffTier * 8);
    b->dropTimer = (u8)((t < 1) ? 1 : t);
}

static void bxPickTarget(Baxter* b, Player** pls, u8 nPl) {
    u8 ok[4]; u8 n = 0;
    for (u8 k = 0; k < nPl && k < 4; k++)
        if (!isPlayerGameOver(pls[k])) ok[n++] = k;
    b->target = (n == 0) ? (s8)-1 : (s8)ok[random() % n];
}

// (17/11) Sombra de la nave: dos ovalos de jump_shadow (frame 0) en PAL1 (el gris de la sombra de las
// tortugas), centrados en la lane del piso b->gy, que no se mueven con el balanceo. Sin VRAM: sin sombra.
static void bxShadowRelease(Baxter* b) {
    for (u8 q = 0; q < 2; q++)
        if (b->shSpr[q]) { SPR_releaseSprite(b->shSpr[q]); b->shSpr[q] = NULL; }
}
static void bxShadowPlace(Baxter* b, s16 camX) {
    for (u8 q = 0; q < 2; q++) {
        if (!b->shSpr[q]) {
            b->shSpr[q] = SPR_addSprite(jumpShadowDef(), -64, -64, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));   // (06/12) COMICS: la negra tramada
            if (!b->shSpr[q]) continue;
            SPR_setAutoAnimation(b->shSpr[q], FALSE);
            SPR_setFrame(b->shSpr[q], 0);
        }
        s16 cx = (s16)(b->x - camX + (q ? 8 : -8));
        SPR_setPosition(b->shSpr[q], (s16)(cx - 16), (s16)(b->gy - stageCamY - 4));
        SPR_setDepth(b->shSpr[q], (s16)(-(b->gy) + 1));
    }
}

// Mapea (X arcade, profundidad) a mundo: b->x centro, b->y borde de arriba, b->gy lane de la sombra.
static void bxPlace(Baxter* b) {
    s16 ax = (s16)(b->axq >> 8);
    b->x = (s16)(b->cx + (ax - BAXTER_AX_CENTER));
    s16 d = (s16)(b->adq >> 8);
    if (d < BAXTER_D_MIN) d = BAXTER_D_MIN;
    if (d > BAXTER_D_MAX) d = BAXTER_D_MAX;
    s16 off;
    if (b->phase == BAXTER_PH_HURT) off = (s16)-bxShake[(b->timer & 6) >> 1] + 6;
    else                            off = (s16)(12 - ((bxSin((u8)(b->bob << 2)) + 256) * 24) / 512);
    // (08/11) en el arcade y GRANDE = al fondo (arriba en pantalla): el agua es y 16..48, la vereda 96..124
    // (17/11) La profundidad mueve la SOMBRA (lane del piso, y de pantalla) entre SH_Y_MAX (adelante, d = 24)
    // y SH_Y_MIN (al fondo, d = 120); la nave va siempre BAXTER_HOVER_Z mas arriba (el origen del sprite
    // es BAXTER_FEET_Y debajo del borde de arriba) y solo el balanceo la mueve. Con SH_Y_MIN el borde de
    // arriba del sprite (con el balanceo) queda en y >= 0: no sale por arriba de la camara.
    s16 gs  = (s16)(BAXTER_SH_Y_MAX - (s16)(((s32)(d - BAXTER_D_MIN) * (BAXTER_SH_Y_MAX - BAXTER_SH_Y_MIN)) /
                                            (BAXTER_D_MAX - BAXTER_D_MIN)));
    s16 top = (s16)(gs - BAXTER_HOVER_Z - BAXTER_FEET_Y + off);
    if (b->phase == BAXTER_PH_LEAVE) top = (s16)(top - b->leaveRise);   // se va para arriba
    else if (top < 0) top = 0;
    b->y  = (s16)(stageCamY + top);
    b->gy = (s16)(stageCamY + gs);
}

static void bxSteer(Baxter* b, Player** pls, u8 nPl) {
    if ((b->timer & 0x3F) == 0) bxPickTarget(b, pls, nPl);
    if (b->target < 0 || isPlayerGameOver(pls[(u8)b->target])) {
        if (b->target >= 0) bxPickTarget(b, pls, nPl);
        if (b->target < 0) return;                     // sin objetivo: no se mueve
    }
    Player* t = pls[(u8)b->target];
    bool tgtLeft = (b->x < getPlayerHurtCX(t));        // ella esta a la derecha
    u16 h = b->heading;
    u8 dir;
    if (tgtLeft) {
        if (b->turning) { h = (u16)((h - BAXTER_TURN_SPEED) & 0xFFF); dir = (u8)((h >> 8) & 15); if (dir == 12) b->turning = 0; }
        else            { h = (u16)((h + BAXTER_TURN_SPEED) & 0xFFF); dir = (u8)((h >> 8) & 15); if (dir == 4)  b->turning = 1; }
    } else {
        if (b->turning) { h = (u16)((h - BAXTER_TURN_SPEED) & 0xFFF); dir = (u8)((h >> 8) & 15); if (dir == 4)  b->turning = 0; }
        else            { h = (u16)((h + BAXTER_TURN_SPEED) & 0xFFF); dir = (u8)((h >> 8) & 15); if (dir == 12) b->turning = 1; }
    }
    b->heading = h;
    // 1 px/f de profundidad hacia la altura de la tortuga (sus pies vs el origen de la nave)
    // arcade: si la tortuga esta delante (y menor) o igual, baja y; si esta mas al fondo, sube
    // (17/11) ahora contra su SOMBRA (la lane del piso), no contra el sprite que vuela
    if (getPlayerY(t) >= b->gy) b->adq -= 256; else b->adq += 256;
    b->axq += bxDirX[dir];
    b->adq += bxDirY[dir];
    if (b->axq < ((s32)BAXTER_AX_MIN << 8)) b->axq = ((s32)BAXTER_AX_MIN << 8);
    if (b->axq > ((s32)BAXTER_AX_MAX << 8)) b->axq = ((s32)BAXTER_AX_MAX << 8);
    if (b->adq < ((s32)BAXTER_D_MIN << 8))  b->adq = ((s32)BAXTER_D_MIN << 8);
    if (b->adq > ((s32)BAXTER_D_MAX << 8))  b->adq = ((s32)BAXTER_D_MAX << 8);
}

void baxterUpdate(Baxter* b, Player** pls, u8 nPl, s16 camX) {
    if (b->state == BAXTER_INACTIVE || b->state == BAXTER_GONE) return;
    b->camX = camX;
    b->timer++;
    if (b->hurtFlash) b->hurtFlash--;
    if (b->invuln)    b->invuln--;
    switch (b->state) { case BAXTER_FLY: cpuAllyTarget(b->x, b->gy, CPU_T_AIR); break; default: break; }   // (03/12) co-op CPU

    switch (b->state) {

    case BAXTER_ENTER:
        // Entra por la derecha a 3 px/f hasta el borde de su zona.
        b->axq -= (s32)BAXTER_ENTER_SPEED << 8;
        bxPlace(b);
        if ((b->axq >> 8) < BAXTER_AX_MAX) {
            b->state    = BAXTER_FLY;
            b->phase    = BAXTER_PH_FLY;
            b->timer    = 0;
            b->heading  = 0x800;
            b->turning  = 1;
            b->bob      = 0;
            b->timeLeft = BAXTER_TIME_LEFT;
            b->target   = -1;
            bxRollDrop(b);
        }
        break;

    case BAXTER_FLY: {
        b->bob = (u8)((b->bob + 1) & 0x3F);
        if (b->phase != BAXTER_PH_LEAVE) {
            bxSteer(b, pls, nPl);
            b->phaseT++;
            if (b->phase == BAXTER_PH_HURT) {
                if (b->phaseT >= BAXTER_RECOVER) { b->phase = BAXTER_PH_FLY; b->phaseT = 0; }
            } else if (b->phase == BAXTER_PH_CLAW) {
                if (b->phaseT >= BAXTER_CLAW_TIME) { b->phase = BAXTER_PH_FLY; b->phaseT = 0; }
            } else if (b->dropTimer) {
                b->dropTimer--;
            } else {
                u8 idx = (u8)((nPl > 0 ? nPl : 1) - 1); if (idx > 3) idx = 3;
                s16 d = (s16)(b->adq >> 8);
                bool midBand = (d >= BAXTER_D_MID_LO && d < BAXTER_D_MID_HI);
                if (!midBand && (baxterRatAliveCount() + 1) <= bxFlyMoves[idx]) {
                    ratSpawnFromShip(b->x, (s16)(b->y - 8), b->gy);
                    b->phase = BAXTER_PH_CLAW;
                    b->phaseT = 0;
                }
                bxRollDrop(b);
            }
#if BAXTER_LEAVE_ARCADE
            if (b->phase != BAXTER_PH_HURT && b->timeLeft && --b->timeLeft == 0) {
                b->phase = BAXTER_PH_LEAVE;
                b->leaveRise = 0;
            }
#endif
        } else {
            b->leaveRise++;                              // se va para arriba, 1 px/f
        }
        bxPlace(b);
        if (b->phase == BAXTER_PH_LEAVE && b->y < (s16)(stageCamY - BAXTER_FRAME_H)) {
            if (b->sprite) { SPR_releaseSprite(b->sprite); b->sprite = NULL; }
            bxShadowRelease(b);
            b->state = BAXTER_GONE;
            return;
        }
        break;
    }

    case BAXTER_DEAD: {
        // (18/11) La explosion central termina como siempre; el estado sigue hasta que acaben tambien
        // las extra (xb), y recien ahi pasa a GONE (el fin de la pelea espera a GONE).
        if (b->boomFrame < BAXTER_BOOM_FRAMES) {
            if (++b->boomTick >= BAXTER_BOOM_TICKS) {
                b->boomTick = 0;
                if (++b->boomFrame >= BAXTER_BOOM_FRAMES) {
                    baxterBoomRelease(b);
                } else {
                    for (u16 q = 0; q < BAXTER_BOOM_PARTS; q++)
                        if (b->boomSprite[q])
                            SPR_setAnimAndFrame(b->boomSprite[q], b->boomAnim[q], b->boomFrame);
                }
            }
            if (b->boomFrame < BAXTER_BOOM_FRAMES) baxterBoomPlace(b, camX);
        }
        bool xbLive = xbUpdate(b, camX);
        if (b->boomFrame >= BAXTER_BOOM_FRAMES && !xbLive) {
            sprDefragLock = 0;
            b->state = BAXTER_GONE;
        }
        return;
    }

    default:
        break;
    }

    if (!b->sprite) return;

    // Hoja del arcade (64x72): fila 0 vuelo, 1 garras, 2 golpe. Todo a mano.
    u8 row = BAXTER_ANIM_FLY, fr;
    bool lowHp = (b->hp > 0 && b->hp <= BAXTER_LOW_HP);
    if (b->phase == BAXTER_PH_HURT) {
        row = BAXTER_ANIM_HURT; fr = (b->phaseT < 8) ? 0 : 1;
    } else if (lowHp && ((b->timer >> 3) & 1)) {
        row = BAXTER_ANIM_HURT; fr = 0;                  // parpadeo rojo con poca vida
    } else if (b->phase == BAXTER_PH_CLAW) {
        row = BAXTER_ANIM_DOOR; fr = 0;
        for (u8 q = 0; q < 7; q++) if (b->phaseT < bxClawEnd[q]) { fr = bxClawFrame[q]; break; }
    } else {
        fr = bxFlySeq[(b->timer / 3) & 7];
    }
    if (b->anim != row || b->animT != fr) {
        SPR_setAnimAndFrame(b->sprite, row, fr);
        b->anim = row; b->animT = fr;
    }
    SPR_setPosition(b->sprite, b->x - camX - BAXTER_FRAME_W / 2, b->y - stageCamY);
    SPR_setDepth(b->sprite, SPR_MIN_DEPTH);      // por encima de ratas y tortugas
    bxShadowPlace(b, camX);
}

void baxterRelease(Baxter* b) {
    if (b->sprite)     { SPR_releaseSprite(b->sprite);     b->sprite = NULL; }
    bxShadowRelease(b);
    baxterBoomRelease(b);
    xbReleaseAll();                       // (18/11)
    sprDefragLock = 0;
    b->state = BAXTER_INACTIVE;
    baxterRatReleaseAll();
}

// (22/11c) Explotan todos los Mousers vivos (cuando muere el jefe Mouser, como con la nave de Baxter)
void baxterRatKillAll(void) {
    for (u16 i = 0; i < MAX_BAXTER_RATS; i++)
        if (rats[i].state != RAT_INACTIVE && rats[i].state != RAT_BOOM && rats[i].state != RAT_DEAD)
            ratKill(&rats[i]);
}

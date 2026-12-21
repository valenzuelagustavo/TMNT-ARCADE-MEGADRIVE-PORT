#include "bebop.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "boss_vo.h"
#include "difficulty.h"  // (20/10) vida segun jugadores
#include "level2_1_limits.h"   // lvl21WalkTop/Bot: la calle real del tramo final
#include "audio.h"             // boss_scream_bebop_vo
#include "sfx_mix.h"           // (16/11) sfxBebopGun

// ===========================================================================
// BEBOP — jefe del 2-1. Ver bebop.h para la conducta y las medidas.
// (11/12) La pelea sigue la logica del arcade (enemy_bebop_* de tmnt-port-1.0.5, numeros de la ROM).
// ===========================================================================

#define BEBOP_SCREEN_W  320   // el 2-1 corre en H40

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------
static s16 clampS16b(s16 v, s16 lo, s16 hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
static s16 babs(s16 v) { return (v < 0) ? (s16)-v : v; }
static u16 brand(u16 n) { return (u16)(random() % n); }   // random_below del arcade

// Posicion en Q8: la parte entera en el campo s16 y la fraccion en un u8 aparte. La cuenta se hace en un
// registro (la barrera evita que mi gcc lea la mitad de un s32 de memoria en una direccion impar).
static void moveQ(s16* pos, u8* acc, s16 q) {
    s32 p = ((s32)*pos << 8) | *acc;
    p += q;
    __asm__ ("" : "+d"(p));
    *acc = (u8)(p & 0xFF);
    *pos = (s16)(p >> 8);
}

// La calle no es un rectangulo: la vereda baja en diagonal. Se usa la MISMA
// tabla que recorta a las tortugas, con un margen para que el jefe no quede
// con los pies dentro de la pared.
static s16 lvl21Col(s16 cx) {
    s16 col = (s16)(cx / LVL21_LIM_STEP);
    if (col < 0) col = 0;
    if (col >= LVL21_LIM_COLS) col = LVL21_LIM_COLS - 1;
    return col;
}
static s16 lvl21TopAt(s16 cx) { return (s16)lvl21WalkTop[lvl21Col(cx)]; }
static s16 lvl21BotAt(s16 cx) { return (s16)lvl21WalkBot[lvl21Col(cx)]; }

// La arena de siempre: el final de la calle del 2-1, frente al auto.
static const BebopArena arena21 = {
    BEBOP_X_MIN, BEBOP_X_MAX,
    BEBOP_LANE_TOP, BEBOP_LANE_BOTTOM,
    lvl21TopAt, lvl21BotAt,
    BEBOP_CAR_X, BEBOP_CAR_Y,
    BEBOP_LAND_X, BEBOP_LAND_Y,
    FALSE, 0,
    0           // parpadeo: colores de PAL3 (PAL3 es solo de Bebop)
};

static s16 bebopClampLane(const BebopArena* A, s16 cx, s16 lane) {
    s16 top = A->topAt ? A->topAt(cx) : A->laneTop;
    s16 bot = A->botAt ? A->botAt(cx) : A->laneBot;
    if (top < A->laneTop) top = A->laneTop;
    if (bot > A->laneBot) bot = A->laneBot;
    if (top > bot) top = bot;
    return clampS16b(lane, top, bot);
}

#define BEBOP_DEAD_SINK 16   // (26/11) px que baja el cuerpo TIRADO (2 tiles): el dibujo acostado ocupa la base de la celda

// Anim MANUAL: se apaga la auto-animacion y el frame lo elige el estado (varias filas son DOS poses distintas
// pegadas: disparo parado/agachado, golpe/tirado/levantarse).
static void bebopManual(Bebop* b, u8 a, u8 frame) {
    if (!b->sprite) return;
    if (b->anim == a && b->frame == frame) return;
    b->anim  = a;
    b->frame = frame;
    SPR_setAutoAnimation(b->sprite, FALSE);
    SPR_setAnimAndFrame(b->sprite, a, frame);
}

static void bebopAuto(Bebop* b, u8 a) {
    if (!b->sprite) return;
    SPR_setAutoAnimation(b->sprite, TRUE);
    b->anim = a;
    b->frame = 0xFF;
    SPR_setAnim(b->sprite, a);
    SPR_setAnimationLoop(b->sprite, TRUE);
}

static bool bebopLying(const Bebop* b) {
    return (bool)(b->anim == BEBOP_ANIM_HURT && b->frame == BEBOP_HURT_FR_DOWN && b->z == 0);
}

static void bebopRender(Bebop* b) {
    if (!b->sprite) return;
    SPR_setHFlip(b->sprite, (bool)(b->dir < 0));
    s16 sink = bebopLying(b) ? BEBOP_DEAD_SINK : 0;
    SPR_setPosition(b->sprite,
                    (s16)(b->x - b->cameraOffsetX),
                    (s16)(b->y - b->z - BEBOP_FOOT_OFFSET - b->cameraOffsetY + sink));
    // Profundidad por lane, como todo el resto de la escena. EXCEPCION: en la
    // entrada pasa por la franja de arriba, donde estan los marcos del HUD
    // (que son sprites con profundidad 0), asi que ahi se lo manda ATRAS del
    // HUD -- si no, cae por delante de la barra de vida.
    if ((b->state == BEBOP_FALL || b->state == BEBOP_ON_CAR ||
         b->state == BEBOP_JUMP_DOWN) && !(b->arena && b->arena->entryInFront))
        SPR_setDepth(b->sprite, 1);
    else
        SPR_setDepth(b->sprite, (s16)(-(b->y)));
}

// ---------------------------------------------------------------------------
// FLASH POR VIDA BAJA — enemy_flash_when_weak: con 6 barras o menos, cada 4 cuadros (frame_count & 4)
// ---------------------------------------------------------------------------
// Dos copias de la paleta del jefe: la normal y una "quemada" con cada canal duplicado (clampeado a 0xF).
// En el 2-1 PAL3 es SOLO del jefe (y de su disparo, que parpadea con el), asi que se cambian los colores de
// PAL3. En el garage (arena->flashPal != 0) PAL3 la comparten Rocksteady y April: ahi se cambia la LINEA del
// sprite de Bebop a arena->flashPal, donde el nivel cargo la paleta quemada.
static u16 bebopPal[16];
static u16 bebopFlashPal[16];

static void bebopBuildPalettes(void) {
    for (u16 i = 0; i < 16; i++) {
        u16 c = bebop_boss.palette->data[i];
        bebopPal[i] = c;
        if (i == 0) { bebopFlashPal[i] = c; continue; }
        u16 r = (c >> 8) & 0xF, g = (c >> 4) & 0xF, bl = c & 0xF;
        r  = (u16)((r  << 1) | (r  >> 3)); if (r  > 0xF) r  = 0xF;
        g  = (u16)((g  << 1) | (g  >> 3)); if (g  > 0xF) g  = 0xF;
        bl = (u16)((bl << 1) | (bl >> 3)); if (bl > 0xF) bl = 0xF;
        bebopFlashPal[i] = (u16)((r << 8) | (g << 4) | bl);
    }
}

static void bebopFlashApply(Bebop* b) {
    u8 line = b->arena ? b->arena->flashPal : 0;
    if (line) {
        if (b->sprite) SPR_setPalette(b->sprite, b->flashOn ? line : PAL3);
    } else {
        PAL_setPalette(PAL3, b->flashOn ? bebopFlashPal : bebopPal, DMA_QUEUE);
    }
}

static void bebopFlashSet(Bebop* b, u8 on) {
    if (b->flashOn == on) return;
    b->flashOn = on;
    bebopFlashApply(b);
}

static void bebopFlashUpdate(Bebop* b) {
    u8 on = (u8)((b->hp > 0 && b->hp <= BEBOP_WEAK_BARS && (b->fc & 4)) ? 1 : 0);
    bebopFlashSet(b, on);
}

// ---------------------------------------------------------------------------
// DISPARO — los aros (bebop_shot)
// ---------------------------------------------------------------------------
// Cada aro es un proyectil aparte: nace BEBOP_SHOT_X0 px delante del centro, vuela recto a 4 px/cuadro y
// CRECE (su caja de ataque: media altura 4, 8 .. 24, un tamano cada 8 cuadros, centrada 39 px sobre la lane).
// Atraviesa a las tortugas: a cada una le pega una sola vez (hitMask) y sigue hasta salir de pantalla.
// 'x' es el CENTRO del aro; 'y' es la LANE del que disparo.
static struct {
    u8      active;
    Sprite* sprite;
    s16     x, y;
    s8      dir;
    u8      t;         // cuadros de vida
    u8      acc;       // resto Q8 del avance
    u8      hitMask;
} shots[MAX_BEBOP_SHOTS];

static void bebopShotRelease(u16 i) {
    if (shots[i].sprite) SPR_releaseSprite(shots[i].sprite);
    shots[i].sprite = NULL;
    shots[i].active = 0;
}

void bebopShotInit(void) {
    for (u16 i = 0; i < MAX_BEBOP_SHOTS; i++) {
        shots[i].sprite = NULL;
        shots[i].active = 0;
    }
}

static void bebopShotSpawn(s16 x, s16 lane, s8 dir) {
    for (u16 i = 0; i < MAX_BEBOP_SHOTS; i++) {
        if (shots[i].active) continue;
        shots[i].x       = x;
        shots[i].y       = lane;
        shots[i].dir     = dir;
        shots[i].t       = 0;
        shots[i].acc     = 0;
        shots[i].hitMask = 0;
        // Sin sprite (VRAM llena) el tiro igual vuela y hace dano, misma regla que la dinamita y la tapa del 2-1.
        shots[i].sprite = SPR_addSprite(&bebop_shot_spr, 0, 0,
                                        TILE_ATTR(PAL3, TRUE, FALSE, FALSE));
        if (shots[i].sprite) {
            SPR_setAutoAnimation(shots[i].sprite, FALSE);
            SPR_setAnimAndFrame(shots[i].sprite, 0, 0);
            SPR_setHFlip(shots[i].sprite, (bool)(dir < 0));
        }
        shots[i].active = 1;
        return;
    }
}

static s16 pz(const Player* p) { return isPlayerJumping(p) ? getPlayerJumpZ(p) : 0; }
// [lo, hi] (altura sobre la lane) contra el cuerpo de la tortuga [z, z + BEBOP_TURTLE_H].
static bool heightHits(const Player* p, s16 lo, s16 hi) {
    s16 z = pz(p);
    return (bool)(lo <= z + BEBOP_TURTLE_H && hi >= z);
}

static void bebopShotUpdate(Player** pls, u8 nPl, s16 camX, s16 camY) {
    for (u16 i = 0; i < MAX_BEBOP_SHOTS; i++) {
        if (!shots[i].active) continue;

        {
            u16 q = (u16)(shots[i].acc + BEBOP_SHOT_Q);
            shots[i].acc = (u8)(q & 0xFF);
            shots[i].x += (s16)(shots[i].dir * (s16)(q >> 8));
        }
        if (shots[i].t < 255) shots[i].t++;
        u8 size = (u8)(shots[i].t / BEBOP_SHOT_GROW);       // 0..5 en el arcade
        if (size > 5) size = 5;
        u8 fr = (size >= BEBOP_SHOT_FRAMES) ? (u8)(BEBOP_SHOT_FRAMES - 1) : size;

        s16 sx = (s16)(shots[i].x - camX);
        if (sx < -(BEBOP_SHOT_W + BEBOP_SHOT_MARGIN) ||
            sx >  (s16)(BEBOP_SCREEN_W + BEBOP_SHOT_W + BEBOP_SHOT_MARGIN)) {
            bebopShotRelease(i);
            continue;
        }

        // Caja (0, 32, 4, h, 6) del arcade: ancho 4 + la tortuga 12, lane 6 + 4, altura 39 +- h.
        s16 hh = (s16)(4 + 4 * size);
        for (u8 k = 0; k < nPl; k++) {
            u8 bit = (u8)(1 << k);
            if ((shots[i].hitMask & bit) || !playerCanBeHitAir(pls[k])) continue;
            if (babs((s16)(getPlayerHurtCX(pls[k]) - shots[i].x)) > BEBOP_SHOT_HALF_W + BEBOP_TURTLE_HALF_W) continue;
            if (babs((s16)(getPlayerY(pls[k]) - shots[i].y)) > BEBOP_SHOT_DY) continue;
            if (!heightHits(pls[k], (s16)(BEBOP_SHOT_Z0 + BEBOP_SHOT_ATK_Y - hh),
                                    (s16)(BEBOP_SHOT_Z0 + BEBOP_SHOT_ATK_Y + hh))) continue;
            shots[i].hitMask |= bit;
            playerHitProjectile(pls[k], shots[i].x, BEBOP_SHOT_DMG);   // attack 0: golpe liviano
        }

        if (!shots[i].sprite) continue;
        SPR_setAnimAndFrame(shots[i].sprite, 0, fr);
        SPR_setPosition(shots[i].sprite,
                        (s16)(shots[i].x - camX - BEBOP_SHOT_W / 2),
                        (s16)(shots[i].y - BEBOP_SHOT_VIS_Z - camY - BEBOP_SHOT_H / 2));
        SPR_setDepth(shots[i].sprite, (s16)(-(shots[i].y) - 2));
    }
}

void bebopShotReleaseAll(void) {
    for (u16 i = 0; i < MAX_BEBOP_SHOTS; i++) bebopShotRelease(i);
}

// ---------------------------------------------------------------------------
// Vida (bebop_health / bebop_health_2: barras << 8 | vida, por dificultad 0..7)
// ---------------------------------------------------------------------------
static const u16 bebopHealth[8]  = { 0x0C0A, 0x0C0A, 0x0F0A, 0x120C, 0x150C, 0x180C, 0x180E, 0x1B10 };
static const u16 bebopHealth2[8] = { 0x0C0A, 0x0C0A, 0x0C0A, 0x0F0C, 0x120C, 0x150C, 0x1510, 0x1812 };

// La dificultad del arcade (dip + jugadores) con nuestras: 1 jugador en NORMAL = 2, +1 por jugador o ARCADE.
static u8 bebopDiff(void) {
    u8 d = (u8)(diffTier + 2);
    return (d > 7) ? 7 : d;
}

static void bebopSetHealth(Bebop* b) {
    u16 v = (b->arena == &arena21) ? bebopHealth[bebopDiff()] : bebopHealth2[bebopDiff()];
    b->hp     = (s16)(v >> 8);
    b->health = (u8)(v & 0xFF);
}

// ---------------------------------------------------------------------------
// Ciclo de vida
// ---------------------------------------------------------------------------
void bebopInit(Bebop* b) {
    memset(b, 0, sizeof(Bebop));
    b->sprite = NULL;
    b->state  = BEBOP_INACTIVE;
    b->dir = -1;
    b->anim = 0xFF;
    b->arena = &arena21;
    bebopSetHealth(b);
    b->slideDir = 1;
    bebopShotInit();
}

void bebopSpawnArena(Bebop* b, const BebopArena* arena) {
    b->arena     = arena ? arena : &arena21;
    bebopSetHealth(b);
    b->dir       = -1;          // mira a la izquierda: los jugadores vienen de ahi
    b->frameTick = 0;
    b->chargeHit = 0;
    b->flashTick = 0;
    b->flashOn   = 0;
    b->accX = b->accY = b->accZ = 0;
    b->vuln = 0;
    b->mvT = 0;
    b->mvStarted = 0;
    b->retargetT = 1;
    b->punchDelay = BEBOP_PUNCH_DELAY;
    b->duo = 0;
    bebopBuildPalettes();
    // PAL3 la venia usando la TV de la vidriera del 2-1: la paleta del jefe se
    // carga recien ahora, cuando entra.
    PAL_setPalette(PAL3, bebopPal, DMA);

    const BebopArena* A = b->arena;
    if (A->startOnCar) {
        // Aparece ya parado en el apoyo (el ascensor del garage).
        b->fromX = A->carX;
        b->fromY = A->carY;
        b->x     = (s16)(A->carX - BEBOP_FRAME_W / 2);
        b->y     = A->carY;
        b->z     = 0;
        b->state = BEBOP_ON_CAR;
        b->timer = A->carHold ? A->carHold : BEBOP_CAR_HOLD;
    } else {
        // Arranca la primera parabola: arriba y a la izquierda del auto.
        b->fromX = (s16)(A->carX + BEBOP_FALL_FROM_DX);
        b->fromY = A->carY;
        b->x     = (s16)(b->fromX - BEBOP_FRAME_W / 2);
        b->y     = b->fromY;
        b->z     = BEBOP_FALL_FROM_DZ;
        b->state = BEBOP_FALL;
        b->timer = BEBOP_FALL_TICKS;
    }

    // SPR_addSpriteSafe y no SPR_addSprite: a esta altura del nivel la VRAM de
    // sprites viene fragmentada por los soldiers que entraron y murieron, y el
    // jefe es el sprite mas grande de la escena (77 tiles).
    b->sprite = SPR_addSpriteSafe(&bebop_boss, 0, 0,
                                  TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (b->sprite) {
        b->anim = 0xFF;
        if (A->startOnCar) bebopManual(b, BEBOP_ANIM_IDLE, 0);
        else               bebopManual(b, BEBOP_ANIM_CHARGE, 1);   // pose recogida
        bebopRender(b);
    }
}

void bebopSpawn(Bebop* b) {
    bebopSpawnArena(b, &arena21);
}

bool bebopIsActive(const Bebop* b) {
    return (bool)(b->state != BEBOP_INACTIVE && b->state != BEBOP_GONE);
}

bool bebopIsGone(const Bebop* b) { return (bool)(b->state == BEBOP_GONE); }

bool bebopCanBeHit(const Bebop* b) {
    if (!b->vuln || b->hp <= 0) return FALSE;
    switch (b->state) {
        case BEBOP_FALL: case BEBOP_ON_CAR: case BEBOP_JUMP_DOWN:
        case BEBOP_INACTIVE: case BEBOP_DEAD: case BEBOP_GONE:
            return FALSE;
        default:
            return TRUE;
    }
}

s16 bebopGetCenterX(const Bebop* b) { return (s16)(b->x + BEBOP_FRAME_W / 2); }
s16 bebopGetCenterY(const Bebop* b) { return b->y; }
s16 bebopHp(const Bebop* b)         { return b->hp; }

void bebopRelease(Bebop* b) {
    bebopFlashSet(b, 0);
    if (b->sprite) SPR_releaseSprite(b->sprite);
    b->sprite = NULL;
    bebopShotReleaseAll();
}

// ---------------------------------------------------------------------------
// Objetivo (enemy_nearest_turtles / enemy_look_at_target)
// ---------------------------------------------------------------------------
static s16 pcx(const Player* p) { return (s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2); }

static bool bebopPlayerOk(const Player* p) { return (bool)(p && !isPlayerGameOver(p)); }

static Player* bebopTarget(Bebop* b, Player** pls, u8 nPl) {
    bool retarget = FALSE;
    if (b->retargetT > 0) b->retargetT--;
    if (b->retargetT == 0) { b->retargetT = BEBOP_RETARGET_T; retarget = TRUE; }
    if (b->target >= nPl || !bebopPlayerOk(pls[b->target])) retarget = TRUE;
    if (retarget) {
        s16 cx = bebopGetCenterX(b);
        s16 best = 0x7FFF;
        u8 bi = 0xFF;
        for (u8 k = 0; k < nPl; k++) {
            if (!bebopPlayerOk(pls[k])) continue;
            s16 d = (s16)(babs((s16)(pcx(pls[k]) - cx)) + babs((s16)(getPlayerY(pls[k]) - b->y)));
            if (d < best) { best = d; bi = k; }
        }
        if (bi != 0xFF) b->target = bi;
    }
    if (b->target < nPl && bebopPlayerOk(pls[b->target])) return pls[b->target];
    return NULL;
}

// Tortugas en juego (turtles_in_play): con dos o mas, el contragolpe no se puede cortar.
static u8 bebopTurtles(Player** pls, u8 nPl) {
    u8 n = 0;
    for (u8 k = 0; k < nPl; k++) if (bebopPlayerOk(pls[k])) n++;
    return n;
}

// Velocidad de 'speed' (Q8) hacia (dx, dy): speeds_from_direction con el angulo exacto.
static u16 bebopIsqrt(u32 v) {
    u32 r = 0, bit = 1UL << 30;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return (u16)r;
}
static void bebopVec(s16 dx, s16 dy, s16 speed, s16* vx, s16* vy) {
    s32 d2 = (s32)dx * dx + (s32)dy * dy;
    if (d2 == 0) { *vx = 0; *vy = 0; return; }
    s16 len = (s16)bebopIsqrt((u32)d2);
    if (len < 1) len = 1;
    *vx = (s16)(((s32)dx * speed) / len);
    *vy = (s16)(((s32)dy * speed) / len);
}

// ---------------------------------------------------------------------------
// Golpes de Bebop contra las tortugas
// ---------------------------------------------------------------------------
static void bebopHitFly(Player* p, s16 ax) {
    if (isPlayerJumping(p)) playerHitBarsFlyAir(p, ax, BEBOP_CONTACT_DMG);
    else                    playerHitBarsFly(p, ax, BEBOP_CONTACT_DMG);
}

// Caja de ataque: centro 'fwdC' px adelante, media ancho 'halfW' (+ la tortuga), altura [atkY - atkH, atkY + atkH],
// profundidad 'dyTol'. Cada tortuga una vez por ataque (hitMask). attack 7 del arcade: vuela.
static void bebopAttack(Bebop* b, Player** pls, u8 nPl, s16 fwdC, s16 halfW, s16 atkY, s16 atkH, s16 dyTol) {
    s16 cx = bebopGetCenterX(b);
    s16 ax = (s16)(cx + b->dir * fwdC);
    for (u8 k = 0; k < nPl; k++) {
        u8 bit = (u8)(1 << k);
        if ((b->hitMask & bit) || !bebopPlayerOk(pls[k]) || !playerCanBeHitAir(pls[k])) continue;
        if (babs((s16)(getPlayerHurtCX(pls[k]) - ax)) > halfW + BEBOP_TURTLE_HALF_W) continue;
        if (babs((s16)(getPlayerY(pls[k]) - b->y)) > dyTol) continue;
        if (!heightHits(pls[k], (s16)(atkY - atkH), (s16)(atkY + atkH))) continue;
        b->hitMask |= bit;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        bebopHitFly(pls[k], cx);
    }
}

// ---------------------------------------------------------------------------
// Arranque de cada estado
// ---------------------------------------------------------------------------
static void bebopEnter(Bebop* b, BebopState s) {
    // (11/12) Sale de la embestida (pared, golpe, caida, muerte): se corta el sonido de la embestida, como en Rocksteady.
    if (b->state == BEBOP_CHARGE && s != BEBOP_CHARGE) XGM2_stopPCM(SOUND_PCM_CH3);
    b->state = s;
    b->timer = 0;
    b->frameTick = 0;
    b->phase = 0;
    b->hitMask = 0;
}

static void bebopFace(Bebop* b, const Player* t) {
    if (t) b->dir = (pcx(t) < bebopGetCenterX(b)) ? -1 : 1;
}

// De vuelta a pensar (routine 2): la movida en curso sigue si le queda tiempo.
static void bebopToThink(Bebop* b) {
    bebopEnter(b, BEBOP_IDLE);
    b->mvStarted = 0;
    b->vx = b->vy = 0;
}

static const u8 chargeOrder[4] = { 0, 1, 3, 2 };   // orden del arcade

// Golpe (enemy_bebop_punch_start): demora por cuadro 'punchDelay' (3; 1 al contragolpear).
static void bebopToPunch(Bebop* b, const Player* t, u8 nTurtles) {
    bool wasVuln = b->vuln;
    bebopEnter(b, BEBOP_UPPER);
    bebopFace(b, t);
    b->vuln = 1;
    if (!wasVuln && nTurtles >= 2) b->vuln = 0;     // contragolpe con 2 o mas tortugas: no se corta
    b->frame = 0xFF;
    b->phase = 0;                                   // cuadro de la animacion (0..6)
    b->frameTick = 0;
}

static void bebopToCharge(Bebop* b, const Player* t) {
    bebopEnter(b, BEBOP_WINDUP);
    bebopFace(b, t);
    b->vuln = 0;                                    // flags &= ~0xA: intocable toda la embestida
    b->phase = 0;
    bebopManual(b, BEBOP_ANIM_CHARGE, chargeOrder[0]);
}

static void bebopToShoot(Bebop* b, const Player* t) {
    bebopEnter(b, BEBOP_SHOOT);
    bebopFace(b, t);
    bebopManual(b, BEBOP_ANIM_SHOOT, 0);
}

// Contragolpe: golpe rapido, plan 1.
static void bebopStrikeBack(Bebop* b, const Player* t, u8 nTurtles) {
    b->plan = 1;
    b->punchDelay = BEBOP_PUNCH_DELAY_FAST;
    b->mvT = 0;
    bebopToPunch(b, t, nTurtles);
}

// Vuelo hacia atras (enemy_start_arc): se aleja hacia donde no mira.
static void bebopStartArc(Bebop* b) {
    b->vx = (s16)(-b->dir * BEBOP_ARC_VX_Q);
    b->vz = BEBOP_ARC_VZ_Q;
    b->accX = 0;
    b->accZ = 0;
    b->z = 0;
}
// Un cuadro de arco (enemy_arc_step): frena la X hasta 0 y acelera la caida hasta su limite.
static void bebopArcStep(Bebop* b) {
    if (b->vx > 0) { b->vx = (s16)(b->vx - BEBOP_ARC_DRAG_Q); if (b->vx < 0) b->vx = 0; }
    else if (b->vx < 0) { b->vx = (s16)(b->vx + BEBOP_ARC_DRAG_Q); if (b->vx > 0) b->vx = 0; }
    s16 v = (s16)(b->vz - BEBOP_ARC_GRAV_Q);
    if (v >= BEBOP_ARC_VZ_MIN) b->vz = v;
}

// ---------------------------------------------------------------------------
// (12/10) Embestida doble (ver bebop.h)
// ---------------------------------------------------------------------------
bool bebopDuoFree(const Bebop* b) {
    return (bool)(b->state == BEBOP_IDLE && b->hp > 0 && !b->duo);
}

void bebopDuoGo(Bebop* b, s16 cx, s16 lane, s8 dir) {
    b->duoX = cx; b->duoY = lane; b->duoDir = dir; b->duo = 1;
    bebopEnter(b, BEBOP_DUO_MOVE);
    b->accX = b->accY = 0;
    b->vuln = 1;
    bebopManual(b, BEBOP_ANIM_WALK, 0);
}

bool bebopDuoActive(const Bebop* b) {
    return (bool)(b->duo && (b->state == BEBOP_DUO_MOVE || b->state == BEBOP_DUO_WAIT));
}
bool bebopDuoWaiting(const Bebop* b) { return (bool)(b->duo && b->state == BEBOP_DUO_WAIT); }

void bebopDuoCharge(Bebop* b) {
    bebopEnter(b, BEBOP_WINDUP);
    b->dir = b->duoDir;
    b->vuln = 0;
    b->phase = 0;
    bebopManual(b, BEBOP_ANIM_CHARGE, chargeOrder[0]);
}

bool bebopDuoCharging(const Bebop* b) {
    return (bool)(b->duo && (b->state == BEBOP_WINDUP || b->state == BEBOP_CHARGE));
}

void bebopDuoBump(Bebop* b, s8 slideDir) {
    bebopEnter(b, BEBOP_DOWN);
    b->vuln = 0;
    b->duo = 1;                   // caida de la embestida doble: sentado deslizando
    b->slideDir = slideDir;
    b->dir = (s8)-slideDir;       // mira al que lo choco
    b->accX = 0;
    b->z = 0;
    bebopManual(b, BEBOP_ANIM_HURT, 3);
}

void bebopDuoCancel(Bebop* b) {
    bool wasDuoState = (bool)(b->state == BEBOP_DUO_MOVE || b->state == BEBOP_DUO_WAIT);
    b->duo = 0;
    if (wasDuoState) { bebopToThink(b); b->vuln = 1; }
}

// ---------------------------------------------------------------------------
// Golpe de una tortuga (enemy_bebop_hit)
// ---------------------------------------------------------------------------
bool bebopDamage(Bebop* b, s16 dmg) {
    return bebopDamageFrom(b, dmg, (s16)(bebopGetCenterX(b) + b->dir));
}

bool bebopDamageEx(Bebop* b, s16 dmg, bool special) {
    return bebopDamage(b, (special && dmg < BEBOP_SPECIAL_DMG) ? BEBOP_SPECIAL_DMG : dmg);
}

bool bebopDamageFrom(Bebop* b, s16 dmg, s16 attackerCX) {
    if (!bebopCanBeHit(b)) return FALSE;
    // turtle_attack_damages: (vida, barras por caida)
    u8 lo, hi;
    if (dmg >= BEBOP_SPECIAL_DMG)       { lo = BEBOP_DMG_SPECIAL_LO; hi = BEBOP_DMG_SPECIAL_HI; }
    else if (dmg >= BEBOP_JUMPKICK_DMG) { lo = BEBOP_DMG_KICK_LO;    hi = BEBOP_DMG_KICK_HI; }
    else                                { lo = BEBOP_DMG_NORMAL_LO;  hi = BEBOP_DMG_NORMAL_HI; }
    if (CHEAT_DMG(dmg) != dmg) { b->health = 0; b->hp = 0; }   // (30/11) codigo de prueba
    else if (b->health > lo) {
        b->health = (u8)(b->health - lo);
    } else {
        b->health = 0;
        if (b->hp <= hi) b->hp = 0;
        else             b->hp = (s16)(b->hp - hi);
    }

    b->vuln = 0;
    b->duo = 0;           // pincer_charge = 0 (el nivel cancela la embestida doble)
    b->mvT = 0;
    b->attackerCX = attackerCX;

    if (b->hp <= 0 && b->health == 0) {
        b->hp = 0;
        bossMusicDeath();          // (13/11) se corta el tema del jefe (con Rocksteady, el del ultimo)
        bebopEnter(b, BEBOP_DEAD);
        bebopFlashSet(b, 0);
        if (attackerCX != bebopGetCenterX(b)) b->dir = (attackerCX < bebopGetCenterX(b)) ? -1 : 1;
        bebopStartArc(b);
        bebopManual(b, BEBOP_ANIM_HURT, 1);
        XGM2_playPCMEx(boss_scream_bebop_vo, sizeof(boss_scream_bebop_vo),
                       SOUND_PCM_CH2, 15, TRUE, FALSE);
        return TRUE;
    }
    if (b->health == 0) {
        // Caida: mira a quien le pego y sale despedido hacia atras.
        bebopEnter(b, BEBOP_DOWN);
        if (attackerCX != bebopGetCenterX(b)) b->dir = (attackerCX < bebopGetCenterX(b)) ? -1 : 1;
        bebopStartArc(b);
        bebopManual(b, BEBOP_ANIM_HURT, 1);
        return FALSE;
    }
    // De frente (la tortuga del lado al que mira) o por la espalda.
    s16 rel = (s16)((attackerCX - bebopGetCenterX(b)) * b->dir);
    bebopEnter(b, BEBOP_HURT);
    b->behind = (u8)((rel < 0) ? 1 : 0);
    bebopManual(b, BEBOP_ANIM_HURT, BEBOP_HURT_FR_HIT);
    return FALSE;
}

// ---------------------------------------------------------------------------
// PENSAR (enemy_bebop_think) y sus movidas
// ---------------------------------------------------------------------------
// bebop_attacks: por plan, alcance en lane, alcance en X, ataque y chance sobre 100.
enum { ATK_SHOOT = 0, ATK_PUNCH, ATK_CHARGE };
static const u8 atkReachY[4] = { 6, 6, 16, 6 };
static const u8 atkReachX[4] = { 192, 44, 128, 192 };
static const u8 atkMove[4]   = { ATK_SHOOT, ATK_PUNCH, ATK_CHARGE, ATK_SHOOT };
static const u8 atkChance[4] = { 40, 40, 30, 40 };
// bebop_far_moves: 40 hacia el frente, 35 acercarse, 10 a su lane, 15 parado.
static const u8 planChance[4] = { 40, 35, 10, 15 };
enum { PLAN_FRONT = 0, PLAN_CLOSE, PLAN_LEVEL, PLAN_STAND };

static void bebopWalkAnim(Bebop* b, bool moving) {
    if (!moving) {
        if (b->anim != BEBOP_ANIM_IDLE || b->frame != 0xFF) bebopAuto(b, BEBOP_ANIM_IDLE);
        return;
    }
    if (b->anim != BEBOP_ANIM_WALK || b->frame == 0xFF) { b->frameTick = 0; bebopManual(b, BEBOP_ANIM_WALK, 0); }
    if (++b->frameTick >= BEBOP_WALK_TICKS) {
        b->frameTick = 0;
        bebopManual(b, BEBOP_ANIM_WALK, (u8)((b->frame + 1) % 6));
    }
}

// Devuelve TRUE si arranco un ataque.
static bool bebopThink(Bebop* b, Player* t, u8 nTurtles, s16 camX) {
    s16 cx = bebopGetCenterX(b);
    s16 tcx = t ? pcx(t) : cx;
    s16 tcy = t ? getPlayerY(t) : b->y;
    s16 dx = babs((s16)(tcx - cx));
    s16 dy = babs((s16)(tcy - b->y));

    // Ataques: la tortuga no esta en pleno golpe (routine != 4) y Bebop esta en pantalla.
    if (t && t->state != STATE_HURT && cx >= camX && cx < camX + BEBOP_SCREEN_W) {
        if (dx >= BEBOP_FAR_DX) {
            u8 p = (u8)(b->plan & 3);
            if (brand(100) < atkChance[p] && dy <= atkReachY[p] && dx <= atkReachX[p]) {
                switch (atkMove[p]) {
                    case ATK_SHOOT:  bebopToShoot(b, t); break;
                    case ATK_PUNCH:  bebopToPunch(b, t, nTurtles); break;
                    default:         bebopToCharge(b, t); break;
                }
                return TRUE;
            }
        } else if (dy < BEBOP_NEAR_DY) {
            bebopToPunch(b, t, nTurtles);
            return TRUE;
        }
    }

    if (b->mvT == 0) {
        u16 roll = brand(100);
        u8 p = 0;
        while (p < 4 && roll >= planChance[p]) { roll = (u16)(roll - planChance[p]); p++; }
        if (p >= 4) p = 0;
        b->plan = p;
        b->mvStarted = 0;
    }

    // --- la movida del plan ---
    if (!b->mvStarted) {
        b->mvStarted = 1;
        b->aimT = 1;
        b->vx = b->vy = 0;
        if (b->plan == PLAN_STAND) {
            bebopFace(b, t);
            b->mvT = BEBOP_STAND_T;
            bebopAuto(b, brand(2) ? BEBOP_ANIM_TAUNT : BEBOP_ANIM_IDLE);
            return FALSE;
        }
        b->mvT = BEBOP_WALK_MOVE_T;
        b->frame = 0xFF;
    }
    if (b->mvT > 0) b->mvT--;
    if (b->plan == PLAN_STAND) return FALSE;

    if (t && --b->aimT == 0) {
        b->aimT = BEBOP_AIM_T;
        bebopFace(b, t);
        s16 vx = 0, vy = 0;
        if (b->plan == PLAN_FRONT) {
            // A 0x50 delante de la tortuga, de su lado; x a la mitad (a la cuarta parte cerca), y a la mitad alineado.
            s16 px = (s16)(tcx - b->dir * BEBOP_FRONT_DX);
            bebopVec((s16)(px - cx), (s16)(tcy - b->y), BEBOP_FRONT_Q, &vx, &vy);
            vx = (s16)(vx >> 1);
            if (dx <= BEBOP_FRONT_DX) vx = (s16)(vx >> 1);
            if (dy <= 2) vy = (s16)(vy >> 1);
        } else if (b->plan == PLAN_CLOSE) {
            // A 0x30 delante mientras no este en su lane; alineado se planta.
            if (dy > 4) {
                s16 px = (s16)(tcx - b->dir * BEBOP_CLOSE_DX);
                bebopVec((s16)(px - cx), (s16)(tcy - b->y), BEBOP_CLOSE_Q, &vx, &vy);
            }
        } else {
            // A su lane primero (1 px/cuadro) y despues hacia ella (0,5; 1 a 0x50 o mas).
            if (dy > 4) {
                vy = (tcy < b->y) ? -BEBOP_LEVEL_Q : BEBOP_LEVEL_Q;
            } else {
                vx = (s16)(b->dir * ((dx >= BEBOP_FRONT_DX) ? BEBOP_LEVEL_Q : BEBOP_LEVEL_Q / 2));
            }
        }
        b->vx = vx;
        b->vy = vy;
    }
    moveQ(&b->x, &b->accX, b->vx);
    moveQ(&b->y, &b->accY, b->vy);
    bebopWalkAnim(b, (bool)(b->vx != 0 || b->vy != 0));
    return FALSE;
}

// ---------------------------------------------------------------------------
// Un frame de jefe
// ---------------------------------------------------------------------------
static const u8 punchBase[7] = { 1, 1, 1, 1, 1, 1, 10 };   // anim 0x05A9BE (+ punch_delay cada cuadro)
static const u8 punchArt[7]  = { 0, 1, 2, 2, 3, 4, 4 };    // nuestros cuadros: 3 = golpe bajo, 4 = alto

void bebopUpdate(Bebop* b, Player** pls, u8 nPl, s16 camX, s16 camY) {
    b->cameraOffsetX = camX;
    b->cameraOffsetY = camY;
    b->fc++;

    bebopShotUpdate(pls, nPl, camX, camY);

    if (b->state == BEBOP_INACTIVE || b->state == BEBOP_GONE) return;
    switch (b->state) { case BEBOP_IDLE: case BEBOP_WINDUP: case BEBOP_CHARGE: case BEBOP_UPPER: case BEBOP_SHOOT: case BEBOP_HURT: case BEBOP_DUO_MOVE: case BEBOP_DUO_WAIT: cpuAllyTarget((s16)(b->x + BEBOP_FRAME_W / 2), b->y, 0); break; default: break; }   // (03/12) co-op CPU

    bool entrance = (bool)(b->state == BEBOP_FALL || b->state == BEBOP_ON_CAR || b->state == BEBOP_JUMP_DOWN);
    if (!entrance && b->state != BEBOP_DEAD) bebopFlashUpdate(b);

    Player* t = entrance ? NULL : bebopTarget(b, pls, nPl);
    u8 nT = bebopTurtles(pls, nPl);
    s16 cx = bebopGetCenterX(b);
    s16 tcx = t ? pcx(t) : cx;
    s16 tcy = t ? getPlayerY(t) : b->y;
    s16 dx = babs((s16)(tcx - cx));
    if (!entrance && b->timer < 0xFFFF) b->timer++;

    switch (b->state) {

    // --- ENTRADA: caida diagonal al techo del auto -------------------------
    case BEBOP_FALL: {
        s16 total = BEBOP_FALL_TICKS;
        s16 done  = (s16)(total - (s16)b->timer);
        s16 gone = (s16)(total - done);
        b->x = (s16)(b->fromX + ((b->arena->carX - b->fromX) * done) / total
                     - BEBOP_FRAME_W / 2);
        b->y = b->arena->carY;
        b->z = (s16)((BEBOP_FALL_FROM_DZ * gone * gone) / (total * total));
        b->dir = 1;
        if (b->timer > 0) b->timer--;
        if (b->timer == 0) {
            b->z = 0;
            b->state = BEBOP_ON_CAR;
            b->timer = b->arena->carHold ? b->arena->carHold : BEBOP_CAR_HOLD;
            bebopManual(b, BEBOP_ANIM_IDLE, 0);
        }
        break;
    }

    case BEBOP_ON_CAR:
        b->dir = -1;                       // se da vuelta hacia las tortugas
        if (b->timer > 0) b->timer--;
        if (b->timer == 0) {
            b->fromX = b->arena->carX;
            b->fromY = b->arena->carY;
            b->state = BEBOP_JUMP_DOWN;
            b->timer = BEBOP_JUMP_TICKS;
            bebopManual(b, BEBOP_ANIM_CHARGE, 1);
        }
        break;

    // --- ENTRADA: salto del auto a la calle --------------------------------
    case BEBOP_JUMP_DOWN: {
        s16 total = BEBOP_JUMP_TICKS;
        s16 done  = (s16)(total - (s16)b->timer);
        b->x = (s16)(b->fromX + ((b->arena->landX - b->fromX) * done) / total
                     - BEBOP_FRAME_W / 2);
        b->y = (s16)(b->fromY + ((b->arena->landY - b->fromY) * done) / total);
        b->z = (s16)((4 * BEBOP_JUMP_APEX * done * (total - done)) / (total * total));
        if (b->timer > 0) b->timer--;
        if (b->timer == 0) {
            b->z = 0;
            b->x = (s16)(b->arena->landX - BEBOP_FRAME_W / 2);
            b->y = b->arena->landY;
            bebopToThink(b);
            b->vuln = 1;                   // enemy_bebop_enter_ready: ya se le puede pegar
            b->mvT = 0;
            b->retargetT = 1;
        }
        break;
    }

    // --- PENSAR ------------------------------------------------------------
    case BEBOP_IDLE:
    case BEBOP_WALK:
        bebopThink(b, t, nT, camX);
        break;

    // --- EMBESTIDA ---------------------------------------------------------
    case BEBOP_WINDUP:
        if (++b->frameTick >= BEBOP_CHARGE_TICKS) {
            b->frameTick = 0;
            b->phase++;
            bebopManual(b, BEBOP_ANIM_CHARGE, chargeOrder[b->phase & 3]);
        }
        if (b->timer >= (b->duo ? BEBOP_DUO_WINDUP_T : BEBOP_WINDUP_T)) {
            u8 ph = b->phase;
            bebopEnter(b, BEBOP_CHARGE);
            b->phase = ph;
            b->accX = 0;
            // (11/12) Mismo SFX que la embestida de Rocksteady, al empezar a correr (canal PCM 3, prioridad 15).
            XGM2_playPCMEx(rocksteady_charge_sfx, sizeof(rocksteady_charge_sfx),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
        }
        break;

    case BEBOP_CHARGE: {
        if (++b->frameTick >= BEBOP_CHARGE_TICKS) {
            b->frameTick = 0;
            b->phase++;
            bebopManual(b, BEBOP_ANIM_CHARGE, chargeOrder[b->phase & 3]);
        }
        moveQ(&b->x, &b->accX, (s16)(b->dir * BEBOP_CHARGE_Q));
        // Sigue la lane de la tortuga a 2 px/cuadro (no en la embestida doble).
        if (!b->duo && t && babs((s16)(tcy - b->y)) >= 3)
            moveQ(&b->y, &b->accY, (s16)((tcy < b->y) ? -BEBOP_CHARGE_VY_Q : BEBOP_CHARGE_VY_Q));
        bebopAttack(b, pls, nPl, BEBOP_CHARGE_FWD_C, BEBOP_CHARGE_HALF_W,
                    BEBOP_CHARGE_Y, BEBOP_CHARGE_ATK_H, BEBOP_CHARGE_DY);
        s16 c = bebopGetCenterX(b);
        if ((b->dir < 0 && c <= b->arena->xMin) || (b->dir > 0 && c >= b->arena->xMax)) {
            // La pared: se le puede pegar otra vez y se va al frente de la tortuga (plan 0).
            b->duo = 0;
            bebopToThink(b);
            b->vuln = 1;
            b->plan = PLAN_FRONT;
            b->mvT = 1;
        }
        break;
    }

    // --- GOLPE ---------------------------------------------------------------
    case BEBOP_UPPER: {
        if (b->frameTick == 0) {
            if (b->phase >= 7) {
                // Fin: a pensar, con otra movida.
                b->punchDelay = BEBOP_PUNCH_DELAY;
                bebopToThink(b);
                b->vuln = 1;
                b->mvT = 0;
                break;
            }
            b->frameTick = (u8)(punchBase[b->phase] + b->punchDelay);
            bebopManual(b, BEBOP_ANIM_UPPER, punchArt[b->phase]);
            b->phase++;
        }
        b->frameTick--;
        u8 f = (u8)(b->phase - 1);       // cuadro del arcade en pantalla
        if (f == 4)
            bebopAttack(b, pls, nPl, BEBOP_PUNCH_FWD_C, BEBOP_PUNCH_HALF_W,
                        BEBOP_PUNCH_LOW_Y, BEBOP_PUNCH_ATK_H, BEBOP_PUNCH_DY);
        else if (f == 5)
            bebopAttack(b, pls, nPl, BEBOP_PUNCH_FWD_C, BEBOP_PUNCH_HALF_W,
                        BEBOP_PUNCH_HIGH_Y, BEBOP_PUNCH_ATK_H, BEBOP_PUNCH_DY);
        // El contragolpe avanza mientras la tortuga este a 40 px o mas.
        if (b->punchDelay == BEBOP_PUNCH_DELAY_FAST && dx >= BEBOP_FAR_DX)
            moveQ(&b->x, &b->accX, (s16)(b->dir * BEBOP_PUNCH_LUNGE_Q));
        break;
    }

    // --- DISPARO -----------------------------------------------------------
    case BEBOP_SHOOT: {
        u16 a = b->timer;                  // 1.. (cuadros desde que empezo)
        u8 f = (a < 6) ? 0 : (a < 12) ? 1 : (a < 18) ? 2 : (a < BEBOP_SHOT_FIRST) ? 3 : 4;
        bebopManual(b, BEBOP_ANIM_SHOOT, f);
        if (a >= BEBOP_SHOT_FIRST && ((a - BEBOP_SHOT_FIRST) % BEBOP_SHOT_EVERY) == 0) {
            if (a == BEBOP_SHOT_FIRST) sfxBebopGun(14);   // (16/11) una vez por ronda de 3 aros (0,57 s)
            bebopShotSpawn((s16)(bebopGetCenterX(b) + b->dir * BEBOP_SHOT_X0), b->y, b->dir);
            if (a >= BEBOP_SHOT_FIRST + (BEBOP_SHOT_RINGS - 1) * BEBOP_SHOT_EVERY) {
                bebopToThink(b);
                b->mvT = 0;
            }
        }
        break;
    }

    // --- GOLPEADO: de frente 18 cuadros, por la espalda 48; despues contragolpea ---
    case BEBOP_HURT:
        if (b->behind) {
            bebopManual(b, BEBOP_ANIM_HURT, (u8)((b->timer / 8) & 1));
            if (b->timer >= BEBOP_STAGGER_T) bebopStrikeBack(b, t, nT);
        } else {
            bebopManual(b, BEBOP_ANIM_HURT, (b->timer <= 6) ? 0 : 1);
            if (b->timer >= BEBOP_FLINCH_T) bebopStrikeBack(b, t, nT);
        }
        break;

    // --- CAIDA ---------------------------------------------------------------
    case BEBOP_DOWN:
        if (b->duo) {
            // (12/10) Despedido por el choque con Rocksteady: sentado deslizando (3) y arrodillado (4).
            if (b->timer <= BEBOP_DUO_SLIDE_F) {
                moveQ(&b->x, &b->accX, (s16)(b->slideDir * BEBOP_DUO_SLIDE_Q));
                if (b->timer == BEBOP_DUO_SLIDE_F) bebopManual(b, BEBOP_ANIM_HURT, 4);
            }
            if (b->timer >= BEBOP_DUO_KD_T) {
                bebopEnter(b, BEBOP_GETUP);
                b->phase = 1;              // despues de levantarse: a pensar
            }
            break;
        }
        if (b->phase == 0) {
            // En el aire (enemy_bebop_knocked_down_fall).
            moveQ(&b->x, &b->accX, b->vx);
            moveQ(&b->z, &b->accZ, b->vz);
            bebopArcStep(b);
            if (b->z <= 0 && b->vz < 0) {
                b->z = 0; b->accZ = 0;
                b->phase = 1; b->timer = 0;
                bebopManual(b, BEBOP_ANIM_HURT, BEBOP_HURT_FR_DOWN);
            }
        } else if (b->phase == 1) {
            // Desliza (kd_fall, 6 cuadros) ...
            if (b->vx) { moveQ(&b->x, &b->accX, b->vx); bebopArcStep(b); }
            if (b->timer >= BEBOP_KD_SLIDE_T) { b->phase = 2; b->timer = 0; }
        } else if (b->timer >= BEBOP_KD_LIE_T) {
            // ... tirado 20 cuadros, recupera la vida (bebop_health_2) y se levanta.
            b->health = (u8)(bebopHealth2[bebopDiff()] & 0xFF);
            bebopEnter(b, BEBOP_GETUP);
            b->phase = 0;
        }
        break;

    case BEBOP_GETUP: {
        u8 f = (u8)(BEBOP_HURT_FR_GETUP + b->timer / 8);
        if (f > 5) f = 5;
        bebopManual(b, BEBOP_ANIM_HURT, f);
        if (b->timer < BEBOP_GETUP_T) break;
        if (b->phase) { bebopToThink(b); b->vuln = 1; b->mvT = 0; }   // embestida doble
        else          bebopStrikeBack(b, t, nT);
        break;
    }

    // --- (12/10) EMBESTIDA DOBLE: ir al borde y esperar --------------------
    case BEBOP_DUO_MOVE: {
        u16 tq = (u16)(b->accY + BEBOP_DUO_WALK_Q);    // paso entero de este cuadro (mismo para X e Y)
        b->accY = (u8)(tq & 0xFF);
        s16 step = (s16)(tq >> 8);
        s16 c  = bebopGetCenterX(b);
        if (c != b->duoX) b->dir = (b->duoX < c) ? -1 : 1;
        if (c < b->duoX) c = (s16)((b->duoX - c < step) ? b->duoX : c + step);
        else if (c > b->duoX) c = (s16)((c - b->duoX < step) ? b->duoX : c - step);
        b->x = (s16)(c - BEBOP_FRAME_W / 2);
        if (b->y < b->duoY) b->y = (s16)((b->duoY - b->y < step) ? b->duoY : b->y + step);
        else if (b->y > b->duoY) b->y = (s16)((b->y - b->duoY < step) ? b->duoY : b->y - step);
        bebopWalkAnim(b, TRUE);
        if (bebopGetCenterX(b) == b->duoX && b->y == b->duoY) {
            bebopEnter(b, BEBOP_DUO_WAIT);
            b->dir = b->duoDir;
            bebopAuto(b, BEBOP_ANIM_IDLE);
        }
        break;
    }

    case BEBOP_DUO_WAIT:
        b->dir = b->duoDir;
        break;

    // --- MUERTE: el mismo vuelo, desliza 8, parpadea 120 y desaparece -------
    case BEBOP_DEAD:
        if (b->phase == 0) {
            moveQ(&b->x, &b->accX, b->vx);
            moveQ(&b->z, &b->accZ, b->vz);
            bebopArcStep(b);
            if (b->z <= 0 && b->vz < 0) {
                b->z = 0; b->accZ = 0;
                b->phase = 1; b->timer = 0;
                bebopManual(b, BEBOP_ANIM_HURT, BEBOP_HURT_FR_DOWN);
            }
        } else if (b->phase == 1) {
            if (b->vx) { moveQ(&b->x, &b->accX, b->vx); bebopArcStep(b); }
            if (b->timer >= BEBOP_DEAD_SLIDE_T) { b->phase = 2; b->timer = 0; b->blink = 0; }
        } else {
            // enemy_bebop_defeated_blink: invierte la visibilidad cada cuadro mientras (cuenta & 0x10) == 0.
            u16 left = (u16)(BEBOP_DEAD_HOLD - b->timer + 1);
            if ((left & 0x10) == 0) b->blink ^= 1;
            if (b->sprite) SPR_setVisibility(b->sprite, b->blink ? HIDDEN : VISIBLE);
            if (b->timer >= BEBOP_DEAD_HOLD) {
                b->state = BEBOP_GONE;
                bebopRelease(b);
                return;
            }
        }
        break;

    default:
        break;
    }

    // Recorte del area: durante la entrada NO se aplica (esta en el aire, y la
    // tabla de la calle lo dejaria clavado, igual que a los foot soldiers).
    if (b->state != BEBOP_FALL && b->state != BEBOP_ON_CAR &&
        b->state != BEBOP_JUMP_DOWN) {
        s16 c = clampS16b(bebopGetCenterX(b), b->arena->xMin, b->arena->xMax);
        b->x = (s16)(c - BEBOP_FRAME_W / 2);
        b->y = bebopClampLane(b->arena, c, b->y);
    }

    bebopRender(b);
}

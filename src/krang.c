#include "krang.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "difficulty.h"  // (20/10) vida segun jugadores
#include "audio.h"    // hit_turtles, boss_hit, electric_shock_sfx, ...
#include "enemy.h"    // sprDefragLock (las explosiones comparten tiles)
#include "sfx_mix.h"

// ===========================================================================
// KRANG — ver krang.h. (10/12) Rehecho con la logica del arcade (tmnt-port-1.0.5, objects/krang.c).
// ===========================================================================

static s16 kabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 kclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }
static u16 krnd(u16 n)                 { return (u16)(random() % n); }   // random_below del arcade

// (10/12) Parte entera de una posicion en 1/256 px. La barrera obliga a leer el s32 entero en un registro: con
// "(s16)(campo >> 8)" gcc lee una palabra en la direccion IMPAR del medio del campo (visto en el desensamblado), y en
// el 68000 real eso es un address error.
static inline s16 kHi8(s32 v) { __asm__ ("" : "+d"(v)); return (s16)(v >> 8); }
#define KX(k) kHi8((k)->x8)
#define KY(k) kHi8((k)->y8)

// Centro de la tortuga en pantalla/mundo (screen_x del objeto del arcade), su lane y su altura.
static s16 pcx(const Player* p) { return (s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2); }
static s16 pz(const Player* p)  { return isPlayerJumping(p) ? getPlayerJumpZ(p) : 0; }

// Tortuga que el arcade considera: en juego, no knockeada y no siendo golpeada (routine != 4).
static bool kValid(const Player* p) {
    if (p->gameOver) return FALSE;
    return !(p->state == STATE_HURT || p->state == STATE_KO || p->state == STATE_KNOCKED_DOWN ||
             p->state == STATE_DEMUTANT || p->state == STATE_FROZEN);
}

// Golpe de Krang a una tortuga: en el piso o en el aire (las cajas del arcade miran la altura).
static void kHitFly(Player* p, s16 ax, u8 bars) {
    if (isPlayerJumping(p)) playerHitBarsFlyAir(p, ax, bars);
    else                    playerHitBarsFly(p, ax, bars);
}
static void kHitKnock(Player* p, s16 ax, u8 bars) {
    if (isPlayerJumping(p)) playerHitBarsKnockdownAir(p, ax, bars);
    else                    playerHitBarsKnockdown(p, ax, bars);
}
// [lo, hi] (altura sobre el piso) contra el cuerpo de la tortuga [z, z + KRANG_TURTLE_H].
static bool kHeightHits(const Player* p, s16 lo, s16 hi) {
    s16 z = pz(p);
    return lo <= z + KRANG_TURTLE_H && hi >= z;
}

// ---------------------------------------------------------------------------
// Tablas de la ROM
// ---------------------------------------------------------------------------
// krang_move_chances (0x00E4FE): [caminar, seguir, correr, pose] sobre 16, por la movida anterior:
// 0 entrada, 1 caminar, 2 seguir, 3 correr, 4 pose, 5 (sin uso), 6 patada/puno/golpe, 7 lasers.
static const u8 kMvChance[8][4] = {
    { 16, 0, 0, 0 }, { 5, 11, 0, 0 }, { 6, 4, 6, 0 }, { 8, 0, 3, 5 },
    { 12, 0, 0, 4 }, { 14, 0, 0, 2 }, { 16, 0, 0, 0 }, { 16, 0, 0, 0 } };
static const u8 kMvTimes[8] = { 24, 32, 40, 48, 56, 64, 96, 128 };          // krang_move_times (0x00E700)
// 16 direcciones (0 derecha, 4 abajo, 8 izquierda, 12 arriba), por paso (se mueve cada 2 cuadros).
static const s16 kWalkV[16][2] = {                                            // krang_walk_speeds (0x00E750)
    { 512, 0 }, { 474, 196 }, { 362, 362 }, { 196, 474 }, { 0, 512 }, { -196, 474 }, { -362, 362 }, { -474, 196 },
    { -512, 0 }, { -474, -196 }, { -362, -362 }, { -196, -474 }, { 0, -512 }, { 196, -474 }, { 362, -362 }, { 474, -196 } };
static const s16 kRunV[16][2] = {                                             // krang_charge_speeds (0x00E790)
    { 768, 0 }, { 711, 294 }, { 543, 543 }, { 294, 711 }, { 0, 768 }, { -294, 711 }, { -543, 543 }, { -711, 294 },
    { -768, 0 }, { -711, -294 }, { -543, -543 }, { -294, -711 }, { 0, -768 }, { 294, -711 }, { 543, -543 }, { 711, -294 } };
// boss_speeds (0x011EF2): krang_start_walk apunta con esta tabla (la de Traag) hasta el proximo cuadro multiplo de 16.
static const s16 kBossV[16][2] = {
    { 256, 0 }, { 237, 294 }, { 181, 543 }, { 98, 711 }, { 0, 768 }, { -98, 711 }, { -181, 543 }, { -237, 294 },
    { -256, 0 }, { -237, -294 }, { -181, -543 }, { -98, -711 }, { 0, -768 }, { 98, -711 }, { 181, -543 }, { 237, -294 } };
// Rayos por angulo (0 lejos, 1 medio, 2 empinado), mirando a la derecha: velocidad x / altura y altura de salida.
static const s16 kBoltVX[3] = { 2034, 1629, 1089 };
static const s16 kBoltVH[3] = { -1089, -1629, -2034 };
static const s16 kBoltZ0[3] = { 102, 94, 94 };
// krang_hover_heights (0x00E48A), 1/256 px, por (frame_count & 0x3E) / 2.
static const u16 kHover[32] = {
    0, 256, 512, 768, 1024, 1536, 2048, 2560, 3584, 4352, 5120, 6144, 7168, 7680, 7936, 8192,
    8192, 7936, 7680, 7168, 6144, 5120, 4352, 3584, 2560, 2048, 1536, 1024, 768, 512, 256, 0 };
// boss_explosion_x / _height (0x010F1C): donde sale cada una de las 10 explosiones (px, respecto de Krang).
static const s8 kBoomX[KRANG_BOOMS]  = { 0, -40, 40, -80, 80, 0, -80, 80, -40, 40 };
static const s8 kBoomZ[KRANG_BOOMS]  = { 16, 64, 64, 4, 0, 0, 56, 56, 0, 0 };
// anim 10 (la cabeza hablando): duracion de cada cuadro; se reparten nuestros 5 cuadros de la cabeza.
static const u8 kTalk[12] = { 8, 8, 24, 8, 8, 40, 8, 8, 8, 8, 8, 64 };

// boss_direction_to_target: una de 16 direcciones con los umbrales de pendiente (x*1000/y).
static u8 kDir16(s16 dx, s16 dy) {
    if (dx == 0) return (dy < 0) ? 12 : 4;
    if (dy == 0) return (dx < 0) ? 8 : 0;
    u32 ax = (u32)kabs(dx), ay = (u32)kabs(dy);
    u32 r = (ax * 1000) / ay;
    u8 b = (r < 199) ? 4 : (r < 668) ? 3 : (r < 1497) ? 2 : (r < 5027) ? 1 : 0;   // 0 horizontal .. 4 vertical
    u8 d = b;                                   // cuadrante derecha-abajo: 0..4
    if (dx < 0) d = (u8)(8 - d);
    if (dy < 0) d = (u8)((16 - d) & 15);
    return d;
}

// ---------------------------------------------------------------------------
// PUNO, RAYOS, CHISPA y EXPLOSIONES
// ---------------------------------------------------------------------------
static struct {
    bool    active;
    Sprite* sprite;
    s32     x8;           // centro del puno (mundo, 1/256 px)
    s16     lane;
    s8      dir;
    u8      fly;          // 0 = quieto en el brazo, 1 = volando
    u8      t;
    u8      hitMask;
} fist;

// state: 0 apagado, 1 esperando su turno, 2 volando, 3 chispa en el piso
static struct {
    u8      state;
    u8      delay, t, angle, spark, hitMask;
    s8      dir;
    s32     x8, h8;
    s16     lane;
    Sprite* sprite;
} bolts[KRANG_BOLTS];
static Sprite* zapSpr;
static Sprite* glowSpr;        // (10/12) el brillo de los ojos al apuntar (krang_eyeglow, encima del cuadro normal)
static u8      boltsWaiting;   // krang_lasers_waiting

// Explosiones del cuerpo: la de Baxter en PAL2 (krang_boom). Cuartos: 0 arriba-izq, 1 arriba-der, 2 abajo-izq,
// 3 abajo-der. Los de la izquierda con su arte (anim 0 / 1) y los de la derecha espejados apuntando a sus tiles
// (128 tiles por explosion); si no entra, el de arriba y 3 espejos (64); si ni eso, esa no se ve (el sonido si).
static struct {
    u8      state;        // 0 libre, 2 explotando
    Sprite* s[4];
    u8      owner[4];
    s16     cx, cy;       // centro (mundo)
    u8      frame, tick;
} booms[KRANG_BOOM_SLOTS];
static u8 whiteFlash;     // cuadros de sala en blanco que quedan
// (13/11) Cuadros que quedan del "I'm invincible!" de la cabeza (krang_speech_vo, CH2, prioridad 15): mientras dura,
// las explosiones suenan por CH3 para no pisar los argumentos de la voz.
static u16 voGuard;

static void boomsInit(void) {
    for (u16 i = 0; i < KRANG_BOOM_SLOTS; i++) {
        booms[i].state = 0;
        for (u16 q = 0; q < 4; q++) booms[i].s[q] = NULL;
    }
    whiteFlash = 0;
}

static void shotsInit(void) {
    fist.active = FALSE; fist.sprite = NULL;
    for (u16 i = 0; i < KRANG_BOLTS; i++) { bolts[i].state = 0; bolts[i].sprite = NULL; }
    zapSpr = NULL;
    glowSpr = NULL;
    boltsWaiting = 0;
    boomsInit();
}

static void fistFire(s16 x, s16 y, s8 dir) {
    if (!fist.sprite)
        fist.sprite = SPR_addSprite(&krang_fist, -80, -80, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    fist.active = TRUE;
    fist.x8 = (s32)(x + dir * KRANG_FIST_DX) << 8;
    fist.lane = (s16)(y - 2);
    fist.dir = dir;
    fist.fly = 0;
    fist.t = 0;
    fist.hitMask = 0;
    if (fist.sprite) {
        SPR_setAutoAnimation(fist.sprite, FALSE);
        SPR_setAnimAndFrame(fist.sprite, 0, 0);
        SPR_setHFlip(fist.sprite, dir < 0);
        SPR_setVisibility(fist.sprite, VISIBLE);
    }
}

static void fistHide(void) {
    fist.active = FALSE;
    if (fist.sprite) SPR_setVisibility(fist.sprite, HIDDEN);
}

// (01/12) Los sprites de los rayos se crean ANTES, escondidos y de a uno por cuadro, mientras Krang apunta: crearlos
// todos en el cuadro del disparo (junto con el cambio de cuadro de Krang, hasta 324 tiles) desbordaba la cola de DMA
// y se veia basura sobre su cabeza. n = 0..4 rayos, 5 chispa.
static void boltPreload(u8 n) {
    if (n < KRANG_BOLTS) {
        if (bolts[n].state || bolts[n].sprite) return;
        bolts[n].sprite = SPR_addSprite(&krang_laserbolt, -80, -80, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (bolts[n].sprite) {
            SPR_setAutoAnimation(bolts[n].sprite, FALSE);
            SPR_setVisibility(bolts[n].sprite, HIDDEN);
        }
    } else if (!zapSpr) {
        zapSpr = SPR_addSprite(&krang_zap, -80, -80, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (zapSpr) {
            SPR_setAutoAnimation(zapSpr, FALSE);
            SPR_setVisibility(zapSpr, HIDDEN);
        }
    }
}

// krang_lasers_fire: cinco rayos en la misma recta, con delay 8,6,4,2,0; el de delay 0 (sale primero) es el que deja
// la chispa en el piso.
static void boltsFire(s16 x, s16 y, s8 dir, u8 angle) {
    boltsWaiting = 0;
    for (u8 i = 0; i < KRANG_BOLTS; i++) {
        boltPreload(i);
        bolts[i].state   = 1;
        bolts[i].delay   = (u8)((KRANG_BOLTS - 1 - i) * 2);
        bolts[i].t       = 0;
        bolts[i].angle   = angle;
        bolts[i].spark   = (i == KRANG_BOLTS - 1);
        bolts[i].hitMask = 0;
        bolts[i].dir     = dir;
        bolts[i].x8      = (s32)(x + dir * KRANG_BOLT_X0) << 8;
        bolts[i].h8      = (s32)kBoltZ0[angle] << 8;
        bolts[i].lane    = (s16)(y - 2);
        if (bolts[i].sprite) {
            SPR_setFrame(bolts[i].sprite, angle);
            SPR_setHFlip(bolts[i].sprite, dir < 0);
        }
        boltsWaiting++;
    }
    boltPreload(KRANG_BOLTS);
    XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx), SOUND_PCM_CH3, 13, TRUE, FALSE);
}

static void boltHide(u16 i) {
    if (bolts[i].state == 1 && boltsWaiting) boltsWaiting--;
    bolts[i].state = 0;
    if (bolts[i].sprite) SPR_setVisibility(bolts[i].sprite, HIDDEN);
}

// --- Explosiones del cuerpo ---------------------------------------------------
static void boomRelease(u16 i) {
    for (u16 q = 0; q < 4; q++)
        if (booms[i].s[q]) { SPR_releaseSprite(booms[i].s[q]); booms[i].s[q] = NULL; }
}

static Sprite* boomMaster(u16 anim) {
    Sprite* s = SPR_addSprite(&krang_boom, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (s) SPR_setAnimAndFrame(s, (s16)anim, 0);
    return s;
}

static Sprite* boomMirror(const Sprite* m, u16 anim, bool hf, bool vf) {
    if (!m) return NULL;
    Sprite* s = SPR_addSpriteEx(&krang_boom, -128, -128,
                                TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE,
                                               m->attribut & TILE_INDEX_MASK), 0);
    if (!s) return NULL;
    SPR_setAnimAndFrame(s, (s16)anim, 0);
    SPR_setHFlip(s, hf);
    SPR_setVFlip(s, vf);
    return s;
}

// boss_start_explosion: la n-esima explosion, centrada en (cx, cy) de mundo.
static void boomStart(u8 n, s16 cx, s16 cy) {
    u16 i = (u16)(n % KRANG_BOOM_SLOTS);
    const u16 T = krang_boom.maxNumTile;
    Sprite** sp = booms[i].s;
    boomRelease(i);
    sprDefragLock = 1;            // los espejos apuntan a la VRAM de su dueno
    booms[i].state = 2;
    booms[i].frame = 0;
    booms[i].tick = 0;
    booms[i].cx = cx;
    booms[i].cy = cy;
    if (n == 0) whiteFlash = 4;          // flash blanco con la primera
    else if (n == 2) whiteFlash = 2;     // y uno corto con la tercera
    if (voGuard)
        XGM2_playPCMEx(foot_soldier_explode, sizeof(foot_soldier_explode), SOUND_PCM_CH3, 15, TRUE, FALSE);
    else
        sfxBoom(15);
    if (SPR_getLargestFreeVRAMBlock() < T) return;
    sp[0] = boomMaster(0);
    if (!sp[0]) return;
    if (SPR_getLargestFreeVRAMBlock() >= T) sp[2] = boomMaster(1);
    if (sp[2]) {                                   // mitad izquierda propia
        sp[1] = boomMirror(sp[0], 0, TRUE, FALSE);
        sp[3] = boomMirror(sp[2], 1, TRUE, FALSE);
        booms[i].owner[1] = 0; booms[i].owner[2] = 2; booms[i].owner[3] = 2;
    } else {                                       // un cuarto y 3 espejos
        sp[1] = boomMirror(sp[0], 0, TRUE,  FALSE);
        sp[2] = boomMirror(sp[0], 0, FALSE, TRUE);
        sp[3] = boomMirror(sp[0], 0, TRUE,  TRUE);
        booms[i].owner[1] = booms[i].owner[2] = booms[i].owner[3] = 0;
    }
    booms[i].owner[0] = 0;
    for (u16 q = 0; q < 4; q++) if (sp[q]) {
        SPR_setAutoAnimation(sp[q], FALSE);
        SPR_setDepth(sp[q], (s16)(SPR_MIN_DEPTH + 1 + (n & 3)));
    }
}

static void boomsUpdate(s16 camX, s16 camY) {
    if (whiteFlash) whiteFlash--;
    if (voGuard) voGuard--;
    bool any = FALSE;
    for (u16 i = 0; i < KRANG_BOOM_SLOTS; i++) {
        if (!booms[i].state) continue;
        if (++booms[i].tick >= KRANG_BOOM_TICKS) {
            booms[i].tick = 0;
            if (++booms[i].frame >= KRANG_BOOM_FRAMES) {
                boomRelease(i);
                booms[i].state = 0;
                continue;
            }
            for (u16 q = 0; q < 4; q++)
                if (booms[i].s[q]) SPR_setFrame(booms[i].s[q], booms[i].frame);
        }
        any = TRUE;
        Sprite** sp = booms[i].s;
        for (u16 q = 1; q < 4; q++) {
            Sprite* m = sp[booms[i].owner[q]];
            if (!sp[q] || !m || booms[i].owner[q] == q) continue;
            u16 idx = m->attribut & TILE_INDEX_MASK;
            if ((sp[q]->attribut & TILE_INDEX_MASK) != idx) SPR_setVRAMTileIndex(sp[q], idx);
        }
        s16 x0 = (s16)(booms[i].cx - KRANG_BOOM_HALF - camX);
        s16 y0 = (s16)(booms[i].cy - KRANG_BOOM_HALF - camY);
        for (u16 q = 0; q < 4; q++)
            if (sp[q])
                SPR_setPosition(sp[q], (s16)(x0 + (q & 1) * KRANG_BOOM_HALF),
                                       (s16)(y0 + (q >> 1) * KRANG_BOOM_HALF));
    }
    if (!any && sprDefragLock) {
        bool had = FALSE;
        for (u16 i = 0; i < KRANG_BOOM_SLOTS; i++) if (booms[i].s[0]) had = TRUE;
        if (!had) sprDefragLock = 0;   // termino la ultima
    }
}

static void boomsReleaseAll(void) {
    bool had = FALSE;
    for (u16 i = 0; i < KRANG_BOOM_SLOTS; i++) {
        if (booms[i].state) had = TRUE;
        boomRelease(i);
        booms[i].state = 0;
    }
    if (had) sprDefragLock = 0;
    whiteFlash = 0;
}

bool krangWhiteFlash(void) { return whiteFlash != 0; }

// ---------------------------------------------------------------------------
// (23/10) "I'M INVINCIBLE!": el globo (krang_inv_bubble, PAL1) mientras suena krang_speech_vo, al caer a la sala (lo
// arranca level9_1 con bossVoStart, ver krangJustLanded) y cuando habla la cabeza. Va arriba del que habla, con la
// punta del globo (x ~37 del globo) hacia el, y sin meterse en el HUD (filas 0-3).
// ---------------------------------------------------------------------------
#define SAY_T          116     // lo que dura krang_speech_vo (1,92 s)
#define SAY_TAIL_X      36
#define SAY_W           64
#define SAY_H           32
#define SAY_TOP_MIN     34     // debajo del HUD
static Sprite* sayBub;
static u16     sayT;
static bool    landedNow;

static void sayStart(void) {
    if (!sayBub)
        sayBub = SPR_addSprite(LRES(krang_inv_bubble), -128, -128, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (sayBub) SPR_setDepth(sayBub, SPR_MIN_DEPTH);
    sayT = SAY_T;
}

static void sayRelease(void) {
    if (sayBub) { SPR_releaseSprite(sayBub); sayBub = NULL; }
    sayT = 0;
}

// (ax, ay): la boca del que habla, en pantalla.
static void sayStep(s16 ax, s16 ay) {
    if (!sayT) return;
    if (--sayT == 0) { sayRelease(); return; }
    if (!sayBub) return;
    s16 bx = kclamp((s16)(ax - SAY_TAIL_X), 4, (s16)(320 - SAY_W - 4));
    s16 by = (s16)(ay - SAY_H);
    if (by < SAY_TOP_MIN) by = SAY_TOP_MIN;
    SPR_setPosition(sayBub, bx, by);
}

bool krangJustLanded(void) {
    bool r = landedNow;
    landedNow = FALSE;
    return r;
}

// Puno, rayos y chispa: movimiento, golpes y dibujo. Despues las explosiones.
void krangShotsUpdate(Player** pls, u8 nPl, s16 camX, s16 camY) {
    // --- Puno (krang_fist_start / launch / fly) ---
    if (fist.active) {
        fist.t++;
        if (!fist.fly) {
            if (fist.t >= KRANG_FIST_HOLD) {       // anim 0 termina: sale volando y empieza a pegar
                fist.fly = 1;
                fist.t = 0;
                XGM2_playPCMEx(rocksteady_charge_sfx, sizeof(rocksteady_charge_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
            }
        } else {
            fist.x8 += (s32)fist.dir * KRANG_FIST_Q;
        }
        s16 fx = kHi8(fist.x8);
        if (fx < camX - 40 || fx > camX + 360) {
            fistHide();
        } else {
            if (fist.fly) {
                // Caja (0, 2, 10, 5, 10): ancho 10 + la tortuga 12, altura 50+2 +-5, profundidad 10 + 4.
                for (u8 k = 0; k < nPl; k++) {
                    u8 bit = (u8)(1 << k);
                    if ((fist.hitMask & bit) || !playerCanBeHitAir(pls[k])) continue;
                    if (kabs((s16)(getPlayerHurtCX(pls[k]) - fx)) > KRANG_FIST_HALF_W + KRANG_TURTLE_HALF_W) continue;
                    if (kabs((s16)(getPlayerY(pls[k]) - fist.lane)) > KRANG_FIST_DY) continue;
                    if (!kHeightHits(pls[k], KRANG_FIST_Z + KRANG_FIST_ATK_Y - KRANG_FIST_ATK_H,
                                             KRANG_FIST_Z + KRANG_FIST_ATK_Y + KRANG_FIST_ATK_H)) continue;
                    fist.hitMask |= bit;
                    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                    kHitFly(pls[k], fx, KRANG_FIST_DMG);   // attack 0x87 del arcade: vuela
                }
            }
            if (fist.sprite) {
                // anim 1: los 5 cuadros (puno solo, chispa, chispa grande, bola, estela) cada 3 ticks, en loop.
                SPR_setFrame(fist.sprite, fist.fly ? (u8)((fist.t / 3) % 5) : 0);
                // El puno esta en x 34..63 / y 6..16 de su celda de 64x24 (centro 49,11; espejado: 14,11).
                s16 left = (fist.dir > 0) ? (s16)(fx - 49) : (s16)(fx - 14);
                SPR_setPosition(fist.sprite, left - camX, fist.lane - KRANG_FIST_Z - 11 - camY);
                SPR_setDepth(fist.sprite, (s16)(-(fist.lane) - 1));
            }
        }
    }

    // --- Rayos y chispa (krang_laser_wait / fly / spark) ---
    bool zapOn = FALSE;
    for (u16 i = 0; i < KRANG_BOLTS; i++) {
        __typeof__(bolts[0])* b = &bolts[i];
        if (!b->state) continue;
        if (b->state == 1) {
            if (b->delay == 0) { b->state = 2; if (boltsWaiting) boltsWaiting--; }
            else b->delay--;
        } else if (b->state == 2) {
            b->x8 += (s32)b->dir * kBoltVX[b->angle];
            b->h8 += kBoltVH[b->angle];
            if (b->h8 < 0) {
                if (b->spark) { b->state = 3; b->h8 = 0; b->t = 0; }
                else { boltHide(i); continue; }
            }
        } else {
            if (++b->t >= KRANG_SPARK_T) { boltHide(i); continue; }
        }
        s16 bx = kHi8(b->x8);
        s16 bh = kHi8(b->h8);
        // Caja del rayo (0, 8, 4, 4, 8) mientras espera y vuela; la chispa (anim 3) pega sus primeros 14 cuadros
        // con una caja que crece: ancho 2,2,4,4,6,8,8 y alto 2,2,4,4,4,4,4, a 8 px del piso.
        s16 hw = KRANG_BOLT_HALF_W, lo = (s16)(bh + KRANG_BOLT_ATK_Y - KRANG_BOLT_ATK_H), hi = (s16)(bh + KRANG_BOLT_ATK_Y + KRANG_BOLT_ATK_H);
        bool hurts = TRUE;
        if (b->state == 3) {
            static const u8 sw[7] = { 2, 2, 4, 4, 6, 8, 8 };
            static const u8 sh[7] = { 2, 2, 4, 4, 4, 4, 4 };
            hurts = (b->t < KRANG_SPARK_HURT_T);
            u8 st = (u8)(b->t >> 1); if (st > 6) st = 6;
            hw = sw[st];
            lo = (s16)(KRANG_BOLT_ATK_Y - sh[st]);
            hi = (s16)(KRANG_BOLT_ATK_Y + sh[st]);
        }
        if (hurts) {
            for (u8 k = 0; k < nPl; k++) {
                u8 bit = (u8)(1 << k);
                if ((b->hitMask & bit) || !playerCanBeHitAir(pls[k])) continue;
                if (kabs((s16)(getPlayerHurtCX(pls[k]) - bx)) > hw + KRANG_TURTLE_HALF_W) continue;
                if (kabs((s16)(getPlayerY(pls[k]) - b->lane)) > KRANG_BOLT_DY) continue;
                if (!kHeightHits(pls[k], lo, hi)) continue;
                b->hitMask |= bit;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                kHitFly(pls[k], bx, KRANG_BOLT_DMG);    // laser, attack 7 del arcade: vuela
                XGM2_playPCMEx(shock_pain_vo, sizeof(shock_pain_vo), SOUND_PCM_CH2, 12, TRUE, FALSE);
            }
        }
        if (b->state == 3) {
            // Secuencia del arcade (anim 3 de los lasers), 2 ticks por paso: chispa, vacio, chico, vacio, chico,
            // vacio, grande, vacio, grande, vacio, grande, vacio, chico. 255 = apagado.
            static const u8 zapSeq[13] = { 0, 255, 1, 255, 1, 255, 2, 255, 2, 255, 2, 255, 1 };
            u8 st = (u8)(b->t >> 1);
            u8 zf = (st < 13) ? zapSeq[st] : 255;
            if (b->sprite) SPR_setVisibility(b->sprite, HIDDEN);
            if (zapSpr) {
                zapOn = (zf != 255);
                if (zapOn) SPR_setFrame(zapSpr, zf);
                SPR_setPosition(zapSpr, bx - 20 - camX, b->lane - 8 - 16 - camY);
                SPR_setDepth(zapSpr, (s16)(-(b->lane) - 3));
            }
        } else if (b->sprite) {
            // Celda de 32x24 con el rayo centrado; se dibuja centrado en la caja de ataque (8 px arriba del rayo).
            SPR_setPosition(b->sprite, bx - 16 - camX, b->lane - (bh + KRANG_BOLT_ATK_Y) - 12 - camY);
            SPR_setDepth(b->sprite, (s16)(-(b->lane) - 2));
            SPR_setVisibility(b->sprite, VISIBLE);
        }
    }
    if (zapSpr) SPR_setVisibility(zapSpr, zapOn ? VISIBLE : HIDDEN);
    boomsUpdate(camX, camY);
}

void krangShotsReleaseAll(void) {
    if (fist.sprite) { SPR_releaseSprite(fist.sprite); fist.sprite = NULL; }
    fist.active = FALSE;
    for (u16 i = 0; i < KRANG_BOLTS; i++) {
        if (bolts[i].sprite) { SPR_releaseSprite(bolts[i].sprite); bolts[i].sprite = NULL; }
        bolts[i].state = 0;
    }
    if (zapSpr) { SPR_releaseSprite(zapSpr); zapSpr = NULL; }
    if (glowSpr) { SPR_releaseSprite(glowSpr); glowSpr = NULL; }
    boltsWaiting = 0;
}

// ---------------------------------------------------------------------------
// KRANG
// ---------------------------------------------------------------------------
static u16 krangPal[16], krangPalBurn[16];
static u8  weakShown;     // la paleta que esta puesta en PAL2 (0 normal, 1 debil)

void krangInit(Krang* k) {
    sayBub = NULL; sayT = 0; landedNow = FALSE;   // (23/10)
    voGuard = 0;
    memset(k, 0, sizeof(Krang));
    k->state = KRANG_INACTIVE;
    k->dir = -1;
    k->hp = k->hpMax = diffBossHitsArcade(KRANG_HP, KRANG_HITS_PER_PLAYER);
    shotsInit();
}

static void setFrame(Krang* k, u8 anim, u8 frame) {
    SPR_setAnimAndFrame(k->sprite, anim, frame);
}

static void enter(Krang* k, KrangState s) {
    k->state = s;
    k->timer = 0;
    k->phase = 0;
    k->hitMask = 0;
}

void krangSpawn(Krang* k, s16 x, s16 arenaL, s16 arenaR, s16 laneT, s16 laneB) {
    for (u16 i = 0; i < 16; i++) krangPal[i] = krang_boss.palette->data[i];
    bossFlashBurn(krangPal, krangPalBurn);
    PAL_setPalette(PAL2, krangPal, DMA);
    k->weak = 0;
    weakShown = 0;
    if (!k->sprite)
        k->sprite = SPR_addSpriteSafe(&krang_boss, -160, -160, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    k->arenaL = arenaL; k->arenaR = arenaR;
    k->laneT = laneT;   k->laneB = laneB;
    k->x8 = (s32)x << 8;
    k->y8 = (s32)laneT << 8;           // (20/12) sale del portal: con los pies en el borde de atras de la sala (antes caia al medio)
    k->z = 0;
    k->vz = 0;
    k->dir = -1;
    k->vx = k->vy = 0;
    k->hp = k->hpMax = diffBossHitsArcade(KRANG_HP, KRANG_HITS_PER_PLAYER);
    k->vuln = 0;
    k->hitDelay = 0;
    k->posedLast = 0;
    enter(k, KRANG_GROW);
    if (k->sprite) {
        SPR_setAutoAnimation(k->sprite, FALSE);
        setFrame(k, KRANG_ANIM_GROW, 0);
        SPR_setVisibility(k->sprite, VISIBLE);
    }
}

bool krangIsDying(const Krang* k) {
    return k->state == KRANG_DEATH || k->state == KRANG_HEAD || k->state == KRANG_GONE;
}
bool krangIsGone(const Krang* k) { return k->state == KRANG_GONE; }

// --- Decisiones ---------------------------------------------------------------
// krang_find_close_turtle: |dy| < 11 y |dx| < 58 (de la 4ta tortuga a la 1ra). -1 si no hay; *left = esta a la izquierda.
static s8 findClose(const Krang* k, Player** pls, u8 nPl, bool* left) {
    s16 x = KX(k), y = KY(k);
    for (s16 i = (s16)nPl - 1; i >= 0; i--) {
        Player* p = pls[i];
        if (!kValid(p)) continue;
        if (kabs((s16)(getPlayerY(p) - y)) >= KRANG_CLOSE_DY) continue;
        s16 dx = (s16)(pcx(p) - x);
        if (kabs(dx) >= KRANG_CLOSE_DX) continue;
        *left = (dx < 0);
        return (s8)i;
    }
    return -1;
}

// krang_find_turtle_in_front: |dy| < 11, del lado que mira y a 62 px o mas.
static bool findFront(const Krang* k, Player** pls, u8 nPl) {
    s16 x = KX(k), y = KY(k);
    for (s16 i = (s16)nPl - 1; i >= 0; i--) {
        Player* p = pls[i];
        if (!kValid(p)) continue;
        if (kabs((s16)(getPlayerY(p) - y)) >= KRANG_CLOSE_DY) continue;
        s16 dx = (s16)((pcx(p) - x) * k->dir);
        if (dx >= KRANG_FRONT_DX) return TRUE;
    }
    return FALSE;
}

static void aimWith(Krang* k, Player** pls, u8 nPl, const s16 (*tab)[2]) {
    if (k->target >= nPl) return;
    Player* p = pls[k->target];
    if (p->gameOver) return;                    // sin objetivo sigue con la velocidad que tenia
    u8 d = kDir16((s16)(pcx(p) - KX(k)), (s16)(getPlayerY(p) - KY(k)));
    k->vx = tab[d][0];
    k->vy = tab[d][1];
    k->dir = (k->vx >= 0) ? 1 : -1;             // flags & 0x40: mira para donde va (x_speed >= 0 = derecha)
}

static void startPose(Krang* k) {
    k->state = KRANG_WALK;
    k->timer = 0;
    k->mv = KRANG_MV_POSE;
    k->posedLast = 1;
}

// krang_start_walk: un objetivo al azar entre las tortugas en pie; sin ninguna, la pose.
static void startWalk(Krang* k, Player** pls, u8 nPl) {
    u8 cand[MAX_PLAYERS], n = 0;
    for (u8 i = 0; i < nPl && i < MAX_PLAYERS; i++) if (kValid(pls[i])) cand[n++] = i;
    if (!n) { startPose(k); return; }
    k->target = cand[krnd(n)];
    aimWith(k, pls, nPl, kBossV);               // boss_aim_at_target (con la tabla de Traag)
    k->posedLast = 0;
    k->mvT = kMvTimes[krnd(8)];
    k->mv = KRANG_MV_WALK;
    k->walkT = 0;
    k->state = KRANG_WALK;
    k->timer = 0;
}

// krang_pick_move: dado de 16 contra la fila de la movida anterior (se recorre de la columna 3 a la 0).
static void pickMove(Krang* k, u8 last, Player** pls, u8 nPl) {
    const u8* row = kMvChance[last];
    u8 r = (u8)krnd(16);
    s16 c = 3;
    for (; c >= 0; c--) {
        if (r < row[c]) break;
        r = (u8)(r - row[c]);
    }
    if (c < 0) c = 2;
    switch (c) {
    case 0: startWalk(k, pls, nPl); break;
    case 1: case 2:
        k->mvT = kMvTimes[krnd(8)];
        k->posedLast = 0;
        k->mv = (u8)c;                          // seguir caminando / correr: mismo objetivo y misma anim
        k->state = KRANG_WALK;
        k->timer = 0;
        break;
    default: startPose(k); break;
    }
}

static void startLasers(Krang* k, u8 angle) {
    k->posedLast = 0;
    k->laserAngle = angle;
    enter(k, KRANG_LASER);
}

// krang_next_move: con una tortuga adelante, lasers medios (3/8), lejos (3/8) o puno (2/8); si no, la tabla.
static void nextMove(Krang* k, u8 last, Player** pls, u8 nPl) {
    if (!findFront(k, pls, nPl)) { pickMove(k, last, pls, nPl); return; }
    switch (krnd(8)) {
    case 0: case 3: case 6: startLasers(k, 1); break;
    case 1: case 4: case 7: startLasers(k, 0); break;
    default: k->posedLast = 0; enter(k, KRANG_ARM); break;
    }
}

// krang_count_down: el hit_delay (vuelve a ser golpeable) y el parpadeo de "debil".
static void countDown(Krang* k) {
    if (k->hitDelay && --k->hitDelay == 0) k->vuln = 1;
    if (k->hp >= 30) return;
    u8 mask = (k->hp < 10) ? 1 : ((k->hp < 20) ? 8 : 0x3C);
    k->weak = ((mask & k->fc) == 0);
}

// Caja de cuerpo del cuadro (body_boxes): media ancho y alto.
static void bodyBox(const Krang* k, s16* hw, s16* h) {
    *hw = 32; *h = 118;
    switch (k->state) {
    case KRANG_WALK:
        if (k->mv == KRANG_MV_POSE) { *h = 106; break; }
        {
            u16 t = (u16)(k->walkT % 80);
            if (t < 12)      { *hw = 29; *h = 112; }
            else if (t < 24) { *hw = 22; }
            else if (t < 40) { *hw = 34; }
            else if (t < 52) { *hw = 36; *h = 112; }
            else if (t < 64) { *hw = 38; }
            else             { *hw = 22; }
        }
        break;
    case KRANG_KICK:
        if (k->timer < KRANG_KICK_F1_T)      { *hw = 38; }
        else if (k->timer < KRANG_KICK_F2_T) { *hw = 21; *h = 112; }
        else                                  { *hw = 16; *h = 112; }
        break;
    case KRANG_ARM:  if (k->phase == 0) *h = 106; break;
    case KRANG_HURT: *hw = 48; *h = 104; break;
    default: break;
    }
}

// (21/10) Una patada voladora pega UNA vez por salto (se marca por jugador y se limpia al aterrizar).
static bool kickLanded[MAX_PLAYERS];

static void kickTrack(Player** pls, u8 nPl) {
    for (u8 i = 0; i < nPl && i < MAX_PLAYERS; i++)
        if (!isPlayerJumpKicking(pls[i])) kickLanded[i] = FALSE;
}

static void hideIdleBolts(void) {
    for (u16 i = 0; i < KRANG_BOLTS; i++)
        if (!bolts[i].state && bolts[i].sprite) SPR_setVisibility(bolts[i].sprite, HIDDEN);
}

bool krangPlayerHits(Krang* k, Player** pls, u8 nPl, s8* killer) {
    kickTrack(pls, nPl);
    if (!k->sprite || !k->vuln) return FALSE;
    switch (k->state) {
    case KRANG_WALK: case KRANG_KICK: case KRANG_LASER: case KRANG_ARM: break;
    default: return FALSE;
    }
    s16 x = KX(k), y = KY(k);
    s16 hw, h;
    bodyBox(k, &hw, &h);
    for (u8 i = 0; i < nPl; i++) {
        bool jk = isPlayerJumpKicking(pls[i]);
        if (jk && i < MAX_PLAYERS && kickLanded[i]) continue;
        if (!playerAttackHitsBoss(pls[i], x, y, hw, h, KRANG_HIT_DY, KRANG_HIT_DY)) continue;
        if (jk && i < MAX_PLAYERS) kickLanded[i] = TRUE;
        XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);   // (27/11)
        k->hp -= CHEAT_DMG(1);     // cada golpe resta 1 (krang_struck)
        k->vuln = 0;
        k->hitDelay = 0;
        k->posedLast = 0;
        hideIdleBolts();
        if (k->hp <= 0) {
            // Ultimo golpe: shock (anim 13), se corta el tema y empieza la explosion (krang_explode).
            k->hp = 0;
            enter(k, KRANG_DEATH);
            k->weak = 0;
            weakShown = 0;
            PAL_setPalette(PAL2, krangPal, DMA_QUEUE);
            XGM2_stop();
            XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx), SOUND_PCM_CH2, 15, TRUE, FALSE);
            if (killer) *killer = (s8)i;
            return TRUE;
        }
        // krang_struck -> krang_recoil: anim de golpe (32), sea lo que sea que estaba haciendo.
        enter(k, KRANG_HURT);
        XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
        return FALSE;
    }
    return FALSE;
}

static void headSpawn(Krang* k) {
    if (!k->head)
        k->head = SPR_addSprite(&krang_head, -40, -40, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (!k->headShadow)
        k->headShadow = SPR_addSprite(&krang_head, -40, -40, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (k->head) {
        SPR_setAutoAnimation(k->head, FALSE);
        SPR_setAnimAndFrame(k->head, 0, 0);
    }
    if (k->headShadow) {
        SPR_setAutoAnimation(k->headShadow, FALSE);
        SPR_setAnimAndFrame(k->headShadow, 1, 0);
    }
}

static void render(Krang* k, bool visible) {
    s16 x = KX(k);
    s16 y = KY(k);
    SPR_setHFlip(k->sprite, k->dir < 0);
    SPR_setPosition(k->sprite, x - k->camX - KRANG_FRAME_W / 2,
                    y - k->camY - KRANG_FOOT_OFFSET);
    SPR_setDepth(k->sprite, (s16)(-y));
    SPR_setVisibility(k->sprite, visible ? VISIBLE : HIDDEN);
}

// Las 10 explosiones de la muerte: la n-esima a los KRANG_SHOCK_T + 1 + 14n cuadros del ultimo golpe, en su lugar
// respecto de Krang (y de su altura: las ultimas salen alrededor de la cabeza que ya flota).
static void deathBooms(Krang* k, s16 heightNow) {
    if (k->booms >= KRANG_BOOMS) return;
    if (k->timer != (u16)(KRANG_SHOCK_T + 1 + KRANG_BOOM_GAP * k->booms)) return;
    s16 x = KX(k), y = KY(k);
    boomStart(k->booms, (s16)(x + kBoomX[k->booms] * k->dir),
              (s16)(y - heightNow - kBoomZ[k->booms] - KRANG_BOOM_DZ));
    k->booms++;
}

#define KRANG_BODY_GONE_T  (KRANG_SHOCK_T + 1 + KRANG_YELLOW_T)          // termina la anim 9: queda la cabeza
#define KRANG_TALK_AT      (KRANG_SHOCK_T + 1 + KRANG_BOOM_GAP * KRANG_BOOMS)   // despues de la 10ma explosion

// La cabeza (krang_explode_next / krang_escape): flota, habla, baja un poco y se va volando.
static void headUpdate(Krang* k) {
    s16 x = KX(k), y = KY(k);
    s16 camX = k->camX, camY = k->camY;
    k->timer++;
    k->fc++;
    bool hover = (k->phase <= 1);
    if (hover) k->hz8 = ((s32)KRANG_HOVER_Z << 8) + kHover[(k->fc & 0x3E) >> 1];
    deathBooms(k, kHi8(k->hz8));
    u8 frame = 0;
    if (k->phase == 0 && k->timer >= KRANG_TALK_AT) {
        // krang_escape_start: "I'm invincible!" con su globo.
        k->phase = 1;
        k->walkT = 0;
        XGM2_playPCMEx(krang_speech_vo, sizeof(krang_speech_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
        voGuard = SAY_T + 8;
        sayStart();
    }
    if (k->phase == 1) {
        u16 t = k->walkT++, acc = 0;
        u8 seg = 0;
        while (seg < 12 && t >= acc + kTalk[seg]) { acc += kTalk[seg]; seg++; }
        frame = (u8)(seg % 5);
        if (k->walkT >= KRANG_TALK_T) { k->phase = 2; k->hv8 = KRANG_DIP_VQ; }
    } else if (k->phase == 2) {
        // krang_escape_dip: baja cada vez mas despacio y despega.
        s32 v = k->hv8;
        k->hz8 -= v;
        k->hv8 -= 32;
        if (v < 32) { k->phase = 3; k->hv8 = KRANG_FLY_VQ; }
        frame = (u8)((k->fc >> 2) % 5);
    } else if (k->phase == 3) {
        k->hz8 += k->hv8;                       // krang_escape_fly: 5 px/cuadro hasta 240
        frame = (u8)((k->fc >> 2) % 5);
    }
    s16 hz = kHi8(k->hz8);
    if (k->head) {
        SPR_setFrame(k->head, frame);
        SPR_setPosition(k->head, x - 16 - camX, y - hz - 32 - camY);
        SPR_setDepth(k->head, (s16)(-y - 1));
    }
    sayStep((s16)(x + 16 - camX), (s16)(y - hz - 32 - camY));
    // (18/11) El fueguito de abajo, desde que baja para despegar (anims 11 y 12 del arcade).
    if (k->phase >= 2) {
        if (!k->headFlame) {
            k->headFlame = SPR_addSprite(&krang_flame, -40, -40, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (k->headFlame) SPR_setAutoAnimation(k->headFlame, FALSE);
        }
        if (k->headFlame) {
            SPR_setFrame(k->headFlame, (u8)((k->fc >> 2) & 1));
            SPR_setPosition(k->headFlame, x - 16 - camX, y - hz - 32 + KRANG_FLAME_DY - camY);
            SPR_setDepth(k->headFlame, (s16)(-y));     // detras de la cabeza (-y-1)
        }
    }
    if (k->headShadow) {
        SPR_setPosition(k->headShadow, x - 16 - camX, y - 16 - camY);
        SPR_setDepth(k->headShadow, (s16)(-y + 1));
        SPR_setVisibility(k->headShadow, (k->phase < 3) ? VISIBLE : HIDDEN);
    }
    if (hz >= KRANG_FLY_TOP || y - hz - 32 - camY < -40) {
        if (k->head)       { SPR_releaseSprite(k->head);       k->head = NULL; }
        if (k->headShadow) { SPR_releaseSprite(k->headShadow); k->headShadow = NULL; }
        if (k->headFlame)  { SPR_releaseSprite(k->headFlame);  k->headFlame = NULL; }
        k->state = KRANG_GONE;
        sayRelease();
    }
}

void krangUpdate(Krang* k, Player** pls, u8 nPl, s16 camX, s16 camY) {
    if (k->state == KRANG_INACTIVE || k->state == KRANG_GONE) return;
    k->camX = camX;
    k->camY = camY;
    s16 x = KX(k);
    s16 y = KY(k);
    switch (k->state) { case KRANG_APPEAR: case KRANG_WALK: case KRANG_KICK: case KRANG_LASER: case KRANG_ARM: case KRANG_HURT: cpuAllyTarget(x, y, 0); break; default: break; }   // (03/12) co-op CPU

    if (k->state == KRANG_HEAD) { headUpdate(k); return; }
    if (!k->sprite) return;

    bool visible = TRUE;
    k->timer++;
    k->fc++;
    if (k->state == KRANG_WALK || k->state == KRANG_KICK || k->state == KRANG_LASER || k->state == KRANG_ARM)
        countDown(k);

    switch (k->state) {

    case KRANG_GROW: {
        // (20/12) Entra por el portal como en el arcade: se materializa en el medio del cuerpo y crece hasta quedar de
        // pie (8 cuadros achicados de la anim 8), intocable. Despues una pausa con el cuadro normal y la pose de entrada.
        Player* t = pls[0];
        for (u8 i = 0; i < nPl; i++) if (!isPlayerGameOver(pls[i])) { t = pls[i]; break; }
        k->dir = (pcx(t) >= x) ? 1 : -1;
        if (k->timer < KRANG_GROW_FRAMES * KRANG_GROW_TICK)
            setFrame(k, KRANG_ANIM_GROW, (u8)(k->timer / KRANG_GROW_TICK));
        else
            setFrame(k, KRANG_ANIM_IDLE, 0);
        if (k->timer >= KRANG_GROW_FRAMES * KRANG_GROW_TICK + KRANG_GROW_HOLD) {
            enter(k, KRANG_APPEAR);
            // (23/10) "I'm invincible!" al empezar la pelea: la voz la arranca level9_1 (bossVoStart); aca el globo.
            landedNow = TRUE;
            sayStart();
        }
        break;
    }

    case KRANG_APPEAR: {
        // anim 2 (krang_appear_wait / end): 32,14,18,8,12,8,12,8 cuadros, intocable; despues la fila 0 (caminar).
        static const u8 seg[8] = { 32, 14, 18, 8, 12, 8, 12, 8 };
        u16 acc = 0; u8 s = 0;
        while (s < 8 && k->timer >= acc + seg[s]) { acc += seg[s]; s++; }
        setFrame(k, KRANG_ANIM_TAUNT, (u8)(s & 1));
        if (k->timer >= KRANG_APPEAR_T) {
            k->vuln = 1;
            k->posedLast = 0;
            pickMove(k, 0, pls, nPl);
        }
        break;
    }

    case KRANG_WALK: {
        if (k->mv == KRANG_MV_POSE) {
            // anim 7: 8,14,8,14 (golpeable). Al terminar: lasers/puno con una tortuga adelante, o la tabla (fila 4).
            u8 f = (k->timer < 8) ? 0 : (k->timer < 22) ? 1 : (k->timer < 30) ? 0 : 1;
            setFrame(k, KRANG_ANIM_TAUNT, f);
            if (k->timer >= KRANG_POSE_T) nextMove(k, 4, pls, nPl);
            break;
        }
        // Tortuga cerca: 9 de 16 ataca (mitad patada, mitad lasers empinados).
        bool left = FALSE;
        s8 c = findClose(k, pls, nPl, &left);
        if (c >= 0 && krnd(16) >= KRANG_CLOSE_KEEP) {
            if (krnd(2) == 0) {
                k->posedLast = 0;
                k->dir = left ? -1 : 1;              // krang_start_kick: se da vuelta hacia ella
                enter(k, KRANG_KICK);
            } else {
                startLasers(k, 2);
            }
            break;
        }
        // Paso: apunta cada 16 cuadros y se mueve en los cuadros pares (2 / 3 px).
        if ((k->fc & 15) == 0) aimWith(k, pls, nPl, (k->mv == KRANG_MV_RUN) ? kRunV : kWalkV);
        if ((k->fc & 1) == 0) { k->x8 += k->vx; k->y8 += k->vy; }
        k->walkT++;
        setFrame(k, KRANG_ANIM_WALK, (u8)((k->walkT / KRANG_WALK_FRAME) % 7));
        u8 left_ = k->mvT;
        if (left_) k->mvT--;
        else nextMove(k, (u8)(k->mv + 1), pls, nPl);   // termino el tramo (move_time llego a 0)
        break;
    }

    case KRANG_KICK: {
        u8 f = (k->timer < KRANG_KICK_F1_T) ? 0 : ((k->timer < KRANG_KICK_F2_T) ? 1 : 2);
        setFrame(k, KRANG_ANIM_KICK, f);
        // Dos cajas como el arcade (ver krang.h); tambien a la tortuga que salta bajo (la caja tiene altura).
        if (k->timer >= KRANG_KICK_F1_T && k->timer < KRANG_KICK_W2_END) {
            bool w2 = (k->timer >= KRANG_KICK_F2_T);
            s16 fmin = w2 ? KRANG_KICK_W2_MIN : KRANG_KICK_W1_MIN;
            s16 fmax = w2 ? KRANG_KICK_W2_MAX : KRANG_KICK_W1_MAX;
            s16 top  = w2 ? KRANG_KICK_W2_TOP : KRANG_KICK_W1_TOP;
            for (u8 i = 0; i < nPl; i++) {
                u8 bit = (u8)(1 << i);
                if ((k->hitMask & bit) || !playerCanBeHitAir(pls[i])) continue;
                s16 fwd = (s16)((getPlayerHurtCX(pls[i]) - x) * k->dir);
                if (fwd < fmin || fwd > fmax) continue;
                if (kabs((s16)(getPlayerY(pls[i]) - y)) > KRANG_KICK_DY) continue;
                if (pz(pls[i]) > top) continue;
                k->hitMask |= bit;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                kHitKnock(pls[i], x, KRANG_KICK_DMG);
            }
        }
        if (k->timer >= KRANG_KICK_T) pickMove(k, 6, pls, nPl);    // krang_kick_end
        break;
    }

    case KRANG_LASER: {
        u8 aimT = (k->hp < KRANG_AIM_WEAK_HITS) ? KRANG_AIM_WEAK_T : KRANG_AIM_T;   // anim 15 / anim 5
        // (10/12) Un solo cuadro todo el ataque (el arcade se queda en el cuadro normal mientras salen los rayos);
        // el brillo de los ojos es un sprite chico encima (ver krangGlow).
        setFrame(k, KRANG_ANIM_LASER, 0);
        if (k->phase == 0) {
            if (k->timer == 1 && !glowSpr) {
                glowSpr = SPR_addSprite(&krang_eyeglow, -40, -40, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
                if (glowSpr) SPR_setVisibility(glowSpr, HIDDEN);
            }
            if (k->timer <= KRANG_BOLTS + 1) boltPreload((u8)(k->timer - 1));   // un sprite por cuadro
            if (k->timer >= aimT) {
                // krang_lasers_fire: intocable hasta que sale el ultimo rayo.
                k->vuln = 0;
                k->phase = 1;
                boltsFire(x, y, k->dir, k->laserAngle);
            }
        } else if (k->phase == 1) {
            if (boltsWaiting == 0) { k->phase = 2; k->timer = 0; k->vuln = 1; }   // krang_lasers_wait
        } else {
            if (k->timer > KRANG_LASER_END_T) pickMove(k, 7, pls, nPl);   // krang_lasers_end
        }
        break;
    }

    case KRANG_ARM:
        if (k->phase == 0) {
            // anim 6: 5, 8, 1 (golpeable); despues el brazo estirado y el puno.
            setFrame(k, KRANG_ANIM_ARM, (u8)((k->timer < 5) ? 0 : (k->timer < 13) ? 1 : 2));
            if (k->timer >= KRANG_PUNCH_PREP_T) {
                k->vuln = 0;                        // krang_punch_throw
                k->phase = 1;
                fistFire(x, y, k->dir);
            }
        } else {
            setFrame(k, KRANG_ANIM_ARM, 3);
            if (!fist.active) {                     // krang_punch_wait: el puno salio de pantalla
                k->vuln = 1;
                pickMove(k, 6, pls, nPl);
            }
        }
        break;

    case KRANG_HURT:
        setFrame(k, KRANG_ANIM_HURT, (u8)((k->timer >> 3) & 3));
        k->weak = (k->hp < 20);                     // krang_recoil: colour 6 con menos de 20
        if (k->timer >= KRANG_HURT_TICKS) {
            k->hitDelay = KRANG_HIT_DELAY;
            k->weak = 0;
            pickMove(k, 6, pls, nPl);
        }
        break;

    case KRANG_DEATH: {
        // anim 13 (shock: cuadro normal y amarillo cada 3) por 140 cuadros; despues el cuerpo amarillo (anim 9) con
        // las explosiones, y a los 96 cuadros queda solo la cabeza.
        u16 t = k->timer;
        if (t <= KRANG_SHOCK_T) {
            if ((t / 3) & 1) setFrame(k, KRANG_ANIM_DEATH, 7);
            else setFrame(k, KRANG_ANIM_DEATH, (u8)(2 + ((t / 6) % 5)));
        } else {
            setFrame(k, KRANG_ANIM_DEATH, 7);
        }
        deathBooms(k, 0);
        if (t >= KRANG_BODY_GONE_T) {
            SPR_releaseSprite(k->sprite);
            k->sprite = NULL;
            krangShotsReleaseAll();
            k->state = KRANG_HEAD;                  // el reloj (timer) sigue: las explosiones que faltan
            k->phase = 0;
            headSpawn(k);
            return;
        }
        break;
    }

    default:
        break;
    }

    // Paleta de "debil" (colour 6 del arcade): PAL2 es solo suya mientras pelea.
    {
        u8 want = (k->state == KRANG_DEATH) ? 0 : k->weak;
        if (want != weakShown) {
            PAL_setPalette(PAL2, want ? krangPalBurn : krangPal, DMA_QUEUE);
            weakShown = want;
        }
    }

    if (!k->sprite) return;
    x = kclamp(KX(k), k->arenaL, k->arenaR);
    y = kclamp(KY(k), k->laneT, k->laneB);
    if (x != KX(k)) k->x8 = (s32)x << 8;
    if (y != KY(k)) k->y8 = (s32)y << 8;
    render(k, visible);
    // (10/12) Brillo de los ojos mientras apunta: anim 5 del arcade (12 ticks: brilla en el 5to, 7mo, 9no y 11vo) o
    // anim 15 con menos de 30 golpes (8 ticks: brilla en los impares). Despues, el cuadro normal sin brillo.
    if (glowSpr) {
        bool on = FALSE;
        if (k->state == KRANG_LASER && k->phase == 0 && k->timer >= 1) {
            u16 t = (u16)(k->timer - 1);
            on = (k->hp < KRANG_AIM_WEAK_HITS) ? (t < KRANG_AIM_WEAK_T && !(t & 1))
                                                : (t >= 4 && t < KRANG_AIM_T && !(t & 1));
        }
        if (on) {
            s16 gx = (k->dir > 0) ? KRANG_GLOW_X : (s16)(KRANG_FRAME_W - KRANG_GLOW_X - 16);
            SPR_setHFlip(glowSpr, k->dir < 0);
            SPR_setPosition(glowSpr, x - k->camX - KRANG_FRAME_W / 2 + gx, y - k->camY - KRANG_FOOT_OFFSET + KRANG_GLOW_Y);
            SPR_setDepth(glowSpr, (s16)(-y - 1));
        }
        SPR_setVisibility(glowSpr, on ? VISIBLE : HIDDEN);
    }
    // (23/10) El globo, arriba del pecho (la cabeza del androide esta a KRANG_MOUTH_DY de los pies).
    sayStep((s16)(x + k->dir * 8 - k->camX), (s16)(y - KRANG_MOUTH_DY - k->camY));
}

void krangRelease(Krang* k) {
    if (k->sprite)     { SPR_releaseSprite(k->sprite);     k->sprite = NULL; }
    if (k->head)       { SPR_releaseSprite(k->head);       k->head = NULL; }
    if (k->headShadow) { SPR_releaseSprite(k->headShadow); k->headShadow = NULL; }
    if (k->headFlame)  { SPR_releaseSprite(k->headFlame);  k->headFlame = NULL; }
    k->state = KRANG_INACTIVE;
    krangShotsReleaseAll();
    boomsReleaseAll();
    sayRelease();                                // (23/10)
}

#include <genesis.h>
#include "build_config.h"
#if TMNT_FULL   // (07/12) LITE no lleva este nivel (tools/gen_lite_res.py): ver DEVLOG 296
#include "dojo_scorpion.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "level_dojo.h"        // pal_scorpion (rescomp)
#include "level_dojo_far.h"    // dojo_scorpion, dojo_scbullet, dojo_scboom, dojo_tflame
#include "level_dojo_bg.h"     // LVLDOJO_WALK_Y_MIN / MAX
#include "stage_level.h"
#include "enemy.h"             // sprVramFits
#include "audio.h"
#include "sfx_mix.h"           // sfxBoom

// ===========================================================================
// ESCORPION -- ver dojo_scorpion.h (27/11)
// ===========================================================================
#define CELL_FLAME_W   16
#define CELL_FLAME_H   24
#define BUL_W          32
#define BUL_H           8

enum { SS_FREE = 0, SS_ENTER, SS_WALK, SS_WHIP, SS_SHOOT, SS_KNOCK, SS_DYING };
enum { SA_WALK = 0, SA_HIT = 1, SA_SHOOT = 2, SA_WHIP = 3 };    // filas de dojo_scorpion.png

// (27/11) Todos los campos son de 16 bits a proposito: con u8 sueltos el compilador puede juntar dos
// escrituras de byte vecinas en una de palabra en una direccion IMPAR (address error en un 68000 real).
typedef struct {
    u16     st;
    u16     anim;              // animacion puesta (0xFF = ninguna)
    u16     look;              // cuadro puesto + 1 (0 = ninguno)
    u16     cd;                // espera antes del proximo ataque
    u16     invuln;
    u16     xa;                // acumulador del avance (SC_WALK_Q / 4 px por cuadro)
    u16     whipMask;          // tortugas que ya recibieron este latigazo
    u16     t;
    s16     dir;               // +1 mira a la derecha
    s16     kdir;              // hacia donde retrocede
    s16     laneOff;
    s16     x, lane, hp;
    Sprite* spr;
    Sprite* fl[3];
    Sprite* bm[4];             // explosion grande: 4 cuartos (0 arriba-izq, 1 arriba-der, 2 abajo-izq, 3 abajo-der)
    u16     bmOwn2;            // 1: dos maestros (cuartos 0 y 2); 0: un maestro y 3 espejos
    u16     bmMode;            // 0 sin explosion (parpadeo), 1 en curso, 2 terminada
    s16     bmX, bmY;          // centro (mundo)
} Scorp;

typedef struct { s16 on; s16 dir; s16 x, lane, z; Sprite* spr; } ScBullet;

static Scorp    sc[SC_SLOTS];
static ScBullet bul[SC_BUL_N];
static bool     armed, finished;
static u8       spawned, killed;
static u16      spawnT, vramWait, frameCnt;
static bool     palOn;
static u16      palSave[16];

static s16 tabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 tclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

// ---------------------------------------------------------------------------
// PALETA: el escorpion es morado (paleta propia del artista) y va en PAL3, la de los soldiers: en la
// oleada no hay soldiers. Se guarda y se devuelve lo que tenia.
// ---------------------------------------------------------------------------
static void palUse(void) {
    if (palOn) return;
    PAL_getColors(PAL3 * 16, palSave, 16);
    PAL_setPalette(PAL3, pal_scorpion.data, DMA_QUEUE);
    palOn = TRUE;
}

static void palBack(bool now) {
    if (!palOn) return;
    PAL_setPalette(PAL3, palSave, now ? DMA : DMA_QUEUE);
    palOn = FALSE;
}

static void sprFree(Sprite** s) {
    if (*s) { SPR_releaseSprite(*s); *s = NULL; }
}

static void scFree(Scorp* s) {
    sprFree(&s->spr);
    for (u8 i = 0; i < 3; i++) sprFree(&s->fl[i]);
    for (u8 i = 0; i < 4; i++) sprFree(&s->bm[i]);
    s->st = SS_FREE;
}

static void bulFree(ScBullet* b) {
    sprFree(&b->spr);
    b->on = FALSE;
}

static Player* nearestPlayer(Player** pls, u8 nPl, s16 x) {
    Player* best = NULL;
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = tabs((s16)(getPlayerHurtCX(pls[k]) - x));
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

void dojoScorpionInit(void) {
    memset(sc, 0, sizeof(sc));
    memset(bul, 0, sizeof(bul));
    for (u8 i = 0; i < SC_SLOTS; i++) { sc[i].st = SS_FREE; sc[i].anim = 0xFF; }
    armed = finished = FALSE;
    spawned = killed = 0;
    spawnT = vramWait = frameCnt = 0;
    palOn = FALSE;
}

static u16 boomsLive(void);

void dojoScorpionRelease(void) {
    bool hadBoom = (boomsLive() != 0);           // (27/11) la explosion pone sprDefragLock
    for (u8 i = 0; i < SC_SLOTS; i++) scFree(&sc[i]);
    if (hadBoom) sprDefragLock = 0;
    for (u8 i = 0; i < SC_BUL_N; i++) bulFree(&bul[i]);
    palBack(TRUE);
    armed = finished = FALSE;
}

bool dojoScorpionStart(void) {
    if (!armed) {
        armed = TRUE;
        finished = FALSE;
        spawned = killed = 0;
        spawnT = 0;
        vramWait = 0;
    }
    return TRUE;
}

u16 dojoScorpionAlive(void) {
    return (armed && killed < SC_TOTAL) ? (u16)(SC_TOTAL - killed) : 0;
}

// ---------------------------------------------------------------------------
static void scAnim(Scorp* s, u8 a, u8 f) {
    if (s->anim != a || s->look != (u8)(f + 1)) {
        s->anim = a;
        s->look = (u8)(f + 1);
        SPR_setAnimAndFrame(s->spr, a, f);
    }
}

static void scRender(Scorp* s, s16 camX) {
    if (!s->spr) return;
    SPR_setHFlip(s->spr, s->dir < 0);
    SPR_setPosition(s->spr, (s16)(s->x - camX - SC_CELL_W / 2),
                    (s16)(s->lane + SC_FEET_OFF - (SC_CELL_H - 1) - stageCamY));
    SPR_setDepth(s->spr, (s16)(-s->lane));
}

static u8 aliveCount(void) {
    u8 n = 0;
    for (u8 i = 0; i < SC_SLOTS; i++)
        if (sc[i].st != SS_FREE && sc[i].st != SS_DYING) n++;
    return n;
}

// Entra uno por la DERECHA. FALSE = todavia no (sin lugar o sin VRAM).
static bool scSpawn(Player** pls, u8 nPl, s16 camX) {
    u8 i;
    for (i = 0; i < SC_SLOTS; i++) if (sc[i].st == SS_FREE) break;
    if (i >= SC_SLOTS) return FALSE;
    if (!sprVramFits(dojo_scorpion.maxNumTile)) return FALSE;
    Sprite* spr = SPR_addSpriteSafe(&dojo_scorpion, -200, -200, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (!spr) return FALSE;
    SPR_setAutoAnimation(spr, FALSE);
    Scorp* s = &sc[i];
    memset(s, 0, sizeof(*s));
    s->spr = spr;
    s->anim = 0xFF;
    s->st = SS_ENTER;
    s->dir = -1;
    s->laneOff = (s8)((spawned & 1) ? SC_LANE_OFF : -SC_LANE_OFF);
    s->x = (s16)(camX + 320 + 50);
    Player* np = nearestPlayer(pls, nPl, s->x);
    s16 lane = np ? (s16)(getPlayerY(np) + s->laneOff) : (s16)((LVLDOJO_WALK_Y_MIN + LVLDOJO_WALK_Y_MAX) / 2);
    s->lane = tclamp(lane, LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX);
    s->hp = SC_HP;
    s->cd = (u8)(40 + (spawned & 1) * 35);
    scAnim(s, SA_WALK, 0);
    scRender(s, camX);
    spawned++;
    return TRUE;
}

// (27/11) EXPLOSION GRANDE de la muerte (igual a la de Granitor / Shogun): 4 cuartos de 64x64; el de
// arriba-izquierda y el de abajo-izquierda con su arte (anim 0 / 1) y los de la derecha ESPEJADOS
// apuntando a los mismos tiles. Sin VRAM para dos maestros: uno y 3 espejos; sin nada, no se ve (suena
// igual y el escorpion hace el parpadeo de siempre). sprDefragLock evita que el desfragmentador mueva
// los tiles a los que apuntan los espejos (se suelta cuando no queda ninguna explosion).
static Sprite* boomMaster(u16 anim) {
    Sprite* sp = SPR_addSprite(&dojo_scboom, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (sp) { SPR_setAutoAnimation(sp, FALSE); SPR_setAnimAndFrame(sp, (s16)anim, 0); }
    return sp;
}

static Sprite* boomMirror(const Sprite* m, u16 anim, bool hf, bool vf) {
    if (!m) return NULL;
    Sprite* sp = SPR_addSpriteEx(&dojo_scboom, -128, -128,
                                 TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, m->attribut & TILE_INDEX_MASK), 0);
    if (!sp) return NULL;
    SPR_setAutoAnimation(sp, FALSE);
    SPR_setAnimAndFrame(sp, (s16)anim, 0);
    SPR_setHFlip(sp, hf);
    SPR_setVFlip(sp, vf);
    return sp;
}

static u16 boomsLive(void) {
    u16 n = 0;
    for (u8 i = 0; i < SC_SLOTS; i++) if (sc[i].st != SS_FREE && sc[i].bmMode == 1) n++;
    return n;
}

static void boomStart(Scorp* s) {
    const u16 T = dojo_scboom.maxNumTile;
    s->bmMode = 0;
    s->bmX = s->x;
    s->bmY = (s16)(s->lane - SC_BOOM_UP);
    if (!sprVramFits(T)) return;
    s->bm[0] = boomMaster(0);
    if (!s->bm[0]) return;
    s->bmOwn2 = 0;
    if (sprVramFits(T)) s->bm[2] = boomMaster(1);
    if (s->bm[2]) {
        s->bmOwn2 = 1;
        s->bm[1] = boomMirror(s->bm[0], 0, TRUE, FALSE);
        s->bm[3] = boomMirror(s->bm[2], 1, TRUE, FALSE);
    } else {
        s->bm[1] = boomMirror(s->bm[0], 0, TRUE,  FALSE);
        s->bm[2] = boomMirror(s->bm[0], 0, FALSE, TRUE);
        s->bm[3] = boomMirror(s->bm[0], 0, TRUE,  TRUE);
    }
    for (u8 q = 0; q < 4; q++)
        if (s->bm[q]) SPR_setDepth(s->bm[q], (s16)(SPR_MIN_DEPTH + 1));
    s->bmMode = 1;
    sprDefragLock = 1;
}

// Avanza los cuadros y acomoda los cuartos. t = cuadros desde que murio.
static void boomUpdate(Scorp* s, s16 camX) {
    if (s->bmMode != 1) return;
    u16 fr = (u16)(s->t / SC_BOOM_TICKS);
    if (fr >= SC_BOOM_FRAMES) {
        for (u8 q = 0; q < 4; q++) sprFree(&s->bm[q]);
        s->bmMode = 2;
        if (!boomsLive()) sprDefragLock = 0;
        return;
    }
    for (u8 q = 0; q < 4; q++) {
        if (!s->bm[q]) continue;
        // los espejos siguen a su maestro si el motor le cambio los tiles de lugar
        Sprite* m = s->bm[(s->bmOwn2 && q >= 2) ? 2 : 0];
        if (m && m != s->bm[q] && ((s->bm[q]->attribut & TILE_INDEX_MASK) != (m->attribut & TILE_INDEX_MASK)))
            SPR_setVRAMTileIndex(s->bm[q], (u16)(m->attribut & TILE_INDEX_MASK));
        SPR_setFrame(s->bm[q], (s16)fr);
        SPR_setPosition(s->bm[q], (s16)(s->bmX - SC_BOOM_HALF - camX + (q & 1) * SC_BOOM_HALF),
                                  (s16)(s->bmY - SC_BOOM_HALF - stageCamY + (q >> 1) * SC_BOOM_HALF));
    }
}

// Las tortugas le pegan. TRUE si recibio un golpe (pasa a KNOCK o DYING).
static bool scGetsHit(Scorp* s, Player** pls, u8 nPl) {
    if (s->invuln) return FALSE;
    for (u8 k = 0; k < nPl; k++) {
        if (!playerAttackHitsBossBand(pls[k], s->x, s->lane, SC_BODY_HALF_W,
                                      (s16)(-SC_BODY_H), -2, SC_HIT_DY, SC_HIT_DY)) continue;
        // (27/11) El mismo golpe que suena al pegarle a los robots del latigo (robot.c: baxter_hit_sfx).
        XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        s->hp = (s16)(s->hp - CHEAT_DMG(isPlayerSpecialAttack(pls[k]) ? 2 : 1));   // (30/11) codigo de prueba
        s->kdir = (s8)((s->x >= getPlayerHurtCX(pls[k])) ? 1 : -1);    // se aleja de la tortuga
        s->t = 0;
        s->whipMask = 0;
        scAnim(s, SA_HIT, 0);
        if (s->hp <= 0) {
            s->st = SS_DYING;
            addPlayerScore(pls[k], SC_SCORE);
            sfxBoom(12);
            boomStart(s);                    // (27/11) la explosion grande
            spawnT = SC_RESPAWN_T;           // el reemplazo entra mientras este se va
        } else {
            s->st = SS_KNOCK;
            s->invuln = SC_INVULN;
        }
        return TRUE;
    }
    return FALSE;
}

static void scFlames(Scorp* s, s16 camX) {
    if (s->t < SC_DEATH_BLINK) return;
    if (!s->fl[0] && s->t == SC_DEATH_BLINK && sprVramFits((u16)(dojo_tflame.maxNumTile * 3))) {
        for (u8 i = 0; i < 3; i++) {
            s->fl[i] = SPR_addSprite(&dojo_tflame, -32, -32, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (s->fl[i]) SPR_setAutoAnimation(s->fl[i], FALSE);
        }
    }
    static const s8 off[3] = { -24, 0, 24 };
    for (u8 i = 0; i < 3; i++) {
        if (!s->fl[i]) continue;
        SPR_setFrame(s->fl[i], (s16)(((s->t >> 2) + i) % 3));
        SPR_setPosition(s->fl[i], (s16)(s->x + off[i] - camX - CELL_FLAME_W / 2),
                        (s16)(s->lane - CELL_FLAME_H - stageCamY + ((i == 1) ? 0 : 4)));
        SPR_setDepth(s->fl[i], (s16)(-s->lane - 2));
    }
}

static void bulletFire(Scorp* s) {
    for (u8 i = 0; i < SC_BUL_N; i++) {
        ScBullet* b = &bul[i];
        if (b->on) continue;
        if (!sprVramFits(dojo_scbullet.maxNumTile)) return;
        b->spr = SPR_addSprite(&dojo_scbullet, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!b->spr) return;
        SPR_setAutoAnimation(b->spr, FALSE);
        b->on = TRUE;
        b->dir = s->dir;
        b->x = (s16)(s->x + s->dir * SC_FIRE_DX);
        b->lane = s->lane;
        b->z = SC_FIRE_Z;
        return;
    }
}

static bool bulletFree(void) {
    for (u8 i = 0; i < SC_BUL_N; i++) if (!bul[i].on) return TRUE;
    return FALSE;
}

static void bulletsUpdate(Player** pls, u8 nPl, s16 camX) {
    for (u8 i = 0; i < SC_BUL_N; i++) {
        ScBullet* b = &bul[i];
        if (!b->on) continue;
        b->x = (s16)(b->x + b->dir * SC_BUL_SPD);
        if (b->z > SC_BUL_Z_END) { b->z = (s16)(b->z - 2); if (b->z < SC_BUL_Z_END) b->z = SC_BUL_Z_END; }
        if (b->x < camX - 40 || b->x > camX + 320 + 40) { bulFree(b); continue; }
        bool hit = FALSE;
        for (u8 k = 0; k < nPl && !hit; k++) {
            Player* p = pls[k];
            if (!playerCanBeHitAir(p)) continue;
            if (tabs((s16)(getPlayerHurtCX(p) - b->x)) > SC_BUL_HALF_W) continue;
            if (tabs((s16)(getPlayerY(p) - b->lane)) > SC_SHOOT_DL) continue;
            s16 pz = getPlayerJumpZ(p);                          // el torso va de pz+23 a pz+58
            if (b->z < pz + 17 || b->z > pz + 64) continue;      // saltando alto, pasa por debajo
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
            playerHitProjectile(p, b->x, SC_BUL_DMG);
            hit = TRUE;
        }
        if (hit) { bulFree(b); continue; }
        SPR_setHFlip(b->spr, b->dir < 0);
        SPR_setPosition(b->spr, (s16)(b->x - camX - BUL_W / 2), (s16)(b->lane - b->z - BUL_H / 2 - stageCamY));
        SPR_setDepth(b->spr, (s16)(-b->lane));
    }
}

// El latigazo: la cola estirada pega adelante y TIRA VOLANDO a la tortuga.
static void whipHurts(Scorp* s, Player** pls, u8 nPl) {
    for (u8 k = 0; k < nPl; k++) {
        u8 bit = (u8)(1 << k);
        Player* p = pls[k];
        if ((s->whipMask & bit) || !playerCanBeHit(p)) continue;
        s16 d = (s16)((getPlayerHurtCX(p) - s->x) * s->dir);
        if (d < SC_WHIP_X0 - 12 || d > SC_WHIP_X1) continue;
        if (tabs((s16)(getPlayerY(p) - s->lane)) > SC_WHIP_DL) continue;
        s->whipMask |= bit;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        playerHitBarsFly(p, s->x, SC_WHIP_DMG);
    }
}

static void scUpdate(Scorp* s, Player** pls, u8 nPl, s16 camX) {
    s->t++;
    const s16 minX = (s16)(camX + SC_EDGE_MARGIN + 20), maxX = (s16)(camX + 320 - SC_EDGE_MARGIN - 20);

    switch (s->st) {

    case SS_ENTER:
        s->x = (s16)(s->x + s->dir * SC_ENTER_PX);
        scAnim(s, SA_WALK, (u8)((s->t / SC_WALK_TICKS) & 1));
        if (s->x < camX + 320 + 20 && scGetsHit(s, pls, nPl)) break;
        if (s->x <= camX + 320 - SC_ENTER_STOP) { s->st = SS_WALK; s->t = 0; }
        break;

    case SS_WALK: {
        if (scGetsHit(s, pls, nPl)) break;
        Player* np = nearestPlayer(pls, nPl, s->x);
        bool moving = FALSE;
        if (s->cd) s->cd--;
        if (np) {
            s16 px = getPlayerHurtCX(np), pl = getPlayerY(np);
            s16 dx = (s16)(px - s->x);
            s16 adx = tabs(dx), dl = tabs((s16)(pl - s->lane));
            s->dir = (s8)((dx >= 0) ? 1 : -1);
            // Su lane: la de la tortuga +-SC_LANE_OFF (cada uno por la suya)
            s16 want = tclamp((s16)(pl + s->laneOff), LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX);
            if (!(s->t & 1)) {
                if (s->lane < want) s->lane++;
                else if (s->lane > want) s->lane--;
            }
            if (adx > SC_STANDOFF) {
                s->xa = (u8)(s->xa + SC_WALK_Q);
                while (s->xa >= 4) { s->x = (s16)(s->x + s->dir); s->xa = (u8)(s->xa - 4); }
                moving = TRUE;
            }
            if (!s->cd) {
                if (adx <= SC_WHIP_NEAR && dl <= SC_WHIP_DL) {
                    s->st = SS_WHIP; s->t = 0; s->whipMask = 0;
                } else if (adx >= SC_SHOOT_MIN && adx <= SC_SHOOT_MAX && dl <= SC_SHOOT_DL && bulletFree()) {
                    s->st = SS_SHOOT; s->t = 0;
                }
            }
        }
        if (s->st == SS_WALK) {
            if (s->x < minX) s->x = (s16)(s->x + 2);
            if (s->x > maxX) s->x = (s16)(s->x - 2);
            scAnim(s, SA_WALK, moving ? (u8)((s->t / SC_WALK_TICKS) & 1) : 0);
        }
        break;
    }

    case SS_WHIP: {
        if (scGetsHit(s, pls, nPl)) break;
        u8 f = (s->t < SC_WHIP_T0) ? 0 : ((s->t < SC_WHIP_T0 + SC_WHIP_T1) ? 1 : 2);
        scAnim(s, SA_WHIP, f);
        if (f == 2 && s->t < SC_WHIP_T0 + SC_WHIP_T1 + SC_WHIP_HIT_T) whipHurts(s, pls, nPl);
        if (s->t >= SC_WHIP_T0 + SC_WHIP_T1 + SC_WHIP_T2) { s->st = SS_WALK; s->t = 0; s->cd = SC_ATK_CD; }
        break;
    }

    case SS_SHOOT:
        if (scGetsHit(s, pls, nPl)) break;
        scAnim(s, SA_SHOOT, 0);
        if (s->t == SC_SHOOT_WIND) {
            bulletFire(s);
            if (!XGM2_playPCMEx(flame_thrower_sfx, sizeof(flame_thrower_sfx), SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
                XGM2_playPCMEx(flame_thrower_sfx, sizeof(flame_thrower_sfx), SOUND_PCM_CH3, 9, TRUE, FALSE);
        }
        if (s->t >= SC_SHOOT_WIND + SC_SHOOT_REC) { s->st = SS_WALK; s->t = 0; s->cd = SC_SHOOT_CD; }
        break;

    case SS_KNOCK: {
        // Retrocede frenando: queda fuera del alcance de otro golpe (no se encadenan).
        s16 v = (s16)(SC_KNOCK_V0 - (SC_KNOCK_V0 * (s16)s->t) / SC_KNOCK_T);
        if (v > 0) s->x = tclamp((s16)(s->x + s->kdir * v), (s16)(camX - 60), (s16)(camX + 320 + 60));
        if (s->t >= SC_KNOCK_T) { s->st = SS_WALK; s->t = 0; if (s->cd < 24) s->cd = 24; }
        break;
    }

    case SS_DYING: {
        if (s->t < SC_KNOCK_T / 2) {
            s16 v = (s16)(SC_KNOCK_V0 / 2 - ((SC_KNOCK_V0 / 2) * (s16)s->t) / (SC_KNOCK_T / 2));
            if (v > 0) s->x = (s16)(s->x + s->kdir * v);
        }
        if (s->bmMode) {                              // (27/11) explosion grande
            boomUpdate(s, camX);
            if (s->t >= SC_DEATH_HIDE && s->spr) SPR_setVisibility(s->spr, HIDDEN);
            if (s->t >= SC_DEATH_END_BOOM) { scFree(s); killed++; return; }
        } else {                                      // sin VRAM para ella: parpadeo con llamas
            if (s->t >= SC_DEATH_BLINK && s->spr)
                SPR_setVisibility(s->spr, ((s->t >> 2) & 1) ? HIDDEN : VISIBLE);
            scFlames(s, camX);
            if (s->t >= SC_DEATH_END) { scFree(s); killed++; return; }
        }
        break;
    }

    default: break;
    }

    if (s->invuln) s->invuln--;
    if (s->st != SS_FREE) scRender(s, camX);
}

void dojoScorpionUpdate(Player** pls, u8 nPl, s16 camX) {
    frameCnt++;
    if (!armed || finished) return;
    palUse();

    // Entradas: hasta SC_LIVE vivos a la vez; cada muerte repone otro hasta SC_TOTAL.
    if (spawnT) spawnT--;
    if (spawned < SC_TOTAL && aliveCount() < SC_LIVE && !spawnT) {
        if (scSpawn(pls, nPl, camX)) { spawnT = SC_SPAWN_GAP; vramWait = 0; }
        else if (aliveCount() == 0 && ++vramWait >= SC_VRAM_GIVEUP) {
            spawned++; killed++; vramWait = 0;       // sin VRAM y ninguno en juego: se lo saltea, la camara no se traba
        }
    }

    for (u8 i = 0; i < SC_SLOTS; i++)
        if (sc[i].st != SS_FREE) scUpdate(&sc[i], pls, nPl, camX);
    for (u8 i = 0; i < SC_SLOTS; i++)
        switch (sc[i].st) { case SS_WALK: case SS_WHIP: case SS_SHOOT: cpuAllyTarget(sc[i].x, sc[i].lane, 0); break; default: break; }   // (03/12) co-op CPU
    bulletsUpdate(pls, nPl, camX);

    // Terminada la pelea (murieron todos y ya se fueron) se devuelve la paleta.
    if (killed >= SC_TOTAL && aliveCount() == 0) {
        bool any = FALSE;
        for (u8 i = 0; i < SC_SLOTS; i++) if (sc[i].st != SS_FREE) any = TRUE;
        if (!any) {
            for (u8 i = 0; i < SC_BUL_N; i++) if (bul[i].on) bulFree(&bul[i]);
            palBack(FALSE);
            finished = TRUE;
        }
    }
}
#endif // TMNT_FULL

// ===========================================================================
// techno_tubes.c - boquillas de spray congelante del TECHNODROME (25/10, 10/11)
// ===========================================================================
// Ver techno_tubes.h (comportamiento medido del arcade).
#include <genesis.h>
#include "techno_tubes.h"
#include "level8_1_far.h"   // techno_tube, techno_spray
#include "audio.h"
#include "enemy.h"          // sprVramFits
#include "enemies.h"        // (20/12) explosion_sprite
#include "sfx_mix.h"        // (20/12) sfxBoom

#define TT_HITS           1        // golpes para destruirla
#define TT_HIT_CD        14        // un golpe por swing
#define TT_BODY_H        50
#define TT_HALF_W         9

// Linea de tiempo (cuadros a 60 Hz), medida del arcade
#define TT_RISE_T        21        // sube (6 cuadros del sprite)
#define TT_SPRAY_ON      31        // empieza el chorro
#define TT_SPRAY_OFF     91        // termina el chorro (60 cuadros); ya no se rompe
#define TT_SINK_T        21        // se hunde
#define TT_END_T       (TT_SPRAY_OFF + TT_SINK_T)
#define TT_FADE_T         4        // cuadros "ralos" al empezar y al terminar el chorro
#define TT_DEAD_T        50        // destruida: queda y parpadea
#define TT_BOOM_BLINK    18

// Chorro: del arcade, de la boquilla -8 a -72 px (siempre hacia la izquierda)
#define TT_REACH_NEAR     4        // + media tortuga (el hurtCX es el centro)
#define TT_REACH_FAR     76
#define TT_DY             8        // tolerancia de lane
#define TT_JUMP_MAX      70        // por encima de esto el chorro pasa por debajo
#define TT_DMG            2        // barras

// Las 5 filas (x = centro de los triangulos del piso, mundo) y su parametro
static const s16 rowX[TT_ROWS]   = { 1082, 1146, 1210, 1274, 1338 };
static const u8  rowPar[TT_ROWS] = {    1,    2,    1,    0,    0 };
#define TT_PLACES   5
static const u8 placesA[TT_PLACES] = { 24, 48, 72, 96, 120 };   // parametro 0 / 2
static const u8 placesB[TT_PLACES] = { 12, 36, 60, 84, 108 };   // parametro 1

// Cuadros del sprite
#define TF_RISE_LAST       5
#define TF_FIRE            6
#define TF_DEAD            7
#define TS_SPRAY_A         0
#define TS_SPRAY_B         1
#define TS_FADE_A          2
#define TS_FADE_B          3

#define TT_SPR_W          16
#define TT_SPR_H          56
#define TT_SPRAY_W        64
#define TT_NOZZLE_DY      23       // el sprite del spray empieza tanto ARRIBA del del tubo

typedef enum { TS_OFF, TS_ACTIVE, TS_DEAD } TubeState;

typedef struct {
    u8      st;
    bool    done;          // rota: la fila no vuelve a disparar
    s16     lane;          // lane (pies) de la boquilla que salio
    bool    low;           // (09/12) es la boquilla de ABAJO de la fila: cubre tambien el borde de abajo del piso
    u16     t;
    u8      hits;
    u8      hitCd;
    u8      hitMask;       // tortugas ya congeladas por este chorro
    Sprite* s;
    Sprite* sp;            // el spray (solo mientras tira)
} Tube;

static Tube tubes[TT_ROWS];

// (20/12, Gustavo) Al romper una boquilla sale la explosion chica (explosion_sprite: la del TNT de los foot soldiers,
// 64x64, 7 cuadros de 6, en PAL2 = la paleta de los soldiers, como en la autopista). Una por fila. Si no hay VRAM en ese
// cuadro se reintenta hasta TT_BOOM_TRY cuadros (como boomAt del 5-1); el sonido sale en el acto.
#define TT_BOOM_T        42
#define TT_BOOM_TRY      30
static struct { Sprite* s; s16 x, feet; u8 t; u8 wait; } ttBoom[TT_ROWS];

static void boomFree(u8 r) {
    if (ttBoom[r].s) { SPR_releaseSprite(ttBoom[r].s); ttBoom[r].s = NULL; }
    ttBoom[r].wait = 0;
}

static void boomStart(u8 r, s16 cx, s16 feet) {
    boomFree(r);
    sfxBoom(15);
    ttBoom[r].x = cx; ttBoom[r].feet = feet; ttBoom[r].t = 0; ttBoom[r].wait = TT_BOOM_TRY;
}

static void boomUpdate(s16 camX, s16 camY) {
    for (u8 r = 0; r < TT_ROWS; r++) {
        if (!ttBoom[r].s) {
            if (!ttBoom[r].wait) continue;
            ttBoom[r].wait--;
            if (!sprVramFits(explosion_sprite.maxNumTile)) continue;
            ttBoom[r].s = SPR_addSprite(&explosion_sprite, -64, -64, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (!ttBoom[r].s) continue;
            ttBoom[r].wait = 0; ttBoom[r].t = 0;
            SPR_setDepth(ttBoom[r].s, (s16)(-ttBoom[r].feet - 2));   // delante de la boquilla
        } else if (++ttBoom[r].t >= TT_BOOM_T) {
            boomFree(r);
            continue;
        }
        SPR_setPosition(ttBoom[r].s, (s16)(ttBoom[r].x - 32 - camX), (s16)(ttBoom[r].feet - 60 - camY));
    }
}

static s16 iabs(s16 v) { return (s16)(v < 0 ? -v : v); }

static void sprayFree(Tube* b) {
    if (b->sp) { SPR_releaseSprite(b->sp); b->sp = NULL; }
}

static void tubeFree(Tube* b) {
    sprayFree(b);
    if (b->s) { SPR_releaseSprite(b->s); b->s = NULL; }
    b->st = TS_OFF;
}

void ttInit(void) {
    for (u8 i = 0; i < TT_ROWS; i++) {
        tubes[i].s = NULL; tubes[i].sp = NULL; tubes[i].st = TS_OFF; tubes[i].done = FALSE;
        ttBoom[i].s = NULL; ttBoom[i].wait = 0;
    }
}

bool ttBusy(void) {
    for (u8 i = 0; i < TT_ROWS; i++) if (tubes[i].st != TS_OFF) return TRUE;
    return FALSE;
}

void ttRelease(void) {
    for (u8 i = 0; i < TT_ROWS; i++) { tubeFree(&tubes[i]); boomFree(i); }
}

// Dispara la fila 'r' si una tortuga esta en la zona y en la lane de una de sus boquillas.
static void tryTrigger(u8 r, Player** pls, u8 nPl, s16 laneB) {
    Tube* b = &tubes[r];
    const u8* places = (rowPar[r] == 1) ? placesB : placesA;
    for (u8 k = 0; k < nPl; k++) {
        if (!playerCanBeHitAir(pls[k])) continue;           // no en una reaccion de golpe
        s16 dx = (s16)(rowX[r] - getPlayerHurtCX(pls[k]));
        if (dx < 0 || dx >= TT_TRIG_DIST) continue;
        s16 y = getPlayerY(pls[k]);
        for (u8 p = 0; p < TT_PLACES; p++) {
            s16 lane = (s16)(laneB - places[p]);
            // (09/12) Reporte de un tester (v0.7.1a, 6-1 / Technodrome): "para pasar los congeladores alcanza con ir por
            // debajo". Las boquillas de abajo estan a 12 / 24 px del borde del piso con +-8, y la tortuga camina hasta el
            // borde (offset 0): quedaba una franja libre de 4-16 px. La boquilla de abajo (la de lane mas grande) ahora cubre
            // tambien todo lo que esta MAS ABAJO que ella, hasta el borde.
            const bool lowest = (p == 0);
            if (lowest ? (y < (s16)(lane - TT_DY)) : (iabs((s16)(y - lane)) >= TT_DY)) continue;
            if (!sprVramFits(techno_tube.maxNumTile)) return;
            b->s = SPR_addSprite(&techno_tube, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (!b->s) return;
            SPR_setAutoAnimation(b->s, FALSE);
            SPR_setAnimAndFrame(b->s, 0, 0);
            b->st = TS_ACTIVE; b->t = 0; b->lane = lane; b->low = lowest;
            b->hits = 0; b->hitCd = 0; b->hitMask = 0;
            return;
        }
    }
}

static void startSpray(Tube* b) {
    if (!sprVramFits(techno_spray.maxNumTile)) return;      // sin VRAM: sin chorro (ni dano)
    b->sp = SPR_addSprite(&techno_spray, -80, -80, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (!b->sp) return;
    SPR_setAutoAnimation(b->sp, FALSE);
    XGM2_playPCMEx(hydrant_sfx, sizeof(hydrant_sfx), SOUND_PCM_CH3, 9, TRUE, FALSE);
}

void ttUpdate(Player** pls, u8 nPl, s16 camX, s16 camY, s16 laneT, s16 laneB,
              s16 leadFeetX, bool spawn) {
    for (u8 r = 0; r < TT_ROWS; r++) {
        Tube* b = &tubes[r];
        if (b->st == TS_OFF) {
            if (spawn && !b->done) tryTrigger(r, pls, nPl, laneB);
            if (b->st == TS_OFF) continue;
        }
        s16 nx = rowX[r];
        b->t++;
        if (b->hitCd) b->hitCd--;
        s16 frame = TF_RISE_LAST;
        bool showSpray = FALSE;
        s16 sprayFrame = TS_SPRAY_A;

        if (b->st == TS_ACTIVE) {
            if (b->t < TT_RISE_T) {
                frame = (s16)((b->t * 6) / TT_RISE_T);
                if (frame > TF_RISE_LAST) frame = TF_RISE_LAST;
            } else if (b->t < TT_SPRAY_ON) {
                frame = TF_RISE_LAST;                       // entera, esperando
            } else if (b->t < TT_SPRAY_OFF) {
                frame = TF_FIRE;
                if (b->t == TT_SPRAY_ON) startSpray(b);
                if (b->sp) {
                    showSpray = TRUE;
                    u16 dt = (u16)(b->t - TT_SPRAY_ON);
                    bool fade = (dt < TT_FADE_T) || (b->t >= TT_SPRAY_OFF - TT_FADE_T);
                    if (fade) sprayFrame = (b->t & 1) ? TS_FADE_B : TS_FADE_A;
                    else      sprayFrame = (b->t & 1) ? TS_SPRAY_B : TS_SPRAY_A;
                    // Congela a la tortuga que el chorro alcance (una vez por chorro)
                    if (!fade) {
                        for (u8 k = 0; k < nPl; k++) {
                            u8 bit = (u8)(1 << k);
                            if (b->hitMask & bit) continue;
                            if (!playerCanBeHitAir(pls[k])) continue;
                            s16 fwd = (s16)(nx - getPlayerHurtCX(pls[k]));   // + = a la izquierda
                            if (fwd < TT_REACH_NEAR || fwd > TT_REACH_FAR) continue;
                            s16 dyl = (s16)(getPlayerY(pls[k]) - b->lane);   // + = mas abajo que la boquilla
                            if (b->low ? (dyl < -TT_DY) : (iabs(dyl) > TT_DY)) continue;   // (09/12) la de abajo cubre hasta el borde
                            if (getPlayerJumpZ(pls[k]) > TT_JUMP_MAX) continue;
                            b->hitMask |= bit;
                            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                            playerFreezeHit(pls[k], nx, TT_DMG);
                        }
                    }
                }
            } else {
                sprayFree(b);
                u16 step = (u16)(((b->t - TT_SPRAY_OFF) * 6) / TT_SINK_T);
                if (b->t >= TT_END_T || step > TF_RISE_LAST) { tubeFree(b); continue; }
                frame = (s16)(TF_RISE_LAST - step);
            }
        } else {    // TS_DEAD
            frame = TF_DEAD;
            if (b->t >= TT_DEAD_T) { tubeFree(b); continue; }
        }

        // Golpes de las tortugas: solo mientras esta entera (de t=21 a t=91)
        if (b->st == TS_ACTIVE && b->t >= TT_RISE_T && b->t < TT_SPRAY_OFF && !b->hitCd) {
            for (u8 k = 0; k < nPl; k++) {
                if (!playerAttackHitsBand(pls[k], nx, b->lane, TT_HALF_W,
                                          (s16)-TT_BODY_H, 0)) continue;
                b->hitCd = TT_HIT_CD;
                XGM2_playPCMEx(mouser_hit_sfx, sizeof(mouser_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                if (++b->hits >= TT_HITS) {
                    sprayFree(b);
                    b->st = TS_DEAD; b->t = 0;
                    b->done = TRUE;                 // la fila ya no vuelve a disparar
                    frame = TF_DEAD;
                    showSpray = FALSE;
                    addPlayerScore(pls[k], 1);
                    boomStart(r, nx, b->lane);      // (20/12) la explosion chica
                }
                break;
            }
        }

        // --- Dibujo -----------------------------------------------------------
        s16 sx = (s16)(nx - TT_SPR_W / 2 - camX);
        s16 sy = (s16)(b->lane - (TT_SPR_H - 1) - camY);
        bool vis = !(b->st == TS_DEAD && b->t >= (TT_DEAD_T - TT_BOOM_BLINK) && (b->t & 2));
        SPR_setVisibility(b->s, vis ? VISIBLE : HIDDEN);
        SPR_setFrame(b->s, frame);
        SPR_setPosition(b->s, sx, sy);
        SPR_setDepth(b->s, (s16)-b->lane);
        if (b->sp) {
            SPR_setVisibility(b->sp, showSpray ? VISIBLE : HIDDEN);
            SPR_setFrame(b->sp, sprayFrame);
            SPR_setPosition(b->sp, (s16)(sx - TT_SPRAY_W + 1), (s16)(sy - TT_NOZZLE_DY));
            SPR_setDepth(b->sp, (s16)(-b->lane + 1));
        }
    }
    boomUpdate(camX, camY);                         // (20/12)
}

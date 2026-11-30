#include "glass_fall.h"
#include "enemy.h"        // sprVramFits

#define GF_SLOTS    2
#define GF_W       48     // celda del sprite
#define GF_H       48
#define GF_LIFE    28     // cuadros en pantalla (el soldier cae en ~23)
#define GF_BLINK    8     // los ultimos cuadros parpadea
#define GF_VX       2     // px/f en la direccion del soldier (el soldier avanza 3 px/f durante 16 cuadros)
#define GF_GRAV_Q  64     // Q8: la misma gravedad que la patada de la ventana (ENEMY_WINDOW_FALL_GRAV_Q)

typedef struct {
    Sprite* spr;
    s16 x;                // centro, mundo
    s32 yq;               // centro, mundo, Q8
    s16 vyq;              // velocidad vertical Q8 (positiva = abajo)
    s8  dir;
    u8  t;
} GlassFall;

static GlassFall gf[GF_SLOTS];

void glassFallStart(const SpriteDefinition* def, s16 cx, s16 cy, s8 dir) {
    for (u8 i = 0; i < GF_SLOTS; i++) {
        GlassFall* g = &gf[i];
        if (g->spr) continue;
        if (!sprVramFits(def->maxNumTile)) return;
        g->spr = SPR_addSprite(def, 0, -GF_H, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
        if (!g->spr) return;
        SPR_setAutoAnimation(g->spr, FALSE);
        SPR_setDepth(g->spr, (s16)(SPR_MAX_DEPTH - 1));    // delante de la ventana rota (pegada a la pared), detras de todo lo demas
        g->x = cx;
        g->yq = (s32)cy << 8;
        g->vyq = 0;
        g->dir = dir;
        g->t = 0;
        return;
    }
}

void glassFallUpdate(s16 camX, s16 camY) {
    for (u8 i = 0; i < GF_SLOTS; i++) {
        GlassFall* g = &gf[i];
        if (!g->spr) continue;
        if (++g->t >= GF_LIFE) { SPR_releaseSprite(g->spr); g->spr = NULL; continue; }
        g->x = (s16)(g->x + g->dir * GF_VX);
        g->vyq = (s16)(g->vyq + GF_GRAV_Q);
        g->yq += g->vyq;
        SPR_setPosition(g->spr, (s16)(g->x - camX - GF_W / 2), (s16)((g->yq >> 8) - camY - GF_H / 2));
        SPR_setVisibility(g->spr, (g->t >= GF_LIFE - GF_BLINK && (g->t & 2)) ? HIDDEN : VISIBLE);
    }
}

void glassFallRelease(void) {
    for (u8 i = 0; i < GF_SLOTS; i++)
        if (gf[i].spr) { SPR_releaseSprite(gf[i].spr); gf[i].spr = NULL; }
}

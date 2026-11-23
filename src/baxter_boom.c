#include "baxter_boom.h"
#include "enemy.h"              // sprVramFits
#include "level5_1.h"           // fw_bomb_boom
#include "level5_1_far.h"       // (14/11) fw_bomb_boom (FAR)

#define BB_HALF   (BAXBOOM_SIZE / 2)

static struct { Sprite* s[4]; u8 owner[4]; s16 cx, cy; u8 frame, tick; } bb;
static const SpriteDefinition* bbDef = &fw_bomb_boom;   // (22/11) baxBoomStartDef: otra hoja (con otra paleta)

void baxBoomForget(void) {
    for (u16 q = 0; q < 4; q++) bb.s[q] = NULL;
}

void baxBoomRelease(void) {
    for (u16 q = 0; q < 4; q++)
        if (bb.s[q]) { SPR_releaseSprite(bb.s[q]); bb.s[q] = NULL; }
}

bool baxBoomActive(void) { return (bool)(bb.s[0] != NULL); }

static Sprite* bbMirror(const Sprite* m, u16 anim, bool hf, bool vf, u8 pal) {
    if (!m) return NULL;
    Sprite* s = SPR_addSpriteEx(bbDef, -128, -128,
                                TILE_ATTR_FULL(pal, TRUE, FALSE, FALSE, m->attribut & TILE_INDEX_MASK), 0);
    if (!s) return NULL;
    SPR_setAnimAndFrame(s, (s16)anim, 0);
    SPR_setHFlip(s, hf);
    SPR_setVFlip(s, vf);
    return s;
}

static void bbPlace(s16 camX, s16 camY) {
    s16 x0 = (s16)(bb.cx - BB_HALF - camX);
    s16 y0 = (s16)(bb.cy - BB_HALF - camY);
    for (u16 q = 0; q < 4; q++)
        if (bb.s[q])
            SPR_setPosition(bb.s[q], (s16)(x0 + (q & 1) * BB_HALF), (s16)(y0 + (q >> 1) * BB_HALF));
}

// Dos cuartos de la izquierda (arriba y abajo) y sus espejos; con poco VRAM, uno solo y tres espejos.
bool baxBoomStart(s16 cx, s16 cy, u8 pal, s16 camX, s16 camY) {
    return baxBoomStartDef(&fw_bomb_boom, cx, cy, pal, camX, camY);
}

// (22/11) La misma explosion con otra hoja de la misma forma (8 cuadros, 2 animaciones de 64x64)
bool baxBoomStartDef(const SpriteDefinition* def, s16 cx, s16 cy, u8 pal, s16 camX, s16 camY) {
    baxBoomRelease();
    bbDef = def;
    const u16 T = def->maxNumTile;
    if (!sprVramFits(T)) return FALSE;
    Sprite** sp = bb.s;
    sp[0] = SPR_addSprite(bbDef, -128, -128, TILE_ATTR(pal, TRUE, FALSE, FALSE));
    if (!sp[0]) return FALSE;
    SPR_setAnimAndFrame(sp[0], 0, 0);
    if (SPR_getLargestFreeVRAMBlock() >= T) {
        sp[2] = SPR_addSprite(bbDef, -128, -128, TILE_ATTR(pal, TRUE, FALSE, FALSE));
        if (sp[2]) SPR_setAnimAndFrame(sp[2], 1, 0);
    }
    if (sp[2]) {
        sp[1] = bbMirror(sp[0], 0, TRUE, FALSE, pal);
        sp[3] = bbMirror(sp[2], 1, TRUE, FALSE, pal);
        bb.owner[0] = 0; bb.owner[1] = 0; bb.owner[2] = 2; bb.owner[3] = 2;
    } else {
        sp[1] = bbMirror(sp[0], 0, TRUE,  FALSE, pal);
        sp[2] = bbMirror(sp[0], 0, FALSE, TRUE,  pal);
        sp[3] = bbMirror(sp[0], 0, TRUE,  TRUE,  pal);
        bb.owner[0] = bb.owner[1] = bb.owner[2] = bb.owner[3] = 0;
    }
    for (u16 q = 0; q < 4; q++) if (sp[q]) {
        SPR_setAutoAnimation(sp[q], FALSE);
        SPR_setDepth(sp[q], SPR_MIN_DEPTH);
    }
    bb.cx = cx; bb.cy = cy;
    bb.frame = 0; bb.tick = 0;
    bbPlace(camX, camY);
    return TRUE;
}

void baxBoomUpdate(s16 camX, s16 camY) {
    if (!bb.s[0]) return;
    if (++bb.tick >= BAXBOOM_TICKS) {
        bb.tick = 0;
        if (++bb.frame >= BAXBOOM_FRAMES) { baxBoomRelease(); return; }
        for (u16 q = 0; q < 4; q++) if (bb.s[q]) SPR_setFrame(bb.s[q], bb.frame);
    }
    // Si SPR_defragVRAM mudo a un dueno, sus espejos lo siguen.
    for (u16 q = 1; q < 4; q++) {
        Sprite* m = bb.s[bb.owner[q]];
        if (!bb.s[q] || !m || bb.owner[q] == q) continue;
        u16 idx = m->attribut & TILE_INDEX_MASK;
        if ((bb.s[q]->attribut & TILE_INDEX_MASK) != idx) SPR_setVRAMTileIndex(bb.s[q], idx);
    }
    bbPlace(camX, camY);
}

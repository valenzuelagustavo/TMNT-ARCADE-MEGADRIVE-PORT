#include "sh_test.h"
#include "build_config.h"

// ===========================================================================
// ESCENA DE PRUEBA: Shadow/Highlight (S/H) para un fuego "traslucido"
// ===========================================================================
// Todo se genera por codigo (sin recursos): una pared de fondo (BG_B, baja
// prioridad), una tira de llamas en 4 zonas de 10 columnas (BG_A), un
// "personaje" (sprite de VDP crudo) que se mueve con la cruceta, y dos
// sprites OPERADORES de highlight.
//
//   Zona 0  OPACO    llamas normales, alta prioridad. Es la referencia.
//   Zona 1  TRAMADO  las mismas llamas con pixeles alternados (damero): el
//                    fondo y el personaje se ven por los huecos y, en un
//                    televisor de tubo, se mezclan (no usa S/H).
//   Zona 2  SOMBRA   las 2 filas de arriba de las llamas son de BAJA prioridad
//                    (con S/H se oscurecen a la mitad) y la de abajo de ALTA
//                    (brillo normal): un degradado de intensidad.
//   Zona 3  GLOW     llamas opacas + 2 sprites de la paleta 3 color 14
//                    (operador de highlight) sobre la pared: aclaran la
//                    pared que hay debajo (resplandor).
//
// Controles:  A = prende/apaga S/H   B = personaje delante / detras de las
//             llamas (prioridad del sprite)   cruceta = mueve   START = salir
//
// Con S/H APAGADO los operadores se ven como bloques magenta (el color 14 de
// PAL3 es magenta a proposito, para ver donde estan).
// ===========================================================================

#define SH_ZONES        4
#define SH_ZONE_COLS   10
#define SH_FLAME_ROWS   3
#define SH_FLAME_ROW0  21           // fila de tiles de la parte de arriba
#define SH_N_FLAME     (SH_ZONE_COLS * SH_FLAME_ROWS)

// Indices de tiles (a partir de TILE_USER_INDEX)
#define T_WALL         (TILE_USER_INDEX)
#define T_FLAME        (T_WALL + 1)
#define T_DITHER       (T_FLAME + SH_N_FLAME)
#define T_CHAR         (T_DITHER + SH_N_FLAME)
#define SH_CHAR_TILES  6            // sprite de 2x3 tiles
#define T_OP           (T_CHAR + SH_CHAR_TILES)
#define SH_OP_TILES    12           // sprite de 4x3 tiles

static u32 shTile[8];
static u16 shPal[64];
static u16 shRng;

static u16 shRand(void) {
    shRng = (u16)(shRng * 25173u + 13849u);
    return shRng;
}

// Alturas (px, de 24) de cada columna de llama.
static const u8 shFlameH[SH_ZONE_COLS] = { 14, 20, 17, 23, 15, 21, 18, 24, 16, 22 };

// Pixel de llama (0 = transparente): intensidad 14 abajo (amarillo) a 1 arriba.
static u8 shFlamePx(u16 c, u16 gx, u16 gy, bool dither) {
    u16 yb = (u16)(23 - gy);                           // desde abajo
    s16 h  = (s16)(shFlameH[c] + (s16)((gx * 5) % 7) - 3);
    if ((s16)yb >= h) return 0;
    if (dither && (((gx + gy) & 1) != 0)) return 0;
    s16 v = (s16)(14 - (s16)((yb * 13) / (u16)(h > 1 ? h : 1)));
    v -= (s16)(shRand() & 1);
    if (v < 1) v = 1;
    if (v > 14) v = 14;
    return (u8)v;
}

static void shBuildFlame(u16 index, bool dither) {
    for (u16 c = 0; c < SH_ZONE_COLS; c++) {
        for (u16 r = 0; r < SH_FLAME_ROWS; r++) {
            for (u16 y = 0; y < 8; y++) {
                u32 row = 0;
                for (u16 x = 0; x < 8; x++)
                    row |= (u32)shFlamePx(c, (u16)(c * 8 + x), (u16)(r * 8 + y), dither) << (28 - 4 * x);
                shTile[y] = row;
            }
            VDP_loadTileData(shTile, (u16)(index + r * SH_ZONE_COLS + c), 1, CPU);
        }
    }
}

// Personaje de 16x24: contorno (2), relleno (1), ojos (3).
static void shBuildChar(void) {
    for (u16 col = 0; col < 2; col++) {
        for (u16 r = 0; r < 3; r++) {
            for (u16 y = 0; y < 8; y++) {
                u32 row = 0;
                for (u16 x = 0; x < 8; x++) {
                    u16 gx = (u16)(col * 8 + x), gy = (u16)(r * 8 + y);
                    u8 px = 1;
                    if (gx == 0 || gx == 15 || gy == 0 || gy == 23) px = 2;
                    if (gy == 5 && (gx == 5 || gx == 10)) px = 3;
                    row |= (u32)px << (28 - 4 * x);
                }
                shTile[y] = row;
            }
            VDP_loadTileData(shTile, (u16)(T_CHAR + col * 3 + r), 1, CPU);   // sprites: columna por columna
        }
    }
}

static void shLabel(const char* s, u16 zone) {
    VDP_drawText(s, (u16)(zone * SH_ZONE_COLS + 1), 25);
}

static void shStatus(bool sh, bool front) {
    VDP_drawText(sh ? "A: S/H  ON  " : "A: S/H  OFF ", 1, 1);
    VDP_drawText(front ? "B: PERSONAJE DELANTE " : "B: PERSONAJE DETRAS  ", 1, 2);
    VDP_drawText("CRUCETA: MOVER   START: SALIR", 1, 3);
}

SceneId showShTest(void) {
    clearScene();
    VDP_setScreenWidth320();
    VDP_setHilightShadow(FALSE);
    shRng = 0x1D2B;

    // --- Paletas ---------------------------------------------------------
    for (u16 i = 0; i < 64; i++) shPal[i] = 0;
    // PAL0: pared y texto
    shPal[1] = 0x222; shPal[2] = 0x666; shPal[3] = 0x888; shPal[15] = 0xEEE;
    // PAL1: llamas 1..14 (rojo oscuro -> amarillo)
    static const u16 fire[14] = { 0x004, 0x006, 0x008, 0x00A, 0x00C, 0x00E, 0x02E,
                                  0x04E, 0x06E, 0x08E, 0x0AE, 0x0CE, 0x0EE, 0x2EE };
    for (u16 i = 0; i < 14; i++) shPal[16 + 1 + i] = fire[i];
    shPal[16 + 15] = 0x6EE;
    // PAL2: personaje
    shPal[32 + 1] = 0x0A4; shPal[32 + 2] = 0x020; shPal[32 + 3] = 0xEEE;
    // PAL3: operadores (14 = highlight, 15 = shadow); con S/H apagado se ven
    shPal[48 + 14] = 0xE0E; shPal[48 + 15] = 0xEE0;
    PAL_setColors(0, shPal, 64, CPU);
    VDP_setBackgroundColor(0);

    // --- Tiles -----------------------------------------------------------
    for (u16 y = 0; y < 8; y++)
        shTile[y] = (y == 7) ? 0x11111111UL : 0x22222221UL;      // ladrillo con junta
    VDP_loadTileData(shTile, T_WALL, 1, CPU);
    shBuildFlame(T_FLAME, FALSE);
    shBuildFlame(T_DITHER, TRUE);
    shBuildChar();
    for (u16 y = 0; y < 8; y++) shTile[y] = 0xEEEEEEEEUL;      // todo color 14
    for (u16 i = 0; i < SH_OP_TILES; i++) VDP_loadTileData(shTile, (u16)(T_OP + i), 1, CPU);

    // --- Planos ----------------------------------------------------------
    // Pared (BG_B, prioridad baja: es la que S/H oscurece).
    for (u16 r = 0; r < 28; r++)
        for (u16 c = 0; c < 40; c++)
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, T_WALL), c, r);
    // Llamas (BG_A).
    for (u16 z = 0; z < SH_ZONES; z++) {
        for (u16 r = 0; r < SH_FLAME_ROWS; r++) {
            for (u16 c = 0; c < SH_ZONE_COLS; c++) {
                u16 base = (z == 1) ? T_DITHER : T_FLAME;
                bool prio = TRUE;
                if (z == 2 && r < 2) prio = FALSE;             // arriba: baja prioridad
                VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, prio, FALSE, FALSE,
                                 (u16)(base + r * SH_ZONE_COLS + c)),
                                 (u16)(z * SH_ZONE_COLS + c), (u16)(SH_FLAME_ROW0 + r));
            }
        }
    }
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(1);                                    // el texto no se oscurece
    shLabel("OPACO", 0); shLabel("TRAMADO", 1); shLabel("SOMBRA", 2); shLabel("GLOW", 3);

    // --- Sprites de VDP (a mano, sin el motor de sprites) ------------------
    VDP_resetSprites();
    VDP_clearSprites();
    s16 cx = 24, cy = 164;
    bool sh = FALSE, front = TRUE;
    u16 prev = 0;
    shStatus(sh, front);

    while (1) {
        u16 joy = JOY_readJoypad(JOY_1);
        u16 hit = (u16)(joy & ~prev);
        prev = joy;
        if (hit & BUTTON_START) break;
        if (hit & BUTTON_A) { sh = !sh; VDP_setHilightShadow(sh); shStatus(sh, front); }
        if (hit & BUTTON_B) { front = !front; shStatus(sh, front); }
        if (joy & BUTTON_LEFT)  cx -= 2;
        if (joy & BUTTON_RIGHT) cx += 2;
        if (joy & BUTTON_UP)    cy -= 2;
        if (joy & BUTTON_DOWN)  cy += 2;
        if (cx < 0) cx = 0;
        if (cx > 304) cx = 304;
        if (cy < 120) cy = 120;
        if (cy > 190) cy = 190;

        // 0: personaje | 1 y 2: operadores de highlight sobre la pared de la zona 3
        VDP_setSpriteFull(0, (s16)(128 + cx), (s16)(128 + cy), SPRITE_SIZE(2, 3),
                          TILE_ATTR_FULL(PAL2, front, FALSE, FALSE, T_CHAR), 1);
        VDP_setSpriteFull(1, (s16)(128 + 240), (s16)(128 + 120), SPRITE_SIZE(4, 3),
                          TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, T_OP), 2);
        VDP_setSpriteFull(2, (s16)(128 + 272), (s16)(128 + 144), SPRITE_SIZE(4, 3),
                          TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, T_OP), 0);
        VDP_updateSprites(3, CPU);
        SYS_doVBlankProcess();
    }

    VDP_setHilightShadow(FALSE);
    VDP_setTextPriority(0);
    VDP_clearSprites();
    VDP_updateSprites(1, CPU);
    return SCENE_SEGA;
}

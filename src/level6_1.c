// ===========================================================================
// level6_1.c - Scene 6: la autopista en PATINETA (26/09; arcade 12/10)
// ===========================================================================
// Arte del fondo del proyecto del companero (Ray Project): la autopista larga
// (6376 px) con el guardarrail y, arriba, el cielo con el skyline en parallax.
//
// (12/10) COMO EN EL ARCADE (gameplayARCADE/tmnt.avi, 1060-1170 s; ver
// claude/patinetas-nivel-arcade-12-10.md):
//   - Las tortugas y los foot soldiers andan en PATINETA y la ruta CORRE SOLA
//     (en el arcade a 6 px/f, en el port a 5). Motor: stage_level con
//     autoScrollQ (la camara del juego queda fija en una pantalla, lo que
//     avanza es el fondo, que se repite) y skateLift (se dibujan parados
//     sobre la tabla y no caminan).
//   - La patineta de cada tortuga y de cada soldier es un sprite aparte, en
//     el piso: cuando la tortuga salta, la tabla sigue abajo y vuelve a caer
//     arriba. Todas las tablas del mismo tipo comparten los tiles.
//   - HELICOPTEROS (FootSoldier_helicopter.png): entran por la derecha,
//     revolotean adelante de la tortuga con su sombra en la ruta y disparan.
//     Los rosas tiran balas que bajan en diagonal y dejan una llamita en el
//     piso; los violetas (la misma hoja con la paleta cambiada) sueltan
//     bombas que explotan. Solo se les pega SALTANDO (15/11: o con el ESPECIAL). (23/10) Los violetas
//     cruzan de derecha a izquierda bombardeando y se van por la izquierda.
//   - Oleadas por tiempo (avance del fondo): (09/11) las de la ROM (ver waves61).
//   - (09/11) Al final la camioneta recoge a las tortugas (bossUpdate61).
//
// PALETAS: PAL0 ruta + cielo (tools/gen_level6_skate.py le metio 3 celestes),
// PAL1 tortugas y TODAS las patinetas, PAL2 foot soldiers y explosiones, PAL3
// el helicoptero, sus balas y llamas O los blancos (nunca a la vez: SP_WAIT).
//
// Sin jefe: el nivel se gana con las oleadas limpias al llegar al final (09/11: y la camioneta
// que se lleva a las tortugas), y sigue la imagen del choque (SCENE_CUT_VAN).
// Musica: music_skate, "16 - Highway Chaser (Scene 3-2)"; en Mega Mode music_skate_mega (16/12).
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "level6_1.h"          // skate_*, pal_skate, bg_skate_far, sk_* (rescomp)
#include "level6_1_far.h"      // (30/11) skate_tiles (FAR: stage_bg lo lee con FAR_SAFE)
#include "level6_1_skate.h"    // (18/12) LVL61_SKATE_SLOTS (generado por tools/gen_level6_skate_cols.py)
#include "stage_level.h"
#include "stage_bg.h"            // (09/11) sbgSetWrapCols / sbgCurveArm: la curva del final
#include "enemy.h"             // ENEMY_TYPE_*, sprVramFits, enemySkateMode
#include "difficulty.h"        // (05/12) diffTier (tope de enemigos del arcade)
#include "player.h"            // (05/12) dificultad, DIFICULTAD_ARCADE (esperas del helicoptero)
#include "hud.h"               // (22/11) hudHealSoon (vanMakeRoom)
#include "build_config.h"       // (08/12) TMNT_TESTER (marca de VRAM si no entra la camioneta)
#include "cpu_ally.h"          // (18/12) cpuAllyTarget: el co-op CPU ataca a los helicopteros
#include "cpu_meter.h"        // (08/12) CPU_METER_COL (la marca de la camioneta va debajo del medidor)
#include "enemies.h"           // explosion_sprite
#include "audio.h"
#include "sfx_mix.h"
#include "level5_1.h"          // (09/11) fw_bomb_boom: la explosion grande (la de Baxter, PAL2)
#include "level5_1_far.h"       // (14/11) fw_bomb_boom (FAR)

#define SCREEN_W            320
#define LVL61_WALK_Y_MIN    134
#define LVL61_WALK_Y_MAX    206
#define LVL61_SKATE_LIFT      5     // la tortuga parada sobre la tabla (13/10: 10 flotaba)
#define LVL61_PLAYER_DROP     3     // (10/11) las tortugas (no los soldiers) 3 px mas abajo: mejor centradas en la tabla
#define LVL61_SCROLL_Q    1280      // 5 px/f de AVANCE (oleadas y final; el arcade va a 6)
// (09/11) La ruta que se repite son sus primeras 797 columnas; despues vienen las 85 de la CURVA del
// final, sacada de la capa A del arcade (tools/gen_skate_curve.py). Se empalma con sbgCurveArm cuando la
// columna que sigue de la ruta esta en la fase de la curva (lamparas y rayas: columna % 64 == 8).
#define LVL61_ROAD_COLS     797
#define LVL61_CURVE_COLS     85
#define LVL61_CURVE_PHASE     8
#define LVL61_CURVE_PERIOD   64
#define LVL61_SCROLL_VIS_Q 1792     // (14/10) 7 px/f lo que SE VE correr la ruta (mas sensacion de velocidad)

static s16 a16(s16 v) { return (v < 0) ? (s16)-v : v; }
static u16 fr61;                    // frames del nivel (animaciones)

static void sfxHit(void) {
    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

// ===========================================================================
// EXPLOSIONES (la del TNT, PAL2)
// ===========================================================================
#define BOOM_MAX     5      // (20/11) 3 -> 5: al retirarse la oleada final explotan varios a la vez
#define BOOM_T      42
static struct { Sprite* s; s16 x, y; u16 t; } boom[BOOM_MAX];

// (08/12) CPU con 2 jugadores (medido en un video del nivel completo: 13 defragmentaciones de VRAM en 2,5 min, cada una con
// 6600 bytes de DMA y 1-2 cuadros perdidos, casi todas al explotar un helicoptero): las explosiones (cosmeticas) NO
// desfragmentan en 2P; si no entran sin mover nada, se pone la chica o ninguna. Con 1 jugador queda como antes.
static bool boomRoom(u16 need) {
    if (numJugadores() >= 2) return (bool)(SPR_getLargestFreeVRAMBlock() >= need);
    return sprVramFits(need);
}

static void boomAt(s16 cx, s16 y) {
    sfxBoom(15);
    for (u16 i = 0; i < BOOM_MAX; i++) {
        if (boom[i].s) continue;
        if (!boomRoom(explosion_sprite.maxNumTile)) return;
        boom[i].s = SPR_addSprite(&explosion_sprite, -64, -64, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!boom[i].s) return;
        boom[i].x = (s16)(cx - 32); boom[i].y = (s16)(y - 56); boom[i].t = 0;
        SPR_setDepth(boom[i].s, SPR_MIN_DEPTH + 1);
        return;
    }
}

static void boomUpdate(void) {
    for (u16 i = 0; i < BOOM_MAX; i++) {
        if (!boom[i].s) continue;
        if (++boom[i].t >= BOOM_T) { SPR_releaseSprite(boom[i].s); boom[i].s = NULL; continue; }
        SPR_setPosition(boom[i].s, boom[i].x, (s16)(boom[i].y - stageCamY));
    }
}

// (09/11) EXPLOSION GRANDE: la de Baxter (fw_bomb_boom, 4 cuartos de 64x64, PAL2), como en la
// autopista (level5_1.c bigBoom). Una a la vez; si hay otra en curso o no entra en la VRAM, la chica.
// (cx, cy) = el CENTRO del fuego en pantalla.
#define BIGBOOM_FRAMES   8
#define BIGBOOM_TICKS    4
#define BIGBOOM_HALF    64
static struct { Sprite* s[4]; u8 owner[4]; s16 cx, cy; u8 frame, tick; } bigBoom;

static void bigBoomRelease(void) {
    for (u16 q = 0; q < 4; q++)
        if (bigBoom.s[q]) { SPR_releaseSprite(bigBoom.s[q]); bigBoom.s[q] = NULL; }
}

static Sprite* bigBoomMaster(u16 anim) {
    Sprite* s = SPR_addSprite(&fw_bomb_boom, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (s) SPR_setAnimAndFrame(s, (s16)anim, 0);
    return s;
}

static Sprite* bigBoomMirror(const Sprite* m, u16 anim, bool hf, bool vf) {
    if (!m) return NULL;
    Sprite* s = SPR_addSpriteEx(&fw_bomb_boom, -128, -128,
                                TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, m->attribut & TILE_INDEX_MASK), 0);
    if (!s) return NULL;
    SPR_setAnimAndFrame(s, (s16)anim, 0);
    SPR_setHFlip(s, hf);
    SPR_setVFlip(s, vf);
    return s;
}

static void bigBoomAt(s16 cx, s16 cy) {
    const u16 T = fw_bomb_boom.maxNumTile;
    if (bigBoom.s[0] || !boomRoom(T)) { boomAt(cx, (s16)(cy + 24)); return; }
    sfxBoom(15);
    Sprite** sp = bigBoom.s;
    sp[0] = bigBoomMaster(0);
    if (!sp[0]) { boomAt(cx, (s16)(cy + 24)); return; }
    if (SPR_getLargestFreeVRAMBlock() >= T) sp[2] = bigBoomMaster(1);
    if (sp[2]) {                                   // mitad izquierda propia
        sp[1] = bigBoomMirror(sp[0], 0, TRUE, FALSE);
        sp[3] = bigBoomMirror(sp[2], 1, TRUE, FALSE);
        bigBoom.owner[1] = 0; bigBoom.owner[2] = 2; bigBoom.owner[3] = 2;
    } else {                                       // un cuarto y 3 espejos
        sp[1] = bigBoomMirror(sp[0], 0, TRUE,  FALSE);
        sp[2] = bigBoomMirror(sp[0], 0, FALSE, TRUE);
        sp[3] = bigBoomMirror(sp[0], 0, TRUE,  TRUE);
        bigBoom.owner[1] = bigBoom.owner[2] = bigBoom.owner[3] = 0;
    }
    bigBoom.owner[0] = 0;
    for (u16 q = 0; q < 4; q++) if (sp[q]) {
        SPR_setAutoAnimation(sp[q], FALSE);
        SPR_setDepth(sp[q], SPR_MIN_DEPTH + 1);
    }
    bigBoom.cx = cx; bigBoom.cy = cy;
    bigBoom.frame = 0; bigBoom.tick = 0;
}

// (20/11) MEDIA explosion de Baxter para el misil que cae al piso: solo la mitad de ARRIBA (el cuarto
// superior izquierdo, anim 0 de fw_bomb_boom, y su espejo horizontal): 2 sprites de 64x64, sin la mitad de
// abajo. (cx, lane) = el punto del piso; el borde plano de abajo queda ahi. Comparte la estructura de la
// grande (una a la vez): si hay otra en curso o no entra en la VRAM, la chica.
static void halfBoomAt(s16 cx, s16 lane) {
    if (bigBoom.s[0] || !boomRoom(fw_bomb_boom.maxNumTile)) { boomAt(cx, lane); return; }
    Sprite** sp = bigBoom.s;
    sp[0] = bigBoomMaster(0);
    if (!sp[0]) { boomAt(cx, lane); return; }
    sfxBoom(15);
    sp[1] = bigBoomMirror(sp[0], 0, TRUE, FALSE);
    bigBoom.owner[0] = bigBoom.owner[1] = bigBoom.owner[2] = bigBoom.owner[3] = 0;
    for (u16 q = 0; q < 2; q++) if (sp[q]) {
        SPR_setAutoAnimation(sp[q], FALSE);
        SPR_setDepth(sp[q], SPR_MIN_DEPTH + 1);
    }
    bigBoom.cx = cx; bigBoom.cy = lane;        // y0 = cy - 64: el borde de abajo del cuarto cae en el piso
    bigBoom.frame = 0; bigBoom.tick = 0;
}

static void bigBoomUpdate(void) {
    if (!bigBoom.s[0]) return;
    if (++bigBoom.tick >= BIGBOOM_TICKS) {
        bigBoom.tick = 0;
        if (++bigBoom.frame >= BIGBOOM_FRAMES) { bigBoomRelease(); return; }
        for (u16 q = 0; q < 4; q++) if (bigBoom.s[q]) SPR_setFrame(bigBoom.s[q], bigBoom.frame);
    }
    for (u16 q = 1; q < 4; q++) {
        Sprite* m = bigBoom.s[bigBoom.owner[q]];
        if (!bigBoom.s[q] || !m || bigBoom.owner[q] == q) continue;
        u16 idx = m->attribut & TILE_INDEX_MASK;
        if ((bigBoom.s[q]->attribut & TILE_INDEX_MASK) != idx) SPR_setVRAMTileIndex(bigBoom.s[q], idx);
    }
    s16 x0 = (s16)(bigBoom.cx - BIGBOOM_HALF);
    s16 y0 = (s16)(bigBoom.cy - BIGBOOM_HALF - stageCamY);
    for (u16 q = 0; q < 4; q++)
        if (bigBoom.s[q])
            SPR_setPosition(bigBoom.s[q], (s16)(x0 + (q & 1) * BIGBOOM_HALF),
                                          (s16)(y0 + (q >> 1) * BIGBOOM_HALF));
}

// ===========================================================================
// PATINETAS (PAL1). Una tabla por tortuga y por soldier, en el piso (no
// sigue el salto). Las de cada tipo comparten los tiles: una "base" fuera
// de pantalla los sube a la VRAM y las demas apuntan ahi.
// ===========================================================================
#define BOARD_W        64
#define BOARD_H        24
#define BOARD_PL_BACK   6      // (13/10) la de las tortugas, corrida hacia atras
#define BOARD_DECK     11      // fila de la tabla donde apoyan los pies (el medio de la cubierta)
// (19/12) Cada tortuga tiene su propia base de tiles: la patineta lleva el color de SU bandana (hoja sk_board_turtle de 4 filas =
// una por tortuga, indice de charIndex: 0 Leo azul, 1 Mike naranja, 2 Don violeta, 3 Raph rojo; cada fila con los 2 cuadros de la
// llama). Los colores son los indices de bandana de la paleta PAL1 (9, 15, 11, 14), asi que cambian solos con el COLOR MODE.
static Sprite* boardBaseP[MAX_PLAYERS];   // la base de la patineta de cada tortuga
static u8      boardAnimP[MAX_PLAYERS];   // la fila de la hoja (tortuga) que tiene cargada
static Sprite* boardBaseF;     // y la de los foot soldiers
static Sprite* boardPl[MAX_PLAYERS];
static Sprite* boardEn[MAX_ENEMIES];
static bool    boardFootsOff;        // (22/11) en el final de la camioneta ya no hay soldiers: sin tablas de foots (ver vanMakeRoom)
static bool    vanIn[MAX_PLAYERS];   // (09/11) adentro de la camioneta del final (ver bossUpdate61)

// (09/11) Las bases van OCULTAS y sus tiles se suben a mano (como las del helicoptero). Antes eran
// "visibles" fuera de pantalla para que SGDK subiera los tiles, pero con profundidad 0 quedaban al
// final del SAT: con la pantalla llena (soldiers de 9 sprites, helicopteros) no entraban, y si
// SPR_defragVRAM las mudaba la subida no llegaba nunca: las tablas de los soldiers mostraban lo que
// habia quedado en esa VRAM (los restos naranjas de la explosion).
static u16 boardTileP[MAX_PLAYERS], boardTileF;   // donde estan los tiles de cada base

// (22/11) LLAMITA de atras: la hoja de cada patineta tiene 2 cuadros que solo difieren en los tiles 0 y 1 (la
// llama; sin compresion, ver level6_1.res). Se titila subiendo SOLO esos 2 tiles (64 bytes) a la base de cada tipo:
// todas las tablas la comparten, asi que no hay sprites extra, ni VRAM extra, ni nada por tabla.
#define BOARD_FLAME_T       4      // cuadros por cambio de llama
#define BOARD_FLAME_TILES   2      // los tiles que cambian (0 y 1: la columna izquierda, filas 0 y 1)
static u8 boardFlameF;             // cuadro de llama que esta en la VRAM (0 / 1)
static u8 boardFlameT;

static const TileSet* sprTsF(const SpriteDefinition* d, u8 a, u8 f) { return d->animations[a]->frames[f]->tileset; }

static Sprite* boardBase(const SpriteDefinition* d, u8 anim, u16* tile) {
    if (!sprVramFits(d->maxNumTile)) return NULL;
    Sprite* s = SPR_addSpriteEx(d, -96, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE),
                                SPR_FLAG_AUTO_VRAM_ALLOC);
    if (!s) return NULL;
    SPR_setAutoAnimation(s, FALSE);
    SPR_setVisibility(s, HIDDEN);           // no gasta SAT
    *tile = s->attribut & TILE_INDEX_MASK;
    VDP_loadTileSet(sprTsF(d, anim, boardFlameF), *tile, DMA_QUEUE);
    return s;
}

// La base mudada (SPR_defragVRAM): los tiles van al lugar nuevo.
static void boardBaseFollow(Sprite* base, const SpriteDefinition* d, u8 anim, u16* tile, bool force) {
    if (!base) return;
    u16 idx = base->attribut & TILE_INDEX_MASK;
    if (idx == *tile && !force) return;
    *tile = idx;
    VDP_loadTileSet(sprTsF(d, anim, boardFlameF), idx, DMA_QUEUE);
}

static Sprite* boardCopy(Sprite* base, const SpriteDefinition* d) {
    if (!base) return NULL;
    Sprite* s = SPR_addSpriteEx(d, -96, 0,
                                TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE,
                                               base->attribut & TILE_INDEX_MASK), 0);
    if (s) { SPR_setAutoAnimation(s, FALSE); SPR_setVisibility(s, HIDDEN); }   // (22/11) el cuadro 1 es solo la llama alternativa
    return s;
}

static void boardPlace(Sprite* s, s16 cx, s16 y, bool show) {
    if (!s) return;
    if (!show) { SPR_setVisibility(s, HIDDEN); return; }
    SPR_setVisibility(s, VISIBLE);
    SPR_setPosition(s, (s16)(cx - BOARD_W / 2), (s16)(y - LVL61_SKATE_LIFT - BOARD_DECK - stageCamY));
    SPR_setDepth(s, (s16)(-y + 2));          // detras de los pies
}

// SPR_defragVRAM (lo llama sprVramFits cuando la VRAM esta fragmentada) muda
// los sprites con VRAM automatica: las bases. Las copias apuntan a un indice
// fijo y hay que seguirlas (como hudSharedSync en el HUD).
static void boardFollow(Sprite* copy, Sprite* base) {
    if (!copy || !base) return;
    u16 idx = base->attribut & TILE_INDEX_MASK;
    if ((copy->attribut & TILE_INDEX_MASK) != idx) SPR_setVRAMTileIndex(copy, idx);
}

// (09/11) Despues de cada SPR_defragVRAM se vuelven a subir, unos cuadros despues (cuando paso la
// subida de golpe de la mudanza), los tiles de lo que tiene un solo cuadro y SGDK no vuelve a
// subir: las bases de las tablas y las sombras de los helicopteros (se veian rotas).
#define HEAL_DELAY  4
static u16 healSeen;
static u8  healT;
#define COP_MAX_HEAL 2                  // = COP_MAX (los helicopteros vienen mas abajo)
static Sprite* copShadow(u16 i);

static void staticHeal(void) {
    if (sprDefragCount != healSeen) { healSeen = sprDefragCount; healT = HEAL_DELAY; }
    bool force = FALSE;
    if (healT) {
        if (DMA_getQueueSize() + 8 >= DMA_getMaxQueueSize()) return;   // la cola, llena: despues
        if (--healT == 0) force = TRUE;
    }
    for (u16 k = 0; k < MAX_PLAYERS; k++)
        boardBaseFollow(boardBaseP[k], &sk_board_turtle, boardAnimP[k], &boardTileP[k], force);
    boardBaseFollow(boardBaseF, &sk_board_foot, 0, &boardTileF, force);
    if (!force) return;
    for (u16 i = 0; i < COP_MAX_HEAL; i++) {
        Sprite* sh = copShadow(i);
        if (sh && sh->frame) VDP_loadTileSet(sh->frame->tileset, sh->attribut & TILE_INDEX_MASK, DMA_QUEUE);
    }
}

// La llama titila: cada BOARD_FLAME_T cuadros se suben los 2 tiles del otro cuadro a las dos bases. Si la cola
// de DMA esta llena se espera al proximo cuadro (el contador no avanza).
static void boardFlameUpdate(void) {
    bool any = (boardBaseF != NULL);
    for (u16 k = 0; k < MAX_PLAYERS; k++) if (boardBaseP[k]) any = TRUE;
    if (!any) return;
    if (++boardFlameT < BOARD_FLAME_T) return;
    if (DMA_getQueueSize() + 2 * MAX_PLAYERS + 2 >= DMA_getMaxQueueSize()) { boardFlameT = BOARD_FLAME_T - 1; return; }
    boardFlameT = 0;
    boardFlameF ^= 1;
    for (u16 k = 0; k < MAX_PLAYERS; k++)
        if (boardBaseP[k]) VDP_loadTileData(sprTsF(&sk_board_turtle, boardAnimP[k], boardFlameF)->tiles, boardTileP[k], BOARD_FLAME_TILES, DMA_QUEUE);
    if (boardBaseF) VDP_loadTileData(sprTsF(&sk_board_foot, 0, boardFlameF)->tiles, boardTileF, BOARD_FLAME_TILES, DMA_QUEUE);
}

static void boardsUpdate(Player** pls, u8 nPl) {
    staticHeal();
    boardFlameUpdate();
    for (u8 k = 0; k < nPl && k < MAX_PLAYERS; k++) {
        Player* p = pls[k];
        // (19/12) la base de SU tortuga (la crea la primera vez que se ve la tortuga: hay que saber cual es)
        u8 bch = (u8)((p->charIndex < 4) ? p->charIndex : 0);
        if (!boardBaseP[k]) {
            boardBaseP[k] = boardBase(&sk_board_turtle, bch, &boardTileP[k]);
            boardAnimP[k] = bch;
        } else if (boardAnimP[k] != bch) {        // cambio de tortuga: sube los tiles de su color
            boardAnimP[k] = bch;
            VDP_loadTileSet(sprTsF(&sk_board_turtle, bch, boardFlameF), boardTileP[k], DMA_QUEUE);
        }
        if (!boardPl[k]) boardPl[k] = boardCopy(boardBaseP[k], &sk_board_turtle);
        boardFollow(boardPl[k], boardBaseP[k]);
        bool show = (bool)(p->sprite && !isPlayerGameOver(p) && !vanIn[k]);   // (09/11) adentro de la camioneta: sin tabla
        // (13/10) la tabla corrida hacia atras: el cuerpo de la tortuga queda
        // centrado sobre la tabla (antes se la veia corrida hacia la cola)
        s16 bcx = (s16)(p->x + PLAYER_SPRITE_W / 2 - ((p->dir >= 0) ? BOARD_PL_BACK : -BOARD_PL_BACK));
        boardPlace(boardPl[k], bcx, getPlayerY(p), show);
    }
    if (boardFootsOff) return;
    Enemy* en = stageEnemies();
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        if (!boardEn[i]) boardEn[i] = boardCopy(boardBaseF, &sk_board_foot);
        boardFollow(boardEn[i], boardBaseF);
        bool show = (bool)(en[i].state != ENEMY_STATE_INACTIVE && en[i].sprite);
        boardPlace(boardEn[i], getEnemyCenterX(&en[i]), en[i].y, show);
    }
}

// ===========================================================================
// HELICOPTEROS (PAL3). Dos sprites por helicoptero dentro del cuadro de
// 152x152 del arte (10/12: AL 90 %, antes 168x168): el CUERPO (sk_cop_body, 104x112) y
// el ROTOR (sk_cop_rotor, 152x72, 2 posiciones). Los tiles se
// suben UNA vez a la VRAM que reservan 3 sprites base ocultos (cuerpo, rotor
// A, rotor B) y los que vuelan los comparten: el rotor gira cambiando el
// frame y el indice de tiles, sin DMA. (Antes eran 3 franjas de 56x168 con 3
// frames: ~10 KB de DMA cada 3 frames y 20 sprites de hardware cada uno.)
// Posicion: x = centro, lane = y de la sombra en la ruta, alt = altura de la
// punta del arma sobre la sombra.
// ===========================================================================
#define COP_MAX          2      // 3 no entran en los 80 sprites del VDP
// (10/12) AL 90 %: todas las medidas del cuadro de arte pasan a 0,9 (redondeadas): cuadro 168 -> 152 (151,2), cuerpo en (8,48) -> (7,43),
// rotor en (-16,0) -> (-14,0), ancla 64 -> 58, punta del arma (47,161) -> (42,145). Los anchos son los de los sprites (multiplos de 8).
#define COP_FRAME_W    152      // el cuadro del arte (antes 168)
#define COP_BODY_X       7      // donde va cada parte dentro del cuadro (antes 8)
#define COP_BODY_Y      43      // (antes 48)
#define COP_BODY_W     104      // (antes 112)
#define COP_ROTOR_X    -14      // (13/10) el arco del rotor B sale del cuadro (antes -16)
#define COP_ROTOR_Y      0
#define COP_ROTOR_W    152      // (antes 168)
#define COP_ANCHOR      58      // x del "centro" en el cuadro (antes 64)
#define COP_MUZZLE_X    42      // la punta del arma, desde el centro (antes 47)
#define COP_MUZZLE_Y   145      // fila de la punta del arma en el cuadro (antes 161)
#define COP_ALT         30      // la punta del arma, sobre la sombra (arcade ~25-35)
#define COP_ALT_AMP      8
#define COP_Q          384      // 1,5 px/f
#define COP_LANE_Q     256
#define COP_SPAWN_GAP   45      // frames entre uno que entra y el siguiente
#define COP_HP_PINK      4
#define COP_HP_PURPLE    5
#define COP_HIT_CD      20
#define COP_HIT_DX      44
#define COP_HIT_DY      16
#define COP_HIT_JZ      24      // hay que estar saltando al menos esto
#define COP_ROTOR_T      2      // frames por posicion del rotor
#define COP_CYCLE      240      // cada 4 s...
#define COP_DIVE        90      // ...1,5 s encima de la tortuga
// (23/10) Los violetas (bombarderos) cruzan de derecha a izquierda: a esta
// velocidad (1,25 px/f, ~7 s la pantalla), una bomba cada COP_BOMB_MIN..+RND
// cuadros (antes 120..180), y se sueltan al pasar COP_BOMBER_OUT_X (el cuadro
// espejado termina en x + 64: ya no se ve).
#define COP_BOMBER_OUT_X  (-72)   // (20/11) x donde el helicoptero (cualquier color) ya salio por la izquierda
// (20/11) ARCADE: el VIOLETA ya no cruza bombardeando: se queda delante de la tortuga como el rosa y suelta
// 3 misiles (helicopter_drop_missiles) que caen al piso. Ajustes:
#define COP_MIS_N           3     // misiles por rafaga (arcade: helicopter_drop_missiles, shots_left 3)
// (05/12) Rafagas y esperas del ARCADE (air_attacks.c, ROM): el violeta suelta 3 misiles UNO CADA 7 CUADROS (antes 100 +
// random, y solo con la tortuga a <90 px); el rosa 4 balas cada 5 (antes 3 cada 8). Entre rafaga y rafaga espera
// helicopter_random_wait: la tabla de la ROM (helicopter_waits 0x013150 rosa, helicopter_waits_2 0x013154 violeta) al azar
// (random_below(4)) menos difficulty_setting << 3. El helicoptero ya no tiene limite de rafagas por vida: se queda COP_LIFE.
#define COP_MIS_GAP         7     // cuadros entre un misil y el siguiente de la rafaga
#define COP_BURST_PINK      4     // balas por rafaga del rosa (helicopter_hover: shots_left 4)
#define COP_BURST_PINK_GAP  5     // cuadros entre bala y bala (helicopter_fire_bullets: timer 5)
#define COP_WAIT_MIN        8     // piso de la espera (la ROM resta en u8 y puede dar la vuelta con dificultad alta)
#define COP_PURPLE_SIDE    44     // a que distancia de la tortuga se queda (el rosa: 100)
#define COP_PURPLE_DIVE    12     // ... y en el pasaje rasante (el rosa: 28)
#define MIS_MAX             3     // misiles en el aire a la vez (cada uno son ~20 tiles de VRAM)
#define MIS_W              80     // sk_missile: el misil de Traag (80x16), espejado: la punta mira a la IZQUIERDA
#define MIS_H              16
#define HALFBOOM_DY         4     // la media explosion apoya su borde plano un poco debajo del piso
#define COP_BODY_CY        48     // (09/11) el centro del cuerpo, sobre la punta del arma: 145 - 43 - 54 (10/12: antes 161 - 48 - 60 = 53)
#define COP_LIFE          480     // (09/11) arcade: el rosa se queda 900 frames adelante y despues se va
enum { COP_OFF = 0, COP_FLY, COP_DEAD };
enum { CS_BODY = 0, CS_ROTOR, CS_N };
static struct {
    u8 st; s16 x, lane, alt; s8 dir; u8 hp, cd, slot; u16 fire, t;
    u8 accX, accY; u8 shots; Sprite* s[CS_N]; Sprite* sh; bool want[CS_N];
} cop[COP_MAX];
static Sprite* copShadow(u16 i) { return (i < COP_MAX) ? cop[i].sh : NULL; }   // (09/11) staticHeal
static Sprite* copBase[3];      // cuerpo, rotor A, rotor B: reservan la VRAM (ocultos)
static u16 copTile[3];          // el indice de tiles de cada uno
static u8  copPurple;           // los que vuelan son violetas
static u16 copLastSpawn;

// (05/12) helicopter_random_wait del arcade. difficulty_setting (0..3, DIP) se toma como NORMAL 1 / ARCADE 2 (supuesto: el
// DIP por defecto no esta verificado); la espera del arcade es tabla[random(4)] - (setting << 3).
static const u8 copWaitPink[4]   = { 0x40, 0x30, 0x20, 0x18 };   // helicopter_waits   (ROM 0x013150)
static const u8 copWaitPurple[4] = { 0x70, 0x60, 0x40, 0x30 };   // helicopter_waits_2 (ROM 0x013154)
static u16 copWait(bool purple) {
    s16 w = (s16)(purple ? copWaitPurple[random() & 3] : copWaitPink[random() & 3]);
    w = (s16)(w - (((dificultad == DIFICULTAD_ARCADE) ? 2 : 1) << 3));
    return (u16)((w < COP_WAIT_MIN) ? COP_WAIT_MIN : w);
}

static u16 copActive(void) {
    u16 n = 0;
    for (u16 i = 0; i < COP_MAX; i++) if (cop[i].st != COP_OFF) n++;
    return n;
}

static void copBaseRelease(void) {
    for (u16 k = 0; k < 3; k++) if (copBase[k]) { SPR_releaseSprite(copBase[k]); copBase[k] = NULL; }
}

static const TileSet* copTileSet(u16 k) {
    return (k == 0) ? sk_cop_body.animations[0]->frames[0]->tileset
                    : sk_cop_rotor.animations[0]->frames[k - 1]->tileset;
}

// Si SPR_defragVRAM mudo las bases (estan ocultas: SGDK no les vuelve a subir
// los tiles), se suben de nuevo a mano y los cuerpos se apuntan ahi (el rotor
// toma copTile en cada frame).
static void copFollow(void) {
    for (u16 k = 0; k < 3; k++) {
        if (!copBase[k]) return;
        u16 idx = copBase[k]->attribut & TILE_INDEX_MASK;
        if (idx == copTile[k]) continue;
        copTile[k] = idx;
        const TileSet* ts = copTileSet(k);
        if (ts->numTile) VDP_loadTileSet(ts, idx, DMA_QUEUE);
        if (k == 0)
            for (u16 i = 0; i < COP_MAX; i++)
                if (cop[i].s[CS_BODY]) SPR_setVRAMTileIndex(cop[i].s[CS_BODY], idx);
    }
}

static bool copBaseInit(bool purple) {
    static const SpriteDefinition* const def[3] = { &sk_cop_body, &sk_cop_rotor, &sk_cop_rotor };
    u16 need = (u16)(sk_cop_body.maxNumTile + 2 * sk_cop_rotor.maxNumTile);
    if (!sprVramFits((u16)(need + sk_shadow.maxNumTile))) return FALSE;
    for (u16 k = 0; k < 3; k++) {
        copBase[k] = SPR_addSpriteEx(def[k], -200, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE),
                                     SPR_FLAG_AUTO_VRAM_ALLOC);
        if (!copBase[k]) { copBaseRelease(); return FALSE; }
        SPR_setAutoAnimation(copBase[k], FALSE);
        SPR_setVisibility(copBase[k], HIDDEN);    // oculto: no gasta SAT
        copTile[k] = copBase[k]->attribut & TILE_INDEX_MASK;
        // un sprite oculto no sube tiles: se suben a mano, una sola vez
        const TileSet* ts = copTileSet(k);
        if (ts->numTile) VDP_loadTileSet(ts, copTile[k], DMA_QUEUE);
    }
    PAL_setPalette(PAL3, purple ? sk_copter_purple.data : sk_cop_body.palette->data, DMA);
    copPurple = purple ? 1 : 0;
    return TRUE;
}

static void copRelease(u16 i) {
    for (u16 k = 0; k < CS_N; k++) if (cop[i].s[k]) { SPR_releaseSprite(cop[i].s[k]); cop[i].s[k] = NULL; }
    if (cop[i].sh) { SPR_releaseSprite(cop[i].sh); cop[i].sh = NULL; }
    cop[i].st = COP_OFF;
}

static bool copStart(bool purple) {
    // (08/12) Con 2 jugadores UN helicoptero a la vez (CPU y VRAM: cuerpo, 2 rotores, sombra y misiles de cada uno).
    if (numJugadores() >= 2 && copActive()) return FALSE;
    if (copActive() && (bool)copPurple != purple) return FALSE;   // un color a la vez (PAL3)
    if (copActive() && (u16)(fr61 - copLastSpawn) < COP_SPAWN_GAP) return FALSE;
    u16 i;
    for (i = 0; i < COP_MAX; i++) if (cop[i].st == COP_OFF) break;
    if (i >= COP_MAX) return FALSE;
    if (!copBase[0] && !copBaseInit(purple)) return FALSE;
    if (!sprVramFits(sk_shadow.maxNumTile)) return FALSE;
    for (u16 k = 0; k < CS_N; k++) {
        cop[i].s[k] = SPR_addSpriteEx(k == CS_BODY ? &sk_cop_body : &sk_cop_rotor, -200, 0,
                                      TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, copTile[k]), 0);
        if (!cop[i].s[k]) { copRelease(i); return FALSE; }
        SPR_setAutoAnimation(cop[i].s[k], FALSE);
        SPR_setVisibility(cop[i].s[k], HIDDEN);
        cop[i].want[k] = FALSE;
    }
    cop[i].sh = SPR_addSprite(&sk_shadow, -64, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    cop[i].st = COP_FLY; cop[i].x = SCREEN_W + 100; cop[i].alt = COP_ALT + 24;
    cop[i].lane = (s16)(LVL61_WALK_Y_MIN + 10 + (s16)(random() % 40));
    cop[i].dir = -1; cop[i].hp = purple ? COP_HP_PURPLE : COP_HP_PINK; cop[i].cd = 0;
    cop[i].slot = (u8)i; cop[i].fire = copWait(purple);   // (05/12) helicopter_start -> helicopter_random_wait
    cop[i].t = 0; cop[i].accX = cop[i].accY = 0; cop[i].shots = 0;
    copLastSpawn = fr61;
    return TRUE;
}

// --- Balas, llamas y bombas -------------------------------------------------
#define SHOT_MAX         6
#define SHOT_VX_Q      512      // 2 px/f hacia la tortuga
#define SHOT_VZ          2      // y baja 2 px/f
#define SHOT_HIT_DX     10
#define SHOT_HIT_DY      8
#define BOMB_VZ          3
#define BOMB_R_X        30
#define BOMB_R_Y        12
#define FLAME_MAX        6
#define FLAME_T         48
#define FLAME_HIT_DX     8
#define FLAME_HIT_DY     6
static struct { u8 on, bomb; s16 x, lane, z; s8 dir; u8 acc; Sprite* s; } shot[SHOT_MAX];
static struct { u8 on; s16 x, lane; u16 t; u8 hitMask; Sprite* s; } flame[FLAME_MAX];

// (08/12) Con 2 jugadores, como mucho 4 balas/misiles y 4 llamas a la vez (los arreglos siguen de 6).
#define SHOT_CAP_2P   4
#define FLAME_CAP_2P  4
static void flameAt(s16 x, s16 lane) {
    if (numJugadores() >= 2) {
        u16 n = 0;
        for (u16 i = 0; i < FLAME_MAX; i++) if (flame[i].on) n++;
        if (n >= FLAME_CAP_2P) return;
    }
    for (u16 i = 0; i < FLAME_MAX; i++) {
        if (flame[i].on) continue;
        if (!sprVramFits(sk_flame.maxNumTile)) return;
        flame[i].s = SPR_addSprite(&sk_flame, -32, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!flame[i].s) return;
        SPR_setAutoAnimation(flame[i].s, FALSE);
        flame[i].on = 1; flame[i].x = x; flame[i].lane = lane; flame[i].t = 0; flame[i].hitMask = 0;
        return;
    }
}

// (20/11) bomb = TRUE: MISIL del violeta (sk_missile = el misil de Traag, 80x16, punta a la izquierda, PAL2). Devuelve
// FALSE si no pudo (VRAM, tope de misiles o lugar): el que llama reintenta mas tarde.
static bool shotFire(s16 x, s16 lane, s16 z, s8 dir, bool bomb) {
    if (numJugadores() >= 2) {
        u16 n = 0;
        for (u16 i = 0; i < SHOT_MAX; i++) if (shot[i].on) n++;
        if (n >= SHOT_CAP_2P) return FALSE;
    }
    if (bomb) {
        u16 nm = 0;
        for (u16 i = 0; i < SHOT_MAX; i++) if (shot[i].on && shot[i].bomb) nm++;
        if (nm >= MIS_MAX) return FALSE;
    }
    for (u16 i = 0; i < SHOT_MAX; i++) {
        if (shot[i].on) continue;
        if (bomb) {
            if (!sprVramFits(sk_missile.maxNumTile)) return FALSE;
            shot[i].s = SPR_addSprite(&sk_missile, -64, -64, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (!shot[i].s) return FALSE;
            SPR_setAutoAnimation(shot[i].s, FALSE);
            SPR_setHFlip(shot[i].s, TRUE);          // el arte mira a la derecha: la punta a la izquierda
        } else {
            if (!sprVramFits(sk_bullet.maxNumTile)) return FALSE;
            shot[i].s = SPR_addSprite(&sk_bullet, -32, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (!shot[i].s) return FALSE;
            SPR_setHFlip(shot[i].s, dir > 0);
        }
        shot[i].on = 1; shot[i].bomb = bomb ? 1 : 0; shot[i].x = x; shot[i].lane = lane;
        shot[i].z = z; shot[i].dir = dir; shot[i].acc = 0;
        return TRUE;
    }
    return FALSE;
}

static void shotsUpdate(Player** pls, u8 nPl) {
    for (u16 i = 0; i < SHOT_MAX; i++) {
        if (!shot[i].on) continue;
        bool gone = FALSE;
        if (shot[i].bomb) {
            shot[i].z = (s16)(shot[i].z - BOMB_VZ);
            if (shot[i].z <= 0) {
                halfBoomAt(shot[i].x, (s16)(shot[i].lane + HALFBOOM_DY));   // (20/11) media explosion de Baxter
                for (u8 k = 0; k < nPl; k++) {
                    if (!playerCanBeHit(pls[k])) continue;
                    if (a16((s16)(getPlayerHurtCX(pls[k]) - shot[i].x)) > BOMB_R_X) continue;
                    if (a16((s16)(getPlayerY(pls[k]) - shot[i].lane)) > BOMB_R_Y) continue;
                    playerHitBarsKnockdown(pls[k], shot[i].x, 2);
                    sfxHit();
                }
                gone = TRUE;
            }
        } else {
            u16 t = (u16)(shot[i].acc + SHOT_VX_Q);
            shot[i].acc = (u8)(t & 0xFF);
            shot[i].x = (s16)(shot[i].x + shot[i].dir * (s16)(t >> 8));
            shot[i].z = (s16)(shot[i].z - SHOT_VZ);
            // Pega al que esta a su altura en el carril.
            for (u8 k = 0; k < nPl && !gone; k++) {
                if (!playerCanBeHitAir(pls[k])) continue;
                if (a16((s16)(getPlayerY(pls[k]) - shot[i].lane)) > SHOT_HIT_DY) continue;
                if (a16((s16)(getPlayerHurtCX(pls[k]) - shot[i].x)) > SHOT_HIT_DX) continue;
                s16 pz = getPlayerJumpZ(pls[k]);
                if (shot[i].z > pz + 48 || shot[i].z < pz - 8) continue;
                playerHitProjectile(pls[k], shot[i].x, 1);
                sfxHit();
                gone = TRUE;
            }
            if (!gone && shot[i].z <= 0) { flameAt(shot[i].x, shot[i].lane); gone = TRUE; }
        }
        if (gone || shot[i].x < -16 || shot[i].x > SCREEN_W + 16) {
            SPR_releaseSprite(shot[i].s); shot[i].s = NULL; shot[i].on = 0;
            continue;
        }
        if (shot[i].bomb) {
            // el misil cae HORIZONTAL (punta a la izquierda): su borde de abajo en el piso + z; parpadea el fuego cada 4 cuadros
            shot[i].acc++;
            if (!(shot[i].acc & 3)) SPR_setFrame(shot[i].s, (shot[i].acc >> 2) & 1);
            SPR_setPosition(shot[i].s, (s16)(shot[i].x - MIS_W / 2),
                            (s16)(shot[i].lane - shot[i].z - MIS_H - stageCamY));
        } else
            SPR_setPosition(shot[i].s, (s16)(shot[i].x - 8), (s16)(shot[i].lane - shot[i].z - 8 - stageCamY));
        SPR_setDepth(shot[i].s, (s16)(-shot[i].lane - 1));
    }
}

static void flamesUpdate(Player** pls, u8 nPl) {
    for (u16 i = 0; i < FLAME_MAX; i++) {
        if (!flame[i].on) continue;
        if (++flame[i].t >= FLAME_T) {
            SPR_releaseSprite(flame[i].s); flame[i].s = NULL; flame[i].on = 0;
            continue;
        }
        for (u8 k = 0; k < nPl; k++) {
            if (flame[i].hitMask & (1 << k)) continue;
            if (!playerCanBeHit(pls[k])) continue;
            if (a16((s16)(getPlayerY(pls[k]) - flame[i].lane)) > FLAME_HIT_DY) continue;
            if (a16((s16)(getPlayerHurtCX(pls[k]) - flame[i].x)) > FLAME_HIT_DX) continue;
            playerHitBars(pls[k], flame[i].x, 1);
            sfxHit();
            flame[i].hitMask |= (u8)(1 << k);
        }
        SPR_setFrame(flame[i].s, (flame[i].t >> 2) & 1);
        SPR_setPosition(flame[i].s, (s16)(flame[i].x - 8), (s16)(flame[i].lane - 24 - stageCamY));
        SPR_setDepth(flame[i].s, (s16)-flame[i].lane);
    }
}

// Presupuesto del SAT. SPR_update de SGDK solo controla el limite de 80
// sprites del VDP antes de cada Sprite, no antes de cada sprite de hardware:
// si un Sprite de muchos sprites de hardware arranca cerca del final escribe
// fuera de vdpSpriteCache y pisa la RAM (cuelgue). Aca se cuenta lo que piden
// los demas Sprites visibles (por su maximo, el cuadro puede cambiar en este
// mismo frame) y los helicopteros usan lo que sobra; si no entran todos se
// turnan cuadro a cuadro (parpadeo, como el arcade cuando se llena).
#define SAT_BUDGET      78
static u16 copSatOthers(void) {
    // (09/12) Ralentizaciones: antes, por CADA sprite visible de la lista se recorrian los 4 sprites de los helicopteros para ver
    // si era uno. Mismo total: se suma todo lo visible y se restan los de los helicopteros que estan visibles (release los deja en
    // NULL; un sprite de la lista que se creo y no se soltó siempre esta en la lista).
    u16 n = 0;
    for (Sprite* sp = firstSprite; sp; sp = sp->next)
        if (sp->visibility) n = (u16)(n + sp->definition->maxNumSprite);
    for (u16 i = 0; i < COP_MAX; i++)
        for (u16 k = 0; k < CS_N; k++) {
            const Sprite* c = cop[i].s[k];
            if (c && c->visibility) n = (u16)(n - c->definition->maxNumSprite);
        }
    return n;
}

static void copBudget(u8 rotor) {
    u16 used = copSatOthers();
    s16 left = (s16)(SAT_BUDGET - (s16)used);
    u16 first = (u16)(fr61 & 1);                  // a quien le toca primero
    for (u16 j = 0; j < COP_MAX; j++) {
        u16 i = (u16)((j + first) % COP_MAX);
        if (cop[i].st != COP_FLY) continue;
        u16 need = 0;
        for (u16 k = 0; k < CS_N; k++) if (cop[i].want[k]) {
            const SpriteDefinition* d = (k == CS_BODY) ? &sk_cop_body : &sk_cop_rotor;
            s8 ns = d->animations[0]->frames[k == CS_BODY ? 0 : rotor]->numSprite;
            need = (u16)(need + (ns < 0 ? 1 : ns));
        }
        bool show = (bool)((s16)need <= left);
        if (show) left = (s16)(left - (s16)need);
        for (u16 k = 0; k < CS_N; k++)
            SPR_setVisibility(cop[i].s[k], (show && cop[i].want[k]) ? VISIBLE : HIDDEN);
    }
}

static void copUpdate(Player** pls, u8 nPl) {
    u16 n = copActive();
    if (!n) { copBaseRelease(); return; }
    u8 rotor = (u8)((fr61 / COP_ROTOR_T) & 1);
    copFollow();
    for (u16 i = 0; i < COP_MAX; i++) {
        if (cop[i].st == COP_OFF) continue;
        cop[i].t++;
        // La tortuga mas cercana.
        Player* tg = NULL; s16 best = 0x7FFF;
        for (u8 k = 0; k < nPl; k++) {
            if (isPlayerGameOver(pls[k])) continue;
            s16 d = a16((s16)(getPlayerHurtCX(pls[k]) - cop[i].x));
            if (d < best) { best = d; tg = pls[k]; }
        }
        if (cop[i].st == COP_DEAD) { copRelease(i); continue; }
        // Golpes (solo saltando).
        if (cop[i].cd) cop[i].cd--;
        else for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            // (15/11) El ESPECIAL tambien les pega (pedido de un jugador): sin exigir el salto ni la caja
            // del ataque (el giro / la estirada del arma salen del cuerpo), solo la lane y el alcance en X.
            bool spec = isPlayerSpecialAttack(p);
            if (!spec && getPlayerJumpZ(p) < COP_HIT_JZ) continue;
            if (a16((s16)(getPlayerY(p) - cop[i].lane)) > COP_HIT_DY) continue;
            if (!spec && !isPlayerJumpKicking(p) && !playerAttackHitsBox(p, cop[i].x, cop[i].lane, COP_HIT_DX, 0))
                continue;
            if (a16((s16)(getPlayerHurtCX(p) - cop[i].x)) > COP_HIT_DX + 20) continue;
            // (23/10) El mismo sonido que los robots del latigo al pegarles. (29/11) Los robots del latigo
            // (robot.c) suenan baxter_hit_sfx desde el 18/11; aca seguia mouser_hit_sfx.
            XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            cop[i].cd = COP_HIT_CD;
            if (--cop[i].hp == 0) {
                // (09/11) Explota DONDE ESTA (el centro del cuerpo, en el aire); antes la
                // explosion salia en el piso. La grande si entra (arcade: kind 32).
                bigBoomAt(cop[i].x, (s16)(cop[i].lane - cop[i].alt - COP_BODY_CY));
                addPlayerScore(p, 1);
                cop[i].st = COP_DEAD;
            }
            break;
        }
        if (cop[i].st == COP_DEAD) continue;
        // (18/12) Co-op CPU: el helicoptero es un objetivo volador que SI exige carril (salta debajo y patea).
        if (cop[i].st == COP_FLY) cpuAllyTarget(cop[i].x, cop[i].lane, CPU_T_AIR | CPU_T_LANE);
        // (20/11) los VIOLETAS ya no cruzan bombardeando: hacen lo mismo que los rosas (abajo) pero sueltan misiles.
        // (09/11) Arcade: pasados los 900 frames se queda atras (1 px/f) y se va por la izquierda.
        if (cop[i].t > COP_LIFE) {
            cop[i].x = (s16)(cop[i].x - 1);
            cop[i].dir = -1;
            if (cop[i].x < COP_BOMBER_OUT_X) { copRelease(i); continue; }
        }
        // Revolotea adelante de la tortuga, cada uno en su lugar.
        else if (tg) {
            s16 px = getPlayerHurtCX(tg), py = getPlayerY(tg);
            // (09/12) Los helicopteros NUNCA se dan vuelta: miran siempre a la IZQUIERDA (hacia donde avanzan las tortugas) y
            // se quedan siempre ADELANTE de ellas (a su derecha); si la tortuga avanza, retroceden sin girar. Antes uno iba de
            // cada lado de la tortuga y se espejaba segun donde estuviera. El segundo se queda 40 px mas adelante que el primero
            // (antes quedaba del otro lado). Cada tanto pasan rasantes sobre la tortuga: ahi es cuando se los puede patear.
            bool dive = (bool)(((cop[i].t + cop[i].slot * 120) % COP_CYCLE) >= COP_CYCLE - COP_DIVE);
            s16 dist = copPurple ? (dive ? COP_PURPLE_DIVE : COP_PURPLE_SIDE) : (dive ? 28 : 100);
            if (!dive && (cop[i].slot & 1)) dist = (s16)(dist + 40);
            s16 tx = (s16)(px + dist);
            if (tx < 40) tx = 40;
            s16 txMax = (s16)(SCREEN_W - 30 - ((cop[i].slot & 1) ? 40 : 0));
            if (tx > txMax) tx = txMax;
            s16 ty = (s16)(py + 4 + cop[i].slot * 10);
            if (ty < LVL61_WALK_Y_MIN) ty = LVL61_WALK_Y_MIN;
            if (ty > LVL61_WALK_Y_MAX) ty = LVL61_WALK_Y_MAX;
            u16 t = (u16)(cop[i].accX + COP_Q);
            cop[i].accX = (u8)(t & 0xFF);
            s16 v = (s16)(t >> 8);
            if (cop[i].x < tx) cop[i].x = (s16)((tx - cop[i].x < v) ? tx : cop[i].x + v);
            else if (cop[i].x > tx) cop[i].x = (s16)((cop[i].x - tx < v) ? tx : cop[i].x - v);
            t = (u16)(cop[i].accY + COP_LANE_Q);
            cop[i].accY = (u8)(t & 0xFF);
            v = (s16)(t >> 8);
            if (cop[i].lane < ty) cop[i].lane = (s16)(cop[i].lane + v);
            else if (cop[i].lane > ty) cop[i].lane = (s16)(cop[i].lane - v);
            cop[i].dir = -1;                 // (09/12) siempre mirando a la izquierda
            // Dispara (los rosas: rafaga de 4 balas; los violetas: rafaga de 3 misiles).
            if (cop[i].fire) cop[i].fire--;
            else if (a16((s16)(px - cop[i].x)) < 220 && cop[i].x < SCREEN_W - 8) {
                if (copPurple) {
                    // (20/11) misil: cae en el carril de la tortuga, en la X del helicoptero.
                    // (05/12) arcade: rafaga de 3, uno cada 7 cuadros, sin condicion de alcance; despues, espera de la ROM.
                    if (shotFire(cop[i].x, py, (s16)(cop[i].alt + 20), cop[i].dir, TRUE)) {
                        if (++cop[i].shots >= COP_MIS_N) { cop[i].shots = 0; cop[i].fire = copWait(TRUE); }
                        else cop[i].fire = (u16)(COP_MIS_GAP - 1);
                    } else cop[i].fire = 2;      // sin lugar para otro misil: se reintenta enseguida
                } else {
                    if (cop[i].shots == 0) sfxMachinegun(12);   // (14/11) una vez por rafaga
                    shotFire((s16)(cop[i].x + cop[i].dir * COP_MUZZLE_X), cop[i].lane,
                             cop[i].alt, cop[i].dir, FALSE);
                    if (++cop[i].shots >= COP_BURST_PINK) {      // (05/12) arcade: 4 balas cada 5 cuadros (antes 3 cada 8)
                        cop[i].shots = 0;
                        cop[i].fire = copWait(FALSE);
                    } else cop[i].fire = (u16)(COP_BURST_PINK_GAP - 1);
                }
            }
        }
        // Sube y baja.
        s16 ph = (s16)(cop[i].t & 63);
        s16 tri = (s16)((ph < 32) ? ph : 64 - ph) - 16;
        s16 altT = (s16)(COP_ALT + (tri * COP_ALT_AMP) / 16);
        if (cop[i].alt > altT) cop[i].alt--; else if (cop[i].alt < altT) cop[i].alt++;
        // Dibujo: el arte mira a la derecha (el arma apunta abajo a la
        // derecha); mirando a la izquierda se espeja el cuadro entero.
        bool flip = (bool)(cop[i].dir < 0);
        s16 left = flip ? (s16)(cop[i].x - (COP_FRAME_W - 1 - COP_ANCHOR)) : (s16)(cop[i].x - COP_ANCHOR);
        s16 top  = (s16)(cop[i].lane - cop[i].alt - COP_MUZZLE_Y - stageCamY);
        // (09/12) Golpeado: el sprite TIEMBLA (como un foot soldier, enemyShakeX: +-2 px alternando, y +-1 en los ultimos
        // cuadros) durante los primeros ENEMY_SHAKE_TICKS cuadros de la invulnerabilidad; antes parpadeaba (se ocultaba).
        s16 shakeDx = 0;
        {
            s16 shk = (s16)((s16)cop[i].cd - (COP_HIT_CD - ENEMY_SHAKE_TICKS));
            if (shk > 0) {
                s16 amp = (shk > ENEMY_SHAKE_SOFT_TICKS) ? ENEMY_SHAKE_AMP : 1;
                shakeDx = (shk & 1) ? amp : (s16)-amp;
            }
        }
        for (u16 k = 0; k < CS_N; k++) {
            Sprite* s = cop[i].s[k];
            s16 ox = (k == CS_BODY) ? COP_BODY_X : COP_ROTOR_X;
            s16 ow = (k == CS_BODY) ? COP_BODY_W : COP_ROTOR_W;
            s16 sx = (s16)(left + (flip ? COP_FRAME_W - ox - ow : ox) + shakeDx);
            s16 sy = (s16)(top + ((k == CS_BODY) ? COP_BODY_Y : COP_ROTOR_Y));
            SPR_setHFlip(s, flip);
            if (k == CS_ROTOR) {                    // gira: otro frame y sus tiles
                SPR_setFrame(s, rotor);
                SPR_setVRAMTileIndex(s, copTile[1 + rotor]);
            }
            SPR_setPosition(s, sx, sy);
            // fuera de pantalla no gasta entradas del SAT
            bool off = (bool)(sx >= SCREEN_W || sx + ow <= 0 || sy >= 224);
            cop[i].want[k] = (bool)!off;                // copBudget decide
            SPR_setDepth(s, (s16)(-cop[i].lane - 40));
        }
        if (cop[i].sh) {
            SPR_setPosition(cop[i].sh, (s16)(cop[i].x - 24), (s16)(cop[i].lane - 12 - stageCamY));
            SPR_setHFlip(cop[i].sh, flip);
            SPR_setDepth(cop[i].sh, SPR_MAX_DEPTH);
        }
    }
}

// ===========================================================================
// (09/11) FINAL: LA CAMIONETA recoge a las tortugas (arcade, area 6: turtle_exit_skateboard_gather /
// _board y exit_skateboard_van_door / _van_drives). La ruta sigue corriendo; la camioneta (objeto 40)
// y su puerta (41) entran por la izquierda y frenan junto a las tortugas, que se acomodan y saltan
// adentro; la puerta se cierra y la camioneta acelera y se va por la derecha (en el arcade "dobla en
// la curva" del ultimo tramo de ruta y la pantalla se limpia); sigue SCENE_CUT_VAN (el choque).
// Sprites (tools/gen_skate_van.py): el cuerpo en 3 tiras de 72x136 (sk_van_b0/b1/b2, un cuadro cada una; (10/12) la camioneta
// esta AL 90 %: 216x129 en total, antes 240x144) y el
// panel de la puerta (sk_van_door), en PAL3 (ya no hay helicopteros). Se crean de a uno (la DMA) y se
// muestran solo si entran en el SAT (vanBudget). Sin VRAM, se saltea.
// (10/12) La puerta ya NO es un sprite aparte: sk_van_b0 y sk_van_b1 traen 4 cuadros (puerta cerrada .. abierta, vanDoor = 0..3) y se
// cambia el cuadro con SPR_setFrame. Asi no hay un sprite de 8 tiles encima del cuerpo (limite de 40 tiles de sprite por linea).
// (10/12) Las tortugas bajan al borde de abajo ANTES de que entre la camioneta (VAN_PARK_Y) y despues suben de a una hasta la puerta.
// ===========================================================================
// (10/12) AL 90 %: todas las medidas del dibujo (las que se miden desde el borde de la camioneta) pasan a 0,9 de lo que eran, y VAN_TOP
// sube de 32 a 46 para que las RUEDAS queden donde estaban (el dibujo era de 144 de alto con las ruedas en la fila 142; ahora 129 con
// las ruedas en la 128: 32 + 142 = 46 + 128).
#define VAN_TOP           46       // y del borde de arriba del dibujo
#define VAN_PARK_X        40
#define VAN_STRIP_W       72       // (antes 80)
#define VAN_PARK_Y       204       // (10/12) donde esperan las tortugas (borde de abajo de la ruta, LVL61_WALK_Y_MAX = 206) hasta que les toca subir
#define VAN_CLEAR_MAX    150       // tope (cuadros) para que bajen antes de que entre la camioneta
#define VAN_DOOR_CX       90       // centro del hueco de la puerta (antes 100)
#define VAN_DOOR_FEET    154       // pies al caer adentro (VAN_TOP + 108; antes 152 = 32 + 120)
#define VAN_WAIT_Y       172       // donde esperan frente a la puerta
#define VAN_DEPTH       (-140)     // detras de las que esperan
#define VAN_KNOT_F         6
#define VAN_ARRIVE_T      10
#define VAN_DOOR_STEP_F    5
#define VAN_JUMP_F        18
#define VAN_JUMP_PEAK     18
#define VAN_JUMP_GAP      14
#define VAN_BOARD_MAX    600
#define VAN_INSIDE_T      12
#define VAN_CLOSED_T      24
#define VAN_HOLD_T        21       // (15/12) 40 -> 21: el ultimo cuadro (el que queda fijo antes del fundido) es el pedido por Gustavo; (20/11) el choque: se queda un momento (suena el ascensor) y sigue la cutscene; (09/11) antes 4
#define VAN_FRONT_X      216       // el frente de la camioneta, desde su x (3 tiras de 72; antes 240)
#define VAN_CURVE_HIT_X  315       // donde la baranda de la curva empieza a doblar, desde su primera columna
#define VAN_LEAVE_MAX    420       // tope de tiempo si la curva no llega
#define VAN_SETTLE_MAX   120
#define VAN_VRAM_T       240       // (22/11) 120 -> 240: da lugar a varias desfragmentaciones (cada 30 cuadros) antes de rendirse
static const s16 vanEnterX[] = { -248, -188, -128, -86, -48, -18, 6, 24, 34, 40 };
#define VAN_KNOTS ((u16)(sizeof(vanEnterX) / sizeof(vanEnterX[0])))
enum { VS_OFF = 0, VS_MAKE, VS_SETTLE, VS_ENTER, VS_OPEN, VS_BOARD, VS_CLOSE, VS_LEAVE, VS_HOLD, VS_DONE };
// PS_READY: parada abajo esperando; PS_WALK: sube hasta la puerta; PS_AT: frente a la puerta; PS_JUMP: salta adentro.
enum { PS_WALK = 0, PS_READY, PS_JUMP, PS_GONE, PS_AT };
static u8      vanSt, vanDoor, vanDoorShown, vanDoor1, vanNext;
static bool    vanClearDone;       // (10/12) ya bajaron todas
static u16     vanClearT;
static u16     vanT, vanJumpT;
static s16     vanX;
static Sprite* vanSpr[3];          // 3 tiras (la puerta son cuadros de las tiras 0 y 1)
static u8      vanPs[MAX_PLAYERS];
// (20/11) Voz + globo "Hang on, guys!" cuando suben las tortugas; y la musica: al aparecer la camioneta el tema del nivel
// se apaga con un fade corto y arranca el de stage clear (como en el arcade).
#define VAN_BUB_DX        141      // del borde izquierdo de la camioneta al del globo (la punta cae sobre el parabrisas; antes 157)
#define VAN_BUB_WY        (VAN_TOP - 3)   // y de mundo del globo (antes VAN_TOP = 32: el parabrisas esta mas arriba en el dibujo chico)
#define VAN_BUB_TAIL        6      // cuadros que sigue el globo despues de la voz
#define VAN_MUS_FADE_F     30      // fade del tema del nivel
#define VAN_VOL_CLEAR      80      // volumen del tema de stage clear (el de stage_level.c)
static Sprite* vanBub;
static u16     vanBubT;
static bool    vanHang;            // la voz ya sono
static u8      vanMus;             // 0 nada, 1 apagando el tema del nivel, 2 sonando el de stage clear
static u16     vanMusT;

static void vanRelease(void) {
    for (u16 k = 0; k < 3; k++) if (vanSpr[k]) { SPR_releaseSprite(vanSpr[k]); vanSpr[k] = NULL; }
    if (vanBub) { SPR_releaseSprite(vanBub); vanBub = NULL; }
}

// "Hang on, guys!": la voz (canal de las voces) y el globo, cuando salta la primera tortuga.
static void vanHangStart(void) {
    if (vanHang) return;
    vanHang = TRUE;
    vanBubT = 0;
    XGM2_playPCMEx(hang_on_guys_vo, sizeof(hang_on_guys_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
    if (!vanBub && SPR_getLargestFreeVRAMBlock() >= LRES(hang_on_guys_bubble)->maxNumTile) {
        vanBub = SPR_addSprite(LRES(hang_on_guys_bubble), (s16)(vanX + VAN_BUB_DX), 0, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (vanBub) SPR_setDepth(vanBub, SPR_MIN_DEPTH);
    }
}

// (20/11) El stage clear suena UNA sola vez, desde el choque con el final de la carretera, y sigue (si dura
// mas) por la cutscene (cutImage con keepMusic). Sin loop: despues puede quedar un tramo sin musica.
static void vanClearJingle(void) {
    XGM2_stop();                               // por si el fade no llego a cortar el tema del nivel
    XGM2_setLoopNumber(0);                     // el driver latchea el loop al hacer play (ver stage_level.c)
    playMusicVol(music_scene_clear, VAN_VOL_CLEAR);
}

// Globo (dura lo que la voz) y fade del tema del nivel al entrar la camioneta.
static void vanExtrasUpdate(void) {
    if (vanBub) {
        const u16 voF = (u16)(((u32) sizeof(hang_on_guys_vo) * (IS_PAL_SYSTEM ? 50 : 60)) / 6650);
        if (++vanBubT >= (u16)(voF + VAN_BUB_TAIL)) { SPR_releaseSprite(vanBub); vanBub = NULL; }
        else SPR_setPosition(vanBub, (s16)(vanX + VAN_BUB_DX), (s16)(VAN_BUB_WY - stageCamY));
    }
    // (20/11) El fade de SGDK termina con su propio XGM2_stop() dentro del VBlank. Se espera a que termine
    // (con tope por las dudas) y se deja el XGM2_stop() propio: de ahi hasta el choque no suena musica.
    // El stage clear arranca en el choque (vanClearJingle).
    if (vanMus == 1 && ++vanMusT >= VAN_MUS_FADE_F + 2 && (!XGM2_isProcessingFade() || vanMusT >= VAN_MUS_FADE_F + 90)) {
        XGM2_stop();
        vanMus = 2;
    }
}

// Se muestra lo que entra en el SAT (los demas Sprites por su maximo, como copBudget).
static void vanBudget(void) {
    u16 used = 0;
    for (Sprite* sp = firstSprite; sp; sp = sp->next) {
        if (!sp->visibility) continue;
        bool mine = FALSE;
        for (u16 k = 0; k < 3; k++) if (vanSpr[k] == sp) mine = TRUE;
        if (!mine) used = (u16)(used + sp->definition->maxNumSprite);
    }
    s16 left = (s16)(SAT_BUDGET - (s16)used);
    for (u16 k = 0; k < 3; k++) {
        Sprite* s = vanSpr[k];
        if (!s) continue;
        s16 sx = (s16)(vanX + k * VAN_STRIP_W);
        bool want = (bool)(sx < SCREEN_W && sx + VAN_STRIP_W > 0);
        s16 need = (s16)s->definition->maxNumSprite;
        bool show = want && need <= left;
        if (show) left = (s16)(left - need);
        SPR_setVisibility(s, show ? VISIBLE : HIDDEN);
    }
}

static void vanPlace(void) {
    for (u16 k = 0; k < 3; k++)
        if (vanSpr[k]) SPR_setPosition(vanSpr[k], (s16)(vanX + k * VAN_STRIP_W), (s16)(VAN_TOP - stageCamY));
    // (10/12) la puerta: cuadro 0 (cerrada) .. 3 (abierta) de las tiras 0 y 1. Cada tira cambia en un cuadro distinto (cada cambio sube ~135
    // tiles, y en la version lite se descomprimen con APLIB): una por cuadro.
    if (vanSpr[0] && vanDoor != vanDoorShown) { vanDoorShown = vanDoor; SPR_setFrame(vanSpr[0], vanDoor); }
    else if (vanSpr[1] && vanDoor1 != vanDoorShown) { vanDoor1 = vanDoorShown; SPR_setFrame(vanSpr[1], vanDoor1); }
    vanBudget();
}

static void vanStand(Player** pls, u8 nPl) {
    for (u8 k = 0; k < nPl; k++) if (vanPs[k] != PS_GONE) playerCutsceneStand(pls[k]);
}

static bool vanBoardStep(Player** pls, u8 nPl, bool jumps) {
    s16 doorX = (s16)(VAN_PARK_X + VAN_DOOR_CX);
    bool allGone = TRUE;
    vanJumpT++;
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        switch (vanPs[k]) {
        case PS_WALK:                                   // (10/12) sube desde abajo hasta la puerta (una por vez)
            if (playerCutsceneWalkTo(p, (s16)(doorX - PLAYER_SPRITE_W / 2), VAN_WAIT_Y)) vanPs[k] = PS_AT;
            break;
        case PS_READY: case PS_AT: playerCutsceneStand(p); break;
        case PS_JUMP:
            if (playerExitJumpStep(p)) {
                if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
                vanPs[k] = PS_GONE; vanIn[k] = TRUE;
            }
            break;
        default: break;
        }
        if (vanPs[k] != PS_GONE) allGone = FALSE;
    }
    if (jumps && vanNext < nPl) {
        u8 k = vanNext;
        bool busy = FALSE, upBusy = FALSE;
        for (u8 j = 0; j < nPl; j++) { if (vanPs[j] == PS_JUMP) busy = TRUE; if (vanPs[j] == PS_WALK || vanPs[j] == PS_AT) upBusy = TRUE; }
        if (vanPs[k] == PS_GONE) vanNext++;
        else if (vanPs[k] == PS_READY) { if (!upBusy) vanPs[k] = PS_WALK; }          // le toca subir
        else if (vanPs[k] == PS_AT && !busy && vanJumpT >= VAN_JUMP_GAP) {
            s16 tx = (s16)(doorX + (k * 2 - (nPl - 1)) * 6 - PLAYER_SPRITE_W / 2);
            playerExitJumpStart(pls[k], tx, VAN_DOOR_FEET, VAN_JUMP_F, VAN_JUMP_PEAK);
            vanHangStart();                      // (20/11) "Hang on, guys!"
            vanPs[k] = PS_JUMP; vanNext++; vanJumpT = 0;
        }
    }
    return allGone;
}

#if TMNT_TESTER
// (08/12) DEPURACION (builds TMNT_TESTER = 1): mientras la camioneta espera VRAM, escribe en el hueco entre los dos HUD (columnas
// 14-25, filas 2-4, debajo del medidor de CPU de cpu_meter.c) tres renglones de <= 12 caracteres:
//     "VAN K3 P2"      K = que sprite de la camioneta (0-2 tiras, 3 puerta), P = jugadores
//     "N072 L0070"     N = tiles que pide, L = el bloque libre mas grande de la VRAM de sprites
//     "F0070"          F = el total libre
// Con eso se ve si falta VRAM (F < N) o si esta fragmentada (F >= N pero L < N). Se borra al crearse la camioneta.
// Con TMNT_TESTER = 0 desaparece.
static bool vanDbgOn;
static void vanDbgClear(void) {
    if (!vanDbgOn) return;
    vanDbgOn = FALSE;
    VDP_clearTextArea(14, 2, 12, 3);
}
static void vanDbgVram(u16 k, u16 need, u8 nPl) {
    if (vanT & 7) return;
    char b[16], n[8];
    u16 i;
    vanDbgOn = TRUE;
    VDP_clearTextArea(14, 2, 12, 3);
    i = 0;
    b[i++] = 'V'; b[i++] = 'A'; b[i++] = 'N'; b[i++] = ' ';
    b[i++] = 'K'; b[i++] = (char)('0' + (k & 7));
    b[i++] = ' '; b[i++] = 'P'; b[i++] = (char)('0' + (nPl & 7));
    b[i] = 0; VDP_drawText(b, CPU_METER_COL, 2);
    i = 0;
    b[i++] = 'N'; uintToStr(need, n, 3);                                           for (u16 q = 0; n[q]; q++) b[i++] = n[q];
    b[i++] = ' '; b[i++] = 'L'; uintToStr(SPR_getLargestFreeVRAMBlock(), n, 4);    for (u16 q = 0; n[q]; q++) b[i++] = n[q];
    b[i] = 0; VDP_drawText(b, CPU_METER_COL - 1, 3);
    i = 0;
    b[i++] = 'F'; uintToStr(SPR_getFreeVRAM(), n, 4);                              for (u16 q = 0; n[q]; q++) b[i++] = n[q];
    b[i] = 0; VDP_drawText(b, CPU_METER_COL + 1, 4);
}
#endif

static void bossInit61(void) {
    vanSt = VS_OFF; vanT = 0; vanDoor = 0; vanDoorShown = 0; vanDoor1 = 0; vanX = vanEnterX[0];
    vanClearDone = FALSE; vanClearT = 0;
    for (u16 k = 0; k < 3; k++) vanSpr[k] = NULL;
    vanBub = NULL; vanBubT = 0; vanHang = FALSE; vanMus = 0; vanMusT = 0;     // (20/11)
    for (u8 k = 0; k < MAX_PLAYERS; k++) { vanIn[k] = FALSE; vanPs[k] = PS_GONE; }
}

// (22/11) La camioneta necesitaba ~590 tiles (3 tiras de 172 + la puerta de 72; (10/12) al 90 %: ver tools/gen_skate_van.py) y con 2 jugadores el margen de la VRAM
// de sprites casi no existe (la segunda tortuga son otros 64): sin lugar, VS_MAKE la saltea y no aparece. Antes de
// crearla se libera lo que ya no se usa (las tablas de los foots: no queda ningun soldier en el final, 24 tiles de la
// base + las copias) y se desfragmenta UNA vez la VRAM para que haya bloques contiguos de 172 (sprVramFits solo
// desfragmenta cada 30 cuadros y solo despues de fallar). Las bases de las tablas de las tortugas se vuelven a subir
// solas (staticHeal ve el cambio en sprDefragCount).
static void vanMakeRoom(void) {
    boardFootsOff = TRUE;
    for (u16 i = 0; i < MAX_ENEMIES; i++) if (boardEn[i]) { SPR_releaseSprite(boardEn[i]); boardEn[i] = NULL; }
    if (boardBaseF) { SPR_releaseSprite(boardBaseF); boardBaseF = NULL; }
    SPR_defragVRAM();
    sprDefragCount++;
    hudHealSoon();
}

static void bossStart61(s16 camX, s16 levelW) {
    (void)camX; (void)levelW;
    // (20/11) lo que quede en el aire (misil, bala, llama) se retira antes de la camioneta.
    for (u16 i = 0; i < SHOT_MAX; i++) if (shot[i].s) { SPR_releaseSprite(shot[i].s); shot[i].s = NULL; shot[i].on = 0; }
    for (u16 i = 0; i < FLAME_MAX; i++) if (flame[i].s) { SPR_releaseSprite(flame[i].s); flame[i].s = NULL; flame[i].on = 0; }
    vanMakeRoom();                                  // (22/11)
    vanSt = VS_MAKE; vanT = 0;
}

static bool bossUpdate61(Player** pls, u8 nPl, s16 camX) {
    (void)camX;
    if (nPl > MAX_PLAYERS) nPl = MAX_PLAYERS;
    switch (vanSt) {
    case VS_MAKE: {
        // Un Sprite por frame (la carga de sus tiles), fuera de pantalla.
        u16 k = 0;
        while (k < 3 && vanSpr[k]) k++;
        if (k >= 3) {
#if TMNT_TESTER
            vanDbgClear();
#endif
            for (u8 j = 0; j < nPl; j++)
                vanPs[j] = (isPlayerGameOver(pls[j]) || !pls[j]->sprite) ? PS_GONE : PS_READY;
            vanSt = VS_SETTLE; vanT = 0;
            break;
        }
        // (08/12) Cada tira es su propia definicion de UN cuadro: la VRAM se reserva por el maximo de la definicion, y con
        // 3 x sk_van_body (172 cada una) faltaban 2 tiles para la puerta con 2 jugadores.
        static const SpriteDefinition* const vanDef[3] = { &sk_van_b0, &sk_van_b1, &sk_van_b2 };
        const SpriteDefinition* d = vanDef[k];
        if (!sprVramFits(d->maxNumTile)) {
#if TMNT_TESTER
            vanDbgVram(k, d->maxNumTile, nPl);
#endif
            if (++vanT >= VAN_VRAM_T) { vanRelease(); vanSt = VS_DONE; }   // sin lugar: sin camioneta
            break;
        }
        if (k == 0) PAL_setPalette(PAL3, sk_van_b0.palette->data, DMA);
        vanSpr[k] = SPR_addSprite(d, -256, -256, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!vanSpr[k]) break;
        SPR_setAutoAnimation(vanSpr[k], FALSE);
        SPR_setDepth(vanSpr[k], VAN_DEPTH);
        SPR_setFrame(vanSpr[k], 0);
        vanX = vanEnterX[0];
        break;
    }
    case VS_SETTLE: {
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !p->sprite) continue;
            if (!((p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p))) all = FALSE;
        }
        if (!all && ++vanT < VAN_SETTLE_MAX) break;
        for (u8 k = 0; k < nPl; k++) { pls[k]->state = STATE_IDLE; pls[k]->jumpZ = 0; pls[k]->jumpZq = 0; }
        stageScriptMask = 0x0F;
        vanSt = VS_ENTER; vanT = 0;
        break;
    }
    case VS_ENTER: {
        if (!vanClearDone) {
            // (10/12) Antes de que entre la camioneta: las tortugas bajan solas (derecho hacia abajo) hasta VAN_PARK_Y, para no quedar en las
            // mismas lineas de pantalla que la camioneta (limite de sprites por linea). Despues suben de a una (vanBoardStep).
            bool ok = TRUE;
            for (u8 k = 0; k < nPl; k++) {
                if (vanPs[k] == PS_GONE) continue;
                Player* p = pls[k];
                if (p->y < VAN_PARK_Y) { if (!playerCutsceneWalkTo(p, p->x, VAN_PARK_Y)) ok = FALSE; }
                else playerCutsceneStand(p);
            }
            if (ok || ++vanClearT >= VAN_CLEAR_MAX) {
                vanClearDone = TRUE;
                // (20/11) al entrar suena el mismo auto que pasa por la autopista (car_highway_sfx) y el tema del nivel se apaga
                XGM2_playPCMEx(car_highway_sfx, sizeof(car_highway_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
                XGM2_fadeOutAndStop(VAN_MUS_FADE_F);
                vanMus = 1; vanMusT = 0;
            }
            break;
        }
        // Mientras entra y frena, las tortugas ya se van acomodando frente a la puerta.
        vanBoardStep(pls, nPl, FALSE);
        u16 seg = (u16)(vanT / VAN_KNOT_F), f = (u16)(vanT % VAN_KNOT_F);
        if (seg >= VAN_KNOTS - 1) { vanX = VAN_PARK_X; vanSt = VS_OPEN; vanT = 0; }
        else {
            s16 a = vanEnterX[seg], b = vanEnterX[seg + 1];
            vanX = (s16)(a + (s16)(((s16)(b - a) * (s16)f) / VAN_KNOT_F));
            vanT++;
        }
        break;
    }
    case VS_OPEN:
        vanBoardStep(pls, nPl, FALSE);
        vanT++;
        if (vanT == VAN_ARRIVE_T) {
            vanDoor = 1;
            XGM2_playPCMEx(capsule_door_sfx, sizeof(capsule_door_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
        }
        else if (vanT == VAN_ARRIVE_T + VAN_DOOR_STEP_F)     vanDoor = 2;
        else if (vanT == VAN_ARRIVE_T + 2 * VAN_DOOR_STEP_F) vanDoor = 3;
        else if (vanT >= VAN_ARRIVE_T + 3 * VAN_DOOR_STEP_F) {
            vanSt = VS_BOARD; vanT = 0; vanJumpT = VAN_JUMP_GAP; vanNext = 0;
            while (vanNext < nPl && vanPs[vanNext] == PS_GONE) vanNext++;
        }
        break;
    case VS_BOARD: {
        vanT++;
        bool all = vanBoardStep(pls, nPl, TRUE);
        if (!all && vanT >= VAN_BOARD_MAX) {          // alguna no llego: se la lleva igual
            for (u8 k = 0; k < nPl; k++) {
                if (vanPs[k] != PS_GONE && pls[k]->sprite) SPR_setVisibility(pls[k]->sprite, HIDDEN);
                vanPs[k] = PS_GONE; vanIn[k] = TRUE;
            }
            all = TRUE;
        }
        if (all) { vanSt = VS_CLOSE; vanT = 0; }
        break;
    }
    case VS_CLOSE:
        // (09/11) Como en el arcade: con las tortugas adentro la ruta sigue hasta la CURVA del final
        // (se empalma apenas la columna que entra esta en su fase; se reintenta cada frame).
        sbgCurveArm(LVL61_CURVE_PHASE, LVL61_CURVE_PERIOD);
        vanT++;
        if (vanT == VAN_INSIDE_T) {
            vanDoor = 2;
            XGM2_playPCMEx(capsule_door_sfx, sizeof(capsule_door_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
        }
        else if (vanT == VAN_INSIDE_T + VAN_DOOR_STEP_F)     vanDoor = 1;
        else if (vanT == VAN_INSIDE_T + 2 * VAN_DOOR_STEP_F) vanDoor = 0;
        else if (vanT >= VAN_INSIDE_T + 2 * VAN_DOOR_STEP_F + VAN_CLOSED_T) {
            vanSt = VS_LEAVE; vanT = 0;
            XGM2_playPCMEx(car_sfx, sizeof(car_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
        }
        break;
    case VS_LEAVE: {
        // (09/11) La camioneta sigue en su lugar (corre la ruta) hasta que la baranda de la curva la
        // toca: ahi salta a la cutscene del choque. Si la curva no se empalma, tope de tiempo.
        sbgCurveArm(LVL61_CURVE_PHASE, LVL61_CURVE_PERIOD);
        vanT++;
        s16 cx;
        if ((sbgCurveScreenX(&cx) && (s16)(cx + VAN_CURVE_HIT_X) <= (s16)(vanX + VAN_FRONT_X)) || vanT >= VAN_LEAVE_MAX)
            {
                vanSt = VS_HOLD; vanT = 0;
                // (20/11) el impacto con el final de la carretera: un momento del sfx del ascensor
                XGM2_playPCMEx(elevator_tecnodrome_sfx, sizeof(elevator_tecnodrome_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                vanClearJingle();
            }
        break;
    }
    case VS_HOLD:
        if (++vanT >= VAN_HOLD_T) { vanSt = VS_DONE; XGM2_stopPCM(SOUND_PCM_CH3); }   // (20/11) se corta el ascensor
        break;
    default:
        break;
    }
    vanExtrasUpdate();                                    // (20/11) globo + tema de stage clear
    if (vanSt >= VS_ENTER && vanSt <= VS_LEAVE) vanPlace();
    else if (vanSt == VS_SETTLE) vanStand(pls, nPl);
    return (bool)(vanSt == VS_DONE);
}

static void bossRelease61(void) { vanRelease(); }

// ===========================================================================
// Ganchos del nivel
// ===========================================================================
#define SP_WAIT          (STAGE_SPECIAL + 0)
#define SP_COP_PINK      (STAGE_SPECIAL + 1)
#define SP_COP_PURPLE    (STAGE_SPECIAL + 2)

static u16 shotsActive(void) {
    u16 n = 0;
    for (u16 i = 0; i < SHOT_MAX; i++) if (shot[i].on) n++;
    for (u16 i = 0; i < FLAME_MAX; i++) if (flame[i].on) n++;
    return n;
}

static bool lvl61Special(u8 type, s8 side, s16 x, s16 camX) {
    (void)side; (void)x; (void)camX;
    switch (type) {
    case SP_WAIT:       return (bool)(stageAliveEnemies() == 0 && copActive() == 0 && shotsActive() == 0);
    case SP_COP_PINK:   return copStart(FALSE);
    case SP_COP_PURPLE: return copStart(TRUE);
    default:            return TRUE;
    }
}

static u16 lvl61SpecialAlive(void) { return copActive(); }

// (05/12) Tope de enemigos a la vez del ARCADE: enemy_limits[stage * 8 + difficulty] (ROM 0x02F67C, fila del area 6) con
// difficulty = difficulty_setting + jugadores (+ tiempo sin caer, no se usa). Aca el nivel de dificultad (diffTier = jugadores - 1
// + ARCADE) equivale a difficulty - 2 (NORMAL = setting 1: supuesto). Solo BAJA el tope de maxAlive1P/2P (VRAM). Ver waveAliveCap.
static const u8 arcadeLimit61[8] = { 2, 2, 2, 3, 3, 4, 4, 4 };
static u16 lvl61WaveAliveCap(s16 waveIdx) {
    (void)waveIdx;
    u8 d = (u8)(diffTier + 2);
    if (d > 7) d = 7;
    // (08/12) 2 jugadores con un helicoptero en el aire: 2 vivos en total (el helicoptero cuenta como uno, ver stage_level.c)
    if (numJugadores() >= 2 && copActive() && arcadeLimit61[d] > 2) return 2;
    return arcadeLimit61[d];
}

// (09/11) Tope de avance (StageLevel.forceEndX): se retira lo que quede del nivel.
// (20/11) Cada soldier que se retira a la vista explota (chica: son varios a la vez).
static void lvl61EnemyBoom(s16 cx, s16 feetY) { boomAt(cx, feetY); }

static void lvl61Dismiss(void) {
    for (u16 i = 0; i < COP_MAX; i++) if (cop[i].st != COP_OFF || cop[i].s[0]) {
        // (20/11) los helicopteros tambien explotan al retirarse (si estan a la vista)
        if (cop[i].st != COP_OFF && cop[i].st != COP_DEAD && cop[i].s[0] && cop[i].x > -24 && cop[i].x < 344) {
            copRelease(i);
            boomAt(cop[i].x, (s16)(cop[i].lane - cop[i].alt - COP_BODY_CY + 24));
        } else copRelease(i);
    }
    copBaseRelease();
    for (u16 i = 0; i < SHOT_MAX; i++) if (shot[i].s) { SPR_releaseSprite(shot[i].s); shot[i].s = NULL; shot[i].on = 0; }
    for (u16 i = 0; i < FLAME_MAX; i++) if (flame[i].s) { SPR_releaseSprite(flame[i].s); flame[i].s = NULL; flame[i].on = 0; }
}

static void lvl61Init(void) {
    fr61 = 0;
    for (u16 i = 0; i < COP_MAX; i++) { cop[i].st = COP_OFF; for (u16 k = 0; k < CS_N; k++) cop[i].s[k] = NULL; cop[i].sh = NULL; }
    for (u16 k = 0; k < 3; k++) copBase[k] = NULL;
    copPurple = 0; copLastSpawn = 0;
    for (u16 i = 0; i < SHOT_MAX; i++) { shot[i].on = 0; shot[i].s = NULL; }
    for (u16 i = 0; i < FLAME_MAX; i++) { flame[i].on = 0; flame[i].s = NULL; }
    for (u16 i = 0; i < BOOM_MAX; i++) boom[i].s = NULL;
    for (u16 q = 0; q < 4; q++) bigBoom.s[q] = NULL;     // (09/11)
    for (u16 k = 0; k < MAX_PLAYERS; k++) boardPl[k] = NULL;
    for (u16 i = 0; i < MAX_ENEMIES; i++) boardEn[i] = NULL;
    boardFootsOff = FALSE;
    diffCooldownFlat(numJugadores() >= 2);   // (08/12) 2P: los enemigos atacan al ritmo de 1P (CPU)
    sbgSetWrapCols(LVL61_ROAD_COLS);     // (09/11) la curva no entra en la vuelta
    // Las bases de las tablas: viven todo el nivel.
    healSeen = sprDefragCount; healT = 0;               // (09/11)
    boardFlameF = 0; boardFlameT = 0;
    for (u16 k = 0; k < MAX_PLAYERS; k++) { boardBaseP[k] = NULL; boardAnimP[k] = 0; }   // (19/12) las crea boardsUpdate
    boardBaseF = boardBase(&sk_board_foot, 0, &boardTileF);
}

static void lvl61Release(void) {
    diffCooldownFlat(FALSE);                             // (08/12)
    for (u16 i = 0; i < COP_MAX; i++) if (cop[i].st != COP_OFF || cop[i].s[0]) copRelease(i);
    copBaseRelease();
    for (u16 i = 0; i < SHOT_MAX; i++) if (shot[i].s) { SPR_releaseSprite(shot[i].s); shot[i].s = NULL; shot[i].on = 0; }
    for (u16 i = 0; i < FLAME_MAX; i++) if (flame[i].s) { SPR_releaseSprite(flame[i].s); flame[i].s = NULL; flame[i].on = 0; }
    for (u16 i = 0; i < BOOM_MAX; i++) if (boom[i].s) { SPR_releaseSprite(boom[i].s); boom[i].s = NULL; }
    bigBoomRelease();                                    // (09/11)
    for (u16 k = 0; k < MAX_PLAYERS; k++) if (boardPl[k]) { SPR_releaseSprite(boardPl[k]); boardPl[k] = NULL; }
    for (u16 i = 0; i < MAX_ENEMIES; i++) if (boardEn[i]) { SPR_releaseSprite(boardEn[i]); boardEn[i] = NULL; }
    for (u16 k = 0; k < MAX_PLAYERS; k++) if (boardBaseP[k]) { SPR_releaseSprite(boardBaseP[k]); boardBaseP[k] = NULL; }
    if (boardBaseF) { SPR_releaseSprite(boardBaseF); boardBaseF = NULL; }
}

static void lvl61Update(Player** pls, u8 nPl, s16 camX) {
    (void)camX;
    fr61++;
    copUpdate(pls, nPl);
    shotsUpdate(pls, nPl);
    flamesUpdate(pls, nPl);
    boomUpdate();
    bigBoomUpdate();                     // (09/11)
    boardsUpdate(pls, nPl);
    if (copActive()) copBudget((u8)((fr61 / COP_ROTOR_T) & 1));
}

// ===========================================================================
// OLEADAS (09/11): de la ROM del arcade (area 6: res/images/rip_arcade/spawns/area_6.json,
// tools/rip_arcade_spawns.py; 223 registros, todos de dificultad 1). El "x" de cada registro es el
// avance de la ruta (en el arcade a 6 px/f); aca el avance va a 5 px/f: trigX = (x - 352) * 5 / 6.
// Kinds: 43 el helicoptero (parametro bit 0 = el de los misiles, el VIOLETA; bit 7 mira a la
// derecha), 69 el soldier en patineta-cohete (parametro 0 = fusil, 1 = abanico, 2 = cuchillo).
//   x  480-5888   23 helicopteros rosas       x 6144-7938  24 cuchillos (de a 3)
//   x 8192-12032  16 helicopteros rosas       x12288-16256 abanicos y fusiles (de a 3, alternados)
//   x16384-20224  16 helicopteros violetas    x20480-24320 16 cuchillos (de a uno)
//   x24576-28418  fusiles y abanicos (de a 3) x28672-32513 16 pares violeta + rosa
// RENDIMIENTO (pedido de Gustavo): los helicopteros van SOLOS (SP_WAIT antes y despues de cada
// tramo de soldiers, que ademas comparten PAL3 con los cuchillos) y las cantidades van recortadas
// (en el arcade los helicopteros se suceden sin parar: aca de a 2, y cada rosa se va a los 900
// frames como en el arcade). (20/11) Pedido de Gustavo: ~1/3 menos de soldiers por tramo (el arcade trae de a 3+3).
// Antes (12/10): las paradas del video, con blancos de espada y martillos.
// ===========================================================================
#define K   ENEMY_TYPE_FOOT_SOLDIER_KNIFE
#define G   ENEMY_TYPE_FOOT_SOLDIER_GUN
#define F   ENEMY_TYPE_FOOT_SOLDIER_FAN
#define WT  SP_WAIT
#define CP  SP_COP_PINK
#define CV  SP_COP_PURPLE
static const StageWave waves61[] = {
    // x480..5888: helicopteros rosas
    {   107, 0, 2, { CP, CP },                     { 0 }, { 0 } },
    {  1700, 0, 2, { CP, CP },                     { 0 }, { 0 } },
    {  3300, 0, 2, { CP, CP },                     { 0 }, { 0 } },
    // x6144..7938: cuchillos (de a 3: izq, der, izq...)
    {  4827, 0, 5, { WT, K, K, K, K },             { 0, +1, -1, +1, -1 }, { 0 } },
    {  5800, 0, 2, { K, K },                       { +1, -1 }, { 0 } },
    // x8192..12032: helicopteros rosas
    {  6533, 0, 3, { WT, CP, CP },                 { 0 }, { 0 } },
    {  8100, 0, 2, { CP, CP },                     { 0 }, { 0 } },
    {  9200, 0, 1, { CP },                         { 0 }, { 0 } },
    // x12288..16256: abanicos (por la derecha) y fusiles (por la izquierda). (23/11) uno menos por oleada (ralentizacion)
    {  9947, 0, 4, { WT, F, F, G },                { 0, +1, +1, -1 }, { 0 } },
    { 11200, 0, 3, { F, F, G },                    { +1, +1, -1 }, { 0 } },
    { 12400, 0, 3, { F, F, G },                    { +1, +1, -1 }, { 0 } },
    // x16384..20224: helicopteros violetas (los de los misiles)
    { 13360, 0, 3, { WT, CV, CV },                 { 0 }, { 0 } },
    { 14600, 0, 2, { CV, CV },                     { 0 }, { 0 } },
    { 15800, 0, 1, { CV },                         { 0 }, { 0 } },
    // x20480..24320: cuchillos de a uno, de los dos lados
    { 16773, 0, 4, { WT, K, K, K },                { 0, +1, -1, +1 }, { 0 } },
    { 18300, 0, 3, { K, K, K },                    { +1, -1, +1 }, { 0 } },
    // x24576..28418: fusiles (por la derecha) y abanicos (por la izquierda), de a 3
    { 20187, 0, 4, { WT, G, G, F },                { 0, +1, +1, -1 }, { 0 } },
    { 21400, 0, 3, { G, G, F },                    { +1, +1, -1 }, { 0 } },
    { 22600, 0, 3, { F, F, G },                    { +1, +1, -1 }, { 0 } },
    // x28672..32513: violeta + rosa (de a un color por vez: comparten PAL3)
    { 23600, 0, 3, { WT, CV, CP },                 { 0 }, { 0 } },
    { 25200, 0, 2, { CV, CP },                     { 0 }, { 0 } },
};
#undef K
#undef G
#undef F
#undef WT
#undef CP
#undef CV

// (18/10) La ruta por diccionario de columnas (ver level6_1.res).
static const SbgRaw skate61 = {
    (const u32*) skate_tiles,
    NULL,                           // (18/12) el mapa dinamico (skate_cols) ya no va a la ROM: ver rcols
    LVL61_ROAD_COLS + LVL61_CURVE_COLS, 28,    // (09/11) la ruta + la curva del final
    &pal_skate,
    (const u16*) skate_coloff,
    (const u16*) skate_rcols,       // (18/12) cache ESTATICO (ver SbgRaw): columnas resueltas, tiles por columna, slots fijos
    (const u16*) skate_up,
    (const u16*) skate_upoff,
    (const u16*) skate_slot,
};

static const StageLevel level61 = {
    .bg           = NULL,
    .bgRaw        = &skate61,
    .fg           = NULL,
    .far          = &bg_skate_far,
    .farDiv       = 3,
    .farRowShift  = 2,              // el skyline asoma justo arriba del guardarrail
    .farPal0      = TRUE,           // (12/10) PAL3 queda para el helicoptero
    .pal3         = NULL,
    .backdrop     = 9,              // PAL0[9]: el celeste del cielo (gen_level6_skate.py)
    .bgSlots      = LVL61_SKATE_SLOTS,   // (18/12) cache estatico: los slots del generador (305; antes 448 con el dinamico)
    .maxAlive1P   = 4,               // (20/11) 5 -> 4 (menos foots a la vez); (15/11) VRAM medida con rescomp: tortuga 64 + soldier 53-62 tiles
    .maxAlive2P   = 3,               // (20/11) 4 -> 3
    .noWaveExtra2P = TRUE,           // (08/12) 2P: sin el +50 % de soldiers por dificultad (CPU: video del nivel, 85-115 %)
    .waveAliveCap = lvl61WaveAliveCap,   // (05/12) tope del arcade por dificultad (2..4)
    .levelW       = SCREEN_W,       // (12/10) la camara no se mueve: corre el fondo
    .walkTop      = NULL,
    .walkCols     = 0,
    .walkYMin     = LVL61_WALK_Y_MIN,
    .walkYMax     = LVL61_WALK_Y_MAX,
    .waves        = waves61,
    .nWaves       = sizeof(waves61) / sizeof(waves61[0]),
    .bossFeetX    = 28500,          // (09/11) avance al que arranca el final
    // (05/12) Arcade (check_cleared_skateboard): el final arranca cuando NO QUEDA NINGUN enemigo en pantalla (helicopteros
    // incluidos: el que se va por la izquierda cuenta hasta que sale, ~400 cuadros como mucho). Antes se cortaba todo y
    // explotaba al avance 28000. Ahora el final espera a bossFeetX Y a que no quede nadie vivo; forceEndX queda SOLO de red de
    // seguridad (tope del avance: ~12 s despues de bossFeetX) por si algun enemigo quedara inalcanzable.
    .forceEndX    = 32000,
    .noClearMusic = TRUE,           // (09/11) sin el tema de nivel completo: directo a la cutscene
    .levelDismiss = lvl61Dismiss,
    .levelEnemyBoom = lvl61EnemyBoom,
    .music        = music_skate,        // Arcade Mode: "16 - Highway Chaser"
    .musicMega    = music_skate_mega,   // (16/12) Mega Mode: "31 - Highway Chaser (Mega Mode)" (la pausa deja elegir el del Arcade)
    .musicVol     = 80,
    .autoScrollQ  = LVL61_SCROLL_Q,
    .autoScrollVisQ = LVL61_SCROLL_VIS_Q,
    .skateLift    = LVL61_SKATE_LIFT,
    .skatePlayerDrop = LVL61_PLAYER_DROP,
    .levelInit    = lvl61Init,
    .levelUpdate  = lvl61Update,
    .levelRelease = lvl61Release,
    .specialSpawn = lvl61Special,
    .specialAlive = lvl61SpecialAlive,
    .bossInit     = bossInit61,      // (09/11) el final: la camioneta recoge a las tortugas
    .bossStart    = bossStart61,
    .bossUpdate   = bossUpdate61,
    .bossRelease  = bossRelease61,
    .nextScene    = SCENE_CUT_VAN,   // (18/10) fin de la SCENE 4
};

SceneId showScene61() {
    return stageLevelRun(&level61);
}

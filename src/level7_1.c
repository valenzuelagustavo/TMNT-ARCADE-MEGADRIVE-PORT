// ===========================================================================
// level7_1.c - Scene 7: la FABRICA (factory) (26/09)
// ===========================================================================
// Quinto nivel con arte del proyecto del companero (Ray Project): el fondo de
// la fabrica (2024x224), las dos columnas de reticulado que pasan por delante
// y su colision pintada (col_factory.bin -> level7_1_limits.c, ver
// tools/gen_level7_1.py). Motor: stage_level.c, variante normal (fondo en
// BG_B, primer plano en BG_A con prioridad alta, como la cloaca).
//
// JEFE: el TENIENTE GRANITOR (granitor.c, portado del companero). Con las
// oleadas limpias y la camara en el fondo entra caminando por la derecha; el
// nivel se gana cuando se desarma (y sigue la Scene 8). PAL3 es suya.
// Musica (09/10): music_garage, "11 - Parking Garage (Scene 2-3) & The
// Factory (Scene 4)" -- el mismo tema que el garage 4-1, como en el arcade.
// ===========================================================================

#include <genesis.h>
#include "scenes.h"
#include "level7_1.h"          // bg_factory, bg_factory_fg (rescomp)
#include "level7_1_limits.h"   // lvl71WalkTop (generado)
#include "level7_1_fgtop.h"    // (18/10) columnas en la franja del HUD (generado)
#include "stage_level.h"
#include "hud.h"               // (30/10) numJugadores
#include "enemy.h"             // ENEMY_TYPE_*
#include "granitor.h"
#include "audio.h"
#include "enemies.h"           // (18/10) foot_soldier_white (paleta de PAL3)
#include "level3_1.h"          // (18/10) sewer_mouser(_boom): los Mousers
#include "baxter.h"            // (18/10) baxterRat*: los Mousers sueltos
#include "factory_fx.h"        // (18/10) lasers, capsula y abejas
#include "techno_hazards.h"    // (18/10) las columnas con laser del final

#define SCREEN_W            320
#define LVL71_W            2024
#define FOOT_DX  (PLAYER_SPRITE_W / 2)   // de x (borde del frame) al eje de los pies

// (18/10) OLEADAS segun el video del arcade (seg_04 3:48 - seg_05 2:36). La
// camara del arcade se midio cuadro a cuadro (se frena en 0, 57, 185, 263,
// 386, 534, 593, 985, 1208, 1247, 1363, 1536 y 1806) y se paso al fondo del
// port (x 0,94: el ancho del arcade es 288). Lo que sale en cada parada:
//   0     3 morados                    57   morados + Mousers
//   185   naranja + 3 Mousers          263  2 naranjas y un morado
//   386   lanzas y morados (empiezan los lasers de la pared, NFP-1)
//   534   morados, lanza, naranja      593  2 naranjas, lanza, morado
//   985   2 amarillos (boomerang) + 2 morados
//   1208  5 morados                    1247 la CAPSULA del taladro: 4 abejas
//   1363  3 amarillos + 4 blancos del monociclo (aca: los del cuchillo)
//   1536  2 columnas con laser (techno_hazards) (la pizza: ver las 2 cajas de la pelea, PZ71_*)
//   1806  Granitor cae del techo
#define P ENEMY_TYPE_FOOT_SOLDIER
#define O ENEMY_TYPE_FOOT_SOLDIER_ORANGE
#define S ENEMY_TYPE_FOOT_SOLDIER_SPEAR
#define Y ENEMY_TYPE_FOOT_SOLDIER_YELLOW
#define K ENEMY_TYPE_FOOT_SOLDIER_KNIFE
#define M SP_MOUSER
#define C SP_CAPSULE
#define SP_MOUSER   (STAGE_SPECIAL | 1)     // (03/11) side = cuantos salen del hueco del piso
#define SP_CAPSULE  (STAGE_SPECIAL | 2)     // la capsula en x[] con 4 abejas
#define CAP_X       1340
#define CAP_BASE_Y   100
#define CAP_BEES       8            // (18/10) 8 a la vez
static const StageWave waves71[] = {
    {  140,    0, 3, { P, P, P },             { +1, -1, +1 },                 { 0 } },
    // (03/11) Los Mousers salen SOLO del hueco del piso (hole71*): 5 en total,
    // todos en esta oleada (antes 3 + 3 entrando por los bordes).
    {  240,   54, 3, { P, P, M },             { +1, -1, 5 },                  { 0 } },
    {  360,  175, 1, { O },                   { +1 },                         { 0 } },
    {  430,  247, 3, { O, O, P },             { +1, -1, +1 },                 { 0 } },
    {  545,  363, 6, { S, P, S, P, S, P },    { +1, -1, +1, +1, -1, +1 },     { 0 } },
    {  685,  502, 4, { P, S, O, P },          { +1, +1, -1, +1 },             { 0 } },
    {  745,  560, 4, { O, O, S, P },          { +1, -1, +1, +1 },             { 0 } },
    { 1105,  926, 4, { Y, P, Y, P },          { +1, -1, +1, -1 },             { 0 } },
    { 1315, 1135, 5, { P, P, P, P, P },       { +1, -1, +1, -1, +1 },         { 0 } },
    { 1355, 1172, 1, { C },                   { 0 },                          { CAP_X } },
    { 1465, 1281, 7, { Y, K, Y, K, Y, K, K }, { +1, +1, -1, +1, -1, +1, -1 }, { 0 } },
};
#undef P
#undef O
#undef S
#undef Y
#undef K
#undef M
#undef C

// (18/10) Las 2 columnas con laser del final (arcade: camara 1498-1600), las
// de techno_hazards.c. A x 1540/1580 quedan fuera de pantalla con la camara
// del jefe (1704): no chocan con la paleta de Granitor (PAL3).
static const ThPillarDef pillars71[2] = {
    { 1540, 168, 6, 72, 12, 20, 0, 0, -1 },   // (23/10) sin moverse en profundidad,
    { 1580, 206, 4, 90, 18, 45, 0, 0, -1 },   // mirando a la izquierda (como siempre)
};

// (18/10) PLATAFORMA "NFP-1" (columnas 61-106 de la colision): arriba
// y 64..96, cara 96..128. Se sube saltando (tortugas) o con el saltito del
// escalon (soldiers): ver ledgeX0/X1 en stage_level.h.
#define PLAT_X0      488
#define PLAT_X1      856
#define PLAT_INSET    24            // borde de adelante: x 512..832
#define PLAT_TOP     94            // < 96: el piso de abajo de los costados llega a 96
#define PLAT_BOT    128

// Los Mousers (y Granitor) no usan el escalon: para ellos la plataforma es
// pared, se quedan en el piso de abajo.
static s16 walkTopLow71(s16 fx) {
    if (fx >= PLAT_X0 && fx < PLAT_X1) return PLAT_BOT;
    return stageWalkTopAt(fx);
}

// (03/11) HUECO DE LOS MOUSERS. Captura del arcade: un hueco negro (19x11) en el
// piso, al fondo, a la izquierda de la caja (centro x 213, y 81 del fondo; la
// camara de la captura se midio contra el fondo, +-5 px). Se abre cuando
// arranca la oleada (3 poses) y suelta HL71_N Mousers de a uno, una sola vez;
// no entra ninguno por otro lado. Caen desde la boca a una lane del piso.
#define HL71_X        213
#define HL71_Y         81
#define HL71_GROW_T     8      // frames por pose al abrirse
#define HL71_FIRST     12      // del hueco abierto al primer Mouser
#define HL71_GAP       40      // entre un Mouser y el siguiente
#define HL71_ALIVE      3      // a lo sumo estos vivos a la vez
static Sprite* hl71Spr;
static bool    hl71Used;       // ya se abrio: no vuelve a soltar
static u8      hl71Left;       // Mousers que faltan
static u8      hl71Frame;      // 0..2 abriendose
static u16     hl71T;

static void hole71Start(u8 count) {
    if (hl71Used || !count) return;
    hl71Used = TRUE; hl71Left = count; hl71Frame = 0; hl71T = 0;
}

static void hole71Update(s16 camX) {
    if (!hl71Used) return;
    if (!hl71Spr) {
        if (!sprVramFits(factory_hole.maxNumTile)) return;
        hl71Spr = SPR_addSprite(&factory_hole, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!hl71Spr) return;
        SPR_setAutoAnimation(hl71Spr, FALSE);
        SPR_setFrame(hl71Spr, 0);
        SPR_setDepth(hl71Spr, SPR_MAX_DEPTH);          // detras de todos
    }
    s16 sx = (s16)(HL71_X - 12 - camX);
    if (sx < -30 || sx > SCREEN_W + 6) SPR_setVisibility(hl71Spr, HIDDEN);
    else { SPR_setVisibility(hl71Spr, VISIBLE); SPR_setPosition(hl71Spr, sx, (s16)(HL71_Y - 8)); }
    if (hl71Frame < 2) {                               // abriendose
        if (++hl71T >= HL71_GROW_T) {
            hl71T = 0; hl71Frame++;
            SPR_setFrame(hl71Spr, hl71Frame);
            if (hl71Frame == 2) hl71T = (u16)(HL71_GAP - HL71_FIRST);
        }
        return;
    }
    if (!hl71Left) return;
    if (++hl71T < HL71_GAP) return;
    if (baxterRatAliveCount() >= HL71_ALIVE) return;
    s16 top = walkTopLow71(HL71_X);
    s16 land = (s16)(top + 4 + (s16)(random() % 24));
    if (land > 200) land = 200;
    s16 x = (s16)(HL71_X - 6 + (s16)(random() % 12));
    s16 fz = (s16)(land - (HL71_Y + 3));               // pies en la boca del hueco
    if (fz < 0) fz = 0;
    if (!baxterRatSpawnAt(&sewer_mouser, &sewer_mouser_boom, x, land, fz)) return;
    hl71T = 0; hl71Left--;
}

static bool special71(u8 type, s8 side, s16 x, s16 camX) {
    (void)camX;
    if (type == SP_CAPSULE) return ffxCapsuleStart(x, CAP_BASE_Y, CAP_BEES);
    if (type == SP_MOUSER) { hole71Start((u8)side); return TRUE; }
    return TRUE;
}

static u16 specialAlive71(void) {
    return (u16)(baxterRatAliveCount() + ffxAlive() + ((hl71Used && hl71Left) ? 1 : 0));
}

// ---------------------------------------------------------------------------
// INTRO (18/10): los Mousers se llevan a Splinter
// ---------------------------------------------------------------------------
// Apenas arranca el nivel, el grupo de Mousers con Splinter a cuestas entra
// por la izquierda y cruza la pantalla hacia la derecha hasta salir. Recien
// ahi entran las tortugas, cayendo de un salto desde la izquierda (lo hace
// stage_level, ver introStep). Paleta propia en PAL3: en la fabrica no hay
// foot soldiers blancos y Granitor carga la suya al entrar.
#define INTRO_W          72        // celda del sprite
#define INTRO_FEET      176        // pies (y de pantalla del borde de abajo)
#define INTRO_SPEED_Q   448        // 1,75 px/f (8.8)
#define INTRO_ANIM_T      6        // frames de juego por cuadro de la anim
#define INTRO_DELAY      20        // un respiro despues del fundido

static Sprite* introSpr;
static s16 introX;
static u8  introAcc, introTick, introFrame;
static u16 introWait;

static void intro71Begin(u16* target) {
    for (u16 i = 0; i < 16; i++) target[48 + i] = mousers_splinter.palette->data[i];
    introSpr = SPR_addSprite(&mousers_splinter, -INTRO_W, INTRO_FEET - 64,
                             TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    introX = -INTRO_W;
    introAcc = 0; introTick = 0; introFrame = 0;
    introWait = INTRO_DELAY;
    if (introSpr) {
        SPR_setAutoAnimation(introSpr, FALSE);
        SPR_setAnimAndFrame(introSpr, 0, 0);
        SPR_setDepth(introSpr, (s16)(-INTRO_FEET));
    }
}

static bool intro71Step(s16 camX) {
    (void)camX;
    if (!introSpr) {                             // sin VRAM: sin intro
        PAL_setPalette(PAL3, foot_soldier_white.palette->data, DMA_QUEUE);
        return FALSE;
    }
    if (introWait) { introWait--; return TRUE; }
    u16 t = (u16)(introAcc + INTRO_SPEED_Q);
    introAcc = (u8)(t & 0xFF);
    introX = (s16)(introX + (s16)(t >> 8));
    if (++introTick >= INTRO_ANIM_T) {
        introTick = 0;
        if (++introFrame >= 3) introFrame = 0;
        SPR_setFrame(introSpr, introFrame);
    }
    if (introX >= SCREEN_W) {                    // ya salio por la derecha
        SPR_releaseSprite(introSpr);
        introSpr = NULL;
        // (18/10) PAL3 pasa a ser la del blanco: Mousers, abejas, blancos
        // del cuchillo y columnas (Granitor la pisa al entrar).
        PAL_setPalette(PAL3, foot_soldier_white.palette->data, DMA_QUEUE);
        return FALSE;
    }
    SPR_setPosition(introSpr, introX, (s16)(INTRO_FEET - 64));
    return TRUE;
}

// ---------------------------------------------------------------------------
// VAN ESTRELLADA (30/10): techo y paragolpes verdes sobre el fondo
// ---------------------------------------------------------------------------
// En el arcade la Van de las tortugas esta estrellada contra la pared del
// principio. bg_factory trae su carroceria gris/amarilla pero no el verde
// (PAL0 no lo tiene), asi que el techo y el paragolpes van como sprites en
// PAL1 (tools/gen_van_overlay.py). Estan pegados al fondo (se mueven con la
// camara) y atras de todo; se sueltan apenas salen de pantalla, asi que no
// ocupan VRAM en las peleas. Con 3-4 jugadores (modo liviano) no se ponen.
#define VAN_ROOF_X        0        // mundo
#define VAN_ROOF_Y        0
#define VAN_BUMPER_X     16
#define VAN_BUMPER_Y     49
#define VAN_W            80        // x de mundo donde termina el dibujo

static Sprite* vanRoof;
static Sprite* vanBumper;

static Sprite* vanMake(const SpriteDefinition* def) {
    Sprite* s = SPR_addSprite(def, 0, -256, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    if (!s) return NULL;                         // sin VRAM: queda sin el adorno
    SPR_setAutoAnimation(s, FALSE);
    SPR_setDepth(s, SPR_MAX_DEPTH);              // atras de todo (es parte del fondo)
    return s;
}

static void vanRelease71(void) {
    if (vanRoof)   { SPR_releaseSprite(vanRoof);   vanRoof = NULL; }
    if (vanBumper) { SPR_releaseSprite(vanBumper); vanBumper = NULL; }
}

static void vanUpdate71(s16 camX) {
    if (camX >= VAN_W) { vanRelease71(); return; }   // ya salio de pantalla
    if (numJugadores() > 2) return;
    if (!vanRoof)   vanRoof   = vanMake(&van_roof);
    if (!vanBumper) vanBumper = vanMake(&van_bumper);
    if (vanRoof)   SPR_setPosition(vanRoof,   (s16)(VAN_ROOF_X - camX),   VAN_ROOF_Y);
    if (vanBumper) SPR_setPosition(vanBumper, (s16)(VAN_BUMPER_X - camX), VAN_BUMPER_Y);
}

// ---------------------------------------------------------------------------
// SPLINTER ATADO (18/10) en la pared del fondo de la sala de Granitor
// ---------------------------------------------------------------------------
// Cuelga de una soga (que sale desde arriba de la pantalla) a la derecha de
// la puerta, como en el arcade. Se queda quieto 3-4 s y despues forcejea
// (frames 1-2-3-2) un par de ciclos antes de volver a quedarse quieto.
// tools/gen_factory_splinter.py parte el dibujo en dos:
//   - el cuerpo (5x10 tiles, filas 4-13) va en BG_A como OVERLAY de
//     stage_level (prioridad baja, PAL1 = la de las tortugas): como sprite,
//     en la pelea el limite de pixeles por linea (Granitor + tortugas) se
//     comia media figura. Animar = cargar los 50 tiles del frame.
//   - la soga en la franja del HUD (filas 0-3, que en BG_A no scrollean) va
//     como un sprite de 8x32, que se pide solo mientras esta en pantalla.
#define SPL_COL          242       // columna de tile de mundo (x 1936): soga en x 1971
#define SPL_ROW            4
#define SPL_TW             5
#define SPL_TH            10
#define SPL_ROPE_DX       32       // x del sprite de la soga dentro del dibujo
#define SPL_STILL_MIN    200       // frames quieto: 200..263 (3,3 a 4,4 s)
#define SPL_ANIM_T         5       // frames de juego por cuadro del forcejeo
#define SPL_CYCLES         2       // ciclos de forcejeo

static const u8 splStruggle[] = { 1, 2, 3, 2 };

static Sprite* splRope;
static u16 splWait;
static u8  splStep, splTick;       // splStep: 0 = quieto; 1.. = paso del forcejeo
static u8  splFrame;

static void splinterSetFrame(u8 f) {
    splFrame = f;
    stageOverlayFrame(splinter_tide_ts.tiles + (u32)f * (SPL_TW * SPL_TH) * 8);
    if (splRope) SPR_setFrame(splRope, f);
}

static void splinterInit71(void) {
    splRope = NULL;
    splWait = SPL_STILL_MIN;
    splStep = 0;
    splTick = 0;
    splinterSetFrame(0);
}

static void splinterUpdate71(Player** pls, u8 nPl, s16 camX) {
    (void)pls; (void)nPl;

    // Quieto -> forcejeo (SPL_CYCLES vueltas de splStruggle) -> quieto
    if (splStep == 0) {
        if (splWait) splWait--;
        else { splStep = 1; splTick = 0; splinterSetFrame(splStruggle[0]); }
    } else if (++splTick >= SPL_ANIM_T) {
        splTick = 0;
        if (++splStep > SPL_CYCLES * sizeof(splStruggle)) {
            splStep = 0;
            splWait = (u16)(SPL_STILL_MIN + (random() & 63));
            splinterSetFrame(0);
        } else {
            splinterSetFrame(splStruggle[(splStep - 1) & 3]);
        }
    }

    // La soga de arriba (sprite), solo en pantalla.
    s16 rx = (s16)(SPL_COL * 8 + SPL_ROPE_DX - camX);
    if (rx <= -8 || rx >= SCREEN_W) {
        if (splRope) { SPR_releaseSprite(splRope); splRope = NULL; }
        return;
    }
    if (!splRope) {
        splRope = SPR_addSprite(&splinter_rope, rx, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!splRope) return;                    // sin VRAM: se reintenta
        SPR_setAutoAnimation(splRope, FALSE);
        SPR_setDepth(splRope, SPR_MAX_DEPTH);
        SPR_setFrame(splRope, splFrame);
    }
    SPR_setPosition(splRope, rx, 0);
}

static void splinterRelease71(void) {
    if (splRope) { SPR_releaseSprite(splRope); splRope = NULL; }
}

// ---------------------------------------------------------------------------
// (03/11) LAS DOS CAJAS DE PIZZA de la pelea con Granitor
// ---------------------------------------------------------------------------
// En el arcade hay dos cajas tiradas al costado izquierdo de la sala, contra
// la rampa (captura medida: arcade x 0..287 = mundo 1737..2024, es decir la
// pantalla del port va 1704..2024). Aparecen cuando arranca el jefe y quedan
// hasta que una tortuga las toca: le recupera toda la vida, la caja se abre
// con "ENERGY" y desaparece (mismo esquema que la del garage 4-1; sprite
// factory_pizza en PAL0, la del fondo).
#define PZ71_N            2
#define PZ71_FEET_DY     46    // la caja apoya en la fila 46 de la celda de 40x48
#define PZ71_BOX_X0       4    // la caja dentro de la celda
#define PZ71_BOX_X1      35
#define PZ71_PICK_DX     14
#define PZ71_PICK_DY     14
#define PZ71_OPEN_TICKS   8
#define PZ71_SHOW_TICKS  68
static const s16 pz71X[PZ71_N]    = { 1748, 1765 };   // celda (mundo)
static const s16 pz71Feet[PZ71_N] = {  116,  140 };   // pies de la caja (mundo)
enum { PZ_OFF = 0, PZ_WAIT, PZ_OPEN, PZ_DONE };
static s16 a16(s16 v) { return (v < 0) ? (s16)-v : v; }
static u8      pz71St[PZ71_N];
static u16     pz71T[PZ71_N];
static Sprite* pz71Spr[PZ71_N];
static bool    pz71On;

static void pizzaInit71(void) {
    pz71On = FALSE;
    for (u8 i = 0; i < PZ71_N; i++) { pz71St[i] = PZ_OFF; pz71T[i] = 0; pz71Spr[i] = NULL; }
}

static void pizzaRelease71(void) {
    for (u8 i = 0; i < PZ71_N; i++) {
        if (pz71Spr[i]) { SPR_releaseSprite(pz71Spr[i]); pz71Spr[i] = NULL; }
    }
}

static void pizzaUpdate71(Player** pls, u8 nPl, s16 camX) {
    if (!pz71On) return;
    for (u8 i = 0; i < PZ71_N; i++) {
        if (pz71St[i] == PZ_DONE) continue;
        if (pz71St[i] == PZ_OFF) {
            if (!sprVramFits(factory_pizza.maxNumTile)) continue;   // se reintenta
            pz71Spr[i] = SPR_addSprite(&factory_pizza, 0, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!pz71Spr[i]) continue;
            SPR_setAutoAnimation(pz71Spr[i], FALSE);
            pz71St[i] = PZ_WAIT;
        }
        if (pz71St[i] == PZ_WAIT) {
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                if (isPlayerGameOver(p) || p->state == STATE_KO) continue;
                s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
                if (fx < pz71X[i] + PZ71_BOX_X0 - PZ71_PICK_DX || fx > pz71X[i] + PZ71_BOX_X1 + PZ71_PICK_DX) continue;
                if (a16((s16)(p->y - pz71Feet[i])) > PZ71_PICK_DY) continue;
                p->health = PLAYER_MAX_HEALTH;            // toda la vida
                XGM2_playPCMEx(get_pizza_sfx, sizeof(get_pizza_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                pz71St[i] = PZ_OPEN; pz71T[i] = 0;
                break;
            }
        } else if (pz71St[i] == PZ_OPEN) {
            if (++pz71T[i] >= 2 * PZ71_OPEN_TICKS + PZ71_SHOW_TICKS) {
                SPR_releaseSprite(pz71Spr[i]); pz71Spr[i] = NULL;
                pz71St[i] = PZ_DONE;
                continue;
            }
        }
        if (pz71Spr[i]) {
            s16 f = 0;
            if (pz71St[i] == PZ_OPEN)
                f = (pz71T[i] < PZ71_OPEN_TICKS) ? 1 : (pz71T[i] < 2 * PZ71_OPEN_TICKS) ? 2 : 3;
            SPR_setAnimAndFrame(pz71Spr[i], 0, f);
            SPR_setPosition(pz71Spr[i], (s16)(pz71X[i] - camX), (s16)(pz71Feet[i] - PZ71_FEET_DY - stageCamY));
            SPR_setDepth(pz71Spr[i], (s16)(-pz71Feet[i]));
        }
    }
}

// ---------------------------------------------------------------------------
// (03/11) SALIDA: las tortugas saltan al hueco del ascensor
// ---------------------------------------------------------------------------
// Con Granitor desarmado no se corta en seco: cada tortuga camina (si esta
// lejos) hasta un punto delante del ascensor, SALTA al hueco oscuro que hay al
// pie de su puerta (centro x 1872, pies en la fila 97, el borde del piso) y se
// hunde con los cuadros de la caida del pozo (anim 21: cae con los brazos
// arriba y queda solo la mirada), como la salida del 2-1. Saltan de a una.
// Cuando no queda ninguna, EX71_HOLD frames de sala vacia y recien ahi el jingle.
#define EX71_X           1872   // centro del hueco (mundo)
#define EX71_Y             97   // lane de caida: el borde de arriba del piso
#define EX71_SPREAD        10   // separacion entre una tortuga y otra al caer
#define EX71_DX            64   // punto de salto: a este costado del hueco...
#define EX71_PRE_Y        114   // ...y a esta lane (mas adelante)
#define EX71_RANGE_X       88   // mas cerca que esto: salta sin caminar
#define EX71_RANGE_Y       32
#define EX71_JUMP_F        44
#define EX71_SETTLE_MAX   120
#define EX71_WALK_MAX     360
#define EX71_HOLD          60
typedef enum { EX_WAIT = 0, EX_WALK, EX_READY, EX_JUMP, EX_SINK, EX_GONE } ExState71;
static u8  ex71On;
static u8  ex71St[MAX_PLAYERS];
static u16 ex71T, ex71Hold;

static bool bossExit71(Player** pls, u8 nPl) {
    if (!ex71On) {
        ex71On = TRUE; ex71T = 0; ex71Hold = 0;
        for (u8 k = 0; k < MAX_PLAYERS; k++) ex71St[k] = (k < nPl) ? EX_WAIT : EX_GONE;
    }
    if (ex71T < 0xFFF0) ex71T++;
    bool busy = FALSE, allGone = TRUE;
    for (u8 k = 0; k < nPl; k++)
        if (ex71St[k] == EX_JUMP || ex71St[k] == EX_SINK) busy = TRUE;

    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (ex71St[k] != EX_GONE && (isPlayerGameOver(p) || !p->sprite)) ex71St[k] = EX_GONE;
        if (ex71St[k] != EX_GONE && ex71St[k] != EX_WAIT) p->invincible = 2;   // nada las toca

        switch (ex71St[k]) {
        case EX_WAIT:
            // Termina lo que estaba haciendo (golpe, salto, levantarse...).
            if (((p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p)) ||
                ex71T >= EX71_SETTLE_MAX) {
                p->state = STATE_IDLE;
                p->jumpZ = 0; p->jumpZq = 0;
                p->invincible = 2;
                stageScriptMask |= (u8)(1 << k);
                ex71St[k] = EX_WALK;
            }
            break;

        case EX_WALK: {
            s16 fx = (s16)(p->x + FOOT_DX);
            s16 dx = (s16)(fx - EX71_X); if (dx < 0) dx = (s16)-dx;
            s16 dy = (s16)(p->y - EX71_Y); if (dy < 0) dy = (s16)-dy;
            if (dx <= EX71_RANGE_X && dy <= EX71_RANGE_Y + (EX71_PRE_Y - EX71_Y)) {
                playerCutsceneStand(p);
                ex71St[k] = EX_READY;
                break;
            }
            s16 side = (fx <= EX71_X) ? -1 : 1;
            if (playerCutsceneWalkTo(p, (s16)(EX71_X + side * EX71_DX - FOOT_DX), EX71_PRE_Y) ||
                ex71T >= EX71_SETTLE_MAX + EX71_WALK_MAX)
                ex71St[k] = EX_READY;
            break;
        }

        case EX_READY:
            if (!busy) {
                playerExitJumpStart(p, (s16)(EX71_X - FOOT_DX + (s16)k * EX71_SPREAD - (s16)((nPl - 1) * EX71_SPREAD) / 2),
                                    EX71_Y, EX71_JUMP_F, PLAYER_EXIT_JUMP_PEAK);
                ex71St[k] = EX_JUMP;
                busy = TRUE;
            } else {
                playerCutsceneStand(p);              // espera su turno
            }
            break;

        case EX_JUMP:
            if (playerExitJumpStep(p)) {
                playerManholeEnter(p);               // cae por el hueco (anim 21)
                ex71St[k] = EX_SINK;
            }
            break;

        case EX_SINK:
            // (stage_level ya corre playerManholeStep de quien esta en el pozo)
            if (playerManholeGone(p)) {
                if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
                ex71St[k] = EX_GONE;
            }
            break;

        default: break;
        }
        if (ex71St[k] != EX_GONE) allGone = FALSE;
    }
    if (!allGone) { ex71Hold = 0; return FALSE; }
    return ++ex71Hold >= EX71_HOLD;
}

// ---------------------------------------------------------------------------
// Jefe: Granitor y sus llamas
// ---------------------------------------------------------------------------
static Granitor granitor;

static void bossInit71(void) {
    granitorInit(&granitor);
    ex71On = 0;
}

static void bossStart71(s16 camX, s16 levelW) {
    (void)levelW;
    // (18/10) Cae del techo frente a la puerta del ascensor (camX + 24 +
    // GRAN_DROP_DX = la x 200 de pantalla).
    granitorSpawn(&granitor, (s16)(camX + 24), (s16)(camX + SCREEN_W - 24),
                  LVL71_TOP_MIN, 216, walkTopLow71);
    pz71On = TRUE;                               // (03/11) las dos cajas de pizza
}

// ---------------------------------------------------------------------------
// (18/10) Ganchos del nivel: Splinter + Mousers + lasers/capsula/abejas +
// columnas.
// ---------------------------------------------------------------------------
static void levelInit71(void) {
    vanRoof = NULL; vanBumper = NULL;            // (30/10) los sprites los libera clearScene
    hl71Spr = NULL; hl71Used = FALSE; hl71Left = 0;   // (03/11) hueco de los Mousers
    vanUpdate71(0);                              // ya estan durante la intro
    splinterInit71();
    ffxInit();
    baxterRatInitAll();
    thInit(stageExtraVram(), pillars71, 2, 78);   // 78: sin camara vertical
    pizzaInit71();
}

static void levelUpdate71(Player** pls, u8 nPl, s16 camX) {
    vanUpdate71(camX);                           // (30/10)
    splinterUpdate71(pls, nPl, camX);
    ffxLasersUpdate(pls, nPl, camX);
    ffxUpdate(pls, nPl, camX, 96, 208);
    baxterRatSetArena(camX, (s16)(camX + SCREEN_W), LVL71_TOP_MIN, 216);
    hole71Update(camX);                          // (03/11)
    baxterRatUpdateAll(pls, nPl, camX, walkTopLow71);
    baxterRatPlayerHits(pls, nPl);
    thPillarsUpdate(pls, nPl, camX, 0);
    pizzaUpdate71(pls, nPl, camX);               // (03/11) ya activas con el jefe
}

static void levelRelease71(void) {
    vanRelease71();                              // (30/10)
    splinterRelease71();
    ffxRelease();
    baxterRatReleaseAll();
    if (hl71Spr) { SPR_releaseSprite(hl71Spr); hl71Spr = NULL; }   // (03/11)
    thRelease();
    pizzaRelease71();
}

static bool bossUpdate71(Player** pls, u8 nPl, s16 camX) {
    granitorUpdate(&granitor, pls, nPl, camX);
    granitorFlameUpdate(pls, nPl, camX);
    s8 killer = -1;
    if (granitorPlayerHits(&granitor, pls, nPl, &killer) && killer >= 0)
        addPlayerScore(pls[(u8)killer], 5);
    // (03/11) Desarmado: las tortugas saltan al hueco del ascensor (bossExit71).
    if (!granitorIsGone(&granitor)) return FALSE;
    return bossExit71(pls, nPl);
}

static bool bossDying71(void) {
    return granitorIsDying(&granitor);
}

static void bossRelease71(void) {
    granitorRelease(&granitor);
}

static const StageLevel level71 = {
    .bg           = &bg_factory,
    .fg           = &bg_factory_fg,
    // (18/10) Las columnas llegan hasta arriba: lo que cae en las filas del
    // HUD (que en BG_A no scrollean) va como sprites (fgTop), como en la cloaca.
    .fgTop        = &factory_fg_top,
    .fgTopX       = lvl71FgTopX,
    .fgTopN       = LVL71_FGTOP_N,
    .fgTopF       = lvl71FgTopF,
    .fgTopFrames  = LVL71_FGTOP_FRAMES,
    .ovCol        = SPL_COL,           // (18/10) Splinter atado (overlay en BG_A)
    .ovRow        = SPL_ROW,
    .ovW          = SPL_TW,
    .ovH          = SPL_TH,
    .extraTiles   = TH_VRAM_TILES,     // (18/10) columnas con laser (techno_hazards)
    .bgSlots      = 384,            // >= 358, el peor caso medido
    .levelW       = LVL71_W,
    .walkTop      = lvl71WalkTop,
    .walkCols     = LVL71_COLS,
    .walkYMin     = LVL71_TOP_MIN,
    .walkYMax     = 216,
    .ledgeTop     = PLAT_TOP,          // (18/10) la plataforma NFP-1
    .ledgeBot     = PLAT_BOT,
    .ledgeX0      = PLAT_X0,
    .ledgeX1      = PLAT_X1,
    .ledgeInset   = PLAT_INSET,
    .waves        = waves71,
    .nWaves       = sizeof(waves71) / sizeof(waves71[0]),
    .bossFeetX    = 1800,
    .music        = music_garage,     // (09/10) "Parking Garage (2-3) & The Factory (4)"; antes sonaba el del 2-1
    .musicVol     = 80,
    .bossMusic    = music_boss,
    .bossMusicVol = 80,
    .bossInit     = bossInit71,
    .bossStart    = bossStart71,
    .bossUpdate   = bossUpdate71,
    .bossDying    = bossDying71,
    .bossRelease  = bossRelease71,
    .introBegin   = intro71Begin,      // (18/10) los Mousers se llevan a Splinter
    .introStep    = intro71Step,
    .levelInit    = levelInit71,       // (18/10) Splinter, Mousers, capsula, lasers, columnas
    .levelUpdate  = levelUpdate71,
    .levelRelease = levelRelease71,
    .specialSpawn = special71,
    .specialAlive = specialAlive71,
    .nextScene    = SCENE_CUT_SPLINTER,   // (18/10) 5-1 -> Splinter -> 5-2 (dojo)
};

SceneId showScene71() {
    return stageLevelRun(&level71);
}

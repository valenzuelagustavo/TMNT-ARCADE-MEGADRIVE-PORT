// ===========================================================================
// factory_fx.c - lasers de la pared, capsula del taladro y abejas (18/10)
// ===========================================================================
// Ver factory_fx.h. Medidas del video del arcade (seg_05, 2 fps + tramos a
// 59 fps):
//   - laser: arranca en la boca del emisor (y 116) y llega abajo de todo;
//     titila cada frame entre gruesa y finita ~1,5 s y se recoge de arriba
//     para abajo en unos frames. Los emisores de la pared estan en x 560,
//     656 y 752 del fondo del port.
//   - capsula: sale del piso (frames del taladro), abre la puerta y salen 4
//     abejas que rodean a la tortuga tirando rayitos.
// ===========================================================================

#include "factory_fx.h"
#include "level7_1.h"      // factory_capsule, factory_bee_shot, factory_laser
#include "level7_1_far.h"  // (27/11) factory_bee (FAR)
#include "level3_1.h"      // sewer_mouser_boom (la explosion, misma paleta PAL3)
#include "level3_1_far.h"      // (30/11) sprites mudados a FAR
#include "level8_1.h"      // techno_pillar_sh (la sombra gris, misma paleta PAL3)
#include "stage_level.h"   // stageShake
#include "enemy.h"         // sprVramFits
#include "audio.h"
#include "sfx_mix.h"

#define SCREEN_W   320

static s16 fabs16(s16 v) { return (v < 0) ? -v : v; }

// ---------------------------------------------------------------------------
// LASERS de la pared
// ---------------------------------------------------------------------------
// (09/11) Como en el arcade: son las "electric column" (kind 3A) de los 3 emisores (kind 39)
// del area 7. Cada emisor espera uno de 8 tiempos (192 192 160 160 128 128 96 96 frames), el
// rayo baja en 12 frames (un tramo mas cada 2 en la ROM), queda 48 frames TITILANDO (se dibuja
// un frame si y otro no), se va en 6 frames y vuelve a esperar. Mientras se ve electrocuta
// (attack 0A: playerElectroHit). Suena al salir (sonido 1B). Colores: rosa y blanco del
// arcade, en PAL3 (tools/gen_factory_laser.py).
#define LZ_N          3
#define LZ_TOP      116            // boca del emisor (y de pantalla = mundo)
#define LZ_SEGS       4            // 4 tramos de 32: pasa el borde de abajo (224)
#define LZ_RISE_T    12
#define LZ_ON_T      48
#define LZ_LEAVE_T    6
#define LZ_HIT_DX     5
#define LZ_DMG        2

static const s16 lzX[LZ_N] = { 560, 656, 752 };
static const u8  lzWaits[8] = { 192, 192, 160, 160, 128, 128, 96, 96 };
enum { LZ_WAIT = 0, LZ_RISE, LZ_ON, LZ_LEAVE };
static struct {
    u8      st;
    u16     t;
    Sprite* s[LZ_SEGS];
} lz[LZ_N];

static void lzFree(u16 i) {
    for (u16 k = 0; k < LZ_SEGS; k++)
        if (lz[i].s[k]) { SPR_releaseSprite(lz[i].s[k]); lz[i].s[k] = NULL; }
}

void ffxLasersUpdate(Player** pls, u8 nPl, s16 camX) {
    for (u16 i = 0; i < LZ_N; i++) {
        s16 sx = (s16)(lzX[i] - camX);
        bool vis = (sx > -8) && (sx < SCREEN_W);
        if (lz[i].t) lz[i].t--;
        switch (lz[i].st) {
        case LZ_WAIT:
            if (!lz[i].t && vis) {
                lz[i].st = LZ_RISE; lz[i].t = LZ_RISE_T;
                XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
            }
            break;
        case LZ_RISE:  if (!lz[i].t) { lz[i].st = LZ_ON;    lz[i].t = LZ_ON_T; }    break;
        case LZ_ON:    if (!lz[i].t) { lz[i].st = LZ_LEAVE; lz[i].t = LZ_LEAVE_T; } break;
        default:
            if (!lz[i].t) { lz[i].st = LZ_WAIT; lz[i].t = lzWaits[random() & 7]; }
            break;
        }
        if (lz[i].st == LZ_WAIT || !vis) { lzFree(i); continue; }
        // Tramos que se ven: bajando, de arriba hacia abajo; yendose, se pierden los de abajo.
        u16 n = LZ_SEGS;
        if (lz[i].st == LZ_RISE)  n = (u16)(1 + ((LZ_RISE_T - lz[i].t) * LZ_SEGS) / (LZ_RISE_T + 1));
        if (lz[i].st == LZ_LEAVE) n = (u16)((lz[i].t * LZ_SEGS + LZ_LEAVE_T - 1) / LZ_LEAVE_T);
        bool show = (lz[i].st != LZ_ON) || !(vtimer & 1);      // titila
        for (u16 k = 0; k < LZ_SEGS; k++) {
            if (!lz[i].s[k]) {
                lz[i].s[k] = SPR_addSprite(&factory_laser, -16, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
                if (!lz[i].s[k]) continue;
                SPR_setAutoAnimation(lz[i].s[k], FALSE);
                SPR_setDepth(lz[i].s[k], SPR_MAX_DEPTH - 2);
            }
            Sprite* s = lz[i].s[k];
            SPR_setVisibility(s, (show && k < n) ? VISIBLE : HIDDEN);
            SPR_setPosition(s, (s16)(sx - 4), (s16)(LZ_TOP + 32 * k));
        }
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (!playerCanBeHit(p)) continue;
            // (18/10) El rayo baja por delante de la plataforma: arriba de
            // ella (pies por encima de la boca) no alcanza; y solo hasta donde llego.
            s16 py = getPlayerY(p);
            if (py < LZ_TOP || py > LZ_TOP + 32 * (s16)n) continue;
            if (fabs16((s16)(getPlayerHurtCX(p) - lzX[i])) > LZ_HIT_DX) continue;
            XGM2_playPCMEx(shock_pain_vo, sizeof(shock_pain_vo), SOUND_PCM_CH2, 12, TRUE, FALSE);
            playerElectroHit(p, lzX[i], LZ_DMG);
        }
    }
}

// ---------------------------------------------------------------------------
// CAPSULA
// ---------------------------------------------------------------------------
// (09/12) La capsula es la de la Factory sacada de las capturas del arcade (tools/gen_factory_capsule.py), en PAL0 (la
// paleta del fondo). Son TRES sprites que se apilan (de adelante hacia atras):
//   cap.s     factory_capsule 10x10 tiles (80x80): anim 0 = 14 cuadros de la subida (el ultimo ya es la capsula cerrada);
//             anim 1 cuadro 0 = la capsula SIN la puerta (el hueco arqueado transparente)
//   cap.door  factory_capsule_door 5x8 (40x64, pegado al hueco): 14 cuadros de la puerta bajando (6 px por cuadro)
//   cap.inner factory_capsule_inner 5x8: el interior oscuro del hueco (detras de todo)
// Las abejas que esperan adentro van entre la puerta y el interior: la puerta las tapa hasta que baja.
// El sprite de 80x80 va con la esquina arriba en y = baseY - CAP_TOP_DY (= la fila 32 del fondo, justo debajo del HUD).
#define CAP_W            80
#define CAP_TOP_DY       68
#define CAP_EMERGE_FR    14        // anim 0: el taladro saliendo + capsula cerrada
// (09/11) Los tiempos del arcade (stage/drill_arrival.c), los mismos de la capsula del 1-2:
// 192 f de temblor con el taladro sonando y nada a la vista, 222 f subiendo, 112 f quieta
// (temblor hasta los 64; ahi para el taladro y suena la puerta) y se abre.
#define CAP_RUMBLE_T    192
#define CAP_RISE_T      222
#define CAP_SHAKE_END    64
#define CAP_OPEN_T      112
// (09/12) La puerta baja 2 px por cuadro en el arcade: 14 cuadros de 6 px cada 3 cuadros = 42 f, que terminan justo
// cuando la capsula "se abre" (CAP_OPEN_T: de ahi salen Bebop y Rocksteady en Mega Mode, sin cambios).
#define CAP_DOOR_FRAMES  14
#define CAP_DOOR_STEP_T   3
#define CAP_SLIDE_T0    (CAP_OPEN_T - CAP_DOOR_FRAMES * CAP_DOOR_STEP_T)
// Las abejas asoman adentro cuando baja la puerta y salen todas juntas CAP_BURST_T despues de que se empezo a abrir
// (en las capturas: la pila de abejas se ve ~20 f con la puerta ya abajo y de golpe salen en abanico).
#define CAP_BURST_T     (CAP_OPEN_T + 16)
#define CAP_DOOR_X       FFX_CAP_DOOR_DX   // centro del hueco respecto del centro de la capsula

enum { CAP_OFF, CAP_RUMBLE, CAP_EMERGE, CAP_DOOR, CAP_RELEASE, CAP_DONE };
static struct {
    u8      st;
    s16     x, baseY;
    u16     t;
    u8      frame, bees, nBees;    // bees = las que faltan nacer adentro (nBees = las del principio)
    u8      doorFr;                // cuadro de la puerta en pantalla (CAP_DOOR_FRAMES = ya no hay)
    bool    opened;                // (26/11) la puerta ya se abrio
    bool    burst;                 // (09/12) las abejas ya salieron
    u8      anim, fr;              // frame cargado a mano (el que se ve)
    u8      wantAnim, wantFr;      // (19/10) frame pedido
    bool    pending;               // (19/10) sus tiles no entraron en la cola
    u16     vram;
    Sprite* s;
    Sprite* door;
    Sprite* inner;
} cap;

// ---------------------------------------------------------------------------
// ABEJAS
// ---------------------------------------------------------------------------
// (18/10, Gustavo) Hasta 8 a la vez. Cada una tiene su LUGAR alrededor de
// la tortuga (beeSlot: 4 distancias por lado, alturas alternadas) para que no
// se apilen en las mismas lineas de pantalla (tope de 20 sprites / 320 px por
// linea del VDP: apiladas titilaban).
#define BEE_MAX          8
#define BEE_HP           2
#define BEE_Z            44        // altura de vuelo (pies de la celda)
#define BEE_SPEED_X_Q  320         // 1,25 px/f (Q8)
#define BEE_SPEED_Y_Q  192         // 0,75 px/f
#define BEE_FLASH       12
#define BEE_HIT_CD      14
#define BEE_FIRE_MIN   100         // + random 0..127 (son el doble que antes)
#define BEE_ANIM_T       3
#define BEE_FORM_T      10         // (09/12) del apilado al abanico
#define BEE_OUT_T       40         // (09/12) abanico + vuelo recto hacia afuera; despues sigue la IA
#define BEE_RING_Z      52         // altura del abanico (capturas: ~52 px sobre su sombra)

enum { BEE_OFF, BEE_STACK, BEE_OUT, BEE_FLY, BEE_BOOM };
typedef struct {
    u8      st;
    s16     x, y, z;               // centro X, lane (sombra) y altura
    u8      accX, accY;
    u8      hp, flash, hitCd, frame, tick, face;
    u8      ri;                    // (09/12) lugar en el abanico de salida (beeRing)
    s16     x0, y0, z0, fx, fy;    // (09/12) donde estaba al salir y fraccion (Q8) del vuelo recto
    u16     t, fireT;
    s8      side;                  // de que lado de la tortuga se queda
    Sprite* s;
    Sprite* sh;
} Bee;
static Bee bees[BEE_MAX];

// (09/12) SALIDA como en el arcade (capturas 2631-2643, una cada ~8 cuadros): las 8 abejas esperan adentro de la capsula
// APILADAS en una columna (la puerta baja y las deja ver), y de golpe salen todas juntas formando un ABANICO (un
// semicirculo debajo de la puerta, mirado desde el piso: sus sombras lo dibujan) que se abre en linea recta hacia afuera:
// las de la izquierda casi derechas (-2,1 px/f), las de la derecha hacia abajo-adelante (+2,1 / +1,6) y las del medio
// bajan hacia la camara (3 px/f). Despues vuelan hacia las tortugas (la IA de abajo).
// dx = lugar respecto del centro del hueco, dy = hacia adelante respecto del piso de la puerta, vx/vy = velocidad (Q8).
static const struct { s8 dx; u8 dy; s16 vx, vy; } beeRing[BEE_MAX] = {
    { -47, 14, -538,  192 },
    { -37, 31, -538,  192 },
    { -23, 43, -528,  205 },
    {  -3, 49, -230,  819 },
    {   7, 49,  230,  768 },
    {  18, 45,  538,  410 },
    {  34, 35,  538,  410 },
    {  46, 19,  512,  410 },
};
#define BEE_LANE0_DY   10          // el piso de la puerta (abajo del hueco) esta 10 px arriba de cap.baseY

// Lugar de cada abeja: distancia a la tortuga, altura y corrimiento de lane.
static const struct { u8 dx, z; s8 dy; } beeSlot[BEE_MAX / 2] = {
    {  48, 40, -6 }, {  78, 62,  6 }, { 108, 30, -2 }, { 138, 54,  2 },
};

#define SHOT_MAX         6
#define SHOT_T          14         // frames de vuelo hasta el piso
#define SHOT_DMG         1
static struct {
    bool    on;
    s16     x0, y0, z0, x1, y1;
    u8      t;
    Sprite* s;
} shots[SHOT_MAX];

void ffxInit(void) {
    for (u16 i = 0; i < LZ_N; i++) {
        lz[i].st = LZ_WAIT;
        lz[i].t = lzWaits[(i * 3) & 7];
        for (u16 k = 0; k < LZ_SEGS; k++) lz[i].s[k] = NULL;
    }
    cap.st = CAP_OFF; cap.s = cap.door = cap.inner = NULL; cap.opened = FALSE; cap.burst = FALSE;
    for (u16 i = 0; i < BEE_MAX; i++) { bees[i].st = BEE_OFF; bees[i].s = bees[i].sh = NULL; }
    for (u16 i = 0; i < SHOT_MAX; i++) { shots[i].on = FALSE; shots[i].s = NULL; }
}

// La capsula es grande (10x10 tiles por frame; antes 12x15): por la cola de DMA, junto con
// el fondo que se streamea, el frame no entraba en la capacidad del cuadro y
// SGDK descartaba parte de la carga (la capsula salia a medias). Sus tiles se
// cargan A MANO con DMA directo cada vez que cambia de frame.
// Si sprVramFits desfragmenta la VRAM (SPR_defragVRAM) y muda la capsula,
// SGDK no le vuelve a subir los tiles (no tiene carga automatica): se
// recargan cuando cambia su indice.
// (19/10) Los tiles del frame van por la cola de DMA (llegan en el mismo
// vblank que la tabla de sprites: antes, con DMA inmediato en plena imagen,
// el cuadro del cambio salia mezclado) y el frame cambia SOLO si la cola los
// acepto; si no, se reintenta el cuadro siguiente (ver la capsula del 1-2).
static bool capQueue(u16 anim, u16 frame) {
    const TileSet* ts = factory_capsule.animations[anim]->frames[frame]->tileset;
    u16 vram = cap.s->attribut & TILE_INDEX_MASK;
    if (!DMA_queueDma(DMA_VRAM, (void*) ts->tiles, (u16)(vram * 32), (u16)(ts->numTile * 16), 2))
        return FALSE;
    SPR_setAnimAndFrame(cap.s, (s16)anim, (s16)frame);
    cap.anim = (u8)anim; cap.fr = (u8)frame; cap.vram = vram;
    return TRUE;
}
static void capSetFrame(u16 anim, u16 frame) {
    cap.wantAnim = (u8)anim; cap.wantFr = (u8)frame;
    cap.pending = !capQueue(anim, frame);
}

bool ffxCapsuleStart(s16 x, s16 baseY, u8 n) {
    if (cap.st != CAP_OFF) return FALSE;
    // (09/12) cuerpo + puerta + interior (180 tiles en total, como el sprite de antes): se piden juntos asi nunca queda
    // el hueco abierto sin puerta o sin fondo.
    if (!sprVramFits((u16)(factory_capsule.maxNumTile + factory_capsule_door.maxNumTile + factory_capsule_inner.maxNumTile)))
        return FALSE;
    cap.s = SPR_addSpriteEx(&factory_capsule, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE),
                            SPR_FLAG_AUTO_VRAM_ALLOC | SPR_FLAG_AUTO_VISIBILITY);
    if (!cap.s) return FALSE;
    cap.door  = SPR_addSprite(&factory_capsule_door,  -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    cap.inner = SPR_addSprite(&factory_capsule_inner, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (!cap.door || !cap.inner) {                 // sin lugar para las tres: nada (se reintenta)
        SPR_releaseSprite(cap.s); cap.s = NULL;
        if (cap.door)  { SPR_releaseSprite(cap.door);  cap.door = NULL; }
        if (cap.inner) { SPR_releaseSprite(cap.inner); cap.inner = NULL; }
        return FALSE;
    }
    SPR_setAutoAnimation(cap.s, FALSE);
    SPR_setAutoAnimation(cap.door, FALSE);
    SPR_setAutoAnimation(cap.inner, FALSE);
    capSetFrame(0, 0);
    SPR_setDepth(cap.s, (s16)-baseY);
    SPR_setDepth(cap.door, (s16)(-baseY + 1));
    SPR_setDepth(cap.inner, (s16)(-baseY + 3));
    SPR_setVisibility(cap.s, HIDDEN);          // (09/11) primero solo el temblor
    SPR_setVisibility(cap.door, HIDDEN);
    SPR_setVisibility(cap.inner, HIDDEN);
    cap.st = CAP_RUMBLE;
    cap.x = x; cap.baseY = baseY;
    cap.t = 0; cap.frame = 0; cap.doorFr = 0;
    cap.bees = cap.nBees = n;
    cap.opened = FALSE; cap.burst = FALSE;
    // (09/11) Como en el 1-2: se corta la musica y suena el taladro (se relanza mientras
    // tiembla, ver capDrillSfx), con el temblor de las tablas del arcade.
    XGM2_stop();
    XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    stageDrillShake(TRUE);
    return TRUE;
}

// (09/11) El taladro sigue sonando mientras tiembla: si termino (o lo piso otro sonido del
// canal) se relanza, como en el 1-2.
static void capDrillSfx(void) {
    if (!XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK) && (cap.t & 15) == 0)
        XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

static Player* nearestP(Player** pls, u8 nPl, s16 x) {
    Player* best = NULL;
    s16 bd = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k]) || !pls[k]->sprite) continue;
        s16 d = fabs16((s16)(getPlayerHurtCX(pls[k]) - x));
        if (d < bd) { bd = d; best = pls[k]; }
    }
    return best;
}

// (09/12) La abeja nace adentro de la capsula (BEE_STACK), en la columna que se ve cuando baja la puerta: 4 alturas, de a
// dos por altura (en las capturas la pila es de un ancho de abeja). Sin sombra todavia (la tiene al salir).
static Bee* beeSpawn(u8 ri, s16 x, s16 y) {
    for (u16 i = 0; i < BEE_MAX; i++) {
        Bee* b = &bees[i];
        if (b->st != BEE_OFF) continue;
        if (!sprVramFits(factory_bee.maxNumTile)) return NULL;
        b->s = SPR_addSprite(&factory_bee, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!b->s) return NULL;
        SPR_setAutoAnimation(b->s, FALSE);
        b->sh = NULL;
        b->st = BEE_STACK;
        b->ri = ri;
        b->x = x; b->y = y; b->z = (s16)(9 + 13 * (ri >> 1));
        b->accX = b->accY = 0; b->fx = b->fy = 0;
        b->hp = BEE_HP; b->flash = 0; b->hitCd = 0;
        b->frame = (u8)(ri % 3); b->tick = 0; b->face = 1;
        b->t = 0;
        b->fireT = (u16)(BEE_FIRE_MIN + (random() & 127));
        b->side = (i & 1) ? 1 : -1;
        SPR_setDepth(b->s, (s16)(-cap.baseY + 2));      // entre la puerta y el interior
        return b;
    }
    return NULL;
}

// (09/12) Sale de la capsula: arranca el abanico (BEE_OUT) y le sale la sombra en el piso.
static void beeBurst(Bee* b) {
    b->st = BEE_OUT;
    b->t = 0;
    b->x0 = b->x; b->y0 = b->y; b->z0 = b->z;
    b->fx = b->fy = 0;
    if (!b->sh && sprVramFits(techno_pillar_sh.maxNumTile))
        b->sh = SPR_addSprite(&techno_pillar_sh, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
}

static void beeFree(Bee* b) {
    if (b->s)  { SPR_releaseSprite(b->s);  b->s  = NULL; }
    if (b->sh) { SPR_releaseSprite(b->sh); b->sh = NULL; }
    b->st = BEE_OFF;
}

static void shotFire(const Bee* b, const Player* t) {
    for (u16 i = 0; i < SHOT_MAX; i++) {
        if (shots[i].on) continue;
        shots[i].s = SPR_addSprite(&factory_bee_shot, -32, -32, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!shots[i].s) return;
        SPR_setAutoAnimation(shots[i].s, FALSE);
        shots[i].on = TRUE;
        shots[i].x0 = b->x; shots[i].y0 = b->y; shots[i].z0 = (s16)(b->z - 4);
        shots[i].x1 = getPlayerHurtCX(t); shots[i].y1 = getPlayerY(t);
        shots[i].t = 0;
        s16 dx = (s16)(shots[i].x1 - shots[i].x0);
        SPR_setFrame(shots[i].s, (dx < -12) ? 0 : ((dx > 12) ? 2 : 1));
        sfxShot(6);
        return;
    }
}

static void shotsUpdate(Player** pls, u8 nPl, s16 camX) {
    for (u16 i = 0; i < SHOT_MAX; i++) {
        if (!shots[i].on) continue;
        u8 t = ++shots[i].t;
        s16 x = (s16)(shots[i].x0 + (shots[i].x1 - shots[i].x0) * t / SHOT_T);
        s16 y = (s16)(shots[i].y0 + (shots[i].y1 - shots[i].y0) * t / SHOT_T);
        s16 z = (s16)(shots[i].z0 - shots[i].z0 * t / SHOT_T);
        if (t >= SHOT_T) {
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                if (!playerCanBeHit(p) || playerDrawZ(p) > 16) continue;
                if (fabs16((s16)(getPlayerHurtCX(p) - x)) > 14) continue;
                if (fabs16((s16)(getPlayerY(p) - y)) > 8) continue;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                playerHitProjectile(p, x, SHOT_DMG);
            }
            SPR_releaseSprite(shots[i].s); shots[i].s = NULL;
            shots[i].on = FALSE;
            continue;
        }
        SPR_setPosition(shots[i].s, (s16)(x - 8 - camX), (s16)(y - z - 24));
        SPR_setDepth(shots[i].s, (s16)(-y - 1));
    }
}

static void beesUpdate(Player** pls, u8 nPl, s16 camX, s16 laneTop, s16 laneBot) {
    for (u16 i = 0; i < BEE_MAX; i++) {
        Bee* b = &bees[i];
        if (b->st == BEE_OFF) continue;
        b->t++;

        if (b->st == BEE_BOOM) {
            if (++b->tick >= 4) {
                b->tick = 0;
                if (++b->frame >= 7) { beeFree(b); continue; }
                SPR_setFrame(b->s, b->frame);
            }
            SPR_setPosition(b->s, (s16)(b->x - 16 - camX), (s16)(b->y - b->z - 24));
            continue;
        }

        Player* t = nearestP(pls, nPl, b->x);
        if (b->st == BEE_STACK) {
            // Esperando adentro, apilada: solo gira la helice (la tapa la puerta hasta que baja).
            if (++b->tick >= BEE_ANIM_T) { b->tick = 0; if (++b->frame >= 3) b->frame = 0; }
            SPR_setAnimAndFrame(b->s, 1, b->frame);
            SPR_setPosition(b->s, (s16)(b->x - 16 - camX + stageShakeNow()), (s16)(b->y - b->z - 30));
            continue;
        }
        if (b->st == BEE_OUT) {
            // (09/12) Abanico: sale de la pila a su lugar del semicirculo (BEE_FORM_T cuadros) y de ahi vuela recto.
            const s16 cx = (s16)(cap.x + FFX_CAP_DOOR_DX);
            if (b->t <= BEE_FORM_T) {
                const s16 rx = (s16)(cx + beeRing[b->ri].dx);
                const s16 ry = (s16)(cap.baseY - BEE_LANE0_DY + beeRing[b->ri].dy);
                b->x = (s16)(b->x0 + (s16)(((s32)(rx - b->x0) * b->t) / BEE_FORM_T));
                b->y = (s16)(b->y0 + (s16)(((s32)(ry - b->y0) * b->t) / BEE_FORM_T));
                b->z = (s16)(b->z0 + (s16)(((s32)(BEE_RING_Z - b->z0) * b->t) / BEE_FORM_T));
            } else {
                b->fx = (s16)((b->fx & 0xFF) + beeRing[b->ri].vx);
                b->fy = (s16)((b->fy & 0xFF) + beeRing[b->ri].vy);
                b->x += (s16)(b->fx >> 8);
                b->y += (s16)(b->fy >> 8);
            }
            if (b->y < laneTop) b->y = laneTop;
            if (b->y > laneBot) b->y = laneBot;
            if (b->x < camX - 24) b->x = (s16)(camX - 24);
            if (b->x > camX + SCREEN_W + 24) b->x = (s16)(camX + SCREEN_W + 24);
            b->face = (beeRing[b->ri].vx < -100) ? 0 : ((beeRing[b->ri].vx > 100) ? 2 : 1);
            if (b->t >= BEE_OUT_T) b->st = BEE_FLY;
        } else if (t) {
            // Se queda a un costado de la tortuga, en su lane, con vaiven.
            u16 sl = (u16)(i >> 1);
            s16 tx = (s16)(getPlayerHurtCX(t) + b->side * beeSlot[sl].dx);
            s16 ty = (s16)(getPlayerY(t) + beeSlot[sl].dy);
            u16 sx = (u16)(b->accX + BEE_SPEED_X_Q); b->accX = (u8)(sx & 0xFF);
            u16 sy = (u16)(b->accY + BEE_SPEED_Y_Q); b->accY = (u8)(sy & 0xFF);
            s16 stx = (s16)(sx >> 8), sty = (s16)(sy >> 8);
            if (b->x < tx - 2) b->x += stx; else if (b->x > tx + 2) b->x -= stx;
            if (b->y < ty) b->y += sty; else if (b->y > ty) b->y -= sty;
            if (b->y < laneTop) b->y = laneTop;
            if (b->y > laneBot) b->y = laneBot;
            // Hacia la altura de su lugar, con vaiven de +-2.
            s16 wz = (s16)(beeSlot[sl].z + (((b->t >> 3) & 3) == 1 ? 2 : (((b->t >> 3) & 3) == 3 ? -2 : 0)));
            if (b->z < wz) b->z++; else if (b->z > wz) b->z--;
            // Si quedo del otro lado (la tortuga paso de largo), cambia.
            if ((random() & 255) == 0) b->side = (s8)-b->side;
            if (b->fireT) b->fireT--;
            s16 dx = (s16)(getPlayerHurtCX(t) - b->x);
            if (!b->fireT && fabs16(dx) < 150 && fabs16((s16)(getPlayerY(t) - b->y)) < 24) {
                shotFire(b, t);
                b->fireT = (u16)(BEE_FIRE_MIN + (random() & 127));
            }
            b->face = (dx < -12) ? 0 : ((dx > 12) ? 2 : 1);
        }

        // Golpes de las tortugas (la abeja vuela: banda a su altura).
        if (b->hitCd) b->hitCd--;
        if (b->flash) b->flash--;
        if (!b->hitCd) {
            for (u8 k = 0; k < nPl; k++) {
                if (!playerAttackHitsBand(pls[k], b->x, b->y, 14,
                                          (s16)-(b->z + 28), (s16)-(b->z - 6))) continue;
                b->hitCd = BEE_HIT_CD;
                b->flash = BEE_FLASH;
                b->x += (getPlayerHurtCX(pls[k]) < b->x) ? 10 : -10;
                XGM2_playPCMEx(mouser_hit_sfx, sizeof(mouser_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                if (--b->hp == 0) {
                    addPlayerScore(pls[k], 1);
                    sfxBoom(15);
                    SPR_releaseSprite(b->s);
                    b->s = SPR_addSprite(&sewer_mouser_boom, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
                    if (b->sh) { SPR_releaseSprite(b->sh); b->sh = NULL; }
                    if (!b->s) { b->st = BEE_OFF; break; }
                    SPR_setAutoAnimation(b->s, FALSE);
                    SPR_setDepth(b->s, (s16)(-b->y - 1));
                    b->st = BEE_BOOM; b->frame = 0; b->tick = 0;
                }
                break;
            }
            if (b->st != BEE_OUT && b->st != BEE_FLY) continue;
        }

        // Dibujo: helice girando, naranja con el golpe.
        if (++b->tick >= BEE_ANIM_T) { b->tick = 0; if (++b->frame >= 3) b->frame = 0; }
        u8 anim = (u8)(b->face + (((b->flash >> 1) & 1) ? 3 : 0));
        SPR_setAnimAndFrame(b->s, anim, b->frame);
        SPR_setPosition(b->s, (s16)(b->x - 16 - camX), (s16)(b->y - b->z - 30));
        SPR_setDepth(b->s, (s16)-b->y);
        if (b->sh) {
            SPR_setPosition(b->sh, (s16)(b->x - 16 - camX), (s16)(b->y - 6));
            SPR_setDepth(b->sh, SPR_MAX_DEPTH);
        }
    }
}

// (09/12) La puerta baja: cuadro k (6 px); el ultimo ya no tapa nada y se suelta.
static void capDoorFrame(u8 k) {
    if (k == cap.doorFr) return;
    cap.doorFr = k;
    if (!cap.door) return;
    if (k >= CAP_DOOR_FRAMES - 1) { SPR_releaseSprite(cap.door); cap.door = NULL; return; }
    SPR_setFrame(cap.door, k);
}

static void capsuleUpdate(s16 camX) {
    if (cap.st == CAP_OFF) return;
    s16 sx = (s16)(cap.x - CAP_W / 2 - camX);
    if (cap.st == CAP_DONE && (sx < -CAP_W - 16 || sx > SCREEN_W + 16)) {
        if (cap.s)     { SPR_releaseSprite(cap.s);     cap.s = NULL; }
        if (cap.door)  { SPR_releaseSprite(cap.door);  cap.door = NULL; }
        if (cap.inner) { SPR_releaseSprite(cap.inner); cap.inner = NULL; }
        return;
    }
    if (cap.s) {
        if (cap.pending) cap.pending = !capQueue(cap.wantAnim, cap.wantFr);
        else if ((cap.s->attribut & TILE_INDEX_MASK) != cap.vram) capQueue(cap.anim, cap.fr);
    }
    cap.t++;
    switch (cap.st) {
    case CAP_RUMBLE:                           // tiembla, la capsula todavia no se ve
        capDrillSfx();
        if (cap.t >= CAP_RUMBLE_T) {
            cap.st = CAP_EMERGE; cap.t = 0; cap.frame = 0;
            if (cap.s) SPR_setVisibility(cap.s, VISIBLE);
        }
        break;
    case CAP_EMERGE: {                         // sube: los 14 cuadros repartidos en CAP_RISE_T
        capDrillSfx();
        u16 fr = (u16)(((u32)cap.t * CAP_EMERGE_FR) / CAP_RISE_T);
        if (fr >= CAP_EMERGE_FR) fr = CAP_EMERGE_FR - 1;
        if (fr != cap.frame) { cap.frame = (u8)fr; capSetFrame(0, fr); }
        if (cap.t >= CAP_RISE_T) {
            cap.st = CAP_DOOR; cap.t = 0;      // el ultimo cuadro de la subida ya es la capsula cerrada
            if (cap.frame != CAP_EMERGE_FR - 1) { cap.frame = CAP_EMERGE_FR - 1; capSetFrame(0, CAP_EMERGE_FR - 1); }
        }
        break;
    }
    case CAP_DOOR:
    case CAP_RELEASE:
        if (cap.t < CAP_SHAKE_END) capDrillSfx();
        if (cap.t == CAP_SHAKE_END) {          // para el taladro y suena la puerta
            stageDrillShake(FALSE);
            XGM2_stopPCM(SOUND_PCM_CH3);
            XGM2_playPCMEx(capsule_door_sfx, sizeof(capsule_door_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        }
        if (cap.t == CAP_SLIDE_T0) {           // (09/12) empieza a bajar la puerta: la capsula pasa a la version sin puerta
            capSetFrame(1, 0);
            if (cap.inner) { SPR_setFrame(cap.inner, 0); SPR_setVisibility(cap.inner, VISIBLE); }
            if (cap.door)  { SPR_setFrame(cap.door, 0);  SPR_setVisibility(cap.door, VISIBLE); }
        }
        if (cap.t > CAP_SLIDE_T0 && cap.t <= CAP_OPEN_T)
            capDoorFrame((u8)((cap.t - CAP_SLIDE_T0) / CAP_DOOR_STEP_T));
        // Las abejas nacen adentro (de a una por cuadro: asi cada sprite entra en la VRAM) apenas arranca la puerta.
        // Si alguna no encontro lugar a tiempo, nace despues y sale directo (cap.burst ya esta en TRUE).
        if (cap.t >= CAP_SLIDE_T0 && cap.bees) {
            Bee* nb = beeSpawn((u8)(cap.nBees - cap.bees), (s16)(cap.x + CAP_DOOR_X), (s16)(cap.baseY - BEE_LANE0_DY + 2));
            if (nb) { cap.bees--; if (cap.burst) beeBurst(nb); }
        }
        if (cap.t >= CAP_OPEN_T && !cap.opened) {
            cap.st = CAP_RELEASE;
            cap.opened = TRUE;                 // (26/11)
            stageResumeMusic();                // (el arcade aca arranca su tema, el 66)
        }
        if (cap.st == CAP_RELEASE) {
            if (cap.nBees && cap.t >= CAP_BURST_T && !cap.burst) {
                // (09/12) Salen todas juntas: las que esperan adentro arrancan el abanico.
                cap.burst = TRUE;
                for (u16 i = 0; i < BEE_MAX; i++)
                    if (bees[i].st == BEE_STACK) beeBurst(&bees[i]);
            }
            // Sin abejas (Mega Mode: salen Bebop y Rocksteady) no hay nada que soltar.
            if (cap.nBees ? (cap.burst && cap.bees == 0) : TRUE) cap.st = CAP_DONE;
        }
        break;
    default:
        break;
    }
    // (09/11) Pegada al fondo: tiembla con el (stageShakeNow).
    const s16 shk = stageShakeNow();
    const s16 sy = (s16)(cap.baseY - CAP_TOP_DY);
    if (cap.s)     SPR_setPosition(cap.s,     (s16)(sx + shk), sy);
    if (cap.door)  SPR_setPosition(cap.door,  (s16)(sx + shk + 8), sy);
    if (cap.inner) SPR_setPosition(cap.inner, (s16)(sx + shk + 8), sy);
}

void ffxUpdate(Player** pls, u8 nPl, s16 camX, s16 laneTop, s16 laneBot) {
    capsuleUpdate(camX);
    beesUpdate(pls, nPl, camX, laneTop, laneBot);
    shotsUpdate(pls, nPl, camX);
}

bool ffxCapsuleOpened(void) { return cap.opened; }

u16 ffxAlive(void) {
    u16 n = 0;
    if (cap.st == CAP_RUMBLE || cap.st == CAP_EMERGE || cap.st == CAP_DOOR || cap.st == CAP_RELEASE) n++;
    for (u16 i = 0; i < BEE_MAX; i++) if (bees[i].st != BEE_OFF) n++;
    return n;
}

void ffxRelease(void) {
    for (u16 i = 0; i < LZ_N; i++) lzFree(i);
    if (cap.s)     { SPR_releaseSprite(cap.s);     cap.s = NULL; }
    if (cap.door)  { SPR_releaseSprite(cap.door);  cap.door = NULL; }
    if (cap.inner) { SPR_releaseSprite(cap.inner); cap.inner = NULL; }
    if (cap.st >= CAP_RUMBLE && cap.st <= CAP_DOOR) stageDrillShake(FALSE);
    cap.st = CAP_OFF;
    for (u16 i = 0; i < BEE_MAX; i++) beeFree(&bees[i]);
    for (u16 i = 0; i < SHOT_MAX; i++)
        if (shots[i].s) { SPR_releaseSprite(shots[i].s); shots[i].s = NULL; shots[i].on = FALSE; }
}

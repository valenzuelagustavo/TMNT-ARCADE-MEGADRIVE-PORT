// ===========================================================================
// level5_1.c - Scene 5: la AUTOPISTA (freeway) (26/09; arcade 12/10)
// ===========================================================================
// Tercer nivel con arte del proyecto del companero (Ray Project): la ruta con
// los edificios y el skyline de atras con parallax. Motor: stage_level.c en su
// variante con CAPA LEJANA:
//   - BG_A: la ruta (streameada, PAL0). Tiene 2369 tiles unicos, mas de los
//     que admite un IMAGE: va en el formato ancho de stage_bg (BIN de tiles y
//     mapa, ver tools/gen_level5_1.py). Su indice 0 es transparente: por los
//     huecos entre edificios se ve el skyline.
//   - BG_B: el skyline (bg_freeway_far_p0) a 1/3 de la camara, y en las
//     filas 0-3 el HUD con prioridad alta. (12/10) Va con PAL0: la imagen
//     ya trae los indices de la paleta de la ruta (tools/gen_level5_actors.py)
//     y PAL3 queda para el auto, las motos y los foot soldiers blancos.
//   - Color de fondo del VDP: el celeste del cielo (PAL0[4]).
//
// (12/10) GUION DEL ARCADE (gameplayARCADE/tmnt.avi, 830-1065 s; ver
// claude/autopista-arcade-oleadas-actores-12-10.md). La camara del arcade
// recorre 2058 px y la del port 1784: las X del video se escalan por 0,867.
// Ademas de las oleadas hay ACTORES (STAGE_SPECIAL en la tabla):
//   - AUTO (rojo / amarillo / azul) lleno de foot soldiers: cruza la ruta de
//     izquierda a derecha y los soldiers SALTAN de el mientras pasa; si el
//     auto se va y quedan, entran caminando por la izquierda. Atropella.
//   - MOTOS (2 o 3, una por carril): cruzan de izquierda a derecha y voltean
//     a la tortuga que pisan. Un golpe voltea al soldier (23/10).
//   - El del MISIL / la GOMA: un morado que entra por la derecha con el
//     misil (o la goma) arriba de la cabeza, se alinea, lo tira y pasa a ser
//     un morado comun. (13/10) La bomba cae en arco y explota en el piso (la
//     explosion de Baxter); la goma cae, parpadea en el piso y desaparece.
//   - SP_WAIT: espera que no quede nadie (los blancos y el auto/motos se
//     pisarian PAL3: SIEMPRE un SP_WAIT entre unos y otros).
//   - La PIZZA tirada en la ruta (cuadro 6560 del tramo) con su globo.
//   - (23/10) La BARRICADA del final: vallas con pinchos que cierran la ruta
//     (pared) y detras pilas de gomas de las que salen los de la goma.
//   - (23/10) Al de la MOTO un golpe lo voltea: muere y la moto sigue sola.
// El nivel termina con las oleadas limpias al llegar al final (sin jefe) y
// sigue la Scene 6 (la parte de las patinetas).
// Musica (01/10): "14 - Highway Blockade (Scene 3-1)" (music_freeway).
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "level5_1.h"          // pal_freeway, bg_freeway_*, fw_* (rescomp)
#include "level5_1_far.h"     // (14/11) fw_thr_*, fw_missile, fw_tire, fw_bomb_boom, fw_moto_alone, fw_tire_pile (FAR)
#include "pizza_far.h"        // (12/11) pizza_box: la caja de pizza de todos los niveles (PAL1, la de las tortugas)
#include "stage_level.h"
#include "enemy.h"             // ENEMY_TYPE_*, sprVramFits
#include "robot.h"             // (08/11) Roadkill Rodney (robot del latigo) del arcade
#include "enemies.h"           // explosion_sprite
#include "props_2_1.h"         // pizza_time_bubble
#include "audio.h"
#include "sfx_mix.h"
#include "boss_vo.h"            // (22/11) bossMusicSetBosses
#include "baxter.h"             // (22/11) baxterRat*: los Mousers que salen de la boca del jefe
#include "baxter_boom.h"        // (22/11) la explosion de la muerte del jefe
#include "mouser_boss.h"        // (22/11) jefe Mouser (Mega Mode)

#define SCREEN_W           320
#define LVL51_W            2104
#define LVL51_WALK_Y_MIN    112
#define LVL51_WALK_Y_MAX    216

static const SbgRaw road51 = {
    (const u32*) bg_freeway_tiles,
    (const u16*) bg_freeway_map,
    LVL51_W / 8, 28,
    &pal_freeway,
};

static s16 a16(s16 v) { return (v < 0) ? (s16)-v : v; }

// ===========================================================================
// ACTORES
// ===========================================================================
#define SP_WAIT        (STAGE_SPECIAL + 0)
#define SP_CAR_RED     (STAGE_SPECIAL + 1)
#define SP_CAR_BLUE    (STAGE_SPECIAL + 2)
#define SP_CAR_YELLOW  (STAGE_SPECIAL + 3)
#define SP_BIKES2      (STAGE_SPECIAL + 4)
#define SP_BIKES3      (STAGE_SPECIAL + 5)
#define SP_MISSILE     (STAGE_SPECIAL + 6)
#define SP_TIRE        (STAGE_SPECIAL + 7)
#define SP_RODNEY      (STAGE_SPECIAL + 8)   // (08/11) el robot del latigo (kind 53 del arcade)
#define SP_BIKES2W     (STAGE_SPECIAL + 9)   // (27/11) las motos de las oleadas de SOLO motos: se empinan
#define SP_BIKES3W     (STAGE_SPECIAL + 10)  //   a mitad de la carretera (ver bikesWheelie)

static void sfxHit(void) {
    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

// (16/10) Golpe de la tortuga a un foot soldier que no es Enemy (las motos y
// el de la bomba): el mismo "hit foot" que suena en damageEnemy.
static void sfxHitFoot(void) {
    XGM2_playPCMEx(hit_foot_sfx, sizeof(hit_foot_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

// --- Explosiones (la del TNT, PAL2) -----------------------------------------
#define BOOM_MAX     3
#define BOOM_T      42      // 7 frames de 6
static struct { Sprite* s; s16 x, y; u16 t; } boom[BOOM_MAX];

// (18/12) Si no hay VRAM de sprites para la explosion (64 tiles seguidos) en ese cuadro, queda PENDIENTE y se reintenta
// cada cuadro hasta BOOM_PEND_T (el misil, la goma y otro soldier liberan lugar y SPR_defragVRAM la junta): antes se
// perdia en silencio (con 2 jugadores casi nunca aparecia la explosion del misil).
#define BOOM_PEND_MAX  3
#define BOOM_PEND_T    120
static struct { s16 cx, feet; u8 t; bool on; } boomPend[BOOM_PEND_MAX];

static bool boomSpawn(s16 cx, s16 feet) {
    for (u16 i = 0; i < BOOM_MAX; i++) {
        if (boom[i].s) continue;
        if (!sprVramFits(explosion_sprite.maxNumTile)) return FALSE;
        boom[i].s = SPR_addSprite(&explosion_sprite, -64, -64, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!boom[i].s) return FALSE;
        boom[i].x = (s16)(cx - 32); boom[i].y = (s16)(feet - 60); boom[i].t = 0;
        SPR_setDepth(boom[i].s, SPR_MIN_DEPTH + 1);
        return TRUE;
    }
    return FALSE;
}

static void boomAt(s16 cx, s16 feet) {
    sfxBoom(15);
    if (boomSpawn(cx, feet)) return;
    for (u16 i = 0; i < BOOM_PEND_MAX; i++) {
        if (boomPend[i].on) continue;
        boomPend[i].on = TRUE; boomPend[i].cx = cx; boomPend[i].feet = feet; boomPend[i].t = 0;
        return;
    }
}

static void boomUpdate(s16 camX) {
    for (u16 i = 0; i < BOOM_MAX; i++) {
        if (!boom[i].s) continue;
        if (++boom[i].t >= BOOM_T) { SPR_releaseSprite(boom[i].s); boom[i].s = NULL; continue; }
        SPR_setPosition(boom[i].s, (s16)(boom[i].x - camX), (s16)(boom[i].y - stageCamY));
    }
    for (u16 i = 0; i < BOOM_PEND_MAX; i++) {
        if (!boomPend[i].on) continue;
        if (boomSpawn(boomPend[i].cx, boomPend[i].feet) || ++boomPend[i].t >= BOOM_PEND_T) boomPend[i].on = FALSE;
    }
}

// ---------------------------------------------------------------------------
// AUTO con foot soldiers (fw_car_l / fw_car_r: dos mitades de 96x104, una anim
// por color: 0 rojo, 1 amarillo; el azul es el rojo con otra paleta). Arcade (cuadros 1880-1990): entra por la izquierda, cruza la
// pantalla en ~100 frames y los soldiers saltan mientras pasa.
// ---------------------------------------------------------------------------
#define CAR_W          192
#define CAR_FEET       176     // borde de abajo del sprite (mundo)
#define CAR_Q          896     // 3,5 px/f
#define CAR_LEAP_GAP    20     // frames entre un salto y el siguiente
#define CAR_LEAP_X0     40     // saltan con el centro del auto en pantalla en 40..280
#define CAR_LEAP_X1    280
#define CAR_HIT_TOP     44     // franja de pies que atropella, sobre CAR_FEET
#define CAR_HIT_BOT      6
#define CAR_HIT_X0      10
#define CAR_HIT_X1     182
#define CAR_BARS         2
// (18/10) car_highway_sfx (0,96 s) suena UNA vez cuando el centro del auto
// cruza este X de pantalla: medio auto ya a la vista, y el golpe de sonido
// (fuerte al principio, se apaga) acompana la pasada por el medio.
#define CAR_SFX_X        0
enum { CAR_RED = 0, CAR_BLUE = 1, CAR_YELLOW = 2 };
// Los que saltan de cada auto (arcade): rojo 4 morados, azul 3 del martillo,
// amarillo 2 morados.
static const u8 carRiders[3]    = { 4, 3, 2 };
static const u8 carRiderType[3] = { ENEMY_TYPE_FOOT_SOLDIER, ENEMY_TYPE_FOOT_SOLDIER_HAMMER,
                                    ENEMY_TYPE_FOOT_SOLDIER };
// (27/11) Arte nuevo (res/images/lvl_5_freeway/carros e motos.png): la hoja trae SOLO el rojo
// (anim 0) y el amarillo (anim 1). El azul de los martilleros es la hoja del rojo con el rojo
// de la paleta (indices 10 y 11) pasado a azul: carStart arma esa paleta y la sube a PAL3.
static const u8 carAnim[3] = { 0, 0, 1 };
#define CAR_PAL_RED_HI   10
#define CAR_PAL_RED_LO   11
static u16 carPalBlue[16];
static struct {
    u8 on; u8 color; s16 x; u8 acc; Sprite* s[2];
    u8 left;        // los que todavia tienen que saltar
    u8 gap; u8 hitMask;
    u8 sfx;         // (18/10) ya sono car_highway_sfx en esta pasada
} car;

static void carRelease(void) {
    for (u16 k = 0; k < 2; k++) if (car.s[k]) { SPR_releaseSprite(car.s[k]); car.s[k] = NULL; }
}

static bool carStart(u8 color, s16 camX) {
    if (car.on || car.left) return FALSE;
    if (!sprVramFits((u16)(fw_car_l.maxNumTile + fw_car_r.maxNumTile))) return FALSE;
    const u16* carPal = fw_car_l.palette->data;
    if (color == CAR_BLUE) {
        memcpy(carPalBlue, carPal, sizeof(carPalBlue));
        carPalBlue[CAR_PAL_RED_HI] = RGB24_TO_VDPCOLOR(0x0000DA);
        carPalBlue[CAR_PAL_RED_LO] = RGB24_TO_VDPCOLOR(0x000091);
        carPal = carPalBlue;
    }
    PAL_setPalette(PAL3, carPal, DMA);
    car.s[0] = SPR_addSprite(&fw_car_l, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    car.s[1] = car.s[0] ? SPR_addSprite(&fw_car_r, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE)) : NULL;
    if (!car.s[0] || !car.s[1]) { carRelease(); return FALSE; }
    for (u16 k = 0; k < 2; k++) {
        SPR_setAutoAnimation(car.s[k], FALSE);
        SPR_setAnimAndFrame(car.s[k], carAnim[color], 0);
        SPR_setDepth(car.s[k], (s16)(-CAR_FEET - 8));
    }
    car.on = 1; car.color = color; car.x = (s16)(camX - CAR_W); car.acc = 0;
    car.left = carRiders[color]; car.gap = CAR_LEAP_GAP; car.hitMask = 0;
    car.sfx = 0;
    return TRUE;
}

static void carUpdate(Player** pls, u8 nPl, s16 camX) {
    if (car.on) {
        u16 t = (u16)(car.acc + CAR_Q);
        car.acc = (u8)(t & 0xFF);
        car.x = (s16)(car.x + (s16)(t >> 8));
        // Los soldiers saltan del auto.
        s16 sc = (s16)(car.x + CAR_W / 2 - camX);
        if (!car.sfx && sc >= CAR_SFX_X) {
            car.sfx = 1;
            XGM2_playPCMEx(car_highway_sfx, sizeof(car_highway_sfx),
                           SOUND_PCM_CH3, 13, TRUE, FALSE);
        }
        if (car.gap) car.gap--;
        // (20/12) Con 2 jugadores NO saltan del auto: con 2 tortugas + soldiers + el auto no alcanza la VRAM y el soldier del salto
        // salia a medio cargar (se veia un cuadro suelto del morado debajo). Los que quedan entran caminando por la izquierda
        // cuando el auto ya se fue (la rama de abajo), asi que no se pierde ninguno.
        if (car.left && !car.gap && nPl < 2 && sc >= CAR_LEAP_X0 && sc <= CAR_LEAP_X1) {
            s16 lx = (s16)(car.x + 50 + (s16)(random() % 90));
            s16 ly = (s16)(CAR_FEET - 10 + (s16)(random() % 30));
            if (stageSpawnEnemyAt(carRiderType[car.color], STAGE_JUMP_IN, lx, ly)) {
                car.left--;
                car.gap = CAR_LEAP_GAP;
            }
        }
        // Atropella.
        for (u8 k = 0; k < nPl; k++) {
            if (car.hitMask & (1 << k)) continue;
            if (!playerCanBeHit(pls[k])) continue;
            s16 py = getPlayerY(pls[k]);
            if (py < CAR_FEET - CAR_HIT_TOP || py > CAR_FEET + CAR_HIT_BOT) continue;
            s16 hx = getPlayerHurtCX(pls[k]);
            if (hx < car.x + CAR_HIT_X0 || hx > car.x + CAR_HIT_X1) continue;
            playerHitBarsKnockdown(pls[k], (s16)(car.x + CAR_W / 2), CAR_BARS);
            sfxHit();
            car.hitMask |= (u8)(1 << k);
        }
        if (car.x > camX + SCREEN_W + 8) { carRelease(); car.on = 0; }
        else {
            for (u16 k = 0; k < 2; k++)
                SPR_setPosition(car.s[k], (s16)(car.x + k * 96 - camX),
                                (s16)(CAR_FEET - 104 - stageCamY));
        }
    } else if (car.left) {
        // El auto ya se fue: los que quedaban entran caminando por la izquierda.
        if (stageSpawnEnemyAt(carRiderType[car.color], -1, 0, 0)) car.left--;
    }
}

// ---------------------------------------------------------------------------
// MOTOS (fw_moto, 120x64, PAL3). Comparten los tiles: la primera los sube a
// la VRAM y las demas apuntan ahi (sin subir nada). La primera no se suelta
// hasta que terminan todas (si explota, se esconde).
// ---------------------------------------------------------------------------
#define BIKE_MAX        3
#define BIKE_W        120
#define BIKE_H         64
#define BIKE_Q       1024      // 4 px/f
#define BIKE_HIT_DY    10
#define BIKE_HIT_DX    44      // contra el centro de la moto
#define BIKE_BARS       2
#define BIKE_HALF_W    40      // la parte que se le puede pegar
#define BIKE_BODY_H    50
// (23/10) Gustavo: un golpe ya NO la hace explotar. El foot soldier MUERE
// (la muerte del morado: sale volando, cae y explota, foot_soldier anim
// ENEMY_ANIM_EXPLODE, PAL2) y la moto sigue SOLA (fw_moto_alone, PAL3, tiles
// propios: a.s) hasta salir de la pantalla. Sola sigue atropellando. Si no hay
// VRAM para la moto sola, desaparece (como antes, pero sin explosion).
static struct {
    u8 on; s16 x, y; u8 acc; Sprite* s; u8 hitMask;
    u8 alone; Sprite* a;          // (23/10) sin el soldier
    u8 wh;                        // (27/11) la moto esta EMPINADA (anim 1 de fw_moto_ww)
    u8 hurt;                      // (30/11) le pegaron al soldier (puede faltar la VRAM para el cambio: se reintenta)
    u8 riderPend;                 // (30/11) falta lanzar al soldier que cae y explota
    s16 hx;                       // (30/11) donde esta el soldier (centro, mundo) cuando le pegaron
} bike[BIKE_MAX];
static u8 bikesOn;
static u16 bikeIdx0;              // tiles de la primera moto (las otras apuntan ahi)
static bool bikeSfx;              // (30/11) ya sono el motor de esta tanda de motos

// --- (27/11) Las motos se empinan ("willie") --------------------------------
// Solo en las oleadas de SOLO motos (SP_BIKES2W / SP_BIKES3W). Esas motos usan fw_moto_ww: UN
// sprite de 136x96 con dos animaciones (0 = moto normal, 1 = empinada), asi que empinarse es solo
// cambiar de animacion (nada de pedir VRAM en medio del juego: antes se quedaban sin dibujar
// cuando habia una explosion a la vez, y 3 empinadas de 12 sprites de VDP pasaban de los 80).
// Cuando la que viene primero llega a la mitad de la pantalla, TODAS las que siguen con su
// soldier se empinan y siguen asi hasta salir. Si le pegan a una empinada, el soldier cae y la
// moto sigue sola, ya con las ruedas abajo (fw_moto_alone). La celda es 13 px mas ancha a la
// izquierda que la de fw_moto (el arte de la empinada es mas largo): se dibuja BIKE_WH_DX px a la
// izquierda, asi la moto normal queda donde siempre.
#define BIKE_WW_H        96
#define BIKE_WH_DX      -10
#define BIKE_WH_X       150    // centro de la moto en pantalla en que se empinan
#define RIDER_DX_WH       7    // centro del soldier en la empinada (px desde el borde izq. de la moto normal)
static bool bikeWheelieWave;   // esta oleada se empina (usa fw_moto_ww)
static bool bikeWheelied;      // ya se empinaron

// --- (23/10) El soldier que se cae de la moto ---------------------------------
#define RIDER_DX        42      // centro del soldier en la moto (px desde su borde izq)
#define RIDER_FALL_T    48      // los 6 frames x 8 de la muerte del morado
#define RIDER_PUSH_T    16      // los primeros cuadros vuela hacia atras...
#define RIDER_PUSH_Q   384      // ... a 1,5 px/f (Q8)
static struct { Sprite* s; s16 x, y; u16 t; s8 dir; u8 acc; } rider[BIKE_MAX];

static bool riderFall(s16 cx, s16 feet, s8 dir) {      // (30/11) FALSE = sin VRAM: el que llama reintenta
    for (u16 i = 0; i < BIKE_MAX; i++) {
        if (rider[i].s) continue;
        if (!sprVramFits(foot_soldier.maxNumTile)) return FALSE;
        rider[i].s = SPR_addSprite(&foot_soldier, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!rider[i].s) return FALSE;
        SPR_setAnim(rider[i].s, ENEMY_ANIM_EXPLODE);
        SPR_setAnimationLoop(rider[i].s, FALSE);
        rider[i].x = (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2);
        rider[i].y = feet;
        rider[i].t = 0;
        rider[i].dir = dir;
        rider[i].acc = 0;
        SPR_setDepth(rider[i].s, (s16)(-feet - 1));
        return TRUE;
    }
    return FALSE;
}

static void riderUpdate(s16 camX) {
    for (u16 i = 0; i < BIKE_MAX; i++) {
        if (!rider[i].s) continue;
        if (++rider[i].t >= RIDER_FALL_T) { SPR_releaseSprite(rider[i].s); rider[i].s = NULL; continue; }
        if (rider[i].t <= RIDER_PUSH_T) {
            u16 q = (u16)(rider[i].acc + RIDER_PUSH_Q);
            rider[i].acc = (u8)(q & 0xFF);
            rider[i].x = (s16)(rider[i].x + rider[i].dir * (s16)(q >> 8));
        }
        SPR_setPosition(rider[i].s, (s16)(rider[i].x - camX),
                        (s16)(rider[i].y - ENEMY_FOOT_OFFSET_PURPLE - stageCamY));
    }
}

static void riderReleaseAll(void) {
    for (u16 i = 0; i < BIKE_MAX; i++)
        if (rider[i].s) { SPR_releaseSprite(rider[i].s); rider[i].s = NULL; }
}

static void bikesRelease(void) {
    for (s16 i = BIKE_MAX - 1; i >= 0; i--) {
        if (bike[i].a) { SPR_releaseSprite(bike[i].a); bike[i].a = NULL; }
        if (bike[i].s) { SPR_releaseSprite(bike[i].s); bike[i].s = NULL; }
        bike[i].on = 0;
        bike[i].alone = 0;
        bike[i].hurt = 0; bike[i].riderPend = 0;
    }
    bikesOn = 0;
    sprVramReserve = 0;                // (30/11) ver bikeResolve
}

// (23/10) Le pegaron al de la moto: la moto sigue sola. FALSE = no hay VRAM
// para la moto sola (desaparece).
static bool bikeGoAlone(u16 i) {
    if (!sprVramFits(fw_moto_alone.maxNumTile)) return FALSE;
    Sprite* a = SPR_addSprite(&fw_moto_alone, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (!a) return FALSE;
    SPR_setAutoAnimation(a, FALSE);
    SPR_setDepth(a, (s16)-bike[i].y);
    bike[i].a = a;
    bike[i].alone = 1;
    // La primera tiene los tiles de las otras: se esconde, no se suelta.
    if (i == 0) SPR_setVisibility(bike[i].s, HIDDEN);
    else if (bike[i].s) { SPR_releaseSprite(bike[i].s); bike[i].s = NULL; }
    return TRUE;
}

// (30/11) Reporte de testers: en la oleada del auto amarillo + 2 motos los motoqueros "desaparecian" al pegarles
// (con patada voladora o sin ella) en vez de caer y explotar. Con el auto (256 tiles) y sus soldiers la VRAM de
// sprites esta casi llena: ni el soldier que cae (foot_soldier, 56) ni la moto sola (fw_moto_alone, 84) entraban, riderFall
// fallaba en silencio y bikeGoAlone mandaba la moto a "dead". Ahora el golpe queda anotado (hurt: suena, suma
// el punto y ya no se vuelve a pegar) y el cambio (moto sola + soldier que cae) se hace en cuanto hay VRAM para
// los dos, a la vez, sin que se vea el soldier doble; mientras tanto la moto sigue su camino y sprVramReserve
// (ver bikesUpdate) frena nuevas altas de sprites para que se junte lo que falta.
static void bikeResolve(u16 i) {
    u16 rsv = sprVramReserve;
    sprVramReserve = 0;                       // lo pedido es de ESTE cambio
    if (!bike[i].alone && SPR_getFreeVRAM() >= (u16)(fw_moto_alone.maxNumTile + foot_soldier.maxNumTile))
        bikeGoAlone(i);
    if (bike[i].alone && bike[i].riderPend && riderFall(bike[i].hx, bike[i].y, -1)) bike[i].riderPend = 0;
    sprVramReserve = rsv;
}

static bool bikesStart(u8 n, s16 camX, bool wheelie) {
    if (bikesOn) return FALSE;
    const SpriteDefinition* def = wheelie ? &fw_moto_ww : &fw_moto;
    if (!sprVramFits(def->maxNumTile)) return FALSE;
    PAL_setPalette(PAL3, fw_car_l.palette->data, DMA);
    static const s16 laneY[BIKE_MAX] = { 146, 178, 210 };
    static const s16 lag[BIKE_MAX]   = { 0, 56, 24 };
    u16 base = 0;
    for (u16 i = 0; i < n; i++) {
        s16 y = (n == 2) ? laneY[i * 2] : laneY[i];
        if (i == 0) {
            bike[i].s = SPR_addSprite(def, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (!bike[i].s) return FALSE;
            base = (u16)(bike[i].s->attribut & TILE_INDEX_MASK);
        } else {
            bike[i].s = SPR_addSpriteEx(def, -128, -128,
                                        TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, base),
                                        SPR_FLAG_AUTO_VISIBILITY);
            if (!bike[i].s) continue;
        }
        SPR_setAutoAnimation(bike[i].s, FALSE);
        bike[i].on = 1; bike[i].y = y; bike[i].acc = 0; bike[i].hitMask = 0;
        bike[i].alone = 0; bike[i].a = NULL; bike[i].wh = 0;
        bike[i].hurt = 0; bike[i].riderPend = 0; bike[i].hx = 0;
        bike[i].x = (s16)(camX - BIKE_W - lag[i]);
        SPR_setDepth(bike[i].s, (s16)-y);
    }
    bikesOn = 1;
    bikeWheelieWave = wheelie; bikeWheelied = FALSE;
    bikeSfx = FALSE;
    return TRUE;
}

// Las motos pasan a la animacion 1 (empinada). La dueña de los tiles tambien, aunque ya no se vea
// (a una escondida SGDK no le sube los tiles: se suben a mano).
static void bikesWheelie(void) {
    bikeWheelied = TRUE;
    for (u16 i = 0; i < BIKE_MAX; i++) {
        if (!bike[i].s) continue;
        SPR_setAnim(bike[i].s, 1);
        bike[i].wh = (bike[i].on && !bike[i].alone) ? 1 : 0;
    }
    // SGDK aplica el cambio de cuadro diferido (s->frame todavia es el viejo) y a la dueña escondida
    // no le sube nada: los tiles de la empinada se suben a mano, de una vez, asi llegan junto con
    // la tabla de sprites nueva (si no se ven 6+ cuadros las motos armadas con los tiles viejos).
    if (bike[0].s)
        VDP_loadTileSet(fw_moto_ww.animations[1]->frames[0]->tileset,
                        (u16)(bike[0].s->attribut & TILE_INDEX_MASK), DMA_QUEUE);
}

static void bikesUpdate(Player** pls, u8 nPl, s16 camX) {
    if (!bikesOn) return;
    // (12/10) Si SPR_defragVRAM mudo la primera moto (VRAM automatica), las
    // otras, que apuntan a sus tiles, la siguen.
    // Si la primera ya esta escondida SGDK no le vuelve a subir los tiles:
    // se suben a mano.
    if (bikeWheelieWave && !bikeWheelied) {
        s16 lead = -32000;                           // la que viene primero (la de mas a la derecha)
        for (u16 i = 0; i < BIKE_MAX; i++)
            if (bike[i].on && bike[i].x > lead) lead = bike[i].x;
        if (lead + BIKE_W / 2 - camX >= BIKE_WH_X) bikesWheelie();
    }
    if (bike[0].s) {
        u16 idx = bike[0].s->attribut & TILE_INDEX_MASK;
        if (idx != bikeIdx0 && !bike[0].on && bike[0].s->frame)
            VDP_loadTileSet(bike[0].s->frame->tileset, idx, DMA_QUEUE);
        bikeIdx0 = idx;
        for (u16 i = 1; i < BIKE_MAX; i++)
            if (bike[i].s && (bike[i].s->attribut & TILE_INDEX_MASK) != idx)
                SPR_setVRAMTileIndex(bike[i].s, idx);
    }
    bool any = FALSE;
    for (u16 i = 0; i < BIKE_MAX; i++) {
        if (!bike[i].on) continue;
        u16 t = (u16)(bike[i].acc + BIKE_Q);
        bike[i].acc = (u8)(t & 0xFF);
        bike[i].x = (s16)(bike[i].x + (s16)(t >> 8));
        s16 cx = (s16)(bike[i].x + BIKE_W / 2);
        // (30/11) El motor suena UNA vez por tanda, cuando la primera moto empieza a entrar en pantalla (reporte de
        // testers: las motos no tenian sonido). CH2 prio 13: ni las explosiones (12) ni los disparos (11) lo cortan; las
        // voces (15) si. Si CH2 esta ocupado, CH3 con la prioridad del auto (14).
        if (!bikeSfx && bike[i].x + BIKE_W >= camX) {
            bikeSfx = TRUE;
            if (!XGM2_playPCMEx(motorcycle_sfx, sizeof(motorcycle_sfx), SOUND_PCM_CH2, 13, TRUE, FALSE))
                XGM2_playPCMEx(motorcycle_sfx, sizeof(motorcycle_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
        }
        // (23/10) Un golpe voltea al soldier: muere y la moto sigue sola. (30/11) Sin VRAM se reintenta (bikeResolve).
        bool dead = FALSE;
        for (u8 k = 0; k < nPl && !bike[i].hurt; k++) {
            if (!playerAttackHitsBox(pls[k], cx, bike[i].y, BIKE_HALF_W, BIKE_BODY_H)) continue;
            sfxHitFoot();
            addPlayerScore(pls[k], 1);
            bike[i].hurt = 1;
            bike[i].riderPend = 1;
            bike[i].hx = (s16)(bike[i].x + (bike[i].wh ? RIDER_DX_WH : RIDER_DX));
            break;
        }
        if (bike[i].hurt && (!bike[i].alone || bike[i].riderPend)) bikeResolve(i);
        if (!dead) {
            for (u8 k = 0; k < nPl; k++) {
                if (bike[i].hitMask & (1 << k)) continue;
                if (!playerCanBeHit(pls[k])) continue;
                if (a16((s16)(getPlayerY(pls[k]) - bike[i].y)) > BIKE_HIT_DY) continue;
                if (a16((s16)(getPlayerHurtCX(pls[k]) - cx)) > BIKE_HIT_DX) continue;
                playerHitBarsKnockdown(pls[k], cx, BIKE_BARS);
                sfxHit();
                bike[i].hitMask |= (u8)(1 << k);
            }
        }
        if (dead || bike[i].x > camX + SCREEN_W + 8) {
            bike[i].on = 0;
            if (bike[i].a) { SPR_releaseSprite(bike[i].a); bike[i].a = NULL; }
            // La primera tiene los tiles de todas: se esconde, no se suelta.
            if (i == 0) SPR_setVisibility(bike[i].s, HIDDEN);
            else if (bike[i].s) { SPR_releaseSprite(bike[i].s); bike[i].s = NULL; }
            continue;
        }
        any = TRUE;
        Sprite* bs = bike[i].alone ? bike[i].a : bike[i].s;
        if (bs) {
            bool ww = bikeWheelieWave && (bs == bike[i].s);  // fw_moto_ww: celda de 136x96, corrida a la izquierda
            SPR_setPosition(bs, (s16)(bike[i].x - camX + (ww ? BIKE_WH_DX : 0)),
                            (s16)(bike[i].y - (ww ? BIKE_WW_H : BIKE_H) - stageCamY));
        }
    }
    {   // (30/11) lo que falta para el cambio de las motos golpeadas: se reserva para que se junte
        u16 need = 0;
        for (u16 i = 0; i < BIKE_MAX; i++) {
            if (!bike[i].on || !bike[i].hurt) continue;
            if (!bike[i].alone) need = (u16)(fw_moto_alone.maxNumTile + foot_soldier.maxNumTile);
            else if (bike[i].riderPend && need < foot_soldier.maxNumTile) need = foot_soldier.maxNumTile;
        }
        sprVramReserve = need;
    }
    if (!any) bikesRelease();
}

// ---------------------------------------------------------------------------
// (23/10) La BARRICADA del final: dos vallas con pinchos (fw_valla, PAL0, la
// paleta de la ruta) y detras dos pilas de gomas (fw_tire_pile, PAL2). Las
// vallas CIERRAN la ruta: desde END_WALL_X la franja caminable es pared
// (lvl51WalkTop), asi nadie pasa al otro lado. De cada pila sale uno de los de
// la GOMA (la oleada O): agarra una y la pila pasa de tres gomas a dos.
// Aparecen cuando la camara se acerca al final y quedan hasta que termina el
// nivel. Una valla apunta a los tiles de la otra (100 tiles); si
// SPR_defragVRAM la muda, la sigue.
// (01/11) Quien TIENE los tiles (VALLA_OWNER) tiene que ser la que aparece
// PRIMERO en pantalla: SGDK sube los tiles de un sprite recien cuando se ve
// (SPR_FLAG_AUTO_VISIBILITY), y la que apunta a ellos (VALLA_FOLLOW) se dibuja
// con lo que haya en esa VRAM. Antes la duenia era la de x = 1992 y la que
// apuntaba, la de x = 1976, que entra 16 px de camara antes: ahi salian
// pedazos del HUD (los marcos "1UP / 2UP") tirados sobre la ruta.
// ---------------------------------------------------------------------------
#define END_WALL_X     1976     // pies: de aca a la derecha es pared
#define END_SHOW_CAM   (END_WALL_X - SCREEN_W - 24)
#define VALLA_N           2
#define VALLA_OWNER       1     // (01/11) x = 1976: la que entra primero; tiene los tiles
#define VALLA_FOLLOW      0     //       x = 1992: apunta a los tiles de la duenia
#define VALLA_W          96
#define VALLA_H         104
#define VALLA_BASE_DY     6     // la base de las patas, un poco arriba del borde
#define PILE_N            2
#define PILE_W           56
#define PILE_H           80
static const s16 vallaX[VALLA_N] = { 1992, 1976 };    // borde izquierdo (mundo)
static const s16 vallaB[VALLA_N] = {  164,  216 };    // borde de abajo (mundo)
static const s16 pileX[PILE_N]   = { 2044, 2040 };    // detras de cada valla
static const s16 pileFeet[PILE_N] = { 150,  202 };
static Sprite* valla[VALLA_N];
static Sprite* pile[PILE_N];
static u8      pileUsed[PILE_N];

static u8 lvl51WalkTop[LVL51_W / 8];

static void endRelease(void) {
    // (01/11) Primero la que apunta, despues la duenia de los tiles.
    if (valla[VALLA_FOLLOW]) { SPR_releaseSprite(valla[VALLA_FOLLOW]); valla[VALLA_FOLLOW] = NULL; }
    if (valla[VALLA_OWNER])  { SPR_releaseSprite(valla[VALLA_OWNER]);  valla[VALLA_OWNER]  = NULL; }
    for (u16 j = 0; j < PILE_N; j++)
        if (pile[j]) { SPR_releaseSprite(pile[j]); pile[j] = NULL; }
}

// (22/11) MEGA MODE: al final de la autopista sale el jefe Mouser (mouser_boss.c). Para dejar VRAM libre no se
// muestran la barricada (vallas) ni las pilas de gomas; la pared invisible (lvl51WalkTop) sigue donde estaba.
static bool mouserMode(void) { return (bool)(dificultad != DIFICULTAD_ARCADE); }

static void endUpdate(s16 camX) {
    if (camX < END_SHOW_CAM) return;
    if (mouserMode()) return;
    if (!valla[VALLA_OWNER] && sprVramFits(fw_valla.maxNumTile)) {
        valla[VALLA_OWNER] = SPR_addSprite(&fw_valla, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
        if (valla[VALLA_OWNER]) SPR_setAutoAnimation(valla[VALLA_OWNER], FALSE);
    }
    if (valla[VALLA_OWNER]) {
        u16 idx = valla[VALLA_OWNER]->attribut & TILE_INDEX_MASK;
        if (!valla[VALLA_FOLLOW]) {
            valla[VALLA_FOLLOW] = SPR_addSpriteEx(&fw_valla, -128, -128,
                                       TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, idx),
                                       SPR_FLAG_AUTO_VISIBILITY);
            if (valla[VALLA_FOLLOW]) SPR_setAutoAnimation(valla[VALLA_FOLLOW], FALSE);
        } else if ((valla[VALLA_FOLLOW]->attribut & TILE_INDEX_MASK) != idx) {
            SPR_setVRAMTileIndex(valla[VALLA_FOLLOW], idx);
        }
    }
    for (u16 j = 0; j < PILE_N; j++) {
        if (!pile[j]) {
            if (!sprVramFits(fw_tire_pile.maxNumTile)) continue;
            pile[j] = SPR_addSprite(&fw_tire_pile, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (!pile[j]) continue;
            SPR_setAutoAnimation(pile[j], FALSE);
        }
        SPR_setFrame(pile[j], pileUsed[j] ? 1 : 0);
        SPR_setPosition(pile[j], (s16)(pileX[j] - camX), (s16)(pileFeet[j] - PILE_H - stageCamY));
        SPR_setDepth(pile[j], (s16)-pileFeet[j]);
    }
    for (u16 k = 0; k < VALLA_N; k++) {
        if (!valla[k]) continue;
        SPR_setPosition(valla[k], (s16)(vallaX[k] - camX), (s16)(vallaB[k] - VALLA_H - stageCamY));
        SPR_setDepth(valla[k], (s16)-(vallaB[k] - VALLA_BASE_DY));
    }
}

// La pila de la que sale el proximo de la goma (-1 = ya salieron de todas).
static s16 pileTake(void) {
    for (u16 j = 0; j < PILE_N; j++)
        if (!pileUsed[j]) { pileUsed[j] = 1; return (s16)j; }
    return -1;
}

// ---------------------------------------------------------------------------
// El del MISIL / la GOMA (08/11, como el arcade: kind 56 / 6A): el cuerpo (fw_thr_body)
// y el objeto (fw_thr_rocket / fw_thr_tire) son DOS sprites; el objeto va en la
// mano con el desplazamiento de la ROM y desaparece al tirarlo (ahi nace el
// proyectil). (arcade cuadros 2650-2830 y 13530-13620). Entra con la cosa arriba de la cabeza, se alinea,
// la tira y pasa a ser un morado comun (stageSpawnEnemyAt STAGE_IN_PLACE).
// ---------------------------------------------------------------------------
#define THR_MAX          2
// (02/12) El cuerpo ya no es fw_thr_body (rip del arcade, con otra combinacion de colores): es el foot soldier
// MORADO de la hoja comun (foot_soldier, fila ENEMY_ANIM_MISSILE = bomba sobre la cabeza), en su misma paleta.
// Celda de 104 (pies en la fila 96, como los enemigos). A diferencia del resto de la hoja, la fila MISSILE mira a la
// IZQUIERDA (igual que el cuerpo del arcade): se espeja con dir > 0 (08/12: antes estaba al reves). El objeto es el sprite
// aparte (fw_thr_rocket / fw_thr_tire, arte mirando a la izquierda) y va apoyado en las manos del soldado.
#define THR_BW         104     // celda del cuerpo (pies en la fila THR_BFEET)
#define THR_BFEET       96
// Mano (el guante dorado, el mas alto) de la tortuga-foot en cada cuadro de MISSILE (0-2 marcha, 3 apunta): X respecto
// de los pies con el arte tal cual (mira a la izquierda, como el del objeto) y alto sobre los pies.
static const s8 thrHandXL[4] = { 5, 13, 11, -3 };
static const u8 thrHandUp[4] = { 65,  63,  64, 69 };
// Objeto respecto de la mano (los mismos corrimientos que tenia con el cuerpo del arcade): misil en marcha / apuntando, goma ídem.
// (08/12) El misil ya no trae brazos (tools/strip_rocket_arms.py): su borde de abajo apoya en las dos manos del soldado
// (la dorada y la oscura, ~16 px a su izquierda), centrado entre ellas.
#define THR_ROCKET_DX   (-41)
#define THR_ROCKET_DY     13
#define THR_ROCKET_AIM_DX (-37)
#define THR_ROCKET_AIM_DY  16
#define THR_TIRE_DX     (-43)
#define THR_TIRE_DY       47
#define THR_TIRE_AIM_DX (-39)
#define THR_TIRE_AIM_DY   51
// Objeto en la mano, mirando a la izquierda (ROM): borde izquierdo (ox) y borde de
// ARRIBA (oy sobre los pies) de su celda (misil 64x32, goma 64x64).
#define THR_OBJ_W       64
#define THR_ROCKET_OX  (-24)
#define THR_ROCKET_OY    74    // el 2do cuadro de la marcha: 73
#define THR_ROCKET_AIM_OX (-40)
#define THR_ROCKET_AIM_OY 82
#define THR_TIRE_OX    (-24)
#define THR_TIRE_OY      98
#define THR_TIRE_THR_OX (-48)
#define THR_TIRE_THR_OY 102
#define THR_WALK_Q     256     // 1 px/f
#define THR_LANE_Q     160
#define THR_RANGE      120     // tira con la tortuga a esto o menos ...
#define THR_ALIGN_DY     4     // ... en su carril
#define THR_WALK_MAX   240     // o a los 4 s caminando
#define THR_AIM_T        6     // antes de soltar: apunta (la ROM: 16 ticks y 4 de apuntar)
#define THR_THROW_T     28     // 10 de espera + E0, F0 y vacio, 6 ticks cada uno (anim throw_low)
#define THR_RELEASE_T   10
#define THR_HP           2
#define THR_HIT_CD      14
#define THR_HALF_W      16
#define THR_BODY_H      70
#define THR_BANIM_CARRY  0
#define THR_BANIM_AIM    1
#define THR_BANIM_THROW  2
#define THR_BANIM_WALK   3
// (20/12) THR_HURT: golpeado con el objeto en la mano (o despues de tirarlo): hace la pose de golpe y pasa a THR_DONE.
enum { THR_OFF = 0, THR_WALK, THR_THROW, THR_DONE, THR_HURT };
#define THR_HURT_T      16
static struct {
    u8 st, kind; s16 x, y; s8 dir; u16 t; u8 accX, accY, hp, cd; Sprite* s; Sprite* o;
    s16 aimX;                    // (13/10) x de la tortuga: ahi apunta la bomba
} thr[THR_MAX];
// (20/12) Dos foot soldiers del misil se alineaban en el mismo punto y tiraban a la vez: las dos bombas caian en el mismo
// lugar y el mismo cuadro y explotaban juntas (la explosion grande es de a una y pide mucha VRAM: se veia solo la chica o
// ninguna). Ahora (1) cada uno se planta a OTRA distancia y en OTRO carril de la tortuga (por casillero), y (2) la bomba
// se suelta recien pasado THR_ROCKET_GAP cuadros de la anterior: la primera explota (SHOT_FLIGHT = 36 cuadros) y su
// explosion dura BIGBOOM_FRAMES x BIGBOOM_TICKS = 32, asi que la siguiente explota despues de que termino. Mientras
// espera, el soldier queda apuntando.
#define THR_ROCKET_GAP  36
static const u8 thrRange[THR_MAX] = { THR_RANGE, 80 };   // distancia de tiro por casillero
static const s8 thrLane[THR_MAX]  = { -10, 10 };         // desvio de carril respecto de la tortuga (la bomba cae a <= 16)
static u8 thrRocketGap;                                  // cuadros hasta que otra bomba puede soltarse

// Proyectiles (13/10, como el arcade): los dos salen de la mano y caen en un
// arco (parabola en z, Q8). La BOMBA cae donde estaba la tortuga y al tocar
// el piso explota (la explosion de Baxter, ver bigBoom): ahi pega. La GOMA
// pega mientras vuela; al tocar el piso parpadea y desaparece, sin rebotar.
#define SHOT_MAX         3
#define SHOT_Z0         48      // altura de la mano
#define SHOT_VZ0       384      // 1,5 px/f hacia arriba (Q8)
#define SHOT_G          40      // gravedad (Q8 por frame)
#define SHOT_FLIGHT     36      // frames hasta el piso con esos valores
#define SHOT_DIST_MIN   40
#define SHOT_DIST_MAX  150
#define TIRE_VX_Q      640      // 2,5 px/f: la goma no apunta
#define TIRE_GROUND_T   32      // parpadea en el piso y se va
#define SHOT_HIT_DX     22
#define SHOT_HIT_DY     10
#define SHOT_BARS        2
#define BOMB_HIT_DX     40      // el radio de la explosion
#define BOMB_HIT_DY     16
#define BOMB_HIT_Z      40
static struct {
    u8 on, kind, ground; s16 x, y; s8 dir; u16 vxq; u8 acc; u16 t;
    s32 zq; s16 vzq; Sprite* s;
    u8 drop;                     // (20/12) lo soltó un soldier golpeado: cae en el lugar y no lastima
} shot[SHOT_MAX];

// --- La explosion de la bomba: la de Baxter (fw_bomb_boom, PAL2) ------------
// (20/12) Ahora SOLO la mitad de arriba (ver bigBoomAt): el cuarto 0 (arriba-izq, anim 0) y su espejo (cuarto 1). Si SPR_defragVRAM
// muda al dueno, el espejo lo sigue (bigBoomUpdate). Una a la vez; si hay otra en curso o no hay VRAM, sale la explosion chica.
// Cuartos: 0 arriba-izq, 1 arriba-der, 2 abajo-izq, 3 abajo-der.
#define BIGBOOM_FRAMES   8
#define BIGBOOM_TICKS    4      // 8 x 4 = ~0,5 s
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
                                TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE,
                                               m->attribut & TILE_INDEX_MASK), 0);
    if (!s) return NULL;
    SPR_setAnimAndFrame(s, (s16)anim, 0);
    SPR_setHFlip(s, hf);
    SPR_setVFlip(s, vf);
    return s;
}

// (20/12) Solo la MITAD DE ARRIBA de la explosion de Baxter (como la del misil del skate, level6_1.c halfBoomAt): el cuarto
// superior izquierdo (anim 0 de fw_bomb_boom, 64 tiles) y su espejo horizontal = 2 sprites en vez de 4, y nunca pide los 128
// tiles de antes (el pico que dejaba sin VRAM al soldier que entraba o a la segunda explosion en 2P). El borde plano de
// abajo queda en el piso (cy = feet: y0 = cy - 64).
static void bigBoomAt(s16 cx, s16 feet) {
    const u16 T = fw_bomb_boom.maxNumTile;
    if (bigBoom.s[0] || !sprVramFits(T)) { boomAt(cx, feet); return; }
    Sprite** sp = bigBoom.s;
    sp[0] = bigBoomMaster(0);
    if (!sp[0]) { boomAt(cx, feet); return; }
    sfxBoom(15);
    sp[1] = bigBoomMirror(sp[0], 0, TRUE, FALSE);
    bigBoom.owner[0] = bigBoom.owner[1] = bigBoom.owner[2] = bigBoom.owner[3] = 0;
    for (u16 q = 0; q < 2; q++) if (sp[q]) {
        SPR_setAutoAnimation(sp[q], FALSE);
        SPR_setDepth(sp[q], SPR_MIN_DEPTH + 1);
    }
    bigBoom.cx = cx; bigBoom.cy = feet;
    bigBoom.frame = 0; bigBoom.tick = 0;
}

static void bigBoomUpdate(s16 camX) {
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
    s16 x0 = (s16)(bigBoom.cx - BIGBOOM_HALF - camX);
    s16 y0 = (s16)(bigBoom.cy - BIGBOOM_HALF - stageCamY);
    for (u16 q = 0; q < 4; q++)
        if (bigBoom.s[q])
            SPR_setPosition(bigBoom.s[q], (s16)(x0 + (q & 1) * BIGBOOM_HALF),
                                          (s16)(y0 + (q >> 1) * BIGBOOM_HALF));
}

static void shotFire(u8 kind, s16 x, s16 y, s8 dir, s16 dist, bool drop) {
    for (u16 i = 0; i < SHOT_MAX; i++) {
        if (shot[i].on) continue;
        const SpriteDefinition* d = kind ? &fw_tire : &fw_missile;
        if (!sprVramFits(d->maxNumTile)) return;
        shot[i].s = SPR_addSprite(d, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!shot[i].s) return;
        SPR_setHFlip(shot[i].s, dir > 0);         // la punta de la bomba mira a la izquierda
        if (dist < SHOT_DIST_MIN) dist = SHOT_DIST_MIN;
        if (dist > SHOT_DIST_MAX) dist = SHOT_DIST_MAX;
        shot[i].on = 1; shot[i].kind = kind; shot[i].ground = 0; shot[i].drop = drop ? 1 : 0;
        shot[i].x = x; shot[i].y = y; shot[i].dir = dir; shot[i].acc = 0; shot[i].t = 0;
        // la bomba llega justo a la tortuga en SHOT_FLIGHT frames
        shot[i].vxq = kind ? TIRE_VX_Q : (u16)((dist * 256) / SHOT_FLIGHT);
        shot[i].zq = (s32)SHOT_Z0 << 8; shot[i].vzq = SHOT_VZ0;
        if (drop) { shot[i].vxq = 0; shot[i].vzq = 0; }      // (20/12) cae derecho de la mano
        return;
    }
}

static void shotKill(u16 i) {
    if (shot[i].s) { SPR_releaseSprite(shot[i].s); shot[i].s = NULL; }
    shot[i].on = 0;
}

static void shotUpdate(Player** pls, u8 nPl, s16 camX) {
    for (u16 i = 0; i < SHOT_MAX; i++) {
        if (!shot[i].on) continue;
        shot[i].t++;
        if (shot[i].ground) {               // la goma en el piso: parpadea y se va
            if (shot[i].t >= TIRE_GROUND_T) { shotKill(i); continue; }
            SPR_setVisibility(shot[i].s, (shot[i].t & 2) ? HIDDEN : VISIBLE);
            SPR_setPosition(shot[i].s, (s16)(shot[i].x - 32 - camX), (s16)(shot[i].y - 56 - stageCamY));
            continue;
        }
        u16 t = (u16)(shot[i].acc + shot[i].vxq);
        shot[i].acc = (u8)(t & 0xFF);
        shot[i].x = (s16)(shot[i].x + shot[i].dir * (s16)(t >> 8));
        shot[i].zq += shot[i].vzq;
        shot[i].vzq = (s16)(shot[i].vzq - SHOT_G);
        s16 z = (s16)(shot[i].zq >> 8);
        if (z <= 0) {                       // toco el piso
            if (shot[i].kind == 0) {        // la bomba explota y pega alrededor
                bigBoomAt(shot[i].x, shot[i].y);
                for (u8 k = 0; k < nPl && !shot[i].drop; k++) {     // (20/12) la que se le cae a un soldier golpeado explota sin lastimar
                    if (!playerCanBeHitAir(pls[k])) continue;
                    if (a16((s16)(getPlayerY(pls[k]) - shot[i].y)) > BOMB_HIT_DY) continue;
                    if (a16((s16)(getPlayerHurtCX(pls[k]) - shot[i].x)) > BOMB_HIT_DX) continue;
                    if (getPlayerJumpZ(pls[k]) > BOMB_HIT_Z) continue;
                    playerHitBarsKnockdown(pls[k], shot[i].x, SHOT_BARS);
                    sfxHit();
                }
                shotKill(i);
                continue;
            }
            shot[i].ground = 1; shot[i].t = 0;   // la goma: queda ahi
            // (22/11c) al pegar en el piso suena la bola de hierro del ascensor del Technodrome
            XGM2_playPCMEx(iron_ball_sfx, sizeof(iron_ball_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            SPR_setPosition(shot[i].s, (s16)(shot[i].x - 32 - camX), (s16)(shot[i].y - 56 - stageCamY));
            continue;
        }
        bool gone = (shot[i].x < camX - 80 || shot[i].x > camX + SCREEN_W + 80);
        // La goma pega en el aire (saltando bien alto se la esquiva).
        for (u8 k = 0; k < nPl && !gone && shot[i].kind && !shot[i].drop; k++) {
            if (!playerCanBeHitAir(pls[k])) continue;
            if (a16((s16)(getPlayerY(pls[k]) - shot[i].y)) > SHOT_HIT_DY) continue;
            if (a16((s16)(getPlayerHurtCX(pls[k]) - shot[i].x)) > SHOT_HIT_DX) continue;
            if (getPlayerJumpZ(pls[k]) > z + 20) continue;
            playerHitBarsKnockdown(pls[k], shot[i].x, SHOT_BARS);
            sfxHit();
            shot[i].ground = 1; shot[i].t = 0;   // rebota en la tortuga y cae ahi
        }
        if (gone) { shotKill(i); continue; }
        s16 sy = shot[i].kind ? (s16)(shot[i].y - z - 56) : (s16)(shot[i].y - z - 16);
        SPR_setPosition(shot[i].s, (s16)(shot[i].x - 32 - camX), (s16)(sy - stageCamY));
        SPR_setDepth(shot[i].s, (s16)(-shot[i].y - 1));
    }
}

static bool thrStart(u8 kind, s8 side, s16 camX) {
    for (u16 i = 0; i < THR_MAX; i++) {
        if (thr[i].st != THR_OFF) continue;
        const SpriteDefinition* od = kind ? &fw_thr_tire : &fw_thr_rocket;
        if (!sprVramFits((u16)(foot_soldier.maxNumTile + od->maxNumTile))) return FALSE;
        thr[i].s = SPR_addSprite(&foot_soldier, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!thr[i].s) return FALSE;
        thr[i].o = SPR_addSprite(od, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        SPR_setAutoAnimation(thr[i].s, FALSE);
        if (thr[i].o) SPR_setAutoAnimation(thr[i].o, FALSE);
        thr[i].st = THR_WALK; thr[i].kind = kind; thr[i].t = 0;
        thr[i].dir = (side < 0) ? 1 : -1;
        thr[i].x = (side < 0) ? (s16)(camX - 24) : (s16)(camX + SCREEN_W + 24);
        thr[i].y = (s16)(LVL51_WALK_Y_MIN + 20 +
                         (s16)(random() % (LVL51_WALK_Y_MAX - LVL51_WALK_Y_MIN - 30)));
        // (23/10) Los de la GOMA del final salen de atras de una pila de gomas
        // (y se llevan una): arrancan escondidos detras de la pila, hacia la
        // izquierda.
        if (kind && camX >= END_SHOW_CAM && !mouserMode()) {     // (22/11) en Mega no hay pilas
            s16 j = pileTake();
            if (j >= 0) {
                thr[i].x = (s16)(pileX[j] + PILE_W / 2);
                thr[i].y = (s16)(pileFeet[j] - 2);
                thr[i].dir = -1;
            }
        }
        thr[i].accX = thr[i].accY = 0; thr[i].hp = THR_HP; thr[i].cd = 0;
        return TRUE;
    }
    return FALSE;
}

static void thrObjFree(u16 i) {
    if (thr[i].o) { SPR_releaseSprite(thr[i].o); thr[i].o = NULL; }
}

static void thrRelease(u16 i) {
    thrObjFree(i);
    if (thr[i].s) { SPR_releaseSprite(thr[i].s); thr[i].s = NULL; }
    thr[i].st = THR_OFF;
}

static void thrUpdate(Player** pls, u8 nPl, s16 camX) {
    if (thrRocketGap) thrRocketGap--;
    for (u16 i = 0; i < THR_MAX; i++) {
        if (thr[i].st == THR_OFF) continue;
        // La tortuga mas cercana.
        Player* tg = NULL; s16 best = 0x7FFF;
        for (u8 k = 0; k < nPl; k++) {
            if (isPlayerGameOver(pls[k])) continue;
            s16 d = a16((s16)(getPlayerHurtCX(pls[k]) - thr[i].x));
            if (d < best) { best = d; tg = pls[k]; }
        }
        // Golpes de las tortugas. (20/12) Antes con THR_HP golpes explotaba y lo que cargaba desaparecia. Ahora el primer golpe lo
        // hace reaccionar (pose de golpe, THR_HURT) y lo que tenia en la mano se le cae ahi (shotFire con drop: la bomba explota al
        // tocar el piso sin lastimar, la goma queda parpadeando); despues pasa a ser un morado comun (THR_DONE).
        if (thr[i].cd) thr[i].cd--;
        else if (thr[i].st != THR_HURT) for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHitsBox(pls[k], thr[i].x, thr[i].y, THR_HALF_W, THR_BODY_H)) continue;
            sfxHitFoot();
            thr[i].cd = THR_HIT_CD;
            if (thr[i].o) {                                  // todavia lo carga
                thrObjFree(i);
                shotFire(thr[i].kind, (s16)(thr[i].x + thr[i].dir * 8), thr[i].y, thr[i].dir, 0, TRUE);
            }
            thr[i].st = THR_HURT; thr[i].t = 0;
            thr[i].dir = (getPlayerHurtCX(pls[k]) < thr[i].x) ? -1 : 1;     // mira a la tortuga que lo golpeo
            break;
        }
        // (20/12) escalonado: la bomba espera apuntando (t queda en THR_RELEASE_T - 1) hasta que pase el hueco
        if (!(thr[i].st == THR_THROW && !thr[i].kind && thr[i].t == THR_RELEASE_T - 1 && thrRocketGap)) thr[i].t++;
        s16 ox = 0, oy = 0;          // objeto en la mano (mirando a la izquierda); oy 0 = sin objeto
        u8 ofr = 0;
        bool rowLeft = TRUE;         // (11/12) la fila MISSILE mira a la izquierda; STANCE y WALK, como el resto de la hoja, a la derecha
        if (thr[i].st == THR_WALK) {
            if (tg) {
                s16 tx = getPlayerHurtCX(tg), ty = (s16)(getPlayerY(tg) + thrLane[i]);   // (20/12) carril propio
                const s16 rng = thrRange[i];                                           // (20/12) distancia propia
                thr[i].aimX = tx;
                thr[i].dir = (tx < thr[i].x) ? -1 : 1;
                u16 t = (u16)(thr[i].accX + THR_WALK_Q);
                thr[i].accX = (u8)(t & 0xFF);
                // Camina hasta quedar a THR_RANGE (y siempre hasta entrar bien
                // en pantalla, aunque la tortuga este cerca del borde).
                bool outside = (bool)(thr[i].x < camX + 40 || thr[i].x > camX + SCREEN_W - 40);
                if (outside) thr[i].dir = (thr[i].x < camX + SCREEN_W / 2) ? 1 : -1;
                if (outside || a16((s16)(tx - thr[i].x)) > rng)
                    thr[i].x = (s16)(thr[i].x + thr[i].dir * (s16)(t >> 8));
                if (!outside) thr[i].dir = (tx < thr[i].x) ? -1 : 1;
                t = (u16)(thr[i].accY + THR_LANE_Q);
                thr[i].accY = (u8)(t & 0xFF);
                s16 vy = (s16)(t >> 8);
                if (thr[i].y < ty) thr[i].y = (s16)((ty - thr[i].y < vy) ? ty : thr[i].y + vy);
                else if (thr[i].y > ty) thr[i].y = (s16)((thr[i].y - ty < vy) ? ty : thr[i].y - vy);
                bool inView = (bool)(thr[i].x >= camX + 40 && thr[i].x <= camX + SCREEN_W - 40);
                bool ready  = (bool)(a16((s16)(tx - thr[i].x)) <= rng &&
                                     a16((s16)(ty - thr[i].y)) <= THR_ALIGN_DY);
                if (inView && (ready || thr[i].t >= THR_WALK_MAX)) {
                    thr[i].st = THR_THROW; thr[i].t = 0;
                }
            }
            static const u8 walkSeq[4] = { 0, 1, 2, 1 };
            u8 st = walkSeq[(thr[i].t >> 3) & 3];
            SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_MISSILE, st);
            if (thr[i].kind) { ox = (s16)(thrHandXL[st] + THR_TIRE_DX);   oy = (s16)(thrHandUp[st] + THR_TIRE_DY);   ofr = 0; }
            else             { ox = (s16)(thrHandXL[st] + THR_ROCKET_DX); oy = (s16)(thrHandUp[st] + THR_ROCKET_DY); ofr = (u8)(st == 1); }
        } else if (thr[i].st == THR_THROW) {
            if (thr[i].t < THR_AIM_T) {
                SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_MISSILE, 0);
                if (thr[i].kind) { ox = (s16)(thrHandXL[0] + THR_TIRE_DX);   oy = (s16)(thrHandUp[0] + THR_TIRE_DY);   ofr = 0; }
                else             { ox = (s16)(thrHandXL[0] + THR_ROCKET_DX); oy = (s16)(thrHandUp[0] + THR_ROCKET_DY); ofr = 0; }
            } else if (thr[i].t < THR_RELEASE_T) {
                SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_MISSILE, 3);
                if (thr[i].kind) { ox = (s16)(thrHandXL[3] + THR_TIRE_AIM_DX);   oy = (s16)(thrHandUp[3] + THR_TIRE_AIM_DY);   ofr = 0; }
                else             { ox = (s16)(thrHandXL[3] + THR_ROCKET_AIM_DX); oy = (s16)(thrHandUp[3] + THR_ROCKET_AIM_DY); ofr = 2; }
            } else {
                // Suelta: el brazo queda arriba un momento (cuadro 3) y despues la guardia de espera.
                if (thr[i].t < THR_RELEASE_T + 6) SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_MISSILE, 3);
                else { SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_STANCE, 0); rowLeft = FALSE; }
                thrObjFree(i);
            }
            if (thr[i].t == THR_RELEASE_T) {
                if (!thr[i].kind) thrRocketGap = THR_ROCKET_GAP;
                shotFire(thr[i].kind, (s16)(thr[i].x + thr[i].dir * 24), thr[i].y, thr[i].dir,
                         a16((s16)(thr[i].aimX - thr[i].x - thr[i].dir * 24)), FALSE);
            }
            if (thr[i].t >= THR_THROW_T) thr[i].st = THR_DONE;
        } else if (thr[i].st == THR_HURT) {
            const u8 hitAnim = (u8)(ENEMY_ANIM_HIT_1 + (u8)(i % 3));
            const u8 nf = thr[i].s->animation->numFrame;
            u8 f = (u8)(thr[i].t >> 2);
            if (f >= nf) f = (u8)(nf - 1);
            SPR_setAnimAndFrame(thr[i].s, hitAnim, f);
            rowLeft = FALSE;
            if (thr[i].t >= THR_HURT_T) { thr[i].st = THR_DONE; thr[i].t = 0; }
        } else if (thr[i].x > END_WALL_X - 16) {
            // (23/10) THR_DONE detras de la barricada: primero sale caminando
            // del otro lado de la pared (un morado ahi quedaria trabado).
            thr[i].dir = -1;
            u16 t = (u16)(thr[i].accX + THR_WALK_Q);
            thr[i].accX = (u8)(t & 0xFF);
            thr[i].x = (s16)(thr[i].x - (s16)(t >> 8));
            SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_WALK, (thr[i].t >> 2) & 7);
            rowLeft = FALSE;
        } else {   // THR_DONE: pasa a ser un morado comun apenas haya lugar
            SPR_setAnimAndFrame(thr[i].s, ENEMY_ANIM_STANCE, 0);
            rowLeft = FALSE;
            if (stageSpawnEnemyAt(ENEMY_TYPE_FOOT_SOLDIER, STAGE_IN_PLACE, thr[i].x, thr[i].y)) {
                thrRelease(i);
                continue;
            }
        }
        // (08/12) la fila MISSILE mira a la izquierda, como el objeto. (11/12) STANCE y WALK miran a la derecha: con el
        // espejo de MISSILE el ultimo cuadro (la guardia despues de tirar) salia dado vuelta.
        SPR_setHFlip(thr[i].s, rowLeft ? (thr[i].dir > 0) : (thr[i].dir < 0));
        SPR_setPosition(thr[i].s, (s16)(thr[i].x - THR_BW / 2 - camX), (s16)(thr[i].y - THR_BFEET - stageCamY));
        SPR_setDepth(thr[i].s, (s16)-thr[i].y);
        if (thr[i].o) {
            if (oy) {
                if (!thr[i].kind) SPR_setFrame(thr[i].o, ofr);
                bool fl = (thr[i].dir > 0);
                s16 left = fl ? (s16)(-(ox + THR_OBJ_W)) : ox;     // espejado respecto de los pies
                SPR_setHFlip(thr[i].o, fl);
                SPR_setPosition(thr[i].o, (s16)(thr[i].x + left - camX), (s16)(thr[i].y - oy - stageCamY));
                SPR_setVisibility(thr[i].o, VISIBLE);
            } else SPR_setVisibility(thr[i].o, HIDDEN);
            SPR_setDepth(thr[i].o, (s16)(-thr[i].y - 1));
        }
    }
}

// ---------------------------------------------------------------------------
// PIZZA tirada en la ruta (arcade cuadro 6560: X 1595 del arcade -> 1383).
// El globo "Pizza time!" sale cuando la camara la deja a ~240 px del borde
// izquierdo (arcade 7380). La que la toca recupera toda la vida.
// ---------------------------------------------------------------------------
#define PZ_X          1383     // celda (mundo)
#define PZ_FEET        200
#define PZ_FEET_DY      46
#define PZ_BOX_X0        4
#define PZ_BOX_X1       35
#define PZ_PICK_DX      14
#define PZ_PICK_DY      14
#define PZ_OPEN_T        8
#define PZ_SHOW_T       68
// (20/12) 240 -> 312: voz y globo apenas la caja entra en camara (el globo, sx-56..sx+8, ya entra entero con sx = 312).
#define PZ_BUB_CAM    (PZ_X - 312)
#define PZ_BUB_DX     (-56)
#define PZ_BUB_DY     (-10)
#define PZ_BUB_T        64
enum { PZ_WAIT = 0, PZ_OPEN, PZ_DONE };
static u8 pzSt; static u16 pzT; static Sprite* pzSpr;
static u8 pzBubSt; static u16 pzBubT; static Sprite* pzBub;
static u8 pzVo;     // (10/12) la voz ya se pidio (ver pizzaUpdate)

static void pizzaRelease(void) {
    if (pzSpr) SPR_releaseSprite(pzSpr);
    if (pzBub) SPR_releaseSprite(pzBub);
    pzSpr = pzBub = NULL;
}

static void pizzaUpdate(Player** pls, u8 nPl, s16 camX) {
    if (pzSt == PZ_DONE) return;
    s16 sx = (s16)(PZ_X - camX);
    bool near = (bool)(sx > -48 && sx < SCREEN_W + 8);
    if (!near) {
        if (pzSpr) { SPR_releaseSprite(pzSpr); pzSpr = NULL; }
        if (pzSt == PZ_OPEN) { pizzaRelease(); pzSt = PZ_DONE; }
        return;
    }
    // (10/12) Reporte de un tester (no salia "Pizza time!"): la voz iba con el globo, y los dos detras de la VRAM de la
    // caja y del globo. Ahora la voz sale al llegar la camara, haya o no lugar para los sprites.
    if (pzSt == PZ_WAIT && !pzVo && camX >= PZ_BUB_CAM) { bossVoPizzaTime(); pzVo = 1; }
    if (!pzSpr) {
        if (!sprVramFits(pizza_box.maxNumTile)) return;
        pzSpr = SPR_addSprite(&pizza_box, -128, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!pzSpr) return;
        SPR_setAutoAnimation(pzSpr, FALSE);
    }
    if (pzSt == PZ_WAIT) {
        if (pzBubSt == 0 && camX >= PZ_BUB_CAM && sprVramFits(LRES(pizza_time_bubble)->maxNumTile)) {
            pzBub = SPR_addSprite(LRES(pizza_time_bubble), -128, -128, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
            if (pzBub) {
                SPR_setDepth(pzBub, SPR_MIN_DEPTH);
                pzBubSt = 1; pzBubT = 0;
            }
        }
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || p->state == STATE_KO) continue;
            if (!cpuAllyMayEat(p)) continue;   // (03/12) co-op CPU: solo con la barra baja
            s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
            if (fx < PZ_X + PZ_BOX_X0 - PZ_PICK_DX || fx > PZ_X + PZ_BOX_X1 + PZ_PICK_DX) continue;
            if (a16((s16)(p->y - PZ_FEET)) > PZ_PICK_DY) continue;
            p->health = PLAYER_MAX_HEALTH;
            // (16/10) "get pizza" del arcade.
            XGM2_playPCMEx(get_pizza_sfx, sizeof(get_pizza_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            pzSt = PZ_OPEN; pzT = 0;
            break;
        }
    } else if (++pzT >= 2 * PZ_OPEN_T + PZ_SHOW_T) {
        pizzaRelease();
        pzSt = PZ_DONE;
        return;
    }
    if (pzBubSt == 1) {
        if (++pzBubT >= PZ_BUB_T) { SPR_releaseSprite(pzBub); pzBub = NULL; pzBubSt = 2; }
        else SPR_setPosition(pzBub, (s16)(sx + PZ_BUB_DX),
                             (s16)(PZ_FEET - PZ_FEET_DY + PZ_BUB_DY - stageCamY));
    }
    s16 f = (pzSt == PZ_OPEN) ? ((pzT < PZ_OPEN_T) ? 1 : (pzT < 2 * PZ_OPEN_T) ? 2 : 3) : 0;
    SPR_setAnimAndFrame(pzSpr, 0, f);
    SPR_setPosition(pzSpr, sx, (s16)(PZ_FEET - PZ_FEET_DY - stageCamY));
    SPR_setDepth(pzSpr, (s16)-PZ_FEET);
}

// ---------------------------------------------------------------------------
// Ganchos del nivel
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// (08/11) ROADKILL RODNEY: el robot del latigo (kind 0x53 del arcade, 13 registros en
// esta area: 3 a dificultad 3 en la camara 384 y 2 en la 800). El mismo robot del final
// del 1-1 (robot.c, PAL3 = la paleta del foot blanco): sale del suelo con el taladro,
// rueda, frena y tira el latigo o el laser. Con otros actores de PAL3 (auto, motos)
// van separados por un SP_WAIT. Cada uno son ~73 tiles: sin VRAM se reintenta.
// ---------------------------------------------------------------------------
#define ROD_MAX         3
static Robot rod[ROD_MAX];

static bool rodStart(s8 side, s16 camX) {
    (void)side;
    for (u16 i = 0; i < ROD_MAX; i++) {
        if (robotIsActive(&rod[i]) || rod[i].sprite) continue;
        if (!sprVramFits(robot_whip.maxNumTile)) return FALSE;
        PAL_setPalette(PAL3, robot_whip.palette->data, DMA);
        robotInit(&rod[i]);
        robotSetBounds(&rod[i], 40, (s16)(END_WALL_X - 40), LVL51_WALK_Y_MIN, LVL51_WALK_Y_MAX);
        s16 x = (s16)(camX + SCREEN_W - 90 - (s16)(i * 56));
        s16 y = (s16)(LVL51_WALK_Y_MIN + 30 +
                      (s16)((random() + i * 41) % (LVL51_WALK_Y_MAX - LVL51_WALK_Y_MIN - 36)));
        robotSpawn(&rod[i], x, y);
        return TRUE;
    }
    return FALSE;
}

static u16 rodActive(void) {
    u16 n = 0;
    for (u16 i = 0; i < ROD_MAX; i++) if (robotIsActive(&rod[i])) n++;
    return n;
}

static void rodUpdate(Player** pls, u8 nPl, s16 camX) {
    for (u16 i = 0; i < ROD_MAX; i++) {
        if (!robotIsActive(&rod[i])) continue;
        robotUpdateN(&rod[i], camX, pls, nPl, 60);
        if (!robotCanBeHit(&rod[i])) continue;
        s16 rx = robotGetCenterX(&rod[i]), ry = robotGetCenterY(&rod[i]);
        for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHits(pls[k], rx, ry)) continue;
            robotDamage(&rod[i], robotDamageFor(pls[k]),
                        (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2));
            if (rod[i].state == ROBOT_DEAD) addPlayerScore(pls[k], 5);
            break;
        }
    }
}

static void rodRelease(void) {
    for (u16 i = 0; i < ROD_MAX; i++) {
        if (rod[i].sprite) { SPR_releaseSprite(rod[i].sprite); rod[i].sprite = NULL; }
        for (u8 b = 0; b < ROBOT_BOLTS; b++) if (rod[i].laserSpr[b]) { SPR_releaseSprite(rod[i].laserSpr[b]); rod[i].laserSpr[b] = NULL; }
        if (rod[i].bubble) { SPR_releaseSprite(rod[i].bubble); rod[i].bubble = NULL; }
        rod[i].state = ROBOT_INACTIVE;
    }
}

static u8 lvl51Pl;                      // (20/12) jugadores de la partida (lo fija lvl51Update)
static u8 msOpenT;                      // (20/12) cuadros que le quedan a la oleada del misil para sacar a los que faltan
#define MS_OPEN_FRAMES 150

static void lvl51Init(void) {
    msOpenT = 0;
    car.on = 0; car.left = 0; car.s[0] = car.s[1] = NULL;
    for (u16 i = 0; i < BIKE_MAX; i++) { bike[i].on = 0; bike[i].s = NULL; }
    bikesOn = 0;
    for (u16 i = 0; i < THR_MAX; i++) { thr[i].st = THR_OFF; thr[i].s = NULL; thr[i].o = NULL; }
    thrRocketGap = 0;
    for (u16 i = 0; i < ROD_MAX; i++) robotInit(&rod[i]);
    for (u16 i = 0; i < SHOT_MAX; i++) { shot[i].on = 0; shot[i].s = NULL; }
    for (u16 i = 0; i < BOOM_MAX; i++) boom[i].s = NULL;
    for (u16 i = 0; i < BOOM_PEND_MAX; i++) boomPend[i].on = FALSE;
    for (u16 q = 0; q < 4; q++) bigBoom.s[q] = NULL;
    pzSt = PZ_WAIT; pzT = 0; pzSpr = NULL; pzBubSt = 0; pzBubT = 0; pzBub = NULL; pzVo = 0;
    for (u16 i = 0; i < BIKE_MAX; i++) { rider[i].s = NULL; bike[i].a = NULL; bike[i].alone = 0; }
    for (u16 k = 0; k < VALLA_N; k++) valla[k] = NULL;
    for (u16 j = 0; j < PILE_N; j++) { pile[j] = NULL; pileUsed[j] = 0; }
}

static void lvl51Release(void) {
    carRelease(); car.on = 0; car.left = 0;
    bikesRelease();
    for (u16 i = 0; i < THR_MAX; i++) thrRelease(i);
    rodRelease();
    for (u16 i = 0; i < SHOT_MAX; i++)
        if (shot[i].s) { SPR_releaseSprite(shot[i].s); shot[i].s = NULL; shot[i].on = 0; }
    for (u16 i = 0; i < BOOM_MAX; i++)
        if (boom[i].s) { SPR_releaseSprite(boom[i].s); boom[i].s = NULL; }
    bigBoomRelease();
    pizzaRelease();
    riderReleaseAll();       // (23/10)
    endRelease();
}

static void lvl51Update(Player** pls, u8 nPl, s16 camX) {
    lvl51Pl = nPl;
    if (msOpenT) msOpenT--;
    carUpdate(pls, nPl, camX);
    bikesUpdate(pls, nPl, camX);
    riderUpdate(camX);       // (23/10) el que se cae de la moto
    endUpdate(camX);         // (23/10) la barricada
    thrUpdate(pls, nPl, camX);
    rodUpdate(pls, nPl, camX);
    shotUpdate(pls, nPl, camX);
    boomUpdate(camX);
    bigBoomUpdate(camX);
    pizzaUpdate(pls, nPl, camX);
}

static u16 thrActive(void) {
    u16 n = 0;
    for (u16 i = 0; i < THR_MAX; i++) if (thr[i].st != THR_OFF) n++;
    return n;
}

static u16 lvl51SpecialAlive(void) {
    return (u16)((car.on ? 1 : 0) + car.left + (bikesOn ? 1 : 0) + thrActive() + rodActive());
}

// (18/10) Con 4 jugadores el auto (las dos mitades, ~250 tiles) no entra en
// la VRAM de sprites: stage_level lo saltea y llama a esto. Sus foot soldiers
// igual entran, caminando por la izquierda (el mismo camino que los que
// quedan arriba cuando el auto ya se fue: car.left). Motos, misil y cubierta
// simplemente no salen.
static void lvl51Fallback(u8 type, s8 side, s16 x, s16 camX) {
    (void)side; (void)x; (void)camX;
    u8 color;
    switch (type) {
    case SP_CAR_RED:    color = CAR_RED;    break;
    case SP_CAR_BLUE:   color = CAR_BLUE;   break;
    case SP_CAR_YELLOW: color = CAR_YELLOW; break;
    default: return;
    }
    if (car.on || car.left) return;
    car.color = color;
    car.left  = carRiders[color];
}

static bool lvl51Special(u8 type, s8 side, s16 x, s16 camX) {
    (void)x;
    switch (type) {
    case SP_WAIT:       return (bool)(stageAliveEnemies() == 0 && !car.on && !car.left &&
                                      !bikesOn && thrActive() == 0 && rodActive() == 0);
    case SP_CAR_RED:    return carStart(CAR_RED, camX);
    case SP_CAR_BLUE:   return carStart(CAR_BLUE, camX);
    case SP_CAR_YELLOW: return carStart(CAR_YELLOW, camX);
    case SP_BIKES2:     return bikesStart(2, camX, FALSE);
    case SP_BIKES3:     return bikesStart(3, camX, FALSE);
    case SP_BIKES2W:    return bikesStart(2, camX, TRUE);
    case SP_BIKES3W:    return bikesStart(3, camX, TRUE);
    // (19/12) Los foot soldiers del misil no salen mientras pasan motos (pedido de Gustavo): esperan (FALSE = se reintenta cada cuadro,
    // como SP_WAIT) a que se vaya la ultima. Ademas libera la VRAM que se llevan las motos (~100 tiles c/u, ver DEVLOG 472).
    // (20/12) En 2P los del misil salen SOLO cuando no queda nadie en pantalla (enemigos, auto, Rodney): sumados a otros soldiers la VRAM
    // no alcanzaba para el misil / la explosion y la bomba caia sin explotar. Una vez que sale el primero, el resto de la oleada (msOpenT)
    // entra sin esperar: el primero, al tirar, pasa a ser un morado comun y si no el segundo quedaria esperando a que lo maten.
    case SP_MISSILE:    if (bikesOn) return FALSE;
                        if (lvl51Pl >= 2 && !msOpenT &&
                            (stageAliveEnemies() != 0 || car.on || car.left || rodActive() != 0)) return FALSE;
                        if (!thrStart(0, side, camX)) return FALSE;
                        msOpenT = MS_OPEN_FRAMES;
                        return TRUE;
    case SP_TIRE:       return thrStart(1, side, camX);
    case SP_RODNEY:     return rodStart(side, camX);
    default:            return TRUE;
    }
}

// ===========================================================================
// JEFE MOUSER (22/11) -- solo MEGA MODE (dificultad != ARCADE). En Arcade los hooks no hacen nada: el nivel
// termina al llegar al final, como siempre. Con 2 jugadores salen DOS jefes a la vez si hay VRAM
// (mbVramFits), el 2do por la izquierda. El nivel termina cuando se fueron los jefes, los Mousers que
// soltaron y la ultima explosion.
// ===========================================================================
#define MB51_LANE         170
#define MB51_SECOND_WAIT  120    // cuadros desde que sale el 1ro en los que todavia puede salir el 2do (si hay VRAM)
#define MB51_END_T         30
// (23/11) PRUEBA: 1 = el 2do jefe sale TAMBIEN con un solo jugador, al mismo tiempo que el 1ro (para ver si el nivel
// aguanta VRAM / sprites / Mousers de los dos). 0 = como antes: el 2do solo con 2 o mas jugadores, y si hay VRAM.
// (19/12) Vuelve a 0 (pedido de Gustavo): con UN jugador un solo Mouser Madre; con DOS (tambien coop con CPU) siguen los dos,
// el 2do lo suelta bossUpdate51 en el primer cuadro en que hay VRAM (tope MB51_SECOND_WAIT).
#define MB51_TWO_BOSSES_1P  0
#define MB51_SETTLE_MAX   90     // cuadros esperando que las tortugas terminen lo que hacian antes del festejo
static MouserBoss mouser[2];
static u16  mbT;
static u16  mbEnd;
static u8   mbEndSt;      // (22/11b) 0 espera, 1 se asientan, 2 festejo (salto + Cowabunga), 3 pausa final
static u8   mbCheerMask;
static bool mbSecond;
static bool mbRatsKilled;

static void bossInit51(void) {
    mbT = 0; mbEnd = 0; mbSecond = FALSE; mbEndSt = 0; mbCheerMask = 0; mbRatsKilled = FALSE;
    memset(mouser, 0, sizeof(mouser));
    if (!mouserMode()) return;
    mbInit(&mouser[0], 0);
    mbInit(&mouser[1], 1);
    baxterRatInitAll();
}

static void bossStart51(s16 camX, s16 levelW) {
    (void)levelW;
    if (!mouserMode()) return;
    mbPaletteLoad();
    XGM2_setLoopNumber(-1);
    playMusicVol(music_boss, 80);
    bossMusicSetBosses(1);
    mbSpawn(&mouser[0], camX, LVL51_WALK_Y_MIN + 16, LVL51_WALK_Y_MAX, +1, MB51_LANE);
#if MB51_TWO_BOSSES_1P
    // (23/11) El 2do junto con el 1ro, por el otro lado (si no hay VRAM todavia, lo reintenta bossUpdate51).
    if (mbVramFits()) {
        mbSecond = TRUE;
        bossMusicSetBosses(2);
        mbSpawn(&mouser[1], camX, LVL51_WALK_Y_MIN + 16, LVL51_WALK_Y_MAX, -1, (s16)(MB51_LANE + 20));
    }
#endif
}

static bool bossDying51(void);

static bool bossUpdate51(Player** pls, u8 nPl, s16 camX) {
    if (!mouserMode()) return TRUE;
    mbT++;
    if (!mbSecond && (nPl >= 2 || MB51_TWO_BOSSES_1P) && mbT <= MB51_SECOND_WAIT && !mbIsDying(&mouser[0]) && mbVramFits()) {
        mbSecond = TRUE;
        bossMusicSetBosses(2);
        mbSpawn(&mouser[1], camX, LVL51_WALK_Y_MIN + 16, LVL51_WALK_Y_MAX, -1, (s16)(MB51_LANE + 20));
    }
    baxterRatSetArena(camX, (s16)(camX + SCREEN_W), LVL51_WALK_Y_MIN + 8, LVL51_WALK_Y_MAX);
    mbUpdate(&mouser[0], pls, nPl, camX);
    mbUpdate(&mouser[1], pls, nPl, camX);
    mbFlashUpdate(mouser, 2);
    baxterRatUpdateAll(pls, nPl, camX, stageWalkTopAt);
    baxterRatPlayerHits(pls, nPl);
    baxBoomUpdate(camX, stageCamY);
    // (22/11c) Con los jefes ya vencidos, los Mousers que queden en el escenario explotan.
    if (!mbRatsKilled && bossDying51()) { mbRatsKilled = TRUE; baxterRatKillAll(); }
    bool gone0 = mbIsGone(&mouser[0]);
    bool gone1 = (mouser[1].state == MB_INACTIVE) || mbIsGone(&mouser[1]);
    if (!(gone0 && gone1 && baxterRatBusyCount() == 0 && !baxBoomActive())) return FALSE;
    // (22/11b) Vencido y ya explotado: las tortugas festejan (salto de alegria + "Cowabunga!") y recien despues
    // termina el nivel. Como en 3-1 / dojo: primero esperan a asentarse (tope MB51_SETTLE_MAX), despues las mueve
    // playerCheerStep en vez de updatePlayer (stageScriptMask).
    switch (mbEndSt) {
    case 0:
        // (28/11) Mousers gigantes vencidos y explotados: arranca music_scene_clear2 (solo Mega Mode; en Arcade no suena,
        // no hay festejo ni cutscene del skate). Sigue por la cutscene (stage_level.c / showCutSkate).
        if (gameMode != GAME_MODE_ARCADE) victoryMusicStart();
        mbEndSt = 1; mbEnd = 0; break;
    case 1: {
        mbEnd++;
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !p->sprite) continue;
            if (!((p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p))) all = FALSE;
        }
        if (!all && mbEnd < MB51_SETTLE_MAX) break;
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !p->sprite) continue;
            p->state = STATE_IDLE;
            p->jumpZ = 0; p->jumpZq = 0;
            stageScriptMask |= (u8)(1 << k);
            mbCheerMask |= (u8)(1 << k);
            playerCheerStart(p);
        }
        mbEndSt = 2;
        break;
    }
    case 2:
        for (u8 k = 0; k < nPl; k++) {
            if (!(mbCheerMask & (1 << k))) continue;
            if (playerCheerStep(pls[k])) mbCheerMask &= (u8)~(1 << k);
        }
        if (!mbCheerMask) { stageScriptMask = 0; mbEndSt = 3; mbEnd = 0; }
        break;
    default:
        return (bool)(++mbEnd >= MB51_END_T);
    }
    return FALSE;
}

static bool bossDying51(void) {
    if (!mouserMode()) return FALSE;
    return (bool)(mbIsDying(&mouser[0]) && (mouser[1].state == MB_INACTIVE || mbIsDying(&mouser[1])));
}

static void bossRelease51(void) {
    if (!mouserMode()) return;
    mbRelease(&mouser[0]);
    mbRelease(&mouser[1]);
    baxterRatReleaseAll();
    baxBoomRelease();
}

// ===========================================================================
// OLEADAS (08/11: de los registros de spawn de la ROM del arcade; antes (12/10) salian
// del video, con X x 0,867, y estaban corridas hasta ~200 px)
// ===========================================================================
// lockX = la camara donde se clavo; trigX = lockX + 180. Los "blancos en monociclo"
// que antes iban como blancos de espada eran los Roadkill Rodney (kind 53): ahora son
// el robot del latigo de verdad (SP_RODNEY); los blancos del arcade de esta area son los
// del CUCHILLO (kind 03).
// (20/12) Reparto de lados: el arcade los hace entrar casi todos por la derecha (33 de 43 soldiers). Se pasaron 9 a la izquierda para
// ~60% derecha / 40% izquierda (contando soldiers y Rodney; sin autos, motos, misiles ni gomas, que no cambian): 29 derecha, 19 izquierda.
// Las dos ultimas oleadas de cuchillos ya iban 2 a 1 (pedido de Gustavo) y no se tocaron.
#define P   ENEMY_TYPE_FOOT_SOLDIER
#define W   ENEMY_TYPE_FOOT_SOLDIER_WHITE
#define H   ENEMY_TYPE_FOOT_SOLDIER_HAMMER
#define S   ENEMY_TYPE_FOOT_SOLDIER_SPEAR
#define WT  SP_WAIT
#define CR  SP_CAR_RED
#define CB  SP_CAR_BLUE
#define CY  SP_CAR_YELLOW
#define B2  SP_BIKES2
#define B3  SP_BIKES3
#define B2W SP_BIKES2W      // (27/11) solo motos: se empinan a mitad de carretera
#define B3W SP_BIKES3W
#define MS  SP_MISSILE
#define TR  SP_TIRE
#define RD  SP_RODNEY
#define KN  ENEMY_TYPE_FOOT_SOLDIER_KNIFE
static const StageWave waves51[] = {
    // (08/11) Oleadas del arcade (ROM, area 5: res/images/rip_arcade/spawns/area_5.json, tools/rip_arcade_spawns.py):
    // camara = x del registro - 352; lado +1 = entra por la derecha (bit 6 de flags sin poner), -1 = por
    // la izquierda; dificultad base = la de 1 jugador (los extras los suma diffWaveExtra). lockX = esa
    // camara; trigX = lockX + 180.
    // x320: tres morados al arrancar
    {    0,    0, 3, { P, P, P }, { +1, +1, +1 }, { 0 } },
    // x384: martillos
    {  212,   32, 3, { H, H, H }, { +1, -1, +1 }, { 0 } },
    // x480: lanzas
    {  308,  128, 3, { S, S, S }, { -1, +1, +1 }, { 0 } },
    // cam 256 (layer x >= 0x10000): el auto ROJO; sus 4 morados son los registros p7 x576-593
    {  434,  254, 1, { CR }, { 0 }, { 0 } },
    // x688: tres con misil (entran por la derecha, lentos)
    {  516,  336, 3, { MS, MS, MS }, { +1, +1, +1 }, { 0 } },
    // x736: tres Rodney (kind 53)
    {  564,  384, 3, { RD, RD, RD }, { +1, +1, +1 }, { 0 } },
    // x768: cuchillos
    {  596,  416, 2, { KN, KN }, { +1, -1 }, { 0 } },
    // x840: tres motos; x872 un morado
    {  668,  488, 3, { WT, B3W, P }, { 0, 0, -1 }, { 0 } },
    // x896: misiles
    {  724,  544, 2, { MS, MS }, { +1, +1 }, { 0 } },
    // x944: dos motos (de izquierda a derecha)
    {  772,  592, 2, { WT, B2W }, { 0, 0 }, { 0 } },
    // x1024: misiles
    {  852,  672, 2, { MS, MS }, { +1, +1 }, { 0 } },
    // cam 768 (layer x >= 0x30000): el auto AMARILLO + dos motos (x1112)
    {  948,  768, 3, { WT, B2, CY }, { 0, 0, 0 }, { 0 } },
    // x1152: dos Rodney
    {  980,  800, 3, { WT, RD, RD }, { 0, +1, +1 }, { 0 } },
    // x1232: tres con misil (la pizza, x1280, ya esta en el nivel)
    { 1060,  880, 3, { MS, MS, MS }, { +1, +1, +1 }, { 0 } },
    // x1297: martillos y un cuchillo
    { 1125,  945, 3, { H, H, KN }, { -1, +1, +1 }, { 0 } },
    // x1344: martillo, lanza (viene por la izquierda), martillo
    { 1172,  992, 3, { H, S, H }, { +1, -1, +1 }, { 0 } },
    // x1408: lanzas
    { 1236, 1056, 3, { S, S, S }, { +1, -1, +1 }, { 0 } },
    // x1472: cuchillos
    { 1300, 1120, 3, { KN, KN, KN }, { +1, +1, -1 }, { 0 } },
    // x1504
    { 1332, 1152, 3, { H, S, H }, { +1, -1, +1 }, { 0 } },
    // x1568
    { 1396, 1216, 4, { KN, H, KN, H }, { +1, -1, +1, -1 }, { 0 } },
    // cam 1280 (layer x >= 0x50000): el auto AZUL; sus 3 martilleros son x1632-1634
    { 1460, 1280, 2, { WT, CB }, { 0, 0 }, { 0 } },
    // x1920: cuchillos; (23/10) todos por la izquierda (a la derecha estan las vallas). (20/12) +3 (son 6) e intercalados: dos por la izquierda y
    // uno por la derecha, de a uno (entra el siguiente cuando cae uno: tope de vivos del nivel)
    { 1748, 1568, 6, { KN, KN, KN, KN, KN, KN }, { -1, -1, +1, -1, -1, +1 }, { 0 } },
    // x1968-2004: los de las gomas, de atras de las pilas
    { 1796, 1616, 3, { TR, TR, TR }, { +1, +1, +1 }, { 0 } },
    // x1977-1992: seis cuchillos por la izquierda. (20/12) intercalados: dos por la izquierda y uno por la derecha
    { 1832, 1652, 6, { KN, KN, KN, KN, KN, KN }, { -1, -1, +1, -1, -1, +1 }, { 0 } },
};
#undef P
#undef W
#undef H
#undef S
#undef WT
#undef CR
#undef CB
#undef CY
#undef B2
#undef B3
#undef B2W
#undef B3W
#undef MS
#undef TR
#undef RD
#undef KN

// (18/12) Con 2 jugadores las oleadas del misil salen de a DOS (no 3): cada uno que tira pasa a ser un morado comun
// (56 tiles) y, con la moto/auto, el misil en el aire y la explosion (64 o 128 tiles seguidos), la VRAM no alcanzaba.
static u8 lvl51WaveCap2P(s16 i) {
    return (waves51[i].type[0] == SP_MISSILE) ? 2 : 0;
}

// (20/12) FRENOS DE CAMARA CON 2 JUGADORES: la oleada siguiente no se dispara hasta que la actual quedo LIMPIA (ni soldiers ni
// actores: auto y los que le quedan, motos, los del misil / la goma, Rodney). Asi la camara queda clavada en el lockX de cada
// oleada hasta matar a todos y nunca se juntan dos (antes bastaba con que la oleada hubiera terminado de SALIR: con la camara
// clavada se caminaba hasta el trigX de la siguiente y entraba con la anterior viva: auto + sus 4 + el del misil, etc.). Es la
// regla de 2P de este nivel (tope de 3 vivos, misil con la pantalla limpia, sin salto del auto) llevada a todas las oleadas: lo
// que no entraba era la VRAM de sprites. Con 1 jugador no cambia nada (las oleadas se pisan como en el arcade).
static bool lvl51WaveBusy(void) {
    return (bool)(lvl51Pl >= 2 && (stageAliveEnemies() != 0 || lvl51SpecialAlive() != 0));
}

static const StageLevel level51 = {
    .bg           = NULL,
    .bgRaw        = &road51,
    .fg           = NULL,
    .far          = &bg_freeway_far,
    .farDiv       = 3,
    .farRowShift  = 4,              // el skyline asoma justo arriba del guardarrail
    .farPal0      = TRUE,           // (12/10) PAL3 queda para el auto y las motos
    .pal3         = NULL,           // la carga cada actor al aparecer
    .backdrop     = 4,              // PAL0[4]: el celeste del cielo
    .bgSlots      = 736,            // >= 715, el peor caso medido
    .maxAlive1P   = 4,               // (15/11) VRAM medida con rescomp: tortuga 64 + soldier 53-62 tiles
    .maxAlive2P   = 3,
    .levelW       = LVL51_W,
    .walkTop      = lvl51WalkTop,   // (23/10) la barricada del final es pared
    .walkCols     = LVL51_W / 8,
    .walkYMin     = LVL51_WALK_Y_MIN,   // borde de abajo del guardarrail
    .walkYMax     = LVL51_WALK_Y_MAX,
    .waves        = waves51,
    .waveCap2P    = lvl51WaveCap2P,
    .waveBusy     = lvl51WaveBusy,     // (20/12) 2P: una oleada por vez (ver lvl51WaveBusy)
    .nWaves       = sizeof(waves51) / sizeof(waves51[0]),
    .bossFeetX    = END_WALL_X - 80,   // (23/10) antes de las vallas (2000 ya es pared)
    .bossInit     = bossInit51,        // (22/11) jefe Mouser, solo Mega Mode (en Arcade no hacen nada)
    .bossStart    = bossStart51,
    .bossUpdate   = bossUpdate51,
    .bossDying    = bossDying51,
    .bossRelease  = bossRelease51,
    .music        = music_freeway,
    .musicVol     = 80,
    .levelInit    = lvl51Init,
    .levelUpdate  = lvl51Update,
    .levelRelease = lvl51Release,
    .specialSpawn = lvl51Special,
    .specialAlive = lvl51SpecialAlive,
    .specialFallback = lvl51Fallback,   // (18/10) 4 jugadores: el auto no entra
    .nextScene    = SCENE_CUT_SKATE,   // (23/11) 4-1 -> cutscene de las patinetas (solo Mega; en Arcade pasa de largo) -> 4-2, sin titulo
};

SceneId showScene51() {
    // (23/10) Franja caminable: toda la ruta desde el guardarrail, salvo la
    // barricada del final (pared: ningun pie llega a esa y). (22/11c) En Mega Mode no hay barricada ni pared.
    for (u16 c = 0; c < LVL51_W / 8; c++)
        lvl51WalkTop[c] = (u8)((c >= END_WALL_X / 8 && !mouserMode()) ? 255 : LVL51_WALK_Y_MIN);   // (22/11c) en Mega no hay pared: sin vallas se recorre toda la pantalla
    return stageLevelRun(&level51);
}

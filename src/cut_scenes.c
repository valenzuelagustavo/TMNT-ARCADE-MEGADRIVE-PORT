// ===========================================================================
// cut_scenes.c - Cinematicas de UNA imagen entre niveles (23/10)
// ===========================================================================
// SCENE_CUT_VAN (despues del nivel de las patinetas): la imagen del choque de
// la camioneta (cut_accident, cutscenes.res). Fundido desde negro, se queda
// CUT_HOLD_SECS segundos (START de cualquier joystick la adelanta), fundido a
// negro y sigue el titulo de la SCENE 5. (27/10) Si juega Leo, se le suma su
// sprite (cut_leo) sobre la imagen.
//
// SCENE_CUT_SPLINTER (27/10, despues de la fabrica): Splinter agradece a las
// tortugas ("Thank you, my turtles!"). El fondo (cut_splinter_bg) lleva el
// globo y el cuerpo de Splinter; solo la parte que cambia entre los 13 cuadros
// (cabeza y boca, 64x40) es un sprite (cut_splinter_mouth), que recorre sus
// cuadros al ritmo de la voz. START la saltea.
//
// SCENE_CUT_TECHNODROME (29/10, antes del nivel del Technodrome): el Technodrome
// (fondo en BG_B + primer plano en BG_A) con la musica "It's Technodrome" (una
// pasada, sin loop). Si juega Leo, aparece su sprite y al rato el globo "There
// it is". Las venas grises del tunel titilan con animacion de paleta (cut_techno_pal.h).
// START la saltea. Arte: tools/gen_cut_techno.py.
// (13/12) Las tortugas de los jugadores estan paradas y, a los 5,5 s, saltan una tras otra hacia el Technodrome
// (arte del artista: tools/gen_cut_techno_turtles.py; LITE las deja paradas como antes).
//
// SCENE_CUT_KISS (30/10, despues del garage): April besa a la tortuga ("I owe you one"). 24 cuadros
// del arcade en dos planos (la tortuga en BG_B, April en BG_A); la BANDANA (y las munequeras) se
// repinta con el color de la tortuga que juega, o con la del jugador de mas puntos si juegan varios.
// START la saltea. Arte: tools/gen_cut_kiss.py.
//
// SCENE_CUT_CITY (07/12, despues de la nieve): la ciudad congelada se descongela (fundido por tiles entre 3 imagenes) y la tortuga
// del jugador 1 entra caminando y dice "Spring is here!". Arte provisorio: tools/gen_city_thaw.py.
// ===========================================================================
#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "cutscenes.h"   // cut_accident, cut_splinter_* (rescomp)
#include "cut_kiss_near.h"  // (05/11) kiss_tiles / kiss_map / kiss_delta (NEAR: se leen crudos)
#include "cut_city.h"       // (07/12) city_pal (NEAR)
#include "cut_city_far.h"   // (07/12) city_0/1/2 (tiles crudos, FAR) + cut_city_bubble
#include "audio.h"       // thank_you_vo, come_get_vo, shell_brain_vo, there_is_vo, spring_vo
#include "build_config.h" // (06/12) TMNT_LANG
#include "cut_techno_pal.h"  // (29/10) animacion por paleta del fondo del Technodrome (generado)
#include "cut_kiss.h"        // (30/10) medidas de la cutscene del beso (generado)
#include "hud.h"         // numJugadores, playerChar
#include "enemy.h"        // (22/11) sprVramFits
#include "cut_skate_far.h"   // (23/11) cut_skate_leo/raph/don/mike (FAR)
#include "roof_april_far.h"  // (22/11) roof_tiny / roof_far / roof_near: las tortugas cayendo (FAR)

#define CUT_HOLD_SECS   4
#define CUT_FADE_TICKS 20

// ---------------------------------------------------------------------------
// (22/11) LAS TORTUGAS SALEN DISPARADAS de la Van en la cutscene del choque (SCENE_CUT_VAN)
// ---------------------------------------------------------------------------
// Pedido de la comunidad/Gustavo: en vez del sprite fijo de Leo, cada tortuga que juega sale de la Van con la pose de
// "caida" de la cinematica de la azotea (roof_tiny / roof_far: la MISMA pose en dos tamanos, una fila de animacion por
// tortuga: 0 Leo, 1 Mike, 2 Don, 3 Raph) y queda flotando en SU lugar del arcade. El "zoom" es el del arcade: por
// SUSTITUCION de sprite (chico -> mediano), un tamano por vez, frenando al llegar.
// Posiciones: medidas sobre una captura del arcade con 4 jugadores (22/11). Cada personaje tiene su lugar fijo
// (no depende del puesto de jugador): Don arriba a la izquierda, Raph arriba a la derecha, Leo abajo a la izquierda y
// Mike abajo a la derecha. Son centros de celda en coordenadas de la imagen de 320x224 (el arcade es de 256: la imagen
// lleva 32 px de margen a cada lado). El tamano final es roof_far (el mas parecido al de la captura).
#define CUT_FALL_FLY_T      36    // cuadros que tarda en llegar a su lugar
#define CUT_FALL_STAGGER    12    // entre una tortuga y la siguiente (por puesto de jugador)
#define CUT_FALL_DELAY      10    // un respiro despues del fundido
#define CUT_FALL_TINY_T     14    // hasta aca el tamano chico; despues el mediano
#define CUT_FALL_X0        196    // centro de salida (la Van)
#define CUT_FALL_Y0         72
#define CUT_FALL_SPR_TILES 440    // pool de sprites de la cutscene (4 medianos de 99 + el chico en transito)
static const s16 cutFallEnd[4][2] = { { 114, 130 },   // Leo   (abajo-izquierda)
                                      { 227, 160 },   // Mike  (abajo-derecha)
                                      { 135,  49 },   // Don   (arriba-izquierda)
                                      { 246,  66 } }; // Raph  (arriba-derecha)

static Sprite*                cutFallSpr[4];
static u8                     cutFallSize[4];      // 0 chico, 1 mediano, 0xFF nada
static u8                     cutFallChar[4];
static u8                     cutFallN;

static void cutFallBegin(void) {
    cutFallN = numJugadores();
    if (cutFallN > 4) cutFallN = 4;
    for (u8 k = 0; k < 4; k++) { cutFallSpr[k] = NULL; cutFallSize[k] = 0xFF; cutFallChar[k] = (u8)(k < cutFallN ? (playerChar(k) & 3) : 0); }
}

static void cutFallStep(u16 t) {
    static const SpriteDefinition* const defs[2] = { &roof_tiny, &roof_far };
    static const s16 half[2][2] = { { 24, 32 }, { 36, 44 } };   // (ancho, alto) / 2 de la celda
    for (u8 k = 0; k < cutFallN; k++) {
        s16 tt = (s16)((s16)t - CUT_FALL_DELAY - (s16)(k * CUT_FALL_STAGGER));
        if (tt < 0) continue;                                    // todavia no sale
        u8 want = (tt < CUT_FALL_TINY_T) ? 0 : 1;
        if (want != cutFallSize[k]) {
            if (cutFallSpr[k]) { SPR_releaseSprite(cutFallSpr[k]); cutFallSpr[k] = NULL; cutFallSize[k] = 0xFF; }
            if (sprVramFits(defs[want]->maxNumTile)) {
                cutFallSpr[k] = SPR_addSprite(defs[want], -128, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
                if (cutFallSpr[k]) {
                    SPR_setAutoAnimation(cutFallSpr[k], FALSE);
                    SPR_setAnimAndFrame(cutFallSpr[k], cutFallChar[k], 0);
                    SPR_setDepth(cutFallSpr[k], (s16)-cutFallEnd[cutFallChar[k]][1]);   // el de mas abajo, por delante
                    cutFallSize[k] = want;
                }
            }
        }
        if (cutFallSpr[k]) {
            s16 x1 = cutFallEnd[cutFallChar[k]][0], y1 = cutFallEnd[cutFallChar[k]][1];
            s32 q = (tt >= CUT_FALL_FLY_T) ? 256 : ((s32)tt * 256) / CUT_FALL_FLY_T;     // 0..256
            s32 e = 65536 - (256 - q) * (256 - q);                                         // frena al llegar (ease-out)
            s32 x = CUT_FALL_X0 + ((s32)(x1 - CUT_FALL_X0) * e) / 65536;
            s32 y = CUT_FALL_Y0 + ((s32)(y1 - CUT_FALL_Y0) * e) / 65536;
            SPR_setPosition(cutFallSpr[k], (s16)(x - half[cutFallSize[k]][0]), (s16)(y - half[cutFallSize[k]][1]));
        }
    }
}

// (08/12) SONIDO DEL CHOQUE de la camioneta (solo con fall = TRUE: showCutVan). Arcade: comando 0x1A al mostrar el dibujo (efecto FM del
// Z80, renderizado en van_crash_sfx). FULL: esa muestra, una vez, al empezar la imagen. LITE no la lleva (21 KB de ROM): encadena
// TRES explosiones de foot soldiers (foot_soldier_explode, 1,2 s) a los 0, 16 y 34 cuadros, alternando CH2 y CH3 para que se superpongan.
static void cutCrashSfx(u16 held) {
#if TMNT_FULL
    if (held == 0) XGM2_playPCMEx(van_crash_sfx, sizeof(van_crash_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
#else
    if (held == 0 || held == 34) XGM2_playPCMEx(foot_soldier_explode, sizeof(foot_soldier_explode), SOUND_PCM_CH2, 15, TRUE, FALSE);
    else if (held == 16)         XGM2_playPCMEx(foot_soldier_explode, sizeof(foot_soldier_explode), SOUND_PCM_CH3, 15, TRUE, FALSE);
#endif
}

// (27/10) ovl: sprite opcional sobre la imagen (la tortuga del choque), con su
// paleta en PAL1; se funde junto con el fondo.
// (20/11) keepMusic: el tema que viene del nivel (stage clear del skate, tocado UNA vez desde el choque) no se
// corta al entrar a la cutscene: termina solo, o se apaga con el fundido final si todavia suena.
// (22/11) fall: TRUE = las tortugas que juegan caen sobre la imagen (cutFallBegin/cutFallStep).
static SceneId cutImage(const Image* img, const SpriteDefinition* ovl, s16 ovlX, s16 ovlY,
                        SceneId next, bool keepMusic, bool fall) {
    clearSceneEx(keepMusic);          // paletas en negro, planos y sprites limpios
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    VDP_setBackgroundColor(0);
    if (ovl) {
        SPR_end();
        SPR_initEx(96);               // un sprite de 64 tiles
    } else if (fall) {
        SPR_end();
        SPR_initEx(CUT_FALL_SPR_TILES);
        cutFallBegin();
    }
    VDP_drawImageEx(BG_B, img,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    u16 pal[32];
    u16 lastCol = 15;
    memcpy(pal, img->palette->data, 16 * sizeof(u16));
    if (ovl) {
        Sprite* s = SPR_addSprite(ovl, ovlX, ovlY, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (s) {
            SPR_setAutoAnimation(s, FALSE);
            memcpy(pal + 16, ovl->palette->data, 16 * sizeof(u16));
            lastCol = 31;
        }
        SPR_update();
    }
    SYS_doVBlankProcess();
    if (fall) {                       // las tortugas comparten esta paleta (PAL1)
        memcpy(pal + 16, FAR_SAFE(roof_far.palette->data, 32), 16 * sizeof(u16));
        lastCol = 31;
    }
    PAL_fadeIn(0, lastCol, pal, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    u16 timer = (u16)((IS_PAL_SYSTEM ? 50 : 60) * CUT_HOLD_SECS);
    u16 prev = 0xFFFF;
    u16 held = 0;
    while (timer > 0) {
        timer--;
        if (fall) { cutCrashSfx(held); cutFallStep(held++); }
        u16 v = JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2);
        if ((v & ~prev & BUTTON_START) && prev != 0xFFFF) break;
        prev = v;
        SPR_update();
        SYS_doVBlankProcess();
    }

    if (keepMusic) XGM2_fadeOutAndStop(CUT_FADE_TICKS - 4);   // la musica se va con el fundido a negro
    clearScene();                     // fundido a negro
    if (keepMusic) XGM2_setLoopNumber(-1);                // el stage clear va con loop 0 (ver level6_1.c)
    if (ovl || fall) {
        SPR_end();
        SPR_initEx(752);              // lo que esperan las demas escenas
    }
    return next;
}

// (27/10) Posicion (pantalla) del sprite de la tortuga: la de LEO_TURTLES.png
#define CUT_TURTLE_X    80
#define CUT_TURTLE_Y    96

SceneId showCutVan(void) {
    // (22/11) Antes: el sprite fijo de Leo (cut_leo) si jugaba Leo. Ahora cada tortuga que juega CAE desde la Van
    // (cutFallStep, con las poses de caida de la cinematica de la azotea).
    return cutImage(&cut_accident, NULL, CUT_TURTLE_X, CUT_TURTLE_Y, SCENE_S5_TITLE, TRUE, TRUE);
}

// ---------------------------------------------------------------------------
// SCENE_CUT_SKATE (23/11) -- tras el jefe Mouser de la autopista, SOLO en Mega Mode
// ---------------------------------------------------------------------------
// Las cuatro tortugas en patineta sobre un fondo de color plano (el rosa del ejemplo de Gustavo, (194,33,155)).
// Cada una es UN sprite grande con su propia linea de paleta (4 tortugas = 39 colores, no entran en una) y 10
// cuadros que van de chico a tamano real (tools/gen_cut_skate.py, cut_skate_far.res). Salen del mismo punto de
// fuga (SKT_X0/Y0), cada una un rato despues de la anterior (SKT_STAGGER), creciendo y yendo a su lugar con un
// frenado al final; asi las cuatro "encajan" como en la imagen. La capa: Mike por delante de Raph y Raph por delante de Don (se agregan en ese orden). Con el ejemplo calzado a escala 1.0: las posiciones son la esquina de la caja de cada tortuga.
// START la saltea. En Arcade no existe: pasa de largo al 4-2.
#if TMNT_LITE
// (07/12) LITE: sin la cutscene de las patinetas (cut_skate_far.res no esta en la ROM, tools/gen_lite_res.py): de la autopista se
// pasa directo al 4-2, como en Arcade.
SceneId showCutSkate(void) { return SCENE_6_1; }
#else
#define SKT_FRAMES        10     // cuadros por hoja (gen_cut_skate.py: SCALES)
#define SKT_STEP_TICKS     4     // cuantos cuadros de pantalla dura cada tamano
#define SKT_STAGGER       13     // entre una tortuga y la siguiente (primos con el paso: nunca dos subidas a la vez)
#define SKT_DELAY          8     // respiro despues del fundido
#define SKT_HOLD_SECS      3     // se quedan quietas con la composicion final
#define SKT_X0           160     // punto de fuga: centro de la pantalla...
#define SKT_Y0           104     // ...un poco hacia arriba
#define SKT_BG_RGB      0xC2219B // el color plano del fondo
#define SKT_SPR_TILES    752

typedef struct {
    const SpriteDefinition* def;
    s16 x, y;           // esquina (de la caja) en la composicion final
    s16 w, h;           // medida de la caja de la tortuga (la celda va redondeada a 8)
    u8  pal;
} SktTurtle;

// En el orden de las capas: la primera queda por delante
static const SktTurtle sktTurtle[4] = {
    { &cut_skate_mike,  81, 108,  81, 105, PAL2 },   // (23/11) Mike por delante de Raph
    { &cut_skate_raph, 105,  61,  64,  76, PAL0 },
    { &cut_skate_don,  143,  19, 102,  98, PAL1 },
    { &cut_skate_leo,  150,  94,  95, 131, PAL3 },
};

SceneId showCutSkate(void) {
    if (gameMode == GAME_MODE_ARCADE) return SCENE_6_1;   // en Arcade la autopista sigue como siempre

    clearSceneEx(TRUE);               // sigue el jingle del final del nivel si todavia suena
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    SPR_end();
    SPR_initEx(SKT_SPR_TILES);
    VDP_setBackgroundColor(0);        // indice 0 de PAL0 = el color plano

    Sprite* spr[4];
    u16 pal[64];
    memset(pal, 0, sizeof(pal));
    for (u8 i = 0; i < 4; i++) {
        const SktTurtle* t = &sktTurtle[i];
        spr[i] = SPR_addSprite(t->def, t->x, t->y, TILE_ATTR(t->pal, FALSE, FALSE, FALSE));
        if (spr[i]) {
            SPR_setAutoAnimation(spr[i], FALSE);
            SPR_setFrame(spr[i], 0);
            SPR_setVisibility(spr[i], HIDDEN);
        }
        memcpy(pal + 16 * t->pal, FAR_SAFE(t->def->palette->data, 32), 16 * sizeof(u16));   // (23/11) por LINEA de paleta, no por orden de capa
    }
    pal[0] = RGB24_TO_VDPCOLOR(SKT_BG_RGB);   // el 0 de PAL0 es el fondo (la de Raph lo trae transparente)
    SPR_update();
    SYS_doVBlankProcess();

    PAL_fadeIn(0, 63, pal, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    const u16 span = (u16)(SKT_FRAMES * SKT_STEP_TICKS);          // cuadros de pantalla que dura una tortuga
    const u16 total = (u16)(SKT_DELAY + 3 * SKT_STAGGER + span + fps * SKT_HOLD_SECS);
    u16 prev = 0xFFFF;
    for (u16 t = 0; t < total; t++) {
        for (u8 i = 0; i < 4; i++) {
            if (!spr[i]) continue;
            const s16 t0 = (s16)(SKT_DELAY + i * SKT_STAGGER);
            if ((s16)t < t0) continue;
            u16 e = (u16)((s16)t - t0);                          // cuadros desde que sale
            if (e >= span) e = (u16)(span - 1);
            const SktTurtle* st = &sktTurtle[i];
            const u8 k = (u8)(e / SKT_STEP_TICKS);                // cuadro (tamano) actual
            // progreso 0..256 con frenado al final: p' = 256 - (256-p)^2/256
            const s32 p = (s32)e * 256 / (span - 1);
            const s32 q = 256 - ((256 - p) * (256 - p)) / 256;
            // esquina de la caja = final + (punto de fuga - centro final) * (1 - q)
            const s32 cx = st->x + st->w / 2, cy = st->y + st->h / 2;
            const s16 px = (s16)(st->x + ((SKT_X0 - cx) * (256 - q)) / 256);
            const s16 py = (s16)(st->y + ((SKT_Y0 - cy) * (256 - q)) / 256);
            SPR_setVisibility(spr[i], VISIBLE);
            SPR_setFrame(spr[i], k);
            SPR_setPosition(spr[i], px, py);
        }
        u16 v = JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2);
        if ((v & ~prev & BUTTON_START) && prev != 0xFFFF) break;
        prev = v;
        SPR_update();
        SYS_doVBlankProcess();
    }

    XGM2_fadeOutAndStop(CUT_FADE_TICKS - 4);   // si el jingle sigue, se va con el fundido a negro
    clearScene();                     // fundido a negro
    XGM2_setLoopNumber(-1);
    SPR_end();
    SPR_initEx(752);                  // lo que esperan las demas escenas
    return SCENE_6_1;
}
#endif // TMNT_LITE (cutscene del skate)

// ---------------------------------------------------------------------------
// SCENE_CUT_SPLINTER
// ---------------------------------------------------------------------------
#define SPL_MOUTH_X      168
#define SPL_MOUTH_Y      104
#define SPL_FRAMES        13
#define SPL_PRE_TICKS     24     // quieto un momento antes de hablar
#define SPL_TALK_NTSC     74     // la voz dura 1,24 s: 74 cuadros a 60 Hz ...
#define SPL_TALK_PAL      62     // ... y 62 a 50 Hz
#define SPL_POST_SECS      2     // se queda con el ultimo cuadro
#define SPL_VO_PRIO       15

static bool splStart(u16* prev) {
    u16 v = JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2);
    bool go = (v & ~(*prev) & BUTTON_START) != 0;
    *prev = v;
    return go;
}

// (28/11) Tema propio de una cutscene: UNA pasada (setLoopNumber(0) ANTES del play: el driver latchea el numero de loops
// al hacer play) y despues de que termine la musica de victoria que venga del nivel (sobre negro, tope 5 s). Quien lo
// arranca restaura XGM2_setLoopNumber(-1) al salir (cutThemeEnd). Va ANTES de las voces: XGM2_play reinicia el driver
// y cortaria el PCM.
#define CUT_THEME_VOL  80
static void cutThemeStart(const u8* track) {
    victoryMusicWait(5);
    victoryMusicEnd();
    XGM2_setLoopNumber(0);
#if TMNT_FULL
    playMusicVol(track, CUT_THEME_VOL);
#else
    (void)track;   // (07/12) LITE: sin la musica propia de las cutscenes (sus pistas son vgm vacios, tools/gen_lite_res.py)
#endif
}
static void cutThemeEnd(void) {
    if (XGM2_isPlaying()) XGM2_fadeOutAndStop(CUT_FADE_TICKS - 4);   // si sigue sonando, se va con el fundido
    clearScene();                     // fundido a negro
    XGM2_setLoopNumber(-1);
}

SceneId showCutSplinter(void) {
    clearSceneEx(victoryMusic);       // (28/11) la musica de victoria de la fabrica sigue por esta cutscene (en Arcade; en Mega la reemplaza el tema)
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    VDP_setBackgroundColor(0);
    SPR_end();
    SPR_initEx(64);                   // un solo sprite de 40 tiles

    VDP_drawImageEx(BG_B, &cut_splinter_bg,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    Sprite* mouth = SPR_addSprite(&cut_splinter_mouth, SPL_MOUTH_X, SPL_MOUTH_Y,
                                  TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (mouth) {
        SPR_setAutoAnimation(mouth, FALSE);
        SPR_setFrame(mouth, 0);
    }
    SPR_update();
    SYS_doVBlankProcess();
    PAL_fadeIn(0, 15, cut_splinter_bg.palette->data, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    // (05/12) la boca dura lo que dura la voz (sizeof / 6650 Hz): el doblaje al espanol es mas largo que el ingles.
    // En ingles da lo mismo que antes (8248 B -> 74 cuadros NTSC / 62 PAL = SPL_TALK_*).
    const u16 talk = (u16)(((u32)sizeof(thank_you_vo) * fps) / 6650);
    u16 prev = 0xFFFF;
    bool skip = FALSE;

    for (u16 t = 0; t < SPL_PRE_TICKS && !skip; t++) {
        skip = splStart(&prev) && prev != 0xFFFF;
        SPR_update();
        SYS_doVBlankProcess();
    }
    // (28/11) "Thank You My Turtles" (2,6 s) arranca junto con la voz, SOLO en Mega Mode (antes que la voz: XGM2_play reinicia
    // el driver). En Arcade sigue la musica de victoria de la fabrica, como antes.
    bool theme = FALSE;
    if (!skip) {
        if (gameMode != GAME_MODE_ARCADE) { cutThemeStart(music_splinter_thanks); theme = TRUE; }
        XGM2_playPCMEx(thank_you_vo, sizeof(thank_you_vo), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
    }
    for (u16 t = 0; t < talk && !skip; t++) {
        if (mouth) SPR_setFrame(mouth, (s16)(((u32)t * SPL_FRAMES) / talk));
        skip = splStart(&prev);
        SPR_update();
        SYS_doVBlankProcess();
    }
    if (mouth) SPR_setFrame(mouth, 0);       // boca cerrada
    for (u16 t = 0; t < fps * SPL_POST_SECS && !skip; t++) {
        skip = splStart(&prev);
        SPR_update();
        SYS_doVBlankProcess();
    }
    if (skip) XGM2_stopPCM(SOUND_PCM_CH2);

    if (theme) {
        cutThemeEnd();
    } else {
        if (victoryMusic) XGM2_fadeOutAndStop(CUT_FADE_TICKS - 4);   // (28/11) si sigue sonando, se va con el fundido
        clearScene();                 // fundido a negro
    }
    SPR_end();
    SPR_initEx(752);                  // lo que esperan las demas escenas
    return gameModeSkip(SCENE_DOJO);   // (03/11) en modo ARCADE no hay dojo
}

// ---------------------------------------------------------------------------
// SCENE_CUT_SHREDDER_APRIL (28/10, despues de The Sewer)
// ---------------------------------------------------------------------------
// Shredder se lleva a April (fondo + April como sprite); Bebop y Rocksteady van
// en el primer plano (BG_A). Rocksteady provoca a las tortugas: suena
// "Come and get'em" y despues "shell-brain", con el globo en pantalla y la boca
// (sprite de 64x64, cerrada/abierta) moviendose mientras dura cada voz. Al
// terminar el globo desaparece y la boca queda cerrada. START la saltea.
// Arte: tools/gen_cut_sewer.py. Paletas: fondo PAL0, April PAL1, primer plano,
// boca y globo PAL2.
#define SWR_APRIL_X      120
#define SWR_APRIL_Y       80
#define SWR_MOUTH_X      222
#define SWR_MOUTH_Y      160
#define SWR_BUBBLE_X     192
#define SWR_BUBBLE_Y      96
#define SWR_PRE_TICKS     45     // quieto antes de que hable
#define SWR_GAP_TICKS      8     // entre las dos frases
#define SWR_MOUTH_TICKS    6     // cuadros por posicion de la boca
#define SWR_END_OPEN      10     // al sacar el globo: la boca abierta un instante
#define SWR_POST_SECS      3     // se queda con el cuadro final
#define SWR_VO_RATE    6650      // Hz de los WAV (audio.res los deja a 6650, halfRate)

// Habla durante 'ticks' cuadros (la boca abre y cierra). TRUE si se salteo.
static bool swrTalk(Sprite* mouth, u16 ticks, u16* prev) {
    bool skip = FALSE;
    for (u16 t = 0; t < ticks && !skip; t++) {
        if (mouth) SPR_setFrame(mouth, (s16)((t / SWR_MOUTH_TICKS) & 1 ? 0 : 1));
        skip = splStart(prev);
        SPR_update();
        SYS_doVBlankProcess();
    }
    if (mouth) SPR_setFrame(mouth, 0);
    return skip;
}

static bool swrWait(u16 ticks, u16* prev) {
    bool skip = FALSE;
    for (u16 t = 0; t < ticks && !skip; t++) {
        skip = splStart(prev);
        SPR_update();
        SYS_doVBlankProcess();
    }
    return skip;
}

SceneId showCutShredderApril(void) {
    clearSceneEx(victoryMusic);       // (28/11) si el Cowabunga arranco la musica de victoria, sigue por esta cutscene
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    VDP_setBackgroundColor(0);
    SPR_end();
    SPR_initEx(320);                  // April (160 tiles) + boca (64) + globo (48)

    u16 ti = TILE_USER_INDEX;
    VDP_drawImageEx(BG_B, &cut_sewer_bg, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, ti),
                    0, 0, FALSE, TRUE);
    ti = (u16)(ti + cut_sewer_bg.tileset->numTile);
    VDP_drawImageEx(BG_A, &cut_sewer_fg, TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, ti),
                    0, 0, FALSE, TRUE);

    Sprite* april = SPR_addSprite(&cut_sewer_april, SWR_APRIL_X, SWR_APRIL_Y,
                                  TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    Sprite* mouth = SPR_addSprite(&cut_sewer_mouth, SWR_MOUTH_X, SWR_MOUTH_Y,
                                  TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    Sprite* bubble = SPR_addSprite(LRES(cut_sewer_bubble), SWR_BUBBLE_X, SWR_BUBBLE_Y,
                                   TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (april) SPR_setAutoAnimation(april, FALSE);
    if (mouth) { SPR_setAutoAnimation(mouth, FALSE); SPR_setFrame(mouth, 0); }
    if (bubble) { SPR_setAutoAnimation(bubble, FALSE); SPR_setVisibility(bubble, HIDDEN); }
    SPR_update();

    u16 pal[48];
    memcpy(pal, cut_sewer_bg.palette->data, 16 * sizeof(u16));
    memcpy(pal + 16, cut_sewer_april.palette->data, 16 * sizeof(u16));
    memcpy(pal + 32, cut_sewer_fg.palette->data, 16 * sizeof(u16));
    SYS_doVBlankProcess();
    cutThemeStart(music_turtle_soup);  // (28/11) "Tonight I dine on Turtle Soup" (antes termina la musica de victoria de The Sewer)
    PAL_fadeIn(0, 47, pal, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    u16 prev = 0xFFFF;
    bool skip = FALSE;

    skip = swrWait(SWR_PRE_TICKS, &prev) && prev != 0xFFFF;
    if (!skip) {
        if (bubble) SPR_setVisibility(bubble, VISIBLE);
        XGM2_playPCMEx(come_get_vo, sizeof(come_get_vo), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
        skip = swrTalk(mouth, (u16)(((u32)sizeof(come_get_vo) * fps) / SWR_VO_RATE), &prev);
    }
#if TMNT_LANG != TMNT_LANG_ES
    // (06/12) En espanol la voz (ven_por_ella.wav) es una sola toma: el "shell-brain" en ingles no suena despues.
    if (!skip) skip = swrWait(SWR_GAP_TICKS, &prev);
    if (!skip) {
        XGM2_playPCMEx(shell_brain_vo, sizeof(shell_brain_vo), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
        skip = swrTalk(mouth, (u16)(((u32)sizeof(shell_brain_vo) * fps) / SWR_VO_RATE), &prev);
    }
#endif
    if (bubble) SPR_setVisibility(bubble, HIDDEN);
    // (03/11) Despues del dialogo de Rocksteady, la risa de Shredder (2,4 s: entra
    // entera en el instante de la boca + los SWR_POST_SECS finales).
    if (!skip)
        XGM2_playPCMEx(shredder_laugh_sfx, sizeof(shredder_laugh_sfx), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
    if (!skip) {                      // sin globo, la boca abierta un instante y se cierra
        if (mouth) SPR_setFrame(mouth, 1);
        skip = swrWait(SWR_END_OPEN, &prev);
        if (mouth) SPR_setFrame(mouth, 0);
    }
    if (!skip) skip = swrWait((u16)(fps * SWR_POST_SECS), &prev);
    if (skip) XGM2_stopPCM(SOUND_PCM_CH2);

    cutThemeEnd();
    SPR_end();
    SPR_initEx(752);                  // lo que esperan las demas escenas
    return SCENE_S3_TITLE;
}

// ---------------------------------------------------------------------------
// SCENE_CUT_TECHNODROME (29/10, antes del nivel del Technodrome)
// ---------------------------------------------------------------------------
// Fondo PAL0 (BG_B), Technodrome PAL1 (BG_A), globo PAL2 y las tortugas PAL3 (sprites). La VRAM va
// justa (881 + 460 tiles de planos), asi que se usa el plano de 64x32 (el de mas espacio de tiles:
// 1424 de usuario).
// (29/11) TORTUGAS DE LOS JUGADORES = el primer cuadro de "caminar hacia arriba" (ANIM_WALK_BACK, de
// espaldas) de la hoja de cada una: no hay sprites nuevos. Se muestran desde las rodillas (los pies
// quedan fuera de pantalla) y repartidas a ambos lados del centro: las de la izquierda miran a la
// derecha (el arte tal cual) y las de la derecha a la izquierda (espejadas). La paleta es la de las
// tortugas (playerSheetPalette: respeta COLOR MODE) en PAL3. Cada hoja es de 13x13 tiles, y de cada
// cuadro se suben solo sus ~30-40 tiles: van A MANO (sin SPR_FLAG_AUTO_VRAM_ALLOC, que reservaria el
// maximo de la hoja) en el hueco de la ventana (0xD000-0xDFFF, 128 tiles; ver cinematic_fire.c) y en
// el resto libre del final de la VRAM (0xF700-0xFFFF, 72 tiles). Al globo le alcanza el motor de sprites.
#define TCH_BUBBLE_TILES   32
#define TCH_BUBBLE_SECS      2     // el globo sale a los 2 s
#define TCH_TOTAL_SECS      10     // la musica dura 9,8 s (una pasada)
#define TCH_MUSIC_VOL       80
#define TCH_PAL_STEP_TICKS   8     // ticks por paso de la animacion de paleta (5 pasos = un ciclo)
#if TMNT_LITE
#define TCH_BUBBLE_DX     -27     // el globo va sobre la cabeza de la tortuga del jugador 1 (mira a la derecha)
#define TCH_BUBBLE_Y       146
#define TCH_TURTLE_Y       145    // y del cuadro de 104x104: el borde inferior de la pantalla cae en las rodillas
#define TCH_TURTLE_CX       52    // centro del cuerpo dentro del cuadro
#else
// (13/12) Tortugas del artista (cut_tt_*): celda de 56x56 con el centro del caparazon en (28, 20).
#define TCH_BUBBLE_DX     -36     // la cola del globo (a 36 px de su borde izquierdo) cae sobre la cabeza
#define TCH_BUBBLE_Y       122
#define TCH_TT_REF_X        28    // = REF_X / REF_Y de tools/gen_cut_techno_turtles.py
#define TCH_TT_REF_Y        20
#define TCH_TT_SHELL_Y     178    // y del centro del caparazon de la tortuga parada (los pies quedan ~28 px mas abajo)
#define TCH_TT_TARGET_Y    112    // a donde llegan: el vientre del Technodrome
#define TCH_TT_ARC          40    // cuanto sube de mas el salto (px)
#define TCH_TT_JUMP_SECS10  55    // el primer salto, en decimas de segundo (el globo sale a los 2 s)
#define TCH_TT_FLIGHT_SECS10 20   // duracion del vuelo de cada tortuga
#define TCH_TT_WINDUP       14    // ticks con el cuadro de impulso
#define TCH_TT_STAGGER      20    // ticks entre una tortuga y la siguiente
#endif
#define TCH_GAP_A         1664    // 0xD000 / 32
#define TCH_GAP_A_LEN      128
#define TCH_GAP_B         1976    // 0xF700 / 32
#define TCH_GAP_B_LEN       72
// Centros (x) de las tortugas segun cuantos juegan, de izquierda a derecha (jugador 1 primero).
static const s16 tchCX[4][4] = {
    { 160,   0,   0,   0 },
    { 125, 195,   0,   0 },
    {  70, 125, 195,   0 },
    {  70, 125, 195, 250 } };

#if !TMNT_LITE
// (13/12) Las tortugas de los jugadores en el aire. 'tchTTDef' va en el orden de playerChar(): 0 Leo, 1 Mike, 2 Don, 3 Raph.
typedef struct { Sprite* spr; s16 x0, tx; u8 frame; bool gone; } TchTT;
static TchTT tchTT[MAX_PLAYERS];
static const SpriteDefinition* const tchTTDef[4] = { &cut_tt_leo, &cut_tt_mike, &cut_tt_don, &cut_tt_raph };

// Un tick de la animacion: parada -> impulso (cuadro 1) -> vuelo (cuadros 2..5, de grande a chico) hacia (tx, TARGET_Y), donde
// desaparece. El salto de cada una arranca TCH_TT_STAGGER ticks despues de la anterior; la trayectoria es una parabola.
static void tchTTStep(u8 n, u16 t, u16 fps) {
    const u16 start0 = (u16)(fps * TCH_TT_JUMP_SECS10 / 10);
    const u16 flight = (u16)(fps * TCH_TT_FLIGHT_SECS10 / 10);
    for (u8 k = 0; k < n; k++) {
        TchTT* a = &tchTT[k];
        if (!a->spr || a->gone) continue;
        const s16 dt = (s16)(t - (u16)(start0 + k * TCH_TT_STAGGER));
        if (dt < 0) continue;
        u8 fr;
        if (dt < TCH_TT_WINDUP) {
            fr = 1;
        } else {
            const u16 f = (u16)(dt - TCH_TT_WINDUP);
            if (f >= flight) { SPR_setVisibility(a->spr, HIDDEN); a->gone = TRUE; continue; }
            const s32 p = (s32)(((u32)f << 8) / flight);                    // 0..255
            fr = (u8)(2 + (p < 51 ? 0 : p < 115 ? 1 : p < 179 ? 2 : 3));
            const s32 x = a->x0 + (((s32)(a->tx - a->x0) * p) >> 8);
            const s32 y = TCH_TT_SHELL_Y + (((s32)(TCH_TT_TARGET_Y - TCH_TT_SHELL_Y) * p) >> 8)
                        - ((TCH_TT_ARC * 4 * p * (256 - p)) >> 16);
            SPR_setPosition(a->spr, (s16)(x - TCH_TT_REF_X), (s16)(y - TCH_TT_REF_Y));
        }
        if (fr != a->frame) { a->frame = fr; SPR_setAnimAndFrame(a->spr, 0, fr); }
    }
}
#endif

SceneId showCutTechnodrome(void) {
    clearScene();
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    SPR_end();
    VDP_setPlaneSize(64, 32, TRUE);   // ~1440 tiles de usuario
    VDP_setWindowAddress(0xE000);     // la ventana no se usa: libera 0xD000-0xDFFF para tiles de las tortugas
    VDP_setBackgroundColor(0);
    SPR_initEx(TCH_BUBBLE_TILES + 4); // solo el globo; las tortugas van con VRAM manual

    u16 ti = TILE_USER_INDEX;
    VDP_drawImageEx(BG_B, &cut_techno_bg, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, ti),
                    0, 0, FALSE, TRUE);
    ti = (u16)(ti + cut_techno_bg.tileset->numTile);
    VDP_drawImageEx(BG_A, &cut_techno_fg, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, ti),
                    0, 0, FALSE, TRUE);

    // Las tortugas de los jugadores (ver arriba). 'segUsed' = tiles ya usados de cada hueco.
    u8 n = numJugadores();
    if (n > MAX_PLAYERS) n = MAX_PLAYERS;
    if (n < 1) n = 1;
    u16 segUsed[2] = { 0, 0 };
    static const u16 segBase[2] = { TCH_GAP_A, TCH_GAP_B };
    static const u16 segLen[2]  = { TCH_GAP_A_LEN, TCH_GAP_B_LEN };
    s16 firstCX = tchCX[n - 1][0];
#if !TMNT_LITE
    // (13/12) Las tortugas del artista: 6 cuadros cada una (0 parada, 1 impulso, 2..5 en el aire). Un recorte distinto por cuadro,
    // asi que a cada una se le reserva a mano el maximo de tiles de sus cuadros (mismos huecos de VRAM que arriba).
    for (u8 k = 0; k < n; k++) {
        tchTT[k].spr = NULL;
        const u8 ch = (u8)(playerChar(k) & 3);
        const SpriteDefinition* def = tchTTDef[ch];
        u16 need = 0;
        for (u16 f = 0; f < def->animations[0]->numFrame; f++) {
            const u16 nt = def->animations[0]->frames[f]->tileset->numTile;
            if (nt > need) need = nt;
        }
        u8 seg = 0;
        if (segUsed[0] + need > segLen[0]) seg = 1;
        if (segUsed[seg] + need > segLen[seg]) continue;       // no entra (no deberia pasar)
        const u16 base = (u16)(segBase[seg] + segUsed[seg]);
        segUsed[seg] = (u16)(segUsed[seg] + need);
        const s16 cx = tchCX[n - 1][k];
        Sprite* t = SPR_addSpriteEx(def, (s16)(cx - TCH_TT_REF_X), (s16)(TCH_TT_SHELL_Y - TCH_TT_REF_Y),
                                    TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, base),
                                    SPR_FLAG_AUTO_TILE_UPLOAD);
        if (!t) continue;
        SPR_setAutoAnimation(t, FALSE);
        SPR_setAnimAndFrame(t, 0, 0);
        // (17/12) Estaba al reves (reporte de Gustavo): Leo y Mike vienen dibujados con el arma del lado derecho de la imagen, Don y
        // Raph del izquierdo. Las de la mitad izquierda de la pantalla tienen que mirar a la derecha y las de la derecha a la izquierda.
        const bool nativeLeft = (ch < 2);
        SPR_setHFlip(t, nativeLeft ? (cx > 160) : (cx <= 160));
        tchTT[k].spr = t;
        tchTT[k].x0 = cx;
        tchTT[k].tx = (s16)(160 + (cx - 160) / 6);
        tchTT[k].frame = 0;
        tchTT[k].gone = FALSE;
    }
#else
    for (u8 k = 0; k < n; k++) {
        const SpriteDefinition* def = playerSheetDef((u8)(playerChar(k) & 3));   // (06/12) segun COLOR MODE
        if (ANIM_WALK_BACK >= def->numAnimation) continue;
        const u16 need = def->animations[ANIM_WALK_BACK]->frames[0]->tileset->numTile;
        u8 seg = 0;
        if (segUsed[0] + need > segLen[0]) seg = 1;
        if (segUsed[seg] + need > segLen[seg]) continue;       // no entra (no deberia pasar)
        const u16 base = (u16)(segBase[seg] + segUsed[seg]);
        segUsed[seg] = (u16)(segUsed[seg] + need);
        const s16 cx = tchCX[n - 1][k];
        Sprite* t = SPR_addSpriteEx(def, (s16)(cx - TCH_TURTLE_CX), TCH_TURTLE_Y,
                                    TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, base),
                                    SPR_FLAG_AUTO_TILE_UPLOAD);
        if (!t) continue;
        SPR_setAutoAnimation(t, FALSE);
        SPR_setAnimAndFrame(t, ANIM_WALK_BACK, 0);
        SPR_setHFlip(t, cx > 160);                              // la derecha mira a la izquierda
    }
#endif

    // El globo "There it is" sobre la tortuga del jugador 1
    Sprite* bubble = SPR_addSprite(LRES(cut_techno_bubble), (s16)(firstCX + TCH_BUBBLE_DX), TCH_BUBBLE_Y,
                                   TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (bubble) { SPR_setAutoAnimation(bubble, FALSE); SPR_setVisibility(bubble, HIDDEN); }
    SPR_update();

    u16 pal[64];
    memcpy(pal, cut_techno_bg.palette->data, 16 * sizeof(u16));
    memcpy(pal + 16, cut_techno_fg.palette->data, 16 * sizeof(u16));
    memcpy(pal + 32, LRES(cut_techno_bubble)->palette->data, 16 * sizeof(u16));
#if TMNT_LITE
    memcpy(pal + 48, playerSheetPalette(), 16 * sizeof(u16));   // (29/11) paleta de las tortugas en PAL3
#else
    memcpy(pal + 48, cut_tt_leo.palette->data, 16 * sizeof(u16));   // (13/12) la del artista, igual para las cuatro (no sigue el COLOR MODE)
#endif
    pal[0] = 0;                       // el backdrop (indice 0 de PAL0) en negro
    SYS_doVBlankProcess();

    // Musica: una sola pasada. setLoopNumber va SIEMPRE antes del play (el
    // driver lo latchea en ese instante); se restaura al salir.
    XGM2_setLoopNumber(0);
#if TMNT_FULL   // (07/12) LITE: sin la musica de la cutscene
    playMusicVol(music_techno_cutscene, TCH_MUSIC_VOL);
#endif

    PAL_fadeIn(0, 63, pal, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) { SPR_update(); SYS_doVBlankProcess(); }

    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    u16 prev = 0xFFFF;
    bool skip = FALSE;
    const u16 total = (u16)(fps * TCH_TOTAL_SECS);
    for (u16 t = 0; t < total && !skip; t++) {
        if (t == fps * TCH_BUBBLE_SECS) {
            if (bubble) SPR_setVisibility(bubble, VISIBLE);
            // (27/11) La voz entra junto con el globo ("There it is", 0,6 s). (29/11) Suena SIEMPRE, juegue quien juegue.
            XGM2_playPCMEx(there_is_vo, sizeof(there_is_vo), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
        }
        // Venas del tunel: cuatro indices de PAL0 cambian de color en cada paso
        if (t % TCH_PAL_STEP_TICKS == 0) {
            const u16* row = TCH_PAL_ANIM[(t / TCH_PAL_STEP_TICKS) % TCH_PAL_STEPS];
            for (u8 k = 0; k < TCH_PAL_N; k++) PAL_setColor(TCH_PAL_IDX[k], row[k]);
        }
#if !TMNT_LITE
        if (t == (u16)(fps * TCH_TT_JUMP_SECS10 / 10) && bubble) SPR_setVisibility(bubble, HIDDEN);   // el globo se va con el primer salto
        tchTTStep(n, t, fps);
#endif
        skip = splStart(&prev);
        SPR_update();
        SYS_doVBlankProcess();
    }

    XGM2_setLoopNumber(-1);
    clearScene();                     // fundido a negro (y corta la musica)
    SPR_end();
    // (29/11) Se devuelve el hueco de la ventana y se limpian los tiles de las tortugas (los demas planos no
    // deben ver restos si despues usan esas direcciones de VRAM).
    VDP_setWindowAddress(0xD000);     // como lo deja VDP_setPlaneSize(64x32)
    VDP_fillTileData(0, TCH_GAP_A, TCH_GAP_A_LEN, TRUE);
    VDP_fillTileData(0, TCH_GAP_B, TCH_GAP_B_LEN, TRUE);
    SPR_initEx(752);                  // lo que esperan las demas escenas
    return SCENE_S6_TITLE;
}

#if TMNT_SLIM
// (07/12) LITE y (12/12) MEGA5: sin la cutscene de la ciudad (cut_city*.res no estan en la ROM, tools/gen_lite_res.py): del nivel de nieve
// se pasa directo al garage.
SceneId showCutCity(void) { return SCENE_4_1; }
#else
// ---------------------------------------------------------------------------
// SCENE_CUT_CITY (07/12, despues del nivel de nieve de Central Park): la ciudad vuelve a la normalidad
// ---------------------------------------------------------------------------
// Tres imagenes de 320x224 (arte del artista, res/images/lvl_central_park/0{1,2,3}_cena.png: ciudad congelada, intermedia y
// descongelada; las arma tools/gen_city_thaw.py -> cut_city.res / cut_city_far.res): se muestra la congelada con el tema
// "Spring is Here" (una pasada) y se pasa a la intermedia y a la descongelada con un FUNDIDO POR TILES (en orden disperso,
// CTY_PER_FRAME tiles por cuadro). Despues la tortuga del jugador 1 entra caminando desde la izquierda hasta la mitad de la pantalla
// y dice "Spring is here!" (globo, sin voz). START la saltea.
// Los 1120 tiles (40x28) de la imagen viven en BG_A (desde el 14/12; antes BG_B), un tile por slot sin deduplicar: cada tile nuevo se sube al mismo slot y su
// celda cambia de paleta (PAL0/PAL1/PAL2 = las tres imagenes; PAL3 = tortuga + globo). Los tiles estan en la zona FAR: se leen con
// FAR_SAFE y van directo al puerto del VDP (como tileCpu de stage_bg.c). La tortuga va con VRAM manual en el hueco de la ventana
// (igual que showCutTechnodrome) y el globo con el motor de sprites.
#define CTY_COLS          40
#define CTY_ROWS          28
#define CTY_TILES       1120      // CTY_COLS * CTY_ROWS
#define CTY_PER_FRAME     28      // tiles que cambian por cuadro: CTY_DIS_FRAMES cuadros por fundido
#define CTY_DIS_FRAMES    40      // CTY_TILES / CTY_PER_FRAME
#define CTY_STRIDE       523      // primo con 1120: recorre los tiles en orden disperso
#define CTY_HOLD0         50      // la congelada, quieta
#define CTY_HOLD1         30      // la intermedia, quieta
#define CTY_HOLD2         10      // la descongelada, quieta, antes de que entre la tortuga
#define CTY_WALK_TICKS   142      // 3 px cada 2 cuadros: de afuera de la pantalla al centro
#define CTY_END_HOLD     170      // con el globo
#define CTY_TURTLE_CX    160      // centro del cuerpo al detenerse (la mitad de la pantalla)
#define CTY_TURTLE_FOOT  212      // y de los pies (el suelo de la imagen: la calle)
#define CTY_TURTLE_BODY   52      // centro del cuerpo dentro del cuadro de 104x104
#define CTY_BUBBLE_DX    -36      // el globo de 64x32 sobre la cabeza (la cola cae a ~36 px de su borde izquierdo)
#define CTY_BUBBLE_Y     116      // cabeza en y(pies - 96 + 34) = 150; el globo termina justo arriba

static const u8* const ctyImg[3] = { city_0, city_1, city_2 };

// (14/12) EL RIO de la imagen sin nieve (arte del artista, 03_rio.png). La imagen 3 trae HUECOS (indice 0 = transparente) donde se
// ve el agua por las dos aberturas del muro (tools/gen_city_thaw.py) y DETRAS, en BG_B, va la tira del rio (40x3 tiles en las filas
// 20..22, con los indices de la paleta de la imagen 3 = PAL2). Las imagenes 1 y 2 son opacas: el rio no se ve hasta que el fundido
// pone los tiles de la imagen 3. Terminado el fundido, cada fila de tile del rio se corre de lado a lado (el oleaje de la cloaca y de
// la nieve: seno de +-CTY_WAVE_AMP px en 32 pasos, filas pares a un lado e impares al otro, parejas desfasadas). Scroll horizontal
// POR TILE (HSCROLL_TILE), sin tocar un solo tile de VRAM mientras ondula.
#define CTY_RIV_TY0        20     // fila de tiles donde arranca el rio
#define CTY_RIV_ROWS        3
#define CTY_RIV_TILES     120     // CTY_COLS * CTY_RIV_ROWS
#define CTY_WAVE_AMP        2     // px maximos (1..2: waveTab es de +-2)
static const s8 ctyWave[32] = {
     0,  0,  1,  1,  1,  2,  2,  2,  2,  2,  1,  1,  1,  0,  0,  0,
     0,  0, -1, -1, -1, -2, -2, -2, -2, -2, -1, -1, -1,  0,  0,  0 };
static s16 ctyScr[CTY_ROWS];     // tabla de scroll (una entrada por fila de tiles); static: la cola de DMA la lee despues

// Sube el tile 't' del arreglo 'data' (tiles de 4 bpp seguidos) al slot de VRAM 'slot' (directo al puerto: el slot ya esta en el
// plano, pero la celda que lo mira se cambia enseguida, en ctyDissolve).
static void ctyTileSrc(const u8* data, u16 t, u16 slot) {
    const u32* src = (const u32*)(data + ((u32)t << 5));
    if ((u32)src + 32 > 0x300000UL) src = (const u32*) FAR_SAFE(src, 32);
    vu32* const dp = (vu32*)VDP_DATA_PORT;
    VDP_setAutoInc(2);                  // la cola de DMA puede haberlo dejado en otro valor
    *(vu32*)VDP_CTRL_PORT = VDP_WRITE_VRAM_ADDR((u32)slot << 5);
    *dp = src[0]; *dp = src[1]; *dp = src[2]; *dp = src[3];
    *dp = src[4]; *dp = src[5]; *dp = src[6]; *dp = src[7];
}
static void ctyTile(u8 img, u16 t, u16 slot) { ctyTileSrc(ctyImg[img], t, slot); }

// Pasa 'n' tiles (desde el numero de orden 'k0') a la imagen 'img' (su tile + su paleta).
static void ctyDissolve(u8 img, u16 k0, u16 n, u16 base) {
    const u16 pal = (u16)(img << 13);   // PAL0 / PAL1 / PAL2
    for (u16 k = k0; k < (u16)(k0 + n); k++) {
        const u16 t = (u16)(((u32)k * CTY_STRIDE) % CTY_TILES);
        ctyTile(img, t, (u16)(base + t));
        VDP_setTileMapXY(BG_A, (u16)(pal | (base + t)), (u16)(t % CTY_COLS), (u16)(t / CTY_COLS));
    }
}

SceneId showCutCity(void) {
    clearScene();
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    SPR_end();
    VDP_setPlaneSize(64, 32, TRUE);   // ~1440 tiles de usuario: la imagen son 1120
    VDP_setWindowAddress(0xE000);     // la ventana no se usa: libera 0xD000-0xDFFF para los tiles de la tortuga
    VDP_setBackgroundColor(0);
    SPR_initEx(TCH_BUBBLE_TILES + 4); // solo el globo; la tortuga va con VRAM manual

    // (14/12) Scroll horizontal por fila de tile (el oleaje del rio) con las dos tablas en 0: el nivel anterior deja la suya sucia
    VDP_setScrollingMode(HSCROLL_TILE, VSCROLL_PLANE);
    for (u16 r = 0; r < CTY_ROWS; r++) ctyScr[r] = 0;
    VDP_setHorizontalScrollTile(BG_A, 0, ctyScr, CTY_ROWS, DMA);
    VDP_setHorizontalScrollTile(BG_B, 0, ctyScr, CTY_ROWS, DMA);

    // La imagen congelada completa (la pantalla sigue en negro: el fundido de paleta viene despues)
    const u16 base = TILE_USER_INDEX;
    for (u16 t = 0; t < CTY_TILES; t++) ctyTile(0, t, (u16)(base + t));
    for (u16 y = 0; y < CTY_ROWS; y++)
        for (u16 x = 0; x < CTY_COLS; x++)
            VDP_setTileMapXY(BG_A, (u16)(base + y * CTY_COLS + x), x, y);   // PAL0

    // (14/12) El rio detras (BG_B, PAL2 = la paleta de la imagen 3), a continuacion de los tiles de la imagen. Las columnas 40 y 63
    // repiten la 0 y la 39: el oleaje corre la fila hasta +-CTY_WAVE_AMP px y por el borde de la pantalla asoma esa columna.
    const u16 rbase = (u16)(base + CTY_TILES);
    for (u16 t = 0; t < CTY_RIV_TILES; t++) ctyTileSrc(city_river, t, (u16)(rbase + t));
    for (u16 r = 0; r < CTY_RIV_ROWS; r++) {
        const u16 row = (u16)(CTY_RIV_TY0 + r), t0 = (u16)(rbase + r * CTY_COLS);
        for (u16 c = 0; c < CTY_COLS; c++)
            VDP_setTileMapXY(BG_B, (u16)((2 << 13) | (t0 + c)), c, row);
        VDP_setTileMapXY(BG_B, (u16)((2 << 13) | t0), 40, row);
        VDP_setTileMapXY(BG_B, (u16)((2 << 13) | (t0 + CTY_COLS - 1)), 63, row);
    }

    // La tortuga del jugador 1, caminando hacia la derecha desde afuera de la pantalla por la izquierda
    Sprite* turtle = NULL;
    const SpriteDefinition* def = playerSheetDef((u8)(playerChar(0) & 3));   // segun COLOR MODE
    if (ANIM_WALK_FRONT < def->numAnimation) {
        turtle = SPR_addSpriteEx(def, (s16)(-104), (s16)(CTY_TURTLE_FOOT - PLAYER_FOOT_OFFSET),
                                 TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TCH_GAP_A),
                                 SPR_FLAG_AUTO_TILE_UPLOAD);
        if (turtle) SPR_setAnim(turtle, ANIM_WALK_FRONT);
    }
    Sprite* bubble = SPR_addSprite(LRES(cut_city_bubble), (s16)(CTY_TURTLE_CX + CTY_BUBBLE_DX), CTY_BUBBLE_Y,
                                   TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (bubble) { SPR_setAutoAnimation(bubble, FALSE); SPR_setVisibility(bubble, HIDDEN); }
    SPR_update();

    u16 pal[64];
    memcpy(pal, city_pal, 48 * sizeof(u16));                     // PAL0..PAL2: las tres imagenes
    memcpy(pal + 48, playerSheetPalette(), 16 * sizeof(u16));    // PAL3: tortuga + globo
    pal[0] = 0;                       // el backdrop (indice 0 de PAL0) en negro
    SYS_doVBlankProcess();

    cutThemeStart(music_spring);      // "Spring is Here": una pasada (6,9 s)
    PAL_fadeIn(0, 63, pal, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) { SPR_update(); SYS_doVBlankProcess(); }

    const u16 tD1 = CTY_HOLD0;                                   // fundido congelada -> intermedia
    const u16 tD2 = (u16)(tD1 + CTY_DIS_FRAMES + CTY_HOLD1);     // intermedia -> descongelada
    const u16 tW  = (u16)(tD2 + CTY_DIS_FRAMES + CTY_HOLD2);     // entra la tortuga
    const u16 tB  = (u16)(tW + CTY_WALK_TICKS);                  // se detiene: globo
    const u16 tEnd = (u16)(tB + CTY_END_HOLD);
    const s16 x0 = (s16)(-104);                                  // fuera de la pantalla (cuadro de 104 de ancho)
    const s16 x1 = (s16)(CTY_TURTLE_CX - CTY_TURTLE_BODY);
    const s16 dist = (s16)(x1 - x0);
    u16 prev = 0xFFFF;
    bool skip = FALSE;
    for (u16 t = 0; t < tEnd && !skip; t++) {
        skip = splStart(&prev);
        if (t >= tD1 && t < tD1 + CTY_DIS_FRAMES) ctyDissolve(1, (u16)((t - tD1) * CTY_PER_FRAME), CTY_PER_FRAME, base);
        if (t >= tD2 && t < tD2 + CTY_DIS_FRAMES) ctyDissolve(2, (u16)((t - tD2) * CTY_PER_FRAME), CTY_PER_FRAME, base);
        if (t >= tD2 + CTY_DIS_FRAMES) {     // (14/12) la imagen sin nieve ya esta completa: el rio ondula (cada 2 cuadros un paso)
            const u16 w0 = (u16)((t - tD2 - CTY_DIS_FRAMES) >> 1);
            for (u16 r = 0; r < CTY_RIV_ROWS; r++) {
                const s16 w = (s16)((s16)ctyWave[(u16)((w0 + (u16)((r >> 1) * 3)) & 31)] * CTY_WAVE_AMP / 2);
                ctyScr[CTY_RIV_TY0 + r] = (r & 1) ? w : (s16)-w;
            }
            VDP_setHorizontalScrollTile(BG_B, CTY_RIV_TY0, &ctyScr[CTY_RIV_TY0], CTY_RIV_ROWS, DMA_QUEUE);
        }
        if (turtle && t >= tW && t < tB) {
            s16 x = (s16)(x0 + (s16)((u32)(t - tW + 1) * dist / CTY_WALK_TICKS));
            SPR_setPosition(turtle, x, (s16)(CTY_TURTLE_FOOT - PLAYER_FOOT_OFFSET));
        }
        if (t == tB) {
            if (turtle) { SPR_setPosition(turtle, x1, (s16)(CTY_TURTLE_FOOT - PLAYER_FOOT_OFFSET)); SPR_setAnim(turtle, ANIM_IDLE); }
            if (bubble) SPR_setVisibility(bubble, VISIBLE);
            // (14/12) La voz entra junto con el globo ("Spring is here!", 0,8 s). Suena SIEMPRE, juegue quien juegue.
            XGM2_playPCMEx(spring_vo, sizeof(spring_vo), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
        }
        SPR_update();
        SYS_doVBlankProcess();
    }

    cutThemeEnd();                    // fundido a negro (y corta la musica si seguia)
    SPR_end();
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);   // (14/12) como lo deja clearScene (la tabla por tile ya no se lee)
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setWindowAddress(0xD000);     // como lo deja VDP_setPlaneSize(64x32)
    VDP_fillTileData(0, TCH_GAP_A, TCH_GAP_A_LEN, TRUE);
    SPR_initEx(752);                  // lo que esperan las demas escenas
    return SCENE_4_1;
}
#endif // TMNT_LITE (cutscene de la ciudad)

// ---------------------------------------------------------------------------
// SCENE_CUT_KISS (30/10, despues del garage)
// ---------------------------------------------------------------------------
// Dos planos de 40x28 tiles (la tortuga en BG_B con PAL0, April en BG_A con PAL1) y el globo como
// sprite (PAL2). Los 893 tiles unicos de los 24 cuadros se cargan una vez; de un cuadro al
// siguiente solo se reescriben los tiles del mapa que cambian (kiss_delta: ~2,6 KB en total, en tandas).
// (22/11) TORTUGAS DE ATRAS: con 2 a 4 jugadores, las demas tortugas se asoman detras de la que recibe el beso
// (arcade). Son 3 sprites de prioridad BAJA (kiss_back2/3/4 = poses de Mike, Don y Raph; la 1ra de atras es la del
// 2do puntaje, la 2da la del 3ro y la 3ra la del 4to) y los dos planos van con prioridad ALTA (bit 15 del mapa) y el
// fondo salmon de la capa de Leo es el indice 0 = transparente: el backdrop (PAL0[0]) es el salmon y las tortugas
// se ven por ahi, tapadas por Leo y April. PAL3 = Mike + Don, PAL2 = Raph + el globo (que pasa a prioridad alta).
// Las bandanas / munequeras / rodilleras de cada una son una rampa de 3 tonos que se repinta con la tortuga que
// eligio ese jugador (KISS_BAND, el tono medio es el promedio). Ver tools/gen_cut_kiss.py.
// VRAM: 893 tiles de planos + 185 de sprites (68 + 48 + 37 + 32 del globo; SPR_initEx(KISS_SPR_TILES)).
#define KISS_STEP_TICKS   10     // ticks por cuadro del arcade (24 cuadros = 4 s a 60 Hz)
#define KISS_POST_SECS     2     // se queda con el ultimo cuadro
#define KISS_LOAD_CHUNK   64     // tiles por cuadro de video al cargar (2 KB de DMA)
#define KISS_BAND_LIGHT   10     // indices de la bandana en PAL0 (el claro y el oscuro de Leo)
#define KISS_BAND_DARK    11
#define KISS_SPR_TILES   208     // (22/11) 185 de sprites + margen

// Colores de la bandana por tortuga (orden de playerChar: Leo, Mike, Don, Raph)
static const u16 KISS_BAND[4][2] = {
    { RGB24_TO_VDPCOLOR(0x0077CE), RGB24_TO_VDPCOLOR(0x480091) },   // Leo: azul (el del arcade)
    { RGB24_TO_VDPCOLOR(0xFF5700), RGB24_TO_VDPCOLOR(0xCC3C00) },   // Mike: naranja
    { RGB24_TO_VDPCOLOR(0x9124DA), RGB24_TO_VDPCOLOR(0x480091) },   // Don: violeta
    { RGB24_TO_VDPCOLOR(0xCE0000), RGB24_TO_VDPCOLOR(0x920000) },   // Raph: rojo
};

// Orden de los jugadores por puntaje: order[0] es el que recibe el beso (el de mas puntos; en empate, el de menor
// numero de jugador; los que se quedaron sin vidas solo van antes si no queda otro) y order[1..] las tortugas de
// atras, de mayor a menor puntaje. Devuelve cuantos jugadores hay (hasta 4).
static u16  kissSc[4];
static bool kissOut[4];
static bool kissBefore(u8 a, u8 b) {
    return (bool)((!kissOut[a] && kissOut[b]) || (kissOut[a] == kissOut[b] && kissSc[a] > kissSc[b]));
}
static u8 kissRank(u8* order) {
    u8 n = numJugadores();
    if (n > 4) n = 4;
    for (u8 k = 0; k < n; k++) {
        u8 lives;
        s16 hp;
        playerPersistPeek(k, &lives, &kissSc[k], &hp, &kissOut[k]);
        order[k] = k;
    }
    for (u8 i = 1; i < n; i++) {             // insercion (estable: en empate gana el de menor numero)
        u8 v = order[i];
        s8 j = (s8)(i - 1);
        while (j >= 0 && kissBefore(v, order[j])) { order[j + 1] = order[j]; j--; }
        order[j + 1] = v;
    }
    return n;
}

// Tortuga (0..4) que juega el jugador k, para el color de la bandana.
static u8 kissChar(u8 k) {
    u8 ch = playerChar(k);
    return (ch > 4) ? 0 : ch;
}

// Promedio de dos colores del VDP (0BBB0GGG0RRR): el tono medio de la rampa.
static u16 kissMix(u16 a, u16 b) {
    u16 r = (u16)((((a >> 1) & 7) + ((b >> 1) & 7)) >> 1);
    u16 g = (u16)((((a >> 5) & 7) + ((b >> 5) & 7)) >> 1);
    u16 bl = (u16)((((a >> 9) & 7) + ((b >> 9) & 7)) >> 1);
    return (u16)((r << 1) | (g << 5) | (bl << 9));
}

// Voz "I owe you one" (i_owe_you_vo, 0,88 s) cuando sale el globo (que dura 6 x KISS_STEP_TICKS =
// 1 s a 60 Hz: la voz entra entera).
static void kissVoice(void) {
    XGM2_playPCMEx(i_owe_you_vo, sizeof(i_owe_you_vo), SOUND_PCM_CH2, SPL_VO_PRIO, TRUE, FALSE);
}

// Aplica una lista del delta (n tandas; cada una = desplazamiento en el plano, largo, largo x entrada) a un plano;
// devuelve lo que sigue. (30/11) Escritura directa al VDP con autoincremento 2: un solo cambio de direccion por
// tanda y ninguna division. Antes eran VDP_setTileMapXY + pos % 40 + pos / 40 por entrada (~450 ciclos x ~400
// entradas en los cuadros 11 y 17 = mas de un cuadro de video): en hardware real la pantalla se dibujaba con la
// silueta negra de BG_B ya nueva y los tiles de April (BG_A) todavia viejos = la "sombra" del beso.
static const u16* kissApply(const u16* d, u16 plane, u16 ti) {
    vu32* ctrl = (vu32*)VDP_CTRL_PORT;
    vu16* data = (vu16*)VDP_DATA_PORT;
    vu32* data32 = (vu32*)VDP_DATA_PORT;
    const u32 ti2 = ((u32)ti << 16) | ti;     // sin acarreo entre mitades: indice local + ti < 0x2000
    u16 n = *d++;
    while (n--) {
        u16 len = d[1];
        *ctrl = VDP_WRITE_VRAM_ADDR((u32)(u16)(plane + (u16)(d[0] << 1)));
        d += 2;
        for (; len >= 2; len = (u16)(len - 2)) {     // de a dos entradas por escritura (~24 ciclos c/u)
            *data32 = *(const u32*)d + ti2;
            d += 2;
        }
        if (len) *data = (u16)(*d++ + ti);
    }
    return d;
}

SceneId showCutKiss(void) {
    clearSceneEx(victoryMusic);       // (28/11) la musica de victoria del garage sigue por esta cutscene
    while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    SPR_end();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setBackgroundColor(0);
    SPR_initEx(KISS_SPR_TILES);       // el globo (32 tiles) y las tortugas de atras (153)

    // Tiles: por la cola de DMA, de a KISS_LOAD_CHUNK por cuadro (la pantalla esta en negro)
    const u16 ti = TILE_USER_INDEX;
    for (u16 t = 0; t < KISS_TILES; t = (u16)(t + KISS_LOAD_CHUNK)) {
        u16 n = (u16)(KISS_TILES - t);
        if (n > KISS_LOAD_CHUNK) n = KISS_LOAD_CHUNK;
        DMA_queueDma(DMA_VRAM, (void*)((const u32*)kiss_tiles + (u16)(t * 8)),
                     (u16)((ti + t) * 32), (u16)(n * 16), 2);
        SYS_doVBlankProcess();
    }
    // Cuadro 1: el mapa de la tortuga (BG_B) y el de April (BG_A); la paleta va en cada entrada
    const u16* map = (const u16*)kiss_map;
    VDP_setTileMapDataRectEx(BG_B, map, ti, 0, 0, KISS_COLS, KISS_ROWS, KISS_COLS, CPU);
    VDP_setTileMapDataRectEx(BG_A, map + KISS_COLS * KISS_ROWS, ti, 0, 0, KISS_COLS, KISS_ROWS,
                             KISS_COLS, CPU);
    const u16* delta = (const u16*)kiss_delta;
    VDP_setAutoInc(2);                // kissApply escribe tandas seguidas directo al puerto de datos

    // (22/11) el globo con prioridad ALTA (los planos tambien la tienen: si no, quedaria detras de Leo y April)
    Sprite* bubble = SPR_addSprite(LRES(kiss_bubble), KISS_BUB_X, KISS_BUB_Y,
                                   TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    if (bubble) { SPR_setAutoAnimation(bubble, FALSE); SPR_setVisibility(bubble, HIDDEN); }

    // Tortugas de atras: la del 2do puntaje es la pose de Mike (kiss_back2), la del 3ro la de Don, la del 4to la de Raph
    u8 order[4];
    const u8 np = kissRank(order);
    static const SpriteDefinition* const backDef[3] = { &kiss_back2, &kiss_back3, &kiss_back4 };
    static const s16 backX[3]    = { KISS_BACK2_X, KISS_BACK3_X, KISS_BACK4_X };
    static const s16 backY[3]    = { KISS_BACK2_Y, KISS_BACK3_Y, KISS_BACK4_Y };
    static const u8  backSlot[3] = { KISS_BACK2_SLOT, KISS_BACK3_SLOT, KISS_BACK4_SLOT };
    static const u8  backPal[3]  = { KISS_BACK2_PAL, KISS_BACK3_PAL, KISS_BACK4_PAL };
    for (u8 r = 1; r < np && r < 4; r++) {
        Sprite* bs = SPR_addSprite(backDef[r - 1], backX[r - 1], backY[r - 1],
                                   TILE_ATTR(backPal[r - 1] == 3 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
        if (bs) SPR_setAutoAnimation(bs, FALSE);
    }
    // La subida de los tiles de los sprites va por la cola de DMA: unos cuadros con la pantalla todavia en negro
    for (u8 t = 0; t < 4; t++) { SPR_update(); SYS_doVBlankProcess(); }

    // Paletas: PAL0 la tortuga de adelante (con la bandana del que recibe el beso), PAL1 April, PAL2 Raph + el globo
    // (los indices 10 y 11, azul y violeta, NO se repintan: son del globo) y PAL3 Mike + Don. El indice 0 de PAL0 es
    // el backdrop: el salmon del fondo (kiss_pal_t[1]); en las demas es transparente (negro).
    u16 pal[64];
    memcpy(pal, kiss_pal_t.data, 16 * sizeof(u16));
    memcpy(pal + 16, kiss_pal_a.data, 16 * sizeof(u16));
    memcpy(pal + 32, kiss_pal_b2.data, 16 * sizeof(u16));
    memcpy(pal + 48, kiss_pal_b3.data, 16 * sizeof(u16));
    pal[0] = pal[1];
    pal[16] = pal[32] = pal[48] = 0;
    u8 ch = kissChar(order[0]);
    pal[KISS_BAND_LIGHT] = KISS_BAND[ch][0];
    pal[KISS_BAND_DARK] = KISS_BAND[ch][1];
    for (u8 r = 1; r < np && r < 4; r++) {               // rampa (claro, medio, oscuro) de cada tortuga de atras
        u16* ramp = pal + backPal[r - 1] * 16 + backSlot[r - 1];
        u8 c = kissChar(order[r]);
        ramp[0] = KISS_BAND[c][0];
        ramp[2] = KISS_BAND[c][1];
        ramp[1] = kissMix(ramp[0], ramp[2]);
    }
    SYS_doVBlankProcess();
    PAL_fadeIn(0, 63, pal, CUT_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    // A 50 Hz los cuadros duran lo mismo en segundos: 10 ticks NTSC = 8 PAL
    const u16 step = IS_PAL_SYSTEM ? (u16)((KISS_STEP_TICKS * 5 + 3) / 6) : KISS_STEP_TICKS;
    u16 prev = 0xFFFF;
    bool skip = FALSE;
    for (u16 f = 0; f < KISS_FRAMES && !skip; f++) {
        if (f > 0) {
            delta = kissApply(delta, VDP_BG_B, ti);
            delta = kissApply(delta, VDP_BG_A, ti);
        }
        if (f == KISS_BUB_FIRST) {
            if (bubble) SPR_setVisibility(bubble, VISIBLE);
            kissVoice();
        }
        if (f == KISS_BUB_LAST + 1 && bubble) SPR_setVisibility(bubble, HIDDEN);
        for (u16 t = 0; t < step && !skip; t++) {
            skip = splStart(&prev) && prev != 0xFFFF;
            SPR_update();
            SYS_doVBlankProcess();
        }
    }
    for (u16 t = 0; t < fps * KISS_POST_SECS && !skip; t++) {
        skip = splStart(&prev);
        SPR_update();
        SYS_doVBlankProcess();
    }
    if (skip) XGM2_stopPCM(SOUND_PCM_CH2);

    if (victoryMusic) XGM2_fadeOutAndStop(CUT_FADE_TICKS - 4);   // (28/11) si sigue sonando, se va con el fundido
    clearScene();                     // fundido a negro
    SPR_end();
    SPR_initEx(752);                  // lo que esperan las demas escenas
    return SCENE_S4_TITLE;
}

// demo.c -- demo jugada por la CPU en el modo atracto (10/12). Ver demo.h.
#include "demo.h"
#include "pause_menu.h"     // PAUSE_NO_JUMP
#include "cpu_ally.h"       // coopCpu
#include "build_config.h"   // TMNT_LITE (sin Central Park ni dojo)
#include "enemy.h"          // sprVramFits
#include "gameover_res.h"   // gameover_sign_demo

// Estado del menu que vive en scenes.c (no esta en ningun .h).
extern u8 cantidadJugadores;
extern u8 personajeSeleccionado;

bool demoMode = FALSE;

// Niveles que puede mostrar la demo. Fuera: el skate (4-2, otra forma de manejar), 6-2 (los jefes finales) y las
// cutscenes. El orden no importa.
static const SceneId demoScenes[] = {
    SCENE_1_1, SCENE_1_2, SCENE_2_1, SCENE_3_1,
#if !TMNT_LITE
    SCENE_SNOW,
#endif
    SCENE_4_1, SCENE_5_1, SCENE_7_1,
#if !TMNT_LITE
    SCENE_DOJO,
#endif
    SCENE_8_1,
};
#define DEMO_N  ((u16)(sizeof(demoScenes) / sizeof(demoScenes[0])))

static u16 demoT;          // cuadros de juego de la demo
static u16 demoPrevJoy;    // los dos mandos en el cuadro anterior (se corta con un boton NUEVO)
static u16 demoLast = 0xFFFF;   // el ultimo nivel mostrado (no se repite dos veces seguidas)

// Lo que habia elegido el menu: se repone al salir.
static u8   svCant, svChar, svMode, svDif, svColor;
static bool svCoop, svSlash, svBgm;

static u16 demoBothPads(void) { return (u16)(JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)); }

SceneId showDemo(void) {
    svCant  = cantidadJugadores;
    svChar  = personajeSeleccionado;
    svMode  = gameMode;
    svDif   = dificultad;
    svCoop  = coopCpu;
    svSlash = slashMode;
    svBgm   = bgmEnabled;
    svColor = colorMode;

    cantidadJugadores     = 1;
    coopCpu               = FALSE;
    slashMode             = FALSE;
    gameMode              = GAME_MODE_MEGA;
    dificultad            = DIFICULTAD_NORMAL;
    // (10/12) La demo va SIN MUSICA: es lo mismo que MUSIC OFF de OPTIONS (playMusicVol no toca ningun tema y para el que
    // estuviera sonando). Los efectos y las voces siguen. Al salir vuelve lo que tenia OPTIONS.
    bgmEnabled            = FALSE;
    // (10/12) COLOR MODE MEGA: el cartel de GAME OVER (gameover_sign_demo) esta indexado sobre esa paleta de las
    // tortugas (PAL1 = leo_player); con ARCADE / MIRAGE / EASTMAN-LAIRD / COMICS sus colores saldrian cambiados.
    colorMode             = COLOR_MODE_MEGA;
    personajeSeleccionado = (u8)((random() ^ (u16)vtimer) & 3);
    playerPersistReset();                       // vidas y barra llenas, puntaje en 0

    u16 i = (u16)((random() ^ (u16)(vtimer >> 3)) % DEMO_N);
    if (i == demoLast) i = (u16)((i + 1) % DEMO_N);
    demoLast = i;

    demoT       = 0;
    demoPrevJoy = demoBothPads();
    demoMode    = TRUE;
    return demoScenes[i];
}

// ---------------------------------------------------------------------------
// (10/12) Cartel de GAME OVER delante de todo, como en la demo del arcade.
// ---------------------------------------------------------------------------
// gameover_sign_demo: las 5 variantes de color del cartel como 5 CUADROS, en PAL1 (la paleta de las tortugas, que el
// nivel no toca: ver tools/gen_gameover_demo.py). Va al frente (SPR_MIN_DEPTH, prioridad alta) y cambia de cuadro
// cada DEMO_SIGN_PERIOD, como la rotacion de paleta del cartel de la pantalla de GAME OVER.
// El puntero se valida cada cuadro contra la lista de sprites del motor: si el nivel hizo SPR_reset / SPR_initEx
// (cambio de escena, o un nivel que rearma el motor) el sprite ya no existe y se vuelve a crear. Si no hay VRAM de
// sprites se reintenta en el cuadro siguiente (la demo sigue igual, sin cartel).
#define DEMO_SIGN_X       ((320 - 112) / 2)
#define DEMO_SIGN_Y       ((224 - 32) / 2)
#define DEMO_SIGN_FRAMES  5
#define DEMO_SIGN_PERIOD  5       // = GO_PAL_PERIOD (gameover.c)

static Sprite* demoSign;
static u8 demoSignT, demoSignF;

static bool demoSignAlive(void) {
    if (!demoSign) return FALSE;
    for (Sprite* s = firstSprite; s; s = s->next)
        if (s == demoSign) return (s->definition == &gameover_sign_demo);
    return FALSE;
}

static void demoSignUpdate(void) {
    if (!demoSignAlive()) {
        demoSign = NULL;
        if (!sprVramFits(gameover_sign_demo.maxNumTile)) return;
        demoSign = SPR_addSprite(&gameover_sign_demo, DEMO_SIGN_X, DEMO_SIGN_Y, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (!demoSign) return;
        SPR_setDepth(demoSign, SPR_MIN_DEPTH);
        SPR_setFrame(demoSign, demoSignF);
        demoSignT = 0;
        return;
    }
    if (++demoSignT >= DEMO_SIGN_PERIOD) {
        demoSignT = 0;
        if (++demoSignF >= DEMO_SIGN_FRAMES) demoSignF = 0;
        SPR_setFrame(demoSign, demoSignF);
    }
}

static void demoSignFree(void) {
    if (demoSignAlive()) SPR_releaseSprite(demoSign);
    demoSign = NULL;
}

static void demoEnd(void) {
    demoSignFree();
    cantidadJugadores     = svCant;
    personajeSeleccionado = svChar;
    gameMode              = svMode;
    dificultad            = svDif;
    coopCpu               = svCoop;
    slashMode             = svSlash;
    bgmEnabled            = svBgm;
    colorMode             = svColor;
    demoMode              = FALSE;
}

SceneId demoPoll(Player** pls, u8 nPl) {
    u16 joy = demoBothPads();
    u16 hit = (u16)(joy & ~demoPrevJoy);
    demoPrevJoy = joy;
    if (hit) {
        // Un boton: a la seleccion de jugadores. Se espera a que lo suelten (la pantalla queda quieta un instante) para
        // que el mismo apretado no mueva el cursor del menu.
        while (demoBothPads()) SYS_doVBlankProcess();
        demoEnd();
        return SCENE_PLAYER_SELECT;
    }
    const u16 len = (u16)((IS_PAL_SYSTEM ? 50 : 60) * DEMO_SECS);
    if (++demoT >= len || (nPl && isPlayerGameOver(pls[0]))) {
        demoEnd();
        return SCENE_PROFILES;
    }
    demoSignUpdate();
    return PAUSE_NO_JUMP;
}

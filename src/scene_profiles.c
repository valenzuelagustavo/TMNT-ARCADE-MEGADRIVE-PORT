// ===========================================================================
// scene_profiles.c - Perfiles de las tortugas (SCENE_PROFILES, modo atracto)
// ===========================================================================
// Pantalla que entra SOLA cuando el jugador deja quieta la seleccion de
// cantidad de jugadores durante PLAYER_SELECT_IDLE_SECS segundos (ver el
// contador de inactividad en showPlayerSelect, scenes.c). Muestra el perfil de
// UNA tortuga sorteada al azar, igual que la pantalla de "character profiles"
// del arcade:
//
//   1. El retrato ENTRA deslizandose desde el borde derecho, cruza el medio de
//      la pantalla y frena a la izquierda (movimiento con desaceleracion).
//   2. Apenas frena, aparecen sus datos a la derecha del retrato, linea por
//      linea (nombre, edad, altura, peso y arma).
//   3. Abajo de los dos, la descripcion aparece letra a letra, con la misma
//      tecnica que la pantalla de creditos (drawTextTypewriter).
//   4. Suena "02 - Character Profiles" de fondo.
//
// CUALQUIER boton (de cualquiera de los dos joysticks) corta y devuelve a la
// seleccion de jugadores. Si no se toca nada, al terminar el texto se queda un
// rato en pantalla, sigue la TABLA DE PUNTAJES (22/10) y despues vuelve: la proxima vez que se agoten los 30 segundos
// sale otra tortuga (nunca la misma dos veces seguidas).
//
// Los TEXTOS son texto de verdad dibujado con la fuente arcade del proyecto
// (title_font), no imagenes: salieron de transcribir res/images/profiles/
// *_data.png y *_profile info.png. La fuente cubre ASCII 32..126, asi que no
// hay acentos (los textos son los del arcade, en ingles).
// ===========================================================================

#include "scenes.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "font_default.h"   // (23/11) FONT_DEFAULT_LOAD
#include "profiles.h"   // profile_portraits (4 cuadros: Leo, Mike, Don, Raph; los del selector), profile_april, profile_splinter
#include "level1.h"     // title_font, title_font_pal (la fuente arcade)
#include "audio.h"      // music_profiles ("02 - Character Profiles.vgm")
#include "hiscore.h"    // (22/10) hiscoreBoardAttract: despues de los perfiles, la tabla
#include "text.h"       // (29/11) textos en ingles / espanol / portugues

#if TMNT_SLIM
// (07/12) LITE y (12/12) MEGA5: sin la pantalla de perfiles (profile_* y el tema "Character Profiles" no estan en la ROM, tools/gen_lite_res.py).
// Cuando se agota el tiempo de la seleccion de jugadores se pasa directo a la tabla de puntajes (modo atracto), como al terminar
// los perfiles solos: la tabla vuelve a la seleccion de jugadores.
SceneId showProfiles(void) {
    FONT_DEFAULT_LOAD();
    clearScene();
    hiscoreBoardAttract = TRUE;
    return SCENE_HISCORE_BOARD;
}
#else

// ---------------------------------------------------------------------------
// Volumen y tiempos
// ---------------------------------------------------------------------------
#define PROFILE_PLANE_W       64   // Plano de 64 tiles de ancho, como los menus
#define PROFILE_MUSIC_VOL     90
#define PROFILE_SLIDE_TICKS   44   // Lo que tarda el retrato en entrar
#define PROFILE_DATA_DELAY    10   // Ticks entre linea y linea de los datos
#define PROFILE_CHAR_DELAY     2   // Ticks entre letra y letra de la descripcion
#define PROFILE_HOLD_TICKS   240   // ~4 s con todo en pantalla antes de volver
#define PROFILE_FADE_TICKS    20

// ---------------------------------------------------------------------------
// Layout (pantalla de 320x224 = 40x28 tiles)
// ---------------------------------------------------------------------------
#define PROFILE_W             64   // El retrato es de 64x128 px
#define PROFILE_H            128
#define PROFILE_REST_X        40   // X final: cruza el medio y frena a la izquierda
#define PROFILE_Y             16   // Fila 2
#define PROFILE_START_X      320   // Entra pegado al borde derecho, fuera de cuadro

#define DATA_COL              14   // Los datos arrancan a la derecha del retrato
#define DATA_ROW               4
#define DATA_ROW_STEP          2
#define DATA_LINES             5

#define INFO_COL               2   // La descripcion va abajo de los dos
#define INFO_ROW              20
#define INFO_ROW_STEP          2
#define INFO_LINES             5   // (22/11) Splinter tiene 5 lineas (las otras 4 o menos)
#define PROFILE_COUNT          6   // (22/11) 0=Leo 1=Mike 2=Don 3=Raph 4=April 5=Splinter
#define PROFILE_APRIL          4
#define PROFILE_SPLINTER       5

// Cualquier boton de cualquiera de los dos joysticks corta la escena.
#define PROFILE_ANY_BUTTON (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT | \
                            BUTTON_A  | BUTTON_B    | BUTTON_C    | BUTTON_START | \
                            BUTTON_X  | BUTTON_Y    | BUTTON_Z    | BUTTON_MODE)

// ---------------------------------------------------------------------------
// Contenido de los 4 perfiles
// ---------------------------------------------------------------------------
// Transcripto de res/images/profiles/*_data.png y *_profile info.png. El orden
// es el mismo que usa el resto del juego: 0=Leo 1=Mike 2=Don 3=Raph (+ 4=April 5=Splinter).
// ---------------------------------------------------------------------------
typedef struct {
    LStr                    data[DATA_LINES];   // nombre, edad, altura, peso, arma   (16/12) LStr: ver text.h
    LStr                    info[INFO_LINES];   // descripcion
    u8                      nInfo;              // (22/11) cuantas lineas de descripcion hay
    u8                      infoRow;            // (22/11) fila de la primera (5 lineas: una antes, para entrar en pantalla)
} TurtleProfile;

#include "text_static_on.h"
static const TurtleProfile turtleProfiles[PROFILE_COUNT] = {
    {
        { LS_LIT("LEONARDO"), LS_LIT("16"), LS_LIT("5'01''"), LS_LIT("155 LBS"), TXT_WEAPON_LEO },
        { TXT_BIO_LEO_1,
          TXT_BIO_LEO_2,
          TXT_BIO_LEO_3,
          TXT_BIO_LEO_4 }, 4, INFO_ROW },

    {
        { LS_LIT("MICHAELANGELO"), LS_LIT("15"), LS_LIT("5'00''"), LS_LIT("150 LBS"), TXT_WEAPON_MIKE },
        { TXT_BIO_MIKE_1,
          TXT_BIO_MIKE_2,
          TXT_BIO_MIKE_3,
          TXT_BIO_MIKE_4 }, 4, INFO_ROW },   // (23/11) faltaban nInfo/infoRow (quedaban en 0: sin descripcion)

    {
        { LS_LIT("DONATELLO"), LS_LIT("15"), LS_LIT("4'09''"), LS_LIT("145 LBS"), TXT_WEAPON_DON },
        { TXT_BIO_DON_1,
          TXT_BIO_DON_2,
          TXT_BIO_DON_3,
          TXT_BIO_DON_4 }, 4, INFO_ROW },   // (23/11) idem Mike

    {
        { LS_LIT("RAPHAEL"), LS_LIT("15"), LS_LIT("5'01''"), LS_LIT("147 LBS"), TXT_WEAPON_RAPH },
        { TXT_BIO_RAPH_1,
          TXT_BIO_RAPH_2,
          TXT_BIO_RAPH_3,
          TXT_BIO_RAPH_4 }, 4, INFO_ROW },

    // (22/11) APRIL y SPLINTER: transcriptos de res/images/profiles/april_data.png, april_bio.png,
    // "splinter data.png" y splinter_bio.png. Esas imagenes de datos traen 4 lineas (sin el nombre): el
    // nombre de la primera linea se agrego igual que en las tortugas.
    {
        { LS_LIT("APRIL O'NEIL"), LS_LIT("27"), LS_LIT("5'08''"), LS_LIT("115 LBS"), TXT_JOB_APRIL },
        { TXT_BIO_APRIL_1,
          TXT_BIO_APRIL_2,
          TXT_BIO_APRIL_3, LS_LIT(""), LS_LIT("") }, 3, INFO_ROW },

    {
        { LS_LIT("SPLINTER"), LS_LIT("30"), LS_LIT("4'00''"), LS_LIT("125 LBS"), TXT_JOB_SPLINTER },
        { TXT_BIO_SPL_1,
          TXT_BIO_SPL_2,
          TXT_BIO_SPL_3,
          TXT_BIO_SPL_4,
          TXT_BIO_SPL_5 }, 5, (INFO_ROW - INFO_ROW_STEP) },
};
#include "text_static_off.h"

// Ultima tortuga mostrada, para no repetirla dos veces seguidas.
static u8 lastProfileShown = 0xFF;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static bool profileAnyButton(void) {
    return (bool)((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & PROFILE_ANY_BUTTON);
}

// Un tick de la escena. TRUE = el jugador toco algo y hay que volver.
static bool profileTick(void) {
    SPR_update();
    SYS_doVBlankProcess();
    return profileAnyButton();
}

static bool profileWait(u16 ticks) {
    while (ticks--) if (profileTick()) return TRUE;
    return FALSE;
}

// Dibuja el texto letra a letra. TRUE = cortado por el jugador.
// (Misma idea que drawTextTypewriter de scenes.c, pero cortando con CUALQUIER
// boton en vez de solo START, que es la regla de esta escena.)
static bool profileTypewriter(const char *text, u16 x, u16 y) {
    char buf[2];
    buf[1] = 0;
    for (u16 i = 0; text[i] != 0; i++) {
        buf[0] = text[i];
        if (buf[0] != ' ') VDP_drawText(buf, x + i, y);   // el espacio solo cuenta tiempo
        if (profileWait(PROFILE_CHAR_DELAY)) return TRUE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// Escena
// ---------------------------------------------------------------------------
SceneId showProfiles(void) {
    clearScene();

    VDP_setScreenWidth320();
    VDP_setPlaneSize(PROFILE_PLANE_W, 32, TRUE);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);

    SPR_end();
    SPR_initEx(420);   // Alcanza de sobra: el retrato son 128 tiles

    // --- Sorteo: cualquiera de las 4, pero nunca la misma dos veces seguidas ---
    u8 pick = (u8)(random() % PROFILE_COUNT);
    if (pick == lastProfileShown) pick = (u8)((pick + 1 + (random() % (PROFILE_COUNT - 1))) % PROFILE_COUNT);
    lastProfileShown = pick;
    const TurtleProfile *tp = &turtleProfiles[pick];

    // --- Fuente arcade en PAL2 (misma receta que la seleccion de jugadores:
    //     PAL_setPalette escribe UNA linea de 16, PAL_setColors escribiria las
    //     64 entradas del PNG y pisaria las otras paletas) ---
    VDP_loadFont(LRESLAT(title_font), DMA);
    PAL_setPalette(PAL2, title_font_pal.data, DMA);
    VDP_setTextPalette(PAL2);

    // --- Retrato: su paleta va a PAL0 (en pantalla hay uno solo por vez) ---
    // (12/11) Los 4 retratos son los del selector: un sprite de 4 cuadros con UNA paleta (FAR: se copia
    // a RAM con FAR_SAFE por si cae pasado los 3 MB).
    // (22/11) April y Splinter: cada uno con su propia hoja y paleta (cuadro 0; April tiene el 1 = guino).
    const SpriteDefinition *pdef = (pick == PROFILE_APRIL)    ? &profile_april
                                 : (pick == PROFILE_SPLINTER) ? &profile_splinter
                                                              : &profile_portraits;
    u16 portraitPal[16];
    memcpy(portraitPal, FAR_SAFE(pdef->palette->data, 32), 32);
    PAL_setPalette(PAL0, portraitPal, DMA);
    Sprite *portrait = SPR_addSprite(pdef, PROFILE_START_X, PROFILE_Y,
                                     TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (portrait) {
        SPR_setAutoAnimation(portrait, FALSE);
        SPR_setFrame(portrait, pick < PROFILE_APRIL ? pick : 0);
    }

    playMusicVol(music_profiles, PROFILE_MUSIC_VOL);

    // Por las dudas: esperar a que no quede ningun boton apretado, asi el mismo
    // pulso que trajo la escena no la corta al instante.
    while (profileAnyButton()) SYS_doVBlankProcess();

    bool quit = FALSE;

    // --- 1. El retrato entra desde la derecha y frena (desaceleracion) ---
    // Interpolacion con ease-out cuadratica: recorre casi todo el camino al
    // principio y llega frenando, en vez de clavarse de golpe.
    for (u16 t = 1; t <= PROFILE_SLIDE_TICKS && !quit; t++) {
        s32 p = ((s32)t * 256) / PROFILE_SLIDE_TICKS;              // 0..256
        s32 e = 65536 - (256 - p) * (256 - p);                     // ease-out 0..65536
        s16 x = (s16)(PROFILE_START_X -
                      (((s32)(PROFILE_START_X - PROFILE_REST_X) * e) / 65536));
        SPR_setPosition(portrait, x, PROFILE_Y);
        quit = profileTick();
    }
    SPR_setPosition(portrait, PROFILE_REST_X, PROFILE_Y);

    // --- 2. Los datos aparecen a la derecha del retrato, linea por linea ---
    for (u16 i = 0; i < DATA_LINES && !quit; i++) {
        VDP_drawText(LSTR(tp->data[i]), DATA_COL, DATA_ROW + i * DATA_ROW_STEP);
        quit = profileWait(PROFILE_DATA_DELAY);
    }

    // --- 3. La descripcion, letra a letra, abajo de los dos ---
    for (u16 i = 0; i < tp->nInfo && !quit; i++)
        quit = profileTypewriter(LSTR(tp->info[i]), INFO_COL, tp->infoRow + i * INFO_ROW_STEP);

    // --- 4. Se queda un rato con todo en pantalla (April guina el ojo con el corazon) ---
    if (!quit) {
        for (u16 t = 0; t < PROFILE_HOLD_TICKS && !quit; t++) {
            if (pick == PROFILE_APRIL && portrait) {
                u16 m = (u16)(t % 90);
                SPR_setFrame(portrait, (m >= 40 && m < 64) ? 1 : 0);
            }
            quit = profileTick();
        }
    }

    // --- Salida ---
    // Si se corto con un boton, el retrato y los textos quedan como estaban:
    // el fundido a negro se encarga. Se espera a que suelten para que el mismo
    // pulso no confirme tambien una opcion del menu al que volvemos.
    PAL_fadeOutAll(PROFILE_FADE_TICKS, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();
    while (profileAnyButton()) SYS_doVBlankProcess();

    SPR_releaseSprite(portrait);
    SPR_update();
    SYS_doVBlankProcess();

    FONT_DEFAULT_LOAD();   // Devolver la fuente por defecto
    SPR_end();
    SPR_initEx(752);

    clearScene();                        // Corta la musica y limpia planos
    // (22/10) Si nadie toco nada, sigue la tabla de puntajes y DESPUES vuelve
    // a la seleccion de jugadores (ver hiscoreBoardAttract). Con un boton,
    // directo al menu como antes.
    if (!quit) {
        hiscoreBoardAttract = TRUE;
        return SCENE_HISCORE_BOARD;
    }
    return SCENE_PLAYER_SELECT;
}
#endif // TMNT_LITE (perfiles)

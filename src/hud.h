#ifndef _HUD_H_
#define _HUD_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// HUD del nivel — interfaz compartida entre escenas
// ===========================================================================
// La implementacion vive en scenes.c (junto al nivel 1, que es donde nacio).
// Este header existe para que los niveles que estan en su propio modulo
// (level2_1.c) puedan usar EXACTAMENTE el mismo HUD en vez de duplicarlo.
//
// Recordatorio de como esta armado (el detalle largo esta en scenes.c):
//   - Los MARCOS (72x32) y los retratos son SPRITES de alto nivel, asi
//     quedan siempre por encima de los planos. Se liberan solos en
//     clearScene() via SPR_reset().
//   - El CONTENIDO (vidas, puntaje, barra de vida) son tiles de BG_A con
//     prioridad alta, en PAL1 (la paleta de las tortugas).
//   - La barra de vida necesita HPBAR_FRAME_TILES tiles de VRAM de fondo POR
//     JUGADOR; el llamador decide donde y los pasa en 'barVram'.
// ---------------------------------------------------------------------------

// MAX_PLAYERS vive en player.h (lo usa tambien el estado persistente).

// (08/12) HUD NUEVO del artista (tools/gen_hud_new.py): tres marcos en la franja de 32 px, P1 | TOP | P2.
//   P1 y P2: celda de 80x32 (el marco mide 78); TOP: celda de 88x24 (el marco mide 85x23).
//   X = 37 (P1), 118 (TOP) y 205 (P2): deja libres 32 px a cada borde para los retratos del continue y
//   deja la barra de vida (que arranca en x 38 del marco) con el mismo corrimiento (3 px) dentro de su
//   bloque de 4 tiles en los dos marcos (205 - 37 = 168 = 21 tiles).
#define HUD_TILE_W         11                      // Ancho de la celda de un marco en tiles (col base .. base + 10)
#define HUD_P1_X           37
#define HUD_P2_X           205
#define HUD_TOP_X          118
#define HUD_P1_BASECOL     (HUD_P1_X / 8)          // 4: columna de tile donde arranca el marco P1
#define HUD_P2_BASECOL     (HUD_P2_X / 8)          // 25: idem P2

// (17/09) Con el marco viejo (72x32) el marco bajaba 4 px (HUD_FRAME_Y = 4) para que el interior cayera sobre
// la grilla de tiles. (08/12) El marco nuevo ya trae su contenido sobre la grilla de 8 px: Y = 0. Dentro del marco
// (pixeles del arte; columnas relativas a la base, ver scenes.c):
//   fila 1 (y  8..15)  -> puntaje del jugador (texto a la derecha, cols base + 4..8; 09/12) y, en el TOP, el puntaje mas alto (4 digitos, cols 20..23)
//   filas 2-3 (16..31) -> VIDAS "00" (cols base + 3 y + 4) y BARRA de 32x16 (bloque de 4 tiles desde base + 5)
//   fila 3 bajo el TOP -> texto: MEGA MODE / ARCADE, o "CONTINUE? n" mientras alguien cuenta
#define HUD_FRAME_Y        0

// Retratos: ya NO se dibujan durante la partida (17/09). Vuelven a aparecer
// SOLO mientras un jugador elige tortuga -- al continuar, o cuando el P2 se
// suma a una partida de 1 jugador -- como ayuda visual de a quien esta
// eligiendo. Estas son las posiciones donde se crean en ese momento.
#define PORTRAIT_P1_X      0                       // borde izquierdo libre
#define PORTRAIT_P2_X      (320 - 32)              // 288: borde derecho libre
#define PORTRAIT_Y         HUD_FRAME_Y

#define HPBAR_FRAME_TILES_W  4                                            // 32px
#define HPBAR_FRAME_TILES_H  2                                            // 16px (17/09: era 1)
#define HPBAR_FRAME_TILES    (HPBAR_FRAME_TILES_W * HPBAR_FRAME_TILES_H)  // 8

// Vidas: (08/12) DOS digitos de 8x16 (1x2 tiles cada uno) en verde, a la izquierda de la barra.
#define HUDLIVES_TILES_W     1
#define HUDLIVES_TILES_H     2
#define HUDLIVES_TILES       (HUDLIVES_TILES_W * HUDLIVES_TILES_H)        // 2 (un digito)
// (09/12) Ya no se dibuja el numerito de continues (arriba a la derecha va el puntaje); el tile sigue reservado en el bloque de VRAM.
#define HUDCONT_TILES        1

// Estado del HUD de un jugador: cachea lo ultimo dibujado para redibujar solo
// cuando cambia (evita reescribir VRAM cada frame).
typedef struct {
    Player* pl;
    u16     baseCol;    // columna de tile donde arranca el marco (0 = P1)
    u16     barVram;    // primer tile de VRAM del bloque de la barra
    u16     livesVram;  // primer tile de VRAM de las vidas (decenas; las unidades, 2 tiles despues)
    u16     contVram;   // (08/12) tile de VRAM reservado (era el numerito de continues; 09/12 ya no se usa)
    s16     lastHealth;
    s16     lastLives;
    s16     lastCont;   // (09/12) ultimo puntaje dibujado (u16 guardado como s16; -1 = forzar; antes: continues)
} HudPlayer;

// Crea los marcos del HUD. Llamar con el motor de sprites ya inicializado.
// (17/09) YA NO crea los retratos: durante la partida no van.
void hudInit(void);

// (18/12) TRUE: hudInit usa los marcos COMPACTOS (hud_1p_c/hud_2p_c/hud_top_c: ~28 tiles menos de VRAM de sprites, ~13 sprites de
// hardware mas). Lo fija stageLevelRun desde StageLevel.compactHud antes de hudInit; clearScene lo vuelve a FALSE.
// (18/12, nieve) Ahora es un modo (u8): HUDC_ALL / TRUE = los tres compactos; HUDC_P1_TOP = solo el del P1 y el de arriba (-19 tiles, +~4 sprites
// de hardware: en la nieve con 2 jugadores el HUD entero compacto dejaba 79 de 80 sprites); HUDC_P1 = solo el del P1; 0 = los normales.
#define HUDC_ALL     1
#define HUDC_P1      2
#define HUDC_P1_TOP  3
extern u8 hudCompact;

// (26/09) Plano donde van los tiles del HUD (barra, vidas). BG_A por defecto;
// los niveles con capa lejana lo pasan a BG_B. clearScene lo vuelve a BG_A.
// El texto (puntaje, CONTINUE) sigue a VDP_setTextPlane: el nivel fija los dos.
void hudSetPlane(VDPPlane plane);

// Solo para la pantalla de SELECCION DE PERSONAJE, que si los quiere fijos.
void hudInitPortraits(void);

// (28/09) Marcos y retratos del HUD POR DELANTE de todos los sprites (depth
// SPR_MIN_DEPTH). Por defecto van detras (depth maximo, el de SGDK). Lo usa
// el sewer, que dibuja un pedazo del primer plano como sprites en la franja
// del HUD: los caños tienen que pasar por detras de los marcos. Vale hasta
// el proximo hudInit/clearScene.
void hudFramesToFront(void);

// Prepara el HUD de un jugador. Llamar DESPUES de initPlayer (PAL1 cargada) y
// de fijar paleta/plano de texto. 'barVram' apunta a un bloque de
// HUD_VRAM_PER_PLAYER tiles: barra (8), vidas (2 digitos x 2) y el digito de continues (1).
void hudPlayerInit(HudPlayer* h, Player* pl, u16 baseCol, u16 barVram);

// Tiles de VRAM de fondo que necesita el HUD de UN jugador (barra + 2 digitos de vidas + digito de continues).
// (08/12) Antes 10 (barra + 1 digito de vidas). El TOP no gasta: va como texto.
// (09/12) +5: la mitad de los 10 tiles del texto MEGA MODE / MODO MEGA corrido medio tile (4 px);
// la otra mitad va en el bloque del P2 (ver hudModeLabel en scenes.c). Total del HUD: 2 x 18 = 36 tiles.
#define HUD_MODE_TILES_PP    5
#define HUD_MODE_VRAM_OFF    (HPBAR_FRAME_TILES + 2 * HUDLIVES_TILES + HUDCONT_TILES)   // 13: donde empiezan en el bloque
#define HUD_VRAM_PER_PLAYER  (HUD_MODE_VRAM_OFF + HUD_MODE_TILES_PP)                  // 18

// Invitacion "PUSH START" dentro del marco vacio del P2 (solo en 1 jugador)
// y entrada del P2 en plena partida. Devuelve el personaje elegido (0..3) el
// frame en que confirma, o 0xFF si todavia no. Hay que llamarla una vez por
// frame mientras numJugadores() == 1.
u8   p2JoinPoll(u16 baseCol);
void p2JoinReset(void);

// (31/10) Avisa que se acaba de desfragmentar la VRAM de sprites (SPR_defragVRAM mudo bloques
// y los pedidos de subida de tiles pueden haberse perdido por el tope de DMA): los marcos del
// HUD vuelven a subir sus tiles a los 2, 6 y 20 frames. Ver hudHealTick (scenes.c).
void hudHealSoon(void);

// Redibuja SOLO lo que cambio. Una vez por frame.
void hudPlayerUpdate(HudPlayer* h);

// --- CONTINUE? por jugador (implementado en scenes.c) ----------------------
// Un jugador sin vidas muestra "CONTINUE?" con cuenta regresiva: START de SU
// mando entra a elegir tortuga y revive. Si la cuenta llega a 0 queda FUERA
// (CONT_OUT): su tortuga DESAPARECE de la pantalla (26/09) y el companero
// sigue solo. Estando fuera, START con continues disponibles lo vuelve a meter
// (como poner una ficha en el arcade).
typedef enum { CONT_NONE, CONT_COUNTING, CONT_SELECTING, CONT_OUT } ContState;

typedef struct {
    ContState state;
    u8  seconds;     // 9..0 (CONT_COUNTING)
    u16 tick;        // Frames hasta el próximo segundo
    u8  sel;         // Selección actual (CONT_SELECTING)
    u16 prevJoy;     // Estado previo del joystick del muerto
    u8  big;         // (02/11) TRUE: la cuenta se muestra grande en el centro (gameover.c)
} ContPlayer;

void contResetAll(ContPlayer* conts);
// Un frame de los continues de todos los jugadores. TRUE = TODOS quedaron
// fuera (el nivel termina en game over).
bool continueStepAll(ContPlayer* conts, Player** pls, HudPlayer* huds,
                     u8 nPl, u16 fps);

// Columna de tile donde arranca el HUD del jugador k (0..1).
u16 hudPlayerCol(u8 k);

// Joystick / personaje / cantidad de jugadores (implementados en scenes.c).
u16 playerJoy(u8 k);
u8  playerChar(u8 k);
u8  numJugadores(void);

#endif // _HUD_H_

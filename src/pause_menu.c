#include "pause_menu.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "hud.h"       // playerJoy
#include "level1.h"    // hud_font: la fuente que cargan los tres niveles
#include "audio.h"     // pause_sfx
#include "text.h"      // (29/11) textos en ingles / espanol / portugues
#include "stage_level.h" // (07/12) stageMusicChoice*: elegir el tema (Mega / Arcade) desde la pausa
#include "demo.h"        // (10/12) demo del modo atracto: demoPoll

// ===========================================================================
// PAUSA + SELECTOR DE NIVELES — ver pause_menu.h
// ===========================================================================
//
// COMO SE DIBUJA SIN GASTAR VRAM
// ------------------------------
// El recuadro va en BG_A con prioridad alta (tapa a los sprites, que son de
// prioridad baja) y en PAL1, la paleta del HUD. Hay dos problemas:
//
//  1. Un plano no puede tener fondo Y texto en la misma celda, y los glifos
//     de hud_font tienen el fondo transparente: el texto quedaria "flotando"
//     sobre el nivel. Mientras dura la pausa se REESCRIBEN los glifos de la
//     fuente en VRAM con el fondo pintado del color mas oscuro de PAL1, y al
//     salir se vuelve a subir hud_font tal cual. El glifo del espacio NO se
//     toca: SGDK borra texto rellenando con ese tile (sin paleta ni
//     prioridad), asi que pintarlo mancharia todo el HUD.
//  2. Para las celdas vacias del recuadro hace falta un tile liso. Se usa el
//     tile de sistema 1 (TILE_SYSTEM_INDEX + 1): los niveles arrancan sus
//     tiles en TILE_USER_INDEX (16), asi que los 16 de sistema estan libres.
//     Igual se guarda su contenido y se repone.
//
// El tilemap de BG_A debajo del recuadro tambien se lee de VRAM y se repone
// al cerrar, asi que no importa que haya ahi.
//
// (26/09) BG_A puede estar scrolleado (los caños de la cloaca, la ruta de la
// freeway): al abrir se lee el H-scroll de la fila del recuadro y se busca la
// columna del PLANO que cae en la columna 8 de la pantalla. Todas las
// escrituras envuelven en las 64 columnas del plano.
// ===========================================================================

#define SOLID_TILE      (TILE_SYSTEM_INDEX + 1)
#define BLINK_FRAMES    12      // medio ciclo del parpadeo de lo seleccionado

// --- Tabla de niveles ------------------------------------------------------
// Una fila por "SCENE" del arcade; en cada una, sus subniveles. Para sumar un
// nivel: agregarlo aca (hasta 3 subniveles por fila).
#define MAX_SUB 3
typedef struct {
    LStr        name;      // (16/12) LStr: ver text.h
    u8          n;
    const char* sub[MAX_SUB];
    SceneId     scene[MAX_SUB];
} PauseRow;

#include "text_static_on.h"
static const PauseRow levelRows[] = {
    // (18/10) Recorrido nuevo (ver scenes.h): 2 niveles por SCENE. Los
    // niveles del port de NES (3-1, 5-2) son por ahora la pantalla provisoria.
    { TXT_SCENE_1, 2, { "1-1", "1-2" }, { SCENE_1_1,  SCENE_1_2 } },
    { TXT_SCENE_2, 2, { "2-1", "2-2" }, { SCENE_2_1,  SCENE_3_1 } },
    { TXT_SCENE_3, 2, { "3-1", "3-2" }, { SCENE_SNOW, SCENE_4_1 } },
    { TXT_SCENE_4, 2, { "4-1", "4-2" }, { SCENE_5_1,  SCENE_6_1 } },
    { TXT_SCENE_5, 2, { "5-1", "5-2" }, { SCENE_7_1,  SCENE_DOJO } },
    { TXT_SCENE_6, 2, { "6-1", "6-2" }, { SCENE_8_1,  SCENE_9_1 } },
    { TXT_PAUSE_FINAL, 2, { "EPI", "CRE" }, { SCENE_EPILOGUE, SCENE_STAFF_CREDITS } },
};
#include "text_static_off.h"
#define LEVEL_ROWS  ((u16)(sizeof(levelRows) / sizeof(levelRows[0])))
#define ITEMS       ((u16)(LEVEL_ROWS + 1))   // item 0 = SEGUIR

// Filas del recuadro (relativas a PAUSE_BOX_ROW)
#define ROW_TITLE   0
#define ROW_ITEMS   2
#define VIS_ITEMS   4           // filas de items visibles (2..5); si hay mas, scrollea
#define ROW_HINT    7
// Columnas (relativas a PAUSE_BOX_COL)
#define COL_NAME    1
#define COL_SUB0    11
#define SUB_STEP    4

static u16  prevJoy;
static u16  solidAttr;
static u16  savedMap[PAUSE_BOX_W * PAUSE_BOX_H];
static u32  savedSolid[8];
static u32  fontBuf[8 * 8];     // 8 glifos por tanda

// ---------------------------------------------------------------------------
// VRAM: lectura directa por el puerto de datos del VDP
// ---------------------------------------------------------------------------
static void vramRead(u16 addr, u16* dst, u16 nWords) {
    vu32* ctrl = (vu32*) VDP_CTRL_PORT;
    vu16* data = (vu16*) VDP_DATA_PORT;
    *ctrl = VDP_READ_VRAM_ADDR((u32) addr);
    while (nWords--) *dst++ = *data;
}

static u16 boxCol;      // columna del PLANO donde arranca el recuadro

// (29/09) Scroll VERTICAL de BG_A (la cloaca sube la camara): el recuadro se
// corre esas filas del plano para seguir cayendo en PAUSE_BOX_ROW de pantalla
// (con un scroll que no es multiplo de 8 queda corrido esos pocos px).
static u16 vsRows;
void pauseSetVScroll(s16 px) { vsRows = (u16)(((px < 0 ? 0 : px) + 4) >> 3); }
static inline u16 boxRow(u16 relY) { return (u16)((PAUSE_BOX_ROW + vsRows + relY) & 31); }

// Columna de BG_A que se ve en la columna PAUSE_BOX_COL de la pantalla.
// (Llamar con las interrupciones cortadas: usa el puerto de datos.)
static u16 findBoxCol(void) {
    u16 addr = VDP_getHScrollTableAddress();
    if (VDP_getHorizontalScrollingMode() != HSCROLL_PLANE)
        addr = (u16)(addr + PAUSE_BOX_ROW * 8 * 4);   // 8 lineas x (A,B) por fila
    u16 w;
    vramRead(addr, &w, 1);
    s16 sc = (s16)((s16)(w << 6) >> 6);               // 10 bits con signo
    s16 px = (s16)(PAUSE_BOX_COL * 8 - sc);
    return (u16)(((px + 4) >> 3) & 63);
}

static inline u16 planeCol(u16 relX) { return (u16)((boxCol + relX) & 63); }

static void boxFill(u16 relX, u16 relY, u16 w, u16 attr) {
    for (u16 i = 0; i < w; i++)
        VDP_setTileMapXY(BG_A, attr, planeCol((u16)(relX + i)),
                         boxRow(relY));
}

static void saveUnderBox(void) {
    VDP_waitDMACompletion();
    SYS_disableInts();
    VDP_setAutoInc(2);
    boxCol = findBoxCol();
    for (u16 r = 0; r < PAUSE_BOX_H; r++)
        for (u16 c = 0; c < PAUSE_BOX_W; c++)
            vramRead(VDP_getPlaneAddress(BG_A, planeCol(c), boxRow(r)),
                     &savedMap[r * PAUSE_BOX_W + c], 1);
    vramRead((u16)(SOLID_TILE * 32), (u16*) savedSolid, 16);
    SYS_enableInts();
}

static void restoreUnderBox(void) {
    for (u16 r = 0; r < PAUSE_BOX_H; r++)
        for (u16 c = 0; c < PAUSE_BOX_W; c++)
            VDP_setTileMapXY(BG_A, savedMap[r * PAUSE_BOX_W + c], planeCol(c),
                             boxRow(r));
    VDP_loadTileData(savedSolid, SOLID_TILE, 1, CPU);
    // (17/12) VDP_loadTileSet (FAR_SAFE adentro): en espanol / portugues la fuente con acentos (hud_font_lat) esta en la zona FAR y
    // leer ->tiles crudo daba tiles de otro banco: texto roto en la pausa y en el HUD al volver (reporte del musico, FULL con selector).
    VDP_loadTileSet(LRESLAT(hud_font), TILE_FONT_INDEX, CPU);
}

// Indice del color mas oscuro de PAL1 (sin contar el 0, que es transparente).
static u8 darkestPal1(void) {
    u8  best = 1;
    u16 bestLum = 0xFFFF;
    for (u8 i = 1; i < 16; i++) {
        u16 c = PAL_getColor((u16)(16 + i));
        u16 lum = (u16)((c & 0xE) + ((c >> 4) & 0xE) + ((c >> 8) & 0xE));
        if (lum < bestLum) { bestLum = lum; best = i; }
    }
    return best;
}

// Glifos con el fondo pintado (menos el espacio, ver arriba).
// (19/10) La fuente es la MISMA del puntaje del HUD: pintarle el fondo a los
// numeros dejaba el contador con fondo negro durante la pausa. Sin el
// selector de niveles el cuadro no usa numeros, asi que esos se saltean
// (con el selector, que es de prueba, si se pintan: "1-1", "2-1"...).
#define FONT_DIGIT0  ('0' - 32)
static void opaqueFont(u8 bg, bool digits) {
    const TileSet* fnt = LRESLAT(hud_font);
    u16 total = fnt->numTile;
    // (17/12) FAR_SAFE: ver restoreUnderBox. El pedido de banco se hace aca, sin otra llamada FAR_SAFE en el medio del bucle.
    const u32* src = (const u32*) FAR_SAFE(fnt->tiles, (u32)total * 32);
    for (u16 t0 = 1; t0 < total; t0 += 8) {
        u16 n = (u16)((total - t0 < 8) ? (total - t0) : 8);
        if (!digits && t0 + n > FONT_DIGIT0 && t0 < FONT_DIGIT0 + 10) {
            // Bloque con numeros: tile por tile, salteando los numeros.
            for (u16 t = t0; t < t0 + n; t++) {
                if (t >= FONT_DIGIT0 && t < FONT_DIGIT0 + 10) continue;
                for (u16 i = 0; i < 8; i++) {
                    u32 v = src[t * 8 + i];
                    u32 out = 0;
                    for (u16 s = 0; s < 32; s += 4) {
                        u32 px = (v >> s) & 0xF;
                        out |= (px ? px : bg) << s;
                    }
                    fontBuf[i] = out;
                }
                VDP_loadTileData(fontBuf, (u16)(TILE_FONT_INDEX + t), 1, CPU);
            }
            continue;
        }
        for (u16 i = 0; i < n * 8; i++) {
            u32 v = src[t0 * 8 + i];
            u32 out = 0;
            for (u16 s = 0; s < 32; s += 4) {
                u32 px = (v >> s) & 0xF;
                out |= (px ? px : bg) << s;
            }
            fontBuf[i] = out;
        }
        VDP_loadTileData(fontBuf, (u16)(TILE_FONT_INDEX + t0), n, CPU);
    }
}

// ---------------------------------------------------------------------------
// Dibujo
// ---------------------------------------------------------------------------
static void boxClear(u16 relX, u16 relY, u16 w) {
    boxFill(relX, relY, w, solidAttr);
}

static void boxText(const char* s, u16 relX, u16 relY) {
    u16 x = relX;
    u16 y = boxRow(relY);
    while (*s) {
        char ch = *s++;
        u16 t = (ch == ' ')
              ? solidAttr
              : TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE,
                               TILE_FONT_INDEX + (u16)((u8) ch - 32));
        VDP_setTileMapXY(BG_A, t, planeCol(x++), y);
    }
}

static u16 textLen(const char* s) { u16 n = 0; while (s[n]) n++; return n; }

static void boxTextCentered(const char* s, u16 relY) {
    boxText(s, (u16)((PAUSE_BOX_W - textLen(s)) / 2), relY);
}

// (07/12) Linea "MUSIC: MEGA" / "MUSIC: ARCADE" (solo en los niveles con tema propio de Mega Mode, ver stageMusicChoiceAvail).
static void drawMusicLine(u16 relY) {
    char buf[PAUSE_BOX_W];
    u16 n = 0;
    for (const char* a = TXT_PAUSE_MUSIC; *a && n < 12; a++) buf[n++] = *a;
    buf[n++] = ':';
    buf[n++] = ' ';
    for (const char* b = stageMusicChoiceArcade() ? TXT_PAUSE_MUS_ARC : TXT_PAUSE_MUS_MEGA; *b && n < PAUSE_BOX_W - 1; b++) buf[n++] = *b;
    buf[n] = 0;
    boxClear(0, relY, PAUSE_BOX_W);
    boxTextCentered(buf, relY);
}

static u16 selItem;     // 0 = SEGUIR, 1.. = fila de levelRows
static u8  selSub;
static u16 firstItem;   // primer item visible (scroll)

// (20/12) En ARCADE no existen los niveles exclusivos de Mega Mode (Central Park 3-1, el dojo 5-2: gameModeSkip los salta en el
// recorrido): el selector tampoco los ofrece (ni se dibujan ni se puede parar el cursor en ellos). En Mega estan todos.
static bool subOk(u16 item, u8 s) {
    const SceneId sc = levelRows[item - 1].scene[s];
    return (bool)(gameModeSkip(sc) == sc);
}

// Dibuja un item; 'on' = FALSE lo borra (para el parpadeo del seleccionado).
static void drawItem(u16 item, bool blinkOff) {
    if (item < firstItem || item >= firstItem + VIS_ITEMS) return;
    u16 y = (u16)(ROW_ITEMS + item - firstItem);
    boxClear(0, y, PAUSE_BOX_W);
    if (item == 0) {
        if (!(blinkOff && selItem == 0)) boxText(TXT_PAUSE_ITEM_RES, COL_NAME, y);
        return;
    }
    const PauseRow* r = &levelRows[item - 1];
    boxText(LSTR(r->name), COL_NAME, y);
    for (u8 s = 0; s < r->n; s++) {
        if (!subOk(item, s)) continue;
        if (blinkOff && selItem == item && selSub == s) continue;
        boxText(r->sub[s], (u16)(COL_SUB0 + s * SUB_STEP), y);
    }
}

static void drawItems(bool blinkOff) {
    for (u16 i = 0; i < VIS_ITEMS; i++) {
        u16 item = (u16)(firstItem + i);
        if (item < ITEMS) drawItem(item, blinkOff);
        else boxClear(0, (u16)(ROW_ITEMS + i), PAUSE_BOX_W);
    }
}

static void clampSub(void) {
    if (selItem == 0) { selSub = 0; return; }
    u8 n = levelRows[selItem - 1].n;
    if (selSub >= n) selSub = (u8)(n - 1);
    if (subOk(selItem, selSub)) return;
    // (20/12) ese subnivel no esta en este modo: el disponible mas cercano
    for (u8 d = 1; d < n; d++) {
        if (selSub >= d && subOk(selItem, (u8)(selSub - d))) { selSub = (u8)(selSub - d); return; }
        if (selSub + d < n && subOk(selItem, (u8)(selSub + d))) { selSub = (u8)(selSub + d); return; }
    }
}

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------
// (27/09) El selector solo existe si en la pantalla de cantidad de jugadores
// se ingreso el codigo Konami (ver showPlayerSelect). Dura hasta apagar o
// resetear la consola.
static bool levelSelectOn = FALSE;

void pauseSetLevelSelect(bool on) { levelSelectOn = on; }
bool pauseLevelSelect(void)       { return levelSelectOn; }

void pauseReset(void) {
    prevJoy = JOY_readJoypad(playerJoy(0));
    selItem = 0;
    selSub = 0;
    firstItem = 0;
}

SceneId pausePoll(Player** pls, u8 nPl) {
    // (10/12) En la demo no hay pausa: un boton la corta (seleccion de jugadores) y el reloj la termina (perfiles).
    if (demoMode) return demoPoll(pls, nPl);
    u16 joy = JOY_readJoypad(playerJoy(0));
    bool pressed = (joy & BUTTON_START) && !(prevJoy & BUTTON_START);
    prevJoy = joy;
    if (!pressed || nPl == 0) return PAUSE_NO_JUMP;
    // Jugador 1 en game over: ese START es del CONTINUE?, no de la pausa.
    if (isPlayerGameOver(pls[0])) return PAUSE_NO_JUMP;

    // --- Abrir ---------------------------------------------------------------
    XGM2_pause();
    // (16/10) El jingle de pausa del arcade. Va DESPUES de XGM2_pause: la
    // pausa calla la musica, pero los canales PCM siguen sonando.
    XGM2_playPCMEx(pause_sfx, sizeof(pause_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    saveUnderBox();
    u8 bg = darkestPal1();
    VDP_fillTileData((u8)(bg | (bg << 4)), SOLID_TILE, 1, TRUE);
    opaqueFont(bg, levelSelectOn);
    solidAttr = TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, SOLID_TILE);

    for (u16 r = 0; r < PAUSE_BOX_H; r++) boxFill(0, r, PAUSE_BOX_W, solidAttr);
    SceneId result = PAUSE_NO_JUMP;

    const bool withSelect = levelSelectOn;
    // (07/12) Mega Mode + tema propio (The Sewer): la pausa deja elegir entre el tema de Mega y el del Arcade (A, o izquierda /
    // derecha en la pausa simple). El tema nuevo arranca al salir de la pausa. Fila de la linea: 1 con el selector, 3 sin el.
    const bool musicOpt = stageMusicChoiceAvail();
    const bool startArcade = stageMusicChoiceArcade();
    const u16 musicRow = withSelect ? 1 : 3;
    if (withSelect) {
        boxTextCentered(TXT_PAUSE, ROW_TITLE);
        boxTextCentered(TXT_PAUSE_SELECT, ROW_HINT);
        if (musicOpt) { drawMusicLine(musicRow); boxTextCentered(TXT_PAUSE_MUS_HINT, 6); }
        // Arranca siempre en RESUME (SEGUIR): START, START sale de la pausa.
        selItem = 0;
        selSub = 0;
        firstItem = 0;
        drawItems(FALSE);
    } else {
        if (musicOpt) {
            boxTextCentered(TXT_PAUSE, 1);
            drawMusicLine(musicRow);
            boxTextCentered(TXT_PAUSE_RESUME, 5);
            boxTextCentered(TXT_PAUSE_MUS_HINT, 6);
        } else {
            boxTextCentered(TXT_PAUSE, 2);
            boxTextCentered(TXT_PAUSE_RESUME, 5);
        }
    }

    u16 blink = 0;
    bool blinkOff = FALSE;
    while (1) {
        SYS_doVBlankProcess();
        // (19/10) XGM2_pause solo pausa si el driver YA marca la musica como
        // sonando: con un tema recien mandado a arrancar (principio de nivel,
        // tema del jefe despues de su voz) la orden se perdia y el tema
        // arrancaba con el juego en pausa (la "nota colgada" del feedback).
        // Mientras dure la pausa, cualquier tema que este sonando se pausa.
        if (XGM2_isPlaying()) XGM2_pause();
        joy = JOY_readJoypad(playerJoy(0));
        u16 hit = (u16)(joy & ~prevJoy);
        prevJoy = joy;

        if (musicOpt && ((hit & BUTTON_A) || (!withSelect && (hit & (BUTTON_LEFT | BUTTON_RIGHT))))) {
            stageMusicChoiceToggle();
            drawMusicLine(musicRow);
        }
        if (!withSelect) {
            if (hit & BUTTON_START) break;
            continue;
        }
        bool moved = FALSE;
        if ((hit & BUTTON_UP) && selItem > 0)               { selItem--; moved = TRUE; }
        if ((hit & BUTTON_DOWN) && selItem + 1 < ITEMS)     { selItem++; moved = TRUE; }
        if ((hit & BUTTON_LEFT) && selItem > 0) {           // (20/12) saltea los subniveles que no estan en este modo
            for (s16 q = (s16)selSub - 1; q >= 0; q--)
                if (subOk(selItem, (u8)q)) { selSub = (u8)q; moved = TRUE; break; }
        }
        if ((hit & BUTTON_RIGHT) && selItem > 0) {
            for (u8 q = (u8)(selSub + 1); q < levelRows[selItem - 1].n; q++)
                if (subOk(selItem, q)) { selSub = q; moved = TRUE; break; }
        }
        if (moved) {
            clampSub();
            if (selItem < firstItem) firstItem = selItem;
            if (selItem >= firstItem + VIS_ITEMS) firstItem = (u16)(selItem - VIS_ITEMS + 1);
            blink = 0;
            blinkOff = FALSE;
            drawItems(FALSE);
        }
        if (++blink >= BLINK_FRAMES) {
            blink = 0;
            blinkOff = !blinkOff;
            drawItem(selItem, blinkOff);
        }
        if (hit & BUTTON_START) {
            if (selItem > 0) result = levelRows[selItem - 1].scene[selSub];
            break;
        }
    }

    // --- Cerrar --------------------------------------------------------------
    restoreUnderBox();
    if (result == PAUSE_NO_JUMP) {
        // (07/12) Si se cambio de tema, el nuevo arranca de cero (XGM2_playTrack limpia la pausa); si no, se sigue donde estaba.
        if (musicOpt && stageMusicChoiceArcade() != startArcade) stageMusicChoiceApply();
        else XGM2_resume();
        return PAUSE_NO_JUMP;
    }

    // Salto de nivel: el nivel que sigue arranca de cero con vidas y barra
    // llenas (para probar tranquilo), pero se conserva el puntaje. Tambien
    // vuelve el companero que estuviera fuera de juego. La musica queda en
    // pausa: la corta el clearScene del nivel y la siguiente arranca con
    // XGM2_play, que limpia la pausa.
    for (u8 k = 0; k < nPl; k++) {
        pls[k]->lives  = vidasIniciales;
        pls[k]->health = PLAYER_MAX_HEALTH;
        playerPersistSave(pls[k]);
    }
    return result;
}

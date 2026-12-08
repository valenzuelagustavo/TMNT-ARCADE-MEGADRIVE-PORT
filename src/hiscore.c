// ============================================================================
// hiscore.c -- carga de iniciales y "BEST 10 PLAYERS" (20/10)
// ============================================================================
// Como en el arcade: al terminar la partida (game over, o despues de los
// creditos del final) los jugadores que entran en el top 10 ponen 3 letras,
// (23/10) todos a la vez en la misma pantalla: cada tortuga tiene su lugar,
// con su retrato del selector a color dentro de un marco (con "1UP", su
// puntaje y el puesto); las tortugas que no cargan quedan en negro, sin el
// fondo plano de color. Despues se ve la tabla: titulo, puesto, iniciales y puntos,
// con los retratos del selector pasando por detras de derecha a izquierda,
// cada uno en un solo tono.
//
// La tabla queda en la SRAM del cartucho (ver hsSramLoad/hsSramSave): el
// header ya declara SRAM de 8 bits en las direcciones impares (rom_head.c).
// Con una ROM de mas de 2 MB la SRAM se ve EN LUGAR de la ROM de 0x200000 en
// adelante mientras esta habilitada (registro 0xA130F1, SRAM_enable de SGDK):
// por eso se lee y escribe todo de una, con las interrupciones apagadas y el
// Z80 frenado (el driver de sonido lee de la ROM), a un buffer en RAM, sin
// tocar datos constantes en el medio.
//
// (30/11) DOS FORMAS DE MAPEAR LA SRAM (reporte de un usuario del canal: en BlastEm y en la Mega EverDrive X7 la tabla
// no se guardaba, "hiscore: the SRAM did not save the data"; en Ares si). La edicion FULL lleva "SEGA SSF" en la cabecera
// (la Everdrive la necesita para el bank switch) y con esa cabecera BlastEm y las Everdrive X / Pro NO usan el registro
// clasico 0xA130F1: ahi la SRAM es el BANCO 31 del mapper extendido de la Everdrive (registros de 16 bits en 0xA130F0..,
// CTRL0 = desbloqueo "P" + bit "W" de escritura; CTRLn = la ventana de 512 KB n; a la X le toca la mitad de arriba de la
// ventana, a la Pro toda). Por eso hay dos modos (hsSramMode):
//   1 = clasica: SRAM_enable (0xA130F1), bytes impares desde 0x200001 (flash carts con SSF "de verdad", LITE, Ares...)
//   2 = extendida (solo FULL): CTRL0 = 0x8000, region 6 (0x300000, la de los datos FAR: ahi no hay codigo) -> banco 31,
//       CTRL0 = 0xA000 para escribir, palabras de 16 bits desde 0x340000; despues se devuelve la region 6 al banco que
//       tenia (SYS_getBank(6)) y CTRL0 = 0x8000.
// hiscoreLoad prueba la clasica y, si no hay una tabla valida, la extendida; al guardar sin modo todavia, igual (verificando
// lo escrito). Un dato valido en una de las dos fija el modo, asi no se pisa una tabla que ya estaba.
// SIN PROBAR en BlastEm ni en una X7 (el protocolo sale de la documentacion de la Everdrive y del codigo de BlastEm).
//
// (08/12) La tabla se LEE UNA SOLA VEZ, al llegar al primer menu (main.c llama a hiscoreLoad en SCENE_PLAYER_SELECT, sin partida de por
// medio y sin sonido de juego; en main() antes de la primera escena dejo la pantalla en blanco, DEVLOG 323): el resto del juego trabaja con la copia en RAM (hsTable). Antes la primera lectura caia justo al terminar
// una partida larga (despues de los creditos / GAME OVER) y en RetroArch (Genesis Plus GX) la consola se colgaba ahi de forma
// aleatoria; con la SRAM apagada (TMNT_HS_NOSRAM) 5 de 5 pasadas sin cuelgue, con la SRAM 3 de 4 colgadas (DEVLOG 317-322).
// La escritura sigue igual (solo cuando un puntaje entra en la tabla), ahora con la cola de DMA vaciada antes de habilitar la SRAM.
//
// Graficos: tools/gen_highscore.py (hiscore_gfx.c y hs_portraits.png).
// ============================================================================
#include <genesis.h>
#include "build_config.h"   // TMNT_TESTER (marcas de depuracion)
#include "scenes.h"
#include "hud.h"            // playerJoy
#include "player.h"         // playerFinalPeek, MAX_PLAYERS
#include "menus.h"          // hs_portraits
#include "audio.h"          // music_profiles (iniciales), music_charselect (tabla)
#include "hiscore.h"
#include "heap_guard.h"   // (08/12) heapGuardHits (marcas TESTER)
#include "cpu_ally.h"       // (03/12) la CPU no carga iniciales
#include "hiscore_gfx.h"
#include "text.h"          // (29/11) textos en ingles / espanol / portugues

#define HS_N          10
#define HS_NAME        3
#define HS_REC         6          // 3 letras + puntaje (2) + tortuga
#define HS_SRAM_SIZE  (5 + HS_N * HS_REC + 1)   // "TMNT" + version + tabla + suma
// (23/10) 2: tabla de fabrica nueva (290 arriba). Una SRAM con la version 1
// se vuelve a formatear con la tabla nueva.
#define HS_VERSION     2

typedef struct { char name[HS_NAME]; u16 score; u8 ch; } HsEntry;

static HsEntry hsTable[HS_N];
static bool    hsLoaded = FALSE;
static s8      hsNew[MAX_PLAYERS] = { -1, -1 };   // puesto recien cargado por cada jugador

// Tabla de fabrica: los personajes del juego. (23/10) Mas alta: el 1ro con
// 290 y de a 30 hacia abajo (antes 100..10).
static const HsEntry hsDefault[HS_N] = {
    { {'L','E','O'}, 290, 0 }, { {'M','I','K'}, 260, 1 }, { {'D','O','N'}, 230, 2 },
    { {'R','A','P'}, 200, 3 }, { {'A','P','R'}, 170, 0 }, { {'S','P','L'}, 140, 1 },
    { {'C','A','S'}, 110, 2 }, { {'B','E','B'},  80, 3 }, { {'R','O','C'},  50, 0 },
    { {'S','H','R'},  20, 1 },
};

// ---------------------------------------------------------------------------
// SRAM
// ---------------------------------------------------------------------------
// (30/11) DEPURACION (builds TMNT_TESTER = 1): marca de 2 caracteres (+ hasta 2 digitos) arriba a la izquierda (fila 0,
// la fuente del sistema, paleta PAL3 con el color 63 en blanco) en cada paso de la carga de iniciales. Si el juego se
// cuelga tras creditos / game over, la marca que queda dice el ultimo paso. Con TMNT_TESTER = 0 desaparece.
#if TMNT_TESTER
static void hsTrace(const char* code, s16 a, s16 b) {
    char buf[8]; u16 n = 0;
    buf[n++] = code[0]; buf[n++] = code[1];
    if (a >= 0) { buf[n++] = ' '; buf[n++] = (char)('0' + a % 10); }
    if (b >= 0) { buf[n++] = ' '; buf[n++] = (char)('0' + b % 10); }
    buf[n] = 0;
    PAL_setColor(63, 0x0EEE);
    VDP_drawTextEx(BG_A, buf, TILE_ATTR(PAL3, TRUE, FALSE, FALSE), 0, 0, CPU);   // (08/12) CPU: se ve aunque despues se cuelgue
}
// (08/12) Variantes para usar DENTRO de hsSramIO / hsMedIO: sin cadenas literales (con la SRAM habilitada la ROM de 0x200000 en
// adelante no se ve y un literal podria leerse de la SRAM): los caracteres entran como valores inmediatos del codigo.
static void hsTraceC(char a, char b, s16 v) {
    char buf[8]; u16 n = 0;
    buf[n++] = a; buf[n++] = b;
    if (v >= 0) { buf[n++] = ' '; buf[n++] = (char)('0' + v % 10); }
    buf[n] = 0;
    PAL_setColor(63, 0x0EEE);
    VDP_drawTextEx(BG_A, buf, TILE_ATTR(PAL3, TRUE, FALSE, FALSE), 0, 0, CPU);
}
// Fila 1: puerto del bus del Z80 (0xA11100: bit 8 = 0 -> el 68k ya tiene el bus) y del reset (0xA11200: bit 8 = 1 -> corriendo), en hex.
static void hsTraceZ(void) {
    char buf[12];
    u16 w[2] = { *(vu16*)0xA11100, *(vu16*)0xA11200 };
    u16 n = 0;
    for (u16 k = 0; k < 2; k++) {
        for (s16 sh = 12; sh >= 0; sh -= 4) {
            u16 d = (u16)((w[k] >> sh) & 15);
            buf[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        }
        if (k == 0) buf[n++] = ' ';
    }
    buf[n] = 0;
    VDP_drawTextEx(BG_A, buf, TILE_ATTR(PAL3, TRUE, FALSE, FALSE), 0, 1, CPU);
}
// (08/12) Marca + fila 2 con el estado del sistema: I = nivel de la mascara de interrupciones del 68k (7 = apagadas: nunca llega el VBlank),
// T = intTrace de SGDK (distinto de 0 = "dentro de una interrupcion"), S = parte baja de la direccion de la pila, G = cuantas veces
// heapGuardFix encontro pisado el centinela del heap.
extern vu16 intTrace;
static void hsTraceSys(const char* code) {
    char b[28]; u16 n = 0;
    volatile u8 probe;
    u16 sp = (u16)(u32)&probe;
    u16 ti = (u16)intTrace;
    b[n++] = 'I'; b[n++] = (char)('0' + (SYS_getInterruptMaskLevel() & 7));
    b[n++] = ' '; b[n++] = 'T';
    for (s16 sh = 12; sh >= 0; sh -= 4) { u16 d = (u16)((ti >> sh) & 15); b[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10); }
    b[n++] = ' '; b[n++] = 'S';
    for (s16 sh = 12; sh >= 0; sh -= 4) { u16 d = (u16)((sp >> sh) & 15); b[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10); }
    b[n++] = ' '; b[n++] = 'G';
    b[n++] = (char)('0' + (heapGuardHits / 10) % 10); b[n++] = (char)('0' + heapGuardHits % 10);
    b[n] = 0;
    hsTrace(code, -1, -1);
    VDP_drawTextEx(BG_A, b, TILE_ATTR(PAL3, TRUE, FALSE, FALSE), 0, 2, CPU);
}
#define HS_TRACES(c) hsTraceSys(c)
#define HS_TRACE(c, a, b) hsTrace(c, a, b)
#define HS_TRACEC(a, b, v) hsTraceC(a, b, v)
#define HS_TRACEZ() hsTraceZ()
// (08/12) Marcas DIRECTAS al VDP para la ventana de la SRAM (fila 3, columna k: un '#'): no llaman a ninguna funcion de SGDK (que
// podria leer constantes / tablas de salto de la ROM alta, tapada por la SRAM). HS_MK_DECL() va ANTES de habilitar la SRAM.
#define HS_MK_DECL() u16 mkAdr = (u16)(VDP_getBGAAddress() + 2 * (3 * VDP_getPlaneWidth())); \
                     const u16 mkTile = (u16)TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_FONT_INDEX + ('#' - 32));
#define HS_MK(k) do { *(vu32*)VDP_CTRL_PORT = VDP_WRITE_VRAM_ADDR(mkAdr + 2 * (k)); *(vu16*)VDP_DATA_PORT = mkTile; } while (0)
#else
#define HS_TRACES(c) ((void)0)
#define HS_TRACE(c, a, b) ((void)0)
#define HS_TRACEC(a, b, v) ((void)0)
#define HS_TRACEZ() ((void)0)
#define HS_MK_DECL()
#define HS_MK(k) ((void)0)
#endif

static u8 hsBuf[HS_SRAM_SIZE];

// (08/12) HIPOTESIS (DEVLOG 324): en FULL, habilitar y deshabilitar la SRAM (0xA130F1) puede dejar las ventanas de bank switch
// 6 y 7 (0x300000 / 0x380000, donde SGDK mapea los datos FAR) apuntando a otro banco que el que SGDK cree que tiene (banks[] en
// mapper.c): en Genesis Plus GX el registro 0xA130F1 es del mapper SSF y al apagar la SRAM el emulador parece devolver 0x200000-0x3FFFFF a la
// ROM "plana". Sintomas de TODO el rastro: tras leer la SRAM se ve texto roto o ausente (fuentes en los bancos FAR), tiles equivocados,
// audio muerto y, a veces, cuelgue / cierre del emulador. Se reescriben las dos ventanas con el valor que SGDK tiene anotado (en hardware
// eso es escribir lo mismo que ya habia). Se llama con la SRAM ya deshabilitada y las interrupciones todavia apagadas.
#if TMNT_FULL
static void hsRestoreBanks(void) {
    SYS_setBank(6, SYS_getBank(6));
    SYS_setBank(7, SYS_getBank(7));
}
#else
#define hsRestoreBanks() ((void)0)
#endif
// (30/11) Modo de SRAM (ver arriba): 0 = todavia sin determinar, 1 = clasica, 2 = extendida de la Everdrive.
static u8 hsSramMode = 0;

// Copia SRAM <-> hsBuf. Sin datos constantes adentro (la ROM alta no se ve).
// (23/10) Al escribir, se relee lo escrito y se reintenta (hasta 3 veces) si
// algun byte no quedo: en el log de BlastEm/Gens KMod queda si la SRAM no
// responde (cabecera mal leida por el emulador, SRAM no mapeada).
static bool hsSramIO(bool write) {
#if TMNT_HS_NOSRAM
    (void)write;
    return FALSE;                     // (08/12) diagnostico: ni SRAM ni bus del Z80 (build_config.h)
#endif
    bool ok = TRUE;
    // (08/12) Con la SRAM habilitada la ROM de 0x200000 en adelante desaparece: que no quede un DMA con origen en la ROM
    // pendiente en la cola ni en curso (DEVLOG 322).
    DMA_flushQueue();
    DMA_waitCompletion();
    SYS_disableInts();
    HS_TRACEC('M', '0', write);        // (08/12) ints apagadas; fila 1: bus / reset del Z80 antes de pedirlo
    HS_TRACEZ();
    Z80_requestBus(TRUE);
    HS_TRACEC('M', '1', write);        // el 68k tiene el bus del Z80
    HS_TRACEZ();
    HS_MK_DECL()
    SRAM_enable();
    HS_MK(0);                          // SRAM habilitada (columna 0 de la fila 3)
    if (write) {
        for (u16 tries = 0; tries < 3; tries++) {
            for (u16 i = 0; i < HS_SRAM_SIZE; i++) SRAM_writeByte(i, hsBuf[i]);
            ok = TRUE;
            for (u16 i = 0; i < HS_SRAM_SIZE; i++)
                if (SRAM_readByte(i) != hsBuf[i]) { ok = FALSE; break; }
            if (ok) break;
        }
    } else {
        hsBuf[0] = SRAM_readByte(0);
        HS_MK(1);                      // primer byte leido
        for (u16 i = 1; i < HS_SRAM_SIZE; i++) hsBuf[i] = SRAM_readByte(i);
    }
    HS_MK(2);                          // lectura / escritura hecha
    SRAM_disable();
    hsRestoreBanks();                  // (08/12) ver arriba
    HS_MK(3);                          // SRAM deshabilitada, todavia con el bus del Z80
    HS_TRACEC('M', '4', write);        // SRAM deshabilitada
    Z80_releaseBus();
    SYS_enableInts();
    HS_TRACEC('M', '5', write);        // todo devuelto
    // (30/11) En FULL, si todavia no se sabe el modo, la clasica puede fallar sin que sea un error (queda la extendida)
    if (!ok && (TMNT_LITE || hsSramMode == 1)) KLog("hiscore: la SRAM no guardo los datos (no esta mapeada?)");
    return ok;
}

#if TMNT_FULL
// Mapper extendido de la Everdrive (X / Pro) y BlastEm con cabecera "SEGA SSF". CTRL0 = 0xA130F0 (16 bits): bit 15 P
// (hay que ponerlo en cada escritura), bit 13 W (escritura a lo mapeado, la SRAM incluida). La region 6 (0x300000-0x37FFFF)
// se maneja como siempre, con el byte bajo de su registro (0xA130FD, igual que SYS_setBank). Banco 31 = la SRAM.
#define HS_MED_CTRL0     ((vu16*)0xA130F0)
#define HS_MED_REG6      ((vu8*)0xA130FD)
#define HS_MED_P         0x8000
#define HS_MED_PW        0xA000
#define HS_MED_SRAM_BANK 31
#define HS_MED_SRAM      ((vu16*)0x340000)       // mitad de arriba de la ventana: la X la tiene ahi, la Pro tambien
#define HS_SRAM_WORDS    ((HS_SRAM_SIZE + 1) / 2)

static bool hsMedIO(bool write) {
#if TMNT_HS_NOSRAM
    (void)write;
    return FALSE;                     // (08/12) diagnostico (build_config.h)
#endif
    bool ok = TRUE;
    const u8 keep = (u8)SYS_getBank(6);
    DMA_flushQueue();                 // (08/12) igual que en hsSramIO: sin DMA de la ROM mientras se cambia la region 6
    DMA_waitCompletion();
    SYS_disableInts();
    Z80_requestBus(TRUE);
    *HS_MED_CTRL0 = HS_MED_P;
    *HS_MED_REG6 = HS_MED_SRAM_BANK;
    if (write) {
        *HS_MED_CTRL0 = HS_MED_PW;
        for (u16 tries = 0; tries < 3; tries++) {
            for (u16 i = 0; i < HS_SRAM_WORDS; i++) {
                u16 hi = hsBuf[2 * i];
                u16 lo = (u16)(2 * i + 1 < HS_SRAM_SIZE ? hsBuf[2 * i + 1] : 0);
                HS_MED_SRAM[i] = (u16)((hi << 8) | lo);
            }
            ok = TRUE;
            for (u16 i = 0; i < HS_SRAM_WORDS && ok; i++) {
                u16 w = HS_MED_SRAM[i];
                if ((u8)(w >> 8) != hsBuf[2 * i]) ok = FALSE;
                else if (2 * i + 1 < HS_SRAM_SIZE && (u8)w != hsBuf[2 * i + 1]) ok = FALSE;
            }
            if (ok) break;
        }
        *HS_MED_CTRL0 = HS_MED_P;                    // sin W
    } else {
        for (u16 i = 0; i < HS_SRAM_WORDS; i++) {
            u16 w = HS_MED_SRAM[i];
            hsBuf[2 * i] = (u8)(w >> 8);
            if (2 * i + 1 < HS_SRAM_SIZE) hsBuf[2 * i + 1] = (u8)w;
        }
    }
    *HS_MED_REG6 = keep;                             // la region 6 vuelve a lo que tenia (datos FAR)
    hsRestoreBanks();                                // (08/12) y la 7 tambien (ver hsRestoreBanks)
    Z80_releaseBus();
    SYS_enableInts();
    if (!ok) KLog("hiscore: la SRAM extendida (Everdrive, banco 31) no guardo los datos");
    return ok;
}
#endif

static u8 hsSum(void) {
    u8 s = 0x5A;
    for (u16 i = 0; i < HS_SRAM_SIZE - 1; i++) s = (u8)((s << 1 | s >> 7) ^ hsBuf[i]);
    return s;
}

static bool hsBufValid(void) {
    return hsBuf[0] == 'T' && hsBuf[1] == 'M' && hsBuf[2] == 'N' && hsBuf[3] == 'T' &&
           hsBuf[4] == HS_VERSION && hsBuf[HS_SRAM_SIZE - 1] == hsSum();
}

// Escribe hsBuf en la SRAM por el modo que ande (verificando); sin modo todavia prueba la clasica y despues la extendida.
static void hsSramWrite(void) {
    if (hsSramMode != 2) {
        if (hsSramIO(TRUE)) { hsSramMode = 1; return; }
    }
#if TMNT_FULL
    if (hsSramMode != 1) {
        if (hsMedIO(TRUE)) { hsSramMode = 2; return; }
    }
    if (hsSramMode == 0) KLog("hiscore: la SRAM no guardo los datos (ni la clasica ni la extendida de la Everdrive)");
#endif
}

static void hsSramSave(void) {
    hsBuf[0] = 'T'; hsBuf[1] = 'M'; hsBuf[2] = 'N'; hsBuf[3] = 'T';
    hsBuf[4] = HS_VERSION;
    for (u16 k = 0; k < HS_N; k++) {
        u8* r = &hsBuf[5 + k * HS_REC];
        r[0] = (u8)hsTable[k].name[0];
        r[1] = (u8)hsTable[k].name[1];
        r[2] = (u8)hsTable[k].name[2];
        r[3] = (u8)(hsTable[k].score >> 8);
        r[4] = (u8)hsTable[k].score;
        r[5] = hsTable[k].ch;
    }
    hsBuf[HS_SRAM_SIZE - 1] = hsSum();
    hsSramWrite();
}

void hiscoreLoad(void) {
    if (hsLoaded) return;
    hsLoaded = TRUE;
    HS_TRACE("L0", -1, -1);
    hsSramIO(FALSE);
    HS_TRACE("L1", -1, -1);
    bool ok = hsBufValid();
    if (ok) hsSramMode = 1;
#if TMNT_FULL
    if (!ok) {                        // (30/11) cabecera SSF: BlastEm / Everdrive X / Pro
        HS_TRACE("L2", -1, -1);
        hsMedIO(FALSE);
        HS_TRACE("L3", -1, -1);
        ok = hsBufValid();
        if (ok) hsSramMode = 2;
    }
#endif
    HS_TRACE("L4", ok, -1);
    if (ok) {
        for (u16 k = 0; k < HS_N; k++) {
            const u8* r = &hsBuf[5 + k * HS_REC];
            hsTable[k].name[0] = (char)r[0];
            hsTable[k].name[1] = (char)r[1];
            hsTable[k].name[2] = (char)r[2];
            hsTable[k].score = (u16)((r[3] << 8) | r[4]);
            hsTable[k].ch = r[5] & 3;
        }
    } else {
        for (u16 k = 0; k < HS_N; k++) hsTable[k] = hsDefault[k];
        HS_TRACE("L5", -1, -1);
        hsSramSave();                 // deja la SRAM formateada
        HS_TRACE("L6", -1, -1);
    }
}

// Puesto que le tocaria a 'score' (HS_N = no entra). Empate: queda abajo.
static u8 hsRankOf(u16 score) {
    for (u8 k = 0; k < HS_N; k++)
        if (score > hsTable[k].score) return k;
    return HS_N;
}

static void hsInsert(u8 rank, const char* name, u16 score, u8 ch) {
    for (s16 k = HS_N - 1; k > rank; k--) hsTable[k] = hsTable[k - 1];
    hsTable[rank].name[0] = name[0];
    hsTable[rank].name[1] = name[1];
    hsTable[rank].name[2] = name[2];
    hsTable[rank].score = score;
    hsTable[rank].ch = ch;
}

// ---------------------------------------------------------------------------
// Dibujo: fuente alta (8x16) en BG_A, degrade en BG_B, marco
// ---------------------------------------------------------------------------
static u16 hsFontBase, hsFrameBase, hsGradBase;


static void hsLoadGfx(const u32* gradTiles) {
    hsFontBase  = TILE_USER_INDEX;
    hsFrameBase = hsFontBase + HS_FONT_TILES;
    hsGradBase  = hsFrameBase + HS_FRAME_TILES;
    VDP_loadTileData(hsFontTiles, hsFontBase, HS_FONT_TILES, DMA);
    VDP_loadTileData(hsFrameTiles, hsFrameBase, HS_FRAME_TILES, DMA);
    VDP_loadTileData(gradTiles, hsGradBase, 28, DMA);
    for (u16 r = 0; r < 28; r++)
        VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, hsGradBase + r),
                            0, r, 64, 1);
}

static s16 hsGlyph(char c) {
    const char* g = HS_GLYPH_STR;
    for (s16 i = 0; g[i]; i++) if (g[i] == c) return i;
    return 0;                         // espacio
}

static void hsPutChar(u16 x, u16 y, char c, u8 color) {
    u16 t = (u16)(hsFontBase + ((u16)color * HS_GLYPHS + hsGlyph(c)) * 2);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, t), x, y);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, t + 1), x, y + 1);
}

static void hsText(u16 x, u16 y, const char* s, u8 color) {
    for (; *s; s++, x++) hsPutChar(x, y, *s, color);
}

static const char* const hsRankStr[HS_N] = {
    TXT_HS_RANK_1, TXT_HS_RANK_2, TXT_HS_RANK_3, TXT_HS_RANK_4, TXT_HS_RANK_5,
    TXT_HS_RANK_6, TXT_HS_RANK_7, TXT_HS_RANK_8, TXT_HS_RANK_9, TXT_HS_RANK_10
};

static void hsFrame(u16 x0, u16 y0, u16 x1, u16 y1) {
    u16 b = hsFrameBase;
#define FT(i) TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, b + (i))
    VDP_setTileMapXY(BG_A, FT(0), x0, y0);
    VDP_setTileMapXY(BG_A, FT(2), x1, y0);
    VDP_setTileMapXY(BG_A, FT(5), x0, y1);
    VDP_setTileMapXY(BG_A, FT(7), x1, y1);
    VDP_fillTileMapRect(BG_A, FT(1), x0 + 1, y0, x1 - x0 - 1, 1);
    VDP_fillTileMapRect(BG_A, FT(6), x0 + 1, y1, x1 - x0 - 1, 1);
    VDP_fillTileMapRect(BG_A, FT(3), x0, y0 + 1, 1, y1 - y0 - 1);
    VDP_fillTileMapRect(BG_A, FT(4), x1, y0 + 1, 1, y1 - y0 - 1);
#undef FT
}

// Numero sin ceros adelante, alineado a la derecha terminando en 'xEnd'.
static void hsNumber(u16 xEnd, u16 y, u16 v, u8 color, u16 step) {
    u16 x = xEnd;
    do {
        hsPutChar(x, y, (char)('0' + v % 10), color);
        v /= 10;
        x -= step;
    } while (v);
}

// Retrato del selector (SPRITE 8x16 tiles, frame = tortuga).
static Sprite* hsPortrait(u8 ch, s16 x, s16 y, u16 pal) {
    Sprite* s = SPR_addSprite(&hs_portraits, x, y, TILE_ATTR(pal, FALSE, FALSE, FALSE));
    if (s) {
        SPR_setAutoAnimation(s, FALSE);
        SPR_setFrame(s, ch & 3);
    }
    return s;
}

static void hsSceneBegin(void) {
    HS_TRACES("B1");
    clearSceneEx(TRUE);               // la musica sigue de una pantalla a la otra
    HS_TRACES("B2");
    SPR_initEx(4 * 128 + 16);         // 4 retratos de 128 tiles
    HS_TRACES("B3");
    VDP_setScreenWidth320();
    VDP_setBackgroundColor(0);
}

static void hsSceneEnd(void) {
    PAL_fadeOutAll(20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();
    SPR_reset();
    SPR_update();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    SYS_doVBlankProcess();
    SPR_initEx(752);                  // lo que esperan las demas escenas
}

static void hsFadeIn(const u16* p0, const u16* p1, const u16* p2, const u16* p3) {
    u16 pal[64];
    memcpy(&pal[0],  p0, 32);
    memcpy(&pal[16], p1, 32);
    memcpy(&pal[32], p2, 32);
    memcpy(&pal[48], p3, 32);
    PAL_fadeIn(0, 63, pal, 20, TRUE);
}

// ---------------------------------------------------------------------------
// CARGA DE INICIALES
// ---------------------------------------------------------------------------
#define HS_ENTRY_SECS  30
static const char hsAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ.!?-*& ";
#define HS_ALPHA_N ((s16)(sizeof(hsAlphabet) - 1))

// (23/10) TODOS LOS JUGADORES A LA VEZ (antes: una pantalla por jugador). La
// pantalla tiene un lugar fijo por TORTUGA (Leo, Mike, Don, Raph, de
// izquierda a derecha, HS_SLOT_W columnas cada uno): como cada jugador tiene
// una tortuga distinta, nunca se pisan. El que entra en la tabla tiene su
// retrato a color, su marco con "nUP", su puntaje, el puesto y sus 3 letras;
// las tortugas que no cargan iniciales quedan en negro. Cada uno carga con su
// joystick; termina cuando terminaron todos o se acaba el tiempo.
#define HS_SLOT_W     10          // columnas por tortuga (40 / 4)
#define HS_LETTER_Y   24

typedef struct {
    u8   k, ch, rank;
    u16  score;
    char name[HS_NAME];
    s16  cur, sel;
    u16  joy, prev, rep, blink;
} HsInput;

// Columna 0 del lugar de la tortuga 'ch' (el marco va de x0 + 1 a x0 + 9).
static u16 hsSlotX(u8 ch) { return (u16)(ch * HS_SLOT_W); }

static void hsLetter(const HsInput* in, s16 i, char c, u8 color) {
    hsPutChar((u16)(hsSlotX(in->ch) + 3 + i * 2), HS_LETTER_Y, c, color);
}

static s16 hsAlphaIndex(char c) {
    for (s16 i = 0; i < HS_ALPHA_N; i++) if (hsAlphabet[i] == c) return i;
    return 0;
}

// Un cuadro de entrada de un jugador. TRUE = ya tiene las 3 letras.
static bool hsInputStep(HsInput* in) {
    if (in->cur >= HS_NAME) return TRUE;
    u16 v = JOY_readJoypad(in->joy);
    u16 down = v & ~in->prev;
    if (in->prev == 0xFFFF) down = 0;     // lo que venia apretado no cuenta
    in->prev = v;
    in->blink++;

    s16 d = 0;
    if (down & BUTTON_UP)   { d = 1;  in->rep = 0; }
    if (down & BUTTON_DOWN) { d = -1; in->rep = 0; }
    if (v & (BUTTON_UP | BUTTON_DOWN)) {
        if (++in->rep > 18 && (in->rep & 3) == 0) d = (v & BUTTON_UP) ? 1 : -1;
    }
    if (d) {
        in->sel = (s16)((in->sel + d + HS_ALPHA_N) % HS_ALPHA_N);
        in->name[in->cur] = hsAlphabet[in->sel];
        in->blink = 0;
    }
    if ((down & BUTTON_LEFT) && in->cur > 0) {
        hsLetter(in, in->cur, in->name[in->cur], HS_WHITE);
        in->cur--;
        in->sel = hsAlphaIndex(in->name[in->cur]);
    }
    if (down & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START | BUTTON_RIGHT)) {
        hsLetter(in, in->cur, in->name[in->cur], HS_WHITE);
        in->cur++;
        if (in->cur < HS_NAME) {
            in->name[in->cur] = in->name[in->cur - 1];      // arranca en la misma letra
            in->sel = hsAlphaIndex(in->name[in->cur]);
        }
        in->blink = 0;
    }
    for (s16 i = 0; i < HS_NAME; i++) {
        if (i == in->cur) hsLetter(in, i, (in->blink & 16) ? ' ' : in->name[i], HS_LAV);
        else if (i > in->cur) hsLetter(in, i, in->name[i], HS_WHITE);
    }
    return in->cur >= HS_NAME;
}

static void hsEntryAll(HsInput* in, u8 n) {
    hsSceneBegin();
    HS_TRACE("A1", -1, -1);
    hsLoadGfx(hsGradEntryTiles);
    HS_TRACE("A2", -1, -1);

    bool entering[4] = { FALSE, FALSE, FALSE, FALSE };
    for (u8 i = 0; i < n; i++) {
        HsInput* p = &in[i];
        u16 x0 = hsSlotX(p->ch);
        entering[p->ch & 3] = TRUE;
        hsFrame((u16)(x0 + 1), 1, (u16)(x0 + 9), 27);
        char up[4] = { (char)('1' + p->k), 'U', 'P', 0 };
        hsText((u16)(x0 + 2), 2, up, HS_LAV);
        hsNumber((u16)(x0 + 8), 2, p->score, HS_WHITE, 1);
        hsText((u16)(x0 + 3), 5, hsRankStr[p->rank], HS_WHITE);
        p->name[0] = p->name[1] = p->name[2] = 'A';
        p->cur = 0; p->sel = 0; p->prev = 0xFFFF; p->rep = 0; p->blink = 0;
        p->joy = playerJoy(p->k);
    }
    // Los cuatro retratos, cada uno en su lugar: a color (PAL1, los colores
    // del selector) los que cargan, en negro (PAL2) los demas.
    for (u8 t = 0; t < 4; t++)
        hsPortrait(t, (s16)(12 + 80 * t), 64, entering[t] ? PAL1 : PAL2);
    HS_TRACE("A3", -1, -1);
    SPR_update();
    hsFadeIn(hsPalEntry, hs_portraits.palette->data, hsPalBlack, hsPalBlack);

    u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    u16 timer = (u16)(HS_ENTRY_SECS * fps);
    while (timer > 0) {
        timer--;
        bool all = TRUE;
        for (u8 i = 0; i < n; i++) if (!hsInputStep(&in[i])) all = FALSE;
        SPR_update();
        SYS_doVBlankProcess();
        if (all) break;
    }
    HS_TRACE("A5", -1, -1);
    // Sin tiempo: a cada uno lo que le haya quedado.
    for (u8 i = 0; i < n; i++)
        for (s16 c = 0; c < HS_NAME; c++) hsLetter(&in[i], c, in[i].name[c], HS_WHITE);
    for (u16 t = 0; t < fps; t++) SYS_doVBlankProcess();
    HS_TRACE("A6", -1, -1);
    hsSceneEnd();
    HS_TRACE("A7", -1, -1);
}

SceneId showHiscoreEntry(void) {
    for (u8 k = 0; k < MAX_PLAYERS; k++) hsNew[k] = -1;
    HS_TRACES("H0");
    // (08/12) La tabla ya se cargo en el primer menu (main.c): aca hiscoreLoad no toca la SRAM (DEVLOG 322).
    // La SRAM se lee con el sonido callado (ver hsSramIO).
    XGM2_stop();
    HS_TRACE("S0", -1, -1);
    hiscoreLoad();
    HS_TRACE("H1", -1, -1);

    // Jugadores de esta partida, de mayor a menor puntaje.
    u8 order[MAX_PLAYERS], n = 0;
    u16 sc[MAX_PLAYERS];
    u8 chs[MAX_PLAYERS];
    for (u8 k = 0; k < MAX_PLAYERS; k++) {
        if (cpuAllyActive() && k == 1) continue;   // (03/12) co-op CPU: el puntaje de la CPU no entra en la tabla
        if (!playerFinalPeek(k, &sc[k], &chs[k])) continue;
        u8 i = n++;
        while (i > 0 && sc[order[i - 1]] < sc[k]) { order[i] = order[i - 1]; i--; }
        order[i] = k;
    }
    playerFinalClear();

    // (23/10) Los puestos se reservan ANTES de cargar, del mejor al peor: el
    // siguiente (con igual o menos puntaje) siempre queda abajo, asi que los
    // puestos ya reservados no se corren. Despues se cargan todos juntos.
    HsInput in[MAX_PLAYERS];
    u8 m = 0;
    static const char blank[HS_NAME] = { ' ', ' ', ' ' };
    for (u8 i = 0; i < n; i++) {
        u8 k = order[i];
        u8 rank = hsRankOf(sc[k]);
        if (rank >= HS_N || sc[k] == 0) continue;
        hsInsert(rank, blank, sc[k], chs[k]);
        in[m].k = k; in[m].ch = chs[k] & 3; in[m].rank = rank; in[m].score = sc[k];
        m++;
    }
    HS_TRACE("H2", n, m);
#if TMNT_LITE
    // (07/12) LITE: sin la pantalla de iniciales ni su musica. Cada puntaje entra a la tabla con las iniciales de la tortuga que lo
    // hizo (LEO / MIK / DON / RAF) y se guarda igual.
    if (m) {
        static const char turtleName[4][3] = { { 'L', 'E', 'O' }, { 'M', 'I', 'K' }, { 'D', 'O', 'N' }, { 'R', 'A', 'F' } };
        for (u8 i = 0; i < m; i++) {
            HsEntry* e = &hsTable[in[i].rank];
            const char* nm = turtleName[in[i].ch & 3];
            e->name[0] = nm[0];
            e->name[1] = nm[1];
            e->name[2] = nm[2];
            hsNew[in[i].k] = (s8)in[i].rank;
        }
        hsSramSave();
    }
#else
    if (m) {
        // (02/12) "Enter Your Name" (el tema del musico para la carga de iniciales; loop de 17 s) en loop:
        // setLoopNumber(-1) antes del play. (20/10 - 02/12: antes "02 - Character Profiles".)
        XGM2_setLoopNumber(-1);
        playMusicVol(music_hiscore, 80);
        HS_TRACE("H3", -1, -1);
        hsEntryAll(in, m);
        HS_TRACE("H4", -1, -1);
        for (u8 i = 0; i < m; i++) {
            HsEntry* e = &hsTable[in[i].rank];
            e->name[0] = in[i].name[0];
            e->name[1] = in[i].name[1];
            e->name[2] = in[i].name[2];
            hsNew[in[i].k] = (s8)in[i].rank;
        }
        XGM2_stop();
        hsSramSave();
        HS_TRACE("H5", -1, -1);
    }
#endif
    HS_TRACES("E9");                  // (08/12) la carga de iniciales termino: sigue la tabla
    return SCENE_HISCORE_BOARD;
}

// ---------------------------------------------------------------------------
// BEST 10 PLAYERS
// ---------------------------------------------------------------------------
#define HS_BOARD_SECS   12
#define HS_PORT_GAP    130        // de un retrato al siguiente (px)
#define HS_PORT_Y       48

static void hsBoardRow(u8 i, bool show) {
    static const u8 rowColor[HS_N] = { HS_CYAN, HS_YELLOW, HS_MAGENTA, HS_WHITE, HS_WHITE,
                                       HS_WHITE, HS_WHITE, HS_WHITE, HS_WHITE, HS_WHITE };
    u16 y = (u16)(4 + i * 2);
    u8 c = rowColor[i];
    if (!show) {
        VDP_clearTileMapRect(BG_A, 3, y, 33, 2);
        return;
    }
    const char* r = hsRankStr[i];
    u16 len = (u16)strlen(r);   // (29/11) antes (r[3]) ? 4 : 3: en PT los ordinales miden 2 o 3
    hsText((u16)(8 - len), y, r, c);
    hsPutChar(12, y, hsTable[i].name[0], c);
    hsPutChar(14, y, hsTable[i].name[1], c);
    hsPutChar(16, y, hsTable[i].name[2], c);
    hsNumber(28, y, hsTable[i].score, c, 2);
    hsText(30, y, TXT_HS_PTS, c);
}

bool hiscoreBoardAttract = FALSE;

// (22/10) Botones que cortan la tabla en modo atracto (como los perfiles).
#define HS_ATTRACT_BUTTONS (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C | \
                            BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_MODE)

SceneId showHiscoreBoard(void) {
    bool attract = hiscoreBoardAttract;   // (22/10) viene de los perfiles
    hiscoreBoardAttract = FALSE;
    HS_TRACES("B0");
    hiscoreLoad();
    hsSceneBegin();
    hsLoadGfx(hsGradBoardTiles);
    hsText((u16)((40 - strlen(TXT_HS_TITLE)) / 2), 1, TXT_HS_TITLE, HS_LAV);   // (29/11) EN: x = 12 (como antes)
    for (u8 i = 0; i < HS_N; i++) hsBoardRow(i, TRUE);

    // Tres retratos que se reciclan (cada uno con su linea de paleta, que se
    // recarga con el tono de la tortuga que le toca al volver a entrar).
    Sprite* port[3];
    s16 px[3];
    u8  pch[3];
    u16 pal[3][16];
    for (u8 j = 0; j < 3; j++) {
        px[j] = (s16)(40 + j * HS_PORT_GAP);
        pch[j] = j;
        memcpy(pal[j], hsPalTint[j], 32);
        port[j] = hsPortrait(j, px[j], HS_PORT_Y, (u16)(PAL1 + j));
    }
    u8 nextCh = 3;
    SPR_update();
    hsFadeIn(hsPalBoard, pal[0], pal[1], pal[2]);
    if (!XGM2_isPlaying()) playMusicVol(music_charselect, 80);

    u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    u16 timer = (u16)(HS_BOARD_SECS * fps);
    u16 prev = 0xFFFF, t = 0;
    while (timer > 0) {
        timer--;
        t++;
        u16 v = JOY_readJoypad(JOY_1);
        u16 cut = BUTTON_START;
        if (attract) {                    // (22/10) cualquier boton, los dos joysticks
            v |= JOY_readJoypad(JOY_2);
            cut = HS_ATTRACT_BUTTONS;
        }
        if ((v & ~prev & cut) && prev != 0xFFFF) break;
        prev = v;

        for (u8 j = 0; j < 3; j++) {
            px[j]--;
            if (px[j] < -64) {
                px[j] = (s16)(px[(j + 2) % 3] + HS_PORT_GAP);
                pch[j] = nextCh;
                nextCh = (u8)((nextCh + 1) & 3);
                SPR_setFrame(port[j], pch[j]);
                PAL_setPalette((u16)(PAL1 + j), hsPalTint[pch[j]], DMA);
            }
            SPR_setPosition(port[j], px[j], HS_PORT_Y);
        }
        // Los que acaban de entrar titilan.
        if ((t & 15) == 0) {
            for (u8 k = 0; k < MAX_PLAYERS; k++)
                if (hsNew[k] >= 0) hsBoardRow((u8)hsNew[k], (t & 16) != 0);
        }
        SPR_update();
        SYS_doVBlankProcess();
    }
    for (u8 k = 0; k < MAX_PLAYERS; k++) hsNew[k] = -1;
    XGM2_stop();
    hsSceneEnd();
    if (attract) {
        // Que el mismo pulso no confirme una opcion del menu al que volvemos.
        while ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & HS_ATTRACT_BUTTONS)
            SYS_doVBlankProcess();
        return SCENE_PLAYER_SELECT;
    }
    return SCENE_SEGA;
}

#include "stage_bg.h"

// ===========================================================================
// STAGE_BG — ver stage_bg.h
// ===========================================================================

// (21/10) Central Park llego a pedir 4717 (+3.3 KB de RAM aca); con el fondo
// simplificado (tools/snow_simplify.py) son 1622 y se volvio a 3072. El
// generador de cada nivel controla que su fondo entre.
#define SBG_MAX_TILES   3072          // tope del tileset de ROM (el indice admite 13 bits)
// (28/09) 768 -> 832: la cloaca nueva pide 800 (peor caso 796). Con 768 el
// cache se llenaba y las celdas sin lugar salian NEGRAS (slotAcquire), que
// eran los bloques negros del sewer. OJO: bgSlots de un nivel por encima de
// este tope se recorta en silencio.
// (29/09) 832 -> 896: con la camara vertical la cloaca dibuja 32 filas y su
// peor caso sube a 861 (bgSlots 864).
#define SBG_MAX_SLOTS    896
#define SBG_NONE      0xFFFF

static const u32*   sbgTiles;
static bool         sbgWide;          // mapa en formato ancho (ver SbgRaw)
static bool         sbgWrapOn;        // (12/10) la imagen se repite en X (patinetas)
static const u16*   sbgMap;
static u16          sbgMapW, sbgMapH;
static const u16*   sbgColOff;        // (18/10) diccionario de columnas (ver SbgRaw)
static bool         sbgStatic;        // (18/12) cache estatico (SbgRaw.rcols)
static const u16*   sbgRCols;
static const u16*   sbgUpList;
static const u16*   sbgUpOff;
static const u16*   sbgSlotOf;
static VDPPlane     sbgPlane;
static u16          sbgPal;
static u16          sbgVram;
static u16          sbgSlots;

static u16 tileSlot[SBG_MAX_TILES];   // tile del tileset -> slot (o NONE)
static u16 slotTile[SBG_MAX_SLOTS];   // slot -> tile del tileset
static u16 slotRef[SBG_MAX_SLOTS];    // celdas dibujadas que usan el slot (u16: un
                                      // tile liso puede estar en cientos de celdas)
static u16 freeStack[SBG_MAX_SLOTS];
static u16 freeTop;
static u16 used;

static void slotsReset(void) {
    for (u16 i = 0; i < SBG_MAX_TILES; i++) tileSlot[i] = SBG_NONE;
    freeTop = 0;
    for (u16 s = sbgSlots; s > 0; s--) {        // slot 0 queda arriba del stack
        slotRef[s - 1] = 0;
        freeStack[freeTop++] = (u16)(s - 1);
    }
    used = 0;
}

static s16 colLeft, colRight;         // ventana de columnas de MUNDO dibujadas
static TransferMethod upTm;           // DMA en el init (pantalla en negro), CPU despues

static u16 colBuf[32];
#define SBG_QUEUE_SPARE  24     // entradas de la cola que se dejan para el resto (sprites, scroll...)
#define SBG_BYTES_SPARE 2048    // bytes por cuadro que se dejan para el resto

// Regiones variables (ver SbgRegion en stage_bg.h).
static const SbgRegion* sbgRegs;
static u16 sbgNRegs;
static u16 sbgRegVar[SBG_MAX_REGIONS];

void sbgSetRegions(const SbgRegion* regs, u16 n) {
    sbgRegs  = regs;
    sbgNRegs = (n > SBG_MAX_REGIONS) ? SBG_MAX_REGIONS : n;
    for (u16 i = 0; i < SBG_MAX_REGIONS; i++) sbgRegVar[i] = 0;
}

// Entrada del mapa de la celda (col, row) con las variantes puestas.
static u16 cellEntry(u16 col, u16 row) {
    for (u16 i = 0; i < sbgNRegs; i++) {
        const SbgRegion* g = &sbgRegs[i];
        u16 v = sbgRegVar[i];
        if (!v) continue;
        if (col < g->c0 || col >= g->c0 + g->w || row < g->r0 || row >= g->r0 + g->h)
            continue;
        return g->var[(u32)(v - 1) * g->w * g->h + (u32)(row - g->r0) * g->w + (col - g->c0)];
    }
    if (sbgColOff) return sbgMap[sbgColOff[col] + row];
    return sbgMap[(u32)row * sbgMapW + col];
}

// (14/10) Subida de un tile por CPU, directa al puerto del VDP. Por la cola
// de DMA cada tile cuesta una entrada y ~3,5 lineas de CPU solo en armarla
// (DMA_transfer + DMA_queueDmaFast); asi son ~2 lineas, aun con el VDP
// frenando las escrituras en pleno cuadro, y la cola queda para los sprites.
// El slot nuevo todavia no esta en ninguna celda: escribirlo ahora no se ve.
static void tileCpu(u16 tile, u16 slot) {
    // (18/11) los tiles de algunos fondos viven en la zona FAR (pasado 0x300000): FAR_SAFE mapea el
    // banco (no-op si el dato esta en NEAR o sin mapper) y la copia sigue enseguida, sin otro FAR en el medio.
    // (26/11) En NEAR (< 0x300000) FAR_SAFE no hace nada pero costaba una llamada (SYS_getFarDataSafe) por
    // tile. Solo se llama si el dato esta mas arriba.
    const u32* src = sbgTiles + ((u32)tile << 3);
    if ((u32)src + 32 > 0x300000UL) src = (const u32*) FAR_SAFE(src, 32);
    vu32* const dp = (vu32*)VDP_DATA_PORT;
    VDP_setAutoInc(2);                  // la cola puede haberlo dejado en 128
    *(vu32*)VDP_CTRL_PORT = VDP_WRITE_VRAM_ADDR((u32)(sbgVram + slot) << 5);
    *dp = src[0]; *dp = src[1]; *dp = src[2]; *dp = src[3];
    *dp = src[4]; *dp = src[5]; *dp = src[6]; *dp = src[7];
}

// (18/12) La subida del tile al slot (antes la cola de slotAcquire): la usa tambien el cache estatico.
static void tileUpload(u16 tile, u16 s) {
    // Subida del tile. En el juego va por CPU: una columna nueva trae a lo
    // sumo 28 tiles y meterlos en la cola de DMA la desbordaria (el motor de
    // sprites tambien la usa). Escribir VRAM en pleno cuadro es legal en el
    // Mega Drive, solo mas lento.
    // (10/10) En el 2D (Technodrome) va por la COLA de DMA: escribir VRAM por
    // CPU en pleno cuadro es legal pero el VDP solo acepta unas pocas
    // escrituras por linea, y bajando en el ascensor entran ~70 tiles cada
    // dos cuadros -- el juego andaba a media velocidad. Si la cola esta por
    // llenarse (o el cuadro ya no tiene banda), se sigue por CPU.
    TransferMethod tm = upTm;
    if (tm == DMA_QUEUE &&
        (DMA_getQueueSize() + SBG_QUEUE_SPARE >= DMA_getMaxQueueSize() ||
         DMA_getQueueTransferSize() + SBG_BYTES_SPARE >= DMA_getMaxTransferSize()))
        tm = CPU;
    // (18/11) con tiles FAR la cola de DMA no sirve (corre en el VBlank, con la ventana de banco quiza
    // en otro lado): por CPU. Con tiles NEAR no cambia nada.
    if (tm == DMA_QUEUE && (u32)sbgTiles >= 0x300000UL) tm = CPU;
    if (tm == CPU) tileCpu(tile, s);
    else           VDP_loadTileData((const u32*) FAR_SAFE(sbgTiles + (u32)tile * 8, 32), sbgVram + s, 1, tm);
}

static u16 slotAcquire(u16 tile) {
    u16 s = tileSlot[tile];
    if (s != SBG_NONE) {
        slotRef[s]++;
        return s;
    }
    if (freeTop == 0) return SBG_NONE;          // sin lugar: se dibuja negro
    s = freeStack[--freeTop];
    tileSlot[tile] = s;
    slotTile[s]    = tile;
    slotRef[s]     = 1;
    used++;
    tileUpload(tile, s);
    return s;
}

static void slotRelease(u16 tile) {
    u16 s = tileSlot[tile];
    if (s == SBG_NONE) return;
    if (slotRef[s] > 1) { slotRef[s]--; return; }
    slotRef[s]     = 0;
    tileSlot[tile] = SBG_NONE;
    freeStack[freeTop++] = s;
    used--;
}

// Indice y flips de una celda del mapa, en los dos formatos.
static inline u16 cellTile(u16 e) { return sbgWide ? (u16)(e & SBG_RAW_INDEX_MASK)
                                                   : (u16)(e & TILE_INDEX_MASK); }
// (18/11) Prioridad ALTA de una celda (bit 15 de la entrada; solo en el formato ancho: lo usan las variantes
// de las regiones, p.ej. la cola del camion que tapa al auto en el garage). El mapa comun no lo trae.
static inline u16 cellPrio(u16 e) { return sbgWide ? (u16)(e & TILE_ATTR_PRIORITY_MASK) : 0; }
static inline u16 cellFlip(u16 e) {
    return sbgWide ? (u16)((e >> SBG_RAW_FLIP_SHIFT) & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                   : (u16)(e & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK));
}

// (12/10) Columna de la IMAGEN para la columna de mundo col (con la imagen
// repetida en X, sbgSetWrap). -1 = fuera.
// (09/11) Con sbgWrapCols la imagen que se repite son solo sus primeras columnas (el resto es un
// tramo final, la curva del skate) y con sbgCurveArm, desde una columna de mundo en adelante se
// dibuja ese tramo (y se queda en su ultima columna).
static u16 sbgWrapW;                  // columnas que se repiten (0 = todas)
static s16 sbgCurveFrom;              // columna de mundo donde empieza el tramo final
static bool sbgCurveOn;               // (sbgCurveFrom vale)
// (09/11) El scroll de las patinetas es u16 y da la vuelta a los 65536 px (8192 columnas, ~2:36 a
// 7 px/f). Antes la ventana saltaba de la columna 8190 a la -1 y sbgUpdate soltaba y cargaba ~8000
// columnas de golpe: la cola de DMA y el cache reventaban (fondo pisado y cuelgue con la musica
// sonando). Ahora, al dar la vuelta, las columnas dibujadas se corren 8192 (las del plano no
// cambian: 8192 es multiplo de 64) y la imagen se corre lo mismo con sbgWrapOff, asi cada columna
// sigue siendo la misma de la imagen.
static u16 sbgWrapOff;                // se suma a la columna de mundo antes del modulo

static inline s16 imgCol(s16 col) {
    if (sbgWrapOn) {
        u16 w = sbgWrapW ? sbgWrapW : sbgMapW;
        if (sbgCurveOn && col >= sbgCurveFrom) {
            u16 ic = (u16)(w + (u16)(col - sbgCurveFrom));
            return (s16)((ic >= sbgMapW) ? sbgMapW - 1 : ic);
        }
        s16 v = (s16)(col + (s16)sbgWrapOff);     // col >= -8 (ver sbgUpdate)
        while (v < 0) v = (s16)(v + (s16)w);
        return (s16)((u16)v % w);
    }
    if (col < 0) return -1;
    return (col < (s16)sbgMapW) ? col : -1;
}

void sbgSetWrap(bool on) { sbgWrapOn = on; sbgWrapW = 0; sbgCurveOn = FALSE; sbgWrapOff = 0; }

void sbgSetWrapCols(u16 cols) { sbgWrapW = cols; sbgCurveOn = FALSE; sbgWrapOff = 0; }

static s16 sbgLastCamX;               // (09/11) el ultimo scroll de sbgUpdate

// (09/11) x en pantalla del principio del tramo final (FALSE si no esta armado).
bool sbgCurveScreenX(s16* x) {
    if (!sbgCurveOn) return FALSE;
    *x = (s16)((s16)(sbgCurveFrom - (s16)((u16)sbgLastCamX >> 3)) * 8 - (sbgLastCamX & 7));
    return TRUE;
}

bool sbgCurveArm(u16 phase, u16 period) {
    if (!sbgWrapOn || !sbgWrapW || sbgCurveOn) return FALSE;
    for (u16 k = 1; k <= period + 1; k++) {
        s16 c = (s16)(colRight + (s16)k);
        if ((u16)((u16)imgCol(c) % period) == phase) { sbgCurveFrom = c; sbgCurveOn = TRUE; return TRUE; }
    }
    return FALSE;
}

// (14/10) Columnas mas baratas: sin regiones variables (casi todos los
// niveles) la entrada del mapa sale de un puntero que baja de a una fila, en
// vez de cellEntry() por celda (una multiplicacion de 32 bits = llamada a
// __mulsi3 en el 68000, mas el recorrido de las regiones). Si el tile ya esta
// en VRAM (lo comun) se resuelve ahi mismo, sin llamar a slotAcquire, y los
// datos del formato (mascara, corrimiento del flip, atributo base) se sacan
// una sola vez por columna. La columna del plano va por la cola de DMA desde
// un anillo de buffers (sin copiarla); antes iba por CPU en pleno cuadro.
// Con la ruta de la patineta a 7 px/f entra y sale casi una columna por
// cuadro y esto se comia ~30 % del cuadro: el nivel andaba a ~42 fps.
#define SBG_RING 4
static u16 colRing[SBG_RING][32];
static u16 ringUsed;                  // buffers del anillo usados este cuadro

static void colLoad(s16 col) {
    u16 rows = (sbgMapH < 32) ? sbgMapH : 32;
    s16 ic = imgCol(col);
    TransferMethod tm;
    u16* buf;
    if (upTm == DMA)               { buf = colBuf; tm = CPU; }
    else if (ringUsed < SBG_RING)  { buf = colRing[ringUsed++]; tm = DMA_QUEUE; }
    else                           { buf = colBuf; tm = DMA_QUEUE_COPY; }

    if (ic < 0) {
        for (u16 r = 0; r < rows; r++) buf[r] = 0;
    } else if (sbgNRegs == 0) {
        // Bucle caliente: indices como desplazamientos s16 en bytes para que
        // el 68000 use el modo (An,Dn.w) sin extender a 32 bits en cada celda.
        // (18/10) Con diccionario de columnas la columna esta seguida (paso 2).
        const u16* m     = sbgColOff ? sbgMap + sbgColOff[ic] : sbgMap + (u16)ic;
        const s16  stepB = sbgColOff ? 2 : (s16)(sbgMapW << 1);
        const u16  imask = sbgWide ? SBG_RAW_INDEX_MASK : TILE_INDEX_MASK;
        const u16  fsh   = sbgWide ? SBG_RAW_FLIP_SHIFT : 0;
        const u16  base  = (u16)(TILE_ATTR(sbgPal, FALSE, FALSE, FALSE) + sbgVram);
        u8* const  tsB   = (u8*)tileSlot;
        u8* const  refB  = (u8*)slotRef;
        u16* d = buf;
        for (u16 r = rows; r; r--) {
            u16 e = *m;
            m = (const u16*)((const u8*)m + stepB);
            u16 tile = e & imask;
            u16 v    = 0;
            if (tile < SBG_MAX_TILES) {
                u16 s = *(u16*)(tsB + (s16)(tile << 1));
                if (s != SBG_NONE) (*(u16*)(refB + (s16)(s << 1)))++;
                else               s = slotAcquire(tile);
                if (s != SBG_NONE)
                    v = (u16)(((e >> fsh) & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                              | (base + s));
            }
            *d++ = v;
        }
    } else {
        for (u16 r = 0; r < rows; r++) {
            u16 e    = cellEntry((u16)ic, r);
            u16 tile = cellTile(e);
            u16 s    = (tile < SBG_MAX_TILES) ? slotAcquire(tile) : SBG_NONE;
            buf[r] = (s != SBG_NONE)
                   ? (u16)(cellFlip(e) | cellPrio(e) | TILE_ATTR(sbgPal, FALSE, FALSE, FALSE) | (sbgVram + s))
                   : 0;
        }
    }
    VDP_setTileMapDataRect(sbgPlane, buf, (u16)(col & 63), 0, 1, rows, 1, tm);
}

// (18/12, DEVLOG 467) Columna del cache ESTATICO (SbgRaw.rcols): sin conteo de referencias ni descarga. Cada tile tiene su slot
// fijo; se sube solo si el slot no lo tiene ya (slotTile). La columna del plano sale ya resuelta de rcols (+ la base).
// Los datos de rcols/upList pueden estar en la zona FAR: se leen con FAR_SAFE justo antes de copiarlos, y los tiles (que
// tileUpload tambien lee de FAR) se suben ANTES de leer rcols (cada FAR_SAFE puede cambiar el banco).
static void colLoadStatic(s16 col) {
    const u16 rows = (sbgMapH < 32) ? sbgMapH : 32;
    const s16 ic = imgCol(col);
    TransferMethod tm;
    u16* buf;
    if (upTm == DMA)               { buf = colBuf; tm = CPU; }
    else if (ringUsed < SBG_RING)  { buf = colRing[ringUsed++]; tm = DMA_QUEUE; }
    else                           { buf = colBuf; tm = DMA_QUEUE_COPY; }

    if (ic < 0) {
        for (u16 r = 0; r < rows; r++) buf[r] = 0;
    } else {
        u16 tl[33];
        const u16* lp = sbgUpList + sbgUpOff[ic];
        if ((u32)lp + 66 > 0x300000UL) lp = (const u16*) FAR_SAFE(lp, 66);
        u16 n = lp[0];
        if (n > 32) n = 32;
        for (u16 k = 0; k < n; k++) tl[k] = lp[1 + k];
        for (u16 k = 0; k < n; k++) {
            const u16 t = tl[k];
            const u16 s = sbgSlotOf[t];
            if (slotTile[s] != t) { slotTile[s] = t; tileUpload(t, s); }
        }
        const u16* rc = sbgRCols + sbgColOff[ic];
        if ((u32)rc + 64 > 0x300000UL) rc = (const u16*) FAR_SAFE(rc, 64);
        const u16 base = (u16)(TILE_ATTR(sbgPal, FALSE, FALSE, FALSE) + sbgVram);
        for (u16 r = 0; r < rows; r++) buf[r] = (u16)(rc[r] + base);
    }
    VDP_setTileMapDataRect(sbgPlane, buf, (u16)(col & 63), 0, 1, rows, 1, tm);
}

static void colUnload(s16 col) {
    s16 ic = imgCol(col);
    if (ic < 0) return;
    u16 rows = (sbgMapH < 32) ? sbgMapH : 32;
    if (sbgNRegs) {
        for (u16 r = 0; r < rows; r++) {
            u16 tile = cellTile(cellEntry((u16)ic, r));
            if (tile < SBG_MAX_TILES) slotRelease(tile);
        }
        return;
    }
    // (14/10) slotRelease en linea, con desplazamientos s16 (ver colLoad).
    const u16* m     = sbgColOff ? sbgMap + sbgColOff[ic] : sbgMap + (u16)ic;
    const s16  stepB = sbgColOff ? 2 : (s16)(sbgMapW << 1);
    const u16  imask = sbgWide ? SBG_RAW_INDEX_MASK : TILE_INDEX_MASK;
    u8* const  tsB   = (u8*)tileSlot;
    u8* const  refB  = (u8*)slotRef;
    for (u16 r = rows; r; r--) {
        u16 tile = *m & imask;
        m = (const u16*)((const u8*)m + stepB);
        if (tile >= SBG_MAX_TILES) continue;
        u16* ts = (u16*)(tsB + (s16)(tile << 1));
        u16  s  = *ts;
        if (s == SBG_NONE) continue;
        u16* rp = (u16*)(refB + (s16)(s << 1));
        if (*rp > 1) { (*rp)--; continue; }
        *rp = 0;
        *ts = SBG_NONE;
        freeStack[freeTop++] = s;
        used--;
    }
}

// (23/11) Entrada del mapa de la celda (col, row) SIN mirar las otras regiones (la variante 0 es el mapa principal).
// Las regiones no se pisan entre si (autos, puertas, camioneta estan en columnas distintas), asi que para una
// celda de la region 'g' alcanza con su propia variante o el mapa. Antes sbgSetVariant llamaba a cellEntry 4 veces
// por celda y cada llamada recorria todas las regiones: ~700 llamadas por paso de las puertas de la camioneta.
static inline u16 baseEntry(u16 col, u16 row) {
    if (sbgColOff) return sbgMap[sbgColOff[col] + row];
    return sbgMap[(u32)row * sbgMapW + col];
}

void sbgSetVariant(u16 reg, u16 v) {
    if (reg >= sbgNRegs || sbgRegVar[reg] == v || v > sbgRegs[reg].nVar) return;
    const SbgRegion* g = &sbgRegs[reg];
    s16 cA = (s16)g->c0, cB = (s16)(g->c0 + g->w - 1);
    if (cA < colLeft)  cA = colLeft;
    if (cB > colRight) cB = colRight;
    const u16 old = sbgRegVar[reg];
    // (18/11) Solo se tocan las celdas que CAMBIAN de una variante a la otra. Antes se soltaban y se
    // volvian a pedir TODAS (176 en las puertas de la camioneta TCRI): los tiles iguales (el interior
    // liso, el marco) se subian de nuevo a VRAM por CPU en cada cuadro de la apertura y el juego se
    // trababa en cada paso (la puerta "se veia muy lenta" y rara).
    // (18/11b) Orden: primero se PIDEN y dibujan las nuevas, y recien al final se sueltan las viejas.
    // Al reves (soltar y pedir) un tile nuevo podia caer en el slot de uno viejo que otra celda todavia
    // mostraba (la subida por CPU tarda mas de un cuadro): se veian tiles cambiados de lugar mientras
    // abrian las puertas. Asi el slot que se pisa siempre esta libre; el pico del cache es viejas+nuevas
    // (634 de 675 en el peor caso de la camioneta, medido con el generador).
    // (23/11) Las entradas vieja y nueva se leen directo de sus arreglos (ver baseEntry), sin cellEntry.
    sbgRegVar[reg] = v;
    const u16  w  = g->w;
    const u32  vs = (u32)w * g->h;
    const u16* pn = v   ? g->var + (u32)(v - 1)   * vs : NULL;
    const u16* po = old ? g->var + (u32)(old - 1) * vs : NULL;
    for (s16 c = cA; c <= cB; c++)
        for (u16 r = g->r0; r < g->r0 + g->h; r++) {
            const u16 i  = (u16)((r - g->r0) * w + (c - g->c0));
            const u16 eo = po ? po[i] : baseEntry((u16)c, r);
            const u16 e  = pn ? pn[i] : baseEntry((u16)c, r);
            if (eo == e) continue;
            u16 tile = cellTile(e);
            u16 s    = (tile < SBG_MAX_TILES) ? slotAcquire(tile) : SBG_NONE;
            u16 val  = 0;
            if (s != SBG_NONE)
                val = (u16)(cellFlip(e) | cellPrio(e) | TILE_ATTR(sbgPal, FALSE, FALSE, FALSE) | (sbgVram + s));
            VDP_setTileMapXY(sbgPlane, val, (u16)(c & 63), r);
        }
    // Las viejas ya no se ven en ninguna celda cambiada: se sueltan.
    for (s16 c = cA; c <= cB; c++)
        for (u16 r = g->r0; r < g->r0 + g->h; r++) {
            const u16 i  = (u16)((r - g->r0) * w + (c - g->c0));
            const u16 eo = po ? po[i] : baseEntry((u16)c, r);
            const u16 e  = pn ? pn[i] : baseEntry((u16)c, r);
            if (eo == e) continue;
            u16 tile = cellTile(eo);
            if (tile < SBG_MAX_TILES) slotRelease(tile);
        }
}

static void sbgStart(VDPPlane plane, u16 pal, u16 vramBase, u16 slots, s16 camX);

void sbgInit(const Image* img, VDPPlane plane, u16 pal, u16 vramBase,
             u16 slots, s16 camX) {
    sbgTiles = img->tileset->tiles;
    sbgWide  = FALSE;
    sbgColOff = NULL;
    sbgStatic = FALSE;
    sbgMap   = img->tilemap->tilemap;
    sbgMapW  = img->tilemap->w;
    sbgMapH  = img->tilemap->h;
    sbgStart(plane, pal, vramBase, slots, camX);
}

void sbgInitRaw(const SbgRaw* raw, VDPPlane plane, u16 pal, u16 vramBase,
                u16 slots, s16 camX) {
    sbgTiles = raw->tiles;
    sbgWide  = TRUE;
    sbgColOff = raw->colOff;
    sbgStatic = (raw->rcols != NULL);
    sbgRCols  = raw->rcols;
    sbgUpList = raw->upList;
    sbgUpOff  = raw->upOff;
    sbgSlotOf = raw->slotOf;
    sbgMap   = raw->map;
    sbgMapW  = raw->w;
    sbgMapH  = raw->h;
    sbgStart(plane, pal, vramBase, slots, camX);
}

static void sbgStart(VDPPlane plane, u16 pal, u16 vramBase, u16 slots, s16 camX) {
    sbgPlane = plane;
    sbgPal   = pal;
    sbgVram  = vramBase;
    sbgSlots = (slots > SBG_MAX_SLOTS) ? SBG_MAX_SLOTS : slots;

    slotsReset();
    if (sbgStatic) {                                // (18/12) slot 0 = tile vacio; ningun otro tiene un tile todavia
        for (u16 s = 0; s < sbgSlots; s++) slotTile[s] = SBG_NONE;
        VDP_fillTileData(0, sbgVram, 1, TRUE);
    }

    upTm     = DMA;
    colLeft  = (s16)(camX >> 3);
    colRight = (s16)(colLeft + SBG_WIN_COLS - 1);
    for (s16 c = colLeft; c <= colRight; c++) { if (sbgStatic) colLoadStatic(c); else colLoad(c); }
    // (14/10) En el juego los tiles nuevos van directo por CPU (tileCpu) y
    // la columna del plano por la cola de DMA (colLoad).
    upTm     = CPU;
}

void sbgUpdate(s16 camX) {
    sbgLastCamX = camX;
    ringUsed = 0;                     // la cola se vacio en el vblank
    // (12/10) Con la imagen repetida el scroll es u16 (da la vuelta a los
    // 65536 px = 8192 columnas, multiplo de las 64 del plano).
    s16 wantL = sbgWrapOn ? (s16)((u16)camX >> 3) : (s16)(camX >> 3);
    s16 wantR = (s16)(wantL + SBG_WIN_COLS - 1);
    // (19/10) Feedback: "strange scrolling issue on left side of the screen
    // during the skating part". Los tiles nuevos se escriben YA (por CPU, ver
    // slotAcquire) pero el scroll y el plano recien en el vblank: a 7 px/f casi
    // cada cuadro sale una columna por la izquierda, sus slots se reusaban al
    // toque y, el resto de ese cuadro (todavia con el scroll viejo), los
    // primeros px de la izquierda mostraban tiles pisados (una raya de cielo).
    // Con la imagen repetida (patinetas) se deja UNA columna mas a la
    // izquierda: lo que sigue en pantalla no se suelta hasta el cuadro
    // siguiente. Peor caso del cache: 415 -> 417 (bgSlots 448).
    if (sbgWrapOn) {
        wantL--;
        // (09/11) La vuelta del scroll u16 (ver sbgWrapOff): se corre lo dibujado, no se recarga.
        s16 d = 0;
        if (wantL < (s16)(colLeft - 4096))      d = -8192;   // para adelante (lo normal)
        else if (wantL > (s16)(colLeft + 4096)) d =  8192;
        if (d) {
            u16 w = sbgWrapW ? sbgWrapW : sbgMapW;
            u16 m = (u16)(8192 % w);
            // la columna c vieja pasa a ser c + d: la imagen tiene que dar la misma
            sbgWrapOff = (u16)((d < 0) ? (sbgWrapOff + m) % w : (sbgWrapOff + w - m) % w);
            colLeft  = (s16)(colLeft + d);
            colRight = (s16)(colRight + d);
            if (sbgCurveOn) sbgCurveFrom = (s16)(sbgCurveFrom + d);
        }
    }
    if (sbgStatic) {
        // (18/12) cache estatico: lo que sale no se suelta (nadie cuenta referencias), solo se traen las columnas nuevas.
        while (colLeft < wantL)  colLeft++;
        while (colRight > wantR) colRight--;
        while (colRight < wantR) colLoadStatic(++colRight);
        while (colLeft > wantL)  colLoadStatic(--colLeft);
        return;
    }
    // Primero soltar lo que salio (asi el pico nunca pasa de SBG_WIN_COLS
    // columnas), despues traer lo que entro.
    while (colLeft < wantL)  colUnload(colLeft++);
    while (colRight > wantR) colUnload(colRight--);
    while (colRight < wantR) colLoad(++colRight);
    while (colLeft > wantL)  colLoad(--colLeft);
}

u16 sbgUsed(void) { return used; }

// (02/12) Reescribe en VRAM el tile de la celda (col, row) de la imagen con 'data' (8 u32, 4 bpp), SOLO si ese tile
// esta dibujado ahora. Es para animar un fondo cambiando el contenido de unos pocos tiles (la cinta de la fabrica,
// level7_1.c): cada tile del tileset ocupa un unico slot sin importar cuantas celdas lo usen. El slot se vuelve a
// buscar en cada llamada (el cache puede haberlo movido). Si la columna sale y vuelve, el cache lo sube con el arte
// original: la siguiente llamada lo pisa de nuevo. 'data' se copia a RAM primero (puede estar en FAR).
bool sbgPokeCell(u16 col, u16 row, const u32* data) {
    if (sbgWide || col >= sbgMapW || row >= sbgMapH) return FALSE;
    u16 tile = cellTile(cellEntry(col, row));
    if (tile >= SBG_MAX_TILES) return FALSE;
    u16 s = tileSlot[tile];
    if (s == SBG_NONE) return FALSE;
    u32 buf[8];
    const u32* src = data;
    if ((u32)src + 32 > 0x300000UL) src = (const u32*) FAR_SAFE(src, 32);
    for (u16 i = 0; i < 8; i++) buf[i] = src[i];
    vu32* const dp = (vu32*)VDP_DATA_PORT;
    VDP_setAutoInc(2);
    *(vu32*)VDP_CTRL_PORT = VDP_WRITE_VRAM_ADDR((u32)(sbgVram + s) << 5);
    *dp = buf[0]; *dp = buf[1]; *dp = buf[2]; *dp = buf[3];
    *dp = buf[4]; *dp = buf[5]; *dp = buf[6]; *dp = buf[7];
    return TRUE;
}

// ---------------------------------------------------------------------------
// 2D (27/09, Technodrome): ventana de SBG_WIN_COLS x SBG_WIN_ROWS celdas que
// sigue a la camara en X e Y. El plano es el circular de 64x32: la celda de
// mundo (c, r) va en (c & 63, r & 31). Una columna nueva trae las filas de la
// ventana y una fila nueva las columnas; se sueltan igual. El indice 0 del
// mapa es el VACIO: no ocupa slot y se dibuja con el tile 0 (transparente).
// ---------------------------------------------------------------------------
static s16 rowTop, rowBot;            // ventana de filas de MUNDO dibujadas

// (10/10) Reescrito para el viaje en ascensor, que trae una columna Y una
// fila cada dos cuadros (~140 celdas entre las que entran y las que salen).
// Antes cada celda calculaba su direccion en el mapa con una multiplicacion
// de 32 bits (en el 68000 es una llamada a __mulsi3) y escribia el plano con
// su propio VDP_setTileMapXY: la actualizacion se comia mas de un cuadro
// entero y el juego bajaba a la mitad de velocidad. Ahora se calcula UNA
// direccion por tira y se avanza con el puntero; el plano va en bloque por
// la cola de DMA.
static inline u16 attrOf(u16 e) {
    u16 tile = (u16)(e & SBG_RAW_INDEX_MASK);
    if (tile == 0 || tile >= SBG_MAX_TILES) return 0;
    u16 s = slotAcquire(tile);
    if (s == SBG_NONE) return 0;
    return (u16)(((e >> SBG_RAW_FLIP_SHIFT) & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                 | TILE_ATTR(sbgPal, FALSE, FALSE, FALSE) | (sbgVram + s));
}

static inline void dropOf(u16 e) {
    u16 tile = (u16)(e & SBG_RAW_INDEX_MASK);
    if (tile == 0 || tile >= SBG_MAX_TILES) return;
    slotRelease(tile);
}

// Rango de filas de la ventana que caen dentro del mapa.
static inline bool rowsIn(s16* r0, s16* r1) {
    *r0 = (rowTop < 0) ? 0 : rowTop;
    *r1 = (rowBot >= (s16)sbgMapH) ? (s16)(sbgMapH - 1) : rowBot;
    return *r0 <= *r1;
}
static inline bool colsIn(s16* c0, s16* c1) {
    *c0 = (colLeft < 0) ? 0 : colLeft;
    *c1 = (colRight >= (s16)sbgMapW) ? (s16)(sbgMapW - 1) : colRight;
    return *c0 <= *c1;
}

static u16 lineBuf[64];

// (18/10) Mapa 2D por bloques de 8x8 (ver SbgBlk2D). Una celda se busca con
// una tabla de offsets por fila de bloques (sin multiplicar); dentro de un
// bloque las tiras avanzan con el puntero (+8 por fila, +1 por columna).
static const u16* sbgBlk;
static const u8*  sbgBIdx;
static u16        sbgBRowOff[64];

static inline const u16* blkCell(u16 col, u16 row) {
    u16 b = sbgBIdx[sbgBRowOff[row >> 3] + (col >> 3)];
    return sbgBlk + (u16)(b << 6) + (u16)((row & 7) << 3) + (col & 7);
}

static void colLoad2(s16 col) {
    u16 n = 0;
    s16 r0 = 0, r1 = -1;
    bool inX = (col >= 0 && col < (s16)sbgMapW);
    const u16* m = NULL;
    if (inX && rowsIn(&r0, &r1)) m = blkCell((u16)col, (u16)r0);
    for (s16 r = rowTop; r <= rowBot; r++) {
        u16 v = 0;
        if (m && r >= r0 && r <= r1) {
            v = attrOf(*m);
            if ((r & 7) != 7) m += 8;
            else if (r < r1) m = blkCell((u16)col, (u16)(r + 1));
        }
        lineBuf[n++] = v;
    }
    u16 y0 = (u16)(rowTop & 31);
    u16 h1 = (u16)((n < 32 - y0) ? n : 32 - y0);
    VDP_setTileMapDataRect(sbgPlane, lineBuf, (u16)(col & 63), y0, 1, h1, 1, DMA_QUEUE_COPY);
    if (h1 < n)
        VDP_setTileMapDataRect(sbgPlane, lineBuf + h1, (u16)(col & 63), 0, 1,
                               (u16)(n - h1), 1, DMA_QUEUE_COPY);
}

static void colUnload2(s16 col) {
    s16 r0, r1;
    if (col < 0 || col >= (s16)sbgMapW || !rowsIn(&r0, &r1)) return;
    const u16* m = blkCell((u16)col, (u16)r0);
    for (s16 r = r0; r <= r1; r++) {
        dropOf(*m);
        if ((r & 7) != 7) m += 8;
        else if (r < r1) m = blkCell((u16)col, (u16)(r + 1));
    }
}

static void rowLoad2(s16 row) {
    u16 n = 0;
    s16 c0 = 0, c1 = -1;
    bool inY = (row >= 0 && row < (s16)sbgMapH);
    const u16* m = NULL;
    if (inY && colsIn(&c0, &c1)) m = blkCell((u16)c0, (u16)row);
    for (s16 c = colLeft; c <= colRight; c++) {
        u16 v = 0;
        if (m && c >= c0 && c <= c1) {
            v = attrOf(*m);
            if ((c & 7) != 7) m++;
            else if (c < c1) m = blkCell((u16)(c + 1), (u16)row);
        }
        lineBuf[n++] = v;
    }
    u16 x0 = (u16)(colLeft & 63);
    u16 w1 = (u16)((n < 64 - x0) ? n : 64 - x0);
    VDP_setTileMapDataRow(sbgPlane, lineBuf, (u16)(row & 31), x0, w1, DMA_QUEUE_COPY);
    if (w1 < n)
        VDP_setTileMapDataRow(sbgPlane, lineBuf + w1, (u16)(row & 31), 0,
                              (u16)(n - w1), DMA_QUEUE_COPY);
}

static void rowUnload2(s16 row) {
    s16 c0, c1;
    if (row < 0 || row >= (s16)sbgMapH || !colsIn(&c0, &c1)) return;
    const u16* m = blkCell((u16)c0, (u16)row);
    for (s16 c = c0; c <= c1; c++) {
        dropOf(*m);
        if ((c & 7) != 7) m++;
        else if (c < c1) m = blkCell((u16)(c + 1), (u16)row);
    }
}

void sbgInitRaw2D(const SbgBlk2D* map, VDPPlane plane, u16 pal, u16 vramBase,
                  u16 slots, s16 camX, s16 camY) {
    sbgTiles = map->tiles;
    sbgWide  = TRUE;
    sbgColOff = NULL;
    sbgStatic = FALSE;
    sbgMap   = NULL;
    sbgMapW  = map->w;
    sbgMapH  = map->h;
    sbgBlk   = map->blocks;
    sbgBIdx  = map->bidx;
    {
        u16 bw = (u16)(map->w >> 3), off = 0;
        for (u16 i = 0; i < 64; i++) { sbgBRowOff[i] = off; off = (u16)(off + bw); }
    }
    sbgPlane = plane;
    sbgPal   = pal;
    sbgVram  = vramBase;
    sbgSlots = (slots > SBG_MAX_SLOTS) ? SBG_MAX_SLOTS : slots;

    slotsReset();

    upTm     = DMA;
    colLeft  = (s16)(camX >> 3);
    colRight = (s16)(colLeft + SBG_WIN_COLS - 1);
    rowTop   = (s16)(camY >> 3);
    rowBot   = (s16)(rowTop + SBG_WIN_ROWS - 1);
    for (s16 c = colLeft; c <= colRight; c++) colLoad2(c);
    DMA_flushQueue();         // (10/10) colLoad2 encola: en el init se manda ya
    upTm     = DMA_QUEUE;     // (10/10) ver slotAcquire
}

void sbgUpdate2D(s16 camX, s16 camY) {
    s16 wantL = (s16)(camX >> 3);
    s16 wantR = (s16)(wantL + SBG_WIN_COLS - 1);
    s16 wantT = (s16)(camY >> 3);
    s16 wantB = (s16)(wantT + SBG_WIN_ROWS - 1);
    // Primero soltar lo que salio, despues traer lo que entro (el pico nunca
    // pasa de la ventana). Las columnas usan las filas actuales y viceversa.
    while (colLeft < wantL)  colUnload2(colLeft++);
    while (colRight > wantR) colUnload2(colRight--);
    while (rowTop < wantT)   rowUnload2(rowTop++);
    while (rowBot > wantB)   rowUnload2(rowBot--);
    while (colRight < wantR) colLoad2(++colRight);
    while (colLeft > wantL)  colLoad2(--colLeft);
    while (rowBot < wantB)   rowLoad2(++rowBot);
    while (rowTop > wantT)   rowLoad2(--rowTop);
}

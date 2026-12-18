#ifndef _STAGE_BG_H_
#define _STAGE_BG_H_

#include <genesis.h>

// ===========================================================================
// STAGE_BG — fondo de scroll HORIZONTAL con cache de tiles (26/09)
// ===========================================================================
// Para los niveles cuyo fondo tiene mas tiles unicos que los que entran en
// VRAM (el sewer: 2037 unicos contra ~700 libres). La idea es la del "slot
// cache" del proyecto del companero, reescrita para nuestro motor:
//
//   - El IMAGE de rescomp (NONE: sin comprimir, deduplicado con flips) queda
//     en ROM. En VRAM hay un bloque de 'slots' tiles.
//   - Se mantienen dibujadas SOLO las columnas visibles (41 + 1 de margen).
//     Cuando una columna entra, sus tiles se buscan en el cache: si ya estan
//     (otra columna los usa) se reusa el slot; si no, se sube el tile a un
//     slot libre. Cuando una columna sale, se le resta una referencia a cada
//     tile y los que quedan en cero vuelven a la lista de libres.
//   - El plano es el circular de 64 columnas: la columna de mundo c va en la
//     columna del plano (c & 63).
//
// El peor caso de tiles unicos en 42 columnas lo mide el generador del nivel
// (en el sewer, 689): 'slots' tiene que ser al menos eso. Si igual faltara
// lugar, la celda se dibuja con el tile 0 (negro) en vez de colgarse.
//
// Una sola instancia a la vez (estado de modulo).
// ===========================================================================

#define SBG_WIN_COLS  42      // columnas dibujadas: 40 visibles + scroll fino + 1
#define SBG_WIN_ROWS  29      // (2D) filas dibujadas: 28 visibles + scroll fino

// FORMATO ANCHO (26/09, freeway): el tilemap de un IMAGE de rescomp guarda el
// indice en 11 bits, asi que un fondo con MAS de 2048 tiles unicos no se puede
// describir con IMAGE (la ruta de la freeway tiene 2369). Para esos, el
// generador del nivel arma sus propios BIN: los tiles (4bpp, como SGDK) y un
// mapa u16 con el indice en los bits 0-11 y los flips corridos 2 bits a la
// izquierda de donde los pone SGDK (H en el bit 13, V en el 14).
// (21/10, nieve) El indice pasa a 13 bits (bit 12 incluido, que estaba libre:
// ningun mapa existente lo usa): hasta 8192 tiles en ROM. El tope real lo
// pone SBG_MAX_TILES en stage_bg.c (RAM de la tabla tile -> slot).
#define SBG_RAW_INDEX_MASK  0x1FFF
#define SBG_RAW_FLIP_SHIFT  2
typedef struct {
    const u32* tiles;
    const u16* map;
    u16        w, h;          // en tiles
    const Palette* pal;       // 16 colores
    // (18/10) Opcional: DICCIONARIO DE COLUMNAS (tools/stage_raw.py build_cols).
    // Si no es NULL, 'map' son las columnas unicas (h celdas seguidas cada
    // una) y colOff[c] el desplazamiento (en u16) de la columna c de la imagen.
    const u16* colOff;
    // (18/12, DEVLOG 467) Opcional: CACHE ESTATICO (tools/stage_raw.py build_cols_static; lo usan las patinetas). Si rcols no es
    // NULL cada tile tiene un slot FIJO de VRAM (dos tiles que alguna vez estan en pantalla a la vez no comparten slot): no hay
    // conteo de referencias ni se sueltan columnas; colLoad copia la columna ya RESUELTA y sube solo los tiles que no estan en su
    // slot. 'slots' de sbgInitRaw tiene que ser >= la cantidad de slots del generador (el slot 0 es un tile vacio).
    //   rcols[colOff[c] + fila] = flips (bits 11/12 de un atributo) + slot, para la columna c de la imagen
    //   upList[upOff[c]] = n, y los n tiles distintos (no vacios) de la columna;  slotOf[tile] = su slot
    const u16* rcols;
    const u16* upList;
    const u16* upOff;
    const u16* slotOf;
} SbgRaw;

// img: IMAGE de rescomp (NONE). plane/pal: donde y con que paleta se dibuja.
// vramBase/slots: bloque de VRAM del cache. camX: camara inicial (dibuja YA
// la ventana, con DMA inmediato: llamar con la pantalla en negro).
void sbgInit(const Image* img, VDPPlane plane, u16 pal, u16 vramBase,
             u16 slots, s16 camX);

// Lo mismo con un fondo en formato ancho.
void sbgInitRaw(const SbgRaw* raw, VDPPlane plane, u16 pal, u16 vramBase,
                u16 slots, s16 camX);

// (27/09) Variante 2D (Technodrome): la ventana sigue a la camara en X e Y
// sobre un plano circular de 64x32. Mapa en formato ancho; el indice 0 es el
// vacio (tile 0, transparente, no ocupa cache). Una instancia por vez: no se
// mezcla con sbgInit/sbgInitRaw.
// (18/10) El mapa va POR BLOQUES de 8x8 celdas (SbgBlk2D): el plano entero
// del Technodrome (411 KB) pasaba la ROM de los 4 MB que ve la consola.
typedef struct {
    const u32* tiles;
    const u16* blocks;        // bloques unicos, 64 celdas (formato ancho) cada uno
    const u8*  bidx;          // bloque de cada (fila, columna) de bloques
    u16        w, h;          // en celdas (multiplos de 8; h <= 512)
    const Palette* pal;
} SbgBlk2D;
void sbgInitRaw2D(const SbgBlk2D* map, VDPPlane plane, u16 pal, u16 vramBase,
                  u16 slots, s16 camX, s16 camY);
void sbgUpdate2D(s16 camX, s16 camY);

// Trae las columnas que entraron y suelta las que salieron. Una vez por
// frame, ANTES de fijar el scroll. Tambien funciona hacia atras.
void sbgUpdate(s16 camX);

// Cuantos slots estan ocupados ahora mismo (debug / calibracion).
u16  sbgUsed(void);
// (02/12) Reescribe el tile de la celda (col, row) de la imagen (8 u32, 4 bpp) si esta dibujado: para animar un
// fondo cambiando el contenido de unos pocos tiles. Solo con sbgInit (no el formato ancho). TRUE = se escribio.
bool sbgPokeCell(u16 col, u16 row, const u32* data);
// (12/10) TRUE: la imagen se repite en X (columna de mundo % ancho). Para la
// Scene 6, donde el fondo corre solo (ver StageLevel.autoScrollQ). Llamar
// antes de sbgInit*; el nivel lo vuelve a FALSE al salir.
void sbgSetWrap(bool on);
// (09/11) Imagen repetida: solo sus primeras 'cols' columnas se repiten (0 = todas); las demas son un
// tramo final que sbgCurveArm empalma: desde la proxima columna de mundo cuya columna de la imagen
// cumpla (col % cols) % period == phase, se dibuja ese tramo (la curva del skate). TRUE si quedo armado.
void sbgSetWrapCols(u16 cols);
bool sbgCurveArm(u16 phase, u16 period);
// (09/11) x en pantalla (px) de la primera columna del tramo final; FALSE si todavia no se empalmo.
bool sbgCurveScreenX(s16* x);

// (01/10, garage) REGIONES VARIABLES: rectangulos de celdas del fondo (solo
// el modo 1D: sbgInit/sbgInitRaw) con versiones alternas. La variante 0 es la
// del mapa principal; las 1..nVar estan en 'var', una tras otra, cada una de
// w x h celdas en el MISMO formato y con el MISMO tileset que el mapa. Sirve
// para cambiar un pedazo del fondo en pleno nivel sin sprites: el auto
// estacionado que arranca, la persiana del ascensor que sube. Al cambiar de
// variante se sueltan los tiles de la vieja y se piden los de la nueva solo en
// las columnas dibujadas; las demas se resuelven al entrar.
#define SBG_MAX_REGIONS 4
typedef struct {
    u16        c0, r0, w, h;  // en celdas
    u16        nVar;          // variantes alternas (sin contar la 0)
    const u16* var;           // nVar * w * h celdas
} SbgRegion;
// Llamar ANTES de sbgInit/sbgInitRaw (todas arrancan en la variante 0).
void sbgSetRegions(const SbgRegion* regs, u16 n);
void sbgSetVariant(u16 reg, u16 v);

#endif

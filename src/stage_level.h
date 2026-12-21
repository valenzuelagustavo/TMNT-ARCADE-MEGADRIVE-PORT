#ifndef _STAGE_LEVEL_H_
#define _STAGE_LEVEL_H_

#include <genesis.h>
#include "scenes.h"
#include "player.h"
#include "stage_bg.h"
#include "enemy.h"   // Enemy (stageEnemies)

// ===========================================================================
// STAGE_LEVEL — nivel generico de scroll horizontal (26/09)
// ===========================================================================
// Salio de la Scene 3 (sewer) cuando llego la Scene 4 (garage): todo lo que
// no depende del escenario vive aca y cada nivel es una tabla de datos mas
// los ganchos de su jefe.
//
//   - Fondo con cache de tiles por columna (stage_bg.c) en BG_B, PAL0; el
//     color de fondo del VDP es PAL0[0] (los rips usan el indice 0 como
//     color de verdad).
//   - Primer plano opcional en BG_A con prioridad alta (las tortugas pasan
//     por detras), sin las filas del HUD. BG_A y BG_B scrollean por fila de
//     tile: filas 0-3 fijas (HUD), el resto con la camara.
//   - Franja caminable: tope por columna de 8 px (tabla del nivel) y un piso.
//   - (28/09, sewer) ESCALON opcional: una banda de profundidad que parte la
//     franja en dos pisos (la vereda y el canal). Caminando no se cruza: de
//     arriba hacia abajo uno se deja caer, y de abajo hacia arriba hay que
//     SALTAR (como la cornisa del 2-1). Los soldiers lo cruzan con un
//     saltito. Ver ledgeTop/ledgeBot.
//   - Tortugas 1..4, HUD, P2 que se suma, continues, pausa, especial.
//   - Oleadas de foot soldiers con camara bloqueada hasta limpiarlas.
//   - (26/09, freeway) Variante con CAPA LEJANA: si el nivel trae 'far', el
//     fondo streameado va en BG_A (baja prioridad, indice 0 transparente) y
//     la capa lejana en BG_B con parallax y PAL3; el HUD y el texto pasan a
//     BG_B (filas 0-3 fijas, prioridad alta). No admite primer plano.
//   - Al final, el jefe: el nivel lo arranca con bossStart cuando las
//     oleadas estan limpias y la camara llego al fondo, y lo actualiza con
//     bossUpdate hasta que devuelve TRUE (derrotado y ya fuera de escena).
// ===========================================================================

// (12/10) Hasta 8 por oleada (las del sewer del arcade traen hasta 6). Igual
// nunca hay mas vivos que STAGE_MAX_ALIVE_*: el resto espera su turno.
#define STAGE_WAVE_MAX 8
// side: -1 entra por la izquierda, +1 por la derecha, STAGE_IN_WATER sale del
// AGUA (sewer) en la X de mundo x[] con un salpicon. STAGE_FROM_BACK (12/10)
// aparece en el FONDO del piso (walkYMin) en la X de mundo x[]: los que en el
// arcade bajan de la caja del camion o del hueco del auto (garage).
#define STAGE_IN_WATER  2
#define STAGE_FROM_BACK 3
// (12/10) Para los actores de un nivel que sueltan soldiers (stageSpawnEnemyAt):
// STAGE_JUMP_IN salta (el morado) o baja caminando (los demas) en (x, y) --
// los que saltan del auto de la autopista --; STAGE_IN_PLACE aparece ahi
// caminando (el que ya tiro el misil pasa a ser un morado comun).
#define STAGE_JUMP_IN   4
// (22/11d) el salto desde el auto: altura del techo, avance hacia el centro (Q8) e impulso hacia arriba (Q8)
#define STAGE_CAR_JUMP_Z      40
#define STAGE_CAR_JUMP_VX_Q  320
#define STAGE_CAR_JUMP_V0_Q  640
#define STAGE_IN_PLACE  5
// (31/10) STAGE_FROM_TRUCK (solo por stageSpawnEnemyAt): el soldier baja de la
// caja de una camioneta con las puertas abiertas (garage). (x, y) = centro del
// cuerpo y lane del piso donde llega; aparece STAGE_TRUCK_DROP_Z px mas arriba
// (parado en la caja) y baja caminando 1 px por frame hasta el piso.
#define STAGE_FROM_TRUCK    6
// (18/11) STAGE_FROM_TRUCK_JUMP: como el anterior pero SALTA de la caja (initEnemyVanJumpSpawn): nace escondido
// y agachado hasta que el nivel llama a enemyVanGo(); stageSpawnTruckJumper() le pasa su velocidad en X.
#define STAGE_FROM_TRUCK_JUMP 7
// (18/11b) STAGE_FROM_BACK_DOWN: como STAGE_FROM_BACK (X de mundo x[], fondo del piso) pero SIN caminar de costado:
// baja derecho por Y, de a uno (spawnGate), hasta STAGE_BACKDOWN_LANE_PCT % del piso y ahi pelea. Varios con
// x[] separadas forman una "pared" delante del jugador.
#define STAGE_FROM_BACK_DOWN 8
#define STAGE_BACKDOWN_LANE_PCT 62
// (02/12) STAGE_PIPE_L / STAGE_PIPE_R (sewer): el morado entra COLGADO de las tuberias del primer plano
// (anim TUBE_HANG): STAGE_PIPE_L nace pasado el borde izquierdo y avanza a la derecha, STAGE_PIPE_R al reves;
// al llegar a x[] (X de mundo del centro; 0 = a 1/3 de la pantalla del lado de donde vino) se suelta y cae a
// un carril al azar del piso (initEnemyPipeHangSpawn). Los demas tipos entran caminando desde ese borde.
#define STAGE_PIPE_L 9
#define STAGE_PIPE_R 10
#define STAGE_PIPE_LANE_MIN 114
#define STAGE_PIPE_LANE_SPAN 25
#define STAGE_PIPE_Z_OFF    96      // altura al colgar = y - 96 (las manos quedan a la altura de la tuberia)
#define STAGE_TRUCK_DROP_Z  28
// (12/10) type >= STAGE_SPECIAL en una oleada no es un soldier: es un ACTOR del
// nivel (auto, motos, el del misil...). Lo arranca L->specialSpawn (FALSE =
// todavia no, se reintenta el frame siguiente) y L->specialAlive dice cuantos
// siguen en juego (cuentan como vivos: la camara no se suelta).
#define STAGE_SPECIAL   0x80
typedef struct {
    s16 trigX;                  // pies del lider (mundo) que la disparan
    s16 lockX;                  // camara clavada aca mientras dure
    u8  n;
    u8  type[STAGE_WAVE_MAX];   // ENEMY_TYPE_*
    s8  side[STAGE_WAVE_MAX];   // -1 izquierda, +1 derecha, STAGE_IN_WATER, STAGE_FROM_BACK
    s16 x[STAGE_WAVE_MAX];      // X de mundo de las que salen del agua / del fondo
} StageWave;

// (22/10) BANDAS DE PARALLAX en BG_B. Cada banda es una franja de filas de
// tile del plano que se mueve a num/den de la camara, con su propio mapa (w
// celdas de ancho, rows de alto; u16 por celda como stage_raw: indice en los
// bits 0-12, flips en 13/14; indice 0 = vacio). Las columnas se dibujan a
// medida que entran, cada banda con su X. Conviene que cada banda se repita en
// X con un periodo multiplo de 8.
// (22/10) slots == 0: los tiles de todas las bandas van ENTEROS en VRAM.
// slots > 0: pasan por un CACHE de 'slots' tiles (como el de stage_bg): un
// tile se sube cuando entra la primera columna que lo usa y se suelta cuando
// sale la ultima. 'slots' tiene que cubrir el peor caso en pantalla (lo mide
// el generador del nivel); si faltara, la celda sale vacia.
#define STAGE_MAX_BANDS 4
typedef struct {
    u16        row0, rows;    // filas de tile del plano
    u16        w;             // ancho del mapa (celdas); se repite si hace falta
    u16        num, den;      // velocidad: num/den de la camara
    const u16* map;
} StageBand;
typedef struct {
    const u32*       tiles;
    u16              nTiles;
    u16              n;
    const StageBand* band;
    u16              slots;   // (22/10) 0 = enteras; > 0 = cache de ese tamano
} StageBands;

typedef struct {
    // --- Escenario ---
    const Image*  bg;           // IMAGE NONE (se streamea), o NULL si va bgRaw
    const SbgRaw* bgRaw;        // fondo en formato ancho (> 2048 tiles), o NULL
    const Image*  fg;           // IMAGE NONE, o NULL
    // (28/09) El primer plano en BG_A NO se dibuja en las filas 0-3 (son del
    // HUD y no scrollean). Lo que caiga ahi va como SPRITES de 8x32: un
    // frame de fgTop por columna de tile, en la X de mundo fgTopX[i]. NULL/0
    // = nada. Van delante de los personajes y detras de los marcos del HUD.
    const SpriteDefinition* fgTop;
    const s16*    fgTopX;
    u16           fgTopN;
    // (29/09) fgTopF != NULL: fgTop trae un frame por columna DISTINTA y
    // fgTopF[i] dice cual usa la columna i. Los tiles de cada frame se cargan
    // UNA vez (fgTopFrames frames, VRAM de planos) y los sprites los comparten.
    const u8*     fgTopF;
    u16           fgTopFrames;
    // (18/10) OVERLAY en BG_A (prioridad BAJA: detras de los sprites, delante
    // del fondo): un rectangulo de ovW x ovH tiles con la esquina en la
    // columna de tile de mundo ovCol, fila ovRow (>= las del HUD). Se dibuja
    // con el streaming de columnas del primer plano (tambien en modo liviano)
    // con PAL1 (la de las tortugas) y tiles propios en VRAM de planos
    // (ovW*ovH). El nivel carga el frame que quiera con stageOverlayFrame.
    // Para dibujos quietos/animados en la pared que como sprite se comeria el
    // limite de pixeles por linea (Splinter atado en la fabrica). ovW 0 = nada.
    s16           ovCol;
    u16           ovRow, ovW, ovH;
    // (23/11) Linea de paleta del overlay al empezar (PAL1..PAL3); 0 = PAL1 (la de las tortugas, como siempre). Se puede
    // cambiar en vivo con stageOverlaySetPal. La fabrica arranca en PAL3 (la del foot blanco, que es la de Splinter).
    u16           ovPal;
    // (18/10) TILES EXTRA reservados para el nivel (fuera del pool de
    // sprites, despues del overlay): sprites con tiles compartidos cargados a
    // mano (las columnas con laser de la fabrica). Base: stageExtraVram().
    u16           extraTiles;
    // (29/09) CAMARA VERTICAL. camYMin < 0: el fondo (y el primer plano) tiene
    // -camYMin px mas ARRIBA de la y = 0 del mundo (fila 0 de la imagen =
    // y camYMin) y la camara sube hasta ahi siguiendo a las tortugas. Alto de
    // la imagen: 224 - camYMin (maximo 256 = el plano de 32 filas). El HUD pasa
    // al plano WINDOW (filas 0-3), asi BG_A puede scrollear en vertical entero.
    // 0 = sin camara vertical (como siempre).
    s16           camYMin;
    // (01/10) camYMax > 0: el fondo tiene camYMax px mas ABAJO de lo que entra
    // en pantalla y la camara baja hasta ahi siguiendo a la tortuga mas baja
    // (fila 0 de la imagen = y 0, como siempre). Alto: 224 + camYMax. Tambien
    // manda el HUD a WINDOW. 0 = nada.
    s16           camYMax;
    // (02/12) OLEAJE del agua (sewer): scroll horizontal por fila de tile de BG_B desde la fila de la imagen waveBgY
    // hacia abajo, con corrimientos de +-waveAmp px (1..2) que van y vienen, de sentidos alternados fila por medio.
    // waveAmp 0 = sin oleaje (todos los demas niveles). Con el fondo normal o con bandas de parallax (no con far).
    // (07/12) waveRows: cuantas filas de tile de agua (0 = hasta el final de la pantalla). El 3-1 (nieve) lo usa para
    // mover solo la banda del rio (6 filas) y no el resto de BG_B.
    s16           waveBgY;
    u8            waveAmp;
    u8            waveRows;
    // (01/10) Regiones del fondo con variantes (ver SbgRegion en stage_bg.h).
    const SbgRegion* bgRegions;
    u16           nBgRegions;
    const Image*  far;          // capa lejana (entera en VRAM, PAL3), o NULL
    // (12/10) farPal0: la capa lejana va con PAL0 (su imagen ya trae los indices
    // de la paleta del fondo) y PAL3 queda libre; pal3 = lo que se carga en
    // PAL3 al revelar (NULL = negro, como siempre).
    bool          farPal0;
    const u16*    pal3;
    u16           farDiv;       // parallax: la capa lejana anda camX / farDiv
    u16           farRowShift;  // filas de la capa lejana que se saltean arriba
    u16           backdrop;     // indice de CRAM del color de fondo (0 = PAL0[0])
    u16           bgSlots;      // cache del fondo (>= peor caso en 42 columnas)
    s16           levelW;       // ancho en px
    const PlayerWallSpan* flipSpans;  // (14/11) tramos de pared para la voltereta (NULL = sin)
    u8            flipN;
    const u8*     walkTop;      // tope caminable por columna de 8 px
    u16           walkCols;
    s16           walkYMin;     // franja de profundidad del motor (pies)
    s16           walkYMax;
    // (28/09) Escalon: pies <= ledgeTop es el piso de ARRIBA, >= ledgeBot el
    // de ABAJO; entre medio es la cara del escalon (solo se pasa en el aire).
    // ledgeBot = 0 -> sin escalon.
    s16           ledgeTop;
    s16           ledgeBot;
    // (03/12) TRUE = el escalon SIGUE durante la pelea con el jefe (el Sewer, como en el arcade: Baxter vuela sobre los
    // dos pisos). FALSE (por defecto) = al arrancar el jefe la franja vuelve a ser una sola (29/09). El nivel puede
    // apagarlo despues con stageLedgeOff() (la escena de salida).
    bool          ledgeInBoss;
    // (18/10, fabrica) Escalon de un TRAMO: la cara existe solo con los pies
    // en [ledgeX0, ledgeX1) (0,0 = todo el ancho, como el sewer). Ahi el tope
    // caminable es el de la plataforma; fuera del tramo la banda es piso
    // comun. Arriba los costados van en diagonal (como el arte): el borde de
    // adelante (y = ledgeTop) va de X0 + ledgeInset a X1 - ledgeInset y se
    // abre 1 px por cada px hacia el fondo. Se sube saltando y se baja por el
    // borde de adelante; los costados de arriba son pared.
    s16           ledgeX0;
    s16           ledgeX1;
    s16           ledgeInset;
    // --- Guion ---
    const StageWave* waves;
    u16           nWaves;
    s16           bossFeetX;    // pies del lider para que entre el jefe
    // (18/11b) PELEA LARGA antes del jefe: fillTotal != 0 = entre la oleada fillFrom y la ultima se
    // sueltan en total fillTotal soldiers. Las oleadas intermedias salen como siempre; al disparar la
    // ULTIMA su cantidad se sube hasta completar fillTotal (repite las entradas de la oleada en orden,
    // asi que ahi conviene poner tipos mezclados). Salen a medida que mueren (tope de vivos) y el jefe
    // no entra hasta que no queda ninguno vivo: hay que matar fillTotal. 0 = sin esto.
    u8            fillTotal;
    u8            fillFrom;
    // --- Audio ---
    const u8*     music;
    u16           musicVol;
    const u8*     musicMega;       // (03/12) tema propio de Mega Mode (NULL = el mismo en los dos modos)
    const u8*     bossMusic;
    u16           bossMusicVol;
    // (01/10) TRUE = el jefe tiene voice over de entrada: stage_level NO
    // arranca bossMusic en el bossStart, lo hace el nivel con bossVoStart
    // cuando el jefe aparece (primero la voz completa, despues el tema).
    bool          bossMusicByVo;
    // --- Jefe (todos pueden ser NULL: sin jefe, el nivel se gana al llegar) ---
    void (*bossInit)(void);
    void (*bossStart)(s16 camX, s16 levelW);
    bool (*bossUpdate)(Player** pls, u8 nPl, s16 camX);   // TRUE = terminado
    bool (*bossDying)(void);    // TRUE mientras muere (no se evaluan continues)
    void (*bossRelease)(void);
    // --- Ganchos propios del nivel (29/09; todos pueden ser NULL) ---
    // levelInit: despues de crear jugadores y HUD. levelUpdate: cada frame,
    // despues de los enemigos. levelRelease: al salir, antes de clearScene.
    void (*levelInit)(void);
    // (18/10) INTRO del nivel (la fabrica: los Mousers llevandose a Splinter).
    // Si introStep != NULL: los jugadores arrancan ESCONDIDOS, introBegin
    // (puede ser NULL) puede tocar la paleta del fundido de entrada (target,
    // 64 colores), y despues del fundido se llama a introStep una vez por
    // frame hasta que devuelva FALSE. Ahi las tortugas entran cayendo de un
    // salto desde la izquierda (como en el 2-1) y arranca el nivel.
    void (*introBegin)(u16* target);
    bool (*introStep)(s16 camX);
    // (10/11) TRUE: la entrada cayendo es DERECHO desde arriba (el Dojo: como saliendo del hueco
    // del ascensor), sin arrancar a la izquierda ni derivar a la derecha.
    bool dropStraight;
    bool dropFrozen;       // (22/11) la entrada cayendo usa el ultimo frame de ANIM_JUMP congelado (cinematica de la azotea; 7-1)
    // (18/11) ENTRADA SALTANDO desde una marca del piso (el garage: la tortuga sale de la marca
    // dibujada abajo a la izquierda). Si enterJump: los jugadores arrancan escondidos y, tras el
    // fundido, aparecen en (enterFeetX, enterFeetY) (coordenadas de MUNDO de los pies; cada uno
    // un poco corrido) y saltan hacia la derecha. Sin introStep.
    bool enterJump;
    s16  enterFeetX;
    s16  enterFeetY;
    void (*levelUpdate)(Player** pls, u8 nPl, s16 camX);
    void (*levelRelease)(void);
    // (12/10) FONDO QUE CORRE SOLO (Scene 6, patinetas): autoScrollQ != 0 =
    // la camara del juego queda fija (levelW = 320) y lo que avanza es el
    // fondo, autoScrollQ (Q8 px/f) por frame, repitiendose en X. El avance
    // (stageProgress) reemplaza a los pies del lider: dispara las oleadas
    // (trigX) y el final (bossFeetX). skateLift != 0: tortugas y soldiers
    // andan en patineta (se dibujan asi de mas arriba y no caminan).
    u16           autoScrollQ;
    // (14/10) Velocidad a la que SE VE correr el fondo (Q8 px/f); 0 = la de
    // autoScrollQ. Separada del avance para poder darle mas sensacion de
    // velocidad sin que las oleadas lleguen antes ni el nivel dure menos.
    u16           autoScrollVisQ;
    // (09/11) Con autoScrollQ: avance (px) al que el nivel TERMINA pase lo que pase: se dejan de
    // lanzar oleadas, los soldiers vivos se retiran y levelDismiss (si hay) retira lo del nivel
    // (helicopteros, balas) y arranca el final. Asi la duracion no depende de cuanto se tarde en
    // matar a todos. 0 = sin tope (el final espera a que no quede nadie vivo).
    s16           forceEndX;
    bool          noClearMusic;   // (09/11) al ganar no suena el tema de nivel completo ni se espera
    void          (*levelDismiss)(void);
    // (20/11) Con forceEndX cada soldier vivo y a la vista se retira EXPLOTANDO: el nivel pone la explosion
    // en (cx = X en pantalla del centro, feetY = Y de mundo de los pies, ya con skateLift). Puede ser NULL.
    void          (*levelEnemyBoom)(s16 cx, s16 feetY);
    s16           skateLift;
    s16           skatePlayerDrop;   // (10/11) px que BAJAN las tortugas respecto de skateLift (los soldiers no)
    // (12/10) Actores de oleada (ver STAGE_SPECIAL). Pueden ser NULL.
    bool (*specialSpawn)(u8 type, s8 side, s16 x, s16 camX);
    u16  (*specialAlive)(void);
    // (18/10) Si un actor no puede arrancar (casi siempre: no hay VRAM de
    // sprites, p.ej. con 4 jugadores) y no queda nadie vivo, a los
    // STAGE_VRAM_SKIP frames se lo saltea para que la oleada (y la camara) no
    // se trabe. Antes de saltearlo se llama a esto, si no es NULL, para que el
    // nivel ponga algo en su lugar (el auto: sus foot soldiers igual entran).
    void (*specialFallback)(u8 type, s8 side, s16 x, s16 camX);
    // (27/10) Opcional: TRUE = la oleada siguiente NO se dispara todavia (el nivel
    // tiene algo en juego, p.ej. los Frosty de Central Park). Sin esto, con la
    // camara clavada las tortugas llegan caminando al trigX de la que sigue.
    bool (*waveBusy)(void);
    // (26/11) Opcional: tope de vivos PROPIO de la oleada waveIdx (0 = el del nivel). Solo puede BAJAR el tope
    // (maxAlive1P/2P): los que sobran esperan y entra uno cada vez que cae uno. Lo usa la nieve (3-1) para
    // la oleada de antes del jefe.
    u16  (*waveAliveCap)(s16 waveIdx);
    // (18/12) tope de enemigos TOTALES de la oleada con 2+ jugadores (0 = sin tope): se queda con los primeros
    // de la lista. NULL = ninguna. Para oleadas cuyos actores pesan mucho en VRAM (los del misil de la autopista).
    u8   (*waveCap2P)(s16 waveIdx);
    // (20/12) Igual pero con CUALQUIER cantidad de jugadores (tambien 1P en Arcade, que suma extras de dificultad): tope de
    // enemigos TOTALES de la oleada (0 = sin tope). NULL = ninguna. Lo usa la reja del Sewer (2 foots de espada, pedido de Gustavo).
    u8   (*waveCap)(s16 waveIdx);
    // --- Salida ---
    SceneId       nextScene;    // al ganar
    // (21/10, nieve) RELLENO DE BG_A: un patron de aPatW x aPatH celdas (los
    // dos tienen que dividir al plano de 64x32) que se dibuja UNA vez en todo
    // BG_A al arrancar y queda fijo en el plano. Cada celda: 0 = vacio, k =
    // el tile k-1 de los extraTiles del nivel (los carga el nivel en levelInit
    // en stageExtraVram()), con PAL0 y prioridad aPatHigh. Como el plano
    // entero es el patron, BG_A se puede correr con stageAOffX / stageAOffY
    // sin redibujar nada: la nieve que cae. Solo para niveles SIN primer plano
    // ni overlay (fg == NULL, ovW == 0), que son los que dejan BG_A libre.
    const u8*     aPat;
    u16           aPatW, aPatH;
    bool          aPatHigh;
    // (21/10) TOPE DE SOLDIERS VIVOS A LA VEZ para este nivel, con 1 jugador y
    // con 2 o mas. 0 = el de siempre (STAGE_MAX_ALIVE_1P / _2P en
    // stage_level.c, pensado para la VRAM de los fondos mas caros). Nunca pasa
    // de MAX_ENEMIES. Ojo que antes que la VRAM aparecen el limite de sprites
    // por linea (parpadeo) y la CPU (slowdown): afinarlo probando.
    u16           maxAlive1P;
    u16           maxAlive2P;
    // (18/12) TRUE: HUD con los marcos compactos (hud_*_c): ~28 tiles menos de VRAM de sprites (ver hudCompact en hud.h). Para los
    // niveles donde la VRAM de sprites no alcanza para los enemigos que pide maxAlive*.
    u8            compactHud;      // (18/12) 0 / HUDC_ALL (TRUE) / HUDC_P1 / HUDC_P1_TOP (hud.h)
    // (08/12) TRUE: con 2 o mas jugadores las oleadas NO suman los soldiers extra de la dificultad (diffWaveExtra: +50 % en 2P). Para
    // los niveles donde la CPU ya no da (6-1). Con 1 jugador no cambia nada.
    bool          noWaveExtra2P;
    // (22/10) PARALLAX: con bands != NULL el fondo streameado (bgRaw/bg) va en
    // BG_A como FRENTE (lo vacio, indice 0, deja ver BG_B), BG_B lleva las
    // bandas y el HUD pasa a WINDOW. Sin primer plano ni capa lejana (fg/far
    // NULL) ni relleno aPat. Las bandas siguen en el modo liviano (3-4 jug.).
    const StageBands* bands;
} StageLevel;

// (21/10) Corrimiento extra de BG_A (px) sobre el de la camara, para el
// relleno aPat: X suma al scroll horizontal (positivo = el patron va a la
// derecha) y Y lo baja (positivo = el patron baja). Los pone el nivel en
// levelUpdate; stage_level los vuelve a 0 al entrar y al salir. Solo en la
// variante sin capa lejana.
extern s16 stageAOffX, stageAOffY;

SceneId stageLevelRun(const StageLevel* L);

// Tope caminable del nivel en curso (para los jefes y sus secuaces).
s16 stageWalkTopAt(s16 worldX);
// (11/12) Lo mismo SIN el obstaculo suelto de abajo (solo la tabla del nivel).
s16 stageWalkTopBase(s16 worldX);
// (11/12) UN obstaculo suelto (la perforadora del nivel de nieve): entre las X de pies x0..x1 (mundo) los pies no pueden
// estar por encima de top (y de mundo), como los canteros de la tabla del nivel. stageSolidClear lo saca. 7 bytes de RAM, sin
// tabla: el tope por columna del nivel es const (ROM) y el heap esta justo.
void stageSolidSet(s16 x0, s16 x1, s16 top);
void stageSolidClear(void);

// (01/10) Arreglo de MAX_ENEMIES foot soldiers del nivel en curso.
Enemy* stageEnemies(void);

// (12/10) Suelta un soldier fuera de las oleadas (los actores del nivel): en
// (x, y) de mundo con side STAGE_JUMP_IN / STAGE_IN_PLACE, o por un borde de
// la camara (-1 / +1). FALSE si no se puede ahora (ya hay STAGE_MAX_ALIVE_*
// vivos -- salvo STAGE_IN_PLACE, que reemplaza a un actor --, no hay lugar o
// no entra su hoja en la VRAM): se reintenta despues.
bool stageSpawnTruckJumper(u8 type, s16 x, s16 y, s16 vxQ);   // (18/11) ver STAGE_FROM_TRUCK_JUMP
bool stageSpawnEnemyAt(u8 type, s8 side, s16 x, s16 y);
// (23/10) Un morado que sale por una alcantarilla (agujero de centro x, y de
// mundo) con la tapa y la tira hacia 'dir' (como en el 2-1). FALSE = ahora no.
bool stageSpawnManhole(s16 holeX, s16 holeY, s8 dir);
// (05/11) Un morado que sale de un HUECO del piso (Dojo) saltando con los
// brazos arriba (sin tapa), mirando hacia 'dir'. FALSE = ahora no.
bool stageSpawnHole(s16 holeX, s16 holeY, s8 dir);
// (09/11) Entradas propias de un nivel: un soldier libre (tope de vivos y VRAM de la hoja
// de 'type'), o NULL. El nivel lo inicia con initEnemy*Spawn y despues stageClaimDone
// (le pone los limites; FALSE si se quedo sin sprite).
Enemy* stageClaimEnemy(u8 type);
bool stageClaimDone(Enemy* e);
// (09/11) Temblor del taladro (el del 1-2, tablas del arcade: +-2 px cada 2 frames)
// prendido / apagado, y el corrimiento de este frame (para los sprites pegados al fondo).
void stageDrillShake(bool on);
void stageResumeMusic(void);
// (07/12) MEGA MODE: en los niveles con tema propio (musicMega, hoy The Sewer) la pausa deja elegir entre ese tema y el del
// ARCADE MODE. Avail = hay nivel con musicMega, se juega en Mega Mode y suena el tema del nivel (no el del jefe).
bool stageMusicChoiceAvail(void);
bool stageMusicChoiceArcade(void);          // TRUE = elegido el tema del ARCADE
void stageMusicChoiceToggle(void);
void stageMusicChoiceApply(void);           // arranca el tema elegido (al salir de la pausa, si cambio)
s16 stageShakeNow(void);
// (18/10) Carga los ovW*ovH tiles de un frame del overlay (ver ovW).
void stageOverlayFrame(const u32* tiles);
// (12/11) Deja en blanco los tiles del overlay (el nivel lo pasa a sprites: Splinter liberado en 7-1).
void stageOverlayClear(void);
// (23/11) Pasa el overlay a otra linea de paleta (repinta las celdas que ya estan en el plano y las que se dibujen despues).
void stageOverlaySetPal(u16 pal);
// (18/10) Primer tile de los extraTiles del nivel en curso.
u16 stageExtraVram(void);
// (18/10) TEMBLOR de pantalla: 'frames' cuadros de sacudida horizontal de los
// planos (fondo y primer plano, no el HUD ni los sprites), como la capsula
// del 1-2. Si ya estaba temblando se queda con el mas largo.
void stageShake(u8 frames);
// (14/11) Igual con amplitud propia en px (stageShake usa 3) y, para los niveles con
// scroll propio, stageShakeStep() (corrimiento del frame; avanza el temblor, 1 vez por
// cuadro) y stageShakeClear() (al armar el nivel).
void stageShakeAmp(u8 frames, u8 amp);
s16  stageShakeStep(void);
void stageShakeClear(void);
// Soldiers vivos (estado != INACTIVE).
u16 stageAliveEnemies(void);
// (21/11) Saca (sin explosion) a todos los soldiers vivos: libera sus sprites. Para los cortes de escena del nivel.
void stageDismissEnemies(void);
// (17/12) Bytes de DMA que quedaron en cola en el cuadro anterior (tope NTSC 7200): los reparos opcionales esperan si es alto.
extern u16 stageLastDma;
u16 stageMaxAlive(void);       // (11/11) tope de vivos en curso (3 en 1P, 2 en 2P)
// (23/10) Jugadores guionados: con el bit k prendido stage_level NO llama a
// updatePlayer para ese jugador (lo mueve el nivel con playerCutscene*) y no
// corre el misil de quieto (ARCADE). Se pone en 0 al entrar a cada nivel.
extern u8 stageScriptMask;
// (12/10) Avance del fondo en los niveles con autoScrollQ (px).
s16 stageProgress(void);
// (03/12) Apaga el escalon del nivel en curso (vuelve a prenderse en cada stageLevelRun). Ver StageLevel.ledgeInBoss.
void stageLedgeOff(void);
// (03/12) Camara vertical forzada: != STAGE_CAMY_FREE y la camara se acerca a ese valor en vez de seguir a
// las tortugas (el final del Sewer la lleva a 0 para que se vea el agua). El nivel la suelta al salir.
#define STAGE_CAMY_FREE 0x7FFF
extern s16 stageCamYForce;

#endif

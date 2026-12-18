// ===========================================================================
// level2_1.c - Nivel 2-1: la calle (SCENE 2 del arcade)
// ===========================================================================
// Entra despues del titulo "SCENE 2 / C'MON, AFTER THAT SHREDDER CREEP!!", que
// a su vez viene de la cutscene en la que Shredder se escapa por la ventana.
//
// EL RECORRIDO ES UNA "L", como en todos los beat'em up de la epoca: se avanza
// a la derecha por la vereda de arriba, en la esquina la calle dobla y se baja
// en diagonal, y abajo se vuelve a avanzar a la derecha hasta el auto quemado.
// Los tramos estan marcados en el arte por las zonas transparentes: el rip del
// arcade solo tiene pintado lo que la camara llega a mostrar.
//
// TRES COSAS QUE HACEN A ESTE NIVEL DISTINTO DEL 1-1
//
// 1. EL FONDO SE STREAMEA POR TILES, NO POR COLUMNAS.
//    El 1-1 carga su tileset entero (~495 tiles) una sola vez. Aca el nivel
//    completo son ~1983 tiles unicos y no entran: LVL21_RING_TILES (832, ver
//    el SPR_initEx mas abajo) quedan para el fondo. tools/gen_level2_1_bg.py parte el
//    recorrido en LVL21_SECTIONS secciones y este modulo las va cargando en un
//    buffer CIRCULAR a medida que la camara avanza, pisando las que ya
//    quedaron atras. El generador SIMULA este mismo algoritmo y falla si
//    alguna celda visible fuera a quedar apuntando a tiles ya pisados, asi que
//    si el .c generado existe, la combinacion de constantes es segura.
//
//    Una seccion puede quedar PARTIDA en el wrap del ring (arranca al final
//    del buffer y sigue al principio). Se carga en dos DMA y se lee con un
//    modulo: sin eso habria que desperdiciar la cola del buffer y el pico de
//    VRAM no entraba.
//
// 2. EL PLANO SE REVELA EN LOS DOS EJES.
//    BG_B es circular de 64x32 (512x256 px) y la camara se mueve en X y en Y,
//    asi que hay que ir dibujando columnas nuevas por la derecha Y filas
//    nuevas por abajo. Se mantiene dibujada solo la ventana visible + 1 celda
//    de margen (LVL21_VIS_COLS x LVL21_VIS_ROWS): dibujar las 64x32 celdas del
//    plano gastaria tiles en filas que la camara nunca muestra.
//
// 3. LA CAMARA BAJA LA ESQUINA EN DIAGONAL, COMO EL ARCADE.
//    Con 16 capturas del arcade original, localizadas dentro del PNG
//    del nivel, los matches limpios caen sobre una recta:
//        camX = 0,803 * camY + 1289
//    O sea que el arcade NO hace un codo: se va corriendo a la derecha 0,8px
//    por cada px que baja. La primera version clavaba camX en 1536 durante el
//    descenso y por eso asomaba un cuadro negro arriba a la derecha (ahi el
//    arte llega solo a x=1735 y el viewport pedia hasta 1855).
//
//    lvl21CamFloor/lvl21CamCeil, generadas por el script alrededor de esa
//    recta, acotan camX para cada camY de modo que el viewport NUNCA tenga un
//    solo pixel sin arte. Y camY tiene freno propio: no puede adelantarse a
//    camX (ver el bucle), porque el corredor se estrecha al bajar.
//
//    (17/09) LOS CUATRO ESCALONES. El techo del corredor no es una rampa: es
//    una ESCALERA, y sus peldanos son exactamente los "topes"
//    marcados con flechas negras sobre el mapa:
//
//        camY  32..103  ->  tope camX 1344   (piso 1254, el del arte)
//        camY 104..223  ->  tope camX 1416   (piso 1344 = tope anterior)
//        camY 224..343  ->  tope camX 1544   (piso 1416)
//        camY 344..383  ->  tope camX 1633   (piso 1544)
//        camY 384..416  ->  tope camX 2240   (piso 1633) = LVL21_CAM_X_MAX
//
//    El PISO de cada peldano es el TOPE DEL ANTERIOR, y camY tiene el freno de
//    no adelantarse a camX (ver el bucle). Las dos cosas juntas dan el
//    recorrido del arcade: la camara avanza a la derecha hasta el tope del
//    escalon en el que esta y ahi se clava, el jugador queda topado contra el
//    borde derecho de la pantalla, y la unica forma de seguir es BAJAR; recien
//    cuando los pies del que lidera cruzan la franja muerta, camY baja, el
//    techo sube al peldano siguiente y la camara vuelve a correrse. Los cinco
//    numeros salen solos de la geometria del arte: no hay ninguno a mano.
//
//    Y de paso es lo que hace que el fondo ENTRE EN VRAM. Con el piso pelado
//    del arte (1254..1304 durante todo el descenso) la camara podia bajar
//    pegada a la izquierda, y el streaming tendria que tener cargada la union
//    de todas las posiciones posibles: 960 tiles contra los 768 que hay.
//
//    DOS BUGS QUE ARREGLO ESTO (17/09):
//    a) El techo se clavaba en camX=2118 y la camara no llegaba NUNCA a
//       LVL21_CAM_X_MAX, asi que la condicion de fin de nivel no disparaba y
//       el mapa no se veia hasta el final. La causa no era la camara sino el
//       rip: usa el INDICE 0 tambien como NEGRO (contornos de techo, juntas de
//       2px entre edificios, la diagonal del alero del final) y el generador
//       contaba esos pixeles como "zona sin arte". Ahora el corredor se
//       calcula sobre una mascara con los huecos finos cerrados (close_holes
//       en el script); los pixeles del PNG no se tocan, asi que esos negros se
//       siguen viendo negros.
//    b) Durante todo el descenso asomaba una BANDA NEGRA pegada al borde
//       derecho. Ahi la camara no mostraba "el fondo sin arte": mostraba
//       celdas que el generador nunca le habia asignado seccion, porque
//       repartia las secciones simulando UNA trayectoria de camara (la pegada
//       al piso) y la partida real va pegada al techo. El generador ya no
//       simula un camino: calcula la envolvente de todos los posibles.
//
// (19/09) YA NO HAY SPAWN AL AZAR: los enemigos son los marcados
// sobre el arte -- cinco bocas de tormenta y un tirador de dinamita. Ver el
// bloque "ENEMIGOS GUIONADOS" mas abajo.
//
// (24/09) Musica de nivel: "08 - Downtown (Stage 2-1)" (music_stage2_1).
// Arranca con el fundido de entrada y la corta el tema del jefe.
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "difficulty.h"  // (20/10) foot soldiers extra por evento
#include "cpu_ally.h"    // (03/12) co-op CPU (cpuAllyHeld)
#include "heap_guard.h"   // (30/11) heapGuardFix cada cuadro
#include "scene_players.h"   // (01/12) pool compartido de Player (fuera de la pila)
#include "scenes.h"
#include "cpu_meter.h"   // (25/11) medidor de CPU de la build de testers
#include "build_config.h"  // (06/12) TMNT_LANG (voces de Bebop en espanol, dlgUpdate)
#include "idle_missile.h"   // (14/10) modo ARCADE: el misil al que se queda quieto
#include "hurry.h"           // (06/12) cartel HURRY UP! (todos los niveles)
#include "player_badge.h"   // (12/11) globo "nUP" + parpadeo al empezar el nivel
#include "level2_1.h"        // lvl21_pal, lvl21_sec00..10 (generado por rescomp)
#include "level2_1_map.h"    // lvl21Map, tablas de secciones y de camara
#include "level2_1_limits.h" // lvl21WalkTop/Bot + la cornisa (generado)
#include "level1.h"          // hud_font (la fuente del HUD vive en el nivel 1)
#include "level1_far.h"      // (30/11) sprites mudados a FAR
#include "player.h"
#include "hud.h"
#include "enemy.h"    // foot soldiers
#include "stage_level.h"   // (14/11) stageShakeStep/Clear
#include "bebop.h"    // jefe del nivel (24/09)
#include "meters_2_1.h" // parquimetros (25/09)
#include "street_2_1.h" // (11/10) ventanas rotas, hidrantes, cartel, chica en skate
#include "props_2_1_far.h" // (17/12) tv_april (movida a FAR: solo SPR_addSprite)
#include "pause_menu.h" // pausa con START del control 1 + selector de niveles (26/09)
#include "audio.h"    // music_stage2_1, music_scene_clear, music_boss, boss_scream_bebop_vo
#include "boss_vo.h"  // (01/10) voz de entrada de Bebop antes del tema
#include "sfx_mix.h"

#ifndef IS_PAL_SYSTEM
#define IS_PAL_SYSTEM IS_PALSYSTEM
#endif

extern u8 personajeSeleccionado;
extern u8 personaje2Seleccionado;
extern u8 cantidadJugadores;

#define SCREEN_PIXEL_WIDTH   320
#define SCREEN_PIXEL_HEIGHT  224
#define BG_PLANE_W           64      // plano circular BG_B: 64x32 tiles
#define BG_PLANE_H           32

// Ventana que se mantiene dibujada en el plano (visible + 1 de margen).
// TIENE que coincidir con VIS_COLS/VIS_ROWS de gen_level2_1_bg.py: el
// generador valida el ring simulando exactamente esta ventana.
#define LVL21_VIS_COLS       41
#define LVL21_VIS_ROWS       29

// Dead-zones de camara. La horizontal es la misma del nivel 1 (el scroll
// arranca cuando el personaje pasa la mitad de la pantalla). La vertical es
// ancha a proposito: tiene que cubrir TODA la franja de profundidad de un
// tramo, asi la camara no tiembla cuando el jugador camina hacia el fondo o
// hacia el frente, y solo baja cuando se mete en la diagonal.
// Poner en 1 para ver camX / camY / el tope del corredor en pantalla.
#define LVL21_CAM_DEBUG        0

#define CAM_DEAD_ZONE_RIGHT  120
#define CAM_DEAD_ZONE_TOP    118     // pies en pantalla por encima -> sube
#define CAM_DEAD_ZONE_BOT    218     // pies en pantalla por debajo -> baja
#define LVL21_CAM_FEET_BOT   222     // (28/11) tope de los pies en pantalla (tiene que ser > CAM_DEAD_ZONE_BOT)
#define CAM_MAX_SPEED_X        4
#define CAM_MAX_SPEED_Y        3

// ---------------------------------------------------------------------------
// El area caminable (coordenadas de MUNDO, y = PIES del personaje)
// ---------------------------------------------------------------------------
// (16/09) Antes eran TRES PIEZAS A MANO: dos rectangulos y una diagonal de 45
// grados, con ocho numeros de calibracion que habia que retocar cada vez que
// se tocaba el arte. Ahora sale del dibujo.
//
// Pintado de MAGENTA, encima del arte, el "limite de pared" de todo el
// nivel ("Stage 2-_LIMITES.png"). tools/gen_level2_1_limits.py lee ese PNG y
// arma dos tablas de 320 entradas (una por tile de ancho): para cada columna,
// el primer Y de pies caminable (el borde inferior del magenta) y el ultimo
// (el ultimo pixel dibujado de esa columna menos un margen: debajo de la calle
// el rip no tiene arte, asi que ese es el borde de la cuneta).
//
// Se gana precision en todos lados -- la tabla sigue los escalones reales de
// las fachadas y la plaza abierta del codo, que la diagonal de 45 grados
// recortaba de mas -- y cuesta 1280 bytes de ROM.
//
// Ademas del piso hay una PLATAFORMA: la cornisa sobre los portones
// (LVL21_PLAT_*). Esta por DETRAS del limite de pared, asi que solo se llega
// saltando; caminando hacia abajo (o saliendose por un costado) uno se deja
// caer a la calle. Ver walkable()/playerFallTo().

// ---------------------------------------------------------------------------
// ENEMIGOS GUIONADOS (19/09)
// ---------------------------------------------------------------------------
// (19/09) SE ELIMINO el spawn al azar que habia (un soldier cada 220px de
// avance de camara, entrando por un costado). Se marcaron sobre el arte las
// posiciones reales y mientras se prueban no tiene que haber nada mas en
// pantalla que las enturbie.
//
// BOCAS DE TORMENTA. En el mapa hay cinco alcantarillas por las que sale un
// foot soldier morado con la anim 17: levanta la tapa y la tira en linea recta
// hacia la tortuga. Cada una tiene:
//
//   holeX/holeY  centro del agujero MEDIDO SOBRE EL ARTE
//                (res/images/lvl_2_scene/"Stage 2-_16_colors_v2.png"; las
//                coordenadas del PNG son directamente las de mundo, el
//                generador no aplica ningun offset).
//   trigX        X de PIES del jugador que la dispara.
//   dir          +1 tira la tapa a la derecha, -1 a la izquierda.
//
// La PRIMERA es la unica que ataca POR LA ESPALDA: se dispara cuando los
// jugadores YA PASARON la tapa (trigX 174 > holeX 96), asi que la tapa sale
// hacia la derecha. (25/09) Era 283 y el agujero quedaba fuera de cuadro al
// disparar; 174 es la X de pies marcada en una captura (Leo parado
// a ~80 px de la boca), y con la camara arrancando en 32 la boca queda a la
// vista en pantalla x=64. Las otras cuatro se disparan cuando el jugador ESTA POR
// LLEGAR, con LVL21_MANHOLE_LEAD px de anticipo, y tiran hacia la izquierda.
//
// POR QUE 120 PX DE ANTICIPO. La camara sigue al lider con una franja muerta de
// CAM_DEAD_ZONE_RIGHT (120) medida sobre el BORDE del frame de 104px, o sea
// que en marcha camX = piesLider - 172. La boca de tormenta cae entonces en
//     pantallaX = holeX - camX = LVL21_MANHOLE_LEAD + 172
// Con 120 eso da 292: el frame del soldier (64px, centrado) ocupa 260..324, o
// sea que se ve salir entero salvo 4px. Subirlo de 148 lo deja FUERA de cuadro
// cuando dispara.
// (19/09) Era 96. Se subio 24 al agregarle el salto de salida: la animacion
// paso de 48 a 64 ticks, y esos 16 frames de mas son 32px que el jugador
// avanza antes de que salga la tapa. Con 120 la distancia a la que tira la
// tapa vuelve a ser la de antes.
#define LVL21_MANHOLES        5
#define LVL21_MANHOLE_LEAD  120   // px de anticipo (bocas 2..5)

// De la coordenada del agujero a la del enemigo:
//   X  el frame del morado son 64px y la tapa esta centrada en el -> -32
//   Y  'y' es la LANE (los PIES). En el frame 0 la tapa ocupa y=62..79, o sea
//      18px pegados al borde de abajo; para que caiga centrada en el agujero
//      los pies van 10px por debajo de su centro.
//      OJO: al enemigo se le pasa la lane FINAL, o sea con ENEMY_MANHOLE_HOP_DROP
//      ya sumado -- sale de un salto y aterriza por delante de la boca. Mientras
//      dura el salto el sprite se dibuja mas arriba con jumpZ, que es altura
//      visual y no toca el area caminable (ver enemy.h).
#define LVL21_MANHOLE_DX    (-(ENEMY_SPRITE_W_PURPLE / 2))
#define LVL21_MANHOLE_DY      10

// La tapa CERRADA que se ve mientras el soldier todavia no salio. El arte del
// fondo tiene las bocas de tormenta ABIERTAS (elipse oscura), asi que sin esto
// la tapa aparece de la nada en el frame 0 de la animacion. Se dibuja con
// lid_sprite (12 tiles) en vez de con un foot_soldier congelado (80 tiles):
// es el mismo dibujo y cuesta la sexta parte de VRAM.
// Solo se instancia la de las bocas que estan cerca de camara.
#define LVL21_MANHOLE_ARM_MARGIN  64   // px fuera de pantalla que siguen armadas

// EL QUE TIRA DINAMITA. Misma logica que el de la escalera del 1-1 (ver
// TNT_THROWER_* en scenes.c): sale con la anim 16, tira UN cartucho a un punto
// FIJO y despues persigue como cualquiera. El flip va en la MISMA direccion
// que en el 1-1 (dir = +1): la anim de la dinamita esta dibujada mirando a la
// IZQUIERDA, al reves que el resto del sheet, asi que +1 es la que hace que
// mire hacia donde vienen las tortugas y el cartucho salga hacia la izquierda.
//
// Las distancias al punto de caida son las mismas del 1-1, medidas desde el
// CENTRO del que tira: -99 px en X y +23 en profundidad.
//
// (19/09) Corrido un tile a la IZQUIERDA y dos tiles ARRIBA, a ojo
// sobre la captura: 379 -> 371 -> 363 en X, y los 16px de alto van por
// LVL21_TNT_Z, NO bajandole la lane. Motivo: la tabla de limites da
// walkTop = 160 en toda esa cuadra, o sea que una lane de 155 cae DENTRO de la
// pared -- y clampToWalk no teletransporta, revierte: el soldier quedaria
// clavado ahi para siempre en cuanto intentara moverse. jumpZ es altura
// visual, no toca el area caminable, y ademas el bloque de SPAWNING de
// enemy.c ya lo baja a 0 despues de tirar el cartucho, o sea que "baja del
// portal" a la calle -- exactamente lo mismo que hace el de la escalera del
// 1-1 con TNT_THROWER_Z.
#define LVL21_TNT_CENTER_X   371   // (16/10) +8: vuelve a la flecha sobre el arte (antes -1 tile)
#define LVL21_TNT_Y          171   // pies (la punta de la flecha) -- lane REAL
#define LVL21_TNT_Z           16   // 2 tiles de alto visual (el vano del portal)
#define LVL21_TNT_X         (LVL21_TNT_CENTER_X - ENEMY_SPRITE_W_PURPLE / 2)
#define LVL21_TNT_LAND_X    (LVL21_TNT_CENTER_X - 99)
#define LVL21_TNT_LAND_Y    (LVL21_TNT_Y + 23)
#define LVL21_TNT_TRIG_X    (LVL21_TNT_CENTER_X - 96)
#define LVL21_TNT_DIR        (+1)
#define LVL21_TNT_DMG_BARS    2    // igual que en el 1-1

// --- CAERSE POR UNA BOCA DE TORMENTA DESTAPADA (20/09) ---------------------
// Una vez que el soldier salio y tiro la tapa, el agujero queda ABIERTO y es
// una trampa: la tortuga que lo pise se cae adentro, pierde
// PLAYER_MANHOLE_DMG barras y se come la secuencia de la anim 21 (ver
// player.h). Antes de que salga el soldier la tapa esta puesta y no pasa nada,
// asi que la trampa solo existe con mhState == MH_DONE.
//
// SALTANDO NO SE CAE: playerCanBeHit() devuelve FALSE en STATE_JUMPING, y
// playerManholeFall se apoya en eso. Sale gratis y es la mecanica del arcade.
//
// El agujero mide 31x18 px. La caja de la trampa es un poco mas angosta en X
// (que haya que pisarlo de verdad) y un poco mas generosa en Y (la lane se
// mueve de a 2px y con 9 se podia cruzar en diagonal sin tocarlo).
#define LVL21_HOLE_HALF_W    12
#define LVL21_HOLE_HALF_H    10
// Donde reaparece al salir: los mismos px por debajo del centro del agujero
// para las cinco. Tiene que ser mayor que LVL21_HOLE_HALF_H o vuelve a caer en
// el acto -- que es justo lo que hay que evitar.
#define LVL21_HOLE_OUT_DY    22

// Globo "Duuuh, who put the light out": se crea cuando una tortuga toca fondo
// y se suelta cuando empieza a salir. Uno solo aunque caigan las dos (son 48
// tiles de VRAM de sprites y el voice over es uno).
#define LVL21_BUBBLE_W       96
#define LVL21_BUBBLE_H       32
#define LVL21_BUBBLE_DY     (-40)   // borde superior respecto del centro del agujero
#define LVL21_BUBBLE_MARGIN    4    // no se pega a los bordes de pantalla

// Tope de foot soldiers vivos a la vez. No es diseno: es VRAM de sprites (ver
// la cuenta del SPR_initEx mas abajo). Un spawn guionado que llegue con el
// tope lleno NO se pierde: queda PENDIENTE y entra en cuanto se libera un
// lugar, asi no se saltea un tramo del guion por una casualidad de timing.
// (15/11) 3/2 -> 4/3: medidos con rescomp, una tortuga son 64 tiles y un soldier
// 53-62 (los 169 y 80 de antes eran de las hojas viejas). Pico estimado con 2
// jugadores y 3 soldiers: ~490 de 572.
#define LVL21_MAX_ALIVE_1P     4
// (17/11) 2P 3 -> 2: con 2 jugadores se sentian ralentizaciones (CPU/DMA, no VRAM: la VRAM alcanzaria).
// (04/12) 2P 2 -> 3 (pedido de Gustavo: 3 foots a la vez con 2 jugadores).
#define LVL21_MAX_ALIVE_2P     3

// (11/11) ESPACIAR LAS ENTRADAS (ver STAGE_SPAWN_GAP en stage_level.c): un soldier por vez y con
// la cola de DMA del cuadro baja; si nunca baja, pasados SPAWN_FORCE cuadros entra igual.
#define SPAWN_GAP        20
#define SPAWN_DMA_MAX  3000
#define SPAWN_FORCE      30
static u8 spawnCd, spawnDmaWait;
static bool lvl21Streaming(void);       // (25/11) definida con el fondo, mas abajo
static bool spawnGate(void) {
    if (spawnCd) return FALSE;
    // (25/11) Tampoco entra mientras el fondo esta subiendo tiles (128 tiles = 4 KB por cuadro durante 2-3
    // cuadros): el primer cuadro del soldier (2-3 KB) se sumaba a esa rafaga y pasaba el tope de DMA del
    // cuadro. Mismo tope de espera (SPAWN_FORCE) para no trabar nunca el guion.
    if ((DMA_getQueueTransferSize() > SPAWN_DMA_MAX || lvl21Streaming()) && spawnDmaWait < SPAWN_FORCE) { spawnDmaWait++; return FALSE; }
    return TRUE;
}
static void spawnDone(void) { spawnCd = SPAWN_GAP; spawnDmaWait = 0; }

// Fin del nivel: X de PIES a partir del cual, con la camara en su tope, se
// da por terminado el nivel (el auto quemado del final).
// (17/09) Con la camara en 2240 el borde derecho de la pantalla deja los pies
// en 2240 + 320 - 104 + 52 = 2508, o sea 8px de margen contra los 2500 viejos:
// habia que apretar CONTRA la pared exacta para que disparara. 2470 da 38px,
// que es medio paso: llegar al borde derecho alcanza.
#define LVL21_END_X         2470

// Trepada de los foot soldiers a la cornisa: px de profundidad por frame.
// A ~78px de pared son unos 13 frames, que es lo que dura un salto.
#define LVL21_CLIMB_SPEED      6
// (20/11) Los soldiers que caminan por la cornisa se DIBUJAN unos px mas arriba: con los pies en el borde
// de la plataforma (LVL21_PLAT_Y1) parecian caminar SOBRE el borde. Solo cambia el sprite; la logica (y de
// los golpes, los topes) sigue en la misma Y. Al trepar/bajar el desplazamiento entra/sale de a poco.
#define LVL21_PLAT_FOE_UP      4

// --- Ayuda para subirse a la cornisa ---------------------------------------
// La cuenta pelada no daba: un salto dura 14 frames de subida + 4 de flote +
// 18 de caida = 36, y con PLAYER_SPEED 2 eso son 72px de profundidad, contra
// los 77 que hay entre la calle (y=180) y la cornisa (y=103). O sea que
// subirse era imposible por 5px.
// En vez de tocar la fisica del salto (que es de todo el juego), la ayuda es
// LOCAL: mientras se esta en el aire, sobre la cornisa y APRETANDO ARRIBA, se
// suman LVL21_LEDGE_PULL px por frame de subida en los ultimos
// LVL21_LEDGE_ASSIST px. Se ve como que la tortuga "estira" para agarrarse, y
// no se dispara sola: hay que estar pidiendo arriba.
#define LVL21_LEDGE_ASSIST    48
#define LVL21_LEDGE_PULL       2
// Y al aterrizar, unos pocos px de tolerancia para no perder el salto por
// nada (se sube el resto de una).
#define LVL21_LEDGE_SNAP      10

// --- SALIDA POR LA ALCANTARILLA (11/10) -------------------------------------
// Con Bebop derrotado no se corta en seco: como en el arcade (video, frames
// 24116-24200) cada tortuga salta a la boca de tormenta del final (la 5ta,
// (2456,589)) y se hunde. Si esta lejos camina primero hasta el punto de
// salto: LVL21_OUT_DX px a su costado del agujero y LVL21_OUT_DY mas al fondo
// (en el video salta desde ~73 px a la izquierda y 24 arriba, y el salto dura
// ~48 frames). Saltan de a una: la siguiente espera a que la anterior se haya
// hundido. Cuando no queda ninguna, LVL21_OUT_HOLD frames de calle vacia y
// recien ahi el jingle.
#define LVL21_OUT_HOLE        4
#define LVL21_OUT_DX         72
#define LVL21_OUT_DY         24
#define LVL21_OUT_RANGE_X    96    // mas cerca que esto: salta sin caminar
#define LVL21_OUT_RANGE_Y    40
#define LVL21_OUT_JUMP_F     48
#define LVL21_OUT_LAND_DY     2    // pies un poco por debajo del centro del agujero
#define LVL21_OUT_HOLD       90

// Fin del nivel: cuantos segundos queda la imagen congelada con el jingle.
#define LVL21_CLEAR_SECS       5
#define VOL_MUSIC_SCENE_CLEAR 80
#define VOL_MUSIC_LEVEL2_1    80   // igual que el tema del 1-1 (VOL_MUSIC_LEVEL1)
#define VOL_MUSIC_BOSS_2_1    80   // tema del jefe, igual que el de Rocksteady

// (25/09) La camara ARRANCA corrida a la derecha (antes en 0) y las tortugas
// ENTRAN CAYENDO desde arriba por el lado izquierdo de la pantalla: nacen
// LVL21_DROP_Z px sobre su lane (fuera de cuadro) y bajan con la caida del
// salto, derivando LVL21_DROP_DRIFT px por frame hacia la derecha para que se
// lea como un salto desde la izquierda y no como una plomada. Los jugadores
// 2..4 caen escalonados (LVL21_DROP_STAGGER mas arriba cada uno).
// Con la camara en 32 el P1 nace con el borde del frame en pantalla x=8, y con
// la deriva aterriza unos 32 px mas a la derecha: todos siguen DENTRO de la
// franja muerta (ver la nota de abajo), asi que el nivel no scrollea solo.
#define LVL21_CAM_START_X   32
// (01/12) La patada voladora mata de una en la diagonal (ver enemyPlayerDamage). Empieza donde nace la recta de la
// camara (camX = 0,803 * camY + 1289) y termina cuando camY llega al fondo (LVL21_CAM_Y_MAX). El tramo del arcade es
// el segmento 4 del escenario 2 (diagonal_scroll); sus limites exactos no estan en el port, estos salen del recorrido.
#define LVL21_DIAG_KICK_X0  1289
#define LVL21_DROP_Z       190   // alcanza para arrancar entero fuera de cuadro
#define LVL21_DROP_STAGGER  36
#define LVL21_DROP_DRIFT     1
#define LVL21_DROP_TICKS    60   // frames durante los que se aplica la deriva

// Punto de partida (el jugador sale del edificio, a la izquierda del todo)
// (26/09) TODOS caen en la MISMA X, cada uno en su lane: con la separacion en X
// el P2 aterrizaba mas a la derecha y, con la deriva de la caida, empujaba la
// camara. La calle en esa zona va de y=160 a 250.
#define START_P1_X        40
#define START_P1_Y       210
#define START_P2_Y       232     // un poco mas abajo que el P1

// (17/09) El P2 nacia fuera de la franja muerta de la camara
// (CAM_DEAD_ZONE_RIGHT = 120) y el nivel arrancaba con un scroll involuntario.
// Se lo acerco en X; desde el 26/09 directamente nacen todos en la misma X
// (ver arriba), separados solo en profundidad.

// ---------------------------------------------------------------------------
// Estado del streaming de fondo
// ---------------------------------------------------------------------------
// (17/09) La tabla la genera el script junto con el .res: la cantidad de
// secciones cambia con SEC_SPAN_PX y escrita a mano se desincronizaba.
#include "level2_1_sections.h"

// ---------------------------------------------------------------------------
// Tabla de bocas de tormenta (coordenadas medidas sobre el PNG del nivel)
// ---------------------------------------------------------------------------
typedef struct {
    s16 holeX, holeY;   // centro del agujero, en pixeles de mundo
    s16 trigX;          // X de PIES del lider que la dispara
    s8  dir;            // +1 = tira la tapa a la derecha, -1 = a la izquierda
} Manhole;

static const Manhole manholes[LVL21_MANHOLES] = {
    //  holeX holeY  trigX   dir
    {     96,  189,   174,  +1 },   // POR LA ESPALDA: se dispara ya pasada
    {    480,  189,   384,  -1 },   // 480 - 96
    {    768,  157,   672,  -1 },
    {   1240,  205,  1144,  -1 },
    {   2456,  589,  2360,  -1 },
};

// Estado de cada boca a lo largo del nivel.
#define MH_DORMANT   0   // todavia no la disparo nadie
#define MH_PENDING   1   // disparada, esperando lugar en el pool de enemigos
#define MH_DONE      2   // el soldier ya salio (o murio): no vuelve

static u8      mhState[LVL21_MANHOLES];
static Sprite* mhLid[LVL21_MANHOLES];      // tapa cerrada (solo cerca de camara)

static u16 bgVramBase;                     // primer tile de VRAM del ring
static u16 secBase[LVL21_SECTIONS];        // offset dentro del ring, por seccion
static u16 ringPos;                        // proxima posicion libre del ring
static u16 nextSection;                    // proxima seccion a reservar
static u16 loadSection;                    // seccion que se esta copiando ahora
static u16 loadDone;                       // tiles ya copiados de esa seccion

static s16 planeCol, planeRow;             // ultima columna / fila de MUNDO dibujada

// Traduce una celda del mundo a un atributo de tilemap.
static u16 lvl21CellAttr(s16 col, s16 row) {
    if (col < 0 || col >= LVL21_MAP_W || row < 0 || row >= LVL21_MAP_H)
        return 0;
    u16 v = lvl21Map[row * LVL21_MAP_W + col];
    if (!(v & 0x8000))                     // celda de cielo -> tile 0 (negro)
        return 0;
    // (17/09) 6 bits de seccion + 9 de indice (antes 5 + 10): con el corredor
    // clavado hacen falta mas secciones, y ninguna pasa de 512 tiles.
    u16 b = secBase[(v >> 9) & 0x3F] + (v & 0x1FF);
    if (b >= LVL21_RING_TILES) b -= LVL21_RING_TILES;   // la seccion daba la vuelta
    return TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, bgVramBase + b);
}

static void lvl21DrawCell(s16 col, s16 row) {
    VDP_setTileMapXY(BG_B, lvl21CellAttr(col, row),
                     (u16)(col & (BG_PLANE_W - 1)),
                     (u16)(row & (BG_PLANE_H - 1)));
}

// Reserva en el ring el lugar de la seccion 's' y arranca su copia. La copia
// real la hace lvl21StreamUpdate() de a LVL21_LOAD_TILES_PER_FRAME por frame,
// para no clavar 11KB de DMA en un solo vblank.
static void lvl21BeginSection(u16 s) {
    secBase[s]  = ringPos;
    ringPos     = ringPos + lvl21SecTiles[s];
    if (ringPos >= LVL21_RING_TILES) ringPos -= LVL21_RING_TILES;
    loadSection = s;
    loadDone    = 0;
}

// Copia el siguiente pedazo de la seccion en curso. Devuelve TRUE si termino.
// 'tm' es DMA_QUEUE para el goteo de todos los frames (se reparte en el
// vblank) y DMA para los flush de emergencia, donde hay que tener los tiles YA
// y no se puede esperar al proximo vblank.
static bool lvl21StreamUpdate(TransferMethod tm) {
    if (loadSection >= LVL21_SECTIONS) return TRUE;

    u16 total = lvl21SecTiles[loadSection];
    if (loadDone >= total) return TRUE;

    u16 chunk = total - loadDone;
    if (chunk > LVL21_LOAD_TILES_PER_FRAME) chunk = LVL21_LOAD_TILES_PER_FRAME;

    u16 dst = secBase[loadSection] + loadDone;
    if (dst >= LVL21_RING_TILES) dst -= LVL21_RING_TILES;

    // Si el pedazo cruza el final del ring, se parte en dos.
    u16 tail = LVL21_RING_TILES - dst;
    if (chunk > tail) {
        VDP_loadTileData(lvl21Sec[loadSection]->tiles + loadDone * 8,
                         bgVramBase + dst, tail, tm);
        VDP_loadTileData(lvl21Sec[loadSection]->tiles + (loadDone + tail) * 8,
                         bgVramBase, chunk - tail, tm);
    } else {
        VDP_loadTileData(lvl21Sec[loadSection]->tiles + loadDone * 8,
                         bgVramBase + dst, chunk, tm);
    }
    loadDone += chunk;
    return loadDone >= total;
}

// (25/11) TRUE mientras queda una seccion por terminar de copiarse.
static bool lvl21Streaming(void) {
    return loadSection < LVL21_SECTIONS && loadDone < lvl21SecTiles[loadSection];
}

// (25/11) La celda ya tiene su tile en VRAM? Las secciones se copian en orden y la anterior siempre se
// termina antes de arrancar la siguiente: solo las celdas de la seccion en curso pueden faltar, y solo
// las de tile >= loadDone.
static bool lvl21CellReady(s16 col, s16 row) {
    if (col < 0 || col >= LVL21_MAP_W || row < 0 || row >= LVL21_MAP_H) return TRUE;
    if (!lvl21Streaming()) return TRUE;
    u16 v = lvl21Map[row * LVL21_MAP_W + col];
    if (!(v & 0x8000)) return TRUE;
    if (((v >> 9) & 0x3F) != loadSection) return TRUE;
    return (bool)((v & 0x1FF) < loadDone);
}

// Copia YA, de una, todo lo que quede de la seccion en curso. Se usa en el
// setup (la pantalla esta en negro) y cuando el revelado del plano alcanza a
// una seccion que todavia no termino de copiarse.
static void lvl21FlushSection(void) {
    while (!lvl21StreamUpdate(DMA)) { /* sigue copiando */ }
}

// Reserva las secciones que el progreso de camara ya alcanzo. 'prog' es
// camX + camY, la misma metrica que usa el generador.
static void lvl21EnsureSections(s16 prog, bool immediate) {
    while (nextSection < LVL21_SECTIONS &&
           (s16)lvl21SecStart[nextSection] - LVL21_PRELOAD_PX <= prog) {
        lvl21FlushSection();          // terminar la anterior antes de pisar el ring
        lvl21BeginSection(nextSection);
        nextSection++;
        if (immediate) lvl21FlushSection();
    }
}

static void lvl21BgInit(u16 vramBase, s16 camX, s16 camY) {
    bgVramBase  = vramBase;
    ringPos     = 0;
    nextSection = 0;
    loadSection = LVL21_SECTIONS;     // "nada en curso"
    loadDone    = 0;
    for (u16 i = 0; i < LVL21_SECTIONS; i++) secBase[i] = 0;

    VDP_setPlaneSize(BG_PLANE_W, BG_PLANE_H, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    stageShakeClear();                // (14/11) sin temblor pendiente de otro nivel
    lvl21EnsureSections(camX + camY, TRUE);

    planeCol = (camX + SCREEN_PIXEL_WIDTH - 1) >> 3;
    planeRow = (camY + SCREEN_PIXEL_HEIGHT - 1) >> 3;
    for (s16 c = planeCol - LVL21_VIS_COLS + 1; c <= planeCol; c++)
        for (s16 r = planeRow - LVL21_VIS_ROWS + 1; r <= planeRow; r++)
            if (c >= 0 && r >= 0) lvl21DrawCell(c, r);

    // (17/10) Scroll de la camara YA, antes del fundido de entrada. Antes lo
    // ponia recien lvl21BgUpdate en el primer frame del bucle: durante el
    // fade el plano se veia con el scroll en 0 (otro encuadre, con franjas
    // negras arriba y a la izquierda) y al arrancar "saltaba" al de la
    // camara. Se veia como un cambio de modo de video por un instante.
    VDP_setHorizontalScroll(BG_B, -camX);
    VDP_setVerticalScroll(BG_B, camY);
}

// Revela lo que haga falta para esta posicion de camara y aplica el scroll.
static void lvl21BgUpdate(s16 camX, s16 camY) {
    lvl21EnsureSections(camX + camY, FALSE);
    lvl21StreamUpdate(DMA_QUEUE);

    s16 needCol = (camX + SCREEN_PIXEL_WIDTH - 1) >> 3;
    s16 needRow = (camY + SCREEN_PIXEL_HEIGHT - 1) >> 3;

    // Si el revelado alcanza a una seccion a medio copiar, hay que terminarla
    // antes de escribir tilemap que la referencie.
    // (25/11) Antes se terminaba SIEMPRE que habia una columna o fila nueva (cada 8 px de camara): casi toda
    // seccion se copiaba de golpe, con DMA inmediato en pleno cuadro (hasta ~5 KB), y el goteo no servia de
    // nada. Ahora solo si alguna de las celdas nuevas usa un tile que todavia no subio.
    while (planeCol < needCol) {
        planeCol++;
        for (s16 r = planeRow - LVL21_VIS_ROWS + 1; r <= planeRow; r++)
            if (r >= 0 && !lvl21CellReady(planeCol, r)) { lvl21FlushSection(); break; }
        for (s16 r = planeRow - LVL21_VIS_ROWS + 1; r <= planeRow; r++)
            if (r >= 0) lvl21DrawCell(planeCol, r);
    }
    while (planeRow < needRow) {
        planeRow++;
        for (s16 c = planeCol - LVL21_VIS_COLS + 1; c <= planeCol; c++)
            if (c >= 0 && !lvl21CellReady(c, planeRow)) { lvl21FlushSection(); break; }
        for (s16 c = planeCol - LVL21_VIS_COLS + 1; c <= planeCol; c++)
            if (c >= 0) lvl21DrawCell(c, planeRow);
    }

    // (27/09) PARPADEO ARRIBA: el scroll se escribia en el acto, en pleno
    // cuadro. Las lineas que el VDP ya habia dibujado quedaban con el valor
    // del frame anterior y el resto con el nuevo: mientras la camara se mueve,
    // la franja de arriba del fondo "salta" un frame atrasada. Es el mismo
    // problema que resolvio Ray en su version de esta calle (bgUpdate3, en su
    // scenes.c): el scroll va a la cola y se aplica en el VBlank, junto con
    // los tiles y los sprites de ese frame.
    VDP_setHorizontalScrollVSync(BG_B, (s16)(-camX + stageShakeStep()));   // (14/11) + vibracion
    VDP_setVerticalScrollVSync(BG_B, camY);
}

// ---------------------------------------------------------------------------
// Corredor de camara
// ---------------------------------------------------------------------------
static s16 camFloorX(s16 camY) {
    s16 i = (camY - LVL21_CAM_Y_MIN) >> 3;
    if (i < 0) i = 0;
    if (i >= LVL21_CAM_ROWS) i = LVL21_CAM_ROWS - 1;
    return (s16)lvl21CamFloor[i];
}

static s16 camCeilX(s16 camY) {
    s16 i = (camY - LVL21_CAM_Y_MIN) >> 3;
    if (i < 0) i = 0;
    if (i >= LVL21_CAM_ROWS) i = LVL21_CAM_ROWS - 1;
    return (s16)lvl21CamCeil[i];
}

// ---------------------------------------------------------------------------
// Area caminable: la tabla generada + la cornisa
// ---------------------------------------------------------------------------
// (fx, fy) = punto de PIES: el centro horizontal del frame del personaje.
static inline u16 walkCol(s16 fx) {
    if (fx < 0) return 0;
    u16 c = (u16)fx / LVL21_LIM_STEP;
    return (c >= LVL21_LIM_COLS) ? (u16)(LVL21_LIM_COLS - 1) : c;
}
static inline s16 walkTopAt(s16 fx) { return (s16)lvl21WalkTop[walkCol(fx)]; }
static inline s16 walkBotAt(s16 fx) { return (s16)lvl21WalkBot[walkCol(fx)]; }

// (14/11) VOLTERETA CONTRA LA PARED: los 4 tramos que marco el usuario sobre capturas del
// arcade (X de mundo de pies). En todos el tope caminable SUBE con X (escalon en 1036 y
// diagonales en 830-880, 1603-1651 y 2488-2523): la pared es el borde de adelante.
static const PlayerWallSpan lvl21FlipSpans[4] = {
    { 830, 880 }, { 1021, 1049 }, { 1603, 1887 }, { 2488, 2559 }
};
// (15/11) Comentario de la comunidad (0.5.5): "en el nivel 2 hay lugares donde los enemigos deberian
// chocar con las paredes y deslizarse". Los tramos 3 y 4 llegaban solo hasta donde habia marcado la
// voltereta (1651 y 2523), pero la diagonal sigue: el tope caminable (lvl21WalkTop) sube con X desde
// 1560 hasta 1887 (de 207 a 543; desde 1888 es horizontal otra vez) y desde 2472 hasta el final del
// nivel (2559). Se extienden a toda la diagonal; el inicio queda donde estaba (1603 / 2488).
static s8 lvl21WallProbe(const Player* p, s16 feetX) {
    return playerWallBySpans(p, feetX, lvl21FlipSpans, 4, walkTopAt);
}
// (14/11) Las mismas paredes para los soldiers que salen volando (llave / muerte).
static bool lvl21EnemyWall(s16 frontX, s16 feetY) {
    return playerWallAtFront(frontX, feetY, lvl21FlipSpans, 4, walkTopAt);
}

// Calle (el piso de siempre). Una columna sin calle tiene top > bot.
static bool onStreet(s16 fx, s16 fy) {
    if (fx < 0 || fx >= LVL21_WORLD_W) return FALSE;
    return (fy >= walkTopAt(fx) && fy <= walkBotAt(fx));
}

static inline bool inPlatX(s16 fx) {
    return (fx >= LVL21_PLAT_X0 && fx <= LVL21_PLAT_X1);
}
static inline bool inPlatY(s16 fy) {
    return (fy >= LVL21_PLAT_Y0 && fy <= LVL21_PLAT_Y1);
}

// Que puede pisar/atravesar un personaje. 'air' = esta en el aire.
// Entre la cornisa y la calle hay ~78px de PARED (los portones): solo se
// pueden cruzar EN EL AIRE, que es lo que hace que a la plataforma haya que
// subir saltando y que bajarse sea dejarse caer.
static bool walkable(s16 fx, s16 fy, bool air) {
    if (onStreet(fx, fy)) return TRUE;
    if (!inPlatX(fx))     return FALSE;
    if (inPlatY(fy))      return TRUE;
    return (air && fy > LVL21_PLAT_Y1 && fy < walkTopAt(fx));
}

#define FOOT_DX  (PLAYER_SPRITE_W / 2)   // de x (borde del frame) al eje de los pies

static inline s16 absS16(s16 v) { return (v < 0) ? (s16)-v : v; }

// (19/09) Aca vivia streetFeetY(fx, seed), que devolvia una profundidad valida
// sorteada para la columna fx. La usaba SOLO el spawn al azar, que se saco al
// pasar a enemigos guionados. Si mas adelante hacen falta oleadas que entren
// por los costados, esta en el historial de git (commit del 19/09).

// Recorta una posicion al area caminable. Se llama DESPUES de update*, con la
// posicion que tenia antes: si el movimiento completo no entra, se prueba solo
// el eje X y despues solo el eje Y, de forma que caminar en diagonal contra el
// borde de la vereda "resbale" en vez de frenarse en seco.
// (25/09) Ademas de la tabla, las BASES de los parquimetros parados son
// solidas para el que camina (saltando se los pasa por arriba). Si el
// personaje YA estaba adentro de una base -- nacio ahi o lo empujo un golpe --
// se ignoran los parquimetros para dejarlo salir: clampToWalk revierte, no
// teletransporta, y sin esto quedaria clavado para siempre.
static bool canStep(s16 fx, s16 fy, bool air, bool ignoreMeters) {
    if (!walkable(fx, fy, air)) return FALSE;
    if (!air && !ignoreMeters && (metersBlock(fx, fy) || streetBlock(fx, fy))) return FALSE;
    return TRUE;
}

// (09/12) Ralentizaciones: ANTI-TRABA de showScene21. Es la busqueda que antes se hacia probando canStep(fx, y0 +- k, FALSE,
// TRUE) = walkable(fx, y, FALSE) para k = 2, 4 .. 40 (hasta 80 consultas por soldier trabado Y POR CUADRO, ~10% del cuadro en
// el 2-1). walkable() son solo dos intervalos de Y para una X dada: la calle [top, bot] y la cornisa [PLAT_Y0, PLAT_Y1] (si X
// esta en ella), asi que se resuelve con cuentas: menor k par >= 2 (hasta 40) con y0 + k adentro de algun intervalo y lo
// mismo con y0 - k; si empatan gana el de abajo (y0 + k, que se probaba primero). Devuelve el corrimiento (+-2 o +-3, el
// mismo que aplicaba el bucle) o 0 si no hay lane. Comprobado contra el bucle original con X de -50 a 2619 e Y de -60 a 399
// (1.228.200 casos, 0 diferencias).
static s16 lane21Search(s16 fx, s16 y0) {
    s16 lo[2], hi[2]; u8 n = 0;
    if (fx >= 0 && fx < LVL21_WORLD_W) {
        s16 t = walkTopAt(fx), b = walkBotAt(fx);
        if (t <= b) { lo[n] = t; hi[n] = b; n++; }
    }
    if (inPlatX(fx)) { lo[n] = LVL21_PLAT_Y0; hi[n] = LVL21_PLAT_Y1; n++; }
    s16 kPlus = 0x7FFF, kMinus = 0x7FFF;
    for (u8 j = 0; j < n; j++) {
        s16 kp = (s16)(lo[j] - y0); if (kp < 2) kp = 2; if (kp & 1) kp++;
        if (kp <= 40 && (s16)(y0 + kp) <= hi[j] && kp < kPlus) kPlus = kp;
        s16 km = (s16)(y0 - hi[j]); if (km < 2) km = 2; if (km & 1) km++;
        if (km <= 40 && (s16)(y0 - km) >= lo[j] && km < kMinus) kMinus = km;
    }
    if (kPlus == 0x7FFF && kMinus == 0x7FFF) return 0;
    if (kPlus <= kMinus) return (s16)((kPlus > 3) ? 3 : kPlus);
    return (s16)(-((kMinus > 3) ? 3 : kMinus));
}

static void clampToWalk(s16* px, s16* py, s16 prevX, s16 prevY,
                        s16 footDx, bool air) {
    // (26/11) Sin movimiento no hay nada que recortar (el soldier parado / atacando): el resultado seria
    // la misma posicion en todos los casos.
    if (*px == prevX && *py == prevY) return;
    // (26/11) Camino rapido: el paso completo vale sin mirar de donde venia (si el paso es valido con los
    // parquimetros/hidrantes en cuenta, tambien lo es ignorandolos). Antes se hacian SIEMPRE dos barridos
    // de metersBlock/streetBlock por soldier y por cuadro solo para calcular 'free'.
    if (canStep(*px + footDx, *py, air, FALSE)) return;
    bool free = air || metersBlock(prevX + footDx, prevY) || streetBlock(prevX + footDx, prevY);
    if (free && canStep(*px + footDx, *py, air, TRUE)) return;
    if (canStep(*px + footDx, prevY, air, free)) { *py = prevY; return; }
    if (canStep(prevX + footDx, *py, air, free)) { *px = prevX; return; }
    *px = prevX;
    *py = prevY;
}

// (12/11) "Cayendo de la cornisa/pared": desde que playerFallTo lo manda a la calle (porque se
// quedo corto, o se bajo de la cornisa) hasta que pisa la calle. Mientras dura, el carril (y) no
// puede volver a subir a la zona de pared: apretando ARRIBA en el aire el carril subia de nuevo
// unos px, el aterrizaje caia otra vez "adentro" de la pared (no es calle ni cornisa), playerFallTo
// lo volvia a mandar a la calle con otro saltito (PLAYER_DROP_HOP_Q) y asi, en bucle, "pequenos
// rebotes" hasta soltar ARRIBA. Reporte de Gustavo (salto medio a la cornisa quedandose corto).
static bool plFall[MAX_PLAYERS];
static bool plMount[MAX_PLAYERS];   // (19/11) subiendo a la cornisa (ver playerStepStreet)
#define LVL21_MOUNT_Z  8   // (19/11) altura minima para subir a la cornisa en el aire


// Un paso de jugador: recorte + entrada/salida de la cornisa.
// 'onPlat' entra con el estado del frame anterior y sale con el nuevo. k = indice del jugador.
static void playerStepStreet(Player* p, u8 k, s16 prevX, s16 prevY,
                             bool* onPlat, bool* wasAir) {
    bool air = isPlayerJumping(p);
    s16  fx  = p->x + FOOT_DX;

    // BAJARSE de la cornisa: caminando hacia abajo, o saliendose por un
    // costado. No se frena: se deja caer a la calle.
    if (*onPlat && !air && (p->y > LVL21_PLAT_Y1 || !inPlatX(fx))) {
        if (p->y < LVL21_PLAT_Y0) p->y = LVL21_PLAT_Y0;   // no deberia pasar
        playerFallTo(p, walkTopAt(fx));
        plFall[k] = TRUE;
        plMount[k] = FALSE;
        *onPlat = FALSE;
        *wasAir = TRUE;
        return;
    }

    // SUBIRSE: el tiron extra de los ultimos px, mientras se pide arriba.
    if (air && !plFall[k] && inPlatX(fx) && ((p->cpu ? cpuAllyHeld(p) : JOY_readJoypad(p->joyId)) & BUTTON_UP) &&
        p->y > LVL21_PLAT_Y1 && p->y <= LVL21_PLAT_Y1 + LVL21_LEDGE_ASSIST) {
        p->y -= LVL21_LEDGE_PULL;
        if (p->y < LVL21_PLAT_Y1) p->y = LVL21_PLAT_Y1;
    }

    clampToWalk(&p->x, &p->y, prevX, prevY, FOOT_DX, air);
    fx = p->x + FOOT_DX;

    // (19/11) REGLA DEL ARCADE (turtle_raise_floor): en el aire, el que entra a la pared desde la
    // calle con altura >= LVL21_MOUNT_Z (~8 px) SUBE a la cornisa; con menos altura la pared lo
    // frena como en el suelo. El salto SIGUE su arco (se ve la animacion entera) y apoya arriba
    // cuando la altura alcanza al piso de la cornisa o cuando empieza a caer. Antes el salto "a
    // medias" caia DENTRO de la pared y rebotaba a la calle.
    if (air && !plFall[k] && !*onPlat && !plMount[k] && inPlatX(fx) && p->y > LVL21_PLAT_Y1 &&
        walkTopAt(fx) <= walkBotAt(fx) && p->y < walkTopAt(fx) &&
        onStreet(prevX + FOOT_DX, prevY)) {
        if (p->jumpZ >= LVL21_MOUNT_Z) plMount[k] = TRUE;
        else p->y = prevY;                      // muy bajo: la pared lo frena
    }
    if (plMount[k]) {
        if (!air || plFall[k] || !inPlatX(fx) || p->y >= walkTopAt(fx)) {
            plMount[k] = FALSE;                 // aterrizo, se bajo o salio: reglas comunes
        } else {
            s16 dy = (p->y > LVL21_PLAT_Y1) ? (s16)(p->y - LVL21_PLAT_Y1) : 0;
            s16 nz = (s16)(p->jumpZ - dy);      // altura sobre la cornisa
            if (nz > 0 || p->jumpVq > 0) {      // ya llego (o empieza a caer): apoya arriba
                if (p->y > LVL21_PLAT_Y1) p->y = LVL21_PLAT_Y1;
                *onPlat = TRUE;
                if (nz > 0) {
                    p->jumpZ  = nz;
                    p->jumpZq = (s32)nz << PLAYER_JUMP_Q;
                } else {
                    p->jumpZ  = 0;
                    p->jumpZq = 0;
                    if (p->jumpVq < PLAYER_APEX_BAND_Q) p->jumpVq = PLAYER_APEX_BAND_Q;   // aterriza
                }
                plMount[k] = FALSE;
            }
        }
    }

    // (19/11) Saltando DESDE la cornisa: al pasar el borde de adelante en el aire cae a la calle
    // (no queda "dentro" de la pared para rebotar al aterrizar).
    if (air && *onPlat && p->y > LVL21_PLAT_Y1 && walkTopAt(fx) <= walkBotAt(fx)) {
        playerFallTo(p, walkTopAt(fx));
        plFall[k] = TRUE;
        *onPlat = FALSE;
    }

    // (12/11) Cayendo a la calle: el carril no vuelve a subir a la pared. Si el movimiento del
    // frame lo subio por encima del borde de la calle de esta columna, se lo devuelve ahi
    // (playerFallTo suma la diferencia a la altura: el sprite no pega un salto en pantalla).
    if (plFall[k] && air && walkTopAt(fx) <= walkBotAt(fx) && p->y < walkTopAt(fx))
        playerFallTo(p, walkTopAt(fx));

    // ATERRIZAJE: recien ahi se decide si quedo arriba o abajo.
    if (*wasAir && !air) {
        if (inPlatX(fx) && p->y <= LVL21_PLAT_Y1 + LVL21_LEDGE_SNAP &&
            p->y >= LVL21_PLAT_Y0) {
            if (p->y > LVL21_PLAT_Y1) p->y = LVL21_PLAT_Y1;
            *onPlat = TRUE;                 // clavo el salto en la cornisa
        } else {
            *onPlat = FALSE;
            if (!onStreet(fx, p->y)) {      // aterrizo contra los portones
                if (plFall[k]) {            // (04/12) venia cayendo y apreto ARRIBA justo al tocar: queda en la calle (sin otro rebote)
                    p->y = walkTopAt(fx);
                    plFall[k] = FALSE;
                } else {
                    playerFallTo(p, walkTopAt(fx));
                    plFall[k] = TRUE;       // (12/11) cae a la calle sin volver a subir
                }
            } else {
                plFall[k] = FALSE;          // piso la calle: se puede volver a intentar
            }
        }
    }
    *wasAir = isPlayerJumping(p);
}

// ---------------------------------------------------------------------------
// Bocas de tormenta: la tapa cerrada y el disparo del soldier
// ---------------------------------------------------------------------------
// La tapa cerrada existe SOLO mientras la boca esta cerca de camara. Son 12
// tiles cada una y con las distancias de la tabla nunca hay mas de dos armadas
// a la vez, pero igual no tiene sentido pagarlas durante todo el nivel.
// ---------------------------------------------------------------------------
// TV de la vidriera "ELECTRONICS" (26/09)
// ---------------------------------------------------------------------------
// Arte del proyecto del companero: 4 frames de 56x48 que tapan EXACTO la
// pantalla azul oscura del televisor del fondo (mundo 480,72; medido contra
// "Stage 2-_16_colors_v2.png"). April hablando y Shredder que interrumpe.
//
// Paleta: la propia del sprite, en PAL3. En el 2-1 esa linea es la del jefe,
// pero Bebop recien aparece al final (bebopSpawn carga la suya), y para
// entonces la tele quedo muy atras.
//
// VRAM: son 42 tiles de sprites (mas los 32 del globo) y el presupuesto del
// nivel esta hecho a la medida de 2 tortugas + 2 soldiers (ver SPR_initEx).
// (30/09) Ya no se reserva lugar para los soldiers ni la tele se
// suelta para dejarles lugar: MIENTRAS LA TELE ESTA PRENDIDA (o esperando
// prenderse) NO ENTRA NINGUN FOOT SOLDIER. Las bocas de tormenta y la cola del
// guion quedan en espera (tvHoldsSpawns) y retoman cuando la tele termina. La
// tele se prende en cuanto entran ella y su globo (sprVramFits: la medicion
// que no se engana con la VRAM partida, ver enemy.h).
//
// (27/09) UNA SOLA VEZ: la tele se prende cuando una tortuga (el
// centro de su cuerpo) llega a 2 tiles en X del televisor, pasa los 4 frames
// una vez (April, April, April, Shredder) y el sprite se suelta para siempre:
// queda la pantalla apagada del fondo. Si al llegar no hay VRAM, se prende
// en cuanto la haya (mientras siga en pantalla).
#define LVL21_TV_X       480
#define LVL21_TV_Y        72
#define LVL21_TV_W        56
#define LVL21_TV_MARGIN   32
#define LVL21_TV_NEAR     16      // 2 tiles en X desde el borde del televisor
#define LVL21_TV_FRAMES    4
// (27/09) Con VOZ: frames 0-2 (April) en ciclo mientras suena "Help me!" y
// frame 3 (Shredder) FIJO hasta que termina "Tonight I dine on turtle soup".
// Cada fase dura lo que su voice over (sale de los bytes del sample: rescomp
// los deja a 13300 Hz, 1 byte por muestra), no de XGM2_isPlayingPCM: si un
// SFX le pisa el canal, la tele y el globo siguen igual su tiempo.
// Los globos van ARRIBA de la tele, centrados en su pantalla (la cola de
// los dos PNG cae mas o menos en x=38 de 64).
#define LVL21_TV_APRIL_FRAMES 3
#define LVL21_TV_SHREDDER_F   3
#define LVL21_PCM_RATE     6650
#define LVL21_TVB_W           64
#define LVL21_TVB_H           32
#define LVL21_TVB_X   (LVL21_TV_X + LVL21_TV_W / 2 - 38)
#define LVL21_TVB_Y   (LVL21_TV_Y - LVL21_TVB_H + 4)   // pisa 4px el marco
// La tele queda pegada abajo del HUD (camY ~32 ahi), asi que el globo cae en
// la franja del HUD: va con prioridad ALTA (como los marcos) para que el
// texto del HUD en BG_A no lo atraviese, y por delante de todo en depth.
#define LVL21_TV_TICKS    30      // ticks por frame (el time del .res)

typedef enum { TV_OFF, TV_PENDING, TV_PLAYING, TV_DONE } TvState;
static Sprite* tvSpr;
static Sprite* tvBubble;        // globo de dialogo de la fase actual
static TvState tvState;
static u16     tvTick;
static u8      tvPhase;         // 0 = April ("Help me!"), 1 = Shredder
static u16     tvPhaseLen;      // frames que dura la fase (su voice over)

static u16 tvVoFrames(u32 bytes) {
    return (u16)((bytes * (IS_PAL_SYSTEM ? 50 : 60)) / LVL21_PCM_RATE + 1);
}

static void tvBubbleSet(const SpriteDefinition* def) {
    if (tvBubble) { SPR_releaseSprite(tvBubble); tvBubble = NULL; }
    if (def) {
        tvBubble = SPR_addSprite(def, 0, 0, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (tvBubble) SPR_setDepth(tvBubble, SPR_MIN_DEPTH);
    }
}

// Arranca una fase: globo + voice over. La voz va en CH3 (los SFX de a
// ratos), no en CH2: los golpes de las tortugas van ahi con prioridad 15 y
// si la tele se prende en plena pelea la cortarian a cada rato.
static void tvStartPhase(u8 phase) {
    tvPhase = phase;
    tvTick  = 0;
    if (phase == 0) {
        tvBubbleSet(LRES(tv_help_bubble));
        XGM2_playPCMEx(help_me_april_vo, sizeof(help_me_april_vo),
                       SOUND_PCM_CH2, 15, TRUE, FALSE);
        tvPhaseLen = tvVoFrames(sizeof(help_me_april_vo));
    } else {
        tvBubbleSet(LRES(tv_dine_bubble));
        XGM2_playPCMEx(dinne_turtle_vo, sizeof(dinne_turtle_vo),
                       SOUND_PCM_CH2, 15, TRUE, FALSE);
        tvPhaseLen = tvVoFrames(sizeof(dinne_turtle_vo));
    }
}

// ---------------------------------------------------------------------------
// GUION DE OLEADAS (03/10: sacado del VIDEO del arcade)
// ---------------------------------------------------------------------------
// Ademas de las bocas de tormenta, los soldiers entran por EVENTOS. Cada
// evento, al dispararse, encola sus pedidos de spawn en una FIFO (l21q); cada
// frame se sacan de la cola los que entran: tope de vivos (maxAlive), VRAM
// libre para su sheet y un lugar en el pool. Si no hay lugar, espera.
//
// (03/10) El guion es el del arcade: en gameplayARCADE/tmnt.avi (SCENE 2,
// frames 12073..22300) cada frame se ubico sobre el mapa del nivel (las
// coordenadas del PNG son las del mundo) y se anoto por donde y cuando entra
// cada soldier. En el arcade los soldiers llegan cuando la CAMARA se frena en
// ciertas X (oleadas); por eso casi todos los eventos se disparan por la X de
// la camara (borde izquierdo de la pantalla) donde el arcade se frenaba. 48
// soldiers en el arcade; aca 41 por eventos + 5 bocas de tormenta.
//
//   E1  al empezar: 2 morados caminando por la derecha + 1 que ROMPE LA VENTANA
//       del edificio (x 251) y cae pateando (frames 12128-12212).
//       (11/10) La ventana es la de (238,33) y ahora queda ROTA (street_2_1).
//   E2  sale el de la 1ra boca (por la espalda): 1 morado por la izquierda.
//   E3  tirador de dinamita de la puerta amarilla + 1 morado por la derecha
//       (camara 194, frames 13246-13280).
//   (11/12) PEDIDO DE GUSTAVO: el principio estaba sobrecargado (en Genesis Plus GX con 2 jugadores no
//   alcanzaban los sprites y el parquimetro golpeado y la tapa tirada no se dibujaban). Ahora va por fases:
//     1) E1 = el de la ventana + UN morado por la derecha (sin extras por dificultad).
//     2) Recien con esos dos liquidados (y la tortuga pasada la boca) sale el de la 1ra boca, y con el
//        E2 = 1 morado por la izquierda + 1 por la derecha (el otro de E1); E2 tambien frena la camara.
//     3) E3 (el tirador de dinamita) ya no sale por la X de la tortuga sino por la camara: cuando ella se
//        mueve y la puerta amarilla entra en cuadro (LVL21_TNT_CAM_X), y solo despues de la fase 2. Antes,
//        con la camara frenada por E1, la tortuga llegaba al borde derecho y la dinamita entraba volando
//        desde fuera de cuadro.
//   E4  sale el de la 2da boca: 2 morados por la izquierda + 1 por la derecha
//       (camara 246, frames 13812-13870).
//   E5  camara 300: 3 morados por la derecha (frames 14634-14690).
//   E6  2do tirador de dinamita, el del pilar al lado de la vidriera de la tele
//       (en el video sale ahi, x ~583-600).
//   E7  camara 394: 3 amarillos por la derecha (frames 14754-14878).
//   E8  despues de E7, al matar 3: 1 morado por la derecha.
//   E9  camara 513: 1 amarillo por cada costado (frames 15740-15812; la 3ra
//       boca de tormenta sale en la misma pasada).
//   E10 camara 662: 3 amarillos por la derecha (frames 16342-16372).
//   E11 camara 845: 2 amarillos por la derecha.
//   E12 camara 962: 2 morados por la CORNISA (frames 17434-17700).
//   E13 camara 1044: 1 morado por cada costado (la 4ta boca sale cerca).
//   E14 camara 1143: 2 morados mas por la cornisa (frames 18024-18034).
//   E15 camara 1394 (bajando por la esquina): 2 morados SALTAN de las ventanas
//       de la pared de la derecha + 1 amarillo por la izquierda (19016-19180).
//   E16 camara 1416: 1 amarillo por cada costado.
//   E17 camara 1451: 1 morado mas de las ventanas (frame 20086).
//   E18 camara 1496: 2 morados mas de las ventanas (frames 20372-20520).
//   E19 camara 1693: 2 amarillos por la derecha (frame 20822).
//   E20 camara 1925: 2 amarillos SALTAN de la cornisa de la pared (x 1982 y
//       2047, frames 21110-21170).
//
// (11/10) VIDEO NUEVO (el mismo recorrido recapturado: SCENE 2 desde 3:07, frame
// ~11134). Con la camara del arcade medida frame por frame se corrigieron los
// eventos de las VENTANAS, que antes salian de "alguna columna cerca del borde
// derecho": ahora cada soldier sale de SU ventana y la deja rota.
//   E15 camara 1370: morados por las ventanas Robodyne 1 y 2 (frames 17476 y
//       17488) + 1 amarillo por la izquierda.
//   E17 camara 1411: morado por la Robodyne 3 (17800) + amarillo por la
//       Robodyne 2, que ya estaba rota (18045).
//   E18 camara 1490: morados por las dos ventanas del edificio K (18207, 18231;
//       en el arcade la camara iba de 1463 a 1489). Con 1490 entran las dos en
//       pantalla a la vez, y el freno de la oleada clava la camara ahi.
//   E20 camara 1860: es el CARTEL. Los dos amarillos aparecen parados en su
//       andamio (centros x 1984 y 2050, pies a 479), el cartel se cae a la
//       vereda (19045) y ellos saltan a la calle.
//   E21 camara 2025: el de atras del taxi NO entra caminando: es un TERCER
//       tirador de dinamita. Se asoma por el borde izquierdo del taxi (centro
//       x 2205, pies a 536), tira el cartucho -- cae en (2222,586), frente al
//       taxi (explota en el 19641) -- y despues baja a pelear (19401-19671).
//   Ademas, fuera del guion de soldiers: la chica en skate cruza cuando la
//   camara llega a 1179 (16716). Ver street_2_1.c.
//   E21 camara 2129: 1 morado sale de atras del taxi (x ~2203, frame 21430).
//   (la 5ta boca, la del que tira la tapa, sale antes de Bebop, como antes)
// ---------------------------------------------------------------------------
typedef enum {
    L21K_WALK,        // entra caminando por un costado
    L21K_SOMERSAULT,  // voltereta (solo morado)
    L21K_WINDOW,      // (11/10) patada saltando de una VENTANA (arg: L21W_*) que queda rota
    L21K_TNT,         // tirador de dinamita (arg = 0 puerta amarilla, 1 pilar, 2 taxi)
    L21K_BALCONY,     // caminando por la cornisa, desde la derecha
    L21K_DROP,        // (03/10) cae pateando desde un punto FIJO (arg: l21Drops)
    L21K_POINT        // (03/10) aparece en un punto FIJO caminando (arg: l21Points)
} L21Kind;

#define L21_P  ENEMY_TYPE_FOOT_SOLDIER
#define L21_Y  ENEMY_TYPE_FOOT_SOLDIER_YELLOW

typedef struct {
    u8 type;     // L21_P / L21_Y
    u8 kind;     // L21Kind
    s8 side;     // +1 derecha, -1 izquierda (WALK/SOMERSAULT)
    u8 arg;      // TNT: cual tirador; DROP/POINT: indice en su tabla
} __attribute__((aligned(2))) L21Req;   // (11/12) par: dentro de L21Event (detras de 'n') quedaba en direccion impar


typedef struct { u8 n; L21Req r[6]; } L21Event;

// (03/10) Puntos fijos de caida (DROP): centro X y pies Y donde aterriza (mundo),
// altura desde la que cae y hacia donde mira.
typedef struct { s16 x, y, z; s8 dir; } L21Drop;
// (11/10) El 0 (la ventana del principio) paso a ser L21K_WINDOW. Los del
// cartel se corrigieron con el video: centros 1984 / 2050 y pies a 479 en el
// andamio -> 51 px por encima de su lane (530).
static const L21Drop l21Drops[] = {
    { 1984, 530, 51, +1 },   // 0: andamio del cartel, el de la izquierda
    { 2050, 530, 51, +1 },   // 1: idem, el de la derecha
};
// (03/10) Puntos fijos de aparicion caminando (POINT): centro X, pies Y, dir.
typedef struct { s16 x, y; s8 dir; } L21Point;
static const L21Point l21Points[] = {
    { 2203, 527, -1 },       // 0: sale de atras del taxi
};

#define R_(t, s) { t, L21K_WALK, s, 0 }
#define K_(t, k, a) { t, k, 1, a }
static const L21Event l21Ev[] = {
    /* E1  */ { 2, { K_(L21_P, L21K_WINDOW, L21W_FRONT), R_(L21_P, 1) } },   // (11/12) uno solo por la derecha
    /* E2  */ { 2, { R_(L21_P, -1), R_(L21_P, 1) } },                       // (11/12) + el 2do de E1
    /* E3  */ { 2, { K_(L21_P, L21K_TNT, 0), R_(L21_P, 1) } },
    /* E4  */ { 3, { R_(L21_P, -1), R_(L21_P, -1), R_(L21_P, 1) } },
    /* E5  */ { 3, { R_(L21_P, 1), R_(L21_P, 1), R_(L21_P, 1) } },
    /* E6  */ { 1, { K_(L21_P, L21K_TNT, 1) } },
    /* E7  */ { 3, { R_(L21_Y, 1), R_(L21_Y, 1), R_(L21_Y, 1) } },
    /* E8  */ { 1, { R_(L21_P, 1) } },
    /* E9  */ { 2, { R_(L21_Y, 1), R_(L21_Y, -1) } },
    /* E10 */ { 3, { R_(L21_Y, 1), R_(L21_Y, 1), R_(L21_Y, 1) } },
    /* E11 */ { 2, { R_(L21_Y, 1), R_(L21_Y, 1) } },
    /* E12 */ { 2, { K_(L21_P, L21K_BALCONY, 0), K_(L21_P, L21K_BALCONY, 0) } },
    /* E13 */ { 2, { R_(L21_P, -1), R_(L21_P, 1) } },
    /* E14 */ { 2, { K_(L21_P, L21K_BALCONY, 0), K_(L21_P, L21K_BALCONY, 0) } },
    /* E15 */ { 3, { K_(L21_P, L21K_WINDOW, L21W_ROBO_1), K_(L21_P, L21K_WINDOW, L21W_ROBO_2),
                     R_(L21_Y, -1) } },
    /* E16 */ { 2, { R_(L21_Y, 1), R_(L21_Y, -1) } },
    /* E17 */ { 2, { K_(L21_P, L21K_WINDOW, L21W_ROBO_3), K_(L21_Y, L21K_WINDOW, L21W_ROBO_2) } },
    /* E18 */ { 2, { K_(L21_P, L21K_WINDOW, L21W_K_1), K_(L21_P, L21K_WINDOW, L21W_K_2) } },
    /* E19 */ { 2, { R_(L21_Y, 1), R_(L21_Y, 1) } },
    /* E20 */ { 2, { K_(L21_Y, L21K_DROP, 0), K_(L21_Y, L21K_DROP, 1) } },
    /* E21 */ { 1, { K_(L21_P, L21K_TNT, 2) } },   // (11/10) tirador del taxi
};
#undef R_
#undef K_
enum { L21E1, L21E2, L21E3, L21E4, L21E5, L21E6, L21E7, L21E8, L21E9,
       L21E10, L21E11, L21E12, L21E13, L21E14, L21E15, L21E16, L21E17,
       L21E18, L21E19, L21E20, L21E21, L21E_COUNT };

// X de la CAMARA (borde izquierdo) que dispara cada evento: donde se frenaba
// la camara del arcade. 0 = lo dispara otra cosa (inicio, boca, dinamita,
// bajas). Ver el guion arriba.
//
// (03/10) Y como en el arcade, la camara se FRENA ahi: mientras queden
// soldiers de la oleada (en la cola o vivos) no avanza (l21HoldX). Los
// eventos marcados en l21EvHold frenan la camara donde esta al dispararse.
// Por seguridad (un soldier trabado en algun lado) se suelta sola a los
// LVL21_HOLD_MAX frames.
// (11/10) E15/E17/E18 (ventanas) y E20 (cartel) medidos en el video nuevo.
// (11/12) E3 (la dinamita de la puerta amarilla, centro x 371) por la camara: con 104 el tirador queda entero en
// cuadro (pantalla x ~267). Ademas espera la fase 2 (ver el barrido de eventos).
#define LVL21_TNT_CAM_X  104
static const s16 l21EvCamX[L21E_COUNT] = {
    0, 0, LVL21_TNT_CAM_X, 0, 300, 0, 394, 0, 513, 662, 845, 962, 1044, 1143,
    1370, 1416, 1411, 1490, 1693, 1860, 2025
};

// Eventos que frenan la camara (bit por evento). No frenan: E6 (2do tirador) ni E8 (refuerzo por bajas).
// (11/12) E2 (la fase 2 del principio) ahora si: la camara no avanza hasta liquidarla.
#define EVB(e) (1UL << (e))
static const u32 l21EvHold = ~(EVB(5) | EVB(7));
#undef EVB
#define LVL21_HOLD_MAX     3600   // 60 s

// El segundo tirador de dinamita: en el borde derecho del pilar de piedra de
// la vidriera de la tele (el pilar termina en x~578; a partir de x=592 la
// vereda se mete hacia adentro hasta y=123, frente a la tienda "JACK"). Se
// asoma desde ahi mirando a la izquierda y tira el cartucho con las mismas
// distancias que el de la puerta amarilla (-99 en X, +23 en profundidad), o
// sea que cae justo delante de la tele. Sin alto visual (el de la puerta
// amarilla sale del vano, este esta parado en la vereda).
#define LVL21_TNT2_CENTER_X  584   // (16/10) otros -8: el cuerpo arranca en el borde del pilar (x~574)
// (16/10) Con el centro en 584 los pies caen en la columna 73 de la tabla de
// limites (x 584..591), donde la vereda NO se mete: walkTop es 160, no 123.
// Parado en y=150 quedaba FUERA del area caminable y despues del tiro
// clampToWalk le rechazaba todos los pasos (trabado en la pared). Igual que
// el de la puerta amarilla y el del taxi: la lane REAL va adentro de la calle
// y lo que falta es alto VISUAL (jumpZ), que enemy.c baja a 0 despues del
// tiro. Se lo sigue viendo con los pies en 150 mientras tira.
#define LVL21_TNT2_FEET      150   // pies en pantalla mientras tira (visual)
#define LVL21_TNT2_Y         164   // lane real: walkTop 160 + 4
#define LVL21_TNT2_X        (LVL21_TNT2_CENTER_X - ENEMY_SPRITE_W_PURPLE / 2)
#define LVL21_TNT2_LAND_X   (LVL21_TNT2_CENTER_X - 99)
#define LVL21_TNT2_LAND_Y   (LVL21_TNT2_FEET + 23)
#define LVL21_TNT2_TRIG_X   (LVL21_TNT2_CENTER_X - 96)   // 504: pasando la tele

// (11/10) El TERCERO, el de atras del taxi (E21). Medido en el video: se
// asoma con los pies a y=536 y el cartucho cae en (2222,586). La calle en esa
// columna arranca en 544 (walkTop), asi que, igual que el de la puerta
// amarilla, la lane real va adentro de la calle y la diferencia es alto
// VISUAL (jumpZ): enemy.c lo baja a 0 despues del tiro y se ve "bajar" a la
// vereda. Mira hacia la izquierda (dir +1, ver LVL21_TNT_DIR).
#define LVL21_TNT3_CENTER_X 2213   // (11/10) +8: pegado al borde del taxi
#define LVL21_TNT3_FEET      536   // pies en pantalla (visual)
#define LVL21_TNT3_Y         548   // lane real: walkTop 544 + 4
#define LVL21_TNT3_X        (LVL21_TNT3_CENTER_X - ENEMY_SPRITE_W_PURPLE / 2)
#define LVL21_TNT3_LAND_X   2222
#define LVL21_TNT3_LAND_Y    586

// E8: soldiers muertos (despues de E7) que disparan al morado que sigue.
#define LVL21_E8_KILLS         3
// (11/10) Ventanas: el soldier aparece con los pies en el ALFEIZAR (unos px
// por encima del borde de abajo de la ventana) y cae pateando hasta su lane.
// La del frente cae en la lane de siempre (181); las de la pared en diagonal,
// al pie de la pared (walkTop de esa columna + LVL21_WINDOW_LANE_DY).
#define LVL21_WINDOW_SILL      6
#define LVL21_WINDOW_LANE_DY   6
#define LVL21_WINDOW_FRONT_Y 181
#define LVL21_WINDOW_HUD_Y    48   // pies minimos en pantalla (debajo del HUD)
// (11/10) La chica en skate entra cuando la camara llega aca (en el arcade se
// clava en 1179 y ahi aparece por la derecha).
#define LVL21_GIRL_CAM_X    1179

// Separacion entre dos entradas por el MISMO costado: si salieran en el mismo
// frame entrarian encimados.
#define LVL21_SIDE_GAP        40
// Lanes de entrada: porcentaje de la franja visible de la vereda en esa
// columna, rotando entre pedidos para que no entren en fila.
static const u8 l21LanePct[5] = { 50, 20, 80, 35, 65 };

// (26/11) 24 -> 32: potencia de 2 para indexar con "&" (el "%" 24 era una division larga por cada acceso).
#define L21Q_SIZE 32
static L21Req l21q[L21Q_SIZE];
static u8  l21qHead, l21qN;
static u32 l21Fired;                    // bit por evento disparado
static u8  l21LaneRot;
static u8  l21RetryCd;                  // (26/11) cuadros hasta reintentar la cola tras un fallo
#define L21_RETRY  5
static u8  l21SideGap[2];               // [0] izquierda, [1] derecha
static s16 l21HoldX;                    // (03/10) tope de la camara (-1 = libre)
static u16 l21HoldT;
static s16 l21CamNow;                   // camara al disparar (para el freno)

// (26/11) Menor X de camara entre los eventos por camara que faltan disparar: el barrido de eventos de cada
// cuadro (21 consultas de 32 bits con desplazamiento variable) solo corre cuando la camara ya lo alcanzo.
static s16 l21NextCamX;
static void l21NextCamCalc(void) {
    s16 m = 0x7FFF;
    for (u8 ev = 0; ev < L21E_COUNT; ev++)
        if (l21EvCamX[ev] && !(l21Fired & (1UL << ev)) && l21EvCamX[ev] < m) m = l21EvCamX[ev];
    l21NextCamX = m;
}

static void l21ScriptReset(void) {
    l21qHead = 0; l21qN = 0; l21Fired = 0; l21LaneRot = 0;
    l21SideGap[0] = l21SideGap[1] = 0; l21RetryCd = 0;
    l21HoldX = -1; l21HoldT = 0; l21CamNow = 0;
    l21NextCamCalc();
}

static bool l21Fire(u8 ev) {
    if (l21Fired & (1UL << ev)) return FALSE;
    l21Fired |= (1UL << ev);
    l21NextCamCalc();
    if (l21EvHold & (1UL << ev)) {          // la camara se frena aca
        l21HoldX = l21CamNow;
        l21HoldT = 0;
    }
    const L21Event* E = &l21Ev[ev];
    for (u8 k = 0; k < E->n && l21qN < L21Q_SIZE; k++) {
        l21q[(l21qHead + l21qN) & (L21Q_SIZE - 1)] = E->r[k];
        l21qN++;
    }
    // (20/10) Dificultad (difficulty.h): foot soldiers EXTRA, copias de los
    // que entran caminando o con voltereta por un costado (los de ventanas,
    // dinamita, cornisa y puntos fijos son unicos del guion).
    u8 walkers = 0;
    for (u8 k = 0; k < E->n; k++)
        if (E->r[k].kind == L21K_WALK || E->r[k].kind == L21K_SOMERSAULT) walkers++;
    u8 extra = (walkers && ev != L21E1) ? diffWaveExtra(walkers) : 0;   // (11/12) E1: uno solo por la derecha
    for (u8 k = 0; extra > 0 && l21qN < L21Q_SIZE; k++) {
        const L21Req* r = &E->r[k % E->n];
        if (r->kind != L21K_WALK && r->kind != L21K_SOMERSAULT) continue;
        l21q[(l21qHead + l21qN) & (L21Q_SIZE - 1)] = *r;
        l21qN++;
        extra--;
    }
    return TRUE;
}

static inline bool l21Done(u8 ev) { return (l21Fired & (1UL << ev)) != 0; }

// Lane de entrada en la columna fx: dentro de la calle Y de lo que se ve de
// ella (pies entre camY+110 y camY+214). -1 si la columna no sirve.
static s16 l21LaneAt(s16 fx, s16 camY) {
    if (fx < 0 || fx >= LVL21_WORLD_W) return -1;
    s16 lo = (s16)(walkTopAt(fx) + 4), hi = (s16)(walkBotAt(fx) - 4);
    if (lo < camY + 110) lo = (s16)(camY + 110);
    if (hi > camY + 214) hi = (s16)(camY + 214);
    if (hi < lo) return -1;
    return (s16)(lo + ((s32)(hi - lo) * l21LanePct[l21LaneRot % 5]) / 100);
}

// Un pedido -> un soldier en el slot 'e'. FALSE si no se pudo ubicar (queda
// en la cola y se reintenta).
static bool l21SpawnReq(Enemy* e, const L21Req* r, s16 camX, s16 camY,
                        bool* onPlat) {
    *onPlat = FALSE;
    switch (r->kind) {
    case L21K_TNT:
        if (r->arg == 0) {
            initEnemyTntSpawn(e, LVL21_TNT_X, LVL21_TNT_Y, LVL21_TNT_DIR, PAL2,
                              LVL21_TNT_LAND_X, LVL21_TNT_LAND_Y);
            // Alto del vano del portal: visual, igual que el escalon del 1-1.
            // enemy.c lo baja solo despues del lanzamiento.
            e->jumpZ = LVL21_TNT_Z;
        } else if (r->arg == 1) {
            initEnemyTntSpawn(e, LVL21_TNT2_X, LVL21_TNT2_Y, LVL21_TNT_DIR, PAL2,
                              LVL21_TNT2_LAND_X, LVL21_TNT2_LAND_Y);
            e->jumpZ = LVL21_TNT2_Y - LVL21_TNT2_FEET;   // (16/10) ver LVL21_TNT2_FEET
        } else {
            // (11/10) El del taxi.
            initEnemyTntSpawn(e, LVL21_TNT3_X, LVL21_TNT3_Y, LVL21_TNT_DIR, PAL2,
                              LVL21_TNT3_LAND_X, LVL21_TNT3_LAND_Y);
            e->jumpZ = LVL21_TNT3_Y - LVL21_TNT3_FEET;
        }
        return TRUE;

    case L21K_BALCONY: {
        // Por la cornisa desde el borde derecho (sin pasarse de su punta).
        s16 cx = (s16)(camX + SCREEN_PIXEL_WIDTH + ENEMY_SPRITE_W_PURPLE / 2);
        if (cx > LVL21_PLAT_X1 - 8) cx = LVL21_PLAT_X1 - 8;
        if (cx < LVL21_PLAT_X0 + 8) return FALSE;
        initEnemyWalkInSpawn(e, (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2),
                             LVL21_PLAT_Y1, -1, PAL2, r->type);
        *onPlat = TRUE;
        return TRUE;
    }

    case L21K_WINDOW: {
        // (11/10) Sale de SU ventana (street_2_1: posiciones medidas en el
        // video) y la deja rota. Espera en la cola hasta que la ventana se vea
        // entera debajo del HUD, asi siempre se lo ve saltar.
        u8 w = r->arg;
        s16 wx, wy, ww, wh;
        streetWindowRect(w, &wx, &wy, &ww, &wh);
        if (wx < camX) {
            // Red de seguridad: la camara ya paso la ventana (nunca vuelve)
            // -> entra caminando por la derecha, para no trabar la oleada.
            L21Req alt = *r;
            alt.kind = L21K_WALK;
            alt.side = 1;
            return l21SpawnReq(e, &alt, camX, camY, onPlat);
        }
        if (!streetWindowVisible(w, camX, camY)) return FALSE;
        s16 cx = (s16)(wx + ww / 2);
        s16 y;
        if (w == L21W_FRONT) {
            y = LVL21_WINDOW_FRONT_Y;
        } else {
            // Pie de la pared debajo de la ventana. Si esa columna justo no
            // tiene calle, se busca la mas cercana hacia la izquierda.
            s16 top = walkTopAt(cx), bot = walkBotAt(cx);
            for (u8 t = 0; t < 8 && top > bot; t++) {
                cx = (s16)(cx - 4);
                top = walkTopAt(cx); bot = walkBotAt(cx);
            }
            if (top > bot) return FALSE;
            y = (s16)(top + LVL21_WINDOW_LANE_DY);
            if (y > bot - 4) y = (s16)(bot - 4);
        }
        // Pies en el alfeizar; si la ventana ya quedo detras del HUD, justo
        // debajo de el.
        s16 feet = (s16)(wy + wh - LVL21_WINDOW_SILL);
        if (feet < camY + LVL21_WINDOW_HUD_Y) feet = (s16)(camY + LVL21_WINDOW_HUD_Y);
        s16 z = (s16)(y - feet);
        if (z < 0) z = 0;
        // (02/12) La ventana de FRENTE (la del principio) se cruza sin patada; las de la diagonal, con patada.
        if (w == L21W_FRONT) initEnemyFrontWindowSpawn(e, (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2), y, -1, PAL2, r->type);
        else                 initEnemyKickSpawn(e, (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2), y, -1, PAL2, r->type);
        e->jumpZ   = z;
        e->jumpZq  = (s32)z << 8;
        e->jumpVel = 0;
        streetBreakWindow(w);
        return TRUE;
    }

    case L21K_DROP: {
        // (03/10) Cae pateando desde un punto fijo (ventana / cornisa): la
        // misma entrada que L21K_WINDOW, pero en la X y altura de la tabla.
        const L21Drop* d = &l21Drops[r->arg];
        s16 top = walkTopAt(d->x), bot = walkBotAt(d->x);
        s16 y = d->y;
        if (y < top + 4) y = (s16)(top + 4);
        if (y > bot - 4) y = (s16)(bot - 4);
        // (13/11) Los del andamio del cartel: agachados (cuadro 1 de la fila del salto) mientras el cartel
        // cae y despues saltan y aterrizan con esa misma fila (antes: la patada, que en el amarillo es la
        // fila de guardia, y se quedaba flotando en el aire).
        initEnemyScaffoldDropSpawn(e, (s16)(d->x - ENEMY_SPRITE_W_PURPLE / 2), y, d->dir, PAL2, r->type, d->z);
        return TRUE;
    }

    case L21K_POINT: {
        // (03/10) Aparece en un punto fijo y camina hacia adentro (el de
        // atras del taxi).
        const L21Point* pt = &l21Points[r->arg];
        s16 top = walkTopAt(pt->x), bot = walkBotAt(pt->x);
        s16 y = pt->y;
        if (y < top + 4) y = (s16)(top + 4);
        if (y > bot - 4) y = (s16)(bot - 4);
        initEnemyWalkInSpawn(e, (s16)(pt->x - ENEMY_SPRITE_W_PURPLE / 2), y, pt->dir,
                             PAL2, r->type);
        return TRUE;
    }

    default: {   // WALK / SOMERSAULT por un costado
        s16 w  = ENEMY_SPRITE_W_PURPLE;           // morado y amarillo: 64
        s16 fx = (r->side > 0) ? (s16)(camX + SCREEN_PIXEL_WIDTH + w / 2)
                               : (s16)(camX - w / 2);
        s16 y = -1;
        for (u8 t = 0; t < 16 && y < 0; t++) {    // columna sin calle: adentro
            y = l21LaneAt(fx, camY);
            if (y < 0) fx = (s16)(fx - r->side * 8);
        }
        if (y < 0) return FALSE;
        s8 dir = (s8)-r->side;
        if (r->kind == L21K_SOMERSAULT)
            initEnemySomersaultSpawn(e, (s16)(fx - w / 2), y, dir, PAL2, r->type);
        else
            initEnemyWalkInSpawn(e, (s16)(fx - w / 2), y, dir, PAL2, r->type);
        return TRUE;
    }
    }
}

// Suelta la tele y su globo (al terminar, o al salir del nivel).
static void tvRelease(void) {
    if (tvSpr) { SPR_releaseSprite(tvSpr); tvSpr = NULL; }
    tvBubbleSet(NULL);
}

// (30/09) Tele esperando prenderse o prendida: no entra ningun soldier.
static inline bool tvHoldsSpawns(void) {
    return tvState == TV_PENDING || tvState == TV_PLAYING;
}

static void tvUpdate(Player** pls, u8 nPl, s16 camX, s16 camY, bool allow) {
    if (tvState == TV_DONE) return;
    s16 sx = (s16)(LVL21_TV_X - camX);

    // Disparo: alguna tortuga en juego a 2 tiles (o menos) del televisor.
    if (tvState == TV_OFF) {
        for (u8 k = 0; k < nPl; k++) {
            if (isPlayerGameOver(pls[k])) continue;
            s16 cx = (s16)(pls[k]->x + PLAYER_SPRITE_W / 2);
            if (cx >= LVL21_TV_X - LVL21_TV_NEAR &&
                cx <= LVL21_TV_X + LVL21_TV_W + LVL21_TV_NEAR) {
                tvState = TV_PENDING;
                break;
            }
        }
    }

    if (tvState == TV_PENDING) {
        bool onScreen = sx > -(LVL21_TV_W + LVL21_TV_MARGIN) &&
                        sx < (s16)(SCREEN_PIXEL_WIDTH + LVL21_TV_MARGIN);
        if (!allow || !onScreen) { tvState = TV_DONE; return; }   // se la perdio
        u16 need = tv_april.maxNumTile + LRES(tv_help_bubble)->maxNumTile;
        if (SPR_getFreeVRAM() >= need && sprVramFits(tv_april.maxNumTile)) {
            tvSpr = SPR_addSprite(&tv_april, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (tvSpr) {
                SPR_setDepth(tvSpr, SPR_MAX_DEPTH);
                SPR_setAutoAnimation(tvSpr, FALSE);     // los frames van a mano
                SPR_setAnimAndFrame(tvSpr, 0, 0);
                tvState = TV_PLAYING;
                tvStartPhase(0);
            }
        }
    }

    if (tvState == TV_PLAYING) {
        if (!tvSpr) { tvState = TV_DONE; return; }
        if (tvTick >= tvPhaseLen) {
            if (tvPhase == 0) tvStartPhase(1);          // "Help me!" termino
            else {                                      // termino todo: se va
                tvRelease();
                tvState = TV_DONE;
                return;
            }
        }
        u16 f = (tvPhase == 0)
              ? (u16)((tvTick / LVL21_TV_TICKS) % LVL21_TV_APRIL_FRAMES)
              : LVL21_TV_SHREDDER_F;
        SPR_setFrame(tvSpr, (s16)f);
        tvTick++;
        // La secuencia sigue aunque la tortuga se aleje y la tele salga de
        // camara (la voz no se corta). Fuera de pantalla se OCULTAN: sin eso
        // una X muy negativa da la vuelta en la VDP (x & 511) y el sprite
        // asomaba por el borde derecho.
        bool tvVis = (sx > -LVL21_TV_W) && (sx < SCREEN_PIXEL_WIDTH);
        SPR_setVisibility(tvSpr, tvVis ? VISIBLE : HIDDEN);
        SPR_setPosition(tvSpr, sx, (s16)(LVL21_TV_Y - camY));
        if (tvBubble) {
            s16 bx = (s16)(LVL21_TVB_X - camX);
            s16 by = (s16)(LVL21_TVB_Y - camY);
            if (by < 0) by = 0;
            bool bVis = (bx > -LVL21_TVB_W) && (bx < SCREEN_PIXEL_WIDTH);
            SPR_setVisibility(tvBubble, bVis ? VISIBLE : HIDDEN);
            SPR_setPosition(tvBubble, bx, by);
        }
    }
}

static void mhReset(void) {
    for (u16 i = 0; i < LVL21_MANHOLES; i++) {
        mhState[i] = MH_DORMANT;
        mhLid[i]   = NULL;
    }
}

static void mhReleaseLid(u16 i) {
    if (mhLid[i]) SPR_releaseSprite(mhLid[i]);
    mhLid[i] = NULL;
}

static void mhReleaseAll(void) {
    for (u16 i = 0; i < LVL21_MANHOLES; i++) mhReleaseLid(i);
}

// Crea / mueve / libera las tapas cerradas segun donde esta la camara.
static void mhUpdateLids(s16 camX, s16 camY) {
    for (u16 i = 0; i < LVL21_MANHOLES; i++) {
        if (mhState[i] == MH_DONE) { mhReleaseLid(i); continue; }   // (11/12) PENDING: la tapa sigue en el piso

        s16 sx = (s16)(manholes[i].holeX - camX);
        bool cerca = (sx > -(LID_W / 2 + LVL21_MANHOLE_ARM_MARGIN)) &&
                     (sx <  (s16)(SCREEN_PIXEL_WIDTH + LID_W / 2
                                  + LVL21_MANHOLE_ARM_MARGIN));
        if (!cerca) { mhReleaseLid(i); continue; }

        if (!mhLid[i])
            mhLid[i] = SPR_addSprite(&lid_sprite, 0, 0,
                                     TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!mhLid[i]) continue;     // sin VRAM: se ve la boca abierta, nada mas

        SPR_setPosition(mhLid[i], (s16)(sx - LID_W / 2),
                        (s16)(manholes[i].holeY - LID_H / 2 - camY));
        // Esta EN EL PISO: que cualquier cosa que pise la misma lane le pase
        // por encima (depth mayor = mas atras).
        SPR_setDepth(mhLid[i],
                     (s16)(-(manholes[i].holeY + LVL21_MANHOLE_DY) + 2));
    }
}

// ---------------------------------------------------------------------------
// DIALOGO CON BEBOP (11/10)
// ---------------------------------------------------------------------------
// En el video (frames 20212-20543): Bebop aterriza y a los 13 frames dice
// "You're dead, shell-brain"; la tortuga contesta "They aint getting any
// prettier!" y Bebop cierra con "Watch your mouth, slime ball!!". Cada frase
// arranca 17 frames despues de que termina la VOZ de la anterior, y el globo
// queda lo que en el video (63 / 95 / 61 frames). Globo de Bebop arriba de su
// cabeza; el de la tortuga arriba de la tortuga en juego mas cercana a el.
// Sigue peleando mientras hablan (como en el arcade). Las voces van en CH3.
// Espera a que termine el grito de entrada (bossVoActive) para no pisarlo.
#define L21_DLG_START      13
#define L21_DLG_GAP        17
#define L21_DLG_HEAD       112   // de los pies al borde de abajo del globo (Bebop)
#define L21_DLG_HEAD_PL     96   // idem, tortuga
#define L21_DLG_MIN_Y      34

typedef struct {
    const SpriteDefinition* bub;
    const u8* vo;
    u32       len;
    u8        turtle;     // 0 = lo dice Bebop, 1 = la tortuga
    u8        tailX;      // X de la cola dentro del globo
    u8        w;
    u16       show;       // frames con el globo
} L21Line;

#define L21_DLG_LINES 3
static u8      dlgLine;        // proxima frase (L21_DLG_LINES = terminado)
static u16     dlgT;           // frames desde que arranco la frase actual
static bool    dlgOn;          // hay frase en curso
static u16     dlgWait;        // espera antes de la primera
static Sprite* dlgBub;

static void dlgReset(void) {
    dlgLine = 0; dlgT = 0; dlgOn = FALSE; dlgWait = L21_DLG_START; dlgBub = NULL;
}

static void dlgBubOff(void) {
    if (dlgBub) { SPR_releaseSprite(dlgBub); dlgBub = NULL; }
}

static void dlgUpdate(const Bebop* b, Player** pls, u8 nPl, s16 camX, s16 camY) {
    LSTATIC const L21Line lines[L21_DLG_LINES] = {     // (16/12) LSTATIC: los globos dependen del idioma (LRES)
        { LRES(youre_dead_bubble),   youre_dead_vo,      sizeof(youre_dead_vo),      0, 39, 64, 63 },
        { LRES(any_prettier_bubble), any_prettier_vo,    sizeof(any_prettier_vo),    1, 71, 96, 95 },
        { LRES(watch_mouth_bubble),  shut_your_mouth_vo, sizeof(shut_your_mouth_vo), 0, 71, 96, 61 },
    };
    // Bebop muerto o fuera: se corta.
    if (b->state == BEBOP_DEAD || b->state == BEBOP_GONE || b->state == BEBOP_INACTIVE) {
        dlgBubOff();
        dlgLine = L21_DLG_LINES; dlgOn = FALSE;
        return;
    }
    if (dlgLine >= L21_DLG_LINES && !dlgOn) return;
    // Recien con Bebop en la calle y el grito de entrada terminado.
    if (b->state == BEBOP_FALL || b->state == BEBOP_ON_CAR || b->state == BEBOP_JUMP_DOWN) return;
    if (bossVoActive()) return;

    if (!dlgOn) {
        if (dlgWait > 0) { dlgWait--; return; }
        const L21Line* L = &lines[dlgLine];
        dlgBubOff();
        dlgBub = SPR_addSprite(L->bub, 0, 0, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (dlgBub) SPR_setDepth(dlgBub, SPR_MIN_DEPTH);
        XGM2_playPCMEx(L->vo, L->len, SOUND_PCM_CH2, 15, TRUE, FALSE);
        dlgOn = TRUE;
        dlgT  = 0;
    }
    const L21Line* L = &lines[dlgLine];
    dlgT++;
    u16 show = L->show;
#if TMNT_LANG == TMNT_LANG_ES
    // (06/12) Voces en espanol de Bebop (estas_muerto / cuida_tu_boca_baboso): el globo no se va antes de que termine la voz.
    { u16 vf = tvVoFrames(L->len); if (show < vf) show = vf; }
#endif
    if (dlgBub && dlgT >= show) dlgBubOff();
    if (dlgT >= tvVoFrames(L->len) + L21_DLG_GAP) {      // termino la voz + pausa
        dlgBubOff();
        dlgOn = FALSE;
        dlgLine++;
        dlgWait = 0;
        return;
    }
    if (!dlgBub) return;
    // Quien habla: Bebop o la tortuga en juego mas cercana a el.
    s16 cx, top;
    s16 bcx = (s16)(b->x + BEBOP_FRAME_W / 2);
    if (L->turtle) {
        Player* best = NULL;
        for (u8 k = 0; k < nPl; k++) {
            if (isPlayerGameOver(pls[k])) continue;
            if (!best || abs(pls[k]->x + PLAYER_SPRITE_W / 2 - bcx) <
                         abs(best->x + PLAYER_SPRITE_W / 2 - bcx)) best = pls[k];
        }
        if (!best) best = pls[0];
        cx  = (s16)(best->x + PLAYER_SPRITE_W / 2);
        top = (s16)(best->y - playerDrawZ(best) - L21_DLG_HEAD_PL);
    } else {
        cx  = bcx;
        top = (s16)(b->y - b->z - L21_DLG_HEAD);
    }
    s16 bx = (s16)(cx - L->tailX - camX);
    s16 by = (s16)(top - LVL21_TVB_H - camY);
    if (bx < 0) bx = 0;
    if (bx > SCREEN_PIXEL_WIDTH - L->w) bx = (s16)(SCREEN_PIXEL_WIDTH - L->w);
    if (by < L21_DLG_MIN_Y) by = L21_DLG_MIN_Y;
    SPR_setPosition(dlgBub, bx, by);
}

// ---------------------------------------------------------------------------
// Salida por la alcantarilla (11/10): ver LVL21_OUT_*
// ---------------------------------------------------------------------------
typedef enum { OUT_WAIT = 0, OUT_CHEER, OUT_WALK, OUT_READY, OUT_JUMP, OUT_SINK, OUT_GONE } OutState;
static u8 outSt[MAX_PLAYERS];

static void lvl21OutroStart(u8 nPl) {
    for (u8 k = 0; k < MAX_PLAYERS; k++) outSt[k] = (k < nPl) ? OUT_WAIT : OUT_GONE;
    // La boca del final queda DESTAPADA (si el soldier no llego a salir, la
    // tapa cerrada se va igual: las tortugas se tiran adentro).
    mhState[LVL21_OUT_HOLE] = MH_DONE;
    mhReleaseLid(LVL21_OUT_HOLE);
}

// (29/11) El jingle de nivel completado (music_scene_clear) suena APENAS termina el "Cowabunga!" (solo Mega Mode,
// que es donde hay festejo), no despues de que la ultima tortuga se hunde. clearEarlyT cuenta los frames desde que
// arranco, para que el cierre de la escena no lo pise ni lo alargue.
static bool clearEarly = FALSE;
static u16  clearEarlyT = 0;

static void lvl21ClearJingleEarly(void) {
    if (clearEarly || dificultad == DIFICULTAD_ARCADE) return;
    clearEarly = TRUE;
    clearEarlyT = 0;
    XGM2_stop();
    XGM2_setLoopNumber(0);   // SIEMPRE antes del play (el driver latchea los loops en el play)
    playMusicVol(music_scene_clear, VOL_MUSIC_SCENE_CLEAR);
}

// Un frame de la salida. Devuelve TRUE cuando ya no queda ninguna tortuga.
static bool lvl21OutroStep(Player** pls, u8 nPl, bool* onPlat, bool* wasAir) {
    if (clearEarly && clearEarlyT < 0xFFFF) clearEarlyT++;
    const s16 hx = manholes[LVL21_OUT_HOLE].holeX;
    const s16 hy = manholes[LVL21_OUT_HOLE].holeY;
    bool busy = FALSE;                     // alguna saltando o hundiendose
    for (u8 k = 0; k < nPl; k++)
        if (outSt[k] == OUT_JUMP || outSt[k] == OUT_SINK) busy = TRUE;

    bool allGone = TRUE;
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (outSt[k] != OUT_GONE && isPlayerGameOver(p)) outSt[k] = OUT_GONE;

        switch (outSt[k]) {
        case OUT_WAIT:
            // Primero termina lo que estaba haciendo (un golpe, un salto, la
            // trampa del pozo, levantarse de un derribo...).
            if (playerInManhole(p)) { playerManholeStep(p); break; }
            if ((p->state == STATE_IDLE || p->state == STATE_WALKING) && !onPlat[k]) {
                playerCheerStart(p);               // (17/11) gano: salto de alegria + Cowabunga antes de tirarse
                outSt[k] = OUT_CHEER;
            } else {
                s16 px = p->x, py = p->y;
                updatePlayer(p);
                playerStepStreet(p, k, px, py, &onPlat[k], &wasAir[k]);
            }
            break;

        case OUT_CHEER:
            if (playerCheerStep(p)) {
                outSt[k] = OUT_WALK;
                lvl21ClearJingleEarly();           // (29/11) termino el Cowabunga: suena el jingle de nivel completado
            }
            break;

        case OUT_WALK: {
            s16 fx = (s16)(p->x + FOOT_DX);
            if (absS16((s16)(fx - hx)) <= LVL21_OUT_RANGE_X &&
                absS16((s16)(p->y - hy)) <= LVL21_OUT_RANGE_Y) {
                outSt[k] = OUT_READY;              // ya esta cerca: salta de ahi
                playerCutsceneStand(p);
                break;
            }
            // Lejos: camina hasta el punto de salto de SU lado del agujero.
            s16 side = (fx <= hx) ? -1 : 1;
            if (playerCutsceneWalkTo(p, (s16)(hx + side * LVL21_OUT_DX - FOOT_DX),
                                     (s16)(hy - LVL21_OUT_DY)))
                outSt[k] = OUT_READY;
            break;
        }

        case OUT_READY:
            if (!busy) {
                playerExitJumpStart(p, (s16)(hx - FOOT_DX), (s16)(hy + LVL21_OUT_LAND_DY),
                                    LVL21_OUT_JUMP_F, PLAYER_EXIT_JUMP_PEAK);
                outSt[k] = OUT_JUMP;
                busy = TRUE;
            } else {
                playerCutsceneStand(p);            // espera su turno
            }
            break;

        case OUT_JUMP:
            if (playerExitJumpStep(p)) {
                playerManholeEnter(p);
                outSt[k] = OUT_SINK;
            }
            break;

        case OUT_SINK:
            playerManholeStep(p);
            if (playerManholeGone(p)) {
                if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
                outSt[k] = OUT_GONE;
            }
            break;

        default:
            break;
        }
        if (outSt[k] != OUT_GONE) allGone = FALSE;
    }
    return allGone;
}

// ===========================================================================
// La escena
// ===========================================================================
SceneId showScene21() {
    clearScene();

    // (27/09) Cola de DMA mas larga, como en la version de Ray (stInit en su
    // scenes.c): con la cola por defecto (80) el goteo del fondo + los sprites
    // + el scroll pueden llenarla, y lo que no entra se DESCARTA (tiles que no
    // llegan). Cambiar el tamano vacia la cola: va antes de encolar nada.
    DMA_setMaxQueueSize(192);

    // Presupuesto de VRAM de sprites. Con planos de 64x32 el area de usuario va
    // de TILE_USER_INDEX (16) a TILE_FONT_INDEX (1440); de ahi salen, en este
    // orden, las barras de vida del HUD, el ring del fondo y, al final, los
    // sprites. (17/09) La cuenta se hace ACA con los propios #define en vez de
    // estar escrita a mano: cuando el HUD paso de 8 a 10 tiles por jugador el
    // numero fijo (616) se quedo viejo y el ring del fondo y el motor de
    // sprites se pisaban 12 tiles.
    //
    //   (18/12: el ring pasa de 832 a LVL21_RING_TILES = 784 -> 48 tiles mas para sprites; ver tools/gen_level2_1_bg.py)
    //   2 jugadores: 1440 - 16 - 20 - 832 = 572
    //   4 jugadores: 1440 - 16 - 40 - 832 = 552
    //
    // (15/11) Medido con rescomp (maxNumTile): tortuga 64, soldier 53-62, los 2
    // retratos del continue 16 cada uno, el televisor 42 + globo 32, ventanas 50,
    // hidrante 22, skategirl 42, parquimetros 21. Con 572 entran 2 tortugas
    // (128) + retratos (32) + 3 soldiers (168) + los props de una pantalla (~160).
    // Antes estaba en 768 de ring / 636 de sprites con las cuentas viejas (169
    // por tortuga, 80 por morado).
    const u16 hudTiles = (u16)(2 * HUD_VRAM_PER_PLAYER);
    SPR_initEx((u16)(TILE_FONT_INDEX - (TILE_USER_INDEX + hudTiles
                                        + LVL21_RING_TILES)));

    VDP_setScreenWidth320();
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setBackgroundColor(0);
    VDP_clearPlane(BG_A, TRUE);

    // (15/09) N jugadores (1..4), igual que scenes.c. Este modulo se habia
    // quedado en 2 y por eso el modo de 4 "se volvia de dos" al entrar acá.
    u8   nPl = numJugadores();
    bool dosJugadores = (nPl >= 2);

    s16 cameraX = LVL21_CAM_START_X;
    s16 cameraY = LVL21_CAM_Y_MIN;

    // El fondo arranca despues de los tiles reservados al HUD (las dos barras
    // de vida). clearScene dejo las paletas en negro, asi que todo el setup
    // pasa invisible y la escena se revela con un fade al final.
    u16 hudVram = TILE_USER_INDEX;
    // Un bloque de barra POR JUGADOR (minimo 2, para que con 1-2 jugadores el
    // fondo arranque exactamente donde arrancaba antes).
    u16 barBlocks = (u16)2 * HUD_VRAM_PER_PLAYER;
    u16 bgVram  = TILE_USER_INDEX + barBlocks;
    lvl21BgInit(bgVram, cameraX, cameraY);

    // (18/12) HUD compacto (-28 tiles de VRAM de sprites, ver hudCompact en hud.h): menos desfragmentaciones (cada una sube de golpe los
    // tiles de todos los sprites = tiron) y sin cuellos de VRAM con CPU/2P. clearScene lo vuelve a FALSE al salir.
    hudCompact = TRUE;
    hudInit();

    // (01/12) Pool compartido en RAM fija, no en la pila (ver scene_players.h): 672 B menos de pila.
    memset(scenePlayers, 0, sizeof(scenePlayers));
    Player* pls[MAX_PLAYERS] = { &scenePlayers[0], &scenePlayers[1] };
    // Estado de la cornisa por jugador: si esta parado arriba y si venia del
    // aire (para detectar el frame del aterrizaje).
    bool plOnPlat[MAX_PLAYERS] = { FALSE, FALSE };
    bool plWasAir[MAX_PLAYERS] = { FALSE, FALSE };
    for (u8 k = 0; k < MAX_PLAYERS; k++) { plFall[k] = FALSE; plMount[k] = FALSE; }   // (12/11)
    for (u8 k = 0; k < nPl; k++) {
        // La calle no es un pasillo recto: al motor se le da la franja de
        // profundidad COMPLETA (la cornisa incluida) y el recorte fino lo hace
        // clampToWalk() contra la tabla de limites. Todos nacen en la misma
        // X y en distinta lane (ver START_P*_Y).
        static const s16 startY[MAX_PLAYERS] = {
            START_P1_Y, START_P2_Y };
        initPlayer(pls[k], playerChar(k), playerJoy(k), PAL1,
                   START_P1_X, startY[k]);
        setPlayerLane(pls[k], LVL21_WALK_Y_MIN, LVL21_WALK_Y_MAX);
        setPlayerEndWall(pls[k], 0, 0);           // este nivel no tiene pared diagonal
        setPlayerRightBound(pls[k], cameraX + SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
        setPlayerLeftBound(pls[k], cameraX);
        setPlayerCamera(pls[k], cameraX);
        playerDropIn(pls[k], (s16)(LVL21_DROP_Z + k * LVL21_DROP_STAGGER));
    }
    playerSetWallProbe(lvl21WallProbe);   // (14/11) voltereta contra la pared
    enemySetWallProbe(lvl21EnemyWall);    // (14/11) y los soldiers contra la misma pared
    u16 dropTicks = LVL21_DROP_TICKS;

    VDP_loadFont(LRESLAT(hud_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL1);

    p2JoinReset();   // (17/09) invitacion "PUSH START" en el marco vacio del P2
    static HudPlayer huds[MAX_PLAYERS];
    // (26/09) CONTINUE? por jugador, igual que en el 1-1 y el 1-2. Antes el
    // 2-1 no tenia: el que se quedaba sin vidas quedaba tirado para siempre
    // y, si caian todos, el nivel no terminaba nunca.
    static ContPlayer conts[MAX_PLAYERS];
    contResetAll(conts);
    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    bool allOut = FALSE;
    for (u8 k = 0; k < nPl; k++)
        hudPlayerInit(&huds[k], pls[k], hudPlayerCol(k),
                      (u16)(hudVram + k * HUD_VRAM_PER_PLAYER));

    // --- Foot soldiers (provisorio: spawn al azar, sin oleadas guionadas) ---
    resetEnemyAI(cantidadJugadores);
    // static, no en el stack: 8 Enemy son ~1KB y esta funcion ya tiene dos
    // Player y dos HudPlayer encima.
    Enemy* const enemies = enemyPoolAcquire();   // (25/11) pool COMPARTIDO: antes 5 x 1136 B de BSS permanente (heap)
    // Cornisa: mismo estado que los jugadores, mas la trepada en curso
    // (0 = en el piso o ya arriba; >0 = subiendo; <0 = bajando).
    static bool eOnPlat[MAX_ENEMIES];
    static s8   eClimb[MAX_ENEMIES];
    static u8   eStuck[MAX_ENEMIES];     // (14/11) frames seguidos pegado a una pared (ver ANTI-TRABA)
    static u8   eClimbT[MAX_ENEMIES];    // (03/12) cuadros de la trepada en curso
    static u8   eClimbN[MAX_ENEMIES];    // (03/12) cuadros que dura (0 = sin calcular / sin trepada)
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].state  = ENEMY_STATE_INACTIVE;
        enemies[i].sprite = NULL;
        eOnPlat[i] = FALSE;
        eClimb[i]  = 0;
        eStuck[i]  = 0;
        eClimbT[i] = 0; eClimbN[i] = 0;
    }
    u16 maxAlive = dosJugadores ? LVL21_MAX_ALIVE_2P : LVL21_MAX_ALIVE_1P;
    spawnCd = 0; spawnDmaWait = 0;                    // (11/11)

    // Guion: bocas de tormenta + el tirador de dinamita. tntInit/lidInit dejan
    // los dos proyectiles en OFF (son estado de modulo, no del stack: si una
    // partida anterior murio con algo en el aire hay que limpiarlo).
    mhReset();
    tvSpr = NULL;     // la tele se prende una vez al acercarse (tvUpdate)
    tvBubble = NULL;
    tvPhase = 0;
    tvPhaseLen = 0;
    tvState = TV_OFF;
    tvTick = 0;
    tntInit();
    lidInit();
    metersInit();
    streetInit();                          // (11/10) utileria de la calle
    boomerangInit();
    l21ScriptReset();                      // (30/09) guion de oleadas
    u16 l21Kills = 0;                      // soldiers muertos despues de E7
    static bool eWasDead[MAX_ENEMIES];
    for (u16 i = 0; i < MAX_ENEMIES; i++) eWasDead[i] = FALSE;
    // --- Jefe (24/09) ------------------------------------------------------
    // Vive en el stack de la escena como todo lo demas; bebopInit ademas deja
    // el pool de disparos limpio.
    static Bebop bebop;
    bebopInit(&bebop);
    dlgReset();                            // (11/10) dialogo con Bebop
    bool bossStarted = FALSE;
    u8 tntHitMask = 0;                     // un golpe de explosion por jugador
    Sprite* lightBubble = NULL;            // globo de la caida por la alcantarilla

    // Revelado: PAL0 el fondo, PAL1 la de las tortugas (la dejo cargada
    // initPlayer), PAL2 la de los foot soldiers.
    u16 target[64];
    for (u16 i = 0; i < 16; i++) {
        target[i]      = lvl21_pal.data[i];
        target[16 + i] = playerSheetPalette()[i];
        target[32 + i] = enemySheetPalette()[i];
        // (24/09) PAL3 es la del JEFE. En este nivel no hay foot soldier
        // blanco ni naranja, asi que la linea estaba en negro y Bebop se la
        // queda entera. Se carga desde el fade y no al aparecer el jefe: son
        // 16 colores que no molestan a nadie mientras no haya nada dibujado
        // con PAL3.
        // (26/09) Hasta que aparece Bebop, PAL3 es de la TV de la vidriera
        // (tv_april); bebopSpawn carga la del jefe al entrar.
        target[48 + i] = tv_april.palette->data[i];
    }
    // Colocar los sprites en pantalla ANTES del fundido: updatePlayer solo
    // sabe de cameraX, asi que el desplazamiento vertical de la camara hay que
    // aplicarlo a mano (lo mismo que se hace despues en cada frame).
    for (u8 k = 0; k < nPl; k++)
        if (pls[k]->sprite)
            playerSetSpritePos(pls[k], pls[k]->x - cameraX,
                            pls[k]->y - PLAYER_FOOT_OFFSET - playerDrawZ(pls[k]) - cameraY);
    SPR_update();

    // Musica del nivel. setLoopNumber(-1) SIEMPRE antes del play (el driver
    // latchea el numero de loops en el play): la escena anterior puede haber
    // dejado el driver en "una sola pasada".
    XGM2_setLoopNumber(-1);
    playMusicVol(music_stage2_1, VOL_MUSIC_LEVEL2_1);

    static const u16 black[64] = { 0 };
    PAL_setColors(0, black, 64, DMA);
    PAL_fadeInAll(target, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    // --- Bucle principal ---------------------------------------------------
    bool running = TRUE;
    bool outro = FALSE;            // (11/10) salida por la alcantarilla en curso
    clearEarly = FALSE; clearEarlyT = 0;
    u16  outroHold = 0;
    SceneId jump = PAUSE_NO_JUMP;   // (26/09) nivel elegido en el menu de pausa
    pauseReset();
    idleMissileReset();
    hurryReset();
    playerBadgeReset();   // (12/11)
    bossVoReset();
    while (running) {
        // Pausa (START del control 1). Primero de todo en el frame.
        jump = pausePoll(pls, nPl);
        if (jump != PAUSE_NO_JUMP) break;
        bossVoUpdate();   // (01/10) el tema del jefe entra cuando termina la voz

        // Deriva de la entrada cayendo: solo mientras siguen en el aire.
        if (dropTicks > 0) {
            dropTicks--;
            for (u8 k = 0; k < nPl; k++)
                if (isPlayerJumping(pls[k]))
                    pls[k]->x = (s16)(pls[k]->x + LVL21_DROP_DRIFT);
        }
        // (11/10) Con Bebop derrotado las tortugas van solas a la alcantarilla.
        if (outro) playerCheerCamY = cameraY;   // (27/11) el globo del Cowabunga necesita la camara vertical (stageCamY vale 0 aca)
        if (outro && lvl21OutroStep(pls, nPl, plOnPlat, plWasAir)) {
            if (outroHold > 0) outroHold--;
            else running = FALSE;
        }
        for (u8 k = 0; k < nPl && !outro; k++) {
            // Dentro del pozo la secuencia corre sola y NO se lee input.
            if (playerInManhole(pls[k])) { playerManholeStep(pls[k]); continue; }

            s16 prevX = pls[k]->x, prevY = pls[k]->y;
            // (10/12) Ralentizaciones: updatePlayer no ubica el sprite (lo pisaba siempre el bucle de mas abajo,
            // que lo ubica con cameraY despues de mover la camara: mismo resultado, una ubicacion menos por tortuga).
            playerDeferPlace = TRUE;
            updatePlayer(pls[k]);
            playerDeferPlace = FALSE;
            playerStepStreet(pls[k], k, prevX, prevY, &plOnPlat[k], &plWasAir[k]);

            // ¿Piso una boca de tormenta ya destapada? (saltando no cuenta:
            // playerManholeFall se apoya en playerCanBeHit, que descarta
            // STATE_JUMPING).
            if (plOnPlat[k]) continue;              // arriba de la cornisa no hay pozos
            s16 fx = pls[k]->x + FOOT_DX, fy = pls[k]->y;
            for (u16 m = 0; m < LVL21_MANHOLES; m++) {
                if (mhState[m] != MH_DONE) continue;            // todavia tapada
                if (absS16((s16)(fx - manholes[m].holeX)) > LVL21_HOLE_HALF_W) continue;
                if (absS16((s16)(fy - manholes[m].holeY)) > LVL21_HOLE_HALF_H) continue;
                playerManholeFallAt(pls[k],                                   // (20/11) se centra en el agujero
                                    (s16)(manholes[m].holeX - FOOT_DX), manholes[m].holeY,
                                    (s16)(manholes[m].holeX - FOOT_DX),
                                    (s16)(manholes[m].holeY + LVL21_HOLE_OUT_DY));
                break;
            }
        }
        if (!outro) idleMissileUpdate(pls, nPl, cameraX, cameraY);   // (14/10) modo ARCADE

        // --- Camara ------------------------------------------------------
        // Lidera el que va mas adelante (el que mas avanzo en la "L", o sea
        // el de mayor x + y).
        // (26/09) Los que estan sin vidas no lideran: su cuerpo no arrastra
        // la camara (si no queda ninguno en juego, manda el P1).
        s16 leadX = scenePlayers[0].x, leadY = scenePlayers[0].y;
        {
            bool any = FALSE;
            for (u8 k = 0; k < nPl; k++) {
                if (isPlayerGameOver(pls[k])) continue;
                if (!any || (pls[k]->x + pls[k]->y) > (leadX + leadY)) {
                    leadX = pls[k]->x; leadY = pls[k]->y;
                }
                any = TRUE;
            }
        }

        // Vertical: solo se mueve cuando los pies salen de la franja muerta.
        s16 feetScreenY = leadY - cameraY;
        s16 newCamY = cameraY;
        if (feetScreenY > CAM_DEAD_ZONE_BOT) newCamY = leadY - CAM_DEAD_ZONE_BOT;
        else if (feetScreenY < CAM_DEAD_ZONE_TOP) newCamY = leadY - CAM_DEAD_ZONE_TOP;
        if (newCamY < LVL21_CAM_Y_MIN) newCamY = LVL21_CAM_Y_MIN;
        if (newCamY > LVL21_CAM_Y_MAX) newCamY = LVL21_CAM_Y_MAX;
        if (newCamY - cameraY >  CAM_MAX_SPEED_Y) newCamY = cameraY + CAM_MAX_SPEED_Y;
        if (newCamY < cameraY) newCamY = cameraY;      // la camara nunca sube

        // FRENO: camY no puede adelantarse a camX. El corredor se estrecha al
        // bajar (camFloorX crece), y camX solo puede seguirlo a CAM_MAX_SPEED_X
        // por frame: si camY bajara primero, durante esos frames el viewport
        // quedaria a la izquierda del arte y asomaria el fondo negro. Asi que
        // camY espera a que camX llegue.
        while (newCamY > cameraY && camFloorX(newCamY) > cameraX + CAM_MAX_SPEED_X)
            newCamY--;
        cameraY = newCamY;

        // Horizontal: dead-zone a la derecha, igual que el nivel 1.
        s16 leadScreenX = leadX - cameraX;
        s16 newCamX = cameraX;
        if (leadScreenX > CAM_DEAD_ZONE_RIGHT)
            newCamX = cameraX + (leadScreenX - CAM_DEAD_ZONE_RIGHT);
        if (newCamX - cameraX > CAM_MAX_SPEED_X) newCamX = cameraX + CAM_MAX_SPEED_X;

        // El corredor manda: bajar obliga a correrse a la derecha, y el techo
        // frena el avance hasta que la camara termine de bajar.
        s16 loX = camFloorX(cameraY);
        s16 hiX = camCeilX(cameraY);
        if (newCamX < loX) {
            newCamX = cameraX + CAM_MAX_SPEED_X;
            if (newCamX > loX) newCamX = loX;
        }
        if (newCamX > hiX) newCamX = hiX;
        if (newCamX > LVL21_CAM_X_MAX) newCamX = LVL21_CAM_X_MAX;
        // (03/10) Oleada en curso: la camara no pasa del freno (salvo que el
        // corredor de la esquina la obligue a correrse para bajar).
        if (l21HoldX >= 0 && newCamX > l21HoldX && l21HoldX >= loX)
            newCamX = l21HoldX;
        if (newCamX < cameraX) newCamX = cameraX;      // nunca retrocede
        cameraX = newCamX;
        hurryUpdate(cameraX, cameraY, !bossStarted && !outro);   // (06/12) "HURRY UP!": no con el jefe ni en la salida

        // --- Limites del jugador contra la camara -------------------------
        s16 rightBound = cameraX + SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W;
        // (28/11) Tope de ABAJO contra la camara: camY puede quedarse atras de los pies (el freno de camX, la
        // oleada que clava camX con l21HoldX, CAM_MAX_SPEED_Y) y la lane del jugador llega hasta el fondo del mapa,
        // asi que se podia caminar por debajo de la pantalla y salir de camara. Los pies no pasan de
        // camY + LVL21_CAM_FEET_BOT (> CAM_DEAD_ZONE_BOT, para que la camara pueda seguir bajando). Se escribe
        // laneBottom directo (setPlayerLane ademas recortaria p->y de golpe: caidas de pozo, etc.).
        s16 laneBot = (s16)(cameraY + LVL21_CAM_FEET_BOT);
        if (laneBot > LVL21_WALK_Y_MAX) laneBot = LVL21_WALK_Y_MAX;
        for (u8 k = 0; k < nPl; k++) {
            setPlayerCamera(pls[k], cameraX);
            setPlayerLeftBound(pls[k], cameraX);
            setPlayerRightBound(pls[k], rightBound);
            pls[k]->laneBottom = laneBot;
        }

        // El scroll vertical del fondo NO mueve los sprites: hay que restarlo
        // a mano al dibujar al jugador (updatePlayer solo sabe de cameraX).
        for (u8 k = 0; k < nPl; k++)
            if (pls[k]->sprite)
                playerSetSpritePos(pls[k], pls[k]->x - cameraX,
                                pls[k]->y - PLAYER_FOOT_OFFSET - playerDrawZ(pls[k]) - cameraY);

        // --- Globo "who put the light out" (20/09) -------------------------
        // Se muestra mientras ALGUNA tortuga esta en el fondo del pozo (fase 2
        // de la secuencia, el frame vacio). Uno solo aunque caigan las dos: son
        // 48 tiles de VRAM y el voice over es uno. Se ancla a la tortuga que
        // cayo, que durante toda la secuencia no se mueve del agujero.
        {
            s8 talking = -1;
            for (u8 k = 0; k < nPl; k++)
                if (playerManholeSpeaking(pls[k])) { talking = (s8)k; break; }

            if (talking < 0) {
                if (lightBubble) { SPR_releaseSprite(lightBubble); lightBubble = NULL; }
            } else {
                if (!lightBubble) {
                    lightBubble = SPR_addSprite(LRES(light_out_bubble), 0, 0,
                                                TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
                    // El voice over arranca con el globo, una sola vez.
                    XGM2_playPCMEx(who_put_light_vo, sizeof(who_put_light_vo),
                                   SOUND_PCM_CH2, 15, TRUE, FALSE);
                }
                if (lightBubble) {
                    s16 bx = (s16)(pls[talking]->x + FOOT_DX - LVL21_BUBBLE_W / 2 - cameraX);
                    if (bx < LVL21_BUBBLE_MARGIN) bx = LVL21_BUBBLE_MARGIN;
                    if (bx > (s16)(SCREEN_PIXEL_WIDTH - LVL21_BUBBLE_W - LVL21_BUBBLE_MARGIN))
                        bx = (s16)(SCREEN_PIXEL_WIDTH - LVL21_BUBBLE_W - LVL21_BUBBLE_MARGIN);
                    s16 by = (s16)(pls[talking]->y + LVL21_BUBBLE_DY - cameraY);
                    if (by < LVL21_BUBBLE_MARGIN) by = LVL21_BUBBLE_MARGIN;
                    SPR_setPosition(lightBubble, bx, by);
                    SPR_setDepth(lightBubble, SPR_MIN_DEPTH);   // por encima de todo
                }
            }
        }

        // --- Foot soldiers -------------------------------------------------
        u16 alive = 0;
        for (u16 i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].state != ENEMY_STATE_INACTIVE) alive++;

        // --- Guion de enemigos (19/09) -------------------------------------
        // El lider en X es el que dispara los eventos: se mide sobre los PIES,
        // que es la coordenada con la que estan marcadas las posiciones en el
        // arte (leadX es el borde del frame de 104px).
        s16 leadFeetX = leadX + FOOT_DX;
        for (u8 k = 0; k < nPl; k++) {
            s16 f = pls[k]->x + FOOT_DX;
            if (f > leadFeetX) leadFeetX = f;
        }

        // Bocas de tormenta: pasar a PENDING al cruzar el gatillo y entrar en
        // cuanto haya lugar en el pool.
        // (24/09) Con la pelea del jefe en curso el guion de la calle queda
        // CONGELADO: ni bocas de tormenta ni dinamita. No es solo estetico --
        // el jefe se lleva 77 tiles de sprites y un soldier de 80 mas no entra
        // en el presupuesto del nivel.
        if (spawnCd) spawnCd--;                       // (11/11)
        for (u16 m = 0; m < LVL21_MANHOLES && !bossStarted; m++) {
            if (mhState[m] == MH_DONE) continue;
            if (mhState[m] == MH_DORMANT) {
                if (leadFeetX < manholes[m].trigX) continue;
                // (11/12) La 1ra boca es la fase 2 del principio: espera a que E1 este liquidado.
                if (m == 0 && !(l21Done(L21E1) && l21qN == 0 && alive == 0)) continue;
                mhState[m] = MH_PENDING;
                // (11/12) La tapa cerrada sigue en el piso hasta que el soldier sale de verdad (antes se soltaba
                // aca y, mientras esperaba lugar, se veia la boca abierta).
            }
            if (alive >= maxAlive) continue;          // se reintenta el frame que viene
            if (!spawnGate()) continue;               // (11/11) de a uno
            if (tvHoldsSpawns()) continue;            // (30/09) con la tele prendida, no
            // (30/09) Sin VRAM para el sheet tambien espera: un soldier sin
            // sprite no se anima ni muere, y trabaria el guion de oleadas.
            if (!sprVramFits(foot_soldier.maxNumTile)) continue;
            for (u16 i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].state != ENEMY_STATE_INACTIVE) continue;
                initEnemyManholeSpawn(&enemies[i],
                                      (s16)(manholes[m].holeX + LVL21_MANHOLE_DX),
                                      (s16)(manholes[m].holeY + LVL21_MANHOLE_DY
                                            + ENEMY_MANHOLE_HOP_DROP),
                                      manholes[m].dir, PAL2);
                // La calle no es el pasillo del nivel 1: franja de profundidad
                // completa, sin pared diagonal, y el ancho real.
                setEnemyBounds(&enemies[i], LVL21_WALK_Y_MIN, LVL21_WALK_Y_MAX,
                               0, 0, LVL21_MAP_W * 8);
                eOnPlat[i] = FALSE;
                eClimb[i]  = 0;
                mhState[m] = MH_DONE;
                mhReleaseLid(m);                      // la tapa pasa a ser la del sprite
                alive++;
                spawnDone();                          // (11/11)
                // (30/09) Guion: la 2da boca (frente a la tele) dispara E3, la
                // 3ra dispara E6 y el de la 4ta cuenta para el grupo de la
                // cornisa (E11 espera a que mueran los tres).
                // (03/10) Guion del arcade: la 1ra boca trae 1 morado por la
                // izquierda (E2) y la 2da, 2 por la izquierda y 1 por la
                // derecha (E4).
                if (m == 0) l21Fire(L21E2);
                if (m == 1) l21Fire(L21E4);
                break;
            }
        }

        // --- Guion de oleadas (30/09): ver l21Ev -----------------------------
        if (!bossStarted) {
            // Bajas: un soldier cuenta al pasar a DEAD (dura 36..48 frames,
            // no hay forma de saltearlo).
            for (u16 i = 0; i < MAX_ENEMIES; i++) {
                bool dead = (enemies[i].state == ENEMY_STATE_DEAD);
                if (dead && !eWasDead[i] && l21Done(L21E7)) l21Kills++;
                eWasDead[i] = dead;
            }

            l21CamNow = cameraX;
            // Se suelta el freno con la oleada liquidada (nada en cola ni vivo).
            if (l21HoldX >= 0 &&
                ((l21qN == 0 && alive == 0) || ++l21HoldT >= LVL21_HOLD_MAX))
                l21HoldX = -1;
            if (dropTicks == 0)                           l21Fire(L21E1);
            if (leadFeetX >= LVL21_TNT2_TRIG_X)           l21Fire(L21E6);
            if (l21Done(L21E7) && l21Kills >= LVL21_E8_KILLS) l21Fire(L21E8);
            // (03/10) Los demas: por la X de la camara (donde se frenaba la
            // del arcade). Los de las ventanas, ademas, con la camara ya
            // bajando por la esquina.
            if (cameraX >= l21NextCamX) {
                for (u8 ev = 0; ev < L21E_COUNT; ev++) {
                    if (!l21EvCamX[ev] || l21Done(ev)) continue;
                    if (cameraX < l21EvCamX[ev]) continue;
                    if (ev >= L21E15 && ev <= L21E18 && cameraY <= LVL21_CAM_Y_MIN) continue;
                    // (11/12) La dinamita del principio, despues de la fase 2 (la 1ra boca y E2 en juego).
                    if (ev == L21E3 && !(mhState[0] == MH_DONE && l21Done(L21E2) && l21qN == 0)) continue;
                    l21Fire(ev);
                }
            }

            // Cola: se miran los primeros pedidos (no solo el primero: si el
            // de adelante espera la separacion de SU costado, puede pasar uno
            // del otro costado).
            if (l21SideGap[0]) l21SideGap[0]--;
            if (l21SideGap[1]) l21SideGap[1]--;
            u8 scan = 0;
            // (26/11) Un pedido que no se pudo ubicar (VRAM, ventana todavia fuera de pantalla, columna sin
            // calle) se reintentaba CADA cuadro: hasta 16 pasadas de l21LaneAt (con su division) por pedido, y
            // la consulta de VRAM libre con las interrupciones apagadas. Ahora tras un fallo la cola espera
            // L21_RETRY cuadros (una entrada que se demora 5 cuadros no se nota).
            if (l21RetryCd) l21RetryCd--;
            // (30/09) Con la tele prendida no entra nadie (ver tvHoldsSpawns).
            while (!l21RetryCd && !tvHoldsSpawns() && scan < l21qN && scan < 4 && alive < maxAlive && spawnGate()) {
                L21Req* r = &l21q[(l21qHead + scan) & (L21Q_SIZE - 1)];
                u8   sideIx   = (r->side > 0) ? 1 : 0;
                bool usesSide = (r->kind == L21K_WALK || r->kind == L21K_SOMERSAULT ||
                                 r->kind == L21K_BALCONY);
                if (usesSide && l21SideGap[sideIx]) { scan++; continue; }
                const SpriteDefinition* def = (r->type == L21_Y) ? &foot_soldier_yellow
                                                                 : &foot_soldier;
                if (!sprVramFits(def->maxNumTile)) { l21RetryCd = L21_RETRY; break; }
                u16 i;
                for (i = 0; i < MAX_ENEMIES; i++)
                    if (enemies[i].state == ENEMY_STATE_INACTIVE) break;
                if (i >= MAX_ENEMIES) break;
                bool onPlat = FALSE;
                if (!l21SpawnReq(&enemies[i], r, cameraX, cameraY, &onPlat)) {
                    scan++;                               // todavia no se puede ubicar
                    if (scan >= l21qN || scan >= 4) l21RetryCd = L21_RETRY;
                    continue;
                }
                l21LaneRot++;
                setEnemyBounds(&enemies[i], LVL21_WALK_Y_MIN, LVL21_WALK_Y_MAX,
                               0, 0, LVL21_MAP_W * 8);
                eOnPlat[i]  = onPlat;
                eClimb[i]   = 0;
                eWasDead[i] = FALSE;
                if (usesSide) l21SideGap[sideIx] = LVL21_SIDE_GAP;
                alive++;
                spawnDone();                              // (11/11)
                // Sacarlo de la cola (corriendo los que estaban detras).
                for (u8 j = scan; j + 1 < l21qN; j++)
                    l21q[(l21qHead + j) & (L21Q_SIZE - 1)] = l21q[(l21qHead + j + 1) & (L21Q_SIZE - 1)];
                l21qN--;
            }
        }

        // Tapas cerradas de las bocas que todavia no salieron.
        mhUpdateLids(cameraX, cameraY);
        tvUpdate(pls, nPl, cameraX, cameraY, !bossStarted);

        enemySetScreenWalls(bossStarted);   // (12/11) camara clavada solo en la pelea del jefe
        separateEnemies(enemies, MAX_ENEMIES);
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state == ENEMY_STATE_INACTIVE) { eStuck[i] = 0; eClimbN[i] = 0; continue; }
            s16 prevEX = e->x, prevEY = e->y;
            setEnemyCamera(e, cameraX);
            updateEnemyN(e, pls, nPl);

            // --- La cornisa, para los soldiers -----------------------------
            // updateEnemyN persigue al jugador en X y en Y sin saber nada de
            // la pared, asi que el que tiene a su tortuga arriba se queda
            // pegado al limite de la vereda. Cuando eso pasa, TREPA: se le
            // interpola la profundidad desde la calle hasta la cornisa a
            // LVL21_CLIMB_SPEED px por frame (unos 13 frames, lo mismo que
            // dura un salto), y en pantalla se lo ve subir. Si su tortuga se
            // baja, hace el camino inverso.
            s16 ecx = getEnemyCenterX(e);
            u8  tk  = (e->target < nPl) ? e->target : 0;
            bool tgtArriba = plOnPlat[tk];

            // (30/09) Mientras entra (caminando por la cornisa, por ejemplo)
            // no trepa ni se baja: primero termina de entrar.
            if (eClimb[i] == 0 && e->state != ENEMY_STATE_SPAWNING) {
                if (!eOnPlat[i] && tgtArriba && inPlatX(ecx) &&
                    e->y <= walkTopAt(ecx) + 2) {
                    eClimb[i] = 1;                    // arranca a subir
                } else if (eOnPlat[i] && (!tgtArriba || !inPlatX(ecx))) {
                    eClimb[i] = -1;                   // se baja
                } else if (!eOnPlat[i] && e->jumpZ == 0 && e->thrown == 0 &&
                           (e->state == ENEMY_STATE_CHASE || e->state == ENEMY_STATE_PATROL ||
                            e->state == ENEMY_STATE_TURN) &&
                           walkTopAt(ecx) <= walkBotAt(ecx) && e->y < walkTopAt(ecx) &&
                           !(inPlatX(ecx) && inPlatY(e->y))) {
                    // (14/11) ANTI-TRABA, parte 1: parado ADENTRO de la pared (ni calle ni cornisa).
                    // Pasa cuando algo le cambia la Y sin pasar por clampToWalk (separateEnemies, un
                    // golpe, un spawn en una lane que en esa columna es pared): clampToWalk revierte
                    // todo paso que no cae en terreno valido y, si la posicion de partida ya era
                    // invalida, se queda para siempre caminando en el lugar. Se lo saca con la misma
                    // trepada/bajada de siempre: arriba si su tortuga esta en la cornisa y el esta
                    // debajo de ella, y si no, a la calle.
                    eClimb[i] = (tgtArriba && inPlatX(ecx)) ? 1 : -1;
                }
            }

            // (03/12) Arranca la trepada: cuantos cuadros dura (para repartir los cuadros del salto).
            if (eClimb[i] != 0 && eClimbN[i] == 0) {
                s16 dist = (eClimb[i] > 0) ? (s16)(e->y - LVL21_PLAT_Y1) : (s16)(walkTopAt(ecx) - e->y);
                if (dist < 1) dist = 1;
                eClimbN[i] = (u8)((dist + LVL21_CLIMB_SPEED - 1) / LVL21_CLIMB_SPEED);
                eClimbT[i] = 0;
            }

            if (eClimb[i] > 0) {                      // SUBIENDO
                e->y -= LVL21_CLIMB_SPEED;
                if (e->y <= LVL21_PLAT_Y1) {
                    e->y = LVL21_PLAT_Y1;
                    eOnPlat[i] = TRUE;
                    eClimb[i]  = 0;
                    eClimbN[i] = 0;
                }
            } else if (eClimb[i] < 0) {               // BAJANDO
                s16 destino = walkTopAt(ecx);
                e->y += LVL21_CLIMB_SPEED;
                if (e->y >= destino) {
                    e->y = destino;
                    eOnPlat[i] = FALSE;
                    eClimb[i]  = 0;
                    eClimbN[i] = 0;
                }
            } else {
                // Recorte normal contra la tabla. Estando en la cornisa se le
                // permite la franja de la plataforma; en el piso, la calle.
                s16 wantX = e->x, wantY = e->y;           // lo que pidio la IA (antes del recorte)
                clampToWalk(&e->x, &e->y, prevEX, prevEY,
                            (s16)(ecx - e->x), FALSE);
                if (eOnPlat[i] && !inPlatY(e->y)) eOnPlat[i] = FALSE;
                // (14/11) ANTI-TRABA, parte 2: quiere avanzar en X y el recorte lo frena en los DOS
                // ejes (un escalon de la fachada mas bajo que su lane, o un borde de la calle que
                // sube): como la IA no sabe de paredes, se queda caminando en el lugar mientras su
                // tortuga no se mueva ("se destraba si el player baja y se acerca"). Tras 10 cuadros
                // asi, se desliza de a 3 px hacia la lane mas cercana (hasta 40 px) donde ese paso SI
                // es valido; una vez que avanza, el contador vuelve a 0.
                bool walk = (e->state == ENEMY_STATE_CHASE || e->state == ENEMY_STATE_PATROL) &&
                            e->jumpZ == 0 && e->thrown == 0;
                if (walk && wantX != prevEX && e->x == prevEX && e->y == prevEY) {
                    if (eStuck[i] < 255) eStuck[i]++;
                    if (eStuck[i] >= 10) {
                        s16 fdx = (s16)(ecx - wantX);
                        s16 dl = lane21Search((s16)(wantX + fdx), prevEY);
                        if (dl) e->y = (s16)(prevEY + dl);
                    }
                } else {
                    eStuck[i] = 0;
                }
                (void)wantY;
            }

            // (03/12) Trepando o bajando: la animacion del SALTO del escalon (la misma del 1-1), no la caminata.
            // Los primeros 2 cuadros el inicio (agachado), despues el cuadro de aire (el de "subiendo" de cada
            // tipo) y los ultimos 3 el aterrizaje. Si esta atacando, golpeado, etc. (no camina), se lo deja como esta.
            if (eClimb[i] != 0) {
                if ((e->state == ENEMY_STATE_CHASE || e->state == ENEMY_STATE_PATROL) &&
                    e->jumpZ == 0 && e->thrown == 0) {
                    u8 ph = (eClimbT[i] < 2) ? 1 : ((eClimbT[i] + 3 >= eClimbN[i]) ? 3 : 2);
                    enemyLedgeJumpPose(e, ph, eClimb[i] > 0);
                }
                if (eClimbT[i] < 255) eClimbT[i]++;
            }

            // La Y de pantalla va corregida por el scroll vertical
            // (updateEnemy solo sabe de camX) y por jumpZ (el blanco salta).
            if (e->sprite && e->state != ENEMY_STATE_INACTIVE && !enemyHeldFootDrawn(e)) {   // (02/12) el foot que sujeta lo ubica la tortuga
                s16 up = 0;                                 // (20/11) ver LVL21_PLAT_FOE_UP
                if ((eOnPlat[i] || eClimb[i] != 0) && inPlatX(ecx)) {
                    if (e->y <= LVL21_PLAT_Y1) up = LVL21_PLAT_FOE_UP;
                    else if (e->y < LVL21_PLAT_Y1 + LVL21_PLAT_FOE_UP)
                        up = (s16)(LVL21_PLAT_FOE_UP - (e->y - LVL21_PLAT_Y1));
                }
                SPR_setPosition(e->sprite,
                                e->x - cameraX + enemyShakeX(e),
                                e->y - e->footOffset - e->jumpZ - up - cameraY);
            }
        }

        // Golpe del jugador al soldier.
        // (26/11) Solo si alguna tortuga esta golpeando (si no, playerAttackHitsEnemy da FALSE por soldier y
        // por jugador, cada cuadro).
        // (10/12) Mascara de quienes golpean: el que no esta golpeando da FALSE con cada soldier (playerAttackHitsEnemy
        // no tiene efectos en ese caso), asi que no se lo prueba. En CO-OP casi siempre golpea uno solo.
        u8 atkMask = 0;
        for (u8 k = 0; k < nPl; k++) if (isPlayerAttackActive(pls[k])) atkMask |= (u8)(1 << k);
        bool anyAtk = (atkMask != 0);
        // (01/12) Tramo de la DIAGONAL (diagonal_scroll del arcade): desde que la camara arranca a bajar la esquina
        // hasta que termina de bajar (ahi esperan los dos amarillos del boomerang y la patada vuelve a la normal).
        enemySetKickKills(cameraX >= LVL21_DIAG_KICK_X0 && cameraY < LVL21_CAM_Y_MAX);
        for (u16 i = 0; anyAtk && i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;
            Player* att = NULL;
            bool    knock = FALSE;   // (13/11) patada voladora: derriba
            s16 dmg = 0;
            for (u8 k = 0; k < nPl; k++) {
                if (!(atkMask & (1 << k))) continue;                          // (10/12) no esta golpeando
                if (!playerAttackHitsEnemy(pls[k], &enemies[i])) continue;   // (02/10) hurtbox por tipo
                dmg = enemyPlayerDamage(&enemies[i], pls[k], &knock); att = pls[k];
                break;
            }
            if (dmg > 0) {
                damageEnemy(&enemies[i], dmg);          // (16/10) suena hit_foot adentro

                if (knock && enemies[i].state == ENEMY_STATE_HURT) enemyKnockdown(&enemies[i], att);   // (13/11)
                if (att && enemies[i].state == ENEMY_STATE_DEAD) {
                    // (08/11) sin sfxBoom: la explosion suena al caer (enemyDeathPush)
                    addPlayerScore(att, 1);
                    // (27/09) El golpe que lo mata lo lanza (ver ENEMY_DEATH_PUSH).
                    enemyDeathPush(&enemies[i], (s16)(att->x + PLAYER_SPRITE_W / 2),
                                   getPlayerDir(att),
                                   isPlayerSpecialAttack(att) || (enemyKickKills() && isPlayerJumpKicking(att)));   // (01/12) a la pared con fuerza
                }
            }
        }

        // Golpe del soldier al jugador.
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state != ENEMY_STATE_ATTACK) continue;
            // El swing es UNO: pega al primer jugador alcanzado y se consume.
            for (u8 k = 0; k < nPl; k++) {
                if (!enemyCanHitPlayer(e, pls[k])) continue;   // (15/10)
                if (!enemyTryHitPlayerBox(e, getPlayerHurtX(pls[k]), getPlayerY(pls[k]),
                                          PLAYER_BODY_HALF_W)) continue;
                enemyHitPlayerSfx(e);   // (15/12) hit_turtles, o la cuchillada del arcade
                enemyDamagePlayer(e, pls[k]);
                break;
            }
        }

        // --- Boomerangs de los amarillos (29/09) ----------------------------
        // Despues de updateEnemyN (los lanza ahi) y de los golpes: el que
        // vuelve a la mano dispara la atrapada del soldier.
        // (08/12) Roto en el aire por un golpe: el de los robots del latigo; si le pega a una tortuga, el golpe comun.
        u8 boomEv = boomerangStep(pls, nPl, cameraX, cameraY);
        if (boomEv & BOOM_EV_BROKE)
            XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
        else if (boomEv)
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);

        // --- Proyectiles del guion (19/09) ---------------------------------
        // Dinamita: mismo bloque que el 1-1, pero con tntUpdateEx porque aca la
        // camara tambien baja. Devuelve TRUE el frame exacto del impacto.
        if (tntUpdateEx(cameraX, cameraY))
            sfxBoom(15);
        // Un jugador se come UN solo golpe por explosion: el estallido dura 24
        // frames quieto, asi que sin la mascara le sacaria una barra por frame.
        if (tntBlastActive()) {
            for (u8 k = 0; k < nPl; k++) {
                if (tntHitMask & (u8)(1 << k)) continue;
                if (!playerCanBeHit(pls[k])) continue;
                if (!tntBlastHits(getPlayerHurtCX(pls[k]), getPlayerY(pls[k]),
                                  PLAYER_BODY_HALF_W)) continue;
                playerHitBars(pls[k], tntBlastX(), LVL21_TNT_DMG_BARS);
                tntHitMask |= (u8)(1 << k);
            }
        } else {
            tntHitMask = 0;
        }

        // (24/09) Con la pelea del jefe en curso el guion de la calle queda
        // congelado: nada de bocas de tormenta ni dinamita.
        // Tapas de alcantarilla: vuelan solas y se liberan al salir de camara.
        // No se consumen al pegar (siguen de largo, como en el arcade): de que
        // un mismo jugador no se coma dos golpes seguidos se encarga la
        // invencibilidad de playerCanBeHit().
        lidUpdate(cameraX, cameraY);

        // (23/09) Golpe cuerpo a cuerpo a una tapa en vuelo: cambia de sentido
        // en X y pasa a ser de las tortugas. Va ANTES del chequeo contra el
        // jugador para que la tapa que se acaba de devolver no le pegue en el
        // mismo frame. La patada voladora no la devuelve (lo resuelve enemy.c).
        for (u8 k = 0; k < nPl; k++) {
            if (lidReflectByPlayerAttack(pls[k], (s8)k))
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles),
                               SOUND_PCM_CH3, 15, TRUE, FALSE);
        }

        // Tapa devuelta contra los soldiers: LID_ENEMY_DMG de vida por soldier,
        // una vez por tapa. La tapa NO se consume: sigue de largo y puede
        // barrer a mas de uno, igual que cuando venia de frente.
        const bool lidSweep = lidAnyFriendly();      // (26/11) sin tapa devuelta en vuelo no hay nada que barrer
        for (u16 i = 0; lidSweep && i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;
            s8 owner = -1;
            if (!lidHitsEnemy(i, getEnemyCenterX(&enemies[i]),
                              getEnemyCenterY(&enemies[i]),
                              enemyBodyHalfW(&enemies[i]), &owner)) continue;
            damageEnemy(&enemies[i], LID_ENEMY_DMG);    // (16/10) suena hit_foot adentro
            if (enemies[i].state == ENEMY_STATE_DEAD) {
                sfxBoom(15);
                if (owner >= 0 && owner < (s8)nPl) addPlayerScore(pls[owner], 1);
            }
        }

        for (u8 k = 0; k < nPl; k++) {
            if (!playerCanBeHit(pls[k])) continue;
            s16 lx = 0;
            // (25/09) lidHits espera el CENTRO del jugador; se le pasaba el
            // borde izquierdo del frame (getPlayerWorldX), 52 px corrido.
            if (!lidHits(getPlayerHurtCX(pls[k]), getPlayerY(pls[k]),
                         PLAYER_BODY_HALF_W, &lx)) continue;
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
            damagePlayer(pls[k], lx);     // una barra
        }

        // --- Parquimetros (25/09) -------------------------------------------
        // Un golpe de tortuga los arranca y salen volando en la direccion del
        // golpe; volando MATAN a los foot soldiers que tocan (una vez por
        // soldier). Parados, sus bases las frena clampToWalk.
        // (25/11) Suena el golpe a Baxter de la cloaca (baxter_hit_sfx), no el golpe comun.
        if (metersPlayerHits(pls, nPl))
            XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
        metersUpdate(cameraX, cameraY);

        // --- Utileria de la calle (11/10): ver street_2_1.h ----------------
        // Hidrantes (el golpe los abre), la chica en skate (el golpe la hace
        // gritar y agacharse), ventanas rotas y el cartel.
        if (!bossStarted && cameraX >= LVL21_GIRL_CAM_X) streetGirlStart(cameraX);
        if (l21Done(L21E20)) streetBillboardFall();
        if (streetPlayerHits(pls, nPl))
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles),
                           SOUND_PCM_CH3, 15, TRUE, FALSE);
        streetUpdate(pls, nPl, cameraX, cameraY);
        const bool spraySweep = streetAnySpray();    // (26/11) idem: solo con un chorro de hidrante activo
        for (u16 i = 0; spraySweep && i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;
            s8 owner = -1;
            bool kill = FALSE;
            if (!streetHitEnemy(i, getEnemyCenterX(&enemies[i]),
                                getEnemyCenterY(&enemies[i]),
                                enemyBodyHalfW(&enemies[i]), &owner, &kill)) continue;
            damageEnemy(&enemies[i], kill ? (s16)(enemies[i].hp > 0 ? enemies[i].hp : ENEMY_HP) : 1);
            if (enemies[i].state == ENEMY_STATE_DEAD) {
                sfxBoom(15);   // (30/11) arcade: el chorro del hidrante no da puntos al matar
            }
        }
        const bool meterSweep = metersAnyFlying();   // (26/11) idem: solo con un parquimetro en vuelo
        for (u16 i = 0; meterSweep && i < MAX_ENEMIES; i++) {
            // (18/11) El parquimetro lanzado mata de un golpe a todo soldier que toca, tambien si
            // esta en HURT / invencible (antes enemyCanBeHit lo dejaba pasar de largo).
            if (!enemyCanBeKilledByProp(&enemies[i])) continue;
            s8 owner = -1, mdir = 1;
            if (!metersHitEnemy(i, getEnemyCenterX(&enemies[i]),
                                getEnemyCenterY(&enemies[i]),
                                enemyBodyHalfW(&enemies[i]), &owner, &mdir)) continue;
            enemies[i].invincible = 0;
            damageEnemy(&enemies[i], (s16)(enemies[i].hp > 0 ? enemies[i].hp : ENEMY_HP));
            if (enemies[i].state == ENEMY_STATE_DEAD) {
                // (30/11) arcade: el parquimetro no da puntos al matar
                // sale volando en el sentido del parquimetro (sin sfxBoom: suena al caer)
                enemyDeathPush(&enemies[i], (s16)(getEnemyCenterX(&enemies[i]) - mdir), mdir, FALSE);
            }
        }

        lvl21BgUpdate(cameraX, cameraY);

#if LVL21_CAM_DEBUG
        // Overlay de calibracion: camX/camY y el techo del corredor en la fila
        // de abajo. Sirve para cotejar los "topes" contra el mapa anotado.
        {
            char dbg[32];
            sprintf(dbg, "X%4d Y%3d T%4d ", cameraX, cameraY, camCeilX(cameraY));
            VDP_drawText(dbg, 2, 26);
        }
#endif

        // --- Entrada del P2 en plena partida (17/09) -----------------------
        // Con un solo jugador, su marco muestra "PUSH START" y el joystick
        // 2 puede sumarse eligiendo una tortuga distinta a la del P1. El nivel
        // NO se pausa: sigue corriendo mientras elige (ver p2JoinPoll).
        if (nPl == 1 && !outro) {   // (11/10) no se suma nadie en plena salida
            u8 ch2 = p2JoinPoll(hudPlayerCol(1));
            if (ch2 != 0xFF) {
                personaje2Seleccionado = ch2;
                cantidadJugadores      = 2;
                initPlayer(&scenePlayers[1], ch2, playerJoy(1), PAL1,
                           (s16)(getPlayerWorldX(&scenePlayers[0]) - 48), getPlayerY(&scenePlayers[0]));
                setPlayerRightBound(&scenePlayers[1], SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
                setPlayerLane(&scenePlayers[1], LVL21_WALK_Y_MIN, LVL21_WALK_Y_MAX);
                setPlayerEndWall(&scenePlayers[1], 0, 0);
                hudPlayerInit(&huds[1], &scenePlayers[1], hudPlayerCol(1),
                              (u16)(hudVram + HUD_VRAM_PER_PLAYER));
                nPl          = 2;
                dosJugadores = TRUE;
                maxAlive     = LVL21_MAX_ALIVE_2P;   // la segunda tortuga come
                                                     // 169 tiles de sprites
                resetEnemyAI(2);
            }
        }

        for (u8 k = 0; k < nPl; k++) hudPlayerUpdate(&huds[k]);

        // Continues: si TODOS quedaron fuera, game over. Con el jefe ya
        // cayendo no se evalua (un KO simultaneo no le gana a la victoria).
        if (bebop.state != BEBOP_DEAD && bebop.state != BEBOP_GONE &&
            continueStepAll(conts, pls, huds, nPl, fps)) {
            allOut = TRUE;
            break;
        }

        // --- JEFE: Bebop (24/09) -------------------------------------------
        // Llegar al borde derecho con la camara en su tope ya NO termina el
        // nivel: arranca la pelea. La camara se queda donde esta (ya estaba
        // clavada en su tope) y el nivel recien cierra cuando el jefe cae.
        if (!bossStarted && cameraX >= LVL21_CAM_X_MAX &&
            leadX + FOOT_DX >= LVL21_END_X) {
            bossStarted = TRUE;
            // Los soldiers que hayan quedado vivos se van: el jefe es el
            // sprite mas grande de la escena (77 tiles) y con dos tortugas el
            // presupuesto no da para los dos. Se sueltan ANTES de crearlo.
            for (u16 i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].state == ENEMY_STATE_INACTIVE) continue;
                if (enemies[i].sprite) SPR_releaseSprite(enemies[i].sprite);
                enemies[i].sprite = NULL;
                enemies[i].state  = ENEMY_STATE_INACTIVE;
            }
            lidReleaseAll();
            boomerangReleaseAll();
            l21qN = 0;         // (30/09) lo que quedaba en la cola ya no entra
            tntReleaseAll();   // (27/09) tntInit solo ponia NULL: si habia una
                               // dinamita en el aire su sprite quedaba huerfano
            // (01/10) Primero el grito completo (con prioridad, CH1 y el
            // tema parado) y despues el tema del jefe. Ver boss_vo.h.
            // (09/12) Sin el grito de entrada (vo NULL): solo el corte y el tema del jefe.
            bossVoStart(NULL, 0, music_boss, VOL_MUSIC_BOSS_2_1);
            bebopSpawn(&bebop);
        }

        if (bossStarted) {
            bebopUpdate(&bebop, pls, nPl, cameraX, cameraY);
            dlgUpdate(&bebop, pls, nPl, cameraX, cameraY);   // (11/10) dialogo

            // Golpe de la tortuga al jefe. Misma geometria que contra los
            // soldiers (solape de cajas), asi que por la espalda tambien pega.
            if (bebopCanBeHit(&bebop)) {
                s16 bcx = bebopGetCenterX(&bebop);
                s16 by  = bebopGetCenterY(&bebop);
                for (u8 k = 0; k < nPl; k++) {
                    if (!playerAttackHitsBoss(pls[k], bcx, by,
                                              BEBOP_BODY_HALF_W, BEBOP_BODY_H,
                                              BEBOP_HIT_DY_UP, BEBOP_HIT_DY_DOWN))
                        continue;
                    s16 dmg = isPlayerSpecialAttack(pls[k]) ? BEBOP_SPECIAL_DMG
                            : (isPlayerJumpKicking(pls[k]) ? BEBOP_JUMPKICK_DMG : 1);
                    // (24/10) Golpe al jefe: boss_hit (como Rocksteady y Tora).
                    XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx),
                                   SOUND_PCM_CH3, 15, TRUE, FALSE);
                    if (bebopDamageFrom(&bebop, dmg, getPlayerHurtCX(pls[k]))) addPlayerScore(pls[k], 5);
                    break;
                }
            }

            // (11/10) Ya no corta aca: arranca la salida por la alcantarilla
            // (lvl21OutroStep) y el nivel cierra cuando se hunde la ultima.
            if (bebopIsGone(&bebop) && !outro) {
                outro = TRUE;
                outroHold = LVL21_OUT_HOLD;
                lvl21OutroStart(nPl);
            }
        }

        // (26/09) El viejo atajo START + A (cortar el nivel) se fue: ahora START
        // abre la pausa, y desde ahi se salta a cualquier nivel.

        if (!outro) playerBadgeUpdate(pls, nPl, cameraX, cameraY);   // (12/11)
        cpuMeterTick(BG_A);   // (25/11) medidor de CPU de la build de testers
        heapGuardFix();   // (30/11) cada cuadro: si la pila piso el fin del heap, el siguiente MEM_alloc no se la lleva (heap_guard.h; reporte: ILLEGAL INSTRUCTION en el ascensor del Technodrome)
        SPR_update();
        SYS_doVBlankProcess();
    }

    // --- Fin del nivel: imagen CONGELADA + jingle de nivel completado -------
    // Nada se actualiza: ni jugador, ni enemigos, ni camara, ni fondo. Solo se
    // sigue llamando a SYS_doVBlankProcess para que el VDP y el driver de audio
    // sigan corriendo, asi que la pantalla queda clavada en el ultimo frame.
    //
    // music_scene_clear son ~4s SIN punto de loop: setLoopNumber(0) va SIEMPRE
    // ANTES del play (el driver latchea el numero de loops en el instante del
    // play), o el tema se repite para siempre.
    // (26/09) Si se salio por el menu de pausa, o todos quedaron fuera de
    // juego, no hay jingle: se va directo.
    if (jump == PAUSE_NO_JUMP && !allOut) {
        const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
        u16 hold = (u16)(fps * LVL21_CLEAR_SECS);
        if (clearEarly) {
            // (29/11) El jingle ya viene sonando desde el fin del Cowabunga: se espera lo que falte de los
            // LVL21_CLEAR_SECS (contados desde que arranco) y, si todavia suena, un poco mas para que termine.
            hold = (hold > clearEarlyT) ? (u16)(hold - clearEarlyT) : 0;
            while (hold > 0) { hold--; SYS_doVBlankProcess(); }
            u16 tail = (u16)(fps * 2);
            while (tail > 0 && XGM2_isPlaying()) { tail--; SYS_doVBlankProcess(); }
        } else {
            XGM2_stop();
            XGM2_setLoopNumber(0);
            playMusicVol(music_scene_clear, VOL_MUSIC_SCENE_CLEAR);
            while (hold > 0) {
                hold--;
                SYS_doVBlankProcess();
            }
        }
        XGM2_stop();
        XGM2_setLoopNumber(-1);   // el jingle lo dejo en 0: restaurar para lo que siga
    }

    // Soltar lo que el guion pudiera haber dejado vivo: los proyectiles y las
    // tapas cerradas son estado de MODULO (static), no del stack, asi que si no
    // se liberan aca la proxima partida arranca con sprites fantasma.
    tntReleaseAll();
    lidReleaseAll();
    boomerangReleaseAll();
    enemySetKickKills(FALSE);   // (01/12) la patada que mata de una es solo de la diagonal
    mhReleaseAll();
    metersReleaseAll();
    streetReleaseAll();
    tvRelease();
    dlgBubOff();
    bebopRelease(&bebop);      // el jefe y sus aros (tambien si el nivel se
                               // corta por game over en plena pelea)
    if (lightBubble) { SPR_releaseSprite(lightBubble); lightBubble = NULL; }

    // (26/09) Ganado (Bebop cayo): las vidas y el puntaje siguen en la
    // Scene 3. Por game over (todos fuera) se va a GAME OVER como siempre.
    bool won = (jump == PAUSE_NO_JUMP && !allOut);
    if (won)
        for (u8 k = 0; k < nPl; k++) playerPersistSave(pls[k]);

    hurryRelease();
    clearScene();
    DMA_setMaxQueueSizeToDefault();
    if (jump != PAUSE_NO_JUMP) return jump;
    return won ? SCENE_3_1 : SCENE_GAME_OVER;   // (18/10) 2-2 la cloaca, sin titulo
}

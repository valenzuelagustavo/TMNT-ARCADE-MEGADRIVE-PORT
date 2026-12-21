// ===========================================================================
// cinematic_fire.c - Cinematica del rescate de April (SCENE_CINEMATIC_FIRE)
// ===========================================================================
// Entra DESPUES de la seleccion de personaje y ANTES del titulo del nivel 1.
// Reconstruida a partir del analisis frame a frame del clip original
// (323 frames a 30 fps
// reales), tres escenas separadas por dos cortes duros a negro con wipe.
//
//   A    1..121   Calle: Splinter y las 4 tortugas ven el incendio, gritan y
//                 saltan a la fachada del edificio de April
//   -  122..133   Corte a negro + wipe diagonal desde la esquina sup. izq.
//   B  134..226   Tunel de techos: pasada de las 4 tortugas acercandose
//   -  227..239   Corte a negro + wipe
//   C  240..380   Azotea de April: llegan de a una y entran por el vano
//
// CADENCIA: el material fuente esta a 30 fps REALES (no doblado como la intro
// del titulo), asi que la cinematica corre a 30 fps efectivos: cada "frame"
// del analisis = DOS VBlanks NTSC (ver roofTick). Gracias a eso todas las
// constantes de tiempo de abajo son, literalmente, los numeros de frame del
// documento de analisis.
//
// "ZOOM" SIN ESCALADO: la MegaDrive no escala sprites. El acercamiento de la
// escena B se resuelve como en el arcade, por SUSTITUCION de sprite. Son tres
// escalones de la MISMA pose redibujada:
//   roof_tiny  48x64  ( 42 tiles)  en el punto de fuga
//   roof_far   72x88  ( 99 tiles)  a media distancia
//   roof_near 112x120 (210 tiles)  encima de la camara (09/11: arte nuevo del artista; lejos y chico salen de el)
// El generador centra las tres celdas por la caja de su contenido, asi que
// basta con dibujarlas en el mismo centro de pantalla para que el swap no
// pegue un salto.
//
// LA ESCENA C NO USA ESE ARTE: usa las hojas del JUEGO (chars.res, 104x104,
// las 21 animaciones de PlayerAnim). Es la escena que empalma con el gameplay,
// asi que las tortugas tienen que verse exactamente como en el nivel. Caen
// entrando en diagonal desde el humo de la esquina superior izquierda con el
// ULTIMO frame de ANIM_JUMP, y al tocar el piso arrancan la caminata normal
// (ANIM_WALK_FRONT, de perfil) derecho hacia la derecha hasta cruzar el vano.
// La trayectoria sale de una captura marcada a mano. Orden de
// llegada (29/11): Leo, Mike, Don, Raph. Mike le cae encima a Leo y queda
// tirado (ultimo frame de ANIM_HIT_BEHIND_2) mientras caen Don y Raph; despues
// se levanta con ANIM_GET_UP_2 y camina el ultimo.
//
// WIPE DE ENTRADA: el analisis lo describe como un iris que crece desde la
// esquina superior izquierda. No hace falta ni el plano Window ni una mascara
// de sprites: los tiles del fondo ya estan en VRAM, asi que "revelar" es
// simplemente ir volcando al tilemap el sub-rectangulo que ya entro. Lo que
// todavia no se dibujo son tiles 0 = color de backdrop = negro.
//
// ANCHO DE PANTALLA: los fondos de A y B son de 256 px (modo H32) y el de C
// de 320 (H40). El cambio de ancho se hace durante el negro de la transicion
// 2, asi que es invisible.
//
// PRESUPUESTO DE VRAM (planos 64x32: los mapas empiezan en 0xC000 = tile 1536, la fuente ocupa 1440..1535
//   y los sprites van justo debajo: los tiles de fondo solo pueden llegar hasta 1440 - ROOF_SPR_TILES_x.
//   OJO: antes se creia que el techo era ~1612; era 1440. Ahi estaban los tiles corruptos.)
//   (10/11) escena A (sprites 272 -> fondo hasta 1168): 594 + 306 tiles de las dos capas + 70 + 114 de los
//   bloques de cuadros = 16 + 1084 = 1100. Escena C (sprites 288 -> hasta 1152): 401 + 65 de las capas +
//   frente 2 x 248 + atras 120 = 1098, y el 2do bloque de atras (120) en el hueco 0xD000 (ROOF_VRAM_GAP).
//   Los numeros de tiles son los de rescomp (si se toca el arte hay que volver a verificarlos).
//   pico de sprites por escena (ver ROOF_SPR_TILES_A/B/C mas abajo):
//     A: 4 x (climb 29 + climb_far 18) + Splinter 28 + globo 32 = 248
//     B: roof_tiny (42) + roof_far (99) + roof_near (210)       = 351
//     C: hojas del juego (64 c/u), hasta 4                      = 256
//   FIX tiles corruptos en escena A: antes se reservaba UN solo bloque de
//   704 tiles (para cubrir el peor caso, escena C) durante TODA la
//   cinematica, aunque la A solo necesita 304. Eso dejaba solo ~154 tiles
//   de aire entre el fondo (754) y el bloque de sprites (704) contra el
//   techo de ~1612 -- justo donde aparecian los tiles corruptos (la franja
//   inferior y el borde diagonal de la vereda son, por orden de barrido,
//   de los tiles UNICOS de indice mas alto del fondo, los primeros en
//   pisar la zona de sprites si el margen real es mas chico de lo asumido).
//   Ahora cada escena reserva SOLO lo que necesita (con margen), asi la A
//   le devuelve al fondo el aire que la B/C no le hacen falta a ella.
//
// Sin musica (decision de diseno), igual que la intro arcade.
// START saltea la cinematica completa en cualquier momento.
// ===========================================================================

#include "scenes.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "roof_april_far.h"   // (23/10, mapper) roof_a_*/roof_bg_b/roof_c_*, roof_climb, roof_climb_far,
                          // roof_tiny, roof_far, roof_near, roof_splinter, roof_baloon y (10/11) los cuadros
                          // roof_[ac]_{back,front}_anim del humo/fuego (FAR: se leen con FAR_SAFE)
#include "roof_cells.h"  // (10/11) celdas animadas de las capas de las escenas A y C (generado)
#include "player.h"       // ANIM_*, PLAYER_SPRITE_W/PLAYER_FOOT_OFFSET y, via
                          // chars.h, las hojas del juego (leo_player, ...)
#include "audio.h"        // fire_vo, hang_on_april_vo (voice over de los globos)

// ---------------------------------------------------------------------------
// Geometria de pantalla y planos
// ---------------------------------------------------------------------------
#define ROOF_PLANE_W        64   // Plano circular 64x32, igual que el resto
#define ROOF_PLANE_H        32
#define ROOF_SCREEN_H      224
#define ROOF_SCREEN_ROWS    28   // 224 / 8
// Presupuesto de sprites POR ESCENA (antes: un solo ROOF_SPR_TILES=704
// para las tres). Cada roofScene*() vuelve a llamar SPR_initEx() al
// entrar (SPR_reset() ya invalida todo en roofCutToBlack), asi que
// pedir menos durante la A no le saca nada a la B/C.
// (10/11) maxNumTile REAL de cada sprite (rescomp): climb 29, climb_far 18, splinter 28, baloon 32, hojas del
// juego 64. A: 4 x (29 + 18) + 28 + 32 = 248 | C: 4 x 64 = 256 (como mucho 3 vivas a la vez, ver arriveStart).
// Antes se reservaban 352 / 448 (cuentas viejas con 169 tiles por hoja) y esa VRAM le faltaba a los fondos.
#define ROOF_SPR_TILES_A     272   // pico real 248 + margen
#define ROOF_SPR_TILES_B     384   // pico real 351 + margen
#define ROOF_SPR_TILES_C     288   // pico real 256 + margen

// VRAM libre que SGDK no usa: con planos de 64x32 los mapas empiezan en 0xC000 (tile 1536), pero el
// BG_A esta en 0xE000 y entre los dos (0xD000-0xDFFF, la ventana por defecto) hay 128 tiles utiles.
// La ventana (que no usamos) se mueve a 0xE000 en showFireCinematic para que nadie escriba ahi.
#define ROOF_VRAM_GAP       1664   // 0xD000 / 32
#define ROOF_VRAM_GAP_LEN    128

// (10/11) Escenas A y C en DOS PLANOS (arte del artista con paletas mejoradas, ver
// tools/gen_roof_layers.py): capa de ATRAS en BG_B (PAL0) y capa de ADELANTE en BG_A (PAL2); las dos
// son complementarias (donde una es transparente la otra no) y cada una trae su paleta de 16 colores.
// Lo que se anima (humo y fuego) NO esta en el fondo fijo: las celdas que cambian entre cuadros
// (src/roof_cells.h) viven en un bloque de VRAM por capa y el tilemap las apunta ahi. Los cuadros
// salen de TILESET en ROM (NEAR, roof_april.res), tira de N celdas por cuadro.
//   A: 3 cuadros, un bloque por capa (70 + 114 celdas), se pisa por DMA cada ROOF_A_INTERVAL ticks.
//   C: 7 cuadros (248 + 120 celdas = 11,8 KB por cuadro: no entran en un vblank), con DOBLE bloque:
//      el cuadro siguiente se va cargando por partes en el bloque oculto y a los ROOF_C_INTERVAL ticks
//      se cambia el tilemap de golpe (roofLayerShow), asi las dos capas cambian juntas.
#define ROOF_A_FRAMES          3
#define ROOF_A_INTERVAL        6   // ticks de cinematica (30 fps efectivos), como el humo de antes
#define ROOF_C_FRAMES          7
#define ROOF_C_INTERVAL        4   // multiplo de 4: ver roofAnimStepC (carga en 3 ticks y cambia en el 4)

// Celdas de las hojas de sprites (en pixeles)
#define CLIMB_W             56
#define CLIMB_H             64
#define CLIMB_FAR_W         40
#define CLIMB_FAR_H         48
#define TINY_W              48
#define TINY_H              64
#define FAR_W               72
#define FAR_H               88
#define NEAR_W             112   // (09/11) 104 -> 112: el Mike nuevo mide 108
#define NEAR_H             120
#define SPL_W               48
#define SPL_H               64
#define BAL_W               64
#define BAL_H               32

// ---------------------------------------------------------------------------
// Linea de tiempo (numeros de frame del analisis; 1 frame = 2 VBlanks NTSC)
// ---------------------------------------------------------------------------
#define T_FADE_IN            20   // Fundido de entrada de la escena A
#define T_A_TOTAL           127   // Duracion de la escena A (30/09: 121 -> 127
                                  // para que entren los 4 saltos escalonados)

// (09/11) "Fire!!" 10 -> 18: el fundido de entrada dura T_FADE_IN (20) y Splinter en reposo casi no
// se veia. Ahora se lo ve quieto hasta que termina la voz y recien ahi levanta el baston.
#define T_BAL_FIRE_IN        18   // "Fire!!" entra
#define T_BAL_FIRE_OUT       43   // ...y sale
// fire.wav dura 0,52 s = 15,6 cuadros de cinematica: la voz se apaga ~16 cuadros despues de entrar.
#define T_SPL_RAISE         (T_BAL_FIRE_IN + 16)   // 34: Splinter levanta el baston
#define T_BAL_HANG_IN        58   // "Hang on, April" entra
#define T_BAL_HANG_OUT       86   // ...y sale

// (12/11) La musica entra APENAS TERMINA el grito "Fire!!" y Splinter habla ENCIMA de ella
// ("Hang on, April" ya suena con el tema andando). Feedback de un jugador. Antes (18/09) entraba
// despues de "Hang on, April" (T_BAL_HANG_IN + 26 = 84), para no pisar la voz.
// fire.wav dura 0,52 s = 15,6 cuadros de cinematica y arranca en T_BAL_FIRE_IN (18): se apaga en
// el 33,6; el 34 es el mismo cuadro en que Splinter levanta el baston (T_SPL_RAISE). La voz va por
// CH2 y la musica por el canal de musica del driver, asi que conviven (como los "Attack!" del
// nivel). Como arranca 50 cuadros (1,7 s) antes, el tema (una sola pasada, 15,08 s) tambien
// termina 1,7 s antes: mas silencio al final del titulo, hasta que entra music_level1.
#define T_MUSIC_IN  (T_BAL_FIRE_IN + 16)   // 34

// Mismo nivel que el resto de la musica del juego (VOL_MUSIC_* en scenes.c).
#define CINEMATIC_MUSIC_VOL  90
#define T_CLIMB_START        60   // El grupo toma impulso y salta
#define T_CLIMB_TIME         32   // Duracion del salto: UN solo arco (30/09: de
                                  // 30 a 32 porque ahora el arco sube y ademas
                                  // cae hasta perderse detras del borde).
// (30/09) Saltan DE A UNA: cada tortuga arranca CLIMB_STAGGER ticks
// despues de la anterior, en el orden de climbRank (la de mas a la derecha
// primero, asi ninguna pasa por encima de otra que todavia esta parada).
#define CLIMB_STAGGER        11
#define T_CLIMB_END        (T_CLIMB_START + 3 * CLIMB_STAGGER + T_CLIMB_TIME)   // 125
#define SPL_FRAME_IDLE        0   // Splinter arranca en su 1ra pose (reposo)
#define SPL_FRAME_ALERT       1   // ...y pasa a la 2da (baston en alto) cuando termina
                                  // la voz "Fire!!" (T_SPL_RAISE), quedandose ahi
                                  // el resto de la escena (no respira).

#define T_BLACK              5    // Negro pleno de cada transicion
#define T_WIPE               8    // Crecimiento del wipe

#define T_PASS_TINY           8   // Escena B: tramo con el sprite mas chico
#define T_PASS_FAR            7   // ...con el mediano
#define T_PASS_NEAR           8   // ...y con el grande, hasta salir de cuadro
#define T_PASS  (T_PASS_TINY + T_PASS_FAR + T_PASS_NEAR)   // 23 por tortuga

// (19/09) Escena C acortada: caen y caminan mas rapido.
// Antes: FALL 16 / DOWN 12 / GETUP 10 / WALK 30 / HOLD 12 y arranques
// {6,26,58,62} -> 142 ticks = 4,73 s. Ahora son 102 ticks = 3,40 s.
// OJO al tocar estos numeros: la caminata recorre una distancia FIJA
// (C_LAND -> C_DOOR, 84 px), asi que si se baja T_C_WALK hay que bajar
// tambien C_WALK_ANIM_PERIOD o la tortuga patina (mueve los pies mas lento
// de lo que avanza). 84/22 = 3,8 px por tick = 1,9 px por frame de 60 Hz,
// que es el paso que tiene en el juego.
#define T_C_FALL             12   // Escena C: duracion de la caida (la
                                  // diagonal es mas larga que la vertical
                                  // que habia antes)
#define T_C_DOWN              8   // (sin uso desde 29/11: ahora arriveDownT[])
#define T_C_GETUP             8   // ...levantandose (2 frames x 4)
#define T_C_WALK             22   // Caminata de Leo y Mike al vano (las demas: arriveWalkT[])
#define T_C_HOLD              8   // Respiro con la azotea vacia antes de cortar

#define T_FADE_OUT           30   // Fundido final (en frames de 30 fps)
#define T_BLACK_HOLD         12

// ---------------------------------------------------------------------------
// ESCENA A - calle y fachada. Coordenadas medidas sobre el fondo de 256x224 (roof_a_back + roof_a_front)
// ---------------------------------------------------------------------------
// La vereda gris ocupa todo el angulo inferior izquierdo; el edificio en
// llamas esta a la derecha y la columna de humo sube por x ~200..240.
#define SPL_X               12   // Esquina sup. izq. del sprite de Splinter
#define SPL_Y              150   // (queda parado sobre la vereda)
#define BAL_X               62   // Globo de dialogo, arriba y a la izquierda
#define BAL_Y               96   // del grupo (para que el salto no lo tape)

// Recorrido del grupo: 5 puntos = 4 saltos en diagonal hacia arriba-derecha,
// de saliente en saliente, hasta perderse en el humo. Son coordenadas del
// CENTRO en X y de los PIES en Y.
// (30/09) SE DEJAN CAER DEL TECHO. Antes el arco iba de la azotea
// a lo alto de la fachada de enfrente (una parabola montada sobre una recta
// que SUBIA 102 px): se leia como un salto hacia adelante y arriba. Ahora es
// un tiro de verdad: suben CLIMB_RISE px en diagonal hacia la derecha, pasan
// por el vertice y caen, cada vez mas rapido, hasta perderse detras del borde
// del techo (el parapeto azul oscuro que corta la azotea en diagonal) o por
// abajo de la pantalla. Igual que la captura marcada.
//
// Pies en funcion de t = lt/T (0..1):  y = FROM_Y - A*t + B*t^2
// con A y B tales que el vertice queda CLIMB_RISE px arriba del arranque y el
// final en CLIMB_END_Y:  A = 2R + 2*sqrt(R*(R+D)),  B = A + D  (R = 96,
// D = END_Y - FROM_Y = 44)  ->  A = 424, B = 468, vertice en t = A/2B = 0,45.
// (20/12) Llegan MAS ALTO, como el arcade (captura de Gustavo: Raph llega unos 18 px mas arriba): R = 96 -> 114
// ->  A = 496, B = 540 (vertice en t = 0,459, 114 px arriba del arranque).
// La X avanza pareja; con TO_X = 212 el vertice cae en x ~164.
#define CLIMB_FROM_X       124
#define CLIMB_FROM_Y       206
#define CLIMB_TO_X         212
#define CLIMB_END_Y        250   // pies al final: ya fuera de cuadro o detras del borde
#define CLIMB_ARC_A        496   // (20/12) antes 424 (R = 114, ver arriba)
#define CLIMB_ARC_B        540   // (20/12) antes 468
// Borde del techo: la linea donde empieza el piso gris de la azotea, medida
// sobre ese fondo (256x224): y ~ 132 + 0,453*x (a partir de x~205 cae debajo de la
// pantalla). Una tortuga que YA paso el vertice y tiene los pies mas abajo que
// esa linea (+ CLIMB_EDGE_MARGIN, lo que ocupa el parapeto) cayo del otro lado
// del borde: se la deja de dibujar.
#define ROOF_EDGE_Y0       132
#define ROOF_EDGE_NUM       29   // pendiente 29/64 = 0,453
#define ROOF_EDGE_DEN       64
#define CLIMB_EDGE_MARGIN    4
// A mitad del arco pasan de roof_climb a roof_climb_far (la misma pose a 2/3):
// ya estan sobre la fachada, lejos de camara, y con un solo tamano quedaban de
// cinco pisos de alto. El cambio cae en el VERTICE del salto, que es donde
// menos se nota. 100 = nunca cambia, 0 = siempre la chica.
// (30/09) Ya no van hacia la fachada de enfrente: caen delante, siempre a la
// misma distancia de camara. Sin cambio de tamano.
#define CLIMB_SWAP_PCT     100

// Las 4 tortugas van en bloque pero LIGERAMENTE SEPARADAS (antes se fundian en
// una sola mancha). Leo (0) adelante, tapando en parte a los otros tres.
// El juego de offsets chico es el mismo escalado a 2/3.
// Separacion ampliada (~1.3x los valores originales): se
// veian demasiado pegoteadas paradas al principio, antes de saltar.
static const s16 climbOffX[4]    = {   0, -28,  26, -53 };
static const s16 climbOffY[4]    = {   0,   6,  11,   4 };
static const s16 climbFarOffX[4] = {   0, -19,  17, -35 };
static const s16 climbFarOffY[4] = {   0,   4,   7,   3 };
// Turno de salto de cada una (0 = primera). Por X de mas a la derecha a mas a
// la izquierda: la 2 (+26), la 0 (Leo, 0), la 1 (-28) y la 3 (-53).
static const u8  climbRank[4]    = {   1,   2,   0,   3 };

// ---------------------------------------------------------------------------
// ESCENA B - tunel de techos. Coordenadas sobre roof_bg_b.png (256x224)
// ---------------------------------------------------------------------------
// El punto de fuga del "tunel" esta arriba al centro; el fondo NO se mueve:
// toda la sensacion de acercamiento la da el sprite (chico -> grande) y la
// aceleracion del recorrido (cuadratica, como en una perspectiva real).
// Los tres tramos son continuos: cada uno arranca donde termina el anterior,
// un poco mas abajo (el sprite crece, asi que su centro tiene que bajar para
// que los pies sigan la misma linea de fuga).
#define PASS_VP_X          128   // Punto de fuga
#define PASS_VP_Y           96
#define PASS_TINY_END_X    124
#define PASS_TINY_END_Y    130
#define PASS_FAR_X         122   // Arranque del tramo mediano
#define PASS_FAR_Y         138
#define PASS_FAR_END_X     112
#define PASS_FAR_END_Y     178
#define PASS_NEAR_X        104   // Arranque del tramo grande
#define PASS_NEAR_Y        192
#define PASS_END_X         -30   // Sale de cuadro por abajo-izquierda (el punto
#define PASS_END_Y         380   // final queda fuera para que no se corte a la
                                 // vista al empezar la pasada siguiente)

// Para que las 4 pasadas no sean calcadas, cada una se corre un poco de lado.
// (29/11) Orden de caida: Leo, Mike, Don, Raph (filas 0..3 de roof_near/far/tiny). Leo y Mike caen casi al centro;
// Don mas a la izquierda y Raph mas a la derecha (antes { 0, 20, -16, 10 }).
static const s16 passDrift[4] = { 0, 20, -36, 36 };

// ---------------------------------------------------------------------------
// ESCENA C - azotea de April. Coordenadas sobre el fondo de 320x224 (roof_c_back + roof_c_front)
// ---------------------------------------------------------------------------
// El piso de la azotea ocupa el centro; el vano oscuro por donde entran esta a
// la derecha, contra el muro (su umbral cae en ~(238,156)). Las tortugas
// entran volando desde el humo de arriba-izquierda, aterrizan en el medio del
// techo y caminan derecho a la derecha hasta cruzarlo.
//
// Aca se usan las hojas del JUEGO, no el arte ripeado de la cinematica. El
// anclaje es por los PIES, igual que en el nivel: el sprite se dibuja en
// (x - PLAYER_SPRITE_W/2, y - PLAYER_FOOT_OFFSET).
// Trayectoria marcada sobre una captura (medida contra el fondo,
// 1:1 con los 320x224): las tortugas entran en diagonal desde el humo de la
// esquina superior izquierda y aterrizan en el medio de la azotea; de ahi
// caminan derecho a la derecha, hasta el vano.
//
// Los puntos que marco caen en (7,45) (39,61) (67,82) (92,99) (116,118)
// (137,135) y (154,161). El arranque de abajo esta sobre esa misma recta pero
// corrido hacia afuera de pantalla, para que el sprite ENTRE en cuadro en vez
// de aparecer de golpe ya medio visible.
#define C_FALL_FROM_X      -20   // Pies, fuera de cuadro por arriba-izquierda
#define C_FALL_FROM_Y       24
#define C_LAND_X           154   // Punto de caida, COMUN a las cuatro
#define C_LAND_Y           161   // ...linea de piso
#define C_DOOR_X           238   // Umbral del vano
#define C_DOOR_Y           156
// Caminan hacia la DERECHA y el arte de ANIM_WALK_FRONT ya mira para alla:
// no hace falta espejar. Poner TRUE si se invierte el sentido.
#define C_WALK_FLIP      FALSE

// (10/11) El fuego de la escena C era una rotacion de paleta (indices 5 y 6 de la columna de la llama):
// ahora son cuadros dibujados por el artista (ver ROOF_C_* arriba), asi que ya no hace falta.

// Frames concretos de las hojas del juego (verificado: las cuatro sheets
// tienen las 21 filas alineadas y la misma cantidad de frames en estas).
#define C_JUMP_LAND_FRAME    9   // Ultimo frame de ANIM_JUMP  (10 frames)
#define C_DOWN_FRAME        11   // Ultimo de ANIM_HIT_BEHIND_2 = tirada (roofSetAF lo recorta: Mike nuevo tiene 11 -> frame 10)
#define C_WALK_ANIM  ANIM_WALK_FRONT   // Caminata normal, de perfil
#define C_WALK_FRAMES        8   // Frames de C_WALK_ANIM
#define C_GETUP_FRAMES       2   // (sin uso desde 29/11)
#define C_SIT_FRAME          0   // (29/11) ANIM_GET_UP_2 frame 0 = Mike sentado en el piso (se queda asi mientras cae el resto)
#define C_STAND_FRAME        2   // ...y frame 2 = se esta parando (agachado), justo antes de caminar
// Las hojas vienen con `time 5` (12 fps a 60 Hz). Como la cinematica corre a
// 30, la animacion se maneja a mano para que camine al mismo ritmo que en el
// juego en vez de a la mitad.
// (19/09) Bajados de 3 y 5 a 2 y 4 junto con T_C_WALK/T_C_GETUP: la caminata
// se acorto de 30 a 22 ticks, asi que las piernas tienen que ir en la misma
// proporcion o el sprite patina.
#define C_WALK_ANIM_PERIOD   2   // Frames de cinematica por frame de caminata
#define C_GETUP_ANIM_PERIOD  4

// (29/11) Orden de llegada: Leo, Mike, Don, Raph (el mismo de la caida de la escena B). Mike le cae ENCIMA a Leo y
// queda tirado; Don y Raph caen al lado; cuando Raph ya aterrizo Mike se levanta y es el ULTIMO en cruzar el vano.
// (Antes: Leo, Don, Raph, Mike, con Mike cayendo sobre Raph.) Los indices son los del juego
// (0=Leo 1=Mike 2=Don 3=Raph, igual que personajeSeleccionado).
#define C_ARRIVALS           4
static const u8  arriveChar[C_ARRIVALS]  = {  0,  1,  2,  3 };
// Raph (3ra) demora un poco mas, y Mike arranca 4 frames despues que ella:
// como la caida dura lo mismo para todas, le cae justo encima al aterrizar.
// (19/09) Comprimidos de {6,26,58,62} al acortar la escena. El escalonado
// tiene un limite: si dos llegadas se juntan de mas hay TRES tortugas vivas
// a la vez mas tiempo del que aguanta ROOF_SPR_TILES_C y SPR_addSprite
// empieza a devolver NULL (en Megadrive eso NO crashea, devuelve basura).
// Con estos numeros las ventanas son [4,38] [18,52] [40,74] [44,94]: el pico
// sigue siendo de 3 simultaneas, igual que antes.
// (29/11) Con la caida de 12 ticks: Leo aterriza en 16 y camina hasta 38; Mike arranca 4 ticks despues que Leo (le cae
// encima: Leo ya se movio ~15 px) y queda tirado hasta el tick 54, o sea hasta que Raph (aterriza en 50) ya esta
// caminando; despues se levanta (8) y camina (22): termina en 84, la ultima. Leo se suelta (tick 38) justo cuando
// Raph arranca (la iteracion de Leo va primero), asi que como mucho hay 3 hojas vivas a la vez (como antes).
static const s16 arriveStart[C_ARRIVALS] = {  4,  8, 24, 38 };
// Solo Mike queda tirado (arriveDownT = cuantos ticks; el resto 0).
static const u8  arriveDown[C_ARRIVALS]  = {  0,  1,  0,  0 };
static const u8  arriveDownT[C_ARRIVALS] = {  0, 34,  0,  0 };
// Don aterriza un poco a la izquierda de Mike y Raph a la derecha (y 2 px mas arriba / abajo: Don queda detras de Mike
// tirado y Raph delante) para que no se tapen del todo. La caminata dura lo que pide su distancia al vano
// (~3,8 px por tick, como en el juego): 84 / 98 / 70 px.
static const s16 landDX[C_ARRIVALS]      = {  0,  0, -14,  14 };
static const s16 landDY[C_ARRIVALS]      = {  0,  0,  -2,   2 };
static const u8  arriveWalkT[C_ARRIVALS] = { 22, 22,  26,  18 };

// ===========================================================================
// Estado interno
// ===========================================================================
static Sprite *climbSpr[4];
static Sprite *climbFarSpr[4];
static Sprite *splinterSpr;
static Sprite *baloonSpr;
static Sprite *passTinySpr;
static Sprite *passFarSpr;
static Sprite *passNearSpr;
static Sprite *roofSpr[C_ARRIVALS];   // Escena C: uno por LLEGADA (no por
                                      // personaje). Se suelta apenas cruza el
                                      // vano, asi nunca hay mas de dos hojas
                                      // del juego (169 tiles c/u) en VRAM.

// Hojas del juego indexadas como personajeSeleccionado: 0=Leo 1=Mike 2=Don 3=Raph
// (06/12) la elige playerSheetDef() (COLOR MODE COMICS: hojas recoloreadas)

static u16 roofPal[64];         // CRAM completa de la escena en curso
static const u16 roofBlack[64] = { 0 };

static u16 roofAnimT;       // ticks desde el ultimo cuadro (A) / fase del cambio (C)
static u16 roofAnimF;       // cuadro que se ve

// ---------------------------------------------------------------------------
// Un "frame" de la cinematica = DOS VBlanks (30 fps efectivos sobre NTSC).
// Devuelve TRUE si algun jugador apreto START.
// ---------------------------------------------------------------------------
static bool roofSkipPressed(void) {
    return ((JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START)
           ? TRUE : FALSE;
}

static bool roofTick(void) {
    SPR_update();
    SYS_doVBlankProcess();
    SYS_doVBlankProcess();
    return roofSkipPressed();
}

static bool roofWait(u16 frames) {
    while (frames--) if (roofTick()) return TRUE;
    return FALSE;
}

// ---------------------------------------------------------------------------
// Armado de la CRAM: una linea por bloque logico. Pasar NULL deja la linea en
// negro (lo que hace que una escena no "herede" colores de la anterior).
// ---------------------------------------------------------------------------
static void roofBuildPal(const u16 *p0, const u16 *p1,
                         const u16 *p2, const u16 *p3) {
    const u16 *src[4] = { p0, p1, p2, p3 };
    // (10/11) Las paletas de los recursos FAR pueden quedar pasados los 3 MB: se leen con FAR_SAFE.
    for (u16 line = 0; line < 4; line++) {
        const u16 *s = src[line] ? (const u16 *)FAR_SAFE(src[line], 32) : NULL;
        for (u16 i = 0; i < 16; i++)
            roofPal[line * 16 + i] = s ? s[i] : 0;
    }
}

// ---------------------------------------------------------------------------
// Interpolacion: lineal y cuadratica (acelera) sobre 0..T
// ---------------------------------------------------------------------------
static s16 lerpS(s16 a, s16 b, s16 t, s16 T) {
    return a + (s16)(((s32)(b - a) * t) / T);
}

static s16 accelS(s16 a, s16 b, s16 t, s16 T) {
    return a + (s16)(((s32)(b - a) * t * t) / ((s32)T * T));
}

// ---------------------------------------------------------------------------
// Posicionar un sprite por su CENTRO (las hojas far/near vienen centradas por
// la caja del contenido, asi que el centro es el ancla comun de las dos).
// ---------------------------------------------------------------------------
static void sprCenter(Sprite *s, s16 cx, s16 cy, s16 w, s16 h) {
    SPR_setPosition(s, cx - (w >> 1), cy - (h >> 1));
}

// FONDO EN CAPAS: carga, wipe de entrada y animacion (10/11)
// ===========================================================================
// Una capa = un fondo fijo (IMAGE, con las celdas animadas en blanco) + sus cuadros de animacion
// (TILESET) + las celdas del plano que se animan. Las escenas A y C usan dos capas (BG_B y BG_A);
// la B, una sola y sin animacion (n = 0).
// ---------------------------------------------------------------------------
typedef struct {
    const Image   *img;        // fondo fijo
    const TileSet *anim;       // cuadros: n celdas por cuadro, contiguas (NONE NONE); NULL = fija
    const u8      *cells;      // (x, y) en tiles de cada celda animada
    u16            n;          // cantidad de celdas animadas
    VDPPlane       plane;      // BG_B (atras) o BG_A (adelante)
    u16            pal;        // linea de paleta del plano
    u16            bgIdx;      // primer tile del fondo fijo en VRAM
    u16            animIdx[2]; // bloque(s) de VRAM de los cuadros (el [1] solo con doble bloque)
    u16            shown;      // bloque que el tilemap esta mostrando
} RoofLayer;

// Sube el fondo fijo de la capa a VRAM desde 'vram'; devuelve el primer tile libre.
static u16 roofLayerLoad(RoofLayer *L, u16 vram) {
    L->bgIdx = vram;
    L->shown = 0;
    VDP_loadTileSet(L->img->tileset, vram, DMA);
    return (u16)(vram + L->img->tileset->numTile);
}

// Los cuadros pasan por RAM (los TILESET de los cuadros son FAR: ni el DMA en cola ni la CPU pueden leerlos
// directo, la ventana de banco puede apuntar a otro lado). Tamano por cuadro: A sube la capa de atras (70
// celdas) y la de adelante (114) en el mismo cuadro (5.888 B), C una tanda de hasta ROOF_CHUNK celdas.
// (20/12) Antes era un buffer propio (roofBuf, MEM_alloc de 5.888 B en cada escena A y C): el heap libre del
// juego anda por los 5.600-6.300 B y si no alcanzaba la escena se salteaba ENTERA sin avisar (reporte de un
// tester: despues de terminar el juego, la partida nueva arrancaba sin Splinter ni la azotea y sin musica,
// que entra en la escena A). Ahora usa el buffer temporal del DMA de SGDK (8 KB, ya reservado desde el
// arranque): DMA_allocateAndQueueDma para lo que va en cola y DMA_allocateTemp para las cargas directas.
#define ROOF_CHUNK      124                       // celdas por tanda (C: adelante va en 2 mitades)

static const u32 *roofLayerSrc(const RoofLayer *L, u16 frame, u16 from) {
    return L->anim->tiles + ((u32)(frame * L->n + from) * 8);
}

// Ubica los bloques de cuadros de la capa (cada uno: n tiles seguidos) y sube el cuadro 0 al bloque 0
// (DMA directo, de a ROOF_CHUNK celdas por el buffer temporal del DMA). idx1 solo hace falta con doble
// bloque (escena C).
static void roofLayerBlocks(RoofLayer *L, u16 idx0, u16 idx1) {
    L->animIdx[0] = idx0;
    L->animIdx[1] = idx1;
    if (!L->n) return;
    for (u16 from = 0; from < L->n; from += ROOF_CHUNK) {
        u16 cnt = (u16)(L->n - from);
        if (cnt > ROOF_CHUNK) cnt = ROOF_CHUNK;
        const u32 bytes = (u32)cnt * 32;
        SYS_disableInts();              // SGDK: el buffer temporal se puede vaciar en una interrupcion
        u8 *b = (u8 *)DMA_allocateTemp((u16)(bytes / 2));
        if (b) {
            memcpy(b, FAR_SAFE(roofLayerSrc(L, 0, from), bytes), bytes);
            VDP_loadTileData((const u32 *)b, (u16)(idx0 + from), cnt, DMA);
            DMA_releaseTemp((u16)(bytes / 2));
        }
        SYS_enableInts();
    }
}

// Rectangulo del fondo fijo (recortado a lo que tiene la imagen: la capa de adelante de C es mas angosta).
static void roofLayerRect(const RoofLayer *L, u16 x, u16 y, u16 w, u16 h) {
    u16 iw = L->img->tilemap->w, ih = L->img->tilemap->h;
    if (x >= iw || y >= ih) return;
    if (x + w > iw) w = iw - x;
    if (y + h > ih) h = ih - y;
    if (!w || !h) return;
    VDP_setTileMapEx(L->plane, L->img->tilemap,
                     TILE_ATTR_FULL(L->pal, FALSE, FALSE, FALSE, L->bgIdx),
                     x, y, x, y, w, h, DMA);
}

// Las celdas animadas dentro de [0,maxX) x [0,maxY) apuntan al bloque que se esta mostrando.
static void roofLayerCells(const RoofLayer *L, u16 maxX, u16 maxY) {
    for (u16 i = 0; i < L->n; i++) {
        u16 x = L->cells[2 * i], y = L->cells[2 * i + 1];
        if (x < maxX && y < maxY)
            VDP_setTileMapXY(L->plane,
                             TILE_ATTR_FULL(L->pal, FALSE, FALSE, FALSE, L->animIdx[L->shown] + i), x, y);
    }
}

static void roofLayerDrawAll(const RoofLayer *L) {
    roofLayerRect(L, 0, 0, L->img->tilemap->w, L->img->tilemap->h);
    roofLayerCells(L, 64, 32);
}

// Carga (por DMA en cola, pasando por el buffer temporal del DMA) las celdas [from, from+count) del 'frame'
// en el bloque 'blk'. (20/12) 'bufOff' ya no se usa (era el lugar dentro de roofBuf). Si el buffer del cuadro
// no alcanza, esa tanda no se sube (la capa queda un cuadro sin animar) en lugar de saltearse la escena.
static void roofLayerFill(const RoofLayer *L, u16 blk, u16 frame, u16 from, u16 count, u16 bufOff) {
    (void)bufOff;
    if (!L->n || !count) return;
    const u32 bytes = (u32)count * 32;
    u8 *b = (u8 *)DMA_allocateAndQueueDma(DMA_VRAM, (u16)((L->animIdx[blk] + from) * 32), (u16)(bytes / 2), 2);
    if (b) memcpy(b, FAR_SAFE(roofLayerSrc(L, frame, from), bytes), bytes);
}

// Muestra el bloque 'blk': todas las celdas de la capa pasan a apuntarlo (solo tilemap, no hay DMA).
static void roofLayerShow(RoofLayer *L, u16 blk) {
    L->shown = blk;
    roofLayerCells(L, 64, 32);
}

// Wipe tipo iris que crece desde la esquina superior izquierda, sobre una o dos capas. Solo se dibuja
// lo NUEVO de cada paso (las columnas que se sumaron a lo alto de lo ya revelado, mas las filas que se
// sumaron a lo ancho de lo anterior), asi el DMA por frame queda chico. Las celdas animadas se vuelven a
// apuntar enseguida de cada rectangulo, asi nunca se ve el fondo "en blanco".
static bool roofLayersWipe(RoofLayer **ls, u16 nl) {
    const u16 cols = ls[0]->img->tilemap->w;
    const u16 rows = ls[0]->img->tilemap->h;
    u16 prevW = 0, prevH = 0;

    for (u16 t = 1; t <= T_WIPE; t++) {
        u16 w = (cols * t) / T_WIPE;
        u16 h = (rows * t) / T_WIPE;
        for (u16 l = 0; l < nl; l++) {
            if (w > prevW) roofLayerRect(ls[l], prevW, 0, w - prevW, h);
            if (h > prevH) roofLayerRect(ls[l], 0, prevH, prevW, h - prevH);
            roofLayerCells(ls[l], w, h);
        }
        prevW = w; prevH = h;
        if (roofTick()) return FALSE;
    }
    // (16/11) Antes aca se REDIBUJABA todo el fondo (roofLayerRect de cols x rows) y se volvian a apuntar las
    // celdas animadas. El ultimo paso del bucle (t = T_WIPE: w = cols, h = rows) ya dejo cubierta toda la
    // pantalla, asi que no hacia falta, y hacia dano: el tilemap de la ROM trae esas celdas EN BLANCO, y
    // entre el DMA del redibujo y las ~370 escrituras por CPU que las vuelven a apuntar pasaba un cuadro
    // con el humo y el fuego borrados (reporte de un tester en hardware y BlastEm: el segundo cuadro
    // parpadea en negro al empezar la escena de la azotea).
    return TRUE;
}

// ---------------------------------------------------------------------------
// Animacion de la Escena A: un bloque por capa; cada ROOF_A_INTERVAL ticks se pisa con el cuadro siguiente
// por DMA en cola (70 + 114 celdas = 5,9 KB).
// ---------------------------------------------------------------------------
static void roofAnimStepA(RoofLayer *back, RoofLayer *front) {
    if (++roofAnimT < ROOF_A_INTERVAL) return;
    roofAnimT = 0;
    if (++roofAnimF >= ROOF_A_FRAMES) roofAnimF = 0;
    roofLayerFill(back,  0, roofAnimF, 0, back->n,  0);
    roofLayerFill(front, 0, roofAnimF, 0, front->n, (u16)(back->n * 32));
}

// ---------------------------------------------------------------------------
// Animacion de la Escena C: doble bloque. En ROOF_C_INTERVAL (4) ticks: 0 = capa de atras (120 celdas),
// 1 y 2 = las dos mitades de la de adelante (124 celdas c/u), 3 = se cambia el tilemap de las dos y listo.
// Cada paso mueve menos de 4 KB por vblank.
// ---------------------------------------------------------------------------
static void roofAnimStepC(RoofLayer *back, RoofLayer *front) {
    u16 next = (u16)((roofAnimF + 1) % ROOF_C_FRAMES);
    u16 blk  = (u16)(back->shown ^ 1);
    switch (roofAnimT) {
        case 0: roofLayerFill(back, blk, next, 0, back->n, 0); break;
        case 1: roofLayerFill(front, blk, next, 0, front->n / 2, 0); break;
        case 2: roofLayerFill(front, blk, next, front->n / 2, (u16)(front->n - front->n / 2), 0); break;
        default:
            roofLayerShow(back, blk);
            roofLayerShow(front, blk);
            roofAnimF = next;
            break;
    }
    if (++roofAnimT >= ROOF_C_INTERVAL) roofAnimT = 0;
}


// Corte duro a negro: apaga la CRAM, limpia planos y suelta los sprites que
// queden de la escena anterior. Criterio de retorno unico en todo el modulo:
// TRUE = seguir, FALSE = el jugador apreto START.
static bool roofCutToBlack(void) {
    PAL_setColors(0, roofBlack, 64, DMA);
    SYS_doVBlankProcess();
    // SPR_reset() invalida TODOS los Sprite* de la escena anterior: hay que
    // olvidarlos aca o quedan punteros colgados.
    SPR_reset();
    SPR_update();
    splinterSpr = baloonSpr = NULL;
    passTinySpr = passFarSpr = passNearSpr = NULL;
    for (u16 i = 0; i < 4; i++) { climbSpr[i] = NULL; climbFarSpr[i] = NULL; }
    for (u16 i = 0; i < C_ARRIVALS; i++) roofSpr[i] = NULL;
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    SYS_doVBlankProcess();
    return !roofWait(T_BLACK);
}

// ===========================================================================
// ESCENA A - Calle y fachada del edificio de April en llamas (frames 1..121)
// ===========================================================================
// Plano fijo, sin scroll: todo lo que se mueve son sprites. Splinter queda
// congelado en su 2da pose; los globos aparecen y desaparecen segun la tabla del
// analisis; el grupo de 4 tortugas pega UN salto largo hacia arriba-derecha.
// ---------------------------------------------------------------------------
// Dibuja el grupo con la hoja grande o la chica segun `big`. La otra queda
// oculta: los 8 sprites viven toda la escena A (344 tiles de sprite en total),
// asi no hay altas y bajas de VRAM en el medio del salto.
// 'falling' = ya paso el vertice: la que cruzo el borde del techo se oculta.
static void climbSetPose(s16 cx, s16 cy, u16 frame, bool big, bool falling) {
    for (u16 i = 0; i < 4; i++) {
        if (falling) {
            s16 fx = (s16)(cx + (big ? climbOffX[i] : climbFarOffX[i]));
            s16 fy = (s16)(cy + (big ? climbOffY[i] : climbFarOffY[i]));
            s16 edge = (s16)(ROOF_EDGE_Y0 + ((s32)fx * ROOF_EDGE_NUM) / ROOF_EDGE_DEN);
            if (fy > edge + CLIMB_EDGE_MARGIN) {
                SPR_setVisibility(climbSpr[i],    HIDDEN);
                SPR_setVisibility(climbFarSpr[i], HIDDEN);
                continue;
            }
        }
        if (big) {
            SPR_setPosition(climbSpr[i], cx + climbOffX[i] - CLIMB_W / 2,
                                         cy + climbOffY[i] - CLIMB_H);
            SPR_setAnimAndFrame(climbSpr[i], i, frame);
        } else {
            SPR_setPosition(climbFarSpr[i], cx + climbFarOffX[i] - CLIMB_FAR_W / 2,
                                            cy + climbFarOffY[i] - CLIMB_FAR_H);
            SPR_setAnimAndFrame(climbFarSpr[i], i, frame);
        }
        SPR_setVisibility(climbSpr[i],    big ? VISIBLE : HIDDEN);
        SPR_setVisibility(climbFarSpr[i], big ? HIDDEN  : VISIBLE);
    }
}

// (30/09) Un tick del salto escalonado. 'ft' = ticks desde T_CLIMB_START.
// Cada tortuga hace el mismo arco (ver CLIMB_ARC_*) corrido por su offset del
// grupo, arrancando en su turno; hasta entonces sigue parada donde estaba.
static void climbStep(s16 ft) {
    const s32 T = T_CLIMB_TIME;
    for (u16 i = 0; i < 4; i++) {
        s16 lt = (s16)(ft - climbRank[i] * CLIMB_STAGGER);
        if (lt < 0) continue;                       // todavia no le toca
        if (lt >= T_CLIMB_TIME) {                   // ya cayo
            SPR_setVisibility(climbSpr[i], HIDDEN);
            continue;
        }
        s16 x = (s16)(lerpS(CLIMB_FROM_X, CLIMB_TO_X, lt, T_CLIMB_TIME) + climbOffX[i]);
        // y = FROM_Y - A*t + B*t^2 con t = lt/T (ver CLIMB_ARC_*)
        s16 y = (s16)(CLIMB_FROM_Y + climbOffY[i]
                      - ((s32)CLIMB_ARC_A * lt) / T
                      + ((s32)CLIMB_ARC_B * lt * lt) / (T * T));
        // Ya bajando (t > A/2B) y con los pies del otro lado del borde del
        // techo: cayo detras, no se dibuja mas.
        if ((s32)lt * 2 * CLIMB_ARC_B > (s32)CLIMB_ARC_A * T) {
            s16 edge = (s16)(ROOF_EDGE_Y0 + ((s32)x * ROOF_EDGE_NUM) / ROOF_EDGE_DEN);
            if (y > edge + CLIMB_EDGE_MARGIN) {
                SPR_setVisibility(climbSpr[i], HIDDEN);
                continue;
            }
        }
        // Frame 0 = apoyado (impulso, solo el primer tick), 1 = en el aire
        SPR_setPosition(climbSpr[i], x - CLIMB_W / 2, y - CLIMB_H);
        SPR_setAnimAndFrame(climbSpr[i], i, (lt == 0) ? 0 : 1);
        SPR_setVisibility(climbSpr[i], VISIBLE);
    }
}

static void climbHideAll(void) {
    for (u16 i = 0; i < 4; i++) {
        SPR_setVisibility(climbSpr[i],    HIDDEN);
        SPR_setVisibility(climbFarSpr[i], HIDDEN);
    }
}

static bool roofSceneABody(void) {
    SPR_initEx(ROOF_SPR_TILES_A);
    // (10/11) Dos capas: atras (BG_B, PAL0) y adelante (BG_A, PAL2). Los tiles de las dos y los bloques de
    // cuadros del humo/fuego van uno tras otro desde TILE_USER_INDEX; los sprites viven en el otro extremo
    // de la VRAM (ver SPR_initEx).
    static RoofLayer layA[2];
    layA[0] = (RoofLayer){ .img = &roof_a_back,  .anim = &roof_a_back_anim,  .cells = roof_a_back_cells,
                           .n = ROOF_A_BACK_N,  .plane = BG_B, .pal = PAL0 };
    layA[1] = (RoofLayer){ .img = &roof_a_front, .anim = &roof_a_front_anim, .cells = roof_a_front_cells,
                           .n = ROOF_A_FRONT_N, .plane = BG_A, .pal = PAL2 };
    u16 vramA = roofLayerLoad(&layA[0], TILE_USER_INDEX);          // 594 tiles
    vramA = roofLayerLoad(&layA[1], vramA);                        // + 306
    roofLayerBlocks(&layA[0], vramA, 0);                           // + 70 celdas
    roofLayerBlocks(&layA[1], (u16)(vramA + ROOF_A_BACK_N), 0);    // + 114 = 1100 < 1168 (ver ROOF_SPR_TILES_A)
    roofLayerDrawAll(&layA[0]);
    roofLayerDrawAll(&layA[1]);
    roofAnimT = 0; roofAnimF = 0;

    // PAL0 capa de atras | PAL1 las 4 tortugas + Splinter + globos (los tres comparten la paleta unica del
    // arcade) | PAL2 capa de adelante. Se arma la CRAM entera y se funde desde negro.
    roofBuildPal(roof_a_back.palette->data, roof_climb.palette->data,
                 roof_a_front.palette->data, NULL);

    splinterSpr = SPR_addSprite(&roof_splinter, SPL_X, SPL_Y,
                                TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    if (!splinterSpr) return FALSE;
    // Arranca en la pose de reposo (frame 0); pasa a la de alerta cuando
    // aparece el globo "Fire!!" (ver el bucle de abajo) y se queda ahi.
    SPR_setAnimAndFrame(splinterSpr, 0, SPL_FRAME_IDLE);
    SPR_setDepth(splinterSpr, -1);   // Splinter, en la vereda, delante de todos

    baloonSpr = SPR_addSprite(LRES(roof_baloon), BAL_X, BAL_Y,
                              TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    if (!baloonSpr) return FALSE;
    SPR_setVisibility(baloonSpr, HIDDEN);

    // El grupo arranca quieto en el primer punto del recorrido, apoyado.
    // Leo (0) al frente: SPR_setDepth mas chico = mas adelante.
    for (u16 i = 0; i < 4; i++) {
        climbSpr[i]    = SPR_addSprite(&roof_climb, 0, 0,
                                       TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        climbFarSpr[i] = SPR_addSprite(&roof_climb_far, 0, 0,
                                       TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!climbSpr[i] || !climbFarSpr[i]) return FALSE;
        SPR_setDepth(climbSpr[i],    (s16)i);
        SPR_setDepth(climbFarSpr[i], (s16)i);
    }
    climbSetPose(CLIMB_FROM_X, CLIMB_FROM_Y, 0, TRUE, FALSE);

    SPR_update();
    PAL_setColors(0, roofBlack, 64, DMA);
    PAL_fadeIn(0, 63, roofPal, T_FADE_IN * 2, TRUE);

    for (u16 f = 0; f < T_A_TOTAL; f++) {
        // --- Globos de dialogo + pose de Splinter ---
        // (09/11) Levanta el baston (2da pose) cuando termina la voz "Fire!!" y se queda asi.
        if (f == T_SPL_RAISE) SPR_setAnimAndFrame(splinterSpr, 0, SPL_FRAME_ALERT);
        if (f == T_BAL_FIRE_IN) {
            SPR_setAnimAndFrame(baloonSpr, 0, 0);       // "Fire!!"
            SPR_setVisibility(baloonSpr, VISIBLE);
            // Voice over "Fire!!" en sincro con el globo. CH2 (no CH4: el
            // driver XGM2 de SGDK solo implementa 3 canales PCM reales,
            // PCM0..PCM2 = SOUND_PCM_CH1..CH3 -- SOUND_PCM_CH4 esta declarado
            // en sound.h pero el Z80 no lo atiende, y usarlo corrompe el
            // comando del driver -- bug encontrado 29/08, ver DEVLOG).
            XGM2_playPCMEx(fire_vo, sizeof(fire_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
        } else if (f == T_BAL_FIRE_OUT) {
            SPR_setVisibility(baloonSpr, HIDDEN);
        } else if (f == T_BAL_HANG_IN) {
            SPR_setAnimAndFrame(baloonSpr, 0, 1);       // "Hang on, April"
            SPR_setVisibility(baloonSpr, VISIBLE);
            // Voice over "Hang on, April" en sincro con el globo (CH2, ver nota arriba).
            XGM2_playPCMEx(hang_on_april_vo, sizeof(hang_on_april_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
        } else if (f == T_MUSIC_IN) {
            // Tema de la intro arcade ("01 - Opening Demo"), que hasta ahora
            // solo sonaba en SCENE_INTRO_ARCADE. (12/11) Entra al terminar el "Fire!!" y
            // "Hang on, April" suena encima (ver T_MUSIC_IN).
            //
            // setLoopNumber va SIEMPRE ANTES del play -- el driver latchea el
            // numero de loops en el instante del play (misma trampa que
            // music_credits y music_scene_clear).
            //
            // (19/09) SIN LOOP: suena UNA sola vez y se
            // apaga. Antes iba con loop infinito porque desde aca hasta que
            // arranca el nivel pasan ~17 s y el VGM dura 15,08 s, o sea que
            // quedan un par de segundos de silencio en la cola del titulo;
            // pero con loop se escuchaba el tema volver a empezar, que es
            // peor. El apagado de verdad lo hace showScene11Title cuando
            // XGM2_isPlaying() da FALSE (ver ahi).
            XGM2_setLoopNumber(0);
#if INTRO_TITLE_PCM
            // (18/11) PRUEBA: la intro cantada como PCM (CH3: la voz "Hang on, April" va por CH2).
            if (bgmEnabled)      // (24/11) MUSIC OFF (OPTIONS)
                XGM2_playPCMEx(intro_title_pcm, sizeof(intro_title_pcm), INTRO_TITLE_PCM_CINE_CH, 15, TRUE, FALSE);   // (29/11) 6650 Hz = halfRate
#else
            playMusicVol(music_intro_arcade, CINEMATIC_MUSIC_VOL);
#endif
        } else if (f == T_BAL_HANG_OUT) {
            SPR_setVisibility(baloonSpr, HIDDEN);
        }

        // --- Se tiran del techo DE A UNA: sube, pasa el vertice y cae ---
        if (f >= T_CLIMB_START && f < T_CLIMB_END) {
            climbStep((s16)(f - T_CLIMB_START));
        } else if (f == T_CLIMB_END) {
            // Ya cayeron detras del borde (o por abajo): se los deja de ver.
            climbHideAll();
        }

        roofAnimStepA(&layA[0], &layA[1]);

        if (roofTick()) return FALSE;
    }
    return TRUE;
}

// ===========================================================================
// ESCENA B - Tunel de techos: pasada de las 4 tortugas (frames 134..226)
// ===========================================================================
// Fondo totalmente fijo. Cada tortuga aparece chica en el punto de fuga, se
// acerca acelerando y a mitad de camino se cambia el sprite chico por el
// grande (el "zoom" del arcade) hasta salir de cuadro por abajo-izquierda.
// Los dos sprites se crean UNA vez para toda la escena y se reusan en las 4
// pasadas cambiandoles la fila de animacion: asi no hay altas y bajas de VRAM
// en el medio de la escena.
// ---------------------------------------------------------------------------
static bool roofSceneB(void) {
    SPR_initEx(ROOF_SPR_TILES_B);
    static RoofLayer layB;
    layB = (RoofLayer){ .img = &roof_bg_b, .plane = BG_B, .pal = PAL0 };
    roofLayerLoad(&layB, TILE_USER_INDEX);
    roofBuildPal(roof_bg_b.palette->data, roof_far.palette->data, NULL, NULL);
    PAL_setColors(0, roofPal, 64, DMA);

    // Los tres tamanos se crean UNA vez para toda la escena y se reusan en las
    // 4 pasadas cambiandoles la fila de animacion: asi no hay altas y bajas de
    // VRAM de sprite en el medio de la escena.
    passTinySpr = SPR_addSprite(&roof_tiny, -TINY_W, -TINY_H,
                                TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    passFarSpr  = SPR_addSprite(&roof_far,  -FAR_W,  -FAR_H,
                                TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    passNearSpr = SPR_addSprite(&roof_near, -NEAR_W, -NEAR_H,
                                TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    if (!passTinySpr || !passFarSpr || !passNearSpr) return FALSE;
    SPR_setVisibility(passTinySpr, HIDDEN);
    SPR_setVisibility(passFarSpr,  HIDDEN);
    SPR_setVisibility(passNearSpr, HIDDEN);
    SPR_update();

    RoofLayer *lsB[1] = { &layB };
    if (!roofLayersWipe(lsB, 1)) return FALSE;

    for (u16 i = 0; i < 4; i++) {
        s16 drift = passDrift[i];
        SPR_setAnimAndFrame(passTinySpr, i, 0);
        SPR_setAnimAndFrame(passFarSpr,  i, 0);
        SPR_setAnimAndFrame(passNearSpr, i, 0);

        for (u16 t = 0; t < T_PASS; t++) {
            // Un solo sprite visible por vez: el swap ES el "zoom".
            Sprite *cur;
            s16 cx, cy, w, h;

            if (t < T_PASS_TINY) {
                // --- Punto de fuga: sale del fondo del tunel ---
                s16 lt = (s16)t;
                cur = passTinySpr; w = TINY_W; h = TINY_H;
                cx = accelS(PASS_VP_X, PASS_TINY_END_X + drift, lt, T_PASS_TINY);
                cy = accelS(PASS_VP_Y, PASS_TINY_END_Y,         lt, T_PASS_TINY);
            } else if (t < T_PASS_TINY + T_PASS_FAR) {
                // --- Media distancia ---
                s16 lt = (s16)(t - T_PASS_TINY);
                cur = passFarSpr; w = FAR_W; h = FAR_H;
                cx = accelS(PASS_FAR_X + drift, PASS_FAR_END_X + drift, lt, T_PASS_FAR);
                cy = accelS(PASS_FAR_Y,         PASS_FAR_END_Y,         lt, T_PASS_FAR);
            } else {
                // --- Encima de la camara: pasa por delante y sale de cuadro ---
                s16 lt = (s16)(t - T_PASS_TINY - T_PASS_FAR);
                cur = passNearSpr; w = NEAR_W; h = NEAR_H;
                cx = accelS(PASS_NEAR_X + drift, PASS_END_X + drift, lt, T_PASS_NEAR);
                cy = accelS(PASS_NEAR_Y,         PASS_END_Y,         lt, T_PASS_NEAR);
            }

            SPR_setVisibility(passTinySpr, (cur == passTinySpr) ? VISIBLE : HIDDEN);
            SPR_setVisibility(passFarSpr,  (cur == passFarSpr)  ? VISIBLE : HIDDEN);
            SPR_setVisibility(passNearSpr, (cur == passNearSpr) ? VISIBLE : HIDDEN);
            sprCenter(cur, cx, cy, w, h);

            if (roofTick()) return FALSE;
        }
    }

    SPR_setVisibility(passTinySpr, HIDDEN);
    SPR_setVisibility(passFarSpr,  HIDDEN);
    SPR_setVisibility(passNearSpr, HIDDEN);
    return TRUE;
}

// ===========================================================================
// ESCENA C - Azotea de April, de cerca
// ===========================================================================
// Aca ya no se usa el arte ripeado de la cinematica sino las hojas del JUEGO
// (chars.res): esta escena empalma con el gameplay y las tortugas tienen que
// verse como en el nivel.
//
// Cada llegada es siempre la misma secuencia:
//   cae (ultimo frame de ANIM_JUMP) -> [Mike: tirada + ANIM_GET_UP_2] ->
//   ANIM_WALK_FRONT hasta el vano -> se suelta el sprite al cruzarlo
//
// Las cuatro caen en el medio de la azotea (Don y Raph unos 14 px a cada lado del punto de Leo y Mike), escalonadas
// (arriveStart): las caminatas casi no se pisan. La excepcion es a proposito (29/11): Mike aterriza 4 ticks despues
// que Leo, todavia encima suyo, y queda tirado hasta que Don y Raph ya cayeron; es el ultimo en cruzar el vano.
//
// Como mucho hay DOS tortugas vivas a la vez (338 tiles de sprite).
// ---------------------------------------------------------------------------
// Anclaje por los pies + profundidad por altura: la que esta mas abajo en
// pantalla tapa a las de atras (y a Mike, que cae ultimo y mas abajo, lo deja
// justo por delante de Raph).
// (20/12) 'back' > 0 manda al sprite DETRAS de todos los demas (Mike, que cae encima de Leo y queda sentado:
// antes, por estar mas abajo, quedaba por delante de Don al pasar al lado). Mas profundidad = mas atras.
#define ROOF_BACK_DEPTH  256
static void roofPlaceFeet(Sprite *s, s16 fx, s16 fy, bool back) {
    SPR_setPosition(s, fx - PLAYER_SPRITE_W / 2, fy - PLAYER_FOOT_OFFSET);
    SPR_setDepth(s, (s16)(ROOF_SCREEN_H - fy + (back ? ROOF_BACK_DEPTH : 0)));
}

// (20/10) Setea anim+frame con CLAMP al largo real de la anim de ESA hoja.
// La hoja nueva de Mike tiene 11 frames en ANIM_HIT_BEHIND_2 (la vieja 12):
// pedir el frame 11 leia animation->frames[11] fuera del array, SPR_update
// usaba basura como puntero y en consola real (68000) saltaba ADDRESS ERROR
// (los emuladores no emulan esa excepcion y seguian de largo).
static void roofSetAF(Sprite* s, u16 anim, u16 fr) {
    const SpriteDefinition* d = s->definition;
    if (anim >= d->numAnimation) anim = 0;
    u16 n = d->animations[anim]->numFrame;
    if (fr >= n) fr = n - 1;
    SPR_setAnimAndFrame(s, (s16)anim, (s16)fr);
}

static bool roofSceneCBody(void) {
    SPR_initEx(ROOF_SPR_TILES_C);
    // (10/11) Dos capas: atras = la azotea (BG_B, PAL0), adelante = humo y fuego (BG_A, PAL2), las dos
    // con doble bloque de cuadros (ver ROOF_C_*). PAL1 = paleta de las tortugas del juego (las 4 hojas
    // comparten una sola, por eso alcanza con la de Leo, igual que en el nivel).
    static RoofLayer layC[2];
    layC[0] = (RoofLayer){ .img = &roof_c_back,  .anim = &roof_c_back_anim,  .cells = roof_c_back_cells,
                           .n = ROOF_C_BACK_N,  .plane = BG_B, .pal = PAL0 };
    layC[1] = (RoofLayer){ .img = &roof_c_front, .anim = &roof_c_front_anim, .cells = roof_c_front_cells,
                           .n = ROOF_C_FRONT_N, .plane = BG_A, .pal = PAL2 };
    u16 vramC = roofLayerLoad(&layC[0], TILE_USER_INDEX);          // 401 tiles
    vramC = roofLayerLoad(&layC[1], vramC);                        // + 65 = 482
    // Adelante: sus dos bloques seguidos (2 x 248). Atras: un bloque en la zona normal (482 + 496 + 120 =
    // 1098 < 1152) y el otro en el hueco de la ventana (0xD000): la zona normal ya no da para el cuarto.
    roofLayerBlocks(&layC[1], vramC, (u16)(vramC + ROOF_C_FRONT_N));
    vramC = (u16)(vramC + 2 * ROOF_C_FRONT_N);
    roofLayerBlocks(&layC[0], vramC, ROOF_VRAM_GAP);
    roofAnimT = 0; roofAnimF = 0;
    roofBuildPal(roof_c_back.palette->data, playerSheetPalette(),   // (08/11) o la del Arcade
                 roof_c_front.palette->data, NULL);
    PAL_setColors(0, roofPal, 64, DMA);

    for (u16 i = 0; i < C_ARRIVALS; i++) roofSpr[i] = NULL;
    SPR_update();

    RoofLayer *lsC[2] = { &layC[0], &layC[1] };
    if (!roofLayersWipe(lsC, 2)) return FALSE;

    // La escena dura lo que tarde la ultima en cruzar el vano, mas un respiro.
    u16 total = 0;
    for (u16 i = 0; i < C_ARRIVALS; i++) {
        u16 end = (u16)arriveStart[i] + T_C_FALL + arriveWalkT[i]
                + (arriveDown[i] ? (arriveDownT[i] + T_C_GETUP) : 0);
        if (end > total) total = end;
    }
    total += T_C_HOLD;

    for (u16 f = 0; f < total; f++) {
        for (u16 i = 0; i < C_ARRIVALS; i++) {
            s16 e = (s16)f - arriveStart[i];
            if (e < 0) continue;

            // Limites de los tramos de ESTA llegada (los dos del medio solo
            // existen para la que queda tirada).
            const s16 endFall  = T_C_FALL;
            const s16 endDown  = endFall + (arriveDown[i] ? arriveDownT[i] : 0);
            const s16 endGetUp = endDown + (arriveDown[i] ? T_C_GETUP : 0);
            const s16 endWalk  = endGetUp + arriveWalkT[i];
            const s16 lx = (s16)(C_LAND_X + landDX[i]);    // punto de caida de ESTA llegada
            const s16 ly = (s16)(C_LAND_Y + landDY[i]);

            if (e >= endWalk) {                       // ya cruzo el vano
                if (roofSpr[i]) {
                    SPR_releaseSprite(roofSpr[i]);
                    roofSpr[i] = NULL;
                }
                continue;
            }
            if (!roofSpr[i]) {
                roofSpr[i] = SPR_addSprite(playerSheetDef((u8)arriveChar[i]), 0, 0,
                                 TILE_ATTR(PAL1, FALSE, FALSE, C_WALK_FLIP));
                if (!roofSpr[i]) continue;
                // Control MANUAL de frame durante toda la llegada (caida
                // congelada en el frame de aterrizaje, tirada/levantada de
                // Mike, caminata a mano): sin esto, el motor de sprites
                // arrancaria a reproducir la fila que se le asigne con su
                // propio `time` en vez de quedarse en el frame que pedimos.
                SPR_setAutoAnimation(roofSpr[i], FALSE);
            }

            if (e < endFall) {
                // --- Entra en diagonal desde el humo con el ULTIMO frame del
                //     salto, CONGELADO durante toda la caida (recien se pasa
                //     a caminar en el frame exacto en que toca el piso, mas
                //     abajo). En X va parejo y en Y acelera un poco: es el
                //     final de un salto, no una caida vertical. ---
                s16 fx = lerpS(C_FALL_FROM_X, lx, e, T_C_FALL);
                s16 fy = (s16)((lerpS(C_FALL_FROM_Y, ly, e, T_C_FALL)
                              + accelS(C_FALL_FROM_Y, ly, e, T_C_FALL)) / 2);
                roofSetAF(roofSpr[i], ANIM_JUMP, C_JUMP_LAND_FRAME);
                roofPlaceFeet(roofSpr[i], fx, fy, arriveDown[i] != 0);
            } else if (e < endDown) {
                // --- Mike: cayo encima de Leo y queda SENTADO en el piso (29/11: frame 0 de ANIM_GET_UP_2,
                //     fijo todo el tiempo que esta caido; antes la pose de tirado de HIT_BEHIND_2) ---
                roofSetAF(roofSpr[i], ANIM_GET_UP_2, C_SIT_FRAME);
                roofPlaceFeet(roofSpr[i], lx, ly, arriveDown[i] != 0);
            } else if (e < endGetUp) {
                // --- ...y se para: agachado para incorporarse (frame 2 de ANIM_GET_UP_2) y de ahi camina ---
                roofSetAF(roofSpr[i], ANIM_GET_UP_2, C_STAND_FRAME);
                roofPlaceFeet(roofSpr[i], lx, ly, arriveDown[i] != 0);
            } else {
                // --- "Toca el piso": recien ACA arranca a caminar ---
                // Recta pura del punto de caida al umbral (antes tenian un
                // desvio en Y por "carril" para no pisarse entre si al
                // cruzarse; se saco: se veia como un
                // zigzageo, y ya alcanza con que arriveStart/arriveDown las
                // separe en el tiempo para que no se superpongan).
                s16 lt = e - endGetUp;
                s16 fx = lerpS(lx, C_DOOR_X, lt, arriveWalkT[i]);
                s16 fy = lerpS(ly, C_DOOR_Y, lt, arriveWalkT[i]);
                u16 fr = (u16)((lt / C_WALK_ANIM_PERIOD) % C_WALK_FRAMES);
                roofSetAF(roofSpr[i], C_WALK_ANIM, fr);
                roofPlaceFeet(roofSpr[i], fx, fy, arriveDown[i] != 0);
            }
        }

        roofAnimStepC(&layC[0], &layC[1]);

        if (roofTick()) return FALSE;
    }
    return TRUE;
}

// (10/11) Las escenas A y C reservaban aca el buffer de RAM de los cuadros (roofBuf) y si no habia memoria
// se salteaban. (20/12) Ya no reservan nada: ver roofLayerFill.
static bool roofSceneA(void) {
    return roofSceneABody();
}

static bool roofSceneC(void) {
    return roofSceneCBody();
}

// ===========================================================================
// PUNTO DE ENTRADA DE LA ESCENA
// ===========================================================================
SceneId showFireCinematic(void) {
    clearScene();

    // Escenas A y B a 256 px (su arte esta hecho a ese ancho); la C pasa a
    // 320 durante el negro de la segunda transicion.
    VDP_setScreenWidth256();
    VDP_setPlaneSize(ROOF_PLANE_W, ROOF_PLANE_H, TRUE);
    VDP_setWindowAddress(0xE000);   // la ventana no se usa: libera 0xD000-0xDFFF para tiles (ROOF_VRAM_GAP)
    // El SPR_initEx real de cada escena lo hace roofSceneA/B/C() al entrar
    // (presupuesto ajustado por escena, ver ROOF_SPR_TILES_A/B/C).
    VDP_setBackgroundColor(0);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);

    splinterSpr = baloonSpr = NULL;
    passTinySpr = passFarSpr = passNearSpr = NULL;
    for (u16 i = 0; i < 4; i++) { climbSpr[i] = NULL; climbFarSpr[i] = NULL; }
    for (u16 i = 0; i < C_ARRIVALS; i++) roofSpr[i] = NULL;

    if (roofSceneA() && roofCutToBlack() && roofSceneB() && roofCutToBlack()) {
        // El cambio de ancho pasa desapercibido: la pantalla esta en negro y
        // todavia no se dibujo nada del fondo de la escena C.
        VDP_setScreenWidth320();
        roofSceneC();
    }

    // ---- Salida ----
    // Se espera a que SUELTEN START para que el mismo pulso no saltee tambien
    // el titulo del nivel.
    while (roofSkipPressed()) SYS_doVBlankProcess();

    PAL_fadeOutAll(T_FADE_OUT * 2, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();
    roofWait(T_BLACK_HOLD);

    VDP_setScreenWidth320();
    SPR_reset();
    SPR_update();
    SYS_doVBlankProcess();

    splinterSpr = baloonSpr = NULL;
    passTinySpr = passFarSpr = passNearSpr = NULL;
    for (u16 i = 0; i < 4; i++) { climbSpr[i] = NULL; climbFarSpr[i] = NULL; }
    for (u16 i = 0; i < C_ARRIVALS; i++) roofSpr[i] = NULL;

    // Se vuelve al presupuesto de sprites del juego y al estado que espera el
    // titulo del nivel (plano circular 64x32, como lo deja la seleccion de
    // personaje).
    SPR_initEx(752);
    VDP_setWindowAddress(0xD000);   // como lo deja VDP_setPlaneSize(64x32)
    // (18/09) keepAudio: el tema de la intro arranca a mitad de la cinematica
    // y tiene que seguir sonando durante el titulo del nivel, igual que en el
    // arcade. Lo corta showScene11Title al salir, justo antes de que el nivel
    // ponga music_level1.
    clearSceneEx(TRUE);
    return SCENE_1_1_TITLE;
}

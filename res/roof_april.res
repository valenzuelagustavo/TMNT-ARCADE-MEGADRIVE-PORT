// =============================================================================
// roof_april.res - Cinematica del rescate de April (SCENE_CINEMATIC_FIRE)
// =============================================================================
// Va DESPUES de la seleccion de personaje y ANTES del titulo del nivel 1.
// Reconstruida a partir del analisis frame a frame del clip original
// (323 frames @ 30 fps).
// Todos los PNG los genera tools/gen_roof_assets.py dentro de
// images/roof_april_scene/genesis/ a partir del arte suelto de
// images/roof_april_scene/Assets/.
//
// TRES ESCENAS con corte duro + wipe diagonal entre ellas:
//   A  calle y fachada del edificio en llamas (fondo 256x224, modo H32)
//   B  tunel de techos, pasada de las 4 tortugas (fondo 256x224, modo H32)
//   C  azotea de April vista de cerca         (fondo 320x224, modo H40)
//
// PALETAS (el generador fuerza paletas COMPARTIDAS para no gastar lineas):
//   (10/11) Escenas A y C en DOS PLANOS: fondo de atras en BG_B y de adelante en BG_A
//   (cada capa con su paleta de 15 colores, ver tools/gen_roof_layers.py).
//   Escena A: roof_a_back -> PAL0 (BG_B) | roof_a_front -> PAL2 (BG_A) |
//             roof_climb + roof_climb_far + roof_splinter + roof_baloon -> PAL1
//             (todos comparten la paleta de 15 colores del arcade)
//   Escena B: roof_bg_b -> PAL0 | roof_tiny + roof_far + roof_near -> PAL1
//   Escena C: roof_c_back -> PAL0 (BG_B) | roof_c_front -> PAL2 (BG_A) |
//             leo_player -> PAL1 (ver abajo: la escena C usa las hojas del
//             juego de chars.res)
//
// COMPRESION: los fondos van NONE porque el wipe de entrada los dibuja POR
// PARTES desde ROM (VDP_setTileMapEx sobre un sub-rectangulo del tilemap) y
// eso exige el mapa sin comprimir. Los sprites van FAST.
//
// LA ESCENA C NO SALE DE ACA. Usa las hojas del JUEGO (chars.res, 104x104):
// es la escena que empalma con el gameplay, asi que las tortugas tienen que
// verse como en el nivel. De este archivo la escena C solo usa el fondo.
//
// "ZOOM" SIN ESCALADO: la MegaDrive no escala sprites. El acercamiento de la
// escena B esta resuelto como en el arcade, por SUSTITUCION de sprite:
// roof_tiny (48x64) -> roof_far (72x88) -> roof_near (104x120) segun se va
// acercando. Son la MISMA pose redibujada a tres tamanos, y el generador las
// centra por la caja de su contenido, asi que el swap no pega un salto.
// (roof_tiny/far/near quedaron siendo exclusivos de la escena B.)
//
// COMENTARIOS EN ASCII PURO (rescomp lee los .res con Cp1252).
// =============================================================================

// --- Fondos: uno por escena, cada uno con su paleta en PAL0 ---
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
// (23/10, rama mapper) Los fondos y los sprites pasaron a roof_april_far.res
// (FAR): se cargan enteros por SGDK (VDP_loadTileSet / VDP_setTileMapEx con
// DMA inmediato). Aca queda solo el humo, que se lee crudo cuadro por cuadro.
NEAR


// --- Escena A: el grupo trepando la fachada ---
// 2 frames de 56x64 (7x8 tiles) x 4 filas. Frame 0 = apoyado (con sombra),
// frame 1 = en el aire. Filas: 0=Leo 1=Mike 2=Don 3=Raph (mismo orden que
// personajeSeleccionado). time 0 = la animacion la maneja el codigo.
// Los dos ultimos saltos ya son sobre la fachada, mas lejos de camara: mismo
// truco de sustitucion que la escena B, con la celda reducida a 2/3.

// --- Escena B: pasada de las tortugas (tres tamanos) ---
// 1 frame por fila, mismas 4 filas/orden que roof_climb. El arte suelto trae
// dos tamanos; roof_tiny es roof_far reducido a 2/3 por el generador, porque
// con solo dos escalones la tortuga entra enorme en el punto de fuga.

// --- Escena A: Splinter (2 poses de idle) y globos de dialogo ---
// roof_baloon: frame 0 = "FIRE!!", frame 1 = "HANG ON, APRIL".

// --- Escenas A y C: cuadros de la animacion (humo y fuego) de cada capa (10/11) ---
// Streaming de tiles (NO sprite): cada cuadro es una tira de celdas de 8x8 (solo las que cambian entre
// cuadros, ver src/roof_cells.h) apiladas en una imagen de 8 px de ancho, para que el cuadro k sea un
// bloque CONTIGUO en ROM (se indexa por k * n * 32 bytes). Comparten la paleta de su capa (la tira sale
// con la paleta de la capa, tools/gen_roof_layers.py). NONE NONE: el dedup de rescomp rompe el mapeo 1:1.
// A: 3 cuadros por capa. C: 7 cuadros por capa.
TILESET roof_a_back_anim  "images/roof_april_scene/genesis/roof_a_back_anim.png"  NONE NONE
TILESET roof_a_front_anim "images/roof_april_scene/genesis/roof_a_front_anim.png" NONE NONE
TILESET roof_c_back_anim  "images/roof_april_scene/genesis/roof_c_back_anim.png"  NONE NONE
TILESET roof_c_front_anim "images/roof_april_scene/genesis/roof_c_front_anim.png" NONE NONE

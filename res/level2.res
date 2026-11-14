// =============================================================================
// level2.res  Graficos del Nivel 2: pasillo en llamas (2da parte)
// =============================================================================
// bg_test: 440x192px (55x24 tiles), la sala cerrada del pasillo en llamas.
// Compresion NONE (igual que bg_level1): obligatorio para leer el tilemap
// directamente desde ROM (bg_test.tilemap->tilemap[]) y dibujar columna por
// columna. El tileset deduplicado es de ~467 tiles unicos -> entra holgado
// en VRAM.
// =============================================================================

// --- Fondo del nivel 2 (sala cerrada de 440px) ---
// (22/09, rama bg-nivel1-2-paleta-unica) Arte nuevo de un artista: fondo, humo
// y capsula en UNA sola paleta de 15 colores (PAL0). Salen de
// images/lvl_1_scene/nivel1_2_collage_artista.png via
// tools/gen_nivel1_2_artista.py -- si se retoca el collage hay que volver a
// correrlo. El nombre del recurso sigue siendo bg_test para no tocar el codigo.
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

IMAGE bg_test "images/lvl_1_scene/bg_nivel1_2.png" NONE

// --- Humo del techo (tira VERTICAL: 8 frames de 64x64 apilados) ---
// smoke_lvl1.png (64x512) se genera igual que fire_strip.png. Se anima por
// STREAMING de tiles: solo UN frame (64 tiles) vive en VRAM y cada 8 frames
// de juego scenes.c lo pisa con el siguiente via DMA (2KB).
//
// NONE NONE es CRITICO (mismo motivo que fire_tiles): sin comprimir para
// poder indexar los tiles de cada frame directo desde ROM, y sin deduplicar
// para que los 64 tiles de cada frame queden CONTIGUOS y en orden.
// El humo NO lleva PALETTE propia: comparte la paleta de las tortugas (PAL1),
// el PNG esta cuantizado sobre esa misma paleta indexada.
// (22/09) Humo nuevo: tiles UNICOS de cada frame (3 filas de tiles, una por
// frame) + el mapa en src/smoke_lvl1_2.h. Ahora va en PAL0 con el fondo.
TILESET smoke_tiles "sprites/smoke_lvl1_2.png" NONE NONE

// =============================================================================
// Jefe Rocksteady (pasillo en llamas)
// =============================================================================
// Capsula del taladro como SPRITE (672x208 = grilla 7x2 de celdas 96x104 =
// 12x13 tiles). Indice [0] = 7 frames de emergencia (la capsula sube desde el
// piso con la puerta cerrada, mientras tiembla la pantalla); indice [1] = 1
// frame de puerta abierta, congelado por el resto del nivel (Rocksteady sale
// por esa puerta). Las 6 celdas sobrantes de la fila 1 estan 100% transparentes
// y rescomp las recorta.
// time = 0: la animacion se controla MANUAL desde scenes.c (SPR_setAnimAndFrame)
// sincronizada con el temblor de pantalla, y el frame final queda congelado.
// El PNG esta cuantizado con la paleta del fondo: se dibuja con TILE_ATTR(PAL0,
// FALSE, ...) (prioridad baja -> la banda de fuego, prioridad alta, tapa su base
// y la hace "salir del piso").
// (22/09) Capsula nueva: fila 0 = 8 frames del taladro + la capsula cerrada,
// fila 1 = cerrada y abierta. Celdas de 96x120 (12x15 tiles).
SPRITE taladro_capsula "sprites/taladro_capsula_v2.png" 12 15 NONE 0

// April (rehén atada al fondo de la sala). Usa la paleta de las tortugas
// (PAL1): el PNG esta cuantizado sobre esa misma paleta indexada (4bpp).
// 64x64 = DOS frames de 32x64 lado a lado (2 cols de celdas 4x8 tiles).
// time = 12: animacion automatica (~5 fps, balanceo).
// (03/10) april.png pasa a ser la hoja NUEVA con la paleta compartida de los
// jefes (tools/gen_april_sheet.py -> april_gen.png, para el garage). Aca April
// esta desde el principio y PAL3 es del foot soldier blanco hasta Rocksteady,
// asi que se queda con la hoja de antes en PAL1 (april_l12.png).
// (15/10) april_l12.png sale ahora de "APRIL PALETA CHAMAS.png" (tools/
// gen_april_l12.py): la paleta del fuego y los foot soldiers, PAL2 en el 1-2.
// Mismo formato (2 frames de 32x64, pies en la fila 63).
SPRITE april "sprites/april_l12.png" 4 8 FAST 12

// Globo de dialogo del jefe "SAY YOUR PRAYERS!" (96x32 = grilla 12x4 de celdas
// de 8px). Un solo frame (time = 0). Usa la paleta de las tortugas (PAL1),
// igual que attack_bubble del nivel 1: el PNG esta cuantizado sobre esa misma
// paleta indexada (sin PALETTE propia -> no gasta linea de paleta). Aparece
// ~2 tiles sobre Rocksteady apenas emerge de la capsula y desaparece con el
// mismo ciclo del globo "Attack!!" (solido -> parpadeo -> se suelta).
SPRITE say_your_prayers "sprites/say_your_prayers.png" 12 4 FAST 0

// Rocksteady (jefe): 832x1144 = grilla 8x11 de celdas de 104x104 (13x13 tiles).
// 11 anims: [0]Idle [1]Caminar [2]Estampida [3]Patada [4]Recibe golpes/cae
// [5]Saca arma [6]Camina con arma [7]Camina apuntando [8]Patada con arma
// [9]Dispara [10]Recibe golpes con arma. FAST (LZ4W) es el recomendado para
// sprites streameados por frame (frame mas caro ~59 tiles unicos).
// time = 6 (frames por frame de animacion): el motor de sprites NO avanza la
// auto-animacion si el timer del frame es 0 (ver sprite_eng.c), asi que 0
// dejaria a Rocksteady congelado en el frame 0. 6 = ~10 fps, igual que robot_whip.
// Se dibuja en PAL3 (paleta del boss, que se carga al aparecer).
// (03/10) Hoja GENERADA por tools/gen_rocksteady_sheet.py desde el rip nuevo
// ("Arcade - ... - Rocksteady.png"), con la PALETA COMPARTIDA con
// Bebop y April. Los frames quedan en la misma posicion de la celda que en la
// hoja anterior (rocksteady_boss.png, que el generador usa de referencia).
// La paleta nueva SI usa el indice 1 (el negro de los contornos): ya no se
// fuerza PAL3[1] a blanco (el HUD dibuja con PAL1).
// (14/11) rocksteady_boss pasa a res/level2_far.res (FAR): la zona NEAR estaba al limite de 3 MB.

// Bala del disparo de Rocksteady: 48x16 = TRES frames de 16x16 (2x2 tiles),
// en una sola fila -> una animacion de 3 frames.
//   [0] tiro HORIZONTAL   [1] tiro HACIA ARRIBA (diagonal)   [2] IMPACTO
// time 0 -> SIN auto-animacion: el frame lo elige el codigo con SPR_setFrame
// segun para que se disparo la bala, y se cambia al [2] cuando pega. Si tuviera
// time > 0 las tres poses se alternarian solas, que no es lo que queremos.
// Paleta indexada con la del boss (PAL3), sin PALETTE propia.
// (03/10) Sale del rip nuevo de Rocksteady (tools/gen_rocksteady_sheet.py).
SPRITE boss_bullet "sprites/boss_bullet_gen.png" 2 2 FAST 0

// Shredder (cutscene de victoria del nivel 2): 432x240 = grilla 6x3 de celdas
// 72x80 (9x10 tiles). Indices de animacion: [0] Idle (1 frame, apenas sale de la
// capsula) [1] Walk (6 frames) [2] Rapto (3 frames: 0-1 toma a April, que va
// INCLUIDA en el sprite - por eso se libera el sprite propio de April -, y el
// frame 2 es la pose de salto que queda CONGELADA mientras Shredder vuela en
// arco hacia la ventana del extremo derecho). Tiene PALETA PROPIA que se carga
// en PAL3 cuando muere Rocksteady (PAL3[1] se fuerza blanco para el HUD: el PNG
// no usa el indice 1, igual que rocksteady_boss). El arte mira a la derecha
// (flip con SPR_setHFlip al caminar hacia April). FAST para sprites streameados
// por frame; time = 6 (~10 fps, igual que el jefe).
SPRITE shredder_lvl1 "sprites/shredder_lvl1.png" 9 10 FAST 6

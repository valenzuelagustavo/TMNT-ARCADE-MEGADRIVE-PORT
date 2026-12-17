// =============================================================================
// level1.res  Graficos del Nivel 1: "The streets of New York"
// =============================================================================
// bg_level1: 1376x224px (172x28 tiles)  el nivel COMPLETO.
// Es mas ancho que cualquier plano de la MegaDrive (max 128 tiles = 1024px),
// asi que NO se dibuja entero: scenes.c hace STREAMING de columnas sobre un
// plano circular de 64 tiles (ver bgInit/bgUpdate).
//
// Compresion NONE: es obligatorio para poder leer el tilemap directamente
// desde ROM (bg_level1.tilemap->tilemap[]) e ir copiando columna por columna.
// Con BEST/APLIB el mapa queda comprimido y no se puede indexar al vuelo.
// TECHO DE TILES DEL FONDO: 529. NO es holgado -- leer antes de cambiar el PNG.
// showScene11 reparte la VRAM de usuario de forma RELATIVA al tamano del
// tileset del fondo, asi que cada tile que crece el fondo empuja todo lo demas:
//
//   TILE_USER_INDEX 16 + fondo 524 + fuego 64 + barras del HUD 8
//                      + sparks 16 + spark ascensor 15 + sparks_2 40  = 683
//   area de sprites (TILE_FONT_INDEX 1440 - SPR_initEx 752)           = 688
//                                                             margen  = +5
//
// Pasado ese techo, el fuego -- que reescribe sus 64 tiles cada 8 frames por
// DMA -- empieza a pisar el area de sprites y la pantalla se corrompe SIN
// ningun error: no hay assert que avise. Si hace falta un fondo mas grande hay
// que bajar el SPR_initEx(752) de showScene11, y eso se paga en cuantos
// enemigos entran a la vez.
//
// 13/09: bg01_completa.png (487 tiles) -> bg01_final.png (524).
// 19/09: bg01_final.png (524) -> Arcade-...-Stage-1_15-CORES.png (399). Rip con
//        paleta optimizada a 15 colores: ahorra ~125 tiles de VRAM, que pasan
//        directo al motor de sprites (SPR_initEx se calcula solo).
//        OJO con esta imagen: el color 0 de su paleta NO es negro, es un rojo
//        oscuro (94,0,10) que usan los contraescalones y el hueco de la puerta
//        del fondo. En Megadrive el indice 0 de un tile es TRANSPARENTE, asi
//        que esos pixeles no salen del plano: salen del color de fondo (reg 7).
//        Funciona porque showScene11 hace VDP_setBackgroundColor(0) y el fondo
//        vive en PAL0 -> el backdrop ES PAL0[0] = ese mismo rojo. Si alguna vez
//        se mueve el fondo a otra linea de paleta, o se cambia el backdrop,
//        esos pixeles se van a ver del color equivocado.
//        door_lvl_1.png y ascensor_door.png NO tienen paleta propia (comparten
//        PAL0), asi que se reindexaron al vuelo contra estos 15 colores. Es un
//        remapeo por cercania: conviene re-exportarlos desde Aseprite con la
//        paleta nueva cuando haya tiempo.
// =============================================================================

// --- Fondo principal (nivel completo) ---
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

// (09/12) Fondo NUEVO de Gustavo (paredes verde claro, piso verde con dithering de 2 colores):
//        Stage-1_NUEVO_15-CORES.png = 378 tiles (antes 397; el techo de arriba tiene mas aire).
//        Sale de "STAGE 1 NEW.png" con tools/gen_stage1_bg.py: se recortan las 15 filas de
//        arriba (tira de paleta), el indice 0 queda en (94,0,10) (el magenta transparente del
//        original saldria como backdrop magenta) y door_lvl_1 / ascensor_door se reindexaron
//        contra la paleta nueva (comparten PAL0). El PNG viejo sigue en el repo por si hay que volver.
IMAGE bg_level1 "images/lvl_1_scene/Stage-1_NUEVO_15-CORES.png" NONE

// --- Fuego de primer plano (tira VERTICAL: 8 frames de 64x64 apilados) ---
// fire_strip.png (64x512) se genera a partir de fire_512x224.png tomando la
// banda inferior (y=160..224) de cada uno de los 8 frames de 64px.
// Se anima por STREAMING de tiles: solo UN frame (64 tiles) vive en VRAM y
// cada 8 frames de juego scenes.c lo pisa con el siguiente via DMA (2KB).
//
// NONE NONE es CRITICO (mismo motivo que la fuente de abajo): sin comprimir
// para poder indexar los tiles de cada frame directo desde ROM, y sin
// deduplicar para que los 64 tiles de cada frame queden CONTIGUOS y en orden.
// El fuego NO lleva PALETTE propia: comparte la paleta del foot_soldier
// (PAL2), los PNGs estan cuantizados sobre la misma paleta indexada.
// (24/09) El strip lo genera ahora tools/gen_fire_strip.py a partir del sheet
// nuevo ("CHAMAS 7 CORES.png", 8 frames de banda ancha): elige la
// ventana de 64 px que menos costura deja al repetirse y la pega abajo de la
// celda. Los 7 colores del fuego son un subconjunto de la paleta de enemigos.
TILESET fire_tiles "sprites/fire_strip_new.png" NONE NONE

// --- HUD: marcos de vidas / puntos / barra de vida (72x32 cada uno) ---
// (09/10) Arte de la seleccion de personaje (tools/gen_hud_select.py desde
// "select player_15 CORES.png"): contorno blanco con sombra verde y cartel
// "nUP" en los colores de la tortuga, sin la cabecita ni el nombre.
// Spritesheet de 4 animaciones de 1 frame (celda 72x32), UNA por tortuga en
// ORDEN DE PERSONAJE: fila 0=Leo 1=Mike 2=Don 3=Raph. time 0 -> sin auto-animacion: scenes.c elige la fila con
// SPR_setAnim(sprite, personajeSeleccionado). Se dibujan como SPRITES de alto
// nivel en la franja superior de 32px (siempre por encima de los planos, sin
// gastar VRAM de tiles de fondo). Comparten la paleta de las tortugas (PAL1):
// NO llevan PALETTE propia.
// (08/12) HUD NUEVO del artista (tools/gen_hud_new.py, desde "new hud.png"): marcos de 80 px (10 tiles).
//   hud_1p: 10x4 tiles, 4 anims (una por tortuga); hud_2p: 10x6 tiles, 8 anims (0..3 = marco con la tortuga,
//   4..7 = marco VACIO con cabecita y "PRESS START" de esa tortuga: la invitacion del P2;
//   (09/12) la imagen es de 2 cuadros por fila: el 2do = el mismo marco con el "PRESS START" en BLANCO (brillo); lo alterna
//   a mano scenes.c hudInviteTick, time 0); hud_top: 11x3 tiles,
//   4 anims (el cartel "TOP" en el color de la tortuga que va ganando).
SPRITE hud_1p  "images/hud/hud_1p.png"  10 4 FAST 0
SPRITE hud_2p  "images/hud/hud_2p.png"  10 6 FAST 0
SPRITE hud_top "images/hud/hud_top.png" 11 3 FAST 0
// (30/11) Mudados a level1_far.res (zona FAR): hud4_outline, hud4_label, push_start, turtle_portrait, attack_bubble, light_out_bubble, robot_resist_bubble, hurry_sheet, door_lvl_1, floor_fire, ascensor_door, robot_whip, whip_waves, final_turtles.



// --- Barra de vida (11 frames de 32x16 apilados en vertical) ---
// (17/09) Paso de 32x8 a 32x16 -- el DOBLE de alto -- para parecerse a la del
// arcade, que ocupa casi todo el interior del marco. La genera
// tools/gen_hud_bar.py, no se dibuja a mano.
// (09/10) hp_bar.png (32x704): una barra por tortuga con sus colores
// (tools/gen_hud_select.py), 11 frames cada una: tortuga t, frame f =
// frame (t*11 + f). frame 0 = 10 barras (vida llena), frame 10 = 0.
// Cada frame son 4x2 = 8 tiles; se anima por STREAMING igual que el fuego:
// UN frame (8 tiles) vive en VRAM por jugador y, al recibir un golpe, scenes.c
// lo pisa con el frame siguiente via DMA. NONE NONE es CRITICO: sin comprimir
// para indexar los tiles de cada frame directo desde ROM (hp_bar.tiles) y sin
// deduplicar para que los 8 tiles de cada frame queden CONTIGUOS y en orden
// (frame N -> tiles [N*8 .. N*8+7]). Comparte la paleta de las tortugas
// (PAL1): NO lleva PALETTE propia (los indices del PNG coinciden con esa paleta).
TILESET hp_bar "sprites/hp_bar.png" NONE NONE

// --- Vidas, continues y TOP: digitos del HUD nuevo (08/12, tools/gen_hud_new.py) ---
// hud_lives (8x160): 10 digitos verdes de 8x16 (1x2 tiles); las vidas son DOS (decenas y unidades), streaming
//   igual que la barra. Digito N -> tiles [N*2 .. N*2+1].
// hud_cont (8x320): el numerito chico de arriba a la derecha de cada marco (los continues que quedan), 4 tortugas
//   x 10 digitos de 8x8 (1 tile). Digito d de la tortuga t -> tile (t*10 + d).
// (el puntaje TOP va con la fuente del HUD, hud_font, como texto: sin tiles propios)
// NONE NONE como la barra (tiles contiguos, sin deduplicar). Comparten PAL1: sin PALETTE propia.
TILESET hud_lives       "images/hud/hud_lives.png"       NONE NONE
TILESET hud_cont        "images/hud/hud_cont.png"        NONE NONE

// --- Fuente arcade para el titulo del nivel (solo ASCII en este bloque) ---
// 95 tiles de 8x8 en orden ASCII (32..126) -> compatible con VDP_loadFont.
// TILESET (tiles) + PALETTE (blanco/azul) exportados del mismo PNG.
//
// OJO: el segundo NONE es CRITICO. Es el parametro "opt" de rescomp: por
// defecto (ALL) deduplica tiles repetidos, y una fuente tiene muchos (los
// vacios y las minusculas que duplican A-Z). Si se deduplica, los indices
// se corren y VDP_drawText dibuja letras equivocadas (el mapeo char->tile
// es 1:1 con el orden ASCII).
// Sintaxis: TILESET name file [compression [opt]] -> NONE NONE = sin
// comprimir y sin optimizar: cada tile conserva su posicion ASCII.
TILESET title_font     "images/font/font_tmnt_arcade.png" NONE NONE
PALETTE title_font_pal "images/font/font_tmnt_arcade.png"

// --- Fuente arcade del HUD (vidas/puntaje), MISMA regla que title_font ---
// 95 tiles de 8x8 en orden ASCII (32..126), compatible con VDP_loadFont.
// NONE NONE es CRITICO por el mismo motivo (sin dedup -> mapeo char->tile 1:1).
// NO lleva PALETTE propia: el PNG esta indexado sobre la MISMA paleta de las
// tortugas (los indices 11/13 del PNG = lavanda/gris claro de PAL1), asi que
// el HUD se dibuja con VDP_setTextPalette(PAL1) sin gastar una linea de
// paleta (PAL0-3 ya estan ocupadas en ambos niveles). Mismo truco que
// attack_bubble/hp_bar/hud.
TILESET hud_font "images/font/font_tmnt_arcade_2.png" NONE NONE





// --- Bola de hierro (obstaculo que cae rebotando por las escaleras) ---
// 64x32px = spritesheet de 2 frames de 32x32 (4x4 tiles) -> giro de la esfera.
// time 6 -> alterna los 2 frames cada 6 ticks (~10fps). NO lleva PALETTE propia:
// el PNG esta indexado sobre la paleta de los foot soldiers (PAL2; 06/12, antes
// la de las tortugas PAL1), asi que se dibuja con TILE_ATTR(PAL2,...) sin gastar
// una linea de paleta. Solo 2 frames x 16 tiles = 32 tiles en ROM.
// (27/11) iron_ball -> res/level1_far.res (FAR): lo NEAR paso de 3 MB (check_mapper)

// --- Sparks: efecto de fuego detras de las puertas rompibles ---
// 32x32px = 4x4 tiles, UN solo frame. Se ubica detras de cada puerta
// (door_lvl_1) y usa la paleta de los foot soldiers (PAL2).
//
// La animacion YA NO es por rotacion de paleta (indices 5-8 de PAL2): esos
// mismos indices los usa fire_tiles (el fuego de primer plano, SIEMPRE
// visible) para su propio dibujo, asi que rotar PAL2 tambien le temblaba el
// color al fuego de fondo -- se notaba en pantalla, y no hay una 5ta linea
// de paleta libre en el nivel para aislarlas (las 4 ya estan repartidas).
// Fix: sparksStreamInit/Update en scenes.c streamean tiles REALES (mismo
// truco que fire_tiles/smoke_tiles), tomados de sparks_strip.png (4 frames
// apilados, generados por tools/gen_sparks_frames.py rotando los PIXELES
// en vez de la paleta -- resultado visual identico, cero escrituras a CRAM).
// Este recurso (sparks, un solo frame) se sigue usando SOLO como molde de
// tamano para SPR_addSpriteEx (2x2... 4x4 tiles); sus propios tiles nunca
// se suben a VRAM (auto-upload apagado).
// (24/09) La tira de frames ES el recurso SPRITE (1 animacion x N frames, sin
// compresion, time 0 = el codigo maneja el frame). Antes era un SPRITE de un
// frame usado como "molde" + un TILESET aparte con los frames reordenados a
// mano por columna: eso solo coincide con lo que arma rescomp cuando el frame
// entra en UN sprite de hardware (4x4 tiles, las puertas). spark_ascensor
// (5x3) y sparks_2 (8x5) rescomp las parte en varios sprites de hardware y
// descarta los tiles vacios (13 y 35 tiles, no 15 y 40) -> se veian rotas.
// Ahora el codigo streamea animations[0]->frames[f]->tileset, en el orden y
// con la cantidad exacta que decidio rescomp. Tiras: tools/gen_sparks_anim.py.
// (26/09) Arte NUEVO (chamas-sheet.png, tools/gen_chamas.py): el
// hueco ENTERO de la puerta rota -- marco, interior negro, llamas y piso --,
// 7 frames de 40x80 (el arte son 33x79, exacto el hueco del fondo). El negro
// del interior es opaco, asi que los 50 tiles estan llenos en todos los
// frames y el streaming al bloque compartido sigue valiendo.
SPRITE sparks "sprites/door_fire_gen.png" 5 10 NONE 0


// --- Spark ascensor: fuego en los huecos de ascensores ---
// 40x24px (5x3 tiles), UN solo frame. Misma paleta que sparks (PAL2).
// Se ubica detras de cada ascensor_door y queda fijo en el mundo. Streameado
// igual que sparks (ver comentario arriba) -- molde de tamano nada mas.
// (24/09) 3 frames (el arte nuevo de spark_ascensor_strip.png), no 4.
SPRITE spark_ascensor "sprites/spark_ascensor_anim.png" 5 3 NONE 0

// --- Sparks 2: efecto decorativo fijo en X=330 ---
// 64x36px... en rigor 64x40 (8x5 tiles), UN solo frame. Misma paleta que
// sparks (PAL2). Streameado igual que sparks (ver comentario arriba).
// (26/09) REEMPLAZADO por floor_fire (abajo): ya no se compila.





// --- Cutscene final (Shredder rapta a April) -- imagen combinada en 2 planos ---
// Dos imagenes de 320x224, cada una con SU paleta de 16 colores: BG_B_final es
// el fondo (plano BG_B, PAL0) y BG_A_final va ENCIMA (plano BG_A, PAL1) con el
// indice 0 transparente, de modo que juntas forman una imagen de ~32 colores.
// BEST = maxima compresion (son de un solo uso). La cutscene libera la VRAM de
// sprites (SPR_end) mientras las muestra: entre las dos suman ~1000 tiles.
// (16/10) ARTE NUEVO: background.png (fondo, PAL0) y april_final_gen.png
// (Shredder con April, PAL1; tools/gen_final_12.py le recorta 15 filas vacias
// de arriba a april.png). Mas las tortugas como SPRITES en PAL2 (una paleta
// mas): final_turtles, 4 frames de 64x64 = 0 Leo, 1 Mike, 2 Don, 3 Raph. Se
// muestran las de los jugadores (showEnding, scenes.c).
// Antes: BG_B_final_lvl1.png + BG_A_final_lvl1.png (las tortugas dibujadas).
// NONE (no BEST): con BEST VDP_drawImageEx pide al heap un buffer de ~22 KB
// para descomprimir y, con el motor de sprites armado, no hay lugar: el fondo
// no se dibujaba (mismo caso que char_select_bg, ver char-select-arcade).
// (17/12) bg_b_final: movido a level1_far.res (NEAR -> FAR, mas lugar en los 3 MB)
// (17/12) bg_a_final: movido a level1_far.res (NEAR -> FAR, mas lugar en los 3 MB)

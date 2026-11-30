// =============================================================================
// level1_far.res - sprites de level1 que van en la parte FAR de la ROM (27/11)
// =============================================================================
// La zona NEAR (los primeros 3 MB, lo que el codigo lee directo de la ROM) paso de 3 MB por
// 15,4 KB (check_mapper). Estos sprites solo los carga el motor de sprites (SPR_addSprite, FAST),
// no hace falta que esten en NEAR (igual que level5_1_far.res / level7_1_far.res) y ninguno se usa
// por su paleta (.palette) ni por tilesets sueltos: salen de res/level1.res sin tocar el arte.
// =============================================================================
// La bola de hierro del ascensor/escalera del 1-1 (scenes.c): 64x32px = 2 frames de 32x32 (4x4 tiles)
// -> giro de la esfera; time 6 = alterna los 2 frames cada 6 ticks. NO lleva paleta propia: el PNG esta
// indexado sobre la paleta de las tortugas (PAL1), se dibuja con TILE_ATTR(PAL1,...).
SPRITE iron_ball "sprites/iron_ball.png" 4 4 FAST 6
// (30/11) Desde res/level1.res: solo los carga SPR_addSprite (FAST); ninguno sube sus tiles a mano.
// (16/09) Marcos 3UP/4UP para el modo de 4 jugadores. Generados a partir de
// hud_2p.png repintando SOLO la caja del digito (x 8..15, y 0..13 de cada
// fila) con el fondo local del marco (filas 9-10 = borde claro, fila 11 =
// sombra) y dibujando el glifo nuevo con el color de la tortuga + sombra.
// Misma paleta y mismas 4 filas de color -> NO llevan PALETTE propia.
// (16/10) SACADOS (sin uso: el HUD de 3-4 jugadores es el compartido):
// SPRITE hud_3p "images/hud/hud_3p.png" 9 4 NONE 0
// SPRITE hud_4p "images/hud/hud_4p.png" 9 4 NONE 0
// (06/10) HUD de 3-4 jugadores: el contorno compartido y los carteles
// "1UP".."4UP" (tools/gen_hud4_shared.py). El contorno va optimizado por
// TILES (28 en vez de 35): los cuatro marcos usan esos mismos tiles.
SPRITE hud4_outline "images/hud/hud4_outline.png" 9 4 FAST 0 NONE TILE MAX
SPRITE hud4_label   "images/hud/hud4_label.png"   3 2 FAST 0
// (09/10) "PRESS START" (14/10; antes "PUSH START") del marco vacio del P2
// (en 1 jugador), con las letras
// del "INSERT COIN(S)" del HUD del arcade (tools/gen_push_start.py). Una
// animacion de 2 frames de 72x16: letras verdes / blancas, que se alternan
// solas cada 32 frames (~0,5 s). Paleta de las tortugas (PAL1).
SPRITE push_start   "images/hud/push_start.png"   9 2 FAST 32
// --- Retrato de la tortuga elegida (32x32, 4 filas en ORDEN DE PERSONAJE) ---
// frames_hud.png (32x128): fila 0=Leo 1=Mike 2=Don 3=Raph. time 0 -> sin
// auto-animacion: scenes.c elige la fila con SPR_setAnim(sprite, personaje).
// Vive en el espacio del borde que queda libre al correr los marcos del HUD
// hacia adentro. Comparte la paleta de las tortugas (PAL1): el PNG es 4bpp
// indexado sobre esa misma paleta -> NO lleva PALETTE propia.
SPRITE turtle_portrait "images/hud/frames_hud.png" 4 4 FAST 0
// --- Globo de dialogo "Attack!!" (intro del nivel) --
// 64x32px = 8x4 tiles, UN solo frame (time 0 -> sin animacion automatica).
// NO lleva PALETTE propia: el PNG esta indexado sobre la MISMA paleta de las
// tortugas (indices 0/7/8/9/11 coinciden con negro/dorado/verde/cyan/lavanda
// de esa paleta), asi que se dibuja con TILE_ATTR(PAL1,...) sin gastar una
// linea de paleta. Las 4 del nivel ya estan ocupadas: PAL0 fondo, PAL1
// tortugas, PAL2 enemigos+fuego, PAL3 flash/HUD. Mismo truco que hp_bar/hud.
SPRITE attack_bubble "sprites/attack_bubble.png" 8 4 FAST 0
// --- Globo "Duuuh, who put the light out" (caida por la alcantarilla, 2-1) ---
// 96x32px = 12x4 tiles, UN solo frame. Lo usa el 2-1 cuando una tortuga se cae
// por una boca de tormenta destapada; vive en level1.res y no en level2.res
// porque el 2-1 ya incluye level1.h (de ahi saca hud_font) y level2.res son los
// recursos de la escena 1-2 (el departamento de April), que es otra cosa.
// Igual que attack_bubble, NO lleva PALETTE propia: verificado indice por
// indice, los 0/7/8/9/11 del PNG son los mismos colores de Megadrive (9 bits)
// que la paleta de las tortugas, asi que se dibuja con TILE_ATTR(PAL1,...).
SPRITE light_out_bubble "sprites/light_out_baloon.png" 12 4 FAST 0
// --- Globo "Do not resist us" (11/10): el robot del latigo al enganchar ---
// 64x32 = 8x4 tiles. Sale de la hoja con todos los globos del arcade
// (res/images/globos/globos_arcade.png) via tools/gen_globos.py, con el mismo
// remapeo a PAL1 que los demas (relleno 11, borde 9, texto 8, sombra 7).
SPRITE robot_resist_bubble "sprites/do_not_resist_baloon.png" 8 4 FAST 0
// --- "HURRY UP!" (aviso de desplazamiento de camara) ---
// 160x32px = spritesheet de 5 frames de 32x32 (4x4 tiles). time 6 -> anima
// ciclicamente los 5 frames. Comparte la paleta de las tortugas (PAL1).
SPRITE hurry_sheet "sprites/hurry_sheet.png" 4 4 FAST 6
// --- Puerta rompible (spawn point del nivel) ---
// 40x80px = 5x10 tiles, UN solo frame (time 0). Se dibuja sobre cada hueco de
// puerta abierta del nivel. NO lleva PALETTE propia: el PNG comparte la paleta
// del FONDO (PAL0) -- los indices coinciden con los slots del fondo -- asi que se
// dibuja con TILE_ATTR(PAL0,...). Al acercarse el jugador se remueve y el foot
// soldier la reemplaza rompiendola (ENEMY_ANIM_BREAK_DOOR).
SPRITE door_lvl_1 "sprites/door_lvl_1.png" 5 10 FAST 0
// --- Fuego del piso (26/09): decorativo, en DOS puntos del suelo ---
// Arte nuevo de chamas-sheet.png (tools/gen_chamas.py): 9 frames de 56x32
// (7x4 tiles), PAL2. La llama cambia de forma en cada frame, asi que NO se
// streamea como los sparks: es un sprite comun con auto-animacion, y cada
// instancia se crea solo cuando esta cerca de camara (ver showScene11).
SPRITE floor_fire "sprites/floor_fire_gen.png" 7 4 FAST 5
// --- Puertas de ascensor (spawn animado) ---
// 192x80px = spritesheet de 4 frames de 48x80 (6x10 tiles) -> animacion de
// apertura. Se ubican DOS instancias, una en cada hueco de ascensor. NO lleva
// PALETTE propia: comparte la paleta del FONDO (PAL0), igual que door_lvl_1.
// time 8 -> los 4 frames en 32 ticks (calza con ELEV_DOOR_ANIM_TIME de scenes.c).
SPRITE ascensor_door "sprites/ascensor_door.png" 6 10 FAST 8
// --- Robot del latigo (mini-jefe del final) ---
// 2024x1040 = grilla de frames de 184x80 (23x10 tiles), 13 animaciones (0..12).
// Frame ANCHO porque el latigo se estira DENTRO del sprite (el cuerpo va a la
// izquierda). Comparte la paleta de los foot soldiers (PAL2), NO lleva PALETTE
// propia. FAST = compresion rapida (sprite grande, no se streamea).
// time 6 -> anim mas rapida que el 8 original (aparicion, giro, caminata,
// windup del latigo, laser, etc.). El throw/recogida y la electro NO dependen
// de esto (van a mano con ROBOT_THROW_TICKS / frame congelado).
SPRITE robot_whip "sprites/robot_whip.png" 23 10 FAST 6
// --- Laser del robot (sub-sprite) ---
// whip_waves 288x80: solo se usa su animacion de LASER (el latigo ya esta
// integrado en el sprite del robot). Frame 96x16 (12x2 tiles). Comparte PAL2.
SPRITE whip_waves "sprites/whip_waves.png" 12 2 FAST 8
SPRITE final_turtles "images/lvl_1_scene/final_turtles_gen.png" 8 8 FAST 0

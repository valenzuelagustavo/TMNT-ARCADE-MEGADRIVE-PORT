// =============================================================================
// enemies.res  Sprites de enemigos
// =============================================================================
// Foot Soldier (morado): sheet de 832x1440 = grilla 13x18 de frames de 64x80px
// (8x10 tiles). El arte mira a la DERECHA (enemy.c aplica HFlip cuando dir == -1).
// Animaciones (filas, en orden de Aseprite):
//
//   [0]  idle quieto (1f)
//   [1]  walk (5f)
//   [2]  kick patada con salto (4f)
//   [3]  uppercut (2f)
//   [4]  walk up (4f)
//   [5]  explode muerte (6f)
//   [6]  punch front directo (2f)
//   [7]  break door (4f)
//   [8]  hit 1 (1f)
//   [9]  hit 2 (1f)
//   [10] hit 3 (1f)
//   [11] giro (2f: arranca mirando a la derecha, termina mirando a la izquierda)
//   [12] guard espera (3f: el frame 2 se mantiene mas tiempo; f1/f3 = entrada/salida)
//   [13] stance, otra postura de espera (3f)
//   [14] grab agarre por la espalda (ATENCION: si esta fila queda 100%
//        transparente, rescomp la elimina y todos los indices siguientes
//        se corren UNO: 14 pasa a ser la voltereta y 15 queda fuera de rango.
//        Hoy tiene un punto placeholder de 4px hasta dibujar la pose).
//   [15] voltereta (7f, avanza mas en X que el walk)
//   [16] TIRAR DINAMITA (13f, 18/09). Se asoma por la escalera (f0-f2), se
//        planta (f3-f8), tira el cartucho arriba y adelante (f9-f10) y se
//        recompone (f11-f12). El TNT se spawnea en el frame 10.
//   [17] salir por la ALCANTARILLA (6f, 18/09): levanta la tapa y sale.
//        Declarada pero TODAVIA SIN USAR (falta la tapa voladora).
//
// IMPORTANTE: el ultimo parametro es el TIEMPO DE FRAME en 1/60s. Si se omite,
// rescomp usa 0 = SIN animacion automatica (el sprite queda clavado en el
// primer frame). Con 8: kick = 4x8 = 32 y punch = 2x8 = 16  deben coincidir
// con ENEMY_KICK_TIME / ENEMY_PUNCH_TIME de enemy.h.
// =============================================================================

// (19/09) SE DECLARA EL SHEET ORIGINAL, DIRECTO. Antes habia un PNG
// intermedio (foot_soldier_purple_gen.png) que generaba tools/gen_foot_purple.py
// y era lo que compilaba; el sheet original no se tocaba. Salio mal: arreglo
// un frame del walk, recompilo y seguia saliendo roto, porque el intermedio
// habia quedado viejo. Se elimino el paso: ahora lo que el edita es lo que
// compila.
//
// !! NO DEJAR LA FILA 14 (el agarre por la espalda) 100% TRANSPARENTE !!
// rescomp BORRA las filas vacias, y si esa se va, las de abajo se corren una:
// ENEMY_ANIM_VOLTERETA (15) terminaria reproduciendo la dinamita. Como todavia
// no esta dibujada, el sheet lleva un punto de 2x2 px (indice 9) en x 20..21,
// y 59..60 del frame 0 de esa fila. No se ve nunca: esa animacion no se
// reproduce. El dia que se dibuje el agarre, el arte lo tapa y listo.
// Para chequearlo: en out/symbol.txt tienen que estar foot_soldier_animation0
// hasta foot_soldier_animation17, SIN huecos.
// (24/09) SHEET NUEVO: foot_soldier_purple_13x13.png. Misma grilla (832x1440,
// 13x18 frames de 64x80) pero repintado sobre la PALETA UNICA de enemigos, la
// que tambien usan el naranja y el fuego. tools/gen_enemy_palette.py le dejo el
// indice 0 libre (transparente) y los 15 colores reales en 1..15.
// (08/11) HOJA DEL ARCADE: tools/gen_foot_purple_md.py, 104x104 (13x13 tiles), pies en
// (52, 96), 24 filas (ENEMY_ANIM_* en enemy.h), FAST 4. Lo de arriba describe la vieja
// (queda en sprites/orig/foot_soldier_purple_13x13_antes_arcade.png).
SPRITE foot_soldier "sprites/soldiers/foot_soldier_purple_13x13.png" 13 13 FAST 4

// (13/11) La llave hacia la pantalla: 3 cuadros de 112x128 (14x16 tiles) del morado "lanzado hacia
// la camara", la misma paleta que el morado (PAL2). Sin animacion propia: enemy.c pasa los cuadros a mano.
// (07/12) Hojas nuevas de Gustavo (sombra en trama + cuadros nuevos de la llave): se linkean las de sprites/soldiers/, que genera
// tools/gen_foot_rt_sheets.py repintando CADA COLOR a su indice en la paleta del juego (PAL2 = hoja del morado, PAL3 = la del blanco);
// las originales traen 7/8 (y 1/3) cruzados y saldrian con los colores trocados. foot_scale_purple.png reemplaza a foot_scale_throw.png.
SPRITE foot_scale_throw "sprites/soldiers/foot_scale_purple.png" 14 16 FAST 0
// (13/11) Lo mismo para el NARANJA: los mismos cuadros y la misma paleta (PAL2); solo cambian dos indices
// (2 -> 10 y 3 -> 9: los del traje morado por los del naranja). ~2,4 KB en ROM.
SPRITE foot_scale_throw_orange "sprites/soldiers/foot_scale_throw_orange.png" 14 16 FAST 0
// (13/11) Y para el BLANCO y el del CUCHILLO (van en PAL3, con la paleta del blanco): los mismos cuadros con los
// indices de esa paleta (tools/gen_scale_throw_recolor.py).
SPRITE foot_scale_throw_white "sprites/soldiers/foot_scale_throw_white.png" 14 16 FAST 0
// (13/11) Y para el AMARILLO (PAL2, la paleta del morado; tools/gen_scale_throw_recolor.py). El de la pistola y el del
// abanico usan el del naranja.
SPRITE foot_scale_throw_yellow "sprites/soldiers/foot_scale_throw_yellow.png" 14 16 FAST 0

// Foot Soldier Naranja: sheet de 416x936 = grilla 4x9 de frames de 104x104px.
// Misma grilla que las tortugas/regular. Usa PAL2 (la paleta unica de enemigos).
// Animaciones (filas):
//   [0] Idle (1f) | [1] Walk (4f) | [2] Walk up (4f) | [3] Shuriken throw (3f)
//   [4] Punch front (2f) | [5] Uppercut (3f) | [6] Explode (4f)
//   [7] Hit received (1f) | [8] Jump kick (4f)
// El shuriken se spawnea en el frame 1 de la anim [3] (timer == 16).
// (24/09) SHEET NUEVO: Foot_Soldier_Orange_new.png, misma grilla que el viejo.
// Comparte la paleta EXACTA del morado, asi que ya no gasta una linea propia:
// se dibuja con PAL2 y PAL3 queda para el blanco (ver scenes.c).
// (08/11) HOJA DEL ARCADE: tools/gen_foot_orange_md.py la arma con los cuadros de la
// ROM (rip_arcade_foot.py + gen_foot_sheet_arcade.py --pal, ver DEVLOG), misma grilla
// de 104x104 y la misma paleta; 18 filas (ORANGE_ANIM_* en enemy.h). Lo de arriba
// describe la hoja vieja. Los ataques van con frames a mano (tiempos del arcade).
SPRITE foot_soldier_orange "sprites/soldiers/Foot_Soldier_Orange_new_sombra.png" 13 13 FAST 4

// Foot Soldier BLANCO (espada larga): sheet de 832x1040 = grilla 8x10 de
// frames de 104x104px. Misma grilla que el naranja y las tortugas.
// Comparte PAL3 con el naranja: los indices 1..15 de las dos paletas son
// IDENTICOS (verificado pixel a pixel), solo difiere el indice 0, que es el
// transparente y nunca se dibuja. Por eso NO lleva PALETTE propia -- no hay
// una 5ta linea de paleta libre en el nivel.
// Animaciones (filas):
//   [0] Idle (1f) | [1] Walk (5f) | [2] Walk up (8f)
//   [3] Espadazo LARGO (3f) | [4] Espadazo medio (3f) | [5] Espadazo medio, variante (3f)
//   [6] Salto (5f: despegue + giro tipo bolita) | [7] Espadazo cayendo desde el aire (2f)
//   [8] Golpe recibido (2f) | [9] Muerte: cae y explota (4f)
// El arte mira a la DERECHA -> HFlip cuando dir == -1, igual que los otros dos.
//
// (15/10) HOJA UNICA: foot_soldier_white_gen.png, foot_soldier_knife_gen.png,
// knife_proj_gen.png y water_splash_gen.png los genera ahora
// tools/gen_foot_white_unified.py desde "Arcade - Teenage Mutant Ninja
// Turtles - Enemies - Foot Soldier (White).png" (espada, cuchillo, cuchillo
// tirado y salida del agua), con su paleta. Cada pose queda en el mismo lugar
// de su celda que antes. Despues correr tools/gen_sewer_mouser.py.
// Lo que sigue describe el armado VIEJO (gen_foot_white.py desde el rip
// foot_soldier_white_sword.png), que ya no se usa:
// OJO: el PNG que se declara es foot_soldier_white_gen.png, GENERADO por
// tools/gen_foot_white.py a partir de foot_soldier_white_sword.png (el rip
// original, que NO se toca). El generador repinta el parche del
// piso que traia el rip abajo de las botas: venia con el indice 2 (rojo
// 219,36,0) y quedaba como un charco; pasa al indice 10 (146,109,146), lo mas
// parecido al marron de la sombra del morado que hay en PAL3. Si se
// actualiza el sheet, hay que volver a correr el generador.
// SPRITE foot_soldier_white "sprites/foot_soldier_white_gen.png" 19 12 FAST 8   // (07/12) HOJA UNICA (ahorra ~100 KB para la edicion LITE): la hoja del ARCADE MODE ya no se linkea; el ARCADE usa la del MEGA MODE y el color del arcade lo da la paleta (footArcadePal, enemy.c). Para volver a la hoja del arcade: descomentar esta linea y el '? &...' de enemySheetDef (enemy.c).
// (08/11) MEGA MODE: misma grilla recoloreada (tools/gen_foot_mega_recolor.py); la de arriba es la del ARCADE MODE.
// (08/12) white, knife, yellow, gun, fan, hammer y spear: la fila de MUERTE sale de res/sprites/soldiers/ con los 11 cuadros del morado/naranja
// (0 volando, 1 tirado, 2-10 explosion; tools/gen_foot_death_rows.py). Las hojas de Gustavo en res/sprites no se tocan.
SPRITE foot_soldier_white_mega "sprites/soldiers/foot_soldier_white_mega.png" 19 12 FAST 8

// (10/10) Foot Soldier BLANCO DEL CUCHILLO. El rip (foot_soldier_white_sword.png)
// trae debajo de la espada las poses del cuchillo SUELTAS (sin grilla);
// tools/gen_foot_knife.py las recorta, las ordena en animaciones y las pega en
// la MISMA grilla que la espada (104x104, pies en la fila 103), asi que usa
// las medidas de frame del blanco y su paleta (PAL3, sin PALETTE propia).
// Animaciones (filas): [0] quieto/guardia (1f) | [1] camina (8f) |
// [2] camina arriba/abajo (8f) | [3] tira el cuchillo (5f, a mano) |
// [4] punalada (3f, a mano) | [5] patada (3f, a mano) | [6] golpe (2f) |
// [7] muerte (la de la espada, 4f). time 5: el caminar del arcade va a 4-6
// cuadros por pose.
// (09/11) Celda 96x104 (era 80x80), 13 filas y 9 columnas: salto, pared y caida boca abajo (tools/foot_weapons_purple_rows.py). Idem mega, yellow, gun, fan y naranja.
// SPRITE foot_soldier_knife "sprites/foot_soldier_knife_gen.png" 12 13 FAST 5   // (07/12) HOJA UNICA (ahorra ~100 KB para la edicion LITE): la hoja del ARCADE MODE ya no se linkea; el ARCADE usa la del MEGA MODE y el color del arcade lo da la paleta (footArcadePal, enemy.c). Para volver a la hoja del arcade: descomentar esta linea y el '? &...' de enemySheetDef (enemy.c).
// (08/11) MEGA MODE (ver foot_soldier_white_mega).
SPRITE foot_soldier_knife_mega "sprites/soldiers/foot_soldier_knife_mega.png" 12 13 FAST 5

// (10/10) Cuchillo tirado por el blanco del cuchillo: 3 frames de 40x24
// (5x3 tiles), sin auto-animacion: [0] en vuelo, [1] chispazo, [2] pedazos.
SPRITE knife_proj "sprites/knife_proj_gen.png" 5 3 FAST 0

// (12/10) SALPICON del agua (sewer): los foot soldiers que salen del canal.
// Sale de las poses del blanco saliendo del agua (fila 16 del rip), con SOLO
// los colores del agua (tools/gen_foot_knife.py). 4 frames de 64x48, PAL3.
SPRITE water_splash "sprites/water_splash_gen.png" 8 6 FAST 0

// Shuriken: proyectil del foot soldier naranja. 16x16px = 2x2 tiles.
// Misma paleta que el naranja (PAL3). Se crea/destruye en runtime.
// (27/09) TRES frames que giran en loop (time 4 = 15 fps): la tira
// shuriken_anim.png la arma tools/gen_shuriken.py con shuriken1..3.png.
SPRITE shuriken_sprite "sprites/shuriken_anim.png" 2 2 FAST 4
// (20/12) Bola de nieve: lo que tira el foot soldier de HIELO (nivel de nieve) en lugar del shuriken. Mismo tamano (16x16),
// 3 cuadros, paleta PAL2 (slots 11 blanco y 7, 9 y 10 celestes: los pone footIce en PAL2). tools/gen_snowball.py.
SPRITE snowball_sprite "sprites/snowball_anim.png" 2 2 FAST 4

// Foot Soldier AMARILLO, el del boomerang (29/09): frames de 64x80 (8x10
// tiles, la grilla del morado, pies en el borde de abajo). Mismo orden de
// indices que la paleta unica de enemigos: se dibuja con PAL2 y con la paleta
// del MORADO (initEnemySpawn no carga la de este PNG).
// Animaciones (filas):
//   [0] Idle (1f) | [1] Lanzar el boomerang (9f; sale en el frame 6)
//   [2] Guardia (1f) | [3] Caminar (5f) | [4] Caminar hacia arriba (4f)
//   [5] Muerte (6f)
//   [6] [7] [8] Golpe recibido (1f cada una, se alternan en cada golpe)
// Va a 6 ticks por frame (ver YELLOW_TICKS en enemy.h).
SPRITE foot_soldier_yellow "sprites/soldiers/Foot_Soldier_Yellow_boomerang_sombra.png" 12 13 FAST 6

// El boomerang: 32x32 = 4x4 tiles, PAL2. [0] girando (8f, en loop)
// [1] le pega a una tortuga (2f) | [2] roto por un golpe de tortuga (3f).
SPRITE boomerang_sprite "sprites/boomerang.png" 4 4 FAST 4

// --- Foot soldiers con ARMA (06/10): FUSIL, MARTILLO y LANZA ----------------
// Hojas PROVISORIAS: las arma tools/gen_foot_weapons.py desde foot_gun.png,
// foot_hammer.png y foot_spear.png (frames sueltos, mirando a la izquierda).
// Si se toca alguna de esas tres, hay que volver a correr el script. Cuando
// lleguen las definitivas en grilla se declaran directo aca.
// Grilla pareja, arte mirando a la DERECHA, cuerpo centrado y pies en el
// borde de abajo. Paleta unica de enemigos (PAL2). Filas: GUN_ANIM_*,
// HAMMER_ANIM_* y SPEAR_ANIM_* de enemy.h.
//   foot_gun     120x72  [0] idle [1] walk 7f [2] walk up 8f [3] rafaga 6f
//                        [4] culatazo 5f [5] golpe [6] cae 3f [7] burla 6f
//   foot_hammer  104x96  [0] idle [1] walk 8f [2] walk up 8f
//                        [3] martillazo 6f [4] golpe 3f [5] cae 4f
//   foot_spear   136x104 [0] idle [1] walk 8f [2] walk up 8f [3] estocada 5f
//                        [4] tira la lanza 6f [5] golpe [6] cae 4f
SPRITE foot_gun "sprites/soldiers/foot_gun_gen_sombra.png" 18 13 FAST 6
// (09/11) Celda 112x104 (era 112x96) y 10 filas: se sumaron salto del escalon, pared y caida boca abajo (tools/foot_weapons_purple_rows.py).
// SPRITE foot_hammer "sprites/foot_hammer_gen.png" 14 13 FAST 6   // (07/12) HOJA UNICA (ahorra ~100 KB para la edicion LITE): la hoja del ARCADE MODE ya no se linkea; el ARCADE usa la del MEGA MODE y el color del arcade lo da la paleta (footArcadePal, enemy.c). Para volver a la hoja del arcade: descomentar esta linea y el '? &...' de enemySheetDef (enemy.c). (El martillo del ARCADE era naranja; con la hoja unica queda en la gama del morado.)
// (08/11) MEGA MODE: martillo en la gama del Purple (el de arriba, naranja, es del ARCADE MODE).
SPRITE foot_hammer_mega "sprites/soldiers/foot_hammer_mega.png" 14 13 FAST 6
// (09/11) Celda 144x104 (era 144x72) y 11 filas: idem martillo (tools/foot_weapons_purple_rows.py).
SPRITE foot_spear "sprites/soldiers/foot_spear_gen.png" 18 13 FAST 6
// Proyectiles: la bala del fusil ([0] en vuelo, [1] chispas en el piso, 6f)
// en celdas de 16x24, y la lanza tirada (96x8).
SPRITE foot_gun_fx "sprites/foot_gun_fx.png" 2 4 FAST 3
// (09/11) El foot soldier del ABANICO (kind 07 del arcade; en la ROM figura como 'axe'): tools/gen_foot_weapons_md.py fan,
// celda 72x72, pies (36,64), las mismas filas que foot_gun (FAN_ANIM_* = GUN_ANIM_*): [3] tira las ondas
// (6f), [4] patada alta (5f). Su onda (kind 08): tools/gen_foot_fan_fx.py, 16x32, 4 cuadros (gira), origen (8,24).
SPRITE foot_fan "sprites/soldiers/foot_fan_gen_sombra.png" 12 13 FAST 6
SPRITE foot_fan_fx "sprites/foot_fan_fx.png" 2 4 FAST 4
SPRITE foot_spear_fx "sprites/foot_spear_fx.png" 12 5 FAST 0

// --- Dinamita del foot soldier morado (18/09) --------------------------------
// TNT: el cartucho que tira con la anim [16]. 192x24 = 8 frames de 24x24px
// (3x3 tiles) girando sobre si mismo. Frame time 3 (1/20 s): a 8 frames da una
// vuelta cada 24/60 s, que es lo que se ve en el arcade.
//
// EXPLOSION: 448x64 = 7 frames de 64x64px (8x8 tiles). La secuencia es la del
// arcade: destello de 4 puntas -> bola chica -> anillo -> bola blanca grande ->
// hongo de fuego (x2) -> restos que se dispersan. Frame time 6 (1/10 s) = 42
// frames en total, 0,7 s.
//
// LAS DOS USAN LA PALETA DEL MORADO (PAL2): verificado indice por indice, las
// tres paletas son identicas. Por eso no llevan PALETTE propia.
// Se crean y se liberan en runtime (una sola vez por partida, en la escalera
// del 1-1), asi que su VRAM no esta reservada todo el nivel.
SPRITE tnt_sprite "sprites/tnt.png" 3 3 FAST 3
SPRITE explosion_sprite "sprites/explosion.png" 8 8 FAST 6

// --- TAPA de la alcantarilla (19/09) ---------------------------------------
// 32x24 = UN solo frame (4x3 tiles). Es el proyectil que tira el morado que
// sale por la boca de tormenta del 2-1 (anim 17 del sheet). Tambien se usa
// QUIETA como "tapa cerrada" sobre cada boca de tormenta mientras el soldier
// todavia no salio: son 12 tiles contra los 80 que costaria tener ahi un
// foot_soldier congelado en el frame 0, y el dibujo es practicamente el mismo.
//
// Tampoco lleva PALETTE propia: comparte la del morado (PAL2), igual que el
// tnt y la explosion. Verificado indice por indice contra
// foot_soldier_16colors_purple.png (usa los indices 0, 1, 4, 10 y 14).
//
// Frame time 0 = sin animacion: el sprite no gira. Si algun dia se quiere que
// de vueltas en el aire hay que traer un PNG con varios frames y subir el
// primer numero.
SPRITE lid_sprite "sprites/tapa_voladora.png" 4 3 FAST 0

// --- BEBOP: jefe del 2-1 (24/09) --------------------------------------------
// El sheet que compila es bebop_boss_gen.png, GENERADO por
// tools/gen_bebop_sheet.py a partir del rip original (03/10: "Arcade -
// Teenage Mutant Ninja Turtles - Bosses - Bebop.png", con la PALETA
// COMPARTIDA con Rocksteady y April; antes Bebop_Boss.png), con
// los frames sueltos y de distinto ancho). El generador los re-pega en una
// grilla de 112x120 px (14x15 tiles) anclados por los PIES: el borde inferior
// de la celda es la linea de pies y la X sale del centro de las PIERNAS, no
// del bounding box -- si no, el cuerpo se corre solo cada vez que estira el
// arma. Si se actualiza el rip, hay que volver a correr el generador.
//
// Animaciones (filas):
//   [0] idle (3f) | [1] vitoreo, estira los brazos (3f) | [2] camina (6f)
//   [3] embestida (4f) | [4] uppercut (5f: 0-2 arranque, 3-4 el golpe)
//   [5] dispara (5f: 0-1 parado, 2-4 agachado)
//   [6] golpes (6f: 0-1 recibe, 2 tirado, 3-5 se levanta)
// time 8, pero casi todas se manejan a mano desde bebop.c (SPR_setFrame).
// Paleta PROPIA: en el 2-1 PAL3 esta libre (no hay foot soldier blanco), asi
// que el jefe se la queda entera. (03/10) Es la paleta compartida de los
// jefes: en el garage Rocksteady tambien se dibuja en PAL3.
SPRITE bebop_boss "sprites/bebop_boss_gen.png" 14 15 FAST 8

// El disparo: (03/10, como el arcade) cada aro es un proyectil aparte que
// crece mientras vuela: 5 frames, frame k = el aro k solo, en una celda de
// 16x40 (2x5 tiles). bebop_shot_gen.png sale del mismo generador (los aros
// vienen en el mismo rip, a la derecha de la fila del disparo), con la paleta
// del jefe, asi que NO lleva PALETTE propia: se dibuja con PAL3.
SPRITE bebop_shot_spr "sprites/bebop_shot_gen.png" 2 5 FAST 0

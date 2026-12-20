#ifndef _ENEMY_H_
#define _ENEMY_H_

#include <genesis.h>
#include "enemies.h"
#include "player.h"

// ---------------------------------------------------------------------------
// Tipos de enemigo (determinan spritesheet, paleta y comportamiento de ataque)
// ---------------------------------------------------------------------------
#define ENEMY_TYPE_FOOT_SOLDIER        0   // foot soldier regular (PAL2)
#define ENEMY_TYPE_FOOT_SOLDIER_ORANGE 1   // foot soldier naranja (PAL3, shuriken)
#define ENEMY_TYPE_FOOT_SOLDIER_WHITE  2   // foot soldier blanco, espada larga (PAL3)
#define ENEMY_TYPE_FOOT_SOLDIER_YELLOW 3   // (29/09) foot soldier amarillo, boomerang (PAL2)
#define ENEMY_TYPE_FOOT_SOLDIER_GUN    4   // (06/10) naranja del FUSIL (PAL2)
#define ENEMY_TYPE_FOOT_SOLDIER_HAMMER 5   // (06/10) morado del MARTILLO (PAL2)
#define ENEMY_TYPE_FOOT_SOLDIER_SPEAR  6   // (06/10) morado de la LANZA (PAL2)
#define ENEMY_TYPE_FOOT_SOLDIER_KNIFE  7   // (10/10) blanco del CUCHILLO (PAL3)
#define ENEMY_TYPE_FOOT_SOLDIER_FAN    8   // (09/11) el del ABANICO (kind 07 del arcade, PAL2): tira 3 ondas

#define MAX_ENEMIES         8
#define ENEMY_SPEED         1
#define ENEMY_AGGRO_RANGE   200
// Des-aggro: MÁS que una pantalla completa (330px) + margen. Los enemigos de
// oleada spawnean off-screen ya persiguiendo; con el histórico AGGRO+60 (260)
// un spawn trasero con el jugador en la otra punta de la pantalla se
// "olvidaba" de perseguir y quedaba patrullando fuera de cámara.
#define ENEMY_DEAGGRO_RANGE 400
#define ENEMY_ATTACK_RANGE  60   // Distancia (centro a centro) para lanzar ataque
// Selección de ataque por distancia: uppercut sólo si está MUY pegado; a media
// distancia elige entre patada (se desplaza) y directo (más alcance).
#define ENEMY_UPPERCUT_RANGE 30  // < esto -> uppercut (corto)
#define ENEMY_UPPERCUT_REACH 24  // hitbox del uppercut (corto, -40%)
#define ENEMY_FRONT_REACH    38  // hitbox del directo (medio, -40%)
// ---------------------------------------------------------------------------
// Dimensiones de frame POR TIPO.
// El morado usa la sheet nueva de 64x80px (8x10 tiles) con los pies pegados al
// borde inferior; el naranja mantiene la grilla vieja de 104x104px (13x13
// tiles, arte en la parte baja del frame). Mantener sincronizado con el
// .res (enemies.res) y con PLAYER_SPRITE_W / PLAYER_FOOT_OFFSET de player.h.
// ---------------------------------------------------------------------------
// (08/11) El morado pasa a la hoja del ARCADE (tools/gen_foot_purple_md.py):
// la grilla del naranja, 104x104 con los pies en (52, 96). Era 64x80.
#define ENEMY_SPRITE_W_PURPLE  104   // Ancho del frame morado (px)
#define ENEMY_SPRITE_H_PURPLE  104   // Alto del frame morado (px)
#define ENEMY_FOOT_OFFSET_PURPLE 96  // Pies a 96 px del borde de arriba
#define ENEMY_SPRITE_W_ORANGE  104   // Ancho del frame naranja (px)
#define ENEMY_SPRITE_H_ORANGE  104   // Alto del frame naranja (px)
#define ENEMY_FOOT_OFFSET_ORANGE 96  // Pies ~96px bajo el borde superior (naranja)
// El blanco comparte la grilla del naranja (104x104) pero su arte esta pegado
// mas abajo dentro de la celda: el pixel mas bajo de los frames de caminata
// esta en y=103 (el naranja los tiene en ~97), asi que los pies van 6px mas
// abajo o el sprite queda flotando.
#define ENEMY_SPRITE_W_WHITE   152   // (08/11) hoja del ARCADE: 152x96, pies en la fila 88
#define ENEMY_SPRITE_H_WHITE    96
#define ENEMY_FOOT_OFFSET_WHITE 88
#define ENEMY_SPRITE_W_KNIFE    96   // (09/11) cuchillo: 96x104 (era 80x80, pies en la fila 72), pies en (48, 96)
#define ENEMY_SPRITE_H_KNIFE   104
#define ENEMY_FOOT_OFFSET_KNIFE 96
#define ENEMY_HP            4    // Daño que mata a CUALQUIER foot soldier de un
                                 // golpe (especial de la tortuga, bola de hierro)
// ---------------------------------------------------------------------------
// Hurtbox del CUERPO por tipo (media anchura en px desde el centro del frame).
// Patrón colbox del manual SGDK: el golpe conecta contra el cuerpo visible,
// no contra el borde transparente del frame. El morado es esbelto (frame 64px,
// cuerpo ~32px); el naranja es corpulento pero su frame de 104px tiene mucho
// aire (cuerpo ~40px).
// ---------------------------------------------------------------------------
// Alto del CUERPO sobre los pies, medido sobre el arte con
// tools/gen_player_hitbox.py (mediana de todos los frames). Lo usa
// playerAttackHitsBox para validar tambien la ALTURA del golpe: sin esto, una
// patada en salto conecta con la tortuga por encima de la cabeza del soldier.
#define ENEMY_BODY_H_PURPLE        60
#define ENEMY_BODY_H_ORANGE        58
// Blanco: del tope de la capucha (y=40 en los frames de walk) a los pies (102).
// La espada NO cuenta: es arte que sale del cuerpo, no cuerpo.
#define ENEMY_BODY_H_WHITE         62

#define ENEMY_BODY_HALF_W_PURPLE   13   // (02/10) era 16: ancho de la hurtbox nueva (ver abajo)
// (11/12) Para los GOLPES DE LAS TORTUGAS todos los foot soldiers usan la caja del arcade: body_boxes 0x053756 + 8 =
// media anchura 10, alto 58, centrada en los pies (check_attacks: |x_golpe - x_soldier| <= ancho del golpe + 10).
// Las ENEMY_BODY_HALF_W_* (13-20) quedan para paredes, voladas y objetos que les pegan; con ellas las tortugas
// alcanzaban 3-10 px mas lejos que en el arcade.
#define ENEMY_ATK_HALF_W           10
// (02/10) HURTBOX NUEVA del morado, la marcada en
// Pruebas_TMNT_Control: cabeza y torso, SIN las piernas, un poco corrida hacia
// adelante. Desde los PIES, mirando a la DERECHA (se espeja con e->dir):
// X -11 (atras) .. +14 (adelante), Y -63 .. -28. La usa playerAttackHitsEnemy.
#define ENEMY_HURT_BACK_PURPLE    11
#define ENEMY_HURT_FRONT_PURPLE   14
#define ENEMY_HURT_TOP_PURPLE    -63
#define ENEMY_HURT_BOT_PURPLE    -28
#define ENEMY_BODY_HALF_W_ORANGE   20
// Medido sobre torso+piernas (franja y=60..100, que no toca la espada):
// el cuerpo va de -10 a +30 respecto del centro del frame -> 40px de ancho.
#define ENEMY_BODY_HALF_W_WHITE    20

// Vida maxima POR TIPO (max_health de la tabla de tipos del manual SGDK):
// initEnemySpawn la asigna al spawnear. Hoy ambas mueren con los mismos
// golpes (4), pero cada tipo puede ajustarse sin tocar el resto del codigo.
#define ENEMY_HP_PURPLE    4    // Golpes para eliminar al morado
#define ENEMY_HP_ORANGE    4    // Golpes para eliminar al naranja
#define ENEMY_HP_WHITE     4    // (15/10) igual que el morado. Antes 6: "el
                                // blanco aguanta mas" (13/09)
#define ENEMY_HP_YELLOW    4    // (29/09) El del boomerang: como el morado
#define MAX_ACTIVE_ENEMIES  4    // Foot soldiers vivos al mismo tiempo (tope de spawn)
#define ENEMY_INVINCIBLE    20
// (16/10) VIBRACION al recibir un golpe (peso del impacto): durante
// ENEMY_SHAKE_TICKS frames el sprite se corre en X alternando de lado cada
// frame, ENEMY_SHAKE_AMP px los primeros y 1 px los ultimos
// ENEMY_SHAKE_SOFT_TICKS. Es SOLO visual: e->x no cambia (hitbox igual).
#define ENEMY_SHAKE_TICKS       8
#define ENEMY_SHAKE_AMP         2
#define ENEMY_SHAKE_SOFT_TICKS  3
// (15/12) EMBESTIDA: vibra mucho mas (ENEMY_SHAKE_RUN_TICKS cuadros): +-ENEMY_SHAKE_RUN_AMP px los primeros (hasta que le quedan
// ENEMY_SHAKE_RUN_BIG_TICKS), despues +-ENEMY_SHAKE_AMP y los ultimos 8 como el golpe comun. Todo se distingue por e->shake > ENEMY_SHAKE_TICKS.
#define ENEMY_SHAKE_RUN_TICKS      30
#define ENEMY_SHAKE_RUN_BIG_TICKS  18
#define ENEMY_SHAKE_RUN_AMP         4

// ---------------------------------------------------------------------------
// Animaciones del spritesheet del foot soldier (orden de filas en Aseprite).
// El arte mira a la DERECHA → se aplica HFlip cuando dir == -1.
// ---------------------------------------------------------------------------
#define ENEMY_ANIM_IDLE        0   // Quieto
#define ENEMY_ANIM_WALK        1   // Camina a izquierda / derecha / hacia abajo
#define ENEMY_ANIM_KICK        2   // Patada con salto: se desplaza en X
#define ENEMY_ANIM_PUNCH       3   // Uppercut
#define ENEMY_ANIM_WALK_UP     4   // Camina hacia arriba de la pantalla (02/12: 8 cuadros de espaldas a la camara,
                                   // tools/add_foot_circle_up_rows.py; antes repetia la caminata de frente)
#define ENEMY_ANIM_EXPLODE     5   // Muerte (6 frames) — desplaza en X con el golpe
#define ENEMY_ANIM_PUNCH_FRONT 6   // Golpe de frente / directo con el puño (2 frames)
#define ENEMY_ANIM_BREAK_DOOR  7   // Rompe la puerta al spawnear (5 frames)
#define ENEMY_ANIM_HIT_1       8   // Golpe recibido — se alternan 8/9/10 en cada golpe
#define ENEMY_ANIM_HIT_2       9
#define ENEMY_ANIM_HIT_3      10
#define ENEMY_ANIM_GIRO       11   // Giro (2f): arranca mirando a la derecha y termina
                                   // mirando a la izquierda (se HFlip con dir)
#define ENEMY_ANIM_GUARD      12   // Guardia (3f): postura defensiva mientras otros atacan
#define ENEMY_ANIM_STANCE     13   // Otra postura de espera (3f), parado sin moverse
#define ENEMY_ANIM_GRAB       14   // Agarre por la espalda (ya NO se usa: ver ENEMY_ANIM_HELD)
#define ENEMY_ANIM_VOLTERETA  15   // Voltereta de entrada (7f), avanza mas en X
#define ENEMY_ANIM_TNT        16   // (18/09) Tirar DINAMITA (13f): se asoma, se
                                   // planta, tira el cartucho y se recompone.
                                   // El TNT sale en el frame 11 (ver
                                   // ENEMY_TNT_RELEASE_TIMER).
// (08/11) HOJA DEL ARCADE (tools/gen_foot_purple_md.py): los indices de arriba
// siguen valiendo; la mayoria son ahora los cuadros del arcade (HIT_1..3 son
// los 3 golpeados del arcade, de 4-5 cuadros; GUARD = agachado, STANCE =
// guardia). BREAK_DOOR, TNT y MANHOLE son los de la hoja vieja con cada cuadro
// DOBLE (la hoja va a FAST 4): cuadro viejo k = 2k. Filas nuevas:
#define ENEMY_ANIM_SWING      19   // swing (4)
#define ENEMY_ANIM_HIGHKICK   20   // patada alta (5)
#define ENEMY_ANIM_RUN        21   // corre (dash, 8)
#define ENEMY_ANIM_CIRCLE     25   // (02/12) RODEA a la tortuga (PA_MV_CIRCLE, solo el morado): guardia con el brazo adelante, 6 cuadros
#define ENEMY_CIRCLE_TICKS     8   // (11/12) ticks por cuadro de esa fila (la hoja va a 4 y se veia muy rapida): 48 por vuelta
#define ENEMY_ANIM_HELD       24   // (02/12) el morado SUJETANDO a la tortuga por la espalda (4 cuadros: 0-2 el agarre,
                                   // 3 el golpe en pleno agarre). Es el mismo cuadro que muestra la tortuga en ANIM_HELD:
                                   // lo maneja player.c (heldFootFollow, = PLAYER_HELDFOOT_ANIM), a mano.
// (02/12) Filas nuevas del morado (tools/add_foot_extra_rows.py, del catalogo foot_soldier_purple_13x13-sheet.png):
#define ENEMY_ANIM_MISSILE      26   // bomba sobre la cabeza (4): 0-2 marcha con el brazo en alto, 3 apunta/tira
#define ENEMY_ANIM_GUARD_WALK   27   // camina con la guardia alta (3)
#define ENEMY_ANIM_GETUP_BACK   28   // se levanta si cayo de espaldas (5, el 1ro es el de tirado)
#define ENEMY_ANIM_GETUP_FRONT  29   // se levanta si cayo boca abajo (5)
#define ENEMY_ANIM_TUBE_HANG    31   // colgado de las tuberias del sewer, avanzando (2 cuadros): ver initEnemyPipeHangSpawn
#define ENEMY_ANIM_JUMP_UP      32   // (02/12) EN EL AIRE al saltar a una plataforma y al salir del agua (1 cuadro, solo el morado)
#define ENEMY_ANIM_JUMP_ENTER   30   // cruza una ventana DE FRENTE sin patada (3): agachado, salto, brazos arriba
#define ENEMY_GETUP_TICKS        6   // ticks por cuadro al levantarse
#define ENEMY_ANIM_WALL       22   // contra la pared (2)
#define ENEMY_ANIM_WALL_SLIDE 23   // baja por la pared (0-1) y, (09/11), cae boca abajo y explota (2-8)
#define ENEMY_FACEDOWN_EXPLODE_TIME 32   // (09/11) cuadros 2..8 de esa fila: 7 x 4 ticks + 4 el ultimo
#define ENEMY_WALL_SLIDE_HOLD       4    // ticks con el cuadro 0 antes de pasar al 1 (baja por la pared)
#define ENEMY_ANIM_MANHOLE    17   // (18/09) Salir por la ALCANTARILLA (6f).
                                   // (19/09) EN USO en el 2-1: el morado sale
                                   // de la boca de tormenta y tira la TAPA.
                                   // f0 = solo la tapa en el piso (el soldier
                                   // todavia esta abajo), f1-f3 la levanta,
                                   // f4 la tira (lineas de movimiento, ya sin
                                   // tapa), f5 se recompone.

// ---------------------------------------------------------------------------
// Animaciones del foot soldier NARANJA (orden de filas en foot_soldier_orange.png).
// El orden es DISTINTO al regular: las constantes no coinciden.
// ---------------------------------------------------------------------------
// (08/11) HOJA DEL ARCADE (tools/gen_foot_orange_md.py): cuadros de la ROM,
// celdas de 104x104, pies en (52, 96). Los ataques van con frames a mano y los
// tiempos del arcade (orangeCombo* en enemy.c); el resto con la auto-animacion
// (FAST 4).
#define ORANGE_ANIM_IDLE          0   // parado (1er cuadro de la caminata, como el arcade)
#define ORANGE_ANIM_WALK          1   // camina (8)
#define ORANGE_ANIM_WALK_UP       2   // camina (8; el arcade no tiene otra)
#define ORANGE_ANIM_SHURIKEN      3   // tira el shuriken (5)
#define ORANGE_ANIM_PUNCH_FRONT   4   // jab (4)
#define ORANGE_ANIM_UPPERCUT      5   // chop (4)
#define ORANGE_ANIM_EXPLODE       6   // 0 volando, 1 tirado, 2-10 muere (explota)
#define ORANGE_ANIM_HIT           7   // golpeado: hacia atras (5)
#define ORANGE_ANIM_KICK          8   // 0 agachado, 1-3 patada voladora
#define ORANGE_ANIM_LEDGE         9   // salto del escalon (4, ver ENEMY_LEDGE_ANIM_ORANGE)
#define ORANGE_ANIM_HIT2         10   // golpeado: doblado (4)
#define ORANGE_ANIM_HIT3         11   // golpeado: tambaleando (4)
#define ORANGE_ANIM_SWING        12   // swing (4: adelante y arriba por atras)
#define ORANGE_ANIM_HIGHKICK     13   // patada alta (5)
#define ORANGE_ANIM_GUARD        14   // agachado esperando (la tortuga en el piso)
#define ORANGE_ANIM_RUN          15   // corre (8: carga y rodeo)
#define ORANGE_ANIM_WALL         16   // contra la pared, de espaldas (2)
#define ORANGE_ANIM_WALL_SLIDE   17   // baja por la pared (3)
#define ORANGE_ANIM_FACEDOWN     18   // (09/11) sus 2 cuadros de bajada + 2-8 caida boca abajo y explosion (copiada del purple)
#define ORANGE_FACEDOWN_TIME     32   // 7 cuadros x 4 ticks + 4

// ---------------------------------------------------------------------------
// Animaciones del foot soldier BLANCO (orden de filas en el sheet de espada).
// Otro orden mas, distinto del morado Y del naranja.
// ---------------------------------------------------------------------------
#define WHITE_ANIM_IDLE         0   // Quieto, espada al frente (1f)
#define WHITE_ANIM_WALK         1   // Caminar (5f)
#define WHITE_ANIM_WALK_UP      2   // Caminar hacia arriba de la pantalla (8f)
#define WHITE_ANIM_SLASH_LONG   3   // Espadazo LARGO: estocada a fondo (3f)
#define WHITE_ANIM_SLASH_MID    4   // Espadazo de alcance medio (3f)
#define WHITE_ANIM_SLASH_MID2   5   // Variante del medio, corte descendente (3f)
#define WHITE_ANIM_JUMP         6   // Salto: despegue + giro tipo bolita (5f)
#define WHITE_ANIM_AIR_SLASH    7   // Espadazo cayendo desde el aire (2f)
#define WHITE_ANIM_HIT          8   // Golpe recibido (2f)
#define WHITE_ANIM_EXPLODE      9   // Muerte: cae al piso y explota (11f desde el 08/12: 0 volando, 1 tirado, 2-10 explosion)
#define WHITE_ANIM_KICK        10   // (15/10) Patada voladora (4f: despegue,
                                    // sube, patada, baja; frames a mano)
// (09/11) Fila 12 (la ultima de la hoja; la 11 es el salto del escalon): el blanco
// tirado de espaldas contra la pared o el borde de la pantalla (2f: de cabeza y
// con chispas). Solo la tienen las dos hojas del blanco de espada (arcade y mega).
#define WHITE_ANIM_WALL        12
// (09/11) Fila 13: baja por la pared (0-1) y cae boca abajo y explota (2-7, 6 cuadros x 8 ticks); fila 14: el salto del
// escalon (3f: agachado, en el aire, agachado; ver ENEMY_LEDGE_ANIM_WHITE).
#define WHITE_ANIM_WALL_SLIDE  13
#define WHITE_FACEDOWN_TIME    48   // cuadros 2..7 (6) x 8

// --- (10/10) Blanco del CUCHILLO (foot_soldier_knife, ver enemies.res) ---
// Medido en el video del arcade (1-1, el blanco que aparece en la escalera y
// el que se queda en la zona de la 2da puerta):
//   * Camina a ~1 px/f; se acerca hasta ~70 px, se planta en guardia (~48
//     cuadros) y cuando no puede atacar RETROCEDE caminando de espaldas.
//   * TIRA EL CUCHILLO desde lejos (alineado): 9.1 4, 9.0 10, 9.1 4, 9.2 4
//     (sale el cuchillo), 9.3 5, 9.4 4 = 31 cuadros. El cuchillo vuela recto a
//     4 px/f, a ~40 px del piso.
//   * PUNALADA pegado: 8.3 5, 8.2 6, 8.1 12 (pega), 8.3 6 = 29.
//   * PATADA pegado: 8.4 8, 6.3 6, 6.4 6 (pega) + 4 = 24, avanzando ~1 px/f.
#define KNIFE_ANIM_IDLE         0
#define KNIFE_ANIM_WALK         1
#define KNIFE_ANIM_WALK_UP      2
#define KNIFE_ANIM_THROW        3
#define KNIFE_ANIM_STAB         4
#define KNIFE_ANIM_KICK         5
#define KNIFE_ANIM_HIT          6
#define KNIFE_ANIM_EXPLODE      7   // 11f (08/12), como WHITE_ANIM_EXPLODE
#define KNIFE_ANIM_FLYKICK      8   // (15/10) Patada voladora (4f, a mano)
// (09/11) Filas 10-12 (copiadas del purple en la gama del blanco: tools/foot_weapons_purple_rows.py): 10 = salto del
// escalon (ENEMY_LEDGE_ANIM_KNIFE), 11 = contra la pared (2f), 12 = baja (0-1) y cae boca abajo y explota (2-8).
// La 9 es un golpeado sin uso.
#define KNIFE_ANIM_WALL        11
#define KNIFE_ANIM_WALL_SLIDE  12
#define KNIFE_FACEDOWN_TIME    40   // (09/11) cuadros 2..8 (7) x 5 ticks + 5
#define KNIFE_HIT_TIME         16
#define KNIFE_STANDOFF         70   // distancia (centros) a la que se planta
#define KNIFE_CLOSE            44   // <= esto: punalada o patada
#define KNIFE_STAB_REACH       44
#define KNIFE_KICK_REACH       36
#define KNIFE_THROW_MIN        64   // tira el cuchillo entre estas distancias
#define KNIFE_THROW_MAX       230
#define KNIFE_ALIGN_Y           4   // lane para tirar
#define KNIFE_THROW_RELEASE    15   // valor del timer cuando sale el cuchillo (08/11: 35 cuadros, sale con el 4to paso)
#define KNIFE_THROW_DX         30   // la mano, adelante del centro
#define KNIFE_PROJ_Q         1024   // 4 px/f
#define KNIFE_PROJ_Z           40
#define KNIFE_PROJ_W           40   // celda del sprite
#define KNIFE_SPARK_TIME        9   // (08/11) struck del arcade: 3 cuadros x 3 ticks (frames 1..3)
#define KNIFE_GUARD_T          48   // cuadros en guardia antes de meterse a pegar

// ---------------------------------------------------------------------------
// Foot soldier AMARILLO -- el del BOOMERANG (29/09)
// ---------------------------------------------------------------------------
// Sheet Foot_Soldier_Yellow_boomerang.png: frames de 64x80 (8x10 tiles, la
// misma grilla que el morado, pies en el borde de abajo), arte mirando a la
// DERECHA. Usa PAL2 con la paleta del MORADO: el PNG tiene el mismo orden de
// indices (el mismo rip) y cargar la suya cambiaria un poco los colores de los
// morados que esten en pantalla (ver initEnemySpawn).
#define YELLOW_ANIM_IDLE        0   // Quieto (1f)
#define YELLOW_ANIM_THROW       1   // Lanzamiento del boomerang (9f)
#define YELLOW_ANIM_GUARD       2   // Guardia (1f): esperando que vuelva el
                                    // boomerang
#define YELLOW_ANIM_WALK        3   // Caminar de frente (5f)
#define YELLOW_ANIM_WALK_UP     4   // Caminar hacia arriba (4f)
#define YELLOW_ANIM_EXPLODE     5   // Muerte (11f desde el 08/12, como WHITE_ANIM_EXPLODE)
#define YELLOW_ANIM_HIT_1       6   // (29/09) Golpe recibido, 1f cada una: se
#define YELLOW_ANIM_HIT_2       7   // alternan 6/7/8 en cada golpe, igual que
#define YELLOW_ANIM_HIT_3       8   // las tres del morado (hitToggle)
#define YELLOW_ANIM_PUNCH_FRONT 9   // (08/11) jab (4f), como el naranja
#define YELLOW_ANIM_UPPERCUT   10   // chop (4f)
#define YELLOW_ANIM_SWING      11   // swing (4f)
#define YELLOW_ANIM_HIGHKICK   12   // patada alta (5f)
#define YELLOW_ANIM_KICK       13   // agachado + patada voladora (4f)
// 14 = golpeado sin uso. (09/11) 15 = salto del escalon (ENEMY_LEDGE_ANIM_YELLOW), 16 = contra la pared (2f),
// 17 = baja (0-1) y cae boca abajo y explota (2-8): copiadas del purple (tools/foot_weapons_purple_rows.py).
#define YELLOW_ANIM_WALL       16
#define YELLOW_ANIM_WALL_SLIDE 17
#define YELLOW_FACEDOWN_TIME   FW_FACEDOWN_TIME   // (13/11) a mano, 4 ticks por cuadro (cuadros 2..8)

#define ENEMY_SPRITE_W_YELLOW   96   // (08/11) hoja del ARCADE: 96x96, pies en la fila 88
#define ENEMY_SPRITE_H_YELLOW  104   // (09/11) era 96 con los pies en 88: cuadros del purple
#define ENEMY_FOOT_OFFSET_YELLOW 96
// Cuerpo medido sobre el arte (idle y walk): x 18..43 del frame, tope y=17.
#define ENEMY_BODY_HALF_W_YELLOW 14
#define ENEMY_BODY_H_YELLOW      60

// El sheet va a FAST 6 (el lanzamiento es rapido en el arcade; a 8 ticks los
// 9 frames duraban 1,2 s).
#define YELLOW_TICKS             6
#define YELLOW_THROW_TIME       54   // 9 frames x 6
#define YELLOW_EXPLODE_TIME     FW_DEATH_BACK_TIME   // (08/12) 11 cuadros x 4 (a mano, FW_DEATH_TICKS), como el morado
// El boomerang se ve en la mano en los frames 2..5 y ya no esta en el 6 (el
// brazo estirado hacia adelante): sale al EMPEZAR el frame 6. Con el timer
// contando hacia atras: 54 - 6x6 = 18.
#define YELLOW_RELEASE_TIMER    18
// Atrapada: el frame 4 del lanzamiento (indice 3, boomerang en la mano en
// alto) y de ahi para atras hasta el 0, 6 ticks cada uno. Frames puestos a
// mano (SPR_setAutoAnimation(FALSE)), la anim no corre en reversa sola.
#define YELLOW_CATCH_FRAME0      3
#define YELLOW_CATCH_TIME       ((YELLOW_CATCH_FRAME0 + 1) * YELLOW_TICKS)   // 24

// Distancia (X, centro a centro) a la que tira. Por debajo de MIN se aleja
// para tomar distancia (no tiene golpes cuerpo a cuerpo: su arma es el
// boomerang); por encima de MAX se acerca.
#define YELLOW_RANGE_MIN        56
#define YELLOW_RANGE_MAX       140
#define YELLOW_ALIGN_Y           8   // |dy| maximo para tirar (vuela en X)
// Cada amarillo se planta a una distancia PROPIA (YELLOW_RANGE_MAX menos un
// sorteo de 0..YELLOW_RANGE_JITTER-1, guardado en flankTimer, que el amarillo
// no usa): con la misma distancia los tres quedaban apilados en la misma X.
#define YELLOW_RANGE_JITTER     64
// Espera inicial antes del primer tiro (se suma un sorteo de 0..63): asi los
// que entran juntos no tiran los tres en el mismo frame.
#define YELLOW_FIRST_COOLDOWN   40

// --- El boomerang ---
// Sheet boomerang.png, frames de 32x32 (4x4 tiles): [0] girando (8f),
// [1] pegandole a la tortuga (2f), [2] roto por un golpe de la tortuga (3f).
// Vuela en X a la altura de la mano: sale con BOOM_V0 alejandose y SIEMPRE
// acelera hacia la mano del duenio (BOOM_ACC). O sea que frena, se da vuelta
// a V0^2 / (2 ACC) = 128 px y vuelve solo, aunque el duenio se haya movido.
// Todo en Q8 (256 = 1 px).
#define MAX_BOOMERANGS           3
#define BOOM_MAX_AIR             2   // en el aire a la vez (el tercero espera)
#define BOOM_V0               1536   // 6 px/frame
#define BOOM_ACC                36   // 0,14 px/frame2 -> se da vuelta a 128 px
#define BOOM_LANE_SPEED          1   // px/frame que corrige la lane al volver
#define BOOM_Z                  50   // altura del CENTRO sobre los pies (la mano)
#define BOOM_SPAWN_DX           28   // sale del centro del soldier + dir*24
#define BOOM_HAND_DX            16   // donde lo agarra: centro + dir*16 (frame 3)
#define BOOM_CATCH_X            10   // tolerancia de la atrapada
#define BOOM_CATCH_Y            10
#define BOOM_HIT_X              20   // contra el centro de la tortuga
#define BOOM_HIT_Y              16   // lanes
#define BOOM_LIFE              360   // frames de vuelo como maximo (seguridad)
#define BOOM_IMPACT_TIME         5   // (08/11) arcade: 2 cuadros x 2 ticks (frame = elapsed/2)
#define BOOM_BROKEN_TIME         7   // (08/11) arcade: 3 cuadros x 2 ticks

// --- Tiempos (el sheet va a FAST 8: 8 ticks por frame) ---
#define WHITE_SLASH_TIME       24   // 3 frames x 8 (vale para las 3 anims 3/4/5)
#define WHITE_AIR_SLASH_TIME   16   // 2 frames x 8
#define WHITE_EXPLODE_TIME     FW_DEATH_BACK_TIME   // (08/12) 11 cuadros x 4 (a mano), como el morado (antes 6 x 8: se veia lenta)
#define KNIFE_EXPLODE_TIME     FW_DEATH_BACK_TIME   // (08/12) idem (antes 4 x 8)
#define WHITE_HIT_TIME         16   // 2 frames x 8

// --- Ventanas de hitbox, en valores del timer que cuenta HACIA ATRAS ---
// Con WHITE_SLASH_TIME 24 y 8 ticks por frame: frame 0 = timer 24..17,
// frame 1 = 16..9, frame 2 = 8..1.
//   [3] estocada larga -> la espada esta extendida en el frame 0
//   [4] y [5]          -> la espada sale en el frame 2 (los dos primeros son
//                         la carga por encima de la cabeza)
#define WHITE_LONG_HIT_START   17
#define WHITE_LONG_HIT_END     24
#define WHITE_MID_HIT_START     1
#define WHITE_MID_HIT_END       8

// --- Alcances, medidos sobre el arte (offset del pixel opaco mas a la
//     derecha respecto del centro del frame de 104px) ---
// [3] la punta de la espada llega a +52 -> es el arma mas larga del juego, y
//     es el sentido de este enemigo: pega desde donde el morado no llega.
// [4] la espada sale horizontal a +41.
// [5] mide bastante menos sobre el arte (+14: es un corte DESCENDENTE, la
//     hoja termina apuntando al piso), pero se lo toma como "igual
//     alcance que el [4]" y en juego barre el mismo frente a la altura del
//     cuerpo, asi que se le deja un valor intermedio en vez del medido.
#define WHITE_SLASH_LONG_REACH 50
#define WHITE_SLASH_MID_REACH  38
#define WHITE_SLASH_MID2_REACH 32

// --- Salto con espadazo (el "kick" del blanco) ---
// (29/09) PUNTO FIJO Q8 (256 = 1 px), igual que el salto de las tortugas
// (ver el bloque "Salto" de player.h): altura en jumpZq y velocidad en
// jumpVel, las dos en Q8; jumpZ queda como la parte entera que se dibuja.
// SUBIDA con la misma velocidad inicial y gravedad que las tortugas (apice de
// 107 px en el frame 15). Al entrar en la zona del apice la gravedad pasa a
// WHITE_FALL_GRAV_Q, la mitad: la CAIDA MAS LENTA del 14/09 (antes era la
// gravedad entera aplicada 1 de cada 2 frames, a los saltos). Simulado: 36
// frames en el aire (antes 36) y ~87 px de avance (antes 86).
#define WHITE_JUMP_V0_Q       3724   // 14,55 px/frame hacia arriba
#define WHITE_JUMP_GRAV_Q      272   // 1,06 px/frame2 subiendo
#define WHITE_JUMP_BAND_Q      408   // por debajo de 1,59 px/frame: apice/caida
#define WHITE_FALL_GRAV_Q       96   // (15/10) 0,375 px/frame2, antes 128: cae
                                     // mas lento (40 frames en el aire, ~95 px)
#define ENEMY_HURT_AIR_GRAV_Q  192   // (07/12) 0,75 px/frame2: caida del blanco golpeado en el aire (~17 cuadros desde 107 px)
#define WHITE_JUMP_SAFETY       88   // frames: tope de seguridad del arco
#define WHITE_JUMP_SPEED         3   // px/frame de avance horizontal en el aire
// Avance horizontal MIENTRAS CAE: mas lento que el de subida para que el
// vuelo total no se estire (la caida ahora dura 21 frames en vez de 14).
// 14*3 + 21*2 = 84 px, practicamente los mismos 84 de antes (28*3).
#define WHITE_FALL_SPEED_X       2
#define WHITE_AIR_SLASH_REACH   23   // hitbox mientras cae con la espada (24/10: era 30; la punta del arte llega a 19 px del centro y se suma el ancho de la tortuga)

// Rango en el que el blanco decide atacar: MAS que el generico de 60 porque
// su estocada llega a 50 y si usara el rango comun desperdiciaria el arma.
#define WHITE_ATTACK_RANGE      78
#define WHITE_LONG_RANGE_MIN    40   // por debajo de esto la estocada larga
                                     // pasa de largo: usa los cortes medios
#define WHITE_JUMP_RANGE_MIN    90   // de mas lejos que esto entra saltando
#define WHITE_JUMP_RANGE_MAX   190

// ---------------------------------------------------------------------------
// Movimiento vertical — lane de profundidad (coordenadas de PIES).
// Mantener en sincronía con BOUND_LANE_TOP/BOTTOM de player.h (ampliada
// 1 tile en cada extremo el 19/07 para dar mas movilidad al jugador,
// sobre todo saltando; los enemigos siguen la misma franja para no dejar
// zonas de la vereda sin cobertura de IA).
#define ENEMY_LANE_TOP      142  // Pies al fondo (1 tile mas alla del muro de edificios)
#define ENEMY_LANE_BOTTOM   200  // Pies al frente (1 tile mas alla del borde de la vereda/cuneta)
// X mínima de mundo: NEGATIVA por tipo para que los spawns "por la espalda" puedan
// nacer fuera de pantalla a la izquierda cuando la cámara está cerca del
// inicio del nivel (con el clamp viejo en 0 aparecían con medio cuerpo visible).
// En el código se usa -(s16)e->w.

// ---------------------------------------------------------------------------
// Pared diagonal al FINAL del nivel (hueco de escalera / fire escape).
// Dibujada en PERSPECTIVA en el fondo, no como pared vertical: el borde
// sólido está más atrás (X menor) en la lane del fondo y más adelante
// (X mayor) en la lane del frente. Mantener en sincronía con
// LEVEL_END_WALL_X_TOP/BOTTOM de player.h (mismos valores, calibrados
// sobre bg01_completa.png).
// ---------------------------------------------------------------------------
#define ENEMY_END_WALL_X_TOP     1308  // borde solido en Y=ENEMY_LANE_TOP (fondo)
#define ENEMY_END_WALL_X_BOTTOM  1352  // borde solido en Y=ENEMY_LANE_BOTTOM (frente)
#define ENEMY_Y_ALIGN         2  // Tolerancia: dentro de esto no se ajusta más la Y
#define ENEMY_ATTACK_TOL_Y   16  // |dy| máximo con el jugador para lanzar un ataque
#define ENEMY_STOP_RANGE     36  // Distancia X mínima: no seguir empujando al jugador

// ---------------------------------------------------------------------------
// Agresividad (Fase 2) — ritmo de ataque y comportamiento de grupo
// ---------------------------------------------------------------------------
#define ENEMY_MAX_ATTACKERS    2   // Foot soldiers atacando A LA VEZ (el resto rodea)
#define ENEMY_ATTACK_COOLDOWN 60   // Frames mínimos entre ataques del mismo enemigo
                                   // (se le suma random()&31 → 60..91, ~1-1.5s)
#define ENEMY_HURT_COOLDOWN   30   // Cooldown tras recibir un golpe (no contraataca ya)
// (14/12) EMBESTIDA (Mega Mode, correr + golpe): el soldier golpeado queda QUIETO mas tiempo que con un golpe comun (HURT = 12 cuadros,
// ENEMY_HURT_TICKS en enemy.c): ENEMY_HURT_RUN_TICKS cuadros. El morado lo muestra con los cuadros 1 y 2 de la ultima fila de su hoja
// (ENEMY_ANIM_JUMP_UP = 32; el 0 es el del salto): el 1 mientras timer > ENEMY_HURT_RUN_POSE2_AT y despues el 2.
// (15/12) TODOS los tipos tienen sus 2 cuadros, en la ULTIMA fila de cada hoja (enemyRunHitFrames, enemy.c): morado, blanco, cuchillo y
// amarillo los traen en los cuadros 1 y 2 de la fila KNOCK / JUMP_UP (el 0 es el de siempre); pistola, abanico, martillo y lanza
// (y el naranja) en una fila nueva con los cuadros 0 y 1. Si una hoja no trae la fila (o le faltan cuadros) queda la pose de golpe comun
// con el mismo tiempo largo (desde el 15/12 las 9 hojas los traen).
#define GUN_ANIM_RUNHIT          12   // (15/12) fila nueva de pistola y abanico: 2 cuadros (embestida)
#define HAMMER_ANIM_RUNHIT       10   // (15/12) idem martillo
#define SPEAR_ANIM_RUNHIT        11   // (15/12) idem lanza
#define ORANGE_ANIM_RUNHIT       19   // (15/12) idem naranja
#define ENEMY_HURT_RUN_TICKS     34
#define ENEMY_HURT_RUN_POSE2_AT  20
#define ENEMY_HOLD_RANGE      72   // En cooldown y más cerca que esto → retrocede

// Separación entre enemigos (que no se encimen entre ellos)
#define ENEMY_SEPARATE_X      32   // Si dos enemigos están a menos de esto en X...
#define ENEMY_SEPARATE_Y      12   // ...y menos de esto en Y, se empujan 1px/frame

// ---------------------------------------------------------------------------
// Targeting en 2 jugadores (Fase 3)
// ---------------------------------------------------------------------------
// Cada enemigo tiene UN target asignado (P1 o P2). Al spawnear se asigna al
// jugador con menos enemigos encima (reparto parejo). Cada RETARGET_INTERVAL
// frames re-evalúa: solo cambia de blanco si el otro jugador está
// SIGNIFICATIVAMENTE más cerca (histéresis) — evita el flip-flop de target
// del código anterior, que en la práctica los dejaba pegados a P1.
#define ENEMY_RETARGET_INTERVAL    32  // Frames entre re-evaluaciones de target
#define ENEMY_RETARGET_HYSTERESIS  48  // El otro debe estar 48px MÁS cerca para cambiar

// ---------------------------------------------------------------------------
// Ataques (duraciones en frames — ajustar al largo real de cada animación)
// ---------------------------------------------------------------------------
#define ENEMY_ATTACK_PUNCH  0    // valor de Enemy.attackType — uppercut (anim 3)
#define ENEMY_ATTACK_KICK   1    // patada con salto (anim 2)
#define ENEMY_ATTACK_FRONT  2    // golpe de frente / directo (anim 6)
#define ENEMY_ATTACK_SHURIKEN 3  // lanzar shuriken (solo naranja, anim 3)
#define ENEMY_ATTACK_JUMP   4    // salto + espadazo cayendo (solo blanco, anims 6/7)
#define ENEMY_ATTACK_BOOMERANG 5 // tirar el boomerang (solo amarillo, anim 1)
#define ENEMY_ATTACK_CATCH  6    // atrapar el boomerang (amarillo, anim 1 al reves)
#define ENEMY_ATTACK_GUN    7    // (06/10) rafaga del fusil (a distancia)
#define ENEMY_ATTACK_TAUNT  8    // (06/10) burla del fusil (no pega)
#define ENEMY_ATTACK_SPEAR_THROW 9 // (06/10) tira la lanza (a distancia)
#define ENEMY_ATTACK_KNIFE_THROW 10 // (10/10) tira el cuchillo (a distancia)
#define ENEMY_ATTACK_FLYKICK 11  // (15/10) patada voladora del blanco y del
                                 // cuchillo (la misma del morado); (08/11) en el
                                 // naranja, la patada voladora LARGA
#define ENEMY_ATTACK_SWING   12  // (08/11) naranja: swing del arcade
#define ENEMY_ATTACK_HIGHKICK 13 // (08/11) naranja: patada alta del arcade

// ===========================================================================
// FOOT SOLDIERS CON ARMA (06/10): FUSIL, MARTILLO y LANZA
// ===========================================================================
// Hojas armadas por tools/gen_foot_weapons.py desde las provisorias
// (foot_gun/hammer/spear.png): grilla pareja, arte mirando a la DERECHA, el
// cuerpo centrado en la celda y los pies en el borde de abajo. Las tres usan
// la paleta unica de enemigos (PAL2). Frame time 6 en las tres.
//
// Conducta (la del remaster de PC):
//   FUSIL    se acerca; alineado en la lane y a menos de GUN_SHOOT_RANGE:
//            1/3 rafaga (dos balas que bajan en diagonal hasta el piso),
//            1/3 burla, 1/3 espera. Pegado: culatazo.
//   MARTILLO va derecho a la tortuga y a HAMMER_RANGE o menos, martillazo.
//   LANZA    si tiene la lanza para tirar (la mitad, al azar) y esta en
//            pantalla, la tira; despues sigue como un foot soldier MORADO
//            comun (cambia de hoja). Si no, estocada a SPEAR_RANGE o menos.
//   Ninguno flanquea ni agarra: encaran de frente.
#define FW_TICKS                 6    // frame time de las tres hojas

#define GUN_ANIM_IDLE            0
#define GUN_ANIM_WALK            1    // 7f
#define GUN_ANIM_WALK_UP         2    // 8f
#define GUN_ANIM_SHOOT           3    // 6f: apunta, fogonazos, apunta
#define GUN_ANIM_BUTT            4    // 5f: culatazo (pega en el 4to)
#define GUN_ANIM_HIT             5    // 1f
#define GUN_ANIM_EXPLODE         6    // 11f (08/12; antes 5f): (22/10) la muerte del naranja de los
                                      // shurikens: vuela, cae, se prende, explota
                                      // (tools/gun_orange_death.py)
#define GUN_ANIM_TAUNT           7    // 6f: para el fusil
// (09/11) Filas 9-11 del fusil y del abanico (FAN_ANIM_* = GUN_ANIM_*), copiadas del purple en la gama del naranja
// (tools/foot_weapons_purple_rows.py): 9 = salto del escalon (ENEMY_LEDGE_ANIM_GUN), 10 = contra la pared (2f),
// 11 = baja (0-1) y cae boca abajo y explota (2-8). La 8 es un golpeado sin uso.
#define GUN_ANIM_WALL           10
#define GUN_ANIM_WALL_SLIDE     11
#define GUN_FACEDOWN_TIME       48   // 7 cuadros x 6 ticks + 6

#define HAMMER_ANIM_IDLE         0
#define HAMMER_ANIM_WALK         1    // 8f
#define HAMMER_ANIM_WALK_UP      2    // 8f
#define HAMMER_ANIM_SWING        3    // 6f: sube, baja, golpea el piso (4to y 5to)
#define HAMMER_ANIM_HIT          4    // 3f
#define HAMMER_ANIM_EXPLODE      5    // 11f (08/12; antes 9f) (08/11, a mano: FW_DEATH_TICKS): (31/10) la muerte del purple (6 frames,
                                      // repartidos en 8 casillas de 6 ticks; ver
                                      // tools/hammer_purple_death.py)
// (09/11) Filas 7-9: copiadas del purple (tools/foot_weapons_purple_rows.py). La 6 es un golpeado sin uso.
// 7 = salto del escalon (ENEMY_LEDGE_ANIM_HAMMER), 8 = contra la pared (2f),
// 9 = baja por la pared (0-1) y cae boca abajo y explota (2-8), como ENEMY_ANIM_WALL_SLIDE del purple.
#define HAMMER_ANIM_WALL         8
#define HAMMER_ANIM_WALL_SLIDE   9

#define SPEAR_ANIM_IDLE          0
#define SPEAR_ANIM_WALK          1    // 8f
#define SPEAR_ANIM_WALK_UP       2    // 8f
#define SPEAR_ANIM_THRUST        3    // 5f: estocada (pega en el 3ro y 4to)
#define SPEAR_ANIM_THROW         4    // 6f: la lanza sale al empezar el 4to
#define SPEAR_ANIM_HIT           5    // 1f
#define SPEAR_ANIM_EXPLODE       6    // 11f (08/12; antes 9f) (08/11, a mano: FW_DEATH_TICKS): (29/10) la muerte del purple (6 frames,
                                      // repartidos en 8 casillas de 6 ticks; ver
                                      // tools/spear_purple_death.py)
// (09/11) Filas 8-10: idem martillo. La 7 es un golpeado sin uso.
#define SPEAR_ANIM_WALL          9
#define SPEAR_ANIM_WALL_SLIDE   10

// Celdas (px). Pies en el borde de abajo.
// (08/11) Hojas del ARCADE (tools/gen_foot_weapons_md.py): los pies ya no estan en el borde de abajo.
#define ENEMY_SPRITE_W_GUN     144
// (09/11) ABANICO (foot_fan): celda 72x72, pies en (36,64). Usa el camino del fusil (mismas filas:
// FAN_ANIM_* = GUN_ANIM_*), con su propio ataque: 3 ondas (kind 08) cada 16 frames, y patada alta.
#define ENEMY_SPRITE_W_FAN      96   // (09/11) celda 96x104 con los pies en (48, 96) (era 72x72): cuadros del purple
#define ENEMY_SPRITE_H_FAN     104
#define ENEMY_FOOT_OFFSET_FAN   96
#define ENEMY_HP_FAN             4
// Arcade (enemy_throw_axes 04EBD6): la anim 8/4/4/4/4 ticks, la ultima se queda, una onda cada 16
// frames (16, 32, 48) y despues agachado (axe_crouch_walk). timer = time - 1 - transcurrido.
#define FAN_ARC_THROW_TIME      56
#define FAN_WAVE_T1             39
#define FAN_WAVE_T2             23
#define FAN_WAVE_T3              7
#define FAN_ARC_KICK_TIME       34    // high_kick_axe: 8/6/6/6/8
#define FAN_WAVE_DX             38    // la ROM: 0x28 adelante (x 0,94)
#define FAN_WAVE_Z              18    //   y a 0x14 de alto
#define FAN_WAVE_Q            1024    // 4 px/f (0x400), atraviesa lo que toca, no se rompe
#define FAN_WAVE_W              16    // celda de foot_fan_fx
#define ENEMY_SPRITE_H_GUN     104   // (09/11) era 72 con los pies en 64: cuadros del purple
#define ENEMY_FOOT_OFFSET_GUN   96
#define ENEMY_SPRITE_W_HAMMER  112
// (09/11) Las dos celdas pasaron a 104 de alto con los pies en 96 (como el purple): los cuadros que se les
// copiaron del purple (salto, pared, caida boca abajo) llegan 90 px sobre los pies.
#define ENEMY_SPRITE_H_HAMMER  104
#define ENEMY_FOOT_OFFSET_HAMMER 96
#define ENEMY_SPRITE_W_SPEAR   144
#define ENEMY_SPRITE_H_SPEAR   104
#define ENEMY_FOOT_OFFSET_SPEAR 96
// Cuerpo (como el morado: el arma no cuenta como cuerpo).
#define ENEMY_BODY_HALF_W_FW     14
#define ENEMY_BODY_H_GUN         56
#define ENEMY_BODY_H_FW          60

#define ENEMY_HP_GUN             4
#define ENEMY_HP_HAMMER          4
#define ENEMY_HP_SPEAR           4

// Muerte: la caida de la hoja y despues parpadea hasta desaparecer.
#define FW_EXPLODE_TIME         48
// (08/11) Muerte del martillo y la lanza: 9 cuadros del arcade x 4 ticks (la ROM: 0x54DBA).
// (08/12) Ahora TODOS los foot soldiers menos el morado y el naranja (white, knife, yellow, gun, fan, hammer, spear) llevan la
// fila de muerte de ESPALDAS completa, de 11 cuadros (0 volando, 1 tirado, 2-10 explosion; tools/gen_foot_death_rows.py), y
// la cuentan a mano a 4 ticks por cuadro (enemyDeathManual): FW_DEATH_BACK_FRAMES x FW_DEATH_TICKS = FW_DEATH_BACK_TIME,
// igual que el morado (11 cuadros a 4 ticks de la hoja). La de boca abajo (FW_DEATH_FRAMES, cuadros 2..8) sigue con 9.
#define FW_DEATH_FRAMES          9
#define FW_DEATH_TICKS           4
#define FW_DEATH_BACK_FRAMES    11
#define FW_DEATH_BACK_TIME      44
#define FW_DEATH_TIME           FW_DEATH_BACK_TIME
#define FW_FACEDOWN_TIME        28   // (09/11) caida boca abajo: cuadros 2..8 (7) x FW_DEATH_TICKS
#define FW_BLINK_TIME           24
// (22/10) El del FUSIL muere con la muerte del naranja (vuela, cae y EXPLOTA):
// 5 frames x FW_TICKS, sin parpadeo (la explosion lo termina). El cuerpo
// tirado baja mas que los pies y en la celda de 72 px va GUN_DEATH_DROP px mas
// arriba: mientras muere, el sprite se dibuja esos px mas abajo.
#define GUN_EXPLODE_TIME        FW_DEATH_BACK_TIME   // (08/12) 11 cuadros x 4, a mano (antes 5 x 6)
#define GUN_DEATH_DROP           0    // (08/11) la muerte del arcade ya va en la misma celda

// Distancias de decision (centro a centro, px)
#define GUN_SHOOT_RANGE        100    // rafaga a esto o menos ...
#define GUN_SHOOT_MIN           40    // ... y a mas que esto (pegado: culatazo)
#define GUN_STANDOFF            72    // se planta aca para tirar
#define GUN_ALIGN_Y              6    // |dy| para tirar (la bala va por su lane)
#define HAMMER_RANGE            57
#define HAMMER_STANDOFF         40
#define SPEAR_RANGE             62
#define SPEAR_STANDOFF          48
#define SPEAR_THROW_STANDOFF    90    // el que todavia tiene la lanza para tirar
#define SPEAR_THROW_MIN         50    // tira la lanza a mas que esto ...
#define SPEAR_THROW_SCREEN     100    // ... con el centro a esto o menos del
                                      // centro de la camara
#define SPEAR_ALIGN_Y            6

// Ataques: duracion (frames x FW_TICKS) y ventana del golpe (timer, cuenta
// hacia atras).
#define GUN_SHOOT_TIME          36    // 6f
#define GUN_SHOT1_TIMER         30    // primera bala (2do frame, fogonazo)
#define GUN_SHOT2_TIMER         21    // segunda bala
#define GUN_TAUNT_TIME          36
#define GUN_BUTT_TIME           30    // 5f, pega en el 4to (18..23)
#define GUN_BUTT_HIT_START       7
#define GUN_BUTT_HIT_END        12
#define GUN_BUTT_REACH          44
#define HAMMER_SWING_TIME       36    // 6f, pega en el 4to y 5to (18..29)
#define HAMMER_HIT_START         7
#define HAMMER_HIT_END          18
#define HAMMER_REACH            60
// (22/10) Cuando el martillo golpea el piso (arranca el 4to frame, timer ==
// HAMMER_HIT_END) vibra el sprite del soldier (e->shake, ver enemyShakeX):
// ENEMY_SHAKE_AMP px y los ultimos ENEMY_SHAKE_SOFT_TICKS a 1 px.
#define HAMMER_SHAKE_FRAMES     10
#define SPEAR_THRUST_TIME       30    // 5f, pega en el 3ro y 4to (12..23)
#define SPEAR_HIT_START          7
#define SPEAR_HIT_END           18
#define SPEAR_REACH             64
#define SPEAR_THROW_TIME        36
#define SPEAR_RELEASE_TIMER     18    // sale al empezar el 4to frame

// --- Proyectiles (van en el pool de los shurikens) ---
// La bala del fusil: avanza GUN_BULLET_Q y baja GUN_BULLET_DZQ desde la
// altura del cano hasta el piso, donde salta en chispas (no pega). En vuelo
// le pega a la tortuga de su lane.
#define GUN_MUZZLE_DX           36   // (08/11) medido en el fogonazo de la hoja del arcade
#define GUN_MUZZLE_Z            28
#define GUN_BULLET_Q           960    // 3,75 px/f (Q8)
#define GUN_BULLET_DZQ         320    // 1,25 px/f hacia abajo
#define GUN_SPARK_TIME           9    // (08/11) struck (piso) o burst (tortuga) del arcade: 3 cuadros x 3 ticks
#define SPEAR_SPARK_TIME        12    // (08/11) struck de la lanza: 4 cuadros x 3 ticks (frames 1..4)
// La lanza tirada: recta, a la altura de la mano.
#define SPEAR_PROJ_Q          1600    // 6,25 px/f
#define SPEAR_PROJ_Z            40
#define SPEAR_PROJ_W            96    // celda del sprite
// Lane de la tortuga respecto de la del que tiro: de -5 a +7 (como los jefes).
#define FW_PROJ_DY_UP            5
#define FW_PROJ_DY_DOWN          7

// --- Shuriken (proyectil del foot soldier naranja) ---
#define MAX_SHURIKENS           8   // proyectiles simultáneos en pantalla
                                    // (06/10: 4 -> 8, comparten pool con las
                                    // balas del fusil y la lanza tirada)
#define ORANGE_SHURIKEN_SPEED   3   // px/frame de desplazamiento en X
#define ORANGE_SHURIKEN_DMG     1   // barras de vida al impactar
#define ORANGE_SHURIKEN_SPAWN_TIMER 14  // (08/11) arcade: sale a los 20 frames del tiro (35)
// Desplazamiento del spawn respecto del CENTRO del frame: borde del frame
// (w/2 = 52px) quedaba lejos del cuerpo → el shuriken "nacía" pegado a la
// punta del frame. Ahora nace 2 tiles (16px) más cerca del soldier (52-16=36).
#define ORANGE_SHURIKEN_NEAR_OFFSET 16
#define ORANGE_SHURIKEN_RANGE_MIN 30   // rango mínimo para elegir shuriken
#define ORANGE_SHURIKEN_RANGE_MAX 180  // rango máximo para elegir shuriken (kiter a distancia larga)

// ---------------------------------------------------------------------------
// COMPORTAMIENTO POR TIPO (28/07)
// ---------------------------------------------------------------------------
// Morado (ENEMY_TYPE_FOOT_SOLDIER): en vez de encarar de frente, maniobra para
// caer en la ESPALDA del jugador (lado opuesto a su mirada) y pegar desde atrás
// (que dispara la anim HIT_BEHIND del jugador). Si no lo logra en cierto tiempo
// —jugador contra la pared, encimado con otro enemigo— ataca de frente igual.
#define MORADO_BACK_STANDOFF   20   // Punto objetivo: px por detrás del jugador
                                    // (dentro del alcance del uppercut, 24px)
#define MORADO_GOAL_TOL         4   // Tolerancia al llegar a ese punto (≈1 paso)
#define MORADO_FLANK_TIMEOUT   90   // Frames intentando flanquear antes de encarar
// (22/10) RODEAR: si el morado esta del lado de ADELANTE de la tortuga (a
// menos de MORADO_CIRCLE_RANGE) y tiene que llegar a su espalda, no la cruza
// por la misma lane: baja MORADO_CIRCLE_DY (+ 0..MORADO_CIRCLE_JITTER, por
// soldier) por debajo de sus pies, cruza por delante y del otro lado vuelve a
// subir. Mientras rodea el flankTimer no corre.
#define MORADO_CIRCLE_RANGE    96
#define MORADO_CIRCLE_DY       20
#define MORADO_CIRCLE_JITTER   15   // mascara: 0..15
#define MORADO_CIRCLE_READY     6   // cruza recien con la Y a esto de la de rodeo
#define MORADO_CIRCLE_CLEAR    12   // del otro lado y a esto del centro: termino
#define MORADO_CIRCLE_FACE     10   // frame 12/1 (de espaldas) a menos de esto en X
#define MORADO_HOP_PERIOD      12   // (26/10) cuadros de cada saltito mientras rodea
#define MORADO_HOP_HEIGHT       4   // px que se eleva el sprite en lo alto del saltito

// Naranja (ENEMY_TYPE_FOOT_SOLDIER_ORANGE): NO kitea ni se aleja del jugador.
// A distancia lanza shurikens (solo se acerca caminando si el jugador está
// FUERA del rango del shuriken, para no quedar en un punto muerto); cuando el
// jugador se acerca, responde con ataques melee (patada o directo).
#define ORANGE_KICK_RANGE      56   // Jugador dentro de esto → melee (patada/directo)

// Duraciones calzadas con el sheet real (frames de anim x 8 ticks de FAST 8):
// punch = 2 frames x 8 = 16 | kick = 4 frames x 8 = 32 | front = 2 frames x 8 = 16
#define ENEMY_PUNCH_TIME    16   // Duración total del uppercut (y del directo)
#define ENEMY_KICK_TIME     32   // Duración total de la patada con salto
#define ENEMY_KICK_LUNGE    16   // Frames iniciales del kick CON desplazamiento
#define ENEMY_KICK_SPEED     3   // px/frame de avance durante el lunge (16*3 = 48px, se desplaza más)
// (30/09) Gravedad de la patada de entrada saltando de una ventana (2-1):
// 0,25 px/frame2 -> desde 64 px toca el piso en ~23 frames, dentro de los 32
// que dura la patada.
#define ENEMY_WINDOW_FALL_GRAV_Q  64
// (13/11) Caida desde el ANDAMIO del cartel (2-1, initEnemyScaffoldDropSpawn): agachado (cuadro 1 de la
// fila del salto) mientras el cartel cae, salta (cuadro 2), aterriza (cuadro 3) y pasa a CHASE.
#define ENEMY_SCAF_HOLD      16   // frames agachado (lo que tarda el cartel en caer: 80 px a 5 px/f)
#define ENEMY_SCAF_FALL_MAX  60   // tope de seguridad de la caida (de 51 px sobran ~20 frames)
#define ENEMY_SCAF_LAND       8   // frames de aterrizaje
// (18/11) SALTO DESDE LA CAMIONETA (garage, initEnemyVanJumpSpawn): agachado (cuadro 1) hasta la orden
// (enemyVanGo), ENEMY_VAN_HOLD frames mas, y salta (cuadro 2) con un arco alto y separandose, y aterriza (cuadro 3).
#define ENEMY_VAN_HOLD       16   // frames agachado desde la orden hasta el salto
#define ENEMY_VAN_V0_Q     1250   // impulso inicial hacia arriba, Q8 (4,9 px/f): con la gravedad de la ventana (0,25) sube ~48 px y tarda ~44 cuadros en caer

// Muerte con explosión (anim 5 = 4 frames x 8) y rotura de puerta al spawnear
// (anim 7: se reproduce desde el 2do frame → quedan 4 frames x 8).
// Sin retroceso en HURT: el golpe comun no lo mueve en X.
// (27/09) LA MUERTE SI: termino medio entre morir en el lugar (lo nuestro) y
// el empuje de Ray (4 px/frame durante toda la explosion, ~190 px). El golpe
// que lo mata lo lanza alejandolo de la tortuga: arranca a
// ENEMY_DEATH_PUSH px/frame y baja 1 cada ENEMY_DEATH_PUSH_STEP frames
// (5+4+3+2+1 = 15 x 4 = 60 px, y quieto el resto de la explosion). El
// especial lo lanza un poco mas lejos (ENEMY_DEATH_PUSH_SPECIAL: 84 px).
#define ENEMY_EXPLODE_TIME     48   // Muerte: 6 frames x 8 ticks
#define ENEMY_DEATH_PUSH        5   // px/frame iniciales del empuje de la muerte
#define ENEMY_DEATH_PUSH_SPECIAL 6
#define ENEMY_DEATH_PUSH_STEP   4   // frames entre cada px/frame que pierde
// (08/11) MUERTE COMO EN EL ARCADE (numeros sacados de la ROM 'tmnt' de MAME con la
// decompilacion tmntarcade-decomp / tmnt-port de Sebastian Toyos, BSD-3):
//   enemy_killed_back_arc (049EA0): sale volando de espaldas alejandose de la
//   tortuga a 4,5 px/f (freno 8/256 por frame), sube a 4 px/f con gravedad
//   0,25 px/f2 (tope de caida 6 px/f): ~32 frames de vuelo, apice ~32 px.
//   Al caer: tirado ENEMY_LIE_T frames (enemy_knocked_back_fly_animation: 4+16+4+1)
//   deslizandose con freno 16/256 (enemy_knocked_back_arc), y despues la
//   explosion de siempre (y su sonido, ahora al explotar y no al morir).
//   CONTRA LA PARED (enemy_killed_back_fly: los costados bloqueados; aca los
//   bordes de la pantalla y la pared diagonal del 1-1): queda PEGADO
//   ENEMY_WALL_STICK_T frames (enemy_spin_animation 6+6+18) con un golpe seco,
//   baja deslizandose a 1 px/f (height -= 0x100) y queda tirado.
// Q8: 256 = 1 px/f.
// (14/11) Reporte de un tester (0.5.3): "se deslizan lejisimos, a veces fuera de pantalla, como en una cinta".
// Las cifras de la ROM (vx 1152, freno 8; tirado freno 16) dan ~195 px en total (128 de vuelo + 67 tirado; 253
// con el especial), 2/3 de la pantalla. Se pasan a LA MITAD a pedido (vx y frenos a la mitad: mismos
// tiempos, la mitad de distancia: ~98 px, ~125 con el especial). Valores del arcade: 1152 / 1408, frenos 8 / 16.
#define ENEMY_KILL_VX_Q           576
#define ENEMY_KILL_VX_SPECIAL_Q   704   // el especial lo tira un poco mas lejos (no es del arcade)
#define ENEMY_DEATH_DRAG_Q          4   // freno del vuelo de la muerte (arcade 8)
#define ENEMY_DEATH_LIE_DRAG_Q      8   // freno tirado, de la muerte (arcade 16)
#define ENEMY_KILL_DRAG_Q           8
#define ENEMY_KILL_VZ_Q          1024
#define ENEMY_KILL_GRAV_Q          64
#define ENEMY_KILL_VZ_MIN_Q     (-1536)
#define ENEMY_LIE_DRAG_Q           16
#define ENEMY_LIE_T                25
#define ENEMY_WALL_STICK_T         30
#define ENEMY_WALL_SLIDE_Q        256
// (13/11) PATADA VOLADORA contra un foot soldier (feedback: es el 'control de multitud' del arcade):
// cada patada le saca 1/3 de la vida y lo TIRA al piso; la 3ra lo mata. El golpe giratorio de lo alto
// del salto lo mata de una (como el especial, ver enemyPlayerDamage). Solo se tira a los soldados
// comunes (morado, naranja, blanco, cuchillo, amarillo): martillo, lanza, pistola y abanico (y los
// jefes) reciben el mismo dano pero se quedan parados.
#define ENEMY_KICK_HITS             3
// (13/11) Fila nueva al final de las hojas del blanco (arcade y mega), del cuchillo (arcade y mega) y del
// amarillo: 1 cuadro con el soldier tirado SIN chispa de explosion (tools/add_knock_row.py). El morado y el
// naranja no la necesitan: su cuadro 1 de la fila de muerte ya es el tirado limpio.
#define WHITE_ANIM_KNOCK           15
#define KNIFE_ANIM_KNOCK           13
#define YELLOW_ANIM_KNOCK          18
#define ENEMY_KNOCK_VX_Q          768    // vuelo corto hacia atras (Q8 px/f; el de la muerte es 1152)
#define ENEMY_KNOCK_VZ_Q          768
#define ENEMY_KNOCK_LIE_T          40    // ticks tirado antes de pararse
#define ENEMY_KNOCK_RISE_INV       24    // ticks invulnerable al pararse (no se lo patea dos veces)
// (09/10) LA LLAVE (gameplayARCADE/tmnt.avi, video 2: frames 2106..2160 con el
// naranja y 4206..4258 con el blanco). La tortuga agarra al soldier que tiene
// pegado y lo tira por encima del hombro hacia atras; lo mata. El soldier:
//   - 16 frames en manos de la tortuga, 4 por pose: se corre de adelante a
//     atras (ENEMY_THROWN_CARRY_DX, px desde el centro de la tortuga hacia
//     donde mira) y sube (ENEMY_THROWN_CARRY_Z). Las dos ultimas, cabeza abajo.
//   - Lo suelta a 28 px de alto: sube a 4,2 px/f con 0,3 px/f2 de gravedad
//     (apice ~58 px a los 14 frames) y cae a los ~34 frames; mientras tanto
//     va hacia atras a 3 px/f (~100 px).
//   - Al tocar el piso sigue la anim de muerte desde el frame tirado.
// (13/11) LLAVE HACIA LA PANTALLA: si el soldier que se tira es de la paleta del MORADO (morado, lanza o
// martillo) o es el NARANJA (usa foot_scale_throw_orange: los mismos cuadros con otros dos indices de color),
// solo en Mega Mode y con SCALE_THROW_PCT % de probabilidad, al
// soltarlo (en vez del vuelo hacia atras) se saca su sprite y se muestra foot_scale_throw (3 cuadros de
// 112x128, el soldier tirado hacia la camara) al frente, centrado en su cuerpo; al terminar se saca y el
// soldier queda muerto (e->thrown = 7).
// (21/11) scaleThrowForce = TRUE: TODA llave a un soldier sale hacia la pantalla (sin dado ni chequeo de VRAM: si no
// entra el cuadro grande se cuenta igual, sin animacion). scaleThrowHits cuenta los que llegaron a la pantalla (el nivel
// los lee: pantalla de control de Baxter, level4_1.c). Solo Mega Mode.
extern bool scaleThrowForce;
extern u8   scaleThrowHits;
#define SCALE_THROW_PCT         50   // % de las llaves a un soldier del morado que salen hacia la pantalla (el resto vuela hacia atras)
#define SCALE_THROW_W          112
#define SCALE_THROW_H          128
#define SCALE_THROW_FRAMES       3
#define SCALE_THROW_DRIFT        1   // px por tick hacia donde iba a volar (atras de la tortuga): ~22 px en total
#define SCALE_THROW_TICKS      { 6, 6, 10 }   // ticks de cada cuadro (el ultimo, el mas grande, se queda un poco mas)
#define SCALE_THROW_SHAKE_FRAMES 8   // (14/11) vibracion de camara al golpe contra la pantalla: 8 cuadros...
#define SCALE_THROW_SHAKE_AMP    2   // ...de +-2 px (el temblor de los jefes es de 3)
#define ENEMY_THROWN_CARRY_F    16
#define ENEMY_THROWN_POSE_F      4
#define ENEMY_THROWN_VX          3
#define ENEMY_THROWN_VZ_Q     1075   // 4,2 px/f
#define ENEMY_THROWN_GRAV_Q     77   // 0,3 px/f2
#define ENEMY_BREAK_DOOR_TIME  32
// Spawn desde ascensor: sólo los 2 últimos frames de BREAK_DOOR (índices 3-4).
#define ENEMY_ELEV_SPAWN_TIME  16

// --- Animaciones nuevas del morado (duraciones en frames x 8 ticks) ---
#define ENEMY_GIRO_TIME        16   // Giro: 2 frames x 8
#define ENEMY_SOMERSAULT_TIME  56   // Voltereta de entrada: 7 frames x 8
#define ENEMY_SOMERSAULT_SPEED  3   // px/frame durante la voltereta (avanza mas que el walk)
// (29/09) Entrada CAMINANDO (initEnemyWalkInSpawn): a la velocidad de siempre
// hasta que el centro del cuerpo queda ENEMY_WALKIN_MARGIN px adentro.
#define ENEMY_WALKIN_SPEED      ENEMY_SPEED
#define ENEMY_WALKIN_MARGIN    24

// --- Tirada de DINAMITA (18/09) --------------------------------------------
// La anim 16 son 13 frames x 8 ticks = 104. El cartucho sale de la mano entre
// el frame 10 (brazo arriba, el TNT todavia dibujado en el sprite) y el 11
// (brazo bajando, ya sin TNT): o sea al empezar el frame 11, tick 11x8 = 88.
// El timer cuenta hacia ATRAS desde ENEMY_TNT_TIME, asi que el momento es
// 104 - 88 = 16.
#define ENEMY_TNT_TIME          104   // 13 frames x 8
#define ENEMY_TNT_RELEASE_TIMER  16   // valor del timer en el que sale el TNT

// --- Salida por la ALCANTARILLA (19/09) ------------------------------------
// La anim 17 son 6 frames. A diferencia del resto del sheet NO se reproduce
// sola: el frame lo elige manholeStep() a partir del timer (por eso el spawn
// hace SPR_setAutoAnimation(FALSE)). Hacen falta tres tramos con duraciones
// distintas:
//
//   f0            la tapa quieta en el piso, el soldier todavia abajo
//   f1 SOSTENIDO  el SALTO de salida: sube, cae y aterriza unos px por
//                 delante de la boca (19/09)
//   f2..f5        la tirada propiamente dicha, 8 ticks cada uno
//
// La tapa sale de las manos entre el f3 (brazos arriba, la tapa todavia
// dibujada) y el f4 (agachado, lineas de movimiento, ya sin tapa): o sea al
// empezar el f4. Con el timer contando hacia ATRAS eso cae justo cuando quedan
// dos frames de 8 ticks -> 16.
#define ENEMY_MANHOLE_F0_TIME        8   // f0
#define ENEMY_MANHOLE_HOP_TIME      24   // f1 sostenido (el salto)
#define ENEMY_MANHOLE_REST_TIME     32   // f2..f5, 4 x 8
#define ENEMY_MANHOLE_TIME          (ENEMY_MANHOLE_F0_TIME  + \
                                     ENEMY_MANHOLE_HOP_TIME + \
                                     ENEMY_MANHOLE_REST_TIME)   // 64
#define ENEMY_MANHOLE_RELEASE_TIMER 16   // valor del timer en el que sale la tapa

// El salto de salida. Todo esto vive en jumpZ, que es altura PURAMENTE VISUAL:
// la lane (e->y) no se toca en ningun momento, asi que no hay forma de que el
// soldier quede fuera del area caminable (clampToWalk no teletransporta: si la
// posicion no entra, revierte -- y un enemigo spawneado fuera de la calle se
// queda clavado para siempre).
//
// El truco del aterrizaje "por delante de la boca": se lo spawnea ya en la
// lane FINAL (la del agujero + HOP_DROP) y se arranca con jumpZ = HOP_DROP,
// que lo dibuja exactamente sobre el agujero. Durante el salto ese offset baja
// a 0, asi que termina posado HOP_DROP px mas abajo sin haber movido la lane.
#define ENEMY_MANHOLE_HOP_APEX      24   // px que se eleva en el salto
#define ENEMY_MANHOLE_HOP_DROP      14   // px por debajo del agujero donde cae

// (05/11) SALIDA DE UN HUECO DEL PISO (Dojo, 5-2): el morado se asoma de un
// hueco que cavo, sale de un salto con el cuadro 2 de la fila del salto del
// escalon (ENEMY_LEDGE_ANIM_PURPLE, brazos arriba), cae y se recompone. Sin
// tapa. Los cuadros y la altura (jumpZ, visual) los pone holeStep() a mano.
#define ENEMY_HOLE_TIME     44   // 30 de salto + 14 de aterrizaje
#define ENEMY_HOLE_JUMP     30   // ticks en el aire (cuadros 1 -> 2 -> 1)
#define ENEMY_HOLE_APEX     26   // px que se eleva
#define ENEMY_GRAB_RANGE       44   // Distancia (centro de frame a centro) para agarrar por la espalda
// Agarre por la espalda: distancia centro-a-centro al sostener al jugador
// (el soldier queda justo detrás de la espalda del jugador agarrado).
#define ENEMY_GRAB_BACK_OFFSET 42
// Tope de SEGURIDAD del agarre de pie: si el jugador no mashea ni lo golpean
// (p.ej. quedó solo contra el soldier), se suelta solo a los 4s. El látigo del
// robot no tiene este tope (su drenaje vacía la vida y termina en KO).
#define ENEMY_GRAB_MAX_TIME    240
// Posturas de espera del morado: frames alternando IDLE/STANCE estando quieto
// (STANCE = la nueva "otra postura de espera", fila 13).
#define ENEMY_STANCE_SWITCH    120

// --- (10/10) MORADO medido en el video del arcade (gameplayARCADE/tmnt.avi) ---
// Distancias de CENTRO a centro (centro del frame de la tortuga - centro del
// frame del soldier), como el resto de las del arcade.
//   * Uppercut (fila 3): puno abajo 8 + puno arriba 17 + recupera 7 = 32
//     frames; pega con el puno arriba. Lo larga pegado (15..31 px) y lo
//     ENCADENA: U, U y a veces cierra con el directo. 2 a 3 seguidos.
//   * Directo (fila 6): 8 + 16 + 6 = 30, misma distancia que el uppercut.
//   * Patada voladora (fila 2): agachado 7 (quieto), sube 12 (~2,75 px/f),
//     patada 14 (~1,8 px/f, ACA pega), baja 9 (1 px/f), aterriza 9 (quieto)
//     = 51 frames y ~65 px. La larga de frente, alineado, a 50..90 px.
#define MORADO_CLOSE_RANGE     32   // <= esto: uppercut / directo
#define MORADO_KICK_MIN        48   // patada voladora entre estas dos
#define MORADO_KICK_MAX        92
#define MORADO_KICK_TOL_Y       8   // la patada necesita la lane casi exacta
#define MORADO_KICK_CHANCE      15  // (random() & 15) == 0 -> 1/16 por frame
#define MORADO_COMBO_GO_ON     40   // sigue el combo si la tortuga esta a <= esto

// ===========================================================================
// (08/11) IA DEL MORADO COMO EN EL ARCADE (PURPLE_ARCADE_AI = 1)
// ===========================================================================
// Sacada de la decompilacion del arcade (tmnt-port de Sebastian Toyos, BSD-3:
// enemy_think 048A94 y los movimientos 049234-0499EA) y de la ROM 'tmnt' de
// MAME (la definicion del foot soldier sin arma, kind 00: enemy_definitions
// 053EFE). Reemplaza al flanqueo hacia la espalda; PURPLE_ARCADE_AI 0 vuelve a
// lo de antes.
//
// ACERCAMIENTO (approach) respecto de su tortuga:
//   0 lejos       90% camina hacia ella (1 px/f, reapunta cada 8 f; se para
//                 a 32x32), 10% CARGA (3 px/f en X, se pasa y frena).
//   1 a su lado   (|dx| y |dy| < 64 y consiguio uno de los DOS COSTADOS de la
//                 tortuga: izquierdo / derecho, uno por soldier). 60% va a su
//                 costado (1,25 px/f: se alinea en la lane y se pega a 16 px),
//                 20% CORRE ALREDEDOR (180 f a 1,5 px/f), 20% PASITOS (4 de
//                 ida y vuelta). Lo suelta con |dx| o |dy| >= 80.
//   2 costados ocupados: 70% guarda distancia (se aleja con < 80 px, se
//                 acerca con >= 112), 30% cruza caminando (120 f).
//   3 la tortuga en el piso: se aleja 40 f y espera a que se levante.
//   4 esquiva: si la tortuga le pega de frente en su lane, 5% por frame se
//                 escapa (8 f a 2 px/f).
// ATAQUES (cada frame que piensa, en pantalla, la tortuga en pie, lane a <= 4 px):
//   dx 1..31   60%: 80% AGARRE (solo por la espalda; si no, nada) / 20% uppercut
//   dx 32..40  30%: uppercut 30 / directo 30 / uppercut 30 / patada alta 10 (uppercut)
//   dx 48..56  20%: patada voladora 30 / patada alta 30 (uppercut) / uppercut 40
//   dx 64..72  15%: patada voladora
// (08/11) Con la hoja del arcade cada ataque es el suyo, con los cuadros y
// tiempos de la ROM (tablas purpleArc* en enemy.c): dx 1..31 agarre 80 /
// swing 20; dx 32..40 jab 30 / chop 30 / swing 30 / patada alta 10; dx 48..56
// patada voladora 30 / patada alta 30 / swing 40; dx 64..72 patada voladora.
// Lo de arriba sobre chop/swing/jab/high kick quedo viejo.
// (chop y swing del arcade -> nuestro uppercut, jab -> directo, high kick ->
// uppercut: no hay fila de patada alta.) Un golpe por ataque (sin cadena).
#define PURPLE_ARCADE_AI        1
#define PA_LANE                 4    // reach_y de las 4 franjas de ataque
#define PA_ATK_CD              10    // espera minima entre ataques (no es del arcade; diffCooldown)
#define PA_DODGE_PCT            5    // dodge_chance del soldier sin arma
#define PA_NEAR                64    // toma un costado con |dx| y |dy| < esto (0x40)
#define PA_FAR                 80    // lo suelta con |dx| o |dy| >= esto (0x50)

// (08/11) EL NARANJA DE LOS SHURIKEN (kind 0D del arcade, definicion 05433E):
// la misma IA, con su tabla. Acercamiento 1: 80% a su costado / 20% corre
// alrededor (no hace pasitos). No agarra. Ataques (lane <= 4 px):
//   dx 1..31   40%: jab 20 / chop 20 / swing 50 / patada alta 10
//   dx 32..40  30%: patada voladora LARGA 30 / chop 30 / swing 30 / patada alta 10
//   dx 48..56  20%: patada voladora 30 / patada alta 30 / swing 40
//   dx 64..96  40%: SHURIKEN
#define ORANGE_ARCADE_AI        1

// (08/11) EL BLANCO DE LA ESPADA (kind 01 del arcade, definicion 053F86): la misma
// IA que el morado, con su tabla. Acercamientos: 0 camina hacia ella, 1 a su
// costado, 2 pasa de largo, 3 se aleja (ella caida), 4 esquiva; sin agarre ni
// patadas ni rodeos. Ataques (lane <= 4 px):
//   dx  1..31  40%: tajo 50 / tajo bajo (estocada) 50
//   dx 32..40  30%: tajo 50 / tajo bajo 50
//   dx 48..56  20%: tajo 30 / tajo bajo 30 / salto con tajo 40
//   dx 62..70  10%: salto largo con tajo (el "leaping" y el "flying" del arcade)
// CAJAS DE GOLPE por cuadro (ROM, attack_x/width, en px hacia ADELANTE desde los pies):
//   tajo      cuadro 2 (ticks 8-11): 32..43   | cuadro 3 (12-15): 15..21 (punta abajo)
//   tajo bajo cuadro 2 (ticks 8-11): 46..61   (la estocada larga)
//   salto     cuadros de la bajada: 13..23
// Cada caja se cruza con el cuerpo de la tortuga (centro +- PLAYER_BODY_HALF_W);
// lane: attack_depth 5 del arcade + la de la tortuga = WHITE_ARC_TOL_Y.
#define WHITE_ARCADE_AI         1

// (08/11) EL BLANCO DEL CUCHILLO (kind 03, definicion 054096): igual. Acercamientos: 0 camina,
// 1 a su costado 80 / corre alrededor 20, 2 guarda distancia (80..112), 3 se aleja,
// 4 esquiva. Ataques (80% por cuadro; lane <= 4 px):
//   dx  1..48  punalada
//   dx 49..63  patada alta 50 / patada voladora 50
//   dx 64..80  tira el cuchillo
// Cajas (ROM, px hacia adelante): punalada cuadro 2 (ticks 12-23): 28..34;
// patada alta cuadro 1 (8-13): 11..18 y cuadro 2 (14-19): 11..22.
#define KNIFE_ARCADE_AI         1
// (08/11) LA LANZA (kind 05, definicion 05411E): igual. Acercamientos como el cuchillo.
// Ataques (lane <= 4 px): dx 1..63 estocada (50% por cuadro); dx 80..96 tira la lanza
// (3% por cuadro, solo si todavia la tiene). Estocada: 4 cuadros x 6 ticks con caja en cada
// uno (hacia adelante 23..33 / 39..49 / 50..60 / 23..33). Con 3 estocadas que PEGAN
// (hits_left) tira la lanza y pasa a ser un morado. Tiro: 6 cuadros 5/10/5/5/5/5, la
// lanza sale a los 20 ticks.
#define SPEAR_ARCADE_AI         1
#define SPEAR_ARC_THRUST_TIME  24
#define SPEAR_ARC_THROW_TIME   35
#define SPEAR_ARC_RELEASE      15
#define SPEAR_ARC_HITS          3
// (08/11) EL MARTILLO (kind 02, definicion 05400E): igual. Acercamientos: 0 camina, 1 a su
// costado, 2 guarda distancia, 3 y 4 se aleja. Un solo ataque (lane <= 5 px): dx 1..48,
// 50% por cuadro -> smash_hammer (58 ticks en total). Cuadros (ticks): 2,6 (levanta), luego
// 2 c/u; cajas ROM (hacia adelante): cuadro 2 (ticks 8-9) 31..41 [altura 65..76],
// cuadros 3 y 4 (ticks 10-13) 43..49 [piso]. Despues queda apoyado vibrando hasta el tick 58.
#define HAMMER_ARCADE_AI        1
// (08/11) EL AMARILLO DEL BOOMERANG (definicion 0542B6): piensa como el naranja. Acercamientos
// iguales; ataques (lane <= 4 px): 1-31 al 40% jab/chop/swing/patada alta (20/20/50/10),
// 32-40 al 30% patada larga/chop/swing/alta (30/30/30/10), 48-56 al 20% patada/alta/swing
// (30/30/40) y 64-96 al 40% tira el boomerang (si no tiene otro en el aire). Mismos
// cuadros y cajas que el naranja (hoja nueva: filas 9..13).
#define YELLOW_ARCADE_AI        1
// (08/11) LA PISTOLA (kind 09, definicion 05422E): igual. Acercamientos: camina / costado /
// guarda / se aleja / corre. Ataques: dx 32..160 con lane <= 4 px al 99%: rafaga de 4 tiros
// (uno cada 8 ticks, el 1ro a los 8; despues se agacha 8 ticks = 40 en total); dx 1..48 con
// lane <= 6 al 30%: culatazo (28 ticks: 6,10,4,4,4; caja 30..50 px en el cuadro 1).
#define GUN_ARCADE_AI           1
#define GUN_ARC_SHOOT_TIME     40
#define GUN_ARC_BUTT_TIME      28
#define HAMMER_ARC_TIME        58
#define HAMMER_ARC_SHAKE_TIMER 47    // al caer el martillo al piso (tick 10)
#define HAMMER_ARC_SHAKE       24
#define KNIFE_STAB_TIME        30    // 6+6+12+6
#define KNIFE_KICK_TIME        34    // 8+6+6+6+8
#define WHITE_ARC_TIME         20    // tajo y tajo bajo: 5 cuadros x 4 ticks
#define WHITE_ARC_TOL_Y        10

// --- Duraciones del foot soldier naranja (frames x 8 ticks) ---
// (08/11) Tiempos del ARCADE (los ataques los manda la tabla orangeCombo*).
#define ORANGE_SHURIKEN_TIME    35   // tiro del shuriken
#define ORANGE_UPPERCUT_TIME    24   // chop
#define ORANGE_PUNCH_TIME       24   // jab
#define ORANGE_EXPLODE_TIME     46   // tirado (2) + 9 cuadros de la muerte x 4
#define ORANGE_KICK_TIME        42   // patada voladora
#define ORANGE_KICK_LUNGE       16   // frames iniciales con desplazamiento

// --- Hitbox de los ataques (contra el jugador) ---
// Ventanas ACTIVAS en frames del timer (que cuenta hacia atrás desde *_TIME):
//   kick : activa durante todo el lunge (timer > KICK_TIME - LUNGE)
//   punch: activa en el tramo medio del uppercut
#define ENEMY_PUNCH_HIT_START  4   // timer mínimo (inclusive) con hitbox activa
#define ENEMY_PUNCH_HIT_END   12   // timer máximo (inclusive) con hitbox activa
#define ENEMY_HIT_RANGE_X     34   // Alcance del golpe hacia adelante (centro a centro, -40%)
#define ENEMY_HIT_BACK_X       8   // Tolerancia hacia atrás (encimados)
#define ENEMY_HIT_TOL_Y       16   // |dy| máximo (pies) para conectar el golpe

typedef enum {
    ENEMY_STATE_INACTIVE,
    ENEMY_STATE_PATROL,
    ENEMY_STATE_CHASE,
    ENEMY_STATE_ATTACK,
    ENEMY_STATE_HURT,
    ENEMY_STATE_DEAD,
    ENEMY_STATE_SPAWNING,   // rompiendo la puerta; al terminar la anim pasa a CHASE
    ENEMY_STATE_TURN,       // giro (cambio de direccion mientras flanquea)
    ENEMY_STATE_GRAB        // agarrando al jugador por la espalda
} EnemyState;

// Entrada de spawn de una OLEADA: cuando el borde derecho de la cámara supera
// triggerX, el enemigo entra por el flanco 'side' en la lane 'y'. La X real
// se calcula al spawnear, fuera de pantalla relativo a la cámara del momento.
// Varias entradas con el mismo triggerX = una oleada.
typedef struct {
    s16 triggerX;   // Disparo: borde derecho de cámara supera este X de mundo
    s8  side;       // +1 = de FRENTE (entra por la derecha) | -1 = por la ESPALDA
    s16 y;          // Lane de spawn (pies), distinta dentro de la oleada
} EnemySpawnDef;

typedef struct {
    Sprite*     sprite;
    s16         x;
    s16         y;
    s16         patrolLeft;
    s16         patrolRight;
    s16         cameraOffsetX;
    EnemyState  state;
    s8          dir;
    u16         timer;
    s16         hp;
    u8          invincible;
    u8          shake;        // (16/10) frames de vibracion que quedan (ver enemyShakeX)
    u8          palette;      // Línea de paleta normal del sprite (PAL0..PAL3)
    u8          type;         // ENEMY_TYPE_FOOT_SOLDIER / _ORANGE / _WHITE

    // Franja de profundidad y tope derecho de ESTE nivel. initEnemySpawn los
    // deja en los del nivel 1 (ENEMY_LANE_*, la pared del hueco de escalera y
    // el ancho 1376); los niveles con otro fondo los pisan con
    // setEnemyBounds(). Igual que laneTop/wallXTop del Player.
    s16         laneTop;
    s16         laneBottom;
    s16         wallXTop;     // 0 = este nivel no tiene pared diagonal
    s16         wallXBottom;
    s16         levelMaxX;    // ancho del nivel en px
    u8          anim;         // Animación actual (evita re-setear la misma anim)
    u8          attackType;   // ENEMY_ATTACK_PUNCH / KICK / FRONT / SHURIKEN
    u8          attackHit;    // 1 = este ataque ya conectó (un golpe por swing)
    u8          hitToggle;    // alterna las 3 anims de golpe recibido (0/1/2)
    u8          hurtPose;     // (21/10) blanco: pose del golpe recibido (0, 1 o 3)
    u8          hitRun;       // (14/12) 1 = el golpe que viene es una EMBESTIDA (lo pone enemyPlayerDamage, lo consume damageEnemy)
    u8          hurtRun;      // (14/12) 0 = no; >0 = HURT de la embestida mostrando 2 cuadros a mano (el 1ro es hurtRun-1; ver enemyRunHitFrames)
    u8          attackCooldown; // Frames hasta poder volver a atacar (0 = listo)
    u8          target;       // Jugador asignado: 0 = P1, 1 = P2
    u8          retargetTimer; // Frames hasta la próxima re-evaluación de target
    u8          flankTimer;   // Morado: frames intentando flanquear (fallback por timeout)
    // (22/10) Morado RODEANDO a la tortuga para llegar a su espalda: 0 = no,
    // 1 = por DEBAJO (pasa por delante, se lo ve de espaldas: fila 12),
    // 2 = por arriba (sin lugar abajo: caminata normal). circleDY: cuanto
    // baja/sube respecto de los pies de la tortuga (sorteado por soldier).
    u8          circling;
    // (08/11) IA del arcade del morado (PURPLE_ARCADE_AI)
    u8          paApp;        // acercamiento 0..4
    u8          paMove;       // movimiento elegido (PA_MV_*)
    u8          paT;          // frames que le quedan al movimiento (0 = elegir otro)
    u8          paSub;        // fase / pasos del movimiento
    u8          paStuck;      // (15/11) cuadros seguidos caminando sin avanzar (watchdog de la persecucion)
    s8          paSide;       // costado tomado: -1 izquierdo, +1 derecho, 0 ninguno
    s8          paCw;         // corre alrededor: +1 / -1
    s16         paVx, paVy;   // velocidad Q8
    s16         paAccX, paAccY;
    u8          circleDY;
    // (26/10) Saltitos mientras rodea (frames sueltos: sin esto parece que se
    // desliza): hopT = fase, hopZ = cuanto se eleva el SPRITE este cuadro (solo
    // visual, no toca jumpZ ni los golpes).
    u8          hopT;
    u8          hopZ;

    // --- Animaciones nuevas del morado (31/07) ---
    s16         w;            // Ancho del frame (px, según el tipo)
    s16         h;            // Alto del frame (px, según el tipo)
    s16         footOffset;   // Pies dentro del frame (px, según el tipo)
    s8          lastMoveDir;  // Última dirección horizontal de movimiento (+1/-1/0)
    u8          turnTimer;    // Frames restantes del giro (ENEMY_STATE_TURN)
    u8          somersault;   // 1 = spawn entrando con voltereta (anim 15); 2 = entrando
                              // caminando; 3 = (31/10) baja de la caja de una camioneta
    u8          tntThrow;     // 1 = spawn guionado de la ESCALERA: reproduce la
                              // anim 16 y suelta el cartucho en el frame 11.
                              // Se apaga al soltarlo: no se repite nunca.
    s16         tntLandX;     // punto FIJO de caida del cartucho (mundo)
    s16         tntLandY;
    s16         vanVxQ;       // (18/11) salto desde la camioneta (lidThrow 6..8): velocidad en X, Q8 (con signo)
    s16         vanAccQ;      //   resto Q8 del avance en X
    u8          vanHold;      //   frames agachado que faltan (0 = esperando la orden: enemyVanGo)
    s16         vanV0Q;       // (22/11d) impulso hacia arriba del salto, Q8 (0 = ENEMY_VAN_V0_Q): el salto desde el auto de la autopista
    s16         downY;        // (18/11b) somersault 4: lane (Y de mundo) a la que baja caminando
    u8          lidThrow;     // 1 = spawn guionado de ALCANTARILLA: reproduce la
                              // anim 17 y suelta la tapa en el frame 4. Se apaga
                              // al soltarla: no vuelve a tirar nunca.
                              // (05/11) 2 = salida de un HUECO del Dojo (holeStep).
    u8          grabTarget;   // Jugador agarrado (0/1) durante ENEMY_STATE_GRAB
    Player*     grabbed;      // Puntero al jugador agarrado (liberado en damageEnemy)
    u8          grabTimer;    // Tope de seguridad del agarre (frames restantes)
    u8          stancePhase;  // Frames en la postura de espera actual (IDLE/STANCE)
    u8          stanceToggle; // 0 = IDLE, 1 = STANCE (alterna cada STANCE_SWITCH)

    // --- Combos del morado (31/07, fiel al arcade ATTACK S0/S1/S2) ---
    // Al atacar, el morado entra a ATTACK con un combo de N golpes; cada paso
    // tiene su propia anim, duración y ventana de hitbox (ver ComboStep en
    // enemy.c). comboLen > 0 activa el camino de combo; el naranja lo deja en
    // 0 y usa el ataque simple de siempre.
    u8          comboStep;    // Índice del golpe actual dentro del combo (0 = primero)
    u8          comboLen;     // Golpes del combo actual (0 = ataque simple, sin combo)
    // (10/10) Pasos con frames A MANO (medidos en el video del arcade):
    // atkAcc = resto Q4 del avance en X; manualAnim = 1 mientras la auto-
    // animacion esta apagada (enemySetAnim/RestartAnim la vuelven a prender).
    u8          atkAcc;
    u8          manualAnim;

    // --- Salto del BLANCO (13/09) ---
    // Mismo truco que el jumpZ del Player: 'y' sigue siendo la lane real (la
    // profundidad no cambia en el aire) y jumpZ es un offset puramente VISUAL
    // que se resta al dibujar. Los otros dos tipos lo dejan siempre en 0.
    s16         jumpZ;        // Altura visual sobre el piso (0 = en el suelo)
    s32         jumpVel;      // Velocidad vertical del salto, Q8 (+ sube, - baja)
    s32         jumpZq;       // (29/09) Altura del salto en Q8 (jumpZ = su parte entera)
    u8          gravTick;     // (sin uso desde el 29/09: la caida lenta es WHITE_FALL_GRAV_Q)
    // --- Empuje de la muerte (27/09) ---
    s8          deathDir;     // hacia donde lo lanza el golpe (0 = en el lugar)
    u8          deathSpeed;   // px/frame actuales (van bajando)
    u8          deathTick;
    // --- Boomerang del AMARILLO (29/09) ---
    s8          boomSlot;     // boomerang propio en vuelo (-1 = en la mano)
    // --- Foot soldier de la LANZA (06/10) ---
    u8          spearThrow;   // 1 = todavia tiene la lanza para tirar
    u8          spearHits;    // (08/11) estocadas que le quedan antes de tirar la lanza (arcade: 3)
    // --- La LLAVE de la tortuga (09/10, ver ENEMY_THROWN_*) ---
    u8          thrown;       // 0 = no; 1 = en manos de la tortuga; 2 = volando; 7 = hacia la pantalla (SCALE_THROW_*)
                              // (08/11) 3 = muerto volando (arco del arcade), 4 = pegado
                              // a la pared, 5 = bajando por la pared, 6 = tirado
    s32         flyXq;        // (08/11) X (borde izq de la celda) en Q8 durante el vuelo
    s16         flyVx;        // (08/11) velocidad en X, Q8, siempre >= 0 (la direccion es deathDir)
    u8          flyT;
    bool        flyWall;      // (08/11) puede pegar contra la pared (arranco adentro de la pantalla)
    bool        deathFaceDown; // (09/11) el morado bajo por la pared: explota boca abajo (fila WALL_SLIDE)
    u8          throwT;       // frames desde que lo agarraron
    u8          kickHits;     // (13/11) patadas voladoras recibidas (a la ENEMY_KICK_HITS-esima muere)
    u8          knockPh;      // (13/11) thrown == 8 (derribo no letal): 0 volando, 1 tirado, 2 se levanta (02/12, solo el morado)
    u8          knockFD;      // (02/12) el derribo lo tiro boca abajo (miraba para el lado del golpe): se levanta con GETUP_FRONT
    u8          winFront;     // (02/12) entra por una ventana DE FRENTE (JUMP_ENTER, ver initEnemyFrontWindowSpawn)
    u8          pipeHang;     // (02/12) entra COLGADO de una tuberia (sewer): 1 avanza, 2 cae, 3 aterriza (initEnemyPipeHangSpawn)
    u8          pipeT;        // (02/12) cuadros colgado (alterna los 2 cuadros de TUBE_HANG)
    u16         pipeAcc;      // (02/12) resto Q8 del avance en X
    u8          jumpPose;     // (02/12) salida del agua con JUMP_UP: 1 en el aire, 2 aterrizando (ver initEnemyWaterJumpSpawn)
    u8          hurtAir;      // (07/12) blanco golpeado EN EL AIRE (salto con espadazo): 1 = cae en HURT desde su altura (ver damageEnemy)
    s16         pipeTgtX;     // (02/12) X de mundo del CENTRO donde se suelta
    s8          throwDir;     // hacia donde mira la tortuga (vuela al reves)
    Player*     thrower;      // la tortuga que lo agarro (se lleva el punto)
} Enemy;

// --- Shuriken (proyectil del foot soldier naranja) ---
typedef struct {
    Sprite*     sprite;
    s16         x;           // X de mundo
    s16         y;           // Y de mundo (pies)
    s8          dir;         // +1 derecha, -1 izquierda
    s16         cameraOffsetX;
    u8          active;      // 1 = en vuelo, 0 = inactivo
    // (06/10) El pool tambien lleva las balas del fusil y la lanza tirada.
    u8          kind;        // SHOT_SHURIKEN / SHOT_BULLET / SHOT_SPEAR
    u8          spark;       // bala: >0 = chispas en el piso (frames que quedan)
    u8          acc;         // resto Q8 del avance
    s16         zq;          // altura sobre la lane, Q8 (bala y lanza)
} Shuriken;

#define SHOT_SHURIKEN 0
#define SHOT_BULLET   1
#define SHOT_SPEAR    2
#define SHOT_KNIFE    3    // (10/10) cuchillo del blanco
#define SHOT_FAN      4    // (09/11) onda del abanico

// Resetea el estado global de la IA (contador de atacantes simultáneos y
// reparto de targets) e informa cuántos jugadores hay (1 o 2).
// Llamar UNA VEZ al iniciar cada nivel, antes del primer spawn.
// Cantidad maxima de jugadores entre los que la IA reparte objetivos.
#define ENEMY_MAX_TARGETS 4

void resetEnemyAI(u8 numPlayers);

// Separación de grupo: empuja de a 1px a los pares de enemigos (en PATROL o
// CHASE) que estén encimados, para que no se apilen en el mismo lugar.
// Llamar una vez por frame ANTES de los updateEnemy.
void separateEnemies(Enemy* list, u16 count);

void initEnemySpawn(Enemy* e, s16 spawnX, s16 y, s16 patrolRange, u8 palette, u8 type);

// Spawnea un foot soldier ROMPIENDO una puerta: aparece centrado en el hueco
// (doorCenterX) y en la lane del fondo, reproduciendo ANIM_BREAK_DOOR desde el
// 2do frame. Al terminar la animación pasa a CHASE (enemigo normal).
void initEnemyDoorSpawn(Enemy* e, s16 doorCenterX, u8 palette);

// Igual que initEnemyDoorSpawn pero para los ascensores: la puerta ya se abrió
// con su propia animación, así que el foot soldier sólo reproduce los 2 últimos
// frames de ANIM_BREAK_DOOR (índices 3-4) — "sale" del hueco sin romper nada.
void initEnemyElevatorSpawn(Enemy* e, s16 doorCenterX, u8 palette);

// Spawnea un foot soldier con PATADA (kick) desde fuera de pantalla: aparece
// off-screen y se desplaza hacia la pantalla durante ENEMY_KICK_LUNGE frames.
// dir: +1 entra desde la izquierda, -1 desde la derecha.
void initEnemyKickSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type);
// (02/12) Igual, pero para ventanas DE FRENTE (2-1 la del principio, 7-1): el morado cruza con ENEMY_ANIM_JUMP_ENTER
// (sin patada); los otros tipos siguen con la patada. Las ventanas laterales (pared en diagonal del 2-1) usan la de arriba.
// (02/12) TRUE mientras el morado se dibuja como sprite de la tortuga que lo sujeta (player.c heldFootFollow): los niveles
// que reubican los sprites de los soldiers a mano (2-1, 8-1, stage_level) NO deben pisarle la posicion.
bool enemyHeldFootDrawn(const Enemy* e);
// (02/12) Sewer: entra COLGADO de las tuberias del primer plano (ENEMY_ANIM_TUBE_HANG), avanza en X (dir) hasta el centro
// tgtX (X de mundo) a altura z sobre su lane y se SUELTA (cae y aterriza) para pasar a CHASE. Solo el morado (otro tipo: el
// que llama usa initEnemyWalkInSpawn).
// (02/12) Salida del AGUA (sewer): el morado sale saltando con el cuadro JUMP_UP (en el arcade no patea) y aterriza
// con el cuadro agachado; los demas tipos y las hojas sin la fila usan la patada de siempre (initEnemyKickSpawn).
void initEnemyWaterJumpSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type);
// (02/12) TRUE si este enemigo tiene el cuadro JUMP_UP (el morado con la hoja nueva).
bool enemyJumpUpAvail(const Enemy* e);
// (03/12) Cuadro del aire del salto del escalon al subir/bajar de plataforma (morado: JUMP_UP; blanco de espada y
// cuchillo: 2o cuadro de su patada voladora). FALSE: usar el cuadro de aire de la fila del salto.
bool enemyLedgeAirPose(const Enemy* e, s16* anim, u8* frame);
void initEnemyPipeHangSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type, s16 z, s16 tgtX);
void initEnemyFrontWindowSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type);
// (13/11) Cae de un andamio desde 'z' px sobre su lane usando la fila del salto del tipo (agachado ->
// aire -> aterrizaje). Si la hoja no la trae, entra con la patada de siempre.
void initEnemyScaffoldDropSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type, s16 z);

// Spawnea un foot soldier morado entrando con VOLTERETA (anim 15) desde fuera
// de pantalla: se desplaza más rápido en X durante ENEMY_SOMERSAULT_TIME frames
// y luego pasa a CHASE. Usada para las oleadas "por la espalda".
void initEnemySomersaultSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type);

// (18/09) Spawn GUIONADO de la escalera del 1-1: el morado se asoma, tira UN
// cartucho de dinamita al punto fijo (landX, landY) y despues pasa a CHASE
// como un enemigo normal. No vuelve a tirar en toda la pelea.
void initEnemyTntSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette,
                       s16 landX, s16 landY);
// Salida por la ALCANTARILLA (19/09, anim 17): el morado sale de la boca de
// tormenta, tira la TAPA en direccion 'dir' y al terminar la animacion pasa a
// CHASE como cualquier otro. 'spawnX' es el borde izquierdo del frame y 'y' la
// lane (pies), o sea el centro del agujero: ver LVL21_MANHOLE_* en level2_1.c.
void initEnemyManholeSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette);
// (05/11) Salida de un HUECO del piso (Dojo): salta con los brazos arriba,
// aterriza y pasa a CHASE. 'spawnX' = borde izquierdo del frame, 'y' = lane
// (pies) = el centro del hueco. FALSE si la hoja no trae la fila del salto.
bool initEnemyHoleSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette);
// Entrada saltando del BLANCO (arco de 107px, sin hitbox) -> ver enemy.c
void initEnemyWhiteJumpSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette);
// (29/09) Entrada CAMINANDO desde fuera de pantalla, para cualquier tipo: la
// usan el naranja (no tiene voltereta: con initEnemySomersaultSpawn pedia la
// anim 15, que su sheet no tiene, y aparecia de golpe o con pixeles basura) y
// el blanco. Camina a velocidad normal hasta dejar el centro del cuerpo
// ENEMY_WALKIN_MARGIN px adentro del borde y ahi pasa a CHASE.
void initEnemyWalkInSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type);
// (18/11b) Como el anterior pero BAJA por Y (sin moverse en X) de 'y' hasta 'laneY' y ahi pasa a CHASE:
// los foot de la pistola que salen de atras de la camioneta verde del garage (STAGE_FROM_BACK_DOWN).
void initEnemyWalkDownSpawn(Enemy* e, s16 spawnX, s16 y, s16 laneY, s8 dir, u8 palette, u8 type);
// (31/10) Baja de la CAJA DE UNA CAMIONETA (garage): su lane es 'laneY' (el
// piso) pero lo dibuja 'dropZ' px mas arriba (parado en la caja) y camina en el
// lugar bajando 1 px por frame (como los que bajan de la escalera del 1-1:
// jumpZ). Sin X propia y sin golpes hasta llegar al piso; ahi pasa a CHASE.
void initEnemyTruckSpawn(Enemy* e, s16 spawnX, s16 laneY, s16 dropZ, s8 dir, u8 palette, u8 type);
// (18/11) Igual que el anterior pero SALTA de la caja: nace ESCONDIDO y agachado (cuadro 1 de la fila del
// salto) en la caja; con enemyVanGo() aparece, espera ENEMY_VAN_HOLD cuadros, salta con vxQ px/f (Q8, con
// signo: cada uno una distinta para que se separen) y cae al piso (cuadro 3), donde pasa a CHASE.
void initEnemyVanJumpSpawn(Enemy* e, s16 spawnX, s16 laneY, s16 dropZ, s8 dir, u8 palette, u8 type, s16 vxQ);
// (22/11d) Salto desde el AUTO de la autopista (5-1): la animacion del salto del escalon (cuadro 1 agachado ENEMY_CAR_HOLD
// cuadros, 2 en el aire con arco, 3 al aterrizar) desde 'dropZ' de altura, avanzando vxQ (Q8) y con impulso v0Q (Q8).
// Sin fila de salto: baja caminando como los de siempre.
#define ENEMY_CAR_HOLD  4
void initEnemyCarJumpSpawn(Enemy* e, s16 spawnX, s16 laneY, s16 dropZ, s8 dir, u8 palette, u8 type, s16 vxQ, s16 v0Q);
void enemyVanGo(Enemy* e);   // da la orden (no hace nada si no esta esperando)

// Los Player* se usan para el AGARRE por la espalda: el morado pone al jugador
// en STATE_GRABBED (playerFootGrab) y lo suelta al zafarse (mash), ser golpeado
// o si le pegan al soldier (damageEnemy lo saca de GRAB).
void updateEnemy(Enemy* e, Player* player1, Player* player2, bool twoPlayers);

// (14/09) Version de N jugadores (1..ENEMY_MAX_TARGETS). La de arriba es un
// envoltorio de esta. El reparto de objetivos y el retargeteo por cercania
// funcionan igual con 2 que con 4.
void updateEnemyN(Enemy* e, Player** pls, u8 nPl);
void setEnemyCamera(Enemy* e, s16 camX);
// (12/11) PARED DE PANTALLA para los que salen volando (muerte / llave): el borde de la
// pantalla solo es pared si la CAMARA esta clavada (sala bloqueada o fin del nivel), como
// en el arcade; con la camara libre el soldado sigue de largo. Cada nivel la pone cada
// frame ANTES de actualizar a los enemigos (FALSE por defecto: nadie la pone = sin pared
// de pantalla). La pared del nivel (levelMaxX / diagonal) no depende de esto.
void enemySetScreenWalls(bool on);
// (15/11) Sin pared a la derecha para los vuelos (muerte / llave / derribo): niveles de camara fija con
// fondo que corre (la patineta, levelW = 320), donde el borde de la pantalla no es una pared. stage_level
// lo fija en cada nivel (TRUE si tiene autoScrollQ); scenes.c clearScene lo apaga.
void enemySetOpenRight(bool on);
// (14/11) PAREDES de la voltereta tambien para los enemigos: el que sale volando hacia la
// derecha (llave o muerte) y toca una de esas paredes se pega con su animacion contra la pared
// (como en el borde del nivel). probe(frontX, feetY) -> TRUE si el punto esta dentro de la pared
// (frontX = borde de adelante del cuerpo, feetY = su lane). Cada nivel la fija en su init
// (NULL = sin paredes) y la pisa clearScene.
typedef bool (*EnemyWallProbe)(s16 frontX, s16 feetY);
void enemySetWallProbe(EnemyWallProbe probe);
// Cambia la franja de profundidad, la pared diagonal (xTop = 0 -> sin pared) y
// el ancho del nivel. Llamar DESPUES de initEnemySpawn().
void setEnemyBounds(Enemy* e, s16 laneTop, s16 laneBottom,
                    s16 wallXTop, s16 wallXBottom, s16 levelW);
bool damageEnemy(Enemy* e, s16 dmg);
// (16/10) Desplazamiento en X de la vibracion del golpe: sumarlo a la X de
// pantalla en cada SPR_setPosition del soldier.
s16 enemyShakeX(const Enemy* e);
// (27/09) Llamar despues del golpe de una tortuga que lo MATO: lo lanza
// alejandolo de 'fromX' (el centro de la tortuga; si coinciden, hacia donde
// ella mira). 'special' = el especial, que lo lanza mas lejos.
void enemyDeathPush(Enemy* e, s16 fromX, s8 facing, bool special);
// (13/11) Dano del golpe del jugador a un foot soldier (1 normal; mata el especial y el giro alto;
// la patada voladora cuenta 3 por soldier). *knock = TRUE si despues de damageEnemy hay que
// llamar a enemyKnockdown (solo si sigue vivo, state HURT).
s16  enemyPlayerDamage(Enemy* e, const Player* p, bool* knock);
// (01/12) Tramo en que la patada voladora MATA DE UNA al soldier (la diagonal del 2-1, ver level2_1.c). Lo prende y
// lo apaga el nivel; arranca apagado y todos los demas niveles lo dejan asi.
void enemySetKickKills(bool on);
bool enemyKickKills(void);
void enemyKnockdown(Enemy* e, const Player* p);
// (08/11) La muerte vuela en arco (ver ENEMY_KILL_*) y la EXPLOSION (y su sonido)
// llega al caer: los que llaman a enemyDeathPush ya no tocan sfxBoom.
bool enemyCanBeHit(const Enemy* e);
// (18/11) Objetos lanzados por el jugador (parquimetro del 2-1, cartel del 4-1): matan al soldier
// que tocan AUNQUE este en HURT / con invencibilidad (sin esto lo atravesaban si lo acababan de golpear).
bool enemyCanBeKilledByProp(const Enemy* e);

// (28/10) SALTO DEL ESCALON. Cada hoja de soldier tiene como ULTIMA fila (4 cuadros) el salto con el
// que sube/baja el escalon (tools/gen_foot_ledge_jump.py): 0 parado, 1 inicio del salto, 2 en el
// aire (sube y baja), 3 aterrizaje. Devuelve el indice de esa fila para el tipo del soldier, o -1
// si la hoja cargada no la tiene (entonces el escalon se sigue "caminando"). Lo maneja stage_level.c.
#define ENEMY_LEDGE_ANIM_PURPLE   18
#define ENEMY_LEDGE_ANIM_YELLOW    15    // (09/11) antes 14 = golpeado, no un salto
#define ENEMY_LEDGE_ANIM_ORANGE    9
#define ENEMY_LEDGE_ANIM_GUN       9     // (09/11) antes 8 = golpeado (fusil y abanico)
#define ENEMY_LEDGE_ANIM_WHITE    14    // (09/11) antes 11 = golpeado (flinch_reel_sword), no un salto
#define ENEMY_LEDGE_ANIM_KNIFE    10     // (09/11) antes 9 = golpeado
#define ENEMY_LEDGE_ANIM_HAMMER    7    // (09/11) antes 6/7 apuntaba al cuadro de golpeado: ahora el salto del purple
#define ENEMY_LEDGE_ANIM_SPEAR     8
s16 enemyLedgeJumpAnim(const Enemy* e);
// (03/12) Pone la pose del salto del escalon (phase 0 parado, 1 inicio, 2 aire, 3 aterrizaje; up = SUBE a la
// plataforma: en el aire el cuadro de "subiendo", si no el de la fila del salto); FALSE si el tipo no la tiene.
bool enemyLedgeJumpPose(Enemy* e, u8 phase, bool up);
s16  getEnemyCenterX(const Enemy* e);
s16  getEnemyCenterY(const Enemy* e);

// Media anchura del CUERPO del enemigo (hurtbox) segun su tipo. Pasarla a
// playerAttackHitsBox para que los golpes de la tortuga conecten contra el
// cuerpo y no contra el borde transparente del frame.
s16  enemyBodyHalfW(const Enemy* e);
// Alto del cuerpo sobre los pies, segun el tipo (ENEMY_BODY_H_*).
s16  enemyBodyH(const Enemy* e);

// (02/10) Golpe de la tortuga contra la HURTBOX de este enemigo: la nueva del
// morado (ENEMY_HURT_*_PURPLE, franja de alto y corrida segun hacia donde
// mira) y la de siempre (media anchura + alto desde los pies) para el resto.
bool playerAttackHitsEnemy(const Player* p, const Enemy* e);
// (15/10) Golpe del enemigo a la tortuga: si le puede pegar y el golpe en si.
// Igual que playerCanBeHit + damagePlayer, salvo el salto con espadazo del
// blanco contra la patada voladora de la tortuga: ahi gana el blanco y le
// pega aunque este en el aire.
bool enemyCanHitPlayer(const Enemy* e, const Player* p);
void enemyDamagePlayer(const Enemy* e, Player* p);
// (15/12) El sonido del golpe de un soldier al CONECTAR con una tortuga (cuerpo a cuerpo): hit_turtles, y la cuchillada del cuchillo
// con la del arcade (knife_stab_sfx; LITE y MEGA5 la dejan en hit_turtles). Se llama justo antes de enemyDamagePlayer.
void enemyHitPlayerSfx(const Enemy* e);

// Intenta conectar el ataque en curso contra un jugador en (px, py) — coords
// de mundo, px = borde izquierdo del frame (misma grilla de 104px), py = pies.
// Devuelve TRUE una sola vez por swing (marca attackHit); el llamador aplica
// damagePlayer. Chequear playerCanBeHit ANTES de llamar, para no "gastar" el
// golpe contra un jugador invulnerable.
bool enemyTryHitPlayer(Enemy* e, s16 px, s16 py);

// Igual que enemyTryHitPlayer pero contra la hurtbox del cuerpo del jugador:
// el golpe conecta si el intervalo del ataque se SOLAPA con el cuerpo real
// (media anchura 'targetHalfW' = PLAYER_BODY_HALF_W), no sólo si toca el
// punto central. Con halfW = 0 es idéntica a enemyTryHitPlayer.
bool enemyTryHitPlayerBox(Enemy* e, s16 px, s16 py, s16 targetHalfW);

// ---------------------------------------------------------------------------
// Sistema de shurikens (proyectiles del foot soldier naranja)
// ---------------------------------------------------------------------------
void shurikenInit(void);
void shurikenSpawn(s16 x, s16 y, s8 dir, u8 palette);
void shurikenUpdate(s16 camX);
void shurikenReleaseAll(void);
// Chequea colisión de todos los shurikens activos contra un jugador en (px, py)
// (centro del frame). Devuelve TRUE si alguno impactó (una sola vez por shuriken).
bool shurikenCheckHitPlayer(s16 px, s16 py, s16* hitX);
// (01/11) TRUE si el proyectil del ultimo impacto (shurikenCheckHitPlayer == TRUE)
// fue un shuriken o un cuchillo: pegan con damagePlayerLight (sin derribo).
bool shurikenLastHitLight(void);
// (15/12) El sonido del impacto del proyectil del ultimo shurikenCheckHitPlayer == TRUE: hit_turtles, y el CUCHILLO tirado con la
// cuchillada del arcade (0xA5, knife_stab_sfx; LITE y MEGA5 la dejan en hit_turtles). Reemplaza al XGM2_playPCMEx(hit_turtles...) del impacto.
void shurikenHitPlayerSfx(void);

// Rompe los shurikens activos alcanzados por la hitbox del ataque del jugador
// (playerAttackHits: misma geometría que contra los enemigos). El proyectil
// desaparece sin dañar al jugador. Devuelve TRUE si rompió alguno. Llamar por
// jugador y ANTES de shurikenCheckHitPlayer.
bool shurikenBreakByPlayerAttack(const Player* p);

// (06/10) Proyectiles de los foot soldiers con arma (mismo pool): las
// actualizan y chequean shurikenUpdate / shurikenCheckHitPlayer, asi que
// cualquier nivel que maneje shurikens ya los maneja. La bala no se puede
// romper; la lanza tirada si, como el shuriken.
void enemyBulletSpawn(s16 cx, s16 lane, s8 dir);
void enemySpearSpawn(s16 cx, s16 lane, s8 dir);

// (06/10) Hoja y ancho de celda de cada tipo (para los spawns de las escenas
// y el chequeo de VRAM antes de crear el sprite).
const SpriteDefinition* enemySheetDef(u8 type);
// (08/11) Paleta de PAL2 (foot soldiers). MEGA MODE: la del juego (la de las hojas).
// ARCADE MODE: los colores del arcade (la paleta de 16 colores sacada de la ROM).
const u16* enemySheetPalette(void);
// (10/12) 1-2: la PAL2 de los foot soldiers con 2 slots cambiados (4 -> blanco, 6 -> amarillo del artista) para April y las llamas nuevas
// (tools/pal_l12.py). showScene12 lo prende despues de clearScene; clearSceneEx lo apaga. Con COLOR MODE / dificultad ARCADE no cambia nada.
void enemySetFootPal12(bool on);
void enemySetFootIce(bool on);   // (20/12) nivel de nieve: el naranja (tira estrellas) pasa a CELESTE y tira bolas de nieve
s16 enemySpriteW(u8 type);

// ---------------------------------------------------------------------------
// BOOMERANG del foot soldier AMARILLO (29/09)
// ---------------------------------------------------------------------------
// Pool de MAX_BOOMERANGS. Lo lanza updateEnemyN (en el frame 6 del
// lanzamiento) y vuelve a la mano del que lo tiro; al tocarla el soldier lo
// ATRAPA (anim de lanzamiento del frame 3 al 0). Si le pega a una tortuga
// hace la anim [1] y desaparece; si una tortuga lo golpea (cuerpo a cuerpo,
// no con la patada voladora, igual que el shuriken) se rompe con la anim [2].
// Si el duenio muere, sigue de largo y se suelta al salir de camara.
//
// La escena llama boomerangStep una vez por frame, DESPUES de updateEnemyN.
// Dibuja con camX/camY (la Y de camara la pasa el nivel: el 2-1 tiene la
// suya, stage_level pasa stageCamY).
#define BOOM_EV_BROKE   1   // una tortuga rompio uno (SFX de golpe)
#define BOOM_EV_HIT     2   // uno le pego a una tortuga (ya aplico el dano)
void boomerangInit(void);

// ---------------------------------------------------------------------------
// VRAM de sprites (30/09)
// ---------------------------------------------------------------------------
// SPR_getLargestFreeVRAMBlock NO junta bloques libres vecinos: el asignador de
// SGDK (vram.c) los "empaqueta" recien cuando un VRAM_alloc falla en el bloque
// actual. Asi que preguntar el bloque mas grande antes de crear un sprite
// puede dar menos de lo que de verdad hay contiguo, y un spawn que espera esa
// respuesta se queda esperando para siempre (bug del sewer: la camara trabada
// en una oleada hasta que un misil del agua, al crearse, forzaba el empaque).
// sprVramFits responde bien: si el bloque no alcanza pero el total si,
// desfragmenta (SPR_defragVRAM, como SPR_addSpriteSafe) y vuelve a mirar.
// Como mucho una vez cada 30 frames. sprDefragLock != 0 la prohibe (sprites
// con VRAM puesta a mano apuntando a la de otro: la explosion de Baxter).
extern u8 sprDefragLock;
// (09/11) Sube cada vez que sprVramFits desfragmenta. La mudanza pide subir de golpe los tiles de
// todos los sprites movidos y alguna subida se puede perder: los sprites de un solo cuadro (que
// SGDK no vuelve a subir) los repone el nivel cuando cambia (skate: tablas y sombras).
extern u16 sprDefragCount;
// (13/12) Si no es NULL, sprVramFits lo llama justo despues de desfragmentar (antes del SPR_update del cuadro). Lo usa la
// perforadora de la nieve (snow_drill.c): 240 tiles que la mudanza vuelve a subir de a poco, y mientras tanto se veia basura.
extern void (*sprDefragHook)(void);
// (17/12) Pide que el SPR_update siguiente vuelva a subir los tiles del cuadro actual de un sprite (bit NEED_TILES_UPLOAD de
// sprite_eng.c). Repara un sprite de cuadro fijo cuya subida se perdio por la cola de DMA, SIN soltarlo y recrearlo (eso
// pedia VRAM de nuevo y hacia parpadear al sprite). NULL se ignora.
void sprReupload(Sprite* s);
// (20/12) SPR_update + tapa (solo en la tabla de sprites de ESTE cuadro) a los sprites que SGDK dibujaria con tiles que no son
// los suyos: (a) el PRIMER cuadro de un sprite nuevo cuando la cola de DMA del cuadro ya paso el tope (SGDK le pone el cuadro
// igual y no sube los tiles: se veia lo que habia antes en ese bloque de VRAM, casi siempre otro foot) y (b) hasta 30 cuadros
// despues de una desfragmentacion de sprVramFits, los mudados cuya subida no entro (el HUD con basura). El sprite sigue igual
// (estado, visibilidad, animacion): solo no se lo ve hasta que tiene sus tiles. sprHideCount cuenta cuantas veces tapo uno.
void sprUpdateSafe(void);
extern u16 sprHideCount;
// (12/10) TRUE en la Scene 6 (patinetas): la caminata usa la pose quieta.
extern bool enemySkateMode;
bool sprVramFits(u16 need);
// (27/11) Reserva de tiles (ver enemy.c). Quien la pone la saca; el que pide con ella puesta debe
// apartarla antes de preguntar por lo suyo.
extern u16 sprVramReserve;
u8   boomerangStep(Player** pls, u8 nPl, s16 camX, s16 camY);
void boomerangReleaseAll(void);

// ---------------------------------------------------------------------------
// DINAMITA del foot soldier MORADO (18/09)
// ---------------------------------------------------------------------------
// Es un ataque GUIONADO, no una habilidad de la IA: lo tira UNA sola vez el
// morado que se asoma por la escalera del 1-1, y siempre cae en el mismo
// punto. Por eso no hay pool: hay UN cartucho y UNA explosión, y el que los
// dispara es la escena (scenes.c), no updateEnemy.
//
// El vuelo copia la convención del salto del jugador: 'y' es la LANE (la
// profundidad, que interpola de la del que tira a la del punto de caída) y 'z'
// es una altura puramente VISUAL que se resta al dibujar. Así el cartucho pasa
// por delante/detrás de los sprites según su lane, como todo lo demás.
//
// La explosión es una sola, se crea al tocar el piso y se libera sola al
// terminar la animación: su VRAM (64 tiles) sólo está tomada esos 42 frames.
void tntInit(void);

// Tira el cartucho desde (x, y) — x = borde izquierdo del frame del que tira,
// y = su lane — hacia el punto FIJO (landX, landY). 'palette' es la línea del
// morado (PAL2): el tnt y la explosión comparten su paleta.
void tntLaunch(s16 x, s16 y, s8 dir, s16 landX, s16 landY, u8 palette);

// Un paso de vuelo/explosión. Devuelve TRUE el frame EXACTO en que toca el
// piso (para que la escena toque el SFX). Llamar una vez por frame.
bool tntUpdate(s16 camX);
// (19/09) Igual, pero con scroll VERTICAL. El 1-1 no lo tiene y usa la de
// arriba (que es esta con camY = 0); el 2-1 baja la esquina en diagonal y sin
// esto el cartucho y la explosion quedan clavados al mundo, no a la pantalla.
bool tntUpdateEx(s16 camX, s16 camY);

// TRUE mientras la explosión está en su ventana de daño. La escena la usa para
// castigar a los jugadores que estén dentro del radio.
bool tntBlastActive(void);
// Centro de la explosión (mundo). Sólo válido con tntBlastActive() == TRUE.
s16  tntBlastX(void);
s16  tntBlastY(void);
// TRUE si el CUERPO del jugador — centro (px), pies (py) y media anchura
// 'halfW' — se solapa con el radio de la explosión. Se mide contra el cuerpo y
// no contra el punto central porque el frame del jugador son 104px: parado al
// borde del estallido, el punto central quedaba fuera por 2px y no lo tocaba.
// Un jugador sólo puede comerse UN golpe por explosión: eso lo lleva la escena
// con su propia marca por jugador.
bool tntBlastHits(s16 px, s16 py, s16 halfW);

void tntReleaseAll(void);

// Geometría y tiempos (todo en píxeles de mundo y frames de 60 Hz).
#define TNT_FLIGHT_FRAMES     42   // duración del vuelo (0,7 s)
#define TNT_ARC_APEX          72   // altura extra del arco sobre la recta
#define TNT_HAND_Z            56   // altura de la mano sobre los pies del que tira
#define TNT_HAND_DX           74   // x de la mano dentro del frame (mirando a la derecha; 08/11: 54 + 20 de la celda nueva)
// (14/11) REBOTES: al tocar el piso el cartucho rebota levemente DOS veces (arco de TNT_BOUNCE1_APEX
// px en TNT_BOUNCE1_FRAMES cuadros, despues otro mas chico) siguiendo hacia donde iba, y recien
// entonces explota. El punto de explosion sigue siendo (landX, landY): el vuelo toca el piso
// TNT_BOUNCE1_DX + TNT_BOUNCE2_DX px antes y los rebotes lo llevan hasta ahi.
#define TNT_BOUNCE1_FRAMES    14
#define TNT_BOUNCE1_APEX      14
#define TNT_BOUNCE1_DX         5
#define TNT_BOUNCE2_FRAMES    10
#define TNT_BOUNCE2_APEX       6
#define TNT_BOUNCE2_DX         3
#define TNT_W                 24   // ancho/alto del sprite del cartucho
#define TNT_EXPLOSION_W       64   // ancho/alto del sprite de la explosión
#define TNT_EXPLOSION_FRAMES  42   // 7 frames x 6 ticks
// Ventana de daño: las primeras 3 poses (destello, bola y anillo) + la bola
// blanca. Después el hongo ya es humo y no lastima.
#define TNT_BLAST_DMG_FRAMES  24
// (20/11) Con la explosion de Baxter (128x128, el doble que la chica) el radio sube: X 40 -> 72, Y 26 -> 36.
#define TNT_BLAST_RADIUS_X    72   // media anchura del radio de daño
#define TNT_BLAST_RADIUS_Y    36   // media profundidad (lanes)
#define TNT_BLAST_DMG          2   // barras de vida que saca

// ---------------------------------------------------------------------------
// TAPA VOLADORA de la alcantarilla (19/09)
// ---------------------------------------------------------------------------
// El proyectil del morado que sale por la boca de tormenta. A diferencia del
// TNT no describe una parabola ni tiene punto de caida: es un TIRO RECTO por
// el eje X a la altura del pecho, que viaja hasta salir de camara y ahi se
// libera. Saca UNA barra al que toque.
//
// Convencion de coordenadas igual que el TNT:
//   x = X de mundo del CENTRO de la tapa
//   y = LANE (profundidad): la del que la tiro, y no cambia en todo el vuelo
//   z = altura VISUAL sobre el piso, constante (no cae)
//
// El pool es de LID_MAX. Con las bocas de tormenta separadas como estan, en la
// practica nunca hay mas de una en el aire; el pool es para no depender de eso
// (y cada tapa cuesta 12 tiles de VRAM de sprites, asi que tampoco conviene
// agrandarlo por las dudas).
void lidInit(void);

// Tira la tapa desde (x, y): x = borde izquierdo del frame del que tira,
// y = su lane. 'palette' es la linea del morado (PAL2): la tapa la comparte.
void lidLaunch(s16 x, s16 y, s8 dir, u8 palette);

// Un paso de vuelo de todas las tapas activas. Libera las que salieron de
// camara. Llamar una vez por frame.
void lidUpdate(s16 camX, s16 camY);

// TRUE si alguna tapa activa se solapa con el CUERPO del jugador -- centro
// (px), pies (py) y media anchura 'halfW'. Si outX no es NULL devuelve ahi la
// X de la tapa que pego, para el retroceso. La tapa NO se consume: sigue de
// largo como en el arcade; de que un jugador no se coma dos golpes seguidos
// se encarga la invencibilidad de playerCanBeHit().
bool lidHits(s16 px, s16 py, s16 halfW, s16* outX);

// (23/09) Golpe CUERPO A CUERPO del jugador sobre una tapa en vuelo: la tapa
// invierte su direccion en X y pasa a ser de las tortugas (deja de pegarles y
// empieza a barrer soldiers). La patada voladora NO la devuelve. playerIdx es
// el numero de jugador, para el puntaje si la tapa termina matando a alguien.
// Devuelve TRUE si devolvio alguna (para el SFX).
bool lidReflectByPlayerAttack(const Player* p, s8 playerIdx);

// TRUE si una tapa DEVUELTA alcanza a este enemigo (centro ex, lane ey, media
// anchura halfW). Cada tapa golpea a cada enemigo una sola vez. El nivel le
// pasa el daño a damageEnemy: LID_ENEMY_DMG.
bool lidHitsEnemy(u16 enemyIdx, s16 ex, s16 ey, s16 halfW, s8* owner);
bool lidAnyActive(void);            // (10/12) hay alguna tapa en vuelo (la nieve saltea las tapas si no)
bool lidAnyFriendly(void);          // (26/11) hay alguna tapa devuelta en vuelo (para saltear el barrido de soldiers)

void lidReleaseAll(void);

#define LID_MAX            2   // tapas simultaneas en el aire
#define LID_W             32   // ancho del sprite (tapa_voladora.png)
#define LID_H             24   // alto
#define LID_SPEED          5   // px de mundo por frame
#define LID_HAND_Z        46   // altura de salida sobre los pies del que tira
#define LID_HAND_DX       66   // x de las manos dentro del frame (08/11: 46 + 20 de la celda nueva)
                               // (mirando a la derecha; espejado si dir < 0)
#define LID_HIT_HALF_W    13   // media anchura de la hitbox (el arte son 32px
                               // pero los bordes son la elipse en perspectiva)
#define LID_HIT_RADIUS_Y  20   // tolerancia de lane para conectar
#define LID_MARGIN        24   // px fuera de pantalla antes de liberarla
// (17/11) 2 -> 99: la tapa devuelta MATA de un golpe al soldier que alcanza, sea del color que sea
// (damageEnemy resta esta vida; ningun soldier llega a tanto).
#define LID_ENEMY_DMG     99   // vida que le saca a un soldier la tapa devuelta

// (25/11) Pool de enemigos COMPARTIDO por todos los niveles (solo corre uno a la vez).
// Antes cada nivel tenia su 'static Enemy enemies[MAX_ENEMIES]' (5 x 1136 B de BSS
// permanente = heap que se le restaba a MEM_alloc). Devuelve el pool puesto en cero.
Enemy* enemyPoolAcquire(void);
// (03/12) El mismo pool para LEER (NULL si el nivel en curso no lo pidio). enemyPoolLive/SetLive: ver cpu_ally.c / revivePlayer.
Enemy* enemyPool(void);
bool   enemyPoolLive(void);
void   enemyPoolSetLive(bool on);
// (09/12) Hay algun soldier del pool a la vista? (hurry.c: con enemigos en pantalla no sale el cartel HURRY UP!)
bool   enemyAnyOnScreen(s16 camX);

#endif

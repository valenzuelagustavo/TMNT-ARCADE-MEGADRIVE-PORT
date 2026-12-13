// =============================================================================
// chars.res — Sprites de los personajes jugables
// =============================================================================
// Las 4 tortugas ninja. Cada spritesheet contiene TODAS las animaciones del
// personaje en el orden definido por PlayerAnim en player.h (cada FILA del PNG
// es una animación; el frame es de 104x104px = 13x13 tiles):
//
//   Leo/Mike (sheets NUEVAS, 21 filas):           Raph/Don (sheets VIEJAS, 19-20
//   filas — quedaron "corridas" a propósito hasta que se rediseñen):
//
//   Fila 0  -> ANIM_IDLE
//   Fila 1  -> ANIM_IDLE2 (pose de espera, tras ~5s quieto)
//   Fila 2  -> ANIM_KICK
//   Fila 3  -> ANIM_ATTACK_1 (Combo 3 golpes)
//   Fila 4  -> ANIM_ATTACK_2
//   Fila 5  -> ANIM_ATTACK_3 (finalizador)
//   Fila 6  -> ANIM_JUMP
//   Fila 7  -> ANIM_JUMP_KICK
//   Fila 8  -> ANIM_WALK_FRONT
//   Fila 9  -> ANIM_WALK_BACK
//   Fila 10 -> ANIM_SPECIAL
//   Fila 11 -> ANIM_HIT_1
//   Fila 12 -> ANIM_HIT_2
//   Fila 13 -> ANIM_HIT_3
//   Fila 14 -> ANIM_GET_UP_1
//   Fila 15 -> ANIM_HIT_BEHIND_1
//   Fila 16 -> ANIM_HIT_BEHIND_2
//   Fila 17 -> ANIM_GET_UP_2
//   Fila 18 -> ANIM_HELD (4 frames: 0-2 agarrado, 3 = golpe en pleno agarre)
//   Fila 19 -> ANIM_WHIP_SHOCK (látigo del robot)
//   Fila 20 -> ANIM_KO (4 frames)
//   Fila 21 -> ANIM_MANHOLE (boca de tormenta)
//   Fila 22 -> ANIM_ATTACK_4      (solo hojas nuevas)
//   Fila 23 -> ANIM_JUMP_KICK_DIR (solo hojas nuevas)
//   Fila 24 -> ANIM_THROW         (solo hojas nuevas)
//   Fila 25 -> ANIM_MOUSER_BITE   (18/10, agregada a mano: Leo y Don)
//   Fila 26 -> ANIM_BURN          (18/10, agregada a mano: Leo y Don; el lanzallamas de Granitor)
//   Las filas a mano se encuadran con tools/fix_player_sheet_rows.py (grilla de
//   104, pies en la fila 95; los originales quedan en sprites/players/orig/).
//
// (09/10) Leo y Don usan las hojas NUEVAS (sprites/players/*_new_13x13.png,
// tools/gen_players_new.py desde los rips 50886_leo.png / 50888_don.png). Su
// paleta es la nueva de las tortugas y pasa a ser PAL1 en todo el juego (los
// niveles la toman de leo_player). Mike y Raph siguen con las hojas viejas.
// =============================================================================

SPRITE leo_player  "/sprites/players/leo_new_13x13.png"  13 13 FAST 10
// (20/10) Mike con la hoja nueva (tools/gen_players_new.py, rip 50887_mike.png)
SPRITE mike_player "/sprites/players/mike_new_13x13.png" 13 13 FAST 10
// (20/10) Raph con la hoja nueva (tools/gen_players_new.py, rip 50923_RAPH.png)
SPRITE raph_player "/sprites/players/raph_new_13x13.png" 13 13 FAST 10
// (26/10) SLASH (personaje secreto, secuencia A B A C A B B en el menu: 1 jugador).
// tools/gen_slash_sheet.py: una fila por PlayerAnim, paleta de las tortugas.
// (10/11) RESTAURADO: player.c lo usa (PLAYER_CHAR_SLASH, playerSheetPalette).
// (27/11) slash_player QUITADO del ROM (se desactivo el truco de SLASH). El PNG queda en res/sprites/players/.
SPRITE don_player  "/sprites/players/don_new_13x13.png"  13 13 FAST 10
// (13/12) SPLINTER jugable (PRUEBA; tools/gen_splinter_sheet.py): la grilla de la hoja de Leo con las dos poses del artista (parado /
// patada, mas la parado acostado para el KO); la logica de golpes es la de Leo. Solo FULL (gen_lite_res.py lo saca de LITE y MEGA5).
SPRITE splinter_player "/sprites/players/splinter_13x13.png" 13 13 FAST 10
// (06/12) COLOR MODE = COMICS: las hojas del artista (Don, Raph, Mike; Leo la arma tools/gen_leo_comic_sheet.py) reindexadas
// por tools/gen_comic_sheets.py a UNA paleta para las cuatro (turtleToysPal en player.c). Nombres *_toys_* por historia.
// player.c / cut_scenes.c / cinematic_fire.c las eligen con playerSheetDef(); solo se leen con colorMode = TOYS.
SPRITE leo_player_toys  "/sprites/players/leo_toys_13x13.png"  13 13 FAST 10
SPRITE mike_player_toys "/sprites/players/mike_toys_13x13.png" 13 13 FAST 10
SPRITE raph_player_toys "/sprites/players/raph_toys_13x13.png" 13 13 FAST 10
SPRITE don_player_toys  "/sprites/players/don_toys_13x13.png"  13 13 FAST 10

// (18/10) Cartel "HIT BUTTONS" arriba de la tortuga cuando un foot soldier la
// agarra por la espalda (player.c, hitButtonsUpdate). 2 frames de 80x32 que
// se alternan a mano. Usa la paleta de las tortugas (PAL1): no lleva PALETTE.
// (10/11) RESTAURADO: player.c lo usa (hitButtonsUpdate).
SPRITE hit_buttons "/sprites/hit_buttons.png" 10 4 FAST 0

// (13/11) Sombra de la tortuga mientras salta (player.c, jumpShadowUpdate): 2 frames de 32x8
// (ovalo alargado), el frame se elige por altura. Usa la paleta de las tortugas (PAL1): no lleva PALETTE.
// (07/12) Una sola: la negra con tramado (indice 1 de PAL1, negro en todas las paletas), en TODOS los modos (jumpShadowDef).
// El ovalo gris que habia (sprite jump_shadow, indice 4) se saco de la ROM: su PNG (sprites/jump_shadow.png) queda porque
// tools/gen_player_toy_sheets.py genera jump_shadow_toys.png a partir de el.
SPRITE jump_shadow_toys "/sprites/jump_shadow_toys.png" 4 1 FAST 0

// (17/11) Globo "COWABUNGA!" del salto de alegria (player.c, playerCheerStart/Step). 104x48 = 13x6 tiles; el arte
// de Gustavo (cowabunga_baloon.png, 104x42) pasado por tools/gen_cowabunga_baloon.py a los INDICES de la paleta de las
// tortugas (PAL1), que es con la que se dibuja: no lleva PALETTE. La cola del globo queda a ~42 px del borde izquierdo.
SPRITE cowabunga_bubble "/sprites/cowabunga_baloon_pal1.png" 13 6 FAST 0

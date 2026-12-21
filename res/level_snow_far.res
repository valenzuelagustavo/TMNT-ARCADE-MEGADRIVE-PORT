// =============================================================================
// level_snow_far.res - Scene 3-1 (Central Park): el jefe y su utileria (FAR)
// =============================================================================
// (23/10, rama mapper) Separado de level_snow.res (NEAR): estos sprites solo
// los carga el motor de sprites (pasa por FAR_SAFE) y van comprimidos (FAST),
// asi pueden quedar mas alla de los 3 MB. Las paletas siempre quedan NEAR
// (rescomp las pone en .rodata_bin): tora.c las lee directo sin problema.
// Ver tools/mapper/README.md.
// =============================================================================
// El jefe TORA y su utileria (tools/gen_snow_boss.py, desde
// Tora_Boss.png, ice_ball.png y DISCO.png). Comparten UNA paleta: PAL3 (la
// cargan la lluvia de esferas, el disco y el jefe; el tractor, que tambien usa
// PAL3, nunca esta al mismo tiempo).
//   snow_tora       104x104, pies en el borde de abajo, mira a la derecha:
//                   0 camina (4) 1 espera la esfera / la lanza (2)
//                   2 golpe (2) 3 recibe un golpe (1) 4 muere (3)
//   snow_iceball    96x64: 0 la esfera, 1 rajada, 2-3 se rompe (pedazos, esquirlas)
//   snow_iceshadow  56x24: la sombra que avisa donde cae
//   snow_disco      56x48: la esfera que flota al final (3 cuadros; 11/12: arte nuevo del artista, mas chico)
//   snow_disco_sh   56x16: su sombra
//   snow_drill*     (11/12) la PERFORADORA de la que sale Tora (src/snow_drill.c, tools/gen_snow_drill.py, desde PERFURADORA.png)
// (19/12) PRUEBA: Tora, la esfera de hielo y su sombra al 90% (tools/scale_sprite_sheet.py, mismas celdas). Para volver: quitar el sufijo _s90 de estas 3 rutas.
SPRITE  snow_tora      "images/lvl_central_park/snow_tora_s90.png"      13 13 FAST 0
SPRITE  snow_iceball   "images/lvl_central_park/snow_iceball_s90.png"   12 8  FAST 0
SPRITE  snow_iceshadow "images/lvl_central_park/snow_iceshadow_s90.png" 7 3   FAST 0
SPRITE  snow_disco     "images/lvl_central_park/snow_disco.png"     7 6   FAST 0
SPRITE  snow_disco_sh  "images/lvl_central_park/snow_disco_sh.png"  7 2   FAST 0
SPRITE  snow_drill       "images/lvl_central_park/snow_drill.png"       10 24 FAST 0
SPRITE  snow_drill_door  "images/lvl_central_park/snow_drill_door.png"  5 10  FAST 0
SPRITE  snow_drill_inner "images/lvl_central_park/snow_drill_inner.png" 5 10  FAST 0
// (29/11) snow_1up 24x16: la carita de tortuga que sale del TACHO de basura al romperlo (+1 vida). Paleta de las
// tortugas (PAL1), igual que pizza_box: es selector_turtle_new_24x16_paleta_titulo.png (level_snow.c, trashUpdate).
SPRITE  snow_1up       "images/lvl_central_park/snow_1up.png"       3 2   FAST 0
// (24/10) El globo de Tora al entrar: "Time to put you on ice!" (96x32, PAL1
// como todos los globos). Armado por tools/gen_globos.py (COMPUESTOS).
SPRITE  tora_ice_bubble "sprites/tora_ice_baloon.png" 12 4 FAST 0
// (27/10) FROSTY, el muneco de nieve robot (tools/gen_frosty.py, desde
// frosty-sheet.png). Todo comparte UNA paleta (PAL3, la carga frosty.c). Hojas
// de una fila; el codigo elige el cuadro (medidas en src/frosty_art.h):
//   frosty_snow    40x64: 0 en el piso, 1 saltando, 2 sin nariz, 3 regenerandola (07/12: el muneco tambien dispara)
//   frosty_break   64x64: 0-2 se rompe el disfraz
//   frosty_bot     40x64: 0 piso, 1-2 salto, 3 golpeado, 4 muerto, 5 sin nariz, 6 regenera
//   frosty_missile 80x200: la nariz rotada, 5 filas = angulos 0/22,5/45/67,5/90 (nariz arriba-derecha), 2 cuadros por fila (sin fuego / con fuego); se espeja H/V
//   frosty_shadow  24x16
//   frosty_boom    la explosion de Baxter con la paleta de Frosty (como baxter_boom)
SPRITE  frosty_snow    "images/lvl_central_park/frosty_snow.png"    5 8 FAST 0
SPRITE  frosty_break   "images/lvl_central_park/frosty_break.png"   8 8 FAST 0
SPRITE  frosty_bot     "images/lvl_central_park/frosty_bot.png"     5 8 FAST 0
SPRITE  frosty_missile "images/lvl_central_park/frosty_missile.png" 5 5 FAST 0
SPRITE  frosty_shadow  "images/lvl_central_park/frosty_shadow.png"  3 2 FAST 0
SPRITE  frosty_boom    "images/lvl_central_park/frosty_boom.png"    8 8 FAST 0
// (27/11) Desde res/level_snow.res (lo NEAR paso de 3 MB): solo lo carga SPR_addSprite (level_snow.c), igual que snow_trator_l.
SPRITE  snow_trator_r  "images/lvl_central_park/snow_trator_r.png"  16 14 FAST 0 NONE TILE MEDIUM
// (30/11) Desde res/level_snow.res: los tiles del fondo streameado. Solo los lee stage_bg.c (tileCpu / slotAcquire),
// los dos con FAR_SAFE. El mapa (bg_snow_map) y las bandas siguen NEAR.
BIN     bg_snow_tiles  "images/lvl_central_park/bg_snow_tiles.bin" 2 2 0 NONE
// (17/12) Desde level_snow.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). igual que snow_trator_r: solo SPR_addSprite (level_snow.c).
SPRITE  snow_trator_l  "images/lvl_central_park/snow_trator_l.png"  16 14 FAST 0 NONE TILE MEDIUM
// (20/12) Foot soldier de HIELO (la nieve): la hoja del naranja (13x13 tiles, FAST 4, 18 filas) con la bola de nieve dibujada en la
// mano en los 2 primeros cuadros del tiro (el naranja trae el shuriken). Lo arma tools/gen_foot_ice.py. Se pide con enemySheetDef
// (enemy.c, footIce): solo SPR_addSprite, igual que el resto de lo FAR. Aca y no en enemies.res para que LITE (sin nieve) no la lleve.
SPRITE  foot_soldier_ice "sprites/soldiers/foot_soldier_ice.png" 13 13 FAST 4

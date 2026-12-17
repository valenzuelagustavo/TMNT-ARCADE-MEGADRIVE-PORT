// =============================================================================
// level_dojo_far.res - Scene 5-2 (Dojo): el jefe SHOGUN (FAR)
// =============================================================================
// (07/11) Separado de level_dojo.res (NEAR), igual que level_snow_far.res: estos
// sprites solo los carga el motor de sprites (pasa por FAR_SAFE) y van
// comprimidos (FAST), asi pueden quedar mas alla de los 4 MB. Las paletas
// quedan NEAR (rescomp las pone en .rodata_bin): shogun.c la lee directo.
// Ver tools/mapper/README.md.
// =============================================================================
// El SHOGUN (tools/gen_dojo_boss.py, desde res/images/lvl_dojo/SHOGUN.png).
// Todo comparte UNA paleta: PAL3 (la carga shogun.c mientras dura la pelea).
//   dojo_shogun    128x128, pies en el borde de abajo, centro de las piernas en
//                  x 30 (NO en el medio de la celda: ojo al espejar), mira a la
//                  derecha. Una fila por animacion:
//                    0 camina (4)   1 lanza: alzada / golpe (2)   2 golpeado (1)
//                    3 muere (3)    4 camina SIN cabeza (4)       5 lanza sin cabeza (2)
//                    6 golpeado sin cabeza (1)
//   dojo_head      56x48: 0 levita (calavera de frente / de nuca, el titileo),
//                  1 rueda (2), 2 sale volando con el pelo (2), 3 tirada (1)
//   dojo_head_sh   32x16: la sombra de la cabeza
//   dojo_boom      56x56: 3 explosiones (chica, media, grande)
SPRITE  dojo_shogun    "images/lvl_dojo/dojo_shogun.png"   16 16 FAST 0
SPRITE  dojo_head      "images/lvl_dojo/dojo_head.png"     7 6   FAST 0
SPRITE  dojo_head_sh   "images/lvl_dojo/dojo_head_sh.png"  4 2   FAST 0
// (08/11) dojo_boom_big 64x64 x8 cuadros x2 anims (arriba/abajo): la explosion grande de Granitor
// (tools/gen_dojo_boom_big.py) en la paleta del Shogun. Es la que usa la muerte.
SPRITE  dojo_boom_big  "images/lvl_dojo/dojo_boom_big.png" 8 8   FAST 0

// (07/11) El PORTA TIGRE (tools/gen_dojo_tiger.py, desde "PORTA TIGRE.png"). Todo
// en la paleta del fondo (PAL0; el parpadeo de color usa PAL3 por codigo).
//   dojo_tdoor    80x80  2 cuadros: la puerta con el tigre pintado (78x80, calza
//                        exacta con el arte en x 1319 / 1561, y 31)
//   dojo_tsil     64x64  silueta blanca / gris (el aviso)
//   dojo_tiger    104x72 anim 0 agazapado (mira a la IZQUIERDA), 1 salto, 2 corre
//                        (3 cuadros); pies = borde de abajo, centrado en X
//   dojo_tshadow  80x8   sombra del salto
//   dojo_tflame   16x24  3 llamas
SPRITE  dojo_tdoor     "images/lvl_dojo/dojo_tdoor.png"    10 10 FAST 0
SPRITE  dojo_tsil      "images/lvl_dojo/dojo_tsil.png"     8 8   FAST 0
SPRITE  dojo_tiger     "images/lvl_dojo/dojo_tiger.png"    13 9  FAST 0
SPRITE  dojo_tshadow   "images/lvl_dojo/dojo_tshadow.png"  10 1  FAST 0
SPRITE  dojo_tflame    "images/lvl_dojo/dojo_tflame.png"   2 3   FAST 0

// (27/11) El ESCORPION (tools/gen_dojo_scorpion.py, desde res/images/lvl_dojo/ESCORPIAO.png). Paleta propia (pal_scorpion,
// NEAR en level_dojo.res; dojo_scorpion.c la carga en PAL3 mientras dura la oleada). Mira a la DERECHA; cada celda trae su
// sombra y el centro de la sombra esta en el medio de la celda (pies = fila de abajo, centrado en X: se espeja sin correrse).
//   dojo_scorpion  176x112, una fila por animacion: 0 camina (2)   1 golpeado (1)   2 dispara (1)   3 latigazo con la cola (3)
//   dojo_scbullet  32x8    la bala
SPRITE  dojo_scorpion  "images/lvl_dojo/dojo_scorpion.png" 22 14 FAST 0
SPRITE  dojo_scbullet  "images/lvl_dojo/dojo_scbullet.png"  4 1  FAST 0
// (27/11) dojo_scboom 64x64 x8 cuadros x2 anims: la explosion grande de Granitor con la paleta del escorpion (tools/gen_dojo_scboom.py). Es la de su muerte.
SPRITE  dojo_scboom    "images/lvl_dojo/dojo_scboom.png"    8 8  FAST 0
// (30/11) Desde res/level_dojo.res: los tiles del fondo streameado. Solo los lee stage_bg.c (tileCpu / slotAcquire),
// los dos con FAR_SAFE. El mapa (bg_dojo_map) y las bandas siguen NEAR.
BIN     bg_dojo_tiles  "images/lvl_dojo/bg_dojo_tiles.bin"       2 2 0 NONE
// (17/12) Desde level_dojo.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). puerta secreta del dojo; solo SPR_addSprite (level_dojo.c).
SPRITE  dojo_exit_hole "images/lvl_dojo/dojo_exit_hole.png" 13 6 FAST 0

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
SPRITE  dojo_boom      "images/lvl_dojo/dojo_boom.png"     7 7   FAST 0

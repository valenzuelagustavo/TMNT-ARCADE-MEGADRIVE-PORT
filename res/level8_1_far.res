// =============================================================================
// level8_1_far.res - Scene 8 (Technodrome): el tubo de spray congelante (FAR)
// =============================================================================
// (25/10, rama mapper) Sin NEAR: solo los carga el motor de sprites y van
// comprimidos (FAST). Paleta: la del foot soldier blanco (PAL3, la del nivel).
// Ver techno_tubes.c y tools/gen_techno_tube.py (desde la hoja del arcade
// "Enemies - Robot Enemies").
//   techno_tube   8 cuadros 16x56: 0 disco, 1 disco abierto, 2-4 saliendo,
//                 5 entero, 6 entero disparando, 7 destruido. Cuadros a mano.
//   techno_spray  4 cuadros 64x64: la nube de spray (0/1 plena, 2/3 rala).
//   techno_bolt   (10/11) 2 cuadros 16x128: el rayo del pod de la pared (PAL3);
//                 de res/sprites/bolt_gen.png con tools/gen_techno_bolt.py.
//   techno_bolt_init (10/11) 2 cuadros 16x16: la PUNTA del rayo, va justo arriba del cuadro 0/1
//                 (res/sprites/bolt_init_gen.png, mismo script).
// =============================================================================
SPRITE  techno_tube   "images/lvl_8_techno/techno_tube.png"   2 7 FAST 0
SPRITE  techno_spray  "images/lvl_8_techno/techno_spray.png"  8 8 FAST 0
SPRITE  techno_bolt   "images/lvl_8_techno/techno_bolt.png"    2 16 FAST 0
SPRITE  techno_bolt_init "images/lvl_8_techno/techno_bolt_init.png" 2 2 FAST 0

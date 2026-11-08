// =============================================================================
// traag_res.res  Jefe de la Scene 8: el GENERAL TRAAG (27/09; 08/11 arcade)
// =============================================================================
// (08/11) Cuadros del ARCADE (tools/rip_arcade.py + tools/gen_traag_arcade.py)
// con la paleta de 16 colores de la hoja anterior (Ray Project). PAL3.
//   traag_boss      celdas de 160x112, pies en (80, 96), MIRA A LA DERECHA:
//                   0 parado · 1 agachado (entrada) · 2 camina (6) · 3 burla (3)
//                   4 dispara el misil (9) · 5 culatazo (4) · 6 golpeado (1)
//                   7 derrotado (0 amarillo, 1 montoncito). Todo a mano
//                   (traag.c lleva los tiempos del arcade).
//   traag_missil    80x16: el misil (2 frames, loop). Mira a la derecha.
//   traag_explosao  32x32: la explosion vieja (ya no se usa en traag.c)
// Se llama traag_res (y no traag) para que su .h no choque con src/traag.h.
// =============================================================================
SPRITE traag_boss     "sprites/traag_boss.png"     20 14 FAST 0
SPRITE traag_missil   "sprites/traag_missil.png"   10  2 FAST 4
SPRITE traag_explosao "sprites/traag_explosao.png"  4  4 FAST 0
// (21/10) La explosion del misil es baxter_boom (baxter_res.res) con su
// propia paleta en PAL2: ver traag.c.

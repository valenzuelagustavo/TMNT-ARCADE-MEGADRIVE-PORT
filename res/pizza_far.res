// =============================================================================
// pizza_far.res - La caja de pizza (la que rellena la vida), UNA sola para todos los niveles (12/11)
// =============================================================================
// pizza_box: 160x48 = 4 cuadros de 40x48 (0 cerrada, 1 abriendo, 2 abierta, 3 abierta con "ENERGY"
// subiendo). Esta indexada con la paleta de las tortugas (PAL1, la de leo_player), asi se dibuja con
// PAL1 en todos los niveles y no hace falta una copia por paleta de fondo. Sale de res/sprites/pizza.png
// (hoja de Gustavo: franja de colores arriba, cuadros sueltos) con tools/gen_pizza_box.py.
// Usos: street_2_1.c (2-1), level3_1.c (3-1), level4_1.c (4-1), level5_1.c (5-1), level7_1.c (7-1, 2 cajas).
// Reemplaza a l21_pizza, sewer_pizza, garage_pizza, fw_pizza y factory_pizza (hojas pasadas a
// res/sprites/_descartados/). FAR: solo la carga el motor de sprites (FAST).
// =============================================================================
SPRITE pizza_box "sprites/pizza_box.png" 5 6 FAST 0

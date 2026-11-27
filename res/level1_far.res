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

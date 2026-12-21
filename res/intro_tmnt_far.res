// =============================================================================
// intro_tmnt_far.res - sprites de la intro del arcade que van en la parte FAR de la ROM (30/11)
// =============================================================================
// La zona NEAR (los primeros 3 MB, lo que el codigo lee directo de la ROM) estaba al limite
// (check_mapper). Estos sprites solo los carga el motor de sprites (SPR_addSprite, FAST) y su paleta
// queda NEAR: salen de res/intro_tmnt.res sin tocar el arte. Ver tools/mapper/README.md.
// =============================================================================
// (30/11) Desde res/intro_tmnt.res: solo los carga SPR_addSprite (FAST); ninguno sube sus tiles a mano.
SPRITE intro_tapa    "images/intro_tmnt/genesis/intro_tapa.png"    8 4 FAST 0
// --- Escena A: nubes que cruzan el cielo por debajo de la luna, cada una en
//     su direccion. Paleta propia PAL2 (5 colores): la PAL0 de arriba ya
//     esta al limite de 16. Sprites estaticos (sin animacion, time 0). ---
SPRITE intro_nube_chica  "images/intro_tmnt/genesis/intro_nube_chica.png"  11 4 FAST 0
// --- Escena C: salto de las 4 tortugas. Hoja REDUCIDA: fila 6 (ANIM_JUMP)
//     frames 1..9 de cada personaje, recortados a 72x80 (9x10 tiles):
//     0..7 = vuelo, 8 = aterrizaje.
//     Filas: 0=Leo 1=Mike 2=Don 3=Raph (mismo orden que personajeSeleccionado).
//     time 0 = animacion manual desde el codigo. ---
SPRITE intro_turtles "images/intro_tmnt/genesis/intro_turtles.png" 9 10 FAST 0
// (17/12) Desde intro_tmnt.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). pantalla del titulo; solo VDP_loadTileSet / VDP_setTileMapEx con DMA o CPU (intro_arcade.c).
IMAGE  title_banner  "images/intro_tmnt/genesis/title_banner.png"  NONE
IMAGE  title_logo    "images/intro_tmnt/genesis/title_logo.png"    NONE
IMAGE  title_rest    "images/intro_tmnt/genesis/title_rest.png"    NONE

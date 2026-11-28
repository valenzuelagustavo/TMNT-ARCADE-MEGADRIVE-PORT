// =============================================================================
// intro.res — Gráficos de las escenas de introducción
// =============================================================================
// Contiene los sprites usados antes de llegar al menú principal:
//   - Intro SEGA (Rocksteady choca el logo)
//   - Intro KONAMI (src/konami_logo.c)
//   - Intro Arcade (agregar aquí cuando se implemente)
// =============================================================================

// --- Intro SEGA ---
SPRITE sega_logo_spr "sprites/logo_sega_14_5.png" 14 5 FAST 4
// (26/11) Logo con el efecto ola del golpe: 5 cuadros (0 = normal, 1..4 = S, E, G, A
// grandes). Lo arma tools/gen_sega_logo_wave.py desde images/title_scene/sega_logo_animated.png
// (rellena el alto de 49 a 56). Sin animacion automatica: scenes.c elige el cuadro.
SPRITE sega_logo_wave_spr "sprites/sega_logo_wave_gen.png" 15 7 FAST 0

// (26/11) Logo de SGDK con el resplandor (15 cuadros de 96x32 = 12x4 tiles; los pone
// a mano showPoweredByIntro, por eso FAST 0). Lo arma tools/gen_sgdk_logo_shine.py desde
// images/title_scene/sgdk_logo.png; usa la paleta del logo de SEGA.
SPRITE sgdk_logo_shine_spr "sprites/sgdk_logo_shine_gen.png" 12 4 FAST 0
// (27/11) QUITADO del ROM (la intro SEGA usa ahora rocksteady_boss, del juego): SPRITE rocksteady_spr "sprites/rocksteady_sprite.png" 11 11 FAST 10

// --- Intro KONAMI (14/10) ---
// Los arma tools/gen_konami_logo.py desde images/konami_logo/konami_logo_frames.png.
// Las dos imagenes son de 64 colores: el indice / 16 es la linea de paleta de
// cada tile (A: la pieza de arriba en PAL1; B: la de abajo en PAL2 y KONAMI en
// PAL0). Las paletas las pone el codigo (src/konami_logo_pal.h).
IMAGE  konami_logo_a "images/konami_logo/konami_logo_a.png" NONE ALL
IMAGE  konami_logo_b "images/konami_logo/konami_logo_b.png" NONE ALL
// La estrella (4 frames, a mano), la linea fina y la linea gruesa (PAL3).
SPRITE konami_star  "images/konami_logo/konami_star.png"  2 2 FAST 0
SPRITE konami_trail "images/konami_logo/konami_trail.png" 4 1 FAST 0
SPRITE konami_band  "images/konami_logo/konami_band.png"  4 2 FAST 0

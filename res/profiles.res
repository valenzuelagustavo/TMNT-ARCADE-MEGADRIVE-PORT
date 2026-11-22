// =============================================================================
// profiles.res - Escena de perfiles (SCENE_PROFILES, modo atracto)
// =============================================================================
// Pantalla que entra sola cuando el jugador deja la seleccion de cantidad de
// jugadores quieta 30 segundos: muestra el retrato de una tortuga al azar, sus
// datos al costado y su descripcion abajo (los dos textos se dibujan con la
// fuente arcade del proyecto, title_font, NO son imagenes).
//
// Los retratos son de 64x128 px = 8x16 tiles, un solo frame cada uno
// (time 0 -> sin animacion automatica). Van como SPRITE y no como IMAGE porque
// el retrato ENTRA deslizandose desde el borde derecho: un sprite se mueve
// pixel a pixel sin tocar el tilemap.
//
// (12/11) Los 4 comparten la paleta del selector (en PAL0). El indice 0 es transparente y
// no lo usa el arte -> no hay agujeros.
//
// COMENTARIOS EN ASCII PURO (rescomp lee los .res con Cp1252).
// =============================================================================

// (12/11) Un solo SPRITE de 4 cuadros (0 Leo, 1 Mike, 2 Don, 3 Raph) con los retratos del selector de
// personajes (images/profiles/profile_portraits.png, tools/gen_profile_portraits.py) y UNA paleta para
// los 4 (el codigo la carga en PAL0). Reemplaza a profile_leo/mike/don/raph (los PNG viejos, cada uno con
// su paleta, estan en images/profiles/_descartados/).
SPRITE profile_portraits "images/profiles/profile_portraits.png" 8 16 FAST 0

// (22/11) APRIL y SPLINTER (el arcade tambien tiene sus perfiles). Cada uno con SU paleta (el codigo la
// carga en PAL0 segun quien salga). profile_april: 2 cuadros (0 normal, 1 guino con corazon;
// tools/gen_profile_extra.py). Los textos estan en src/scene_profiles.c (transcriptos de april_data/april_bio
// y "splinter data"/splinter_bio).
SPRITE profile_april    "images/profiles/profile_april.png" 8 16 FAST 0
SPRITE profile_splinter "images/profiles/splinter.png" 8 16 FAST 0

// =============================================================================
// cut_city.res  (07/12) Paletas de la cutscene "la ciudad vuelve a la normalidad" (SCENE_CUT_CITY), NEAR
// =============================================================================
// Las arma tools/gen_city_thaw.py (3 paletas de 16 colores del VDP, 96 B: ciudad congelada / intermedia /
// descongelada). El codigo (cut_scenes.c, showCutCity) las copia con memcpy, asi que van en los primeros 3 MB
// (ver tools/mapper/README.md). Los tiles (35 KB por imagen) y el globo estan en cut_city_far.res.
// =============================================================================
NEAR

BIN     city_pal   "images/lvl_central_park/city/city_pal.bin" 2 2 0 NONE

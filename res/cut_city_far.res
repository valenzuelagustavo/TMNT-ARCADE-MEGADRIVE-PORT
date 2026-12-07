// =============================================================================
// cut_city_far.res  (07/12) Imagenes de la cutscene "la ciudad vuelve a la normalidad" (SCENE_CUT_CITY), FAR
// =============================================================================
// city_0 / city_1 / city_2 = ciudad congelada / intermedia / descongelada (40x28 tiles de 4 bpp, sin deduplicar, 35.840 B
// c/u). Son PLACEHOLDERS (01/02/03_snow.png de lvl_central_park): cuando llegue el arte del artista se reemplazan los PNG y se
// vuelve a correr tools/gen_city_thaw.py. No es NEAR para no gastar ~105 KB de los primeros 3 MB: showCutCity (cut_scenes.c)
// los lee tile por tile con FAR_SAFE y los copia directo al puerto del VDP (como tileCpu de stage_bg.c).
// cut_city_bubble = globo "Spring is here!" (8x4 tiles, FAST), lo arma tools/gen_globos_lang.py (EN_TEMPLATES) y
// tools/gen_lang_res.py lo cambia por el de es/pt.
// =============================================================================
BIN     city_0   "images/lvl_central_park/city/city_0.bin" 2 2 0 NONE
BIN     city_1   "images/lvl_central_park/city/city_1.bin" 2 2 0 NONE
BIN     city_2   "images/lvl_central_park/city/city_2.bin" 2 2 0 NONE

SPRITE  cut_city_bubble "sprites/spring_is_here_baloon.png" 8 4 FAST 0

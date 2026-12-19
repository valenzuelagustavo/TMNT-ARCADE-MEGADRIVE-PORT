// logo_morph.h (19/12) -- efecto GENESIS <-> MD del logo del menu de cantidad de jugadores (solo la FULL con selector de idioma).
// Ver logo_morph.c; los datos los arma tools/gen_logo_morph.py.
#ifndef LOGO_MORPH_H
#define LOGO_MORPH_H

#include <genesis.h>

// Crea los sprites (una palabra por vez: GENESIS en ingles, MD en espanol / portugues; hay que haber dibujado el fondo SIN palabra:
// title_menu_base / title_menu_base_md) y arranca la cuenta. Despues de SPR_initEx.
void logoMorphInit(void);
// Una vez por cuadro, antes de SPR_update().
void logoMorphUpdate(void);

#endif

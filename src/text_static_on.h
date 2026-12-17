// text_static_on.h (16/12) -- DENTRO de una tabla estatica (static const / de archivo), los textos de text.h tienen que ser
// constantes. En la FULL con selector (TMNT_MULTILANG) L3 es de tiempo de ejecucion, asi que alrededor de cada tabla con TXT_*
// se incluye este archivo (L3 pasa a ser el inicializador {en, es, pt} de un LStr) y despues text_static_off.h (vuelve el L3 de
// siempre). Los campos de esas tablas son LStr y se leen con LSTR(). En las demas ediciones LStr es un const char* y esto no
// hace nada. Se puede incluir muchas veces (sin guarda).
#include "text.h"
#if TMNT_MULTILANG
#undef  L3
#define L3(en, es, pt)  L3_STATIC(en, es, pt)
#endif

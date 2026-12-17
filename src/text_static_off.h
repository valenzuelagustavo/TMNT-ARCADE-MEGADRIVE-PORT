// text_static_off.h (16/12) -- ver text_static_on.h
#include "text.h"
#if TMNT_MULTILANG
#undef  L3
#define L3(en, es, pt)  L3_RUNTIME(en, es, pt)
#endif

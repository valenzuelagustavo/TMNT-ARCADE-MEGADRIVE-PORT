#ifndef LANG_RES_H
#define LANG_RES_H

// ---------------------------------------------------------------------------
// lang_res.h (16/12) -- imagenes / fuentes por IDIOMA en la FULL con selector (TMNT_MULTILANG)
// ---------------------------------------------------------------------------
// El simbolo de siempre (`pizza_time_bubble`) es el INGLES. res/lang_multi.res (generado por tools/gen_lang_multi_res.py) trae las
// otras versiones con sufijo: _es, _pt (globos, pantallas con texto), _md (arte "TURTLES MD": ES y PT) y _lat (fuentes con
// acentos: ES y PT). En el codigo, en lugar de `&sym` va `LRES(sym)` y en lugar de `sym.campo` va `LRES(sym)->campo` (es un puntero a
// la version del idioma elegido: gameLang). En las demas ediciones los macros son `&sym` y no cambia nada.
//   LRES    sym, sym_es, sym_pt      globos y pantallas traducidas
//   LRESMD  sym, sym_md              el titulo "TURTLES GENESIS" (ingles) / "TURTLES MD" (ES y PT)
//   LRESLAT sym, sym_lat             fuentes: las del ingles / las con acentos
// ---------------------------------------------------------------------------
#include "lang.h"

#if TMNT_MULTILANG
#include "lang_multi.h"
#define LRES(X)     (gameLang == LANG_ES ? &X##_es : (gameLang == LANG_PT ? &X##_pt : &X))
#define LRESMD(X)   (gameLang == LANG_EN ? &X : &X##_md)
#define LRESLAT(X)  (gameLang == LANG_EN ? &X : &X##_lat)
#else
#define LRES(X)     (&X)
#define LRESMD(X)   (&X)
#define LRESLAT(X)  (&X)
#endif

#endif // LANG_RES_H

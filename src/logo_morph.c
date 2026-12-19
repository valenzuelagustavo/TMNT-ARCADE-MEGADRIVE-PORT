// logo_morph.c (19/12) -- la palabra del logo del menu de cantidad de jugadores ("GENESIS" / "MD") se rompe en fragmentos, hacen un
// remolino y se arma la otra palabra, cada tanto (estilo logo de Street Fighter II SCE). 39 sprites de 8x16 (res/lang_multi.res: logo_shard);
// el fondo es title_menu_base / title_menu_base_md (el arte del menu sin la palabra). La cuenta esta en logo_morph_core.h.
// Solo existe en la edicion FULL con selector de idioma (TMNT_MULTILANG): es la que lleva las dos palabras.
#include "build_config.h"
#include "lang.h"

#if TMNT_MULTILANG

#include <genesis.h>
#include "lang_res.h"
#include "logo_morph.h"
#include "logo_morph_core.h"

#define LM_HOLD_FIRST   150     // cuadros quieta la palabra antes de la primera transicion
#define LM_HOLD_NEXT    170     // y entre una y otra (la transicion dura LM_T_END = 96)

static Sprite *lmSpr[LM_N];
static u8      lmWord;          // palabra en pantalla (0 GENESIS, 1 MD); en transicion: la de origen
static u8      lmMoving;
static u16     lmT;             // cuadros: en reposo cuenta hasta lmHold; en transicion 0..LM_T_END-1
static u16     lmHold;
static s16     lmYOff;          // el fondo MD tiene el logo 1 px mas arriba que el EN

static void lmPlace(const LMSlot *s, Sprite *spr, u8 from, u8 to, u8 t)
{
    s16 x, y;
    u8 fr;
    if (!lmCalc(s, from, to, t, &x, &y, &fr)) {
        SPR_setVisibility(spr, HIDDEN);
        return;
    }
    SPR_setVisibility(spr, VISIBLE);
    SPR_setFrame(spr, fr);
    SPR_setPosition(spr, x, (s16)(y + lmYOff));
}

static void lmRest(void)
{
    for (u8 k = 0; k < LM_N; k++) {
        const LMSlot *s = &lmSlot[k];
        if (!lmSpr[k]) continue;
        if (s->f[lmWord] == LM_NONE) {
            SPR_setVisibility(lmSpr[k], HIDDEN);
        } else {
            SPR_setVisibility(lmSpr[k], VISIBLE);
            SPR_setFrame(lmSpr[k], s->f[lmWord]);
            SPR_setPosition(lmSpr[k], s->x[lmWord], (s16)(s->y[lmWord] + lmYOff));
        }
    }
}

void logoMorphInit(void)
{
    lmWord = (gameLang == LANG_EN) ? 0 : 1;
    lmYOff = (gameLang == LANG_EN) ? 0 : -1;
    lmMoving = FALSE;
    lmT = 0;
    lmHold = LM_HOLD_FIRST;
    for (u8 k = 0; k < LM_N; k++)
        lmSpr[k] = SPR_addSprite(&logo_shard, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    lmRest();
}

void logoMorphUpdate(void)
{
    lmT++;
    if (!lmMoving) {
        if (lmT < lmHold) return;
        lmMoving = TRUE;
        lmT = 0;
    }
    const u8 from = lmWord, to = (u8)(1 - lmWord);
    if (lmT >= LM_T_END) {                  // llego: la palabra nueva queda quieta
        lmWord = to;
        lmMoving = FALSE;
        lmT = 0;
        lmHold = LM_HOLD_NEXT;
        lmRest();
        return;
    }
    for (u8 k = 0; k < LM_N; k++)
        if (lmSpr[k]) lmPlace(&lmSlot[k], lmSpr[k], from, to, (u8)lmT);
}

#endif // TMNT_MULTILANG

// =============================================================================
// level2_far.res - Rocksteady, parte FAR de la ROM (14/11)
// =============================================================================
// Sale de res/level2.res (ver los comentarios de la hoja alli): la zona NEAR (los primeros 3 MB,
// lo que el codigo lee directo de la ROM) estaba al limite y esta hoja (~50 KB) solo la carga el
// motor de sprites (SPR_addSpriteSafe, FAST), asi que puede ir en FAR. Su paleta (PAL3) se lee en
// scenes.c con FAR_SAFE y se copia a RAM. Paleta compartida con Bebop y April; indice 1 = negro.
// (03/10) Hoja GENERADA por tools/gen_rocksteady_sheet.py. 6 = ~10 fps (el timer 0 la dejaria
// congelada en el frame 0).
// =============================================================================
SPRITE rocksteady_boss "sprites/rocksteady_boss_gen.png" 13 13 FAST 6

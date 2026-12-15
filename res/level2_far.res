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
// (30/11) Desde res/level2.res: solo los carga SPR_addSprite (FAST); ninguno sube sus tiles a mano.
// April (rehén atada al fondo de la sala). Usa la paleta de las tortugas
// (PAL1): el PNG esta cuantizado sobre esa misma paleta indexada (4bpp).
// 64x64 = DOS frames de 32x64 lado a lado (2 cols de celdas 4x8 tiles).
// time = 12: animacion automatica (~5 fps, balanceo).
// (03/10) april.png pasa a ser la hoja NUEVA con la paleta compartida de los
// jefes (tools/gen_april_sheet.py -> april_gen.png, para el garage). Aca April
// esta desde el principio y PAL3 es del foot soldier blanco hasta Rocksteady,
// asi que se queda con la hoja de antes en PAL1 (april_l12.png).
// (15/10) april_l12.png sale ahora de "APRIL PALETA CHAMAS.png" (tools/
// gen_april_l12.py): la paleta del fuego y los foot soldiers, PAL2 en el 1-2.
// (15/12) April con el arte nuevo del artista, en PAL0 (la paleta de la sala): 2 frames de 40x72 (pies en la fila 63, columna 16, y
// debajo su sombra tramada). tools/gen_april_l12.py.
SPRITE april "sprites/april_l12.png" 5 9 FAST 12
// Globo de dialogo del jefe "SAY YOUR PRAYERS!" (96x32 = grilla 12x4 de celdas
// de 8px). Un solo frame (time = 0). Usa la paleta de las tortugas (PAL1),
// igual que attack_bubble del nivel 1: el PNG esta cuantizado sobre esa misma
// paleta indexada (sin PALETTE propia -> no gasta linea de paleta). Aparece
// ~2 tiles sobre Rocksteady apenas emerge de la capsula y desaparece con el
// mismo ciclo del globo "Attack!!" (solido -> parpadeo -> se suelta).
SPRITE say_your_prayers "sprites/say_your_prayers.png" 12 4 FAST 0
// Bala del disparo de Rocksteady: 48x16 = TRES frames de 16x16 (2x2 tiles),
// en una sola fila -> una animacion de 3 frames.
//   [0] tiro HORIZONTAL   [1] tiro HACIA ARRIBA (diagonal)   [2] IMPACTO
// time 0 -> SIN auto-animacion: el frame lo elige el codigo con SPR_setFrame
// segun para que se disparo la bala, y se cambia al [2] cuando pega. Si tuviera
// time > 0 las tres poses se alternarian solas, que no es lo que queremos.
// Paleta indexada con la del boss (PAL3), sin PALETTE propia.
// (03/10) Sale del rip nuevo de Rocksteady (tools/gen_rocksteady_sheet.py).
SPRITE boss_bullet "sprites/boss_bullet_gen.png" 2 2 FAST 0
// Shredder (cutscene de victoria del nivel 2): 432x240 = grilla 6x3 de celdas
// 72x80 (9x10 tiles). Indices de animacion: [0] Idle (1 frame, apenas sale de la
// capsula) [1] Walk (6 frames) [2] Rapto (3 frames: 0-1 toma a April, que va
// INCLUIDA en el sprite - por eso se libera el sprite propio de April -, y el
// frame 2 es la pose de salto que queda CONGELADA mientras Shredder vuela en
// arco hacia la ventana del extremo derecho). Tiene PALETA PROPIA que se carga
// en PAL3 cuando muere Rocksteady (PAL3[1] se fuerza blanco para el HUD: el PNG
// no usa el indice 1, igual que rocksteady_boss). El arte mira a la derecha
// (flip con SPR_setHFlip al caminar hacia April). FAST para sprites streameados
// por frame; time = 6 (~10 fps, igual que el jefe).
SPRITE shredder_lvl1 "sprites/shredder_lvl1.png" 9 10 FAST 6

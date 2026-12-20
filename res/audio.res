// =============================================================================
// audio.res — Todo el audio del juego
// =============================================================================
// REGLA: Toda la musica y SFX va UNICAMENTE aqui.
//        Nunca declarar audio en otros .res.
//
// Driver XGM2 (antes XGM): permite regular el volumen en tiempo real con
// XGM2_setFMVolume / XGM2_setPSGVolume (0..100). El XGM clasico no lo permite.
// En el codigo: XGM_startPlay -> XGM2_play, XGM_stopPlay -> XGM2_stop.
// =============================================================================

// --- Música ---
// (17/09, 2da pasada) FIRE! se queda en su version FM+PSG; FIGHT! pasa a la
// version CON SAMPLES.
//
// La "Fire con samples" DEJA MUDOS los canales PCM del juego: con ella sonando,
// un SFX disparado en CH2 (y en CH3) no sale por el DAC -- medido con un tono
// de 3,7 kHz: +24 dB sobre la musica con el tema viejo y CERO con el nuevo, 20
// segundos seguidos. La de Fight NO hace eso (probado en la pelea
// contra Rocksteady), asi que esa se usa.
//
// Aparte de eso, en las dos la bateria esta PITCHEADA: traen el mismo bloque
// PCM de 7690 bytes y le cambian la frecuencia de reproduccion con comandos de
// stream -- Fire 72 veces entre 11 valores distintos (12.713..32.000 Hz) y
// Fight 83 veces entre 16 (11.326..32.000 Hz). XGM2 toca PCM a UNA sola
// frecuencia fija (13,3 kHz, o 6,65 a media velocidad) y no puede representar
// eso, asi que los samples no suenan a la altura escrita. Para que suenen bien
// hay que exportarlos a UNA frecuencia fija y, si hacen falta varias alturas,
// usar una muestra distinta por altura.
// Ver DEVLOG, entradas del 17/09.
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

XGM2 music_sega      "musica_intro.vgm"
// (17/10) Tanda nueva de vgm: cada archivo se llama como su escenario.
// MUSIC_PACK_BEGIN (generado por tools/gen_music_pack.py desde tools/music_pack.txt: NO editar a mano)
XGM2 music_pack "music/fire prueba samples switch bank.vgm" "music/aprils room prueba samples switch bank.vgm" "music/03 - Choose Your Turtle.vgm" "music/02 - Character Profiles.vgm" "music/00 - SanSenpai Credit.vgm" "music/28 - Game Over.vgm" "music/27 - Continue.vgm" "music/07 - April is Kidnapped.vgm" "music/10 - The Sewers.vgm" "music/14 - Parking Garage - The Factory (Scene 3-2 & Scene 5-1).vgm" "music/15 - Highway Blockade (Scene 4-1).vgm" "music/16 - Highway Chaser.vgm" "music/17 - The Technodrome.vgm" "music/08 - Downtown.vgm" "music/19 - Scene Clear Theme 2.vgm" "music/21 - Thank You My Turtles (Cutscene).vgm" "music/15 - Spring is Here (Cutscene).vgm" "music/12 - Tonight I dine on Turtle Soup (Cutscene).vgm" "music/18 - It's Technodrome (Cutscene).vgm" "music/06 - Fight! (Boss Fight).vgm" "music/20 - VS. Krank.vgm" "music/22 - VS. Shredder.vgm" "music/24 - Shogun.vgm" "music/13 - Winter's Here (Scene 3-1).vgm" "music/25 - Epilogue.vgm" "music/26 - Turtle Boogie.vgm" "music/09 - Scene Clear Theme 1.vgm" "music/23 - Konami Logo.vgm" "music/29 - Enter Your Name.vgm" "music/30 - The Sewers (Mega Mode).vgm" "music/31 - Highway Chaser (Mega Mode).vgm"
// MUSIC_PACK_END
//PACK XGM2 music_level1    "music/04 - Fire.vgm"
//PACK XGM2 music_level2    "music/05 - April's Room.vgm"
//PACK XGM2 music_charselect "music/03 - Choose Your Turtle.vgm"
//PACK XGM2 music_profiles  "music/02 - Character Profiles.vgm"
//PACK XGM2 music_credits   "music/00 - SanSenpai Credit.vgm"
// (02/11) Jingle del GAME OVER (3,5 s, sin loop): src/gameover.c.
//PACK XGM2 music_gameover  "music/28 - Game Over.vgm"
// (02/11) Tema del CONTINUE (35 s, sin loop): suena durante la cuenta grande
// (un solo jugador), scenes.c contMusic.
//PACK XGM2 music_continue  "music/27 - Continue.vgm"
// (02/12) Tema de la CARGA DE INICIALES del score (hiscore.c, en loop de 17 s). Version nueva del musico
// ("28 - Enter Your Name"; en el proyecto es el 29: el 28 ya era el Game Over). Ultima pista del paquete.
//PACK XGM2 music_hiscore   "music/29 - Enter Your Name.vgm"
// (02/12) VERSIONES NUEVAS del musico (carpeta res/music/nuevas, ya copiadas sobre los archivos de abajo con el nombre de
// siempre): 00 SanSenpai (2,98 s), 10 Sewers, 17 Technodrome (ya no trae la bateria cruda: -480 KB de vgm), 20 VS. Krank
// (40,3 s, loop 38,3), 22 VS. Shredder (42,2 s, loop 37,2), 25 Epilogue (38,6 s), 26 Turtle Boogie (79,55 s), 27 Continue
// (35,9 s), 28 Game Over (3,9 s). Todas con muestras PCM de bateria (comandos de stream): el paquete XGM2 pasa de 287 a 255 KB.
//PACK XGM2 music_ending    "music/07 - April is Kidnapped.vgm"
// (12/10) Version con FM6 LIBRE (tools/vgm_free_fm6.py): el original usaba
// FM6 como canal FM y apagaba el DAC, y con eso la voz de la intro (PCM)
// salia muda. FM5 era una copia exacta del bajo de FM4: ahora FM5 hace lo que
// hacia FM6 y FM6 queda para el PCM. Si el artista cambia el vgm, volver a
// correr el script.
// (13/10) Voz DESACTIVADA por ahora (ver INTRO_VOICE en intro_arcade.c): se
// vuelve al vgm original. Para reactivarla, usar la linea comentada.
//PACK XGM2 music_intro_arcade "music/01 - Opening Demo.vgm"
// (18/11) PRUEBA: la intro CANTADA del arcade (res/music/title.wav) como PCM, a 13,3 kHz
// (el rate por defecto de XGM2). Lo arma tools/gen_title_pcm.py (recorta, filtra, normaliza y
// cuantiza a 8 bit). La usa src/intro_arcade.c con INTRO_TITLE_PCM 1; con 0 vuelve al vgm.
// (18/11) 2da prueba: en lugar de este PCM largo (163 KB, desactivado), el vgm con FM6 libre + las 3 voces
// sueltas de abajo (INTRO_VOICE 1 en intro_arcade.c; ~50 KB).
// (29/11) PRUEBA 3: el PCM cantado vuelve, ahora a 6650 Hz (83.712 B en ROM; a 13300 Hz eran 167 KB): lo regenera
// `python3 tools/gen_title_pcm.py 6650` (res/audio/originales_pre6650/intro_title_pcm_13300.wav es el de 13300 Hz). Suena en
// lugar del vgm "Opening Demo" en la intro y en la cinematica antes del 1-1 (INTRO_TITLE_PCM 1 en res/scenes.h, halfRate TRUE).
WAV intro_title_pcm "audio/intro_title_pcm.wav" XGM2 6650
//PACK XGM2 music_intro_arcade_vo "music/01b - Opening Demo (FM6 libre).vgm"
// XGM2 music_intro_arcade "music/01b - Opening Demo (FM6 libre).vgm"
//PACK XGM2 music_level3    "music/10 - The Sewers.vgm"
// (01/10) Temas del garage (Scene 4) y de la autopista (Scene 5).
//PACK XGM2 music_garage    "music/11 - Parking Garage - The Factory.vgm"
//PACK XGM2 music_freeway   "music/14 - Highway Blockade.vgm"

// (06/10) Highway Chaser (Scene 3-2): el skate del 6-1. 45,5 s con loop de
// 29,3 s; trae el bloque PCM de bateria pero no lo dispara (FM+PSG puro).
//PACK XGM2 music_skate     "music/16 - Highway Chaser.vgm"
// (06/10) The Technodrome (Scene 5): el 8-1 hasta que aparece Traag. 66,5 s
// con loop de 47 s. (18/11) OJO: la version nueva del tema (8/11, Sansenpai35) YA lleva muestras PCM de
// bateria: SDAT de 11.520 B (6 muestras) en el XGM2; los temas 15/17/06 y el resto de los de FM+PSG no.
// La sala de Shredder (9-1) sigue con el del jefe.
//PACK XGM2 music_technodrome "music/17 - The Technodrome.vgm"
// (18/11) PRUEBA A/B del audio corrupto al cambiar de BGM16 a 15/17 (reporte 0.5.6): el BGM16 es el unico de
// esos tres con muestras PCM de bateria dentro. Para probar el mismo tema SIN PCM (misma duracion y loop,
// sin la bateria: tools/vgm_strip_dac.py), comentar la linea de arriba y descomentar esta:
// XGM2 music_technodrome "music/_sin_usar/16 - The Technodrome (sin PCM).vgm"

// (24/09) Tema del Stage 2-1 (Downtown). 77,7 s con punto de loop a los 38,5 s
// (loop de 39,2 s), asi que con XGM2_setLoopNumber(-1) repite solo. Trae un
// bloque PCM de 7690 bytes (el mismo de bateria que los "con samples"), pero
// NUNCA lo dispara: 0 comandos de start de stream (0x95), solo setup. O sea
// que suena FM+PSG puro y no le pisa los canales PCM a los voice over.
//PACK XGM2 music_stage2_1  "music/08 - Downtown.vgm"

// (10/10) Declarados solo para el SOUND TEST de opciones (BGM13 y BGM16): por
// ahora ninguna escena los usa. 4,2 s y 5,6 s, sin loop, FM+PSG (traen el
// bloque PCM de bateria pero no lo disparan).
// (28/11) El musico lo renombro: "19 - Scene Clear Theme 2". Jingle de victoria (Sewer, garage, carretera, factory).
//PACK XGM2 music_scene_clear2    "music/19 - Scene Clear Theme 2.vgm"
// (28/11) Temas de cutscene (una pasada, ~2,6 s / 6,9 s / 6,6 s, sin loop):
//   thank you my turtles -> showCutSplinter (solo Mega Mode); spring is here -> pantalla de despues de Central Park
//   (provisoria, showPendingScene); turtle soup -> showCutShredderApril (Bebop, Rocksteady, Shredder y April atada).
//PACK XGM2 music_splinter_thanks "music/21 - Thank You My Turtles (Cutscene).vgm"
//PACK XGM2 music_spring         "music/15 - Spring is Here (Cutscene).vgm"
//PACK XGM2 music_turtle_soup    "music/12 - Tonight I dine on Turtle Soup (Cutscene).vgm"
// (17/10) "15 - It's Technodrome" es para una cinematica que todavia no
// existe: por ahora solo suena en el sound test.
//PACK XGM2 music_techno_cutscene "music/18 - It's Technodrome (Cutscene).vgm"

// Tema de TODOS los jefes. Arranca con la pelea y se mantiene hasta el final:
// el VGM trae punto de loop, asi que con XGM2_setLoopNumber(-1) repite solo.
// (09/10) Version final del artista: "06 - Fight! (Boss Theme).vgm", 40,4 s
// con loop de 31,1 s, FM+PSG puro (sin bloque PCM). Reemplaza a la "Fight con
// samples (Prueba Gus)", que pitcheaba la bateria 82 veces entre 16
// frecuencias y en XGM2 sonaba rota (ver el comentario de arriba).
//PACK XGM2 music_boss      "music/06 - Fight!.vgm"
// (17/10) Temas propios de la sala final (level9_1.c): Krang y Shredder ya no
// usan music_boss. FM+PSG puro (sin bloques PCM). Medidos:
//   20 - VS. Krank     41,5 s, loop 38,3 s
//   22 - VS. Shredder  51,8 s, loop 37,2 s
//PACK XGM2 music_vs_krang    "music/20 - VS. Krank.vgm"
//PACK XGM2 music_vs_shredder "music/22 - VS. Shredder.vgm"
// (20/10) Pistas extra del sound test, se desbloquean con A B A C A B B en la
// pantalla de cantidad de jugadores (scenes.c, soundExtra).
//PACK XGM2 music_shogun   "music/24 - Shogun.vgm"
//PACK XGM2 music_winter   "music/13 - Winter's Here (Scene 3-1).vgm"

// (30/10) Los dos temas del final (src/ending.c), SIN punto de loop: suenan UNA vez
// (XGM2_setLoopNumber(0) ANTES del play) y la escena dura lo que el vgm:
//   25 - Epilogue       38,40 s  (1693440 muestras @ 44100 = 2304 cuadros NTSC / 1920 PAL)
//   26 - Turtle Boogie  79,45 s  (3503668 muestras @ 44100 = 4767 cuadros NTSC / 3973 PAL)
//PACK XGM2 music_epilogue      "music/25 - Epilogue.vgm"
//PACK XGM2 music_turtle_boogie "music/26 - Turtle Boogie.vgm"

// Jingle de nivel completado (4s, SIN punto de loop -> hay que reproducirlo con
// XGM2_setLoopNumber(0) ANTES del play, si no el driver lo repite). Declarado y
// listo para usar; todavia no esta enganchado a ninguna escena.
//PACK XGM2 music_scene_clear "music/09 - Scene Clear Theme 1.vgm"

// (14/10) Jingle del logo animado de KONAMI (2,5 s, SIN punto de loop: va con
// XGM2_setLoopNumber(0) antes del play). Lo toca src/konami_logo.c.
//PACK XGM2 music_konami "music/23 - Konami Logo.vgm"

// --- Efectos de Sonido ---
XGM2 golpe         "golpe.vgm"

// --- Voice over ---
// Grito del arranque del nivel ("Attack!!"). El WAV de origen es mono 8-bit a
// 11025 Hz; rescomp lo reconvierte a 8-bit SIGNED, lo resamplea al rate por
// defecto de XGM2 (13.3 kHz) y ajusta el tamano a un multiplo de 256 bytes.
// Se dispara con XGM2_playPCMEx sobre un canal PCM libre (CH2), asi la musica
// del nivel (CH1) sigue sonando por debajo. Sintaxis: WAV name file driver
// [out_rate] -> out_rate se omite = 13300 (hay que reproducirlo a rate normal).
WAV attack_vo "audio/6650/attack.wav" XGM2 6650
// (12/10) VOZ DE LA INTRO, cantada encima de music_intro_arcade (ver
// introVo[] en intro_arcade.c): "Teenage Mutant Ninja Turtles" (sola y con
// coro), "Heroes in a half shell" y "Turtle power!". Se declaran las de
// intro_voice/gen/, que arma tools/gen_intro_voice.py desde las originales:
// volumen normalizado (venian con picos de 15/128 y no se escuchaban) y
// comprimidas en el tiempo al tempo del vgm sin cambiar el tono. Si se
// cambian las originales, volver a correr el script.
// (13/10) DESACTIVADAS (no ocupan ROM): descomentar junto con INTRO_VOICE 1.
// (27/11) A 6650 Hz (halfRate) para ahorrar ~25 KB de ROM; los de 13300 Hz quedaron en res/audio/originales_pre6650/intro_voice_13300/ (python3 tools/gen_intro_voice.py 13300 los regenera).
// (18/11) ACTIVAS: samples nuevos de Gustavo (res/music/*.wav) -> tools/gen_intro_voice.py -> res/audio/intro_voice/
// (30/11) DESACTIVADAS otra vez: la intro canta con el PCM completo (intro_title_pcm, INTRO_TITLE_PCM 1) y las 3 voces
// sueltas ya no se usan (-25.344 B de ROM). Para volver: INTRO_VOICE 1 + INTRO_TITLE_PCM 0, descomentar estas 3 lineas
// y sumar de nuevo music_intro_arcade_vo a tools/music_pack.txt (y correr tools/gen_music_pack.py).
//WAV intro_vo_tmnt   "audio/intro_voice/tmnt.wav"   XGM2 6650
//WAV intro_vo_heroes "audio/intro_voice/heroes.wav" XGM2 6650
//WAV intro_vo_power  "audio/intro_voice/power.wav"  XGM2 6650
WAV scream_april "audio/6650/scream_april.wav" XGM2 6650
// (31/10) iron_ball.wav NUEVO (1,04 s, un golpe de metal con cola; el viejo era de 0,2 s): suena en
// cada pique de las bolas de la escalera del 1-1 y de las del ascensor del Technodrome (scenes.c,
// techno_hazards.c). El viejo queda como krang_drop_sfx: Krang lo seguia usando al caer del techo
// y no se le toca el sonido (krang.c).
//   iron_ball_sfx   1,04s  pico 94%  rms 22,4%  6.916 B
//   krang_drop_sfx  0,20s  pico 29%  rms 12,0%  1.330 B
WAV iron_ball_sfx "audio/6650/iron_ball.wav" XGM2 6650
WAV krang_drop_sfx "audio/6650/krang_drop.wav" XGM2 6650
// WAV attack_turtles "audio/attack_turtles.wav" XGM2
WAV hit_turtles "audio/6650/hit_turtles.wav" XGM2 6650
// (24/10) boss_hit sonaba muy bajo (pico 21,9%, rms 5,5%): ganancia x4,58
// hasta rms 25% con la rodilla suave tanh desde el 80% (toca el 0,3%).
//   boss_hit                0,167s  pico 94,1%  rms 25,0%
// El original queda como boss_hit_orig.wav.
WAV boss_hit "audio/6650/boss_hit.wav" XGM2 6650
// (01/10) Embestida de Rocksteady: el sonido de la CORRIDA hacia el logo de SEGA
// (musica_intro.vgm, no el golpe: es un tema XGM2 de FM y no se puede tocar
// encima de la musica del nivel). Renderizado a WAV con libgme (1.1 s, 8-bit 13300 Hz
// mono, normalizado) para tocarlo como PCM.
WAV rocksteady_charge_sfx "audio/6650/rocksteady_charge.wav" XGM2 6650
// (22/11) foot_soldier_explode pasa a la v2 de Gustavo (foot_soldier_explode_v2.wav; la anterior queda en
// audio/6650/foot_soldier_explode.wav). Mismo simbolo: suena en todo lo que usaba la explosion (sfxBoom y demas).
WAV foot_soldier_explode "audio/6650/foot_soldier_explode_v2.wav" XGM2 6650
// (22/11) Tanda de Gustavo (tools/gen_sfx_nov22.py: puntas recortadas, pico 96,9%, 6650 Hz):
//   refill_life    barrita de vida que se rellena en los titulos de nivel (scenes.c, titleHudStep)
//   hydrant_water  chorro de agua del hidrante roto (street_2_1.c, hydUpdate)
WAV refill_life_sfx   "audio/6650/refill_life.wav" XGM2 6650
WAV hydrant_water_sfx "audio/6650/hydrant_water.wav" XGM2 6650
// (27/11) little_mouse: chillido de las ratitas decorativas del sewer (level3_1.c, swRatsUpdate). tools/gen_sfx_nov22.py: 0,539 s -> recortado a 0,154 s (1.024 B en ROM) por espacio, pico 96,9%.
WAV little_mouse_sfx  "audio/6650/little_mouse.wav" XGM2 6650
// (27/11) mouser_landing: el Mouser que sale de un hueco del sewer toca el piso (baxter.c, RAT_FALL; solo los huecos de la cloaca).
WAV mouser_landing_sfx "audio/6650/mouser_landing.wav" XGM2 6650
// (27/11) wall_crack: la pared de la cloaca se raja antes de que salgan los Mouser (level3_1.c, swHoleStart). SINTETICO provisorio (tools/gen_wall_crack.py): 3 "tic", recortado a 0,231 s (1.536 B en ROM) por espacio.
WAV wall_crack_sfx "audio/6650/wall_crack.wav" XGM2 6650
// (27/11) flame_thrower: el chorro del lanzallamas de Granitor, varias veces seguidas durante la rafaga (granitor.c, GRAN_FIRE).
// Llego MONO 16-bit 13300 Hz de 1,31 s (pico 12%): tools/gen_sfx_nov22.py (el recorte y el pico estan abajo).
//   (27/11) recortado por espacio (ROM > 5 MB): 0,269 s, pico 42%, rms 21,8%, 1.792 B en ROM (antes 0,934 s, 6.400 B)
WAV flame_thrower_sfx "audio/6650/flame_thrower.wav" XGM2 6650
// (27/11) boss_hit_v2: el golpe a los jefes (Rocksteady, Bebop, Tora, Shogun, Granitor, Traag, Krang y Shredder); reemplaza
// a boss_hit en esos jefes (boss_hit sigue para el choque Bebop/Rocksteady, Baxter y el humo de la nieve).
// Llego MONO 16-bit 13300 Hz de 0,44 s (pico 14%): tools/gen_sfx_nov22.py, pico 96,9%; (27/11) recortado por espacio a 0,231 s (1.536 B en ROM; antes 2.048).
WAV boss_hit_v2_sfx "audio/6650/boss_hit_v2.wav" XGM2 6650
WAV drill_sfx "audio/6650/drill.wav" XGM2 6650
WAV electric_shock_sfx "audio/6650/electric_shock.wav" XGM2 6650
WAV capsule_door_sfx "audio/6650/capsule_door.wav" XGM2 6650
// (26/11) Puertas de los ascensores del 1-1: el mismo sonido de capsule_door.wav (pico 4424/32767, el mas bajo de todos)
// con ganancia x5,9 (pico 26000, rms ~7600 como attack/lets_move). capsule_door_sfx queda igual para la capsula, la van y el 8-1.
WAV elevator_door_sfx "audio/6650/elevator_door.wav" XGM2 6650
// (04/12) ROM en espanol: gen_lang_res.py cambia esta ruta por audio/6650/es/recen_su_plegaria.wav (tools/gen_voice_es.py).
WAV say_your_p_sfx "audio/6650/say_your_p.wav" XGM2 6650
WAV shredder_laugh_sfx "audio/6650/shredder_laugh.wav" XGM2 6650

// (06/10) Sala final (9-1). Sacados del remake de PC (tmntarcadehd) y pasados
// a la convencion de la casa: MONO, 8-bit, 11025 Hz, puntas recortadas y
// normalizados a pico 96,9%.
//   krang_speech_vo    1,92 s  la cabeza de Krang al escaparse del cuerpo
//   shredder_death_vo  3,11 s  el grito de Shredder al caer
WAV krang_speech_vo    "audio/6650/krang_speech.wav" XGM2 6650
WAV shredder_death_vo  "audio/6650/shredder_death.wav" XGM2 6650

// Voice over de la cinematica de rescate (SCENE_CINEMATIC_FIRE, escena A,
// globos "Fire!!" / "Hang on, April") y del arranque de la 2da parte del
// nivel 1 (SCENE_LEVEL2, "April's Room") y del robot del latigo (final de
// la 1ra parte). Origen: WAV estereo 48000 Hz, convertidos a mono 11025 Hz
// 8-bit (misma convencion que el resto de esta seccion) antes de pasarlos
// por rescomp.
WAV fire_vo "audio/6650/fire.wav" XGM2 6650
WAV hang_on_april_vo "audio/6650/hang_on_april.wav" XGM2 6650
WAV robot_twip_sfx "audio/6650/robot_twip.wav" XGM2 6650
// (04/12) ROM en espanol: gen_lang_res.py cambia esta ruta por audio/6650/es/ayuda_april.wav (tools/gen_voice_es.py).
WAV help_me_april_vo "audio/6650/help_me_april.wav" XGM2 6650

// --- Tanda del 14/09 -------------------------------------------------------
// Los cinco llegaron como WAV ESTEREO 8-bit 48000 Hz y se convirtieron a la
// convencion de la casa: MONO, 8-bit, 11025 Hz, normalizados a pico ~97%
// (medido sobre los wav: pico ~100%, y el RMS sale del
// contenido). Medidos despues de convertir:
//   leo_raph_attack        0,33s  pico 96,9%  rms 31,8%   3.672 B
//   mike_don_attack        0,27s  pico 96,9%  rms 25,8%   3.032 B
//   cowabunga              1,22s  pico 96,9%  rms 24,5%  13.451 B
//   boss_scream_rocksteady 1,69s  pico 96,9%  rms 17,4%  18.633 B
//   lost_life_turtles      2,22s  pico 96,9%  rms 18,7%  24.476 B
// Los dos gruñidos de ataque quedan con RMS por encima de la banda de voz
// (20-24%) a proposito: son golpes cortos que tienen que cortar por encima de
// la musica, igual que hit_turtles (23,2%).
// (16/10) Los dos grunidos REEMPLAZADOS por los del arcade ("leo (raph)
// attack.wav" y "mike (don) attack.wav"): los de arriba quedaron en
// audio/reemplazados/. Los nuevos salen de tools/gen_sfx_arcade.py.
WAV leo_raph_attack_vo  "audio/6650/gen/leo_raph_attack.wav" XGM2 6650
WAV mike_don_attack_vo  "audio/6650/gen/mike_don_attack.wav" XGM2 6650
// (14/12) EL GOLPE DE CADA TORTUGA, el del arcade (solo FULL; LITE y MEGA5 siguen con los dos de arriba, que son los que tienen). En el
// port de PC (tmnt-port-1.0.5, turtle_attack_sounds_by_move) cada tortuga manda su comando de sonido: Leo 0x27 (A1, A2, la llave) y 0x2F
// (patada, A3, A4), Mike 0x3B, Don 0xA1, Raph 0xA0. Renderizados con tools/arcade_sfx/snd.c (placa de sonido emulada) y pasados por
// tools/gen_turtle_attack_sfx.py (6650 Hz, rms 27 %, rodilla tanh, multiplo de 256). Los originales: res/audio/arcade_attack_*.wav.
//   atk_leo1_vo 0,385 s 2.560 B | atk_leo3_vo 0,423 s 2.816 B | atk_mike_vo 0,693 s 4.608 B | atk_don_vo 0,423 s 2.816 B | atk_raph_vo 0,500 s 3.328 B
WAV atk_leo1_vo         "audio/6650/attack_leo1.wav" XGM2 6650
WAV atk_leo3_vo         "audio/6650/attack_leo3.wav" XGM2 6650
WAV atk_mike_vo         "audio/6650/attack_mike.wav" XGM2 6650
WAV atk_don_vo          "audio/6650/attack_don.wav" XGM2 6650
WAV atk_raph_vo         "audio/6650/attack_raph.wav" XGM2 6650
// (15/12) LA CUCHILLADA DEL FOOT SOLDIER DEL CUCHILLO al impactar a una tortuga, la del arcade (solo FULL; LITE y MEGA5 siguen con hit_turtles).
// Port de PC (tmnt-port-1.0.5): turtle_hit manda turtle_hit_sounds[hit_sound >> 2] (ROM 01D556) y el "move" del cuchillo (enemy_knife_stab = 21 en
// enemy_attacks) da 0xA5. Renderizado con tools/arcade_sfx/snd.c y pasado por tools/gen_knife_stab_sfx.py (6650 Hz, rms 27 %, rodilla tanh,
// multiplo de 256). Original: res/audio/arcade_knife_stab.wav. 0,308 s 2.048 B
WAV knife_stab_sfx      "audio/6650/knife_stab.wav" XGM2 6650
// (15/12) Slash (cloaca, 3-1, src/slash_boss.c) al caer en la plataforma: "You're history, slimeballs!" (con el globo
// youre_history_bubble). Llego MONO float32 24000 Hz de 2,24 s (pico 106 %, recortado en el original; rms 21 % sobre la voz): mismo
// tratamiento que spring_is_here (tools/gen_youre_history_slimeballs.py: puntas recortadas, 6650 Hz, rms ~21 %, rodilla tanh desde
// el 60 % hasta pico 78 %). El original queda en res/audio/youre_history_slimeballs.wav.
//   youre_history_slimeballs_vo   2,06 s  13.685 muestras (13.824 B en ROM)  pico 77 %  rms 21 %
WAV youre_history_slimeballs_vo "audio/6650/youre_history_slimeballs.wav" XGM2 6650
WAV cowabunga_vo        "audio/6650/cowabunga.wav" XGM2 6650
WAV boss_scream_rocksteady_vo "audio/6650/boss_scream_rocksteady.wav" XGM2 6650
WAV lost_life_turtles_vo "audio/6650/lost_life_turtles.wav" XGM2 6650
// (25/11) "Shell shock!": suena cuando una tortuga pierde su ULTIMA vida (res/player.c, playerEnterKO). Llego MONO 16-bit
// 20000 Hz de 2,13 s (pico 64%, rms 14% sobre la voz): puntas recortadas, ganancia hasta rms ~21% con la rodilla suave
// tanh desde el 60% hasta pico 77% y 6650 Hz (tools/gen_shell_shock.py). El original queda en res/audio/shell_shock.wav.
WAV shell_shock_vo      "audio/6650/shell_shock.wav" XGM2 6650

// (24/09) Grito de Bebop, el jefe del 2-1. Llego como los otros (ESTEREO
// 8-bit 48000 Hz, 2,562 s) y se paso a la convencion de la casa: MONO, 8-bit,
// 11025 Hz, silencio de las puntas recortado y normalizado a pico 96,9%.
// Medido despues de convertir: 2,562 s  pico 96,9%  rms 19,6%  28.246 B.
// El original quedo como boss_scream_bebop_orig48k.wav.
WAV boss_scream_bebop_vo "audio/6650/boss_scream_bebop.wav" XGM2 6650

// --- Caida por la boca de tormenta (2-1, 20/09) ----------------------------
// "Duuuh, who put the light out". Llego como WAV ESTEREO 8-bit 48000 Hz de
// 1,308 s y se paso a la convencion de la casa: MONO, 8-bit, 11025 Hz,
// recortado el silencio de las puntas y normalizado a pico 96,9%.
// Medido despues de convertir:
//   who_put_the_light_out   1,301s  pico 96,9%  rms 21,4%  14.340 B
// El RMS cae justo en la banda de voz (20-24%), asi que se mezcla igual que
// el resto de los voice over (mismo criterio de mezcla).
// El original de 48k queda al lado como who_put_the_light_out_orig48k.wav.
// (05/12) ROM en espanol: gen_lang_res.py cambia la ruta de who_put_light_vo por audio/6650/es/caida_hueco.wav (tools/gen_voice_es.py).
WAV who_put_light_vo "audio/6650/who_put_the_light_out.wav" XGM2 6650

// --- TV de la vidriera (2-1, 27/09) ----------------------------------------
// Cuando se prende la tele: April pide ayuda y Shredder la interrumpe.
// * "Help me!" es la MISMA toma que help_me_april.wav (help_me.wav, el
//   original de 48k, correlaciona 0,99 con la ya convertida), asi que se
//   reusa help_me_april_vo y no se declara otra copia (1,28 s, rms 22,4%).
// * "Tonight I dine on turtle soup!" llego como WAV ESTEREO 8-bit 48000 Hz de
//   2,145 s. Convencion de la casa: MONO, 8-bit, 11025 Hz, puntas recortadas,
//   pico 96,9%. Normalizada al pico quedaba en rms 11,7% (unos pocos picos
//   muy por encima del resto), muy por debajo de la banda de voz: se le dio
//   ganancia hasta que el percentil 99,5 toco el techo y lo que pasaba del 80%
//   se redondeo con una rodilla suave (tanh; toca solo el 1,1% de las
//   muestras). Medido despues de convertir:
//   dinne_turtle            2,145s  pico 96,9%  rms 22,0%  23.649 B
// El original de 48k queda al lado como dinne_turtle_orig48k.wav.
// (11/10) REEMPLAZADA por una toma nueva (a la vieja le faltaba una palabra).
// Llego MONO 8-bit 11025 Hz de 3,08 s pero baja (pico 44,5%, rms 4,9%):
// puntas recortadas (10 ms antes / 20 ms despues de la voz) y ganancia x4,76
// hasta rms 22% con la rodilla suave tanh desde el 80% (toca el 1,2%).
//   dinne_turtle            2,765s  pico 96,9%  rms 22,0%  30.479 B
// La toma nueva sin procesar queda como dinne_turtle_orig.wav. La tele mide
// la fase de Shredder con sizeof(), asi que se adapta sola al largo nuevo.
// (04/12) ROM en espanol: gen_lang_res.py cambia esta ruta por audio/6650/es/cenare_tortuga.wav (tools/gen_voice_es.py).
WAV dinne_turtle_vo "audio/6650/dinne_turtle.wav" XGM2 6650

// --- Voice over del 2-1 (11/10) ----------------------------------------------
// Los cuatro llegaron MONO 8-bit 11025 Hz pero bajos (pico 39-48%, rms 7-9%).
// Mismo tratamiento que dinne_turtle: puntas recortadas, ganancia hasta
// rms 22% y rodilla tanh desde el 80%. Los originales: *_orig.wav.
//   pizza_time              0,931s  pico 93,9%  rms 22,0%  10.267 B
//   youre_dead_shell_brain  2,404s  pico 96,9%  rms 22,0%  26.508 B  (Bebop)
//   any_prettier            1,363s  pico 90,6%  rms 22,0%  15.031 B  (tortuga)
//   shut_your_mouth         2,034s  pico 96,9%  rms 22,0%  22.421 B  (Bebop)
// Van en CH3 con prioridad 15 (como la tele): en CH2 los cortarian los golpes.
// (06/12) ROM en espanol: gen_lang_res.py cambia youre_dead_vo por audio/6650/es/estas_muerto.wav y shut_your_mouth_vo por
// audio/6650/es/cuida_tu_boca_baboso.wav y any_prettier_vo por audio/6650/es/y_no_se_ponen.wav (tools/gen_voice_es.py). level2_1.c (dlgUpdate) deja el globo hasta que termina la voz.
WAV pizza_time_vo      "audio/6650/pizza_time.wav" XGM2 6650
WAV youre_dead_vo      "audio/6650/youre_dead_shell_brain.wav" XGM2 6650
WAV any_prettier_vo    "audio/6650/any_prettier.wav" XGM2 6650
WAV shut_your_mouth_vo "audio/6650/shut_your_mouth.wav" XGM2 6650

// --- Baxter Stockman, jefe de la Scene 3 (30/09) ----------------------------
// "I'm invincible!" al aparecer el jefe. Llego ya MONO 8-bit 11025 Hz (2,0 s)
// pero bajo: pico 43%, rms 7,8%. Se recorto la cola de silencio y se le dio
// ganancia (x2,79) hasta rms 22% (la banda de voz), redondeando lo que pasaba
// del 80% con la rodilla suave (tanh, toca el 0,8% de las muestras), igual
// que dinne_turtle. Medido despues de convertir:
//   im_invinsible_baxter    1,947s  pico 96,6%  rms 22,0%  21.469 B
// El original queda al lado como im_invinsible_baxter_orig.wav.
// WAV im_invinsible_baxter_vo "audio/im_invinsible_baxter.wav" XGM2

// --- SFX del arcade (16/10) -------------------------------------------------
// Llegaron ESTEREO 8-bit 44100/48000 Hz con los nombres del rip ("1 up.wav",
// "hydrant.wav", ...; quedan tal cual en audio/). tools/gen_sfx_arcade.py los
// pasa a la convencion de la casa (MONO, 8-bit, 11025 Hz, puntas recortadas,
// pico 96,9%; los que quedaban por debajo de rms 18% suben hasta ahi con la
// rodilla tanh) y los deja en audio/gen/. Medidos despues de convertir:
//   hit_foot        0,302s  rms 30,9%   golpe a un foot soldier / rock soldier
//   mouser_hit      0,272s  rms 26,3%   golpe a un Mouser o al robot del latigo
//   shuriken_throw  0,135s  rms 18,0%   un foot tira shuriken o cuchillo
//   window_broken   0,736s  rms 22,3%   foot entrando por una ventana (2-1)
//   hydrant         1,355s  rms 17,9%   se rompe un hidrante (2-1)
//   car             1,829s  rms 33,5%   sale el auto del garage (4-1)
//   one_up          1,039s  rms 24,2%   vida extra
//   pause           0,640s  rms 22,1%   pausa
// Canales: los golpes en CH2 (como hit_turtles), el resto en CH3. CH1 sigue
// reservado a las voces.
WAV hit_foot_sfx       "audio/6650/gen/hit_foot.wav" XGM2 6650
WAV mouser_hit_sfx     "audio/6650/gen/mouser_hit.wav" XGM2 6650
// (23/10) Golpe a BAXTER (la mosca, Scene 3): baxter_hit.wav del artista, ya
// MONO 8-bit 11025 Hz; puntas recortadas y normalizado a pico 96,9% (llego
// con pico 58%). El original queda al lado como baxter_hit_orig.wav.
WAV baxter_hit_sfx     "audio/6650/baxter_hit.wav" XGM2 6650
WAV shuriken_throw_sfx "audio/6650/gen/shuriken_throw.wav" XGM2 6650
WAV window_broken_sfx  "audio/6650/gen/window_broken.wav" XGM2 6650
WAV hydrant_sfx        "audio/6650/gen/hydrant.wav" XGM2 6650
WAV car_sfx            "audio/6650/gen/car.wav" XGM2 6650
WAV one_up_sfx         "audio/6650/gen/one_up.wav" XGM2 6650
WAV pause_sfx          "audio/6650/gen/pause.wav" XGM2 6650
//   jump_attack     0,116s  rms 40,2%   patada voladora de la tortuga
WAV jump_attack_sfx    "audio/6650/gen/jump_attack.wav" XGM2 6650
//   special_attack  0,329s  rms 34,4%   el especial de la tortuga (reemplaza al
//                                       "Attack!!" de attack_turtles ahi)
WAV special_attack_sfx "audio/6650/gen/special_attack.wav" XGM2 6650
// (16/10) Robot del latigo, pizza y electrocucion de las tortugas:
//   rodney_lasso    0,440s  rms 29,3%   el robot tira el latigo
//   rodney_shoot    0,456s  rms 21,1%   el robot dispara el laser
//   rodney_stop     0,161s  rms 34,4%   el robot frena (derrape) y se da vuelta
//   get_pizza       0,620s  rms 27,4%   una tortuga agarra la pizza
//   shock_pain      0,693s  rms 28,3%   una tortuga electrocutada (CH1: es voz)
WAV rodney_lasso_sfx   "audio/6650/gen/rodney_lasso.wav" XGM2 6650
WAV rodney_shoot_sfx   "audio/6650/gen/rodney_shoot.wav" XGM2 6650
WAV rodney_stop_sfx    "audio/6650/gen/rodney_stop.wav" XGM2 6650
WAV get_pizza_sfx      "audio/6650/gen/get_pizza.wav" XGM2 6650
WAV shock_pain_vo      "audio/6650/gen/shock_pain.wav" XGM2 6650
// (14/11) Ametralladora (machinegun.wav de Gustavo, 0,56 s, 8 kHz): una vez por RAFAGA, la de Rocksteady,
// la de los foot soldiers de la pistola y la de los helicopteros del skate (src/sfx_mix.h, sfxMachinegun).
WAV machinegun_sfx "audio/6650/machinegun.wav" XGM2 6650
// (16/11) Disparo de Bebop (bebop_gun.wav de Gustavo: llego ESTEREO 8 bit 48 kHz, 0,572 s): una vez por ronda de 3 aros (bebop.c, sfxBebopGun).
WAV bebop_gun_sfx "audio/6650/bebop_gun.wav" XGM2 6650
// (14/11) "Crush the turtles!" de Traag, cada tanto durante su pelea (src/level8_1.c). El WAV de Gustavo
// (res/audio/crush_the_turtles.wav) dura 117 s: la frase es el primer segundo, despues hay ~115 s de
// silencio y un resto muy bajo al final. Se recorto la frase (0,96 s, con fade) y se paso a 6650 Hz
// con tools/gen_wav_6650.py (convert) a res/audio/6650/. El original queda sin tocar.
WAV crush_the_turtles_vo "audio/6650/crush_the_turtles.wav" XGM2 6650

// forzando ejecucion

// (18/10) Auto de los foot soldiers de la autopista (5-1) y ascensor del
// Technodrome (8-1). Llegaron MONO 8-bit 16000 Hz y bajos (pico 25% / 9%,
// rms 6% / 3%); tools/gen_sfx_arcade.py los pasa a la convencion de la casa
// en audio/gen/. Los originales quedan en audio/.
//   car_highway          0,960s  rms 24,0%   pasa el auto (CH3, una vez)
//   elevator_tecnodrome  8,015s  rms 32,9%   en LOOP (CH2) mientras baja el
//                                            ascensor; se corta al llegar
WAV car_highway_sfx         "audio/6650/gen/car_highway.wav" XGM2 6650
// (30/11) Motos de la autopista (5-1): efecto de motor SINTETICO provisorio (tools/gen_motorcycle_sfx.py), 1,45 s, rms 27 %,
// 6650 Hz. Suena una vez por tanda de motos, cuando entra la primera (level5_1.c, CH2 prio 13). Reportes de testers: las
// motos no tenian ningun sonido. Se puede reemplazar por una muestra real con el mismo nombre de archivo.
WAV motorcycle_sfx          "audio/6650/gen/motorcycle.wav" XGM2 6650
// (08/12) El choque de la camioneta del final del skate (cut_scenes.c, showCutVan): el comando 0x1A del arcade (efecto FM del Z80),
// renderizado con tools/arcade_sfx/snd.c desde la placa de sonido del port de PC; tools/gen_sfx_arcade.py -> audio/gen/van_crash.wav
// y de ahi a 6650 Hz (gen_wav_6650.convert). 3,14 s, 21 KB. LITE no lo lleva (gen_lite_res.py): encadena 3 explosiones de foot soldiers.
WAV van_crash_sfx           "audio/6650/gen/van_crash.wav" XGM2 6650
// (17/12) Rugido de la explosion del Technodrome del EPILOGO (ending.c, epxIntro): el audio de la grabacion del epilogo del arcade,
// 7,75 s (tools/gen_epilogue_boom.py), 51 KB. Suena una vez, a los 0,95 s de la intro. LITE no lo lleva (gen_lite_res.py): encadena
// tres explosiones de foot soldiers.
// (17/12) APAGADO: con esta muestra (51 KB, y va en NEAR porque la lee el Z80) mas el Fire alternativo, lo NEAR paso de 3 MB por 29,9 KB.
// Se vuelve a prender con EPX_ROAR 1 en src/ending.c cuando haya ~52 KB libres en NEAR.
//WAV epilogue_boom_sfx       "audio/6650/gen/epilogue_boom.wav" XGM2 6650
// (18/10) A MEDIA FRECUENCIA (6650 Hz, se toca con halfRate en level8_1.c):
// son 8 s en loop y a 13300 ocupaban 106 KB; con eso la ROM pasaba los 4 MB.
// (18/10) LOOP CORTO: 4 ciclos (1,617 s) de elevator_tecnodrome.wav con volumen
// parejo y el empalme fundido (tools/gen_elevator_loop.py), ya a 6650 Hz y con
// 42 x 256 muestras exactas (sin relleno de silencio en el loop). 10,5 KB en
// vez de 53,5 KB.
WAV elevator_tecnodrome_sfx "audio/gen/elevator_tecnodrome_loop.wav" XGM2 6650

// --- Tora, el jefe de Central Park (24/10) ----------------------------------
// "Time to put you on ice!" cuando entra a escena (con su globo). Llego MONO
// 8-bit 8000 Hz de 1,32 s (pico 73,4%, rms 10,3%). Convencion de la casa:
// puntas recortadas (10 ms antes / 20 ms despues de la voz), a 11025 Hz y
// ganancia x2,09 hasta rms 22% con la rodilla suave tanh desde el 80% (toca
// el 0,8%). Medido despues de convertir:
//   tora                    1,144s  pico 96,9%  rms 22,0%  12.613 B
// El original queda como tora_orig.wav.
WAV tora_vo "audio/6650/tora.wav" XGM2 6650
// (27/10) Cutscene de Splinter despues de la fabrica (SCENE_CUT_SPLINTER): "Thank you, my turtles!".
// WAV mono 8-bit a 8000 Hz (1,24 s): rescomp lo resamplea al rate de XGM2 como a los de 11025 Hz,
// la duracion no cambia. Ver cut_scenes.c.
// (05/12) ROM en espanol: gen_lang_res.py cambia la ruta de thank_you_vo por audio/6650/es/gracias_tortugas.wav (tools/gen_voice_es.py).
WAV thank_you_vo "audio/6650/thank_you_my_turtles.wav" XGM2 6650
// (27/10) Baxter al aparecer: "Yippee-I-Ay!". WAV mono 8-bit a 8000 Hz (1,2 s).
WAV yippee_vo "audio/6650/yeepi_a_yey.wav" XGM2 6650
// (28/10) Cutscene despues de The Sewer (Rocksteady): "Come and get'em" y "shell-brain".
// WAV mono 8-bit a 8000 Hz (0,76 s y 0,80 s). Ver cut_scenes.c.
// (05/12) ROM en espanol: gen_lang_res.py cambia la ruta de come_get_vo por audio/6650/es/ven_por_ella.wav (tools/gen_voice_es.py).
WAV come_get_vo   "audio/6650/come_and_get_them.wav" XGM2 6650
WAV shell_brain_vo "audio/6650/shell_brain.wav" XGM2 6650

// --- (30/10) Garage: la tortuga en la camioneta ------------------------------
// "Let's move it" (src/garage_van.c, junto con el globo lets_move_bubble).
// Llego MONO 8-bit 8000 Hz de 0,76 s, ya fuerte (rms 28%): se le bajo la
// ganancia a rms 22% como al resto de los VO (pico 79%), 6650 Hz.
//   lets_move_vo           0,760s  pico 79%  rms 22,0%  5.120 B
WAV lets_move_vo      "audio/6650/lets_move.wav" XGM2 6650
// (20/11) Skate: "Hang on, guys!" cuando las tortugas suben a la camioneta del final (level6_1.c, con el globo
// hang_on_guys_bubble). Llego MONO 16-bit 20000 Hz de 1,06 s (pico 65%, rms 17%): puntas recortadas (10 ms antes /
// 20 ms despues de la voz), ganancia hasta rms ~22% con la rodilla suave tanh desde el 80% y 6650 Hz. El original
// queda en res/audio/hang_on_guys.wav.
//   hang_on_guys_vo        0,931s  pico 78%  rms 20,5%
WAV hang_on_guys_vo   "audio/6650/hang_on_guys.wav" XGM2 6650
// (30/11) Fabrica (7-1): "We gotta save Splinter" al entrar al nivel (src/level7_1.c, con el globo
// we_got_to_save_splinter_bubble). Llego MONO 16-bit 20000 Hz de 1,28 s (pico 73%, rms 15%): mismo tratamiento que
// hang_on_guys (tools/gen_we_got_to_save_splinter.py: puntas recortadas, ganancia a rms ~21%, 6650 Hz). El original
// queda en res/audio/we_got_to_save_splinter.wav.
//   we_got_to_save_splinter_vo   1,274s  pico 73%  rms 21%  8.475 B
WAV we_got_to_save_splinter_vo "audio/6650/we_got_to_save_splinter.wav" XGM2 6650
// (23/11) Garage, Mega Mode: Baxter-mosca al entrar volando (src/baxter_fly.c, con el globo final_insult_bubble).
// Llego MONO 8-bit 11025 Hz de 1,73 s, muy bajo (pico 27%, rms 4,6%): puntas recortadas (10 ms antes / 20 ms despues),
// ganancia x3,2 con la rodilla suave tanh desde el 60% hasta pico 78% y rms 20,5% sobre la voz (14,5% contando los
// silencios del medio) y 6650 Hz. El original queda en res/audio/thats_final_insult_baxter.wav.
//   baxter_insult_vo       1,703s  pico 78%  rms 20,5% (voz)  11.520 B en ROM
WAV baxter_insult_vo  "audio/6650/thats_final_insult_baxter.wav" XGM2 6650
// (31/10) "I owe you one": April besa a la tortuga (cut_scenes.c, showCutKiss). Original 8 kHz,
// ganancia x0,794 hasta rms 22% (el nivel de los otros VO).
//   i_owe_you_vo           0,880s  pico 79%  rms 22,0%  5.852 B
// (04/12) ROM en espanol: gen_lang_res.py cambia esta ruta por audio/6650/es/tedebouna.wav (tools/gen_voice_es.py).
WAV i_owe_you_vo      "audio/6650/i_owe_you_one.wav" XGM2 6650
// (27/11) Cutscene del Technodrome: Leo dice "There it is" cuando sale su globo (cut_scenes.c, showCutTechnodrome).
// Llego MONO 16-bit 20000 Hz de 0,72 s (pico 63%, rms 20%): mismo tratamiento que shell_shock (tools/gen_there_is.py:
// puntas recortadas, 6650 Hz, rms ~21% sobre la voz, rodilla tanh desde el 60% hasta pico 78%). El original queda en
// res/audio/there_is.wav.
//   there_is_vo            0,577s  pico 64%  rms 21,0%  3.840 B en ROM (27/11: recortado 26 ms de cola muda por espacio; antes 4.096)
// (05/12) ROM en espanol: gen_lang_res.py cambia la ruta de there_is_vo por audio/6650/es/technodrome_vo.wav (tools/gen_voice_es.py).
WAV there_is_vo       "audio/6650/there_is.wav" XGM2 6650
// (14/12) Cutscene de la ciudad (despues de la nieve): "Spring is here!" cuando sale el globo (cut_scenes.c, showCutCity; solo FULL).
// Llego MONO float32 24000 Hz de 1,08 s (pico 68%, rms 16% sobre la voz): mismo tratamiento que there_is (tools/gen_spring_is_here.py:
// puntas recortadas, 6650 Hz, rms ~21% sobre la voz, rodilla tanh desde el 60% hasta pico 78%, largo a multiplo de 256). El original
// queda en res/audio/spring is here.wav.
//   spring_vo              0,808s  pico 76%  rms 21,0%  5.376 B en ROM
WAV spring_vo         "audio/6650/spring_is_here.wav" XGM2 6650

// --- (11/12) Reporte de testers: "missing SFX" -----------------------------------------------------------------------------
// Tres efectos SINTETIZADOS provisorios (tools/gen_sfx_tester.py: MONO 16 bit 6650 Hz, multiplos de 256 muestras). Se
// reemplazan por muestras reales con solo cambiar el .wav (mismo nombre).
//   missile_launch  0,50 s  3.328 B  el misil de la nariz de un snowman (frosty.c, misLaunch; 3-1)
//   slash_swing     0,19 s  1.280 B  el tajo de la lanza de Shogun (shogun.c, SHOGUN_ATTACK; dojo)
//   (gun_cock: el "clic-CLAC" sintetizado de Traag se REEMPLAZO el 12/12 por traag_taunt, abajo)
// LITE no lleva la nieve ni el dojo: missile_launch y slash_swing se sacan ahi (gen_lite_res.py).
WAV missile_launch_sfx "audio/6650/missile_launch.wav" XGM2 6650
WAV slash_swing_sfx    "audio/6650/slash_swing.wav"    XGM2 6650
WAV traag_taunt_sfx     "audio/6650/traag_taunt.wav"    XGM2 6650
// (12/12) Gesto de Traag (traag.c, TRAAG_TAUNT; 6-1): el sonido REAL del arcade, no sintetizado. En el port de PC (tmnt-port-1.0.5,
// rock_soldier_technodrome_taunt_start) ese gesto manda el comando de sonido 0xA6 (voz + nota que cae + trino); lo renderiza
// tools/arcade_sfx/snd.c con la placa de sonido emulada y tools/gen_traag_taunt_sfx.py lo pasa a 6650 Hz: 0,50 s, 3.328 B en la ROM (muestras de 8 bit).

// (11/12) Rugido del tigre del dojo (src/dojo_tiger.c: cada salto/embestida y la muerte). SFX de Gustavo: res/audio/voice_over_es/tiger.wav
// (MONO 8 bit 8000 Hz, 0,77 s, pico 53%); tools/gen_tiger_sfx.py -> audio/6650/tiger.wav (puntas recortadas, rms 27%, 6650 Hz): 5.120 B.
// LITE no lleva el dojo: se saca ahi (gen_lite_res.py).
WAV tiger_sfx "audio/6650/tiger.wav" XGM2 6650

// (11/12) Puertas de madera del dojo (src/dojo_props.c): corrediza japonesa, sintetizada (tools/gen_sfx_tester.py, 0,31 s, 2.048 B).
// Reemplaza al elevator_door_sfx (metalico) que sonaba ahi. LITE no lleva el dojo: se saca ahi (gen_lite_res.py).
WAV dojo_door_sfx "audio/6650/dojo_door_slide.wav" XGM2 6650

// (12/12) El rayo de la mano de Shredder (src/shredder_boss.c: la carga y el disparo): electric_shock con ganancia x2,9 (rms 22 %;
// el original sale con rms 7,6 % y casi no se oia). tools/gen_shredder_ray_sfx.py -> audio/6650/shredder_ray.wav: 7.680 B.
// LITE no lo lleva: usa electric_shock_sfx (alias en src/audio.h y gen_lite_res.py).
WAV shredder_ray_sfx "audio/6650/shredder_ray.wav" XGM2 6650

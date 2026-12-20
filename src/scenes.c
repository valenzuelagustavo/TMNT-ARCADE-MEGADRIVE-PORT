#include "cpu_ally.h"       // (03/12) co-op CPU
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "logo_morph.h"    // (19/12) GENESIS <-> MD: la palabra del logo del menu de jugadores se rompe y se arma la otra
#include "heap_guard.h"      // (26/11) repara el fin del heap si la pila lo piso
#include "scenes.h"
#include "cpu_meter.h"   // (25/11) medidor de CPU de la build de testers
#include "font_default.h"   // (23/11) FONT_DEFAULT_LOAD
#include "build_config.h"   // (01/11) TMNT_FULL / TMNT_LITE
#include "text.h"           // (29/11) textos en ingles / espanol / portugues (TMNT_LANG)
#include "idle_missile.h"   // (14/10) modo ARCADE: el misil al que se queda quieto
#include "hurry.h"           // (06/12) cartel HURRY UP! (todos los niveles)
#include "player_badge.h"   // (12/11) globo "nUP" + parpadeo al empezar el nivel
#include "intro.h"   // sega_logo_spr, sega_logo_wave_spr (27/11: Rocksteady ahora es rocksteady_boss, de level2_far.h)
#include "menus.h"   // title_menu_bg, title_cursor, char_select_bg/badge/head
#include "mode_select.h"   // (03/11) ms2_bg, ms2_banner, ms2_mega, ms2_arcade (rescomp; arte nuevo 25/11)
#include "level1.h"  // bg_level1 (IMAGE, 1376x224 — nivel completo), fire_tiles (TILESET, 8 frames de 64x64), hud_1p/hud_2p (SPRITE, 72x32, 4 anims), title_font, title_font_pal
#include "level2.h"  // bg_test (IMAGE, 440x192 — sala del nivel 2), smoke_tiles (TILESET, 8 frames de 64x64)
#include "audio.h"   // music_sega, golpe, music_level1, music_level2, music_boss, music_charselect, music_profiles, music_credits, music_ending
#include "player.h"  // sistema del jugador (incluye chars.h internamente)
#include "enemy.h"   // sistema de enemigos (incluye enemies.h → foot_soldier)
#include "fast_lerp.h"   // (10/12) lerpDiv16: la pared del sillon del 1-2 sin __mulsi3/__divsi3
#include "difficulty.h"  // (20/10) oleadas y jefes segun jugadores
#include "robot.h"   // robot del látigo (mini-jefe del final; robot_whip, whip_waves)
#include "hud.h"     // HUD compartido (marcos, retratos, barra de vida, puntaje)
#include "pause_menu.h" // pausa con START del control 1 + selector de niveles (26/09)
#include "boss_vo.h"     // (01/10) voz de entrada de los jefes antes del tema
#include "gameover.h"    // (02/11) CONTINUE grande y cartel de GAME OVER
#include "level2_far.h"    // (15/11) rocksteady_boss (silueta del titulo)
#include "enemies.h"        // (15/11) bebop_boss
#include "granitor_res.h"   // (15/11) granitor_boss
#if TMNT_FULL
#include "level_snow_far.h" // (15/11) snow_tora
#endif
#include "level1_far.h"    // (27/11) iron_ball (FAR)
#include "final_bosses.h"   // (15/11) shredder_boss
#include "rocksteady.h"  // jefe final del nivel 2 (cápsula del taladro; rocksteady_boss, boss_bullet)
#include "sfx_mix.h"
#include "stage_level.h"   // (14/11) stageShakeStep/Clear: vibracion de la llave contra la pantalla
#if TMNT_LITE
#define OPT_COLOR_MAX COLOR_MODE_EASTMAN  // (07/12) LITE: sin las hojas COMICS de las tortugas (COLOR MODE = MEGA / ARCADE / MIRAGE / EASTMAN-LAIRD)
#else
#define OPT_COLOR_MAX COLOR_MODE_TOYS     // (17/12) FULL: ... -> COMICS -> TOYS (las mismas hojas con los colores de los munecos)
#endif

// Compatibilidad entre versiones de SGDK (el macro cambió de nombre)
#ifndef IS_PAL_SYSTEM
#define IS_PAL_SYSTEM IS_PALSYSTEM
#endif

// ---------------------------------------------------------------------------
// Nivel 1 — constantes de cámara y mundo
// ---------------------------------------------------------------------------
#define LEVEL1_PIXEL_WIDTH   1376   // Ancho del fondo completo (172 tiles x 8px)
#define SCREEN_PIXEL_WIDTH   320    // Ancho visible de la MegaDrive
#define CAM_MAX_X            (LEVEL1_PIXEL_WIDTH - SCREEN_PIXEL_WIDTH)  // 1056
// Dead-zone derecha: medida sobre el borde IZQUIERDO del frame del jugador
// (el centro del personaje queda en +52). Con 120, el scroll arranca cuando
// el personaje pasa apenas la mitad de la pantalla (centro ~172 de 320).
#define CAM_DEAD_ZONE_RIGHT  120    // Player X pantalla > este valor → scroll derecha
#define CAM_DEAD_ZONE_LEFT    80    // Player X pantalla < este valor → scroll izquierda
// 2P: la cámara nunca avanza si va a dejar al jugador rezagado fuera de
// pantalla; su frame conserva como mínimo este margen desde el borde izquierdo
#define CAM_TRAIL_MARGIN       8
#define CAM_MAX_SPEED          4    // max pixels de scroll por frame (suaviza desbloqueo de cámara)

#define BG_PLANE_W           64     // Ancho del plano circular de fondo (tiles)

// ---------------------------------------------------------------------------
// Intro scriptada del nivel — globo de diálogo "Attack!!" + voice over
// ---------------------------------------------------------------------------
// APENAS arranca el nivel (sin esperar nada): aparece el globo (attack_bubble,
// 64x32), suena el voice over (attack_vo, PCM 8-bit) y ya está spawneado el
// primer foot soldier en el borde derecho, entrando hacia el jugador. El globo
// va en posición FIJA de pantalla, INDEPENDIENTE del jugador y de la cámara:
// solo corre su ciclo por tiempo (fijo → parpadeo → desaparece). Comparte la
// paleta de las tortugas (PAL1) → no gasta línea de paleta.
#define BUBBLE_SOLID_SECS    2      // Segundos fijo en pantalla (cubre el VO ~0.73s + margen)
#define BUBBLE_BLINK_TOGGLE  4      // Frames por semiciclo de parpadeo (~7-8 Hz)
#define BUBBLE_X_TILES       3      // X FIJA de pantalla: 3 tiles desde el borde izquierdo
#define BUBBLE_SCREEN_Y     74      // Y FIJA de pantalla (altura ya aprobada, indep. del jugador)

// ---------------------------------------------------------------------------
// Puertas del nivel como spawn points (huecos "ACA" del fondo)
// ---------------------------------------------------------------------------
// Centros de mundo de los 3 huecos de puerta abierta, medidos sobre
// bg01_completa.png. Sobre cada uno se dibuja door_lvl_1 (40x80, PAL0 = paleta
// del fondo). Al acercarse el jugador, la puerta se remueve y un foot soldier
// la rompe (initEnemyDoorSpawn). Cada puerta dispara UNA sola vez.
#define LEVEL1_DOOR_COUNT     3
#define DOOR_SPRITE_TOP_Y    48    // Y de pantalla del tope del sprite (el hueco va de y=50 a 128)
#define DOOR_HALF_W          20    // door_lvl_1 = 40px de ancho → mitad, para centrarlo en el hueco
#define DOOR_TRIGGER_DIST   110    // El player a < esto (|dx| centro↔centro) arma el spawn
#define DOOR_VIS_MARGIN      48    // Crea/suelta el sprite de la puerta según cercanía a la pantalla

// ---------------------------------------------------------------------------
// Sparks: efecto de fuego detrás de las puertas rompibles, de los ascensores
// y del decorado fijo del piso (sparks_2)
// ---------------------------------------------------------------------------
// Sprite de 32x32 (4x4 tiles) en PAL2, ubicado detrás de cada door_lvl_1
// (más las variantes spark_ascensor y sparks_2, ver más abajo). La animación
// era originalmente por rotación de paleta: 4 cuadros que rotaban los
// índices 5-8 de PAL2 (colores de fuego del foot soldier morado). SE SACÓ
// (29/08): fire_tiles (el fuego de primer plano, SIEMPRE en pantalla) usa
// esos MISMOS índices para dibujarse, así que la rotación también le
// temblaba el color al fuego de fondo -- se notaba en pantalla. No hay una
// 5ta línea de paleta libre en el nivel para aislarlas (PAL0 fondo, PAL1
// tortugas, PAL2 foot soldiers (morado Y naranja)+fuego+chispas+robot, PAL3 foot soldier
// naranja: las 4 ya están repartidas).
//
// Fix: streaming de tiles REALES (mismo truco que fire_tiles/smoke_tiles),
// no rotación de CRAM. sparks_frames/sparks_2_frames/spark_ascensor_frames
// (ver level1.res) son tiras de 4 frames generadas por
// tools/gen_sparks_frames.py: en vez de rotar a qué color apunta cada
// índice, el script rota qué índice tiene cada PÍXEL (pixel de índice i en
// el frame f pasa a índice 5+((i-5+f)%4)) -- con la paleta fija en los
// valores de siempre, el resultado es pixel a pixel IDÉNTICO al de la
// rotación de CRAM, pero PAL2 nunca se toca en runtime.
//
// Las 3 variantes comparten el mismo timer/frame (van sincronizadas, como
// antes) pero cada una vive en su propio bloque FIJO de VRAM (sparksVramInd
// / elevSparkVramInd / sparks2VramInd, reservados en showScene11 después del
// HUD) para que TODAS las instancias de una misma variante (hasta 3 puertas,
// 2 ascensores) apunten al mismo streaming en vez de cada una cargar su
// propia copia -- ver SPR_addSpriteEx con SPR_FLAG_AUTO_VRAM_ALLOC y
// SPR_FLAG_AUTO_TILE_UPLOAD apagados.
//
// (24/09) Las chispas del ASCENSOR y del PISO se veian rotas (las de las
// puertas no). Los frames venian de un TILESET aparte, reordenados a mano
// "por columna", y ese orden solo coincide con el del hardware si el frame
// entra en UN sprite de 4x4 tiles como maximo -- el caso de las puertas.
// spark_ascensor (5x3) y sparks_2 (8x5) rescomp las parte en 2 y 3 sprites
// de hardware y ademas descarta los tiles vacios: 13 y 35 tiles, no 15 y 40.
// Ahora la tira de frames ES el recurso SPRITE (level1.res) y se streamea
// animations[0]->frames[f]->tileset: orden y cantidad los decide rescomp,
// y el armado de sprites de hardware del frame 0 vale para todos (los frames
// solo cambian indices de color, nunca la transparencia). Cada variante
// cicla con SU cantidad de frames (el ascensor trae 3, las otras 4).
// (26/09) Fuego NUEVO de la puerta (door_fire_gen.png, ver level1.res): el
// arte son 33x79 y cubre el hueco ENTERO del fondo, que mide eso mismo y va
// de x = centro-14 a centro+18 y de y = 49 a 127 (medido en los tres).
#define SPARKS_SPRITE_TOP_Y  49    // tope del hueco
#define SPARKS_LEFT_DX       14    // borde izquierdo del hueco = centro - 14
#define SPARKS_FRAME_SPEED    4    // Ticks entre cada frame (~6fps a 25fps, igual que antes)
// Tiles por frame = los que genero rescomp, NO ancho x alto (ver arriba).
#define SPARKS_TILES      (sparks.maxNumTile)          // 16 (4x4, puertas)
#define ELEV_SPARK_TILES  (spark_ascensor.maxNumTile)  // 13 (5x3 menos 2 vacios)
// (26/09) sparks (puertas) pasa a 50 tiles (5x10, todos llenos). sparks_2
// ya no existe: lo reemplaza floor_fire, que es un sprite comun (no se
// streamea) -- su bloque de 35 tiles vuelve al motor de sprites.

// (15/09) Con 4 jugadores se APAGAN los sparks de las PUERTAS y el del PISO
// (sparks_2), para darle aire a las cuatro tortugas. El
// del ASCENSOR se mantiene: es el que acompaña la apertura de los ascensores,
// que es un momento clave del nivel.
// Se gana por dos lados:
//   - Sus bloques de VRAM de fondo (16 + 40 = 56 tiles) no se reservan, y ese
//     espacio se lo queda el motor de sprites (el presupuesto se calcula
//     restando el final de los tiles de usuario, ver showScene11).
//   - Son SPRITES DE HARDWARE menos por scanline, que es el otro cuello de
//     botella cuando hay cuatro tortugas juntas.
static bool sparksDoorFloorOn = TRUE;

static u16 sparksVramInd;      // Bloque fijo de VRAM de sparks (puertas)
static u16 elevSparkVramInd;   // Bloque fijo de VRAM de spark_ascensor
static u16 sparksFrame;        // Contador compartido; cada variante hace % numFrame
static u16 sparksTimer;        // Ticks hasta el próximo frame
// (10/12) Ralentizaciones: cada bloque (puertas / ascensor) se sube solo si hay algun sprite que lo muestre (sparksSetUsers, lo llama
// showScene11 cada cuadro). Antes se subian los dos (~2 KB por la cola de DMA cada 4 cuadros) todo el nivel, aunque no hubiera
// ninguna puerta ni ascensor a la vista. Cuando aparece el primer sprite de un bloque se sube en el acto el cuadro que toca: se ve
// lo mismo que antes. Arrancan en TRUE (como antes, para los bucles del final que no llaman a sparksSetUsers).
static bool sparksDoorUsed = TRUE, sparksElevUsed = TRUE;

// Sube el frame 0 de las 3 tiras a sus bloques fijos de VRAM. Se llama una
// vez al arrancar el nivel (junto con fireInit/hudInit); las instancias de
// sprite se crean después apuntando a estos mismos índices (ver
// SPR_addSpriteEx + SPR_setVRAMTileIndex más abajo).
static void sparksLoadFrame(const SpriteDefinition* def, u16 vramInd,
                            u16 counter, TransferMethod tm) {
    const Animation* anim = def->animations[0];
    const TileSet* ts = anim->frames[counter % anim->numFrame]->tileset;
    VDP_loadTileData(ts->tiles, vramInd, ts->numTile, tm);
}

static void sparksStreamInit(u16 sparksInd, u16 elevInd, bool doorFloorOn) {
    sparksDoorFloorOn = doorFloorOn;
    sparksVramInd    = sparksInd;
    elevSparkVramInd = elevInd;
    sparksFrame = 0;
    sparksTimer = 0;
    sparksDoorUsed = sparksElevUsed = TRUE;   // (10/12) hasta el primer sparksSetUsers (ver arriba)

    if (!doorFloorOn) return;   // 4P: ningun bloque de spark esta reservado
    sparksLoadFrame(&spark_ascensor, elevSparkVramInd, 0, DMA);
    sparksLoadFrame(&sparks,         sparksVramInd,    0, DMA);
}

// Avanza el frame compartido de las 3 variantes. Sin SPR_addSprite de por
// medio: son sprites en modo manual (auto-upload apagado), así que esto es
// la ÚNICA fuente de sus tiles -- pisa los mismos bloques de VRAM con el
// frame siguiente via DMA, igual que fireUpdate/smokeUpdate.
static void sparksStreamUpdate(void) {
    if (++sparksTimer < SPARKS_FRAME_SPEED) return;
    sparksTimer = 0;

    // Ciclo de 21 = minimo comun multiplo de 3 (ascensor) y 7 (puertas,
    // arte del 26/09), asi ninguna pega un salto al dar la vuelta el contador.
    if (++sparksFrame >= 21) sparksFrame = 0;

    if (!sparksDoorFloorOn) return;
    if (sparksElevUsed) sparksLoadFrame(&spark_ascensor, elevSparkVramInd, sparksFrame, DMA_QUEUE);
    if (sparksDoorUsed) sparksLoadFrame(&sparks,         sparksVramInd,    sparksFrame, DMA_QUEUE);
}

// (10/12) Hay sprites de puertas / de ascensor que muestran los bloques? (ver sparksDoorUsed). Al pasar de "nadie" a "alguno" se sube
// el cuadro actual en el mismo cuadro (el sprite recien creado se ve en el proximo VBlank, con la cola de DMA ya aplicada).
static void sparksSetUsers(bool door, bool elev) {
    if (sparksDoorFloorOn) {
        if (door && !sparksDoorUsed) sparksLoadFrame(&sparks,         sparksVramInd,    sparksFrame, DMA_QUEUE);
        if (elev && !sparksElevUsed) sparksLoadFrame(&spark_ascensor, elevSparkVramInd, sparksFrame, DMA_QUEUE);
    }
    sparksDoorUsed = door;
    sparksElevUsed = elev;
}

// Crea una instancia de sparks/spark_ascensor/sparks_2 en modo MANUAL: sin
// auto-alloc de VRAM ni auto-upload de tiles, fija al bloque compartido
// `vramInd` (streameado por sparksStreamUpdate). Varias instancias pueden
// apuntar al mismo bloque a la vez (p.ej. 2 puertas visibles juntas) sin
// costo extra de VRAM -- a diferencia de SPR_addSprite normal, que le
// reservaría una copia propia a cada instancia.
static Sprite* sparksAddSprite(const SpriteDefinition* sizeDef, u16 vramInd,
                               s16 x, s16 y) {
    return SPR_addSpriteEx(sizeDef, x, y,
                           TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, vramInd),
                           SPR_FLAG_AUTO_VISIBILITY);
}

// ---------------------------------------------------------------------------
// Puertas de ASCENSOR (2 huecos anchos del fondo) — spawn animado
// ---------------------------------------------------------------------------
// Dos instancias del sprite ascensor_door (48x80, 4 frames, PAL0) sobre los
// huecos de ascensor (centros de mundo 972 y 1100). Cuando AMBAS quedan
// centradas en la cámara se abren (animación de apertura); al terminar se
// remueven y de cada hueco sale un foot soldier (BREAK_DOOR frames 3-4).
// Dispara UNA sola vez.
#define LEVEL1_ELEV_COUNT     2
#define ELEV_SPRITE_TOP_Y    48    // Y de pantalla del tope del sprite (el hueco va de y=51 a 127)
#define ELEV_HALF_W          24    // ascensor_door = 48px de ancho → mitad, para centrar en el hueco
#define ELEV_SPARK_HALF_W    17    // spark_ascensor = 40px de ancho → mitad (20) menos 3: (13/11) el fuego va 3 px a la derecha, pisaba el marco izquierdo del ascensor
#define ELEV_SPARK_TOP_Y    104    //Parte inferior de la puerta (48+80-24=104), fuego asoma abajo
#define ELEV_CENTER_MIN      40    // "centradas": ambos centros con screenX ≥ esto...
#define ELEV_CENTER_MAX     280    // ...y ≤ esto (ambas puertas cómodamente dentro de la pantalla)
#define ELEV_DOOR_ANIM_TIME  32    // Duración de la animación de apertura (4 frames x 8 ticks)

// ---------------------------------------------------------------------------
// Zonas de combate: la cámara se bloquea y spawnean enemigos
// ---------------------------------------------------------------------------
// Cada zona bloquea la cámara en un cameraX fijo. La cámara se desbloquea
// cuando activeEnemies == 0. Las coordenadas se calculan a partir del
// borde derecho de la cámara (edgeX - SCREEN_PIXEL_WIDTH = cameraX).
#define ZONE1_CAM_LOCK   150    // borde derecho = 470
#define ZONE2_CAM_LOCK   300    // borde derecho = 620

// --- Dinamita de la ESCALERA (18/09) ---------------------------------------
// Ataque GUIONADO, una sola vez por partida, en la ZONA 2 -- que es justo
// donde la camara queda clavada en 300 y la escalera del fondo (x de mundo
// 505..620 sobre bg01_final.png) ocupa la mitad derecha de la pantalla, igual
// que en el arcade.
//
// El morado se asoma EN la escalera, pegado a la columna azul, y tira UN
// cartucho; despues pelea como cualquier otro. El cartucho cae SIEMPRE en el
// mismo punto: media pantalla, en la lane del medio de la franja caminable
// (142..200), que es donde se pelea.
//
// (18/09, 2da pasada) La posicion y la orientacion salen del montaje de
// referencia. Localizando su sprite pegado dentro de la captura (con la camara
// clavada en 300) da origen de frame en pantalla x=187 y pies en y=132, o sea
// mundo x=487, y SIN espejar.
//
// OJO CON EL ESPEJADO: el resto de las animaciones del morado miran a la
// DERECHA y se espejan con dir=-1, pero la de la dinamita esta dibujada
// mirando a la IZQUIERDA (el guante dorado adelante, a la izquierda; el brazo
// que tira sale hacia atras, arriba a la derecha). Asi que este spawn va con
// dir=+1, SIN espejar. Estaba al reves y por eso el guante quedaba del otro
// lado.
//
// La ALTURA la hace jumpZ, no la lane: la lane sigue siendo ENEMY_LANE_TOP
// (142) para que la IA y las colisiones sean las de siempre, y el sprite se
// dibuja TNT_THROWER_Z px mas arriba, que es lo que lo pone sobre el escalon.
// Al soltar el cartucho el offset baja de a 1px por frame: se "baja" de la
// escalera mientras se recompone.
#define TNT_THROWER_X    467    // x de mundo del frame (pantalla 167 con la camara en 300). (08/11) 487 - 20: la celda del morado paso de 64 a 104 px (centro 32 -> 52), el mismo centro de antes
#define TNT_THROWER_Y    ENEMY_LANE_TOP
#define TNT_THROWER_Z     10    // pies dibujados en 132 (142 - 10)
#define TNT_LAND_X       420    // punto FIJO de caida (screen x 120 con la camara en 300)
#define TNT_LAND_Y       165    // lane donde se pelea (142..200). Mas abajo, el
                                // fuego del primer plano tapaba media explosion.
#define ZONE3_CAM_LOCK   561    // (10/10) era 614: la del arcade (2da puerta en x 157 de pantalla)
#define ZONE3B_CAM_LOCK  731    // (10/10) zona nueva del arcade: la 3ra puerta
#define ZONE4_ELEV_LOCK  880    // cameraX fijo donde frena la zona de ascensores
#define ZONE5_ROBOT_LOCK 1056   // cameraX fijo donde frena la zona del robot (= CAM_MAX_X)

// ---------------------------------------------------------------------------
// Secuencia de SALIDA del nivel (tras matar al robot) — AJUSTE FINO
// ---------------------------------------------------------------------------
// Al terminar (robot muerto, sin enemigos) las tortugas quedan quietas un momento y luego caminan SOLAS (sin control) hacia
// la puerta del muro del final (el cuarto de April), ENTRAN por ella (de espaldas) y desaparecen; recien entonces se corta la
// escena para pasar a la cutscene final. (09/12) Antes frenaban 80 px antes de la puerta y se hacia el fundido ahi.
#define OUTRO_STAND_SECS      1    // Segundos quieto antes de caminar
#define OUTRO_DOOR_X       1273    // X del jugador al "entrar": el hueco de la puerta es el blanco de 1312 a 1331 del fondo (centro 1321) y la
                                   // tortuga se dibuja unos 48 px a la derecha de su X (marco de 104 px, medido en el emulador): 1321 - 48
#define OUTRO_DOOR_Y        156    // (09/12) Lane de pies al llegar. Antes 138 (encima de la base del hueco, y = 144, y de la lane de arriba, 142:
                                   // quedaba demasiado alta, fuera del piso). El "corredor" hacia la puerta es el piso gris entre y 150 y 176; 156 es
                                   // el tramo de arriba, pegado a la base del hueco, y ahi la pared de la derecha (levelEndWallX, x 1318 en y 156) cae
                                   // en el centro del hueco (1321): la tortuga llega a la puerta sin entrar en la pared.
// Entran de a una: la tortuga k arranca k*OUTRO_IN_DELAY ticks despues de la primera (con 4 no se encimen en la puerta).
#define OUTRO_IN_DELAY       20
#define OUTRO_IN_HOLD        40    // ticks con todas adentro antes del fundido

// ---------------------------------------------------------------------------
// Volumen de audio (0..100) — requiere el driver XGM2 (recursos XGM2 en
// audio.res). El XGM clásico no tiene control de volumen.
// ---------------------------------------------------------------------------
#define VOL_MUSIC_INTRO    90
#define VOL_MUSIC_SELECT   90
#define VOL_MUSIC_LEVEL1    80   // la música del nivel saturaba: bajada al 50%
#define VOL_MUSIC_LEVEL2    80
#define VOL_MUSIC_BOSS      80   // tema del jefe (Rocksteady)
// --- Ducking del tema del jefe mientras Rocksteady habla --------------------
// El voice over "SAY YOUR PRAYERS!" (say_your_p_sfx, PCM) arranca EXACTAMENTE
// en el mismo tick que music_boss, y aunque el PCM va en CH2 con prioridad 15
// (le gana al PCM de la musica), los canales FM del tema siguen sonando por
// debajo y se lo comen. Dos arreglos, los dos hacen falta:
//   1. res/audio/say_your_p.wav estaba grabado ~3x mas bajo que el resto de los
//      voice overs (pico 41%, RMS 7,4% contra ~100% / 23% de hang_on_april y
//      shredder_laugh). Se normalizo; el original quedo en say_your_p_orig.wav.
//   2. El tema entra BAJO (VOL_MUSIC_BOSS_DUCK) y recien sube al volumen normal
//      cuando el wav termino, con una rampa para que no sea un salto.
// El wav dura 1,76s (23552 bytes al rate del driver XGM2) = ~106 frames NTSC.
// (01/10) El ducking se reemplazo por boss_vo.c: el tema NO arranca hasta que
// la voz termino (y la voz va sola en CH1). VOL_MUSIC_BOSS_DUCK queda para el
// bajon del tema cuando muere el jefe.
#define VOL_MUSIC_BOSS_DUCK 20   // volumen del tema al morir el jefe
// Aire entre el tema del jefe y el de la cutscene de Shredder: 1 segundo justo
// (NTSC/PAL). Sin esto, el play de music_ending pisaba a music_boss en seco.
#define CUT_SILENCE_FRAMES  (IS_PAL_SYSTEM ? 50 : 60)
#define VOL_MUSIC_CREDITS  90
#define VOL_MUSIC_ENDING    80
// Corte de respaldo manual para "07 - April is Kidnapped (Cutscene).vgm"
// (music_ending), mismo problema y misma tecnica que music_intro_arcade en
// intro_arcade.c (ver el comentario grande ahi -- XGM2_setLoopNumber(0) va
// SIEMPRE antes del play, nunca despues: el driver latchea el loop en el
// instante del play, y llamarlo despues es un no-op silencioso. Bug
// encontrado 30/08: en showScene12 estaba al reves). Duracion medida del
// propio header VGM (campo "total # samples": 357945 @ 44100Hz = 487
// frames NTSC exactos, ~406 PAL) -- este es el punto real donde el archivo
// terminaria y volveria a su punto de loop. Un par de frames de margen
// para cortar ANTES de que se note.
#define MUSIC_ENDING_LEN (IS_PAL_SYSTEM ? 404 : 485)
#define VOL_SFX            100

// ---------------------------------------------------------------------------
// Estado global de selección (necesario entre escenas)
// ---------------------------------------------------------------------------
u8 personajeSeleccionado  = 0;  // P1: 0=Leo 1=Mike 2=Don 3=Raph (columnas de pantalla)
u8 personaje2Seleccionado = 2;  // P2: 0=Leo 1=Mike 2=Don 3=Raph (columnas de pantalla)
// (04/12) Se saco el modo de 4 jugadores (multitap): cantidadJugadores vale 1 o 2.
u8 cantidadJugadores      = 1;  // 1..2 jugadores
// (03/11) Modo de juego elegido en showModeSelect (GAME_MODE_MEGA / GAME_MODE_ARCADE, scenes.h).
u8 gameMode               = GAME_MODE_MEGA;

// ---------------------------------------------------------------------------
// Joystick de cada jugador (indice 0..1)
// ---------------------------------------------------------------------------
// (04/12) Sin multitap: los candidatos son JOY_1 y JOY_2, y los jugadores caen sobre los mandos que
// realmente hay, en orden (con un solo pad en el puerto 2, el P1 es JOY_2).
static u16 playerJoyCompute(u8 k);

// (26/11) CACHE POR CUADRO. playerJoy se llama varias veces por cuadro (continuacion, pausa, entrada del P2,
// ...) y cada llamada consulta el tipo de mando (JOY_getJoypadType): lo detectado solo cambia en JOY_update (una
// vez por cuadro), asi que el resultado vale para todo el cuadro. Se recalcula una vez por cuadro y por jugador.
u16 playerJoy(u8 k) {
    static u32 stamp[MAX_PLAYERS];
    static u16 val[MAX_PLAYERS];
    static bool have[MAX_PLAYERS];
    if (k >= MAX_PLAYERS) k = MAX_PLAYERS - 1;
    const u32 now = vtimer;
    if (!have[k] || stamp[k] != now) {
        val[k] = playerJoyCompute(k);
        stamp[k] = now;
        have[k] = TRUE;
    }
    return val[k];
}

static u16 playerJoyCompute(u8 k) {
    static const u16 cand[MAX_PLAYERS] = { JOY_1, JOY_2 };
    if (k >= MAX_PLAYERS) k = MAX_PLAYERS - 1;

    u16 vivos[MAX_PLAYERS];
    u8  n = 0;
    for (u8 i = 0; i < MAX_PLAYERS; i++) {
        u8 tp = JOY_getJoypadType(cand[i]);
        if (tp == JOY_TYPE_PAD3 || tp == JOY_TYPE_PAD6) vivos[n++] = cand[i];
    }

    if (k < n) return vivos[k];   // caso normal: mandos realmente enchufados
    return cand[k];               // red de seguridad, por si la deteccion falla
}

// Personaje de cada jugador (indice 0..1).
u8 playerChar(u8 k) {
    return (k == 1) ? personaje2Seleccionado : personajeSeleccionado;
}

// Cantidad de jugadores CLAMPEADA al maximo soportado.
u8 numJugadores(void) {
    u8 n = cantidadJugadores;
    if (n < 1) n = 1;
    if (n > MAX_PLAYERS) n = MAX_PLAYERS;
    return n;
}

// Continues disponibles en la partida (compartidos entre ambos jugadores).
// Se consumen al continuar; se reinician en la selección de personajes.
static u8 continuesLeft = 3;
// (10/10) CONTINUE de opciones (0..9): con cuantos continues arranca cada partida.
u8 continuesIniciales = 3;

// ---------------------------------------------------------------------------
// clearScene — limpieza completa entre escenas
// keepAudio = TRUE: no detiene la música (para transiciones con música continua,
//                    p.ej. nivel 2 → ending).
// ---------------------------------------------------------------------------
static void hudForgetSprites(void);

// (14/11) 1-2: la pared del fondo derecho (rectangulo del arcade en X de mundo 367-404).
static const PlayerWallSpan scene12WallSpans[1] = { { 372, 9999 } };
static s8 scene12WallProbe(const Player* p, s16 feetX) {
    return playerWallBySpans(p, feetX, scene12WallSpans, 1, NULL);
}
static bool scene12EnemyWall(s16 frontX, s16 feetY) {   // los soldiers que salen volando, contra la misma pared
    return playerWallAtFront(frontX, feetY, scene12WallSpans, 1, NULL);
}

void clearSceneEx(bool keepAudio) {
    playerSetWallProbe(NULL);   // (14/11) cada nivel fija sus paredes de voltereta al arrancar
    enemySetWallProbe(NULL);
    enemySetOpenRight(FALSE);          // (15/11)
    enemySetFootPal12(FALSE);          // (10/12) la PAL2 del 1-2 solo vale en el 1-2 (showScene12 la prende)
    enemySetFootIce(FALSE);            // (20/12) y la de hielo solo en la nieve (lvlSnowInit la prende)
    PAL_fadeOutAll(20, FALSE);
    while(PAL_isDoingFade()) {
        SYS_doVBlankProcess();
    }
    if (!keepAudio) { XGM2_stop(); victoryMusicEnd(); }   // (28/11) cualquier escena que corta el audio cierra la musica de victoria
    SPR_reset();
    hudForgetSprites();   // (27/09) SPR_reset ya los libero: olvidar los punteros
    hudCompact = 0;   // (18/12) el HUD compacto lo pide cada nivel (StageLevel.compactHud)
    contBigForget();      // (02/11) idem el CONTINUE grande
    // Vaciar YA la tabla de sprites del VDP: SPR_reset() limpia el estado
    // interno del motor (y los tiles del region de sprites) pero NO pisa la
    // SAT en VRAM hasta el proximo SPR_update. Sin este flush, los sprites de
    // la escena anterior seguian visibles durante el setup de la siguiente
    // (p.ej. el esqueleto de los creditos asomando en la seleccion de players).
    // SPR_update() con 0 sprites escribe una SAT vacia (todo oculto).
    SPR_update();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    // Resetear el scroll de ambos planos. El nivel deja BG_B scrolleado en
    // -cameraX (y BG_A en 0); sin este reset, la escena siguiente hereda ese
    // desplazamiento y su contenido aparece corrido (p.ej. el logo TMNT del
    // menú, tras un game over que reinicia el juego).
    // Volver al modo de scroll POR PLANO: el nivel lo pone POR TILE (para el
    // fuego); sin este reset las demas escenas quedarian en modo tile y sus
    // VDP_setHorizontalScroll (que escriben un solo valor) no scrollearian bien.
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    // (29/09) Sin plano WINDOW (la cloaca lo usa para el HUD con la camara
    // vertical): VPos 0 arriba = apagado.
    VDP_setWindowVPos(FALSE, 0);
    VDP_setWindowHPos(FALSE, 0);
    VDP_setBackgroundColor(0);
    hudSetPlane(BG_A);
    SYS_doVBlankProcess();
}

// ---------------------------------------------------------------------------
// Helper — reproducir un track XGM2 con volumen (FM + PSG en 0..100)
// ---------------------------------------------------------------------------
// Compartida con las escenas que viven en sus propios modulos (declarada en
// scenes.h). Antes era static; dejo de serlo cuando scene_profiles.c la necesito.
// (02/11) Se recuerda el ultimo tema para reanudarlo despues del tema del CONTINUE.
static const u8* lastMusic;
static u16 lastMusicVol;
bool bgmEnabled = TRUE;      // (24/11) opcion MUSIC de OPTIONS (ver res/scenes.h)
u8   bgmLevel   = BGM_LEVEL_MAX;   // (11/12) volumen de la musica 0..BGM_LEVEL_MAX (res/scenes.h); bgmEnabled = (bgmLevel != 0)
u16 musicScaleVol(u16 vol) { return (u16)(((u32)vol * bgmLevel + BGM_LEVEL_MAX / 2) / BGM_LEVEL_MAX); }

// (28/11) Los temas de music_pack (res/music_ids.h) son punteros DENTRO del paquete XGM2 multi-pista: se cargan una vez
// (XGM2_load) y se toca la pista por indice. Los demas (music_sega, golpe) son blobs de una sola pista.
void musicPlayTrack(const u8* track) {
    if (track >= music_pack && track < music_pack + MUSIC_PACK_COUNT) {
        XGM2_load(music_pack);
        XGM2_playTrack((u16)(track - music_pack));
    } else {
        XGM2_play(track);
    }
}

// Arranca la pista SIN mirar bgmEnabled (el SOUND TEST de OPTIONS).
// (30/11) MEZCLA: un tester (0.7.0) con la musica prendida siente que los efectos "se pierden" ("kept thinking did I
// miss the sound effect that I knew was there"). Los efectos y voces son PCM a nivel fijo (rms ~22-27 %), asi que se
// baja la musica: todo tema pasa por aca, con este porcentaje del volumen que pide cada nivel (80 -> 60 con 75). Una sola
// constante para ajustar; 100 = como antes. Los bajones puntuales (boss duck 20, intro 55) no se tocan.
#define MUSIC_MASTER_PCT 75

static void playMusicRaw(const u8* track, u16 vol) {
    vol = (u16)((vol * MUSIC_MASTER_PCT) / 100);
    XGM2_setFMVolume(vol);
    XGM2_setPSGVolume(vol);
    musicPlayTrack(track);
}

// (11/12) Cambia en vivo el volumen del tema que ya suena (OPTIONS: se mueve el volumen con el SOUND TEST sonando). Mismo
// MUSIC_MASTER_PCT que playMusicRaw; vol ya viene escalado por el nivel (musicScaleVol).
static void musicSetVolLive(u16 vol) {
    vol = (u16)((vol * MUSIC_MASTER_PCT) / 100);
    XGM2_setFMVolume(vol);
    XGM2_setPSGVolume(vol);
}

// (07/12) Ultimo tema pedido con playMusicVol (la pausa del nivel lo usa para saber si suena el tema del nivel).
const u8* musicLastTrack(void) { return lastMusic; }

void playMusicVol(const u8* track, u16 vol) {
    lastMusic = track;
    lastMusicVol = vol;
    if (!bgmEnabled) {
        XGM2_stop();             // con MUSIC OFF el tema anterior (si quedaba alguno) tampoco suena
        return;
    }
    playMusicRaw(track, musicScaleVol(vol));   // (11/12) volumen elegido en OPTIONS
}

// (28/11) Musica de victoria: ver res/scenes.h. setLoopNumber(0) va ANTES del play (el driver latchea el numero de
// loops en el instante del play) y se restaura a -1 recien cuando la escena que sigue la suelta (victoryMusicEnd).
#define VOL_MUSIC_VICTORY 80
bool victoryMusic = FALSE;

void victoryMusicStart(void) {
    if (victoryMusic) return;
    victoryMusic = TRUE;
    XGM2_setLoopNumber(0);
    playMusicVol(music_scene_clear2, VOL_MUSIC_VICTORY);
}

void victoryMusicWait(u16 maxSecs) {
    if (!victoryMusic) return;
    u16 n = (u16)((IS_PAL_SYSTEM ? 50 : 60) * maxSecs);
    while (n > 0 && XGM2_isPlaying()) { n--; SYS_doVBlankProcess(); }
}

void victoryMusicEnd(void) {
    if (!victoryMusic) return;
    victoryMusic = FALSE;
    XGM2_setLoopNumber(-1);
}

// ---------------------------------------------------------------------------
// Helper — detección de flanco (botón recién presionado este frame)
// ---------------------------------------------------------------------------
static bool justPressedJoy(u16 joy, u16 prev, u16 button) {
    return (bool)((joy & button) && !(prev & button));
}

// Mueve la selección en 'dir' (+1/-1) sin pisar al otro jugador ni salir de
// rango [0..3]. Si la celda contigua está ocupada por el otro jugador, la
// saltea. Como hay 4 personajes y 2 jugadores, siempre queda una celda libre.
// (09/10) Rama de las hojas nuevas: solo Leo (0) y Don (2) se podian elegir.
// (14/10) Se vuelven a ofrecer Mike y Raph, con sus hojas viejas pasadas a la
// paleta nueva (tools/remap_pal1_new.py). Juegan con lo que traen esas hojas:
// combo de 3 golpes, sin la llave ni el giro en el aire (playerHasNewSheet).
#define CHAR_SELECTABLE(c) ((c) >= 0 && (c) <= 3)

static s8 charMove(s8 self, s8 other, s8 dir) {
    s8 c = self;
    for (;;) {
        c += dir;
        if (c < 0 || c > 3) return self;
        if (c != other && CHAR_SELECTABLE(c)) return c;
    }
}

// Primera tortuga elegible que no es 'other'.
static u8 charFirstFree(s8 other) {
    for (s8 c = 0; c < 4; c++)
        if (c != other && CHAR_SELECTABLE(c)) return (u8)c;
    return 0;
}

// ===========================================================================
// STREAMING DE FONDO — recorrido del nivel completo (más ancho que el plano)
// ===========================================================================
// El fondo (1376px) no entra en ningún plano de la MegaDrive. La técnica:
//  1. Se cargan TODOS los tiles únicos (~495) a VRAM una sola vez.
//  2. El plano BG_B es circular de 64 tiles (512px). Se dibujan columnas
//     nuevas por el borde derecho a medida que la cámara avanza, reescribiendo
//     columnas viejas que ya quedaron fuera de pantalla a la izquierda.
//  3. El scroll horizontal (-cameraX) se encarga de mostrar la ventana correcta.
// Como es beat-em-up, la cámara nunca retrocede → solo revelamos a la derecha.
// ---------------------------------------------------------------------------
// Filas de tile visibles en pantalla (224px / 8). Es el largo de las tablas
// de scroll horizontal POR TILE que alimentan BG_B (fondo) y BG_A (fuego).
#define SCROLL_TILE_ROWS  (224 / 8)   // 28

static const u16* bgMapData;   // tilemap completo en ROM (sin comprimir)
static u16        bgMapW;      // ancho del mapa en tiles (172)
static u16        bgMapH;      // alto del mapa en tiles (28)
static u16        bgBaseAttr;  // atributo base: paleta + índice base en VRAM
static s16        bgLastCol;   // última columna FUENTE ya volcada al plano
static s16        bgScrollTbl[SCROLL_TILE_ROWS];  // tabla H-scroll por tile de BG_B

// Vuelca una columna del mapa fuente (srcCol) en su posición circular del plano
static void bgDrawColumn(u16 srcCol) {
    u16 destCol = srcCol & (BG_PLANE_W - 1);
    const u16* p = bgMapData + srcCol;   // primer tile de esa columna
    for (u16 ty = 0; ty < bgMapH; ty++) {
        VDP_setTileMapXY(BG_B, bgBaseAttr + p[ty * bgMapW], destCol, ty);
    }
}

// ---------------------------------------------------------------------------
// Fade-in de nivel desde negro. Todos los helpers de setup evitan cargar
// paletas a CRAM (que queda negra tras clearScene), asi el setup completo de
// tiles/tilemaps/sprites transcurre invisible; aca se componen las 4 paletas
// en RAM y la escena se revela con un fundido (misma tecnica que el ending).
// Antes de fundir se fuerza CRAM a negro por si algun helper intermedio cargo
// paleta por DMA (p.ej. initEnemySpawn recarga PAL2 en cada spawn): sin esto,
// esa carga se veria un frame a color pleno durante el setup.
// ---------------------------------------------------------------------------
#define LEVEL_FADE_FRAMES 20
static void levelFadeIn(const u16* pal0, const u16* pal1,
                        const u16* pal2, const u16* pal3) {
    u16 target[64];
    for (u16 i = 0; i < 16; i++) {
        target[i]      = pal0[i];
        target[16 + i] = pal1[i];
        target[32 + i] = pal2[i];
        target[48 + i] = pal3[i];
    }
    static const u16 black[64] = { 0 };
    PAL_setColors(0, black, 64, DMA);
    PAL_fadeInAll(target, LEVEL_FADE_FRAMES, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();
}

// Inicializa el fondo del nivel: tileset a VRAM y primeras columnas
// (la paleta PAL0 la carga levelFadeIn al final del setup).
static void bgInit() {
    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);   // plano circular 64x32 (default seguro)

    VDP_loadTileSet(bg_level1.tileset, TILE_USER_INDEX, DMA);

    bgMapData  = bg_level1.tilemap->tilemap;
    bgMapW     = bg_level1.tilemap->w;
    bgMapH     = bg_level1.tilemap->h;
    bgBaseAttr = TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX);

    // Dibujar las primeras 64 columnas (o menos si el mapa fuera más corto)
    u16 initCols = (bgMapW < BG_PLANE_W) ? bgMapW : BG_PLANE_W;
    for (u16 c = 0; c < initCols; c++) bgDrawColumn(c);
    bgLastCol = (s16)initCols - 1;
}

// Revela las columnas necesarias para la posición de cámara y aplica el scroll
static void bgUpdate(s16 cameraX) {
    // Columna fuente que debe estar lista: borde derecho visible + 1 de margen
    s16 need = (cameraX >> 3) + (SCREEN_PIXEL_WIDTH >> 3) + 1;
    if (need > (s16)bgMapW - 1) need = (s16)bgMapW - 1;
    while (bgLastCol < need) {
        bgLastCol++;
        bgDrawColumn((u16)bgLastCol);
    }
    // BG_B scrollea a velocidad de mundo. Como el fuego obliga a poner el scroll
    // horizontal en modo POR TILE (y ese modo es GLOBAL a los dos planos), aca ya
    // no alcanza VDP_setHorizontalScroll (escribe una sola entrada): hay que
    // alimentar la tabla completa de BG_B con todas las filas al mismo -cameraX.
    s16 sh = stageShakeStep();                  // (14/11) vibracion (llave contra la pantalla)
    for (u16 i = 0; i < SCROLL_TILE_ROWS; i++) bgScrollTbl[i] = (s16)(-cameraX + sh);
    VDP_setHorizontalScrollTile(BG_B, 0, bgScrollTbl, SCROLL_TILE_ROWS, DMA_QUEUE);
}

// ===========================================================================
// FUEGO EN PRIMER PLANO — animación por STREAMING de tiles (DMA)
// ===========================================================================
// El plan original era el truco del scroll de BG_A (dibujar la tira completa
// de 8 frames y correr el scroll de a -64px). Se DESCARTÓ por VRAM: la tira
// entera son ~400 tiles únicos que, sumados al fondo (~495) y a los sprites
// de 104x104 (2 tortugas + 4 foot soldiers ≈ 540 tiles), desbordan los ~1400
// tiles de la VRAM. Técnica definitiva:
//  1. En VRAM vive UN solo frame del fuego: una celda de 64x64px = 64 tiles.
//  2. El tilemap de BG_A referencia esos MISMOS 64 tiles repetidos a lo ancho
//     del plano (8 celdas), con PRIORIDAD ALTA → se ve delante de BG_B y de
//     todos los sprites (que van con prioridad baja). Se dibuja UNA sola vez.
//  3. Cada FIRE_FRAME_INTERVAL frames de juego se PISAN esos 64 tiles con los
//     del frame siguiente. fire_tiles es un TILESET sin comprimir NI
//     deduplicar (NONE NONE en level1.res): los 64 tiles de cada frame están
//     contiguos en ROM y se indexan directo. Son 2KB por la cola DMA cada 8
//     frames — despreciable para el presupuesto de vblank.
// Ventajas sobre el truco del scroll: entra en VRAM y todas las celdas quedan
// EN FASE. Ademas, la banda del fuego SI scrollea (parallax): BG_A pasa a modo
// de scroll horizontal POR TILE, asi las filas del fuego se desplazan con la
// camara mientras las del HUD (arriba) quedan fijas. Como la celda de 64px se
// repite en todo el plano circular (512px = 8x64), el scroll envuelve sin
// costura y el fuego parece parte del mundo (como en el arcade).
// Paleta: el fuego COMPARTE la paleta de los foot soldiers → PAL2.
// ---------------------------------------------------------------------------
#define FIRE_CELL_TILES_W    8    // Celda de fuego: 8 tiles de ancho (64px)
#define FIRE_CELL_TILES_H    8    // 8 tiles de alto (64px)
#define FIRE_CELL_TILES      (FIRE_CELL_TILES_W * FIRE_CELL_TILES_H)   // 64
#define FIRE_FRAMES          8    // Frames de animación en fire_strip.png
#define FIRE_FRAME_INTERVAL  8    // Frames de juego entre cada frame de fuego
#define FIRE_Y_TILE          ((224 / 8) - FIRE_CELL_TILES_H)  // 20: banda inferior

// Parallax del fuego: scrollea a FIRE_SCROLL_NUM/FIRE_SCROLL_DEN de la camara.
//   1/1 = anclado al mundo (igual que el fondo) | 1/2 = mas lento que el fondo
//   >1 = mas rapido que el fondo (primer plano, lo mas cerca de la camara).
// (16/10) Pasa de 1/2 a 5/4: el fuego esta DELANTE de todo, asi que tiene que
// correr mas rapido que el escenario para leerse como primer plano (a 1/2 se
// veia como algo detras del fondo). Probar 3/2 si se quiere mas marcado.
// Como la celda se repite, esto solo cambia la VELOCIDAD de deriva, no la fase.
#define FIRE_SCROLL_NUM      5
#define FIRE_SCROLL_DEN      4
// El humo del techo de la 1-2 NO es primer plano (va detras de los sprites)
// y su mascara de prioridad sobre la capsula (SMOKE_FRONT_COL_*) esta
// calculada para 1/2: conserva su propio factor.
#define SMOKE_SCROLL_NUM     1
#define SMOKE_SCROLL_DEN     2

static u16 fireVramInd;  // Primer tile de VRAM de la celda del fuego
static const TileSet* fireTileSet = &fire_tiles;   // (15/12) los cuadros del fuego: fire_tiles (1-1, PAL2) o fire12_tiles (1-2, PAL0)
static u16 fireFrame;    // Frame de animación actual (0..7)
static u16 fireTimer;    // Contador hasta el próximo paso
static s16 fireScrollTbl[FIRE_CELL_TILES_H];  // H-scroll por tile de las 8 filas del fuego

// Carga el frame 0 y dibuja la celda repetida a lo ancho del plano, pegada al
// borde inferior. 'vramInd' es el primer tile libre (después del fondo).
// (15/12) 'ts' y 'pal': el 1-1 usa fire_tiles en PAL2 (la paleta de los foot soldiers); la sala del 1-2, fire12_tiles en PAL0
// (la paleta de la sala, igual que April y el humo).
static void fireInit(u16 vramInd, const TileSet* ts, u16 pal) {
    fireTileSet = ts;
    fireVramInd = vramInd;
    fireFrame   = 0;
    fireTimer   = 0;

    // La paleta PAL2 (fuego + foot soldiers) la carga levelFadeIn al final
    // del setup; acá solo se preparan tiles y tilemap.
    // Frame 0 a VRAM (64 tiles)
    VDP_loadTileData(ts->tiles, vramInd, FIRE_CELL_TILES, DMA);

    // Tilemap: la celda de 8x8 tiles repetida en las 64 columnas del plano.
    // fillTileMapRectInc incrementa el índice tile a tile en el mismo orden
    // (fila por fila) en que rescomp exporta el TILESET.
    for (u16 block = 0; block < BG_PLANE_W / FIRE_CELL_TILES_W; block++) {
        VDP_fillTileMapRectInc(BG_A,
                               TILE_ATTR_FULL(pal, TRUE, FALSE, FALSE, vramInd),
                               block * FIRE_CELL_TILES_W, FIRE_Y_TILE,
                               FIRE_CELL_TILES_W, FIRE_CELL_TILES_H);
    }

    // BG_A pasa a scroll horizontal POR TILE: la banda del fuego se desplaza
    // (fireUpdate) mientras el HUD queda clavado. El modo es GLOBAL a ambos
    // planos -> por eso bgUpdate() ahora alimenta la tabla completa de BG_B.
    VDP_setScrollingMode(HSCROLL_TILE, VSCROLL_PLANE);
    // Toda la tabla de BG_A arranca en 0 (HUD + banda vacia + fuego); las filas
    // del fuego las va pisando fireUpdate() con el offset de parallax.
    s16 zero[SCROLL_TILE_ROWS];
    for (u16 i = 0; i < SCROLL_TILE_ROWS; i++) zero[i] = 0;
    VDP_setHorizontalScrollTile(BG_A, 0, zero, SCROLL_TILE_ROWS, DMA);
}

// Avanza la animación del fuego + su scroll de parallax. Recibe la cámara y se
// llama una vez por frame en el bucle del nivel.
static void fireUpdate(s16 cameraX) {
    if (++fireTimer >= FIRE_FRAME_INTERVAL) {
        fireTimer = 0;
        fireFrame = (fireFrame + 1) & (FIRE_FRAMES - 1);
        // Pisar los MISMOS 64 tiles de VRAM con el frame siguiente. Cada tile
        // son 8 longwords → el frame N arranca en tiles + N*64*8. DMA_QUEUE:
        // la transferencia real (2KB) se hace en el próximo vblank.
        VDP_loadTileData(fireTileSet->tiles + (fireFrame * FIRE_CELL_TILES * 8),
                         fireVramInd, FIRE_CELL_TILES, DMA_QUEUE);
    }

    // Scroll de parallax de la banda: las 8 filas del fuego al mismo offset.
    s16 fscroll = (s16)(-(((s32)cameraX * FIRE_SCROLL_NUM) / FIRE_SCROLL_DEN));
    for (u16 i = 0; i < FIRE_CELL_TILES_H; i++) fireScrollTbl[i] = fscroll;
    VDP_setHorizontalScrollTile(BG_A, FIRE_Y_TILE, fireScrollTbl,
                                FIRE_CELL_TILES_H, DMA_QUEUE);
}

// ===========================================================================
// BOLA DE HIERRO — obstáculo que cae rebotando por las escaleras
// ===========================================================================
// Una esfera de metal de 32x32 (2 frames girando, paleta de los foot soldiers PAL2)
// aparece cada IRON_BALL_PERIOD frames en lo alto de la ESCALERA del nivel (X de
// mundo fija) y BAJA rebotando en DIAGONAL hacia el frente-derecha, cruzando las
// lanes hasta salir por abajo (como en el arcade). Si toca a un jugador le
// resta 1 barra de vida (via damagePlayer, con sus i-frames -> un solo golpe
// por pasada). (07/11) Y APLASTA a los foot soldiers que toca (como en el
// arcade; feedback de la comunidad), salvo a los que recien entran: tienen que
// llevar IRON_BALL_ENEMY_GRACE frames en juego (fuera de SPAWNING) y estar
// IRON_BALL_ENEMY_MARGIN px adentro de la pantalla (ver ironBallGraceTick).
//
// Dos bolas (30/08): MISMO arco (misma físca, misma
// escalera) pero cadencia distinta (IRON_BALL_PERIOD vs IRON_BALL_PERIOD2),
// para que no caigan siempre sincronizadas. Antes había una sola instancia
// como variable global; ahora las funciones toman un puntero a IronBall y
// se llaman una vez por bola (mismo patrón que robot/robot2 en showScene11).
//
// Modelo de coordenadas (igual que enemigos/jugador):
//   x = MUNDO, centro de la bola (pantalla = x - cameraX) -> queda anclada al
//       mundo: si la cámara scrollea durante la caída, la bola scrollea con él.
//   y = línea de CONTACTO en el eje vertical (misma escala que la lane/pies);
//       baja IRON_BALL_FALL_SPEED px/frame -> el descenso por la escalera.
//   z = altura del rebote sobre el contacto (offset VISUAL, como jumpZ); rebota
//       contra un "escalón" en z=0. La profundidad para el Y-sorting es 'y'.
// La colisión se mide en profundidad (|feetY - y|) + X de mundo: la bola pega a
// lo que esté a su MISMA profundidad y solapado en X, ignorando z (el cuerpo de
// los personajes es alto y el rebote nunca lo supera).
// ---------------------------------------------------------------------------
#define IRON_BALL_SIZE        32   // px (4x4 tiles), lado del frame
#define IRON_BALL_HALF        16
#define IRON_BALL_PERIOD     180   // frames entre bolas de la 1ra (~6s a 60fps)
#define IRON_BALL_PERIOD2    130   // cadencia de la 2da bola (~2.2s a 60fps) --
                                   // distinta a propósito de IRON_BALL_PERIOD
                                   // para que no caigan siempre juntas.
// La bola SIEMPRE baja por la escalera del nivel (X de mundo FIJA, medida sobre
// bg01_completa.png: la escalera ocupa ~508..620). Nace arriba de todo y rueda
// en diagonal hacia el frente-derecha (ROLL>0), como en el arcade. Las DOS
// bolas comparten el mismo arco: misma escalera, misma física.
#define IRON_BALL_STAIRS_X   535   // X de mundo del alto de la escalera (spawn)
#define IRON_BALL_START_Y     44   // Y del primer escalon (parte alta de la escalera)
#define IRON_BALL_EXIT_Y     236   // Y a la que ya salió por abajo -> se apaga
#define IRON_BALL_FALL_SPEED   2   // px/frame que desciende la línea de contacto
#define IRON_BALL_GRAVITY      1   // px/frame^2 del rebote
#define IRON_BALL_BOUNCE       10   // impulso de rebote hacia arriba (apex ~18px)
#define IRON_BALL_ROLL         1   // px/frame de deriva a la DERECHA (diagonal escalera)
#define IRON_BALL_ONSCREEN_MARGIN 40  // solo cae si el alto de la escalera esta en pantalla
#define IRON_BALL_HIT_X       26   // |dx| centro a centro (mundo) para golpear
#define IRON_BALL_HIT_Y       22   // |dy| en profundidad (pies) para golpear
#define IRON_BALL_ENEMY_GRACE  60   // (07/11) frames en juego antes de que la bola lo pueda aplastar
#define IRON_BALL_ENEMY_MARGIN 40   // (07/11) y su centro a esto adentro de los bordes de la pantalla

typedef struct {
    Sprite* sprite;
    s16     x;       // mundo, centro
    s16     y;       // línea de contacto (lane/pies)
    s16     z;       // altura del rebote (>= 0)
    s16     vz;      // velocidad vertical del rebote (+ = subiendo)
    bool    active;
    u16     timer;   // frames hasta el próximo spawn
    u16     period;  // cadencia de ESTA bola (IRON_BALL_PERIOD o _PERIOD2)
} IronBall;

static IronBall ironBall;
static IronBall ironBall2;

// (07/11) Frames que lleva cada soldier en juego (fuera de SPAWNING). Lo
// avanza ironBallGraceTick una vez por frame; la bola no aplasta a los que
// recien entran a la pantalla (salen de una puerta / del ascensor / caminando).
static u8 ironBallGrace[MAX_ENEMIES];

static void ironBallGraceTick(const Enemy* en) {
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        if (en[i].state == ENEMY_STATE_INACTIVE || en[i].state == ENEMY_STATE_SPAWNING)
            ironBallGrace[i] = 0;
        else if (ironBallGrace[i] < 255)
            ironBallGrace[i]++;
    }
}

// Crea el sprite (oculto) UNA vez al iniciar el nivel. (06/12) Usa PAL2 (foot soldiers,
// la carga levelFadeIn): asi los modos de color de las tortugas no le tocan los grises.
static void ironBallInit(IronBall* b, u16 period) {
    b->sprite = SPR_addSprite(&iron_ball, -IRON_BALL_SIZE, -IRON_BALL_SIZE,
                              TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (b->sprite) {
        SPR_setAnim(b->sprite, 0);            // 2 frames girando (auto-anim)
        SPR_setVisibility(b->sprite, HIDDEN);
    }
    b->active = FALSE;
    b->period = period;
    b->timer  = period;
}

// TRUE si la bola (activa) golpea un objetivo con centro X 'cx' (mundo) y pies
// 'cfy'. Mide en profundidad + X; ignora la altura del rebote (z).
static bool ironBallHits(const IronBall* b, s16 cx, s16 cfy) {
    s16 dx = cx - b->x;  if (dx < 0) dx = -dx;
    s16 dy = cfy - b->y; if (dy < 0) dy = -dy;
    return (dx <= IRON_BALL_HIT_X && dy <= IRON_BALL_HIT_Y);
}

// Física + colisiones + render de UNA bola. Llamar una vez por frame por cada
// instancia (ironBall, ironBall2) en el nivel.
static void ironBallUpdate(IronBall* b, s16 cameraX, Player** pls, u8 nPl, Enemy* en) {
    if (!b->sprite) return;

    // --- Spawn periódico desde la ESCALERA (una bola activa a la vez, POR
    //     INSTANCIA -- las dos bolas son independientes entre sí) ---
    if (!b->active) {
        if (b->timer > 0) b->timer--;
        if (b->timer == 0) {
            b->timer = b->period;   // reengancha el próximo ciclo (cadencia propia)
            // Solo cae si el alto de la escalera esta a la vista: la bola baja
            // SIEMPRE por esa escalera (X de mundo fija), no en lugares random.
            s16 stairScreenX = IRON_BALL_STAIRS_X - cameraX;
            if (stairScreenX >= IRON_BALL_ONSCREEN_MARGIN &&
                stairScreenX <= SCREEN_PIXEL_WIDTH - IRON_BALL_ONSCREEN_MARGIN) {
                b->x      = IRON_BALL_STAIRS_X;
                b->y      = IRON_BALL_START_Y;
                b->z      = 0;
                b->vz     = IRON_BALL_BOUNCE;   // arranca rebotando
                b->active = TRUE;
                SPR_setVisibility(b->sprite, VISIBLE);
            }
        }
        if (!b->active) return;
    }

    // --- Rebote vertical (z) sobre un "escalón" en z=0 ---
    b->z  += b->vz;
    b->vz -= IRON_BALL_GRAVITY;
    if (b->z <= 0) {
        b->z  = 0;
        b->vz = IRON_BALL_BOUNCE;
        XGM2_playPCMEx(iron_ball_sfx, sizeof(iron_ball_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    }

    // --- Descenso por la escalera + deriva horizontal ---
    b->y += IRON_BALL_FALL_SPEED;
    b->x += IRON_BALL_ROLL;

    // --- ¿Salió por abajo? -> apagar y esperar al próximo ciclo ---
    if (b->y >= IRON_BALL_EXIT_Y) {
        b->active = FALSE;
        SPR_setVisibility(b->sprite, HIDDEN);
        return;
    }

    // --- Colisiones ---
    // Jugador: 1 barra por pasada (los i-frames de damagePlayer evitan el
    // multi-golpe). attackerX = centro de la bola -> knockback alejándose.
    for (u8 k = 0; k < nPl; k++) {
        s16 pcx = getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2;
        if (!playerCanBeHit(pls[k])) continue;
        if (!ironBallHits(b, pcx, getPlayerY(pls[k]))) continue;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        damagePlayer(pls[k], b->x);
    }
    // (07/11) Foot soldiers: los aplasta (los mata y los lanza alejandolos de
    // la bola). No a los que recien entran (ironBallGrace / margen de pantalla).
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &en[i];
        if (!enemyCanBeHit(e) || ironBallGrace[i] < IRON_BALL_ENEMY_GRACE) continue;
        s16 ecx = getEnemyCenterX(e);
        s16 esx = (s16)(ecx - cameraX);
        if (esx < IRON_BALL_ENEMY_MARGIN || esx > SCREEN_PIXEL_WIDTH - IRON_BALL_ENEMY_MARGIN) continue;
        if (!ironBallHits(b, ecx, e->y)) continue;
        damageEnemy(e, (s16)(e->hp > 0 ? e->hp : ENEMY_HP));   // suena hit_foot adentro
        if (e->state == ENEMY_STATE_DEAD) {
            enemyDeathPush(e, b->x, 1, FALSE);   // (08/11) la explosion suena al caer
        }
    }

    // --- Render: pantalla = mundo - cámara; el rebote (z) sube el dibujo ---
    SPR_setPosition(b->sprite,
                    b->x - cameraX - IRON_BALL_HALF,
                    b->y - b->z - IRON_BALL_SIZE);
    SPR_setDepth(b->sprite, -(b->y));   // Y-sorting por profundidad
}

// Oculta la bola al terminar el nivel (que no quede congelada en la cutscene).
static void ironBallEnd(IronBall* b) {
    b->active = FALSE;
    if (b->sprite) SPR_setVisibility(b->sprite, HIDDEN);
}

// ===========================================================================
// HUD — marcos de P1 y P2 en la franja superior de 32px
// ===========================================================================
// El fondo del nivel deja libres sus 4 primeras filas de tiles (32px) y los
// marcos del HUD (72x32) van ahi como SPRITES: los sprites siempre quedan por
// encima de los planos, asi el marco queda sobre la accion sin depender de la
// prioridad de BG ni de gastar VRAM de tiles de fondo. P1 pegado al borde
// izquierdo, P2 al derecho. Comparten la paleta de las tortugas (PAL1, que
// carga initPlayer) -> no consumen linea de paleta propia.
// Cada marco es un SPRITE de 4 animaciones de 1 frame (una por tortuga, en
// orden de personaje). Se elige con SPR_setAnim(sprite, personajeElegido).
// Los CONTENIDOS (vidas, puntos, barra de vida) se dibujan aparte como tiles
// de BG_A (ver seccion siguiente).
// ---------------------------------------------------------------------------
// (las medidas del marco y los retratos viven ahora en src/hud.h)

static Sprite* hudSprite1    = NULL;
static Sprite* hudSprite2    = NULL;
static Sprite* hudSpriteTop  = NULL;   // (08/12) marco TOP (puntaje mas alto)
static Sprite* portraitSpr1  = NULL;
static Sprite* portraitSpr2  = NULL;
// (08/12) El cartel "PRESS START" del marco vacio del P2 ya viene dibujado en el propio marco (anims 4..7 de hud_2p).
// Fila del spritesheet de los marcos para cada tortuga. (09/10) Los marcos
// nuevos (tools/gen_hud_select.py) ya vienen en orden de personaje.
static const u8 hudAnimForChar[] = { 0, 1, 2, 3 };

// (27/09) CUELGUE "ILLEGAL INSTRUCTION" en el 2-1 tras un continue.
// Estos punteros son STATIC y sobreviven a la escena, pero sus sprites NO:
// SPR_reset (clearScene) y SPR_initEx sueltan TODO el pool de sprites. La
// seleccion de personaje crea los retratos (hudInitPortraits) y nunca los
// soltaba a mano, asi que portraitSpr1 (y el 2 en 2P) quedaban apuntando al
// pool VIEJO. En el primer continue de la partida, hudPortraitShow(0) veia
// el puntero "no NULL", no creaba nada y hacia SPR_setAnim sobre memoria que
// ahora es de OTRO sprite; al confirmar, hudPortraitHide(0) hacia
// SPR_releaseSprite de esa direccion: soltaba un sprite ajeno (p.ej. el de la
// tortuga -> "el P1 desaparecio") o metia una direccion corrida en el pool.
// Despues dos objetos compartian el mismo Sprite, uno le pisaba los campos al
// otro y SPR_update terminaba saltando a un onFrameChange basura.
// Regla: todo Sprite* static se olvida (NULL) cuando se resetea el motor.
static bool hudFront = FALSE;       // ver hudFramesToFront
// (08/12) Los dos jugadores del HUD (para el TOP: el puntaje mas alto). hudPlayerInit los anota.
static Player* hudPl[2] = { NULL, NULL };

static void hudForgetSprites(void) {
    hudFront     = FALSE;
    hudSprite1   = NULL;
    hudSprite2   = NULL;
    hudSpriteTop = NULL;
    portraitSpr1 = NULL;
    portraitSpr2 = NULL;
    hudPl[0] = hudPl[1] = NULL;     // (08/12) los jugadores del TOP los vuelve a dar hudPlayerInit
}

// Crea los marcos del HUD y los retratos de tortuga como sprites de alto
// nivel. En 1 jugador solo se crean los de P1. No consume VRAM de planos
// (los tiles viven en el area de sprites del motor, SPR_initEx). Los sprites
// se liberan solos en clearScene (SPR_reset) al terminar la escena.
// Columna de tile donde arranca el HUD del jugador k (los marcos).
u16 hudPlayerCol(u8 k) {
    return (k == 0) ? HUD_P1_BASECOL : HUD_P2_BASECOL;
}

// (08/12) Anim del marco del P2 mientras esta VACIO: las anims 4..7 de hud_2p (marco con la cabecita y el "PRESS START"
// de una tortuga). Muestra la tortuga que el P2 tendria por defecto (la primera libre despues de la del P1).
static u8 hudInviteAnim(void) {
    return (u8)(4 + (charFirstFree((s8)personajeSeleccionado) & 3));
}

u8 hudCompact = 0;

static void hudCreateSprites(void) {
    // hudInit va siempre despues del SPR_initEx de la escena: cualquier
    // puntero que quedara de antes es invalido (ver hudForgetSprites).
    hudForgetSprites();
    // (17/09) Los marcos bajan HUD_FRAME_Y (4px) para que el interior caiga
    // sobre la grilla de tiles -- ver la nota larga en hud.h -- y los RETRATOS
    // ya no se crean: el HUD de partida va limpio, como el arcade. Vuelven a
    // aparecer solo mientras alguien elige tortuga (continue o entrada del P2).
    hudSprite1 = SPR_addSprite(hudCompact ? &hud_1p_c : &hud_1p, HUD_P1_X, HUD_FRAME_Y,
                               TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (hudSprite1)
        SPR_setAnim(hudSprite1, hudAnimForChar[personajeSeleccionado & 3]);

    // El marco del P2 se crea SIEMPRE (17/09): con dos jugadores es el suyo, y
    // con uno queda vacio para invitarlo a entrar ("PRESS START", ver
    // p2JoinPoll). (08/12) Anims 0..3 = marco con la tortuga, 4..7 = marco vacio con cabecita y cartel.
    hudSprite2 = SPR_addSprite((hudCompact == HUDC_ALL) ? &hud_2p_c : &hud_2p, HUD_P2_X, HUD_FRAME_Y,
                               TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (hudSprite2)
        SPR_setAnim(hudSprite2, (cantidadJugadores == 2) ? hudAnimForChar[personaje2Seleccionado & 3]
                                                         : hudInviteAnim());

    // (08/12) Marco TOP: el cartel en el color de la tortuga que va ganando (hudTopUpdate lo cambia).
    hudSpriteTop = SPR_addSprite((hudCompact == HUDC_ALL || hudCompact == HUDC_P1_TOP) ? &hud_top_c : &hud_top, HUD_TOP_X, HUD_FRAME_Y,
                                 TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (hudSpriteTop)
        SPR_setAnim(hudSpriteTop, hudAnimForChar[personajeSeleccionado & 3]);
}

// (30/10) TILES PERDIDOS DEL HUD ("PRESS START" con basura, sin borde). SGDK sube los tiles
// de un sprite por la cola de DMA, que en NTSC admite 7200 bytes por frame (comprimido o no).
// Si en un frame se piden mas, loadTiles() descarta la subida SIN AVISO y igual la da por
// hecha: un sprite que no cambia de frame, como el marco, queda para siempre con lo que haya
// en esa VRAM. Hay dos disparadores:
//   a) el arranque del nivel: marcos (1 KB c/u) + tortugas (5,4 KB por frame) + enemigos;
//   b) (31/10, el mas comun) SPR_defragVRAM -- lo llama sprVramFits cuando entra un enemigo y
//      la VRAM esta fragmentada, y SPR_addSpriteSafe -- RE-ASIGNA la VRAM de TODOS los sprites
//      y pide que todos los que se mudaron suban sus tiles en el mismo SPR_update: pasan los
//      7200 bytes, se pierden varias subidas y el marco queda con restos de lo que habia
//      antes en su lugar nuevo (en la captura, el globo "Tonight I dine on turtle soup").
// Defensas (hudHealTick, una vez por frame desde hudPlayerUpdate, antes del SPR_update):
//   1. hudInit sube los marcos en SU PROPIO frame (SPR_update + vblank), antes de las tortugas.
//   2. Si el tile base de un marco cambio (se lo mudaron) o recien arranca el HUD, se vuelve a
//      pedir la subida a los 2, 6 y 20 frames (cuando la cola ya se vacio).
//   3. Cada HUD_HEAL_PERIOD frames se pide de nuevo igual, pase lo que pase: 1-2 KB de DMA cada
//      ~1 s, y cualquier corrupcion que no hayamos previsto se arregla sola.
// El bit es el NEED_TILES_UPLOAD de sprite_eng.c (privado de SGDK): el motor lo atiende en el
// SPR_update siguiente si el sprite esta visible.
#define SPR_REQ_TILES_UPLOAD  0x0004
static void sprRequestUpload(Sprite* s) {
    if (s) s->status |= SPR_REQ_TILES_UPLOAD;
}
#define HUD_HEAL_PERIOD  64    // frames entre pedidos periodicos
static u32 hudTickT   = 0xFFFFFFFFUL;   // vtimer del ultimo tick (una vez por frame)
static u16 hudTickN   = 0;              // frames desde hudInit
static u16 hudIdx[3]  = { 0xFFFF, 0xFFFF, 0xFFFF };   // tile base visto: marco 1, marco 2, TOP
static u8  hudMovedT  = 0xFF;           // frames desde el ultimo cambio (0xFF = nada pendiente)

static void hudRefreshTiles(void) {
    sprRequestUpload(hudSprite1);
    sprRequestUpload(hudSprite2);
    sprRequestUpload(hudSpriteTop);
}

void hudHealSoon(void) {
    hudMovedT = 0;
}

// (09/12) PRESS START con BRILLO: mientras el marco del P2 esta VACIO (anims 4..7 de hud_2p) alterna sus 2 cuadros: el
// cartel de su color y el cartel en blanco, HUD_INVITE_PERIOD frames cada uno (como el "PRESS START" verde / blanco del HUD
// anterior, 32 frames). El sprite es time 0: se cambia a mano, y el cuadro nuevo sube sus tiles por la cola de DMA (~2 KB;
// si se perdiera, el repaso periodico de hudHealTick lo vuelve a subir). Al entrar el P2 (SPR_setAnim a 0..3) no se toca.
#define HUD_INVITE_PERIOD  32
static void hudInviteTick(void) {
    if (!hudSprite2 || hudSprite2->animInd < 4) return;
    s16 f = (s16)((hudTickN / HUD_INVITE_PERIOD) & 1);
    if (hudSprite2->frameInd != f) SPR_setFrame(hudSprite2, f);
}

static void hudHealTick(void) {
    if (vtimer == hudTickT) return;        // hay un hudPlayerUpdate por jugador: una vez por frame
    hudTickT = vtimer;
    hudTickN++;
    hudInviteTick();

    Sprite* watch[3] = { hudSprite1, hudSprite2, hudSpriteTop };
    for (u8 i = 0; i < 3; i++) {
        if (!watch[i]) continue;
        u16 idx = (u16)(watch[i]->attribut & TILE_INDEX_MASK);
        if (idx != hudIdx[i]) { hudIdx[i] = idx; hudMovedT = 0; }
    }
    if (hudMovedT != 0xFF) {
        hudMovedT++;
        if (hudMovedT == 2 || hudMovedT == 6 || hudMovedT == 20) hudRefreshTiles();
        if (hudMovedT >= 20) hudMovedT = 0xFF;
    }
    if ((hudTickN % HUD_HEAL_PERIOD) == 0) hudRefreshTiles();
}

void hudInit(void) {
    hudCreateSprites();
    hudTickN  = 0;
    hudTickT  = 0xFFFFFFFFUL;
    hudMovedT = 0xFF;
    for (u8 i = 0; i < 3; i++) hudIdx[i] = 0xFFFF;   // el primer tick lo toma como "recien puesto"
    SPR_update();                  // los tiles de los marcos suben ahora, solos en la cola
    SYS_doVBlankProcess();
}

// Retratos a pedido (17/09). Se crean solo mientras un jugador esta ELIGIENDO
// tortuga -- al continuar, o cuando el P2 se suma en plena partida -- y se
// sueltan al confirmar. Cuestan 16 tiles de sprite cada uno, que asi no se
// pagan durante toda la partida.
static Sprite* hudPortraitShow(u8 k, u8 ch) {
    Sprite** slot = (k == 0) ? &portraitSpr1 : &portraitSpr2;
    if (!*slot)
        *slot = SPR_addSprite(&turtle_portrait,
                              (k == 0) ? PORTRAIT_P1_X : PORTRAIT_P2_X, PORTRAIT_Y,
                              TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (*slot) {
        SPR_setAnim(*slot, ch);
        if (hudFront) SPR_setDepth(*slot, SPR_MIN_DEPTH);
    }
    return *slot;
}

void hudFramesToFront(void) {
    hudFront = TRUE;
    Sprite* s[] = { hudSprite1, hudSprite2, hudSpriteTop, portraitSpr1, portraitSpr2 };
    for (u8 i = 0; i < 5; i++)
        if (s[i]) SPR_setDepth(s[i], SPR_MIN_DEPTH);
}
static void hudPortraitHide(u8 k) {
    Sprite** slot = (k == 0) ? &portraitSpr1 : &portraitSpr2;
    if (*slot) { SPR_releaseSprite(*slot); *slot = NULL; }
}

// La pantalla de SELECCION DE PERSONAJE si quiere los retratos fijos: son su
// razon de ser. Se llama despues de hudInit().
void hudInitPortraits(void) {
    hudPortraitShow(0, personajeSeleccionado);
    if (cantidadJugadores == 2) hudPortraitShow(1, personaje2Seleccionado);
}

// ===========================================================================
// HUD — contenido dinámico: barra de vida + vidas + puntaje
// ===========================================================================
// Todo entra en el marco original (72x32), que deja 2 filas de tiles de
// interior útil. Distribución estilo arcade (compacta):
//   fila 1 -> PUNTAJE (arriba, alineado a la derecha, cols 4..7 del marco)
//   fila 2 -> [VIDAS]  [BARRA]       vidas a la IZQUIERDA, barra a la derecha
//
// La BARRA DE VIDA se dibuja como TILES en BG_A (prioridad alta), NO como
// sprite: no consume presupuesto del motor de sprites (SPR_initEx) ni depende
// del layering sprite/plano. La barra es de 32x8 (una fila de tiles): un frame
// (4x1 = 4 tiles) vive en VRAM por jugador y, al recibir un golpe, se pisa con
// el frame siguiente via DMA (misma técnica de streaming que el fuego).
// Comparte PAL1 (paleta de las tortugas): el PNG está indexado en esa misma
// paleta.
//
// VIDAS y PUNTAJE van como TEXTO con la fuente arcade del HUD (hud_font, via
// VDP_drawText) sobre BG_A. Se dibujan en PAL1 (paleta de las tortugas): la
// fuente está indexada sobre esa misma paleta (indices 11/13 -> lavanda/gris).
// ---------------------------------------------------------------------------
// Posiciones (en tiles) RELATIVAS a la columna donde arranca el marco.
// (08/12) HUD NUEVO (marcos de 78 px que arrancan en x = 37 y 205, o sea 5 px adentro de su columna base;
// geometria completa en tools/gen_hud_new.py):
//   vidas: DOS digitos (decenas y unidades) en las cols 3 y 4, filas 2-3;
//   barra: bloque de 4x2 tiles desde la col 5, filas 2-3 (la barra arranca 3 px adentro del bloque);
//   puntaje: texto alineado a la derecha, cols 4..8, fila 1 (09/12; el 08/12 era un digito de continues).
// El puntaje ya no va en el marco de cada jugador: esta en el TOP (hudTopUpdate).
#define HUD_LIVES_COL   3   // decenas; las unidades, en la col 4
#define HUD_LIVES_ROW   2   // el dígito es de 2 filas: ocupa 2 y 3
#define HUD_BAR_COL     5
#define HUD_BAR_ROW     2   // la barra es de 2 filas: ocupa 2 y 3
// (09/12) PUNTAJE del jugador arriba a la derecha del marco (donde el 08/12 se habia puesto el numerito de continues): fila 1,
// alineado a la derecha, en las cols 4..8 (5 digitos: un u16 llega a 65535).
#define HUD_SCORE_COL   4
#define HUD_SCORE_W     5
#define HUD_SCORE_ROW   1
// TOP (marco de 85 px desde x = 118): el puntaje, 4 digitos con la fuente del HUD, en las cols 20..23 de la pantalla.
#define HUD_TOP_COL     20
#define HUD_TOP_ROW     1
#define HUD_TOP_DIGITS  4
// Fila de texto bajo el TOP (MEGA MODE / ARCADE / CONTINUE? n).
#define HUD_MSG_ROW     3

// Convierte un u16 a decimal sin ceros a la izquierda. Devuelve la longitud.
static u16 uintToDec(u16 v, char* out) {
    char tmp[6];
    u16  n = 0;
    if (v == 0) { out[0] = '0'; out[1] = 0; return 1; }
    while (v > 0) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    for (u16 i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    out[n] = 0;
    return n;
}

// Carga en VRAM el frame 'frame' de la barra (0 = llena .. 10 = vacía),
// pisando los HPBAR_FRAME_TILES tiles del bloque. Los tiles de cada frame
// están contiguos y sin deduplicar en ROM (NONE NONE): frame N arranca en el
// tile N*HPBAR_FRAME_TILES -> N*HPBAR_FRAME_TILES*8 longwords.
// DMA_QUEUE: la transferencia se hace en el próximo vblank.
// (09/10) hp_bar trae una barra por tortuga, con sus colores
// (tools/gen_hud_select.py): tortuga ch, frame f -> frame (ch * 11 + f).
#define HPBAR_FRAMES  (PLAYER_MAX_HEALTH + 1)
static const u32* hpBarTiles(u8 ch, u8 frame) {
    if (ch > 3) ch = 0;
    return hp_bar.tiles + (u32)(ch * HPBAR_FRAMES + frame) * HPBAR_FRAME_TILES * 8;
}
static void hpBarSetFrame(u16 barVram, u8 ch, u8 frame) {
    VDP_loadTileData(hpBarTiles(ch, frame), barVram, HPBAR_FRAME_TILES, DMA_QUEUE);
}

// Inicializa el bloque de barra de un jugador: carga el frame lleno a VRAM y
// dibuja su tilemap 4x2 en BG_A (prioridad alta, PAL1) dentro del marco.
// (26/09) Plano del HUD: BG_A salvo en los niveles con capa lejana (freeway),
// donde BG_A es la ruta y el HUD va en BG_B (prioridad alta, filas 0-3 fijas).
static VDPPlane hudPlane = BG_A;
void hudSetPlane(VDPPlane plane) { hudPlane = plane; }

static void hpBarInit(u16 barVram, u16 baseCol, u8 ch) {
    VDP_loadTileData(hpBarTiles(ch, 0), barVram, HPBAR_FRAME_TILES, DMA);
    // fillTileMapRectInc incrementa el índice tile a tile (fila por fila), el
    // mismo orden en que quedan los tiles de cada frame en el tileset.
    VDP_fillTileMapRectInc(hudPlane,
                           TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, barVram),
                           baseCol + HUD_BAR_COL, HUD_BAR_ROW,
                           HPBAR_FRAME_TILES_W, HPBAR_FRAME_TILES_H);
}

// Vidas: (08/12) DOS digitos verdes de 8x16 (hud_lives), mismo streaming que la barra. Las vidas pasan de 9
// pero el tope de OPCIONES es 9: se muestran "00".."99".
static const u32* hudLivesTiles(u8 d) {
    if (d > 9) d = 9;
    return hud_lives.tiles + (u32)d * HUDLIVES_TILES * 8;
}
static void hudLivesSet(u16 vram, s16 lives) {
    if (lives < 0)  lives = 0;
    if (lives > 99) lives = 99;
    VDP_loadTileData(hudLivesTiles((u8)(lives / 10)), vram,                  HUDLIVES_TILES, DMA_QUEUE);
    VDP_loadTileData(hudLivesTiles((u8)(lives % 10)), (u16)(vram + HUDLIVES_TILES), HUDLIVES_TILES, DMA_QUEUE);
}
static void hudLivesInit(u16 vram, u16 baseCol) {
    VDP_loadTileData(hudLivesTiles(0), vram,                       HUDLIVES_TILES, DMA);
    VDP_loadTileData(hudLivesTiles(0), (u16)(vram + HUDLIVES_TILES), HUDLIVES_TILES, DMA);
    for (u8 i = 0; i < 2; i++)
        VDP_fillTileMapRectInc(hudPlane,
                               TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, (u16)(vram + i * HUDLIVES_TILES)),
                               baseCol + HUD_LIVES_COL + i, HUD_LIVES_ROW,
                               HUDLIVES_TILES_W, HUDLIVES_TILES_H);
}

// (09/12) Puntaje del jugador (arriba a la derecha del marco). Texto con la fuente del HUD (como el del TOP), alineado a la
// derecha y con al menos 4 digitos ("0084"); sube a 5 cuando pasa de 9999. (El 08/12 aca iba el numerito de los continues que
// quedan; no era lo que se queria: el puntaje.)
static void hudScoreDraw(u16 baseCol, u16 score) {
    char buf[HUD_SCORE_W + 1];
    buf[HUD_SCORE_W] = 0;
    u16 v = score;
    for (s8 i = HUD_SCORE_W - 1; i >= 0; i--) { buf[i] = (char)('0' + (v % 10)); v /= 10; }
    const char* shown = buf;
    while (shown < buf + HUD_SCORE_W - 4 && *shown == '0') shown++;
    const u16 len = (u16)(buf + HUD_SCORE_W - shown);
    VDP_clearText(baseCol + HUD_SCORE_COL, HUD_SCORE_ROW, HUD_SCORE_W);
    VDP_drawText(shown, baseCol + HUD_SCORE_COL + HUD_SCORE_W - len, HUD_SCORE_ROW);
}

// Borra el contenido dinámico del HUD de un bloque (barra + vidas + continues).
// Lo usa el marco vacío del P2 en 1 jugador. (08/12) cols base + 3 .. base + 10, filas 1..3.
static void hudClearBlock(u16 baseCol) {
    VDP_clearTileMapRect(hudPlane, baseCol + HUD_LIVES_COL, HUD_SCORE_ROW, HUD_TILE_W - HUD_LIVES_COL, 3);
}

// ---------------------------------------------------------------------------
// (08/12) TOP: el puntaje mas alto de los jugadores en juego, en el marco del centro. El cartel "TOP" va en el
// color de la tortuga que va ganando (si empatan, la del P1); los 4 digitos son TEXTO con la fuente del HUD
// (hud_font, PAL1), sin tiles propios; el puntaje de OPCIONES cuenta enemigos y no pasa de 9999.
// Se redibuja solo cuando cambia el puntaje o quien gana. Lo llama hudPlayerUpdate del P1.
// Debajo (fila 3) va el texto del modo: MEGA MODE / ARCADE (lo pisa CONTINUE? mientras alguien cuenta).
// ---------------------------------------------------------------------------
static s32 hudTopScore = -1;    // ultimo puntaje dibujado (-1 = forzar)
static s8  hudTopChar  = -1;    // ultima tortuga del cartel

static void hudTopUpdate(void) {
    s32  best = 0;
    u8   leader = 0;
    bool have = FALSE;
    for (u8 k = 0; k < 2; k++) {
        if (!hudPl[k]) continue;
        s32 sc = (s32)getPlayerScore(hudPl[k]);
        if (!have || sc > best) { best = sc; leader = k; have = TRUE; }   // empate: el primero (P1)
    }
    if (best > 9999) best = 9999;
    u8 ch = hudPl[leader] ? (u8)(hudPl[leader]->charIndex & 3) : 0;
    if (ch != (u8)hudTopChar) {
        if (hudSpriteTop) SPR_setAnim(hudSpriteTop, hudAnimForChar[ch]);
        hudTopChar = (s8)ch;
    }
    if (best != hudTopScore) {
        char buf[HUD_TOP_DIGITS + 1];
        s32 v = best;
        for (s8 i = HUD_TOP_DIGITS - 1; i >= 0; i--) { buf[i] = (char)('0' + (v % 10)); v /= 10; }
        buf[HUD_TOP_DIGITS] = 0;
        VDP_drawText(buf, HUD_TOP_COL, HUD_TOP_ROW);
        hudTopScore = best;
    }
}

// Texto del modo de juego bajo el TOP, centrado entre los dos marcos (cols 15..24). En LITE no hay seleccion de modo
// (siempre MEGA MODE). Lo dibuja hudPlayerInit del P1 y lo vuelve a poner contDrawText al terminar un continue.
#define HUD_MODE_COL_MIN  15
#define HUD_MODE_COL_MAX  24
// (09/12) El texto del modo se arma con tiles PROPIOS (hasta 10 en VRAM: 5 en el bloque del P1 y 5 en el del P2, hudModeVram) =
// copia de los glifos de hud_font: (1) corrida 4 px a la derecha si la cantidad de letras es IMPAR (MEGA MODE / MODO MEGA, 9),
// para quedar centrada en el marco del TOP (X 118..203, centro 160) sin depender de la grilla de 8 px; (2) BAJADA 1 px, para
// dejar libre la linea negra de sombra que ahora trae el marco del TOP en y = 23 (el texto arranca en y = 25).
// La franja del HUD termina en y = 31, asi que un glifo de 8 filas bajado 1 px perderia la fila de abajo (la sombra) y las letras
// se verian cortadas. Por eso cada glifo se COMPRIME a 7 filas: se le saca la fila interna que menos se nota (la que mas se parece
// a sus vecinas, hudModeGlyph7) y se conservan la fila de arriba y la sombra de abajo.
static u16 hudModeVram[2];                   // base de cada mitad (0 = todavia no se asignaron: se usa el texto comun)
static u32 hudModeBuf[HUD_MODE_TILES_PP * 2 * 8];

// (17/12) Copia el glifo a RAM con FAR_SAFE: en espanol / portugues hud_font_lat esta en la zona FAR (mas alla de los 3 MB) y leer
// ->tiles crudo daba tiles de otro banco (texto "MODO MEGA" roto; reporte del musico). En ingles la fuente es NEAR y no cambia nada.
static u32 hudModeGlyphBuf[8];
static const u32* hudModeGlyph(char c) {
    const s16 t = (s16)((u8)c - 32);
    const TileSet* f = LRESLAT(hud_font);
    if (t < 0 || t >= (s16)f->numTile) return NULL;
    memcpy(hudModeGlyphBuf, FAR_SAFE(f->tiles + (u32)t * 8, 32), 32);
    return hudModeGlyphBuf;
}

// pixeles (nibbles) distintos entre dos filas de tile
static u16 hudModeRowDiff(u32 x, u32 y) {
    u32 d = x ^ y;
    u16 n = 0;
    while (d) { if (d & 0xF) n++; d >>= 4; }
    return n;
}

// Glifo comprimido: out[0..6] = las 8 filas del glifo menos la fila interna (1..6) mas parecida a sus vecinas. Sin glifo: ceros.
static void hudModeGlyph7(char c, u32* out) {
    const u32* g = hudModeGlyph(c);
    if (!g) { for (u16 i = 0; i < 7; i++) out[i] = 0; return; }
    u16 best = 1, bestCost = 0xFFFF;
    for (u16 k = 1; k <= 6; k++) {
        const u16 cost = (u16)(hudModeRowDiff(g[k], g[k - 1]) + hudModeRowDiff(g[k], g[k + 1]));
        if (cost < bestCost) { bestCost = cost; best = k; }
    }
    u16 o = 0;
    for (u16 i = 0; i < 8; i++) if (i != best) out[o++] = g[i];
}

static void hudModeLabel(void) {
    const char* txt = (gameMode == GAME_MODE_ARCADE) ? TXT_HUD_MODE_ARCADE : TXT_HUD_MODE_MEGA;
    u16 len = 0;
    while (txt[len]) len++;
    VDP_clearText(HUD_MODE_COL_MIN, HUD_MSG_ROW, HUD_MODE_COL_MAX - HUD_MODE_COL_MIN + 1);
    const bool shift = (len & 1) != 0;                           // 4 px a la derecha
    const u16  nt    = (u16)(len + (shift ? 1 : 0));
    if (!hudModeVram[0] || nt > HUD_MODE_TILES_PP * 2) {         // sin VRAM asignada: texto comun, centrado en tiles
        u16 col = (u16)(HUD_MODE_COL_MIN + ((HUD_MODE_COL_MAX - HUD_MODE_COL_MIN + 1) - len) / 2);
        VDP_drawText(txt, col, HUD_MSG_ROW);
        return;
    }
    for (u16 j = 0; j < nt; j++) {
        u32 ga[7], gb[7];
        const bool ha = (shift && j > 0), hb = (j < len);
        if (ha) hudModeGlyph7(txt[j - 1], ga);                   // tile de la izquierda (su mitad derecha entra)
        if (hb) hudModeGlyph7(txt[j], gb);
        u32* d = hudModeBuf + j * 8;
        d[0] = 0;                                                // fila nueva de arriba, vacia (1 px mas abajo)
        for (u16 y = 0; y < 7; y++) {
            const u32 pa = ha ? ga[y] : 0, pb = hb ? gb[y] : 0;
            d[y + 1] = shift ? (u32)((pa << 16) | (pb >> 16)) : pb;   // 4 px a la derecha (4 bits por pixel: 16 bits)
        }
    }
    const u16 n0 = (nt < HUD_MODE_TILES_PP) ? nt : HUD_MODE_TILES_PP;
    VDP_loadTileData(hudModeBuf, hudModeVram[0], n0, CPU);
    if (nt > n0) VDP_loadTileData(hudModeBuf + n0 * 8, hudModeVram[1], (u16)(nt - n0), CPU);
    const u16 col = (u16)((160 - 4 * len) / 8);                  // 9 letras: col 15 (+4 px)
    const VDPPlane pl = VDP_getTextPlane();
    const u16 pal = VDP_getTextPalette(), pri = VDP_getTextPriority();
    for (u16 j = 0; j < nt; j++) {
        const u16 vr = (j < HUD_MODE_TILES_PP) ? (u16)(hudModeVram[0] + j) : (u16)(hudModeVram[1] + j - HUD_MODE_TILES_PP);
        VDP_setTileMapXY(pl, TILE_ATTR_FULL(pal, pri, FALSE, FALSE, vr), (u16)(col + j), HUD_MSG_ROW);
    }
}

// Prepara el HUD de un jugador. Llamar DESPUÉS de initPlayer (PAL1 cargada) y
// de fijar paleta/plano de texto. Fuerza el primer dibujado de cada elemento.
void hudPlayerInit(HudPlayer* h, Player* pl, u16 baseCol, u16 barVram) {
    h->pl         = pl;
    h->baseCol    = baseCol;
    h->barVram    = barVram;
    h->livesVram  = (u16)(barVram + HPBAR_FRAME_TILES);
    h->contVram   = (u16)(h->livesVram + 2 * HUDLIVES_TILES);
    h->lastHealth = -1;   // -1 = fuerza el primer redibujo
    h->lastLives  = -1;
    h->lastCont   = -1;
    hudClearBlock(baseCol);
    hpBarInit(barVram, baseCol, pl->charIndex);
    hudLivesInit(h->livesVram, baseCol);
    hudScoreDraw(baseCol, getPlayerScore(pl));
    h->lastCont   = (s16)getPlayerScore(pl);
    // (08/12) TOP: se anota el jugador de este marco y se fuerza el redibujo del puntaje y del cartel.
    const u8 k = (baseCol == HUD_P1_BASECOL) ? 0 : 1;
    hudPl[k]    = pl;
    hudTopScore = -1;
    hudTopChar  = -1;
    if (k == 0) {
        // (09/12) tiles del texto del modo: 5 al final del bloque del P1 y 5 al final del bloque del P2 (bloques seguidos).
        hudModeVram[0] = (u16)(barVram + HUD_MODE_VRAM_OFF);
        hudModeVram[1] = (u16)(barVram + HUD_VRAM_PER_PLAYER + HUD_MODE_VRAM_OFF);
        hudModeLabel();
    }
}

// Redibuja SOLO los elementos que cambiaron. Llamar una vez por frame.
void hudPlayerUpdate(HudPlayer* h) {
    hudHealTick();
    s16 hp    = getPlayerHealth(h->pl);
    s16 lives = (s16)getPlayerLives(h->pl);

    if (hp != h->lastHealth) {
        s16 frame = PLAYER_MAX_HEALTH - hp;
        if (frame < 0)                 frame = 0;
        if (frame > PLAYER_MAX_HEALTH) frame = PLAYER_MAX_HEALTH;
        hpBarSetFrame(h->barVram, h->pl->charIndex, (u8)frame);
        h->lastHealth = hp;
    }

    // (08/12) Las vidas son DOS digitos verdes a la izquierda de la barra ("03").
    if (lives != h->lastLives) {
        hudLivesSet(h->livesVram, lives);
        h->lastLives = lives;
    }

    // (09/12) Arriba a la derecha: el puntaje del jugador (lastCont guarda el ultimo dibujado, como s16).
    const u16 sc = getPlayerScore(h->pl);
    if ((s16)sc != h->lastCont) {
        hudScoreDraw(h->baseCol, sc);
        h->lastCont = (s16)sc;
    }

    // (08/12) El TOP lo atiende el P1 (el unico HUD que siempre existe).
    if (h->baseCol == HUD_P1_BASECOL) hudTopUpdate();
}

// ===========================================================================
// SISTEMA DE CONTINUES — "CONTINUE?" con cuenta regresiva en el HUD
// ===========================================================================
// Cuando un jugador se queda sin vidas, su marco de HUD muestra "CONTINUE?"
// con una cuenta de 9 a 0 (~1s por dígito). El nivel SIGUE corriendo (estilo
// arcade): el compañero vivo puede seguir jugando. Si el muerto presiona
// START (de SU joystick) con continues disponibles, entra a la selección de
// tortuga: el retrato del borde cambia con los direccionales (saltando la
// tortuga del otro jugador) y START confirma -> revive donde cayó con vidas
// y barra completas. Si la cuenta llega a 0 sin continuar, el jugador queda
// fuera; en 2P el compañero vivo sigue solo.
// ---------------------------------------------------------------------------
#define CONT_START_SECONDS  9   // Cuenta inicial
// (02/11) Con la cuenta GRANDE (un solo jugador) suena el tema del continue
// (music_continue, 35 s, sin loop) y la cuenta dura lo mismo para que suene
// entero: 34..0 a un digito por segundo (el 0 tambien dura 1 s) = 35 s. Si se
// cambia el vgm, ajustar esto (segundos del vgm - 1).
// (03/11) Arranca en 15: el vgm ya no tiene que sonar entero (se corta con la cuenta).
#define CONT_SOLO_START_SECONDS 15
// El texto del continue se dibuja CENTRADO en el hueco entre los dos marcos
// del HUD (pantalla de 40 columnas; los marcos ocupan 5..13 y 26..34, el
// centro queda ~20): "CONTINUE?" (9 chars) + el dígito de la cuenta van
// juntos desde la columna 15, en la fila 3 (HUD_MSG_ROW, bajo el TOP). Ambos jugadores
// usan la misma posición central.
#define CONT_MSG_COL        15  // Columna inicial del mensaje centrado
#define CONT_MSG_TOTAL_W    11  // "CONTINUE?" (9) + hasta 2 dígitos (cols 15..25; los marcos arrancan en la 26)

// ContState / ContPlayer viven en hud.h (26/09: el 2-1 tambien los usa).

// Dibuja/limpia el texto "CONTINUE?" + cuenta, centrado entre los HUD.
// seconds >= 0 dibuja etiqueta + dígito; seconds < 0 solo limpia todo el
// mensaje (no redibuja la etiqueta: era el bug de las letras fantasma que
// quedaban al continuar).
// (02/11) Con UN solo jugador en juego (los demas fuera) el arcade muestra la
// cuenta grande, en rojo, en el centro de la pantalla (gameover.c: sprites, el
// plano del nivel no se toca). contSolo lo fija continuePoll antes de dibujar;
// si no hay VRAM de sprites se cae al texto del HUD.
static bool contSolo;
static u16  contBigFail;      // (04/11) cuadros seguidos sin poder dibujar la cuenta grande

// (02/11) Tema del CONTINUE: suena mientras la cuenta va grande en el centro (un
// solo jugador) y, al terminar (START, o el compañero vuelve), se reanuda el
// tema del nivel desde el principio, como el arcade.
#define CONT_MUSIC_VOL  90
static bool contMusicOn;
static void contMusic(bool on) {
    if (on == contMusicOn) return;
    contMusicOn = on;
    if (on) {
        if (!bgmEnabled) return;     // (24/11) MUSIC OFF
        XGM2_setFMVolume(musicScaleVol(CONT_MUSIC_VOL));   // (11/12) volumen de OPTIONS
        XGM2_setPSGVolume(musicScaleVol(CONT_MUSIC_VOL));
        musicPlayTrack(music_continue);   // (28/11) del paquete music_pack
    } else if (lastMusic) {
        playMusicVol(lastMusic, lastMusicVol);
    }
}

static void contDrawText(HudPlayer* h, s8 seconds) {
    (void)h;
    VDP_clearText(CONT_MSG_COL, HUD_MSG_ROW, CONT_MSG_TOTAL_W);
    if (seconds < 0) { contBigHide(); contMusic(FALSE); contBigFail = 0; hudModeLabel(); return; }   // (08/12) vuelve MEGA MODE / ARCADE
    if (contSolo) {
        // (04/11) Un solo jugador: SOLO la cuenta grande, nunca la chica del
        // HUD. Si no hay VRAM de sprites todavia (nivel lleno), no se dibuja
        // nada y continuePoll reintenta cada cuadro (contBigShow desfragmenta
        // la VRAM). Recien despues de ~3 s sin lograrlo cae al texto del HUD.
        contMusic(TRUE);
        if (contBigShow(seconds)) { contBigFail = 0; return; }
        if (contBigFail < 180) { contBigFail++; return; }
    } else {
        contBigFail = 0;
    }
    contBigHide();
    if (!contSolo) contMusic(FALSE);
    VDP_drawText(TXT_CONTINUE_Q, CONT_MSG_COL, HUD_MSG_ROW);
    // (02/11) hasta 2 digitos: la cuenta del continue grande arranca en 34 y
    // puede pasar al HUD si el companero vuelve a entrar.
    char buf[3];
    if (seconds >= 10) {
        buf[0] = (char)('0' + seconds / 10);
        buf[1] = (char)('0' + seconds % 10);
        buf[2] = 0;
    } else {
        buf[0] = (char)('0' + seconds);
        buf[1] = 0;
    }
    VDP_drawText(buf, CONT_MSG_COL + (sizeof(TXT_CONTINUE_Q) - 1), HUD_MSG_ROW);   // (29/11) EN: 9
}

// Revive al jugador con una tortuga nueva (continue): libera el sprite KO,
// re-inicializa con el personaje elegido en el lugar donde cayó y restaura
// vidas/barra completas con i-frames para no morir al instante.
static void revivePlayer(Player* p, u8 ch, u16 joyId) {
    // (26/09) Donde cayo puede haber quedado fuera de camara (el companero
    // siguio avanzando mientras estaba fuera): se lo trae adentro de los
    // bordes que el nivel le fijo este frame.
    s16 x = p->x;
    if (x < p->boundLeft)  x = p->boundLeft;
    if (x > p->boundRight) x = p->boundRight;
    // (01/10) initPlayer pone el lane y la pared diagonal del NIVEL 1 (los
    // demas niveles los fijan una sola vez, al arrancar, con setPlayerLane /
    // setPlayerEndWall). Al continuar en otro nivel el jugador quedaba
    // encerrado en la franja y la pared del 1-1: se guardan los limites que
    // tenia y se reponen despues de reinicializarlo.
    const s16 laneTop = p->laneTop, laneBottom = p->laneBottom;
    const s16 wallTop = p->wallXTop, wallBottom = p->wallXBottom;
    const s16 bLeft = p->boundLeft, bRight = p->boundRight;
    const s16 camOff = p->cameraOffsetX;
    if (p->sprite) SPR_releaseSprite(p->sprite);
    playerPersistClearOut(p);   // (01/10) si venia fuera del nivel anterior
    const bool poolLive = enemyPoolLive();   // (03/12) initPlayer lo suelta (arranque de nivel): aca es a mitad de nivel
    initPlayer(p, ch, joyId, PAL1, x, p->y);
    enemyPoolSetLive(poolLive);
    setPlayerLane(p, laneTop, laneBottom);
    setPlayerEndWall(p, wallTop, wallBottom);
    setPlayerLeftBound(p, bLeft);
    setPlayerRightBound(p, bRight);
    setPlayerCamera(p, camOff);
    p->lives      = vidasIniciales;
    p->health     = PLAYER_MAX_HEALTH;
    p->gameOver   = FALSE;
    p->invincible = PLAYER_RESPAWN_INVINCIBLE;
    p->blinkTimer = PLAYER_RESPAWN_INVINCIBLE;
}

// Procesa un frame del continue de un jugador. Devuelve TRUE si el jugador
// quedó fuera permanentemente (no continuó a tiempo). 'charSel' es un puntero
// al global del personaje de este jugador (se actualiza al confirmar);
// 'otherChar' es el personaje del OTRO jugador (se saltea al seleccionar; en
// 1P pasar 0xFF para no saltar ninguno). 'fps' da el ritmo de la cuenta.
// Helpers del continue por jugador (1..2).
static Sprite* contFrameSpr(u8 k) {
    return (k == 0) ? hudSprite1 : hudSprite2;
}
static u8* contCharSel(u8 k) {
    return (k == 1) ? &personaje2Seleccionado : &personajeSeleccionado;
}
// Personaje que NO se puede elegir al continuar (el del companero). Con mas de
// dos jugadores no tiene sentido bloquear uno solo, asi que no se bloquea
// ninguno (0xFF).
static u8 contOtherChar(u8 k, u8 nPl) {
    if (nPl != 2) return 0xFF;
    return (k == 0) ? personaje2Seleccionado : personajeSeleccionado;
}

// 'k' es el indice de jugador: hace falta para crear/soltar su retrato, que
// (17/09) solo existe mientras esta eligiendo tortuga.
static bool continuePoll(ContPlayer* c, Player* p, HudPlayer* h, Sprite* frameSpr,
                         u8 k, u16 joyId, u8* charSel, u8 otherChar, u16 fps,
                         bool solo) {
    const bool conRetrato = (numJugadores() <= 2);
    contSolo = solo;          // (02/11) donde se dibuja la cuenta (ver contDrawText)
    // Vivo: nada que hacer (y limpiar si quedó texto de un continue previo).
    if (!isPlayerGameOver(p)) {
        if (p->cpu) (void)cpuAllyContJoy(FALSE);   // (03/12) reinicia el reloj del START virtual
        if (c->state != CONT_NONE) {
            contDrawText(h, -1);
            if (conRetrato) hudPortraitHide(k);
            c->state = CONT_NONE;
        }
        return FALSE;
    }

    u16 joy = JOY_readJoypad(joyId);
    // (03/12) CO-OP CPU: la CPU no tiene mando; si el P1 sigue en juego aprieta START sola (gasta un continue como una persona).
    if (p->cpu) joy = cpuAllyContJoy(!solo);

    // (04/12) CO-OP CPU: el continue de la CPU es GRATIS (no resta de los del jugador ni lo frena que no queden) mientras
    // el P1 siga en juego. Si el P1 tambien esta fuera ('solo') rigen las reglas de siempre (game over).
    const bool cpuFree = (bool)(p->cpu && !solo);
    // (01/10) SIN continues (o si ya venia fuera del nivel anterior) no hay
    // cuenta: queda fuera directamente y no se muestra nada. Antes el
    // "CONTINUE?" aparecia igual aunque no quedara ningun continue.
    if (c->state == CONT_NONE && !cpuFree && (continuesLeft == 0 || p->outCarried)) {
        if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
        c->state   = CONT_OUT;
        c->prevJoy = joy;
        return TRUE;
    }

    // Arranca la cuenta cuando el jugador acaba de caer.
    if (c->state == CONT_NONE) {
        c->state   = CONT_COUNTING;
        c->seconds = solo ? CONT_SOLO_START_SECONDS : CONT_START_SECONDS;
        c->tick    = 0;
        c->prevJoy = 0;
        c->big     = solo;
        contDrawText(h, (s8)c->seconds);
        return FALSE;
    }

    if (c->state == CONT_OUT) {
        // Fuera de juego y sin sprite. START con continues lo vuelve a meter.
        if ((cpuFree || continuesLeft > 0) && justPressedJoy(joy, c->prevJoy, BUTTON_START)) {
            if (!cpuFree) continuesLeft--;      // (04/12) la CPU no gasta
            c->state   = CONT_SELECTING;
            c->sel     = *charSel;
            c->prevJoy = joy;
            if (conRetrato) hudPortraitShow(k, c->sel);
            return FALSE;
        }
        c->prevJoy = joy;
        return TRUE;
    }

    if (c->state == CONT_COUNTING) {
        // (01/10) El companero gasto el ultimo continue mientras este contaba:
        // se corta la cuenta y queda fuera.
        if (continuesLeft == 0 && !cpuFree) {
            contDrawText(h, -1);
            if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
            c->state   = CONT_OUT;
            c->prevJoy = joy;
            return TRUE;
        }
        // START del joystick del muerto + continues disponibles -> selección.
        if ((cpuFree || continuesLeft > 0) && justPressedJoy(joy, c->prevJoy, BUTTON_START)) {
            if (!cpuFree) continuesLeft--;      // (04/12) la CPU no gasta

            c->state   = CONT_SELECTING;
            c->sel     = *charSel;
            c->prevJoy = joy;
            contDrawText(h, -1);
            if (conRetrato) hudPortraitShow(k, c->sel);
            return FALSE;
        }
        // (02/11) El companero quedo fuera (o volvio a entrar): la cuenta pasa
        // del centro al HUD o al reves.
        if (solo != (bool)c->big) {
            c->big = solo;
            contDrawText(h, (s8)c->seconds);
        }
        // (04/11) La cuenta grande todavia no se pudo dibujar: reintentar cada cuadro.
        if (solo && c->big && !contBigShown()) contDrawText(h, (s8)c->seconds);
        c->tick++;
        if (c->tick >= fps) {
            c->tick = 0;
            if (c->seconds > 0) {
                c->seconds--;
                contDrawText(h, (s8)c->seconds);
            } else {
                // Se mostró el 0 un segundo completo: quedó fuera. (26/09)
                // La tortuga tirada DESAPARECE (antes quedaba en pantalla
                // mientras el otro seguia jugando). Se oculta en vez de
                // soltarla: revivePlayer ya suelta y recrea el sprite si
                // despues vuelve a entrar.
                // (02/11) Con la cuenta grande esto es el GAME OVER (todos los
                // demas ya estaban fuera): no se reanuda el tema del nivel.
                contMusicOn = FALSE;
                contDrawText(h, -1);
                if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
                c->state   = CONT_OUT;
                c->prevJoy = joy;
                return TRUE;
            }
        }
        c->prevJoy = joy;
        return FALSE;
    }

    // CONT_SELECTING: direccionales cambian el retrato (sin pisar al otro).
    if (justPressedJoy(joy, c->prevJoy, BUTTON_RIGHT))
        c->sel = (u8)charMove((s8)c->sel, (s8)otherChar, +1);
    if (justPressedJoy(joy, c->prevJoy, BUTTON_LEFT))
        c->sel = (u8)charMove((s8)c->sel, (s8)otherChar, -1);
    if (conRetrato) hudPortraitShow(k, c->sel);

    if (justPressedJoy(joy, c->prevJoy, BUTTON_START)) {
        *charSel = c->sel;
        if (frameSpr) SPR_setAnim(frameSpr, hudAnimForChar[c->sel & 3]);
        if (conRetrato) hudPortraitHide(k);
        revivePlayer(p, c->sel, joyId);
        // Forzar el redibujo del HUD (vidas/barra cambiaron) y limpiar texto.
        hudPlayerInit(h, h->pl, h->baseCol, h->barVram);
        contDrawText(h, -1);
        c->state = CONT_NONE;
        return FALSE;
    }

    c->prevJoy = joy;
    return FALSE;
}

// Extremos en X (borde del frame) de los jugadores EN JUEGO, para la camara.
// Si no queda ninguno, los del jugador 1 (el nivel esta por terminar).
static void playersSpanX(Player** pls, u8 nPl, s16* lead, s16* trail) {
    bool any = FALSE;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 xk = getPlayerWorldX(pls[k]);
        if (!any || xk > *lead)  *lead  = xk;
        if (!any || xk < *trail) *trail = xk;
        any = TRUE;
    }
    if (!any) *lead = *trail = getPlayerWorldX(pls[0]);
}

void contResetAll(ContPlayer* conts) {
    contBigForget();   // (02/11) puntero viejo si el nivel anterior no limpio
    contMusicOn = FALSE;
    for (u8 k = 0; k < MAX_PLAYERS; k++) {
        ContPlayer cz = { CONT_NONE, 0, 0, 0, 0, 0 };
        conts[k] = cz;
    }
}

bool continueStepAll(ContPlayer* conts, Player** pls, HudPlayer* huds,
                     u8 nPl, u16 fps) {
    bool allOut = TRUE;
    for (u8 k = 0; k < nPl; k++) {
        // (09/12) Ralentizaciones: jugador vivo, sin cuenta en marcha y sin ser CPU = continuePoll no hace nada (devuelve FALSE).
        // Se evita armar 'solo' (otro bucle) y las 5 llamadas de argumentos (playerJoy, contCharSel, contOtherChar...) por cuadro.
        // (10/12) CO-OP CPU: la CPU viva tambien (antes iba siempre por el camino largo); de continuePoll solo hace falta que
        // reinicie el reloj de su START virtual. Mismo resultado.
        if (conts[k].state == CONT_NONE && !isPlayerGameOver(pls[k])) {
            if (pls[k]->cpu) (void)cpuAllyContJoy(FALSE);
            allOut = FALSE; continue;
        }
        // (02/11) "Solo": ningun otro jugador sigue en la partida (todos los
        // demas estan fuera). Entonces la cuenta va grande, en el centro.
        // (04/11) El otro cuenta como "fuera" tambien si todavia no paso por
        // continuePoll (state NONE) pero ya esta fuera de juego sin cuenta
        // (sin continues, o venia fuera del nivel anterior: el slot del P2
        // que nunca entro). Antes, el primer cuadro con el P2 aun en NONE
        // dibujaba la cuenta chica del HUD y recien despues pasaba a la grande.
        bool solo = TRUE;
        for (u8 j = 0; j < nPl; j++) {
            if (j == k) continue;
            const bool out = conts[j].state == CONT_OUT ||
                (conts[j].state == CONT_NONE && isPlayerGameOver(pls[j]) &&
                 (continuesLeft == 0 || pls[j]->outCarried));
            if (!out) solo = FALSE;
        }
        if (!continuePoll(&conts[k], pls[k], &huds[k], contFrameSpr(k), k,
                          playerJoy(k), contCharSel(k),
                          contOtherChar(k, nPl), fps, solo))
            allOut = FALSE;
    }
    // (02/11) Todos fuera: el nivel termina en GAME OVER. El fundido a negro, el
    // jingle y el cartel van ahora (gameover.c), con el ultimo cuadro del nivel
    // todavia en pantalla.
    if (allOut) gameOverPlayInLevel();
    return allOut;
}

// ===========================================================================
// ENTRADA DEL PLAYER 2 EN PLENA PARTIDA (17/09)
// ===========================================================================
// Con UN jugador, el marco del P2 igual se dibuja (ver hudInit) y adentro
// alterna "PUSH START" en verde y blanco. Si el joystick 2 pulsa START, ese mismo
// marco se vuelve un mini selector de tortuga: izquierda/derecha cambian el
// retrato (que aparece en el borde derecho, el hueco que quedo libre al
// sacarlos del HUD) saltandose la tortuga del P1, y START confirma.
//
// El nivel NO se pausa: el P1 sigue jugando mientras el P2 elige, como en el
// arcade. La escena es la que decide donde aparece el jugador nuevo, porque
// cada nivel tiene sus propios limites; p2JoinPoll solo devuelve el personaje
// elegido el frame en que se confirma.
// ---------------------------------------------------------------------------
// (08/12) La invitacion es el propio marco del P2 en su version VACIA (anims 4..7 de hud_2p): cabecita de la tortuga
// y el cartel "PRESS START" en su color, dibujados por el artista (el cartel queda en ingles en todos los idiomas).
// Reemplaza al sprite push_start de antes (verde / blanco alternado).
typedef enum { P2J_INVITE, P2J_SELECTING, P2J_DONE } P2JoinState;

static P2JoinState p2jState;
static u8   p2jSel;
static u16  p2jPrevJoy;

void p2JoinReset(void) {
    p2jState   = P2J_INVITE;
    p2jSel     = 0;
    p2jPrevJoy = 0;
}

// Muestra la invitacion: el marco vacio con la cabecita de la primera tortuga libre.
static void p2InviteShow(void) {
    if (hudSprite2) SPR_setAnim(hudSprite2, hudInviteAnim());
}

// (12/12) Hay lugar en el motor de sprites para el sprite del P2? Un jefe grande (los dos Mouser de 4-1, 112x112) mas los
// soldados y el KO del P1 pueden dejar sin bloque libre: initPlayer devolvia un jugador SIN sprite (invisible y, antes del
// arreglo de playerCanBeHitRaw, un crash al pegarle). sprVramFits desfragmenta si hace falta; mientras no hay lugar el START
// del P2 no confirma (la seleccion sigue abierta: se aprieta de nuevo).
static bool p2RoomForSprite(u8 ch) {
    return sprVramFits(playerSheetDef((u8)(ch < 4 ? ch : 0))->maxNumTile);
}

u8 p2JoinPoll(u16 baseCol) {
    u16 joy = JOY_readJoypad(playerJoy(1));

    (void)baseCol;
    if (p2jState == P2J_INVITE) {
        p2InviteShow();
        if (justPressedJoy(joy, p2jPrevJoy, BUTTON_START)) {
            // Arranca en la primera tortuga libre (la del P1 no se puede).
            p2jSel    = charFirstFree((s8)personajeSeleccionado);
            p2jState  = P2J_SELECTING;
            hudPortraitShow(1, p2jSel);
            if (hudSprite2) SPR_setAnim(hudSprite2, hudAnimForChar[p2jSel & 3]);
        }
    } else if (p2jState == P2J_SELECTING) {
        if (justPressedJoy(joy, p2jPrevJoy, BUTTON_RIGHT))
            p2jSel = (u8)charMove((s8)p2jSel, (s8)personajeSeleccionado, +1);
        if (justPressedJoy(joy, p2jPrevJoy, BUTTON_LEFT))
            p2jSel = (u8)charMove((s8)p2jSel, (s8)personajeSeleccionado, -1);
        hudPortraitShow(1, p2jSel);
        if (hudSprite2) SPR_setAnim(hudSprite2, hudAnimForChar[p2jSel & 3]);

        if (justPressedJoy(joy, p2jPrevJoy, BUTTON_START) && p2RoomForSprite(p2jSel)) {
            hudPortraitHide(1);
            // (09/10) La tortuga del P2 queda anotada ACA, para todos los
            // niveles: los que no la guardaban (8-1, 9-1, stage_level) dejaban
            // personaje2Seleccionado viejo y el P2 podia volver con la misma
            // tortuga que el P1 en el nivel siguiente o en el continue.
            personaje2Seleccionado = p2jSel;
            p2jState   = P2J_DONE;
            p2jPrevJoy = joy;
            return p2jSel;
        }
    }

    p2jPrevJoy = joy;
    return 0xFF;
}

// ---------------------------------------------------------------------------
// 1. Intro SEGA — Rocksteady choca el logo
// ---------------------------------------------------------------------------
// (26/11) Efecto ola del golpe: al chocar Rocksteady, el logo pasa por 4 cuadros con una
// letra grande cada uno (S, E, G, A) y vuelve al logo normal. SEGA_WAVE_TICKS = cuadros
// de pantalla por letra. El logo de la ola (cuadro de 120x56, dibujo en x 12..119, y 4..40
// del cuadro) se coloca para que el cuadro normal caiga EXACTO donde estaba el logo de la
// intro (dibujo en x 106..213, y 94..130): x = 106 - 12, y = 94 - 4.
// (27/11) Rocksteady de la intro = el sprite del juego (rocksteady_boss, FAR, celda de 104x104): corre con
// su fila de EMBESTIDA (anim 2) y al chocar usa la fila de GOLPEADO (anim 4): cuadros 1, 2 y 3 (cae
// hacia atras) y el 6 (tirado). Reemplaza a rocksteady_spr (88x88, paleta propia). Posiciones que dan
// el mismo choque que antes: el costado derecho del dibujo queda en rockX + 81 (antes rockX + 73) y los
// pies en la misma altura (la celda nueva es 16 px mas alta).
#define ROCK_START_X     (-98)
#define ROCK_HIT_X         32     // choca con el logo (antes 40 con el dibujo de 88)
#define ROCK_Y             56
#define SEGA_WAVE_TICKS   5
#define SEGA_WAVE_X       94
#define SEGA_WAVE_Y       90

SceneId showSegaIntro() {
    // (03/12) AUDIO COMO EN EL ARRANQUE. Reporte de un tester (v0.7.1a, MD2 PAL + Evergenesis V3): despues de terminar el juego
    // (creditos -> game over / iniciales -> logo de SEGA -> ... -> titulo) en la partida nueva faltan las voces de Splinter y
    // la musica de la cinematica (y la musica de la intro del callejon); solo pasa tras terminar el juego, no en el primer
    // arranque. Todo ese tramo es PCM (XGM2_playPCMEx), asi que se sospecha del estado del driver del Z80 / los chips: en el
    // primer arranque el driver se carga de cero con el primer XGM2_*, pero despues de una partida larga (temas con streams de
    // PCM cortados con XGM2_stop, la SRAM de las iniciales con el Z80 frenado) queda el driver sucio y nada lo resetea
    // (Z80_loadDriver(XGM2) no hace nada si ya esta cargado). Z80_unloadDriver descarga el driver (carga el NULL: resetea YM2612
    // y PSG y limpia la RAM del Z80) y el primer XGM2_* de abajo lo vuelve a cargar de cero, como en el arranque. La causa NO
    // esta confirmada (no reproducido): ver DEVLOG 215.
    Z80_unloadDriver();
    Sprite *segaLogo   = SPR_addSprite(&sega_logo_spr,  104, 92, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    // El logo de la ola se crea ahora (oculto) para conservar el orden de capas con Rocksteady
    // (si se creara al golpe quedaria por delante de el).
    Sprite *segaWave   = SPR_addSprite(&sega_logo_wave_spr, SEGA_WAVE_X, SEGA_WAVE_Y,
                                       TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    SPR_setVisibility(segaWave, HIDDEN);
    SPR_setAutoAnimation(segaWave, FALSE);
    SPR_setAnimAndFrame(segaWave, 0, 0);
    Sprite *rocksteady = SPR_addSpriteSafe(&rocksteady_boss, ROCK_START_X, ROCK_Y, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));

    PAL_setPalette(PAL0, sega_logo_spr.palette->data, DMA);
    // rocksteady_boss es FAR: su paleta se lee con FAR_SAFE y se copia a RAM (como en el nivel 2)
    u16 rockPal[16];
    memcpy(rockPal, FAR_SAFE(rocksteady_boss.palette->data, 32), 32);
    PAL_setPalette(PAL1, rockPal, DMA);

    s16  rockX  = ROCK_START_X;
    u16  timerKO = 0;
    u16  estado  = 0;  // 0:corriendo 1:impacto 2:KO 3:fade
    u16  waveT   = 0;  // cuadros desde el golpe (efecto ola)
    bool waveOn  = FALSE;
    bool wavePrimed = FALSE;   // el logo de la ola ya esta visible (tiles cargados) antes del golpe

    SPR_setAnim(segaLogo,   0);
    if (rocksteady) SPR_setAnim(rocksteady, 2);        // fila de EMBESTIDA (corre)
    playMusicVol(music_sega, VOL_MUSIC_INTRO);

    while (1) {
        if (estado == 0) {
            rockX += 3;
            // Un par de cuadros antes del golpe se muestra el logo de la ola en su cuadro 0 (ENCIMA del
            // otro, igual dibujo y misma paleta): un sprite recien visible tarda un cuadro en tener sus
            // tiles en VRAM, y asi ya estan cuando llega el choque.
            if (!wavePrimed && rockX >= ROCK_HIT_X - 6) {
                SPR_setVisibility(segaWave, VISIBLE);
                wavePrimed = TRUE;
            }
            if (rockX >= ROCK_HIT_X) {
                estado = 1;
                // El logo de la intro se reemplaza por el de la ola: mismo dibujo y misma paleta
                // (tools/gen_sega_logo_wave.py reindexa a la del logo), asi que no se nota el cambio.
                SPR_releaseSprite(segaLogo);
                segaLogo = segaWave;
                waveOn = TRUE; waveT = 0;
                if (rocksteady) {                      // GOLPEADO: cuadros a mano
                    SPR_setAutoAnimation(rocksteady, FALSE);
                    SPR_setAnimAndFrame(rocksteady, 4, 1);
                }
                XGM2_stop();
                playMusicVol(golpe, VOL_SFX);
            }
        } else if (estado == 1) {
            // cae hacia atras: cuadros 1 -> 2 -> 3 de la fila de golpeado, y despues tirado (el 6)
            if (rocksteady && timerKO == 7)  SPR_setFrame(rocksteady, 2);
            if (rocksteady && timerKO == 14) SPR_setFrame(rocksteady, 3);
            if (++timerKO > 20) {
                estado = 2;
                if (rocksteady) SPR_setFrame(rocksteady, 6);
                timerKO = 0;
            }
        } else if (estado == 2) {
            if (++timerKO > 60) { estado = 3; PAL_fadeOutAll(30, FALSE); }
        } else if (estado == 3) {
            if (!PAL_isDoingFade()) break;
        }

        // Ola: S, E, G, A (cuadros 1..4), SEGA_WAVE_TICKS cuadros de pantalla cada una; despues
        // vuelve al logo normal (cuadro 0).
        if (waveOn) {
            u16 k = (u16)(waveT / SEGA_WAVE_TICKS);
            if (k < 4) {
                SPR_setFrame(segaLogo, (s16)(1 + k));
                waveT++;
            } else {
                SPR_setFrame(segaLogo, 0);
                waveOn = FALSE;
            }
        }

        if (rocksteady) SPR_setPosition(rocksteady, rockX, ROCK_Y);
        SPR_update();
        SYS_doVBlankProcess();
    }

    if (segaLogo)   SPR_releaseSprite(segaLogo);
    if (rocksteady) SPR_releaseSprite(rocksteady);
    SPR_update();
    SYS_doVBlankProcess();

    clearScene();
#if TMNT_MULTILANG
    // (16/12) Despues del logo de SEGA, una sola vez por encendido: el selector de idioma (lang_select.c)
    static bool langAsked = FALSE;
    if (!langAsked) { langAsked = TRUE; return SCENE_LANGUAGE; }
#endif
    // (14/10) Sigue el logo animado de KONAMI (src/konami_logo.c)
    return SCENE_KONAMI;
}

// ---------------------------------------------------------------------------
// 2. Logo de KONAMI -> src/konami_logo.c (14/10). 4. showSGDKIntro esta mas
// abajo (necesita drawTextTypewriter, definida junto al título del nivel).
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Intro arcade (TMNT) -> src/intro_arcade.c
// ---------------------------------------------------------------------------
// showArcadeIntro() se mudo a su propio modulo (src/intro_arcade.c) cuando se
// reescribio siguiendo el analisis frame a frame de la intro original: son 7
// escenas con streaming vertical de la tira del dolly, sprites de las 4
// tortugas y tres layouts distintos de VRAM. El prototipo sigue en scenes.h.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// 5a. Escena BUFFER: borrado total de VRAM entre la intro y los menús
// ---------------------------------------------------------------------------
// En hardware real la VRAM conserva todo lo que escribieron las escenas
// previas (los emuladores arrancan con la VRAM en 0 y lo enmascaran). Además
// la tabla de sprites (SAT) cambia de dirección según el tamaño de plano
// (0xAC00 en la intro 64x64 -> 0xF400 en los menús 64x32) y queda leyendo
// datos viejos hasta el primer SPR_update. Eso corrompía el menú de players
// en hardware real (el fondo aparecía un instante y desaparecía). Esta escena
// no dibuja nada: pone a CERO los 64KB de VRAM (tiles, tilemaps, SAT y tabla
// HSCROLL) y la CRAM, y deja el VDP en el estado default que esperan los menús.
// ---------------------------------------------------------------------------
static const u16 vramClearBlackPal[64] = { 0 };   // CRAM entera a negro

SceneId showVramClear() {
    clearScene();

    // Soltar el motor de sprites y asegurarse de que NO quede ningún DMA
    // encolado que aterrice DESPUÉS del borrado (lo re-ensuciaría).
    SPR_end();
    SYS_doVBlankProcess();
    DMA_clearQueue();

    // Display apagado: el fill corre a máxima velocidad y no se ve nada raro.
    VDP_setEnable(FALSE);

    // Layout de plano que usan los menús (SAT en 0xF400, HSCROLL en 0xF000).
    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);

    // Borrado TOTAL de la VRAM: len = 0 es el valor especial del DMA fill
    // para 0x10000 bytes (64KB) — es lo mismo que hace VDP_resetScreen() de
    // SGDK al arrancar. Una SAT en cero = lista terminada = sin sprites.
    DMA_doVRamFill(0, 0, 0, 1);
    VDP_waitDMACompletion();

    // CRAM a negro (las 4 paletas completas), escritura directa sin fade.
    PAL_setColors(0, vramClearBlackPal, 64, CPU);

    // Scroll y modo normalizados.
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_setBackgroundColor(0);

    // Motor de sprites en el estado default del juego (los menús lo ajustan).
    SPR_initEx(752);

    VDP_setEnable(TRUE);
    SYS_doVBlankProcess();
    SYS_doVBlankProcess();

    return SCENE_PLAYER_SELECT;
}

// ---------------------------------------------------------------------------
// (28/11) FONDO TMNT ANIMADO (compartido por la seleccion de modo y la de jugadores)
// ---------------------------------------------------------------------------
// Arte: ms2_bg (res/mode_select.res, tools/gen_mode_select_bg.py): una celda de 128x240 (16x30 tiles, ~231
// tiles unicos) sacada de "TMNT PAINEL genesis.png". Se repite 4 veces por el plano B (64 columnas = 512 px,
// justo 4 celdas) y se desplaza en HORIZONTAL sin fin: como el plano da la vuelta en el borde de una celda no
// hay costura. (El dibujo original se repite cada 130 px y no cae en la grilla de 8 px; el generador saca 2
// columnas de aire entre logo y logo para que el paso sea 128. La separacion vertical no se toca, pero por eso
// el fondo no se mueve en vertical: el periodo de 100 px tampoco cae en la grilla ni divide al plano.)
// Usa los indices 1 (azul) y 2 (azul oscuro) de la paleta del PNG (la linea que se pase a animBgLoad tiene que
// tenerla cargada).
// Uso: animBgReset() al armar la escena, animBgLoad(tile, pal, tm) para cargar los tiles y el mapa (devuelve
// cuantos tiles uso) y animBgStep() una vez por cuadro, justo despues de SYS_doVBlankProcess (todavia en el
// VBlank).
// Velocidad en 1/16 de pixel por cuadro; negativa = el dibujo se mueve hacia la derecha.
#define MS_BG_PER_X     (128 * 16)
#define MS_BG_SPD_X     (-12)
#define MS_BG_CELL_W    16      // la celda del fondo, en tiles

static s16 msBgX;

static void animBgReset(void) { msBgX = 0; }

static u16 animBgLoad(u16 tile, u16 pal, TransferMethod tm) {
    VDP_loadTileSet(LRESMD(ms2_bg)->tileset, tile, tm);
    for (u16 cx = 0; cx < 64; cx = (u16)(cx + MS_BG_CELL_W))
        VDP_setTileMapEx(BG_B, LRESMD(ms2_bg)->tilemap, TILE_ATTR_FULL(pal, FALSE, FALSE, FALSE, tile),
                         cx, 0, 0, 0, MS_BG_CELL_W, LRESMD(ms2_bg)->tilemap->h, CPU);
    return LRESMD(ms2_bg)->tileset->numTile;
}

// Avanza el fondo un cuadro. Llamar justo despues de SYS_doVBlankProcess (todavia en el VBlank).
static void animBgStep(void) {
    msBgX += MS_BG_SPD_X;
    if (msBgX < 0) msBgX += MS_BG_PER_X; else if (msBgX >= MS_BG_PER_X) msBgX -= MS_BG_PER_X;
    VDP_setHorizontalScroll(BG_B, (s16)-(msBgX >> 4));   // plano a la izquierda wx = la ventana empieza en x = wx
}

// ---------------------------------------------------------------------------
// (09/10) Fondo de la pantalla del titulo (seleccion de players y OPCIONES):
// title_menu_bg en BG_B con su paleta en PAL0. El celeste es el color 0 de esa
// paleta, asi que el resto de la pantalla lo pinta el backdrop del VDP. Por
// CPU, como estaba (evita carreras con el DMA entre escenas).
// ---------------------------------------------------------------------------
// (25/11) PRUEBA: con PLAYER_SELECT_ANIM_BG 1 el celeste liso se reemplaza por el fondo TMNT animado de la
// seleccion de modo (animBgLoad/animBgStep, scroll horizontal). El celeste del logo es el indice 0 (transparente),
// asi que el logo pasa al plano A (donde ya esta el texto del menu: sus celdas no se pisan con el arte, salvo
// el "VERSION ..." de la build TESTER, que es mas largo y llega a las 2 columnas del logo de Konami de la
// fila 27) y el fondo va en el plano B con su paleta en PAL3 (indices 1 y 2). Con 0 queda como antes.
#define PLAYER_SELECT_ANIM_BG  1
// (19/12) `bg` es el fondo a dibujar: title_menu_bg (OPCIONES) o, en la pantalla de jugadores de la FULL con selector, title_menu_base[_md] (el
// mismo arte SIN la palabra GENESIS / MD, que la animan los sprites de logo_morph.c).
static void titleBgLoadEx(const Image *bg) {
    PAL_setPalette(PAL0, bg->palette->data, CPU);
    VDP_setBackgroundColor(0);
    VDP_loadTileSet(bg->tileset, TILE_USER_INDEX, CPU);
#if PLAYER_SELECT_ANIM_BG
    VDP_setTileMapEx(BG_A, bg->tilemap,
                     TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                     0, 0, 0, 0, bg->tilemap->w, bg->tilemap->h, CPU);
    PAL_setPalette(PAL3, LRESMD(ms2_bg)->palette->data, CPU);
    animBgReset();
    animBgLoad((u16)(TILE_USER_INDEX + bg->tileset->numTile), PAL3, CPU);
#else
    VDP_setTileMapEx(BG_B, bg->tilemap,
                     TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                     0, 0, 0, 0, bg->tilemap->w, bg->tilemap->h, CPU);
#endif
}
static void titleBgLoad(void) {
    titleBgLoadEx(LRESMD(title_menu_bg));
}

// ---------------------------------------------------------------------------
// 5. Selección de número de jugadores
// ---------------------------------------------------------------------------
// Inactividad que dispara el modo atracto (perfiles de las tortugas).
#define PLAYER_SELECT_IDLE_SECS   15
#define PLAYER_SELECT_IDLE_TICKS  ((IS_PAL_SYSTEM ? 50 : 60) * PLAYER_SELECT_IDLE_SECS)
// Frames que la pantalla se queda quieta al confirmar, para que se escuche el
// "COWABUNGA!" completo antes del cambio de escena (14/09). El wav dura 1,22s
// = 73 frames NTSC / 61 PAL; se toman 78 para dejar cola.
#define COWABUNGA_HOLD_FRAMES     78

// (04/12) Aca estaba el codigo secreto del modo de CUATRO tortugas (multitap): se saco.

// (27/09) CODIGO KONAMI: prende el selector de niveles de la pausa (ver
// pause_menu.h). Arriba y abajo tambien mueven el cursor del menu, no
// importa: lo que cuenta es la secuencia. B y A no hacen nada en este menu.
#define KONAMI_LEN  10
static const u16 konamiSeq[KONAMI_LEN] = {
    BUTTON_UP,   BUTTON_UP,    BUTTON_DOWN, BUTTON_DOWN,
    BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT,
    BUTTON_B,    BUTTON_A
};

// (30/11) CODIGO DE PRUEBA: A B A C A B B en la pantalla de cantidad de jugadores. Prende cheatGod (player.h): las
// tortugas no reciben dano y todo lo que pegan muere de un golpe. Tipearlo de nuevo lo APAGA. Suena el "Cowabunga!"
// al prenderlo y el sonido de pausa al apagarlo. Vale hasta apagar la consola (es un global, no se guarda).
#define GOD_LEN  7
static const u16 godSeq[GOD_LEN] = {
    BUTTON_A, BUTTON_B, BUTTON_A, BUTTON_C, BUTTON_A, BUTTON_B, BUTTON_B
};

// (23/11) El menu de cantidad de jugadores ahora es TEXTO con title_font (la
// misma fuente arcade que usa todo el resto del juego), en vez de la imagen
// con las letras del arte (title_menu3/4, sacadas de ROM). Renglones cada 16 px
// (2 filas de tiles): filas 18, 20 y 22 (y = 144, 160, 176). (04/12) Ya no hay
// opcion de 4 jugadores: siempre son 3 renglones. (12/12) Ahora son 4 (1 TURTLE, 2 TURTLES, CO-OP CPU, OPTIONS): el
// primero sube una fila de tiles (17, y = 136) para que el ultimo (fila 23) no pise el "(C) KONAMI 1989" del arte.
#define MENU_COL         17   // texto desde x = 136 (la cabecita termina en x = 126)
#define MENU_ROW         17   // primer renglon de 4 opciones (y = 136)
// (04/12) renglones desde la fila MENU_ROW: se limpian sus filas de tiles y no se toca la 25 del plano A (la mitad de arriba
// del "(C) KONAMI 1989" del arte, y = 200..207). (12/12) 4 renglones: filas 17, 19, 21, 23 -> se limpian 17..24 (8 filas).
#define MENU_ROWS_SPAN    8
#define MENU_N            4    // 1 TURTLE | 2 TURTLES | CO-OP CPU | OPTIONS
#define MENU_OPT_COOP     2
#define MENU_OPT_OPTIONS  3
#define MENU_TEXT_W      12   // ancho a limpiar, en tiles
#define MENU_ITEM_Y0    (MENU_ROW * 8)
#define MENU_ITEM_STEP   16
#define MENU_CURSOR_X   104   // la cabecita, como en el arte
#define MENU_CURSOR_DY   -6   // la cabecita (16 px) centrada en el renglon de texto

// Dibuja el menu de cantidad de jugadores (4 renglones).
// La fuente es title_font con PAL2 (cargada en showPlayerSelect).
static void menuDraw(void) {
    VDP_clearTileMapRect(BG_A, MENU_COL, MENU_ROW, MENU_TEXT_W, MENU_ROWS_SPAN);
    // (12/12) "CO-OP CPU" (2 tortugas, la segunda de la CONSOLA; 03/12) es un renglon propio, visible, entre 2 TURTLES y OPTIONS
    // (antes se escondia detras de DERECHA sobre "2 TURTLES").
    const char* const labels[MENU_N] = { TXT_MENU_1P, TXT_MENU_2P, TXT_MENU_COOP, TXT_MENU_OPTIONS };
    for (u8 i = 0; i < MENU_N; i++)
        VDP_drawText(labels[i], MENU_COL, (u16)(MENU_ROW + i * 2));
}

// (26/10) Version del juego + fecha de compilacion en el menu de titulo, para
// que los jugadores la indiquen al reportar bugs. Subir GAME_VERSION al
// publicar una version nueva.
#define GAME_VERSION "0.9.8"
// (01/11) La edicion LITE (sin mapper) lo dice en el titulo; la FULL queda igual.
#if TMNT_LITE
#define GAME_EDITION_BASE "LITE "
#elif TMNT_MEGA5
#define GAME_EDITION_BASE "MEGA5 "     // (12/12)
#else
#define GAME_EDITION_BASE ""
#endif
#if TMNT_TESTER
#define GAME_EDITION_TAG GAME_EDITION_BASE "TESTER "     // (25/11) build de testers (build_config.h)
#else
#define GAME_EDITION_TAG GAME_EDITION_BASE
#endif
static void buildVersionDraw(void) {
    char buf[40];
    const char* d = __DATE__;            // "Oct 27 2026"
    u16 n = 0;
    const char* v = TXT_VERSION;     // (16/12) TXT_VERSION ya no es un literal (selector de idioma): se copian por separado
    for (u16 i = 0; v[i]; i++) buf[n++] = v[i];
    v = GAME_VERSION " " GAME_EDITION_TAG;
    for (u16 i = 0; v[i]; i++) buf[n++] = v[i];
    for (u16 i = 0; d[i] && n < 39; i++) buf[n++] = (d[i] >= 'a' && d[i] <= 'z') ? (char)(d[i] - 32) : d[i];
    buf[n] = 0;
    VDP_drawText(buf, (u16)(39 - n), 27);
}

SceneId showPlayerSelect() {
    clearScene();
    // El fondo 320x224 necesita muchos tiles de usuario. Reducimos el
    // presupuesto de sprites para que los tiles del logo no se superpongan.
    SPR_end();
    SPR_initEx(420);
    // Plano de 64 tiles de ancho para que quepa el fondo completo.
    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);

    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    // Estabilización: dar tiempo a que queden libres DMA y comandos CPU.
    SYS_doVBlankProcess();
    SYS_doVBlankProcess();

    // Fondo: 320x224 px en BG_B. CPU para evitar condiciones de carrera.
    // El celeste es el color 0 de la paleta: el backdrop del VDP.
#if TMNT_MULTILANG
    titleBgLoadEx(LRESMD(title_menu_base));      // (19/12) sin la palabra: la ponen los sprites de logo_morph.c
#else
    titleBgLoad();
#endif

    // Fuente arcade en PAL2. OJO: title_font_pal tiene 64 entradas
    // (rescomp exporta la paleta completa del PNG). Si copiamos las 64 con
    // PAL_setColors a partir de PAL2 (índice 32), la escritura envuelve en
    // CRAM (que es de 64 colores) y pisa PAL0/PAL1 → el fondo desaparece.
    // Usamos PAL_setPalette que escribe exactamente 16 colores (una línea).
    VDP_loadFont(LRESLAT(title_font), CPU);
    PAL_setPalette(PAL2, title_font_pal.data, CPU);
    VDP_setTextPalette(PAL2);

    // Menu (4 filas).
    menuDraw();

    buildVersionDraw();   // (26/10) version del build, abajo a la derecha

    Sprite *cursor = SPR_addSprite(&title_cursor, MENU_CURSOR_X,
                                   MENU_ITEM_Y0 + MENU_CURSOR_DY,
                                   TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
#if TMNT_MULTILANG
    logoMorphInit();        // (19/12) GENESIS <-> MD cada tanto
#endif

    u8  selectedOption = 0;
    u16 prev = 0;
    u16 konamiLast[KONAMI_LEN] = { 0 };   // ultimas entradas (la mas nueva al final)
    u16 godLast[GOD_LEN] = { 0 };         // (30/11) idem para el codigo de prueba (A B A C A B B)

    // Modo ATRACTO: si nadie toca nada durante PLAYER_SELECT_IDLE_SECS, la
    // pantalla se va sola a los perfiles de las tortugas (SCENE_PROFILES), que
    // al volver reentra aca y reinicia la cuenta -> cada timeout muestra otra.
    // (10/12) Antes de los perfiles va la DEMO (SCENE_DEMO, demo.c): un nivel al azar jugado por la CPU unos
    // segundos; despues sigue a los perfiles, y con un boton vuelve aca.
    u16 idleTicks = 0;
    bool goToProfiles = FALSE;

    // Esperar a que se suelte START para no confirmar al instante.
    while (JOY_readJoypad(playerJoy(0)) & BUTTON_START)
        SYS_doVBlankProcess();

    while (1) {
#if PLAYER_SELECT_ANIM_BG
        animBgStep();       // (25/11) fondo animado (justo despues del VBlank)
#endif
        // (17/09) por playerJoy(), no JOY_1 a mano: si solo hay un pad en el puerto 2
        // el mando del jugador 1 es JOY_2 (ver playerJoy).
        u16 value = JOY_readJoypad(playerJoy(0));

        // Cualquier boton de cualquiera de los dos joysticks resetea la cuenta
        if (value | JOY_readJoypad(playerJoy(1))) idleTicks = 0;
        else if (++idleTicks >= PLAYER_SELECT_IDLE_TICKS) { goToProfiles = TRUE; break; }

        // --- Codigo Konami: selector de niveles en la pausa ---
        // Una entrada por frame; se guardan las ultimas 10 y se comparan con
        // la secuencia (asi "arriba, arriba, arriba, abajo..." tambien vale:
        // cuentan las ultimas).
        if (!pauseLevelSelect()) {
            u16 in = 0;
            if      (justPressedJoy(value, prev, BUTTON_UP))    in = BUTTON_UP;
            else if (justPressedJoy(value, prev, BUTTON_DOWN))  in = BUTTON_DOWN;
            else if (justPressedJoy(value, prev, BUTTON_LEFT))  in = BUTTON_LEFT;
            else if (justPressedJoy(value, prev, BUTTON_RIGHT)) in = BUTTON_RIGHT;
            else if (justPressedJoy(value, prev, BUTTON_B))     in = BUTTON_B;
            else if (justPressedJoy(value, prev, BUTTON_A))     in = BUTTON_A;
            if (in) {
                bool match = TRUE;
                for (u16 i = 0; i < KONAMI_LEN - 1; i++) {
                    konamiLast[i] = konamiLast[i + 1];
                    if (konamiLast[i] != konamiSeq[i]) match = FALSE;
                }
                konamiLast[KONAMI_LEN - 1] = in;
                if (match && in == konamiSeq[KONAMI_LEN - 1]) {
                    pauseSetLevelSelect(TRUE);
                    XGM2_playPCMEx(cowabunga_vo, sizeof(cowabunga_vo),
                                   SOUND_PCM_CH2, 15, TRUE, FALSE);
                }
            }
        }

        // --- (30/11) Codigo de prueba: sin dano + todo muere de un golpe (ver godSeq) ---
        {
            u16 in = 0;
            if      (justPressedJoy(value, prev, BUTTON_A)) in = BUTTON_A;
            else if (justPressedJoy(value, prev, BUTTON_B)) in = BUTTON_B;
            else if (justPressedJoy(value, prev, BUTTON_C)) in = BUTTON_C;
            if (in) {
                bool match = TRUE;
                for (u16 i = 0; i < GOD_LEN - 1; i++) {
                    godLast[i] = godLast[i + 1];
                    if (godLast[i] != godSeq[i]) match = FALSE;
                }
                godLast[GOD_LEN - 1] = in;
                if (match && in == godSeq[GOD_LEN - 1]) {
                    cheatGod = !cheatGod;
                    for (u16 i = 0; i < GOD_LEN; i++) godLast[i] = 0;
                    if (cheatGod)
                        XGM2_playPCMEx(cowabunga_vo, sizeof(cowabunga_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
                    else
                        XGM2_playPCMEx(pause_sfx, sizeof(pause_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                }
            }
        }

        const u8 nOpts = MENU_N;
        if (justPressedJoy(value, prev, BUTTON_UP))   selectedOption = (u8)((selectedOption + nOpts - 1) % nOpts);
        if (justPressedJoy(value, prev, BUTTON_DOWN)) selectedOption = (u8)((selectedOption + 1) % nOpts);
        if (selectedOption >= nOpts) selectedOption = 0;

        SPR_setPosition(cursor, MENU_CURSOR_X,
                        MENU_ITEM_Y0 + selectedOption * MENU_ITEM_STEP + MENU_CURSOR_DY);

        if (value & BUTTON_START) break;

        prev = value;
#if TMNT_MULTILANG
        logoMorphUpdate();
#endif
        SPR_update();
        SYS_doVBlankProcess();
    }

    if (goToProfiles) {
        FONT_DEFAULT_LOAD();
        SPR_end();
        SPR_initEx(752);
        return SCENE_DEMO;              // (10/12) la demo, y de ahi a los perfiles
    }

    // 0 -> 1 jugador | 1 -> 2 jugadores | 2 -> 2 jugadores con la CPU (CO-OP CPU) | 3 -> OPCIONES.
    // (OPCIONES no toca cantidadJugadores: vuelve acá al salir.)
    const u8 optOptions = MENU_OPT_OPTIONS;
    if (selectedOption < optOptions) {
        cantidadJugadores = (u8)(selectedOption == 0 ? 1 : 2);
        coopCpu = (selectedOption == MENU_OPT_COOP);   // (03/12) CO-OP CPU; (12/12) ahora es su propio renglon
        // "COWABUNGA!" al confirmar la cantidad de jugadores (14/09).
        // Se sostiene la pantalla lo que dura el wav ANTES de irse a
        // la seleccion de personaje: la escena siguiente arranca su propia
        // musica con XGM2_play, que reinicia el driver y cortaria el PCM a
        // mitad. 1,22s a 60fps ≈ 73 frames; se dejan 78 de margen.
        XGM2_playPCMEx(cowabunga_vo, sizeof(cowabunga_vo),
                       SOUND_PCM_CH2, 15, TRUE, FALSE);
        for (u16 t = 0; t < COWABUNGA_HOLD_FRAMES; t++) {
#if PLAYER_SELECT_ANIM_BG
            animBgStep();
#endif
#if TMNT_MULTILANG
            logoMorphUpdate();
#endif
            SPR_update();
            SYS_doVBlankProcess();
        }
    }

    // Restaurar fuente default.
    FONT_DEFAULT_LOAD();

    SPR_end();
    SPR_initEx(752);

    // OPCIONES es siempre la ultima fila.
    if (selectedOption == optOptions) return SCENE_OPTIONS;
    // (03/11) Despues de la cantidad de jugadores se elige el MODO (MEGA / ARCADE).
    // De ahi sale a la seleccion de personaje, o directo a la cinematica con Slash o
    // con 4 jugadores (showModeSelect).
    return SCENE_MODE_SELECT;
}

// ---------------------------------------------------------------------------
// 5a. SELECCION DE MODO (03/11): MEGA / ARCADE   (arte nuevo 25/11)
// ---------------------------------------------------------------------------
// Va entre la cantidad de jugadores y la seleccion de personaje (tambien con Slash y con
// 4 jugadores, que se saltean esa seleccion). Arte de res/images/mode_select/TMNT PAINEL PIXEL_MODELO_15
// CORES.png (recortado por tools/gen_mode_select2.py, ver res/mode_select.res):
//   BG_B  fondo TMNT: una celda de 136x72 (17x9 tiles) repetida por el plano, que se desplaza en
//         DIAGONAL sin fin. El dibujo se repite cada 68 px en x, 36 en y y por el vector (34,18),
//         asi que la posicion se reduce con esa red: el desfase vertical nunca pasa de 17 px y la
//         ventana (224 + 17 de alto, 320 + 67 de ancho) entra siempre en el plano de 64x32 sin
//         que se vea el borde (la ventana nunca llega a dar la vuelta al plano).
//   BG_A  banner "MODE SELECT" y los dos paneles (con su marco blanco), en la misma posicion que en
//         la maqueta del PNG, mas los textos.
// Paletas (la misma de 16 colores del PNG): PAL0 fondo + banner, PAL1 panel MEGA, PAL2 panel ARCADE,
// PAL3 el texto. El panel NO elegido se oscurece al ~45% (gradual, MS_DIM_STEPS cuadros) y el elegido
// hace un pequeno flash (su paleta se acerca al blanco unos cuadros y vuelve) SOLO al mover el cursor,
// con el sonido de la barrita de vida que se rellena entre niveles (refill_life_sfx); todo va por la
// cola de DMA.
//   Izquierda/derecha: elegir.  A, C o START: confirmar (el panel parpadea).  B: volver.
//   MEGA   = el juego tal cual esta (todos los niveles, dificultad NORMAL).
//   ARCADE = sin Central Park, ni la cutscene de la ciudad, ni el dojo (gameModeSkip), y la
//            dificultad ARCADE (dificultad = DIFICULTAD_ARCADE; la opcion GAME LEVEL de
//            OPCIONES se saco, ahora la fija el modo).
// Textos en INGLES, como el resto del juego.
// ---------------------------------------------------------------------------
#if TMNT_SLIM
// (07/12) LITE y (12/12) MEGA5: no hay seleccion de modo (siempre MEGA MODE, dificultad NORMAL): se pasa de largo a la seleccion de personaje.
// Las imagenes del selector (ms2_banner / ms2_mega / ms2_arcade) no estan en la ROM (tools/gen_lite_res.py).
SceneId showModeSelect() {
    gameMode   = GAME_MODE_MEGA;
    dificultad = DIFICULTAD_NORMAL;
    return SCENE_CHAR_SELECT;
}
#else
#define MS_BANNER_COL    7      // banner de 26x4 tiles (208x32, con 6 px de margen a la izquierda)
#define MS_BANNER_ROW    2
#define MS_PANEL_ROW     7      // paneles de 17x18 tiles (136x144, con margen para caer en la grilla)
#define MS_MEGA_COL      2
#define MS_ARCADE_COL   21
#define MS_DESC_ROW     25
#define MS_HINT_ROW     27

// Brillo del panel no elegido: 0 = oscuro ... MS_DIM_STEPS = color completo.
#define MS_DIM_STEPS     4
#define MS_DIM_BASE      9      // brillo del oscuro, sobre 20 (45%)
// Flash del panel elegido al mover el cursor: cuanto se acerca al blanco (en octavos) en cada
// cuadro del flash.
#define MS_FLASH_MAX     6
static const u8 msFlashTab[] = { 3, 5, 6, 5, 4, 3, 2, 1 };
#define MS_BLINK_T       4      // frames por paso del parpadeo de la confirmacion
#define MS_BLINKS        6

static u16 msPalBuf[2][16];     // static: la cola de DMA lee el buffer recien en el VBlank

// Un color 0x0BGR (3 bits por canal) al brillo 'step' (0..MS_DIM_STEPS).
static u16 msShade(u16 c, u8 step) {
    u16 f = (u16)(MS_DIM_BASE + (u16)((20 - MS_DIM_BASE) * step) / MS_DIM_STEPS);   // sobre 20
    u16 r = (u16)((((c >> 1) & 7) * f + 10) / 20);
    u16 g = (u16)((((c >> 5) & 7) * f + 10) / 20);
    u16 b = (u16)((((c >> 9) & 7) * f + 10) / 20);
    return (u16)((b << 9) | (g << 5) | (r << 1));
}

// Un color 0x0BGR (3 bits por canal) llevado 'k' octavos hacia el blanco.
static u16 msFlashColor(u16 c, u8 k) {
    u16 r = (c >> 1) & 7, g = (c >> 5) & 7, b = (c >> 9) & 7;
    r = (u16)(r + ((7 - r) * k + 4) / 8);
    g = (u16)(g + ((7 - g) * k + 4) / 8);
    b = (u16)(b + ((7 - b) * k + 4) / 8);
    return (u16)((b << 9) | (g << 5) | (r << 1));
}

// Paleta del panel 'panel' (0 MEGA = PAL1, 1 ARCADE = PAL2) al brillo 'step' y con el flash 'k'
// (0 = sin flash). El indice 0 (transparente) no se toca.
static void msApply(u8 panel, const u16* src, u8 step, u8 k) {
    for (u8 i = 0; i < 16; i++) {
        u16 c = src[i];
        if (i) {
            if (step < MS_DIM_STEPS) c = msShade(c, step);
            if (k) c = msFlashColor(c, k);
        }
        msPalBuf[panel][i] = c;
    }
    PAL_setPalette(panel ? PAL2 : PAL1, msPalBuf[panel], DMA_QUEUE);
}

static void msDrawCentered(const char* t, u16 row) {
    u16 n = 0;
    while (t[n]) n++;
    VDP_clearText(0, row, 40);
    VDP_drawText(t, (u16)((40 - n) / 2), row);
}

SceneId showModeSelect() {
    clearScene();
    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);
    SYS_doVBlankProcess();
    animBgReset();

    // clearScene dejo las paletas en negro: se arma todo y se revela con fade.
    // Fondo: se cargan los tiles de la celda una sola vez y se repite su mapa por el plano
    // (columnas 0..50, filas 0..31; lo que sobra del ultimo bloque se recorta para que no de la
    // vuelta al plano y pise lo de arriba).
    u16 tile = TILE_USER_INDEX;
    tile = (u16)(tile + animBgLoad(tile, PAL0, DMA));

    VDP_drawImageEx(BG_A, LRES(ms2_banner), TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tile),
                    MS_BANNER_COL, MS_BANNER_ROW, FALSE, TRUE);
    tile = (u16)(tile + LRES(ms2_banner)->tileset->numTile);
    VDP_drawImageEx(BG_A, &ms2_mega, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, tile),
                    MS_MEGA_COL, MS_PANEL_ROW, FALSE, TRUE);
    tile = (u16)(tile + ms2_mega.tileset->numTile);
    VDP_drawImageEx(BG_A, &ms2_arcade, TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, tile),
                    MS_ARCADE_COL, MS_PANEL_ROW, FALSE, TRUE);

    // Texto en PAL3 con la fuente de siempre (glifo = indice 15, blanco).
    FONT_DEFAULT_LOAD();
    VDP_setTextPalette(PAL3);
    VDP_setTextPriority(0);
    msDrawCentered(TXT_MODE_HINT, MS_HINT_ROW);

    LSTATIC const char* const desc[2] = {     // (16/12) LSTATIC: ver text.h
        TXT_MODE_DESC_MEGA,
        TXT_MODE_DESC_ARC,
    };
    // Las cuatro imagenes comparten la misma paleta (gen_mode_select2.py).
    const u16* pal = ms2_mega.palette->data;

    u8 sel = (gameMode == GAME_MODE_ARCADE) ? 1 : 0;
    u8 cur[2] = { (u8)(sel == 0 ? MS_DIM_STEPS : 0), (u8)(sel == 1 ? MS_DIM_STEPS : 0) };
    msDrawCentered(desc[sel], MS_DESC_ROW);

    u16 target[64];
    for (u8 i = 0; i < 16; i++) {
        target[i]      = pal[i];
        target[16 + i] = (i ? msShade(pal[i], cur[0]) : pal[i]);
        target[32 + i] = (i ? msShade(pal[i], cur[1]) : pal[i]);
        target[48 + i] = 0x0200;            // el texto: solo el indice 15 se ve
    }
    target[0]       = pal[1];               // backdrop = el azul del fondo (nunca deberia verse)
    target[48 + 15] = 0x0EEE;
    PAL_fadeIn(0, 63, target, 20, FALSE);

    // Soltar lo que venga apretado de la pantalla de players (START / el confirmar).
    while (JOY_readJoypad(playerJoy(0)) & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)) {
        animBgStep();
        SYS_doVBlankProcess();
    }

    u16 prev = 0;
    bool back = FALSE;
    u16 flashT = (u16)sizeof(msFlashTab);   // sin flash hasta que se mueva el cursor
    u8 ad[2] = { cur[0], cur[1] };          // brillo y flash aplicados ahora a cada panel
    u8 af[2] = { 0, 0 };
    while (1) {
        animBgStep();
        u16 value = JOY_readJoypad(playerJoy(0));
        u8 old = sel;
        if (justPressedJoy(value, prev, BUTTON_LEFT) && sel != 0) sel = 0;
        if (justPressedJoy(value, prev, BUTTON_RIGHT) && sel != 1) sel = 1;
        if (sel != old) {
            msDrawCentered(desc[sel], MS_DESC_ROW);
            flashT = 0;                     // flash del nuevo panel elegido
            // Barrita de vida que se rellena entre niveles, como prueba de sonido del cursor.
            XGM2_playPCMEx(refill_life_sfx, sizeof(refill_life_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
        }

        // Brillo gradual hacia el objetivo de cada panel y flash del elegido.
        for (u8 k = 0; k < 2; k++) {
            u8 want = (k == sel) ? MS_DIM_STEPS : 0;
            if (cur[k] != want) cur[k] = (cur[k] < want) ? (u8)(cur[k] + 1) : (u8)(cur[k] - 1);
            u8 fk = (k == sel && flashT < sizeof(msFlashTab)) ? msFlashTab[flashT] : 0;
            if (cur[k] != ad[k] || fk != af[k]) {
                msApply(k, pal, cur[k], fk);
                ad[k] = cur[k];
                af[k] = fk;
            }
        }
        if (flashT < sizeof(msFlashTab)) flashT++;

        if (value & (BUTTON_START | BUTTON_A | BUTTON_C)) break;
        if (value & BUTTON_B) { back = TRUE; break; }
        prev = value;
        SYS_doVBlankProcess();
    }

    if (back) return SCENE_PLAYER_SELECT;

    gameMode  = sel;
    dificultad = (sel == GAME_MODE_ARCADE) ? DIFICULTAD_ARCADE : DIFICULTAD_NORMAL;

    // (08/12) Al confirmar MEGA / ARCADE suena el mismo SFX que al poner pausa en el juego (pause_sfx).
    XGM2_playPCMEx(pause_sfx, sizeof(pause_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);

    // Parpadeo del panel elegido (blanco y normal) y a la partida.
    for (u8 i = 0; i < MS_BLINKS; i++) {
        msApply(sel, pal, MS_DIM_STEPS, (i & 1) ? 0 : MS_FLASH_MAX);
        for (u8 t = 0; t < MS_BLINK_T; t++) { SYS_doVBlankProcess(); animBgStep(); }
    }
    msApply(sel, pal, MS_DIM_STEPS, 0);
    SYS_doVBlankProcess();

    return SCENE_CHAR_SELECT;
}
#endif // TMNT_LITE (seleccion de modo)

// (03/11) Recorrido del modo ARCADE: en lugar de Central Park (y de la cutscene de la ciudad,
// que todavia no existe) se va al garage, y en lugar del dojo (5-2, tampoco existe), a la
// cutscene del Technodrome. En MEGA no cambia nada.
// (07/12) LITE tampoco los lleva (no estan en la ROM): el recorrido salta siempre, sea cual sea el modo.
SceneId gameModeSkip(SceneId s) {
#if TMNT_FULL
    if (gameMode != GAME_MODE_ARCADE) return s;
#endif
    switch (s) {
        case SCENE_SNOW:
        case SCENE_CUT_CITY: return SCENE_4_1;
        case SCENE_DOJO:     return SCENE_CUT_TECHNODROME;
        default:             return s;
    }
}

// ---------------------------------------------------------------------------
// 5b. OPCIONES (10/10) — pantalla "GAME OPTION" del arcade
// ---------------------------------------------------------------------------
// Arte: res/images/option_menu/TELA OPTION_15 CORES.png, cortado por
// tools/gen_option_menu.py en option_bg (fondo con el titulo), option_arrow
// (cursor) y option_font (la letra del ejemplo, ASCII 32..126). Las cuatro
// cabecitas del marco son char_select_head (la hoja de la seleccion de
// personaje): Leo, Mike, Don y Raph, parpadeando.
//
// Filas (y en px, grilla de 16):
//   (GAME LEVEL NORMAL / ARCADE se saco el 03/11: la dificultad la fija el modo, showModeSelect)
//   PLAYER REST   01..09                 -> vidasIniciales  (player.c)
//   CONTINUE      00..09                 -> continuesIniciales
//   CONTROL PAD   TYPE A / B / C / D / E / F -> controlTipo (player.c; 13/12 E y F: C = especial, doble toque = correr)
//                 A.xxx / B.xxx / C.xxx     (que hace cada boton, solo texto)
//   SOUND TEST    BGM00..BGM31 (sin la 01) -> A o C = play/stop (todas las pistas, sin codigos)
//   MUSIC VOLUME  OFF, 01..10            -> bgmLevel / bgmEnabled (24/11 ON/OFF; 11/12 volumen: izquierda/derecha; A/C = silenciar y volver)
//   COLOR MODE    MEGA / ARCADE / MIRAGE / EASTMAN-LAIRD / COMICS / TOYS -> colorMode (29/11; ver playerSheetPalette en player.c)
//   EXIT          START (o B en cualquier fila) vuelve a players
// Los textos en pantalla van en INGLES, como el resto del juego.
//
// El texto va en BG_A con la letra nueva (blanco = indice 13 de PAL0) y BG_A
// corrido 4 px a la derecha: en el arte las columnas arrancan en x = 60 y
// x = 196, que no caen en la grilla de 8.
// ---------------------------------------------------------------------------
// (03/11) Se saco GAME LEVEL (NORMAL / ARCADE): ahora la dificultad la fija el MODO que se elige
// despues de la cantidad de jugadores (showModeSelect). Las filas suben un lugar.
#define OPT_ROW_REST       0
#define OPT_ROW_CONTINUE   1
#define OPT_ROW_PAD        2
#define OPT_ROW_SOUNDTEST  3
#define OPT_ROW_MUSIC      4    // (24/11) MUSIC ON / OFF (bgmEnabled); (11/12) ahora VOLUMEN (bgmLevel)
#if TMNT_MEGA5
// (12/12) MEGA5: sin la fila COLOR MODE (no hay ARCADE, MIRAGE ni COMICS: colorMode queda siempre en MEGA). EXIT sube al lugar que tenia COLOR MODE.
#define OPT_ROW_SALIR      5
#define OPT_ROW_COUNT      6
#else
#define OPT_ROW_COLOR      5    // (29/11) COLOR MODE MEGA / ARCADE / MIRAGE (IDW) / COMICS (colorMode; antes se llamaba IDW)
#define OPT_ROW_SALIR      6
#define OPT_ROW_COUNT      7
#endif

#define OPT_TEXT_HSCROLL   4    // BG_A corrido 4 px (columnas en x = 8c + 4)
#define OPT_LABEL_COL      7    // x = 60
#define OPT_VALUE_COL      24   // x = 196
#define OPT_VALUE_W        13   // ancho del campo de valor (hasta la col 36; 13/12: EASTMAN-LAIRD son 13 letras, antes 11)
#define OPT_CURSOR_X       40
#define OPT_HEAD_Y         7
#define OPT_SPR_TILES      64   // flecha (1) + 4 cabecitas (6 c/u)
#define OPT_BLINK_MIN      90   // parpadeo de las cabecitas: ojos abiertos (minimo)...
#define OPT_BLINK_RANGE   150   // ...mas un azar de hasta esto
#define OPT_BLINK_SHUT      8   // frames con los ojos cerrados

// Fila de texto (en tiles) de cada opcion. CONTROL PAD ocupa 4 renglones
// (TYPE + los tres botones), por eso SOUND TEST salta a la 18.
#include "text_static_on.h"   // (16/12) optLabels es una tabla estatica de LStr (text.h)
#if TMNT_MEGA5
static const u8 optTileRow[OPT_ROW_COUNT] = { 6, 8, 10, 18, 20, 22 };   // EXIT sube al lugar de COLOR MODE
static const LStr optLabels[OPT_ROW_COUNT] = {
    TXT_OPT_REST, TXT_OPT_CONTINUE, TXT_OPT_PAD, TXT_OPT_SOUND, TXT_OPT_MUSIC, TXT_OPT_EXIT
};
#else
static const u8 optTileRow[OPT_ROW_COUNT] = { 6, 8, 10, 18, 20, 22, 24 };
static const LStr optLabels[OPT_ROW_COUNT] = {
    TXT_OPT_REST, TXT_OPT_CONTINUE, TXT_OPT_PAD, TXT_OPT_SOUND, TXT_OPT_MUSIC, TXT_OPT_COLOR, TXT_OPT_EXIT
};
#endif
#include "text_static_off.h"
static const s16 optHeadX[4] = { 45, 73, 227, 255 };

// Sound test: TODOS los VGM de musica del juego (29/11: sin codigo secreto ni
// pistas bloqueadas). El numero BGMnn es el del archivo de res/music ("NN - Titulo.vgm",
// nombres estandarizados y correlativos, ver tools/music_rename_map.txt), asi que el
// numero es el del archivo (optDrawSound lo calcula del indice de soundTracks).
// (04/12) Sin la 01 "Opening Demo": la intro cantada va como PCM (INTRO_TITLE_PCM) y el vgm viejo salio de la ROM; el
// sound test salta de BGM00 a BGM02 y el resto conserva su numero.
// Solo queda afuera la variante tecnica "01b - Opening Demo (FM6 libre)" (es el 01 con
// FM6 libre para la voz de la intro) y el jingle del logo de SEGA (musica_intro.vgm,
// que no es del paquete XGM2 multi-pista y no se toca con playMusicRaw).
static const u8* const soundTracks[] = {
    music_credits,          // 00 SanSenpai Credit
    music_profiles,         // 02 Character Profiles
    music_charselect,       // 03 Choose Your Turtle
    music_level1,           // 04 Fire
    music_level2,           // 05 April's Room
    music_boss,             // 06 Fight!
    music_ending,           // 07 April is Kidnapped
    music_stage2_1,         // 08 Downtown
    music_scene_clear,      // 09 Scene Clear Theme 1
    music_level3,           // 10 The Sewers
    music_garage,           // 11 Parking Garage - The Factory
    music_turtle_soup,      // 12 Tonight I dine on Turtle Soup (Cutscene)
    music_winter,           // 13 Winter's Here (Scene 3-1)
    music_freeway,          // 14 Highway Blockade
    music_spring,           // 15 Spring is Here (Cutscene)
    music_skate,            // 16 Highway Chaser
    music_technodrome,      // 17 The Technodrome
    music_techno_cutscene,  // 18 It's Technodrome (Cutscene)
    music_scene_clear2,     // 19 Scene Clear Theme 2
    music_vs_krang,         // 20 VS. Krank
    music_splinter_thanks,  // 21 Thank You My Turtles (Cutscene)
    music_vs_shredder,      // 22 VS. Shredder
    music_konami,           // 23 Konami Logo
    music_shogun,           // 24 Shogun
    music_epilogue,         // 25 Epilogue
    music_turtle_boogie,    // 26 Turtle Boogie
    music_continue,         // 27 Continue
    music_gameover,         // 28 Game Over
    music_hiscore,          // 29 Enter Your Name (02/12)
    music_level3_mega,      // 30 The Sewers (Mega Mode) (03/12)
    music_skate_mega,       // 31 Highway Chaser (Mega Mode) (16/12)
};
#define SOUND_TRACK_COUNT  (sizeof(soundTracks) / sizeof(soundTracks[0]))

// Que hace cada boton en cada TYPE (mismo orden que controlTipo, player.c).
// (16/12) Ahora son ids de boton: el texto "A.RUN" se arma al dibujar (TXT_BTN_* ya no son literales para pegar: selector de idioma).
enum { PB_RUN, PB_ATTACK, PB_JUMP, PB_SPECIAL };
static const u8 optPadBtn[CONTROL_TIPOS][3] = {
    { PB_RUN,    PB_ATTACK, PB_JUMP    },   // TYPE A (el de siempre)
    { PB_ATTACK, PB_JUMP,   PB_RUN     },   // TYPE B
    { PB_JUMP,   PB_ATTACK, PB_RUN     },   // TYPE C (el de por defecto)
    { PB_RUN,    PB_JUMP,   PB_ATTACK  },   // TYPE D (02/11)
    { PB_JUMP,   PB_ATTACK, PB_SPECIAL },   // TYPE E (13/12; correr: doble toque)
    { PB_ATTACK, PB_JUMP,   PB_SPECIAL },   // TYPE F (13/12; correr: doble toque)
};
static const char* optPadBtnName(u8 id) {
    switch (id) {
        case PB_RUN:    return TXT_BTN_RUN;
        case PB_ATTACK: return TXT_BTN_ATTACK;
        case PB_JUMP:   return TXT_BTN_JUMP;
        default:        return TXT_BTN_SPECIAL;
    }
}

static void optDrawValue(u8 row, const char* text) {
    VDP_clearText(OPT_VALUE_COL, optTileRow[row], OPT_VALUE_W);
    VDP_drawText(text, OPT_VALUE_COL, optTileRow[row]);
}

static void optDraw2Digits(u8 row, u8 n) {
    char buf[3] = { (char)('0' + n / 10), (char)('0' + n % 10), 0 };
    optDrawValue(row, buf);
}

static void optDrawPad(void) {
    char buf[8];
    {   // (16/12) "TYPE " / "TIPO " + la letra (TXT_PAD_TYPE ya no es un literal: selector de idioma). EN: buf[5]
        const char* t = TXT_PAD_TYPE;
        u8 k = 0;
        for (; t[k] && k < 6; k++) buf[k] = t[k];
        buf[k++] = (char)('A' + controlTipo);
        buf[k] = 0;
    }
    optDrawValue(OPT_ROW_PAD, buf);
    for (u8 b = 0; b < 3; b++) {
        u8 r = optTileRow[OPT_ROW_PAD] + 2 * (b + 1);
        VDP_clearText(OPT_VALUE_COL, r, OPT_VALUE_W);
        char line[16];
        line[0] = (char)('A' + b);
        line[1] = '.';
        const char* bt = optPadBtnName(optPadBtn[controlTipo][b]);
        u8 k = 2;
        for (; bt[k - 2] && k < 15; k++) line[k] = bt[k - 2];
        line[k] = 0;
        VDP_drawText(line, OPT_VALUE_COL, r);
    }
    // (13/12) TYPE E / F: aviso de como se corre, en la columna de las etiquetas (vacia a esa altura), a la altura de la linea B.
    {
        u8 r = optTileRow[OPT_ROW_PAD] + 4;
        VDP_clearText(OPT_LABEL_COL, r, OPT_VALUE_COL - OPT_LABEL_COL - 1);
        if (CONTROL_DTAP_RUN(controlTipo)) VDP_drawText(TXT_PAD_DTAP, OPT_LABEL_COL, r);
    }
}

static void optDrawSound(u8 trackIdx, bool playing) {
    char buf[9] = "BGM01   ";
    // El numero es el del archivo de res/music: el indice de soundTracks, +1 desde la 2da pista (falta la 01).
    u8 n = (u8)(trackIdx + ((trackIdx >= 1) ? 1 : 0));
    buf[3] = (char)('0' + n / 10);
    buf[4] = (char)('0' + n % 10);
    if (playing) { buf[6] = 'O'; buf[7] = 'N'; }
    optDrawValue(OPT_ROW_SOUNDTEST, buf);
}

static void optDrawMusic(void) {
    if (bgmLevel) optDraw2Digits(OPT_ROW_MUSIC, bgmLevel);   // (11/12) 01..10
    else          optDrawValue(OPT_ROW_MUSIC, TXT_OFF);
}

#if !TMNT_MEGA5
static void optDrawColor(void) {
    // (08/12) NORMAL se llama MEGA (default) y se suma ARCADE
    optDrawValue(OPT_ROW_COLOR, (colorMode == COLOR_MODE_IDW) ? "MIRAGE" : (colorMode == COLOR_MODE_COMICS) ? "COMICS" : (colorMode == COLOR_MODE_TOYS) ? "TOYS"
                              : (colorMode == COLOR_MODE_EASTMAN) ? "EASTMAN-LAIRD"
                              : (colorMode == COLOR_MODE_ARCADE) ? "ARCADE" : "MEGA");
}
#endif

// Suma 'dir' a un valor en [lo, hi] dando la vuelta en los extremos.
static u8 optWrap(u8 v, s8 dir, u8 lo, u8 hi) {
    if (dir > 0) return (v >= hi) ? lo : (u8)(v + 1);
    return (v <= lo) ? hi : (u8)(v - 1);
}

SceneId showOptions() {
    clearScene();
    SPR_end();
    SPR_initEx(OPT_SPR_TILES);
    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);

    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, OPT_TEXT_HSCROLL);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);
    SYS_doVBlankProcess();

    // clearScene dejo las paletas en negro: se arma todo y se revela con fade.
    VDP_drawImageEx(BG_B, LRES(option_bg),
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    VDP_loadFont(LRESLAT(option_font), DMA);
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(1);

    for (u8 r = 0; r < OPT_ROW_COUNT; r++)
        VDP_drawText(LSTR(optLabels[r]), OPT_LABEL_COL, optTileRow[r]);

    // Cabecitas (PAL1 = paleta de la seleccion de personaje, que tiene los
    // colores de las cuatro bandanas).
    Sprite* heads[4];
    u16     headTimer[4];
    for (u8 t = 0; t < 4; t++) {
        heads[t] = SPR_addSprite(&char_select_head, optHeadX[t], OPT_HEAD_Y,
                                 TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (heads[t]) SPR_setAnimAndFrame(heads[t], t, 0);
        headTimer[t] = OPT_BLINK_MIN + t * 37;
    }
    Sprite* cursor = SPR_addSprite(&option_arrow, OPT_CURSOR_X, optTileRow[0] * 8,
                                   TILE_ATTR(PAL0, TRUE, FALSE, FALSE));

    u8 trackIdx = 0;
    // Estado del soundtest. Se lleva LOCAL: XGM2_isPlaying() lee el status del
    // Z80 y tarda ~1 frame en reflejar un play/stop (el indicador mentiria).
    bool sndPlaying = FALSE;
    u8   lastLevel  = bgmLevel ? bgmLevel : BGM_LEVEL_MAX;   // (11/12) nivel al que vuelve A/C despues de silenciar

    optDraw2Digits(OPT_ROW_REST, vidasIniciales);
    optDraw2Digits(OPT_ROW_CONTINUE, continuesIniciales);
    optDrawPad();
    optDrawSound(trackIdx, FALSE);
    optDrawMusic();
#if !TMNT_MEGA5
    optDrawColor();
#endif
    SPR_update();

    u16 target[32];
    for (u8 i = 0; i < 16; i++) {
        target[i]      = LRES(option_bg)->palette->data[i];
        target[16 + i] = LRES(char_select_bg)->palette->data[i];
    }
    PAL_fadeIn(0, 31, target, 20, FALSE);

    u8  sel  = 0;
    u16 prev = 0;

    // START/B pueden venir presionados del menu de players: esperar release.
    while (JOY_readJoypad(JOY_1) & (BUTTON_START | BUTTON_B))
        SYS_doVBlankProcess();

    while (1) {
        u16 value = JOY_readJoypad(JOY_1);

        if (justPressedJoy(value, prev, BUTTON_UP))   sel = (sel + OPT_ROW_COUNT - 1) % OPT_ROW_COUNT;
        if (justPressedJoy(value, prev, BUTTON_DOWN)) sel = (sel + 1) % OPT_ROW_COUNT;

        s8 dir = 0;
        if (justPressedJoy(value, prev, BUTTON_LEFT))  dir = -1;
        if (justPressedJoy(value, prev, BUTTON_RIGHT)) dir = +1;

        switch (sel) {
            case OPT_ROW_REST:
                if (dir) {
                    vidasIniciales = optWrap(vidasIniciales, dir, 1, 9);
                    optDraw2Digits(OPT_ROW_REST, vidasIniciales);
                }
                break;
            case OPT_ROW_CONTINUE:
                if (dir) {
                    continuesIniciales = optWrap(continuesIniciales, dir, 0, 9);
                    optDraw2Digits(OPT_ROW_CONTINUE, continuesIniciales);
                }
                break;
            case OPT_ROW_PAD:
                if (dir) {
                    controlTipo = optWrap(controlTipo, dir, 0, CONTROL_TIPOS - 1);
                    optDrawPad();
                }
                break;
            case OPT_ROW_SOUNDTEST:
                if (dir) {
                    trackIdx = optWrap(trackIdx, dir, 0, (u8)(SOUND_TRACK_COUNT - 1));
                    // setLoopNumber(-1) SIEMPRE antes del play: el driver
                    // latchea el loop en el instante del play.
                    if (sndPlaying) {
                        // (18/11) Reporte de un tester (0.5.6, Evergenesis): cambiando seguido entre
                        // BGM16 (Technodrome, el unico con muestras PCM de bateria) y BGM15/17, el tema
                        // nuevo queda corrupto. Antes se mandaba el play ENCIMA del tema anterior (con
                        // su PCM sonando y su tabla de muestras en el Z80); ahora se frena, se dejan
                        // pasar 2 cuadros (como boss_vo) y recien despues arranca el otro.
                        XGM2_stop();
                        SYS_doVBlankProcess();
                        SYS_doVBlankProcess();
                        XGM2_setLoopNumber(-1);
                        playMusicRaw(soundTracks[trackIdx], bgmLevel ? musicScaleVol(100) : 100);   // (24/11) el SOUND TEST suena aun con MUSIC OFF; (11/12) con el volumen elegido
                    }
                    optDrawSound(trackIdx, sndPlaying);
                }
                if (justPressedJoy(value, prev, BUTTON_A) || justPressedJoy(value, prev, BUTTON_C)) {
                    if (sndPlaying) { XGM2_stop(); sndPlaying = FALSE; }
                    else {
                        XGM2_setLoopNumber(-1);
                        playMusicRaw(soundTracks[trackIdx], bgmLevel ? musicScaleVol(100) : 100);   // (11/12) con el volumen elegido (OFF = pleno, como antes)
                        sndPlaying = TRUE;
                    }
                    optDrawSound(trackIdx, sndPlaying);
                }
                break;
            case OPT_ROW_MUSIC:
                // (11/12) Izquierda/derecha: volumen 0..BGM_LEVEL_MAX (sin dar la vuelta: 0 = OFF y 10 = tope).
                // A/C: silencia (OFF) y, otra vez, vuelve al nivel de antes (como el ON/OFF de antes).
                {
                    u8 lv = bgmLevel;
                    if (dir > 0)      { if (lv < BGM_LEVEL_MAX) lv++; }
                    else if (dir < 0) { if (lv > 0) lv--; }
                    else if (justPressedJoy(value, prev, BUTTON_A) || justPressedJoy(value, prev, BUTTON_C))
                        lv = lv ? 0 : lastLevel;
                    if (lv != bgmLevel) {
                        bgmLevel   = lv;
                        bgmEnabled = (bool)(lv != 0);
                        if (lv) lastLevel = lv;
                        optDrawMusic();
                        if (sndPlaying) musicSetVolLive(musicScaleVol(100));   // el tema del SOUND TEST sube/baja al instante (OFF = mudo)
                    }
                }
                break;
#if !TMNT_MEGA5
            case OPT_ROW_COLOR:
                if (dir || justPressedJoy(value, prev, BUTTON_A) || justPressedJoy(value, prev, BUTTON_C)) {
                    // (06/12) MEGA -> ARCADE -> MIRAGE -> EASTMAN-LAIRD (13/12) -> COMICS -> TOYS (17/12) (izquierda: al reves; 08/12 NORMAL pasa a MEGA y entra ARCADE)
                    colorMode = optWrap(colorMode, (dir < 0) ? -1 : 1, COLOR_MODE_MEGA, OPT_COLOR_MAX);
                    optDrawColor();
                }
                break;
#endif
        }

        if (cursor) SPR_setPosition(cursor, OPT_CURSOR_X, optTileRow[sel] * 8);

        // Parpadeo de las cabecitas (mismo ritmo que la seleccion de personaje).
        for (u8 t = 0; t < 4; t++) {
            if (!heads[t]) continue;
            if (headTimer[t] > 0) { headTimer[t]--; continue; }
            if (heads[t]->frameInd == 0) {
                SPR_setFrame(heads[t], 1);
                headTimer[t] = OPT_BLINK_SHUT;
            } else {
                SPR_setFrame(heads[t], 0);
                headTimer[t] = OPT_BLINK_MIN + (random() % OPT_BLINK_RANGE);
            }
        }

        // SALIR: START sobre EXIT, o B en cualquier fila.
        if (((value & BUTTON_START) && sel == OPT_ROW_SALIR) || (value & BUTTON_B))
            break;

        prev = value;
        SPR_update();
        SYS_doVBlankProcess();
    }

    // Cortar la musica del soundtest y esperar release para que el mismo
    // boton no atraviese la pantalla de players al volver.
    XGM2_stop();
    XGM2_setLoopNumber(-1);
    PAL_fadeOutAll(20, FALSE);
    while (JOY_readJoypad(JOY_1) & (BUTTON_START | BUTTON_B))
        SYS_doVBlankProcess();

    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setTextPriority(0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    // Restaurar la fuente default y el presupuesto de sprites del juego.
    FONT_DEFAULT_LOAD();
    SPR_end();
    SPR_initEx(752);

    return SCENE_PLAYER_SELECT;
}

// ---------------------------------------------------------------------------
// Seleccion de personaje (08/10): geometria de char_select_bg (320x224)
// ---------------------------------------------------------------------------
// Retratos de 64x128 en x = 10, 89, 168, 247 (paso de 79 px), y = 66..193.
// Cabezas de los marcos: 21x16 en x = 10 + 79*t, y = 18.
// (15/12) Arte nuevo del artista: antes x = 13 + 77*t (retratos) y 15 + 77*t, y = 20 (cabezas).
#define CSEL_COL_STEP       79
#define CSEL_PORTRAIT_X0    10
#define CSEL_PORTRAIT_Y     66
#define CSEL_HEAD_X0        10
#define CSEL_HEAD_Y         18
// Globo "nUP" (30x29, la punta en la columna 10 de la celda): arranca 17 px
// adentro del retrato y 8 px arriba de su borde superior (el tope del globo
// queda debajo de "SELECT YOUR TURTLES"), asi la punta entra ~20 px en el
// retrato, como en el arcade.
#define CSEL_BADGE_DX       17
#define CSEL_BADGE_Y        (CSEL_PORTRAIT_Y - 8)
#define CSEL_BADGE_BLINK    30    // periodo del titileo mientras elige (2/3 visible)
#define CSEL_BLINK_MIN      90    // frames con los ojos abiertos (minimo)...
#define CSEL_BLINK_RANGE   150    // ...mas un azar de hasta esto
#define CSEL_BLINK_SHUT      8    // frames con los ojos cerrados
#define CSEL_CONFIRM_HOLD   30    // pausa con los globos fijos antes del fade
#define CSEL_SPR_TILES     160    // area de sprites de esta pantalla (ver showCharSelect)

static s16 csBadgeX(s8 turtle) {
    return (s16)(CSEL_PORTRAIT_X0 + turtle * CSEL_COL_STEP + CSEL_BADGE_DX);
}

// ---------------------------------------------------------------------------
// 6. Selección de personaje
// ---------------------------------------------------------------------------
// (15/12) Los mismos sonidos que la seleccion de modo (showModeSelect): al mover el cursor la barrita
// de vida que se rellena (refill_life_sfx) y al confirmar el SFX de la pausa (pause_sfx).
static void csCursorSfx(void) {
    XGM2_playPCMEx(refill_life_sfx, sizeof(refill_life_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
}
static void csConfirmSfx(void) {
    XGM2_playPCMEx(pause_sfx, sizeof(pause_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

SceneId showCharSelect() {
    // (08/10) Pantalla nueva, armada como la del arcade a partir del arte de
    // Gustavo "res/images/hud/select player_15 CORES.png" (ver
    // tools/gen_char_select.py, que la corta en tres recursos):
    //   - char_select_bg: la pantalla entera es UNA imagen en BG_B (los marcos
    //     1UP..4UP con nombre y barra, "SELECT YOUR TURTLES", los cuatro
    //     retratos a color y la linea de KONAMI).
    //   - char_select_badge: el globo "nUP" de cada jugador, apoyado arriba
    //     del retrato que tiene elegido. Fila = jugador, frame = tortuga (el
    //     globo toma el color de la tortuga que marca). Titila mientras el
    //     jugador elige y queda fijo cuando confirma con START.
    //   - char_select_head: las cabezas de los marcos, que parpadean cada
    //     tanto (frame 0 ojos abiertos, frame 1 cerrados).
    // Todo comparte la paleta del PNG fuente en PAL0.
    clearScene();

    // VRAM: el fondo son 715 tiles unicos (16 + 715 = 731), que no entran con
    // el area de sprites de 752 del resto del juego (empezaria en 688). Aca
    // alcanza con 160: dos globos (10 tiles c/u) + cuatro cabezas (6 c/u).
    // Al salir se restaura el 752, igual que hace showOptions.
    SPR_end();
    SPR_initEx(CSEL_SPR_TILES);

    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);

    // clearScene dejo las paletas en negro: se dibuja todo y se revela con un
    // fade, asi no se ve la imagen armandose.
    VDP_drawImageEx(BG_B, LRES(char_select_bg),
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);

    // Cabezas de los marcos (encima de las que ya trae el fondo).
    Sprite* heads[4];
    u16     headTimer[4];
    for (u8 t = 0; t < 4; t++) {
        heads[t] = SPR_addSprite(&char_select_head, CSEL_HEAD_X0 + t * CSEL_COL_STEP,
                                 CSEL_HEAD_Y, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        if (heads[t]) SPR_setAnimAndFrame(heads[t], t, 0);
        // Desfasados para que no parpadeen las cuatro juntas.
        headTimer[t] = CSEL_BLINK_MIN + t * 37;
    }

    // Jugadores: 1 o 2 (con 4 esta pantalla se saltea, ver showPlayerSelect).
    const u8 nSel = (cantidadJugadores >= 2) ? 2 : 1;
    const bool cpu2 = cpuAllyActive();   // (03/12) co-op CPU
    s8      sel[2]   = { 0, 2 };            // P2 arranca en Don
    bool    ready[2] = { FALSE, FALSE };
    bool    cpuPicking = FALSE;      // co-op CPU: ya empezo la eleccion de la tortuga de la CPU
    u16     prev[2]  = { 0, 0 };
    Sprite* badge[2] = { NULL, NULL };
    for (u8 k = 0; k < nSel; k++) {
        badge[k] = SPR_addSprite(&char_select_badge, csBadgeX(sel[k]), CSEL_BADGE_Y,
                                 TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        if (badge[k]) {
            SPR_setAnimAndFrame(badge[k], k, sel[k]);
            SPR_setDepth(badge[k], SPR_MIN_DEPTH);   // por delante de todo
        }
    }
    SPR_update();

    PAL_fadeIn(0, 15, LRES(char_select_bg)->palette->data, 20, FALSE);
    playMusicVol(music_charselect, VOL_MUSIC_SELECT);

    // START puede venir apretado de la pantalla anterior.
    while (JOY_readJoypad(playerJoy(0)) & BUTTON_START) SYS_doVBlankProcess();

    u16 tick = 0;
    while (1) {
        tick++;
        for (u8 k = 0; k < nSel; k++) {
            // (04/12) CO-OP CPU: el P1 elige su tortuga y despues, con el mismo mando, la de la CPU
            // (globo "CPU", fila 5 del badge). La CPU no puede repetir la del P1.
            if (cpu2 && k == 1) {
                if (!ready[0]) {
                    if (badge[1]) SPR_setVisibility(badge[1], HIDDEN);
                } else if (!ready[1]) {
                    u16 v = JOY_readJoypad(playerJoy(0));
                    if (!cpuPicking) {
                        // Primer cuadro de la 2da eleccion: arranca en la primera libre; el START que
                        // confirmo al P1 no cuenta como confirmacion de la CPU.
                        cpuPicking = TRUE;
                        sel[1]  = (s8)charFirstFree(sel[0]);
                        prev[1] = v;
                        if (badge[1]) {
                            SPR_setAnimAndFrame(badge[1], 4, sel[1]);
                            SPR_setPosition(badge[1], csBadgeX(sel[1]), CSEL_BADGE_Y);
                        }
                    }
                    s8 before = sel[1];
                    if (justPressedJoy(v, prev[1], BUTTON_RIGHT)) sel[1] = charMove(sel[1], sel[0], +1);
                    if (justPressedJoy(v, prev[1], BUTTON_LEFT))  sel[1] = charMove(sel[1], sel[0], -1);
                    if (sel[1] != before) csCursorSfx();
                    if (sel[1] != before && badge[1]) {
                        SPR_setAnimAndFrame(badge[1], 4, sel[1]);
                        SPR_setPosition(badge[1], csBadgeX(sel[1]), CSEL_BADGE_Y);
                    }
                    if (justPressedJoy(v, prev[1], BUTTON_START)) { ready[1] = TRUE; csConfirmSfx(); }
                    prev[1] = v;
                    if (badge[1])
                        SPR_setVisibility(badge[1],
                            (ready[1] || (tick % CSEL_BADGE_BLINK) < (CSEL_BADGE_BLINK * 2 / 3))
                                ? VISIBLE : HIDDEN);
                } else if (badge[1]) {
                    SPR_setVisibility(badge[1], VISIBLE);
                }
                continue;
            }
            u16 v = JOY_readJoypad(playerJoy(k));
            if (!ready[k]) {
                s8 other = (nSel == 2 && !cpu2) ? sel[k ^ 1] : -1;
                s8 before = sel[k];
                if (justPressedJoy(v, prev[k], BUTTON_RIGHT)) sel[k] = charMove(sel[k], other, +1);
                if (justPressedJoy(v, prev[k], BUTTON_LEFT))  sel[k] = charMove(sel[k], other, -1);
                if (sel[k] != before) csCursorSfx();
                if (sel[k] != before && badge[k]) {
                    SPR_setAnimAndFrame(badge[k], k, sel[k]);
                    SPR_setPosition(badge[k], csBadgeX(sel[k]), CSEL_BADGE_Y);
                }
                if (justPressedJoy(v, prev[k], BUTTON_START)) { ready[k] = TRUE; csConfirmSfx(); }
            }
            // Titila mientras elige, fijo una vez confirmado.
            if (badge[k])
                SPR_setVisibility(badge[k],
                    (ready[k] || (tick % CSEL_BADGE_BLINK) < (CSEL_BADGE_BLINK * 2 / 3))
                        ? VISIBLE : HIDDEN);
            prev[k] = v;
        }

        // Parpadeo de las cabezas.
        for (u8 t = 0; t < 4; t++) {
            if (!heads[t]) continue;
            if (headTimer[t] > 0) { headTimer[t]--; continue; }
            if (heads[t]->frameInd == 0) {
                SPR_setFrame(heads[t], 1);
                headTimer[t] = CSEL_BLINK_SHUT;
            } else {
                SPR_setFrame(heads[t], 0);
                headTimer[t] = CSEL_BLINK_MIN + (random() % CSEL_BLINK_RANGE);
            }
        }

        SPR_update();
        SYS_doVBlankProcess();

        if (ready[0] && (nSel == 1 || ready[1])) break;
    }

    personajeSeleccionado = sel[0];
    if (nSel == 2) personaje2Seleccionado = sel[1];

    // Un instante con los globos fijos antes de irse.
    for (u8 k = 0; k < nSel; k++) if (badge[k]) SPR_setVisibility(badge[k], VISIBLE);
    for (u16 t = 0; t < CSEL_CONFIRM_HOLD; t++) { SPR_update(); SYS_doVBlankProcess(); }

    XGM2_stop();
    PAL_fadeOutAll(20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    SPR_end();                 // suelta globos y cabezas
    SPR_initEx(752);           // presupuesto de sprites del resto del juego
    SPR_update();
    SYS_doVBlankProcess();

    // Nueva partida: reiniciar vidas/puntaje persistentes y continues
    // antes del nivel 1.
    playerPersistReset();
    continuesLeft = continuesIniciales;
    return SCENE_CINEMATIC_FIRE;
}

// showFireCinematic() (SCENE_CINEMATIC_FIRE) vive en src/cinematic_fire.c:
// es la cinematica del rescate de April que va entre la seleccion de
// personaje y el titulo del nivel 1.

// ---------------------------------------------------------------------------
// 7. Título del nivel 1 — texto letra a letra con la fuente arcade
// ---------------------------------------------------------------------------
// La fuente (title_font en level1.res) está en orden ASCII 32..126, tiles de
// 8x8, así que se carga con VDP_loadFont y VDP_drawText funciona directo.
// ---------------------------------------------------------------------------
#define TITLE_CHAR_DELAY  5   // frames entre letra y letra (~12 letras/seg)

// Dibuja el texto letra a letra con 'delay' frames entre letras.
// Devuelve TRUE si se pidió saltar con START.
// ---------------------------------------------------------------------------
// HUD EN LAS PANTALLAS DE TITULO (01/10)
// ---------------------------------------------------------------------------
// Los titulos de nivel muestran el HUD de la partida (marcos, puntaje, vidas y
// barra) y la barra de cada jugador se RECARGA de a una raya mientras dura el
// titulo, como el arcade. La vida queda llena en el estado persistente, asi
// que el nivel arranca con la barra completa. Los que estan FUERA de juego
// (s_persistOut) muestran su HUD vacio y no se recargan.
//
// No hay Player de verdad (no hay tortugas en pantalla): el HUD se alimenta de
// un Player "de papel" con lo persistido (playerPersistPeek); hudPlayerUpdate
// solo lee vida, vidas, puntaje y charIndex.
//
// CHOQUE DE FUENTES: el puntaje del HUD se escribe con hud_font en la ranura
// de la fuente (VDP_drawText), y el titulo usa title_font. Mientras el HUD
// esta prendido, title_font va a TITLE_FONT_VRAM y el titulo se dibuja a mano
// (titleDrawText) con esos tiles, en PAL0 como siempre.
#define TITLE_FONT_VRAM     (TILE_USER_INDEX + MAX_PLAYERS * HUD_VRAM_PER_PLAYER)
#define TITLE_REFILL_TICKS  8     // frames por raya recargada (10 rayas ~1.3 s)

static bool      titleHudOn = FALSE;
static u8        titleNPl;
static u16       titleRefillTick;
static Player    titlePl[MAX_PLAYERS];
static HudPlayer titleHud[MAX_PLAYERS];

// (29/11) Columna para centrar 'text' en las 40 columnas. En INGLES devuelve 'enX', el x que ya tenia
// cada texto a mano (asi la ROM en ingles no cambia ni un tile); en los demas idiomas se centra por largo.
// (17/12) FULL con selector (TMNT_MULTILANG): la ROM es "EN" por compilacion pero el idioma se elige al ejecutar, asi que en ES / PT
// tambien se centra por largo (antes usaban el x del ingles y los creditos iniciales quedaban corridos).
static u16 txtCenterX(const char* text, u16 enX) {
#if TMNT_LANG == TMNT_LANG_EN
#if TMNT_MULTILANG
    if (gameLang != LANG_EN) return (u16)((40 - strlen(text)) / 2);
#endif
    (void)text;
    return enX;
#else
    (void)enX;
    return (u16)((40 - strlen(text)) / 2);
#endif
}

static void titleDrawText(const char* text, u16 x, u16 y) {
    if (!titleHudOn) { VDP_drawText(text, x, y); return; }
    for (u16 i = 0; text[i] != 0; i++) {
        u8 c = (u8)text[i];
        if (c < 32 || c > 126) c = 32;
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                              TITLE_FONT_VRAM + (c - 32)),
                         (u16)(x + i), y);
    }
}

// ---------------------------------------------------------------------------
// SILUETA DEL JEFE bajo el titulo de la SCENE (15/11, solo Mega Mode)
// ---------------------------------------------------------------------------
// Debajo del texto "SCENE N / frase" camina en el lugar el jefe del tramo, de UN solo color
// (silueta plana): se dibuja con una linea de paleta propia (PAL2, libre en los titulos: PAL0 es
// la fuente y PAL1 el HUD) con los 16 colores iguales, asi el sprite no usa sus colores. Para
// cambiar el color: TITLE_SIL_COLOR (formato VDP 0x0BGR). Los datos de cada jefe salen de medir
// la fila de caminar de su hoja: 'cx' = centro en X de lo opaco dentro de la celda, 'bottom' =
// fila de los pies + 1 (la silueta queda centrada en pantalla y con los pies en TITLE_SIL_BASE_Y).
// El texto sube TITLE_SIL_RISE filas en Mega para que no se pise con el jefe mas alto (~92 px).
// Si no hay VRAM para el sprite (SPR_addSpriteSafe da NULL) simplemente no se muestra.
#define TITLE_SIL_COLOR   0x0E08     // violeta/magenta intenso
#define TITLE_SIL_BASE_Y  216        // pies, en pixeles de pantalla
#define TITLE_SIL_TICKS   6          // frames por cuadro de la caminata
#define TITLE_SIL_RISE    2          // filas que sube el texto

typedef struct { const SpriteDefinition* def; u8 anim; s16 cx; s16 bottom; } TitleSil;
static const TitleSil titleSils[6] = {
    { &rocksteady_boss, 1,  48, 104 },   // SCENE 1: Rocksteady (caminar = fila 1)
    { &bebop_boss,      2,  67, 120 },   // SCENE 2: Bebop
#if TMNT_FULL
    { &snow_tora,       0,  50, 104 },   // SCENE 3: Tora
#else
    { &rocksteady_boss, 1,  48, 104 },   // SCENE 3: (07/12) LITE no tiene Central Park: el titulo no se muestra, relleno
#endif
    { &granitor_boss,   2,  90, 143 },   // SCENE 4: Granitor
    { &granitor_boss,   2,  90, 143 },   // SCENE 5: Granitor
    { &shredder_boss,   1,  82,  95 },   // SCENE 6: Shredder
};
static Sprite* titleSilSpr = NULL;
static u8      titleSilTick, titleSilFrame, titleSilN;

static u16 titleRise(void) { return (gameMode == GAME_MODE_MEGA) ? TITLE_SIL_RISE : 0; }

static void titleSilBegin(u8 scene) {
    titleSilSpr = NULL;
    if (gameMode != GAME_MODE_MEGA || scene < 1 || scene > 6) return;
    const TitleSil* t = &titleSils[scene - 1];
    u16 pal[16];
    for (u16 i = 0; i < 16; i++) pal[i] = TITLE_SIL_COLOR;
    PAL_setColors(32, pal, 16, CPU);                        // PAL2
    titleSilSpr = SPR_addSpriteSafe(t->def, (s16)(160 - t->cx), (s16)(TITLE_SIL_BASE_Y - t->bottom),
                                    TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    if (!titleSilSpr) return;
    SPR_setAutoAnimation(titleSilSpr, FALSE);               // algunas hojas traen timer 0
    SPR_setAnim(titleSilSpr, t->anim);
    SPR_setFrame(titleSilSpr, 0);
    titleSilN = (u8)t->def->animations[t->anim]->numFrame;
    titleSilTick = 0; titleSilFrame = 0;
}

static void titleSilStep(void) {
    if (!titleSilSpr || titleSilN < 2) return;
    if (++titleSilTick < TITLE_SIL_TICKS) return;
    titleSilTick = 0;
    if (++titleSilFrame >= titleSilN) titleSilFrame = 0;
    SPR_setFrame(titleSilSpr, titleSilFrame);
}

static void titleSilEnd(void) {
    if (!titleSilSpr) return;
    SPR_releaseSprite(titleSilSpr);
    titleSilSpr = NULL;
    SPR_update();
}

static void titleHudBegin(void) {
    titleNPl = numJugadores();
    VDP_loadTileSet(LRESLAT(title_font), TITLE_FONT_VRAM, DMA);
    VDP_loadFont(LRESLAT(hud_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL1);
    PAL_setColors(16, playerSheetPalette(), 16, DMA);   // PAL1: tortugas/HUD (26/10: o la de Slash)
    hudSetPlane(BG_A);
    hudInit();
    for (u8 k = 0; k < titleNPl; k++) {
        Player* p = &titlePl[k];
        memset(p, 0, sizeof(Player));
        u8 lives; u16 score; s16 hp; bool out;
        playerPersistPeek(k, &lives, &score, &hp, &out);
        p->lives     = lives;
        p->score     = score;
        p->health    = out ? 0 : hp;
        p->gameOver  = out;
        p->charIndex = (u8)(playerChar(k) & 3);
        hudPlayerInit(&titleHud[k], p, hudPlayerCol(k),
                      (u16)(TILE_USER_INDEX + k * HUD_VRAM_PER_PLAYER));
        hudPlayerUpdate(&titleHud[k]);
    }
    titleRefillTick = 0;
    titleHudOn = TRUE;
    SPR_update();
}

static bool titleHudFull(void) {
    for (u8 k = 0; k < titleNPl; k++)
        if (!titlePl[k].gameOver && titlePl[k].health < PLAYER_MAX_HEALTH) return FALSE;
    return TRUE;
}

// Un frame: una raya mas cada TITLE_REFILL_TICKS. 'fill' = llenar de una
// (se salteo el titulo con START).
static void titleHudStep(bool fill) {
    titleSilStep();                        // (15/11) caminata de la silueta del jefe
    if (!titleHudOn) return;
    bool tick = (++titleRefillTick >= TITLE_REFILL_TICKS);
    if (tick) titleRefillTick = 0;
    bool refilled = FALSE;
    for (u8 k = 0; k < titleNPl; k++) {
        Player* p = &titlePl[k];
        if (!p->gameOver && p->health < PLAYER_MAX_HEALTH && (tick || fill)) {
            p->health = fill ? PLAYER_MAX_HEALTH : (s16)(p->health + 1);
            if (!fill) refilled = TRUE;
        }
        hudPlayerUpdate(&titleHud[k]);
    }
    // (22/11) Un "blip" por cada barrita que se rellena (refill_life.wav), una sola vez aunque sean 2 jugadores.
    if (refilled)
        XGM2_playPCMEx(refill_life_sfx, sizeof(refill_life_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
    SPR_update();
}

static void titleHudEnd(void) {
    if (!titleHudOn) return;
    for (u8 k = 0; k < titleNPl; k++)
        if (!titlePl[k].gameOver) playerPersistSetHealth(k, PLAYER_MAX_HEALTH);
    titleHudOn = FALSE;
}

// Espera final del titulo: 'frames' y ademas, con el HUD prendido, que se
// termine de recargar la barra. START corta (y llena la barra de una).
// 'perFrame' corre cada frame (el 1-1 apaga ahi el tema de la cinematica).
static void titleHold(u16 frames, void (*perFrame)(void)) {
    while (frames > 0 || (titleHudOn && !titleHudFull())) {
        if (frames > 0) frames--;
        if (perFrame) perFrame();
        if (JOY_readJoypad(JOY_1) & BUTTON_START) { titleHudStep(TRUE); break; }
        titleHudStep(FALSE);
        SYS_doVBlankProcess();
    }
}

static bool drawTextTypewriter(const char* text, u16 x, u16 y, u16 delay) {
    char buf[2];
    buf[1] = 0;

    for (u16 i = 0; text[i] != 0; i++) {
        buf[0] = text[i];

        // Los espacios no se dibujan, pero sí consumen tiempo (ritmo natural)
        if (buf[0] != ' ')
            titleDrawText(buf, x + i, y);

        // Espera entre letras, con posibilidad de saltar
        for (u16 f = 0; f < delay; f++) {
            if (JOY_readJoypad(JOY_1) & BUTTON_START) {
                titleHudStep(TRUE);
                return TRUE;
            }
            titleHudStep(FALSE);   // (01/10) el HUD recarga mientras se escribe
            SYS_doVBlankProcess();
        }
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// 3. Pantalla de creditos y agradecimientos
// ---------------------------------------------------------------------------
// Usa la fuente arcade del título (title_font). OJO: la fuente cubre ASCII
// 32..126, por eso los textos van SIN acentos ni signos especiales (por eso
// STEPHANE y no STEPHANE con acento).
//
// (19/09) Reescrita en ingles, sin el bloque en espanol: equipo + creador de
// SGDK + la lista de ripeadores de sprites de la comunidad.
//
// La pantalla son 40 columnas x 28 filas. Cada linea se centra a mano:
//     x = (40 - strlen(texto)) / 2
// Si se toca un texto HAY QUE recalcular su x, no hay centrado automatico.
//
// OJO 1 - GLIFOS VACIOS: font_tmnt_arcade.png tiene los 95 tiles de ASCII
// 32..126, pero varios estan EN BLANCO y se dibujan como un espacio:
//     # $ % & * + / < = > @ [ \ ] ^ _ ` { | }
// Por eso la barra de "2D Assets / Background Artist" va como guion y el
// separador "* * *" que habia antes no se veia (se saco).
// Disponibles: letras, digitos y  ! " ' ( ) , - . : ; ?
//
// OJO 2 - INTERLINEADO: los glifos ocupan las 8 filas del tile, no tienen
// margen. Dos lineas en filas consecutivas se tocan. Van todas de dos en dos
// (2, 4, 6, ...): 13 lineas es el maximo que entra asi en las 28 filas.
// (26/09) Ahora van en las IMPARES (1..27): 14 lineas.
// ---------------------------------------------------------------------------
#define CREDITS_CHAR_DELAY  2   // Más rápido que el título (hay mucho texto)
#define SGDK_HOLD_SECS   4   // Segundos con el texto completo en pantalla

// ---------------------------------------------------------------------------
// 2b. "POWERED BY:" + logo animado de SGDK (26/11)
// ---------------------------------------------------------------------------
// Va entre el logo de Konami y los creditos de texto. Fuente arcade del titulo
// (blanca con sombreado azul): el texto sale letra a letra y, debajo, el logo de
// SGDK se arma (silueta -> contorno -> relleno) y hace el resplandor de paleta
// del logo de SEGA (tools/gen_sgdk_logo_shine.py). Cuadro 14 = el logo tal cual.
// START corta en cualquier momento. Sin musica (el jingle de Konami ya termino).
#define PB_TEXT_X        14     // "POWERED BY:" = 11 columnas: (40 - 11) / 2
#define PB_TEXT_Y        11     // fila de tiles (88 px)
#define PB_LOGO_X        112    // 96 px de logo: (320 - 96) / 2
#define PB_LOGO_Y        120    // 4 filas de tiles, con aire bajo el texto
#define PB_CHAR_DELAY    3      // cuadros entre letras
#define PB_FRAME_TICKS   4      // cuadros de pantalla por cuadro del logo
#define PB_LAST_FRAME    14
#define PB_HOLD_SECS     3      // con el logo ya quieto

static bool pbWait(u16 frames) {          // TRUE = START
    while (frames-- > 0) {
        if (JOY_readJoypad(JOY_1) & BUTTON_START) return TRUE;
        SYS_doVBlankProcess();
    }
    return FALSE;
}

SceneId showPoweredByIntro() {
    clearScene();

    VDP_loadFont(LRESLAT(title_font), DMA);
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    PAL_setPalette(PAL1, sgdk_logo_shine_spr.palette->data, DMA);

    Sprite* logo = SPR_addSprite(&sgdk_logo_shine_spr, PB_LOGO_X, PB_LOGO_Y,
                                 TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    if (logo) {
        SPR_setAutoAnimation(logo, FALSE);
        SPR_setFrame(logo, 0);                    // silueta negra: invisible sobre el fondo
        SPR_update();
    }

    // 1. El texto, letra a letra (START saltea todo)
    const u16 pbX = txtCenterX(TXT_POWERED_BY, PB_TEXT_X);   // (29/11) EN: PB_TEXT_X
    bool skip = drawTextTypewriter(TXT_POWERED_BY, pbX, PB_TEXT_Y, PB_CHAR_DELAY);
    if (skip) VDP_drawText(TXT_POWERED_BY, pbX, PB_TEXT_Y);

    // 2. El logo: del cuadro 0 al 14 (se arma y brilla)
    if (!skip) skip = pbWait(10);
    for (u16 f = 0; f <= PB_LAST_FRAME && !skip; f++) {
        if (logo) { SPR_setFrame(logo, (s16)f); SPR_update(); }
        skip = pbWait(PB_FRAME_TICKS);
    }
    if (logo) { SPR_setFrame(logo, PB_LAST_FRAME); SPR_update(); }

    // Si salteo con START, que el mismo press no corte tambien la pausa final
    while (JOY_readJoypad(JOY_1) & BUTTON_START) SYS_doVBlankProcess();

    // 3. Quieto un rato (START corta) y fundido
    u16 hold = (IS_PAL_SYSTEM ? 50 : 60) * PB_HOLD_SECS;
    if (!skip) skip = pbWait(hold);
    PAL_fadeOutAll(skip ? 10 : 30, FALSE);
    while (JOY_readJoypad(JOY_1) & BUTTON_START) SYS_doVBlankProcess();

    if (logo) SPR_releaseSprite(logo);
    SPR_update();
    SYS_doVBlankProcess();
    FONT_DEFAULT_LOAD();
    clearScene();
    return SCENE_SGDK;
}

SceneId showSGDKIntro() {
    clearScene();

    // Fuente arcade + su paleta (blanco con sombreado azul, fondo negro)
    VDP_loadFont(LRESLAT(title_font), DMA);
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);

    // Líneas centradas en las 40 columnas de pantalla: x = (40 - len) / 2
    LSTATIC const struct { const char* text; u16 x; u16 y; } lines[] = {     // (16/12) LSTATIC: ver text.h
        //   texto                                     x   y     len
        // (26/11) Credito nuevo: equipo del port + agradecimientos especiales
        // (sin los ripeadores de sprites, por ahora). Filas impares, la 15 vacia
        // separa el equipo de los agradecimientos. OJO: el glifo "_" de la fuente
        // esta en blanco, por eso "SLASH BYTES" va con espacio.
        { TXT_CR_TEAM,                                 10,  1 },  // 20
        { "GUSTAVO VALENZUELA (SLASH BYTES)",           4,  3 },  // 32
        { TXT_CR_LEAD,                                  2,  5 },  // 36
        { "SANSENPAI35",                               14,  7 },  // 11
        { TXT_CR_MUSIC,                                17,  9 },  // 5
        { "ROBSON RICARDO",                            13, 11 },  // 14
        { TXT_CR_COLOR,                                 1, 13 },  // 37
        { TXT_CR_THANKS_TO,                            11, 17 },  // 18
        { "RAY CASTELLO",                              14, 19 },  // 12
        { TXT_CR_CODE_HELP,                             5, 21 },  // 29
        { "STEPHANE DALLONGEVILLE",                     9, 23 },  // 22
        { TXT_CR_SGDK,                                  1, 25 },  // 38
    };
    const u16 numLines = sizeof(lines) / sizeof(lines[0]);

    // Aparición letra a letra; START saltea y muestra todo de una
    bool skipped = FALSE;
    // (29/11) Con otro idioma los textos cambian de largo: x se recalcula centrado (EN: la tabla).
    for (u16 i = 0; i < numLines && !skipped; i++)
        skipped = drawTextTypewriter(lines[i].text, txtCenterX(lines[i].text, lines[i].x), lines[i].y, CREDITS_CHAR_DELAY);

    if (skipped)
        for (u16 i = 0; i < numLines; i++)
            VDP_drawText(lines[i].text, txtCenterX(lines[i].text, lines[i].x), lines[i].y);

    // Si salteó con START, esperar a que lo suelte para que el mismo press
    // no corte también la pausa final
    while (JOY_readJoypad(JOY_1) & BUTTON_START)
        SYS_doVBlankProcess();

    // Mantener el texto completo en pantalla (START corta)
    u16 timer = (IS_PAL_SYSTEM ? 50 : 60) * SGDK_HOLD_SECS;
    while (timer > 0) {
        timer--;
        if (JOY_readJoypad(JOY_1) & BUTTON_START) break;
        SYS_doVBlankProcess();
    }

    // Restaurar la fuente por defecto de SGDK para el resto del juego
    FONT_DEFAULT_LOAD();

    clearScene();
    return SCENE_CREDITS;
}

// ---------------------------------------------------------------------------
// Creditos — reconocimiento al adaptador musical
// ---------------------------------------------------------------------------
// Nombre del artista (logo de 200px) centrado con el esqueleto animado al
// lado (bloque de 280px centrado: logo x=20..220, esqueleto x=220..300).
// Texto con la fuente arcade (title_font, ASCII 32..126, sin acentos).
// ---------------------------------------------------------------------------
#define CREDITS_LOGO_X  20
#define CREDITS_LOGO_Y  128
#define CREDITS_SKEL_X  220
#define CREDITS_SKEL_Y  100
#define CREDITS_HOLD_SECS  3   // (02/12) el jingle nuevo dura 2,98 s (antes 2,8 con 2 s de pausa: se cortaba)

#if TMNT_LITE
// (07/12) LITE: sin el credito de SanSenpai35 (ni su logo, ni el esqueleto, ni el jingle: tools/gen_lite_res.py).
SceneId showCredits() { return SCENE_INTRO_ARCADE; }
#else
SceneId showCredits() {
    clearScene();

    // Fuente arcade + su paleta (blanco con sombreado azul, fondo negro)
    VDP_loadFont(LRESLAT(title_font), DMA);
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);

    // Nombre del artista (logo) y esqueleto animado: paletas propias en
    // PAL1/PAL2 (PAL0 queda para el texto).
    Sprite* logo = SPR_addSprite(&sansenpai_logo, CREDITS_LOGO_X, CREDITS_LOGO_Y, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    Sprite* skel = SPR_addSprite(&skeleton_music, CREDITS_SKEL_X, CREDITS_SKEL_Y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (logo) PAL_setPalette(PAL1, sansenpai_logo.palette->data, DMA);
    if (skel) {
        PAL_setPalette(PAL2, skeleton_music.palette->data, DMA);
        SPR_setAnim(skel, 0);
    }

    // Líneas centradas en las 40 columnas: x = (40 - len) / 2
    const char* line1 = TXT_CR_OST_1;   // EN: 30 chars → x=6 (a mano)
    const char* line2 = TXT_CR_OST_2;   // EN: 18 chars → x=11
    const u16 ost1X = txtCenterX(line1, 6), ost2X = txtCenterX(line2, 11);   // (29/11)

    bool skipped;
    skipped = drawTextTypewriter(line1, ost1X, 5, TITLE_CHAR_DELAY);
    if (!skipped) skipped = drawTextTypewriter(line2, ost2X, 7, TITLE_CHAR_DELAY);

    if (skipped) {
        VDP_drawText(line1, ost1X, 5);
        VDP_drawText(line2, ost2X, 7);
    }

    // Si salteó con START, esperar a que lo suelte para que el mismo press
    // no corte también la pausa final
    while (JOY_readJoypad(JOY_1) & BUTTON_START)
        SYS_doVBlankProcess();

    // Música: arranca UNA vez antes de la pausa final (se reproduce una sola
    // vez durante los CREDITS_HOLD_SECS segundos).
    XGM2_setLoopNumber(0);
    playMusicVol(music_credits, VOL_MUSIC_CREDITS);

    // Mantener en pantalla (el esqueleto se anima vía SPR_update; START corta)
    u16 timer = (IS_PAL_SYSTEM ? 50 : 60) * CREDITS_HOLD_SECS;
    while (timer > 0) {
        timer--;
        if (JOY_readJoypad(JOY_1) & BUTTON_START) break;
        SPR_update();
        SYS_doVBlankProcess();
    }

    XGM2_setLoopNumber(-1);   // restaurar loop infinito para la siguiente música
    FONT_DEFAULT_LOAD();
    clearScene();
    return SCENE_INTRO_ARCADE;
}
#endif // TMNT_LITE (credito de SanSenpai35)

static bool title11MusicOff;
static void title11StopMusic(void) {
#if INTRO_TITLE_PCM
    // (18/11) El tema es PCM: XGM2_isPlaying() (musica) da FALSE de entrada; se espera a que termine el PCM.
    if (XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK)) return;
#endif
    if (!title11MusicOff && !XGM2_isPlaying()) { XGM2_stop(); title11MusicOff = TRUE; }
}

SceneId showScene11Title() {
    title11MusicOff = FALSE;
    // (18/09) keepAudio: la cinematica del rescate deja sonando el tema de la
    // intro y tiene que seguir durante todo el titulo. Se corta al final, ya
    // con la pantalla en negro, antes de que el nivel arranque music_level1.
    clearSceneEx(TRUE);

    // Esperar a que se suelte START: venimos de confirmar personaje con
    // START y, si sigue apretado, saltearía el título sin querer.
    while (JOY_readJoypad(JOY_1) & BUTTON_START)
        SYS_doVBlankProcess();

    // Cargar la fuente arcade en VRAM (ocupa el lugar de la fuente de SGDK)
    VDP_loadFont(LRESLAT(title_font), DMA);

    // Paleta de la fuente (blanco con sombreado azul; color 0 = negro).
    // PAL_setColors respeta la longitud real de la paleta exportada (4 colores).
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);

    const char* line1 = TXT_SCENE_1;
    const char* line2 = TXT_S1_LINE2;
    const char* line3 = TXT_S1_LINE3;
    const u16 c1 = txtCenterX(line1, 16), c2 = txtCenterX(line2, 11), c3 = txtCenterX(line3, 14);   // (29/11) EN: los de siempre

    titleHudBegin();   // (01/10) HUD de la partida + recarga de la barra
    titleSilBegin(1);  // (15/11) silueta de Rocksteady (solo Mega)
    const u16 rise = titleRise();

    // Aparición letra a letra (START saltea la animación)
    bool skipped;
    skipped = drawTextTypewriter(line1, c1, (u16)(10 - rise), TITLE_CHAR_DELAY);
    if (!skipped) skipped = drawTextTypewriter(line2, c2, (u16)(13 - rise), TITLE_CHAR_DELAY);
    if (!skipped) skipped = drawTextTypewriter(line3, c3, (u16)(15 - rise), TITLE_CHAR_DELAY);

    // Si salteó, mostramos el texto completo de una
    if (skipped) {
        titleDrawText(line1, c1, (u16)(10 - rise));
        titleDrawText(line2, c2, (u16)(13 - rise));
        titleDrawText(line3, c3, (u16)(15 - rise));
    }

    // Mantener el texto completo 2 segundos (60 fps NTSC / 50 fps PAL)
    //
    // (19/09) Acá también se APAGA el tema de la cinemática. Viene sonando
    // desde la mitad de la cinemática del rescate con XGM2_setLoopNumber(0),
    // o sea una sola pasada: cuando el VGM llega al final el driver deja de
    // sonar pero sigue cargado, así que en cuanto XGM2_isPlaying() da FALSE
    // se lo para de verdad. El flag evita mandarle el comando al Z80 en cada
    // frame una vez que ya está parado.
    titleHold((IS_PAL_SYSTEM ? 50 : 60) * 2, title11StopMusic);
    titleHudEnd();
    titleSilEnd();

    // Restaurar la fuente por defecto de SGDK para el resto del juego
    FONT_DEFAULT_LOAD();

    // IMPORTANTE: la cinemática dejó el driver en "una sola pasada". El nivel
    // llama a playMusicVol(music_level1) SIN tocar el loop, así que si no se
    // restaura acá el tema del nivel sonaría una vez y se cortaría.
    XGM2_setLoopNumber(-1);
#if INTRO_TITLE_PCM
    XGM2_stopPCM(INTRO_TITLE_PCM_CINE_CH);   // (18/11) si el titulo termina antes que el PCM, que no pise music_level1
#endif

    clearScene();
    return SCENE_1_1;
}

// ---------------------------------------------------------------------------
// 7 bis. Título de la SCENE 2 — mismo tratamiento que el de la Scene 1
// ---------------------------------------------------------------------------
// Entra justo después de la cutscene en la que Shredder se escapa por la
// ventana del edificio en llamas (showEnding). Misma fuente arcade
// (title_font), mismo efecto de aparición letra a letra y mismo skip por
// START. La segunda línea son 34 caracteres: entra justa en las 40 columnas
// de la pantalla arrancando en la columna 3.
// ---------------------------------------------------------------------------
SceneId showScene21Title() {
    clearScene();

    // Venimos de showEnding, donde START adelanta el hold final: esperar a que
    // lo suelten para no saltear también este título.
    while (JOY_readJoypad(JOY_1) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_loadFont(LRESLAT(title_font), DMA);
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);

    const char* line1 = TXT_SCENE_2;
    const char* line2 = TXT_S2_LINE2;
    const u16 c1 = txtCenterX(line1, 16), c2 = txtCenterX(line2, 3);   // (29/11) EN: los de siempre

    titleHudBegin();   // (01/10)
    titleSilBegin(2);  // (15/11) silueta de Bebop (solo Mega)
    const u16 rise = titleRise();

    bool skipped;
    skipped = drawTextTypewriter(line1, c1, (u16)(10 - rise), TITLE_CHAR_DELAY);
    if (!skipped) skipped = drawTextTypewriter(line2, c2, (u16)(13 - rise), TITLE_CHAR_DELAY);

    if (skipped) {
        titleDrawText(line1, c1, (u16)(10 - rise));
        titleDrawText(line2, c2, (u16)(13 - rise));
    }

    titleHold((IS_PAL_SYSTEM ? 50 : 60) * 2, NULL);
    titleHudEnd();
    titleSilEnd();

    FONT_DEFAULT_LOAD();

    clearScene();
    return SCENE_2_1;
}

// ---------------------------------------------------------------------------
// 7 ter. Titulos de las SCENE 3 a 6 (18/10: recorrido del arcade + NES)
// ---------------------------------------------------------------------------
// Mismo tratamiento que los de la SCENE 1 y 2. Antes habia un titulo por
// nivel (SCENE 3..9); ahora cada SCENE agrupa dos niveles y el titulo va solo
// antes del primero (ver el recorrido en scenes.h).
#define SCENE_S3_LINE2  TXT_S3_LINE2   // (29/11) textos en text.h
#define SCENE_S4_LINE2  TXT_S4_LINE2
#define SCENE_S5_LINE2  TXT_S5_LINE2
#define SCENE_S6_LINE2  TXT_S6_LINE2

static SceneId showStageTitle(const char* line1, const char* line2, SceneId next) {
    clearScene();
    while (JOY_readJoypad(JOY_1) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_loadFont(LRESLAT(title_font), DMA);
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);

    u16 col1 = (u16)((40 - strlen(line1)) / 2);
    u16 col2 = (u16)((40 - strlen(line2)) / 2);

    titleHudBegin();   // (01/10)
    titleSilBegin((u8)(line1[strlen(line1) - 1] - '0'));   // (15/11) silueta del jefe del tramo ("SCENE N"; 29/11: el numero es el ultimo caracter, sirve en los 3 idiomas)
    const u16 rise = titleRise();

    bool skipped;
    skipped = drawTextTypewriter(line1, col1, (u16)(10 - rise), TITLE_CHAR_DELAY);
    if (!skipped) skipped = drawTextTypewriter(line2, col2, (u16)(13 - rise), TITLE_CHAR_DELAY);
    if (skipped) {
        titleDrawText(line1, col1, (u16)(10 - rise));
        titleDrawText(line2, col2, (u16)(13 - rise));
    }

    titleHold((IS_PAL_SYSTEM ? 50 : 60) * 2, NULL);
    titleHudEnd();
    titleSilEnd();

    FONT_DEFAULT_LOAD();
    clearScene();
    return next;
}

SceneId showSceneS3Title() {
    // (03/11) En modo ARCADE no hay Central Park: el titulo ("LET'S MELT THE SNOW...") se saltea
    // y se sigue al garage (gameModeSkip).
#if TMNT_LITE
    return gameModeSkip(SCENE_SNOW);   // (07/12) LITE: sin Central Park
#else
    if (gameMode == GAME_MODE_ARCADE) return gameModeSkip(SCENE_SNOW);
#endif
    return showStageTitle(TXT_SCENE_3, SCENE_S3_LINE2, SCENE_SNOW);
}
SceneId showSceneS4Title() { return showStageTitle(TXT_SCENE_4, SCENE_S4_LINE2, SCENE_5_1); }
SceneId showSceneS5Title() { return showStageTitle(TXT_SCENE_5, SCENE_S5_LINE2, SCENE_7_1); }
SceneId showSceneS6Title() { return showStageTitle(TXT_SCENE_6, SCENE_S6_LINE2, SCENE_8_1); }

// ---------------------------------------------------------------------------
// 7 quater. PANTALLAS PROVISORIAS (18/10)
// ---------------------------------------------------------------------------
// Las cinematicas intermedias y los dos niveles del port de NES todavia no
// tienen arte. Mientras tanto, cada una es una pantalla negra con un texto
// que dice que es y la escena sigue sola (START adelanta). Cuando llegue el
// arte, se reemplaza su entrada en main.c por la funcion de verdad: el
// recorrido (a donde va cada una) ya esta armado aca.
#define PENDING_SECS  3

typedef struct {
    SceneId     id;
    const char* line1;
    const char* line2;
    SceneId     next;
} PendingScene;

static const PendingScene pendingScenes[] = {
    // (28/10) SCENE_CUT_SHREDDER_APRIL ya tiene su imagen: showCutShredderApril (cut_scenes.c).
    { SCENE_SNOW,               "SCENE 3-1: SNOW IN N.Y.",       "(LEVEL COMING SOON)",    SCENE_CUT_CITY },
    // (07/12) SCENE_CUT_CITY ya tiene su cutscene: showCutCity (cut_scenes.c; imagenes provisorias).
    // (23/10) SCENE_CUT_VAN ya tiene su imagen: showCutVan (cut_scenes.c).
    { SCENE_CUT_SPLINTER,       "SPLINTER HAS SOMETHING TO SAY", "(CUTSCENE COMING SOON)", SCENE_DOJO },
    // (04/11) SCENE_DOJO ya tiene su fondo: showSceneDojo (level_dojo.c).
    // (29/10) SCENE_CUT_TECHNODROME ya tiene su imagen: showCutTechnodrome (cut_scenes.c).
};
#define PENDING_COUNT  ((u16)(sizeof(pendingScenes) / sizeof(pendingScenes[0])))

SceneId showPendingScene(SceneId id) {
    const PendingScene* ps = NULL;
    for (u16 i = 0; i < PENDING_COUNT; i++)
        if (pendingScenes[i].id == id) ps = &pendingScenes[i];
    if (!ps) return SCENE_SEGA;

    clearScene();
    while (JOY_readJoypad(JOY_1) & BUTTON_START)
        SYS_doVBlankProcess();

    VDP_setScreenWidth320();
    VDP_loadFont(LRESLAT(title_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    VDP_drawText(ps->line1, (u16)((40 - strlen(ps->line1)) / 2), 12);
    VDP_drawText(ps->line2, (u16)((40 - strlen(ps->line2)) / 2), 15);
    // (28/11) La pantalla de despues de Central Park (cutscene todavia sin arte) suena con "Spring is Here" (6,9 s, una
    // pasada: setLoopNumber(0) ANTES del play). Dura lo que el tema (tope 10 s) en vez de los PENDING_SECS de siempre.
    const bool spring = (id == SCENE_CUT_CITY);
    if (spring) { XGM2_setLoopNumber(0); playMusicVol(music_spring, 80); }
    PAL_fadeIn(0, 15, title_font_pal.data, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    const u16 pfps = IS_PAL_SYSTEM ? 50 : 60;
    u16 timer = (u16)(pfps * (spring && bgmEnabled ? 10 : PENDING_SECS));
    u16 elapsed = 0;
    while (timer > 0) {
        timer--;
        elapsed++;
        if (JOY_readJoypad(JOY_1) & BUTTON_START) break;
        if (spring && bgmEnabled && elapsed > pfps && !XGM2_isPlaying()) break;   // termino el tema (1 s de margen: el play tarda en arrancar)
        SYS_doVBlankProcess();
    }

    FONT_DEFAULT_LOAD();
    clearScene();
    if (spring) XGM2_setLoopNumber(-1);   // el tema de una pasada dejo el loop en 0
    return ps->next;
}

// ---------------------------------------------------------------------------
// (10/10) OLEADAS DEL ARCADE (1-1 y 1-2)
// ---------------------------------------------------------------------------
// Ordenadas segun el video del arcade (gameplayARCADE/tmnt.avi): que foot
// soldier entra, por que lado y en que punto del nivel. Las X de camara
// estan en coordenadas del fondo del port (el fondo es el del arcade: se
// midio el scroll del video contra el PNG). Las paradas de camara siguen
// siendo las del port.
//   side +1 = entra por la DERECHA, -1 = por la IZQUIERDA.
//   how  0 = caminando · 1 = morado: patada (der.) / voltereta (izq.)
typedef struct { u8 type; s8 side; s16 y; u8 how; } WaveSpawn;

static bool waveSpawnOne(Enemy* list, const WaveSpawn* w, s16 camX) {
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &list[i];
        if (e->state != ENEMY_STATE_INACTIVE) continue;
        u8  pal = (w->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE ||
                   w->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? PAL3 : PAL2;
        s16 camL = camX;
        s16 camR = camX + SCREEN_PIXEL_WIDTH;
        s16 wd   = enemySpriteW(w->type);
        if (w->how == 1 && w->type == ENEMY_TYPE_FOOT_SOLDIER) {
            if (w->side > 0) initEnemyKickSpawn(e, camR, w->y, -1, pal, w->type);
            else             initEnemySomersaultSpawn(e, camL - wd, w->y, 1, pal, w->type);
        } else {
            if (w->side > 0) initEnemyWalkInSpawn(e, camR, w->y, -1, pal, w->type);
            else             initEnemyWalkInSpawn(e, camL - wd, w->y, 1, pal, w->type);
        }
        return TRUE;
    }
    return FALSE;
}

#define FS_P ENEMY_TYPE_FOOT_SOLDIER
#define FS_O ENEMY_TYPE_FOOT_SOLDIER_ORANGE
#define FS_W ENEMY_TYPE_FOOT_SOLDIER_WHITE
#define FS_K ENEMY_TYPE_FOOT_SOLDIER_KNIFE

// 1-1: los que entran SIN frenar la camara (se disparan una sola vez cuando
// la camara pasa por 'cam'; si no hay cupo quedan esperando).
typedef struct { s16 cam; WaveSpawn w; } CamSpawn;
static const CamSpawn l11Walkers[] = {
    {  40, { FS_O, +1, 168, 0 } },   // naranja por la derecha (arcade cuadro 1560)
    { 220, { FS_P, +1, 176, 0 } },   // morado por la derecha (1986)
    { 380, { FS_K, +1, 188, 0 } },   // 2do blanco del CUCHILLO (2388)
    { 480, { FS_O, +1, 160, 0 } },   // naranja (2450)
};
#define L11_WALKERS (sizeof(l11Walkers) / sizeof(l11Walkers[0]))
// 1-1, zona 1 (camara 150): morados por los dos lados (arcade 1693-1980).
static const WaveSpawn l11Zone1[] = {
    { FS_P, +1, 160, 0 }, { FS_P, -1, 186, 0 }, { FS_P, +1, 176, 1 },
};
// 1-1, zona 2 (camara 300): el blanco del CUCHILLO por la derecha (2151) y un
// morado por la izquierda (2073); el dinamitero de la escalera va aparte.
static const WaveSpawn l11Zone2[] = {
    { FS_K, +1, 170, 0 }, { FS_P, -1, 150, 1 },
};
// 1-1, zona 3 (camara 561, la 2da puerta queda en x 157 de pantalla, como en
// el arcade): morados por la izquierda (3150-3260).
static const WaveSpawn l11Zone3[] = {
    { FS_P, -1, 162, 1 }, { FS_P, -1, 190, 0 },
};
// 1-1, zona 3b (camara 731, la 3ra puerta): morados por la izquierda y
// naranjas por la derecha, de a poco (3430-3900).
static const WaveSpawn l11Zone3b[] = {
    { FS_P, -1, 170, 0 }, { FS_O, +1, 158, 0 }, { FS_P, -1, 190, 1 },
    { FS_O, +1, 182, 0 }, { FS_P, -1, 150, 0 },
};
// 1-1, ascensores: despues de los 2 morados de los ascensores, 2 morados por
// la izquierda (4198, 4266).
static const WaveSpawn l11Elev2[] = {
    { FS_P, -1, 160, 1 }, { FS_P, -1, 188, 0 },
};
// (11/10) 1-2 REVISADO con el video nuevo (gameplayARCADE/tmnt.avi, la sala
// de April entre los frames 6290 y 7880; camara medida frame a frame contra
// bg_nivel1_2.png). El 1-2 del arcade es CORTO:
//   sala A    solo los 2 morados del arranque, juntos por la derecha
//             (6300). No entra nadie mas: la cola de 6 morados que habia
//             (sacada de un video viejo) se fue.
//   oleada B  apenas cae el ultimo morado: 2 blancos de la ESPADA por la
//             izquierda (6964, uno en cada lane) y 1 naranja del FUSIL por la
//             derecha (6972). El naranja de los shurikens NO esta en esta sala.
//   final     con la camara ya en su tope (120, frame 7560) entra 1 morado
//             por la izquierda, y recien cuando cae (7808) emerge el taladro
//             de Rocksteady (~7880). Ver L12_LAST_FOOT.
static const WaveSpawn l12WaveB[] = {
    { FS_W, -1, 162, 0 }, { FS_W, -1, 188, 0 },
    { ENEMY_TYPE_FOOT_SOLDIER_GUN, +1, 174, 0 },
};
static const WaveSpawn l12LastFoot = { FS_P, -1, 178, 0 };
// (01/12) Punto de camara donde se clava la oleada B (los 2 blancos por la izquierda y el naranja por la derecha).
// Con la camara en 0 los blancos nacian en el borde izquierdo de la sala y se los veia caminar SOBRE EL SILLON
// (el sillon llega hasta x ~95 del fondo). Ahora, al caer los 2 morados de la sala A, la camara se suelta hasta
// aca (hay que avanzar), se clava, y recien ahi entra la oleada B: con el sillon ya casi fuera de pantalla.
// Medido sobre una captura de Gustavo (el fondo calza con la camara en X = 70, correlacion 0,82).
#define L12_WAVEB_CAM_X  70
#define WAVE_BASE(a) ((u8)(sizeof(a) / sizeof(a[0])))

// (20/10) Total de una oleada con los foot soldiers EXTRA de la dificultad
// (difficulty.h): se calcula la primera vez que se la pide en el nivel y queda
// fijo (los extra repiten la tabla desde el principio). waveTotalsReset() al
// empezar el 1-1 y el 1-2.
#define WAVE_TOT_SLOTS 8
static const WaveSpawn* waveTotArr[WAVE_TOT_SLOTS];
static u8 waveTotN[WAVE_TOT_SLOTS];
static void waveTotalsReset(void) {
    for (u8 i = 0; i < WAVE_TOT_SLOTS; i++) waveTotArr[i] = NULL;
}
__attribute__((noinline)) static u8 waveTotal(const WaveSpawn* w, u8 n) {
    u8 i;
    for (i = 0; i < WAVE_TOT_SLOTS; i++) {
        if (waveTotArr[i] == w) return waveTotN[i];
        if (!waveTotArr[i]) break;
    }
    u8 tot = (u8)(n + diffWaveExtra(n));
    if (i < WAVE_TOT_SLOTS) { waveTotArr[i] = w; waveTotN[i] = tot; }
    return tot;
}
#define WAVE_N(a) waveTotal(a, WAVE_BASE(a))

// Cola de una oleada: va soltando de a uno mientras haya menos de 'maxOn'
// vivos. Devuelve TRUE cuando ya salieron todos. 'n' = entradas de la tabla;
// con los extra de la dificultad se vuelve a empezar por la primera.
__attribute__((noinline)) static bool waveQueueStep(Enemy* list, const WaveSpawn* w, u8 n, u8* next,
                          u16* active, u8 maxOn, s16 camX) {
    u8 tot = waveTotal(w, n);
    while (*next < tot && *active < maxOn) {
        if (!waveSpawnOne(list, &w[*next % n], camX)) break;
        (*next)++;
        (*active)++;
    }
    return *next >= tot;
}

// ---------------------------------------------------------------------------
// 8. Nivel 1 — fondo scrolleable + fuego en primer plano + jugador
// ---------------------------------------------------------------------------
SceneId showScene11() {
    clearScene();

    // --- Presupuesto del motor de sprites para ESTE nivel (15/09) ---
    // Se CALCULA, no se estima: el area de sprites vive en
    // [TILE_FONT_INDEX - size .. TILE_FONT_INDEX-1], asi que el tope seguro es
    // TILE_FONT_INDEX menos el ultimo tile de usuario que usa el nivel.
    // Los tiles de usuario del nivel 1 son, en este orden: fondo, fuego, un
    // bloque de barra de vida POR JUGADOR y los bloques de sparks.
    //
    // Antes esto era un 752 global (main.c) puesto a ojo, y hacia cuentas la
    // cosa no cerraba: con 1-2 jugadores el final real de los tiles de usuario
    // deja un tope de 749, o sea que el 752 ya se comia 3 tiles del bloque de
    // sparks_2. Ahora sale exacto para cualquier cantidad de jugadores.
    //
    // OJO: esto TIENE que ir antes de cualquier SPR_addSprite de la escena
    // (SPR_initEx resetea el motor y libera lo que hubiera).
    const u8   nPlSetup    = numJugadores();
    const bool sparksFullOn = (nPlSetup <= 2);   // 4P apaga puertas y piso
    const u16  bgUserTiles  = TILE_USER_INDEX + bg_level1.tileset->numTile
                              + FIRE_CELL_TILES;
    const u16  barTiles     = (u16)2 * HUD_VRAM_PER_PLAYER;
    // (16/09) Con 4 jugadores NO va ningun spark: ni puertas, ni piso, ni
    // ascensor. Sus tres bloques de VRAM de fondo (16+13+35 = 64 tiles) se los
    // queda entero el motor de sprites.
    const u16  sparkTiles   = sparksFullOn
                              ? (SPARKS_TILES + ELEV_SPARK_TILES)
                              : 0;
    SPR_initEx((u16)(TILE_FONT_INDEX - (bgUserTiles + barTiles + sparkTiles)));

    // --- Fondo con STREAMING de columnas (nivel completo de 1376px) ---
    // bgInit carga la paleta + tileset completo a VRAM y dibuja las primeras
    // 64 columnas en el plano circular BG_B. bgUpdate() revela columnas nuevas
    // a medida que la cámara avanza.
    // Mapa de paletas del nivel:
    //   PAL0 → fondo | PAL1 → tortugas | PAL2 → foot soldiers (morado + naranja) + fuego | PAL3 → foot soldier blanco
    bgInit();
    // clearScene deja BG_A en el plano 32x32 anterior; al agrandarlo a 64x32
    // las columnas 32..63 pueden contener basura de escenas anteriores (por
    // ejemplo el HUD de una intro) que se ve como una franja vertical en el
    // centro del nivel. Limpiamos todo BG_A antes de dibujar el fuego.
    VDP_clearPlane(BG_A, TRUE);

    // --- Fuego en primer plano (BG_A, prioridad alta) ---
    // Los tiles del fuego van a VRAM justo después del tileset del fondo.
    fireInit(TILE_USER_INDEX + bg_level1.tileset->numTile, &fire_tiles, PAL2);

    // --- Marcos del HUD (sprites de alto nivel, franja superior de 32px) ---
    // Los marcos ya NO consumen tiles de plano: viven en el area de sprites
    // (SPR_initEx). El primer tile libre de BG es el que sigue al fuego; ahi
    // van los bloques de la barra de vida (8 tiles por jugador).
    hudInit();
    u16 hudVramFree = TILE_USER_INDEX + bg_level1.tileset->numTile + FIRE_CELL_TILES;


    // Estado global de la IA de grupo: contador de atacantes simultáneos y
    // reparto de targets entre los jugadores presentes (1 o 2).
    resetEnemyAI(cantidadJugadores);
    waveTotalsReset();   // (20/10) oleadas con los extra de la dificultad

    // Shurikens: resetear el sistema de proyectiles del foot soldier naranja.
    shurikenInit();
    // Dinamita del morado de la escalera (18/09): un solo cartucho, guionado.
    tntInit();

    // La paleta PAL3 (foot soldier BLANCO) la carga levelFadeIn al final del
    // setup. Antes era la del naranja: desde el 24/09 el naranja comparte la
    // paleta del morado (PAL2), asi que esta linea quedo para el blanco.

    // --- Música del nivel (los SFX por PCM siguen activos) ---
    playMusicVol(music_level1, VOL_MUSIC_LEVEL1);

    // --- Inicializar jugador(es) ---
    // Las 4 tortugas comparten la paleta unificada, así que P1 y P2 usan PAL1.
    // (14/09) nPl = jugadores presentes (1..4). 'dosJugadores' se mantiene con
    // el sentido de "hay mas de uno", que es como lo usa el resto del nivel.
    u8   nPl = numJugadores();
    bool dosJugadores = (nPl >= 2);

    // Los límites izquierdo/derecho reales se recalculan CADA frame en el
    // paso 3 del bucle (dependen de la cámara); acá solo el arranque.
    // (26/11) STATIC: 4 Player en el stack = 672 B de los 2,5 KB (STACK_SIZE 0xA00) del stack de SGDK. Con eso la pila
    // se pasaba ~56 B del limite, pisaba el fin del heap (0xFFF5FE) y MEM_pack (SPR_initEx / SPR_releaseSprite de la cutscene
    // de Shredder) quedaba en bucle infinito. Los inicializa initPlayer justo abajo, como antes.
    static Player p1, p2;
    Player* pls[MAX_PLAYERS] = { &p1, &p2 };
    initPlayer(&p1, playerChar(0), JOY_1, PAL1, 40, 182);   // 5 tiles desde el borde izq
    setPlayerRightBound(&p1, SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
    playerSetWallProbe(playerEndWallProbe);   // (14/11) voltereta contra la pared diagonal del 1-1

    // Jugador 2: nace pegado al P1, adentro de la franja muerta de la camara (CAM_DEAD_ZONE_RIGHT = 120) para que
    // el nivel no arranque solo con scroll involuntario (17/09).
    if (nPl >= 2) {
        initPlayer(pls[1], playerChar(1), playerJoy(1), PAL1, 104, 182);
        setPlayerRightBound(pls[1], SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
    }

    // --- Bola de hierro (obstáculo que cae rebotando) ---
    // Comparte PAL1 (tortugas), ya cargada por initPlayer. Sprite oculto hasta
    // el primer spawn. Dos bolas independientes, mismo arco, cadencia distinta
    // (IRON_BALL_PERIOD / _PERIOD2 -- ver comentario grande más arriba).
    memset(ironBallGrace, 0, sizeof(ironBallGrace));
    ironBallInit(&ironBall, IRON_BALL_PERIOD);
    ironBallInit(&ironBall2, IRON_BALL_PERIOD2);

    // --- HUD dinámico: barra de vida + vidas + puntaje ---
    // El texto (vidas/puntaje) va con la fuente arcade del HUD (hud_font) sobre
    // BG_A, con prioridad alta (delante de los sprites) y en PAL1 (paleta de
    // las tortugas: la fuente está indexada sobre esa misma paleta). La barra
    // usa PAL1 (ya cargada por initPlayer). Cada jugador tiene su bloque de
    // barra en VRAM: P1 en hudVramFree, P2 a +8.
    VDP_loadFont(LRESLAT(hud_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL1);

    p2JoinReset();   // (17/09) invitacion "PUSH START" en el marco vacio del P2
    static HudPlayer huds[MAX_PLAYERS];
    for (u8 k = 0; k < nPl; k++)
        hudPlayerInit(&huds[k], pls[k], hudPlayerCol(k),
                      (u16)(hudVramFree + k * HUD_VRAM_PER_PLAYER));

    // --- Sparks (puertas + ascensores + decorado fijo): streaming de tiles ---
    // Reservan VRAM de fondo justo después de las 2 barras de vida (se
    // reserva SIEMPRE el bloque de 2 jugadores, haya 1 o 2, para que la
    // dirección no dependa de dosJugadores). Ver el comentario grande junto
    // a SPARKS_* más arriba: reemplaza la vieja rotación de PAL2.
    // (14/09) Se reserva UN bloque de barra POR JUGADOR presente, con un
    // minimo de 2 para que en 1-2 jugadores las direcciones queden EXACTAMENTE
    // donde estaban antes (el modo de 4 corre los sparks 8 tiles mas arriba).
    // (15/09) Y con 4 jugadores los bloques de las puertas y del piso NI SE
    // RESERVAN: el ascensor arranca directo, y esos 56 tiles se los queda el
    // motor de sprites (ver el calculo del presupuesto arriba).
    u16 barBlocks = (u16)2 * HUD_VRAM_PER_PLAYER;
    if (sparksFullOn)
        sparksStreamInit(hudVramFree + barBlocks,
                         hudVramFree + barBlocks + SPARKS_TILES,
                         TRUE);
    else
        sparksStreamInit(0, 0, FALSE);      // 4P: ningun spark

    // --- Estado de continues por jugador (cuenta regresiva + selección) ---
    static ContPlayer conts[MAX_PLAYERS];
    contResetAll(conts);

    // --- Definición de spawns por OLEADAS (trigger-based) ---
    // DESACTIVADOS por ahora (a pedido): el nivel sólo tiene el foot soldier de
    // la intro, los de las puertas y los de los ascensores. Todo el sistema de
    // oleadas queda envuelto en #if 0 para reactivarlo/rediseñarlo más adelante.
    // Cada punto del nivel dispara una oleada: varias entradas con el mismo
    // triggerX. side +1 = entra de FRENTE (off-screen derecha), -1 = por la
    // ESPALDA (off-screen izquierda). Las Y son todas distintas dentro de la
    // oleada (separadas ≥24px, más que ENEMY_SEPARATE_Y) para que no vengan
    // en fila india. La X real se calcula al spawnear, relativa a la cámara.
    // Primera oleada: 3 (2 frente + 1 espalda). El resto: 4 (2 y 2).
    // Si una oleada no tiene lugar (tope MAX_ACTIVE_ENEMIES), las entradas
    // quedan pendientes y van entrando a medida que caen los anteriores.
#if 0  // ---- OLEADAS DESACTIVADAS (rediseño pendiente) ----
    static const EnemySpawnDef spawnDefs[] = {
        // Punto 1 — 3 enemigos
        {  400, +1, 158 }, {  400, +1, 186 }, {  400, -1, 172 },
        // Punto 2 — 4 enemigos
        {  550, +1, 152 }, {  550, +1, 180 }, {  550, -1, 164 }, {  550, -1, 190 },
        // Punto 3 — 4 enemigos
        {  700, +1, 160 }, {  700, +1, 188 }, {  700, -1, 154 }, {  700, -1, 178 },
        // Punto 4 — 4 enemigos
        {  850, +1, 150 }, {  850, +1, 176 }, {  850, -1, 162 }, {  850, -1, 190 },
        // Punto 5 — 4 enemigos
        { 1000, +1, 156 }, { 1000, +1, 184 }, { 1000, -1, 150 }, { 1000, -1, 174 },
        // Punto 6 — 4 enemigos
        { 1150, +1, 166 }, { 1150, +1, 190 }, { 1150, -1, 152 }, { 1150, -1, 180 },
    };
    #define LEVEL1_SPAWN_COUNT (sizeof(spawnDefs) / sizeof(spawnDefs[0]))

    // Cada spawn dispara UNA sola vez: un enemigo muerto no reaparece.
    bool spawnUsed[LEVEL1_SPAWN_COUNT];
    for (u16 i = 0; i < LEVEL1_SPAWN_COUNT; i++) spawnUsed[i] = FALSE;
#endif  // ---- fin OLEADAS DESACTIVADAS ----

    Enemy* const enemies = enemyPoolAcquire();   // (25/11) pool COMPARTIDO: antes 5 x 1136 B de BSS permanente (heap)
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].state = ENEMY_STATE_INACTIVE;
        enemies[i].sprite = NULL;
    }

    // --- Robot(es) del látigo (mini-jefe del final del nivel) ---
    // 1 jugador -> 1 robot · 2 jugadores -> 2 (mismo X, distinto lane).
    // Los que no se spawnean quedan ROBOT_INACTIVE, y robotUpdateN /
    // robotCanBeHit son no-op en ese estado.
    // nRobots: cuantos salen de verdad en esta partida.
    const u8 nRobots = nPlSetup;
    static Robot robots[LEVEL1_MAX_ROBOTS];
    for (u8 r = 0; r < LEVEL1_MAX_ROBOTS; r++) robotInit(&robots[r]);

    // --- Puertas: spawn points sobre los huecos "ACA" del fondo ---
    // doorSpr: sprite de la puerta cerrada (se crea/suelta según visibilidad,
    // para no gastar VRAM de sprites con puertas fuera de pantalla).
    // doorArmed: el jugador ya pasó cerca (queda "armada" aunque se aleje).
    // doorTriggered: ya spawneó su foot soldier (no vuelve a disparar).
    static const s16 doorCenterX[LEVEL1_DOOR_COUNT] = { 429, 718, 846 };
    Sprite* doorSpr[LEVEL1_DOOR_COUNT];
    bool    doorArmed[LEVEL1_DOOR_COUNT];
    bool    doorTriggered[LEVEL1_DOOR_COUNT];
    for (u16 d = 0; d < LEVEL1_DOOR_COUNT; d++) {
        doorSpr[d] = NULL; doorArmed[d] = FALSE; doorTriggered[d] = FALSE;
    }

    // --- Sparks: efecto de fuego detrás de cada puerta rompible ---
    // sparksTimer/sparksFrame ahora son de ámbito de archivo (los maneja
    // sparksStreamInit/Update, ya llamado más arriba junto al HUD).
    Sprite* sparkSpr[LEVEL1_DOOR_COUNT];
    for (u16 d = 0; d < LEVEL1_DOOR_COUNT; d++) sparkSpr[d] = NULL;

    // --- Fuego del piso (26/09): decorativo, en DOS puntos del suelo ---
    // Reemplaza a sparks_2. Sprite comun con auto-animacion (floor_fire, 9
    // frames de 56x32): la llama cambia de forma en cada frame y no se puede
    // streamear a un bloque compartido. Cada uno se crea al acercarse a la
    // camara y se suelta al alejarse, asi en general solo paga uno (25 tiles
    // como maximo). FLOOR_FIRE_X = centro del charco, FLOOR_FIRE_Y = su borde
    // de abajo (coordenadas de mundo; el piso del 1-1 va de y 142 a 200).
    // Van en la parte de ARRIBA del piso: de y=160 para abajo esta la banda
    // del fuego de primer plano (BG_A, prioridad alta), que los tapaba casi
    // enteros (probado con el y=194 de sparks_2). El primero queda en la X
    // de sparks_2; el segundo, entre la escalera y la segunda puerta. Para
    // moverlos alcanza con tocar estas tablas.
    // (15/09) Con 4 jugadores no se crean (ver sparksDoorFloorOn).
    #define FLOOR_FIRE_COUNT   2
    #define FLOOR_FIRE_HALF_W  26     // el charco mide 51..53 px
    #define FLOOR_FIRE_H       32
    #define FLOOR_FIRE_MARGIN  64
    static const s16 floorFireX[FLOOR_FIRE_COUNT] = { 362, 640 };
    static const s16 floorFireY[FLOOR_FIRE_COUNT] = { 158, 152 };
    Sprite* floorFireSpr[FLOOR_FIRE_COUNT] = { NULL, NULL };

    // --- Ascensores: 2 puertas animadas que se abren JUNTAS ---
    // elevPhase: 0=cerradas (esperando que ambas estén centradas) · 1=abriendo
    // (animación) · 2=remover + spawnear OLEADA 1 (2 de los ascensores + 2 por
    // los costados) · 3=oleada 1 activa, esperando que caigan todos · 4=oleada
    // 2 activa (emboscada completa por ambos lados, se dispara sola al limpiar
    // la 1) · 5=hecho, ambas oleadas despejadas (no vuelve a disparar).
    // Ampliado (30/08): antes elevPhase==2 terminaba el
    // encuentro con solo 2 enemigos; ahora es una emboscada de dos oleadas.
    static const s16 elevCenterX[LEVEL1_ELEV_COUNT] = { 972, 1100 };
    Sprite* elevSpr[LEVEL1_ELEV_COUNT];
    for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) elevSpr[ev] = NULL;
    Sprite* elevSparkSpr[LEVEL1_ELEV_COUNT];
    for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) elevSparkSpr[ev] = NULL;
    u8  elevPhase = 0;
    u16 elevTimer = 0;

    s16 cameraX = 0;   // Borde izquierdo de la cámara en coordenadas de mundo
    stageShakeClear();
    bgUpdate(0);       // Scroll inicial

    // --- Fade-in desde negro: todo el setup (fondo, fuego, HUD, jugadores) se
    // cargó con la CRAM negra, así que quedó invisible. Acá se revela la escena.
    // PAL1 = paleta unificada de las tortugas (la misma que cargaba initPlayer).
    levelFadeIn(bg_level1.palette->data,
                playerSheetPalette(),
                enemySheetPalette(),
                foot_soldier_white_mega.palette->data);

    // --- Intro scriptada: se dispara YA, apenas arranca el nivel ---
    // Globo + voice over + primer foot soldier, sin esperar nada. El globo va en
    // posición FIJA de pantalla (independiente del jugador y de la cámara); en
    // el bucle solo corre su ciclo por tiempo (fijo → parpadeo → desaparece).
    const u16 fps          = IS_PAL_SYSTEM ? 50 : 60;
    const u16 bubbleSolidF = fps * BUBBLE_SOLID_SECS;    // tiempo fijo en pantalla
    const u16 bubbleBlinkF = (fps * 3) / 4;              // ~0.75s de parpadeo

    // Globo en posición fija (PAL1 = paleta de las tortugas; depth mínimo →
    // siempre delante de sprites y planos).
    Sprite* bubble = SPR_addSprite(LRES(attack_bubble),
                                   BUBBLE_X_TILES * 8, BUBBLE_SCREEN_Y,
                                   TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (bubble) SPR_setDepth(bubble, SPR_MIN_DEPTH);

    // Voice over: PCM 13.3 kHz, prioridad máxima (15).
    // (18/10) REPARTO DE CANALES PCM (XGM2): CH1 es de la MUSICA -- con un tema
    // sonando, lo que se manda por CH1 no suena (asi se perdia este "Attack!").
    // CH2 = solo voces, CH3 = efectos. Ver claude/canal-pcm-voces en el proyecto.
    XGM2_playPCMEx(attack_vo, sizeof(attack_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);

    // Primer foot soldier: ya spawneado y VISIBLE pegado al borde derecho de la
    // pantalla, entrando (CHASE) hacia el jugador.
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].state == ENEMY_STATE_INACTIVE) {
            initEnemySpawn(&enemies[i],
                           cameraX + SCREEN_PIXEL_WIDTH - ENEMY_SPRITE_W_PURPLE,
                           180, 60, PAL2, ENEMY_TYPE_FOOT_SOLDIER);
            enemies[i].state = ENEMY_STATE_CHASE;
            break;
        }
    }

    u8  introPhase = 1;   // 1=globo fijo 2=parpadeo 3=terminado
    u16 introTimer = 0;

    bool win = FALSE;     // TRUE al matar al robot y limpiar enemigos (fin del nivel)

    // (06/12) "HURRY UP!" ahora vive en hurry.c (lo usan todos los niveles).

    // --- Zonas de combate ---
    s16  cameraLockX = -1;    // -1 = sin bloqueo; >=0 = cameraX no puede superar este valor
    u8   combatZone = 0;      // Zona actual (0-9)
    // (10/10) Oleadas del arcade: colas de cada zona y entradas sin frenar.
    u8   zNext      = 0;      // proximo de la cola de la zona activa
    u8   z3bState   = 0;      // zona 3b (camara 731): 0 antes, 1 activa, 2 hecha
    u8   elev2Next  = 0;
    u8   walkNext   = 0;      // proxima entrada de l11Walkers
    // Un jugador se come UN solo golpe por explosion: la ventana de dano dura
    // varios frames y la invulnerabilidad podria no cubrirla entera.
    u8   tntHitMask = 0;

    // --- Bucle principal del nivel ---
    SceneId jump = PAUSE_NO_JUMP;   // (26/09) nivel elegido en el menu de pausa
    pauseReset();
    idleMissileReset();
    hurryReset();
    playerBadgeReset();   // (12/11)
    while (1) {
        // 0. Pausa (START del control 1). Va ANTES de los continues: el START
        //    que revive al jugador 1 no tiene que abrir la pausa.
        jump = pausePoll(pls, nPl);
        heapGuardFix();   // (26/11) cada cuadro: si la pila piso el fin del heap, MEM_pack/SPR_release no se cuelgan (heap_guard.h)
        if (jump != PAUSE_NO_JUMP) break;

        // 1. Input y física de cada jugador
        for (u8 k = 0; k < nPl; k++) updatePlayer(pls[k]);
        idleMissileUpdate(pls, nPl, cameraX, 0);   // (14/10) modo ARCADE

        // 2. Cámara dead-zone: la mueve el jugador que va MÁS ADELANTE
        //    (estilo arcade), pero SIN dejar nunca al rezagado fuera de
        //    pantalla: si el avance lo sacaría por la izquierda, la cámara
        //    se topea hasta que el otro también avance. Beat-em-up clásico:
        //    la cámara solo va a la derecha, nunca retrocede (por eso solo
        //    revelamos columnas nuevas a la derecha).
        // (26/09) Los que estan fuera de juego (sin vidas: contando el
        // CONTINUE? o ya fuera) no cuentan: su cuerpo no frena la camara.
        s16 leadX, trailX;
        playersSpanX(pls, nPl, &leadX, &trailX);
        s16 leadScreenX = leadX - cameraX;

        if (leadScreenX > CAM_DEAD_ZONE_RIGHT && cameraX < CAM_MAX_X) {
            s16 newCam = cameraX + (leadScreenX - CAM_DEAD_ZONE_RIGHT);
            if (newCam > CAM_MAX_X) newCam = CAM_MAX_X;
            if (cameraLockX >= 0 && newCam > cameraLockX) newCam = cameraLockX;
            if (dosJugadores) {
                // Tope por el rezagado: su frame nunca pasa el borde izquierdo
                s16 camCap = trailX - CAM_TRAIL_MARGIN;
                if (newCam > camCap) newCam = camCap;
            }
            if (newCam - cameraX > CAM_MAX_SPEED) newCam = cameraX + CAM_MAX_SPEED;
            if (newCam > cameraX) cameraX = newCam;   // nunca retrocede
        }

        // 2b. "HURRY UP!": si la camara NO se movio durante 6 segundos, el aviso
        //     en la esquina superior derecha (debajo del HUD). Ver hurry.c.
        hurryUpdate(cameraX, 0, !win);

        // 3. Notificar a cada jugador la cámara y los bordes de movimiento.
        //    - Izquierdo: nadie sale de pantalla por la izquierda (= cameraX).
        //    - Derecho: nadie sale por la DERECHA (= borde visible). Clave en
        //      2P: cuando la cámara queda topeada por el rezagado, el que va
        //      adelante choca contra el borde de pantalla en vez de seguir
        //      caminando fuera de ella. Al final del nivel coincide con el
        //      límite del mundo (CAM_MAX_X + 320 - 104 = 1376 - 104).
        s16 rightBound = cameraX + SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W;
        setPlayerCamera(&p1, cameraX);
        setPlayerLeftBound(&p1, cameraX);
        setPlayerRightBound(&p1, rightBound);
        for (u8 k = 1; k < nPl; k++) {
            setPlayerCamera(pls[k], cameraX);
            setPlayerLeftBound(pls[k], cameraX);
            setPlayerRightBound(pls[k], rightBound);
        }

        // 3b. Intro scriptada: el globo (ya creado y posicionado antes del
        //     bucle) solo cumple su ciclo por tiempo. Posición FIJA → no se
        //     reposiciona; es independiente del jugador y de la cámara.
        if (introPhase == 1) {
            // Globo fijo en pantalla el tiempo definido.
            if (++introTimer >= bubbleSolidF) { introPhase = 2; introTimer = 0; }
        } else if (introPhase == 2) {
            // Parpadeo antes de irse: alterna visibilidad cada
            // BUBBLE_BLINK_TOGGLE frames.
            if (bubble)
                SPR_setVisibility(bubble,
                    ((introTimer / BUBBLE_BLINK_TOGGLE) & 1) ? HIDDEN : VISIBLE);
            if (++introTimer >= bubbleBlinkF) {
                if (bubble) { SPR_releaseSprite(bubble); bubble = NULL; }
                introPhase = 3;   // terminado: no vuelve a entrar
            }
        }

        // 4. Conteo de enemigos activos (para el gating de spawns por puertas).
        //    Los spawns por OLEADAS quedaron DESACTIVADOS (ver #if 0 arriba):
        //    por ahora sólo están el foot soldier de la intro, los de las
        //    puertas y los de los ascensores.
        u16 activeEnemies = 0;
        for (u16 i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].state != ENEMY_STATE_INACTIVE) activeEnemies++;

        // 4b. Puertas como spawn points. Para cada puerta no disparada:
        //     - muestra su sprite (door_lvl_1) mientras está cerca de pantalla
        //       (fuera de eso lo suelta, para no gastar VRAM de sprites);
        //     - se "arma" cuando el jugador pasa cerca (queda armada aunque se
        //       aleje);
        //     - una vez armada, en cuanto hay cupo de activos spawnea un foot
        //       soldier que ROMPE la puerta, remueve el sprite y no vuelve a
        //       disparar.
        for (u16 d = 0; d < LEVEL1_DOOR_COUNT; d++) {
            s16 screenX = doorCenterX[d] - cameraX;   // centro del hueco en pantalla

            bool nearScreen = (screenX > -DOOR_VIS_MARGIN) &&
                              (screenX < SCREEN_PIXEL_WIDTH + DOOR_VIS_MARGIN);

            if (!doorTriggered[d]) {
                if (nearScreen && !doorSpr[d]) {
                    doorSpr[d] = SPR_addSprite(&door_lvl_1,
                                               screenX - DOOR_HALF_W, DOOR_SPRITE_TOP_Y,
                                               TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                    if (doorSpr[d]) SPR_setDepth(doorSpr[d], SPR_MAX_DEPTH - 1);
                    // Sparks: fuego detrás de la puerta (streaming compartido,
                    // ver sparksAddSprite -- ya no gasta VRAM propia).
                    if (sparksFullOn && !sparkSpr[d]) {
                        sparkSpr[d] = sparksAddSprite(&sparks, sparksVramInd,
                                                      screenX - SPARKS_LEFT_DX, SPARKS_SPRITE_TOP_Y);
                        if (sparkSpr[d]) SPR_setDepth(sparkSpr[d], SPR_MAX_DEPTH);
                    }
                } else if (!nearScreen && doorSpr[d]) {
                    SPR_releaseSprite(doorSpr[d]);
                    doorSpr[d] = NULL;
                    if (sparkSpr[d]) { SPR_releaseSprite(sparkSpr[d]); sparkSpr[d] = NULL; }
                }
                if (doorSpr[d])
                    SPR_setPosition(doorSpr[d], screenX - DOOR_HALF_W, DOOR_SPRITE_TOP_Y);
            }

            // Spark sigue vivo después del trigger: mantenerlo fijo en el mundo
            // y liberarlo cuando salga de cámara.
            if (sparkSpr[d]) {
                if (nearScreen) {
                    SPR_setPosition(sparkSpr[d], screenX - SPARKS_LEFT_DX, SPARKS_SPRITE_TOP_Y);
                } else {
                    SPR_releaseSprite(sparkSpr[d]);
                    sparkSpr[d] = NULL;
                }
            }

            // Armar por cercanía del jugador (el más cercano en 2P): centro de
            // la tortuga (frame +52) contra el centro del hueco.
            if (!doorTriggered[d]) {
                s16 pdx = getPlayerWorldX(&p1) + (PLAYER_SPRITE_W / 2) - doorCenterX[d];
                if (pdx < 0) pdx = -pdx;
                for (u8 k = 1; k < nPl; k++) {
                    s16 pdxk = getPlayerWorldX(pls[k]) + (PLAYER_SPRITE_W / 2) - doorCenterX[d];
                    if (pdxk < 0) pdxk = -pdxk;
                    if (pdxk < pdx) pdx = pdxk;
                }
                if (!doorArmed[d] && pdx < DOOR_TRIGGER_DIST) doorArmed[d] = TRUE;

                // Disparar el spawn cuando esté armada y haya cupo (respeta el tope
                // de foot soldiers simultáneos, igual que las oleadas).
                if (doorArmed[d] && activeEnemies < MAX_ACTIVE_ENEMIES) {
                    for (u16 i = 0; i < MAX_ENEMIES; i++) {
                        if (enemies[i].state == ENEMY_STATE_INACTIVE) {
                            initEnemyDoorSpawn(&enemies[i], doorCenterX[d], PAL2);
                            activeEnemies++;
                            doorTriggered[d] = TRUE;
                            if (doorSpr[d]) { SPR_releaseSprite(doorSpr[d]); doorSpr[d] = NULL; }
                            sfxBoom(15);     // (27/11) romper la puerta suena como la explosion de un foot soldier
                            break;
                        }
                    }
                }
            }
        }

        // 4c. Ascensores: dos puertas que se abren JUNTAS cuando ambas quedan
        //     centradas en la cámara; al terminar la animación se remueven y de
        //     cada hueco sale un foot soldier (BREAK_DOOR frames 3-4).
        //     Sparks de ascensor: fuego fijo en el hueco, se crea con la puerta
        //     y persiste después de que se remueve, se libera al salir de cámara.
        if (elevPhase < 5) {
            // Crear/mantener los sprites de ambas puertas mientras estén cerca
            // de pantalla (frame 0 = cerrada, auto-animación congelada).
            if (elevPhase <= 1) {
                for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) {
                    s16 sx = elevCenterX[ev] - cameraX;
                    bool nearScr = (sx > -DOOR_VIS_MARGIN) &&
                                   (sx < SCREEN_PIXEL_WIDTH + DOOR_VIS_MARGIN);
                    if (nearScr && !elevSpr[ev]) {
                        elevSpr[ev] = SPR_addSprite(&ascensor_door,
                                                    sx - ELEV_HALF_W, ELEV_SPRITE_TOP_Y,
                                                    TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                        if (elevSpr[ev]) {
                            SPR_setDepth(elevSpr[ev], SPR_MAX_DEPTH - 1);
                            SPR_setAutoAnimation(elevSpr[ev], FALSE);
                        }
                        // (16/09) Con 4 jugadores tampoco va el spark del
                        // ascensor: son otros 15 tiles de
                        // fondo y unos cuantos sprites de hardware menos.
                        if (sparksFullOn && !elevSparkSpr[ev]) {
                            elevSparkSpr[ev] = sparksAddSprite(&spark_ascensor, elevSparkVramInd,
                                                               sx - ELEV_SPARK_HALF_W, ELEV_SPARK_TOP_Y);
                            if (elevSparkSpr[ev]) SPR_setDepth(elevSparkSpr[ev], SPR_MAX_DEPTH);
                        }
                    } else if (!nearScr && elevSpr[ev] && elevPhase == 0) {
                        SPR_releaseSprite(elevSpr[ev]); elevSpr[ev] = NULL;
                    }
                    if (elevSpr[ev])
                        SPR_setPosition(elevSpr[ev], sx - ELEV_HALF_W, ELEV_SPRITE_TOP_Y);
                }
            }

            if (elevPhase == 0) {
                // Disparo: AMBOS centros dentro de la banda central de pantalla
                // y ambas puertas presentes (visibles).
                s16 sx0 = elevCenterX[0] - cameraX;
                s16 sx1 = elevCenterX[1] - cameraX;
                bool centered = (sx0 >= ELEV_CENTER_MIN && sx0 <= ELEV_CENTER_MAX) &&
                                (sx1 >= ELEV_CENTER_MIN && sx1 <= ELEV_CENTER_MAX);
                if (centered && elevSpr[0] && elevSpr[1]) {
                    for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) {
                        SPR_setAutoAnimation(elevSpr[ev], TRUE);
                        SPR_setAnimationLoop(elevSpr[ev], FALSE);
                        SPR_setAnimAndFrame(elevSpr[ev], 0, 0);   // abrir desde el frame 0
                    }
                    elevTimer = ELEV_DOOR_ANIM_TIME;
                    elevPhase = 1;
                    // (25/11) Sonido de la puerta al abrirse los ascensores; una sola vez, las dos puertas se abren juntas.
                    // (26/11) elevator_door_sfx: el de la capsula con +15 dB (el original era muy bajo).
                    XGM2_playPCMEx(elevator_door_sfx, sizeof(elevator_door_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                    // Bloquear cámara en posición fija (más adelante que el centering)
                    cameraLockX = ZONE4_ELEV_LOCK;
                }
            } else if (elevPhase == 1) {
                // Esperar a que termine la animación de apertura.
                if (elevTimer > 0) elevTimer--;
                else               elevPhase = 2;
            } else if (elevPhase == 2) {
                // Remover ambas puertas y spawnear la OLEADA 1: un foot
                // soldier de cada hueco de ascensor + 2 refuerzos entrando
                // por ambos lados de la cámara (30/08:
                // antes salían solo los 2 de los ascensores).
                for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) {
                    if (elevSpr[ev]) { SPR_releaseSprite(elevSpr[ev]); elevSpr[ev] = NULL; }
                    for (u16 i = 0; i < MAX_ENEMIES; i++) {
                        if (enemies[i].state == ENEMY_STATE_INACTIVE) {
                            initEnemyElevatorSpawn(&enemies[i], elevCenterX[ev], PAL2);
                            activeEnemies++;
                            break;
                        }
                    }
                }
                // (10/10) En el arcade salen SOLO los dos de los ascensores
                // (antes venian ademas el del fusil y el del martillo, que
                // eran del remaster de PC).
                elevPhase = 3;   // oleada 1 activa: esperar a que caigan todos
            } else if (elevPhase == 3) {
                // Oleada 1 despejada -> disparar la OLEADA 2, una emboscada
                // completa por ambos lados (30/08). Solo
                // al limpiar ESTA oleada se desbloquea la cámara (ver
                // combatZone == 7 más abajo).
                // (10/10) Arcade: dos morados mas por la izquierda.
                if (activeEnemies == 0) {
                    elev2Next = 0;
                    elevPhase = 4;   // oleada 2 activa
                }
            } else if (elevPhase == 4) {
                // Oleada 2 despejada -> encuentro de ascensores terminado.
                waveQueueStep(enemies, l11Elev2, WAVE_BASE(l11Elev2), &elev2Next,
                              &activeEnemies, MAX_ACTIVE_ENEMIES, cameraLockX);
                if (elev2Next >= WAVE_N(l11Elev2) && activeEnemies == 0)
                    elevPhase = 5;   // hecho: no vuelve a disparar
            }
        }

        // Sparks de ascensor: mantener fijos en el mundo y liberar al salir de cámara.
        for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) {
            if (elevSparkSpr[ev]) {
                s16 sx = elevCenterX[ev] - cameraX;
                bool nearScr = (sx > -DOOR_VIS_MARGIN) &&
                               (sx < SCREEN_PIXEL_WIDTH + DOOR_VIS_MARGIN);
                if (nearScr) {
                    SPR_setPosition(elevSparkSpr[ev], sx - ELEV_SPARK_HALF_W, ELEV_SPARK_TOP_Y - 8);
                } else {
                    SPR_releaseSprite(elevSparkSpr[ev]);
                    elevSparkSpr[ev] = NULL;
                }
            }
        }

        // 4c2. (10/10) Entradas del arcade SIN frenar la camara.
        if (walkNext < L11_WALKERS && cameraX >= l11Walkers[walkNext].cam &&
            activeEnemies < MAX_ACTIVE_ENEMIES &&
            waveSpawnOne(enemies, &l11Walkers[walkNext].w, cameraX)) {
            walkNext++;
            activeEnemies++;
        }

        // 4d. Zonas de combate: bloqueo de cámara y spawns secuenciales.
        //     combatZone: 0=pre-1, 1=z1 activa, 2=heading z2, 3=z2 activa,
        //     4=heading z3, 5=z3 activa, 6=heading z4, 7=z4 ascensores,
        //     8=z4 delay, 9=z4 robot+naranja.
        {
            // --- Zona 1: cameraX >= 150 -> morados por los dos lados (arcade) ---
            if (combatZone == 0 && cameraX >= ZONE1_CAM_LOCK) {
                combatZone = 1;
                cameraLockX = ZONE1_CAM_LOCK;
                zNext = 0;
            }
            if (combatZone == 1)
                waveQueueStep(enemies, l11Zone1, WAVE_BASE(l11Zone1), &zNext,
                              &activeEnemies, MAX_ACTIVE_ENEMIES, cameraLockX);
            if (combatZone == 1 && zNext >= WAVE_N(l11Zone1) && activeEnemies == 0) {
                cameraLockX = -1;
                combatZone = 2;
            }

            // --- Zona 2: cameraX >= 300 -> el DINAMITERO de la escalera (18/09) +
            //     (10/10) el blanco del CUCHILLO y un morado (arcade) ---
            if (combatZone == 2 && cameraX >= ZONE2_CAM_LOCK) {
                cameraLockX = ZONE2_CAM_LOCK;
                combatZone = 3;
                // El de la escalera va PRIMERO: pide su VRAM antes que los
                // otros tres, que es la misma regla que se uso con los robots
                // del final (el que pide primero se la queda).
                for (u16 i = 0; i < MAX_ENEMIES; i++) {
                    if (enemies[i].state == ENEMY_STATE_INACTIVE) {
                        initEnemyTntSpawn(&enemies[i], TNT_THROWER_X, TNT_THROWER_Y,
                                          +1, PAL2, TNT_LAND_X, TNT_LAND_Y);
                        enemies[i].jumpZ = TNT_THROWER_Z;
                        tntHitMask = 0;
                        activeEnemies++;
                        break;
                    }
                }
                zNext = 0;
            }
            if (combatZone == 3)
                waveQueueStep(enemies, l11Zone2, WAVE_BASE(l11Zone2), &zNext,
                              &activeEnemies, MAX_ACTIVE_ENEMIES, cameraLockX);
            if (combatZone == 3 && zNext >= WAVE_N(l11Zone2) && activeEnemies == 0) {
                cameraLockX = -1;
                combatZone = 4;
            }

            // --- Zona 3: cameraX >= 561 -> morados por la izquierda (arcade) ---
            if (combatZone == 4 && cameraX >= ZONE3_CAM_LOCK) {
                cameraLockX = ZONE3_CAM_LOCK;
                combatZone = 5;
                zNext = 0;
            }
            if (combatZone == 5)
                waveQueueStep(enemies, l11Zone3, WAVE_BASE(l11Zone3), &zNext,
                              &activeEnemies, MAX_ACTIVE_ENEMIES, cameraLockX);
            if (combatZone == 5 && zNext >= WAVE_N(l11Zone3) && activeEnemies == 0) {
                cameraLockX = -1;
                combatZone = 6;
            }

            // --- (10/10) Zona 3b: cameraX >= 731 (3ra puerta) -> morados por
            //     la izquierda y naranjas por la derecha, de a 3 (arcade). ---
            if (combatZone == 6 && z3bState == 0 && cameraX >= ZONE3B_CAM_LOCK) {
                cameraLockX = ZONE3B_CAM_LOCK;
                z3bState = 1;
                zNext = 0;
            }
            if (z3bState == 1) {
                bool done = waveQueueStep(enemies, l11Zone3b, WAVE_BASE(l11Zone3b), &zNext,
                                          &activeEnemies, 3, cameraLockX);
                if (done && activeEnemies == 0) {
                    cameraLockX = -1;
                    z3bState = 2;
                }
            }

            // --- Zona 4 (ascensores): esperar centering → clear → desbloquear ---
            if (combatZone == 6 && elevPhase >= 1) {
                // Ascensores dispararon por centering y bloquearon cámara
                combatZone = 7;
            }
            if (combatZone == 7 && elevPhase >= 5) {
                // Las DOS oleadas del ascensor quedaron limpias → desbloquear
                // cámara, permitir avanzar (antes bastaba elevPhase>=2, o sea
                // la primera tanda de 2 enemigos; ahora hace falta llegar a
                // elevPhase==5, que el propio elevPhase==3/4 solo alcanza
                // cuando activeEnemies volvió a 0 dos veces seguidas).
                cameraLockX = -1;
                combatZone = 8;
            }

            // --- Zona 5 (robot): cameraX alcanza CAM_MAX_X → lock + spawn ---
            if (combatZone == 8 && cameraX >= CAM_MAX_X) {
                cameraLockX = ZONE5_ROBOT_LOCK;
                combatZone = 9;
                // (16/09) Primero los ROBOTS y despues el naranja de escolta:
                // el que pide VRAM de sprites primero se la queda.
                // Robot(es): todos en el mismo eje X, cada uno en su lane.
                //   1 jugador  -> 1 robot   · 2 jugadores -> 2
                // OJO VRAM: cada robot son 73 tiles de sprite en su frame
                // pico. Si el presupuesto (SPR_initEx) se agota, SPR_addSprite
                // devuelve NULL y un robot sin sprite NO ACTUA (robotUpdate
                // sale en la primera linea) -> el nivel quedaria imposible de
                // terminar. Por eso robotSpawn ahora marca ROBOT_GONE al que
                // no consiguio sprite (ver robot.c), y la victoria no lo
                // espera.
                {
                    static const s16 robotLane2[LEVEL1_MAX_ROBOTS] = {
                        ROBOT_SPAWN_Y, ROBOT_SPAWN_Y2
                    };
                    const s16* lane = robotLane2;
                    for (u8 r = 0; r < nRobots; r++) {
                        if (robots[r].state != ROBOT_INACTIVE) continue;
                        robotSpawn(&robots[r], ROBOT_SPAWN_CENTER, lane[r]);
                    }
                }

                // Naranja de escolta: entra desde la izquierda con el kick de
                // entrada (initEnemyKickSpawn lo deja en SPAWNING mientras
                // avanza desde fuera de pantalla; antes se creaba ya en CHASE
                // y el clamp de enemyMinX lo teletransportaba al borde -- bug
                // del 29/08).
                // (16/09) Con 4 jugadores NO sale: son 56 tiles de sprite y
                // los necesitan los cuatro robots (4x73). El presupuesto del
                // nivel en 4P es 820 y el pico ya es 4 tortugas (256) + 4
                // marcos de HUD (144) + 4 robots (292) = 692.
                if (nPl <= 2) {
                    for (u16 i = 0; i < MAX_ENEMIES; i++) {
                        if (enemies[i].state == ENEMY_STATE_INACTIVE) {
                            initEnemyWalkInSpawn(&enemies[i],   // (29/09) entra caminando
                                                 cameraLockX - ENEMY_SPRITE_W_ORANGE, 160,
                                                 1, PAL2, ENEMY_TYPE_FOOT_SOLDIER_ORANGE);
                            activeEnemies++;
                            break;
                        }
                    }
                }
            }
            // Zona 9: esperar robot muerto + sin enemigos → victoria (check en sección 6e)
        }

        // 5. Actualizar enemigos con IA.
        // 5. Actualizar enemigos con IA. updateEnemy recibe los Player* (los
        //    usa el agarre por la espalda del morado); la separación va primero.
        enemySetScreenWalls(cameraX >= CAM_MAX_X || (cameraLockX >= 0 && cameraX >= cameraLockX));   // (12/11)
        separateEnemies(enemies, MAX_ENEMIES);

        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].state == ENEMY_STATE_INACTIVE) continue;
            setEnemyCamera(&enemies[i], cameraX);
            updateEnemyN(&enemies[i], pls, nPl);
        }

        // 5c. Robot del látigo (mini-jefe): spawneado por zona 4 (combatZone == 9).
        //     Solo update: la máquina de estados corre por su cuenta.
        for (u8 r = 0; r < nRobots; r++)
            robotUpdateN(&robots[r], cameraX, pls, nPl, fps);

        // 5d. Shurikens: actualizar posición, auto-destrucción off-screen.
        shurikenUpdate(cameraX);

        // 5e. Dinamita de la escalera (18/09): vuelo + explosión. Devuelve TRUE
        //     el frame del impacto, que es cuando va el SFX. La explosión se
        //     libera sola al terminar su animación.
        if (tntUpdate(cameraX)) {
            sfxBoom(15);
            tntHitMask = 0;
        }
        // Daño de la explosión: sólo a las tortugas (los foot soldiers no se
        // dañan entre ellos, igual que las bolas de hierro). Un golpe por
        // jugador y por explosión.
        if (tntBlastActive()) {
            for (u8 k = 0; k < nPl; k++) {
                if (tntHitMask & (1 << k)) continue;
                if (!playerCanBeHit(pls[k])) continue;
                s16 pcx = getPlayerHurtCX(pls[k]);   // (02/10) centro de la hurtbox
                if (!tntBlastHits(pcx, getPlayerY(pls[k]), PLAYER_BODY_HALF_W)) continue;
                tntHitMask |= (u8)(1 << k);
                playerHitBars(pls[k], tntBlastX(), TNT_BLAST_DMG);
            }
        }

        // 6. Colisiones: ataque del jugador → enemigos.
        //    playerAttackHits mide desde el CENTRO de la tortuga, con alcance
        //    frontal real (64px, más que el rango de ataque del foot soldier)
        //    y tolerancia simétrica en profundidad. Incluye la patada en
        //    salto, que antes no golpeaba.
        //    El ESPECIAL (botón A o B+C) mata al foot soldier de un golpe:
        //    aplica ENEMY_HP de daño en vez de 1.
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;

            s16 ex = getEnemyCenterX(&enemies[i]);
            s16 ey = getEnemyCenterY(&enemies[i]);

            // Golpe contra la HURTBOX del cuerpo del soldier (no contra el
            // borde transparente del frame): playerAttackHitsBox solapa la
            // caja del ataque con el cuerpo real segun el tipo.
            bool    knock = FALSE;   // (13/11) patada voladora: derriba
            s16     dmg      = 0;
            Player* attacker = NULL;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerAttackHitsEnemy(pls[k], &enemies[i])) continue;   // (02/10) hurtbox por tipo
                dmg = enemyPlayerDamage(&enemies[i], pls[k], &knock); attacker = pls[k];
                break;
            }

            if (dmg > 0) {
                // (16/10) damageEnemy toca hit_foot en CUALQUIER golpe (antes
                // aca sonaba hit_turtles solo con la patada con salto).
                damageEnemy(&enemies[i], dmg);
                if (knock && enemies[i].state == ENEMY_STATE_HURT) enemyKnockdown(&enemies[i], attacker);   // (13/11)
                // El enemigo pasó enemyCanBeHit (estaba vivo). Si este golpe lo
                // dejó en DEAD, es una baja: +1 punto al jugador que lo remató.
                if (attacker && enemies[i].state == ENEMY_STATE_DEAD) {
                    // (08/11) sin sfxBoom: la explosion suena al caer (enemyDeathPush)
                    addPlayerScore(attacker, 1);
                    // (27/09) El golpe que lo mata lo lanza (ver ENEMY_DEATH_PUSH).
                    enemyDeathPush(&enemies[i], (s16)(attacker->x + PLAYER_SPRITE_W / 2),
                                   getPlayerDir(attacker), isPlayerSpecialAttack(attacker));
                }
            }
        }

        // 6-robot. Ataque del jugador → robot del látigo. Cualquier golpe le
        //          saca uno (ROBOT_HP golpes). Los ataques del robot al jugador
        //          (láser/agarre) se resuelven dentro de robotUpdate. El golpe
        //          además lo hace retroceder lejos del atacante: se le pasa su
        //          X para calcular el sentido (ver robotDamage en robot.c).
        // (16/09) Un solo bucle para los N robots (antes habia dos bloques
        // copiados, uno por robot; con cuatro no escalaba).
        for (u8 r = 0; r < nRobots; r++) {
            if (!robotCanBeHit(&robots[r])) continue;
            s16 rx = robotGetCenterX(&robots[r]);
            s16 ry = robotGetCenterY(&robots[r]);
            s16     rdmg = 0;
            Player* ratt = NULL;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerAttackHits(pls[k], rx, ry)) continue;
                rdmg = robotDamageFor(pls[k]);
                ratt = pls[k];
                break;
            }
            if (rdmg > 0 && ratt) {
                // (16/10) robotDamage toca mouser_hit en cualquier golpe.
                robotDamage(&robots[r], rdmg, getPlayerWorldX(ratt) + PLAYER_SPRITE_W / 2);
                if (robots[r].state == ROBOT_DEAD)
                    addPlayerScore(ratt, 5);   // baja del mini-jefe
            }
        }

        // 6b. Colisiones: ataques de los foot soldiers → jugadores.
        //     enemyTryHitPlayer marca el swing como usado (un golpe por
        //     ataque) y damagePlayer se encarga de la anim de hit correcta
        //     (frente/espalda), el knockback y los i-frames. Se chequea
        //     playerCanBeHit ANTES para no gastar el golpe contra un
        //     jugador invulnerable o en el aire.
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state != ENEMY_STATE_ATTACK) continue;

            // El swing es UNO: pega al primer jugador alcanzado y se consume.
            for (u8 k = 0; k < nPl; k++) {
                if (!enemyCanHitPlayer(e, pls[k])) continue;   // (15/10)
                if (!enemyTryHitPlayerBox(e, getPlayerHurtX(pls[k]), getPlayerY(pls[k]),
                                          PLAYER_BODY_HALF_W)) continue;
                enemyHitPlayerSfx(e);   // (15/12) hit_turtles, o la cuchillada del arcade
                enemyDamagePlayer(e, pls[k]);
                break;
            }
        }

        // 6b-bis. Shurikens → ataque del jugador: la hitbox del golpe ROMPE los
        //     shurikens que cruza (desaparecen sin dañar). Va ANTES de la
        //     colisión proyectil→jugador: un shuriken roto este frame no pega.
        {
            for (u8 k = 0; k < nPl; k++) {
                if (shurikenBreakByPlayerAttack(pls[k]))   // (08/12) romper en el aire: el golpe de los robots del latigo
                    XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            }
        }

        // 6b-bis. Shurikens → jugadores: colisión proyectil.
        {
            s16 hitX = 0;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerCanBeHit(pls[k])) continue;
                if (!shurikenCheckHitPlayer(getPlayerWorldX(pls[k]), getPlayerY(pls[k]), &hitX)) continue;
                shurikenHitPlayerSfx();   // (15/12) hit_turtles, o la cuchillada del arcade si es el cuchillo
                if (shurikenLastHitLight()) damagePlayerLight(pls[k], hitX);   // (01/11) shuriken y cuchillo: reaccion liviana
                else                        damagePlayer(pls[k], hitX);
            }
        }

        // 6b-bis. Bolas de hierro (x2): spawn periódico, física de rebote y
        //     colisiones (resta 1 barra al jugador; (07/11) aplasta a los
        //     foot soldiers que no recien entran). Va ANTES del
        //     refresco del HUD para que el daño se vea el mismo frame, y
        //     antes del game over para que un golpe fatal cuente.
        ironBallGraceTick(enemies);
        ironBallUpdate(&ironBall, cameraX, pls, nPl, enemies);
        ironBallUpdate(&ironBall2, cameraX, pls, nPl, enemies);

        // 6c. HUD: refrescar barra de vida, vidas y puntaje (solo redibuja lo
        //     que cambió respecto del frame anterior).
        // --- Entrada del P2 en plena partida (17/09) -----------------------
        // Con un solo jugador, su marco muestra "PUSH START" y el joystick
        // 2 puede sumarse eligiendo una tortuga distinta a la del P1. El nivel
        // NO se pausa: sigue corriendo mientras elige (ver p2JoinPoll).
        if (nPl == 1) {
            u8 ch2 = p2JoinPoll(hudPlayerCol(1));
            if (ch2 != 0xFF) {
                personaje2Seleccionado = ch2;
                cantidadJugadores      = 2;
                initPlayer(&p2, ch2, playerJoy(1), PAL1,
                           (s16)(getPlayerWorldX(&p1) - 48), getPlayerY(&p1));
                setPlayerRightBound(&p2, SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
                hudPlayerInit(&huds[1], &p2, hudPlayerCol(1),
                              (u16)(hudVramFree + HUD_VRAM_PER_PLAYER));
                nPl          = 2;
                dosJugadores = TRUE;
                resetEnemyAI(2);
            }
        }

        for (u8 k = 0; k < nPl; k++) hudPlayerUpdate(&huds[k]);

        // 6d. Continues: si un jugador cayó sin vidas, su marco muestra
        //     "CONTINUE?" con cuenta regresiva (START = seguir con tortuga
        //     nueva). Queda fuera solo cuando la cuenta llega a 0; en 2P el
        //     compañero vivo sigue jugando mientras tanto. El nivel termina
        //     cuando TODOS los jugadores quedaron fuera.
        if (continueStepAll(conts, pls, huds, nPl, fps)) break;

        // 6e. Victoria: robot(es) destruido(s) y sin enemigos en pantalla ->
        //     arranca la secuencia de salida (ver después del bucle). En 2
        //     jugadores hay que esperar a que AMBOS robots estén GONE.
        // (16/09) Con N robots: basta con que ninguno siga en juego. Los que
        // nunca se spawnearon quedan ROBOT_INACTIVE y los que se quedaron sin
        // VRAM de sprite, ROBOT_GONE (ver robotSpawn) -- ninguno traba la
        // victoria. Pero exigimos que AL MENOS UNO haya llegado a GONE, para
        // no dar por ganado el nivel antes de que aparezca el mini-jefe.
        bool robotsDone = (combatZone >= 9);
        bool algunoGone = FALSE;
        for (u8 r = 0; r < nRobots && robotsDone; r++) {
            if (robots[r].state == ROBOT_GONE) algunoGone = TRUE;
            else if (robots[r].state != ROBOT_INACTIVE) robotsDone = FALSE;
        }
        if (robotsDone && algunoGone && activeEnemies == 0) {
            XGM2_playPCMEx(scream_april, sizeof(scream_april), SOUND_PCM_CH2, 15, TRUE, FALSE);
            win = TRUE;
            break;
        }

        // 7. Revelar columnas nuevas del fondo y aplicar el scroll
        bgUpdate(cameraX);

        // 8. Animar el fuego del primer plano + su scroll de parallax (deriva
        //    con la cámara a FIRE_SCROLL_NUM/DEN de la velocidad del fondo)
        fireUpdate(cameraX);

        // 8b. Sparks: streaming de tiles constante durante el nivel (puertas +
        //     ascensores + sparks_2), ya NO toca CRAM -- ver sparksStreamUpdate.
        // (10/12) Solo los bloques que algun sprite muestra (ver sparksSetUsers).
        {
            bool dU = FALSE, eU = FALSE;
            for (u16 d = 0; d < LEVEL1_DOOR_COUNT; d++) if (sparkSpr[d]) dU = TRUE;
            for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) if (elevSparkSpr[ev]) eU = TRUE;
            sparksSetUsers(dU, eU);
        }
        sparksStreamUpdate();

        // 8c. Fuego del piso: se crea cerca de camara, fijo en el mundo.
        for (u16 ff = 0; ff < FLOOR_FIRE_COUNT && sparksFullOn; ff++) {
            s16 fsx = floorFireX[ff] - cameraX;
            bool near = (fsx > -FLOOR_FIRE_MARGIN) &&
                        (fsx < SCREEN_PIXEL_WIDTH + FLOOR_FIRE_MARGIN);
            if (near && !floorFireSpr[ff]) {
                floorFireSpr[ff] = SPR_addSprite(&floor_fire, 0, 0,
                                                 TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
                if (floorFireSpr[ff]) SPR_setDepth(floorFireSpr[ff], -floorFireY[ff]);
            } else if (!near && floorFireSpr[ff]) {
                SPR_releaseSprite(floorFireSpr[ff]);
                floorFireSpr[ff] = NULL;
            }
            if (floorFireSpr[ff])
                SPR_setPosition(floorFireSpr[ff], fsx - FLOOR_FIRE_HALF_W,
                                floorFireY[ff] - FLOOR_FIRE_H);
        }

        playerBadgeUpdate(pls, nPl, cameraX, 0);   // (12/11)
        cpuMeterTick(BG_A);   // (25/11) medidor de CPU de la build de testers
        SPR_update();
        SYS_doVBlankProcess();
    }

    // Las bolas no deben seguir vivas en la cutscene de victoria (evita que
    // queden congeladas en pantalla o golpeen durante el paseo scripteado del outro).
    ironBallEnd(&ironBall);
    ironBallEnd(&ironBall2);

    // Liberar shurikens activos (evita que queden volando en la cutscene).
    shurikenReleaseAll();
    tntReleaseAll();   // dinamita de la escalera (18/09)

    // Liberar sparks que pudieran quedar visibles. (09/12) En la victoria NO: el fuego de la puerta del ascensor y el del
    // piso siguen ardiendo durante la salida (antes desaparecian de golpe al matar al robot); se sueltan al final.
    #define LEVEL1_RELEASE_SPARKS() do { \
        for (u16 d = 0; d < LEVEL1_DOOR_COUNT; d++) \
            if (sparkSpr[d]) { SPR_releaseSprite(sparkSpr[d]); sparkSpr[d] = NULL; } \
        for (u16 ev = 0; ev < LEVEL1_ELEV_COUNT; ev++) \
            if (elevSparkSpr[ev]) { SPR_releaseSprite(elevSparkSpr[ev]); elevSparkSpr[ev] = NULL; } \
        for (u16 ff = 0; ff < FLOOR_FIRE_COUNT; ff++) \
            if (floorFireSpr[ff]) { SPR_releaseSprite(floorFireSpr[ff]); floorFireSpr[ff] = NULL; } \
    } while (0)
    if (!win) LEVEL1_RELEASE_SPARKS();
    hurryRelease();

    // Restaurar atributos de texto por defecto para el resto de las escenas
    // (el HUD los dejó en prioridad alta / PAL3).
    VDP_setTextPriority(0);
    VDP_setTextPalette(PAL0);

    // ---------------------------------------------------------------------
    // SECUENCIA DE SALIDA (victoria): la tortuga queda quieta un momento y
    // luego camina SOLA (sin control) hacia la puerta del muro del final.
    // El fondo y el fuego siguen animando; al llegar, fundido a negro y a la
    // cutscene final.
    // ---------------------------------------------------------------------
    if (win) {
        // Victoria: guardar vidas/puntaje para que persistan al nivel 2.
        playerPersistSave(&p1);
        for (u8 k = 1; k < nPl; k++) playerPersistSave(pls[k]);

        for (u8 k = 0; k < nPl; k++) setPlayerCamera(pls[k], cameraX);

        // 1) Quieto OUTRO_STAND_SECS segundos
        u16 standT = fps * OUTRO_STAND_SECS;
        while (standT-- > 0) {
            for (u8 k = 0; k < nPl; k++) {
                if (playerAirborne(pls[k])) playerUpdateNoInput(pls[k]);   // (09/12) en el aire al ganar: termina de caer antes de caminar
                else                        playerCutsceneStand(pls[k]);
            }
            bgUpdate(cameraX);
            fireUpdate(cameraX);
            sparksStreamUpdate();   // el fuego de las puertas / ascensor / piso sigue animado
            SPR_update();
            SYS_doVBlankProcess();
        }

        // 2) Caminan hacia la puerta del cuarto de April y ENTRAN de a una: al llegar al hueco la tortuga se oculta
        // (desaparece por la puerta). Mientras esperan su turno quedan quietas. Todas apuntan al mismo punto; el
        // arranque escalonado (OUTRO_IN_DELAY) evita que se encimen. (15/09) El escalonado en X de antes se saco: con la
        // camara clavada en ZONE5_ROBOT_LOCK (1056) las de atras quedaban fuera de pantalla.
        u8  inMask = 0;                                  // bit k = la tortuga k ya entro
        u16 inT = 0;
        bool allIn = FALSE;
        while (!allIn) {
            allIn = TRUE;
            for (u8 k = 0; k < nPl; k++) {
                if (inMask & (1 << k)) continue;
                allIn = FALSE;
                if (inT < (u16)k * OUTRO_IN_DELAY) { playerCutsceneStand(pls[k]); continue; }
                if (playerCutsceneWalkInto(pls[k], OUTRO_DOOR_X, OUTRO_DOOR_Y)) {
                    playerCutsceneHide(pls[k]);
                    inMask |= (u8)(1 << k);
                }
            }
            inT++;
            bgUpdate(cameraX);
            fireUpdate(cameraX);
            sparksStreamUpdate();
            SPR_update();
            SYS_doVBlankProcess();
        }
        for (u16 t = 0; t < OUTRO_IN_HOLD; t++) {         // un momento con el pasillo vacio
            bgUpdate(cameraX);
            fireUpdate(cameraX);
            sparksStreamUpdate();
            SPR_update();
            SYS_doVBlankProcess();
        }

        // 3) Fundido y al nivel 2 (pasillo en llamas, 2da parte)
        PAL_fadeOutAll(30, FALSE);
        while (PAL_isDoingFade()) {
            sparksStreamUpdate();
            SPR_update();
            SYS_doVBlankProcess();
        }
        LEVEL1_RELEASE_SPARKS();

        clearScene();
        return SCENE_1_2;
    }

    clearScene();
    return (jump != PAUSE_NO_JUMP) ? jump : SCENE_GAME_OVER;
}

// ===========================================================================
// Nivel 2 — pasillo en llamas, 2da parte (sala cerrada)
// ===========================================================================
// bg_test (440x192) es MÁS angosto que el nivel 1 pero sigue sin entrar en
// pantalla (440 > 320). La diferencia: sus 55 columnas sí caben en el plano
// circular de 64 tiles, así que se dibuja COMPLETO una sola vez y solo se
// scrollea (sin streaming de columnas). La cámara es BIDIRECCIONAL (la sala
// se recorre de ida y vuelta) y topeada en 0..LEVEL2_CAM_MAX_X.
//
// El humo (smoke_lvl1, tira vertical de 8 frames de 64x64) se anima por
// STREAMING igual que el fuego, pero en una banda de 64px justo debajo del
// HUD (filas 4-11) y con PRIORIDAD BAJA: queda DETRÁS de los sprites.
// Comparte la paleta de las tortugas (PAL1).
// ---------------------------------------------------------------------------
#define LEVEL2_PIXEL_WIDTH   440
#define LEVEL2_CAM_MAX_X     (LEVEL2_PIXEL_WIDTH - SCREEN_PIXEL_WIDTH)  // 120
// (22/09, rama bg-nivel1-2-paleta-unica) El fondo nuevo mide 224 = la
// pantalla entera: se dibuja desde la fila 0 y ya no queda la franja negra de
// arriba (antes el fondo era de 192 y arrancaba en la fila 4). Las 4 filas de
// la base (24-27) las sigue tapando el fuego. El offset se calcula del alto
// REAL del tilemap (ver bgInit2), asi que un fondo de 192 volveria solo a 4.
#define LEVEL2_BG_OFFSET_Y   (SCROLL_TILE_ROWS - bg_test.tilemap->h)

// --- Pared diagonal del sofa (esquina inferior-izq de la sala) ---
// El arte de bg_test.png tiene el sofa "cortado" contra el borde izquierdo,
// con el piso libre recortado en diagonal delante de el. No habia ningun
// chequeo de colision para esto (a diferencia del muro del fondo/puerta a
// la derecha, que ya viene resuelto por otro lado) y el player lo podia
// atravesar caminando. Mismo patron que levelEndWallX (res/player.c):
// interpolacion lineal de un limite en X segun la Y (profundidad) del
// jugador, medido a ojo sobre el overlay del 30/08.
// Si al jugarlo queda muy ajustado o muy suelto, tocar estas 2 constantes.
#define SOFA_WALL_X_TOP      75   // limite en X cuando Y=BOUND_LANE_TOP (fondo)
#define SOFA_WALL_X_BOTTOM   17   // limite en X cuando Y=BOUND_LANE_BOTTOM (frente)

static s16 sofaWallX(s16 y) {
    s32 laneRange = BOUND_LANE_BOTTOM - BOUND_LANE_TOP;
    s32 wallRange = SOFA_WALL_X_BOTTOM - SOFA_WALL_X_TOP;
    return SOFA_WALL_X_TOP + lerpDiv16(wallRange, (s32)(y - BOUND_LANE_TOP), (s16)laneRange);   // (10/12) misma cuenta, ver fast_lerp.h
}

// (22/09, rama bg-nivel1-2-paleta-unica) Humo NUEVO del artista: 3 frames de
// 128x64 (16x8 tiles) en la MISMA paleta que el fondo (PAL0), purpura con el
// borde de fuego. Cargado entero serian 128 tiles por frame contra los 64 del
// humo viejo, y la VRAM de usuario de este nivel no tiene ese lugar. Pero cada
// frame deduplicado son ~42 tiles (la mitad es purpura liso o vacio), asi que
// se streamea igual que antes, un frame a la vez, pero con sus tiles UNICOS
// (SMOKE2_TILES) y un MAPA propio (smoke2Map) que se vuelve a escribir en el
// plano en cada paso. Los genera tools/gen_nivel1_2_artista.py.
#include "smoke_lvl1_2.h"
#define SMOKE_CELL_TILES_W   SMOKE2_CELL_W   // 16
#define SMOKE_CELL_TILES_H   SMOKE2_CELL_H   // 8
#define SMOKE_CELL_TILES     64   // lugar reservado en VRAM (no cambia el layout;
                                  // el frame nuevo mas grande usa SMOKE2_TILES = 42)
#define SMOKE_FRAMES         SMOKE2_FRAMES   // 3
#define SMOKE_FRAME_INTERVAL 8    // Frames de juego entre cada frame de humo
// (22/09) El fondo lleva pintada una franja de violeta liso detras del HUD
// (filas 0-3), y en el plano de adelante (BG_A) va SOLO la parte animada del
// humo, justo debajo: las SMOKE2_SOLID_ROWS filas lisas de arriba de la celda
// se CORTARON (con ellas el humo bajaba hasta y=95 y tapaba
// demasiado fondo). El HUD (texto en BG_A, filas 0-3) no se toca. La union no
// se nota aunque BG_A tenga parallax y BG_B no: cae adentro del violeta liso.
#define SMOKE_Y_TILE         4    // justo debajo del HUD (filas 0-3)

// La cápsula del taladro (sprite de la fase 2) debe quedar DETRÁS del humo del
// techo. Como la prioridad del plano es global por TILE, solo las columnas del
// plano que cubren la cápsula se pintan con PRIORIDAD ALTA (TRUE): ahí el humo
// se dibuja delante de la cápsula (sprite, prioridad 0). El resto del humo
// sigue con prioridad baja (detrás de los sprites). Con la cámara bloqueada en
// 120 toda la pelea (fase 2), la cápsula anclada a pantalla (172..268, ±8 de
// temblor) cubre las columnas del plano (screen + 120) / 8 = 35..49.
// (22/09) Corregido: el humo de BG_A scrollea con PARALLAX (SMOKE_SCROLL_NUM/
// DEN = 1/2 de la camara), asi que con la camara en 120 su scroll es 60, no
// 120. La cuenta vieja ((pantalla + 120) / 8 = 35..49) daba columnas corridas
// y cubria la pantalla 220..340 en vez de la capsula (160..272 con el
// temblor). Con 60: (160 + 60) / 8 = 27 .. (280 + 60) / 8 = 42.
#define SMOKE_FRONT_COL_MIN   27
#define SMOKE_FRONT_COL_MAX   42


static u16 smokeVramInd;   // Primer tile de VRAM de la celda del humo
static u16 smokeFrame;     // Frame de animación actual (0..7)
static u16 smokeTimer;     // Contador hasta el próximo paso
static s16 smokeScrollTbl[SMOKE_CELL_TILES_H];  // H-scroll de las 8 filas del humo
// Mapa de la banda del humo (64 columnas x 8 filas) ya con atributos, listo
// para mandarlo al plano por DMA. Se rearma en cada paso de animacion. Tiene
// que ser static: con DMA_QUEUE la transferencia sale en el vblank siguiente.
static u16 smokeMapBuf[SMOKE_CELL_TILES_H * BG_PLANE_W];

// Arma smokeMapBuf para el frame 'f': la celda de 16x8 repetida a lo ancho del
// plano. Prioridad alta en las columnas de la capsula (ver SMOKE_FRONT_COL_*).
static void smokeBuildMap(u16 f) {
    for (u16 r = 0; r < SMOKE_CELL_TILES_H; r++) {
        for (u16 col = 0; col < BG_PLANE_W; col++) {
            u8  t = smoke2Map[f][r][col % SMOKE_CELL_TILES_W];
            u16 v = 0;                                   // vacio: tile 0 (transparente)
            if (t != 0xFF) {
                bool front = (col >= SMOKE_FRONT_COL_MIN && col <= SMOKE_FRONT_COL_MAX);
                v = TILE_ATTR_FULL(PAL0, front, FALSE, FALSE, smokeVramInd + t);
            }
            smokeMapBuf[r * BG_PLANE_W + col] = v;
        }
    }
}

// Fondo del nivel 2: paleta, tileset a VRAM y TODAS las columnas al plano.
// A diferencia de bgInit (streaming), acá no hay columnas por revelar: el mapa
// (55x24) entra en el plano circular de 64. Los índices del tilemap NO son
// secuenciales, así que se copia tile por tile. La imagen (24 filas) se dibuja
// PEGADA AL BORDE INFERIOR: las filas del mapa van a destRow = r + LEVEL2_BG_OFFSET_Y.
static void bgInit2(void) {
    VDP_setPlaneSize(BG_PLANE_W, 32, TRUE);   // plano circular 64x32

    // La paleta PAL0 la carga levelFadeIn al final del setup.
    VDP_loadTileSet(bg_test.tileset, TILE_USER_INDEX, DMA);

    u16 attrBase = TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX);
    u16 w = bg_test.tilemap->w;
    u16 h = bg_test.tilemap->h;
    const u16* map = bg_test.tilemap->tilemap;
    for (u16 c = 0; c < w; c++)
        for (u16 r = 0; r < h; r++)
            VDP_setTileMapXY(BG_B, attrBase + map[r * w + c], c, r + LEVEL2_BG_OFFSET_Y);
}

// Scroll del fondo del nivel 2: solo alimenta la tabla H-scroll de BG_B (el
// mapa ya está completo en el plano, no hay columnas nuevas que revelar).
static void bgUpdate2(s16 cameraX) {
    s16 sh = stageShakeStep();                  // (14/11) vibracion (llave contra la pantalla)
    for (u16 i = 0; i < SCROLL_TILE_ROWS; i++) bgScrollTbl[i] = (s16)(-cameraX + sh);
    VDP_setHorizontalScrollTile(BG_B, 0, bgScrollTbl, SCROLL_TILE_ROWS, DMA_QUEUE);
}

// Carga el frame 0 del humo y dibuja la celda repetida a lo ancho del plano,
// en la banda superior (debajo del HUD). 'vramInd' es el primer tile libre
// (después del fondo). NO carga paleta: el humo comparte PAL1 (tortugas), ya
// cargada por initPlayer -> llamar DESPUÉS de initPlayer.
static void smokeInit(u16 vramInd) {
    smokeVramInd = vramInd;
    smokeFrame   = 0;
    smokeTimer   = 0;

    // Frame 0 a VRAM (sus tiles unicos) y su mapa al plano, filas 4-11.
    // PRIORIDAD BAJA salvo en las columnas de la capsula (smokeBuildMap).
    VDP_loadTileData(smoke_tiles.tiles, vramInd, SMOKE2_TILES, DMA);
    smokeBuildMap(0);
    VDP_setTileMapDataRect(BG_A, smokeMapBuf, 0, SMOKE_Y_TILE,
                           BG_PLANE_W, SMOKE_CELL_TILES_H, BG_PLANE_W, DMA);
    // El scroll de la banda arranca en 0: fireInit ya puso TODA la tabla de
    // BG_A en 0, así que no hay que escribirla acá.
}

// Avanza la animación del humo + su scroll de parallax (misma técnica que el
// fuego). Recibe la cámara y se llama una vez por frame en el bucle del nivel.
static void smokeUpdate(s16 cameraX) {
    if (++smokeTimer >= SMOKE_FRAME_INTERVAL) {
        smokeTimer = 0;
        // 3 frames: ya no es potencia de 2, no sirve la mascara.
        if (++smokeFrame >= SMOKE_FRAMES) smokeFrame = 0;
        // Pisar los MISMOS tiles de VRAM con los del frame siguiente (el frame
        // N arranca en tiles + N*SMOKE2_TILES*8 longwords) Y reescribir el
        // mapa de la banda: cada frame tiene su propio orden de tiles. Los dos
        // van por DMA_QUEUE, o sea que salen en el MISMO vblank y nunca se ve
        // un mapa viejo con tiles nuevos.
        VDP_loadTileData(smoke_tiles.tiles + (smokeFrame * SMOKE2_TILES * 8),
                         smokeVramInd, SMOKE2_TILES, DMA_QUEUE);
        smokeBuildMap(smokeFrame);
        VDP_setTileMapDataRect(BG_A, smokeMapBuf, 0, SMOKE_Y_TILE,
                               BG_PLANE_W, SMOKE_CELL_TILES_H, BG_PLANE_W, DMA_QUEUE);
    }

    // Scroll de parallax de la banda: mismas constantes que el fuego.
    s16 sscroll = (s16)(-(((s32)cameraX * SMOKE_SCROLL_NUM) / SMOKE_SCROLL_DEN));
    for (u16 i = 0; i < SMOKE_CELL_TILES_H; i++) smokeScrollTbl[i] = sscroll;
    VDP_setHorizontalScrollTile(BG_A, SMOKE_Y_TILE, smokeScrollTbl,
                                SMOKE_CELL_TILES_H, DMA_QUEUE);
}

// ---------------------------------------------------------------------------
// Cápsula del taladro del jefe Rocksteady (fase 2, como SPRITE)
// ---------------------------------------------------------------------------
// La cápsula (taladro_capsula, 96x104) es un SPRITE: índice [0] = 7 frames de
// emergencia con la puerta cerrada (sale del piso mientras tiembla la pantalla)
// e índice [1] = puerta abierta, congelado por el resto de la pelea (Rocksteady
// sale por esa puerta). Se agrega ANCLADA A PANTALLA en (172,51) (= centro
// 220,103, la posición del taladro subida 4 tiles): la cámara queda bloqueada en
// LEVEL2_CAM_MAX_X (120) toda la pelea, así que el centro de mundo es 220+120 =
// 340 = ROCKSTEADY_TALADRO_X. Su base (y 155..159) queda justo encima de la
// banda de fuego (BG_A, prioridad alta, y 160+), así la cápsula parece "salir
// del piso".
// PRIORIDAD BAJA (FALSE) + SPR_MAX_DEPTH → detrás de jugadores/jefe (que usan
// -y). time = 0 en res/level2.res: la animación se controla MANUAL con
// SPR_setAnimAndFrame sincronizada con el temblor, y el frame final queda fijo.
#define CAPSULA_TILE_W        12    // 96px
#define CAPSULA_TILE_H        15    // 120px (22/09: el humo subio, ver abajo)
// (22/09, rama bg-nivel1-2-paleta-unica) Arte nuevo del artista: la capsula
// ya NO la ubica el codigo sino el dibujo. tools/gen_nivel1_2_artista.py
// encuentra cada frame adentro del fondo y los deja en celdas de 96x120
// ancladas en el mundo en (288,40) -> en pantalla, con la camara en 120,
// (168,40). Antes era (172,51) a ojo. Arranca en y=40 porque ahi el humo
// (que ahora baja solo hasta ~y=45 opaco) todavia tapa su tope recortado.
#define CAPSULA_CENTER_X      216   // Centro en pantalla (x_mundo 336 - cámara 120)
#define CAPSULA_CENTER_Y      100
#define CAPSULA_SCREEN_X      (CAPSULA_CENTER_X - (CAPSULA_TILE_W * 8) / 2)   // 168
#define CAPSULA_SCREEN_Y      (CAPSULA_CENTER_Y - (CAPSULA_TILE_H * 8) / 2)   // 40
// Profundidad de la capsula. ANTES salia de -(CAPSULA_CENTER_Y) = -103, y al
// mover el centro a 108 quedo EMPATADA con Shredder (-APRIL_LANE_Y + 40 =
// -108): con el empate, Shredder pasaba por DETRAS de la capsula al saltar a la
// ventana (22/09). Ahora es fija y no depende de la
// geometria: -103 = detras de Shredder (-108), de los jugadores y del jefe
// (-y con y >= 118).
#define CAPSULA_DEPTH         (-103)
// El arte nuevo trae 8 frames del taladro + la capsula cerrada (9) y solo dos
// de la puerta (cerrada y abierta). 9 x 23 = 207 ticks ~ los 203 de antes, que
// es lo que dura drill.wav.
#define CAPSULA_FRAMES        9     // Frames del índice [0] (emergencia)
#define CAPSULA_FRAME_TICKS   23    // Frames de juego entre frames
#define CAPSULA_DOOR_FRAMES   6     // Frames del índice [1]: cerrada, 4 con la puerta hundiéndose (arcade), abierta
#define CAPSULA_DOOR_TICKS    28    // La puerta se abre a mitad de lo que tardaba antes
#define CAPSULA_SHAKE_AMP     8     // (ya no se usa: el temblor es el de las tablas del arcade)
#define CAPSULA_RUMBLE_TICKS 192    // (08/11) temblor con la capsula oculta (arcade: 0xC0)
#define CAPSULA_RISE_TICKS   222    // (08/11) sube 0,75 px/f hasta pasar la altura final (arcade)
#define CAPSULA_SHAKE_END     64    // (08/11) de los 112 f de la puerta, el temblor dura hasta aca
#define CAPSULA_OPEN_TICKS   112    // (08/11) y a los 112 f se abre la puerta (arcade: 0x70)

// (19/10) Feedback: "Animation of Rocksteady's Drill vehicle disappears
// mid-animation". Los frames de la capsula son de hasta 112 tiles (3,5 KB) y
// SGDK los encolaba solo al cambiar de frame: si la cola de DMA (64 entradas)
// estaba llena en ese cuadro (tortugas, foot soldiers, April, columnas del
// fondo), DMA_queueDma fallaba y el frame nuevo quedaba sin sus tiles (a
// medias o vacio) hasta el proximo cambio. Ahora la capsula se crea SIN
// subida automatica: los tiles se encolan aca y el frame cambia SOLO si la
// cola los acepto (tiles y tabla de sprites llegan en el mismo vblank); si no
// entraron, sigue el frame anterior y se reintenta el cuadro siguiente
// (capsUpdate). Tambien se reencola si el defrag de VRAM la mueve.
static u16 capsVram = 0xFFFF;
static u8  capsAnim, capsFrame;          // frame que se ve
static u8  capsWantAnim, capsWantFrame;  // frame pedido
static bool capsPending;
static bool capsQueue(Sprite* s, u16 anim, u16 frame) {
    const TileSet* ts = taladro_capsula.animations[anim]->frames[frame]->tileset;
    u16 vram = s->attribut & TILE_INDEX_MASK;
    if (!DMA_queueDma(DMA_VRAM, (void*) ts->tiles, (u16)(vram * 32), (u16)(ts->numTile * 16), 2))
        return FALSE;
    SPR_setAnimAndFrame(s, (s16)anim, (s16)frame);
    capsAnim = (u8)anim; capsFrame = (u8)frame; capsVram = vram;
    return TRUE;
}
static void capsSetFrame(Sprite* s, u16 anim, u16 frame) {
    capsWantAnim = (u8)anim; capsWantFrame = (u8)frame;
    capsPending = !capsQueue(s, anim, frame);
}
// Una vez por cuadro: reintento pendiente o VRAM movida por el defrag.
static void capsUpdate(Sprite* s) {
    if (capsPending) capsPending = !capsQueue(s, capsWantAnim, capsWantFrame);
    else if ((s->attribut & TILE_INDEX_MASK) != capsVram) capsQueue(s, capsAnim, capsFrame);
}

// Flash de paleta por HP bajo del jefe (efecto "quemado" brillante). Con poca
// vida la paleta de Rocksteady alterna entre la normal y una versión quemada
// cada ROCKSTEADY_FLASH_TICKS frames (4/4 constante, ver boss_flash.h).
// Umbral RELATIVO al HP total del jefe (el ultimo cuarto, BOSS_FLASH_DIV),
// no un numero suelto, para que no se desfase si cambia ROCKSTEADY_HP.
// (20/10) Con la vida escalada por la cantidad de jugadores (difficulty.h).
#define ROCKSTEADY_FLASH_HP        (diffBossHp(ROCKSTEADY_HP) / BOSS_FLASH_DIV)
#define ROCKSTEADY_FLASH_CRIT_HP   (diffBossHp(ROCKSTEADY_HP) / (BOSS_FLASH_DIV * 2))
#define ROCKSTEADY_FLASH_TICKS      BOSS_FLASH_TICKS
#define ROCKSTEADY_FLASH_CRIT_TICKS BOSS_FLASH_TICKS

// Temblor horizontal determinista para la emergencia del taladro. Devuelve un
// offset en -AMP..+AMP según el tick. Se suma SOLO al scroll (fondo/fuego/humo)
// y a la X de la cápsula (es un sprite, no scrollea sola), no a la cámara de
// juego ni al HUD.
// (08/11) El del arcade (shake_x en ROM 030652): se mueve cada 2 frames, ciclo de 8 pasos con
// +-2 px que SUMAN 0 (x: +2 -2 +2 -2 0 0 +2 -2) => la posicion acumulada va 2 0 2 0 0 0 2 0.
static s16 capsuleShake(u16 tick) {
    static const s8 sx[8] = { 2, 0, 2, 0, 0, 0, 2, 0 };
    return (s16)(sx[(tick >> 1) & 7] - 1);   // -1 centra el ciclo (el promedio es 0,75)
}

// ---------------------------------------------------------------------------
// Cutscene de victoria — Shredder rapta a April
// ---------------------------------------------------------------------------
// Al morir Rocksteady la tortuga se queda quieta en el frame de "caminar hacia
// arriba" (observando) y Shredder sale de la cápsula del taladro (sprite
// shredder_lvl1, 72x80, paleta PROPIA en PAL3): camina por el lane de April
// (148) hacia la izquierda, la toma por detrás (Rapto: los frames 0-1 incluyen
// a April DENTRO del sprite, por eso se libera el sprite propio de April), y el
// frame 2 (pose de salto) queda CONGELADO mientras Shredder vuela en arco hacia
// la ventana del extremo derecho. Al salir por la ventana → SCENE_ENDING.
// El ancla del sprite es el tope izquierdo: X de MUNDO, Y de pantalla.
//   - Idle [0]: 1 frame | Walk [1]: 6 frames | Rapto [2]: 3 frames.
//   - El arte ya trae la dirección correcta por animación: Walk [1] mira a la
//     IZQUIERDA (hacia April) y el último frame del Rapto mira a la DERECHA
//     (de frente al saltar). NO se aplica SPR_setHFlip en ningún momento.
//   - April está parada en mundo (205, 148); su contenido ocupa 205..269 con
//     centro 237. El centro del cuerpo de Shredder en el frame está en ~+33 de
//     su ancla, así que el ancla de agarre (158) lo centra sobre April; el
//     frame 1 de Rapto muestra la cabeza de April en ~+21 del ancla → queda
//     exactamente sobre la posición que tenía el sprite de April (205+32=237).
//   - El salto es de MUNDO 158→356 (pantalla 96→336, cámara 120): cruza todo el
//     hueco abierto de la derecha (bg_test: cielo abierto en mundo 56..440,
//     y 128..186) y termina en el hueco de la ventana. Y de ancla 68→70
//     (pies 148→150, dentro de la banda del cielo); el ápice del arco sube a
//     ~25 (pies ~105). OJO: pantalla = mundo − cámara (no al revés).
#define SHREDDER_FRAME_W       72    // 9 tiles
#define SHREDDER_FRAME_H       80    // 10 tiles
#define SHREDDER_FEET_Y        (148) // Lane de April: pisa el mismo piso que ella
// 304 = 340 - 36: el ancla es el tope IZQUIERDO, así que para que el CUERPO
// (72px) quede sobre la puerta/cápsula (centro mundo 340, pantalla 220) el
// ancla debe ir 36px (media anchura) a la izquierda del centro.
#define SHREDDER_SPAWN_X       (ROCKSTEADY_TALADRO_X - SHREDDER_FRAME_W / 2)  // 304
#define SHREDDER_GRAB_X        (158) // Ancla detrás de April (ver comentario arriba)
#define SHREDDER_WALK_SPEED    3     // px/frame caminando hacia April
#define SHREDDER_RAPTO_TICKS   6     // Ticks por cada frame 0 y 1 del Rapto — reducido ~0.4s
#define SHREDDER_JUMP_FRAMES   36    // Duración del vuelo en arco (frames) — reducido ~1s
#define SHREDDER_JUMP_X_END    356   // X de mundo al salir (pantalla 336: FUERA por la derecha)
#define SHREDDER_JUMP_Y_END    70    // Y de ancla al salir (pies ~150, en la banda del cielo)
#define SHREDDER_ARC_HEIGHT    40    // Elevación extra del ápice del arco (px). (20/12) 24 -> 40: salto más alto hacia la ventana
// (01/11) Suena el vidrio roto (window_broken_sfx, el mismo de las ventanas del
// 2-1) cuando Shredder revienta la ventana: en este cuadro del arco (0..JUMP_FRAMES-1),
// poco antes de que termine el vuelo. Ajustar a ojo si queda adelantado o tarde.
#define SHREDDER_GLASS_T       28
// Fade a negro del final: arranca cuando el ancla de Shredder llega a 3 tiles
// (24px) del extremo del nivel (440). Con la cámara fija en 120, el sprite está
// entonces casi fuera de pantalla (pantalla 296..368: quedan ~24px visibles) y
// el fundido tapa la carga de SCENE_ENDING.
#define SHREDDER_FADE_START_X  (LEVEL2_PIXEL_WIDTH - 24)   // 416
#define SHREDDER_FADE_FRAMES   30                          // ~0.5s


// ---------------------------------------------------------------------------
// Escena completa del nivel 2. Flujo:
//   fase 0: oleada A (2 morados entrando de frente). Cámara bloqueada en 0:
//           no se sale de la primera pantalla.
//   fase 1: oleada A limpia -> sala libre (ida y vuelta, cámara 0..120).
//   fase 2: al llegar al límite -> cámara bloqueada + oleada B (2 naranjas de
//           frente + 1 morado que entra por la espalda).
//   fase 3: oleada B limpia -> victoria -> cutscene final (Shredder/April).
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Globo de diálogo "SAY YOUR PRAYERS!" del jefe (say_your_prayers, 96x32)
// ---------------------------------------------------------------------------
// Aparece apenas Rocksteady emerge de la cápsula (cámara bloqueada en 120 →
// posición de pantalla FIJA), el mismo tick en que suena say_your_p_sfx.
// Mismo ciclo que el globo "Attack!!" del nivel 1: sólido → parpadeo → se
// suelta. 120+45 = 165 frames encajan dentro de los 170 del taunt
// (ROCKSTEADY_EMERGE_STAND).
// Posición ajustada en emulador: tope a 16px sobre el tope del frame del jefe
// (el globo de 32px solapa ~16px la cabeza) y corrido 16px a la izquierda del
// centro del cuerpo — 4 tiles abajo y 2 a la izquierda del tiro original.
#define BOSS_BUBBLE_W        96    // ancho del globo (12 tiles)
#define BOSS_BUBBLE_Y_OFFSET  -16   // tope del globo: tope del jefe - 16px
#define BOSS_BUBBLE_X_OFFSET  -16   // 2 tiles (16px) a la izquierda del CENTRO del cuerpo
#define BOSS_BUBBLE_SOLID_F      120   // ~2s sólido (cubre el inicio del taunt)
#define BOSS_BUBBLE_BLINK_F      45    // ~0.75s de parpadeo antes de irse
#define BOSS_BUBBLE_TOGGLE       4     // frames por semiciclo de parpadeo (~7-8 Hz)

SceneId showScene12() {
    clearScene();
    enemySetFootPal12(TRUE);           // (10/12) PAL2 con el blanco y el amarillo de April y las llamas nuevas (tools/pal_l12.py)

    // --- Motor de sprites con presupuesto seguro para el nivel 2 ---
    // Los tiles de usuario (fondo 467 + humo 64 + fuego 64 + barra HUD 8, en
    // ese orden desde TILE_USER_INDEX=64) terminan en el tile 666. El área de
    // sprites arranca en TILE_FONT_INDEX(1440) - size: para NO pisar los tiles
    // de usuario (la animación del humo/fuego los reescribe cada 8 frames) el
    // presupuesto debe ser <= 773 (1440 - 667). Con SPR_initEx(768) la región
    // es [672..1439]. Pico real de sprites (maxNumTile por frame, el motor hace
    // streaming): HUD 35 + retrato 16 (x2 jugadores) + tortugas 64 (x2) +
    // soldados ~56 c/u + April 28 + cápsula 106 + Rocksteady 68 ≈ 700 <= 768.
    // Se restaura a 752 al salir de la escena.
    // (14/09, revisado el 16/09) Con 3-4 jugadores las barras suben de 2 a 4
    // bloques (+8 tiles de usuario), asi que el techo baja de 773 a 765: se
    // usa 760, con el mismo margen de 5 que el 768 de 1-2 jugadores. Desde el
    // 16/09 el HUD de 4 tambien lleva los cuatro MARCOS (4x36 = 144 tiles de
    // sprite). Con cuatro tortugas de 64 el pico se pasa del presupuesto en
    // los momentos cargados y el motor deja de dibujar algun sprite -- es un
    // modo de PRUEBA y se acepto asi (parpadeo tolerable).
    SPR_initEx(768);

    // --- Fondo (sala de 440px): dibujo completo + scroll (sin streaming) ---
    // Mapa de paletas (igual que el nivel 1):
    //   PAL0 → fondo + humo + fuego + April (15/12: todos con la paleta de la sala) | PAL1 → tortugas | PAL2 → foot soldiers (morado + naranja) | PAL3 → foot soldier blanco
    bgInit2();

    // --- Fuego en primer plano (BG_A, prioridad alta) ---
    // VRAM de usuario: fondo, luego humo (64), luego fuego (64), luego barra.
    u16 bgTiles = TILE_USER_INDEX + bg_test.tileset->numTile;
    fireInit(bgTiles + FIRE_CELL_TILES, &fire12_tiles, PAL0);   // (15/12) fuego en la paleta de la sala

    // --- Humo del techo (BG_A, prioridad baja → detrás de los sprites) ---
    // DESPUÉS de fireInit: éste resetea toda la tabla de scroll de BG_A.
    smokeInit(bgTiles);

    // --- Marcos del HUD (sprites de alto nivel, franja superior de 32px) ---
    hudInit();
    u16 hudVramFree = bgTiles + (FIRE_CELL_TILES * 2);

    // --- Estado global de la IA de grupo y proyectiles ---
    resetEnemyAI(cantidadJugadores);
    waveTotalsReset();   // (20/10) oleadas con los extra de la dificultad
    shurikenInit();

    // --- La paleta PAL3 (foot soldier BLANCO) la carga levelFadeIn al final
    //     del setup. El naranja se mudo a PAL2 el 24/09 ---

    // --- Música del nivel (los SFX por PCM siguen activos) ---
    playMusicVol(music_level2, VOL_MUSIC_LEVEL2);

    // --- Inicializar jugador(es) ---
    // (14/09) nPl = jugadores presentes (1..4). 'dosJugadores' se mantiene con
    // el sentido de "hay mas de uno", que es como lo usa el resto del nivel.
    u8   nPl = numJugadores();
    bool dosJugadores = (nPl >= 2);

    // (26/11) STATIC: 4 Player en el stack = 672 B de los 2,5 KB (STACK_SIZE 0xA00) del stack de SGDK. Con eso la pila
    // se pasaba ~56 B del limite, pisaba el fin del heap (0xFFF5FE) y MEM_pack (SPR_initEx / SPR_releaseSprite de la cutscene
    // de Shredder) quedaba en bucle infinito. Los inicializa initPlayer justo abajo, como antes.
    static Player p1, p2;
    Player* pls[MAX_PLAYERS] = { &p1, &p2 };
    initPlayer(&p1, playerChar(0), JOY_1, PAL1, 40, 182);
    setPlayerRightBound(&p1, SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
    playerSetWallProbe(scene12WallProbe);   // (14/11) voltereta contra la pared derecha del 1-2
    enemySetWallProbe(scene12EnemyWall);    // (14/11) y los soldiers contra esa pared

    // Jugador 2: nace pegado al P1, adentro de la franja muerta de la camara (CAM_DEAD_ZONE_RIGHT = 120) para que
    // el nivel no arranque solo con scroll involuntario (17/09).
    if (nPl >= 2) {
        initPlayer(pls[1], playerChar(1), playerJoy(1), PAL1, 104, 182);
        setPlayerRightBound(pls[1], SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
    }

    // --- April (rehén) atada al fondo de la sala ---
    // Decorativa: usa PAL1 (tortugas, ya cargada). Fondo del mundo (x=205,
    // lane 148) y con la MISMA convención de depth por Y que los jugadores/
    // el jefe (-y, ver player.c y rocksteady.c): antes tenía un +20 fijo que
    // la mandaba siempre detrás de cualquier jugador (el mínimo Y posible de
    // un jugador, BOUND_LANE_TOP=142, ya perdía contra 148-20=128). Ahora
    // tiene prioridad sobre una tortuga cuando esa tortuga
    // está más arriba en Y que ella (Y < 148): con -y puro, quien tenga
    // mayor Y (más "adelante" en el lane) dibuja al frente, igual que entre
    // dos jugadores o un jugador y un enemigo.
    static const s16 APRIL_WORLD_X    = 160;
    static const s16 APRIL_LANE_Y     = 148;
    static const s16 APRIL_FOOT_OFFSET = 58;
    Sprite* aprilSpr = SPR_addSprite(&april, APRIL_WORLD_X /*cámara en 0 al inicio*/,
                                     APRIL_LANE_Y - APRIL_FOOT_OFFSET,
                                     // (15/12) PAL0: el arte nuevo de April esta pintado con la
                                     // paleta de la sala (tools/gen_april_l12.py). (15/10) Antes
                                     // PAL2 (la del fuego y los foot soldiers); en PAL1 cambiaba
                                     // de color segun la tortuga.
                                     TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (aprilSpr) SPR_setDepth(aprilSpr, -APRIL_LANE_Y);
    // (09/12) April NO se mueve todo el tiempo: queda quieta (cuadro 0, sin
    // bobbing) y cada 3-4 segundos hace su animacion (los 2 cuadros del balanceo
    // + el bobbing) durante APRIL_ANIM_TICKS cuadros = 3 vueltas de la hoja
    // (2 cuadros x 12 ticks), asi vuelve a la pose de reposo sin salto.
    // aprilTimer cuenta hacia atras en reposo (3 s + 0..1 s) y hacia arriba durante la animacion.
    static const u16 APRIL_ANIM_TICKS = 72;
    const u16 aprilFps = IS_PAL_SYSTEM ? 50 : 60;
    u16 aprilTimer = aprilFps * 2;          // la primera vez, a los ~2 s
    bool aprilPlaying = FALSE;
    if (aprilSpr) { SPR_setAutoAnimation(aprilSpr, FALSE); SPR_setFrame(aprilSpr, 0); }

    // --- HUD dinámico: barra de vida + vidas + puntaje ---
    // Mismo esquema que el nivel 1: texto con hud_font en PAL1 (paleta de las
    // tortugas, ya cargada por initPlayer).
    VDP_loadFont(LRESLAT(hud_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL1);

    p2JoinReset();   // (17/09) invitacion "PUSH START" en el marco vacio del P2
    static HudPlayer huds[MAX_PLAYERS];
    for (u8 k = 0; k < nPl; k++)
        hudPlayerInit(&huds[k], pls[k], hudPlayerCol(k),
                      (u16)(hudVramFree + k * HUD_VRAM_PER_PLAYER));

    // --- Estado de continues por jugador (cuenta regresiva + selección) ---
    static ContPlayer conts[MAX_PLAYERS];
    contResetAll(conts);

    // --- Pool de enemigos ---
    Enemy* const enemies = enemyPoolAcquire();   // (25/11) pool COMPARTIDO: antes 5 x 1136 B de BSS permanente (heap)
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].state = ENEMY_STATE_INACTIVE;
        enemies[i].sprite = NULL;
    }

    s16 cameraX = 0;   // Borde izquierdo de la cámara en coordenadas de mundo
    stageShakeClear();
    bgUpdate2(0);      // Scroll inicial

    // Ritmo de frames (lo usa la cuenta regresiva del continue).
    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;

    // --- Jefe Rocksteady + secuencia de la cápsula del taladro (fase 2) ---
    // bossStage: 0=pausa dramática · 1=la cápsula emerge del piso (índice [0],
    // frames 0..6) mientras tiembla la pantalla y suena drill_sfx · 2=la
    // puerta se abre (índice [1]) + suena capsule_door_sfx (~2.2s) · 3=aparece
    // Rocksteady en la puerta, QUIETO reproduciendo su IDLE + suena
    // say_your_p_sfx (~2.8s) · 99=pelea en curso (esperar victoria). La cápsula
    // queda congelada con la puerta abierta el resto del nivel.
    // (25/09) STATIC a proposito (igual que huds/conts/enemies/robots aca y en
    // showScene11): el stack de SGDK es de 2,5 KB (STACK_SIZE 0xA00) y estos
    // locales solos ocupaban ~1,4 KB por escena. Con 2 jugadores el stack se
    // pasaba y pisaba la marca de fin del heap (0xFFF5FE): MEM_pack, que
    // corre en el SPR_initEx del final del nivel, quedaba en un bucle
    // infinito -> juego colgado con Shredder en el aire. Todos se
    // reinicializan a mano justo despues de declararse.
    static Rocksteady boss;
    rocksteadyInit(&boss);
    rocksteadyBulletInit();
    u8      bossStage    = 0;
    u16     bossTimer    = 0;     // (08/11) u16: la secuencia del taladro pasa de 255 frames
    // Volumen actual de music_boss mientras se hace el ducking del taunt
    // (ver VOL_MUSIC_BOSS_DUCK). 0 = todavia no arranco el tema del jefe.
    u8      bossMusicVol = 0;
    u8      capsulaFrame = 0;
    bool    bossSpawned  = FALSE;
    Sprite* capsulaSpr   = NULL;
    static u16 capShakeT; capShakeT = 0;      // (08/11) frames de temblor transcurridos
    u16     bossPal[16];      // Paleta normal de Rocksteady (PAL3)
    u16     flashPal[16];     // Versión "quemada" (brillante) para el flash por HP bajo
    u8      bossFlashTick = 0;
    u8      bossFlashOn   = 0;

    // --- Globo de diálogo "SAY YOUR PRAYERS!" (aparece con el jefe, en la
    //     puerta; ciclo sólido → parpadeo → se suelta, igual que el del nivel 1)
    Sprite* sayBubble   = NULL;
    u8      bubblePhase = 0;   // 0=inactivo 1=sólido 2=parpadeo 3=terminado
    u16     bubbleTimer = 0;

    // --- Cutscene de victoria: Shredder rapta a April ---
    // 0 = inactiva · 1 = Shredder aparece en la puerta (Idle) · 2 = camina hacia
    // April · 3 = Rapto frames 0-1 (libera el sprite de April) · 4 = frame 2
    // congelado + vuelo en arco · 5 = salió por la ventana → victoria.
    u8      cutScene    = 0;
    u8      cutTimer    = 0;
    bool    winFade     = FALSE;  // ya se disparó el fade a negro del final
    Sprite* shredderSpr = NULL;
    s16     shredderX   = 0;   // Ancla del sprite de Shredder (X de mundo)
    s16     shredderY   = 0;   // Ancla del sprite de Shredder (Y de pantalla)

    // --- Oleada A: los 2 morados del arcade ---
    // (11/10) Como en el video: entran CAMINANDO juntos por el borde derecho
    // (antes el primero nacia ya adentro de la pantalla), en dos lanes y con
    // 24 px de diferencia para que no se encimen.
    {
        s16 camR = cameraX + SCREEN_PIXEL_WIDTH;
        u8  put  = 0;
        for (u16 i = 0; i < MAX_ENEMIES && put < 2; i++) {
            if (enemies[i].state != ENEMY_STATE_INACTIVE) continue;
            initEnemyWalkInSpawn(&enemies[i], (s16)(camR + put * 24),
                                 put ? 186 : 166, -1, PAL2, ENEMY_TYPE_FOOT_SOLDIER);
            put++;
        }
    }

    // --- Fade-in desde negro: todo el setup (fondo, fuego, humo, HUD,
    // jugadores, oleada A) se cargó con la CRAM negra, así que quedó
    // invisible. Acá se revela la escena. ---
    levelFadeIn(bg_test.palette->data,
                playerSheetPalette(),
                enemySheetPalette(),
                foot_soldier_white_mega.palette->data);

    // "Help me!" de April apenas se revela la sala (2da parte del nivel 1).
    // CH2 (no CH4: SOUND_PCM_CH4 no existe de verdad en el driver XGM2 de
    // SGDK -- solo tiene 3 canales PCM reales, PCM0..PCM2 = CH1..CH3 -- y
    // usarlo corrompia el comando del Z80, dejando un pitido constante;
    // bug encontrado 29/08, ver DEVLOG).
    XGM2_playPCMEx(help_me_april_vo, sizeof(help_me_april_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);

    // --- Fases del nivel ---
    // 0 = oleada A (2 morados)  ·  1 = oleada B (2 blancos + 1 naranja)
    // 2 = sala libre (camara desbloqueada)  ·  3 = pelea con Rocksteady
    // La oleada B se agrego el 13/09: hasta entonces la
    // sala libre era la fase 1 y el jefe la 2, por eso todos los `phase == 3`
    // de mas abajo eran `phase == 2`.
    u8   phase       = 0;
    s16  cameraLockX = 0;    // >=0 = cameraX no puede superar este valor
    // (10/10) Cola de la oleada B. (11/10) La sala A ya no tiene cola.
    u8   waveBNext   = 0;
    bool waveBGo     = FALSE;   // (01/12) sala A limpia: hay que avanzar hasta L12_WAVEB_CAM_X antes de la oleada B
    bool lastFoot    = FALSE;   // (11/10) ya entro el morado del final
    bool win         = FALSE;

    SceneId jump = PAUSE_NO_JUMP;   // (26/09) nivel elegido en el menu de pausa
    pauseReset();
    idleMissileReset();
    hurryReset();
    playerBadgeReset();   // (12/11)
    bossVoReset();
    while (1) {
        // 0. Pausa (START del control 1), antes de los continues.
        jump = pausePoll(pls, nPl);
        heapGuardFix();   // (26/11) cada cuadro: si la pila piso el fin del heap, MEM_pack/SPR_release no se cuelgan (heap_guard.h)
        if (jump != PAUSE_NO_JUMP) break;
        bossVoUpdate();   // (01/10) el tema del jefe entra cuando termina su voz

        // 1. Input y física de cada jugador. Durante la cutscene de victoria la
        // tortuga deja de leer input y se queda congelada en el frame de
        // "caminar hacia arriba" (observando a Shredder llevarse a April).
        if (cutScene > 0) {
            // La tortuga viva se congela observando; la caída (game over) queda
            // tirada como estaba.
            // (09/12) Si estaba en el aire (saltando cuando cayo Rocksteady) primero termina de caer, sin control; recien
            // al tocar el piso se congela. Antes quedaba colgado a media altura durante toda la cutscene.
            for (u8 k = 0; k < nPl; k++) {
                if (isPlayerGameOver(pls[k])) continue;
                if (playerAirborne(pls[k])) playerUpdateNoInput(pls[k]);
                else                        playerCutsceneWatch(pls[k]);
            }
        } else {
            for (u8 k = 0; k < nPl; k++) updatePlayer(pls[k]);
            idleMissileHold(phase == 3);               // (12/11) no en la entrada/pelea del jefe
            idleMissileUpdate(pls, nPl, cameraX, 0);   // (14/10) modo ARCADE
        }

        // Sofa de la esquina (no-walk): empuja al jugador fuera de la zona
        // diagonal si quedo mas a la izquierda de lo permitido para su Y.
        for (u8 k = 0; k < nPl; k++) {
            s16 wx = sofaWallX(pls[k]->y);
            if (pls[k]->x < wx) pls[k]->x = wx;
        }

        // 2. Cámara con dead-zone BIDIRECCIONAL (la sala se recorre de ida y
        //    vuelta). Derecha: igual que el nivel 1 (capped por cameraLockX).
        //    Izquierda: retrocede cuando el que va adelante queda muy atrás.
        // (26/09) Los que estan fuera de juego (sin vidas: contando el
        // CONTINUE? o ya fuera) no cuentan: su cuerpo no frena la camara.
        s16 leadX, trailX;
        playersSpanX(pls, nPl, &leadX, &trailX);
        s16 leadScreenX = leadX - cameraX;

        if (leadScreenX > CAM_DEAD_ZONE_RIGHT && cameraX < LEVEL2_CAM_MAX_X) {
            s16 newCam = cameraX + (leadScreenX - CAM_DEAD_ZONE_RIGHT);
            if (newCam > LEVEL2_CAM_MAX_X) newCam = LEVEL2_CAM_MAX_X;
            if (cameraLockX >= 0 && newCam > cameraLockX) newCam = cameraLockX;
            if (dosJugadores) {
                // Tope por el rezagado: su frame nunca pasa el borde izquierdo
                s16 camCap = trailX - CAM_TRAIL_MARGIN;
                if (newCam > camCap) newCam = camCap;
            }
            if (newCam - cameraX > CAM_MAX_SPEED) newCam = cameraX + CAM_MAX_SPEED;
            if (newCam > cameraX) cameraX = newCam;   // nunca retrocede
        } else if (leadScreenX < CAM_DEAD_ZONE_LEFT && cameraX > 0 && phase != 3 && phase != 1 && !lastFoot) {
            // (01/12) Tampoco durante la oleada B (phase 1): la camara queda clavada en L12_WAVEB_CAM_X.
            // Retroceder en la sala (prohibido durante la pelea contra el jefe:
            // el taladro en BG_A está anclado a la pantalla y se alinearía mal).
            s16 newCam = cameraX - (CAM_DEAD_ZONE_LEFT - leadScreenX);
            if (newCam < 0) newCam = 0;
            if (newCam < cameraX) cameraX = newCam;   // retroceder en la sala
        }

        // (06/12) "HURRY UP!": no en la pelea contra Rocksteady (fase 3) ni en la cutscene del final.
        hurryUpdate(cameraX, 0, phase != 3 && cutScene == 0 && !win);

        // 3. Notificar a cada jugador la cámara y los bordes de movimiento.
        s16 rightBound = cameraX + SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W;
        setPlayerCamera(&p1, cameraX);
        setPlayerLeftBound(&p1, cameraX);
        setPlayerRightBound(&p1, rightBound);
        for (u8 k = 1; k < nPl; k++) {
            setPlayerCamera(pls[k], cameraX);
            setPlayerLeftBound(pls[k], cameraX);
            setPlayerRightBound(pls[k], rightBound);
        }

        // 4. Conteo de enemigos activos.
        u16 activeEnemies = 0;
        for (u16 i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].state != ENEMY_STATE_INACTIVE) activeEnemies++;

        // 4b. Fases / oleadas.
        // (11/10) Sala A: solo los 2 morados del arranque (ver l12WaveB).
        if (phase == 1)
            waveQueueStep(enemies, l12WaveB, WAVE_BASE(l12WaveB), &waveBNext,
                          &activeEnemies, 3, cameraX);

        if (phase == 0 && activeEnemies == 0 && !waveBGo) {
            // --- Oleada A limpia (01/12): la camara se SUELTA hasta L12_WAVEB_CAM_X (hay que avanzar); la
            // oleada B no entra hasta que llega ahi.
            waveBGo = TRUE;
            cameraLockX = L12_WAVEB_CAM_X;
        } else if (phase == 0 && waveBGo && cameraX >= L12_WAVEB_CAM_X) {
            // --- Camara en el punto -> OLEADA B (10/10, la del arcade): blancos
            // de la ESPADA por la izquierda, naranjas por la derecha y un
            // morado, de a 3 (ver l12WaveB). La camara queda clavada ahi.
            waveBNext = 0;
            phase = 1;
        } else if (phase == 1 && waveBNext >= WAVE_N(l12WaveB) && activeEnemies == 0) {
            // Oleada B limpia: recien ahi se desbloquea la camara (sala libre,
            // ida y vuelta) y se puede avanzar hacia el jefe.
            cameraLockX = -1;
            phase = 2;
        } else if (phase == 2 && cameraX >= LEVEL2_CAM_MAX_X && !lastFoot) {
            // (11/10) Camara en el tope: se clava y entra el ultimo morado por
            // la izquierda (arcade 7560). El jefe espera a que caiga.
            cameraLockX = LEVEL2_CAM_MAX_X;
            if (waveSpawnOne(enemies, &l12LastFoot, cameraX)) {
                lastFoot = TRUE;
                activeEnemies++;
            }
        } else if (phase == 2 && lastFoot && activeEnemies == 0) {
            // Llegó al límite de la sala: cámara bloqueada y comienza la pelea
            // contra Rocksteady. La cápsula del taladro aparece en pantalla
            // (oculta hasta el stage 1, cuando empieza a emerger del piso).
            cameraLockX = LEVEL2_CAM_MAX_X;
            phase = 3;
            bossStage = 0;
            bossTimer = 0;
            // SPR_addSpriteSafe (no SPR_addSprite): la capsula es GRANDE
            // (hasta 112 tiles en su frame mas grande, medido sobre el PNG
            // real -- el comentario viejo decia 106) y se crea reciEN
            // termina la oleada A, justo despues de que un monton de foot
            // soldiers chicos nacieron y murieron liberando/pisando VRAM.
            // SGDK avisa en su propia doc que SPR_addSprite puede fallar o
            // degradarse por FRAGMENTACION de VRAM aunque sobre espacio
            // libre en total (el hueco libre mas grande puede ser mas
            // chico que 112 tiles aunque haya de sobra repartido en varios
            // huecos) -- exactamente el sintoma reportado (parpadeo, se ve
            // mayormente transparente). SPR_addSpriteSafe reintenta con
            // SPR_defragVRAM() si la primera pasada falla.
            capsulaSpr = SPR_addSpriteExSafe(&taladro_capsula, CAPSULA_SCREEN_X,
                                       CAPSULA_SCREEN_Y,
                                       TILE_ATTR(PAL0, FALSE, FALSE, FALSE),
                                       SPR_FLAG_AUTO_VRAM_ALLOC | SPR_FLAG_AUTO_VISIBILITY);
            if (capsulaSpr) {
                SPR_setAutoAnimation(capsulaSpr, FALSE);
                capsSetFrame(capsulaSpr, 0, 0);
                // OJO (29/08): SPR_MAX_DEPTH (0x7FFF) es el valor por
                // DEFECTO de cualquier sprite nuevo -- no la aleja de nada.
                // Ademas, como capsulaSpr se crea recien ACA (bien entrada
                // la fase 2), SGDK la inserta al FINAL de su lista interna
                // de sprites (orden de insercion, no de profundidad), asi
                // que es de las ultimas en procesarse en SPR_update(). SGDK
                // solo escribe hasta SAT_MAX_SIZE=80 "hardware sprites" por
                // frame (limite real de la VDP) y CUALQUIER sprite que quede
                // despues del cupo NO se dibuja ESE frame (se ve completa,
                // no a pedazos) -- exactamente el parpadeo reportado. Todo
                // lo demas en esta escena (jugadores, April, Rocksteady,
                // enemigos) usa profundidad = -(y) real; le damos a la
                // capsula una profundidad fija coherente con esa convencion
                // en lugar del maximo, para que un SPR_setDepth real la
                // reordene por profundidad (no por orden de insercion) y dejen
                // de competir sprites de fondo/HUD por su lugar en la SAT.
                SPR_setDepth(capsulaSpr, CAPSULA_DEPTH);
                SPR_setVisibility(capsulaSpr, HIDDEN);
            }
        } else if (cutScene == 0 && phase == 3 && bossSpawned &&
                   boss.state == ROCKSTEADY_GONE) {
            // Jefe muerto (el sprite ya se liberó solo al terminar la anim de
            // muerte): arranca la cutscene de victoria. Aplica aunque el jefe
            // muriera durante la introducción (bossStage < 99): se fuerza
            // bossStage = 99 para abortar el taunt y no esperar a que termine.
            // Se desactiva el flash de paleta para que nada pise la paleta de
            // Shredder en PAL3.
            bossFlashOn = 0;
            bossStage = 99;
            // (14/09) YA NO se devuelve el volumen al normal acá. Antes, si el
            // taunt se abortaba, el tema quedaba ducked y se restauraba a mano;
            // ahora el duck de la MUERTE tiene que sobrevivir hasta que la
            // cutscene corte la música (el frame siguiente, XGM2_stop en
            // cutScene 1), porque encima está sonando el grito del jefe. Subir
            // el volumen acá lo tapaba justo en el final.
            cutScene = 1;
            cutTimer = 0;
            // Si el jefe murió durante el taunt, suelta el globo de diálogo
            // que aún estuviera vivo (no debe verse en la cutscene).
            if (sayBubble) { SPR_releaseSprite(sayBubble); sayBubble = NULL; }
            bubblePhase = 3;
        }

        // 4c. Secuencia de introducción del jefe (fase 2, stages 0..3).
        if (phase == 3 && bossStage < 99) {
            switch (bossStage) {
                // (08/11) Secuencia del ARCADE (stage/drill_arrival.c, a 60 Hz; el temblor es
                // solo el de las tablas shake_x/shake_y, ver capsuleShake):
                //   0  192 f de temblor con el taladro sonando y NADA a la vista (drill_arrival_rumble)
                //   1  la capsula sube 0,75 px/f durante 222 f (drill_arrival_descend), sigue el temblor
                //   2  112 f: temblor hasta los 64; ahi para el taladro y suena la puerta (sonido 35);
                //      a los 112 la puerta se abre y arranca Rocksteady (drill_arrival_open)
                case 0:   // el temblor, la capsula oculta
                    if (bossTimer == 0) {
                        XGM2_stop();   // cortar la música de fondo durante la secuencia
                        XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx),
                                       SOUND_PCM_CH3, 15, TRUE, FALSE);
                    } else if (!XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK) && (bossTimer & 15) == 0) {
                        XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx),
                                       SOUND_PCM_CH3, 15, TRUE, FALSE);
                    }
                    if (++bossTimer >= CAPSULA_RUMBLE_TICKS) { bossStage = 1; bossTimer = 0; }
                    break;
                case 1: { // la capsula sube del piso (frames 0..CAPSULA_FRAMES-1 repartidos en CAPSULA_RISE_TICKS)
                    u16 fr = (u16)(((u32)bossTimer * CAPSULA_FRAMES) / CAPSULA_RISE_TICKS);
                    if (fr >= CAPSULA_FRAMES) fr = CAPSULA_FRAMES - 1;
                    if (bossTimer == 0 && capsulaSpr) {
                        SPR_setVisibility(capsulaSpr, VISIBLE);
                        capsulaFrame = 0;
                        capsSetFrame(capsulaSpr, 0, 0);
                    } else if (fr != capsulaFrame) {
                        capsulaFrame = (u8)fr;
                        if (capsulaSpr) capsSetFrame(capsulaSpr, 0, fr);
                    }
                    if (!XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK) && (bossTimer & 15) == 0)
                        XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx),
                                       SOUND_PCM_CH3, 15, TRUE, FALSE);
                    if (++bossTimer >= CAPSULA_RISE_TICKS) { bossStage = 2; bossTimer = 0; }
                    break;
                }
                case 2:   // quieta: temblor hasta los 64 f, se cierra el taladro y se abre la puerta
                    if (bossTimer == 0 && capsulaSpr)
                        capsSetFrame(capsulaSpr, 1, 0);          // cerrada
                    if (bossTimer == CAPSULA_SHAKE_END) {
                        XGM2_stopPCM(SOUND_PCM_CH3);             // para el taladro (drill_rumbling = 0)
                        XGM2_playPCMEx(capsule_door_sfx, sizeof(capsule_door_sfx),
                                       SOUND_PCM_CH3, 15, TRUE, FALSE);
                    }
                    // (01/12) La puerta se hunde en el piso (como en el arcade) mientras suena el wav: los
                    // cuadros 0..DOOR_FRAMES-2 se reparten entre SHAKE_END y OPEN_TICKS; al llegar a OPEN_TICKS
                    // queda la abierta (abajo).
                    if (bossTimer >= CAPSULA_SHAKE_END && bossTimer < CAPSULA_OPEN_TICKS && capsulaSpr) {
                        u8 df = (u8)(((u16)(bossTimer - CAPSULA_SHAKE_END) * (CAPSULA_DOOR_FRAMES - 1))
                                     / (CAPSULA_OPEN_TICKS - CAPSULA_SHAKE_END));
                        if (df != capsWantFrame) capsSetFrame(capsulaSpr, 1, df);
                    }
                    if (++bossTimer >= CAPSULA_OPEN_TICKS) {
                        if (capsulaSpr) capsSetFrame(capsulaSpr, 1, CAPSULA_DOOR_FRAMES - 1);   // abierta
                        bossStage = 3; bossTimer = 0;
                    }
                    break;
                case 3:   // Rocksteady aparece en la puerta, quieto (IDLE) + say_your_p
                    if (bossTimer == 0) {
                        // --- Tema del jefe ---------------------------------
                        // Arranca ACA, con la puerta de la capsula ya abierta
                        // (el stage 2 la abrio y espero a que sonara el wav de
                        // la puerta), y NO se vuelve a tocar en toda la pelea:
                        // el unico XGM2 posterior es music_ending, que lo pisa
                        // solo cuando el jefe ya murio y arranca la cutscene.
                        // La musica de fondo del nivel la habia cortado el
                        // stage 1 (XGM2_stop) al empezar a emerger el taladro.
                        //
                        // setLoopNumber(-1) SIEMPRE antes del play, nunca
                        // despues: el driver latchea el loop en el instante del
                        // play (misma trampa que documenta MUSIC_ENDING_LEN mas
                        // arriba, pero al reves -- aca queremos loop INFINITO,
                        // porque la pelea dura mas que los 32,5s del tema).
                        //
                        // (01/10) Ya NO arranca aca: primero se escucha el
                        // "SAY YOUR PRAYERS!" completo y recien despues entra
                        // el tema (boss_vo.c, mas abajo con bossVoStart). Antes
                        // entraba bajo (ducking) y subia con una rampa.
                        bossMusicVol = VOL_MUSIC_BOSS;

                        if (!bossSpawned) {
                            bossSpawned = TRUE;
                            // Paleta del jefe en PAL3. (03/10) Es la paleta
                            // compartida de los jefes (Bebop/Rocksteady/April)
                            // y usa el indice 1 (el negro de los contornos):
                            // ya no se fuerza a blanco, el HUD dibuja con PAL1.
                            // (14/11) rocksteady_boss es FAR (level2_far.res): su paleta se lee con
                            // FAR_SAFE, se copia a RAM y de ahi va a CRAM.
                            memcpy(bossPal, FAR_SAFE(rocksteady_boss.palette->data, 32), 32);
                            PAL_setPalette(PAL3, bossPal, DMA);
                            // Buffers del flash: normal + versión "quemada"
                            // (cada canal RGB duplicado, clampeado a 0xF). El
                            // índice 0 se mantiene transparente.
                            for (u16 ci = 0; ci < 16; ci++) {
                                u16 c = bossPal[ci];
                                if (ci == 0) flashPal[ci] = bossPal[ci];
                                else {
                                    u16 r = (c >> 8)  & 0xF, g = (c >> 4) & 0xF, b = c & 0xF;
                                    r = (r << 1) | (r >> 3);  if (r > 0xF) r = 0xF;
                                    g = (g << 1) | (g >> 3);  if (g > 0xF) g = 0xF;
                                    b = (b << 1) | (b >> 3);  if (b > 0xF) b = 0xF;
                                    flashPal[ci] = (r << 8) | (g << 4) | b;
                                }
                            }
                            rocksteadySpawn(&boss);   // se queda parado en la puerta (IDLE)
                        }
                        // Voz con prioridad (CH1, el tema parado) y el tema
                        // del jefe cuando termina (bossVoUpdate en el bucle).
                        bossVoStart(say_your_p_sfx, sizeof(say_your_p_sfx),
                                    music_boss, VOL_MUSIC_BOSS);

                        // Globo de diálogo justo cuando el jefe aparece (mismo
                        // tick que el wav). Posición FIJA de pantalla: tope a
                        // BOSS_BUBBLE_Y_OFFSET del tope del frame del jefe
                        // (cámara bloqueada en 120 → ancla del jefe x-cam = 156,
                        // tope y = 52) y BOSS_BUBBLE_X_OFFSET del centro del cuerpo.
                        if (!sayBubble) {
                            s16 bossTopY = boss.y - ROCKSTEADY_FOOT_OFFSET;
                            s16 bubbleY  = bossTopY + BOSS_BUBBLE_Y_OFFSET;
                            // Centrado en el cuerpo (mitad del frame − mitad del
                            // globo) MÁS el offset a la izquierda del centro.
                            s16 bubbleX  = (boss.x - cameraX) + ROCKSTEADY_FRAME_W / 2
                                           - BOSS_BUBBLE_W / 2 + BOSS_BUBBLE_X_OFFSET;
                            sayBubble = SPR_addSprite(LRES(say_your_prayers),
                                                      bubbleX, bubbleY,
                                                      TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
                            if (sayBubble) {
                                SPR_setDepth(sayBubble, SPR_MIN_DEPTH);
                                bubblePhase = 1;
                                bubbleTimer = 0;
                            }
                        }
                    }
                    // Ciclo del globo: sólido → parpadeo → se suelta.
                    if (bubblePhase == 1) {
                        if (++bubbleTimer >= BOSS_BUBBLE_SOLID_F) {
                            bubblePhase = 2; bubbleTimer = 0;
                        }
                    } else if (bubblePhase == 2) {
                        if (sayBubble)
                            SPR_setVisibility(sayBubble,
                                ((bubbleTimer / BOSS_BUBBLE_TOGGLE) & 1) ? HIDDEN : VISIBLE);
                        if (++bubbleTimer >= BOSS_BUBBLE_BLINK_F) {
                            if (sayBubble) { SPR_releaseSprite(sayBubble); sayBubble = NULL; }
                            bubblePhase = 3;
                        }
                    }
                    // (01/10) La rampa del ducking se fue: el tema ahora entra
                    // recien cuando termino la voz, ya a volumen normal.
                    // Espera a que termine el taunt (~2.8s) → empieza la batalla.
                    if (++bossTimer >= 170) { bossStage = 99; bossTimer = 0; }
                    break;
            }
        }

        // 4d. Cutscene de victoria: Shredder rapta a April (se dispara en 4b
        //     cuando el jefe llega a ROCKSTEADY_GONE).
        if (cutScene > 0) {
            switch (cutScene) {
                case 1: {   // Silencio, y recién ahí Shredder en la puerta (Idle)
                    // 1a. PRIMER FRAME: cortar el tema del jefe. La cutscene ya
                    //     no arranca encima de la música de la pelea (music_boss
                    //     venía sonando desde que se abrió la cápsula y el play
                    //     de music_ending la pisaba de golpe). Se corta, se deja
                    //     CUT_SILENCE_FRAMES de silencio con la escena quieta y
                    //     recién entonces entra Shredder con su tema.
                    if (cutTimer == 0) XGM2_stop();

                    // 1b. El segundo de aire. Nada más pasa en estos frames: el
                    //     jefe ya desapareció y Shredder todavía no existe.
                    //     (El corte de respaldo de MUSIC_ENDING_LEN que hay
                    //     después del switch no molesta acá: con el driver
                    //     parado, XGM2_isPlaying() da FALSE.)
                    if (++cutTimer < CUT_SILENCE_FRAMES) break;

                    // 1c. Entra Shredder + su tema.
                    {
                        // Paleta propia de Shredder en PAL3 (Rocksteady ya la
                        // liberó al morir); índice 1 blanco para el HUD.
                        PAL_setPalette(PAL3, shredder_lvl1.palette->data, DMA);
                        PAL_setColor(PAL3 * 16 + 1, 0x0EEE);
                        shredderX = SHREDDER_SPAWN_X;
                        shredderY = SHREDDER_FEET_Y - SHREDDER_FRAME_H;
                        shredderSpr = SPR_addSprite(&shredder_lvl1,
                                                    shredderX - cameraX, shredderY,
                                                    TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
                        // OJO DE ORDEN (bug encontrado 30/08, ver MUSIC_ENDING_LEN mas
                        // arriba): setLoopNumber SIEMPRE antes del play, nunca despues --
                        // estaba al reves y por eso el tema repetia en loop.
                        XGM2_setLoopNumber(0);
                        playMusicVol(music_ending, VOL_MUSIC_ENDING);
                        if (shredderSpr) {
                            // Detrás de April (su depth ahora es -APRIL_LANE_Y = -148,
                            // ver el SPR_addSprite de aprilSpr mas arriba): menor
                            // valor = delante, así que con -108 Shredder sigue
                            // quedando DETRÁS de ella (y de los jugadores, que
                            // usan -y con y >= 118) pero delante de la cápsula.
                            SPR_setDepth(shredderSpr, -APRIL_LANE_Y + 40);
                            SPR_setAutoAnimation(shredderSpr, FALSE);
                            SPR_setAnim(shredderSpr, 0);          // Idle [0] (sin flip: el arte ya mira a la izquierda)
                        }
                    }
                    // Ya se vio aparecer: pasa a caminar hacia April.
                    cutScene = 2; cutTimer = 0;
                    break;
                }
                case 2: {   // Camina (Walk [1]) por el lane de April. El spawn está a la
                            // derecha (sobre la cápsula) y April a la izquierda: hay que
                            // caminar en AMBOS sentidos (dx < 0 aquí).
                    if (cutTimer == 0 && shredderSpr) {
                        SPR_setAutoAnimation(shredderSpr, TRUE);   // walk = 6 frames ~10 fps
                        SPR_setAnim(shredderSpr, 1);
                    }
                    s16 dx = SHREDDER_GRAB_X - shredderX;
                    if (dx == 0) {
                        cutScene = 3; cutTimer = 0;
                    } else {
                        s16 step = (abs(dx) > SHREDDER_WALK_SPEED) ? SHREDDER_WALK_SPEED : abs(dx);
                        shredderX += (dx > 0) ? step : -step;
                        if (shredderSpr)
                            SPR_setPosition(shredderSpr, shredderX - cameraX, shredderY);
                    }
                    break;
                }
                case 3: {   // Rapto [2]: la toma por detrás (frames 0-1 incluyen a
                            // April DENTRO del sprite) → se libera el sprite propio.
                    if (cutTimer == 0) {
                        if (shredderSpr) {
                            SPR_setAutoAnimation(shredderSpr, FALSE);  // frames MANUALES
                            SPR_setAnimAndFrame(shredderSpr, 2, 0);    // arte a la derecha (de frente al salir), sin flip
                        }
                        if (aprilSpr) { SPR_releaseSprite(aprilSpr); aprilSpr = NULL; }
                        XGM2_playPCMEx(scream_april, sizeof(scream_april),
                                       SOUND_PCM_CH2, 15, TRUE, FALSE);
                    } else if (cutTimer == SHREDDER_RAPTO_TICKS) {
                        if (shredderSpr) SPR_setAnimAndFrame(shredderSpr, 2, 1);
                    }
                    if (++cutTimer >= SHREDDER_RAPTO_TICKS * 2) {
                        cutScene = 4; cutTimer = 0;
                    }
                    break;
                }
                case 4: {   // Frame 2 del Rapto CONGELADO (pose de salto) + arco
                            // hacia la ventana del extremo derecho. A 3 tiles del
                            // borde del nivel arranca el fade a negro (corre por
                            // VBlank mientras el sprite sigue volando); al
                            // completarse → victoria.
                    if (cutTimer == 0) {
                        if (shredderSpr)
                            SPR_setAnimAndFrame(shredderSpr, 2, 2);
                    }
                    if (cutTimer < SHREDDER_JUMP_FRAMES) {
                        u16 t = cutTimer;
                        s16 sx = SHREDDER_GRAB_X;
                        s16 sy = SHREDDER_FEET_Y - SHREDDER_FRAME_H;
                        s16 ex = SHREDDER_JUMP_X_END;
                        s16 ey = SHREDDER_JUMP_Y_END;
                        s16 px = sx + ((s16)(ex - sx) * t) / SHREDDER_JUMP_FRAMES;
                        s16 py = sy + ((s16)(ey - sy) * t) / SHREDDER_JUMP_FRAMES;
                        // Ápice del arco: sube más en la mitad del vuelo (la
                        // parábola t*(N-t) vale 0 en los extremos y máximo en t=N/2).
                        s16 arc = (SHREDDER_ARC_HEIGHT * (s16)t * (s16)(SHREDDER_JUMP_FRAMES - t))
                                  / ((SHREDDER_JUMP_FRAMES * SHREDDER_JUMP_FRAMES) / 4);
                        py -= arc;
                        shredderX = px;
                        shredderY = py;
                        if (shredderSpr)
                            SPR_setPosition(shredderSpr, px - cameraX, py);
                        if (t == SHREDDER_GLASS_T)    // (01/11) rompe la ventana
                            XGM2_playPCMEx(window_broken_sfx, sizeof(window_broken_sfx),
                                           SOUND_PCM_CH3, 14, TRUE, FALSE);
                        cutTimer++;
                        // Fade a negro cuando el sprite está a 3 tiles del extremo:
                        // el sprite sigue saliendo por la ventana mientras la
                        // pantalla se funde, y el negro tapa la carga de la
                        // escena siguiente (sin "pop" en la transición).
                        if (!winFade && shredderX >= SHREDDER_FADE_START_X) {
                            PAL_fadeOutAll(SHREDDER_FADE_FRAMES, FALSE);
                            winFade = TRUE;
                        }
                    } else if (winFade) {
                        // El arco terminó (el sprite ya salió por la ventana):
                        // esperar a que el fade a negro se complete antes de
                        // cortar a la escena siguiente.
                        if (!PAL_isDoingFade()) {
                            cutScene = 5;
                            win = TRUE;
                        }
                    } else {
                        cutScene = 5;   // salió sin fade (fallback, no debería pasar)
                        // Marcar la victoria ANTES de salir del bucle: el
                        // `if (cutScene == 5) break;` de abajo rompe el while
                        // en el MISMO frame, así que el case 5 nunca corre.
                        win = TRUE;
                    }
                    break;
                }
                case 5:   // (no-op: la victoria se marcó en el case 4)
                    break;
            }

            // Corte de respaldo del vgm de music_ending -- ver MUSIC_ENDING_LEN
            // mas arriba (mismo problema y misma tecnica que introTick en
            // intro_arcade.c). No depende de que XGM2_setLoopNumber(0) se
            // haya aplicado bien en el punto de loop del propio driver -- es
            // una garantia adicional, no un reemplazo. La musica sigue
            // sonando en showEnding() (clearSceneEx(TRUE) no corta audio al
            // salir de aca), asi que el mismo chequeo se repite alla.
            if (XGM2_isPlaying() && XGM2_getElapsed() >= MUSIC_ENDING_LEN)
                XGM2_stop();

            if (cutScene == 5)
                break;
        }

        // 5. Enemigos: separación + IA.
        enemySetScreenWalls(cameraX >= LEVEL2_CAM_MAX_X || (cameraLockX >= 0 && cameraX >= cameraLockX));   // (12/11)
        separateEnemies(enemies, MAX_ENEMIES);
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].state == ENEMY_STATE_INACTIVE) continue;
            setEnemyCamera(&enemies[i], cameraX);
            updateEnemyN(&enemies[i], pls, nPl);
        }

        // 5b. Shurikens: actualizar posición, auto-destrucción off-screen.
        shurikenUpdate(cameraX);

        // 5c. Rocksteady (jefe de la fase 2).
        rocksteadyUpdateN(&boss, cameraX, pls, nPl);

        // DUCK del tema del jefe mientras suena su GRITO DE MUERTE (14/09). El
        // wav dura 101 frames y los primeros 42 (los de la anim de muerte)
        // competirian con music_boss a volumen pleno; despues de eso la
        // cutscene corta la musica sola (XGM2_stop en cutScene 1). Mismo
        // criterio que el taunt del principio: una voz no se gana subiendo el
        // PCM, se gana bajando los FM (mismo criterio de mezcla que en audio.res).
        if (boss.state == ROCKSTEADY_DEAD && bossMusicVol > VOL_MUSIC_BOSS_DUCK) {
            bossMusicVol = VOL_MUSIC_BOSS_DUCK;
            XGM2_setFMVolume(musicScaleVol(VOL_MUSIC_BOSS_DUCK));   // (11/12) volumen de OPTIONS
            XGM2_setPSGVolume(musicScaleVol(VOL_MUSIC_BOSS_DUCK));
        }

        // 5d. Balas del disparo del jefe.
        rocksteadyBulletUpdate(cameraX);

        // 5e. Flash de paleta por HP bajo de Rocksteady: alterna entre la paleta
        //     normal y la "quemada" cada ROCKSTEADY_FLASH_TICKS frames (más
        //     rápido cuando queda <= ROCKSTEADY_FLASH_CRIT_HP). Fuera del umbral
        //     o con el jefe muerto, restaura la paleta normal.
        if (boss.state != ROCKSTEADY_INACTIVE && boss.state != ROCKSTEADY_GONE &&
            boss.hp > 0) {
            u8 interval = (boss.hp <= ROCKSTEADY_FLASH_CRIT_HP)
                        ? ROCKSTEADY_FLASH_CRIT_TICKS
                        : ((boss.hp <= ROCKSTEADY_FLASH_HP) ? ROCKSTEADY_FLASH_TICKS : 0);
            if (interval > 0) {
                if (bossFlashTick > 0) bossFlashTick--;
                if (bossFlashTick == 0) {
                    bossFlashTick = interval;
                    bossFlashOn ^= 1;
                    PAL_setPalette(PAL3, bossFlashOn ? flashPal : bossPal, DMA_QUEUE);
                }
            } else if (bossFlashOn) {
                bossFlashOn = 0;
                PAL_setPalette(PAL3, bossPal, DMA_QUEUE);
            }
        } else if (bossFlashOn) {
            bossFlashOn = 0;
            PAL_setPalette(PAL3, bossPal, DMA_QUEUE);
        }

        // 6. Colisiones: ataque del jugador → enemigos.
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            if (!enemyCanBeHit(&enemies[i])) continue;

            s16 ex = getEnemyCenterX(&enemies[i]);
            s16 ey = getEnemyCenterY(&enemies[i]);

            // Hurtbox del cuerpo (ver el mismo bloque del nivel 1).
            bool    knock = FALSE;   // (13/11) patada voladora: derriba
            s16     dmg      = 0;
            Player* attacker = NULL;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerAttackHitsEnemy(pls[k], &enemies[i])) continue;   // (02/10) hurtbox por tipo
                dmg = enemyPlayerDamage(&enemies[i], pls[k], &knock); attacker = pls[k];
                break;
            }

            if (dmg > 0) {
                damageEnemy(&enemies[i], dmg);          // (16/10) suena hit_foot adentro
                if (knock && enemies[i].state == ENEMY_STATE_HURT) enemyKnockdown(&enemies[i], attacker);   // (13/11)
                if (attacker && enemies[i].state == ENEMY_STATE_DEAD) {
                    // (08/11) sin sfxBoom: la explosion suena al caer (enemyDeathPush)
                    addPlayerScore(attacker, 1);
                    // (27/09) El golpe que lo mata lo lanza (ver ENEMY_DEATH_PUSH).
                    enemyDeathPush(&enemies[i], (s16)(attacker->x + PLAYER_SPRITE_W / 2),
                                   getPlayerDir(attacker), isPlayerSpecialAttack(attacker));
                }
            }
        }

        // 6-boss. Colisiones: ataque del jugador → Rocksteady.
        // Normal −1 barra, patada en salto −ROCKSTEADY_JUMPKICK_DMG, especial
        // −ROCKSTEADY_SPECIAL_DMG. Golpear con la
        // patada voladora suena el "pum" (igual que contra los foot soldiers).
        // MISMA geometría box-vs-box que contra los soldiers: la caja del
        // ataque se SOLAPA con la hurtbox del cuerpo del jefe
        // (ROCKSTEADY_BODY_HALF_W). Sin casos por facing: antes un punto de
        // impacto "hundido" según hacia dónde miraba el jefe hacía que por
        // la espalda ningún golpe conectara y de frente se pegara desde más
        // lejos del contacto real (y asimétrico según el lado de ataque).
        if (rocksteadyCanBeHit(&boss)) {
            s16     bcx   = rocksteadyGetCenterX(&boss);
            s16     by    = rocksteadyGetCenterY(&boss);
            s16     bdmg = 0;
            Player* batt = NULL;
            if (playerAttackHitsBoss(&p1, bcx, by, ROCKSTEADY_BODY_HALF_W,
                                     ROCKSTEADY_BODY_H, RS_HIT_DY_UP, RS_HIT_DY_DOWN)) {
                bdmg = isPlayerSpecialAttack(&p1) ? ROCKSTEADY_SPECIAL_DMG
                     : (isPlayerJumpKicking(&p1) ? ROCKSTEADY_JUMPKICK_DMG : 1);
                batt = &p1;
            } else {
                for (u8 k = 1; k < nPl; k++) {
                    if (!playerAttackHitsBoss(pls[k], bcx, by, ROCKSTEADY_BODY_HALF_W,
                                              ROCKSTEADY_BODY_H, RS_HIT_DY_UP, RS_HIT_DY_DOWN)) continue;
                    bdmg = isPlayerSpecialAttack(pls[k]) ? ROCKSTEADY_SPECIAL_DMG
                         : (isPlayerJumpKicking(pls[k]) ? ROCKSTEADY_JUMPKICK_DMG : 1);
                    batt = pls[k];
                    break;
                }
            }
            if (bdmg > 0) {
                rocksteadyDamage(&boss, bdmg);
                // Golpe al jefe: "pum" propio de Rocksteady (distinto del de los
                // foot soldiers, que usa hit_turtles).
                XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                if (batt && isPlayerJumpKicking(batt))
                    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                if (batt && boss.state == ROCKSTEADY_DEAD)
                    addPlayerScore(batt, 10);   // baja del jefe final
            }
        }

        // 6b. Colisiones: ataques de los foot soldiers → jugadores.
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &enemies[i];
            if (e->state != ENEMY_STATE_ATTACK) continue;

            // El swing es UNO: pega al primer jugador alcanzado y se consume.
            for (u8 k = 0; k < nPl; k++) {
                if (!enemyCanHitPlayer(e, pls[k])) continue;   // (15/10)
                if (!enemyTryHitPlayerBox(e, getPlayerHurtX(pls[k]), getPlayerY(pls[k]),
                                          PLAYER_BODY_HALF_W)) continue;
                enemyHitPlayerSfx(e);   // (15/12) hit_turtles, o la cuchillada del arcade
                enemyDamagePlayer(e, pls[k]);
                break;
            }
        }

        // 6c. Shurikens → ataque del jugador (rompe proyectiles) y → jugadores.
        {
            for (u8 k = 0; k < nPl; k++) {
                if (shurikenBreakByPlayerAttack(pls[k]))   // (08/12) romper en el aire: el golpe de los robots del latigo
                    XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            }
        }
        {
            s16 hitX = 0;
            for (u8 k = 0; k < nPl; k++) {
                if (!playerCanBeHit(pls[k])) continue;
                if (!shurikenCheckHitPlayer(getPlayerWorldX(pls[k]), getPlayerY(pls[k]), &hitX)) continue;
                shurikenHitPlayerSfx();   // (15/12) hit_turtles, o la cuchillada del arcade si es el cuchillo
                if (shurikenLastHitLight()) damagePlayerLight(pls[k], hitX);   // (01/11) shuriken y cuchillo: reaccion liviana
                else                        damagePlayer(pls[k], hitX);
            }
        }

        // 6c-bis. Balas del jefe → impacto contra los jugadores.
        {
            s16 hitX = 0;
            // playerCanBeHitAir y no playerCanBeHit (14/09): la bala YA filtra
            // por altura, y el tiro hacia arriba existe justamente para pegarle
            // al que salta. Con la regla general ("saltando no te pegan") el
            // antiaereo no podia conectar NUNCA.
            for (u8 k = 0; k < nPl; k++) {
                if (!playerCanBeHitAir(pls[k])) continue;
                if (!rocksteadyBulletCheckHitPlayer(getPlayerWorldX(pls[k]), getPlayerY(pls[k]),
                                                   getPlayerJumpZ(pls[k]), &hitX)) continue;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                playerHitProjectile(pls[k], hitX, ROCKSTEADY_BULLET_DMG);
            }
        }

        // 6d. HUD: refrescar barra de vida, vidas y puntaje.
        // --- Entrada del P2 en plena partida (17/09) -----------------------
        // Con un solo jugador, su marco muestra "PUSH START" y el joystick
        // 2 puede sumarse eligiendo una tortuga distinta a la del P1. El nivel
        // NO se pausa: sigue corriendo mientras elige (ver p2JoinPoll).
        if (nPl == 1) {
            u8 ch2 = p2JoinPoll(hudPlayerCol(1));
            if (ch2 != 0xFF) {
                personaje2Seleccionado = ch2;
                cantidadJugadores      = 2;
                initPlayer(&p2, ch2, playerJoy(1), PAL1,
                           (s16)(getPlayerWorldX(&p1) - 48), getPlayerY(&p1));
                setPlayerRightBound(&p2, SCREEN_PIXEL_WIDTH - PLAYER_SPRITE_W);
                hudPlayerInit(&huds[1], &p2, hudPlayerCol(1),
                              (u16)(hudVramFree + HUD_VRAM_PER_PLAYER));
                nPl          = 2;
                dosJugadores = TRUE;
                resetEnemyAI(2);
            }
        }

        for (u8 k = 0; k < nPl; k++) hudPlayerUpdate(&huds[k]);

        // 6d-bis. April (rehén): quieta, y cada 3-4 s hace su animacion
        // (balanceo + bobbing suave de "respirando") durante APRIL_ANIM_TICKS.
        {
            s16 bob = 0;
            if (aprilPlaying) {
                bob = (s16)((aprilTimer >> 3) & 7);
                if (bob > 3) bob = 7 - bob;
                if (++aprilTimer >= APRIL_ANIM_TICKS) {
                    aprilPlaying = FALSE;
                    bob = 0;
                    if (aprilSpr) { SPR_setAutoAnimation(aprilSpr, FALSE); SPR_setFrame(aprilSpr, 0); }
                    aprilTimer = (u16)(aprilFps * 3 + (random() % aprilFps));   // proxima en 3-4 s
                }
            } else if (aprilTimer > 0 && --aprilTimer == 0) {
                aprilPlaying = TRUE;
                aprilTimer = 0;
                if (aprilSpr) { SPR_setFrame(aprilSpr, 0); SPR_setAutoAnimation(aprilSpr, TRUE); }
            }
            if (aprilSpr)
                SPR_setPosition(aprilSpr, APRIL_WORLD_X - cameraX,
                                APRIL_LANE_Y - APRIL_FOOT_OFFSET + bob - 2);
        }

        // 6e. Continues: igual que en el nivel 1 (marco con "CONTINUE?" y
        //     cuenta regresiva). NO aplica durante la cutscene de victoria
        //     (la tortuga está congelada observando y no puede morir) ni
        //     mientras el jefe ya está muriendo/murió (un KO simultáneo del
        //     jugador en la misma frame en que muere el jefe no debe
        //     convertir la victoria en un game over).
        bool bossDown = (boss.state == ROCKSTEADY_DEAD ||
                         boss.state == ROCKSTEADY_GONE);
        if (cutScene == 0 && !bossDown) {
            if (continueStepAll(conts, pls, huds, nPl, fps))
                break;
        }

        // 7. Scroll del fondo. Durante la emergencia de la cápsula (stage 1) se
        //    suma un temblor horizontal al scroll y a la X de la cápsula (es un
        //    sprite, no scrollea sola): el HUD y la cámara de juego NO tiemblan.
        s16 dispCam = cameraX;
        s16 capsX   = CAPSULA_SCREEN_X;
        if (phase == 3 && (bossStage <= 1 || (bossStage == 2 && bossTimer < CAPSULA_SHAKE_END))) {
            s16 shake = capsuleShake((u16)(capShakeT++));
            dispCam += shake;
            // OJO (29/08): iba "capsX += shake" -- signo al reves. El scroll
            // de fondo se escribe como -cameraX (bgUpdate2/fireUpdate/
            // smokeUpdate), asi que un punto fijo del MUNDO se mueve en
            // pantalla en la direccion CONTRARIA a "dispCam" (si dispCam
            // sube, el fondo se corre a la izquierda). La capsula es un
            // sprite posicionado en coordenadas de PANTALLA directas: para
            // que tiemble EN EL MISMO SENTIDO que el fondo/humo/fuego (y no
            // se desalinee de la mascara de prioridad del humo del techo,
            // que tapa su mitad superior -- ver smokeInit) hay que restar el
            // temblor, no sumarlo. Con el signo viejo, cápsula y fondo se
            // movían en sentidos OPUESTOS cada frame durante el temblor (hasta
            // 1.5x la amplitud de desfasaje relativo, por el parallax 1/2 del
            // humo/fuego), lo que hacía que la máscara de prioridad tapara una
            // porción variable e impredecible de la cápsula frame a frame --
            // el parpadeo/transparencia reportado. Bug real encontrado 29/08
            // tras descartar fragmentación de VRAM y el límite de 80 sprites
            // de hardware (el contador en pantalla confirmó solo 5-7 sprites
            // activos, muy lejos del límite).
            capsX -= shake;
        }
        if (capsulaSpr) {
            capsUpdate(capsulaSpr);
            SPR_setPosition(capsulaSpr, capsX, CAPSULA_SCREEN_Y);
        }
        bgUpdate2(dispCam);

        // 8. Animar el fuego del primer plano + su scroll de parallax.
        fireUpdate(dispCam);

        // 8b. Animar el humo del techo + su scroll de parallax.
        smokeUpdate(dispCam);

        if (cutScene == 0) playerBadgeUpdate(pls, nPl, cameraX, 0);   // (12/11)
        cpuMeterTick(BG_A);   // (25/11) medidor de CPU de la build de testers
        SPR_update();
        SYS_doVBlankProcess();
    }

    // Liberar shurikens y balas activos (evita que queden volando en la cutscene).
    rocksteadyBulletReleaseAll();
    shurikenReleaseAll();

    // Restaurar el motor de sprites al presupuesto global de 752 tiles (este
    // nivel lo subió a 852 para la cápsula del taladro del jefe). SPR_initEx
    // libera los sprites que quedaran vivos.
    SPR_initEx(752);

    // Restaurar atributos de texto por defecto para el resto de las escenas
    // (el HUD los dejó en prioridad alta / PAL3).
    VDP_setTextPriority(0);
    VDP_setTextPalette(PAL0);

    // Secuencia de salida (victoria): fundido y a la cutscene final (Shredder
    // se lleva a April).
    if (win) {
        // Victoria: guardar vidas/puntaje persistentes (por si se rejuega o hay
        // más niveles; el estado se resetea en la selección de personajes).
        playerPersistSave(&p1);
        for (u8 k = 1; k < nPl; k++) playerPersistSave(pls[k]);

        // Si la cutscene ya fundió a negro (fade del final en el vuelo), la
        // pantalla ya está en negro: no volver a fadear.
        if (!winFade) {
            PAL_fadeOutAll(30, FALSE);
            while (PAL_isDoingFade()) SYS_doVBlankProcess();
        }

        hurryRelease();
        clearSceneEx(TRUE);
        return SCENE_ENDING;
    }

    hurryRelease();
    clearScene();
    return (jump != PAUSE_NO_JUMP) ? jump : SCENE_GAME_OVER;
}

// ---------------------------------------------------------------------------
// Cutscene final — Shredder rapta a April (imagen combinada de 2 planos)
// ---------------------------------------------------------------------------
// BG_B_final = fondo (plano BG_B, su paleta en PAL0); BG_A_final = ENCIMA
// (plano BG_A, su paleta en PAL1, índice 0 transparente). Juntas forman una
// imagen de ~32 colores. Entre las dos suman ~1000 tiles, así que se LIBERA la
// VRAM de sprites (SPR_end) mientras se muestran y se restaura antes de volver.
// Permanece ~5 s y reinicia el juego (vuelve al logo de SEGA).
// (16/10) ARTE NUEVO: las tortugas ya no estan dibujadas en el BG_A: son
// SPRITES en PAL2 (una paleta mas) y se muestran solo las de los jugadores.
// Posicion en pantalla de cada una (esquina de su celda de 64x64), medida en
// la captura de Gustavo. Indice = tortuga (0 Leo, 1 Mike, 2 Don, 3 Raph).
static const s16 ENDING_TURTLE_X[4] = { 227,  55, 153,  83 };
static const s16 ENDING_TURTLE_Y[4] = {  39,  71,  13,  12 };
#define ENDING_SPR_TILES  256   // 4 tortugas x 64 tiles (8x8)

// (16/10) FUEGO Y HUMO ANIMADOS por paleta en background.png (PAL0). Dos
// rampas que giran cada ENDING_FIRE_TICKS frames:
//   llamas: 7 (255,198,0) 8 (255,156,0) 9 (255,148,74) 10 (255,107,0)
//   brasas/humo: 11 (181,90,0) 12 (165,107,0) 13 (132,0,0)
// Quedan afuera el 14 (99,0,0), que tambien dibuja los bordes del edificio,
// y los ladrillos (4..6).
#define ENDING_FIRE_TICKS   6
static const u8 endingFireA[] = { 7, 8, 9, 10 };
static const u8 endingFireB[] = { 11, 12, 13 };

static void endingFireStep(u16 step) {
    const u16* base = bg_b_final.palette->data;
    u16 c[16];
    for (u16 i = 0; i < 16; i++) c[i] = base[i];
    for (u16 i = 0; i < sizeof(endingFireA); i++)
        c[endingFireA[i]] = base[endingFireA[(i + step) % sizeof(endingFireA)]];
    for (u16 i = 0; i < sizeof(endingFireB); i++)
        c[endingFireB[i]] = base[endingFireB[(i + step) % sizeof(endingFireB)]];
    PAL_setColors(7, &c[7], 7, DMA_QUEUE);     // CRAM 7..13 (PAL0)
}

SceneId showEnding() {
    clearSceneEx(TRUE);               // limpiar sin cortar la música (viene de cutScene 4)
    SPR_end();                       // libera la VRAM de sprites...
    // ...y la vuelve a armar chica: solo las tortugas (arriba de la VRAM, debajo
    // de la fuente; los dos planos ocupan ~1000 tiles desde abajo).
    SPR_initEx(ENDING_SPR_TILES);

    VDP_setBackgroundColor(0);

    // Se cargan las DOS imágenes con las PALETAS EN NEGRO (clearScene ya las
    // dejó así tras el fade). Como forman UNA sola imagen, no hay que dejar ver
    // el estado intermedio: mientras la paleta esté en negro no se ve nada,
    // aunque el DMA/descompresión de BG_A tarde un poco más que el de BG_B.
    VDP_drawImageEx(BG_B, &bg_b_final,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    // BG_A_final ENCIMA (plano BG_A, PAL1). Sus tiles van después de los del
    // fondo; el índice 0 (transparente) deja ver el fondo.
    u16 aInd = TILE_USER_INDEX + bg_b_final.tileset->numTile;
    VDP_drawImageEx(BG_A, &bg_a_final,
                    TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, aInd),
                    0, 0, FALSE, TRUE);

    // Las tortugas de los jugadores (sin repetir), en PAL2. Con la paleta en
    // negro no se ven hasta el fade-in.
    Sprite* turtleSpr[4] = { NULL, NULL, NULL, NULL };
    {
        u8 chars[4];
        u8 n = 0;
        chars[n++] = personajeSeleccionado & 3;
        if (cantidadJugadores >= 2) chars[n++] = personaje2Seleccionado & 3;
        u8 shown = 0;   // mascara de tortugas ya puestas
        for (u8 i = 0; i < n; i++) {
            u8 c = chars[i];
            if (shown & (1 << c)) continue;
            shown |= (u8)(1 << c);
            Sprite* sp = SPR_addSprite(&final_turtles, ENDING_TURTLE_X[c], ENDING_TURTLE_Y[c],
                                       TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
            if (!sp) continue;
            SPR_setAutoAnimation(sp, FALSE);
            SPR_setAnimAndFrame(sp, 0, c);
            turtleSpr[c] = sp;
        }
        SPR_update();
    }

    // Con las DOS ya cargadas, recién ahí se REVELA la imagen completa de una,
    // con un fade-in conjunto de las paletas (PAL0 = fondo, PAL1 = overlay,
    // PAL2 = tortugas). Así nunca se ve "BG_B sola" antes de que entre BG_A.
    u16 combinedPal[48];
    for (u16 i = 0; i < 16; i++) {
        combinedPal[i]      = bg_b_final.palette->data[i];
        combinedPal[16 + i] = bg_a_final.palette->data[i];
        combinedPal[32 + i] = final_turtles.palette->data[i];
    }
    PAL_fadeIn(0, 47, combinedPal, 20, FALSE);   // ~0.33s, las tres paletas juntas

    // Esperar a que la imagen esté COMPLETAMENTE visible (el fade corre por
    // VBlank) antes de contar el retraso de la risa.
    while (PAL_isDoingFade()) {
        // Corte de respaldo de music_ending (ver MUSIC_ENDING_LEN) -- viene
        // sonando desde la cutscene de showScene12, clearSceneEx(TRUE) no la
        // cortó al entrar acá.
        if (XGM2_isPlaying() && XGM2_getElapsed() >= MUSIC_ENDING_LEN)
            XGM2_stop();
        SYS_doVBlankProcess();
    }

    // (03/11) La escena dura lo que el vgm (music_ending, "April is Kidnapped"):
    // se sale cuando el tema termina (corte de MUSIC_ENDING_LEN mas abajo) o con
    // START. Tope de seguridad de 12 s; si la musica ya no suena al entrar, se
    // queda ~3 s como antes. La risa de Shredder arranca ~0,5 s despues de verse
    // la imagen.
    const u16 fpsEnd = IS_PAL_SYSTEM ? 50 : 60;
    bool musicOn   = XGM2_isPlaying();
    u16 timer      = (u16)(fpsEnd * (musicOn ? 12 : 3));
    u16 laughDelay = 30;   // ~0.5s después de verse la imagen (reducido 1s)
    bool laughed   = FALSE;
    u16  fireTick  = 0, fireStep = 0;
    while (timer > 0) {
        timer--;
        if (++fireTick >= ENDING_FIRE_TICKS) {   // fuego y humo (ver endingFireStep)
            fireTick = 0;
            endingFireStep(++fireStep);
        }
        if (!laughed) {
            if (laughDelay > 0) laughDelay--;
            else {
                XGM2_playPCMEx(shredder_laugh_sfx, sizeof(shredder_laugh_sfx),
                               SOUND_PCM_CH2, 10, TRUE, FALSE);
                laughed = TRUE;
            }
        }
        // Corte de respaldo de music_ending (ver MUSIC_ENDING_LEN): que
        // solo se escuche una vez, aunque este hold + la cutscene previa de
        // showScene12 sumen más que la duración del tema.
        if (XGM2_isPlaying() && XGM2_getElapsed() >= MUSIC_ENDING_LEN)
            XGM2_stop();
        if (musicOn && !XGM2_isPlaying()) break;     // (03/11) termino el vgm
        if (JOY_readJoypad(JOY_1) & BUTTON_START) break;
        SPR_update();
        SYS_doVBlankProcess();
    }

    XGM2_setLoopNumber(-1);   // restaurar loop infinito para la siguiente escena
    for (u8 c = 0; c < 4; c++)
        if (turtleSpr[c]) SPR_releaseSprite(turtleSpr[c]);
    SPR_end();
    SPR_initEx(600);                 // restaurar el motor de sprites (lo usan las escenas siguientes)
    clearScene();
    // La persecución sigue: de acá se encadena el título de la Scene 2 y
    // después el nivel de la calle (antes esto reiniciaba el juego).
    return SCENE_2_1_TITLE;
}

// ---------------------------------------------------------------------------
// 9. Game Over — cartel con la paleta rotando + jingle (gameover.c), luego las
//    iniciales y el reinicio. Dentro de un nivel el cartel sale antes, en
//    continueStepAll; aca solo se muestra el de despues de los creditos.
// ---------------------------------------------------------------------------
SceneId showGameOver() {
    // (02/11) Si el cartel ya salio dentro del nivel (todos fuera: fundido,
    // jingle y cartel, gameover.c) la pantalla ya esta limpia y en negro: directo
    // a las iniciales. Si no (despues de los creditos), se muestra aca.
    if (gameOverTakeShown())
        return SCENE_HISCORE_ENTRY;

    clearScene();
    gameOverScreen();
    clearScene();
    // (20/10) Antes de reiniciar: iniciales de los que entran en el top 10 y
    // la tabla "BEST 10 PLAYERS" (hiscore.c).
    return SCENE_HISCORE_ENTRY;
}

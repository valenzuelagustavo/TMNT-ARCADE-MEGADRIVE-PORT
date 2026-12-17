#ifndef _SCENES_H_
#define _SCENES_H_

#include <genesis.h>
#include "resources.h"
#include "build_config.h"  // (07/12) TMNT_LITE / TMNT_FULL (INTRO_TITLE_PCM, escenas que LITE saltea)
#include "music_ids.h"      // (28/11) music_<tema>: punteros dentro del paquete XGM2 music_pack (tools/gen_music_pack.py)

// Definición de ID de cada escena para la máquina de estados
typedef enum {
    SCENE_SEGA,
    SCENE_KONAMI,
    SCENE_POWERED,      // (26/11) "POWERED BY:" + logo animado de SGDK, despues del logo de Konami
    SCENE_SGDK,
    SCENE_CREDITS,      // Creditos: reconocimiento al adaptador musical
    SCENE_INTRO_ARCADE,
    SCENE_VRAM_CLEAR,   // Buffer: borrado total de VRAM entre la intro y los menus
    SCENE_PLAYER_SELECT,
    SCENE_PROFILES,     // Modo atracto: perfil de una tortuga al azar (30s sin tocar nada)
    SCENE_OPTIONS,      // Opciones (10/10): GAME LEVEL, PLAYER REST, CONTINUE, CONTROL PAD, SOUND TEST, EXIT
    SCENE_MODE_SELECT,  // (03/11) MEGA / ARCADE, entre la cantidad de players y la seleccion de personaje
    SCENE_CHAR_SELECT,
    SCENE_CINEMATIC_FIRE,
    // Nomenclatura del ARCADE, no del orden interno: la "Scene 1" del arcade
    // son DOS niveles (1-1 la calle en llamas, 1-2 el pasillo/sala de April),
    // y la "Scene 2" es la calle a la que se sale persiguiendo a Shredder.
    SCENE_1_1_TITLE,    // "SCENE 1 / FIRE! WE GOTTA GET APRIL OUT!!"
    SCENE_1_1,          // Nivel 1-1: la calle en llamas
    SCENE_1_2,          // Nivel 1-2: pasillo en llamas, sala cerrada (Rocksteady)
    SCENE_ENDING,       // Cutscene: Shredder rapta a April y sale por la ventana
    SCENE_2_1_TITLE,    // "SCENE 2 / C'MON, AFTER THAT SHREDDER CREEP!!"
    // (18/10) ORDEN DEL ARCADE + los dos niveles del port de NES. Los IDs de
    // los niveles quedan con su numero INTERNO de siempre (el modulo levelN_1.c
    // que los dibuja); lo que cambio es el recorrido y los titulos:
    //   SCENE 2:  2-1 = SCENE_2_1 (la calle)      2-2 = SCENE_3_1 (la cloaca)
    //   SCENE 3:  3-1 = SCENE_SNOW (NES, falta)   3-2 = SCENE_4_1 (el garage)
    //   SCENE 4:  4-1 = SCENE_5_1 (la autopista)  4-2 = SCENE_6_1 (el skate)
    //   SCENE 5:  5-1 = SCENE_7_1 (la fabrica)    5-2 = SCENE_DOJO (NES, falta)
    //   SCENE 6:  6-1 = SCENE_8_1 (Technodrome)   6-2 = SCENE_9_1 (Krang y Shredder)
    // Entre los dos niveles de una SCENE no hay titulo. Los SCENE_CUT_* son
    // las pantallas intermedias; mientras no llegue su arte son una pantalla
    // provisoria con texto (showPendingScreen, scenes.c).
    SCENE_2_1,          // Nivel 2-1: la calle (recorrido en L)
    SCENE_3_1,          // Nivel 2-2: la cloaca (sewer)
    SCENE_CUT_SHREDDER_APRIL, // Shredder con April raptada y un enemigo al costado
    SCENE_S3_TITLE,     // "SCENE 3 / LET'S MELT SNOW AND REBUILD N.Y. CITY"
    SCENE_SNOW,         // Nivel 3-1: Snow in N.Y. (del port de NES; provisorio)
    SCENE_CUT_CITY,     // La ciudad vuelve a la normalidad
    SCENE_4_1,          // Nivel 3-2: el estacionamiento (garage), jefe Bebop
    SCENE_CUT_KISS,     // (30/10) Despues del garage: April besa a la tortuga ("I owe you one")
    SCENE_S4_TITLE,     // "SCENE 4 / LET'S GET TO THAT SECRET FACTORY!!"
    SCENE_5_1,          // Nivel 4-1: la autopista (freeway)
    SCENE_CUT_SKATE,    // (23/11) Mega Mode: tras el jefe Mouser, las 4 tortugas en patineta (cut_scenes.c)
    SCENE_6_1,          // Nivel 4-2: el skate
    SCENE_CUT_VAN,      // Descarrila la camioneta de las tortugas
    SCENE_S5_TITLE,     // "SCENE 5 / C'MON, LET'S BUST THIS JOINT!!"
    SCENE_7_1,          // Nivel 5-1: la fabrica, jefe Granitor
    SCENE_CUT_SPLINTER, // Splinter en primer plano hablando
    SCENE_DOJO,         // Nivel 5-2: el dojo (del port de NES; provisorio)
    SCENE_CUT_TECHNODROME, // El Technodrome y las tortugas saltando hacia el
    SCENE_S6_TITLE,     // "SCENE 6 / WE GOTTA FIND OUT THE TECHNODROME!!"
    SCENE_8_1,          // Nivel 6-1: el Technodrome (ascensor), jefe Traag
    SCENE_9_1,          // Nivel 6-2: la sala del portal, Krang y Shredder
    SCENE_EPILOGUE,     // (18/10) Texto del epilogo (ending.c)
    SCENE_STAFF_CREDITS,// (18/10) Creditos con los cuadros de las tortugas (ending.c)
    SCENE_GAME_OVER,
    SCENE_HISCORE_ENTRY,// (20/10) carga de iniciales (hiscore.c)
    SCENE_HISCORE_BOARD,// (20/10) "BEST 10 PLAYERS"
    SCENE_DEMO,         // (10/12) modo atracto: un nivel al azar jugado por la CPU (demo.c), antes de los perfiles
    SCENE_LANGUAGE      // (16/12) seleccion de idioma (lang_select.c), solo TMNT_MULTILANG: despues del logo de SEGA
} SceneId;

// (03/11) MODO DE JUEGO (pantalla showModeSelect, scenes.c).
//   MEGA   = el recorrido completo tal cual esta (con los niveles nuevos del port de NES) y la
//            dificultad NORMAL.
//   ARCADE = el recorrido del arcade: se saltean Central Park, la cutscene de la ciudad y el dojo,
//            y la dificultad es la ARCADE (la que antes se elegia en OPCIONES).
#define GAME_MODE_MEGA    0
#define GAME_MODE_ARCADE  1
extern u8 gameMode;
// Aplica el modo al recorrido: devuelve a donde hay que ir en lugar de 's' (o 's' mismo).
SceneId gameModeSkip(SceneId s);

// (18/11) PRUEBA: la intro CANTADA del arcade (res/music/title.wav -> intro_title_pcm, PCM
// 8 bit 13,3 kHz, ~12,6 s; tools/gen_title_pcm.py) suena en lugar del vgm "Opening Demo"
// en sus DOS lugares: la intro (intro_arcade.c, CH2) y la cinematica "Fire!!" + titulo de
// la Scene 1 (cinematic_fire.c / showScene11Title, CH3 porque CH2 lleva las voces).
// 0 = el vgm de siempre.
#if TMNT_SLIM
#define INTRO_TITLE_PCM 0   // (07/12) LITE y (12/12) MEGA5: sin la intro cantada; suena el vgm "Opening Demo" (music_intro_arcade, ver tools/gen_lite_res.py)
#else
#define INTRO_TITLE_PCM 1   // (29/11) PRUEBA 3: activo, ahora a 6650 Hz (halfRate). 0 = vgm + voces sueltas (INTRO_VOICE en intro_arcade.c)
#endif
#define INTRO_TITLE_PCM_CINE_CH  SOUND_PCM_CH3

// Prototipos de las funciones de cada escena
SceneId showSegaIntro();
SceneId showLanguageSelect(void);   // (16/12) lang_select.c
SceneId showKonamiIntro();
SceneId showPoweredByIntro();
SceneId showSGDKIntro();
SceneId showCredits();
SceneId showArcadeIntro();
SceneId showVramClear();
SceneId showPlayerSelect();
SceneId showProfiles();
SceneId showModeSelect();
SceneId showOptions();
SceneId showCharSelect();
SceneId showFireCinematic();
SceneId showScene11Title();
SceneId showScene11();
SceneId showScene12();
SceneId showEnding();
SceneId showScene21Title();
SceneId showScene21();
SceneId showScene31();
SceneId showScene41();
SceneId showScene51();
SceneId showScene61();
SceneId showScene71();
SceneId showScene81();
SceneId showScene91();
SceneId showSceneDojo();   // (04/11) 5-2 el dojo (level_dojo.c)
SceneId showSceneSnow();   // (21/10) 3-1 Central Park con nieve (level_snow.c)
// (18/10) Recorrido nuevo: titulos de SCENE 3..6 y pantallas intermedias /
// niveles que todavia no existen (scenes.c), epilogo y creditos (ending.c).
SceneId showSceneS3Title();
SceneId showSceneS4Title();
SceneId showSceneS5Title();
SceneId showSceneS6Title();
SceneId showPendingScene(SceneId id);
SceneId showCutKiss(void);  // (30/10) April besa a la tortuga tras el garage (cut_scenes.c)
SceneId showCutVan(void);   // (23/10) el choque de la camioneta (cut_scenes.c)
SceneId showCutShredderApril(void);   // (28/10) Rocksteady provoca, Shredder se lleva a April (cut_scenes.c)
SceneId showCutSkate(void);          // (23/11) las 4 tortugas en patineta tras el jefe Mouser (cut_scenes.c)
SceneId showCutTechnodrome(void);   // (29/10) el Technodrome y Leo: "There it is" (cut_scenes.c)
SceneId showCutCity(void);          // (07/12) la ciudad congelada se descongela y la tortuga dice "Spring is here!" (cut_scenes.c)
SceneId showCutSplinter(void);   // (27/10) Splinter: "Thank you, my turtles!" (cut_scenes.c)
SceneId showEpilogue();
SceneId showStaffCredits();
SceneId showGameOver();
SceneId showDemo(void);     // (10/12) demo del modo atracto (demo.c)
extern bool demoMode;       // (10/12) TRUE mientras se juega la demo (demo.h)

// Arranca una pista con el volumen dado (XGM2 permite regular volumen en vivo).
// Vive en scenes.c y la usan tambien los modulos de escena sueltos.
void playMusicVol(const u8* track, u16 vol);
const u8* musicLastTrack(void);          // (07/12) el ultimo tema pedido con playMusicVol

// (28/11) Arranca un tema SIN tocar volumen ni bgmEnabled: si es del paquete (music_pack) hace XGM2_load + XGM2_playTrack(indice),
// si no, XGM2_play. Usar esto (o playMusicVol) en vez de XGM2_play(music_xxx), que con los temas del paquete NO funciona.
void musicPlayTrack(const u8* track);

// (28/11) MUSICA DE VICTORIA (music_scene_clear2, ~4,2 s, sin loop). La arranca el salto de alegria con el Cowabunga
// (playerCheerStep) y reemplaza al jingle de nivel completado: el nivel ya NO lo toca ni espera, y la cutscene que
// sigue la deja terminar sola (se apaga con el fundido a negro). Solo en MEGA MODE (en Arcade no hay festejo).
//   victoryMusic       TRUE mientras suena (o puede seguir sonando) el tema de victoria
//   victoryMusicStart  lo arranca (una sola vez); fija loop 0 = una pasada
//   victoryMusicWait   espera (maxSecs tope) a que termine de sonar; para escenas sin musica propia
//   victoryMusicEnd    apaga el flag y restaura el loop (-1); clearSceneEx(FALSE) tambien lo hace
extern bool victoryMusic;
void victoryMusicStart(void);
void victoryMusicWait(u16 maxSecs);
void victoryMusicEnd(void);

// (24/11) Opcion MUSIC ON/OFF de OPTIONS (pedido de un tester): FALSE = no suena ninguna musica de fondo
// (niveles, jefes, menus, game over, tema del titulo). Los efectos y las voces siguen. playMusicVol, el jingle
// de game over, la pantalla de continue y el tema PCM del titulo la respetan; el SOUND TEST no (es explicito).
extern bool bgmEnabled;

// (11/12) La opcion MUSIC de OPTIONS pasa de ON/OFF a VOLUMEN: bgmLevel 0 (OFF) .. BGM_LEVEL_MAX (10 = como antes).
// bgmEnabled = (bgmLevel != 0), asi que todo lo que ya miraba bgmEnabled sigue igual. musicScaleVol(vol) devuelve el volumen
// FM/PSG (0..100) que pide el codigo, escalado por el nivel elegido: todo XGM2_setFMVolume/PSGVolume suelto debe pasar por ahi
// (playMusicVol ya lo hace). Los PCM (efectos, voces, el titulo cantado de la intro) NO se escalan: XGM2 no regula su volumen.
#define BGM_LEVEL_MAX 10
extern u8 bgmLevel;
u16 musicScaleVol(u16 vol);

// Función auxiliar para limpiar la pantalla entre escenas.
// keepAudio = TRUE: no detiene la música (para transiciones con música continua).
void clearSceneEx(bool keepAudio);
#define clearScene() clearSceneEx(FALSE)

#endif
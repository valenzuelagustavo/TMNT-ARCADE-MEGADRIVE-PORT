#include <genesis.h>
#include "scenes.h"
#include "hiscore.h"     // (20/10) iniciales y tabla de puntajes
#include "resources.h"
#include "build_config.h"
#include "sh_test.h"      // (04/11) prueba de Shadow/Highlight (TMNT_SH_TEST)
#include "heap_guard.h"    // (24/11) repara el fin del heap si la pila lo piso

int main()
{
    // Inicializar motor de sprites con presupuesto de VRAM ampliado.
    // El default de SPR_init() son 420 tiles: queda corto para el nivel 1
    // (2 tortugas + 4 foot soldiers de 104x104 ≈ 540 tiles en el peor caso).
    // 752 deja margen para los marcos del HUD como sprites (2x 72x32, hasta
    // 72 tiles en 2 jugadores), los retratos de tortuga (32x32, 16 tiles) y
    // la bola de hierro, sin chocar con el área de usuario (fondo ~495 +
    // fuego 64).
    SPR_initEx(752);

    // (11/11) PRESUPUESTO DE DMA POR CUADRO. SGDK arranca con 7200 bytes en NTSC (8000 en PAL) y el
    // motor de sprites demora los cuadros de animacion que no entran. En consola real el VBlank
    // tambien tiene que alcanzar para la tabla de sprites, los scrolls, las paletas y las paradas
    // del Z80 (HALT_Z80_ON_DMA): con 7200 se pasaba y salian tiles rotos / puntitos de paleta
    // (reporte de hardware, v0.5.0). En NTSC se baja a DMA_CAP_NTSC; en PAL el VBlank es el doble
    // de largo y queda el default. Ajustar si en hardware sobra o falta.
#define DMA_CAP_NTSC 6000
    if (!IS_PAL_SYSTEM) DMA_setMaxTransferSize(DMA_CAP_NTSC);

    // --- Multitap (14/09; 04/12 SACADO) -------------------------------------
    // El juego es de 1-2 jugadores: ya no se usa el TeamPlayer / Sega Tap. Ojo: NO llamar a JOY_setSupport
    // desde aca (el JOY_init de SGDK ya sondea los puertos); probado el 14/09 que revienta la consola en el
    // arranque ("LINE 1010 EMULATOR").

    bool hsBootLoaded = FALSE;         // (08/12) ver el while de abajo
    SceneId currentScene = SCENE_SEGA; // Empezamos por Sega
#if TMNT_SH_TEST
    showShTest();                      // (04/11) prueba; START sigue al arranque normal
#endif

    while (1)
    {
        heapGuardFix();                 // (24/11) en cada cambio de escena, ver heap_guard.h
        // (08/12) La tabla de puntajes se lee de la SRAM UNA SOLA VEZ, al llegar al primer menu (DEVLOG 322 / 323): con la consola ya
        // andando y sin partida de por medio; antes la primera lectura caia al terminar una partida y se colgaba en RetroArch.
        // (Leerla en main() antes de la primera escena puso la pantalla en blanco en RetroArch: DEVLOG 323.)
        if (!hsBootLoaded && currentScene == SCENE_PLAYER_SELECT) { hsBootLoaded = TRUE; hiscoreLoad(); }
        switch (currentScene)
        {
        case SCENE_SEGA:
            currentScene = showSegaIntro();
            break;
        case SCENE_KONAMI:
            currentScene = showKonamiIntro();
            break;
        case SCENE_POWERED:
            currentScene = showPoweredByIntro();
            break;
        case SCENE_SGDK:
            currentScene = showSGDKIntro();
            break;
        case SCENE_CREDITS:
            currentScene = showCredits();
            break;
        case SCENE_INTRO_ARCADE:
            currentScene = showArcadeIntro();
            break;
        case SCENE_VRAM_CLEAR:
            currentScene = showVramClear();
            break;
        case SCENE_PLAYER_SELECT:
            currentScene = showPlayerSelect();
            break;
        case SCENE_PROFILES:
            currentScene = showProfiles();
            break;
        case SCENE_OPTIONS:
            currentScene = showOptions();
            break;
        case SCENE_MODE_SELECT:             // (03/11) MEGA / ARCADE
            currentScene = showModeSelect();
            break;
        case SCENE_CHAR_SELECT:
            currentScene = showCharSelect(); // Retorna SCENE_CINEMATIC_FIRE
            break;
        case SCENE_CINEMATIC_FIRE:
            currentScene = showFireCinematic();
            break;
        case SCENE_1_1_TITLE:
            currentScene = showScene11Title();
            break;
        case SCENE_1_1:
            currentScene = showScene11();
            break;
        case SCENE_1_2:
            currentScene = showScene12();
            break;
        case SCENE_ENDING:
            currentScene = showEnding();
            break;
        case SCENE_2_1_TITLE:
            currentScene = showScene21Title();
            break;
        case SCENE_2_1:
            currentScene = showScene21();
            break;
        // (18/10) Recorrido del arcade + los niveles del port de NES (ver
        // scenes.h). Entre los dos niveles de una SCENE no hay titulo.
        case SCENE_3_1:                     // 2-2 la cloaca
            currentScene = showScene31();
            break;
        case SCENE_S3_TITLE:
            currentScene = showSceneS3Title();
            break;
        case SCENE_SNOW:                    // 3-1 Central Park (NES; 21/10 prueba del fondo)
            currentScene = showSceneSnow();
            break;
        case SCENE_4_1:                     // 3-2 el garage
            currentScene = showScene41();
            break;
        case SCENE_CUT_KISS:                // (30/10) tras el garage: April besa a la tortuga
            currentScene = showCutKiss();
            break;
        case SCENE_S4_TITLE:
            currentScene = showSceneS4Title();
            break;
        case SCENE_5_1:                     // 4-1 la autopista
            currentScene = showScene51();
            break;
        case SCENE_CUT_SKATE:               // (23/11) Mega Mode: tras el jefe Mouser
            currentScene = showCutSkate();
            break;
        case SCENE_6_1:                     // 4-2 el skate
            currentScene = showScene61();
            break;
        case SCENE_S5_TITLE:
            currentScene = showSceneS5Title();
            break;
        case SCENE_7_1:                     // 5-1 la fabrica
            currentScene = showScene71();
            break;
        case SCENE_S6_TITLE:
            currentScene = showSceneS6Title();
            break;
        case SCENE_8_1:                     // 6-1 el Technodrome
            currentScene = showScene81();
            break;
        case SCENE_9_1:                     // 6-2 Krang y Shredder
            currentScene = showScene91();
            break;
        // Pantallas intermedias y niveles que todavia no tienen arte: una
        // pantalla provisoria con texto (scenes.c, showPendingScene). Cuando
        // llegue el arte, cada una pasa a tener su propio case.
        case SCENE_CUT_CITY:                // (07/12) la ciudad se descongela: Spring is here
            currentScene = showCutCity();
            break;
        case SCENE_DOJO:                    // 5-2 (NES) (04/11) solo el fondo, sin enemigos
            currentScene = showSceneDojo();
            break;
        case SCENE_CUT_TECHNODROME:         // (29/10) antes del Technodrome
            currentScene = showCutTechnodrome();
            break;
        case SCENE_CUT_SHREDDER_APRIL:      // (28/10) tras The Sewer: Rocksteady y April
            currentScene = showCutShredderApril();
            break;
        case SCENE_CUT_VAN:                 // (23/10) ya tiene su imagen
            currentScene = showCutVan();
            break;
        case SCENE_CUT_SPLINTER:            // (27/10) Splinter habla tras la fabrica
            currentScene = showCutSplinter();
            break;
        case SCENE_EPILOGUE:
            currentScene = showEpilogue();
            break;
        case SCENE_STAFF_CREDITS:
            currentScene = showStaffCredits();
            break;
        case SCENE_GAME_OVER:
            currentScene = showGameOver();
            break;
        case SCENE_HISCORE_ENTRY:           // (20/10) iniciales y tabla
            currentScene = showHiscoreEntry();
            break;
        case SCENE_HISCORE_BOARD:
            currentScene = showHiscoreBoard();
            break;
        // ... agregar el resto de casos ...
        default:
            currentScene = SCENE_SEGA; // Por seguridad
            break;
        }

        // El bucle principal siempre debe llamar a esto
        SYS_doVBlankProcess();
    }
    return 0;
}

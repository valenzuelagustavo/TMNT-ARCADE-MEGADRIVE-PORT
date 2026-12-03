// ===========================================================================
// level9_1.c - Scene 9: la SALA DEL PORTAL, pelea final con Shredder (27/09)
// ===========================================================================
// Arte del proyecto del companero (Ray Project, lvl_8_destroyer): la sala
// (final_room.png, 512x256) con el PORTAL a la Dimension X detras
// (final_portal.png, que cicla colores como en la version de Ray).
//
// CAMARA FIJA: se ve la franja x 96..416, y 32..256 del mundo (el portal
// centrado). Sin scroll no hay nada que acomodar:
//   BG_A  la sala (PAL0), baja prioridad; el indice 0 son los huecos del
//         portal y de las dos ventanitas. Filas 0-3: el HUD encima.
//   BG_B  el portal (PAL3). Su indice 0 es un color de las rayas: el color
//         de fondo del VDP se fija a PAL3[0], asi cicla con el resto.
// PAL2 es de Krang y despues de Shredder (en la sala no hay foot soldiers).
//
// JEFES (06/10, como en el remake de PC): primero KRANG (krang.c), que cae
// del techo al rato de entrar. Al vencerlo estalla y su cabeza se escapa
// hablando; recien entonces aparece SHREDDER (shredder_boss.c) delante del
// portal, con la risa, y al lado su COPIA. Al vencer al verdadero: jingle y
// la pantalla final (18/10: el epilogo, showEpilogue en ending.c).
// (13/10) Al vencer a Shredder EXPLOTA EL TECNODROMO: cuando se esfuma, la
// sala tiembla, salen explosiones (la mediana, explosion_sprite, en PAL2) por
// toda la pantalla con flashes blancos, y al final todo se funde en blanco;
// sobre el blanco suena el jingle y despues la pantalla final.
// Musica: el tema de jefe con cada uno (se corta cuando cae Krang).
// (17/10) Cada uno con el suyo: music_vs_krang y music_vs_shredder.
// ===========================================================================

#include <genesis.h>
#include "difficulty.h"  // (20/10) vida de Krang y Shredder segun jugadores
#include "heap_guard.h"   // (30/11) heapGuardFix cada cuadro
#include "scene_players.h"   // (01/12) pool compartido de Player (fuera de la pila)
#include "scenes.h"
#include "cpu_meter.h"   // (25/11) medidor de CPU de la build de testers
#include "level9_1.h"          // final_room, final_portal (rescomp)
#include "level1.h"            // hud_font
#include "player.h"
#include "hud.h"
#include "shredder_boss.h"
#include "krang.h"             // (06/10)
#include "pause_menu.h"
#include "audio.h"
#include "boss_vo.h"           // (01/10)
#include "enemies.h"           // explosion_sprite (13/10)
#include "sfx_mix.h"
#include "player_badge.h"   // (12/11) globo "nUP" + parpadeo al empezar el nivel

#ifndef IS_PAL_SYSTEM
#define IS_PAL_SYSTEM IS_PALSYSTEM
#endif

extern u8 cantidadJugadores;

#define SCREEN_W          320
#define L9_CAM_X           96          // camara fija (mundo)
#define L9_CAM_Y           32
#define L9_COL0            (L9_CAM_X / 8)
#define L9_ROW0            (L9_CAM_Y / 8)
#define L9_LANE_T         148          // pies (mundo)
#define L9_LANE_B         248
#define L9_START_X        (L9_CAM_X + 24)
#define L9_BOSS_X         256          // delante del portal
#define L9_BOSS_Y         132          // (03/12) antes 170: nace dentro del portal (su borde de abajo ~ y 130) y baja a la lane
#define L9_BOSS_DELAY      90          // frames antes de que aparezca
// (30/11) Antes 172 (Krang es alto: no subia tanto por el HUD, y las tortugas tampoco). Feedback de testers: contra
// Krang las tortugas suben hasta el mismo tope que contra Shredder (L9_LANE_T). Krang usa el mismo tope para
// poder alcanzarlas (sus golpes toleran pocos px de lane); su cabeza puede pasar por detras del HUD.
#define L9_KRANG_LANE_T   L9_LANE_T
#define L9_CLEAR_SECS       5
#define L9_CORPSE_SECS      2           // (30/11) Shredder tirado en el piso antes de que explote el tecnodromo
#define VOL_MUSIC          80

// Ciclo de colores del portal (el de Ray): rota las rayas y titila un trio.
static const u8 portalStripe[] = { 0, 3, 6, 7, 10, 1 };
#define PORTAL_STRIPE_N 6

static void portalCycle(const u16* base, u16 tick) {
    static u16 tmp[16];
    for (u16 i = 0; i < 16; i++) tmp[i] = base[i];
    u16 sh = (u16)((tick >> 2) % PORTAL_STRIPE_N);
    for (u16 i = 0; i < PORTAL_STRIPE_N; i++)
        tmp[portalStripe[i]] = base[portalStripe[(i + sh) % PORTAL_STRIPE_N]];
    if (tick & 8) {
        u16 c = tmp[4];
        tmp[4] = tmp[2];
        tmp[2] = tmp[15];
        tmp[15] = c;
    }
    PAL_setColors(48, tmp, 16, DMA_QUEUE);
}

// camX/camY: la camara (fija; se mueve solo con el temblor del final).
static void drawPlayers(Player** pls, u8 nPl, s16 camX, s16 camY) {
    for (u8 k = 0; k < nPl; k++)
        if (pls[k]->sprite)
            playerSetSpritePos(pls[k], pls[k]->x - camX,
                            pls[k]->y - PLAYER_FOOT_OFFSET - playerDrawZ(pls[k]) - camY);
}

// ---------------------------------------------------------------------------
// (13/10) EXPLOTA EL TECNODROMO
// ---------------------------------------------------------------------------
#define TD_SHAKE_T        240          // temblor + explosiones + flashes
#define TD_FADE_T          50          // despues: todo se funde en blanco
#define TD_BOOM_GAP_MIN     8          // ticks entre explosiones (al azar)
#define TD_BOOM_GAP_RND    10
#define TD_BOOM_T          42          // explosion_sprite: 7 frames x 6
#define TD_BOOMS            5
#define TD_SHAKE_AMP        3          // px
#define TD_WHITE            0xEEE

static struct { Sprite* s; s16 x, y; u16 t; } tdBoom[TD_BOOMS];

static void tdBoomAt(s16 x, s16 y) {
    sfxBoom(15);
    for (u16 i = 0; i < TD_BOOMS; i++) {
        if (tdBoom[i].s) continue;
        if (SPR_getLargestFreeVRAMBlock() < explosion_sprite.maxNumTile) return;
        tdBoom[i].s = SPR_addSprite(&explosion_sprite, -64, -64, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!tdBoom[i].s) return;
        tdBoom[i].x = (s16)(x - 32);
        tdBoom[i].y = (s16)(y - 32);
        tdBoom[i].t = 0;
        SPR_setDepth(tdBoom[i].s, SPR_MIN_DEPTH + 1);
        return;
    }
}

static void tdBoomUpdate(s16 camX, s16 camY) {
    for (u16 i = 0; i < TD_BOOMS; i++) {
        if (!tdBoom[i].s) continue;
        if (++tdBoom[i].t >= TD_BOOM_T) { SPR_releaseSprite(tdBoom[i].s); tdBoom[i].s = NULL; continue; }
        SPR_setPosition(tdBoom[i].s, (s16)(tdBoom[i].x - camX), (s16)(tdBoom[i].y - camY));
    }
}

static void tdBoomReleaseAll(void) {
    for (u16 i = 0; i < TD_BOOMS; i++)
        if (tdBoom[i].s) { SPR_releaseSprite(tdBoom[i].s); tdBoom[i].s = NULL; }
}

// Copia la ventana visible de un IMAGE (40x28 tiles desde L9_COL0/L9_ROW0) a
// las columnas/filas 0.. del plano.
static void drawWindow(VDPPlane plane, const Image* img, u16 pal, u16 vram, u16 fromRow) {
    const TileMap* tm = img->tilemap;
    static u16 row[40];
    for (u16 r = fromRow; r < 28; r++) {
        for (u16 c = 0; c < 40; c++) {
            u16 e = tm->tilemap[(u32)(r + L9_ROW0) * tm->w + (c + L9_COL0)];
            row[c] = (u16)((e & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK))
                           | TILE_ATTR(pal, FALSE, FALSE, FALSE)
                           | (vram + (e & TILE_INDEX_MASK)));
        }
        VDP_setTileMapDataRow(plane, row, r, 0, 40, CPU);
    }
}

// (01/12) Pool de Player compartido por 2-1, 8-1 y 9-1 (scene_players.h).
Player scenePlayers[MAX_PLAYERS];

SceneId showScene91() {
    clearScene();

    const u8  nPlSetup  = numJugadores();
    const u16 barBlocks = (u16)((nPlSetup > 2) ? MAX_PLAYERS : 2) * HUD_VRAM_PER_PLAYER;
    const u16 roomTiles = final_room.tileset->numTile;
    const u16 portTiles = final_portal.tileset->numTile;

    // VRAM: HUD | sala | portal | sprites.
    SPR_initEx((u16)(TILE_FONT_INDEX - (TILE_USER_INDEX + barBlocks + roomTiles + portTiles)));

    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(48);        // PAL3[0]: una de las rayas del portal

    u16 hudVram  = TILE_USER_INDEX;
    u16 roomVram = (u16)(TILE_USER_INDEX + barBlocks);
    u16 portVram = (u16)(roomVram + roomTiles);
    VDP_loadTileSet(final_room.tileset, roomVram, DMA);
    VDP_loadTileSet(final_portal.tileset, portVram, DMA);
    drawWindow(BG_B, &final_portal, PAL3, portVram, 0);
    drawWindow(BG_A, &final_room, PAL0, roomVram, 0);

    hudSetPlane(BG_A);
    hudInit();

    u8 nPl = nPlSetup;
    // (01/12) Pool compartido en RAM fija, no en la pila (ver scene_players.h): 672 B menos de pila.
    memset(scenePlayers, 0, sizeof(scenePlayers));
    Player* pls[MAX_PLAYERS] = { &scenePlayers[0], &scenePlayers[1], &scenePlayers[2], &scenePlayers[3] };
    static const u8 frac[MAX_PLAYERS] = { 40, 65, 20, 85 };
    for (u8 k = 0; k < nPl; k++) {
        s16 y = (s16)(L9_LANE_T + ((L9_LANE_B - L9_LANE_T) * frac[k]) / 100);
        initPlayer(pls[k], playerChar(k), playerJoy(k), PAL1, L9_START_X, y);
        setPlayerLane(pls[k], L9_LANE_T, L9_LANE_B);
        setPlayerEndWall(pls[k], 0, 0);
        setPlayerLeftBound(pls[k], L9_CAM_X);
        setPlayerRightBound(pls[k], L9_CAM_X + SCREEN_W - PLAYER_SPRITE_W);
        setPlayerCamera(pls[k], L9_CAM_X);
    }

    VDP_loadFont(&hud_font, DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(1);
    VDP_setTextPalette(PAL1);

    p2JoinReset();
    static HudPlayer huds[MAX_PLAYERS];
    static ContPlayer conts[MAX_PLAYERS];
    contResetAll(conts);
    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    for (u8 k = 0; k < nPl; k++)
        hudPlayerInit(&huds[k], pls[k], hudPlayerCol(k),
                      (u16)(hudVram + k * HUD_VRAM_PER_PLAYER));

    static Krang krang;
    static ShredderBoss shred, clone, clone2;   // (21/10) clone2 solo con 4 jugadores
    difficultySetPlayers(nPl);          // (20/10) antes de darles la vida a los jefes
    krangInit(&krang);
    shredderInit(&shred);
    shredderInit(&clone);
    shredderInit(&clone2);
    clone2.second = 1;
    u8 phase = 0;                       // 0 espera, 1 Krang, 2 Shredder, 3 explota
    u16 corpseT = 0;                    // (30/11) cuadros con Shredder tirado
    u16 tdT = 0, tdNext = 0;            // (13/10) explosion del tecnodromo
    // (17/11) Al vencer a Shredder: las tortugas festejan (salto + Cowabunga) y despues caminan hacia la izquierda
    // hasta salir del nivel MIENTRAS explota el tecnodromo. 0 no empezo, 1 esperando que se asienten (terminan lo
    // que hacian), 2 festejo, 3 caminan, 4 ya salieron todas. El temblor (TD_SHAKE_T) se alarga hasta que salen.
    u8  vcSt = 0, vcDone = 0;
    u16 vcT = 0, tdShakeEnd = TD_SHAKE_T;
    u8  tdFlash = 0;
    for (u16 i = 0; i < TD_BOOMS; i++) tdBoom[i].s = NULL;
    s16 laneTop = L9_LANE_T;
    bool cloneOut = FALSE, cloneGone = FALSE;
    bool clone2Out = FALSE;
    const bool want2 = (nPlSetup >= 4);  // (21/10) 3 Shredders a la vez solo en la pelea de 4
    const s16 arenaL = L9_CAM_X + 24, arenaR = L9_CAM_X + SCREEN_W - 24;

    // Revelado: PAL0 la sala, PAL1 las tortugas, PAL2 en negro (la cargan
    // Krang y despues Shredder al aparecer), PAL3 el portal.
    u16 target[64];
    for (u16 i = 0; i < 16; i++) {
        target[i]      = final_room.palette->data[i];
        target[16 + i] = playerSheetPalette()[i];
        target[32 + i] = 0;
        target[48 + i] = final_portal.palette->data[i];
    }
    for (u8 k = 0; k < nPl; k++) updatePlayer(pls[k]);
    drawPlayers(pls, nPl, L9_CAM_X, L9_CAM_Y);
    SPR_update();

    // (01/10) El tema NO arranca con la sala: arranca cuando cae Krang, y para
    // Shredder primero la risa (completa y con prioridad) y despues el tema
    // (boss_vo.h).
    XGM2_stop();

    static const u16 black[64] = { 0 };
    PAL_setColors(0, black, 64, DMA);
    PAL_fadeInAll(target, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    // (13/10) Flash blanco de la explosion de Krang: la sala (PAL0) y el portal
    // (PAL3, y con el el color de fondo) en blanco; los sprites quedan igual.
    static const u16 white16[16] = {
        0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE,
        0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE
    };
    bool wasWhite = FALSE;

    bool running = TRUE;
    bool allOut  = FALSE;
    bool win     = FALSE;
    u16  tick    = 0;
    SceneId jump = PAUSE_NO_JUMP;
    pauseReset();
    playerBadgeReset();   // (12/11)
    bossVoReset();
    while (running) {
        jump = pausePoll(pls, nPl);
        if (jump != PAUSE_NO_JUMP) break;
        bossVoUpdate();

        for (u8 k = 0; k < nPl; k++) {
            if (phase == 3 && vcSt >= 2) continue;      // (17/11) guionadas: no leen el joystick
            updatePlayer(pls[k]);
        }

        if (nPl == 1) {
            u8 ch2 = p2JoinPoll(hudPlayerCol(1));
            if (ch2 != 0xFF) {
                cantidadJugadores = 2;
                initPlayer(&scenePlayers[1], ch2, playerJoy(1), PAL1,
                           (s16)(getPlayerWorldX(&scenePlayers[0]) - 48), getPlayerY(&scenePlayers[0]));
                setPlayerLane(&scenePlayers[1], laneTop, L9_LANE_B);
                setPlayerEndWall(&scenePlayers[1], 0, 0);
                setPlayerCamera(&scenePlayers[1], L9_CAM_X);
                setPlayerLeftBound(&scenePlayers[1], L9_CAM_X);
                setPlayerRightBound(&scenePlayers[1], L9_CAM_X + SCREEN_W - PLAYER_SPRITE_W);
                hudPlayerInit(&huds[1], &scenePlayers[1], hudPlayerCol(1),
                              (u16)(hudVram + HUD_VRAM_PER_PLAYER));
                nPl = 2;
                difficultySetPlayers(2);    // (20/10) mas vida al jefe de turno
            }
        }
        for (u8 k = 0; k < nPl; k++) hudPlayerUpdate(&huds[k]);

        bool bossDying = (phase == 3) || ((phase == 2) && shredderIsDying(&shred));
        if (!bossDying && continueStepAll(conts, pls, huds, nPl, fps)) {
            allOut = TRUE;
            break;
        }

        if (phase == 0 && tick >= L9_BOSS_DELAY) {
            phase = 1;
            krangSpawn(&krang, L9_BOSS_X, arenaL, arenaR, L9_KRANG_LANE_T, L9_LANE_B);
            laneTop = L9_KRANG_LANE_T;
            for (u8 k = 0; k < nPl; k++) setPlayerLane(pls[k], laneTop, L9_LANE_B);
            // (23/10) El tema ya no arranca aca: cuando Krang toca el piso
            // dice "I'm invincible!" (con su globo) y despues entra el tema.
        }
        if (phase == 1 && krangJustLanded())
            bossVoStart(krang_speech_vo, sizeof(krang_speech_vo),
                        music_vs_krang, VOL_MUSIC);   // (17/10) tema propio
        if (phase == 1) {
            // Primero los golpes de las tortugas y despues la IA (asi el golpe
            // entra en el mismo frame en que el jefe decidiria atacar).
            s8 killer = -1;
            if (krangPlayerHits(&krang, pls, nPl, &killer) && killer >= 0)
                addPlayerScore(pls[(u8)killer], 10);
            krangUpdate(&krang, pls, nPl, L9_CAM_X, L9_CAM_Y);
            krangShotsUpdate(pls, nPl, L9_CAM_X, L9_CAM_Y);
            if (krangIsGone(&krang)) {
                // La cabeza se fue: aparece Shredder.
                krangRelease(&krang);
                phase = 2;
                laneTop = L9_LANE_T;
                for (u8 k = 0; k < nPl; k++) setPlayerLane(pls[k], laneTop, L9_LANE_B);
                shredderSpawn(&shred, L9_BOSS_X, L9_BOSS_Y, arenaL, arenaR, L9_LANE_T, L9_LANE_B, FALSE);
                bossVoStart(shredder_laugh_sfx, sizeof(shredder_laugh_sfx),
                            music_vs_shredder, VOL_MUSIC);   // (01/10) risa y despues el tema (17/10: el suyo)
            }
        }
        if (phase == 2) {
            // (13/10) La copia sale del cuerpo del verdadero (titilan y se
            // separan); si el esta en medio de un ataque, en el proximo frame.
            if (!cloneOut && shredderIsReady(&shred) && !shredderIsDying(&shred))
                cloneOut = shredderSpawnSplit(&clone, &shred, arenaL, arenaR, L9_LANE_T, L9_LANE_B);
            // (21/10) Con 4 jugadores sale una 2da copia, cuando la 1ra ya termino de separarse.
            else if (want2 && cloneOut && !clone2Out && !cloneGone && clone.state != SHRED_SPLIT &&
                     shredderIsReady(&shred) && !shredderIsDying(&shred))
                clone2Out = shredderSpawnSplit(&clone2, &shred, arenaL, arenaR, L9_LANE_T, L9_LANE_B);
            s8 killer = -1;
            if (shredderPlayerHits(&shred, pls, nPl, &killer) && killer >= 0)
                addPlayerScore(pls[(u8)killer], 10);
            killer = -1;
            if (cloneOut && shredderPlayerHits(&clone, pls, nPl, &killer) && killer >= 0)
                addPlayerScore(pls[(u8)killer], 2);
            killer = -1;
            if (clone2Out && shredderPlayerHits(&clone2, pls, nPl, &killer) && killer >= 0)
                addPlayerScore(pls[(u8)killer], 2);
            shredderUpdate(&shred, pls, nPl, L9_CAM_X, L9_CAM_Y);
            if (cloneOut) shredderUpdate(&clone, pls, nPl, L9_CAM_X, L9_CAM_Y);
            if (clone2Out) shredderUpdate(&clone2, pls, nPl, L9_CAM_X, L9_CAM_Y);
            if (shredderIsDying(&shred) && !cloneGone) {
                cloneGone = TRUE;               // la copia se va con el
                shredderVanish(&clone);
                if (clone2Out) shredderVanish(&clone2);
            }
            shredderFxUpdate();
            // (30/11) Arcade: el verdadero queda tirado en el piso. El sprite se mantiene L9_CORPSE_SECS antes de
            // que explote el tecnodromo (la paleta PAL2 pasa a ser la de las explosiones: ahi se suelta).
            if (shredderIsGone(&shred) && ++corpseT == 1) {
                shredderRelease(&clone2);
                shredderRelease(&clone);
            }
            if (shredderIsGone(&shred) && corpseT >= (u16)((IS_PAL_SYSTEM ? 50 : 60) * L9_CORPSE_SECS)) {
                // (13/10) Se esfumo: explota el tecnodromo.
                shredderRelease(&shred);
                phase = 3;
                tdT = 0;
                tdNext = 0;
                vcSt = 1; vcT = 0; vcDone = 0; tdShakeEnd = TD_SHAKE_T;
                for (u16 i = 0; i < 16; i++) target[32 + i] = explosion_sprite.palette->data[i];
                PAL_setColors(32, &target[32], 16, DMA_QUEUE);
            }
        }

        if (phase == 3 && vcSt >= 1 && vcSt < 4) {
            vcT++;
            if (vcSt == 1) {
                bool settled = TRUE;
                for (u8 k = 0; k < nPl; k++) {
                    Player* p = pls[k];
                    if (isPlayerGameOver(p) || !p->sprite) continue;
                    if (!((p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p))) settled = FALSE;
                }
                if (settled || vcT >= 90) {
                    for (u8 k = 0; k < nPl; k++) {
                        Player* p = pls[k];
                        if (isPlayerGameOver(p) || !p->sprite) { vcDone |= (u8)(1 << k); continue; }
                        p->state = STATE_IDLE;
                        p->jumpZ = 0; p->jumpZq = 0;
                        playerCheerStart(p);
                    }
                    vcSt = 2;
                }
            } else if (vcSt == 2) {
                bool all = TRUE;
                for (u8 k = 0; k < nPl; k++) {
                    if (vcDone & (1 << k)) continue;
                    if (playerCheerStep(pls[k])) vcDone |= (u8)(1 << k);
                    else all = FALSE;
                }
                if (all) { vcSt = 3; vcDone = 0; }
            } else {
                bool all = TRUE;
                for (u8 k = 0; k < nPl; k++) {
                    Player* p = pls[k];
                    if (isPlayerGameOver(p) || !p->sprite) continue;
                    // fuera de pantalla por la izquierda (el marco entero, no solo el cuerpo)
                    if (!playerCutsceneWalkTo(p, (s16)(L9_CAM_X - PLAYER_SPRITE_W - 8), p->y)) all = FALSE;
                }
                if (all) vcSt = 4;
            }
        }

        s16 camX = L9_CAM_X, camY = L9_CAM_Y;
        if (phase == 3) {
            tdT++;
            // (17/11) el temblor sigue hasta que salen las tortugas (tope: 200 cuadros de mas)
            if (vcSt < 4 && tdT >= tdShakeEnd && tdT < TD_SHAKE_T + 200) tdShakeEnd = (u16)(tdT + 1);
            if (tdT <= tdShakeEnd) {
                // Tiembla (planos y sprites juntos) y explota por todos lados.
                s16 sx = (s16)((random() % (TD_SHAKE_AMP * 2 + 1)) - TD_SHAKE_AMP);
                s16 sy = (s16)((random() % (TD_SHAKE_AMP * 2 + 1)) - TD_SHAKE_AMP);
                VDP_setHorizontalScroll(BG_A, sx);
                VDP_setHorizontalScroll(BG_B, sx);
                VDP_setVerticalScroll(BG_A, sy);
                VDP_setVerticalScroll(BG_B, sy);
                camX = (s16)(L9_CAM_X - sx);
                camY = (s16)(L9_CAM_Y + sy);
                if (tdT >= tdNext) {
                    tdBoomAt((s16)(L9_CAM_X + 24 + (random() % (SCREEN_W - 48))),
                             (s16)(L9_CAM_Y + 56 + (random() % 150)));
                    tdNext = (u16)(tdT + TD_BOOM_GAP_MIN + (random() % TD_BOOM_GAP_RND));
                }
                // Flashes blancos: uno fuerte al arrancar y despues sueltos.
                if (tdT == 1 || tdT == 60 || tdT == 110 || tdT == 150 ||
                    tdT == 185 || tdT == 210 || tdT == 228)
                    tdFlash = (tdT == 1) ? 6 : 3;
            } else if (tdT == tdShakeEnd + 1) {
                VDP_setHorizontalScroll(BG_A, 0);
                VDP_setHorizontalScroll(BG_B, 0);
                VDP_setVerticalScroll(BG_A, 0);
                VDP_setVerticalScroll(BG_B, 0);
                static u16 white64[64];
                for (u16 i = 0; i < 64; i++) white64[i] = TD_WHITE;
                tdFlash = 0;
                PAL_fadeToAll(white64, TD_FADE_T, TRUE);    // todo se funde en blanco
            } else if (!PAL_isDoingFade()) {
                win = TRUE;
                running = FALSE;
            }
            tdBoomUpdate(camX, camY);
        }

        if (phase == 3 && tdT > tdShakeEnd) {
            // fundiendo a blanco: no tocar las paletas
        } else if (tdFlash) {
            static const u16 white48[48] = {
                TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE,
                TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE,
                TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE,
                TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE,
                TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE,
                TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE, TD_WHITE
            };
            // Toda la pantalla (sala, tortugas, explosiones y portal) en blanco.
            PAL_setColors(0, white48, 48, DMA_QUEUE);
            PAL_setColors(48, white48, 16, DMA_QUEUE);
            if (--tdFlash == 0) PAL_setColors(0, target, 48, DMA_QUEUE);   // PAL3: portalCycle
            else { drawPlayers(pls, nPl, camX, camY); SPR_update(); SYS_doVBlankProcess(); continue; }
        }

        if (!(phase == 3 && tdT > tdShakeEnd))
            portalCycle(final_portal.palette->data, tick++);
        if (phase == 1 && krangWhiteFlash()) {
            PAL_setColors(0,  white16, 16, DMA_QUEUE);
            PAL_setColors(48, white16, 16, DMA_QUEUE);   // pisa el ciclo de este frame
            wasWhite = TRUE;
        } else if (wasWhite) {
            PAL_setColors(0, final_room.palette->data, 16, DMA_QUEUE);
            wasWhite = FALSE;                            // PAL3 la repone portalCycle
        }
        drawPlayers(pls, nPl, camX, camY);
        playerBadgeUpdate(pls, nPl, camX, camY);   // (12/11)
        cpuMeterTick(BG_A);   // (25/11) medidor de CPU de la build de testers
        heapGuardFix();   // (30/11) cada cuadro: si la pila piso el fin del heap, el siguiente MEM_alloc no se la lleva (heap_guard.h; reporte: ILLEGAL INSTRUCTION en el ascensor del Technodrome)
        SPR_update();
        SYS_doVBlankProcess();
    }
    tdBoomReleaseAll();
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);

    if (win && !allOut) {
        for (u8 k = 0; k < nPl; k++) playerPersistSave(pls[k]);
        XGM2_stop();
        XGM2_setLoopNumber(0);
        playMusicVol(music_scene_clear, VOL_MUSIC);
        // (13/10) Sobre el blanco de la explosion (sin ciclar el portal).
        u16 hold = (IS_PAL_SYSTEM ? 50 : 60) * L9_CLEAR_SECS;
        while (hold > 0) {
            hold--;
            SYS_doVBlankProcess();
        }
        XGM2_stop();
        XGM2_setLoopNumber(-1);
    }

    krangRelease(&krang);
    shredderRelease(&clone2);
    shredderRelease(&clone);
    shredderRelease(&shred);
    VDP_setTextPriority(0);
    VDP_setTextPalette(PAL0);
    VDP_setTextPlane(BG_A);
    clearScene();
    if (jump != PAUSE_NO_JUMP) return jump;
    if (win && !allOut) return SCENE_EPILOGUE;   // (18/10) epilogo y creditos (ending.c)
    return SCENE_GAME_OVER;
}

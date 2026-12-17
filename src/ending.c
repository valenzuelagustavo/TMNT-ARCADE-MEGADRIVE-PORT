// ===========================================================================
// ending.c - EPILOGO y CREDITOS del final (18/10)
// ===========================================================================
// Despues de vencer a Shredder (6-2, level9_1.c: explota el Technodrome):
//   1. showEpilogue      texto del epilogo del arcade, letra a letra, en negro.
//   2. showStaffCredits  la ciudad de la intro (roof_bg_b, la vista hacia
//                        arriba entre los edificios) con los cuadros de las
//                        tortugas pasando de derecha a izquierda y, arriba, el
//                        staff del arcade y despues el del port.
//   3. SCENE_GAME_OVER   (scenes.c) y de vuelta al logo de SEGA.
//
// (30/10) MUSICA: el epilogo suena "25 - Epilogue" (38,4 s) y los creditos
// "26 - Turtle Boogie" (79,45 s), cada uno UNA vez, sin loop. Cada escena dura
// lo que su vgm: se cuentan los cuadros desde el play (endFrames) y el tiempo
// que sobra se reparte en las esperas (en el epilogo, la pausa final; en los
// creditos, lo que se queda cada pantalla). START sigue cortando.
//
// CREDITOS, como estan armados:
//   * Modo H32 (256 px): el fondo de la ciudad es de 256, como en la intro.
//   * BG_B = la ciudad (PAL0), quieta.
//   * BG_A = filas 0..11 el texto (PAL2 amarillo = rol, PAL3 verde = nombre)
//            filas 13..26 el cuadro de UNA tortuga (160x112, PAL1), que
//            entra por la derecha y sale por la izquierda; despues la que
//            sigue (Leo, Mike, Don, Raph, y de nuevo).
//     El scroll horizontal va POR TILE: las filas del texto quedan en 0 y
//     las del cuadro corren. El cuadro se dibuja en x = 256 del plano (fuera
//     de pantalla con el scroll en 0); el scroll avanza hasta que sale por
//     la izquierda (416 px) y ahi, con la franja vacia, se dibuja el
//     siguiente en el mismo lugar y el scroll vuelve a 0. Sin sprites.
//   * El logo de KONAMI ("PRODUCED BY") se dibuja en las filas del texto.
//   * START corta (igual que el resto de las pantallas de texto).
// ===========================================================================

#include "scenes.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "font_default.h"   // (23/11) FONT_DEFAULT_LOAD
#include "level1.h"       // title_font, title_font_pal
#include "roof_april.h"   // roof_bg_b (la ciudad de la intro, 256x224)
#include "roof_april_far.h"   // (23/10, mapper) roof_bg_*, roof_* sprites
#include "credits.h"      // credits_turtle_0..3, credits_konami
#include "audio.h"        // (30/10) music_epilogue, music_turtle_boogie
#include "text.h"         // (29/11) textos en ingles / espanol / portugues

// (30/10) Duracion de una pasada de cada vgm, en cuadros (campo "total # samples"
// del header @ 44100 Hz; el driver mantiene el tiempo real en PAL, ver
// MUSIC_ENDING_LEN en scenes.c):
//   25 - Epilogue       1702260 muestras = 38,60 s = 2316 NTSC / 1930 PAL   (02/12: version nueva del musico; antes 2304 / 1920)
//   26 - Turtle Boogie  3508160 muestras = 79,55 s = 4773 NTSC / 3977 PAL   (02/12: version nueva del musico; antes 4767 / 3972)
// SIN punto de loop: XGM2_setLoopNumber(0) va SIEMPRE antes del play.
#define EPI_MUSIC_LEN   (IS_PAL_SYSTEM ? 1930 : 2316)
#define CR_MUSIC_LEN    (IS_PAL_SYSTEM ? 3977 : 4773)
#define END_MUSIC_VOL   90

// Cuadros transcurridos desde el play de la musica de la escena en curso.
static u16 endFrames;

static void endMusicStart(const u8* track) {
    XGM2_setLoopNumber(0);
    playMusicVol(track, END_MUSIC_VOL);
    endFrames = 0;
}

static void endMusicStop(void) {
    XGM2_stop();
    XGM2_setLoopNumber(-1);          // como lo dejan las demas escenas
}

// (30/11) DEPURACION del cuelgue "pantalla negra despues del epilogo" (reportes de testers, v0.7.0, Mega Mode): en las
// builds de TESTER (TMNT_TESTER = 1, build_config.h) cada paso del cambio epilogo -> creditos deja una marca de 2
// caracteres en blanco en la fila 27 (E1..E4 epilogo, C0..CA creditos). Si el juego se cuelga, la marca que queda en
// pantalla dice el ultimo paso que se alcanzo. Con TMNT_TESTER = 0 desaparecen.
#if TMNT_TESTER
static void endTrace(const char* code) {
    // Solo fuerza blanco si la paleta esta en negro (fundido): con la paleta visible (epilogo) se deja como esta,
    // para no pintar de blanco la sombra de la fuente (indices 1..3).
    if (PAL_getColor(1) == 0 && PAL_getColor(2) == 0 && PAL_getColor(3) == 0) {
        PAL_setColor(1, 0x0EEE); PAL_setColor(2, 0x0EEE); PAL_setColor(3, 0x0EEE);
    }
    VDP_drawTextEx(BG_A, code, TILE_ATTR(PAL0, TRUE, FALSE, FALSE), 0, 27, DMA);
}
static void endTraceOff(void) { VDP_clearTileMapRect(BG_A, 0, 27, 4, 1); }
#define END_TRACE(c)     endTrace(c)
#define END_TRACE_OFF()  endTraceOff()
#else
#define END_TRACE(c)     ((void)0)
#define END_TRACE_OFF()  ((void)0)
#endif

// Espera 'frames' cuadros; TRUE si apretaron START (flanco).
static u16 endPrevJoy;
static bool endWait(u16 frames) {
    while (frames--) {
        endFrames++;
        u16 joy = JOY_readJoypad(JOY_1);
        bool hit = (joy & BUTTON_START) && !(endPrevJoy & BUTTON_START);
        endPrevJoy = joy;
        if (hit) return TRUE;
        SYS_doVBlankProcess();
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// 1. EPILOGO
// ---------------------------------------------------------------------------
// Texto del arcade (25/10: corregido el "DIMENTION" de Konami -> "DIMENSION"). Fuente arcade
// (title_font, 40 columnas), una linea cada dos filas y un blanco entre
// parrafos. Cada linea se centra sola.
#define EPI_CHAR_DELAY   3

#include "text_static_on.h"
static const struct { LStr text; u16 row; } epiLines[] = {
    { TXT_EPI_TITLE,                             2 },
    { TXT_EPI_1,                                 5 },
    { TXT_EPI_2,                                 7 },
    { TXT_EPI_3,                                 9 },
    { TXT_EPI_4,                                12 },
    { TXT_EPI_5,                                14 },
    { TXT_EPI_6,                                16 },
    { TXT_EPI_7,                                18 },
    { TXT_EPI_8,                                20 },
    { TXT_EPI_9,                                23 },
    { TXT_EPI_10,                               25 },
};
#include "text_static_off.h"
#define EPI_LINES  ((u16)(sizeof(epiLines) / sizeof(epiLines[0])))

SceneId showEpilogue() {
    clearScene();
    endMusicStart(music_epilogue);

    VDP_setScreenWidth320();
    VDP_loadFont(LRESLAT(title_font), DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(0);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    PAL_setColors(0, title_font_pal.data, title_font_pal.length, DMA);

    // (25/10) Fondo provisorio del epilogo en BG_B (PAL1, sin indice 0: no se
    // usa el color transparente); el texto sigue en BG_A / PAL0 encima.
    PAL_setPalette(PAL1, epilogue_bg.palette->data, DMA);
    VDP_drawImageEx(BG_B, &epilogue_bg,
                    TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, DMA);
    END_TRACE("E1");

    endPrevJoy = JOY_readJoypad(JOY_1);

    bool skipped = FALSE;
    char buf[2] = { 0, 0 };
    for (u16 i = 0; i < EPI_LINES && !skipped; i++) {
        const char* t = LSTR(epiLines[i].text);
        u16 x = (u16)((40 - strlen(t)) / 2);
        for (u16 c = 0; t[c] && !skipped; c++) {
            buf[0] = t[c];
            if (buf[0] != ' ') VDP_drawText(buf, (u16)(x + c), epiLines[i].row);
            skipped = endWait(EPI_CHAR_DELAY);
        }
        if (!skipped) skipped = endWait(EPI_CHAR_DELAY * 4);   // respiro entre lineas
    }
    if (skipped)
        for (u16 i = 0; i < EPI_LINES; i++)
            VDP_drawText(LSTR(epiLines[i].text),
                         (u16)((40 - strlen(LSTR(epiLines[i].text))) / 2), epiLines[i].row);

    // Pausa final: hasta que termina el vgm (START la corta).
    END_TRACE("E2");
    while (endFrames < EPI_MUSIC_LEN)
        if (endWait(1)) break;
    END_TRACE("E3");
    endMusicStop();

    FONT_DEFAULT_LOAD();
    clearScene();
    END_TRACE("E4");
    return SCENE_STAFF_CREDITS;
}

// ---------------------------------------------------------------------------
// 2. CREDITOS
// ---------------------------------------------------------------------------
#define CR_COLS          32          // H32
#define CR_TEXT_ROWS     12          // filas 0..11: texto (scroll 0)
#define CR_PANEL_ROW     13          // filas 13..26: el cuadro (scrollea)
#define CR_PANEL_ROWS    14          // 112 px
#define CR_PANEL_COL     32          // x = 256 del plano: fuera de pantalla
#define CR_PANEL_TILES  280          // 20x14 tiles, el peor caso de un cuadro
#define CR_PANEL_END    416          // 256 + 160: ya salio por la izquierda
#define CR_ROW_ROLE       2
#define CR_ROW_ROLE2      4
#define CR_ROW_NAME1      7
#define CR_ROW_NAME2      9
#define CR_LOGO_COL      11          // (32 - 9) / 2
#define CR_LOGO_ROW       7
#define CR_CHAR_DELAY     2
#define CR_FADE_OUT      30          // cuadros del fundido final
#define CR_LAST_SECS      2          // la ultima se queda esto de mas
#define CR_HOLD_MIN      30          // una pantalla nunca queda menos de medio segundo
#define CR_ARCADE_SCREENS 13         // (23/11) las pantallas del staff del arcade (hasta PRODUCED BY inclusive)
#define CR_W_ARCADE       2          // peso del tiempo de pantalla: arcade 2 ...
#define CR_W_OTHER        3          // ... el resto (port y comunidad) 3
#define CR_SCROLL_SPEED   1          // px por cuadro de los cuadros de las tortugas

// Rol (amarillo, hasta dos lineas) y hasta dos nombres (verde). 'logo' = en
// vez de nombres, el logo de KONAMI. Textos en MAYUSCULAS y solo con los
// glifos que tiene la fuente arcade (letras, digitos y ! " ' ( ) , - . : ; ?).
// Maximo 32 caracteres por linea (H32).
typedef struct {
    LStr        role;       // (16/12) LStr: ver text.h
    LStr        role2;
    const char* name1;
    const char* name2;
    bool        logo;
    // (18/11) Pantallas con 3 a 5 nombres (SPECIAL THANKS de la comunidad): si 'more[0]' no es NULL, el
    // rol va en la fila 1 y los nombres (name1, name2, more[0..2]) en las filas 3,5,7,9,11.
    const char* more[3];
} CreditEntry;

#include "text_static_on.h"
static const CreditEntry crEntries[] = {
    // --- Staff del arcade (1989) ---
    { TXT_ROLE_DIRECTOR,      LS_NONE, "H, OHYAMA",          NULL,         FALSE },
    { TXT_ROLE_SUBDIRECTOR,  LS_NONE, "K, TAKABAYASHI",     NULL,         FALSE },
    { TXT_ROLE_PROGRAMMER,   LS_NONE, "G, SUZUKI",          NULL,         FALSE },
    { TXT_ROLE_CHARACTER,    LS_NONE, "MORIYAMA 25",        NULL,         FALSE },
    { TXT_ROLE_GRAPHIC,      LS_NONE, "K, HATTORI",         NULL,         FALSE },
    { TXT_ROLE_VISUAL,       LS_NONE, "Y, ASANO",           NULL,         FALSE },
    { TXT_ROLE_ANIMATION,    LS_NONE, "K, YAMASHITA",       NULL,         FALSE },
    { TXT_ROLE_SOUND_DIR,    LS_NONE, "S, TASAKA",          NULL,         FALSE },
    { TXT_ROLE_SOUND_DES,    LS_NONE, "IMO, HIDETO",        NULL,         FALSE },
    { TXT_ROLE_COMPOSER,     LS_NONE, "M, IZUMI",           "MIKI CHANG", FALSE },
    { TXT_ROLE_HARDWARE,     LS_NONE, "S, MATSUMOTO",       NULL,         FALSE },
    { TXT_ROLE_THANKS,     LS_NONE, "M, INOUE",           NULL,         FALSE },
    { TXT_ROLE_PRODUCED,     LS_NONE, NULL,                 NULL,         TRUE  },
    // --- El port ---
    { TXT_ROLE_PORT,         LS_NONE, NULL,                 NULL,         FALSE },
    { TXT_ROLE_DEVELOPER,    LS_NONE, "GUSTAVO VALENZUELA", NULL,         FALSE },
    { TXT_ROLE_MUSIC,        LS_NONE, "SANSENPAI35",        NULL,         FALSE },
    { TXT_ROLE_ASSETS,       TXT_ROLE_GFX_ADAPT, "ROBSON RICARDO", NULL, FALSE },
    { TXT_ROLE_ASSETS,       TXT_ROLE_DEVELOPMENT, "RAY CASTELLO",   NULL, FALSE },
    { TXT_ROLE_TESTER,       LS_NONE, "ROBOT-RANDOM",       "ZEROVOLT",   FALSE, { "SEGAJOHN99", NULL, NULL } },   // (01/11) (03/11) + ZeroVolt (24/11) + SegaJohn99
    // (03/12) Los Special Thanks de la comunidad ya no son pantallas tipeadas: van en su propia escena con scroll
    // vertical (crThanks, mas abajo). Antes eran 11 pantallas de 5 nombres.
};
#include "text_static_off.h"
#define CR_ENTRIES  ((u16)(sizeof(crEntries) / sizeof(crEntries[0])))

// (03/12) ESCENA DE AGRADECIMIENTOS: despues del staff, "SPECIAL THANKS" y los nombres de la comunidad (itch.io)
// subiendo en vertical, uno cada 2 filas. Para agregar uno: una linea mas aca (mayusculas, solo glifos de la fuente,
// hasta 32 caracteres); el scroll se reparte solo y su duracion no cambia (CR_TH_SECS): lo unico que cambia es la
// velocidad. Sin guion bajo: la fuente no lo tiene. EDITORANDYD y SEGAJOHN99 (tambien tester) una sola vez.
static const char* const crThanks[] = {
    "BNTRUONG0325", "KC170050-6312", "ATH2991", "HOYEBOYE", "PEGAFUN", "KOJI9PR", "THEBOSSOFTHENORTH", "LILTONY01",
    "AWMO", "MAMDOUH MADUAR", "SHEATHX013", "SEGAJOHN99", "JEREMYALESSI", "WELLWANGER", "COBRANIGHTVIPER",
    "EMANUELE.LEONCILLI", "BLUEZ33", "SUICIDALPARROT", "BAGOFWETMICE", "JLC12430", "RICHARDHALSTED1984",
    "ROCCO.ARTWORK", "INFINICALENDAR", "KAKARICHOU1970", "AIBAER", "DENZILLA", "JOSUENOGALESPASCUAL", "MNEKO13",
    "SICNINJA911", "DANEVANSJACKSON", "DAVID.MCGURK77", "JCANCEKO", "BARROWS", "URABAHN511", "MACROSSORC2002",
    "PGRASS24", "BRUCE LEE NUNCHAKUX2 01", "DVDBIRGER", "JOE NOVA 99", "EDITORANDYD", "DCORDOBAA12345", "ROMPKING",
    "ROBF228", "SARTUZZO", "JUSTIN122122122", "WODAHSEHT", "TREVOR.DELICATA", "THSALVO", "OMAR.FONSECA",
    "OTTERPOPDOTORG", "LUCASDOSANJOS", "GWSAND3RS", "HECTOR.LEN12", "GTBURNS48215", "ARLEY LAURINDO",
    "MORAR.MICHAEL", "EVGON77", "CHAMITOTHECLOWN",   // (09/12) + DANEVANSJACKSON ya estaba
};
#define CR_THANKS_N     ((u16)(sizeof(crThanks) / sizeof(crThanks[0])))
#define CR_TH_SECS        30         // segundos que dura el scroll (las pantallas del staff se reparten el resto de la musica)
#define CR_TH_HEADER      28         // linea virtual del titulo (justo debajo de la pantalla)
#define CR_TH_FIRST       31         // linea virtual del primer nombre
#define CR_TH_STEP         2         // filas entre nombres
#define CR_TH_END_ROW     13         // fila de la pantalla donde queda el ultimo nombre
#define CR_EXIT_SPEED      4         // px por cuadro con que las tortugas salen antes de los agradecimientos
#define CR_EXIT_FRAMES    ((CR_PANEL_END + CR_EXIT_SPEED - 1) / CR_EXIT_SPEED)   // lo que tardan, como maximo

// Cuadros que tarda en escribirse una pantalla (CR_CHAR_DELAY por caracter).
static u16 crTypeFrames(const CreditEntry* ce) {
    u16 n = 0;
    if (LSTR(ce->role))  n += (u16)strlen(LSTR(ce->role));
    if (LSTR(ce->role2)) n += (u16)strlen(LSTR(ce->role2));
    if (ce->name1) n += (u16)strlen(ce->name1);
    if (ce->name2) n += (u16)strlen(ce->name2);
    for (u8 m = 0; m < 3; m++) if (ce->more[m]) n += (u16)strlen(ce->more[m]);
    return (u16)(n * CR_CHAR_DELAY);
}

static u16 crScroll;
static s16 crScrollTbl[CR_PANEL_ROWS];
static u16 crKonamiTile;
static u16 crPanelTile;
static u16 crTurtle;              // cuadro en pantalla (0..3)
static bool crPanelOn;            // (03/12) FALSE una vez que las tortugas salieron (escena de agradecimientos)

static const Image* const crTurtles[4] = {
    &credits_turtle_0, &credits_turtle_1, &credits_turtle_2, &credits_turtle_3,
};

static void crDrawTurtle(u16 k) {
    VDP_drawImageEx(BG_A, crTurtles[k & 3],
                    TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, crPanelTile),
                    CR_PANEL_COL, CR_PANEL_ROW, FALSE, DMA);
}

static void crStep(void) {
    endFrames++;                     // (30/10) cuadros desde el play de la musica
    if (!crPanelOn) return;          // (03/12) sin tortugas (fundido final tras los agradecimientos)
    crScroll += CR_SCROLL_SPEED;
    if (crScroll >= CR_PANEL_END) {
        // Salio por la izquierda: la franja esta vacia, se dibuja la que
        // sigue fuera de pantalla y vuelve a entrar por la derecha.
        crScroll = 0;
        crTurtle = (u16)((crTurtle + 1) & 3);
        crDrawTurtle(crTurtle);
    }
    s16 v = (s16)-(s16)crScroll;
    for (u16 i = 0; i < CR_PANEL_ROWS; i++) crScrollTbl[i] = v;
    VDP_setHorizontalScrollTile(BG_A, CR_PANEL_ROW, crScrollTbl, CR_PANEL_ROWS, DMA_QUEUE);
}

// Espera con el tren de cuadros andando. TRUE si apretaron START.
static bool crWait(u16 frames) {
    while (frames--) {
        u16 joy = JOY_readJoypad(JOY_1);
        bool hit = (joy & BUTTON_START) && !(endPrevJoy & BUTTON_START);
        endPrevJoy = joy;
        if (hit) return TRUE;
        crStep();
        SYS_doVBlankProcess();
    }
    return FALSE;
}

// Letra a letra; TRUE si apretaron START.
static bool crTypewriter(const char* t, u16 row, u16 pal) {
    if (!t) return FALSE;
    u16 x = (u16)((CR_COLS - strlen(t)) / 2);
    char buf[2] = { 0, 0 };
    for (u16 c = 0; t[c]; c++) {
        buf[0] = t[c];
        if (buf[0] != ' ')
            VDP_drawTextEx(BG_A, buf, TILE_ATTR(pal, TRUE, FALSE, FALSE),
                           (u16)(x + c), row, DMA);
        if (crWait(CR_CHAR_DELAY)) return TRUE;
    }
    return FALSE;
}

// (03/12) START (flanco) con la escena de agradecimientos en marcha.
static bool crStartHit(void) {
    u16 joy = JOY_readJoypad(JOY_1);
    bool hit = (joy & BUTTON_START) && !(endPrevJoy & BUTTON_START);
    endPrevJoy = joy;
    return hit;
}

// Una linea virtual del scroll en su fila del plano (el plano es un anillo de VDP_getPlaneHeight() filas).
static void crThLine(u16 line, u16 planeRows) {
    u16 row = (u16)(line % planeRows);
    VDP_clearTileMapRect(BG_A, 0, row, CR_COLS, 1);
    const char* t = NULL;
    u16 pal = PAL3;
    if (line == CR_TH_HEADER) {
        t = TXT_ROLE_THANKS; pal = PAL2;
    } else if (line >= CR_TH_FIRST && ((line - CR_TH_FIRST) % CR_TH_STEP) == 0) {
        u16 k = (u16)((line - CR_TH_FIRST) / CR_TH_STEP);
        if (k < CR_THANKS_N) t = crThanks[k];
    }
    if (!t) return;
    VDP_drawTextEx(BG_A, t, TILE_ATTR(pal, TRUE, FALSE, FALSE), (u16)((CR_COLS - strlen(t)) / 2), row, DMA);
}

// (03/12) Escena de agradecimientos: las tortugas salen corriendo, "SPECIAL THANKS" y los nombres suben en vertical
// (scroll de plano de BG_A, con el plano usado como anillo de filas) y el ultimo queda en el medio hasta el fundido.
// Dura CR_EXIT_FRAMES (como maximo) + CR_TH_SECS + hasta el final de la musica. TRUE si apretaron START.
static bool crThanksScene(u16 fps) {
    // 1) fuera el texto de la ultima pantalla y las tortugas salen aceleradas
    VDP_clearTileMapRect(BG_A, 0, 0, 64, CR_TEXT_ROWS);
    while (crScroll < CR_PANEL_END) {
        if (crStartHit()) return TRUE;
        crScroll = (u16)(crScroll + CR_EXIT_SPEED);
        if (crScroll > CR_PANEL_END) crScroll = CR_PANEL_END;
        s16 v = (s16)-(s16)crScroll;
        for (u16 i = 0; i < CR_PANEL_ROWS; i++) crScrollTbl[i] = v;
        VDP_setHorizontalScrollTile(BG_A, CR_PANEL_ROW, crScrollTbl, CR_PANEL_ROWS, DMA_QUEUE);
        endFrames++;
        SYS_doVBlankProcess();
    }
    // 2) el panel ya salio: plano limpio, scroll horizontal en cero y las primeras lineas escritas
    crPanelOn = FALSE;
    VDP_clearPlane(BG_A, TRUE);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    const u16 ph = VDP_getPlaneHeight();
    u16 written = 0;
    for (u16 l = 0; l <= 31; l++) { crThLine(l, ph); written = l; }
    // 3) scroll: el ultimo nombre termina en la fila CR_TH_END_ROW. pos = recorrido * cuadro / total (suave y exacto)
    const u16 lastLine = (u16)(CR_TH_FIRST + CR_TH_STEP * (CR_THANKS_N - 1));
    const u32 travel = (u32)(lastLine - CR_TH_END_ROW) * 8;
    const u32 total  = (u32)fps * CR_TH_SECS;
    for (u32 i = 1; i <= total; i++) {
        if (crStartHit()) return TRUE;
        u32 pos = travel * i / total;
        VDP_setVerticalScrollVSync(BG_A, (s16)pos);
        u16 top = (u16)(pos >> 3);
        while (written < (u16)(top + 30)) { written++; crThLine(written, ph); }
        endFrames++;
        SYS_doVBlankProcess();
    }
    // 4) queda quieto hasta el fin de la musica (menos el fundido)
    while ((s32)endFrames < (s32)CR_MUSIC_LEN - CR_FADE_OUT) {
        if (crStartHit()) return TRUE;
        endFrames++;
        SYS_doVBlankProcess();
    }
    return FALSE;
}

SceneId showStaffCredits() {
    END_TRACE("C0");
    clearScene();
    END_TRACE("C1");

    // Sin motor de sprites: deja todo el heap para descomprimir las IMAGE.
    SPR_end();
    END_TRACE("C2");
    VDP_setScreenWidth256();
    VDP_setBackgroundColor(0);
    VDP_loadFont(LRESLAT(title_font), DMA);

    // Fondo y cuadros. VRAM: la ciudad, despues los cuadros y el logo.
    u16 idx = TILE_USER_INDEX;
    VDP_drawImageEx(BG_B, &roof_bg_b, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, idx),
                    0, 0, FALSE, DMA);
    idx += roof_bg_b.tileset->numTile;
    crPanelTile = idx;
    idx += CR_PANEL_TILES;
    crKonamiTile = idx;
    END_TRACE("C3");
    crTurtle = 0;
    crDrawTurtle(0);
    END_TRACE("C4");

    VDP_setScrollingMode(HSCROLL_TILE, VSCROLL_PLANE);
    {
        static s16 zero[28] = { 0 };
        VDP_setHorizontalScrollTile(BG_A, 0, zero, 28, DMA);
        VDP_setHorizontalScrollTile(BG_B, 0, zero, 28, DMA);
    }
    crScroll = 0;
    crPanelOn = TRUE;

    // Paletas: PAL0 ciudad, PAL1 cuadros/logo, PAL2 rol (amarillo, con
    // sombra naranja/roja como en el arcade), PAL3 nombre (verde). La fuente
    // usa los indices 1..3 (cara, medio, sombra).
    u16 target[64];
    for (u16 i = 0; i < 64; i++) target[i] = 0;
    for (u16 i = 0; i < 16; i++) {
        target[i]      = roof_bg_b.palette->data[i];
        target[16 + i] = credits_turtle_0.palette->data[i];
    }
    target[32 + 1] = RGB24_TO_VDPCOLOR(0xFFEE22);
    target[32 + 2] = RGB24_TO_VDPCOLOR(0xFF8800);
    target[32 + 3] = RGB24_TO_VDPCOLOR(0xCC2200);
    target[48 + 1] = RGB24_TO_VDPCOLOR(0x66EE66);
    target[48 + 2] = RGB24_TO_VDPCOLOR(0x22AA44);
    target[48 + 3] = RGB24_TO_VDPCOLOR(0x116622);
    END_TRACE("C5");
    endMusicStart(music_turtle_boogie);   // (30/10) suena mientras entra el fundido
    END_TRACE("C6");
    PAL_fadeInAll(target, 20, TRUE);
    endPrevJoy = JOY_readJoypad(JOY_1);
    while (PAL_isDoingFade()) { crStep(); SYS_doVBlankProcess(); }
    END_TRACE_OFF();

    const u16 fps = IS_PAL_SYSTEM ? 50 : 60;
    bool skipped = FALSE;
    for (u16 e = 0; e < CR_ENTRIES && !skipped; e++) {
        const CreditEntry* ce = &crEntries[e];
        VDP_clearTileMapRect(BG_A, 0, 0, 64, CR_TEXT_ROWS);
        const bool many = (ce->more[0] != NULL);   // (18/11) 5 nombres: filas 1 / 3,5,7,9,11
        skipped = crTypewriter(LSTR(ce->role), many ? 1 : CR_ROW_ROLE, PAL2);
        if (!skipped) skipped = crTypewriter(LSTR(ce->role2), CR_ROW_ROLE2, PAL2);
        if (ce->logo)
            VDP_drawImageEx(BG_A, &credits_konami,
                            TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, crKonamiTile),
                            CR_LOGO_COL, CR_LOGO_ROW, FALSE, DMA);
        if (!skipped) skipped = crTypewriter(ce->name1, many ? 3 : CR_ROW_NAME1, PAL3);
        if (!skipped) skipped = crTypewriter(ce->name2, many ? 5 : CR_ROW_NAME2, PAL3);
        for (u8 m = 0; m < 3 && !skipped && many; m++)
            skipped = crTypewriter(ce->more[m], (u16)(7 + m * 2), PAL3);
        if (skipped) break;
        // (30/10) Cuanto se queda esta pantalla: lo que falta de vgm (menos el
        // fundido final, lo que tardan en escribirse las que siguen y los
        // CR_LAST_SECS de mas de la ultima) repartido entre las que quedan.
        // La ultima se queda con todo lo que sobre: la escena termina con el vgm.
        // (23/11) Con mas nombres de la comunidad el tiempo por pantalla baja: se reparte con pesos y las
        // pantallas del staff del arcade (las primeras CR_ARCADE_SCREENS) se quedan 2/3 de lo que las otras.
        // (03/12) menos lo que ocupa la escena de agradecimientos (salida de las tortugas, el scroll y CR_LAST_SECS de pausa).
        s32 remain = (s32)CR_MUSIC_LEN - (s32)endFrames - CR_FADE_OUT
                   - (s32)fps * (CR_TH_SECS + CR_LAST_SECS) - CR_EXIT_FRAMES;
        s32 hold;
        if (e + 1 == CR_ENTRIES) {
            hold = remain;
        } else {
            s32 ahead = (s32)fps * CR_LAST_SECS;
            s32 wSum = 0;
            for (u16 k = e; k < CR_ENTRIES; k++) {
                if (k > e) ahead += crTypeFrames(&crEntries[k]);
                wSum += (k < CR_ARCADE_SCREENS) ? CR_W_ARCADE : CR_W_OTHER;
            }
            s32 w = (e < CR_ARCADE_SCREENS) ? CR_W_ARCADE : CR_W_OTHER;
            hold = (remain - ahead) * w / wSum;
        }
        if (hold < CR_HOLD_MIN) hold = CR_HOLD_MIN;
        skipped = crWait((u16)hold);
    }
    if (!skipped) skipped = crThanksScene(fps);   // (03/12)

    // Salida: fundido y todo como lo esperan las demas escenas.
    PAL_fadeOutAll(CR_FADE_OUT, TRUE);
    while (PAL_isDoingFade()) { crStep(); SYS_doVBlankProcess(); }
    END_TRACE("C7");
    endMusicStop();
    VDP_setScreenWidth320();
    FONT_DEFAULT_LOAD();
    END_TRACE("C8");
    SPR_init();
    END_TRACE("C9");
    clearScene();
    return SCENE_GAME_OVER;
}

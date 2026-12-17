#ifndef TEXT_H
#define TEXT_H

// ---------------------------------------------------------------------------
// text.h (29/11) -- TODOS los textos del juego que se ven en pantalla, en los tres idiomas
// ---------------------------------------------------------------------------
// El idioma se elige al COMPILAR con TMNT_LANG (ver build_config.h): 0 = ingles (el de siempre),
// 1 = espanol, 2 = portugues. Cada texto es  L3(ingles, espanol, portugues)  y expande al de
// la ROM que se esta compilando, asi que el traductor ve las tres versiones juntas.
//
// REGLAS
//  - El ingles NO se toca: tiene que salir identico a la ROM de siempre.
//  - Solo MAYUSCULAS (la fuente arcade no tiene minusculas). Espanol: sin tildes, pero con
//    Ñ, ¿ y ¡. Portugues: con sus vocales acentuadas y la Ç.
//  - Los acentos no entran en la ROM como UTF-8: las fuentes de las ROM ES y PT los traen en
//    los lugares de las MINUSCULAS (que el juego no usa), y aca se escriben con las macros de
//    abajo.  Ej.:  "SE" C_CED A_TIL "O"  = SEÇÃO.  (tools/gen_font_accents.py arma las fuentes.)
//  - Una pantalla tiene 40 columnas: ningun texto puede pasar de 40 caracteres. Cada macro
//    dice el largo maximo cuando el espacio es justo.
//  - Los nombres propios y los creditos de las personas NO se traducen (siguen en ending.c).
// ---------------------------------------------------------------------------
#include "build_config.h"
#include "lang.h"          // (16/12) gameLang, LSTATIC

#if TMNT_MULTILANG
  // (16/12) FULL con selector: el texto se elige al EJECUTAR segun gameLang (lang.h, lang_select.c). Los tres literales
  // quedan en la ROM. Ojo: ya no es una constante, asi que no sirve en inicializadores estaticos ni para pegar literales
  // ("A." TXT_BTN_RUN, TXT_PAD_TYPE "A", sizeof(TXT_...)): esos usos se resolvieron aparte (LStr, LSTR, LSTATIC y text_static_on.h: ver mas abajo).
  #define L3_RUNTIME(en, es, pt)  ((const char*)(gameLang == LANG_ES ? (es) : (gameLang == LANG_PT ? (pt) : (en))))
  #define L3_STATIC(en, es, pt)   {{ en, es, pt }}      // inicializador de un LStr (ver text_static_on.h)
  #define L3(en, es, pt)          L3_RUNTIME(en, es, pt)
#elif TMNT_LANG == TMNT_LANG_ES
  #define L3(en, es, pt)  es
#elif TMNT_LANG == TMNT_LANG_PT
  #define L3(en, es, pt)  pt
#else
  #define L3(en, es, pt)  en
#endif

// (16/12) TEXTOS EN TABLAS ESTATICAS. LStr es el tipo del campo: en la FULL con selector guarda los tres idiomas y se lee con
// LSTR(campo) (elige por gameLang); en las demas ediciones es un const char* y LSTR no hace nada. LS_NONE = sin texto (NULL),
// LS_LIT("literal") = un texto que no se traduce (nombres propios) dentro de una tabla de LStr. La tabla va entre
// #include "text_static_on.h" y "text_static_off.h". Para un array LOCAL (dentro de una funcion) alcanza con LSTATIC (lang.h) en lugar
// de static: en la FULL con selector se arma al entrar (puede usar L3 normal); en las demas es el static de siempre.
#if TMNT_MULTILANG
typedef struct { const char* s[LANG_COUNT]; } LStr;
#define LSTR(x)       ((x).s[gameLang])
#define LS_NONE       {{ NULL, NULL, NULL }}
#define LS_LIT(x)     {{ x, x, x }}
#else
typedef const char* LStr;
#define LSTR(x)       (x)
#define LS_NONE       NULL
#define LS_LIT(x)     x
#endif

// Glifos con acento. Cada macro es UN caracter de la fuente (ocupa el lugar de una minuscula).
#define A_ACU  "a"   // Á
#define A_GRV  "b"   // À
#define A_CIR  "c"   // Â
#define A_TIL  "d"   // Ã
#define C_CED  "e"   // Ç
#define E_ACU  "f"   // É
#define E_CIR  "g"   // Ê
#define I_ACU  "h"   // Í
#define O_ACU  "i"   // Ó
#define O_CIR  "j"   // Ô
#define O_TIL  "k"   // Õ
#define U_ACU  "l"   // Ú
#define N_TIL  "m"   // Ñ
#define Q_INV  "n"   // ¿
#define X_INV  "o"   // ¡

// ===========================================================================
// scenes.c -- HUD, menu de jugadores, OPCIONES, seleccion de modo
// ===========================================================================
// "CONTINUE?" del HUD (cuando no hay VRAM para el cartel grande). Maximo 9 caracteres: despues
// van hasta 2 digitos y a la derecha empiezan los marcos del HUD (CONT_MSG_TOTAL_W).
#define TXT_CONTINUE_Q      L3("CONTINUE?", Q_INV "SEGUIR?", "CONTINUA?")
// (08/12) Texto bajo el TOP del HUD (maximo 10 caracteres: entre los dos marcos caben las columnas 15..24).
#define TXT_HUD_MODE_MEGA   L3("MEGA MODE", "MODO MEGA", "MODO MEGA")
#define TXT_HUD_MODE_ARCADE L3("ARCADE",    "ARCADE",    "ARCADE")

// Menu de cantidad de jugadores (maximo 12 caracteres: MENU_TEXT_W).
#define TXT_MENU_1P         L3("1 TURTLE",   "1 TORTUGA",   "1 TARTARUGA")
#define TXT_MENU_2P         L3("2 TURTLES",  "2 TORTUGAS",  "2 TARTARUGAS")
#define TXT_MENU_COOP       L3("CO-OP CPU",  "CO-OP CPU",   "CO-OP CPU")   // (03/12) 2 tortugas con la companera de la CONSOLA
#define TXT_MENU_OPTIONS    L3("OPTIONS",    "OPCIONES",    "OP" C_CED O_TIL "ES")

// Version del juego (abajo a la derecha del menu de jugadores).
#define TXT_VERSION         L3("VERSION ",   "VERSION ",    "VERS" A_TIL "O ")

// Seleccion de modo (maximo 40 caracteres).
#define TXT_MODE_HINT       L3("A/C/START: SELECT    B: BACK", \
                               "A/C/START: ELEGIR    B: VOLVER", \
                               "A/C/START: ESCOLHER    B: VOLTAR")
#define TXT_MODE_DESC_MEGA  L3("FULL ROUTE WITH THE NEW LEVELS", \
                               "RUTA COMPLETA CON LOS NIVELES NUEVOS", \
                               "ROTEIRO COMPLETO COM OS NOVOS N" I_ACU "VEIS")
#define TXT_MODE_DESC_ARC   L3("ORIGINAL ARCADE ROUTE AND DIFFICULTY", \
                               "RUTA ARCADE ORIGINAL Y SU DIFICULTAD", \
                               "ROTEIRO ARCADE ORIGINAL E DIFICULDADE")

// OPCIONES. Las etiquetas van a la izquierda (maximo 17 caracteres) y los valores a la
// derecha (maximo 11: OPT_VALUE_W).
#define TXT_OPT_REST        L3("PLAYER REST",  "VIDAS",         "VIDAS")
#define TXT_OPT_CONTINUE    L3("CONTINUE",     "CONTINUES",     "CONTINUES")
#define TXT_OPT_PAD         L3("CONTROL PAD",  "CONTROL",       "CONTROLE")
#define TXT_OPT_SOUND       L3("SOUND TEST",   "PRUEBA SONIDO", "TESTE DE SOM")
#define TXT_OPT_MUSIC       L3("MUSIC VOLUME", "VOLUMEN MUSICA", "VOLUME M" U_ACU "SICA")   // (11/12) antes MUSIC ON/OFF
#define TXT_OPT_COLOR       L3("COLOR MODE",   "MODO COLOR",    "MODO DE COR")
#define TXT_OPT_EXIT        L3("EXIT",         "SALIR",         "SAIR")

// (03/12) Antes SPECIAL: el boton ahora es correr.
#define TXT_BTN_RUN         L3("RUN",      "CORRER",   "CORRER")
#define TXT_BTN_ATTACK      L3("ATTACK",   "ATAQUE",   "ATAQUE")
#define TXT_BTN_JUMP        L3("JUMP",     "SALTO",    "PULO")
#define TXT_BTN_SPECIAL     L3("SPECIAL",  "ESPECIAL", "ESPECIAL")   // (13/12) TYPE E / F
// (13/12) TYPE E / F: se escribe en la columna de las etiquetas, a la izquierda de las lineas A / B / C (hasta 16 letras).
#define TXT_PAD_DTAP        L3("DOUBLE TAP: RUN", "2 TOQUES: CORRER", "2 TOQUES: CORRER")
#define TXT_PAD_TYPE        L3("TYPE ",    "TIPO ",    "TIPO ")      // + letra (A..F)
#define TXT_ON              L3("ON",       "SI",       "SIM")
#define TXT_OFF             L3("OFF",      "NO",       "N" A_TIL "O")

// Creditos "POWERED BY" (SGDK) y creditos de la musica. Se centran solos.
#define TXT_POWERED_BY      L3("POWERED BY:", "DESARROLLADO CON:", "DESENVOLVIDO COM:")
#define TXT_CR_TEAM         L3("MEGADRIVE PORT TEAM:", \
                               "EQUIPO DE LA VERSION MEGADRIVE:", \
                               "EQUIPE DA VERS" A_TIL "O MEGADRIVE:")
#define TXT_CR_LEAD         L3("LEAD DEVELOPER - GRAPHICS ADAPTATION", \
                               "PROGRAMACION Y ADAPTACION GRAFICA", \
                               "PROGRAMA" C_CED A_TIL "O E ADAPTA" C_CED A_TIL "O GR" A_ACU "FICA")
#define TXT_CR_MUSIC        L3("MUSIC", "MUSICA", "M" U_ACU "SICA")
#define TXT_CR_COLOR        L3("COLOR MANAGEMENT - GRAPHIC ADAPTATION", \
                               "GESTION DE COLOR - ADAPTACION GRAFICA", \
                               "GEST" A_TIL "O DE CORES - ADAPTA" C_CED A_TIL "O GR" A_ACU "FICA")
#define TXT_CR_THANKS_TO    L3("SPECIAL THANKS TO:", \
                               "AGRADECIMIENTOS ESPECIALES A:", \
                               "AGRADECIMENTOS ESPECIAIS A:")
#define TXT_CR_CODE_HELP    L3("CODE AND SCENE STRUCTURE HELP", \
                               "AYUDA CON EL CODIGO Y LAS ESCENAS", \
                               "AJUDA COM O C" O_ACU "DIGO E AS CENAS")
#define TXT_CR_SGDK         L3("CREATOR OF SGDK (SEGA GENESIS DEV KIT)", \
                               "CREADOR DE SGDK (SEGA GENESIS DEV KIT)", \
                               "CRIADOR DO SGDK (SEGA GENESIS DEV KIT)")
#define TXT_CR_OST_1        L3("ORIGINAL SOUNDTRACK ADAPTATION", \
                               "ADAPTACION DE LA BANDA SONORA", \
                               "ADAPTA" C_CED A_TIL "O DA TRILHA SONORA")
#define TXT_CR_OST_2        L3("& ARRANGEMENTS BY:", "Y ARREGLOS DE:", "E ARRANJOS DE:")

// Carteles de escena (SCENE n) y su frase. Maximo 40 caracteres por linea.
#define TXT_SCENE           L3("SCENE ",  "ESCENA ",  "CENA ")      // + numero
#define TXT_SCENE_1         L3("SCENE 1", "ESCENA 1", "CENA 1")
#define TXT_SCENE_2         L3("SCENE 2", "ESCENA 2", "CENA 2")
#define TXT_SCENE_3         L3("SCENE 3", "ESCENA 3", "CENA 3")
#define TXT_SCENE_4         L3("SCENE 4", "ESCENA 4", "CENA 4")
#define TXT_SCENE_5         L3("SCENE 5", "ESCENA 5", "CENA 5")
#define TXT_SCENE_6         L3("SCENE 6", "ESCENA 6", "CENA 6")
#define TXT_S1_LINE2        L3("FIRE! WE GOTTA GET", \
                               X_INV "FUEGO! TENEMOS QUE", \
                               "FOGO! TEMOS QUE")
#define TXT_S1_LINE3        L3("APRIL OUT!!", \
                               "SACAR A APRIL!!", \
                               "TIRAR A APRIL DAQUI!!")
#define TXT_S2_LINE2        L3("C'MON, AFTER THAT SHREDDER CREEP!!", \
                               X_INV "VAMOS TRAS ESE BRIBON DE SHREDDER!!", \
                               "VAMOS ATR" A_ACU "S DAQUELE VERME DO SHREDDER!!")
#define TXT_S3_LINE2        L3("LET'S MELT THE SNOW, AND REBUILD NYC!!", \
                               X_INV "A DERRETIR LA NIEVE Y RECONSTRUIR NYC!", \
                               "VAMOS DERRETER A NEVE E RECONSTRUIR NYC!")
#define TXT_S4_LINE2        L3("LET'S GET TO THAT SECRET FACTORY!!", \
                               X_INV "VAMOS A ESA FABRICA SECRETA!!", \
                               "VAMOS " A_GRV " F" A_ACU "BRICA SECRETA!!")
#define TXT_S5_LINE2        L3("C'MON, LET'S BUST THIS JOINT!!", \
                               X_INV "VAMOS, DESTROCEMOS ESTE LUGAR!!", \
                               "VAMOS, VAMOS ACABAR COM ESSE LUGAR!!")
#define TXT_S6_LINE2        L3("WE GOTTA FIND OUT THE TECHNODROME!!", \
                               X_INV "TENEMOS QUE ENCONTRAR EL TECHNODROME!!", \
                               "PRECISAMOS ENCONTRAR O TECHNODROME!!")

// ===========================================================================
// pause_menu.c
// ===========================================================================
#define TXT_PAUSE           L3("PAUSE",         "PAUSA",          "PAUSA")
#define TXT_PAUSE_SELECT    L3("START: SELECT", "START: ELEGIR",  "START: ESCOLHER")
#define TXT_PAUSE_RESUME    L3("START: RESUME", "START: SEGUIR",  "START: VOLTAR")
#define TXT_PAUSE_ITEM_RES  L3("RESUME",        "SEGUIR",         "VOLTAR")
#define TXT_PAUSE_FINAL     L3("FINAL",         "FINAL",          "FINAL")
// (07/12) Mega Mode, The Sewer: elegir el tema (el de Mega Mode o el del Arcade) desde la pausa. Sin tildes: la fuente de la pausa no las tiene.
#define TXT_PAUSE_MUSIC     L3("MUSIC",         "MUSICA",         "MUSICA")
#define TXT_PAUSE_MUS_MEGA  L3("MEGA",          "MEGA",           "MEGA")
#define TXT_PAUSE_MUS_ARC   L3("ARCADE",        "ARCADE",         "ARCADE")
#define TXT_PAUSE_MUS_HINT  L3("A: CHANGE MUSIC", "A: CAMBIAR MUSICA", "A: TROCAR MUSICA")

// ===========================================================================
// hiscore.c (la pantalla de puntajes usa su propio alfabeto: solo A-Z y 0-9)
// ===========================================================================
#define TXT_HS_TITLE        L3("BEST 10 PLAYERS", "LOS 10 MEJORES", "OS 10 MELHORES")
#define TXT_HS_PTS          L3("PTS", "PTS", "PTS")
#define TXT_HS_RANK_1       L3("1ST",  "1RO",  "1O")
#define TXT_HS_RANK_2       L3("2ND",  "2DO",  "2O")
#define TXT_HS_RANK_3       L3("3RD",  "3RO",  "3O")
#define TXT_HS_RANK_4       L3("4TH",  "4TO",  "4O")
#define TXT_HS_RANK_5       L3("5TH",  "5TO",  "5O")
#define TXT_HS_RANK_6       L3("6TH",  "6TO",  "6O")
#define TXT_HS_RANK_7       L3("7TH",  "7MO",  "7O")
#define TXT_HS_RANK_8       L3("8TH",  "8VO",  "8O")
#define TXT_HS_RANK_9       L3("9TH",  "9NO",  "9O")
#define TXT_HS_RANK_10      L3("10TH", "10MO", "10O")

// ===========================================================================
// gameover.c
// ===========================================================================
#define TXT_GAME_OVER       L3("GAME OVER", "GAME OVER", "GAME OVER")

// ===========================================================================
// ending.c -- epilogo (maximo 40 caracteres por linea) y creditos del staff
// ===========================================================================
#define TXT_EPI_TITLE       L3("EPILOGUE", "EPILOGO", "EP" I_ACU "LOGO")
#define TXT_EPI_1           L3("FREAKED THE FOOTS, MANGLED THE MOUSERS", \
                               "DEJAMOS LOCOS A LOS FOOT Y A LOS MOUSERS", \
                               "ASSUSTAMOS OS FOOT, AMASSAMOS OS MOUSERS")
#define TXT_EPI_2           L3("AND TOTALLED THE TECHNODROME.", \
                               "Y DESTRUIMOS EL TECHNODROME.", \
                               "E DESTRU" I_ACU "MOS O TECHNODROME.")
#define TXT_EPI_3           L3("THAT'S .. TURTLE POWER!!", \
                               X_INV "ESO ES.. TURTLE POWER!!", \
                               "ISSO " E_ACU ".. TURTLE POWER!!")
#define TXT_EPI_4           L3("BUT, WHAT ABOUT THE SHREDDER AND", \
                               "PERO, QUE PASA CON SHREDDER Y", \
                               "MAS, E O SHREDDER E")
#define TXT_EPI_5           L3("KRANG ...!?", "KRANG ...?!", "O KRANG ...!?")
#define TXT_EPI_6           L3("BURNED TO TOAST ?", \
                               "QUEMADOS COMO TOSTADAS ?", \
                               "VIRARAM TORRADA ?")
#define TXT_EPI_7           L3("VAPORIZED TO MILK SHAKE ??", \
                               "VAPORIZADOS COMO UN LICUADO ??", \
                               "VIRARAM MILK-SHAKE ??")
#define TXT_EPI_8           L3("OR.. ESCAPED TO DIMENSION X ???", \
                               "O.. ESCAPARON A LA DIMENSION X ???", \
                               "OU.. FUGIRAM PARA A DIMENS" A_TIL "O X ???")
#define TXT_EPI_9           L3("UNTIL WE KNOW, NONE OF US CAN SLEEP", \
                               "HASTA SABERLO, NADIE DORMIRA", \
                               "AT" E_ACU " SABERMOS, NENHUM DE N" O_ACU "S DORME")
#define TXT_EPI_10          L3("SAFELY IN OUR BEDS.. ER, SHELLS!", \
                               "TRANQUILO EN SU CAMA.. DIGO, CAPARAZON!", \
                               "TRANQUILO NA CAMA.. ER, NO CASCO!")

// Cargos del staff del arcade y del port (los nombres no se traducen).
#define TXT_ROLE_DIRECTOR       L3("DIRECTOR",         "DIRECTOR",              "DIRETOR")
#define TXT_ROLE_SUBDIRECTOR    L3("SUB DIRECTOR",     "SUBDIRECTOR",           "SUBDIRETOR")
#define TXT_ROLE_PROGRAMMER     L3("GAME PROGRAMMER",  "PROGRAMADOR",           "PROGRAMADOR")
#define TXT_ROLE_CHARACTER      L3("CHARACTER DESIGN", "DISE" N_TIL "O DE PERSONAJES", "DESIGN DE PERSONAGENS")
#define TXT_ROLE_GRAPHIC        L3("GRAPHIC DESIGN",   "DISE" N_TIL "O GRAFICO", "DESIGN GR" A_ACU "FICO")
#define TXT_ROLE_VISUAL         L3("VISUAL DESIGN",    "DISE" N_TIL "O VISUAL",  "DESIGN VISUAL")
#define TXT_ROLE_ANIMATION      L3("ANIMATION DESIGN", "DISE" N_TIL "O DE ANIMACION", "DESIGN DE ANIMA" C_CED A_TIL "O")
#define TXT_ROLE_SOUND_DIR      L3("SOUND DIRECTOR",   "DIRECTOR DE SONIDO",    "DIRETOR DE SOM")
#define TXT_ROLE_SOUND_DES      L3("SOUND DESIGNER",   "DISE" N_TIL "O DE SONIDO", "DESIGN DE SOM")
#define TXT_ROLE_COMPOSER       L3("MUSIC COMPOSER",   "COMPOSITOR",            "COMPOSITOR")
#define TXT_ROLE_HARDWARE       L3("HARDWARE DESIGN",  "DISE" N_TIL "O DE HARDWARE", "DESIGN DE HARDWARE")
#define TXT_ROLE_THANKS         L3("SPECIAL THANKS",   "AGRADECIMIENTOS ESPECIALES", "AGRADECIMENTOS ESPECIAIS")
#define TXT_ROLE_PRODUCED       L3("PRODUCED BY",      "PRODUCIDO POR",         "PRODUZIDO POR")
#define TXT_ROLE_PORT           L3("MEGA DRIVE PORT",  "VERSION MEGA DRIVE",    "VERS" A_TIL "O MEGA DRIVE")
#define TXT_ROLE_DEVELOPER      L3("DEVELOPER",        "DESARROLLADOR",         "DESENVOLVEDOR")
#define TXT_ROLE_MUSIC          L3("MUSIC",            "MUSICA",                "M" U_ACU "SICA")
#define TXT_ROLE_ASSETS         L3("2D ASSETS AND",    "RECURSOS 2D Y",         "ASSETS 2D E")
#define TXT_ROLE_GFX_ADAPT      L3("GRAPHIC ADAPTATION", "ADAPTACION GRAFICA",  "ADAPTA" C_CED A_TIL "O GR" A_ACU "FICA")
#define TXT_ROLE_DEVELOPMENT    L3("DEVELOPMENT",      "DESARROLLO",            "DESENVOLVIMENTO")
#define TXT_ROLE_TESTER         L3("TESTER",           "TESTERS",               "TESTADORES")

// ===========================================================================
// scene_profiles.c -- perfiles (nombre, edad, altura, peso y arma van en data[]; las lineas de
// la descripcion tienen un espacio al principio cuando abren un parrafo; maximo 38 caracteres)
// ===========================================================================
#define TXT_WEAPON_LEO      L3("KATANA BLADE", "KATANA",       "KATANA")
#define TXT_WEAPON_MIKE     L3("NUNCHAKUS",    "NUNCHAKUS",    "NUNCHAKUS")
#define TXT_WEAPON_DON      L3("BO STAFF",     "BASTON BO",    "BAST" A_TIL "O BO")
#define TXT_WEAPON_RAPH     L3("PAIR OF SAI",  "PAR DE SAI",   "PAR DE SAI")
#define TXT_JOB_APRIL       L3("NEWS REPORTER", "REPORTERA",   "REPORTER")
#define TXT_JOB_SPLINTER    L3("NINJA MASTER",  "MAESTRO NINJA", "MESTRE NINJA")

#define TXT_BIO_LEO_1   L3(" LEADER OF THE BOYS.", \
                           " LIDER DE LOS CHICOS.", \
                           " L" I_ACU "DER DOS GAROTOS.")
#define TXT_BIO_LEO_2   L3(" IF GETS SERIOUS, HIS SWORDS START", \
                           " SI SE PONE SERIO, SUS ESPADAS", \
                           " QUANDO FICA S" E_ACU "RIO, SUAS ESPADAS")
#define TXT_BIO_LEO_3   L3("SLICING EVERYTHING IN SIGHT .....", \
                           "CORTAN TODO LO QUE VEN .....", \
                           "CORTAM TUDO QUE VEEM .....")
#define TXT_BIO_LEO_4   L3("INCLUDING SALAMI PIZZA!", \
                           "INCLUSO LA PIZZA DE SALAME!", \
                           "INCLUSIVE PIZZA DE SALAME!")

#define TXT_BIO_MIKE_1  L3(" PARTY DUDE AND PIZZA CONNOISSEUR", \
                           " REY DE LA FIESTA Y EXPERTO EN", \
                           " REI DA FESTA E ESPECIALISTA EM")
#define TXT_BIO_MIKE_2  L3("EXTRAORDINAIRE.", \
                           "PIZZA.", \
                           "PIZZA.")
#define TXT_BIO_MIKE_3  L3(" TAKES OCCASIONAL BREAK FROM", \
                           " A VECES DEJA LA FIESTA PARA", \
                           " DE VEZ EM QUANDO PARA A FESTA")
#define TXT_BIO_MIKE_4  L3("PARTYING TO SMASH HEADS...AND FOOTS!", \
                           "ROMPER CABEZAS...Y FOOTS!", \
                           "PARA QUEBRAR CABE" C_CED "AS...E FOOTS!")

#define TXT_BIO_DON_1   L3(" HIPPEST MACHINE FREAK THIS SIDE", \
                           " EL MAS GENIAL DE LOS MAQUINISTAS", \
                           " O MAIS LEGAL DOS MAQUIN" I_ACU "ACOS")
#define TXT_BIO_DON_2   L3("OF SHELLVILLE.", \
                           "DE TODA SHELLVILLE.", \
                           "DE SHELLVILLE.")
#define TXT_BIO_DON_3   L3(" AVOIDS SUSHI LIKE A BAD CASE", \
                           " EVITA EL SUSHI COMO A UN", \
                           " EVITA SUSHI COMO UM CASO")
#define TXT_BIO_DON_4   L3("OF RUST!", \
                           "ATAQUE DE OXIDO!", \
                           "GRAVE DE FERRUGEM!")

#define TXT_BIO_RAPH_1  L3(" WILD BOY OF THE BUNCH.", \
                           " EL SALVAJE DEL GRUPO.", \
                           " O SELVAGEM DA TURMA.")
#define TXT_BIO_RAPH_2  L3(" RAW ENERGY CAN FINISH OFF A FOOT..", \
                           " SU ENERGIA PUEDE ACABAR CON UN FOOT..", \
                           " SUA ENERGIA ACABA COM UM FOOT..")
#define TXT_BIO_RAPH_3  L3("OR A PIZZA BEFORE YOU CAN SAY", \
                           "O CON UNA PIZZA ANTES DE QUE DIGAS", \
                           "OU COM UMA PIZZA ANTES DE DIZER")
#define TXT_BIO_RAPH_4  L3("'TURTLES'.", "'TORTUGAS'.", "'TARTARUGAS'.")

#define TXT_BIO_APRIL_1 L3(" TURTLES BIGGEST FAN.", \
                           " LA MAYOR FAN DE LAS TORTUGAS.", \
                           " A MAIOR F" A_TIL " DAS TARTARUGAS.")
#define TXT_BIO_APRIL_2 L3(" USES ANY EXCUSE TO PLANT HER LIPS", \
                           " USA CUALQUIER EXCUSA PARA PLANTAR", \
                           " USA QUALQUER DESCULPA PARA DAR")
#define TXT_BIO_APRIL_3 L3("ON THEIR HANDSOME GREEN TURTLE-HEADS!", \
                           "UN BESO EN SUS GUAPAS CABEZAS VERDES!", \
                           "UM BEIJO NAS BELAS CABE" C_CED "AS VERDES!")

#define TXT_BIO_SPL_1   L3(" GETS OFF ON ZEN AND HEAVY METAL", \
                           " DISFRUTA DEL ZEN Y EL HEAVY METAL,", \
                           " CURTE ZEN E HEAVY METAL,")
#define TXT_BIO_SPL_2   L3("SOUNDS, I.E.THE SOUND OF SHREDDER'S", \
                           "ES DECIR, EL SONIDO DE LOS ROBOTS", \
                           "OU SEJA, O SOM DOS ROB" O_CIR "S")
#define TXT_BIO_SPL_3   L3("ROBOTS GETTING PULPED.", \
                           "DE SHREDDER HECHOS PURE.", \
                           "DO SHREDDER SENDO ESMAGADOS.")
#define TXT_BIO_SPL_4   L3(" TURTLES MENTOR BUT CAN'T PERSUADE", \
                           " MAESTRO DE LAS TORTUGAS, PERO NO", \
                           " MESTRE DAS TARTARUGAS, MAS N" A_TIL "O")
#define TXT_BIO_SPL_5   L3("THEM TO EAT SUSHI!", \
                           "LOGRA QUE COMAN SUSHI!", \
                           "CONSEGUE FAZ" E_CIR "-LOS COMER SUSHI!")

#endif // TEXT_H

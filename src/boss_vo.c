#include "boss_vo.h"
#include "scenes.h"     // playMusicVol
#include "audio.h"      // pizza_time_vo

// Rate del driver XGM2 para los WAV (rescomp los convierte a este rate).
#define BOSS_VO_RATE       6650
// Aire despues de la frase, antes del tema (y margen por la latencia del Z80).
#define BOSS_VO_TAIL_F     6

static const u8* pendingMusic = NULL;
static u16       pendingVol   = 0;
static const u8* pendingVo    = NULL;
static u32       pendingLen   = 0;
static u16       startDelay   = 0;    // frames hasta tocar la voz
static u16       framesLeft   = 0;    // frames hasta arrancar el tema
static u16       pizzaLeft    = 0;    // (25/11) frames que le quedan al "Pizza time!"
static bool      deferred     = FALSE;  // (25/11) bossVoStart esperando que termine el "Pizza time!"
static bool      pizzaWant    = FALSE;  // (10/12) "Pizza time!" pedido mientras hablaba el jefe: suena al terminar

// La voz sale DOS frames despues del XGM2_stop: el stop es un "play" de un
// tema nulo y el Z80 lo procesa en su propio ciclo; tocar el PCM en el mismo
// frame arriesga que el arranque del tema nulo lo pise en CH1.
#define BOSS_VO_STOP_DELAY  2

static u8 bossesLeft = 1;     // (13/11) jefes que faltan matar para cortar el tema

void bossMusicSetBosses(u8 n) { bossesLeft = n ? n : 1; }

void bossMusicDeath(void) {
    if (bossesLeft > 1) { bossesLeft--; return; }
    bossesLeft = 1;
    deferred = FALSE;
    pendingMusic = NULL;      // si el tema todavia esperaba la voz de entrada, no arranca despues
    framesLeft   = 0;
    XGM2_stop();
}

void bossVoReset(void) {
    bossesLeft = 1;
    pendingMusic = NULL;
    pendingVo    = NULL;
    startDelay   = 0;
    framesLeft   = 0;
    pizzaLeft    = 0;
    deferred     = FALSE;
    pizzaWant    = FALSE;
}

static void pizzaVoPlay(void) {
    const u32 fps = IS_PAL_SYSTEM ? 50 : 60;
    XGM2_playPCMEx(pizza_time_vo, sizeof(pizza_time_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
    pizzaLeft = (u16)((sizeof(pizza_time_vo) * fps) / BOSS_VO_RATE + 4);
}

// (10/12) Reporte de un tester: "Pizza time!" no sonaba en las peleas con jefe. Las pizzas de la pelea (Granitor,
// el Technodrome...) aparecen junto con la voz de entrada del jefe, y con la voz del jefe hablando esto se descartaba
// (los niveles lo piden UNA vez). Ahora queda pedido y suena apenas termina la voz del jefe (bossVoUpdate).
void bossVoPizzaTime(void) {
    if (bossVoActive()) { pizzaWant = TRUE; return; }   // la voz del jefe tiene prioridad: no se la pisa
    pizzaWant = FALSE;
    pizzaVoPlay();
}

bool bossVoPizzaBusy(void) { return pizzaLeft > 0; }

static void bossVoBegin(void) {
    const u32 fps = IS_PAL_SYSTEM ? 50 : 60;
    // Silencio: se corta lo que este sonando (el tema del nivel) para que la
    // voz quede sola.
    XGM2_stop();
    startDelay = BOSS_VO_STOP_DELAY;
    framesLeft = (u16)((pendingLen * fps) / BOSS_VO_RATE + BOSS_VO_TAIL_F);
}

void bossVoStart(const u8* vo, u32 len, const u8* music, u16 musicVol) {
    pendingVo    = vo;
    pendingLen   = len;
    pendingMusic = music;
    pendingVol   = musicVol;
    // (25/11) Si esta sonando "Pizza time!" todo espera (incluso el XGM2_stop): la voz del
    // jefe entra recien cuando la frase termino.
    if (pizzaLeft > 0) { deferred = TRUE; return; }
    bossVoBegin();
}

bool bossVoActive(void) { return deferred || (startDelay > 0) || (framesLeft > 0); }

void bossVoUpdate(void) {
    if (pizzaLeft > 0) pizzaLeft--;
    if (pizzaWant && !bossVoActive()) { pizzaWant = FALSE; pizzaVoPlay(); }   // (10/12) ver bossVoPizzaTime
    if (deferred) {
        if (pizzaLeft > 0) return;
        deferred = FALSE;
        bossVoBegin();
        return;
    }
    if (startDelay > 0) {
        if (--startDelay == 0 && pendingVo) {
            // CH1 (el de la musica, libre con el tema parado) y prioridad 15.
            // (15/10) CH1 es el canal de las VOCES: ningun efecto lo usa, y las
            // voces de las tortugas en pelea van con prioridad menor (8/12),
            // asi que nada la corta.
            XGM2_playPCMEx(pendingVo, pendingLen, SOUND_PCM_CH2, 15, TRUE, FALSE);
            pendingVo = NULL;
        }
        return;
    }
    if (framesLeft == 0) return;
    if (--framesLeft > 0) return;
    if (pendingMusic) {
        XGM2_setLoopNumber(-1);     // SIEMPRE antes del play (el driver lo latchea)
        playMusicVol(pendingMusic, pendingVol);
        pendingMusic = NULL;
    }
}

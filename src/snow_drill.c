// ===========================================================================
// snow_drill.c - la perforadora del nivel de nieve (11/12). Ver snow_drill.h.
// ===========================================================================
// Mismos tiempos del arcade que la capsula de la Factory (factory_fx.c, stage/drill_arrival.c):
// 192 f de temblor con el taladro sonando y nada a la vista, 222 f subiendo, 112 f quieta (temblor hasta los 64; ahi
// para el taladro y suena la puerta) y la puerta baja en los ultimos 39 f. La musica se corta al empezar (como alla); la
// del jefe la arranca Tora con su voz (level_snow.c), por eso aca NO se reanuda la del nivel.
// A diferencia de la Factory, los cuadros los sube el motor de sprites (SPR_setFrame; sprite_upload_retry reintenta lo
// que no entra en la cola de DMA): el cuerpo cambia de cuadro unas 30 veces en 222 f.
// ===========================================================================
#include "snow_drill.h"
#include "snow_drill_gen.h"
#include "level_snow_far.h"
#include "stage_level.h"
#include "enemy.h"         // sprVramFits
#include "audio.h"
#include "sfx_mix.h"

// (13/12) NEED_TILES_UPLOAD de sprite_eng.c (SGDK 2.11): el sprite tiene tiles por subir (lo pone SPR_defragVRAM al mudarlo).
#define SDR_SPR_NEED_UPLOAD  0x0004
#define SDR_DEFRAG_SETTLE    1      // cuadros mas estacionado despues de que la cola de DMA acepto los tiles (llegan en el vblank)
#define SDR_DEFRAG_MAX       30     // tope estacionado (si la subida no termina, se muestra igual)
#define SDR_PARK_Y          260     // fuera de la pantalla (VDP y de 9 bits: 260 + 128 + hasta 192 de alto no cae en 128..351)

#define SDR_SCREEN_W     320
#define SDR_RUMBLE_T     192
#define SDR_RISE_T       222
#define SDR_SHAKE_END     64
#define SDR_OPEN_T       112
#define SDR_DOOR_STEP_T    3
#define SDR_SLIDE_T0     (SDR_OPEN_T - SDR_DOOR_FRAMES * SDR_DOOR_STEP_T)
// Profundidades (SGDK: menor = mas adelante). Los personajes usan -y (y de 132 a 216).
#define SDR_DEPTH_BACK   (-131)    // detras de todos
#define SDR_DEPTH_FRONT  (-250)    // delante de todos (el jefe asoma por el hueco)

enum { SDR_OFF, SDR_RUMBLE, SDR_EMERGE, SDR_DOOR, SDR_DONE };
static struct {
    u8      st;
    bool    opened, cover;
    s16     x, baseY;              // eje (mundo), piso (mundo)
    u16     t;
    u8      frame, doorFr;
    Sprite* s;
    Sprite* door;
    Sprite* inner;
    u8      defT;                  // (13/12) 0 = normal; != 0: estacionada por una desfragmentacion de VRAM (cuadros)
    u8      defSettle;
} sdr;

void sdrInit(void) {
    sdr.st = SDR_OFF; sdr.s = sdr.door = sdr.inner = NULL;
    sdr.opened = FALSE; sdr.cover = FALSE;
    sdr.defT = 0; sdr.defSettle = 0;
    sprDefragHook = NULL;
}

// (13/12) sprVramFits desfragmento (SPR_defragVRAM, p. ej. al pedir lugar para la esfera de hielo de Tora): el cuerpo (240
// tiles) y el interior cambian de lugar y sus tiles se vuelven a subir por la cola de DMA, que no los acepta de una vez junto
// con los de todos los demas sprites movidos. Hasta que llegan, el sprite se dibuja con basura en el lugar nuevo. Se llama
// antes del SPR_update de ese mismo cuadro: se estaciona fuera de la pantalla (SIGUE visible para el motor: un sprite
// escondido con SPR_setVisibility no sube sus tiles) y sdrUpdate lo vuelve a poner en su lugar cuando los tiles ya estan.
static void sdrPark(void) {
    if (sdr.s)     SPR_setPosition(sdr.s, 0, SDR_PARK_Y);
    if (sdr.door)  SPR_setPosition(sdr.door, 0, SDR_PARK_Y);
    if (sdr.inner) SPR_setPosition(sdr.inner, 0, SDR_PARK_Y);
}

static bool sdrUploadPending(void);
static void sdrDefragged(void) {
    // Antes de que suba (RUMBLE) el cuerpo esta escondido: sus tiles se suben cuando aparece.
    if (sdr.st != SDR_EMERGE && sdr.st != SDR_DOOR && sdr.st != SDR_DONE) return;
    // (19/12) Solo si la desfragmentacion MUDO a la perforadora (SPR_defragVRAM deja NEED_TILES_UPLOAD en los sprites que movio). Si quedo
    // donde estaba, sus tiles siguen buenos: estacionarla igual la hacia desaparecer 2 cuadros cada vez que cae una esfera (5 de cada 6 veces).
    if (!sdrUploadPending()) return;
    sdr.defT = 1; sdr.defSettle = SDR_DEFRAG_SETTLE;
    sdrPark();
}

static bool sdrUploadPending(void) {
    return (sdr.s && (sdr.s->status & SDR_SPR_NEED_UPLOAD)) ||
           (sdr.inner && (sdr.inner->status & SDR_SPR_NEED_UPLOAD)) ||
           (sdr.door && (sdr.door->status & SDR_SPR_NEED_UPLOAD));
}

bool sdrActive(void) { return sdr.st != SDR_OFF; }
// (11/12) El cuerpo mide 62 px a lo ancho (columnas 7..69 de la celda de 80; el aro de nieve de la base llega a 0..78).
#define SDR_BODY_L        7
#define SDR_BODY_R       69
s16  sdrBodyL(void) { return (s16)(sdr.x - SDR_AXIS_X + SDR_BODY_L); }
s16  sdrBodyR(void) { return (s16)(sdr.x - SDR_AXIS_X + SDR_BODY_R); }
bool sdrSolid(void) { return sdr.st == SDR_EMERGE || sdr.st == SDR_DOOR || sdr.st == SDR_DONE; }
bool sdrOpened(void) { return sdr.opened; }
// Esquina de arriba de la celda (mundo): x = eje - SDR_AXIS_X, y = piso - SDR_BASE_Y.
s16  sdrDoorX(void) { return (s16)(sdr.x - SDR_AXIS_X + SDR_DOOR_CX); }
s16  sdrDoorY(void) { return (s16)(sdr.baseY - SDR_BASE_Y + SDR_DOOR_FLOOR_Y); }

static void sdrDepths(void) {
    if (sdr.s)     SPR_setDepth(sdr.s,     sdr.cover ? SDR_DEPTH_FRONT : SDR_DEPTH_BACK);
    // El interior queda detras del jefe (que tiene profundidad -y, y = el piso del hueco) y delante del resto.
    if (sdr.inner) SPR_setDepth(sdr.inner, sdr.cover ? (s16)(-sdrDoorY() + 1) : (s16)(SDR_DEPTH_BACK + 3));
    if (sdr.door)  SPR_setDepth(sdr.door,  sdr.cover ? (s16)(-sdrDoorY() + 1) : (s16)(SDR_DEPTH_BACK + 1));
}

void sdrCover(bool on) {
    if (sdr.cover == on) return;
    sdr.cover = on;
    sdrDepths();
}

bool sdrStart(s16 axisX, s16 baseY) {
    if (sdr.st != SDR_OFF) return FALSE;
    // Cuerpo + puerta + interior juntos: nunca queda el hueco abierto sin puerta o sin fondo.
    if (!sprVramFits((u16)(snow_drill.maxNumTile + snow_drill_door.maxNumTile + snow_drill_inner.maxNumTile)))
        return FALSE;
    sdr.s = SPR_addSpriteEx(&snow_drill, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE),
                            SPR_FLAG_AUTO_VRAM_ALLOC | SPR_FLAG_AUTO_TILE_UPLOAD | SPR_FLAG_AUTO_VISIBILITY);
    if (!sdr.s) return FALSE;
    sdr.door  = SPR_addSprite(&snow_drill_door,  -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    sdr.inner = SPR_addSprite(&snow_drill_inner, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (!sdr.door || !sdr.inner) {                 // sin lugar para las tres: nada (se reintenta)
        SPR_releaseSprite(sdr.s); sdr.s = NULL;
        if (sdr.door)  { SPR_releaseSprite(sdr.door);  sdr.door = NULL; }
        if (sdr.inner) { SPR_releaseSprite(sdr.inner); sdr.inner = NULL; }
        return FALSE;
    }
    SPR_setAutoAnimation(sdr.s, FALSE);
    SPR_setAutoAnimation(sdr.door, FALSE);
    SPR_setAutoAnimation(sdr.inner, FALSE);
    SPR_setAnimAndFrame(sdr.s, 0, 0);
    SPR_setVisibility(sdr.s, HIDDEN);              // primero solo el temblor
    SPR_setVisibility(sdr.door, HIDDEN);
    SPR_setVisibility(sdr.inner, HIDDEN);
    sdr.x = axisX; sdr.baseY = baseY;
    sdr.st = SDR_RUMBLE; sdr.t = 0; sdr.frame = 0; sdr.doorFr = 0;
    sdr.opened = FALSE; sdr.cover = FALSE;
    sdr.defT = 0; sdr.defSettle = 0;
    sprDefragHook = sdrDefragged;
    sdrDepths();
    XGM2_stop();
    XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    stageDrillShake(TRUE);
    return TRUE;
}

// El taladro sigue sonando mientras tiembla: si termino (o lo piso otro sonido del canal) se relanza.
static void sdrDrillSfx(void) {
    if (!XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK) && (sdr.t & 15) == 0)
        XGM2_playPCMEx(drill_sfx, sizeof(drill_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

static void sdrRiseFrame(u8 k) {
    sdr.frame = k;
    SPR_setAnimAndFrame(sdr.s, (s16)(k / SDR_ROW_FRAMES), (s16)(k % SDR_ROW_FRAMES));
}

// La puerta baja: cuadro k (6 px); el ultimo ya no tapa nada y se suelta.
static void sdrDoorFrame(u8 k) {
    if (k == sdr.doorFr) return;
    sdr.doorFr = k;
    if (!sdr.door) return;
    if (k >= SDR_DOOR_FRAMES - 1) { SPR_releaseSprite(sdr.door); sdr.door = NULL; return; }
    SPR_setFrame(sdr.door, k);
}

void sdrUpdate(s16 camX) {
    if (sdr.st == SDR_OFF) return;
    const s16 sx = (s16)(sdr.x - SDR_AXIS_X - camX);
    switch (sdr.st) {
    case SDR_RUMBLE:                               // tiembla, la maquina todavia no se ve
        sdr.t++;
        sdrDrillSfx();
        if (sdr.t >= SDR_RUMBLE_T) {
            sdr.st = SDR_EMERGE; sdr.t = 0; sdr.frame = 0;
            SPR_setVisibility(sdr.s, VISIBLE);
        }
        break;
    case SDR_EMERGE: {                             // sube: los 30 cuadros repartidos en SDR_RISE_T
        sdr.t++;
        sdrDrillSfx();
        u16 fr = (u16)(((u32)sdr.t * SDR_RISE_FRAMES) / SDR_RISE_T);
        if (fr >= SDR_RISE_FRAMES) fr = SDR_RISE_FRAMES - 1;
        if (fr != sdr.frame) sdrRiseFrame((u8)fr);
        if (sdr.t >= SDR_RISE_T) { sdr.st = SDR_DOOR; sdr.t = 0; }
        break;
    }
    case SDR_DOOR:
        sdr.t++;
        if (sdr.t < SDR_SHAKE_END) sdrDrillSfx();
        if (sdr.t == SDR_SHAKE_END) {              // para el taladro y suena la puerta
            stageDrillShake(FALSE);
            XGM2_stopPCM(SOUND_PCM_CH3);
            XGM2_playPCMEx(capsule_door_sfx, sizeof(capsule_door_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        }
        if (sdr.t == SDR_SLIDE_T0) {               // empieza a bajar la puerta: el cuerpo pasa a la version sin puerta
            SPR_setAnimAndFrame(sdr.s, 3, 0);
            if (sdr.inner) { SPR_setFrame(sdr.inner, 0); SPR_setVisibility(sdr.inner, VISIBLE); }
            if (sdr.door)  { SPR_setFrame(sdr.door, 0);  SPR_setVisibility(sdr.door, VISIBLE); }
        }
        if (sdr.t > SDR_SLIDE_T0 && sdr.t <= SDR_OPEN_T)
            sdrDoorFrame((u8)((sdr.t - SDR_SLIDE_T0) / SDR_DOOR_STEP_T));
        if (sdr.t >= SDR_OPEN_T) {
            sdr.opened = TRUE;
            sdr.st = SDR_DONE;
        }
        break;
    default:
        break;
    }
    // (13/12) Estacionada por una desfragmentacion: vuelve cuando la cola de DMA acepto los tiles (y llegaron en el vblank).
    if (sdr.defT) {
        if (sdrUploadPending() && sdr.defT < SDR_DEFRAG_MAX) { sdr.defT++; sdr.defSettle = SDR_DEFRAG_SETTLE; }
        else if (sdr.defSettle) { sdr.defSettle--; sdr.defT++; }
        else sdr.defT = 0;
    }
    if (sdr.defT) { sdrPark(); return; }
    // Pegada al fondo: tiembla con el (stageShakeNow).
    const s16 shk = stageShakeNow();
    const s16 sy = (s16)(sdr.baseY - SDR_BASE_Y - stageCamY);
    if (sdr.s)     SPR_setPosition(sdr.s,     (s16)(sx + shk), sy);
    if (sdr.door)  SPR_setPosition(sdr.door,  (s16)(sx + shk + SDR_DOOR_X), (s16)(sy + SDR_DOOR_Y));
    if (sdr.inner) SPR_setPosition(sdr.inner, (s16)(sx + shk + SDR_DOOR_X), (s16)(sy + SDR_DOOR_Y));
}

void sdrRelease(void) {
    if (sdr.s)     { SPR_releaseSprite(sdr.s);     sdr.s = NULL; }
    if (sdr.door)  { SPR_releaseSprite(sdr.door);  sdr.door = NULL; }
    if (sdr.inner) { SPR_releaseSprite(sdr.inner); sdr.inner = NULL; }
    if (sdr.st == SDR_RUMBLE || sdr.st == SDR_EMERGE || sdr.st == SDR_DOOR) stageDrillShake(FALSE);
    sdr.st = SDR_OFF;
    sdr.opened = FALSE;
    sdr.defT = 0;
    sprDefragHook = NULL;
}

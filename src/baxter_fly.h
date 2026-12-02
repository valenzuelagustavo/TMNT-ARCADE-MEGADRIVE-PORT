#ifndef _BAXTER_FLY_H_
#define _BAXTER_FLY_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// BAXTER-MOSCA (19/11) -- jefe del GARAGE en MEGA MODE
// ===========================================================================
// En Arcade Mode el garage sigue terminando con Bebop y Rocksteady. En Mega Mode los reemplaza
// Baxter Stockman ya convertido en mosca (hoja "Baxter Stockman final.png", tools/gen_baxter_fly.py).
// Comportamiento a partir del video de referencia de Gustavo:
//   - Vuela ALTO cruzando la pantalla de un lado al otro (entra por la derecha).
//   - RAFAGA: se acomoda a ~110 px de una tortuga y la baleo en diagonal hacia el piso.
//   - PICADA: baja a la lane de la tortuga y queda a tiro de espada/patada unos segundos tirando
//     balas rasantes; despues vuelve a subir.
//   - MANO AEREA: se pone a ~100 px de la tortuga, a la altura justa, y le tira la mano amarilla en
//     diagonal (el rayo baja hasta el piso).
//   - ATERRIZA y CAMINA hacia la tortuga con la pistola; de cerca dispara rafagas rasantes o la
//     mano amarilla HORIZONTAL (la misma que en el aire pero a la altura del pecho).
//   - Cada tercio de vida cae derribado (invulnerable), se queda tirado y vuelve a volar. Al morir
//     cae, grita (el de Rocksteady) y queda tirado parpadeando hasta desaparecer (sin explosion).
// Todo lo que daña (balas, manos) y todo lo que recibe golpes pasa por bxfUpdate: el nivel solo lo
// crea, lo actualiza, y pregunta si ya se fue. La paleta (PAL2) la carga bxfSpawn.
// ===========================================================================

#define BXF_HP            60
#define BXF_BULLETS       12     // (20/11) 6 -> 12: las rafagas de pie son mas largas

typedef enum {
    BXF_INACTIVE, BXF_ENTER, BXF_FLY, BXF_APPROACH, BXF_BURST, BXF_DIVE, BXF_BEAM_AIR, BXF_LAND,
    BXF_WALK, BXF_BEAM_GND, BXF_HURT, BXF_FALL, BXF_DOWN, BXF_GETUP, BXF_DEAD, BXF_GONE
} BxfState;

typedef struct {
    s16 x, y;        // centro del tiro (mundo) y lane
    s16 z;           // altura sobre el piso
    s8  vx, vz;      // px/f (vz < 0 baja)
    u8  active;
    u8  hit;         // >0: chispa (cuadros que quedan)
    Sprite* spr;
} BxfBullet;

typedef struct {
    BxfState state;
    Sprite*  spr;        // el cuerpo (PAL2)
    Sprite*  beamSpr;    // mano horizontal o diagonal (la que toque)
    u8       beamKind;   // 0 ninguna, 1 horizontal, 2 diagonal
    Sprite*  shSpr[2];   // sombra
    s16      x;          // X del pelo (mundo)
    s16      gy;         // lane (profundidad) del piso
    s16      z;          // altura de los PIES sobre la lane
    s8       dir;        // +1 mira a la derecha
    s16      hp, maxHp;
    s16      tx, tz, tgy;  // punto al que va
    u16      timer;      // cuadros en el estado
    u16      atkT;       // cuadros hasta el proximo ataque
    u8       phase;      // subfase del ataque
    u8       step;       // contador (balas que faltan, etc.)
    u8       invuln;
    u8       blink;
    u8       tier;       // tercios de vida ya cobrados (0..2)
    s8       target;
    u8       hitMask;    // jugadores ya alcanzados por la mano de este ataque
    u8       beamF;      // cuadro de la mano
    u8       anim, frame;  // lo que esta puesto en el sprite (0xFF = nada)
    s16      vz;         // caida (Q0, px/f * 4)
    s16      camX;
    s16      laneMin, laneMax;
    s16      arenaL, arenaR;
    u8       flashT;     // cuadros que quedan con el fogonazo de la pistola (vuelo)
    u8       kickLock;   // jugadores cuya patada voladora ya me pego (1 golpe por patada)
    u8       detour;     // (02/12) cuadros que le quedan al rodeo antes de apuntar (0 = apunta derecho)
    s8       detDx, detDz, detDg;   // desplazamiento del punto senuelo (X, altura, lane)
    u8       voDone;     // (23/11) ya dijo "That's the final insult!" (voz + globo)
    u16      bubT;       // cuadros desde que lo dijo (el globo vive lo que dura la voz)
    Sprite*  bub;        // el globo (PAL1, el de las tortugas)
    BxfBullet bul[BXF_BULLETS];
} BaxterFly;

void bxfInit(BaxterFly* b);
void bxfSpawn(BaxterFly* b, s16 camX, s16 laneMin, s16 laneMax);
void bxfUpdate(BaxterFly* b, Player** pls, u8 nPl, s16 camX);
bool bxfIsDying(const BaxterFly* b);   // DEAD o GONE (el golpe final ya paso)
bool bxfIsGone(const BaxterFly* b);
void bxfRelease(BaxterFly* b);

#endif

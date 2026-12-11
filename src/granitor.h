#ifndef _GRANITOR_H_
#define _GRANITOR_H_

#include <genesis.h>
#include "granitor_res.h"   // granitor_boss, granitor_flame (rescomp)
#include "player.h"
#include "boss_flash.h"

// ===========================================================================
// TENIENTE GRANITOR — jefe de la Scene 7 (la fabrica) (26/09)
// ===========================================================================
// Base portada del proyecto del companero (Ray Project, src/granitor.c).
// Golpes de las tortugas con playerAttackHitsBox (un golpe por swing), el
// culatazo derriba (playerHitBarsKnockdown), las llamas pegan como proyectil
// y respetan el tope caminable del nivel.
//
// Tanque de piedra con LANZALLAMAS. Celda 144x144, pies en la fila 130.
// (09/11) La pelea ahora sigue al ARCADE (rock_soldier_site_*, ROM 01154E-011F94); ver granitor.c.
// Pelea (05/10, la de antes):
//   QUIETO (40)   alineado con la tortuga y cerca -> culatazo. Si no: 50%
//                 camina, 50% SALTA.
//   CAMINA        la persigue (lane exacta, hasta GRAN_MIN_DIST). Alineado y
//                 cerca -> culatazo; alineado y lejos -> 2/3 lanzallamas.
//   CULATAZO (21) pega en el frame del impacto y derriba.
//   LANZALLAMAS (36) un chorro: una llama cada GRAN_FLAME_EVERY frames.
//   SALTA         en el lugar; al caer tiembla el piso y le saca una barra a
//                 toda tortuga que este parada.
//   Solo recibe dano quieto o caminando.
//   (18/10, pedido de Gustavo):
//   ENTRADA   cae desde arriba cerca de la puerta del ascensor; al caer
//             (y al caer de cada salto) tiembla la pantalla (stageShake).
//   (14/11) YA NO HAY ANTI-TRABADO: el arcade no lo tiene (ver BOSSES_ARCADE_DATA.md). Un golpe lo aturde 28
//             cuadros y no se le puede volver a pegar 8 mas; interrumpe lo que hacia (culatazo o rafaga).
//             Da el culatazo a cualquier tortuga pegada a el (lane +-GRAN_CLOSE_DY).
//   MUERTE    parpadea, se quiebra y queda un montoncito que desaparece,
//             con EXPLOSIONES en cadena sobre el cuerpo (como Krang).
// ===========================================================================

#define GRAN_ANIM_IDLE1    0
#define GRAN_ANIM_IDLE2    1
#define GRAN_ANIM_WALK     2
#define GRAN_ANIM_FIRE     3
#define GRAN_ANIM_PUNCH    4
#define GRAN_ANIM_DAMAGE   5

#define GRAN_DMG_FLASH     0
#define GRAN_DMG_BREAK     1
#define GRAN_DMG_PILE      2

#define GRAN_FRAME_W       144
#define GRAN_FRAME_H       144
// (18/10) 130 -> 140: la bota de atras llega a la fila 141 de la celda. Con
// 130 los pies LOGICOS quedaban 11 px arriba de los que se ven: parado a la
// misma altura que el jefe, la tortuga estaba "en otra lane" (y las patadas
// voladoras no entraban).
#define GRAN_FOOT_OFFSET   140
// (18/10, captura de Gustavo) Hurtbox: el TORSO. Centro un poco hacia
// adelante (los pies estan en x+4 de la celda y el pecho mira al arma),
// 40 px de ancho, de 30 a 84 px sobre los pies (antes +-24 y 0..80).
// (11/12) Ancho del arcade (body_boxes: media anchura 10, alto 90/80) centrado en los PIES (x+4), como su origen;
// antes 20 de media anchura con el centro 8 px adelante: le pegaban hasta 18 px mas lejos.
#define GRAN_BODY_DX         4
#define GRAN_BODY_HALF_W    10
#define GRAN_BODY_TOP       84
#define GRAN_BODY_BOT       30
// (18/10) En el aire (patada voladora) tambien cuenta de los hombros a la
// cabeza: el salto llega a 123 px y la patada pasaba por arriba del torso.
#define GRAN_BODY_TOP_AIR  124

// (14/11, rama bosses-arcade-exact) Arcade (rock_soldier_site_start, ROM health_bars 0x28): 40 golpes + 2 por
// jugador en juego, sin escalar por dificultad. CADA golpe resta 1 (rock_soldier_struck): el especial y la patada
// voladora ya no restan 5 y 2.
#define GRAN_HP             40
#define GRAN_HITS_PER_PLAYER 2

// Movimiento (Q8: 256 = 1 px por frame)
#define GRAN_WALK_Q        149     // 0,58 px/f
#define GRAN_MIN_DIST       25     // persiguiendo se acerca hasta aca
#define GRAN_WALK_MAX      240     // tope de una caminata sin decidir
#define GRAN_IDLE_T         40

// Decisiones (centro a centro)
#define GRAN_ALIGN_DY        2     // "alineado": lane a +-2 px
#define GRAN_NEAR_DX        57     // culatazo a esta distancia o menos
#define GRAN_FAR_DX         87     // lanzallamas mas lejos que esto

// Culatazo
// (11/11) Las cajas y tiempos salen de la ROM (rock_soldier_site_animations 014DA0, anims 5/9/10):
// ver granBlow* en granitor.c. Ya no hay GRAN_PUNCH_T / _HIT_DX / _HIT_W.
#define GRAN_HIT_DY_UP      12     // (18/10) lane de la tortuga respecto de la suya (antes 5/7)
#define GRAN_HIT_DY_DOWN    12
#define GRAN_BLOW_DY        11     // (11/11) lane del culatazo: profundidad 7 + 4 de la tortuga (ROM)
#define GRAN_PUNCH_DMG       1

// Lanzallamas
#define GRAN_FIRE_T         36     // (18/10) era 60: el chorro duraba demasiado
#define GRAN_FLAME_EVERY     5
#define GRAN_FLAME_DX       78     // (18/10) la llama nace en la punta del arma (x +71 de la celda)
#define GRAN_FLAME_Q      1067     // 4,17 px/f
#define GRAN_FLAME_LIFE     23
// (11/11) Llama = el "gun blast" del arcade (kind 34, animacion 014FC2): ataque de profundidad 8
// (+4 de la tortuga = 12 de lane), ancho 1..16 que crece y vuelve (+12 de la tortuga), a una altura
// de 48..80 px: a una tortuga parada (cuerpo 0..50) solo le llega entre las edades 7 y 18.
#define GRAN_FLAME_DY       12
#define GRAN_FLAME_AGE_MIN   7
#define GRAN_FLAME_AGE_MAX  18
#define GRAN_FLAME_DMG       1
#define MAX_GRANITOR_FLAMES  5

// Salto
#define GRAN_JUMP_VQ       507     // 1,98 px/f para arriba
#define GRAN_GRAV_Q         27     // 0,104 px/f2
#define GRAN_LAND_T         30     // medio segundo despues de caer
#define GRAN_QUAKE_DMG       1

// (14/11) Golpeado (arcade): 28 cuadros en la anim de golpe (rock_soldier_recover, timer 0x1C) y despues 8 mas
// de hit_delay sin poder pegarle (ya caminando o atacando): 36 en total. Antes eran 12.
#define GRAN_HURT_TICKS     28
#define GRAN_HIT_DELAY       8
#define GRAN_FIRE_RECOVER   16     // (11/11) arma abajo tras la rafaga (anim 4 del arcade: 16 f)
// (18/10) Anti-trabado y cercania (ver arriba).
// (14/11) Sin rachas anti-trabado: no existen en el arcade (un golpe siempre lo aturde 28 + 8 cuadros).
#define GRAN_CLOSE_DY       12
#define GRAN_CLOSE_CD        0     // (14/11) 60 -> 0: el arcade no tiene espera entre culatazos de cercania
// (18/10) Entrada: cae desde arriba en arenaLeft + GRAN_DROP_DX (la puerta).
#define GRAN_DROP_DX       176
#define GRAN_DROP_Z        200
#define GRAN_SHAKE_LAND     20     // frames de temblor al caer
// (18/10) Explosiones de la muerte.
#define GRAN_BOOMS           5
#define GRAN_BOOM_GAP       14
#define GRAN_DEATH_SCREAM_DELAY 36   // (27/11) frames entre el grito de muerte y la primera explosion
#define GRAN_BOOM_FRAMES     8
#define GRAN_BOOM_TICKS      4
#define GRAN_BOOM_HALF      64
#define GRAN_BOOM_DZ        74     // centro de la primera sobre los pies (+10: GRAN_FOOT_OFFSET 140)
#define GRAN_DEATH_BLINK     4
#define GRAN_DEATH_BREAK_T  30
#define GRAN_DEATH_PILE_T   70

typedef enum {
    GRAN_INACTIVE, GRAN_ENTER, GRAN_IDLE, GRAN_WALK,
    GRAN_FIRE, GRAN_PUNCH, GRAN_JUMP, GRAN_HURT, GRAN_DEATH, GRAN_GONE
} GranitorState;

// Tope caminable por X de mundo (para no meterse en la pared).
typedef s16 (*GranitorTopAtFn)(s16 worldX);

typedef struct {
    Sprite*       sprite;
    GranitorState state;
    s16           xq, yq;       // centro / pies, en 1/4 px (mundo)
    s16           z;            // altura del salto (px)
    s16           zq, vz;       // salto en Q8
    u8            landed;
    s16           camX;
    s8            dir;
    s16           hp, hpMax;        // (14/11) hpMax = golpes al aparecer (40 + 2 por jugador)
    u8            anim;
    u16           timer;
    u8            flash;        // golpe: parpadeo corto
    u8            invuln;
    u8            accX, accY;   // restos Q8 de la caminata
    u8            dPhase, blinks;
    BossFlash     flashLow;     // parpadeo de vida baja
    u8            streak, streakT;   // (18/10) golpes seguidos / frames sin golpes
    u8            closeCd;           // (18/10) espera para el proximo culatazo de cercania
    s16           arenaLeft, arenaRight;
    s16           laneTop, laneBot;
    GranitorTopAtFn topAt;
    // (09/11) IA del arcade (rock_soldier_site_*): duracion de la jugada, caminata apuntada en
    // 16 direcciones, golpes dados (la chance del culatazo) y la rafaga.
    u16           moveT;
    s16           vx, vy;       // velocidad de la caminata (Q8 por frame, con signo)
    u8            walkOn;       // "sigue caminando" (no vuelve a elegir tortuga)
    u8            blows;
    u16           fireT;        // frames de rafaga que quedan
    u8            fireRec;      // (11/11) frames de pausa tras la rafaga
    u8            blowKind;     // (11/11) culatazo A/B/C del arcade (0..2)
    u8            punchHit;     // (11/11) tortugas ya golpeadas por este culatazo
} Granitor;

void granitorInit(Granitor* g);
// Arena en X de mundo (la camara esta clavada) y franja de pies. (18/10) Cae
// desde arriba en arenaLeft + GRAN_DROP_DX. Carga PAL3.
void granitorSpawn(Granitor* g, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                   GranitorTopAtFn topAt);
void granitorUpdate(Granitor* g, Player** pls, u8 nPl, s16 camX);
bool granitorCanBeHit(const Granitor* g);
bool granitorIsDying(const Granitor* g);
bool granitorIsGone(const Granitor* g);
// Golpe de las tortugas. Devuelve TRUE si lo mato (killer = indice).
bool granitorPlayerHits(Granitor* g, Player** pls, u8 nPl, s8* killer);
void granitorRelease(Granitor* g);

// Llamas (estado de modulo; granitorInit las limpia).
void granitorFlameUpdate(Player** pls, u8 nPl, s16 camX);
void granitorFlameReleaseAll(void);

#endif

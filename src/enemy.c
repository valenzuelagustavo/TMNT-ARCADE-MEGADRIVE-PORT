#include "enemy.h"
#include "difficulty.h"  // (20/10) atacantes y esperas segun jugadores
#include "hud.h"     // (31/10) hudHealSoon
#include "audio.h"   // foot_soldier_explode (la llave), hit_foot_sfx, shuriken_throw_sfx
#include "sfx_mix.h"
#include "fast_lerp.h"   // (10/12) lerpDiv16: la pared diagonal sin __mulsi3/__divsi3
#include "baxter_boom.h"   // (20/11) la dinamita explota con la explosion de Baxter
#include "stage_level.h"   // (14/11) stageShakeAmp: vibracion al golpe contra la pantalla
#if TMNT_FULL
#include "level_snow_far.h"   // (20/12) foot_soldier_ice (FAR): la hoja del foot de hielo, con la bola de nieve en la mano
#endif

// Ancho visible de la MegaDrive en píxeles. Se redefine localmente (igual
// que en scenes.c/intro_arcade.c) para no acoplar enemy.c a un header de
// escena sólo por esta constante de hardware.
#define ENEMY_SCREEN_W 320

// ---------------------------------------------------------------------------
// Cambio de animación con guarda: solo re-setea si la anim es distinta a la
// actual (evita reiniciar el ciclo cada frame). 'loop' controla si la anim
// se repite (caminar) o queda clavada en el último frame (ataques).
// ---------------------------------------------------------------------------
static void enemyAutoBack(Enemy* e) {
    // (10/10) Venia de un paso con frames a mano: auto-animacion de vuelta.
    if (e->manualAnim) { e->manualAnim = 0; SPR_setAutoAnimation(e->sprite, TRUE); }
}

// (02/12) Arranca el agarre por la espalda: el soldier pasa a su fila ENEMY_ANIM_HELD (cuadros a mano: los
// elige la tortuga, player.c heldFootFollow) y se registra en la tortuga que sujeta.
static void enemyHeldStart(Enemy* e, Player* gp) {
    enemyAutoBack(e);
    e->anim = ENEMY_ANIM_HELD;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_HELD, 0);
    SPR_setAutoAnimation(e->sprite, FALSE);
    e->manualAnim = 1;
    playerHeldFootOn(gp, e->sprite);
}

static void enemySetAnim(Enemy* e, u8 anim, bool loop) {
    if (e->anim == anim && !e->manualAnim) return;
    enemyAutoBack(e);
    e->anim = anim;
    SPR_setAnim(e->sprite, anim);
    SPR_setAnimationLoop(e->sprite, loop);
}

// Reinicia una animación desde el frame 0 AUNQUE sea la misma que ya está
// seteada. Necesario para los ataques: quedan clavados en el último frame
// (sin loop) y SPR_setAnim ignora el cambio si el índice es el mismo — un
// segundo kick consecutivo no se reiniciaría. SPR_setAnimAndFrame sí fuerza
// el reinicio porque el frame actual difiere de 0.
static void enemyRestartAnim(Enemy* e, u8 anim, bool loop) {
    enemyAutoBack(e);
    e->anim = anim;
    SPR_setAnimAndFrame(e->sprite, anim, 0);
    SPR_setAnimationLoop(e->sprite, loop);
}

// (11/12) La fila CIRCLE del morado va a ENEMY_CIRCLE_TICKS por cuadro y no a los 4 de toda la hoja: el motor llama
// a esto en cada cambio de cuadro y ahi se estira el tiempo del cuadro nuevo (las otras filas no se tocan).
static void enemyCircleFrameCb(Sprite* s) {
    if (s->animInd == ENEMY_ANIM_CIRCLE) s->timer = ENEMY_CIRCLE_TICKS;
}

// (02/12) TRUE si es el morado y su hoja trae la fila 'row' (las filas nuevas del 02/12: 26..30).
static bool enemyPurpleHasRow(const Enemy* e, s16 row) {
    return e->type == ENEMY_TYPE_FOOT_SOLDIER && e->sprite && e->sprite->definition &&
           row < (s16)e->sprite->definition->numAnimation;
}

// (15/12) EMBESTIDA: fila y primer cuadro de los 2 cuadros de "golpeado por la embestida" de cada hoja. FALSE si el tipo no los
// tiene o si la hoja no trae la fila / los cuadros (queda la pose de golpe comun).
static bool enemyRunHitFrames(const Enemy* e, u8* row, u8* f0) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER:        *row = ENEMY_ANIM_JUMP_UP;  *f0 = 1; break;   // cuadros 1 y 2 (el 0 es el del salto)
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  *row = WHITE_ANIM_KNOCK;    *f0 = 1; break;   // cuadros 1 y 2 (el 0 es el tirado)
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  *row = KNIFE_ANIM_KNOCK;    *f0 = 1; break;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: *row = YELLOW_ANIM_KNOCK;   *f0 = 1; break;
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: *row = ORANGE_ANIM_RUNHIT;  *f0 = 0; break;   // fila nueva: cuadros 0 y 1
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    *row = GUN_ANIM_RUNHIT;     *f0 = 0; break;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: *row = HAMMER_ANIM_RUNHIT;  *f0 = 0; break;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  *row = SPEAR_ANIM_RUNHIT;   *f0 = 0; break;
        default: return FALSE;
    }
    return e->sprite && e->sprite->definition && *row < (s16)e->sprite->definition->numAnimation &&
           e->sprite->definition->animations[*row]->numFrame >= (s16)(*f0 + 2);
}

// ---------------------------------------------------------------------------
// MAPEO DE ANIMACIONES — el foot soldier naranja tiene un orden DISTINTO
// de animaciones en su spritesheet. Estos helpers devuelven el índice
// correcto según el tipo de enemigo.
// ---------------------------------------------------------------------------
static u8 enemyAnimIdle(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_IDLE;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_IDLE;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_ANIM_IDLE;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_IDLE;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_ANIM_IDLE;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return HAMMER_ANIM_IDLE;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return SPEAR_ANIM_IDLE;
        default:                             return ENEMY_ANIM_IDLE;
    }
}
// (12/10) En PATINETA (Scene 6) los foot soldiers no caminan: se deslizan
// parados. La caminata (de frente y para arriba) usa la pose quieta.
bool enemySkateMode = FALSE;

static u8 enemyAnimWalk(const Enemy* e) {
    if (enemySkateMode) return enemyAnimIdle(e);
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_WALK;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_WALK;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_ANIM_WALK;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_WALK;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_ANIM_WALK;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return HAMMER_ANIM_WALK;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return SPEAR_ANIM_WALK;
        default:                             return ENEMY_ANIM_WALK;
    }
}
static u8 enemyAnimWalkUp(const Enemy* e) {
    if (enemySkateMode) return enemyAnimIdle(e);
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_WALK_UP;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_WALK_UP;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_ANIM_WALK_UP;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_WALK_UP;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_ANIM_WALK_UP;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return HAMMER_ANIM_WALK_UP;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return SPEAR_ANIM_WALK_UP;
        default:                             return ENEMY_ANIM_WALK_UP;
    }
}
static u8 enemyAnimKick(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_KICK;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_JUMP;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_IDLE;   // no tiene
        default:                             return ENEMY_ANIM_KICK;
    }
}
static u8 enemyAnimPunchFront(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_PUNCH_FRONT;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_SLASH_LONG;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_IDLE;   // no tiene
        default:                             return ENEMY_ANIM_PUNCH_FRONT;
    }
}
static u8 enemyAnimUppercut(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_UPPERCUT;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_SLASH_MID;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_IDLE;   // no tiene
        default:                             return ENEMY_ANIM_PUNCH;
    }
}
static u8 enemyAnimExplode(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_EXPLODE;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_EXPLODE;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_ANIM_EXPLODE;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_EXPLODE;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_ANIM_EXPLODE;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return HAMMER_ANIM_EXPLODE;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return SPEAR_ANIM_EXPLODE;
        default:                             return ENEMY_ANIM_EXPLODE;
    }
}
// (15/10) Golpe recibido en 4 poses a mano (blanco de espada y de cuchillo).
// (21/10) Gustavo: se veia raro. Las poses de la fila no son una secuencia
// (encorvado, pateado hacia atras, parado con la espada adelante, encorvado
// con la espada abajo: cada una mira para un lado distinto) sino golpes
// distintos, como los tres del morado (ENEMY_ANIM_HIT_1..3). Ahora cada golpe
// muestra UNA pose quieta todo el HURT, alternando como el morado: f0, f1 y f3
// (la f2, de pie con la espada adelante, es la recuperacion: los ultimos
// ENEMY_HURT_RECOVER_TICKS).
#define ENEMY_HURT_RECOVER_TICKS 3
static const u8 whiteHurtPose[3] = { 0, 1, 3 };
#define ENEMY_HURT_TICKS       12
#define ENEMY_HURT_POSE_TICKS   3
static inline bool enemyHurt4(const Enemy* e) {
    return e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE;
}
static u8 enemyAnimHit(Enemy* e) {
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) {      // (08/11) 3 del arcade, alternando
        static const u8 oh[3] = { ORANGE_ANIM_HIT, ORANGE_ANIM_HIT2, ORANGE_ANIM_HIT3 };
        u8 a = oh[e->hitToggle];
        if (++e->hitToggle >= 3) e->hitToggle = 0;
        return a;
    }
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE)  return WHITE_ANIM_HIT;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE)  return KNIFE_ANIM_HIT;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN || e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN) return GUN_ANIM_HIT;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) return HAMMER_ANIM_HIT;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR)  return SPEAR_ANIM_HIT;
    u8 hitAnim = (u8)(((e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW)
                       ? YELLOW_ANIM_HIT_1 : ENEMY_ANIM_HIT_1) + e->hitToggle);
    if (++e->hitToggle >= 3) e->hitToggle = 0;
    return hitAnim;
}

// Devuelve la duración del ataque actual según el tipo de enemigo.
static u16 enemyAttackTime(const Enemy* e) {
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) {
        // El salto NO se mide por timer: dura lo que dure el arco (ver el
        // camino de ENEMY_ATTACK_JUMP en ENEMY_STATE_ATTACK). Se devuelve un
        // tope de seguridad por si algo lo dejara colgado en el aire.
        if (e->attackType == ENEMY_ATTACK_JUMP)
            return WHITE_JUMP_SAFETY;
        return WHITE_SLASH_TIME;
    }
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW)
        return (e->attackType == ENEMY_ATTACK_CATCH) ? YELLOW_CATCH_TIME
                                                     : YELLOW_THROW_TIME;
    switch (e->attackType) {                      // (06/10) los de arma
        case ENEMY_ATTACK_GUN:         return GUN_SHOOT_TIME;
        case ENEMY_ATTACK_TAUNT:       return GUN_TAUNT_TIME;
        case ENEMY_ATTACK_SPEAR_THROW: return SPEAR_THROW_TIME;
        default: break;
    }
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) {
        switch (e->attackType) {
            case ENEMY_ATTACK_KICK:    return ORANGE_KICK_TIME;
            case ENEMY_ATTACK_SHURIKEN: return ORANGE_SHURIKEN_TIME;
            case ENEMY_ATTACK_FRONT:   return ORANGE_PUNCH_TIME;
            default:                   return ORANGE_UPPERCUT_TIME;  // PUNCH
        }
    }
    return (e->attackType == ENEMY_ATTACK_KICK) ? ENEMY_KICK_TIME
                                                : ENEMY_PUNCH_TIME;
}

// Devuelve la duración de la explosión de muerte según el tipo.
static u16 enemyExplodeTime(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_EXPLODE_TIME;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_EXPLODE_TIME;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_EXPLODE_TIME;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_EXPLODE_TIME;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_EXPLODE_TIME;   // (22/10)
        // (29/10) La lanza y (31/10) el martillo mueren con la muerte del
        // purple (6 frames x 8 ticks, armada en la fila de explosion de su
        // hoja por tools/spear_purple_death.py / hammer_purple_death.py).
        // (08/11) Ahora con los 9 cuadros de la muerte del arcade (el ultimo, el mas
        // grande, faltaba) a 4 ticks cada uno, como la ROM: FW_DEATH_TIME = 36.
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER:
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return FW_DEATH_TIME;
        default:                             return ENEMY_EXPLODE_TIME;
    }
}

// (08/11) Los de martillo y lanza llevan sus cuadros de la muerte a mano (9 x 4 ticks): la
// hoja va a 6 ticks por cuadro y se veia lenta y se cortaba antes del ultimo cuadro.
// (13/11) Tambien el amarillo (boomerang): su explosion tiene 6 cuadros, no 9.
// (08/12) Y todos los demas foot soldiers menos el morado y el naranja (que van con la auto-animacion de su hoja a 4 ticks):
// white, knife, gun y fan tambien, para que dure lo mismo (antes iban a 5-8 ticks por cuadro y se veian lentos).
static bool enemyDeathManual(const Enemy* e) {
    return e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER || e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW || e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE  || e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN   ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN;
}

// Cuadros de la fila de explosion normal (la de boca abajo siempre tiene 9: FW_DEATH_FRAMES).
// (08/12) Todas de 11 cuadros (antes el amarillo 6, el martillo y la lanza 9).
static u16 enemyDeathFrames(const Enemy* e) {
    (void)e;
    return FW_DEATH_BACK_FRAMES;
}

// Ticks que le quedan a la muerte despues de la caida (se retoma desde el cuadro tirado, el 1).
static u16 enemyExplodeResume(const Enemy* e) {
    u16 t = enemyExplodeTime(e);
    return (u16)(t - t / (enemyDeathManual(e) ? enemyDeathFrames(e) : 6));
}

// (22/10) El del fusil muere con la hoja del naranja: el cuerpo tirado va
// GUN_DEATH_DROP px mas arriba en la celda, asi que se baja el sprite (los
// pies "dentro del frame" quedan mas arriba). Lo resetea el spawn.
static void enemyDeathPose(Enemy* e) {
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN)
        e->footOffset = ENEMY_FOOT_OFFSET_GUN - GUN_DEATH_DROP;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN)
        e->footOffset = ENEMY_FOOT_OFFSET_FAN - GUN_DEATH_DROP;
}

// Devuelve el rango del hitbox del ataque actual según el tipo.
static s16 enemyAttackReach(const Enemy* e) {
    if (e->attackType == ENEMY_ATTACK_KICK) return ENEMY_HIT_RANGE_X;
    if (e->attackType == ENEMY_ATTACK_FRONT) return ENEMY_FRONT_REACH;
    if (e->attackType == ENEMY_ATTACK_SHURIKEN) return 0;  // no hitbox melee
    // UPPERCUT
    return ENEMY_UPPERCUT_REACH;
}

// ---------------------------------------------------------------------------
// COMBOS DEL FOOT SOLDIER MORADO (fiel al arcade)
// ---------------------------------------------------------------------------
// En el arcade el foot soldier lanza cadenas de 2-3 golpes (ATTACK S0 = puños,
// S1/S2 = variantes de patada): cada golpe es un PASO con su propia animación,
// duración y ventana de hitbox. El morado entra a ENEMY_STATE_ATTACK con un
// combo de N pasos; arranca en el paso 0 y al expirar su timer avanza al
// siguiente (reseteando attackHit para que cada golpe conecte una vez). El
// timer del estado es el del paso actual; los i-frames del jugador (45) hacen
// que una cadena completa rara vez conecte entera — como el knockback del
// arcade, el golpe 1 suele sacarte del alcance de los siguientes.
// (10/10) Paso con frames A MANO, medidos en el video del arcade: frame de la
// fila, cuantos frames de juego dura y cuanto avanza en X por frame (Q4:
// 16 = 1 px/f).
typedef struct AtkFrame { u8 frame; u8 dur; u8 spdQ4; } AtkFrame;

// (08/11) Caja de golpe por tramo del paso: activa con timer entre lo y hi
// (inclusive), cubre x0..x1 px hacia ADELANTE desde los pies (arcade attack_x).
typedef struct AtkBox { u8 hi, lo; s8 x0, x1; } AtkBox;

typedef struct {
    u8   anim;      // Índice de animación (ENEMY_ANIM_* del morado)
    u16  time;      // Duración total del paso (ticks, calzada a FAST 8 del sheet)
    u16  hitStart;  // Timer mínimo (inclusive) con hitbox activa
    u16  hitEnd;    // Timer máximo (inclusive) con hitbox activa
    s16  reach;     // Alcance del golpe (centro a centro)
    u16  lunge;     // Frames iniciales con desplazamiento en X (patada; 0 = fijo)
    const struct AtkFrame* fseq;   // (10/10) frames a mano (NULL = auto)
    u8   nseq;
    const struct AtkBox* box;      // (08/11) cajas por cuadro (NULL = hitStart/hitEnd/reach)
    u8   nbox;
} ComboStep;

// (10/10) REHECHOS con el video del arcade (ver MORADO_* en enemy.h). Los
// tiempos de hitbox son valores del timer, que cuenta hacia atras desde 'time'.
static const AtkFrame purpleSeqUpper[] = { {0, 8, 0}, {1, 17, 0}, {0, 7, 0} };
static const AtkFrame purpleSeqFront[] = { {0, 8, 0}, {1, 16, 0}, {0, 6, 0} };
// Patada voladora: agachado, sube (tuck), patada, baja (tuck) y aterriza.
static const AtkFrame purpleSeqKick[]  = { {0, 7, 0}, {1, 12, 44}, {2, 14, 29},
                                           {3, 9, 16}, {0, 9, 0} };
#define PSEQ(a) (a), (u8)(sizeof(a) / sizeof(AtkFrame))
// Pegado: uppercut, uppercut y cierra con el directo. Despues de cada golpe
// sigue solo si la tortuga quedo cerca (y no siempre): sale U, UU o UUD.
static const ComboStep purpleComboPunch[] = {
    { ENEMY_ANIM_PUNCH,       32, 12, 24, ENEMY_UPPERCUT_REACH, 0, PSEQ(purpleSeqUpper) },
    { ENEMY_ANIM_PUNCH,       32, 12, 24, ENEMY_UPPERCUT_REACH, 0, PSEQ(purpleSeqUpper) },
    { ENEMY_ANIM_PUNCH_FRONT, 30, 12, 22, ENEMY_FRONT_REACH,    0, PSEQ(purpleSeqFront) }
};
// Patada voladora sola (de frente, a media distancia). Pega con la pierna
// estirada: timer 32..19 = frames 19..32 del paso.
static const ComboStep purpleComboKick[] = {
    { ENEMY_ANIM_KICK, 51, 19, 32, ENEMY_HIT_RANGE_X, 0, PSEQ(purpleSeqKick) }
};
// Directo suelto.
static const ComboStep purpleComboFront[] = {
    { ENEMY_ANIM_PUNCH_FRONT, 30, 12, 22, ENEMY_FRONT_REACH, 0, PSEQ(purpleSeqFront) }
};

// ---------------------------------------------------------------------------
// COMBOS DEL FOOT SOLDIER BLANCO (espada larga)
// ---------------------------------------------------------------------------
// Mismo motor de pasos que el morado, pero con espada: no tiene punos ni
// patadas, tiene tres cortes (anims 3/4/5) y un salto con espadazo al caer
// (anims 6/7, que va por su propio camino porque necesita el arco vertical).
//
// FRONT = la ESTOCADA LARGA sola (anim 3). Es el ataque que define al enemigo:
// llega a 50px, mas que cualquier cosa del morado, y por eso no encadena --
// pega desde lejos y se recompone.
static const ComboStep whiteComboFront[] = {
    { WHITE_ANIM_SLASH_LONG, WHITE_SLASH_TIME,
      WHITE_LONG_HIT_START, WHITE_LONG_HIT_END, WHITE_SLASH_LONG_REACH, 0, NULL, 0 }
};
// PUNCH = pegado al jugador: los dos cortes medios encadenados (4 y despues 5),
// que es como se ve en el arcade cuando te tiene encima.
static const ComboStep whiteComboPunch[] = {
    { WHITE_ANIM_SLASH_MID,  WHITE_SLASH_TIME,
      WHITE_MID_HIT_START, WHITE_MID_HIT_END, WHITE_SLASH_MID_REACH,  0, NULL, 0 },
    { WHITE_ANIM_SLASH_MID2, WHITE_SLASH_TIME,
      WHITE_MID_HIT_START, WHITE_MID_HIT_END, WHITE_SLASH_MID2_REACH, 0, NULL, 0 }
};

// (08/11) ESPADA DEL ARCADE: un tajo por ataque, cuadros y cajas de la ROM
// (slash_sword 055948 / low_slash_sword 05598C: 5 cuadros x 4 ticks).
static const AtkFrame whiteArcSeq[] = { {0, 4, 0}, {1, 4, 0}, {2, 4, 0}, {3, 4, 0}, {4, 4, 0} };
// timer = time - 1 - transcurrido: cuadro 2 = transcurrido 8..11 -> timer 11..8; cuadro 3 = 12..15 -> 7..4
static const AtkBox whiteArcSlashBox[] = { {11, 8, 32, 43}, {7, 4, 15, 21} };
static const AtkBox whiteArcLowBox[]   = { {11, 8, 46, 61} };
static const ComboStep whiteArcSlash[] = {
    { WHITE_ANIM_SLASH_MID, WHITE_ARC_TIME, 0, 0, 0, 0, PSEQ(whiteArcSeq),
      whiteArcSlashBox, (u8)(sizeof(whiteArcSlashBox) / sizeof(AtkBox)) }
};
static const ComboStep whiteArcLow[] = {
    { WHITE_ANIM_SLASH_LONG, WHITE_ARC_TIME, 0, 0, 0, 0, PSEQ(whiteArcSeq),
      whiteArcLowBox, (u8)(sizeof(whiteArcLowBox) / sizeof(AtkBox)) }
};

// ---------------------------------------------------------------------------
// GOLPES DE LOS FOOT SOLDIERS CON ARMA (06/10): un solo paso cada uno.
// ---------------------------------------------------------------------------
static const ComboStep gunComboButt[] = {
    { GUN_ANIM_BUTT, GUN_BUTT_TIME, GUN_BUTT_HIT_START, GUN_BUTT_HIT_END, GUN_BUTT_REACH, 0, NULL, 0 }
};
static const ComboStep hammerComboSwing[] = {
    { HAMMER_ANIM_SWING, HAMMER_SWING_TIME, HAMMER_HIT_START, HAMMER_HIT_END, HAMMER_REACH, 0, NULL, 0 }
};
static const ComboStep spearComboThrust[] = {
    { SPEAR_ANIM_THRUST, SPEAR_THRUST_TIME, SPEAR_HIT_START, SPEAR_HIT_END, SPEAR_REACH, 0, NULL, 0 }
};
// (08/11) Arcade (spear_thrust 4 cuadros x 6 ticks; cajas ROM por cuadro; timer = time-1-transcurrido)
static const AtkFrame spearArcThrustSeq[] = { {0, 6, 0}, {1, 6, 0}, {2, 6, 0}, {1, 6, 0} };
static const AtkFrame spearArcThrowSeq[]  = { {0, 5, 0}, {1, 10, 0}, {2, 5, 0}, {3, 5, 0}, {4, 5, 0}, {5, 5, 0} };
static const AtkBox spearArcThrustBox[] = { {23, 18, 23, 33}, {17, 12, 39, 49}, {11, 6, 50, 60}, {5, 0, 23, 33} };
static const AtkFrame hammerArcSeq[] = { {0, 2, 0}, {1, 6, 0}, {2, 2, 0}, {3, 2, 0}, {4, 2, 0}, {5, 44, 0} };
static const AtkBox hammerArcBox[] = { {49, 48, 31, 41}, {47, 44, 43, 49} };
static const ComboStep hammerArcSmash[] = {
    { HAMMER_ANIM_SWING, HAMMER_ARC_TIME, 0, 0, 0, 0, PSEQ(hammerArcSeq),
      hammerArcBox, (u8)(sizeof(hammerArcBox) / sizeof(AtkBox)) }
};
static const AtkFrame gunArcShootSeq[] = { {0, 4, 0}, {1, 4, 0}, {2, 4, 0}, {3, 4, 0}, {0, 4, 0},
                                           {1, 4, 0}, {2, 4, 0}, {3, 4, 0}, {4, 8, 0} };
static const AtkFrame gunArcButtSeq[]  = { {0, 6, 0}, {1, 10, 0}, {2, 4, 0}, {3, 4, 0}, {4, 4, 0} };
static const AtkBox gunArcButtBox[] = { {21, 12, 30, 50} };
static const ComboStep gunArcShoot[] = {
    { GUN_ANIM_SHOOT, GUN_ARC_SHOOT_TIME, 0, 0, 0, 0, PSEQ(gunArcShootSeq), NULL, 0 }
};
static const ComboStep gunArcButt[] = {
    { GUN_ANIM_BUTT, GUN_ARC_BUTT_TIME, 0, 0, 0, 0, PSEQ(gunArcButtSeq),
      gunArcButtBox, (u8)(sizeof(gunArcButtBox) / sizeof(AtkBox)) }
};
// (09/11) ABANICO del arcade: tira (throw_axes 8/4/4/4 y el ultimo hasta las 3 ondas, agachado al
// final) y patada alta (high_kick_axe 8/6/6/6/8, pega en el 3er cuadro: la pierna arriba).
static const AtkFrame fanArcThrowSeq[] = { {0, 8, 0}, {1, 4, 0}, {2, 4, 0}, {3, 4, 0}, {4, 28, 0}, {5, 8, 0} };
static const AtkFrame fanArcKickSeq[]  = { {0, 8, 0}, {1, 6, 0}, {2, 6, 0}, {3, 6, 0}, {4, 8, 0} };
static const AtkBox fanArcKickBox[] = { {19, 14, 22, 50} };
static const ComboStep fanArcThrow[] = {
    { GUN_ANIM_SHOOT, FAN_ARC_THROW_TIME, 0, 0, 0, 0, PSEQ(fanArcThrowSeq), NULL, 0 }
};
static const ComboStep fanArcKick[] = {
    { GUN_ANIM_BUTT, FAN_ARC_KICK_TIME, 0, 0, 0, 0, PSEQ(fanArcKickSeq),
      fanArcKickBox, (u8)(sizeof(fanArcKickBox) / sizeof(AtkBox)) }
};
static const ComboStep spearArcThrust[] = {
    { SPEAR_ANIM_THRUST, SPEAR_ARC_THRUST_TIME, 0, 0, 0, 0, PSEQ(spearArcThrustSeq),
      spearArcThrustBox, (u8)(sizeof(spearArcThrustBox) / sizeof(AtkBox)) }
};
static const ComboStep spearArcThrow[] = {
    { SPEAR_ANIM_THROW, SPEAR_ARC_THROW_TIME, 0, 0, 0, 0, PSEQ(spearArcThrowSeq), NULL, 0 }
};

// (10/10) Blanco del CUCHILLO: frames a mano medidos en el video del arcade
// (ver KNIFE_* en enemy.h). Cada ataque es un paso solo.
// (08/11) Cuadros del arcade (throw_knife): 0,1,2,3,4,5 a 5/10/5/5/5/5 ticks; el cuchillo sale con el 3.
static const AtkFrame knifeSeqThrow[] = { {0, 5, 0}, {1, 10, 0}, {2, 5, 0}, {3, 5, 0},
                                          {4, 5, 0}, {5, 5, 0} };
static const AtkFrame knifeSeqStab[]  = { {0, 5, 0}, {1, 6, 0}, {2, 12, 0}, {0, 6, 0} };
static const AtkFrame knifeSeqKick[]  = { {0, 8, 0}, {1, 6, 16}, {2, 6, 16}, {1, 4, 0} };
// (08/11) Arcade: punalada 6/6/12/6 y patada alta de 5 cuadros 8/6/6/6/8, con cajas por cuadro.
static const AtkFrame knifeArcStabSeq[] = { {0, 6, 0}, {1, 6, 0}, {2, 12, 0}, {0, 6, 0} };
static const AtkFrame knifeArcKickSeq[] = { {0, 8, 0}, {1, 6, 0}, {2, 6, 0}, {3, 6, 0}, {4, 8, 0} };
// timer = time - 1 - transcurrido
static const AtkBox knifeArcStabBox[] = { {17, 6, 28, 34} };
static const AtkBox knifeArcKickBox[] = { {25, 20, 11, 18}, {19, 14, 11, 22} };
static const ComboStep knifeArcStab[] = {
    { KNIFE_ANIM_STAB, KNIFE_STAB_TIME, 0, 0, 0, 0, PSEQ(knifeArcStabSeq),
      knifeArcStabBox, (u8)(sizeof(knifeArcStabBox) / sizeof(AtkBox)) }
};
static const ComboStep knifeArcKick[] = {
    { KNIFE_ANIM_KICK, KNIFE_KICK_TIME, 0, 0, 0, 0, PSEQ(knifeArcKickSeq),
      knifeArcKickBox, (u8)(sizeof(knifeArcKickBox) / sizeof(AtkBox)) }
};
static const ComboStep knifeComboThrow[] = {
    { KNIFE_ANIM_THROW, 35, 0, 0, 0, 0, PSEQ(knifeSeqThrow) }
};
static const ComboStep knifeComboStab[] = {
    { KNIFE_ANIM_STAB, 29, 6, 17, KNIFE_STAB_REACH, 0, PSEQ(knifeSeqStab) }
};
static const ComboStep knifeComboKick[] = {
    { KNIFE_ANIM_KICK, 24, 4, 9, KNIFE_KICK_REACH, 0, PSEQ(knifeSeqKick) }
};

// (15/10) PATADA VOLADORA del blanco y del cuchillo: los mismos tiempos,
// avance y ventana de golpe que la del morado (purpleSeqKick). Frames de sus
// filas nuevas (gen_foot_white_unified.py): 0 despegue, 1 sube, 2 patada,
// 3 baja; aterriza con el 0.
static const ComboStep whiteComboFlyKick[] = {
    { WHITE_ANIM_KICK, 51, 19, 32, ENEMY_HIT_RANGE_X, 0, PSEQ(purpleSeqKick) }
};
static const ComboStep knifeComboFlyKick[] = {
    { KNIFE_ANIM_FLYKICK, 51, 19, 32, ENEMY_HIT_RANGE_X, 0, PSEQ(purpleSeqKick) }
};

// (08/11) NARANJA DEL ARCADE: un paso por ataque, con los cuadros y tiempos de
// la ROM (jab 054CC8, chop 054D02, swing 054D3C, patada alta 054D76, patada
// voladora 054ACE + 054B1C, tiro del shuriken 055A24). Ventanas del timer
// (cuenta hacia atras) = los cuadros con caja de ataque del arcade.
static const AtkFrame orangeSeqHand[]  = { {0, 8, 0}, {1, 4, 0}, {2, 4, 0}, {3, 8, 0} };
static const AtkFrame orangeSeqHigh[]  = { {0, 8, 0}, {1, 6, 0}, {2, 6, 0}, {3, 6, 0}, {4, 8, 0} };
static const AtkFrame orangeSeqKick[]  = { {0, 8, 0}, {1, 6, 32}, {2, 6, 32}, {3, 14, 24}, {2, 8, 16} };
static const AtkFrame orangeSeqLong[]  = { {0, 8, 0}, {1, 6, 48}, {2, 6, 48}, {3, 14, 36}, {2, 8, 24} };
static const AtkFrame orangeSeqThrow[] = { {0, 5, 0}, {1, 10, 0}, {0, 5, 0}, {2, 5, 0}, {3, 5, 0}, {4, 5, 0} };
static const ComboStep orangeComboJab[]   = { { ORANGE_ANIM_PUNCH_FRONT, 24,  8, 15, 31, 0, PSEQ(orangeSeqHand) } };
static const ComboStep orangeComboChop[]  = { { ORANGE_ANIM_UPPERCUT,    24,  8, 15, 30, 0, PSEQ(orangeSeqHand) } };
static const ComboStep orangeComboSwing[] = { { ORANGE_ANIM_SWING,       24,  8, 15, 28, 0, PSEQ(orangeSeqHand) } };
static const ComboStep orangeComboHigh[]  = { { ORANGE_ANIM_HIGHKICK,    34, 14, 25, 33, 0, PSEQ(orangeSeqHigh) } };
static const ComboStep orangeComboKick[]  = { { ORANGE_ANIM_KICK,        42,  8, 21, 30, 0, PSEQ(orangeSeqKick) } };
static const ComboStep orangeComboLong[]  = { { ORANGE_ANIM_KICK,        42,  8, 21, 30, 0, PSEQ(orangeSeqLong) } };
// (08/11) Los mismos ataques del arcade en la hoja del morado.
static const ComboStep purpleArcJab[]   = { { ENEMY_ANIM_PUNCH_FRONT, 24,  8, 15, 31, 0, PSEQ(orangeSeqHand) } };
static const ComboStep purpleArcChop[]  = { { ENEMY_ANIM_PUNCH,       24,  8, 15, 30, 0, PSEQ(orangeSeqHand) } };
static const ComboStep purpleArcSwing[] = { { ENEMY_ANIM_SWING,       24,  8, 15, 28, 0, PSEQ(orangeSeqHand) } };
static const ComboStep purpleArcHigh[]  = { { ENEMY_ANIM_HIGHKICK,    34, 14, 25, 33, 0, PSEQ(orangeSeqHigh) } };
static const ComboStep purpleArcKick[]  = { { ENEMY_ANIM_KICK,        42,  8, 21, 30, 0, PSEQ(orangeSeqKick) } };
static const ComboStep yellowComboJab[]   = { { YELLOW_ANIM_PUNCH_FRONT, 24,  8, 15, 31, 0, PSEQ(orangeSeqHand) } };
static const ComboStep yellowComboChop[]  = { { YELLOW_ANIM_UPPERCUT,    24,  8, 15, 30, 0, PSEQ(orangeSeqHand) } };
static const ComboStep yellowComboSwing[] = { { YELLOW_ANIM_SWING,       24,  8, 15, 28, 0, PSEQ(orangeSeqHand) } };
static const ComboStep yellowComboHigh[]  = { { YELLOW_ANIM_HIGHKICK,    34, 14, 25, 33, 0, PSEQ(orangeSeqHigh) } };
static const ComboStep yellowComboKick[]  = { { YELLOW_ANIM_KICK,        42,  8, 21, 30, 0, PSEQ(orangeSeqKick) } };
static const ComboStep yellowComboLong[]  = { { YELLOW_ANIM_KICK,        42,  8, 21, 30, 0, PSEQ(orangeSeqLong) } };
static const ComboStep orangeComboThrow[] = { { ORANGE_ANIM_SHURIKEN,    ORANGE_SHURIKEN_TIME, 0, 0, 0, 0, PSEQ(orangeSeqThrow) } };

static bool enemyHasWeapon(u8 type) {
    return type == ENEMY_TYPE_FOOT_SOLDIER_GUN ||
           type == ENEMY_TYPE_FOOT_SOLDIER_FAN ||
           type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER ||
           type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR;
}

// Devuelve la tabla del combo según el tipo de enemigo y de ataque. El naranja
// no usa combos → comboLen queda en 0 y va por el camino simple.
static const ComboStep* comboStepsFor(u8 type, u8 attackType) {
    (void)attackType;
    if (type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) {           // (08/11) arcade
        switch (attackType) {
            case ENEMY_ATTACK_FRONT:    return orangeComboJab;
            case ENEMY_ATTACK_SWING:    return orangeComboSwing;
            case ENEMY_ATTACK_HIGHKICK: return orangeComboHigh;
            case ENEMY_ATTACK_KICK:     return orangeComboKick;
            case ENEMY_ATTACK_FLYKICK:  return orangeComboLong;
            case ENEMY_ATTACK_SHURIKEN: return orangeComboThrow;
            default:                    return orangeComboChop;   // PUNCH
        }
    }
    if (YELLOW_ARCADE_AI && type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) {   // (08/11) arcade
        switch (attackType) {
            case ENEMY_ATTACK_FRONT:    return yellowComboJab;
            case ENEMY_ATTACK_SWING:    return yellowComboSwing;
            case ENEMY_ATTACK_HIGHKICK: return yellowComboHigh;
            case ENEMY_ATTACK_KICK:     return yellowComboKick;
            case ENEMY_ATTACK_FLYKICK:  return yellowComboLong;
            default:                    return yellowComboChop;   // PUNCH
        }
    }
    if (type == ENEMY_TYPE_FOOT_SOLDIER_GUN) {
        if (GUN_ARCADE_AI)
            return (attackType == ENEMY_ATTACK_GUN) ? gunArcShoot : gunArcButt;
        return gunComboButt;
    }
    if (type == ENEMY_TYPE_FOOT_SOLDIER_FAN)                    // (09/11)
        return (attackType == ENEMY_ATTACK_GUN) ? fanArcThrow : fanArcKick;
    if (type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) return HAMMER_ARCADE_AI ? hammerArcSmash : hammerComboSwing;
    if (type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR) {
        if (SPEAR_ARCADE_AI)
            return (attackType == ENEMY_ATTACK_SPEAR_THROW) ? spearArcThrow : spearArcThrust;
        return spearComboThrust;
    }
    if (type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) {
        if (attackType == ENEMY_ATTACK_KNIFE_THROW) return knifeComboThrow;
        if (attackType == ENEMY_ATTACK_FLYKICK)     return knifeComboFlyKick;
        if (KNIFE_ARCADE_AI)
            return (attackType == ENEMY_ATTACK_KICK) ? knifeArcKick : knifeArcStab;
        return (attackType == ENEMY_ATTACK_KICK) ? knifeComboKick : knifeComboStab;
    }
    if (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) {
        if (WHITE_ARCADE_AI)                                        // (08/11) arcade
            return (attackType == ENEMY_ATTACK_PUNCH) ? whiteArcSlash : whiteArcLow;
        if (attackType == ENEMY_ATTACK_FLYKICK) return whiteComboFlyKick;
        return (attackType == ENEMY_ATTACK_PUNCH) ? whiteComboPunch
                                                  : whiteComboFront;
    }
    if (type == ENEMY_TYPE_FOOT_SOLDIER) {                  // (08/11) hoja del arcade
        switch (attackType) {
            case ENEMY_ATTACK_KICK:     return purpleArcKick;
            case ENEMY_ATTACK_SWING:    return purpleArcSwing;
            case ENEMY_ATTACK_HIGHKICK: return purpleArcHigh;
            case ENEMY_ATTACK_FRONT:    return purpleArcJab;
            default:                    return purpleArcChop;   // PUNCH
        }
    }
    switch (attackType) {
        case ENEMY_ATTACK_KICK:  return purpleComboKick;
        case ENEMY_ATTACK_PUNCH: return purpleComboPunch;
        default:                 return purpleComboFront;   // FRONT
    }
}

static u8 comboLengthFor(u8 type, u8 attackType) {
    if (type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE ||
        type == ENEMY_TYPE_FOOT_SOLDIER) return 1;           // (08/11) un golpe por ataque (arcade)
    if (enemyHasWeapon(type) || type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) return 1;
    if (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) {
        // El salto va por fuera del motor de combos (necesita el arco en Z).
        if (attackType == ENEMY_ATTACK_JUMP) return 0;
        if (WHITE_ARCADE_AI) return 1;                               // un tajo por ataque
        return (attackType == ENEMY_ATTACK_PUNCH)
               ? (u8)(sizeof(whiteComboPunch) / sizeof(ComboStep))
               : (u8)(sizeof(whiteComboFront) / sizeof(ComboStep));
    }
    switch (attackType) {
        case ENEMY_ATTACK_KICK:  return (u8)(sizeof(purpleComboKick)  / sizeof(ComboStep));
        case ENEMY_ATTACK_PUNCH: return (u8)(sizeof(purpleComboPunch) / sizeof(ComboStep));
        default:                 return (u8)(sizeof(purpleComboFront) / sizeof(ComboStep));
    }
}

// ---------------------------------------------------------------------------
// UTILIDADES
// ---------------------------------------------------------------------------
static s16 absS16(s16 v) {
    return (v < 0) ? -v : v;
}

static s16 clampS16(s16 val, s16 minVal, s16 maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

static s16 distS16(s16 a, s16 b) {
    return absS16(a - b);
}

// (14/11) Paredes de la voltereta (ver enemySetWallProbe en enemy.h).
static EnemyWallProbe flyWallProbe = NULL;
void enemySetWallProbe(EnemyWallProbe probe) { flyWallProbe = probe; }

// (15/11) Reporte de la comunidad (0.5.5): en el nivel de la patineta quedaba una pared invisible a la
// derecha. Ese nivel tiene la camara fija (levelW = 320: lo que corre es el fondo), asi que el borde
// de la pantalla contaba como "pared del nivel" para los que salen volando (muerte / llave /
// derribo) y se pegaban contra el aire. Con enemySetOpenRight(TRUE) (stage_level lo pone cuando el
// nivel tiene autoScrollQ) esos vuelos no tienen pared a la derecha: siguen de largo, fuera de la
// pantalla (tope: justo afuera de la camara, para que el sprite no de la vuelta en el VDP).
static bool enemyOpenRight = FALSE;
void enemySetOpenRight(bool on) { enemyOpenRight = on; }

static s16 enemyMaxX(const Enemy* e) {
    s16 levelMax = e->levelMaxX - e->w;
    if (!e->wallXTop) return levelMax;        // nivel sin pared diagonal
    s16 laneRange = e->laneBottom - e->laneTop;
    if (laneRange <= 0) return levelMax;
    s32 wallRange = e->wallXBottom - e->wallXTop;
    s16 wallX     = e->wallXTop + lerpDiv16(wallRange, (s32)(e->y - e->laneTop), laneRange);   // (10/12) misma cuenta, ver fast_lerp.h
    s16 wallMax   = wallX - e->w;
    return (wallMax < levelMax) ? wallMax : levelMax;
}

// Cota derecha de los VUELOS (muerte, llave, derribo): la del nivel, o con enemySetOpenRight la
// camara + 330 (la celda del sprite queda toda afuera de la pantalla).
static s16 enemyFlyMaxX(const Enemy* e) {
    if (enemyOpenRight) return (s16)(e->cameraOffsetX + 330);
    return enemyMaxX(e);
}

// Cota izquierda de movimiento por tipo. El morado conserva la negativa
// (-w) para poder nacer con la voltereta por la espalda desde fuera de
// pantalla; el naranja (kiter) NUNCA retrocede a la izquierda del borde
// visible de la cámara: si se retirara hasta X negativa quedaría fuera
// del nivel, inalcanzable para el jugador (que no pasa del borde de la
// cámara) e imposible de matar.
static s16 enemyMinX(const Enemy* e) {
    if (e->state == ENEMY_STATE_SPAWNING) return -(s16)e->w;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE ||
        e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) return e->cameraOffsetX;
    // (06/10) Fusil y lanza tiran desde lejos: el CENTRO no sale de camara
    // (la celda es ancha por el arma, el borde de la celda si puede salir).
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN || e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN ||
        e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR)
        return (s16)(e->cameraOffsetX - e->w / 2 + 16);
    return -(s16)e->w;
}

// (14/11) Cota DERECHA de movimiento al perseguir/mantener distancia. enemyMaxX solo conoce el
// final del NIVEL: sin cota de camara a la derecha, un soldier que retrocedia/rodeaba (la lanza,
// la pistola, el abanico: guardan distancia) se iba caminando hacia la derecha fuera de la
// pantalla, hasta 1000+ px; con la camara clavada (parada obligatoria) la tortuga no puede
// alcanzarlo y queda inmatable (el X de 9 bits del VDP lo dibujaba "teletransportado" al medio
// caminando en el lugar). Igual que enemyMinX: los de arma largan el CENTRO dentro de camara; el
// resto no pasa del borde derecho con el borde izquierdo de la celda. Entrando (SPAWNING) no rige.
// Solo para el movimiento normal: las caidas/vuelos/lanzamientos siguen con enemyMaxX.
static s16 enemyChaseMaxX(const Enemy* e) {
    s16 m = enemyMaxX(e);
    if (e->state == ENEMY_STATE_SPAWNING) return m;
    s16 lim = (s16)(e->cameraOffsetX + ENEMY_SCREEN_W);
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE:
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:
            lim = (s16)(lim - e->w / 2 - 8);
            break;
        default:
            break;
    }
    return (lim < m) ? lim : m;
}

// ---------------------------------------------------------------------------
// Salto del foot soldier BLANCO — un paso de física (29/09: punto fijo Q8)
// ---------------------------------------------------------------------------
// SUBIDA: la gravedad de las tortugas (apice de 107 px). Al entrar en la zona
// del apice (vel < WHITE_JUMP_BAND_Q) pasa a la gravedad de la caida lenta
// (14/09): el espadazo aereo se ve planeado, no plomada.
// El avance en X baja a WHITE_FALL_SPEED_X mientras cae (ver whiteJumpSpeedX).
static void whiteJumpStart(Enemy* e) {
    e->jumpVel  = WHITE_JUMP_V0_Q;
    e->jumpZq   = 0;
    e->jumpZ    = 0;
    e->gravTick = 0;
}

static void whiteJumpStep(Enemy* e) {
    e->jumpZq += e->jumpVel;
    e->jumpZ   = (s16)(e->jumpZq >> 8);
    e->jumpVel -= (e->jumpVel >= WHITE_JUMP_BAND_Q) ? WHITE_JUMP_GRAV_Q
                                                    : WHITE_FALL_GRAV_Q;
}

static void whiteJumpStop(Enemy* e) {
    e->jumpZ    = 0;
    e->jumpZq   = 0;
    e->jumpVel  = 0;
    e->gravTick = 0;
}

// px/frame de avance horizontal segun la fase del salto (ver arriba).
static s16 whiteJumpSpeedX(const Enemy* e) {
    return (e->jumpVel > 0) ? WHITE_JUMP_SPEED : WHITE_FALL_SPEED_X;
}

// ---------------------------------------------------------------------------
// IA DE GRUPO — atacantes simultáneos
// ---------------------------------------------------------------------------
static u8 enemiesAttacking = 0;

// --- Reparto de targets en 2 jugadores ---
// (14/09) Hasta 4 jugadores: el modo secreto de 4 tortugas reparte los
// enemigos entre los cuatro igual que antes entre dos.
static u8 enemyNumPlayers = 1;
static u8 enemyTargetCount[ENEMY_MAX_TARGETS] = {0, 0, 0, 0};

void resetEnemyAI(u8 numPlayers) {
    enemiesAttacking = 0;
    if (numPlayers < 1) numPlayers = 1;
    if (numPlayers > ENEMY_MAX_TARGETS) numPlayers = ENEMY_MAX_TARGETS;
    enemyNumPlayers = numPlayers;
    for (u8 i = 0; i < ENEMY_MAX_TARGETS; i++) enemyTargetCount[i] = 0;
    // (20/10) Dificultad segun jugadores (al empezar el nivel y cuando P2 se
    // suma en plena partida): ver difficulty.h.
    difficultySetPlayers(numPlayers);
}

static void releaseTarget(u8 target) {
    if (enemyTargetCount[target] > 0)
        enemyTargetCount[target]--;
}

// Ataques a distancia (shuriken, boomerang y su atrapada): no ocupan cupo de
// atacante melee.
static bool attackIsRanged(u8 attackType) {
    return attackType == ENEMY_ATTACK_SHURIKEN ||
           attackType == ENEMY_ATTACK_BOOMERANG ||
           attackType == ENEMY_ATTACK_CATCH ||
           attackType == ENEMY_ATTACK_GUN ||
           attackType == ENEMY_ATTACK_TAUNT ||
           attackType == ENEMY_ATTACK_SPEAR_THROW ||
           attackType == ENEMY_ATTACK_KNIFE_THROW;
}

static void leaveAttackState(Enemy* e) {
    // El shuriken es a distancia: no ocupa cupo de atacante melee, así que
    // tampoco lo libera (nunca lo incrementó — ver el trigger de ataque).
    if (e->state == ENEMY_STATE_ATTACK &&
        !attackIsRanged(e->attackType) && enemiesAttacking > 0)
        enemiesAttacking--;
}

// ---------------------------------------------------------------------------
// SISTEMA DE SHURIKENS — proyectiles del foot soldier naranja
// ---------------------------------------------------------------------------
static Shuriken shurikens[MAX_SHURIKENS];
static bool footIce;   // (20/12) nivel de nieve: el naranja es de hielo y tira bolas de nieve (ver enemySetFootIce)

void shurikenInit(void) {
    for (u16 i = 0; i < MAX_SHURIKENS; i++) {
        shurikens[i].active = 0;
        shurikens[i].sprite = NULL;
    }
}

static void shotFree(u16 i) {
    if (shurikens[i].sprite) SPR_releaseSprite(shurikens[i].sprite);
    shurikens[i].sprite = NULL;
    shurikens[i].active = 0;
}

// Slot libre del pool (o -1).
static s16 shotSlot(void) {
    for (u16 i = 0; i < MAX_SHURIKENS; i++)
        if (!shurikens[i].active) return (s16)i;
    return -1;
}

void shurikenSpawn(s16 x, s16 y, s8 dir, u8 palette) {
    s16 i = shotSlot();
    if (i < 0) return;
    shurikens[i].x = x;
    shurikens[i].y = y;
    shurikens[i].dir = dir;
    shurikens[i].cameraOffsetX = 0;
    shurikens[i].active = 1;
    shurikens[i].kind = SHOT_SHURIKEN;
    // (16/10) "foot shuriken (kunai) throw" del arcade. CH3: en CH2 lo
    // cortarian los golpes.
    XGM2_playPCMEx(shuriken_throw_sfx, sizeof(shuriken_throw_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
    shurikens[i].spark = 0;
    shurikens[i].acc = 0;
    shurikens[i].zq = 0;
    shurikens[i].sprite = SPR_addSprite(footIce ? &snowball_sprite : &shuriken_sprite,   // (20/12) nieve: bola de nieve
                                        x, y - ENEMY_FOOT_OFFSET_ORANGE + 40,
                                        TILE_ATTR(palette, FALSE, FALSE, FALSE));
    if (shurikens[i].sprite) {
        SPR_setDepth(shurikens[i].sprite, -(y) - 1);
        SPR_setHFlip(shurikens[i].sprite, (dir < 0));
    }
}

// (06/10) Bala del fusil: 'cx' es el centro (mundo), sale a la altura del cano
// y baja en diagonal. Sin sprite (VRAM llena) vuela igual.
void enemyBulletSpawn(s16 cx, s16 lane, s8 dir) {
    s16 i = shotSlot();
    if (i < 0) return;
    shurikens[i].x = cx;
    shurikens[i].y = lane;
    shurikens[i].dir = dir;
    shurikens[i].cameraOffsetX = 0;
    shurikens[i].active = 1;
    shurikens[i].kind = SHOT_BULLET;
    shurikens[i].spark = 0;
    shurikens[i].acc = 0;
    shurikens[i].zq = (s16)(GUN_MUZZLE_Z << 8);
    shurikens[i].sprite = SPR_addSprite(&foot_gun_fx, -32, -32,
                                        TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (shurikens[i].sprite) {
        SPR_setDepth(shurikens[i].sprite, -(lane) - 1);
        SPR_setHFlip(shurikens[i].sprite, (dir < 0));
        SPR_setAnimAndFrame(shurikens[i].sprite, 0, 0);
    }
}

// (06/10) Lanza tirada: 'cx' es el centro (mundo), recta a la altura de la mano.
void enemySpearSpawn(s16 cx, s16 lane, s8 dir) {
    s16 i = shotSlot();
    if (i < 0) return;
    shurikens[i].x = cx;
    shurikens[i].y = lane;
    shurikens[i].dir = dir;
    shurikens[i].cameraOffsetX = 0;
    shurikens[i].active = 1;
    shurikens[i].kind = SHOT_SPEAR;
    shurikens[i].spark = 0;
    shurikens[i].acc = 0;
    shurikens[i].zq = (s16)(SPEAR_PROJ_Z << 8);
    shurikens[i].sprite = SPR_addSprite(&foot_spear_fx, -100, -32,
                                        TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (shurikens[i].sprite) {
        SPR_setAutoAnimation(shurikens[i].sprite, FALSE);
        SPR_setDepth(shurikens[i].sprite, -(lane) - 1);
        SPR_setHFlip(shurikens[i].sprite, (dir < 0));
        SPR_setFrame(shurikens[i].sprite, 0);
    }
}

// (09/11) Onda del abanico (kind 08 del arcade): recta a 4 px/f, girando; atraviesa lo que toca
// y no se la puede romper.
static void enemyFanWaveSpawn(s16 cx, s16 lane, s8 dir) {
    s16 i = shotSlot();
    if (i < 0) return;
    shurikens[i].x = cx;
    shurikens[i].y = lane;
    shurikens[i].dir = dir;
    shurikens[i].cameraOffsetX = 0;
    shurikens[i].active = 1;
    shurikens[i].kind = SHOT_FAN;
    // (22/11) El sonido ya no es el del shuriken: es el disparo de Bebop (sfxBebopGun), UNA vez por ataque (en la 1ra
    // onda, ver el llamador): la muestra dura 0,57 s y las ondas salen cada 16 cuadros (0,27 s).
    shurikens[i].spark = 0;
    shurikens[i].acc = 0;
    shurikens[i].zq = (s16)(FAN_WAVE_Z << 8);
    shurikens[i].sprite = SPR_addSprite(&foot_fan_fx, -32, -32, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (shurikens[i].sprite) {
        SPR_setDepth(shurikens[i].sprite, -(lane) - 1);
        SPR_setHFlip(shurikens[i].sprite, (dir < 0));
        SPR_setAnimationLoop(shurikens[i].sprite, TRUE);
    }
}

// (10/10) Cuchillo del blanco: 'cx' es el centro (mundo), recto a la altura
// de la mano. Se rompe contra un golpe de la tortuga (pedazos).
static void enemyKnifeSpawn(s16 cx, s16 lane, s8 dir, u8 palette) {
    s16 i = shotSlot();
    if (i < 0) return;
    shurikens[i].x = cx;
    shurikens[i].y = lane;
    shurikens[i].dir = dir;
    shurikens[i].cameraOffsetX = 0;
    shurikens[i].active = 1;
    shurikens[i].kind = SHOT_KNIFE;
    XGM2_playPCMEx(shuriken_throw_sfx, sizeof(shuriken_throw_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
    shurikens[i].spark = 0;
    shurikens[i].acc = 0;
    shurikens[i].zq = (s16)(KNIFE_PROJ_Z << 8);
    shurikens[i].sprite = SPR_addSprite(&knife_proj, -64, -32,
                                        TILE_ATTR(palette, FALSE, FALSE, FALSE));
    if (shurikens[i].sprite) {
        SPR_setAutoAnimation(shurikens[i].sprite, FALSE);
        SPR_setDepth(shurikens[i].sprite, -(lane) - 1);
        SPR_setHFlip(shurikens[i].sprite, (dir < 0));
        SPR_setFrame(shurikens[i].sprite, 0);
    }
}

void shurikenUpdate(s16 camX) {
    for (u16 i = 0; i < MAX_SHURIKENS; i++) {
        Shuriken* s = &shurikens[i];
        if (!s->active) continue;
        s->cameraOffsetX = camX;

        if (s->kind == SHOT_BULLET) {
            if (s->spark) {
                // Chispas en el piso: no se mueve ni pega.
                if (--s->spark == 0) { shotFree(i); continue; }
            } else {
                u16 t = (u16)(s->acc + GUN_BULLET_Q);
                s->acc = (u8)(t & 0xFF);
                s->x += s->dir * (s16)(t >> 8);
                s->zq -= GUN_BULLET_DZQ;
                if (s->zq <= 0) {               // toco el piso: chispas
                    s->zq = 0;
                    s->spark = GUN_SPARK_TIME;
                    if (s->sprite) SPR_setAnimAndFrame(s->sprite, 1, 0);   // struck del arcade
                }
            }
            if (s->x < camX - 32 || s->x > camX + 320 + 32) { shotFree(i); continue; }
            if (s->sprite)
                SPR_setPosition(s->sprite, s->x - camX - 8,
                                s->y - (s->zq >> 8) - 20 - stageCamY);
            continue;
        }
        if (s->kind == SHOT_FAN) {
            u16 t = (u16)(s->acc + FAN_WAVE_Q);
            s->acc = (u8)(t & 0xFF);
            s->x += s->dir * (s16)(t >> 8);
            if (s->x < camX - FAN_WAVE_W || s->x > camX + 320 + FAN_WAVE_W) { shotFree(i); continue; }
            if (s->sprite)
                SPR_setPosition(s->sprite, s->x - camX - FAN_WAVE_W / 2,
                                s->y - FAN_WAVE_Z - 24 - stageCamY);
            continue;
        }
        if (s->kind == SHOT_KNIFE) {
            if (s->spark) {                     // struck del arcade: 3 cuadros x 3 ticks
                if (--s->spark == 0) { shotFree(i); continue; }
                if (s->sprite)
                    SPR_setFrame(s->sprite, (s16)(1 + (KNIFE_SPARK_TIME - s->spark) / 3));
            } else {
                u16 t = (u16)(s->acc + KNIFE_PROJ_Q);
                s->acc = (u8)(t & 0xFF);
                s->x += s->dir * (s16)(t >> 8);
            }
            if (s->x < camX - KNIFE_PROJ_W || s->x > camX + 320 + KNIFE_PROJ_W) { shotFree(i); continue; }
            if (s->sprite)
                SPR_setPosition(s->sprite, s->x - camX - KNIFE_PROJ_W / 2,
                                s->y - KNIFE_PROJ_Z - 14 - stageCamY);
            continue;
        }
        if (s->kind == SHOT_SPEAR) {
            if (s->spark) {                     // struck del arcade: 4 cuadros x 3 ticks
                if (--s->spark == 0) { shotFree(i); continue; }
                if (s->sprite)
                    SPR_setFrame(s->sprite, (s16)(1 + (SPEAR_SPARK_TIME - s->spark) / 3));
            } else {
                u16 t = (u16)(s->acc + SPEAR_PROJ_Q);
                s->acc = (u8)(t & 0xFF);
                s->x += s->dir * (s16)(t >> 8);
            }
            if (s->x < camX - SPEAR_PROJ_W || s->x > camX + 320 + SPEAR_PROJ_W) { shotFree(i); continue; }
            if (s->sprite)
                SPR_setPosition(s->sprite, s->x - camX - SPEAR_PROJ_W / 2,
                                s->y - SPEAR_PROJ_Z - 20 - stageCamY);
            continue;
        }

        s->x += s->dir * ORANGE_SHURIKEN_SPEED;

        // Fuera de pantalla (con margen de 32px a cada lado)
        if (s->x < camX - 32 || s->x > camX + 320 + 32) {
            shotFree(i);
            continue;
        }
        if (s->sprite)
            SPR_setPosition(s->sprite,
                            s->x - s->cameraOffsetX,
                            s->y - ENEMY_FOOT_OFFSET_ORANGE + 40 - stageCamY);
    }
}

void shurikenReleaseAll(void) {
    for (u16 i = 0; i < MAX_SHURIKENS; i++) shotFree(i);
}

// (01/11) Que proyectil dio en el ultimo shurikenCheckHitPlayer == TRUE: el
// shuriken y el cuchillo dan la reaccion LIVIANA (damagePlayerLight); la bala y
// la lanza siguen derribando.
static u8 lastShotKind;
bool shurikenLastHitLight(void) {
    return lastShotKind == SHOT_SHURIKEN || lastShotKind == SHOT_KNIFE;
}

// (15/12) El arcade suena lo mismo (turtle_hit_sounds[enemy_knife_throw = 24] = 0xA5) cuando el cuchillo tirado pega que cuando acuchilla.
void shurikenHitPlayerSfx(void) {
#if !TMNT_SLIM
    if (lastShotKind == SHOT_KNIFE) {
        XGM2_playPCMEx(knife_stab_sfx, sizeof(knife_stab_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        return;
    }
#endif
    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

bool shurikenCheckHitPlayer(s16 px, s16 py, s16* hitX) {
    // px = borde izquierdo del frame del jugador (frame de 104px)
    s16 pcx = px + PLAYER_SPRITE_W / 2;   // centro del jugador
    s16 pcy = py;                         // pies del jugador

    for (u16 i = 0; i < MAX_SHURIKENS; i++) {
        Shuriken* s = &shurikens[i];
        if (!s->active) continue;

        if (s->kind != SHOT_SHURIKEN) {
            // Bala (en vuelo) y lanza: el centro contra el de la tortuga y la
            // lane de -5 a +7 respecto de la del que tiro.
            if (s->spark) continue;                // ya pego / se rompio: solo la animacion
            s16 dy = pcy - s->y;
            s16 reachX = (s->kind == SHOT_SPEAR) ? 24 : 12;
            if (absS16(pcx - s->x) < reachX &&
                dy >= -FW_PROJ_DY_UP && dy <= FW_PROJ_DY_DOWN) {
                if (hitX) *hitX = s->x;
                lastShotKind = s->kind;
                // (08/11) Impacto del arcade: bala = burst, cuchillo/lanza = struck (se quedan un rato).
                if (s->kind == SHOT_FAN) return TRUE;      // (09/11) la onda sigue de largo
                if (s->sprite) {
                    if (s->kind == SHOT_BULLET) {
                        s->spark = GUN_SPARK_TIME;
                        SPR_setAnimAndFrame(s->sprite, 2, 0);
                    } else if (s->kind == SHOT_KNIFE) {
                        s->spark = KNIFE_SPARK_TIME;
                        SPR_setFrame(s->sprite, 1);
                    } else {
                        s->spark = SPEAR_SPARK_TIME;
                        SPR_setFrame(s->sprite, 1);
                    }
                } else {
                    shotFree(i);
                }
                return TRUE;
            }
            continue;
        }

        s16 scx = s->x + 8;   // centro del shuriken (16px wide → +8)
        s16 scy = s->y;

        if (absS16(pcx - scx) < 16 && absS16(pcy - scy) < 16) {
            // Impacto: destruir el shuriken
            if (hitX) *hitX = scx;
            lastShotKind = SHOT_SHURIKEN;
            shotFree(i);
            return TRUE;
        }
    }
    return FALSE;
}

bool shurikenBreakByPlayerAttack(const Player* p) {
    // La hitbox del ataque CUERPO A CUERPO de la tortuga (MISMA geometría que
    // contra los enemigos: playerAttackHits) rompe los shurikens que cruza: el
    // proyectil desaparece SIN dañar al jugador. Devuelve TRUE si rompió
    // alguno (para tocar un SFX). Se llama por jugador, ANTES de
    // shurikenCheckHitPlayer: un shuriken roto este frame ya no pega.
    // (23/09) SOLO cuerpo a cuerpo: la patada voladora NO rompe shurikens.
    // El jugador no puede limpiar la pantalla saltando; para cortar el tiro
    // hay que estar en el piso y golpear.
    // (06/10) La lanza tirada tambien se rompe; la bala del fusil no.
    if (isPlayerJumpKicking(p)) return FALSE;
    // (10/12) Ralentizaciones: sin golpe activo playerAttackHits devuelve FALSE para todos (es lo primero que mira): se sale antes
    // de recorrer los proyectiles. Se llama por tortuga y por cuadro en todos los niveles. Mismo resultado.
    if (!isPlayerAttackActive(p)) return FALSE;

    bool broke = FALSE;
    for (u16 i = 0; i < MAX_SHURIKENS; i++) {
        if (!shurikens[i].active || shurikens[i].kind == SHOT_BULLET ||
            shurikens[i].kind == SHOT_FAN) continue;     // (09/11) la onda no se rompe
        if (shurikens[i].spark) continue;
        s16 scx = (shurikens[i].kind == SHOT_SPEAR) ? shurikens[i].x
                                                     : shurikens[i].x + 8;
        s16 scy = shurikens[i].y;       // lane (pies) del lanzador = la del shuriken
        if (playerAttackHits(p, scx, scy)) {
            if (shurikens[i].kind == SHOT_KNIFE) {
                // (10/10) El cuchillo se parte: quedan los pedazos un rato.
                shurikens[i].spark = KNIFE_SPARK_TIME;
                if (shurikens[i].sprite) SPR_setFrame(shurikens[i].sprite, 1);
            } else if (shurikens[i].kind == SHOT_SPEAR && shurikens[i].sprite) {
                // (08/11) La lanza tambien se parte (struck del arcade).
                shurikens[i].spark = SPEAR_SPARK_TIME;
                SPR_setFrame(shurikens[i].sprite, 1);
            } else {
                shotFree(i);
            }
            broke = TRUE;
        }
    }
    return broke;
}


// ---------------------------------------------------------------------------
// BOOMERANG del foot soldier AMARILLO (29/09) -- ver enemy.h
// ---------------------------------------------------------------------------
// Convencion de coordenadas, la del shuriken: 'lane' es la profundidad (los
// pies del que lo tiro) y el sprite se dibuja BOOM_Z px mas arriba, a la
// altura de la mano. 'xq' es la X de mundo del CENTRO, en Q8.
//
// El duenio se guarda como puntero (los Enemy viven en arreglos static de la
// escena, no se mueven) y el enlace es DOBLE: owner->boomSlot tiene que
// apuntar a este boomerang. Si no coincide (el soldier murio y su lugar lo
// ocupo otro spawn, que arranca con boomSlot = -1) el boomerang queda
// huerfano: sigue de largo y se suelta al salir de camara.
typedef enum { BOOM_OFF, BOOM_FLY, BOOM_IMPACT, BOOM_BROKEN } BoomState;

typedef struct {
    Sprite* sprite;
    Enemy*  owner;       // NULL = huerfano
    s32     xq;          // X de mundo del centro, Q8
    s16     vx;          // px/frame en Q8 (+ derecha)
    s16     lane;        // profundidad (pies)
    u16     life;        // frames de vuelo que le quedan (seguridad)
    u8      state;       // BoomState
    u8      timer;       // impacto / roto: frames hasta soltarlo
    u8      back;        // 1 = ya se dio vuelta (volviendo)
    u8      tick;        // (08/11) cuadro del giro: 1 por tick, como el arcade
} Boomerang;

#define BOOM_ANIM_SPIN   0
#define BOOM_ANIM_IMPACT 1
#define BOOM_ANIM_BROKEN 2

static Boomerang boomerangs[MAX_BOOMERANGS];

u8 sprDefragLock = 0;
u16 sprDefragCount = 0;     // (09/11) cuantas veces se desfragmento (ver enemy.h)
void (*sprDefragHook)(void) = NULL;     // (13/12) ver enemy.h
void sprReupload(Sprite* s) { if (s) s->status |= 0x0004; }      // (17/12) NEED_TILES_UPLOAD (privado de sprite_eng.c; igual que scenes.c)

// (20/12) SPR_update SIN CUADROS "DE OTRO SPRITE" (ver enemy.h). Bits privados de sprite_eng.c (SGDK 2.11).
#define SPRS_NEED_FRAME   0x0002      // NEED_FRAME_UPDATE
#define SPRS_NEED_TILES   0x0004      // NEED_TILES_UPLOAD
#define SPRS_PEND_MAX     16
#define SPRS_DEFRAG_WIN   30          // cuadros despues de una desfragmentacion en los que se tapan los que no recibieron sus tiles
static Sprite* sprPend[SPRS_PEND_MAX];   // sprites nuevos cuyo primer cuadro SGDK todavia no subio
static u8  sprPendN;
static u32 sprDefragAt;                  // vtimer de la ultima desfragmentacion de sprVramFits
u16 sprHideCount;

// Saca de la tabla de sprites del cuadro (vdpSpriteCache, que SPR_update dejo en la cola de DMA y se manda en el VBlank) las
// entradas que usan los tiles del bloque de 's' (las de sus espejos tambien: comparten bloque). y = 0 = fuera de pantalla.
static void sprBlankSat(const Sprite* s) {
    const u16 base = (u16)(s->attribut & 0x07FF);
    const u16 n = s->definition ? s->definition->maxNumTile : 0;
    if (!n) return;
    VDPSprite* v = vdpSpriteCache;
    for (u16 g = 0; g < SAT_MAX_SIZE; g++) {
        if ((u16)((v->attribut & 0x07FF) - base) < n) v->y = 0;
        if (!v->link) break;
        v = &vdpSpriteCache[v->link];
    }
    sprHideCount++;
}

void sprUpdateSafe(void) {
    // 1) candidatos: los que nunca pasaron por SPR_update (frame NULL) y los que quedaron pendientes el cuadro anterior
    Sprite* cand[SPRS_PEND_MAX];
    u8 nc = 0;
    for (Sprite* s = firstSprite; s && nc < SPRS_PEND_MAX; s = s->next) {
        if (!(s->status & SPR_FLAG_AUTO_TILE_UPLOAD)) continue;
        bool c = (s->frame == NULL);
        if (!c && (s->status & SPRS_NEED_FRAME))
            for (u8 k = 0; k < sprPendN; k++) if (sprPend[k] == s) { c = TRUE; break; }
        if (c) cand[nc++] = s;
    }
    SPR_update();
    // 2) primer cuadro demorado por el tope de DMA: SGDK le puso el cuadro (y lo dibuja) sin subir sus tiles
    sprPendN = 0;
    for (u8 k = 0; k < nc; k++) {
        Sprite* s = cand[k];
        if ((s->status & SPRS_NEED_FRAME) && s->frame) {
            sprPend[sprPendN++] = s;
            if (s->visibility) sprBlankSat(s);
        }
    }
    // 3) despues de desfragmentar: los mudados cuya subida no entro (siguen con NEED_TILES_UPLOAD) muestran lo que habia en el
    //    bloque nuevo (el HUD con pedazos de tortugas / foots).
    if (vtimer - sprDefragAt < SPRS_DEFRAG_WIN) {
        for (Sprite* s = firstSprite; s; s = s->next)
            if ((s->status & (SPRS_NEED_TILES | SPR_FLAG_AUTO_TILE_UPLOAD)) == (SPRS_NEED_TILES | SPR_FLAG_AUTO_TILE_UPLOAD) &&
                s->visibility && s->frame)
                sprBlankSat(s);
    }
}

// (27/11) Tiles que un nivel aparta para un sprite que NO puede fallar (el globo de la pizza del sewer):
// mientras sea != 0 los demas pedidos necesitan ese margen de mas. 0 = sin reserva (el resto de los niveles).
u16 sprVramReserve = 0;

bool sprVramFits(u16 need) {
    static u32 last = 0;
    need = (u16)(need + sprVramReserve);
    if (SPR_getLargestFreeVRAMBlock() >= need) return TRUE;
    if (SPR_getFreeVRAM() < need || sprDefragLock) return FALSE;
    if (vtimer - last < 30) return FALSE;
    last = vtimer;
    SPR_defragVRAM();
    sprDefragCount++;
    sprDefragAt = vtimer;                     // (20/12) ver sprUpdateSafe
    if (sprDefragHook) sprDefragHook();       // (13/12) la perforadora de la nieve se esconde hasta que le suban los tiles
    hudHealSoon();      // (31/10) la mudanza de bloques pide subir de golpe: puede perder tiles del HUD
    return SPR_getLargestFreeVRAMBlock() >= need;
}

void boomerangInit(void) {
    for (u16 i = 0; i < MAX_BOOMERANGS; i++) {
        boomerangs[i].state  = BOOM_OFF;
        boomerangs[i].sprite = NULL;
        boomerangs[i].owner  = NULL;
    }
}

// Suelta el enlace con el duenio (si sigue siendo suyo) y le da un respiro
// antes de volver a tirar: sin boomerang no tiene con que atacar.
static void boomDetach(u16 i) {
    Enemy* o = boomerangs[i].owner;
    if (o && o->boomSlot == (s8)i) {
        o->boomSlot = -1;
        if (o->attackCooldown < diffCooldown(ENEMY_ATTACK_COOLDOWN))
            o->attackCooldown = (u8)diffCooldown(ENEMY_ATTACK_COOLDOWN);
    }
    boomerangs[i].owner = NULL;
}

static void boomFree(u16 i) {
    boomDetach(i);
    if (boomerangs[i].sprite) SPR_releaseSprite(boomerangs[i].sprite);
    boomerangs[i].sprite = NULL;
    boomerangs[i].state  = BOOM_OFF;
}

void boomerangReleaseAll(void) {
    for (u16 i = 0; i < MAX_BOOMERANGS; i++) boomFree(i);
}

// Hay lugar para un boomerang mas? (slot libre + VRAM para su sprite). La IA
// lo pregunta ANTES de arrancar el lanzamiento: sin esto tiraria al aire.
static bool boomCanSpawn(void) {
    if (!sprVramFits(boomerang_sprite.maxNumTile)) return FALSE;
    u16 air = 0;
    bool slot = FALSE;
    for (u16 i = 0; i < MAX_BOOMERANGS; i++) {
        if (boomerangs[i].state == BOOM_OFF) slot = TRUE;
        else if (boomerangs[i].state == BOOM_FLY) air++;
    }
    return slot && air < BOOM_MAX_AIR;
}

static s8 boomSpawn(Enemy* e) {
    for (u16 i = 0; i < MAX_BOOMERANGS; i++) {
        Boomerang* b = &boomerangs[i];
        if (b->state != BOOM_OFF) continue;
        s16 cx = (s16)(e->x + e->w / 2 + e->dir * BOOM_SPAWN_DX);
        b->sprite = SPR_addSprite(&boomerang_sprite,
                                  cx - 16 - e->cameraOffsetX,
                                  e->y - BOOM_Z - 16 - stageCamY,
                                  TILE_ATTR(e->palette, FALSE, FALSE, FALSE));
        if (!b->sprite) return -1;
        SPR_setAutoAnimation(b->sprite, FALSE);       // el cuadro lo manda boomerangStep (1 tick c/u)
        SPR_setAnimAndFrame(b->sprite, BOOM_ANIM_SPIN, 0);
        SPR_setHFlip(b->sprite, (e->dir < 0));
        SPR_setDepth(b->sprite, -(e->y) - 1);
        b->owner = e;
        b->xq    = (s32)cx << 8;
        b->vx    = (s16)(e->dir * BOOM_V0);
        b->lane  = e->y;
        b->life  = BOOM_LIFE;
        b->state = BOOM_FLY;
        b->timer = 0;
        b->back  = 0;
        b->tick  = 0;
        return (s8)i;
    }
    return -1;
}

// El duenio lo atrapa: anim de lanzamiento del frame 3 al 0 (frames a mano,
// ver ENEMY_ATTACK_CATCH en updateEnemyN). Si esta en medio de un golpe
// recibido no hay atrapada que mostrar: el boomerang vuelve a la mano igual.
static void yellowCatch(Enemy* e) {
    if (!e->sprite) return;
    bool free = (e->state == ENEMY_STATE_CHASE || e->state == ENEMY_STATE_PATROL ||
                 (e->state == ENEMY_STATE_ATTACK &&
                  e->attackType == ENEMY_ATTACK_BOOMERANG));
    if (!free) return;
    leaveAttackState(e);   // el boomerang no ocupa cupo: no descuenta nada
    e->state      = ENEMY_STATE_ATTACK;
    e->attackType = ENEMY_ATTACK_CATCH;
    e->attackHit  = 1;     // no pega
    e->comboLen   = 0;
    e->timer      = YELLOW_CATCH_TIME;
    e->anim       = YELLOW_ANIM_THROW;
    SPR_setAutoAnimation(e->sprite, FALSE);
    SPR_setAnimAndFrame(e->sprite, YELLOW_ANIM_THROW, YELLOW_CATCH_FRAME0);
}

u8 boomerangStep(Player** pls, u8 nPl, s16 camX, s16 camY) {
    u8 ev = 0;
    for (u16 i = 0; i < MAX_BOOMERANGS; i++) {
        Boomerang* b = &boomerangs[i];
        if (b->state == BOOM_OFF) continue;

        // Impacto / roto: se queda quieto haciendo su anim y se va.
        if (b->state != BOOM_FLY) {
            if (b->timer > 0) b->timer--;
            if (b->timer == 0) { boomFree(i); continue; }
            {   // (08/11) struck del arcade: 2 ticks por cuadro
                u8 tot = (b->state == BOOM_IMPACT) ? BOOM_IMPACT_TIME : BOOM_BROKEN_TIME;
                SPR_setFrame(b->sprite, (s16)((tot - b->timer - 1) / 2));
            }
            SPR_setPosition(b->sprite, (s16)((b->xq >> 8) - 16 - camX),
                            (s16)(b->lane - BOOM_Z - 16 - camY));
            continue;
        }

        // --- Vuelo ---
        SPR_setFrame(b->sprite, (s16)(b->tick++ & 7));    // giro del arcade: 8 cuadros, 1 tick c/u
        Enemy* o = b->owner;
        if (o && (o->boomSlot != (s8)i || o->state == ENEMY_STATE_DEAD ||
                  o->state == ENEMY_STATE_INACTIVE || !o->sprite)) {
            // Se quedo sin duenio: sigue de largo a toda velocidad.
            boomDetach(i);
            o = NULL;
            b->vx = (b->vx < 0) ? -BOOM_V0 : BOOM_V0;
        }
        if (o) {
            // Acelera SIEMPRE hacia la mano del duenio: a la ida eso lo frena,
            // se da vuelta solo y vuelve (aunque el soldier se haya movido).
            s32 handQ = (s32)(o->x + o->w / 2 + o->dir * BOOM_HAND_DX) << 8;
            s8  toward = (handQ > b->xq) ? 1 : -1;
            b->vx += (s16)(toward * BOOM_ACC);
            if (b->vx >  BOOM_V0) b->vx =  BOOM_V0;
            if (b->vx < -BOOM_V0) b->vx = -BOOM_V0;
            if (!b->back && ((b->vx < 0) == (toward < 0)) && b->vx != 0)
                b->back = 1;
            // A la vuelta corrige la profundidad hacia la del duenio.
            if (b->back) {
                if (b->lane < o->y) b->lane = (s16)(b->lane + BOOM_LANE_SPEED);
                else if (b->lane > o->y) b->lane = (s16)(b->lane - BOOM_LANE_SPEED);
            }
        }
        b->xq += b->vx;
        s16 bcx = (s16)(b->xq >> 8);

        if (o) {
            // ATRAPADA: volviendo y a la altura de la mano.
            s16 hx = (s16)(o->x + o->w / 2 + o->dir * BOOM_HAND_DX);
            if (b->back && absS16((s16)(bcx - hx)) <= BOOM_CATCH_X &&
                absS16((s16)(b->lane - o->y)) <= BOOM_CATCH_Y) {
                yellowCatch(o);
                boomFree(i);
                continue;
            }
            if (b->life > 0) b->life--;
            if (b->life == 0) { boomFree(i); continue; }   // seguridad
        } else if (bcx < camX - 32 || bcx > camX + ENEMY_SCREEN_W + 32) {
            boomFree(i);                                    // huerfano, afuera
            continue;
        }

        // Golpe de una tortuga: se rompe (la patada voladora no, igual que el
        // shuriken: para cortarlo hay que estar en el piso y pegar).
        bool broke = FALSE;
        for (u8 k = 0; k < nPl && !broke; k++) {
            if (isPlayerJumpKicking(pls[k])) continue;
            if (playerAttackHits(pls[k], bcx, b->lane)) broke = TRUE;
        }
        if (broke) {
            boomDetach(i);
            b->state = BOOM_BROKEN;
            b->timer = BOOM_BROKEN_TIME;
            SPR_setAnimAndFrame(b->sprite, BOOM_ANIM_BROKEN, 0);
            SPR_setAnimationLoop(b->sprite, FALSE);
            ev |= BOOM_EV_BROKE;
        } else {
            // Contra las tortugas: una barra y se deshace.
            for (u8 k = 0; k < nPl; k++) {
                if (!playerCanBeHit(pls[k])) continue;
                s16 pcx = (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2);
                if (absS16((s16)(pcx - bcx)) >= BOOM_HIT_X) continue;
                if (absS16((s16)(getPlayerY(pls[k]) - b->lane)) >= BOOM_HIT_Y) continue;
                damagePlayer(pls[k], bcx);
                boomDetach(i);
                b->state = BOOM_IMPACT;
                b->timer = BOOM_IMPACT_TIME;
                SPR_setAnimAndFrame(b->sprite, BOOM_ANIM_IMPACT, 0);
                SPR_setAnimationLoop(b->sprite, FALSE);
                ev |= BOOM_EV_HIT;
                break;
            }
        }

        SPR_setPosition(b->sprite, (s16)(bcx - 16 - camX),
                        (s16)(b->lane - BOOM_Z - 16 - camY));
        SPR_setDepth(b->sprite, -(b->lane) - 1);
    }
    return ev;
}

// ---------------------------------------------------------------------------
// DINAMITA del foot soldier MORADO (18/09)
// ---------------------------------------------------------------------------
// Ataque GUIONADO: lo tira UNA vez el morado que se asoma por la escalera del
// 1-1 y cae SIEMPRE en el mismo punto. Por eso no hay pool -- hay un cartucho
// y una explosion -- y el vuelo no persigue a nadie: es una parabola fija
// entre la mano del que tira y el punto de caida.
//
// Convencion de coordenadas, la misma que el salto del jugador:
//   x  = X de mundo del CENTRO del cartucho
//   y  = LANE (profundidad). Interpola de la lane del que tira a la del punto
//        de caida, asi el sprite pasa por delante/detras segun corresponde.
//   z  = altura VISUAL sobre el piso. Solo se resta al dibujar.
//
// La altura es una recta de z0 a 0 MAS una parabola de TNT_ARC_APEX px, que es
// la misma cuenta del arco de la cinematica: 0 en las dos puntas y maxima en
// el medio.
// ---------------------------------------------------------------------------
typedef enum { TNT_OFF, TNT_FLYING, TNT_BOUNCE, TNT_BLAST } TntState;   // (14/11) + rebotes

static struct {
    TntState state;
    Sprite*  sprite;
    s16      x0, y0, z0;     // salida (mano del que tira)
    s16      x1, y1;         // caida (punto fijo)
    s16      x,  y,  z;      // posicion actual
    u16      t;              // frames transcurridos
    u8       palette;
    s16      xl;             // (14/11) donde toca el piso el vuelo (x1 menos lo que recorren los rebotes)
    s8       sgn;            // (14/11) hacia donde iba (-1/0/+1)
    u8       bounce;         // (14/11) rebote en curso (0 = el 1ro, 1 = el 2do)
    bool     big;            // (20/11) la explosion es la de Baxter (baxter_boom.c) y no la chica (sin VRAM)
} tnt;

// (10/12) RESERVA DE VRAM PARA LA EXPLOSION. En el 2-1 en CO-OP (2 tortugas + soldiers + el anillo del fondo) al
// explotar quedaban ~50 tiles de sprites libres: no entraba ni la explosion de Baxter (57) ni la chica (64) y la dinamita
// explotaba sin verse (el dano si). Ahora, mientras el cartucho vuela, se aparta un bloque del tamano de la explosion chica
// (un sprite escondido, sin animar) en cuanto haya lugar (sprVramFits, que desfragmenta si hace falta); al explotar se
// suelta y la explosion entra en ese hueco. Si nunca hubo lugar, queda como antes.
static Sprite* tntRsv;

static void tntReserveTry(void) {
    if (tntRsv) return;
    if (!sprVramFits(explosion_sprite.maxNumTile)) return;
    tntRsv = SPR_addSprite(&explosion_sprite, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (!tntRsv) return;
    SPR_setAutoAnimation(tntRsv, FALSE);
    SPR_setVisibility(tntRsv, HIDDEN);
}

static void tntReserveFree(void) {
    if (tntRsv) { SPR_releaseSprite(tntRsv); tntRsv = NULL; }
}

void tntInit(void) {
    tnt.state  = TNT_OFF;
    tnt.sprite = NULL;
    tntRsv     = NULL;                 // (10/12) como tnt.sprite: el motor de sprites ya se reinicio
    tnt.t      = 0;
    tnt.big    = FALSE;
    baxBoomForget();
}

void tntLaunch(s16 x, s16 y, s8 dir, s16 landX, s16 landY, u8 palette) {
    // Ya hay uno en el aire o explotando: no se encima otro (no deberia pasar,
    // el ataque es de una sola vez).
    if (tnt.state != TNT_OFF) return;

    // La mano esta en TNT_HAND_DX dentro del frame de 64px mirando a la
    // derecha; espejada cuando mira a la izquierda.
    s16 handDx = (dir >= 0) ? TNT_HAND_DX : (s16)(ENEMY_SPRITE_W_PURPLE - TNT_HAND_DX);

    tnt.x0 = (s16)(x + handDx);
    tnt.y0 = y;
    tnt.z0 = TNT_HAND_Z;
    tnt.x1 = landX;
    tnt.y1 = landY;
    tnt.sgn = (s8)((landX > tnt.x0) ? 1 : ((landX < tnt.x0) ? -1 : 0));
    tnt.xl  = (s16)(landX - tnt.sgn * (TNT_BOUNCE1_DX + TNT_BOUNCE2_DX));
    tnt.bounce = 0;
    tnt.x  = tnt.x0;
    tnt.y  = tnt.y0;
    tnt.z  = tnt.z0;
    tnt.t  = 0;
    tnt.palette = palette;

    // PRIORIDAD ALTA: el fuego del primer plano del 1-1 es un plano de alta
    // prioridad y se comia media explosion. El cartucho y el estallido van por
    // encima de todo el fondo, como en el arcade.
    tnt.sprite = SPR_addSprite(&tnt_sprite, 0, 0,
                               TILE_ATTR(palette, TRUE, FALSE, FALSE));
    // Sin sprite (VRAM llena) el cartucho igual VUELA y explota: el daño no
    // depende del sprite. Se ve raro pero no rompe la escena, que es la regla
    // que ya seguimos con los robots del final.
    tnt.state = TNT_FLYING;
    tntReserveTry();                   // (10/12) lugar para la explosion
}

// Dibuja el cartucho o la explosion en pantalla segun la camara.
// camY es 0 en el 1-1 (no hay scroll vertical) y el scroll real en el 2-1.
static void tntDraw(s16 camX, s16 camY) {
    if (!tnt.sprite) return;
    if (tnt.state == TNT_FLYING || tnt.state == TNT_BOUNCE) {
        SPR_setPosition(tnt.sprite,
                        (s16)(tnt.x - TNT_W / 2 - camX),
                        (s16)(tnt.y - tnt.z - TNT_W / 2 - camY));
        // Profundidad por lane, igual que todo el resto de la escena.
        SPR_setDepth(tnt.sprite, (s16)(-(tnt.y) - 1));
    } else {
        SPR_setPosition(tnt.sprite,
                        (s16)(tnt.x1 - TNT_EXPLOSION_W / 2 - camX),
                        (s16)(tnt.y1 - TNT_EXPLOSION_W / 2 - camY));
        SPR_setDepth(tnt.sprite, (s16)(-(tnt.y1) - 1));
    }
}

bool tntUpdate(s16 camX) { return tntUpdateEx(camX, 0); }

bool tntUpdateEx(s16 camX, s16 camY) {
    if (tnt.state == TNT_OFF) return FALSE;
    if (tnt.state != TNT_BLAST) tntReserveTry();   // (10/12) si al tirar no habia lugar, se sigue intentando en el vuelo

    if (tnt.state == TNT_FLYING) {
        tnt.t++;
        u16 T = TNT_FLIGHT_FRAMES;
        u16 t = (tnt.t > T) ? T : tnt.t;

        tnt.x = (s16)(tnt.x0 + ((s32)(tnt.xl - tnt.x0) * t) / T);
        tnt.y = (s16)(tnt.y0 + ((s32)(tnt.y1 - tnt.y0) * t) / T);
        // Recta de z0 a 0 + parabola de TNT_ARC_APEX (0 en las puntas)
        s32 base = (s32)tnt.z0 - ((s32)tnt.z0 * t) / T;
        s32 arc  = ((s32)TNT_ARC_APEX * 4 * t * (T - t)) / ((s32)T * T);
        tnt.z = (s16)(base + arc);

        if (tnt.t >= T) {
            // (14/11) Toco el piso: antes de explotar rebota dos veces.
            tnt.state  = TNT_BOUNCE;
            tnt.bounce = 0;
            tnt.t      = 0;
            tnt.z      = 0;
            tntDraw(camX, camY);
            return FALSE;
        }
        tntDraw(camX, camY);
        return FALSE;
    }

    if (tnt.state == TNT_BOUNCE) {
        tnt.t++;
        u16 B   = tnt.bounce ? TNT_BOUNCE2_FRAMES : TNT_BOUNCE1_FRAMES;
        s16 ap  = tnt.bounce ? TNT_BOUNCE2_APEX   : TNT_BOUNCE1_APEX;
        s16 dx  = tnt.bounce ? TNT_BOUNCE2_DX     : TNT_BOUNCE1_DX;
        s16 bx0 = tnt.bounce ? (s16)(tnt.xl + tnt.sgn * TNT_BOUNCE1_DX) : tnt.xl;
        u16 t   = (tnt.t > B) ? B : tnt.t;
        tnt.x = (s16)(bx0 + tnt.sgn * (s16)(((s32)dx * t) / B));
        tnt.z = (s16)(((s32)ap * 4 * t * (B - t)) / ((s32)B * B));
        if (tnt.t >= B) {
            if (!tnt.bounce) { tnt.bounce = 1; tnt.t = 0; tntDraw(camX, camY); return FALSE; }
            tnt.x = tnt.x1; tnt.z = 0;
            // Termino el ultimo rebote: el cartucho se convierte en la explosion. Se
            // reusa el MISMO slot de sprite: se libera el del tnt (9 tiles) y
            // se pide el de la explosion (64), asi nunca conviven los dos.
            if (tnt.sprite) SPR_releaseSprite(tnt.sprite);
            tnt.sprite = NULL;
            tntReserveFree();          // (10/12) el lugar apartado en el vuelo, para la explosion
            // (20/11) La explosion de Baxter (128x128), centrada donde la chica; si no entra en la VRAM, la chica de antes.
            // (11/12) En 2 jugadores (reales o CPU) siempre la mediana (explosion_sprite, 64x64): la grande solo en 1 jugador.
            tnt.big = (bool)(numJugadores() < 2) &&
                      baxBoomStart(tnt.x1, (s16)(tnt.y1 - TNT_EXPLOSION_W / 2), tnt.palette, camX, camY);
            if (!tnt.big) {
                tnt.sprite = SPR_addSprite(&explosion_sprite, 0, 0,
                                           TILE_ATTR(tnt.palette, TRUE, FALSE, FALSE));
                if (tnt.sprite) SPR_setAnimationLoop(tnt.sprite, FALSE);
            }
            tnt.state = TNT_BLAST;
            tnt.t     = 0;
            tntDraw(camX, camY);
            return TRUE;          // el frame del impacto (la escena toca el SFX)
        }
        tntDraw(camX, camY);
        return FALSE;
    }

    // --- Explosion ---
    tnt.t++;
    if (tnt.t >= (tnt.big ? BAXBOOM_TOTAL : TNT_EXPLOSION_FRAMES)) {
        if (tnt.sprite) SPR_releaseSprite(tnt.sprite);
        tnt.sprite = NULL;
        baxBoomRelease();
        tnt.big    = FALSE;
        tnt.state  = TNT_OFF;
        return FALSE;
    }
    if (tnt.big) baxBoomUpdate(camX, camY);
    tntDraw(camX, camY);
    return FALSE;
}

bool tntBlastActive(void) {
    return (bool)(tnt.state == TNT_BLAST && tnt.t <= TNT_BLAST_DMG_FRAMES);
}

s16 tntBlastX(void) { return tnt.x1; }
s16 tntBlastY(void) { return tnt.y1; }

bool tntBlastHits(s16 px, s16 py, s16 halfW) {
    if (!tntBlastActive()) return FALSE;
    return (bool)(absS16(px - tnt.x1) <= (s16)(TNT_BLAST_RADIUS_X + halfW) &&
                  absS16(py - tnt.y1) <= TNT_BLAST_RADIUS_Y);
}

void tntReleaseAll(void) {
    if (tnt.sprite) SPR_releaseSprite(tnt.sprite);
    tnt.sprite = NULL;
    tntReserveFree();                  // (10/12)
    baxBoomRelease();
    tnt.big    = FALSE;
    tnt.state  = TNT_OFF;
    tnt.t      = 0;
}

// ---------------------------------------------------------------------------
// TAPA VOLADORA de la alcantarilla (19/09)
// ---------------------------------------------------------------------------
// Mucho mas simple que el TNT: tiro RECTO por X, sin parabola ni punto de
// caida. Sale a la altura del pecho (LID_HAND_Z sobre los pies del que tira),
// mantiene la lane del que la tiro durante todo el vuelo y viaja hasta salir
// de camara, donde se libera el sprite.
//
// Por que no se consume al pegar: en el arcade la tapa sigue de largo y puede
// barrer a las dos tortugas. De que un mismo jugador no se coma dos golpes en
// frames seguidos se encarga la invencibilidad de playerCanBeHit(), que ya
// aplica damagePlayer -- no hace falta una mascara propia como en la explosion
// del TNT (esa SI la necesita porque el estallido dura 24 frames quieto).
// ---------------------------------------------------------------------------
static struct {
    u8      active;
    Sprite* sprite;
    s16     x, y, z;     // centro (mundo), lane, altura visual
    s8      dir;
    u8      friendly;    // 1 = devuelta de un golpe: ya no pega a las tortugas
    s8      owner;       // jugador que la devolvio (para el puntaje), -1 = nadie
    u8      hitMask;     // enemigos ya golpeados por ESTA tapa (bit por indice)
    u8      pal;         // (11/12) paleta (para reintentar el sprite)
} lids[LID_MAX];

void lidInit(void) {
    for (u16 i = 0; i < LID_MAX; i++) {
        lids[i].active = 0;
        lids[i].sprite = NULL;
    }
}

static void lidRelease(u16 i) {
    if (lids[i].sprite) SPR_releaseSprite(lids[i].sprite);
    lids[i].sprite = NULL;
    lids[i].active = 0;
}

void lidLaunch(s16 x, s16 y, s8 dir, u8 palette) {
    for (u16 i = 0; i < LID_MAX; i++) {
        if (lids[i].active) continue;

        // Las manos estan en LID_HAND_DX dentro del frame de 64px mirando a la
        // derecha; espejadas cuando mira a la izquierda.
        s16 handDx = (dir >= 0) ? LID_HAND_DX
                                : (s16)(ENEMY_SPRITE_W_PURPLE - LID_HAND_DX);
        lids[i].x   = (s16)(x + handDx);
        lids[i].y   = y;
        lids[i].z   = LID_HAND_Z;
        lids[i].dir = (dir >= 0) ? 1 : -1;
        lids[i].friendly = 0;
        lids[i].owner    = -1;
        lids[i].hitMask  = 0;
        lids[i].pal      = palette;
        // Prioridad alta por la misma razon que el TNT: que ningun plano de
        // primer plano se la coma. En el 2-1 da igual, pero es gratis.
        lids[i].sprite = SPR_addSprite(&lid_sprite, 0, 0,
                                       TILE_ATTR(palette, TRUE, FALSE, FALSE));
        // Sin sprite (VRAM llena) la tapa igual VUELA y hace daño: la hitbox no
        // depende del sprite. Misma regla que el cartucho de dinamita.
        lids[i].active = 1;
        return;
    }
    // Pool lleno: no se tira. Con las bocas de tormenta separadas como estan no
    // deberia pasar nunca.
}

void lidUpdate(s16 camX, s16 camY) {
    for (u16 i = 0; i < LID_MAX; i++) {
        if (!lids[i].active) continue;

        lids[i].x += (s16)(lids[i].dir * LID_SPEED);

        // Fuera de camara -> se libera el sprite y el slot.
        s16 sx = (s16)(lids[i].x - camX);
        if (sx < -(LID_W / 2 + LID_MARGIN) ||
            sx >  (s16)(ENEMY_SCREEN_W + LID_W / 2 + LID_MARGIN)) {
            lidRelease(i);
            continue;
        }

        // (11/12) Sin sprite al tirarla (no habia lugar): se reintenta cada cuadro mientras vuela.
        if (!lids[i].sprite) {
            lids[i].sprite = SPR_addSprite(&lid_sprite, 0, 0, TILE_ATTR(lids[i].pal, TRUE, FALSE, FALSE));
            if (lids[i].sprite && lids[i].friendly) SPR_setHFlip(lids[i].sprite, (bool)(lids[i].dir < 0));
        }
        if (lids[i].sprite) {
            SPR_setPosition(lids[i].sprite,
                            (s16)(sx - LID_W / 2),
                            (s16)(lids[i].y - lids[i].z - LID_H / 2 - camY));
            // Profundidad por lane, como el resto de la escena.
            SPR_setDepth(lids[i].sprite, (s16)(-(lids[i].y) - 1));
        }
    }
}

bool lidHits(s16 px, s16 py, s16 halfW, s16* outX) {
    for (u16 i = 0; i < LID_MAX; i++) {
        if (!lids[i].active) continue;
        if (lids[i].friendly) continue;   // devuelta: ahora es de las tortugas
        if (absS16(px - lids[i].x) > (s16)(LID_HIT_HALF_W + halfW)) continue;
        if (absS16(py - lids[i].y) > LID_HIT_RADIUS_Y) continue;
        if (outX) *outX = lids[i].x;
        return TRUE;
    }
    return FALSE;
}

// (23/09) DEVOLVER LA TAPA de un golpe cuerpo a cuerpo.
// La patada voladora no la devuelve (misma regla que el shuriken). Solo se
// devuelve UNA vez: al invertirse queda 'friendly' y deja de pegarle a las
// tortugas, asi que dos golpes seguidos del mismo swing no la dejan temblando
// en el lugar. Se le da vuelta el sprite para que la elipse acompañe el viaje.
bool lidReflectByPlayerAttack(const Player* p, s8 playerIdx) {
    if (isPlayerJumpKicking(p)) return FALSE;

    bool any = FALSE;
    for (u16 i = 0; i < LID_MAX; i++) {
        if (!lids[i].active || lids[i].friendly) continue;
        if (!playerAttackHits(p, lids[i].x, lids[i].y)) continue;
        lids[i].dir      = (s8)(-lids[i].dir);
        lids[i].friendly = 1;
        lids[i].owner    = playerIdx;
        lids[i].hitMask  = 0;
        if (lids[i].sprite)
            SPR_setHFlip(lids[i].sprite, (bool)(lids[i].dir < 0));
        any = TRUE;
    }
    return any;
}

// TRUE si una tapa DEVUELTA barre a este enemigo. Cada tapa golpea a cada
// enemigo UNA sola vez (mascara por indice): sin eso, con 5 px por frame le
// sacaria vida en cada frame que lo cruza. Si owner no es NULL sale ahi el
// jugador que la devolvio, para sumarle el punto si el golpe mata.
bool lidHitsEnemy(u16 enemyIdx, s16 ex, s16 ey, s16 halfW, s8* owner) {
    u8 bit = (u8)(1 << (enemyIdx & 7));
    for (u16 i = 0; i < LID_MAX; i++) {
        if (!lids[i].active || !lids[i].friendly) continue;
        if (lids[i].hitMask & bit) continue;
        if (absS16(ex - lids[i].x) > (s16)(LID_HIT_HALF_W + halfW)) continue;
        if (absS16(ey - lids[i].y) > LID_HIT_RADIUS_Y) continue;
        lids[i].hitMask |= bit;
        if (owner) *owner = lids[i].owner;
        return TRUE;
    }
    return FALSE;
}

// (10/12) Hay alguna tapa en vuelo (devuelta o no)? La nieve la pregunta antes de mover y chocar las tapas.
bool lidAnyActive(void) {
    for (u16 i = 0; i < LID_MAX; i++)
        if (lids[i].active) return TRUE;
    return FALSE;
}

// (26/11) Hay alguna tapa devuelta en vuelo? Para no recorrer los soldiers en cada cuadro por nada.
bool lidAnyFriendly(void) {
    for (u16 i = 0; i < LID_MAX; i++)
        if (lids[i].active && lids[i].friendly) return TRUE;
    return FALSE;
}

void lidReleaseAll(void) {
    for (u16 i = 0; i < LID_MAX; i++) lidRelease(i);
}

// ---------------------------------------------------------------------------
// SPAWN DE ENEMIGOS
// ---------------------------------------------------------------------------
// (08/11) Paleta de los foot soldiers en el ARCADE MODE. Las hojas (morado, naranja
// y las de arma) ya traen sus pixeles indexados a la paleta del juego; en ARCADE
// MODE se cambian las entradas de PAL2 por el color del arcade que cae en cada una
// (tools/gen_foot_arcade_pal.py: el mas usado por indice). Morado: 1-3; naranja:
// 7, 9 y 10; el resto se comparte. El 4 mezcla el blanco del ojo con el brillo de
// la piel (promedio); el 11 no lo usan ni el morado ni el naranja (queda el del juego).
static const u16 footArcadePal[16] = {
    RGB24_TO_VDPCOLOR(0xFF00FF), RGB24_TO_VDPCOLOR(0xA400D5), RGB24_TO_VDPCOLOR(0xCD83FF),
    RGB24_TO_VDPCOLOR(0xE69CFF), RGB24_TO_VDPCOLOR(0xFBEED4), RGB24_TO_VDPCOLOR(0xF6D594),
    RGB24_TO_VDPCOLOR(0xFFE662), RGB24_TO_VDPCOLOR(0xFF8300), RGB24_TO_VDPCOLOR(0x9C7B00),
    RGB24_TO_VDPCOLOR(0xDE7B00), RGB24_TO_VDPCOLOR(0xC50000), RGB24_TO_VDPCOLOR(0x990000),
    RGB24_TO_VDPCOLOR(0x9C9C9C), RGB24_TO_VDPCOLOR(0x838383), RGB24_TO_VDPCOLOR(0x626262),
    RGB24_TO_VDPCOLOR(0x000000)
};

// (10/12) PAL2 del 1-2 (April y las llamas nuevas): la de siempre con el slot 4 en blanco y el 6 en amarillo (tools/pal_l12.py).
static bool footPal12;
static u16  footPal12Buf[16];
void enemySetFootPal12(bool on) { footPal12 = on; }
static const u16* footPal12Of(const u16* base) {
    memcpy(footPal12Buf, base, 32);
    footPal12Buf[4] = 0x0EEE;      // blanco (7,7,7)
    footPal12Buf[6] = 0x00CE;      // amarillo (7,6,0)
    return footPal12Buf;
}

// (20/12) FOOT SOLDIER DE HIELO (solo el nivel de nieve): es el naranja (misma hoja, mismos golpes, tira lo mismo pero
// BOLAS DE NIEVE en vez de shuriken) con sus tres tonos de traje (slots 7, 9 y 10 de PAL2: naranja claro, naranja, rojo
// oscuro) pasados a la gama del celeste; el slot 11 (libre) pasa a blanco para la bola. Los slots 1-3 (el morado) y el resto no se tocan, y la explosion TNT (que usa
// el 7) no se usa en la nieve. tools/gen_snowball.py hace la bola.
void enemySetFootIce(bool on) { footIce = on; }
#define ICE_TONE_LIGHT  0x0EEA   // slot 7  (5,7,7) celeste palido
#define ICE_TONE_MID    0x0EA6   // slot 9  (3,5,7) celeste
#define ICE_TONE_DARK   0x0C62   // slot 10 (1,3,6) azul hielo
#define ICE_TONE_WHITE  0x0EEE   // slot 11 (7,7,7) blanco: libre en PAL2 (lo usa solo la bola de nieve)
static u16 footIceBuf[16];
static const u16* footIceOf(const u16* base) {
    if (base != footIceBuf) memcpy(footIceBuf, base, 32);
    footIceBuf[7]  = ICE_TONE_LIGHT;
    footIceBuf[9]  = ICE_TONE_MID;
    footIceBuf[10] = ICE_TONE_DARK;
    footIceBuf[11] = ICE_TONE_WHITE;
    return footIceBuf;
}

const u16* enemySheetPalette(void) {
    if (ARCADE_COLORS()) return footIce ? footIceOf(footArcadePal) : footArcadePal;   // (08/12) COLOR MODE = ARCADE o modo ARCADE
    const u16* b = footPal12 ? footPal12Of(foot_soldier.palette->data) : foot_soldier.palette->data;
    return footIce ? footIceOf(b) : b;
}

// (06/10) Hoja y ancho de celda de cada tipo.
const SpriteDefinition* enemySheetDef(u8 type) {
    switch (type) {
#if TMNT_FULL
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return footIce ? &foot_soldier_ice : &foot_soldier_orange;   // (20/12) nieve: hoja con la bola en la mano (no el shuriken)
#else
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return &foot_soldier_orange;
#endif
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return &foot_soldier_white_mega;       // (07/12) una sola hoja: en ARCADE cambia la paleta (footArcadePal)
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return &foot_soldier_knife_mega;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return &foot_soldier_yellow;
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return &foot_gun;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:    return &foot_fan;      // (09/11)
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return &foot_hammer_mega;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return &foot_spear;
        default:                             return &foot_soldier;
    }
}

s16 enemySpriteW(u8 type) {
    switch (type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ENEMY_SPRITE_W_ORANGE;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return ENEMY_SPRITE_W_KNIFE;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return ENEMY_SPRITE_W_YELLOW;
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return ENEMY_SPRITE_W_GUN;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:    return ENEMY_SPRITE_W_FAN;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return ENEMY_SPRITE_W_HAMMER;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return ENEMY_SPRITE_W_SPEAR;
        default:                             return ENEMY_SPRITE_W_PURPLE;
    }
}

void initEnemySpawn(Enemy* e, s16 spawnX, s16 y, s16 patrolRange, u8 palette, u8 type) {
    e->x           = spawnX;
    e->y           = y;
    e->patrolLeft  = spawnX - patrolRange;
    e->patrolRight = spawnX + patrolRange;
    e->cameraOffsetX = 0;
    // Limites del nivel 1 por defecto; los otros niveles los pisan con
    // setEnemyBounds() despues de initEnemySpawn().
    e->laneTop     = ENEMY_LANE_TOP;
    e->laneBottom  = ENEMY_LANE_BOTTOM;
    e->wallXTop    = ENEMY_END_WALL_X_TOP;
    e->wallXBottom = ENEMY_END_WALL_X_BOTTOM;
    e->levelMaxX   = 1376;
    e->state       = ENEMY_STATE_PATROL;
    e->dir         = -1;
    e->timer       = 0;
    e->hp          = (type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) ? ENEMY_HP_ORANGE
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE)  ? ENEMY_HP_WHITE
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE)  ? ENEMY_HP_WHITE
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) ? ENEMY_HP_YELLOW
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_GUN)    ? ENEMY_HP_GUN
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_FAN)    ? ENEMY_HP_FAN
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) ? ENEMY_HP_HAMMER
                   : (type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR)  ? ENEMY_HP_SPEAR
                                                              : ENEMY_HP_PURPLE;
    e->invincible  = 0;
    e->shake       = 0;
    e->palette     = palette;
    e->type        = type;
    e->anim        = 0xFF;   // sentinela: fuerza el primer enemySetAnim
    e->attackType  = ENEMY_ATTACK_PUNCH;
    e->attackHit   = 0;
    e->hitToggle   = 0;
    e->hitRun      = 0;     // (14/12)
    e->hurtRun     = 0;
    e->flankTimer  = 0;
    e->circling   = 0;
    e->circleDY   = 0;
    e->hopT       = 0;
    e->hopZ       = 0;
    e->paApp = 0; e->paMove = 0; e->paT = 0; e->paSub = 0; e->paSide = 0; e->paCw = 1;
    e->paVx = e->paVy = 0; e->paAccX = e->paAccY = 0; e->paStuck = 0;
    e->attackCooldown = (u8)(random() & 31);
    e->lastMoveDir = 0;
    e->turnTimer   = 0;
    e->somersault  = 0;
    e->tntThrow    = 0;
    e->lidThrow    = 0;
    e->tntLandX    = 0;
    e->tntLandY    = 0;
    e->grabTarget  = 0;
    e->grabbed     = NULL;
    e->grabTimer   = 0;
    e->stancePhase = 0;
    e->stanceToggle = 0;
    e->comboStep  = 0;
    e->comboLen   = 0;
    e->jumpZ      = 0;
    e->jumpZq     = 0;
    e->jumpVel    = 0;
    e->gravTick = 0;
    e->boomSlot = -1;
    // (06/10) La mitad de los de la lanza la pueden tirar (como el remaster,
    // que se lo marca a unos si y a otros no).
    e->spearThrow = (type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR) ? (u8)(SPEAR_ARCADE_AI ? 1 : (random() & 1)) : 0;
    e->spearHits  = SPEAR_ARC_HITS;
    e->thrown   = 0;
    e->kickHits = 0;
    e->knockPh  = 0;
    e->knockFD  = 0;
    e->winFront = 0;
    e->jumpPose = 0; e->pipeHang = 0; e->pipeT = 0; e->pipeAcc = 0; e->pipeTgtX = 0;
    e->hurtAir  = 0;
    e->throwT   = 0;
    e->throwDir = 1;
    e->thrower  = NULL;

    // Dimensiones de frame según el tipo (sheet morada 64x80 con los pies en
    // el borde; la naranja mantiene la grilla vieja 104x104).
    if (type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) {
        e->w          = ENEMY_SPRITE_W_ORANGE;
        e->h          = ENEMY_SPRITE_H_ORANGE;
        e->footOffset = ENEMY_FOOT_OFFSET_ORANGE;
    } else if (type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) {
        e->w          = ENEMY_SPRITE_W_KNIFE;
        e->h          = ENEMY_SPRITE_H_KNIFE;
        e->footOffset = ENEMY_FOOT_OFFSET_KNIFE;
    } else if (type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) {
        e->w          = ENEMY_SPRITE_W_WHITE;
        e->h          = ENEMY_SPRITE_H_WHITE;
        e->footOffset = ENEMY_FOOT_OFFSET_WHITE;
    } else if (type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) {
        e->w          = ENEMY_SPRITE_W_YELLOW;
        e->h          = ENEMY_SPRITE_H_YELLOW;
        e->footOffset = ENEMY_FOOT_OFFSET_YELLOW;
    } else if (enemyHasWeapon(type)) {
        // (06/10) Celdas de las hojas con arma, pies en el borde de abajo.
        e->w          = enemySpriteW(type);
        e->h          = (type == ENEMY_TYPE_FOOT_SOLDIER_GUN)    ? ENEMY_SPRITE_H_GUN :
                        (type == ENEMY_TYPE_FOOT_SOLDIER_FAN)    ? ENEMY_SPRITE_H_FAN :
                        (type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) ? ENEMY_SPRITE_H_HAMMER :
                                                                   ENEMY_SPRITE_H_SPEAR;
        e->footOffset = (type == ENEMY_TYPE_FOOT_SOLDIER_GUN)    ? ENEMY_FOOT_OFFSET_GUN :
                        (type == ENEMY_TYPE_FOOT_SOLDIER_FAN)    ? ENEMY_FOOT_OFFSET_FAN :
                        (type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) ? ENEMY_FOOT_OFFSET_HAMMER :
                                                                   ENEMY_FOOT_OFFSET_SPEAR;
    } else {
        e->w          = ENEMY_SPRITE_W_PURPLE;
        e->h          = ENEMY_SPRITE_H_PURPLE;
        e->footOffset = ENEMY_FOOT_OFFSET_PURPLE;
    }

    // Se elige el jugador con MENOS enemigos encima; si hay empate, al azar
    // entre los empatados (generalizado a 1..4 el 14/09).
    if (enemyNumPlayers > 1) {
        u8 best = 0;
        for (u8 i = 1; i < enemyNumPlayers; i++)
            if (enemyTargetCount[i] < enemyTargetCount[best]) best = i;
        u8 tied[ENEMY_MAX_TARGETS]; u8 nTied = 0;
        for (u8 i = 0; i < enemyNumPlayers; i++)
            if (enemyTargetCount[i] == enemyTargetCount[best]) tied[nTied++] = i;
        e->target = tied[(u8)(random() % nTied)];
    } else {
        e->target = 0;
    }
    enemyTargetCount[e->target]++;
    e->retargetTimer = ENEMY_RETARGET_INTERVAL;

    // Elegir spritesheet y paleta según el tipo
    const SpriteDefinition* sheetDef = enemySheetDef(type);
    e->sprite = SPR_addSprite(sheetDef, e->x, e->y,
                              TILE_ATTR(palette, FALSE, FALSE, FALSE));

    // Cargar paleta desde el PNG (que ya tiene blanco en índice 1 para el HUD).
    // (29/09) El amarillo NO: su PNG tiene el mismo orden de indices que el
    // morado pero con los colores del rip un poco distintos, y PAL2 es
    // compartida. Se dibuja con la del morado.
    // (06/10) Los de arma tampoco: misma paleta unica (PAL2).
    const SpriteDefinition* palDef =
        (type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW || enemyHasWeapon(type))
        ? &foot_soldier
        : (type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ? &foot_soldier_white_mega : sheetDef;
    // (10/12) en el 1-2 cada spawn recarga PAL2 con los 2 slots del artista (si no, se perderian en el primer foot que sale)
    {
        const u16* pd = (footPal12 && palette == PAL2 && !ARCADE_COLORS()) ? footPal12Of(palDef->palette->data) : palDef->palette->data;
        if (footIce && palette == PAL2) pd = footIceOf(pd);      // (20/12) nieve: el naranja es de hielo
        PAL_setPalette(palette, pd, DMA);
    }

    if (type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) {
        e->flankTimer     = (u8)(random() % YELLOW_RANGE_JITTER);   // su distancia
        e->attackCooldown = (u8)(diffCooldown(YELLOW_FIRST_COOLDOWN) + (random() & 63));
    }

    enemySetAnim(e, enemyAnimWalk(e), TRUE);
}

void initEnemyDoorSpawn(Enemy* e, s16 doorCenterX, u8 palette) {
    initEnemySpawn(e, doorCenterX - ENEMY_SPRITE_W_PURPLE / 2, ENEMY_LANE_TOP, 60, palette,
                   ENEMY_TYPE_FOOT_SOLDIER);
    e->state = ENEMY_STATE_SPAWNING;
    e->timer = ENEMY_BREAK_DOOR_TIME;
    e->dir   = 1;

    e->anim = ENEMY_ANIM_BREAK_DOOR;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_BREAK_DOOR, 2);   // (08/11) cuadros dobles: el 1 viejo
    SPR_setAnimationLoop(e->sprite, FALSE);
}

void initEnemyElevatorSpawn(Enemy* e, s16 doorCenterX, u8 palette) {
    initEnemySpawn(e, doorCenterX - ENEMY_SPRITE_W_PURPLE / 2, ENEMY_LANE_TOP, 60, palette,
                   ENEMY_TYPE_FOOT_SOLDIER);
    e->state = ENEMY_STATE_SPAWNING;
    e->timer = ENEMY_ELEV_SPAWN_TIME;
    e->dir   = 1;

    e->anim = ENEMY_ANIM_BREAK_DOOR;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_BREAK_DOOR, 6);   // (08/11) cuadros dobles: el 3 viejo
    SPR_setAnimationLoop(e->sprite, FALSE);
}

void initEnemyKickSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type) {
    initEnemySpawn(e, spawnX, y, 0, palette, type);
    e->state = ENEMY_STATE_SPAWNING;
    e->timer = ENEMY_KICK_TIME;
    e->dir   = dir;

    e->anim = (type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE)
              ? ORANGE_ANIM_KICK : ENEMY_ANIM_KICK;
    SPR_setAnimAndFrame(e->sprite, e->anim, 0);
    SPR_setAnimationLoop(e->sprite, FALSE);
}

// (02/12) Salida del agua: ver enemy.h. Mismo arco que la patada (jumpZq/jumpVel los fija el nivel), pero con el
// cuadro JUMP_UP; avanza ENEMY_KICK_LUNGE ticks a ENEMY_KICK_SPEED como la patada; al tocar el piso,
// ENEMY_WATERJUMP_LAND_T ticks con el cuadro agachado de JUMP_ENTER y a CHASE.
#define ENEMY_WATERJUMP_LAND_T 8
bool enemyJumpUpAvail(const Enemy* e) { return enemyPurpleHasRow(e, ENEMY_ANIM_JUMP_UP); }

// (03/12) Cuadro del AIRE del salto del escalon (subir a una plataforma). Morado: su fila JUMP_UP. Blanco de espada y
// del cuchillo: el 2o cuadro de su patada voladora (el cuerpo subiendo, sin patear; es el cuadro que marco Gustavo,
// ya esta en las hojas arcade y mega). FALSE = otro tipo o la hoja no tiene esa fila: el cuadro de aire del salto.
bool enemyLedgeAirPose(const Enemy* e, s16* anim, u8* frame) {
    if (!e->sprite || !e->sprite->definition) return FALSE;
    s16 a, f = 0;
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER:       a = ENEMY_ANIM_JUMP_UP;  break;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE: a = WHITE_ANIM_KICK;     f = 1; break;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE: a = KNIFE_ANIM_FLYKICK;  f = 1; break;
        default: return FALSE;
    }
    if (a >= (s16)e->sprite->definition->numAnimation) return FALSE;
    if (f >= (s16)e->sprite->definition->animations[a]->numFrame) return FALSE;
    *anim = a; *frame = (u8)f;
    return TRUE;
}

void initEnemyWaterJumpSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type) {
    initEnemyKickSpawn(e, spawnX, y, dir, palette, type);
    if (!e->sprite || !enemyPurpleHasRow(e, ENEMY_ANIM_JUMP_UP)) return;   // otro tipo o sin la fila: la patada
    e->jumpPose = 1;
    e->pipeT    = 0;
    e->timer    = 90;                       // tope: el aterrizaje (waterJumpStep) pone el timer real
    e->anim     = ENEMY_ANIM_JUMP_UP;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_JUMP_UP, 0);
    SPR_setAutoAnimation(e->sprite, FALSE);
}

static void waterJumpStep(Enemy* e) {
    if (e->jumpPose == 1) {
        if (e->pipeT < ENEMY_KICK_LUNGE) {
            e->x += e->dir * ENEMY_KICK_SPEED;
            e->x  = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
            e->pipeT++;
        }
        if (e->jumpZq <= 0) {               // toco el piso
            e->jumpZq = 0; e->jumpVel = 0; e->jumpZ = 0;
            e->jumpPose = 2;
            e->timer = ENEMY_WATERJUMP_LAND_T;
        }
    }
    if (e->sprite) {
        if (e->jumpPose == 2) SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_JUMP_ENTER, 1);
        else                  SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_JUMP_UP, 0);
    }
}

// (02/12) Ventana DE FRENTE: en el arcade solo las ventanas laterales (la diagonal del 2-1) se cruzan con patada.
// Aca el morado usa JUMP_ENTER con los cuadros a mano: 0 agachado en el alfeizar, 2 en el aire (brazos arriba,
// rompiendo el vidrio) y 1 al acercarse al piso. La caida es la misma de la patada (ENEMY_WINDOW_FALL_GRAV_Q).
void initEnemyFrontWindowSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type) {
    initEnemyKickSpawn(e, spawnX, y, dir, palette, type);
    if (!enemyPurpleHasRow(e, ENEMY_ANIM_JUMP_ENTER)) return;   // otro tipo o sin la fila: la patada
    e->winFront = 1;
    e->anim = ENEMY_ANIM_JUMP_ENTER;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_JUMP_ENTER, 0);
    SPR_setAutoAnimation(e->sprite, FALSE);
}

#define ENEMY_WINFRONT_CROUCH  4    // ticks agachado antes de saltar
#define ENEMY_WINFRONT_LAND_Z  14   // por debajo de esta altura: cuadro de aterrizaje
static void winFrontStep(Enemy* e) {
    u16 el = (u16)(ENEMY_KICK_TIME - e->timer);
    s16 f;
    if (el >= ENEMY_WINFRONT_CROUCH && e->jumpZq > 0) {
        e->jumpVel += ENEMY_WINDOW_FALL_GRAV_Q;
        e->jumpZq  -= e->jumpVel;
        if (e->jumpZq < 0) e->jumpZq = 0;
        e->jumpZ = (s16)(e->jumpZq >> 8);
    }
    if (el < ENEMY_WINFRONT_CROUCH && e->jumpZq > 0) f = 0;
    else if (e->jumpZ > ENEMY_WINFRONT_LAND_Z)       f = 2;
    else                                              f = 1;
    if (e->jumpZq <= 0 && el >= ENEMY_WINFRONT_CROUCH && e->timer > 6) e->timer = 6;   // ya aterrizo: sigue
    if (e->sprite) SPR_setFrame(e->sprite, f);
}

// (02/12) SEWER: entra colgado de las tuberias del primer plano. Fase 1: TUBE_HANG (2 cuadros a mano, uno cada 8 ticks)
// avanzando ENEMY_PIPE_SPEED_Q (Q8) px por cuadro hacia tgtX; fase 2: se suelta, cae con la gravedad de las ventanas
// (JUMP_ENTER: brazos arriba y, cerca del piso, el cuadro de aterrizaje); fase 3: aterrizado, ENEMY_PIPE_LAND_T ticks y a CHASE.
#define ENEMY_PIPE_SPEED_Q   384
#define ENEMY_PIPE_LAND_T      8
void initEnemyPipeHangSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type, s16 z, s16 tgtX) {
    initEnemySpawn(e, spawnX, y, 0, palette, type);
    e->state = ENEMY_STATE_SPAWNING;
    e->dir   = dir;
    e->timer = 60;
    e->jumpZ = z; e->jumpZq = (s32)z << 8; e->jumpVel = 0;
    if (!enemyPurpleHasRow(e, ENEMY_ANIM_TUBE_HANG)) {          // sin la fila: cae derecho como una patada de ventana
        e->timer = ENEMY_KICK_TIME;
        e->anim  = ENEMY_ANIM_KICK;
        SPR_setAnimAndFrame(e->sprite, e->anim, 0);
        SPR_setAnimationLoop(e->sprite, FALSE);
        return;
    }
    e->pipeHang = 1; e->pipeT = 0; e->pipeAcc = 0; e->pipeTgtX = tgtX;
    e->anim = ENEMY_ANIM_TUBE_HANG;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_TUBE_HANG, 0);
    SPR_setAutoAnimation(e->sprite, FALSE);
}

static void pipeHangStep(Enemy* e) {
    if (e->pipeHang == 1) {                                   // colgado, avanzando
        e->timer = 60;
        e->pipeAcc = (u16)(e->pipeAcc + ENEMY_PIPE_SPEED_Q);
        e->x = (s16)(e->x + e->dir * (s16)(e->pipeAcc >> 8));
        e->pipeAcc &= 0xFF;
        e->pipeT++;
        s16 cx = getEnemyCenterX(e);
        if (e->dir > 0 ? (cx >= e->pipeTgtX) : (cx <= e->pipeTgtX)) { e->pipeHang = 2; e->jumpVel = 0; }
        else if (e->sprite) SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_TUBE_HANG, (s16)((e->pipeT >> 3) & 1));
    }
    if (e->pipeHang == 2) {                                   // se suelta y cae
        e->timer = 60;
        e->jumpVel += ENEMY_WINDOW_FALL_GRAV_Q;
        e->jumpZq  -= e->jumpVel;
        if (e->jumpZq <= 0) {
            e->jumpZq = 0; e->jumpVel = 0;
            e->pipeHang = 3;
            e->timer = ENEMY_PIPE_LAND_T;
        }
        e->jumpZ = (s16)(e->jumpZq >> 8);
        if (e->sprite) SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_JUMP_ENTER,
                                           (s16)((e->pipeHang == 2 && e->jumpZ > ENEMY_WINFRONT_LAND_Z) ? 2 : 1));
    } else if (e->pipeHang == 3) {                            // aterrizo: cuadro de aterrizaje hasta pasar a CHASE
        e->jumpZ = 0;
        if (e->sprite) SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_JUMP_ENTER, 1);
    }
}

// (13/11) Caida desde el ANDAMIO del cartel del 2-1 (ver ENEMY_SCAF_*). Antes entraban con la
// patada de entrada: en el amarillo esa fila es la de GUARDIA y no tiene la gravedad de la ventana
// (solo la del morado), asi que quedaban flotando 51 px en el aire hasta cortarse el SPAWNING.
// Ahora usan la fila del salto del tipo: cuadro 1 (agachado) esperando, 2 en el aire, 3 al aterrizar.
// lidThrow: 3 espera, 4 cae, 5 aterriza (los pasa scaffStep).
void initEnemyScaffoldDropSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type, s16 z) {
    initEnemySpawn(e, spawnX, y, 0, palette, type);
    e->state = ENEMY_STATE_SPAWNING;
    e->dir   = dir;
    s16 a = enemyLedgeJumpAnim(e);
    if (a < 0) {                                  // sin fila de salto: la patada de siempre
        e->timer = ENEMY_KICK_TIME;
        e->anim  = (type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) ? ORANGE_ANIM_KICK : ENEMY_ANIM_KICK;
        SPR_setAnimAndFrame(e->sprite, e->anim, 0);
        SPR_setAnimationLoop(e->sprite, FALSE);
        e->jumpZ = z; e->jumpZq = (s32)z << 8; e->jumpVel = 0;
        return;
    }
    e->timer    = (u16)(ENEMY_SCAF_HOLD + ENEMY_SCAF_FALL_MAX + ENEMY_SCAF_LAND);
    e->lidThrow = 3;
    e->jumpZ    = z;
    e->jumpZq   = (s32)z << 8;
    e->jumpVel  = 0;
    e->anim     = (u8)a;
    SPR_setAnimAndFrame(e->sprite, a, 1);
    SPR_setAnimationLoop(e->sprite, FALSE);
    SPR_setAutoAnimation(e->sprite, FALSE);
}

static void scaffStep(Enemy* e) {
    s16 f = 1;
    if (e->lidThrow == 3) {                                   // agachado sobre el andamio
        if ((u16)(ENEMY_SCAF_HOLD + ENEMY_SCAF_FALL_MAX + ENEMY_SCAF_LAND) - e->timer >= ENEMY_SCAF_HOLD) {
            e->lidThrow = 4; e->jumpVel = 0;
        }
    }
    if (e->lidThrow == 4) {                                   // salta y cae
        e->jumpVel += ENEMY_WINDOW_FALL_GRAV_Q;
        e->jumpZq  -= e->jumpVel;
        if (e->jumpZq <= 0) {
            e->jumpZq = 0; e->jumpVel = 0;
            e->lidThrow = 5;
            e->timer = ENEMY_SCAF_LAND;                       // aterrizaje, y despues CHASE
        }
        e->jumpZ = (s16)(e->jumpZq >> 8);
        f = 2;
    }
    if (e->lidThrow == 5) { e->jumpZ = 0; f = 3; }
    if (e->sprite) SPR_setFrame(e->sprite, f);
}

// Spawn SALTANDO del blanco (anims 6): entra desde fuera de pantalla con el
// mismo arco vertical que su ataque aereo -- 107px de alto, igual que el salto
// de las tortugas -- avanzando WHITE_JUMP_SPEED px/frame, y al tocar el piso
// pasa a CHASE. SIN hitbox: es una entrada, no un golpe (por eso no muestra la
// anim 7 de espadazo al caer, se queda girando como bolita hasta aterrizar).
void initEnemyWhiteJumpSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette) {
    initEnemySpawn(e, spawnX, y, 0, palette, ENEMY_TYPE_FOOT_SOLDIER_WHITE);
    e->state   = ENEMY_STATE_SPAWNING;
    e->dir     = dir;
    whiteJumpStart(e);
    whiteJumpStep(e);          // ya en el aire (jumpZ > 0: ver SPAWNING)
    // Tope de seguridad: el arco termina solo al aterrizar, esto es por si
    // algo lo dejara colgado (un clamp de X en un borde, por ejemplo).
    e->timer   = WHITE_JUMP_SAFETY;

    e->anim = WHITE_ANIM_JUMP;
    SPR_setAnimAndFrame(e->sprite, WHITE_ANIM_JUMP, 0);
    SPR_setAnimationLoop(e->sprite, FALSE);
}

// Spawn CAMINANDO (29/09): ver enemy.h. somersault = 2 marca la caminata de
// entrada (el bloque SPAWNING de updateEnemyN lo mueve a ENEMY_SPEED).
void initEnemyWalkInSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type) {
    initEnemySpawn(e, spawnX, y, 0, palette, type);
    e->state      = ENEMY_STATE_SPAWNING;
    e->dir        = dir;
    e->somersault = 2;
    e->timer      = (u16)((e->w / 2 + ENEMY_WALKIN_MARGIN) / ENEMY_WALKIN_SPEED);
    enemySetAnim(e, enemyAnimWalk(e), TRUE);
    SPR_setAnimationLoop(e->sprite, TRUE);
}

// Baja por Y (18/11b): ver enemy.h. somersault = 4; el SPAWNING no se corta por timer (400) sino al llegar a laneY.
void initEnemyWalkDownSpawn(Enemy* e, s16 spawnX, s16 y, s16 laneY, s8 dir, u8 palette, u8 type) {
    initEnemySpawn(e, spawnX, y, 0, palette, type);
    e->state      = ENEMY_STATE_SPAWNING;
    e->dir        = dir;
    e->somersault = 4;
    e->downY      = laneY;
    e->timer      = 400;
    enemySetAnim(e, enemyAnimWalk(e), TRUE);
    SPR_setAnimationLoop(e->sprite, TRUE);
}

// Baja de la caja de una camioneta (31/10): ver enemy.h. El timer dura lo mismo
// que la bajada (dropZ frames, 1 px por frame): al terminar jumpZ llega justo
// a 0 y el bloque de SPAWNING lo pasa a CHASE.
void initEnemyTruckSpawn(Enemy* e, s16 spawnX, s16 laneY, s16 dropZ, s8 dir, u8 palette, u8 type) {
    initEnemySpawn(e, spawnX, laneY, 0, palette, type);
    e->state      = ENEMY_STATE_SPAWNING;
    e->dir        = dir;
    e->somersault = 3;
    e->jumpZ      = dropZ;
    e->timer      = (u16)dropZ;
    enemySetAnim(e, enemyAnimWalk(e), TRUE);
    SPR_setAnimationLoop(e->sprite, TRUE);
}

// (18/11) Salta de la caja de la camioneta TCRI (garage): ver enemy.h. lidThrow 6 espera agachado
// (escondido hasta enemyVanGo), 7 en el aire, 8 aterrizando (los pasa vanStep).
void initEnemyVanJumpSpawn(Enemy* e, s16 spawnX, s16 laneY, s16 dropZ, s8 dir, u8 palette, u8 type, s16 vxQ) {
    s16 a;
    initEnemySpawn(e, spawnX, laneY, 0, palette, type);
    e->state = ENEMY_STATE_SPAWNING;
    e->dir   = dir;
    a = enemyLedgeJumpAnim(e);
    if (a < 0) {                                  // sin fila de salto: baja caminando como los de siempre
        e->somersault = 3;
        e->jumpZ      = dropZ;
        e->timer      = (u16)dropZ;
        enemySetAnim(e, enemyAnimWalk(e), TRUE);
        SPR_setAnimationLoop(e->sprite, TRUE);
        return;
    }
    e->timer    = 400;
    e->lidThrow = 6;
    e->vanVxQ   = vxQ;
    e->vanAccQ  = 0;
    e->vanHold  = 0;
    e->vanV0Q   = 0;
    e->jumpZ    = dropZ;
    e->jumpZq   = (s32)dropZ << 8;
    e->jumpVel  = 0;
    e->anim     = (u8)a;
    SPR_setAnimAndFrame(e->sprite, a, 1);
    SPR_setAnimationLoop(e->sprite, FALSE);
    SPR_setAutoAnimation(e->sprite, FALSE);
    SPR_setVisibility(e->sprite, HIDDEN);
}

// (22/11d) ver enemy.h
void initEnemyCarJumpSpawn(Enemy* e, s16 spawnX, s16 laneY, s16 dropZ, s8 dir, u8 palette, u8 type, s16 vxQ, s16 v0Q) {
    initEnemyVanJumpSpawn(e, spawnX, laneY, dropZ, dir, palette, type, vxQ);
    if (e->lidThrow != 6 || !e->sprite) return;     // sin fila de salto: ya baja caminando
    e->vanV0Q  = v0Q;
    e->vanHold = ENEMY_CAR_HOLD;                    // agachado unos cuadros y salta (sin esperar la orden)
    SPR_setVisibility(e->sprite, VISIBLE);
}

void enemyVanGo(Enemy* e) {
    if (e->state != ENEMY_STATE_SPAWNING || e->lidThrow != 6 || e->vanHold) return;
    e->vanHold = ENEMY_VAN_HOLD;
    if (e->sprite) SPR_setVisibility(e->sprite, VISIBLE);
}

static void vanStep(Enemy* e) {
    s16 f = 1;
    if (e->lidThrow == 6) {                                   // agachado en la caja
        e->timer = 400;                                       // el SPAWNING no se corta mientras espera
        if (e->vanHold && --e->vanHold == 0) {
            e->lidThrow = 7;
            e->jumpVel  = (e->vanV0Q > 0) ? (s32)-e->vanV0Q : (s32)-ENEMY_VAN_V0_Q;   // hacia arriba
        }
    }
    if (e->lidThrow == 7) {                                   // en el aire: arco y se separa
        e->jumpVel += ENEMY_WINDOW_FALL_GRAV_Q;
        e->jumpZq  -= e->jumpVel;
        e->vanAccQ += e->vanVxQ;
        s16 sx = (s16)(e->vanAccQ >> 8);                      // piso (con signo)
        e->vanAccQ = (s16)(e->vanAccQ - (s16)(sx << 8));
        e->x = clampS16((s16)(e->x + sx), enemyMinX(e), enemyMaxX(e));
        if (e->jumpZq <= 0) {
            e->jumpZq = 0; e->jumpVel = 0;
            e->lidThrow = 8;
            e->timer = ENEMY_SCAF_LAND;                       // aterrizaje, y despues CHASE
        }
        e->jumpZ = (s16)(e->jumpZq >> 8);
        f = 2;
    }
    if (e->lidThrow == 8) { e->jumpZ = 0; f = 3; }
    if (e->sprite) SPR_setFrame(e->sprite, f);
}

// Spawn con VOLTERETA (anim 15): el morado entra desde fuera de pantalla
// haciendo la voltereta (7 frames) mientras avanza ENEMY_SOMERSAULT_SPEED
// px/frame (más rápido que el walk), y al terminar pasa a CHASE. Usada para
// las oleadas "por la espalda".
void initEnemySomersaultSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette, u8 type) {
    initEnemySpawn(e, spawnX, y, 0, palette, type);
    e->state     = ENEMY_STATE_SPAWNING;
    e->timer     = ENEMY_SOMERSAULT_TIME;
    e->dir       = dir;
    e->somersault = 1;

    e->anim = ENEMY_ANIM_VOLTERETA;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_VOLTERETA, 0);
    SPR_setAnimationLoop(e->sprite, FALSE);
}

// Spawn GUIONADO de la ESCALERA (18/09, anim 16): el morado se asoma, se
// planta, tira UN cartucho de dinamita al punto fijo (landX, landY) y al
// terminar la animacion pasa a CHASE como cualquier otro. El cartucho sale
// solo en el frame 11 (ver ENEMY_TNT_RELEASE_TIMER) y el flag se apaga ahi
// mismo: no vuelve a tirar en toda la pelea.
void initEnemyTntSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette,
                       s16 landX, s16 landY) {
    initEnemySpawn(e, spawnX, y, 0, palette, ENEMY_TYPE_FOOT_SOLDIER);
    e->state    = ENEMY_STATE_SPAWNING;
    e->timer    = ENEMY_TNT_TIME;
    e->dir      = dir;
    e->tntThrow = 1;
    e->tntLandX = landX;
    e->tntLandY = landY;

    e->anim = ENEMY_ANIM_TNT;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_TNT, 0);
    SPR_setAnimationLoop(e->sprite, FALSE);
}

// Spawn GUIONADO de ALCANTARILLA (19/09, anim 17): el morado sale de la boca
// de tormenta, tira la TAPA en direccion 'dir' y al terminar la animacion pasa
// a CHASE como cualquier otro. La tapa sale sola en el frame 4 (ver
// ENEMY_MANHOLE_RELEASE_TIMER) y el flag se apaga ahi: no vuelve a tirar.
void initEnemyManholeSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette) {
    initEnemySpawn(e, spawnX, y, 0, palette, ENEMY_TYPE_FOOT_SOLDIER);
    e->state    = ENEMY_STATE_SPAWNING;
    e->timer    = ENEMY_MANHOLE_TIME;
    e->dir      = dir;
    e->lidThrow = 1;
    // 'y' es la lane FINAL (ya con el HOP_DROP sumado); este offset inicial lo
    // vuelve a dibujar sobre el agujero hasta que arranca el salto.
    e->jumpZ    = ENEMY_MANHOLE_HOP_DROP;

    e->anim = ENEMY_ANIM_MANHOLE;
    SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_MANHOLE, 0);
    SPR_setAnimationLoop(e->sprite, FALSE);
    // El frame lo maneja manholeStep() a mano: el f1 se SOSTIENE todo el salto,
    // asi que la animacion no puede correr sola.
    SPR_setAutoAnimation(e->sprite, FALSE);
}

// Un paso de la salida por la alcantarilla: elige el frame y la altura visual
// a partir del timer (que cuenta hacia atras desde ENEMY_MANHOLE_TIME).
static void manholeStep(Enemy* e) {
    const s16 HOP  = ENEMY_MANHOLE_HOP_TIME;
    const s16 REST = ENEMY_MANHOLE_REST_TIME;
    s16 rem = (s16)e->timer;
    s16 frame;

    if (rem > (s16)(HOP + REST)) {
        // f0: la tapa quieta sobre la boca (el jumpZ la deja calzada ahi).
        frame    = 0;
        e->jumpZ = ENEMY_MANHOLE_HOP_DROP;
    } else if (rem > REST) {
        // f1 SOSTENIDO: sale de un salto. Parabola de HOP_APEX (0 en las dos
        // puntas, maxima en el medio) mas el offset de la boca bajando a 0, que
        // es lo que lo hace aterrizar por delante del agujero.
        frame = 1;
        s16 t = (s16)(HOP + REST) - rem;            // 0..HOP-1
        s32 arc = ((s32)ENEMY_MANHOLE_HOP_APEX * 4 * t * (HOP - t))
                  / ((s32)HOP * HOP);
        s16 lift = (s16)(ENEMY_MANHOLE_HOP_DROP
                         - ((s16)ENEMY_MANHOLE_HOP_DROP * t) / HOP);
        e->jumpZ = (s16)(arc + lift);
    } else {
        // f2..f5, 8 ticks cada uno: ya esta en el piso y tira la tapa.
        frame    = (s16)(2 + (REST - rem) / 8);
        if (frame > 5) frame = 5;
        e->jumpZ = 0;
    }
    if (e->sprite) SPR_setFrame(e->sprite, (s16)(frame * 2));   // (08/11) cuadros dobles
}

// (05/11) Salida de un HUECO del piso (Dojo). Spawn en la lane del hueco; el
// salto es solo visual (jumpZ), la lane no se toca. t cuenta desde 0.
bool initEnemyHoleSpawn(Enemy* e, s16 spawnX, s16 y, s8 dir, u8 palette) {
    initEnemySpawn(e, spawnX, y, 0, palette, ENEMY_TYPE_FOOT_SOLDIER);
    if (!e->sprite || !e->sprite->definition ||
        ENEMY_LEDGE_ANIM_PURPLE >= (s16)e->sprite->definition->numAnimation)
        return FALSE;
    e->state    = ENEMY_STATE_SPAWNING;
    e->timer    = ENEMY_HOLE_TIME;
    e->dir      = dir;
    e->lidThrow = 2;
    e->jumpZ    = 0;
    e->anim     = ENEMY_LEDGE_ANIM_PURPLE;
    SPR_setAnimAndFrame(e->sprite, ENEMY_LEDGE_ANIM_PURPLE, 1);
    SPR_setAnimationLoop(e->sprite, FALSE);
    SPR_setAutoAnimation(e->sprite, FALSE);
    return TRUE;
}

static void holeStep(Enemy* e) {
    s16 t = (s16)(ENEMY_HOLE_TIME - (s16)e->timer);       // 0..43
    s16 frame;
    if (t < ENEMY_HOLE_JUMP) {
        // parabola: 0 -> APEX -> 0. Cuadro 1 al despegar y al caer, 2 arriba.
        s32 J = ENEMY_HOLE_JUMP;
        e->jumpZ = (s16)(((s32)ENEMY_HOLE_APEX * 4 * t * (J - t)) / (J * J));
        frame = (t < 5 || t >= ENEMY_HOLE_JUMP - 4) ? 1 : 2;
    } else {
        e->jumpZ = 0;
        frame = 3;                                          // aterrizaje
    }
    if (e->sprite) SPR_setFrame(e->sprite, frame);
}

void setEnemyBounds(Enemy* e, s16 laneTop, s16 laneBottom,
                    s16 wallXTop, s16 wallXBottom, s16 levelW) {
    e->laneTop     = laneTop;
    e->laneBottom  = laneBottom;
    e->wallXTop    = wallXTop;
    e->wallXBottom = wallXBottom;
    e->levelMaxX   = levelW;
    if (e->y < laneTop)    e->y = laneTop;
    if (e->y > laneBottom) e->y = laneBottom;
}

void setEnemyCamera(Enemy* e, s16 camX) {
    e->cameraOffsetX = camX;
}

// (13/11) Feedback: los soldados chocaban contra los bordes de la pantalla (paredes invisibles, con el
// sonido de jefe). Ahora solo chocan contra paredes REALES (las del nivel, enemyMaxX) y, si no hay
// nada visible que los frene, salen volando fuera de la pantalla. Se conserva el setter (los niveles
// lo siguen llamando) pero ya no tiene efecto.
static bool enemyScreenWalls = FALSE;   // (12/11) ver enemySetScreenWalls (enemy.h)
void enemySetScreenWalls(bool on) { enemyScreenWalls = on; (void)enemyScreenWalls; }

// ---------------------------------------------------------------------------
// DAÑO Y MUERTE
// ---------------------------------------------------------------------------
bool damageEnemy(Enemy* e, s16 dmg) {
    if (e->state == ENEMY_STATE_DEAD || e->state == ENEMY_STATE_INACTIVE)
        return FALSE;
    const bool runHit = (e->hitRun != 0);     // (14/12) EMBESTIDA: lo puso enemyPlayerDamage justo antes; se consume aca
    e->hitRun  = 0;
    e->hurtRun = 0;

    // (16/10) El golpe del arcade a un foot soldier ("hit foot"). Suena aca
    // y no en cada nivel: cualquier cosa que le pegue (tortuga, tapa, chorro
    // del hidrante, cono, auto) dispara el mismo sonido. CH2 como los golpes.
    XGM2_playPCMEx(hit_foot_sfx, sizeof(hit_foot_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    // (16/10) Y el sprite vibra unos frames (ver enemyShakeX).
    e->shake = runHit ? ENEMY_SHAKE_RUN_TICKS : ENEMY_SHAKE_TICKS;   // (15/12) la embestida vibra mas

    // (07/12) El blanco golpeado en pleno salto con espadazo conserva la altura (antes se lo bajaba al piso de una y
    // parecia un golpe en el suelo): sigue el golpe/la muerte en el aire y cae.
    const bool airSlash = (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE && e->state == ENEMY_STATE_ATTACK &&
                           e->attackType == ENEMY_ATTACK_JUMP && e->jumpZ > 0);

    // Si estaba AGARRANDO a un jugador, el golpe lo libera (el otro jugador
    // le pega al soldier para rescatar al agarrado).
    if (e->state == ENEMY_STATE_GRAB && e->grabbed) {
        playerReleaseGrab(e->grabbed);
        e->grabbed = NULL;
        e->state   = ENEMY_STATE_CHASE;   // el golpe lo saca del agarre
    }

    leaveAttackState(e);
    e->attackCooldown = ENEMY_HURT_COOLDOWN;
    // La atrapada del boomerang pone los frames a mano: el golpe la corta y
    // lo que sigue (golpe, muerte) tiene que volver a animarse solo.
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW && e->sprite)
        SPR_setAutoAnimation(e->sprite, TRUE);

    // Si lo agarraron EN EL AIRE (el blanco entrando de un salto, o en pleno
    // salto con espadazo), el golpe lo baja al piso de una. Sin esto el jumpZ
    // quedaba congelado en el valor que tuviera -- hasta 107px -- y el sprite
    // se dibujaba flotando a esa altura para SIEMPRE, porque el unico codigo
    // que mueve el arco vive en SPAWNING y en el ataque de salto, y el golpe
    // saca al enemigo de los dos. (Bug del 13/09: "uno
    // salta y queda desfasado, como si su piso estuviera a la altura de la
    // cabeza de April".)
    // (07/12) Excepcion: el espadazo en el aire (airSlash) NO se baja de una: HURT lo hace caer (hurtAir) y, si el
    // golpe mata, enemyDeathPush arranca el vuelo desde esa altura; si nadie lo empuja, la red de seguridad de
    // updateEnemy lo baja.
    e->hurtAir = 0;
    if (!airSlash) whiteJumpStop(e);
    else { e->jumpVel = 0; e->jumpZq = (s32)e->jumpZ << 8; }

    e->hp -= CHEAT_DMG(dmg);   // (30/11) codigo de prueba: de un golpe
    if (e->hp <= 0) {
        e->state = ENEMY_STATE_DEAD;
        e->deathFaceDown = FALSE;
        e->deathDir = 0;             // sin empuje salvo que lo pida enemyDeathPush
        e->deathSpeed = 0;
        e->deathTick = 0;
        e->timer = enemyExplodeTime(e);
        enemyRestartAnim(e, enemyAnimExplode(e), FALSE);
        enemyDeathPose(e);
        return TRUE;
    }

    // Golpe NO fatal: estado HURT sin retroceso (el enemigo no se mueve en X).
    e->state = ENEMY_STATE_HURT;
    e->timer = runHit ? ENEMY_HURT_RUN_TICKS : ENEMY_HURT_TICKS;   // (14/12) la embestida lo deja quieto mas tiempo
    e->hurtAir = airSlash ? 1 : 0;      // (07/12) cae desde su altura mientras muestra el golpe (ver ENEMY_STATE_HURT)
    e->invincible = ENEMY_INVINCIBLE;
    enemyRestartAnim(e, enemyAnimHit(e), FALSE);
    // (15/10) El blanco (espada y cuchillo) tiene 4 poses de golpe: van a
    // mano, repartidas en los 12 ticks del HURT (ver ENEMY_STATE_HURT). Con
    // la auto-animacion (8 y 5 ticks por pose) se veian solo las primeras.
    if (enemyHurt4(e)) {
        e->manualAnim = 1;
        SPR_setAutoAnimation(e->sprite, FALSE);
        e->hurtPose = whiteHurtPose[e->hitToggle % 3];
        if (++e->hitToggle >= 3) e->hitToggle = 0;
        SPR_setFrame(e->sprite, e->hurtPose);
    }
    // (14/12) Golpeado por la EMBESTIDA: 2 cuadros de la ultima fila de su hoja (a mano, ver ENEMY_STATE_HURT). (15/12) Todos los
    // tipos. Si la hoja no los trae, queda la pose de golpe comun con el tiempo largo.
    u8 rhRow, rhF0;
    if (runHit && enemyRunHitFrames(e, &rhRow, &rhF0)) {
        e->hurtRun    = (u8)(rhF0 + 1);
        e->manualAnim = 1;
        e->anim       = rhRow;
        SPR_setAutoAnimation(e->sprite, FALSE);
        SPR_setAnimAndFrame(e->sprite, rhRow, rhF0);
    }
    return TRUE;
}

void enemyDeathPush(Enemy* e, s16 fromX, s8 facing, bool special) {
    if (e->state != ENEMY_STATE_DEAD) return;
    s16 cx = getEnemyCenterX(e);
    s8 dir = (cx > fromX) ? 1 : (cx < fromX) ? -1 : ((facing >= 0) ? 1 : -1);
    e->deathDir   = dir;
    e->deathSpeed = special ? ENEMY_DEATH_PUSH_SPECIAL : ENEMY_DEATH_PUSH;
    e->deathTick  = 0;
    if (!e->sprite || e->thrown) { sfxBoom(15); return; }
    // (08/11) Vuela en arco como en el arcade (ver ENEMY_KILL_*). La explosion
    // y su sonido llegan al caer (deathFlyStep).
    e->thrown  = 3;
    e->flyT    = 0;
    e->flyXq   = (s32)e->x << 8;
    e->flyVx   = special ? ENEMY_KILL_VX_SPECIAL_Q : ENEMY_KILL_VX_Q;
    e->jumpZq  = (s32)e->jumpZ << 8;
    e->jumpVel = ENEMY_KILL_VZ_Q;
    e->dir     = (s8)-dir;                      // mira a la tortuga: sale de espaldas
    s16 sx = (s16)(cx - e->cameraOffsetX);
    e->flyWall = FALSE;   // (13/11) sin paredes invisibles: sale volando fuera de la pantalla (ver ENEMY_SCREEN_WALLS)
    (void)sx;
    e->deathFaceDown = FALSE;
    SPR_setAutoAnimation(e->sprite, FALSE);
    SPR_setAnimAndFrame(e->sprite, e->anim, 0);  // la pose del golpe que mata
}

bool enemyCanBeHit(const Enemy* e) {
    if (e->state == ENEMY_STATE_DEAD || e->state == ENEMY_STATE_INACTIVE)
        return FALSE;
    if (e->state == ENEMY_STATE_SPAWNING) {
        // (19/12) Los que ENTRAN CAMINANDO (somersault 2: lanza, espada, pistola, etc.) eran intocables todo el SPAWNING, y como el
        // timer es (w/2 + 24) / 1 px por cuadro, los de celda ancha (blanco 152, fusil 144, lanza 144) pasaban ~45 cuadros YA A LA
        // VISTA sin poder golpearlos (reporte: "parecen inmunes durante la entrada"). Ahora se los puede golpear desde que el CENTRO
        // del cuerpo esta adentro de la pantalla (8 px de margen). Las otras entradas (voltereta, patada, salto, escalera,
        // alcantarilla, camioneta...) siguen intocables.
        if (e->somersault != 2 || e->lidThrow != 0) return FALSE;
        s16 cx = getEnemyCenterX(e);
        if (cx < (s16)(e->cameraOffsetX + 8) || cx > (s16)(e->cameraOffsetX + ENEMY_SCREEN_W - 8)) return FALSE;
    }
    if (e->invincible > 0 || e->state == ENEMY_STATE_HURT)
        return FALSE;
    return TRUE;
}

bool enemyCanBeKilledByProp(const Enemy* e) {
    return !(e->state == ENEMY_STATE_DEAD || e->state == ENEMY_STATE_INACTIVE ||
             e->state == ENEMY_STATE_SPAWNING);
}

s16 getEnemyCenterX(const Enemy* e) {
    return e->x + e->w / 2;
}

s16 getEnemyCenterY(const Enemy* e) {
    return e->y;
}

s16 enemyBodyHalfW(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ENEMY_BODY_HALF_W_ORANGE;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return ENEMY_BODY_HALF_W_WHITE;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return ENEMY_BODY_HALF_W_YELLOW;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER:
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return ENEMY_BODY_HALF_W_FW;
        default:                             return ENEMY_BODY_HALF_W_PURPLE;
    }
}

// ---------------------------------------------------------------------------
// LA LLAVE (09/10) -- ver ENEMY_THROWN_* en enemy.h
// ---------------------------------------------------------------------------
static bool playerAttackHitsEnemyBox(const Player* p, const Enemy* e);

// [0] Leo (medido en el video), [1] Don (en la punta del bo, estimado).
static const s8 thrownCarryDX[2][4] = { { 27, 21, 16, -8 }, { 44, 30, 14,  0 } };
static const s8 thrownCarryZ[2][4]  = { {  4,  8, 20, 28 }, {  4, 18, 36, 50 } };

bool enemyThrowStart(void* target, Player* p) {
    Enemy* e = (Enemy*)target;
    if (!e || !e->sprite || !p) return FALSE;
    if (e->state == ENEMY_STATE_DEAD || e->state == ENEMY_STATE_INACTIVE ||
        e->state == ENEMY_STATE_SPAWNING)
        return FALSE;
    if (e->jumpZ != 0) return FALSE;                 // en el aire no
    s16 pcx = (s16)(p->x + PLAYER_SPRITE_W / 2);
    s16 dx  = (s16)(getEnemyCenterX(e) - pcx);
    if (dx * p->dir < 0) return FALSE;               // tiene que estar adelante
    if (dx < 0) dx = -dx;
    s16 dy  = (s16)(e->y - p->y);
    if (dy < 0) dy = -dy;
    if (dx > PLAYER_THROW_RANGE || dy > PLAYER_THROW_TOL_Y) return FALSE;

    // Lo que estuviera haciendo se corta, igual que con un golpe.
    if (e->state == ENEMY_STATE_GRAB && e->grabbed) {
        playerReleaseGrab(e->grabbed);
        e->grabbed = NULL;
    }
    leaveAttackState(e);
    whiteJumpStop(e);
    e->hp         = 0;
    e->state      = ENEMY_STATE_DEAD;
    e->deathFaceDown = FALSE;
    e->deathDir   = 0;
    e->deathSpeed = 0;
    e->timer      = 0;
    e->thrown     = 1;
    e->throwT     = 0;
    e->throwDir   = p->dir;
    e->thrower    = p;
    e->dir        = (s8)-p->dir;                     // mira a la tortuga
    SPR_setAutoAnimation(e->sprite, FALSE);
    e->anim = enemyAnimHit(e);
    SPR_setAnimAndFrame(e->sprite, e->anim, 0);
    return TRUE;
}

// Cuanto bajar el sprite cabeza abajo para que el cuerpo quede donde estaba:
// el VFLIP da vuelta el frame entero y los pies pasan arriba de la celda.
static s16 thrownVFlipShift(const Enemy* e) {
    return (s16)(2 * e->footOffset - e->h - enemyBodyH(e));
}

// ---------------------------------------------------------------------------
// (13/11) LLAVE HACIA LA PANTALLA (ver SCALE_THROW_* en enemy.h). Solo en el momento en que se suelta
// a un soldier de la paleta del morado (morado, lanza, martillo) tirado con la llave, al azar. Se saca el sprite del soldier, se pone foot_scale_throw (misma
// paleta, al frente) con sus 3 cuadros a mano, y al terminar se saca. El enemigo sigue ocupando su lugar
// (state DEAD, thrown 7) hasta el final, asi que nada nuevo entra mientras dura.
// ---------------------------------------------------------------------------
// (13/11) El cuadro grande: el del morado (PAL2), el naranja (PAL2, otros dos indices) y el blanco/cuchillo (PAL3, la
// paleta del blanco). La linea de paleta sale del propio soldier (scaleThrowStart).
static const SpriteDefinition* scaleThrowDef(const Enemy* e) {
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE || e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN ||
        e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN) return &foot_scale_throw_orange;   // pistola y abanico: el traje naranja
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) return &foot_scale_throw_yellow;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE || e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) return &foot_scale_throw_white;   // PAL3
    return &foot_scale_throw;
}

// (13/11) Cualquier soldier de la paleta del morado (el morado, la lanza y el martillo) y el naranja, no solo el ultimo:
// el cooldown de la llave (PLAYER_THROW_CD_F) ya la espacia. Es AL AZAR (SCALE_THROW_PCT %): si no sale,
// vuela hacia atras como siempre. Se tira el dado una vez, al soltarlo.
bool scaleThrowForce = FALSE;   // (21/11) ver enemy.h
u8   scaleThrowHits  = 0;

static bool scaleThrowOk(const Enemy* e) {
    if (dificultad == DIFICULTAD_ARCADE) return FALSE;     // (13/11) solo en MEGA MODE
    if (e->type != ENEMY_TYPE_FOOT_SOLDIER && e->type != ENEMY_TYPE_FOOT_SOLDIER_SPEAR &&
        e->type != ENEMY_TYPE_FOOT_SOLDIER_HAMMER && e->type != ENEMY_TYPE_FOOT_SOLDIER_ORANGE &&
        e->type != ENEMY_TYPE_FOOT_SOLDIER_WHITE  && e->type != ENEMY_TYPE_FOOT_SOLDIER_KNIFE &&
        e->type != ENEMY_TYPE_FOOT_SOLDIER_YELLOW && e->type != ENEMY_TYPE_FOOT_SOLDIER_GUN   &&
        e->type != ENEMY_TYPE_FOOT_SOLDIER_FAN) return FALSE;
    // Con otros enemigos en pantalla la VRAM puede no alcanzar para los 224 tiles del cuadro grande: se
    // comprueba ANTES de sacar el sprite del soldier (si no entra, vuela hacia atras como siempre).
    if (!e->sprite || !e->sprite->definition) return FALSE;
    if (scaleThrowForce) return TRUE;                    // (21/11) siempre; sin VRAM se cuenta igual (scaleThrowStart)
    if ((u16)SPR_getFreeVRAM() + e->sprite->definition->maxNumTile < scaleThrowDef(e)->maxNumTile) return FALSE;
    return (u8)(random() % 100) < SCALE_THROW_PCT;
}

// Termina la muerte sin explosion de hoja: el soldier ya no esta; se libera el lugar.
static void scaleThrowFinish(Enemy* e) {
    if (e->sprite) { SPR_releaseSprite(e->sprite); e->sprite = NULL; }
    releaseTarget(e->target);
    e->thrown = 0;
    e->state  = ENEMY_STATE_INACTIVE;
    scaleThrowHits++;                             // (21/11) llego a la pantalla
    sfxBoom(15);                                  // el golpe contra la pantalla
    stageShakeAmp(SCALE_THROW_SHAKE_FRAMES, SCALE_THROW_SHAKE_AMP);   // (14/11) vibracion de camara
}

static void scaleThrowStep(Enemy* e) {
    static const u8 ticks[SCALE_THROW_FRAMES] = SCALE_THROW_TICKS;
    u8 f = 0, t = e->throwT;
    while (f < SCALE_THROW_FRAMES && t >= ticks[f]) { t = (u8)(t - ticks[f]); f++; }
    if (f >= SCALE_THROW_FRAMES) { scaleThrowFinish(e); return; }
    // Se desplaza apenas hacia donde iba a volar (el lado contrario al que mira la tortuga) mientras cae.
    s16 cx = (s16)(e->x + e->w / 2 - e->cameraOffsetX - e->throwDir * (s16)(e->throwT * SCALE_THROW_DRIFT));
    s16 cy = (s16)(e->y - e->jumpZ - stageCamY - enemyBodyH(e) / 2);    // al medio del cuerpo que se llevaba
    SPR_setAutoAnimation(e->sprite, FALSE);
    SPR_setAnimAndFrame(e->sprite, 0, f);
    SPR_setPosition(e->sprite, (s16)(cx - SCALE_THROW_W / 2), (s16)(cy - SCALE_THROW_H / 2));
    SPR_setDepth(e->sprite, SPR_MIN_DEPTH);       // por delante de todo
    e->throwT++;
}

// TRUE si tomo el control (el llamador no sigue con el vuelo de siempre).
static bool scaleThrowStart(Enemy* e) {
    if (!scaleThrowOk(e)) return FALSE;
    u16 pal = (u16)((e->sprite->attribut & TILE_ATTR_PALETTE_MASK) >> TILE_ATTR_PALETTE_SFT);
    SPR_releaseSprite(e->sprite);                 // primero el del soldier: libera su VRAM
    e->sprite = NULL;
    if (e->thrower) addPlayerScore(e->thrower, 1);
    const SpriteDefinition* def = scaleThrowDef(e);   // solo mira e->type: el sprite del soldier ya se solto
    if (sprVramFits(def->maxNumTile))
        e->sprite = SPR_addSprite(def, 0, 0, TILE_ATTR(pal, TRUE, FALSE, FALSE));
    if (!e->sprite) { scaleThrowFinish(e); return TRUE; }     // sin lugar en VRAM: desaparece sin animacion
    e->thrown = 7;
    e->throwT = 0;
    scaleThrowStep(e);                            // ya en este frame: que no se vea en (0,0)
    return TRUE;
}

// (08/11) Los que tienen cuadros propios contra la pared: el morado, el naranja y (09/11) el
// blanco de espada. Devuelve la fila de "pegado a la pared" o -1 si el tipo no la tiene.
static s16 enemyWallAnim(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER:        return ENEMY_ANIM_WALL;
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_WALL;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_WALL;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return HAMMER_ANIM_WALL;     // (09/11) copiados del morado
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return SPEAR_ANIM_WALL;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_ANIM_WALL;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_WALL;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_ANIM_WALL;
        default:                             return -1;
    }
}

// (09/11) El morado, el martillo y la lanza tienen la fila "baja por la pared (0-1) y cae boca abajo y
// explota". Devuelve esa fila o -1. (El blanco la tiene desde la 2da vuelta del 09/11: 0-1 baja, 2-7 explota.)
static s16 enemyFaceDownAnim(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER:        return ENEMY_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  return WHITE_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: return HAMMER_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return SPEAR_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return KNIFE_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return YELLOW_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return GUN_ANIM_WALL_SLIDE;
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_ANIM_FACEDOWN;
        default:                             return -1;
    }
}

// Cuanto dura la caida boca abajo + explosion (cuadros 2..) de cada tipo, en ticks.
static u16 enemyFaceDownTime(const Enemy* e) {
    switch (e->type) {
        // (08/12) white, knife, yellow, gun y fan: a mano, 4 ticks por cuadro (cuadros 2..8), como el morado (enemyDeathManual).
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW:
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return FW_FACEDOWN_TIME;
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ORANGE_FACEDOWN_TIME;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER:
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return FW_FACEDOWN_TIME;     // a mano: 4 ticks por cuadro
        default:                             return ENEMY_FACEDOWN_EXPLODE_TIME;
    }
}

// Idem para "baja por la pared" (el naranja solo tiene su fila de 3 cuadros, que se anima sola).
static void enemyWallSlideStart(Enemy* e) {
    if (enemyFaceDownAnim(e) >= 0) {                    // (09/11) cuadros 0-1 a mano; del 2 en adelante es la explosion
        SPR_setAutoAnimation(e->sprite, FALSE);
        SPR_setAnimAndFrame(e->sprite, (u16)enemyFaceDownAnim(e), 0);
        return;
    }
    SPR_setAnimAndFrame(e->sprite, ORANGE_ANIM_WALL_SLIDE, 0);   // (ya no se usa: todos los que tienen pared tienen caida boca abajo)
    SPR_setAnimationLoop(e->sprite, FALSE);
}

// (08/11) Termina la muerte en el piso: sigue la animacion de muerte desde el
// frame tirado, con la explosion y su sonido (como la llave al caer).
static void deathFlyFinish(Enemy* e) {
    e->thrown  = 0;
    e->jumpZ   = 0;
    e->jumpZq  = 0;
    e->jumpVel = 0;
    e->deathDir = 0;
    e->deathSpeed = 0;
    SPR_setAutoAnimation(e->sprite, TRUE);
    SPR_setAnimationLoop(e->sprite, FALSE);
    if (e->deathFaceDown) {              // (09/11) bajo por la pared: explota boca abajo
        e->timer = enemyFaceDownTime(e);
        SPR_setAnimAndFrame(e->sprite, (u16)enemyFaceDownAnim(e), 2);
    } else {
        e->timer = enemyExplodeResume(e);
        SPR_setAnimAndFrame(e->sprite, e->anim, 1);
    }
    sfxBoom(15);
}

// (14/11) Yendo a la derecha de e->x a *nx: si el frente del cuerpo entra en una pared de la
// voltereta, retrocede *nx hasta justo afuera y devuelve TRUE.
static bool enemyFlipWallHit(const Enemy* e, s16* nx) {
    if (!flyWallProbe) return FALSE;
    s16 off = (s16)(e->w / 2 + enemyBodyHalfW(e));
    if (!flyWallProbe((s16)(*nx + off), e->y)) return FALSE;
    s16 x = *nx;
    while (x > e->x && flyWallProbe((s16)(x + off), e->y)) x--;
    *nx = x;
    return TRUE;
}

// (08/11) La muerte del arcade: vuelo en arco, pared, tirado (ver ENEMY_KILL_*).
static void deathFlyStep(Enemy* e) {
    s16 half = enemyBodyHalfW(e);
    switch (e->thrown) {
    case 3: {                                           // volando
        if (e->flyVx > ENEMY_DEATH_DRAG_Q) e->flyVx -= ENEMY_DEATH_DRAG_Q; else e->flyVx = 0;
        s32 nq = e->flyXq + (s32)e->deathDir * e->flyVx;
        s16 nx = (s16)(nq >> 8);
        s16 ncx = (s16)(nx + e->w / 2);
        bool wall = FALSE;
        if (e->flyWall) {
            s16 wl = (s16)(e->cameraOffsetX + half);
            s16 wr = (s16)(e->cameraOffsetX + 320 - half);
            if (e->deathDir < 0 && ncx < wl) { nx = (s16)(wl - e->w / 2); wall = TRUE; }
            if (e->deathDir > 0 && ncx > wr) { nx = (s16)(wr - e->w / 2); wall = TRUE; }
        }
        if (e->deathDir > 0 && nx > enemyFlyMaxX(e)) { nx = enemyFlyMaxX(e); wall = TRUE; }   // pared del nivel
        if (e->deathDir > 0 && enemyFlipWallHit(e, &nx)) wall = TRUE;                  // (14/11) pared de la voltereta
        e->x = nx;
        e->flyXq = wall ? ((s32)nx << 8) : nq;
        if (wall) {
            // Contra la pared: pegado un momento, con el golpe seco.
            e->thrown = 4;
            e->flyT   = 0;
            e->flyVx  = 0;
            XGM2_playPCMEx(hit_foot_sfx, sizeof(hit_foot_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);   // (13/11) el "PAF" del golpe seco; boss_hit (el "Ow") es solo de los jefes
            if (enemyWallAnim(e) >= 0) {                        // (08/11) su cuadro contra la pared
                SPR_setAutoAnimation(e->sprite, TRUE);
                SPR_setAnimAndFrame(e->sprite, (u16)enemyWallAnim(e), 0);
                SPR_setAnimationLoop(e->sprite, TRUE);
            }
            break;
        }
        e->jumpVel -= ENEMY_KILL_GRAV_Q;
        if (e->jumpVel < ENEMY_KILL_VZ_MIN_Q) e->jumpVel = ENEMY_KILL_VZ_MIN_Q;
        e->jumpZq += e->jumpVel;
        if (e->jumpZq <= 0) {                           // cayo: tirado
            e->jumpZq = 0;
            e->thrown = 6;
            e->flyT   = 0;
            SPR_setFrame(e->sprite, 1);
        }
        break;
    }
    case 4:                                             // pegado a la pared
        if (++e->flyT >= ENEMY_WALL_STICK_T) {
            e->thrown = 5; e->flyT = 0;
            if (enemyWallAnim(e) >= 0) enemyWallSlideStart(e);
        }
        break;
    case 5:                                             // baja por la pared
        e->jumpZq -= ENEMY_WALL_SLIDE_Q;
        if (enemyFaceDownAnim(e) >= 0)                  // (09/11) 2 cuadros de bajada, quieto en el 2o
            SPR_setFrame(e->sprite, (e->flyT++ >= ENEMY_WALL_SLIDE_HOLD) ? 1 : 0);
        if (e->jumpZq <= 0) {
            e->jumpZq = 0;
            if (enemyFaceDownAnim(e) >= 0) {            // (09/11) cae boca abajo y explota enseguida
                e->deathFaceDown = TRUE;
                deathFlyFinish(e);
                return;
            }
            e->thrown = 6;
            e->flyT   = 0;
            if (enemyWallAnim(e) >= 0) {                        // vuelve a la fila de la muerte
                SPR_setAutoAnimation(e->sprite, FALSE);
                SPR_setAnimAndFrame(e->sprite, e->anim, 1);
            } else {
                SPR_setFrame(e->sprite, 1);
            }
        }
        break;
    case 6:                                             // tirado, deslizandose
        if (e->flyVx > 0) {
            if (e->flyVx > ENEMY_DEATH_LIE_DRAG_Q) e->flyVx -= ENEMY_DEATH_LIE_DRAG_Q; else e->flyVx = 0;
            e->flyXq += (s32)e->deathDir * e->flyVx;
            e->x = clampS16((s16)(e->flyXq >> 8), enemyMinX(e), enemyFlyMaxX(e));
        }
        if (++e->flyT >= ENEMY_LIE_T) { deathFlyFinish(e); return; }
        break;
    default: break;
    }
    e->jumpZ = (s16)(e->jumpZq >> 8);
    SPR_setVFlip(e->sprite, FALSE);
    SPR_setHFlip(e->sprite, (e->dir < 0));
    SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e),
                    e->y - e->footOffset - e->jumpZ - stageCamY);
    SPR_setDepth(e->sprite, (s16)(-(e->y) - 1));
}

static void thrownStep(Enemy* e) {
    bool vflip = FALSE;
    if (e->thrown == 7) { scaleThrowStep(e); return; }       // (13/11) hacia la pantalla
    if (e->thrown == 1) {
        Player* p = e->thrower;
        if (p && playerIsThrowing(p) && e->throwT < ENEMY_THROWN_CARRY_F) {
            u8  k   = (u8)(e->throwT / ENEMY_THROWN_POSE_F);
            s16 pcx = (s16)(p->x + PLAYER_SPRITE_W / 2);
            u8  c   = (p->charIndex == 2) ? 1 : 0;
            e->x     = (s16)(pcx + e->throwDir * thrownCarryDX[c][k] - e->w / 2);
            e->jumpZ = thrownCarryZ[c][k];
            vflip    = (k >= 2);
            e->throwT++;
        } else {
            // (13/11) Soltado de verdad (no cortado) y es el ultimo morado: va hacia la pantalla.
            if (p && e->throwT >= ENEMY_THROWN_CARRY_F && scaleThrowStart(e)) return;
            // Lo suelta (o le cortaron la llave a la tortuga): sale volando
            // hacia atras con la pose del golpe que mata.
            e->thrown  = 2;
            e->jumpZq  = (s32)e->jumpZ << 8;
            e->jumpVel = ENEMY_THROWN_VZ_Q;
            e->dir     = e->throwDir;
            {   // (09/11) sale volando hacia atras: si esta en pantalla puede pegar contra la pared
                s16 sx = (s16)(getEnemyCenterX(e) - e->cameraOffsetX);
                e->flyWall = FALSE;   // (13/11) sin paredes invisibles (ver ENEMY_SCREEN_WALLS)
                (void)sx;
            }
            e->anim    = enemyAnimExplode(e);
            SPR_setAnimAndFrame(e->sprite, e->anim, 0);
            enemyDeathPose(e);
            if (p) addPlayerScore(p, 1);
        }
    }
    if (e->thrown == 2) {
        s16 nx = (s16)(e->x - e->throwDir * ENEMY_THROWN_VX);
        // (09/11) Pared (borde de la pantalla o del nivel): se pega, baja y explota boca abajo,
        // igual que el que muere de un golpe (deathFlyStep, estados 4 y 5).
        if (enemyWallAnim(e) >= 0) {
            s16 half = enemyBodyHalfW(e);
            s16 ncx  = (s16)(nx + e->w / 2);
            s16 wl   = (s16)(e->cameraOffsetX + half);
            s16 wr   = (s16)(e->cameraOffsetX + 320 - half);
            bool wall = FALSE;
            if (e->flyWall && -e->throwDir < 0 && ncx < wl) { nx = (s16)(wl - e->w / 2); wall = TRUE; }
            if (e->flyWall && -e->throwDir > 0 && ncx > wr) { nx = (s16)(wr - e->w / 2); wall = TRUE; }
            if (-e->throwDir > 0 && nx > enemyFlyMaxX(e))      { nx = enemyFlyMaxX(e);          wall = TRUE; }
            if (-e->throwDir > 0 && enemyFlipWallHit(e, &nx)) wall = TRUE;                // (14/11) pared de la voltereta
            if (wall) {
                e->x       = nx;
                e->flyXq   = (s32)nx << 8;
                e->flyVx   = 0;
                e->deathDir = (s8)-e->throwDir;
                e->thrown  = 4;
                e->flyT    = 0;
                XGM2_playPCMEx(hit_foot_sfx, sizeof(hit_foot_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);   // (13/11) el "PAF" del golpe seco; boss_hit (el "Ow") es solo de los jefes
                SPR_setAutoAnimation(e->sprite, TRUE);
                SPR_setAnimAndFrame(e->sprite, (u16)enemyWallAnim(e), 0);
                SPR_setAnimationLoop(e->sprite, TRUE);
                deathFlyStep(e);
                return;
            }
        }
        e->x = clampS16(nx, enemyMinX(e), enemyFlyMaxX(e));
        e->jumpVel -= ENEMY_THROWN_GRAV_Q;
        e->jumpZq  += e->jumpVel;
        if (e->jumpZq <= 0) {
            if (enemyFaceDownAnim(e) >= 0) {            // (09/11) lanzado con la llave: cae y explota boca abajo
                e->jumpZq = 0;
                e->deathFaceDown = TRUE;
                deathFlyFinish(e);
                return;
            }
            // Al piso: sigue la muerte de siempre desde el frame tirado.
            e->thrown  = 0;
            e->jumpZ   = 0;
            e->jumpZq  = 0;
            e->jumpVel = 0;
            e->timer   = enemyExplodeResume(e);
            SPR_setAutoAnimation(e->sprite, TRUE);
            SPR_setAnimationLoop(e->sprite, FALSE);
            SPR_setAnimAndFrame(e->sprite, e->anim, 1);
            sfxBoom(15);
        } else {
            e->jumpZ = (s16)(e->jumpZq >> 8);
        }
    }
    SPR_setVFlip(e->sprite, vflip);
    SPR_setHFlip(e->sprite, (e->dir < 0));
    SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e),
                    e->y - e->footOffset - e->jumpZ - stageCamY +
                    (vflip ? thrownVFlipShift(e) : 0));
    SPR_setDepth(e->sprite, (s16)(-(e->y) - 1));
}

// (15/10) El salto con espadazo del blanco le gana a la patada voladora de la
// tortuga: en ese choque el golpe de la tortuga no cuenta (y el espadazo si
// le pega en el aire, ver enemyCanHitPlayer).
static bool whiteAirSlashVsJumpKick(const Enemy* e, const Player* p) {
    return e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE &&
           e->state == ENEMY_STATE_ATTACK && e->attackType == ENEMY_ATTACK_JUMP &&
           isPlayerJumpKicking(p);
}

bool enemyCanHitPlayer(const Enemy* e, const Player* p) {
    if (whiteAirSlashVsJumpKick(e, p)) return playerCanBeHitAir(p);
    return playerCanBeHit(p);
}

// (02/11) Patada voladora: la FLYKICK del blanco y del cuchillo y la KICK del
// morado y del naranja (la del cuchillo es una patada corta, no voladora).
static bool enemyAttackIsFlyKick(const Enemy* e) {
    if (e->attackType == ENEMY_ATTACK_FLYKICK) return TRUE;
    return e->attackType == ENEMY_ATTACK_KICK &&
           (e->type == ENEMY_TYPE_FOOT_SOLDIER || e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE);
}

// (02/11) Golpe cuerpo a cuerpo de foot soldier: LIVIANO, y el 3ro seguido te
// tumba (damagePlayerMelee). La patada voladora y el salto con espadazo
// derriban de una.
void enemyDamagePlayer(const Enemy* e, Player* p) {
    if (whiteAirSlashVsJumpKick(e, p))  damagePlayerAir(p, getEnemyCenterX(e));
    else if (enemyAttackIsFlyKick(e))   damagePlayer(p, getEnemyCenterX(e));
    else if (e->attackType == ENEMY_ATTACK_JUMP) damagePlayer(p, getEnemyCenterX(e));
    else                                damagePlayerMelee(p, getEnemyCenterX(e));
}

// (15/12) Sonido de un golpe de soldier que CONECTA con una tortuga. El del cuchillo (cuchillada: todo ataque suyo cuerpo a cuerpo que no
// sea la patada, la voladora o el cuchillo tirado) suena como en el arcade: turtle_hit_sounds[enemy_knife_stab] = 0xA5 (knife_stab_sfx).
void enemyHitPlayerSfx(const Enemy* e) {
#if !TMNT_SLIM
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE && e->attackType != ENEMY_ATTACK_KICK &&
        e->attackType != ENEMY_ATTACK_FLYKICK && e->attackType != ENEMY_ATTACK_KNIFE_THROW) {
        XGM2_playPCMEx(knife_stab_sfx, sizeof(knife_stab_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        return;
    }
#endif
    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

bool playerAttackHitsEnemy(const Player* p, const Enemy* e) {
    if (whiteAirSlashVsJumpKick(e, p)) return FALSE;
    bool hit = playerAttackHitsEnemyBox(p, e);
    // Combo del arcade: el golpe conecto contra ESTE soldier (candidato a la
    // llave del golpe siguiente).
    if (hit) playerAttackLanded((Player*)p, (void*)e);
    return hit;
}

static bool playerAttackHitsEnemyBox(const Player* p, const Enemy* e) {
    s16 cx = getEnemyCenterX(e);
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE:
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW:
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER:
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:
            return playerAttackHitsBox(p, cx, e->y, ENEMY_ATK_HALF_W, enemyBodyH(e));   // (11/12) ancho del arcade
        default:
            // morado: la franja de alto de su hurtbox; (11/12) el ancho, el del arcade y centrado en los pies.
            return playerAttackHitsBand(p, cx, e->y, ENEMY_ATK_HALF_W,
                                        ENEMY_HURT_TOP_PURPLE, ENEMY_HURT_BOT_PURPLE);
    }
}

s16 enemyBodyH(const Enemy* e) {
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: return ENEMY_BODY_H_ORANGE;
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  return ENEMY_BODY_H_WHITE;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: return ENEMY_BODY_H_YELLOW;
        case ENEMY_TYPE_FOOT_SOLDIER_FAN:
        case ENEMY_TYPE_FOOT_SOLDIER_GUN:    return ENEMY_BODY_H_GUN;
        case ENEMY_TYPE_FOOT_SOLDIER_HAMMER:
        case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  return ENEMY_BODY_H_FW;
        default:                             return ENEMY_BODY_H_PURPLE;
    }
}

// (06/10) El de la lanza, despues de tirarla, pasa a ser un foot soldier
// MORADO comun (como en el remaster): misma vida, misma posicion, otra hoja.
static void enemySpearToPurple(Enemy* e) {
    s16 cx = getEnemyCenterX(e);
    e->type       = ENEMY_TYPE_FOOT_SOLDIER;
    e->w          = ENEMY_SPRITE_W_PURPLE;
    e->h          = ENEMY_SPRITE_H_PURPLE;
    e->footOffset = ENEMY_FOOT_OFFSET_PURPLE;
    e->x          = (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2);
    e->flankTimer = 0;
    e->circling   = 0;
    e->circleDY   = 0;
    e->hopT       = 0;
    e->hopZ       = 0;
    e->hitToggle  = 0;
    e->hitRun     = 0;      // (14/12)
    e->hurtRun    = 0;
    SPR_setDefinition(e->sprite, &foot_soldier);
    SPR_setAutoAnimation(e->sprite, TRUE);
    e->anim = 0xFF;
    enemySetAnim(e, ENEMY_ANIM_IDLE, TRUE);
}

// ---------------------------------------------------------------------------
// UPDATE PRINCIPAL
// ---------------------------------------------------------------------------
// (14/09) El nucleo trabaja con un ARREGLO de jugadores (1..4). updateEnemy
// queda como envoltorio de 1-2 jugadores para no tocar los llamadores viejos.
void updateEnemy(Enemy* e, Player* player1, Player* player2, bool twoPlayers) {
    Player* pls[2] = { player1, twoPlayers ? player2 : player1 };
    updateEnemyN(e, pls, twoPlayers ? 2 : 1);
}

s16 enemyShakeX(const Enemy* e) {
    if (e->shake == 0) return 0;
    s16 amp = (e->shake > ENEMY_SHAKE_SOFT_TICKS) ? ENEMY_SHAKE_AMP : 1;
    if (e->shake > ENEMY_SHAKE_TICKS && e->shake > ENEMY_SHAKE_RUN_BIG_TICKS) amp = ENEMY_SHAKE_RUN_AMP;   // (15/12) embestida
    return (e->shake & 1) ? amp : (s16)-amp;
}

// ===========================================================================
// (08/11) IA DEL MORADO COMO EN EL ARCADE -- ver PURPLE_ARCADE_AI en enemy.h
// ===========================================================================
enum { PA_MV_WALK = 0, PA_MV_SIDE, PA_MV_KEEP, PA_MV_BACKOFF, PA_MV_RUN,
       PA_MV_SHUFFLE, PA_MV_CIRCLE, PA_MV_CHARGE, PA_MV_ACROSS };

// Los dos costados de cada tortuga. Quien lo tiene se anota cada frame en
// paSideNext; al cambiar de frame (vtimer) eso pasa a paSideOwner. Si nadie
// lo renueva, se libera solo (no hay que acordarse de soltarlo al morir).
static Enemy* paSideOwner[ENEMY_MAX_TARGETS][2];
static Enemy* paSideNext[ENEMY_MAX_TARGETS][2];
static u32    paSideFrame;

static void paSideTick(void) {
    if (paSideFrame == vtimer) return;
    paSideFrame = vtimer;
    for (u8 i = 0; i < ENEMY_MAX_TARGETS; i++) {
        paSideOwner[i][0] = paSideNext[i][0]; paSideOwner[i][1] = paSideNext[i][1];
        paSideNext[i][0]  = paSideNext[i][1] = NULL;
    }
}
static bool paSideFree(u8 t, u8 s, const Enemy* e) {
    return paSideOwner[t][s] == NULL || paSideOwner[t][s] == e;
}
static void paLeaveSide(Enemy* e) { e->paSide = 0; if (e->paApp == 1) e->paApp = 0; e->paT = 0; }

// Velocidad Q8 de modulo 'spd' hacia (vx, vy) (aproximacion octogonal).
static void paAim(Enemy* e, s16 vx, s16 vy, s16 spd) {
    s16 ax = absS16(vx), ay = absS16(vy);
    s16 len = (ax > ay) ? (s16)(ax + ay / 2) : (s16)(ay + ax / 2);
    if (len == 0) { e->paVx = e->paVy = 0; return; }
    e->paVx = (s16)((s32)vx * spd / len);
    e->paVy = (s16)((s32)vy * spd / len);
}

// (01/12) Raw: con el codigo de invencibilidad la tortuga parecia siempre caida y los soldiers no la buscaban.
static bool paTurtleDown(Player* p) { return !playerCanBeHitAirRaw(p) && !isPlayerGameOver(p); }

// (08/11) El naranja piensa igual (ORANGE_ARCADE_AI), con su tabla.
static inline bool enemyArcadeAI(const Enemy* e) {
    return (PURPLE_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER) ||
           (ORANGE_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) ||
           (WHITE_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) ||
           (KNIFE_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) ||
           (SPEAR_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR) ||
           (HAMMER_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) ||
           (YELLOW_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) ||
           (GUN_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN) ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN;                          // (09/11)
}

// Piensa (arcade enemy_think). Devuelve el estado nuevo.
static EnemyState purpleArcadeChase(Enemy* e, Player* p, u8 ti) {
    paSideTick();
    s16 pcx = (s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2);
    s16 py  = getPlayerY(p);
    s16 ecx = getEnemyCenterX(e);
    s16 dxs = (s16)(pcx - ecx), dys = (s16)(py - e->y);
    s16 adx = absS16(dxs), ady = absS16(dys);
    bool down = paTurtleDown(p);
    if (ti >= ENEMY_MAX_TARGETS) ti = 0;

    // --- el costado que tiene: lo renueva, o lo perdio ---
    if (e->paApp == 1 && e->paSide) {
        u8 s = (e->paSide > 0) ? 1 : 0;
        if (!paSideFree(ti, s, e)) paLeaveSide(e);
        else paSideNext[ti][s] = e;
    }
    // --- acercamiento ---
    bool leftFree = paSideFree(ti, 0, e), rightFree = paSideFree(ti, 1, e);
    if (e->paApp == 0) {
        if (!leftFree && !rightFree) { e->paApp = 2; e->paT = 0; }
        else if (adx < PA_NEAR && ady < PA_NEAR) {
            u8 s = (ecx < pcx) ? 0 : 1;                       // el de su lado primero
            if (!(s ? rightFree : leftFree)) s ^= 1;
            e->paSide = s ? 1 : -1;
            paSideOwner[ti][s] = paSideNext[ti][s] = e;
            e->paApp = 1; e->paT = 0;
        }
    } else if (e->paApp == 1) {
        if (adx >= PA_FAR || ady >= PA_FAR) paLeaveSide(e);
    } else if (e->paApp == 2) {
        if (leftFree || rightFree) { e->paApp = 0; e->paT = 0; }
    }
    bool mayAttack = TRUE;
    if (e->paApp == 1) {
        if (down) { e->paSide = 0; e->paApp = 3; e->paT = 0; mayAttack = FALSE; }
        else if (p->state == STATE_ATTACKING && ady < 8 &&
                 getPlayerDir(p) == ((ecx > pcx) ? 1 : -1) &&
                 (u16)(random() % 100) < PA_DODGE_PCT) {
            e->paSide = 0; e->paApp = 4; e->paT = 0; mayAttack = FALSE;
        }
    }
    if (e->paApp >= 3) mayAttack = FALSE;

    // --- ataques (arcade: 4 franjas por distancia, lane <= 4 px) ---
    // (02/12) Una tortuga SUJETADA POR UN FOOT si se puede golpear: los otros soldiers le pegan (playerCanBeHit lo
    // permite y damagePlayer le muestra el cuadro 3 de ANIM_HELD sin soltarla). Antes todos menos el naranja se
    // quedaban al lado sin atacar mientras estuviera agarrada. Con el latigo del robot o un Mouser (otro tipo de
    // agarre) sigue como antes.
    const bool atkOk = !playerIsGrabbed(p) || playerIsFootGrabbed(p);
    s16 sx = (s16)(ecx - e->cameraOffsetX);
    bool orange = (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE);
    bool yellow = (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW);
    bool orangeLike = orange || yellow;      // misma tabla de golpes (el amarillo tira el boomerang)
    bool sword  = (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE);
    bool knife  = (e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE);
    bool spear  = (e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR);
    bool hammer = (e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER);
    bool gun    = (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN || e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN);   // (09/11) el abanico usa su tabla
    if (gun && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        adx >= 1 && atkOk) {
        // (08/11) Pistola: su tabla del arcade (ver GUN_ARCADE_AI).
        u8 atk = 0;
        if (adx >= 32 && adx <= 160 && ady <= PA_LANE && (u16)(random() % 100) < 99)
            atk = ENEMY_ATTACK_GUN;
        else if (adx <= 48 && ady <= PA_LANE + 2 && (u16)(random() % 100) < 30)
            atk = ENEMY_ATTACK_FRONT;
        if (atk) {
            if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
            e->attackType = atk;
            if (!attackIsRanged(atk)) enemiesAttacking++;
            e->attackHit  = 0;
            e->comboLen   = 1;
            e->comboStep  = 0;
            e->atkAcc     = 0;
            e->timer      = comboStepsFor(e->type, atk)->time;
            return ENEMY_STATE_ATTACK;
        }
    }
    bool plainAnim = sword || knife || yellow || spear || hammer || gun;   // hojas con sus propias filas
    if (hammer && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        ady <= PA_LANE + 1 && adx >= 1 && adx <= 48 && atkOk &&
        (u16)(random() % 100) < 50) {
        // (08/11) Martillo: su tabla del arcade (ver HAMMER_ARCADE_AI).
        if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
        e->attackType = ENEMY_ATTACK_FRONT;
        enemiesAttacking++;
        e->attackHit  = 0;
        e->comboLen   = 1;
        e->comboStep  = 0;
        e->atkAcc     = 0;
        e->timer      = HAMMER_ARC_TIME;
        return ENEMY_STATE_ATTACK;
    }
    if (spear && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        ady <= PA_LANE && adx >= 1 && atkOk) {
        // (08/11) Lanza: su tabla del arcade (ver SPEAR_ARCADE_AI).
        u8 atk = 0;
        if (adx <= 63) { if ((u16)(random() % 100) < 50) atk = ENEMY_ATTACK_FRONT; }
        else if (adx >= 80 && adx <= 96 && e->spearThrow && (u16)(random() % 100) < 3)
            atk = ENEMY_ATTACK_SPEAR_THROW;
        if (atk) {
            if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
            e->attackType = atk;
            if (!attackIsRanged(atk)) enemiesAttacking++;
            e->attackHit  = 0;
            e->comboLen   = 1;
            e->comboStep  = 0;
            e->atkAcc     = 0;
            e->timer      = comboStepsFor(e->type, atk)->time;
            return ENEMY_STATE_ATTACK;
        }
    }
    if (knife && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        ady <= PA_LANE && adx >= 1 && atkOk) {
        // (08/11) Cuchillo: su tabla del arcade (ver KNIFE_ARCADE_AI).
        u8 band = 0xFF;
        if      (adx <= 48)               band = 0;
        else if (adx >= 49 && adx <= 63)  band = 1;
        else if (adx >= 64 && adx <= 80)  band = 2;
        if (band != 0xFF && (u16)(random() % 100) < 80) {
            u16 r = (u16)(random() % 100);
            u8 atk = (band == 0) ? ENEMY_ATTACK_FRONT
                   : (band == 1) ? ((r < 50) ? ENEMY_ATTACK_KICK : ENEMY_ATTACK_FLYKICK)
                                 : ENEMY_ATTACK_KNIFE_THROW;
            if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
            e->attackType = atk;
            if (!attackIsRanged(atk)) enemiesAttacking++;
            e->attackHit  = 0;
            e->comboLen   = 1;
            e->comboStep  = 0;
            e->atkAcc     = 0;
            e->timer      = comboStepsFor(e->type, atk)->time;
            return ENEMY_STATE_ATTACK;
        }
    }
    if (sword && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        ady <= PA_LANE && adx >= 1 && atkOk) {
        // (08/11) Espada: su tabla del arcade (ver WHITE_ARCADE_AI).
        u8 chance = 0, band = 0xFF;
        if      (adx <= 31)               { chance = 40; band = 0; }
        else if (adx >= 32 && adx <= 40)  { chance = 30; band = 1; }
        else if (adx >= 48 && adx <= 56)  { chance = 20; band = 2; }
        else if (adx >= 62 && adx <= 70)  { chance = 10; band = 3; }
        if (band != 0xFF && (u16)(random() % 100) < chance) {
            u16 r = (u16)(random() % 100);
            u8 atk;
            switch (band) {
            case 0:
            case 1:  atk = (r < 50) ? ENEMY_ATTACK_PUNCH : ENEMY_ATTACK_FRONT; break;   // tajo / tajo bajo
            case 2:  atk = (r < 30) ? ENEMY_ATTACK_PUNCH : (r < 60) ? ENEMY_ATTACK_FRONT
                         : ENEMY_ATTACK_JUMP; break;
            default: atk = ENEMY_ATTACK_JUMP; break;
            }
            if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
            e->attackType = atk;
            enemiesAttacking++;
            e->attackHit  = 0;
            e->comboLen   = (atk == ENEMY_ATTACK_JUMP) ? 0 : 1;
            e->comboStep  = 0;
            e->atkAcc     = 0;
            e->timer      = enemyAttackTime(e);
            return ENEMY_STATE_ATTACK;
        }
    }
    if (orangeLike && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        ady <= PA_LANE && adx >= 1) {
        // (08/11) Naranja: su tabla del arcade (ver ORANGE_ARCADE_AI).
        u8 chance = 0, band = 0xFF;
        if      (adx <= 31)               { chance = 40; band = 0; }
        else if (adx >= 32 && adx <= 40)  { chance = 30; band = 1; }
        else if (adx >= 48 && adx <= 56)  { chance = 20; band = 2; }
        else if (adx >= 64 && adx <= 96)  { chance = 40; band = 3; }
        if (yellow && band == 3 && (e->boomSlot >= 0 || !boomCanSpawn() ||
                                    ady > YELLOW_ALIGN_Y)) band = 0xFF;   // ya tiene uno en el aire
        if (band != 0xFF && (u16)(random() % 100) < chance) {
            u16 r = (u16)(random() % 100);
            u8 atk;
            switch (band) {
            case 0:  atk = (r < 20) ? ENEMY_ATTACK_FRONT : (r < 40) ? ENEMY_ATTACK_PUNCH
                         : (r < 90) ? ENEMY_ATTACK_SWING : ENEMY_ATTACK_HIGHKICK; break;
            case 1:  atk = (r < 30) ? ENEMY_ATTACK_FLYKICK : (r < 60) ? ENEMY_ATTACK_PUNCH
                         : (r < 90) ? ENEMY_ATTACK_SWING : ENEMY_ATTACK_HIGHKICK; break;
            case 2:  atk = (r < 30) ? ENEMY_ATTACK_KICK : (r < 60) ? ENEMY_ATTACK_HIGHKICK
                         : ENEMY_ATTACK_SWING; break;
            default: atk = yellow ? ENEMY_ATTACK_BOOMERANG : ENEMY_ATTACK_SHURIKEN; break;
            }
            if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
            e->attackType = atk;
            if (!attackIsRanged(atk)) enemiesAttacking++;
            e->attackHit  = 0;
            e->comboLen   = (atk == ENEMY_ATTACK_BOOMERANG) ? 0 : 1;   // el boomerang va por el camino simple
            e->comboStep  = 0;
            e->atkAcc     = 0;
            e->timer      = (atk == ENEMY_ATTACK_BOOMERANG) ? enemyAttackTime(e) : comboStepsFor(e->type, atk)->time;
            return ENEMY_STATE_ATTACK;
        }
    }
    if (!orangeLike && !sword && !knife && !spear && !hammer && !gun && mayAttack && !down && e->attackCooldown == 0 && sx > 0 && sx < ENEMY_SCREEN_W &&
        ady <= PA_LANE && adx >= 1 && atkOk) {
        u8 chance = 0, band = 0xFF;
        if      (adx <= 31)               { chance = 60; band = 0; }
        else if (adx >= 32 && adx <= 40)  { chance = 30; band = 1; }
        else if (adx >= 48 && adx <= 56)  { chance = 20; band = 2; }
        else if (adx >= 64 && adx <= 72)  { chance = 15; band = 3; }
        if (band != 0xFF && (u16)(random() % 100) < chance) {
            u16 r = (u16)(random() % 100);
            s8 atk = -1;                    // -2 = agarre
            // (08/11) Movidas del arcade (definicion 053EFE): 0 jab, 1 chop,
            // 2 swing, 3 patada alta, 4 patada voladora, 8 agarre.
            switch (band) {
            case 0: atk = (r < 80) ? -2 : ENEMY_ATTACK_SWING; break;
            case 1: atk = (r < 30) ? ENEMY_ATTACK_FRONT : (r < 60) ? ENEMY_ATTACK_PUNCH
                        : (r < 90) ? ENEMY_ATTACK_SWING : ENEMY_ATTACK_HIGHKICK; break;
            case 2: atk = (r < 30) ? ENEMY_ATTACK_KICK : (r < 60) ? ENEMY_ATTACK_HIGHKICK
                        : ENEMY_ATTACK_SWING; break;
            default: atk = ENEMY_ATTACK_KICK; break;
            }
            if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
            // (02/12) Ya sujetada por otro foot no hay agarre doble: el soldier le pega.
            if (atk == -2 && playerIsGrabbed(p)) atk = ENEMY_ATTACK_SWING;
            if (atk == -2) {
                // Agarre: solo por la espalda (la tortuga mirando para el otro lado).
                bool onBack = ((s32)(ecx - pcx) * getPlayerDir(p)) < 0;
                // (01/12) playerCanBeHit: si no es agarrable (p.ej. codigo de invencibilidad) no lo intenta: playerFootGrab
                // no haria nada y el soldier quedaria en GRAB un cuadro, repitiendo el gesto.
                if (onBack && !playerIsFootGrabbed(p) && playerCanBeHit(p)) {
                    playerFootGrab(p);
                    e->grabTarget = e->target;
                    e->grabbed    = p;
                    e->grabTimer  = ENEMY_GRAB_MAX_TIME;
                    e->attackCooldown = (u8)diffCooldown(PA_ATK_CD);
                    enemyHeldStart(e, p);
                    return ENEMY_STATE_GRAB;
                }
            } else {
                e->attackType = (u8)atk;
                enemiesAttacking++;
                e->attackHit  = 0;
                e->comboLen   = 1;                  // un golpe por ataque, como el arcade
                e->comboStep  = 0;
                e->atkAcc     = 0;
                e->timer      = enemyAttackTime(e);
                return ENEMY_STATE_ATTACK;
            }
        }
    }

    // --- elegir movimiento (arcade: la tabla de su acercamiento) ---
    if (e->paT == 0) {
        u16 r = (u16)(random() % 100);
        e->paSub = 0;
        switch (e->paApp) {
        case 0:  e->paMove = (sword || spear || hammer || gun || r < 90) ? PA_MV_WALK : PA_MV_CHARGE; break;
        case 1:  e->paMove = sword ? PA_MV_SIDE : (orangeLike || knife || spear || hammer || gun) ? ((r < 80) ? PA_MV_SIDE : PA_MV_CIRCLE)
                                    : (r < 60) ? PA_MV_SIDE : (r < 80) ? PA_MV_CIRCLE : PA_MV_SHUFFLE; break;
        case 2:  e->paMove = (knife || spear || hammer || gun) ? PA_MV_KEEP : (!sword && r < 70) ? PA_MV_KEEP : PA_MV_ACROSS; break;
        case 3:  e->paMove = PA_MV_BACKOFF; break;
        default: e->paMove = hammer ? PA_MV_BACKOFF : PA_MV_RUN; break;
        }
        switch (e->paMove) {
        case PA_MV_WALK:    e->paT = 8;   paAim(e, dxs, dys, 256); break;
        case PA_MV_CHARGE:  e->paT = 180; e->paVx = (dxs >= 0) ? 768 : -768; e->paVy = 0;
                            e->paCw = (random() & 1) ? 1 : 0; break;
        case PA_MV_SIDE:    e->paT = 240; break;
        case PA_MV_CIRCLE:  e->paT = 180; e->paCw = (random() & 1) ? 1 : -1; break;
        case PA_MV_SHUFFLE: e->paT = 48;  e->paVx = (dxs >= 0) ? -256 : 256; e->paVy = 0; break;
        case PA_MV_KEEP:    e->paT = 255; break;
        case PA_MV_ACROSS:  e->paT = 120; e->paVx = (dxs >= 0) ? 256 : -256; e->paVy = 0; break;
        case PA_MV_BACKOFF: e->paT = 255; paAim(e, (s16)-dxs, (s16)-dys, 256); break;
        default:            e->paT = 8;   paAim(e, (s16)-dxs, (s16)-dys, 512); break;
        }
    }

    // --- el movimiento ---
    bool crouch = FALSE;
    switch (e->paMove) {
    case PA_MV_WALK:                       // hacia ella; reapunta cada 8 f, se para a 32x32
        if (--e->paT == 0) { e->paT = 8; paAim(e, dxs, dys, 256); }
        if (e->paApp != 0) e->paT = 0;
        if (adx < 32 && ady < 32) e->paVx = e->paVy = 0;
        break;
    case PA_MV_CHARGE:                     // corre en X, se pasa y frena
        // paSub: 0 corriendo hacia ella; N > 1 sigue derecho N frames mas
        // (7, o 32 si esta lejos en Y y le toco); 1 frena 0,5 px/f hasta parar.
        if (e->paSub == 0) {
            if (adx <= 40) e->paSub = (ady >= 16 && e->paCw) ? 32 : 7;
            else if (--e->paT == 0) e->paVx = 0;           // tope de 180 f
        } else if (e->paSub > 1) {
            e->paSub--;
        } else {
            s16 b = 128;
            if (e->paVx > 0) e->paVx = (e->paVx > b) ? (s16)(e->paVx - b) : 0;
            else             e->paVx = (e->paVx < -b) ? (s16)(e->paVx + b) : 0;
            if (e->paVx == 0) e->paT = 0;
        }
        break;
    case PA_MV_SIDE: {                     // a su costado, alineado en la lane
        e->paT--;
        s8 s = e->paSide ? e->paSide : (s8)((ecx < pcx) ? -1 : 1);
        bool wrong = (s < 0 && ecx > pcx) || (s > 0 && ecx < pcx);
        if (ady >= 3) {
            if (adx < 32 || wrong) { e->paVx = (s16)(s * 320); e->paVy = 0; }
            else { e->paVx = 0; e->paVy = (dys > 0) ? 320 : -320; }
        } else if (adx < 16) {
            e->paVx = e->paVy = 0;
        } else {
            e->paVx = (dxs > 0) ? 320 : -320; e->paVy = 0;
        }
        if (e->paApp != 1) e->paT = 0;
        break;
    }
    case PA_MV_CIRCLE: {                   // corre alrededor: hacia ella girado +-
        e->paT--;
        // girado ~+112 / -67 grados: perpendicular con un poco de ida / vuelta
        // (02/12) Siempre por DEBAJO de la tortuga (mas abajo en pantalla): por arriba le daria la espalda. Si el
        // giro lo llevaria hacia arriba estando arriba de ella (dys > 6), invierte el sentido: asi recorre solo la
        // mitad de abajo (de un costado, por debajo, al otro costado) y vuelve.
        s16 cvx = 0, cvy = 0;
        for (u8 tryN = 0; tryN < 2; tryN++) {
            s16 px = (s16)(-dys * e->paCw), py2 = (s16)(dxs * e->paCw);
            cvx = (e->paCw > 0) ? (s16)(px - dxs / 3) : (s16)(px + dxs / 3);
            cvy = (e->paCw > 0) ? (s16)(py2 - dys / 3) : (s16)(py2 + dys / 3);
            if (!(dys > 6 && cvy < 0)) break;
            e->paCw = (s8)-e->paCw;
        }
        if (dys > 6 && cvy < 0) cvy = (s16)-cvy;
        paAim(e, cvx, cvy, 384);
        if (e->paApp != 1) e->paT = 0;
        break;
    }
    case PA_MV_SHUFFLE:                    // pasitos de ida y vuelta (4)
        e->paT--;
        if ((e->paT % 12) == 0) e->paVx = (s16)-e->paVx;
        break;
    case PA_MV_KEEP:                       // guarda distancia: 80..112
        e->paT--;
        if (adx < 80 && ady < 32)       paAim(e, (s16)-dxs, (s16)-dys, 256);
        else if (adx >= 112 || ady >= 64) paAim(e, dxs, dys, 256);
        else                            e->paVx = e->paVy = 0;
        if (e->paApp != 2) e->paT = 0;
        break;
    case PA_MV_ACROSS:
        e->paT--;
        if (e->paApp != 2) e->paT = 0;
        break;
    case PA_MV_BACKOFF:                    // se aleja 40 f y espera que se levante
        if (e->paSub < 40) e->paSub++;
        else { e->paVx = e->paVy = 0; crouch = TRUE; }
        if (!down) { e->paApp = 0; e->paT = 0; }
        break;
    default:                               // esquiva: 8 f a 2 px/f
        if (--e->paT == 0) e->paApp = 0;
        break;
    }

    // --- mover (Q8) dentro de los limites ---
    const s16 stuckX0 = e->x, stuckY0 = e->y;      // (15/11) para el watchdog de abajo
    e->paAccX = (s16)(e->paAccX + e->paVx);
    e->paAccY = (s16)(e->paAccY + e->paVy);
    s16 mx = (s16)(e->paAccX / 256), my = (s16)(e->paAccY / 256);
    e->paAccX = (s16)(e->paAccX - mx * 256);
    e->paAccY = (s16)(e->paAccY - my * 256);
    if (mx) {
        s16 nx = clampS16((s16)(e->x + mx), enemyMinX(e), enemyChaseMaxX(e));   // (14/11) cota de camara a la derecha
        if (nx == e->x && e->paMove == PA_MV_CIRCLE) e->paCw = (s8)-e->paCw;   // choco: al reves
        e->x = nx;
    }
    // (14/11) Si ya quedo pasado el borde (la camara se clavo con el afuera), se lo trae.
    if (e->x > enemyChaseMaxX(e)) e->x = enemyChaseMaxX(e);
    if (my) {
        s16 ny = clampS16((s16)(e->y + my), e->laneTop, e->laneBottom);
        if (ny == e->y && e->paMove == PA_MV_CIRCLE) e->paCw = (s8)-e->paCw;
        e->y = ny;
    }

    // (15/11) WATCHDOG: reporte de un tester (0.5.5, Dojo): un lancero "atascado en el ciclo de
    // caminata", inmatable, y la camara no se mueve. La IA pide moverse (paVx/paVy != 0) pero la
    // posicion no cambia (tope de camara, lane, otro soldier empujando...) y, como el movimiento
    // elegido dura hasta 255 cuadros y se renueva solo si algo lo cambia, queda caminando en el
    // lugar. Tras 60 cuadros seguidos asi se renueva el acercamiento: camina hacia la tortuga
    // (PA_MV_WALK) y, si ni asi avanza, pasa de largo hacia el centro de la camara.
    if (!crouch && (e->paVx != 0 || e->paVy != 0) && e->x == stuckX0 && e->y == stuckY0) {
        if (e->paStuck < 255) e->paStuck++;
        if (e->paStuck == 60 || e->paStuck == 120) {
            e->paApp = 0; e->paSub = 0; e->paMove = PA_MV_WALK; e->paT = 30;
            if (e->paStuck == 120) {
                s16 mid = (s16)(e->cameraOffsetX + ENEMY_SCREEN_W / 2);
                paAim(e, (s16)(mid - ecx), (s16)((e->laneTop + e->laneBottom) / 2 - e->y), 256);
                e->paStuck = 61;                       // si sigue trabado, a los 60 cuadros vuelve a probar hacia el centro
            } else {
                paAim(e, dxs, dys, 256);
            }
        }
    } else {
        e->paStuck = 0;
    }

    // --- mira a la tortuga y anima ---
    if (dxs != 0) e->dir = (dxs > 0) ? 1 : -1;
    if (crouch || (mx == 0 && my == 0 && e->paVx == 0 && e->paVy == 0)) {
        if (plainAnim) enemySetAnim(e, enemyAnimIdle(e), TRUE);
        else if (orange) enemySetAnim(e, crouch ? ORANGE_ANIM_GUARD : ORANGE_ANIM_IDLE, TRUE);
        else if (crouch) enemySetAnim(e, ENEMY_ANIM_GUARD, TRUE);
        else enemySetAnim(e, (enemiesAttacking > 0) ? ENEMY_ANIM_STANCE : ENEMY_ANIM_IDLE, TRUE);
    } else if (e->paMove == PA_MV_CIRCLE && !plainAnim && !orange) {
        if (e->sprite->onFrameChange != enemyCircleFrameCb) SPR_setFrameChangeCallback(e->sprite, enemyCircleFrameCb);
        enemySetAnim(e, ENEMY_ANIM_CIRCLE, TRUE);   // (02/12) el morado rodea a la tortuga en guardia (antes: la carrera)
    } else if (e->paMove == PA_MV_CHARGE || e->paMove == PA_MV_CIRCLE ||
               e->paMove == PA_MV_RUN) {
        enemySetAnim(e, plainAnim ? enemyAnimWalk(e) : orange ? ORANGE_ANIM_RUN : ENEMY_ANIM_RUN, TRUE);   // (08/11) corre (dash del arcade)
    } else if (e->paVy < 0 && absS16(e->paVy) > absS16(e->paVx)) {
        enemySetAnim(e, enemyAnimWalkUp(e), TRUE);
    } else if (!plainAnim && !orange && enemyPurpleHasRow(e, ENEMY_ANIM_GUARD_WALK) &&
               (e->paMove == PA_MV_KEEP || e->paMove == PA_MV_SHUFFLE)) {
        // (02/12) camina con la guardia alta SOLO cuando guarda distancia (KEEP) o da pasitos (SHUFFLE); (reporte: salia
        // demasiado, antes tambien en SIDE / BACKOFF / ACROSS y al acercarse esperando turno). El resto, la caminata normal.
        enemySetAnim(e, ENEMY_ANIM_GUARD_WALK, TRUE);
    } else {
        enemySetAnim(e, enemyAnimWalk(e), TRUE);
    }
    return ENEMY_STATE_CHASE;
}

// ---------------------------------------------------------------------------
// (13/11) PATADA VOLADORA / GIRO ALTO contra los foot soldiers (feedback de un jugador, ver ENEMY_KICK_HITS).
//   - Giro de lo alto del salto (el "ataque con arma volador"): mata de una, igual que el especial.
//   - Patada voladora (suave o fuerte): 1/3 de la vida, y lo TIRA (enemyKnockdown); la 3ra lo mata.
//   - Lo demas (combo, etc.): 1 golpe como siempre; el especial mata.
// ---------------------------------------------------------------------------
// Fila del soldier tirado sin explosion, o -1 si no tiene (el morado/naranja usan el cuadro 1 de su muerte).
static s16 enemyKnockAnim(const Enemy* e) {
    s16 a = -1;
    switch (e->type) {
        case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  a = WHITE_ANIM_KNOCK;  break;
        case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  a = KNIFE_ANIM_KNOCK;  break;
        case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: a = YELLOW_ANIM_KNOCK; break;
        default: return -1;
    }
    return (e->sprite && e->sprite->definition && a < (s16)e->sprite->definition->numAnimation) ? a : -1;
}

// (02/12) El morado se levanta con sus filas GETUP (la hoja nueva); si la hoja no las trae, como antes.
static bool enemyHasGetUp(const Enemy* e) { return enemyPurpleHasRow(e, ENEMY_ANIM_GETUP_FRONT); }
#define ENEMY_KNOCK_LIE_T_GETUP  22    // ticks tirado antes de levantarse (con la animacion: 5 x ENEMY_GETUP_TICKS mas)

static bool enemyCanKnock(const Enemy* e) {
    return e->type == ENEMY_TYPE_FOOT_SOLDIER        || e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE  || e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE  ||
           e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW;
}

static bool kickKillsOn = FALSE;
void enemySetKickKills(bool on) { kickKillsOn = on; }
bool enemyKickKills(void)       { return kickKillsOn; }

s16 enemyPlayerDamage(Enemy* e, const Player* p, bool* knock) {
    *knock = FALSE;
    e->hitRun = isPlayerRunStrike(p) ? 1 : 0;   // (14/12) la EMBESTIDA deja al soldier quieto mas tiempo (damageEnemy lo consume)
    // (15/11) El giro con patada de Raph (A) pegaba como una patada voladora (1/3 de la vida y derribo; la 3ra lo
    // mataba). (20/11) Feedback de un video: con el especial cobrando vida no rendia (3 golpes para un soldier, en el
    // arcade son 2). Ahora, como el resto de los especiales, mata de una (isPlayerKillAttack).
    if (isPlayerKillAttack(p) || isPlayerSpinAttack(p)) return ENEMY_HP;
    if (!isPlayerJumpKicking(p)) return 1;
    // (01/12) Reporte (2-1): en la diagonal el arcade tiene la patada voladora con fuerza de sobra: mata al foot
    // soldier de un golpe y lo manda contra la pared de la derecha; al final del tramo (los dos del boomerang) vuelve
    // a la normal. En el arcade es la variable diagonal_scroll (061107, escenario 2, segmento 4): con ella un golpe
    // que le agota la barra nunca lo tira (enemy_hit 048E4A), lo mata y lo manda volando.
    if (kickKillsOn) return ENEMY_HP;
    if (e->kickHits < 255) e->kickHits++;
    if (e->kickHits >= ENEMY_KICK_HITS) return (e->hp > 0) ? e->hp : ENEMY_HP;   // la 3ra: muere
    *knock = enemyCanKnock(e);
    return 1;
}

// Derribo no letal: vuela un poco hacia atras con la pose de la caida (la misma de la muerte), queda
// tirado y se para. state = HURT (sigue vivo: cuenta para el nivel y no se lo puede golpear).
void enemyKnockdown(Enemy* e, const Player* p) {
    if (!e->sprite || e->state != ENEMY_STATE_HURT || !enemyCanKnock(e)) return;
    s16 cx  = getEnemyCenterX(e);
    s16 pcx = (s16)(p->x + PLAYER_SPRITE_W / 2);
    s8  dir = (cx > pcx) ? 1 : (cx < pcx) ? -1 : ((getPlayerDir(p) >= 0) ? 1 : -1);
    e->thrown   = 8;
    e->knockPh  = 0;
    e->flyT     = 0;
    e->deathDir = dir;
    e->deathSpeed = 0;
    e->flyXq    = (s32)e->x << 8;
    e->flyVx    = ENEMY_KNOCK_VX_Q;
    e->jumpZq   = (s32)e->jumpZ << 8;
    e->jumpVel  = ENEMY_KNOCK_VZ_Q;
    // (02/12) El morado que miraba para el lado del golpe (de espaldas a la tortuga) cae BOCA ABAJO: conserva su
    // direccion (la cabeza va adelante) y se levanta con GETUP_FRONT; el que miraba a la tortuga cae de espaldas.
    e->knockFD  = (enemyHasGetUp(e) && e->dir == dir) ? 1 : 0;
    if (!e->knockFD) e->dir = (s8)-dir;          // mira a la tortuga: sale de espaldas
    e->flyWall  = FALSE;
    e->deathFaceDown = FALSE;
    e->invincible = 3;
    s16 ka = enemyKnockAnim(e);
    if (e->knockFD) enemyRestartAnim(e, ENEMY_ANIM_WALL_SLIDE, FALSE);      // boca abajo en el aire: cuadros 0-1
    else            enemyRestartAnim(e, (ka >= 0) ? (u8)ka : enemyAnimExplode(e), FALSE);   // (13/11) sin chispa si la hoja trae el cuadro limpio
    SPR_setAutoAnimation(e->sprite, FALSE);
    SPR_setFrame(e->sprite, 0);
}

static void knockStep(Enemy* e) {
    e->invincible = 3;                           // intocable mientras vuela y esta tirado
    if (e->knockPh == 0) {                       // volando
        if (e->flyVx > ENEMY_KILL_DRAG_Q) e->flyVx -= ENEMY_KILL_DRAG_Q; else e->flyVx = 0;
        e->flyXq += (s32)e->deathDir * e->flyVx;
        s16 nx = (s16)(e->flyXq >> 8);
        s16 cx = clampS16(nx, enemyMinX(e), enemyFlyMaxX(e));
        if (cx != nx) { e->flyXq = (s32)cx << 8; e->flyVx = 0; }   // pared real del nivel
        e->x = cx;
        e->jumpVel -= ENEMY_KILL_GRAV_Q;
        if (e->jumpVel < ENEMY_KILL_VZ_MIN_Q) e->jumpVel = ENEMY_KILL_VZ_MIN_Q;
        e->jumpZq += e->jumpVel;
        if (e->jumpZq <= 0) {                    // cayo: tirado
            e->jumpZq = 0;
            e->knockPh = 1;
            e->flyT = 0;
            if (e->knockFD) {                    // (02/12) boca abajo: el 1er cuadro de GETUP_FRONT es el de tirado
                e->anim = ENEMY_ANIM_GETUP_FRONT;
                SPR_setAnimAndFrame(e->sprite, ENEMY_ANIM_GETUP_FRONT, 0);
                SPR_setAnimationLoop(e->sprite, FALSE);
                SPR_setAutoAnimation(e->sprite, FALSE);
            } else
            SPR_setFrame(e->sprite, (enemyKnockAnim(e) >= 0) ? 0 : 1);   // tirado (la fila nueva tiene un solo cuadro)
        } else if (e->knockFD) {
            SPR_setFrame(e->sprite, (e->jumpVel > 0) ? 0 : 1);           // (02/12) boca abajo: sube / baja
        }
    } else {                                     // tirado, deslizandose
        if (e->flyVx > 0) {
            if (e->flyVx > ENEMY_LIE_DRAG_Q) e->flyVx -= ENEMY_LIE_DRAG_Q; else e->flyVx = 0;
            e->flyXq += (s32)e->deathDir * e->flyVx;
            e->x = clampS16((s16)(e->flyXq >> 8), enemyMinX(e), enemyFlyMaxX(e));
        }
        bool getUp = enemyHasGetUp(e);
        bool done = FALSE;
        if (e->knockPh == 1) {
            if (++e->flyT >= (getUp ? ENEMY_KNOCK_LIE_T_GETUP : ENEMY_KNOCK_LIE_T)) {
                if (getUp) {
                    // (02/12) se levanta con su animacion (de espaldas o boca abajo): 5 cuadros a mano
                    e->knockPh = 2;
                    e->flyT = 0;
                    u8 ga = e->knockFD ? ENEMY_ANIM_GETUP_FRONT : ENEMY_ANIM_GETUP_BACK;
                    e->anim = ga;
                    SPR_setAnimAndFrame(e->sprite, ga, 0);
                    SPR_setAnimationLoop(e->sprite, FALSE);
                    SPR_setAutoAnimation(e->sprite, FALSE);
                } else done = TRUE;
            }
        } else {                                  // knockPh 2: se levanta
            if (++e->flyT >= 5 * ENEMY_GETUP_TICKS) done = TRUE;
            else SPR_setFrame(e->sprite, (s16)(e->flyT / ENEMY_GETUP_TICKS));
        }
        if (done) {                               // se para y sigue
            e->knockFD   = 0;
            e->thrown    = 0;
            e->knockPh   = 0;
            e->jumpZ     = 0;
            e->jumpZq    = 0;
            e->jumpVel   = 0;
            e->deathDir  = 0;
            e->state     = ENEMY_STATE_CHASE;
            e->timer     = 0;
            e->manualAnim = 0;
            e->invincible = ENEMY_KNOCK_RISE_INV;
            e->attackCooldown = ENEMY_HURT_COOLDOWN;
            SPR_setAutoAnimation(e->sprite, TRUE);
            enemySetAnim(e, enemyAnimWalk(e), TRUE);
            SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e),
                            e->y - e->footOffset - stageCamY);
            SPR_setDepth(e->sprite, (s16)(-(e->y) - 1));
            return;
        }
    }
    e->jumpZ = (s16)(e->jumpZq >> 8);
    SPR_setVFlip(e->sprite, FALSE);
    SPR_setHFlip(e->sprite, (e->dir < 0));
    SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e),
                    e->y - e->footOffset - e->jumpZ - stageCamY);
    SPR_setDepth(e->sprite, (s16)(-(e->y) - 1));
}

void updateEnemyN(Enemy* e, Player** pls, u8 nPl) {
    if (nPl < 1) nPl = 1;
    if (nPl > ENEMY_MAX_TARGETS) nPl = ENEMY_MAX_TARGETS;
    if (e->state == ENEMY_STATE_INACTIVE) return;
    if (!e->sprite) return;
    // (08/11) Fuera del agarre el morado vuelve a verse (lo oculta el final de esta funcion; ver ahi).
    // Aca arriba para cubrir tambien los caminos que retornan antes (golpeado, muerte).
    // (18/11b) Salvo el que espera oculto en la camioneta (lidThrow 6 sin vanHold): esto lo volvia visible
    // en cada cuadro y se veian agachados dentro de la caja con las puertas todavia cerradas.
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER && e->state != ENEMY_STATE_GRAB &&
        !(e->state == ENEMY_STATE_SPAWNING && e->lidThrow == 6 && !e->vanHold))
        SPR_setVisibility(e->sprite, AUTO_FAST);

    if (e->invincible > 0) e->invincible--;
    if (e->attackCooldown > 0) e->attackCooldown--;
    if (e->shake > 0) e->shake--;

    // RED DE SEGURIDAD del arco del blanco. jumpZ solo lo mueven dos lugares:
    // la entrada saltando (SPAWNING) y el ataque de salto (ATTACK con
    // attackType JUMP). Cualquier otra cosa que saque al enemigo de esos dos
    // estados -- un golpe, la muerte, un cambio de estado desde la escena --
    // dejaria el offset congelado y el sprite flotando a esa altura para
    // siempre. Asi que fuera de esos dos casos el jumpZ se fuerza a 0: es
    // imposible que un enemigo quede "desfasado del piso" por esta via.
    if (e->jumpZ != 0 && !e->thrown &&
        !(e->state == ENEMY_STATE_SPAWNING) &&
        !(e->state == ENEMY_STATE_HURT && e->hurtAir) &&      // (07/12) golpeado en el aire: cae en HURT
        !(e->state == ENEMY_STATE_ATTACK && e->attackType == ENEMY_ATTACK_JUMP)) {
        whiteJumpStop(e);
    }

    u16 explodeTime = enemyExplodeTime(e);

    if (e->thrown == 8) { knockStep(e); return; }     // (13/11) derribado por la patada voladora

    if (e->state == ENEMY_STATE_DEAD) {
        if (e->thrown == 7) { scaleThrowStep(e); return; } // (13/11) la llave hacia la pantalla (antes que el >= 3)
        if (e->thrown >= 3) { deathFlyStep(e); return; }   // (08/11) muerte del arcade
        if (e->thrown) { thrownStep(e); return; }   // (09/10) la llave
        // (27/09) Empuje de la muerte (ver ENEMY_DEATH_PUSH): se desliza
        // frenando, dentro de los limites del nivel.
        if (e->deathDir && e->deathSpeed) {
            e->x = clampS16((s16)(e->x + e->deathDir * e->deathSpeed),
                            enemyMinX(e), enemyMaxX(e));
            if (++e->deathTick >= ENEMY_DEATH_PUSH_STEP) {
                e->deathTick = 0;
                e->deathSpeed--;
            }
        }
        if (e->timer > 0) {
            e->timer--;
            if (e->timer == 0) {
                releaseTarget(e->target);
                SPR_releaseSprite(e->sprite);
                e->sprite = NULL;
                e->state = ENEMY_STATE_INACTIVE;
                return;
            }
        }
        // (08/11) Martillo y lanza: cuadro de la muerte segun los ticks transcurridos.
        if (enemyDeathManual(e) && e->timer > 0) {
            u16 el = (u16)((e->deathFaceDown ? FW_FACEDOWN_TIME : enemyExplodeTime(e)) - e->timer);
            u16 f  = (u16)(el / FW_DEATH_TICKS);
            if (e->deathFaceDown) f += 2;                  // (09/11) boca abajo: cuadros 2..8 de su fila
            u16 nf = e->deathFaceDown ? FW_DEATH_FRAMES : enemyDeathFrames(e);
            if (f >= nf) f = nf - 1;
            SPR_setAutoAnimation(e->sprite, FALSE);
            SPR_setFrame(e->sprite, (s16)f);
        }
        // (06/10) Los de arma no tienen explosion en la hoja: quedan tirados y
        // parpadean hasta desaparecer.
        // (22/10) El del fusil no: termina con la explosion del naranja.
        // (29/10) Tampoco el de la lanza ni (31/10) el del martillo: terminan
        // con la explosion del purple.
        if (enemyHasWeapon(e->type) && e->type != ENEMY_TYPE_FOOT_SOLDIER_GUN &&
            e->type != ENEMY_TYPE_FOOT_SOLDIER_FAN &&
            e->type != ENEMY_TYPE_FOOT_SOLDIER_SPEAR &&
            e->type != ENEMY_TYPE_FOOT_SOLDIER_HAMMER)
            SPR_setVisibility(e->sprite, (e->timer < FW_BLINK_TIME && (e->timer & 2))
                                         ? HIDDEN : VISIBLE);
        SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e), e->y - e->footOffset - e->jumpZ - stageCamY);
        return;
    }

    if (e->state == ENEMY_STATE_SPAWNING) {
        // Kick entry: desplazarse durante el SPAWNING
        if (e->anim == ENEMY_ANIM_KICK || e->anim == ORANGE_ANIM_KICK) {
            u16 kickLunge = (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE)
                            ? ORANGE_KICK_LUNGE : ENEMY_KICK_LUNGE;
            u16 kickTime  = enemyAttackTime(e);
            if (e->timer > (kickTime - kickLunge)) {
                e->x += e->dir * ENEMY_KICK_SPEED;
                e->x = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
            }
        }
        // (30/09) Patada de entrada SALTANDO DE UNA VENTANA (2-1): la escena
        // la arranca con jumpZ/jumpZq en alto y aca cae con gravedad (Q8)
        // mientras dura la patada. Las patadas de entrada comunes tienen
        // jumpZq = 0 y no pasan por aca.
        if (e->winFront) winFrontStep(e);
        if (e->pipeHang) pipeHangStep(e);
        if (e->type == ENEMY_TYPE_FOOT_SOLDIER && (e->anim == ENEMY_ANIM_KICK || e->jumpPose == 1) &&
            e->jumpZq > 0) {
            e->jumpVel += ENEMY_WINDOW_FALL_GRAV_Q;
            e->jumpZq  -= e->jumpVel;
            if (e->jumpZq < 0) e->jumpZq = 0;
            e->jumpZ = (s16)(e->jumpZq >> 8);
        }
        if (e->jumpPose) waterJumpStep(e);          // (02/12) salida del agua con JUMP_UP
        // Entrada SALTANDO del blanco: el arco manda sobre el timer, igual que
        // en su ataque; al tocar el piso se corta el SPAWNING y pasa a CHASE.
        if (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE && e->jumpZ > 0) {
            s16 spdX = whiteJumpSpeedX(e);
            whiteJumpStep(e);
            e->x += e->dir * spdX;
            e->x  = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
            if (e->jumpZ <= 0) {
                whiteJumpStop(e);
                e->timer   = 0;   // aterrizo: que el bloque de abajo lo pase a CHASE
            }
        }
        // Tirada de DINAMITA: el sprite hace toda la animacion solo; lo unico
        // que hay que hacer es soltar el cartucho en el frame justo.
        if (e->tntThrow && e->timer == ENEMY_TNT_RELEASE_TIMER) {
            tntLaunch(e->x, e->y, e->dir, e->tntLandX, e->tntLandY, e->palette);
            // (16/10) TNT_HAND_Z es la mano sobre los PIES DIBUJADOS: si el
            // tirador esta parado mas arriba de su lane (jumpZ = alto visual
            // del escalon, el vano o la vereda), el cartucho sale de ahi.
            if (tnt.state == TNT_FLYING && tnt.t == 0) {
                tnt.z0 = (s16)(tnt.z0 + e->jumpZ);
                tnt.z  = tnt.z0;
            }
            e->tntThrow = 0;      // una sola vez, nunca mas
        }
        // ...y despues BAJA DE LA ESCALERA: el jumpZ con el que lo spawnea la
        // escena (que es lo que lo dibuja sobre el escalon) se va a cero de a
        // 1px por frame mientras se recompone, asi no pega el salto al pasar a
        // CHASE.
        if (e->anim == ENEMY_ANIM_TNT && e->jumpZ > 0 &&
            e->timer < ENEMY_TNT_RELEASE_TIMER)
            e->jumpZ--;
        // Salida por la ALCANTARILLA: aca el sprite NO se anima solo (el f1 se
        // sostiene durante todo el salto), asi que el frame y la altura los
        // pone manholeStep(). La tapa sale en el frame justo.
        if (e->anim == ENEMY_ANIM_MANHOLE) {
            manholeStep(e);
            if (e->lidThrow && e->timer == ENEMY_MANHOLE_RELEASE_TIMER) {
                lidLaunch(e->x, e->y, e->dir, e->palette);
                e->lidThrow = 0;      // una sola vez, nunca mas
            }
        }
        if (e->lidThrow == 2) holeStep(e);   // (05/11) salida de un hueco (Dojo)
        if (e->lidThrow >= 3 && e->lidThrow <= 5) scaffStep(e);  // (13/11) caida del andamio del cartel (2-1)
        else if (e->lidThrow >= 6) vanStep(e);                   // (18/11) salto desde la camioneta (garage)
        // Voltereta de entrada: avanza en X durante TODO el SPAWNING (más rápido
        // que el walk; el sprite hace la voltereta sola con la anim 15).
        if (e->somersault == 2) {                 // (29/09) entrada caminando
            e->x += e->dir * ENEMY_WALKIN_SPEED;
            e->x = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
        } else if (e->somersault == 3) {          // (31/10) baja de la caja de la camioneta
            if (e->jumpZ > 0) e->jumpZ--;
        } else if (e->somersault == 4) {          // (18/11b) baja por Y hasta su lane
            e->y += ENEMY_WALKIN_SPEED;
            if (e->y >= e->downY) { e->y = e->downY; e->timer = 0; }   // llego: el bloque de abajo lo pasa a CHASE
        } else if (e->somersault) {
            e->x += e->dir * ENEMY_SOMERSAULT_SPEED;
            e->x = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
        }
        if (e->timer > 0) e->timer--;
        else {
            e->state = ENEMY_STATE_CHASE;
            e->jumpZ = 0;
            e->jumpZq = 0; e->jumpVel = 0;      // (13/11) nada de altura que quede colgada al pasar a CHASE
            e->lidThrow = 0;
            e->winFront = 0;
            e->pipeHang = 0;
            e->jumpPose = 0;
            // La salida por alcantarilla corre con la animacion automatica
            // APAGADA (ver manholeStep): si no se vuelve a prender, el soldier
            // se queda congelado en el ultimo frame para el resto del nivel.
            SPR_setAutoAnimation(e->sprite, TRUE);
        }
        SPR_setHFlip(e->sprite, (e->dir < 0));
        SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e), e->y - e->footOffset - e->jumpZ - stageCamY);
        SPR_setDepth(e->sprite, -(e->y));
        return;
    }

    // --- Target asignado ---
    if (nPl > 1) {
        if (e->target >= nPl) e->target = 0;
        // (26/09) Si su objetivo se quedo sin vidas (tirado contando el
        // CONTINUE?, o ya fuera y sin sprite) se cambia YA al mas cercano de
        // los que siguen jugando, sin esperar el retarget ni la histeresis.
        bool tgtOut = isPlayerGameOver(pls[e->target]);
        if (tgtOut) e->retargetTimer = 0;
        if (e->retargetTimer > 0) {
            e->retargetTimer--;
        } else {
            e->retargetTimer = ENEMY_RETARGET_INTERVAL;
            // Se cambia al MAS CERCANO, con histeresis para no oscilar.
            s16 dCur = tgtOut ? 0x7FFF : distS16(e->x, getPlayerWorldX(pls[e->target]));
            u8  best = e->target; s16 dBest = dCur;
            for (u8 i = 0; i < nPl; i++) {
                if (i == e->target) continue;
                if (isPlayerGameOver(pls[i])) continue;
                s16 d = distS16(e->x, getPlayerWorldX(pls[i]));
                if (tgtOut) d = (s16)(d - ENEMY_RETARGET_HYSTERESIS);   // sin histeresis
                if (d < dBest) { dBest = d; best = i; }
            }
            if (best != e->target && dBest + ENEMY_RETARGET_HYSTERESIS < dCur) {
                releaseTarget(e->target);
                e->target = best;
                enemyTargetCount[best]++;
            }
        }
    } else {
        e->target = 0;
    }

    Player* targetP = pls[e->target];
    s16 targetX   = getPlayerWorldX(targetP);
    s16 targetY   = getPlayerY(targetP);
    s8  targetDir = getPlayerDir(targetP);

    s16 dx   = targetX - e->x;
    s16 dy   = targetY - e->y;
    s16 dist = absS16(dx);

    EnemyState newState = e->state;

    e->hopZ = 0;      // (26/10) lo setea el rodeo del morado, cuadro a cuadro
    switch (e->state) {

        case ENEMY_STATE_PATROL: {
            if (dist < ENEMY_AGGRO_RANGE) {
                newState = ENEMY_STATE_CHASE;
                break;
            }
            e->x += e->dir * ENEMY_SPEED;
            if (e->x <= e->patrolLeft)  { e->x = e->patrolLeft;  e->dir = 1; }
            if (e->x >= e->patrolRight) { e->x = e->patrolRight; e->dir = -1; }
            enemySetAnim(e, enemyAnimWalk(e), TRUE);
            break;
        }

        case ENEMY_STATE_CHASE: {
            if (dist > ENEMY_DEAGGRO_RANGE) {
                newState = ENEMY_STATE_PATROL;
                break;
            }

            // (08/11) El morado piensa como en el arcade (ver PURPLE_ARCADE_AI).
            // (08/11) Y el naranja de los shuriken (ORANGE_ARCADE_AI).
            if (enemyArcadeAI(e)) {
                newState = purpleArcadeChase(e, targetP, e->target);
                break;
            }

            // -----------------------------------------------------------------
            // SELECCIÓN DE ATAQUE — según el tipo de enemigo
            //   · Naranja: kiter. Patada si el jugador lo acorrala; si no,
            //     shuriken a distancia (no ocupa cupo de atacante melee).
            //   · Morado: flanqueo. Sólo pega si ya está EN LA ESPALDA del
            //     jugador... salvo que se le haya agotado el tiempo de flanqueo
            //     (MORADO_FLANK_TIMEOUT), en cuyo caso encara de frente.
            // -----------------------------------------------------------------
            bool wantAttack = FALSE;

            // --- Morado: intentar AGARRE por la espalda ---
            // Si ya está detrás del jugador y pegado (y el jugador no está
            // agarrado por nadie), en vez de pegar puede sujetarlo por la
            // espalda: el jugador queda inmovilizado mostrando ANIM_HELD y
            // tiene que zafarse masheando (o que le peguen al soldier). El
            // soldier queda invisible (la anim GRAB es toda transparente: así
            // no tapa el agarre del jugador). Con probabilidad ~1/4 por frame;
            // el resto de las veces pega el uppercut normal.
            if (e->type == ENEMY_TYPE_FOOT_SOLDIER) {
                Player* gp = targetP;
                bool flanking = (e->flankTimer < MORADO_FLANK_TIMEOUT);
                bool onBack   = (((s32)(getEnemyCenterX(e) - (targetX + PLAYER_SPRITE_W / 2))) * targetDir) < 0;
                if (flanking && onBack && !playerIsGrabbed(gp) && playerCanBeHit(gp) &&   // (01/12) ver arriba
                    absS16((s16)(targetX + PLAYER_SPRITE_W / 2 - getEnemyCenterX(e))) < ENEMY_GRAB_RANGE &&
                    absS16(dy) <= ENEMY_ATTACK_TOL_Y &&
                    e->attackCooldown == 0 && enemiesAttacking < diffMaxAttackers &&
                    (random() & 3) == 0) {
                    newState = ENEMY_STATE_GRAB;
                    playerFootGrab(gp);
                    e->grabTarget = e->target;
                    e->grabbed    = gp;
                    e->grabTimer  = ENEMY_GRAB_MAX_TIME;
                    e->attackCooldown = (u8)diffCooldown(ENEMY_ATTACK_COOLDOWN);
                    e->flankTimer = 0;
                    if (dx != 0) e->dir = (dx > 0) ? 1 : -1;
                    enemyHeldStart(e, gp);
                    break;   // salta el resto del CHASE este frame
                }
            }

            if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) {
                // "onScreen": si no está visible, no puede lanzar shurikens —
                // si pudiera, quedaría plantado fuera de cámara disparando
                // dentro de ORANGE_SHURIKEN_RANGE_MAX del jugador pero
                // inalcanzable para él (no pasa del borde de cámara) e
                // inmatable. "dist" se mide contra el jugador, no contra la
                // cámara, así que por sí sola no detecta este caso.
                s16  screenX  = e->x - e->cameraOffsetX;
                bool onScreen = (screenX > -(s16)e->w) && (screenX < ENEMY_SCREEN_W);
                if (e->attackCooldown == 0 && absS16(dy) <= ENEMY_ATTACK_TOL_Y) {
                    if (dist <= ORANGE_KICK_RANGE && enemiesAttacking < diffMaxAttackers) {
                        // Jugador CERCANO → melee. A corta distancia alterna
                        // patada y directo (usa la anim 4, que hoy no se ve);
                        // más lejos (aún dentro del alcance del kick) va la
                        // patada con salto, que se desplaza 48px y alcanza.
                        if (dist <= ENEMY_FRONT_REACH)
                            e->attackType = (random() & 1) ? ENEMY_ATTACK_KICK
                                                           : ENEMY_ATTACK_FRONT;
                        else
                            e->attackType = ENEMY_ATTACK_KICK;
                        wantAttack = TRUE;
                    } else if (onScreen && dist >= ORANGE_SHURIKEN_RANGE_MIN &&
                               dist <= ORANGE_SHURIKEN_RANGE_MAX) {
                        e->attackType = ENEMY_ATTACK_SHURIKEN;   // a distancia
                        wantAttack = TRUE;
                    }
                }
            } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) {
                // --- Amarillo: el del BOOMERANG (29/09) ---
                // No tiene golpes cuerpo a cuerpo: tira desde la distancia
                // (alineado en profundidad, porque el boomerang vuela en X) y
                // mientras esta en el aire se queda en guardia esperandolo.
                // Igual que con el shuriken, fuera de camara no tira.
                s16  screenX  = e->x - e->cameraOffsetX;
                bool onScreen = (screenX > -(s16)e->w / 2) &&
                                (screenX < ENEMY_SCREEN_W - e->w / 2);
                if (e->boomSlot < 0 && e->attackCooldown == 0 && onScreen &&
                    absS16(dy) <= YELLOW_ALIGN_Y &&
                    dist >= YELLOW_RANGE_MIN - 16 && dist <= YELLOW_RANGE_MAX &&
                    boomCanSpawn()) {
                    e->attackType = ENEMY_ATTACK_BOOMERANG;
                    wantAttack = TRUE;
                }
            } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) {
                // --- Blanco: espadachin, pelea DE FRENTE ---
                // No flanquea ni agarra como el morado: su ventaja es el
                // alcance, asi que encara y busca la distancia de la estocada.
                //   pegado            -> cortes medios encadenados (anims 4+5)
                //   media distancia   -> ESTOCADA LARGA (anim 3), 50px
                //   lejos             -> salta encima y baja con la espada
                // El salto NO cuenta contra ENEMY_MAX_ATTACKERS mientras esta
                // en el aire seria injusto, pero si ocupa cupo: es un ataque
                // melee que termina pegado al jugador.
                if (e->attackCooldown == 0 && enemiesAttacking < diffMaxAttackers) {
                    // (15/10) Patada voladora, como el morado: a media
                    // distancia y con la lane casi exacta. Le gana a la
                    // espada 1 de cada 4 veces que podria atacar ahi.
                    s16 kd = absS16((s16)(targetX + PLAYER_SPRITE_W / 2 - getEnemyCenterX(e)));
                    if (kd >= MORADO_KICK_MIN && kd <= MORADO_KICK_MAX &&
                        absS16(dy) <= MORADO_KICK_TOL_Y && (random() & 3) == 0) {
                        e->attackType = ENEMY_ATTACK_FLYKICK;
                        wantAttack = TRUE;
                    } else if (dist < WHITE_ATTACK_RANGE && absS16(dy) <= ENEMY_ATTACK_TOL_Y) {
                        e->attackType = (dist < WHITE_LONG_RANGE_MIN)
                                        ? ENEMY_ATTACK_PUNCH   // cortes medios
                                        : ENEMY_ATTACK_FRONT;  // estocada larga
                        wantAttack = TRUE;
                    } else if (dist >= WHITE_JUMP_RANGE_MIN &&
                               dist <= WHITE_JUMP_RANGE_MAX &&
                               absS16(dy) <= ENEMY_ATTACK_TOL_Y &&
                               (random() & 3) == 0) {
                        e->attackType = ENEMY_ATTACK_JUMP;
                        wantAttack = TRUE;
                    }
                }
            } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) {
                // --- (10/10) Blanco del CUCHILLO (arcade, 1-1) ---
                // Pegado: punalada o patada. De lejos y alineado: tira el
                // cuchillo (no siempre: se queda en guardia un rato).
                s16  ecx      = getEnemyCenterX(e);
                s16  cdist    = absS16((s16)(targetX + PLAYER_SPRITE_W / 2 - ecx));
                s16  screenX  = ecx - e->cameraOffsetX;
                bool onScreen = (screenX > 16) && (screenX < ENEMY_SCREEN_W - 16);
                if (e->attackCooldown == 0) {
                    if (cdist <= KNIFE_CLOSE && absS16(dy) <= ENEMY_ATTACK_TOL_Y &&
                        enemiesAttacking < diffMaxAttackers) {
                        e->attackType = (random() & 1) ? ENEMY_ATTACK_FRONT
                                                       : ENEMY_ATTACK_KICK;
                        wantAttack = TRUE;
                    } else if (cdist >= MORADO_KICK_MIN && cdist <= MORADO_KICK_MAX &&
                               absS16(dy) <= MORADO_KICK_TOL_Y &&
                               enemiesAttacking < diffMaxAttackers &&
                               (random() & MORADO_KICK_CHANCE) == 0) {
                        // (15/10) Patada voladora, igual que el morado.
                        e->attackType = ENEMY_ATTACK_FLYKICK;
                        wantAttack = TRUE;
                    } else if (onScreen && absS16(dy) <= KNIFE_ALIGN_Y &&
                               cdist >= KNIFE_THROW_MIN && cdist <= KNIFE_THROW_MAX &&
                               (random() & 15) == 0) {
                        e->attackType = ENEMY_ATTACK_KNIFE_THROW;
                        wantAttack = TRUE;
                    }
                }
            } else if (enemyHasWeapon(e->type)) {
                // --- Con ARMA (06/10): encaran de frente, sin flanquear ---
                // Distancias de CENTRO a centro (las celdas son de otro ancho
                // que la de la tortuga).
                s16  ecx      = getEnemyCenterX(e);
                s16  cdist    = absS16((s16)(targetX + PLAYER_SPRITE_W / 2 - ecx));
                s16  screenX  = ecx - e->cameraOffsetX;
                bool onScreen = (screenX > 16) && (screenX < ENEMY_SCREEN_W - 16);
                bool meleeOk  = (e->attackCooldown == 0 &&
                                 enemiesAttacking < diffMaxAttackers &&
                                 absS16(dy) <= ENEMY_ATTACK_TOL_Y);
                if (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN || e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN) {
                    if (meleeOk && cdist <= GUN_SHOOT_MIN) {
                        e->attackType = ENEMY_ATTACK_FRONT;          // culatazo
                        wantAttack = TRUE;
                    } else if (e->attackCooldown == 0 && onScreen &&
                               absS16(dy) <= GUN_ALIGN_Y && cdist <= GUN_SHOOT_RANGE) {
                        // Alineado y a tiro: 1/3 rafaga, 1/3 burla, 1/3 espera.
                        u8 r = (u8)(random() % 3);
                        if (r == 0)      { e->attackType = ENEMY_ATTACK_GUN;   wantAttack = TRUE; }
                        else if (r == 1) { e->attackType = ENEMY_ATTACK_TAUNT; wantAttack = TRUE; }
                        else e->attackCooldown = (u8)(30 + (random() & 31));
                    }
                } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) {
                    if (meleeOk && cdist <= HAMMER_RANGE) {
                        e->attackType = ENEMY_ATTACK_FRONT;          // martillazo
                        wantAttack = TRUE;
                    }
                } else {
                    // LANZA: si la puede tirar y esta cerca del centro de la
                    // pantalla, la tira; si no, estocada.
                    s16 fromMid = absS16((s16)(screenX - ENEMY_SCREEN_W / 2));
                    if (e->spearThrow && e->attackCooldown == 0 &&
                        fromMid <= SPEAR_THROW_SCREEN && absS16(dy) <= SPEAR_ALIGN_Y &&
                        cdist >= SPEAR_THROW_MIN) {
                        e->attackType = ENEMY_ATTACK_SPEAR_THROW;
                        wantAttack = TRUE;
                    } else if (meleeOk && cdist <= SPEAR_RANGE) {
                        e->attackType = ENEMY_ATTACK_FRONT;          // estocada
                        wantAttack = TRUE;
                    }
                }
            } else {
                // Morado (y cualquier otro melee): ataca si está en rango y —
                // mientras dure el flanqueo— sólo desde la espalda del jugador.
                // (10/10) Como en el arcade: PEGADO (centro a centro) suelta
                // la cadena de uppercuts (o un directo suelto); a MEDIA
                // distancia y alineado, de frente, la patada voladora.
                bool flanking = (e->flankTimer < MORADO_FLANK_TIMEOUT);
                bool onBack   = (((s32)(getEnemyCenterX(e) - (targetX + PLAYER_SPRITE_W / 2))) * targetDir) < 0;
                s16  cdist    = absS16((s16)(targetX + PLAYER_SPRITE_W / 2 - getEnemyCenterX(e)));
                bool canAtk   = (e->attackCooldown == 0 &&
                                 enemiesAttacking < diffMaxAttackers);
                if (canAtk && cdist <= MORADO_CLOSE_RANGE &&
                    absS16(dy) <= ENEMY_ATTACK_TOL_Y && (!flanking || onBack)) {
                    e->attackType = ((random() & 3) == 0) ? ENEMY_ATTACK_FRONT
                                                          : ENEMY_ATTACK_PUNCH;
                    wantAttack = TRUE;
                } else if (canAtk && cdist >= MORADO_KICK_MIN && cdist <= MORADO_KICK_MAX &&
                           absS16(dy) <= MORADO_KICK_TOL_Y &&
                           (random() & MORADO_KICK_CHANCE) == 0) {
                    e->attackType = ENEMY_ATTACK_KICK;
                    wantAttack = TRUE;
                }
            }

            if (wantAttack) {
                newState = ENEMY_STATE_ATTACK;
                // El shuriken es a distancia: no cuenta como atacante melee.
                if (!attackIsRanged(e->attackType)) enemiesAttacking++;
                if (dx != 0) e->dir = (dx > 0) ? 1 : -1;
                e->attackHit  = 0;
                if (e->type != ENEMY_TYPE_FOOT_SOLDIER_YELLOW)
                    e->flankTimer = 0;   // reinicia la frustración de flanqueo
                                         // (el amarillo guarda ahi su distancia)
                // El morado ataca con COMBOS (cadenas de 2-3 golpes como el
                // arcade ATTACK S0/S1/S2): comboLen > 0 activa la tabla de
                // pasos; el naranja deja comboLen en 0 (ataque simple).
                e->comboLen   = (e->type == ENEMY_TYPE_FOOT_SOLDIER ||
                                 e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE ||
                                 e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE ||
                                 (enemyHasWeapon(e->type) && !attackIsRanged(e->attackType)))
                                ? comboLengthFor(e->type, e->attackType) : 0;
                e->comboStep  = 0;
                e->atkAcc     = 0;
                e->timer      = enemyAttackTime(e);
                break;
            }

            // -----------------------------------------------------------------
            // MOVIMIENTO HORIZONTAL — según el tipo
            // -----------------------------------------------------------------
            s16 moveX = 0;
            s16 aimDy = dy;   // (22/10) Y a perseguir (la del rodeo si rodea)
            if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE) {
                // El naranja NO se aleja del jugador (ya no kitea): si el
                // jugador está FUERA del rango del shuriken, se acerca
                // caminando hasta entrar en rango; dentro del rango se queda
                // quieto lanzando shurikens, y si el jugador se acerca ataca
                // melee (selección de ataque de arriba). El clamp de
                // enemyMinX (borde de cámara) queda como red de seguridad.
                // Si además quedó fuera de cámara (p.ej. lo empujó un golpe,
                // o el jugador retrocedió) SIEMPRE se acerca, aunque "dist"
                // ya esté dentro del rango del shuriken — si no, se quedaría
                // fuera de pantalla inmatable (ver onScreen más arriba).
                s16  screenX  = e->x - e->cameraOffsetX;
                bool onScreen = (screenX > -(s16)e->w) && (screenX < ENEMY_SCREEN_W);
                if (!onScreen || dist > ORANGE_SHURIKEN_RANGE_MAX)
                    moveX = (dx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;   // acercarse
                // dentro del rango de lanzamiento y en pantalla → se queda en X
            } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW) {
                // Amarillo: con el boomerang en el aire se queda QUIETO (lo
                // tiene que atrapar). Si no, busca la distancia de tiro:
                // lejos se acerca, encima se aleja -- sin salirse de camara,
                // o tiraria desde donde la tortuga no lo puede alcanzar.
                if (e->boomSlot < 0) {
                    s16  screenX  = e->x - e->cameraOffsetX;
                    bool onScreen = (screenX > -(s16)e->w / 2) &&
                                    (screenX < ENEMY_SCREEN_W - e->w / 2);
                    if (!onScreen || dist > YELLOW_RANGE_MAX - e->flankTimer) {
                        moveX = (dx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                    } else if (dist < YELLOW_RANGE_MIN) {
                        moveX = (dx > 0) ? -ENEMY_SPEED : ENEMY_SPEED;
                        s16 nx = e->x + moveX;
                        if (nx < e->cameraOffsetX ||
                            nx > e->cameraOffsetX + ENEMY_SCREEN_W - e->w)
                            moveX = 0;                // contra el borde: aguanta
                    }
                }
            } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_WHITE) {
                // Blanco: va DERECHO al jugador y se planta a distancia de
                // estocada. Nada de rodearlo por la espalda -- con 50px de
                // alcance no lo necesita, y el arcade lo muestra encarando.
                // Durante el cooldown retrocede un poco para recomponer la
                // distancia en vez de quedar pegado y comerse los golpes.
                if (e->attackCooldown > 0 && dist < WHITE_LONG_RANGE_MIN) {
                    moveX = (dx > 0) ? -ENEMY_SPEED : ENEMY_SPEED;
                } else if (dist > WHITE_SLASH_LONG_REACH) {
                    moveX = (dx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                }
            } else if (e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE) {
                // (10/10) Blanco del CUCHILLO: se planta en guardia a
                // KNIFE_STANDOFF; despues de KNIFE_GUARD_T cuadros quieto se
                // mete a pegar. En el cooldown retrocede de espaldas (camina
                // hacia atras mirando a la tortuga), como en el arcade.
                s16  ecx      = getEnemyCenterX(e);
                s16  cdx      = (s16)(targetX + PLAYER_SPRITE_W / 2 - ecx);
                s16  cdist    = absS16(cdx);
                s16  screenX  = ecx - e->cameraOffsetX;
                bool onScreen = (screenX > 16) && (screenX < ENEMY_SCREEN_W - 16);
                bool goIn     = (e->flankTimer >= KNIFE_GUARD_T);
                s16  goal     = goIn ? (s16)(KNIFE_CLOSE - 8) : KNIFE_STANDOFF;
                s8   back     = (cdx > 0) ? -1 : 1;
                if (!onScreen) {
                    moveX = (cdx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                } else if ((e->attackCooldown > 0 && cdist < KNIFE_STANDOFF - 8) ||
                           (!goIn && cdist < KNIFE_STANDOFF - 16)) {
                    s16 nx = (s16)(screenX + back);
                    if (nx > 16 && nx < ENEMY_SCREEN_W - 16) moveX = back;
                } else if (cdist > goal + 4) {
                    moveX = (cdx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                }
                if (moveX == 0 && e->flankTimer < 255) e->flankTimer++;
            } else if (enemyHasWeapon(e->type)) {
                // Con ARMA (06/10): derecho hacia la tortuga hasta su distancia
                // de ataque; en el cooldown, si quedo encima, retrocede un poco
                // (sin salirse de camara). El de la lanza que todavia la tiene
                // se queda mas lejos, a distancia de tiro.
                s16  ecx      = getEnemyCenterX(e);
                s16  cdx      = (s16)(targetX + PLAYER_SPRITE_W / 2 - ecx);
                s16  cdist    = absS16(cdx);
                s16  screenX  = ecx - e->cameraOffsetX;
                bool onScreen = (screenX > 16) && (screenX < ENEMY_SCREEN_W - 16);
                s16  standoff = (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN || e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN) ? GUN_STANDOFF :
                                (e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER) ? HAMMER_STANDOFF :
                                e->spearThrow ? SPEAR_THROW_STANDOFF : SPEAR_STANDOFF;
                if (!onScreen) {
                    moveX = (cdx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                } else if (e->attackCooldown > 0 && cdist < standoff - 12) {
                    moveX = (cdx > 0) ? -ENEMY_SPEED : ENEMY_SPEED;
                    s16 nx = (s16)(screenX + moveX);
                    if (nx < 16 || nx > ENEMY_SCREEN_W - 16) moveX = 0;
                } else if (cdist > standoff) {
                    moveX = (cdx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                }
            } else {
                // Morado: apunta a un punto DETRÁS del jugador (espalda = lado
                // opuesto a su mirada). Si ya agotó el flanqueo, va directo.
                // Durante el cooldown retrocede para no quedar pegado.
                // (10/10) Todo de CENTRO a centro: con los bordes izquierdos
                // (frames de 104 y 64) la espalda quedaba a 40 px de un lado y
                // a 0 del otro.
                bool flanking = (e->flankTimer < MORADO_FLANK_TIMEOUT);
                s16  pcx      = (s16)(targetX + PLAYER_SPRITE_W / 2);
                s16  ecx      = getEnemyCenterX(e);
                s16  cdx      = (s16)(pcx - ecx);
                s16  cdist    = absS16(cdx);
                s8   side     = flanking ? targetDir : ((cdx > 0) ? 1 : -1);
                s16  goalX    = (s16)(pcx - side * MORADO_BACK_STANDOFF - e->w / 2);
                s16  gdx      = goalX - e->x;
                // (22/10) RODEAR: del lado de adelante (eSide == side: la
                // espalda queda del otro lado) y cerca -> no la cruza por su
                // lane, la rodea por debajo (o por arriba si abajo no hay piso).
                s8   eSide    = (ecx < pcx) ? -1 : 1;
                if (e->circling) {
                    if (!flanking || cdist > MORADO_CIRCLE_RANGE + 16 ||
                        (eSide != side && cdist >= MORADO_CIRCLE_CLEAR))
                        e->circling = 0;                       // ya del otro lado
                } else if (flanking && eSide == side && cdist < MORADO_CIRCLE_RANGE &&
                           e->attackCooldown == 0) {
                    e->circleDY = (u8)(MORADO_CIRCLE_DY + (random() & MORADO_CIRCLE_JITTER));
                    e->circling = (targetY + e->circleDY <= e->laneBottom) ? 1 : 2;
                }
                if (e->circling) {
                    s16 cy = (e->circling == 1) ? (s16)(targetY + e->circleDY)
                                                : (s16)(targetY - e->circleDY);
                    if (cy < e->laneTop) cy = e->laneTop;
                    if (cy > e->laneBottom) cy = e->laneBottom;
                    aimDy = (s16)(cy - e->y);
                    // primero se aparta en Y; recien ahi cruza
                    if (absS16(aimDy) <= MORADO_CIRCLE_READY && absS16(gdx) > MORADO_GOAL_TOL)
                        moveX = (gdx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                } else if (e->attackCooldown > 0 && cdist < ENEMY_HOLD_RANGE) {
                    if (cdist < ENEMY_HOLD_RANGE - 8)
                        moveX = (dx > 0) ? -ENEMY_SPEED : ENEMY_SPEED;
                } else if (absS16(gdx) > MORADO_GOAL_TOL) {
                    moveX = (gdx > 0) ? ENEMY_SPEED : -ENEMY_SPEED;
                }
                // cuenta frames sin poder atacar (no mientras rodea: tarda mas)
                if (flanking && !e->circling) e->flankTimer++;
            }
            if (moveX != 0) {
                e->x += moveX;
                e->x = clampS16(e->x, enemyMinX(e), enemyChaseMaxX(e));   // (14/11)
            }
            if (e->x > enemyChaseMaxX(e)) e->x = enemyChaseMaxX(e);       // (14/11)

            // --- Morado: GIRO al invertir el sentido de la maniobra ---
            // La anim 11 (giro, 2 frames) se reproduce cuando el soldier
            // revierte su dirección horizontal mientras flanquea (p.ej. el
            // jugador se da vuelta y la espalda cambia de lado). El HFlip se
            // aplica con 'dir', así que el giro se dibuja para cada lado.
            if (e->type == ENEMY_TYPE_FOOT_SOLDIER) {
                s8 wantDir = 0;
                if (moveX > 0)       wantDir = 1;
                else if (moveX < 0)  wantDir = -1;
                if (wantDir != 0 && e->lastMoveDir != 0 && wantDir != e->lastMoveDir) {
                    e->dir = wantDir;
                    newState = ENEMY_STATE_TURN;
                    e->timer = ENEMY_GIRO_TIME;
                    enemyRestartAnim(e, ENEMY_ANIM_GIRO, FALSE);
                    e->lastMoveDir = 0;
                    break;   // salta el resto del CHASE este frame
                }
                e->lastMoveDir = wantDir;
            }

            // Siempre MIRANDO al jugador (para que el ataque salga hacia él)
            // (29/09) El amarillo con el boomerang en el aire mira al
            // BOOMERANG: lo va a atrapar con la mano de adelante.
            bool waitBoom = (e->type == ENEMY_TYPE_FOOT_SOLDIER_YELLOW &&
                             e->boomSlot >= 0);
            if (waitBoom) {
                s16 bx = (s16)(boomerangs[(u8)e->boomSlot].xq >> 8);
                s16 cx = getEnemyCenterX(e);
                if (bx > cx + 2) e->dir = 1;
                else if (bx < cx - 2) e->dir = -1;
            } else if (dx != 0) e->dir = (dx > 0) ? 1 : -1;

            // --- Movimiento vertical ---
            s16 moveY = 0;
            if (waitBoom)                    moveY = 0;
            else if (aimDy > ENEMY_Y_ALIGN)  moveY =  ENEMY_SPEED;
            else if (aimDy < -ENEMY_Y_ALIGN) moveY = -ENEMY_SPEED;
            if (moveY != 0) {
                e->y = clampS16(e->y + moveY, e->laneTop, e->laneBottom);
            }

            // --- Animación ---
            if (e->circling == 1 && e->y >= targetY + MORADO_CIRCLE_READY) {
                // (22/10) Rodeando por DEBAJO: pasa por delante de la tortuga y
                // se lo ve de espaldas (fila 12). El frame sale de donde esta:
                // a su derecha mira a la izquierda (0), debajo de espaldas (1),
                // a su izquierda mira a la derecha (2). Sin espejar: los frames
                // ya traen el lado.
                s16 rx = (s16)(getEnemyCenterX(e) - (targetX + PLAYER_SPRITE_W / 2));
                u8  fr = (rx > MORADO_CIRCLE_FACE) ? 0 : (rx < -MORADO_CIRCLE_FACE) ? 2 : 1;
                if (e->anim != ENEMY_ANIM_GUARD) {
                    enemyAutoBack(e);
                    e->anim = ENEMY_ANIM_GUARD;
                    SPR_setAnim(e->sprite, ENEMY_ANIM_GUARD);
                }
                if (!e->manualAnim) {
                    e->manualAnim = 1;
                    SPR_setAutoAnimation(e->sprite, FALSE);
                }
                SPR_setFrame(e->sprite, fr);
                e->dir = 1;
                // (26/10) Saltitos: cada cuadro de desplazamiento el sprite sube y
                // baja (parabola de MORADO_HOP_PERIOD cuadros); cada frame es
                // una sola imagen y sin esto parece que se desliza. Parado, no.
                if (moveX != 0 || moveY != 0) {
                    if (++e->hopT >= MORADO_HOP_PERIOD) e->hopT = 0;
                    s16 h = (s16)(e->hopT * (MORADO_HOP_PERIOD - e->hopT));      // 0..36
                    e->hopZ = (u8)((h * MORADO_HOP_HEIGHT * 4 / (MORADO_HOP_PERIOD * MORADO_HOP_PERIOD)));
                } else {
                    e->hopT = 0;
                }
            } else if (moveX == 0 && moveY == 0) {
                if (e->type == ENEMY_TYPE_FOOT_SOLDIER) {
                    // Morado: posturas de espera. Si otro soldier está atacando,
                    // se pone en GUARDIA (anim 12); si no, alterna entre el IDLE
                    // clásico (fila 0) y la nueva postura de espera (anim 13,
                    // "otra postura de espera") cada ENEMY_STANCE_SWITCH frames.
                    // (22/10) La fila 12 es la del RODEO (de espaldas); la
                    // espera mientras otro ataca pasa a la postura 13.
                    if (enemiesAttacking > 0) {
                        enemySetAnim(e, ENEMY_ANIM_STANCE, TRUE);
                    } else {
                        if (++e->stancePhase >= ENEMY_STANCE_SWITCH) {
                            e->stancePhase = 0;
                            e->stanceToggle ^= 1;
                        }
                        enemySetAnim(e, e->stanceToggle ? ENEMY_ANIM_STANCE
                                                        : ENEMY_ANIM_IDLE, TRUE);
                    }
                } else if (waitBoom) {
                    enemySetAnim(e, YELLOW_ANIM_GUARD, TRUE);
                } else {
                    enemySetAnim(e, enemyAnimIdle(e), TRUE);
                }
            } else if (moveY < 0 && (moveX == 0 || absS16(dy) >= dist)) {
                enemySetAnim(e, enemyAnimWalkUp(e), TRUE);
            } else {
                enemySetAnim(e, enemyAnimWalk(e), TRUE);
            }
            break;
        }

        case ENEMY_STATE_ATTACK: {
            if (e->comboLen > 0) {
                // --- Combo del morado: secuencia de golpes ---
                // Cada paso corre su animación con su propio timer y ventana de
                // hitbox; al expirar se avanza al siguiente (attackHit = 0 para
                // que cada golpe conecte una vez) hasta terminar el combo.
                const ComboStep* steps = comboStepsFor(e->type, e->attackType);
                const ComboStep* step  = &steps[e->comboStep];
                if (e->timer > 0) {
                    e->timer--;
                    // (22/10) El martillo pega contra el piso: el SPRITE del
                    // soldier vibra (el mismo temblor del golpe recibido,
                    // enemyShakeX; solo visual).
                    if (step->anim == HAMMER_ANIM_SWING &&
                        e->type == ENEMY_TYPE_FOOT_SOLDIER_HAMMER &&
                        e->timer == (HAMMER_ARCADE_AI ? HAMMER_ARC_SHAKE_TIMER : HAMMER_HIT_END))
                        e->shake = HAMMER_ARCADE_AI ? HAMMER_ARC_SHAKE : HAMMER_SHAKE_FRAMES;
                    // Patada con salto: desplazamiento en X durante el lunge
                    if (step->lunge > 0 && e->timer > (step->time - step->lunge)) {
                        e->x += e->dir * ENEMY_KICK_SPEED;
                        e->x = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
                    }
                    // (10/10) Frames a mano (arcade): frame y avance de cada tramo.
                    if (step->fseq) {
                        u16 el = (u16)(step->time - 1 - e->timer);
                        const AtkFrame* f = step->fseq;
                        for (u8 k = 1; k < step->nseq && el >= f->dur; k++) {
                            el = (u16)(el - f->dur);
                            f++;
                        }
                        if (!e->manualAnim) {
                            e->manualAnim = 1;
                            SPR_setAutoAnimation(e->sprite, FALSE);
                        }
                        SPR_setFrame(e->sprite, f->frame);
                        if (f->spdQ4) {
                            u16 a = (u16)(e->atkAcc + f->spdQ4);
                            e->atkAcc = (u8)(a & 15);
                            e->x = clampS16((s16)(e->x + e->dir * (s16)(a >> 4)),
                                            enemyMinX(e), enemyMaxX(e));
                        }
                    }
                    // (08/11) El shuriken del naranja sale a los 20 frames del tiro.
                    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE &&
                        e->attackType == ENEMY_ATTACK_SHURIKEN &&
                        e->timer == ORANGE_SHURIKEN_SPAWN_TIMER)
                        shurikenSpawn((s16)(getEnemyCenterX(e) + e->dir * (e->w / 2 - ORANGE_SHURIKEN_NEAR_OFFSET)),
                                      e->y, e->dir, e->palette);
                    // (10/10) El cuchillo sale con el 3er frame del tiro.
                    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_KNIFE &&
                        e->attackType == ENEMY_ATTACK_KNIFE_THROW &&
                        e->timer == KNIFE_THROW_RELEASE)
                        enemyKnifeSpawn((s16)(getEnemyCenterX(e) + e->dir * KNIFE_THROW_DX),
                                        e->y, e->dir, e->palette);
                    // (08/11) Rafaga de la pistola del arcade: 4 tiros, uno cada 8 ticks.
                    if (GUN_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN &&
                        e->attackType == ENEMY_ATTACK_GUN && e->timer == 31)
                        sfxMachinegun(12);   // (14/11) la ametralladora, una vez por rafaga de 4 tiros
                    if (GUN_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN &&
                        e->attackType == ENEMY_ATTACK_GUN &&
                        (e->timer == 31 || e->timer == 23 || e->timer == 15 || e->timer == 7))
                        enemyBulletSpawn((s16)(getEnemyCenterX(e) + e->dir * GUN_MUZZLE_DX),
                                         e->y, e->dir);
                    // (09/11) Las 3 ondas del abanico, una cada 16 frames.
                    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN && e->attackType == ENEMY_ATTACK_GUN &&
                        e->timer == FAN_WAVE_T1)
                        sfxBebopGun(12);     // (22/11) el disparo de Bebop, una vez por ataque (1ra onda)
                    if (e->type == ENEMY_TYPE_FOOT_SOLDIER_FAN && e->attackType == ENEMY_ATTACK_GUN &&
                        (e->timer == FAN_WAVE_T1 || e->timer == FAN_WAVE_T2 || e->timer == FAN_WAVE_T3))
                        enemyFanWaveSpawn((s16)(getEnemyCenterX(e) + e->dir * FAN_WAVE_DX), e->y, e->dir);
                    // (08/11) La lanza del arcade sale a los 20 ticks del tiro.
                    if (SPEAR_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR &&
                        e->attackType == ENEMY_ATTACK_SPEAR_THROW &&
                        e->timer == SPEAR_ARC_RELEASE && e->spearThrow) {
                        enemySpearSpawn((s16)(getEnemyCenterX(e) + e->dir * 24), e->y, e->dir);
                        e->spearThrow = 0;
                    }
                    // (10/10) El combo pegado sigue solo si la tortuga quedo
                    // cerca y alineada, y no siempre (en el arcade sale U, UU
                    // o UUD).
                    if (e->timer == 0 && e->type == ENEMY_TYPE_FOOT_SOLDIER &&
                        e->comboStep + 1 < e->comboLen) {
                        s16 cd = absS16((s16)(targetX + PLAYER_SPRITE_W / 2 - getEnemyCenterX(e)));
                        if (cd > MORADO_COMBO_GO_ON || absS16(dy) > ENEMY_ATTACK_TOL_Y ||
                            (random() & 3) == 0)
                            e->comboLen = (u8)(e->comboStep + 1);
                        else if (dx != 0)
                            e->dir = (dx > 0) ? 1 : -1;
                    }
                    if (e->timer == 0) {
                        if (e->comboStep + 1 < e->comboLen) {
                            e->comboStep++;
                            e->attackHit = 0;
                            const ComboStep* ns = &steps[e->comboStep];
                            e->timer = ns->time;
                            enemyRestartAnim(e, ns->anim, FALSE);
                        } else if (SPEAR_ARCADE_AI && e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR &&
                                   e->attackType == ENEMY_ATTACK_FRONT && e->spearHits == 0 &&
                                   e->spearThrow) {
                            // (08/11) Tercera estocada que pego (hits_left): tira la lanza.
                            if (enemiesAttacking > 0) enemiesAttacking--;   // el tiro no ocupa cupo
                            e->attackType = ENEMY_ATTACK_SPEAR_THROW;
                            e->comboStep  = 0;
                            e->attackHit  = 0;
                            e->timer      = SPEAR_ARC_THROW_TIME;
                            enemyRestartAnim(e, SPEAR_ANIM_THROW, FALSE);
                        } else {
                            // (08/11) Sin la lanza sigue como un morado comun.
                            if (e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR &&
                                e->attackType == ENEMY_ATTACK_SPEAR_THROW)
                                enemySpearToPurple(e);
                            leaveAttackState(e);
                            e->attackCooldown = (u8)(diffCooldown(ENEMY_ATTACK_COOLDOWN) + (random() & 31));
                            // (08/11) Morado del arcade: vuelve a pensar enseguida.
                            if (enemyArcadeAI(e))
                                e->attackCooldown = (u8)diffCooldown(PA_ATK_CD);
                            newState = ENEMY_STATE_CHASE;
                        }
                    }
                }
            } else if (e->attackType == ENEMY_ATTACK_JUMP) {
                // --- Salto con espadazo del BLANCO ---
                // El arco manda, no el timer: sube ~15 frames y
                // baja otros tantos, y el ataque termina cuando toca el piso.
                // (e->timer sigue corriendo solo como tope de seguridad.)
                if (e->timer > 0) e->timer--;

                s16 spdX = whiteJumpSpeedX(e);
                whiteJumpStep(e);

                // Avanza hacia el jugador mientras esta en el aire (mas
                // despacio en la bajada, ver whiteJumpSpeedX).
                e->x += e->dir * spdX;
                e->x  = clampS16(e->x, enemyMinX(e), enemyMaxX(e));

                // Al empezar a CAER saca la espada: ahi se enciende el hitbox
                // (ver enemyTryHitPlayerBox).
                if (e->jumpVel < 0 && e->anim != WHITE_ANIM_AIR_SLASH)
                    enemyRestartAnim(e, WHITE_ANIM_AIR_SLASH, FALSE);

                if (e->jumpZ <= 0 || e->timer == 0) {
                    whiteJumpStop(e);
                    leaveAttackState(e);
                    e->attackCooldown = (u8)(diffCooldown(ENEMY_ATTACK_COOLDOWN) + (random() & 31));
                    newState = ENEMY_STATE_CHASE;
                }
            } else if (e->timer > 0) {
                e->timer--;

                // Kick con salto: desplazamiento en X durante el lunge
                u16 kickLunge = (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE)
                                ? ORANGE_KICK_LUNGE : ENEMY_KICK_LUNGE;
                u16 kickTime  = enemyAttackTime(e);
                if (e->attackType == ENEMY_ATTACK_KICK &&
                    e->timer > (kickTime - kickLunge)) {
                    e->x += e->dir * ENEMY_KICK_SPEED;
                    e->x = clampS16(e->x, enemyMinX(e), enemyMaxX(e));
                }

                // Shuriken: spawnear proyectil en el frame 1 (timer == SPAWN_TIMER).
                // Nace 2 tiles más cerca del soldier que el borde del frame
                // (w/2 - ORANGE_SHURIKEN_NEAR_OFFSET) — antes aparecía pegado
                // a la punta del frame, lejos del cuerpo.
                if (e->attackType == ENEMY_ATTACK_SHURIKEN &&
                    e->timer == ORANGE_SHURIKEN_SPAWN_TIMER) {
                    s16 spawnX = getEnemyCenterX(e) + e->dir * (e->w / 2 - ORANGE_SHURIKEN_NEAR_OFFSET);
                    shurikenSpawn(spawnX, e->y, e->dir, e->palette);
                }

                // (06/10) Rafaga del fusil: dos balas con los fogonazos.
                if (e->type == ENEMY_TYPE_FOOT_SOLDIER_GUN && e->attackType == ENEMY_ATTACK_GUN &&
                    e->timer == GUN_SHOT1_TIMER)
                    sfxMachinegun(12);   // (14/11) la ametralladora, una vez por rafaga
                if (e->attackType == ENEMY_ATTACK_GUN &&
                    (e->timer == GUN_SHOT1_TIMER || e->timer == GUN_SHOT2_TIMER))
                    enemyBulletSpawn((s16)(getEnemyCenterX(e) + e->dir * GUN_MUZZLE_DX),
                                     e->y, e->dir);
                // (06/10) La lanza sale al empezar el 4to frame del tiro.
                if (e->attackType == ENEMY_ATTACK_SPEAR_THROW &&
                    e->timer == SPEAR_RELEASE_TIMER && e->spearThrow) {
                    enemySpearSpawn((s16)(getEnemyCenterX(e) + e->dir * 24), e->y, e->dir);
                    e->spearThrow = 0;
                }

                // Boomerang del amarillo: sale al empezar el frame 6.
                if (e->attackType == ENEMY_ATTACK_BOOMERANG &&
                    e->timer == YELLOW_RELEASE_TIMER && e->boomSlot < 0)
                    e->boomSlot = boomSpawn(e);
                // Atrapada: frames 3..0 del lanzamiento, a mano.
                if (e->attackType == ENEMY_ATTACK_CATCH)
                    SPR_setFrame(e->sprite, (s16)(e->timer / YELLOW_TICKS));
            } else {
                if (e->attackType == ENEMY_ATTACK_CATCH)
                    SPR_setAutoAnimation(e->sprite, TRUE);
                // (06/10) Sin la lanza sigue como un foot soldier morado comun.
                if (e->attackType == ENEMY_ATTACK_SPEAR_THROW)
                    enemySpearToPurple(e);
                leaveAttackState(e);
                e->attackCooldown = (u8)(diffCooldown(ENEMY_ATTACK_COOLDOWN) + (random() & 31));
                newState = ENEMY_STATE_CHASE;
            }
            break;
        }

        case ENEMY_STATE_HURT: {
            // Sin retroceso: el golpe NO desplaza al enemigo en X (queda clavado
            // en el lugar mientras muestra la anim de daño).
            if (e->manualAnim && enemyHurt4(e) && !e->hurtRun) {
                // (21/10) Una pose por golpe; la de pie al final.
                u8 f = (e->timer <= ENEMY_HURT_RECOVER_TICKS) ? 2 : e->hurtPose;
                if (e->sprite->frameInd != (s16)f) SPR_setFrame(e->sprite, f);
            }
            if (e->hurtRun) {   // (14/12) golpeado por la embestida: el 1er cuadro y despues el 2do (15/12: de cualquier tipo)
                u8 f = (u8)(e->hurtRun - 1 + ((e->timer > ENEMY_HURT_RUN_POSE2_AT) ? 0 : 1));
                if (e->sprite->frameInd != (s16)f) SPR_setFrame(e->sprite, f);
            }
            // (07/12) Golpeado EN EL AIRE (espadazo en salto): cae desde su altura con el golpe puesto; el
            // temporizador del HURT no corre hasta que toca el piso.
            if (e->hurtAir) {
                e->jumpVel += ENEMY_HURT_AIR_GRAV_Q;
                e->jumpZq  -= e->jumpVel;
                if (e->jumpZq <= 0) { e->jumpZq = 0; e->jumpVel = 0; e->hurtAir = 0; }
                e->jumpZ = (s16)(e->jumpZq >> 8);
            }
            if (e->hurtAir) {
                // sigue en el aire: sin descontar el timer
            } else if (e->timer > 0) {
                e->timer--;
            } else {
                newState = ENEMY_STATE_CHASE;
                if (e->manualAnim && (enemyHurt4(e) || e->hurtRun)) {      // vuelve la auto-animacion
                    e->hurtRun = 0;
                    enemySetAnim(e, enemyAnimWalk(e), TRUE);
                }
            }
            break;
        }

        case ENEMY_STATE_TURN: {
            // Giro (anim 11, 2 frames): el soldier queda quieto dando la vuelta
            // y al terminar retoma el flanqueo. 'dir' ya quedó en la nueva
            // dirección (la setea el detección de reversión en CHASE).
            if (e->timer > 0) {
                e->timer--;
            } else {
                newState = ENEMY_STATE_CHASE;
                enemySetAnim(e, enemyAnimWalk(e), TRUE);
            }
            break;
        }

        case ENEMY_STATE_GRAB: {
            // Agarre por la espalda: el soldier queda CLAVADO a la espalda del
            // jugador (que está inmovilizado en su propio STATE_GRABBED)
            // mostrando la anim [14] (grab). La tortuga muestra la anim [18]
            // (ANIM_HELD): frames 0-2 mientras está agarrada y el frame 3
            // cuando le pegan en pleno agarre (lo maneja damagePlayer). Suelta
            // cuando el jugador zafa (mash), le pegan al soldier (damageEnemy
            // lo libera) o expira el tope de seguridad (grabTimer).
            Player* gp = e->grabbed;
            if (!gp || !playerIsGrabbed(gp)) {
                e->grabbed = NULL;
                newState = ENEMY_STATE_CHASE;
                enemySetAnim(e, enemyAnimWalk(e), TRUE);
                break;
            }
            s8  gdir = getPlayerDir(gp);
            s16 gx   = getPlayerWorldX(gp);
            s16 gy   = getPlayerY(gp);
            // Espalda del jugador: centro del player − gdir * ENEMY_GRAB_BACK_OFFSET,
            // con el soldier centrado en ese punto (su centro = x + w/2).
            e->y  = gy;
            e->x = clampS16(gx + (PLAYER_SPRITE_W / 2) - (s16)gdir * ENEMY_GRAB_BACK_OFFSET
                            - (ENEMY_SPRITE_W_PURPLE / 2),
                            enemyMinX(e), enemyMaxX(e));
            e->dir = (s8)-gdir;
            if (e->grabTimer > 0) {
                e->grabTimer--;
                if (e->grabTimer == 0) {
                    // Tope de seguridad: el jugador no zafó ni lo rescataron.
                    playerReleaseGrab(gp);
                    e->grabbed = NULL;
                    newState = ENEMY_STATE_CHASE;
                    enemySetAnim(e, enemyAnimWalk(e), TRUE);
                    break;
                }
            }
            break;
        }

        default: break;
    }

    if (newState != e->state) {
        e->state = newState;
        if (newState == ENEMY_STATE_ATTACK) {
            if (e->comboLen > 0) {
                // Combo del morado: arranca en el paso 0 (su anim y timer).
                const ComboStep* s = comboStepsFor(e->type, e->attackType);
                e->comboStep = 0;
                e->timer     = s->time;
                enemyRestartAnim(e, s->anim, FALSE);
            } else if (e->attackType == ENEMY_ATTACK_JUMP) {
                // Salto del blanco: arranca el arco vertical. Mismo esquema
                // que el salto de la tortuga (jumpZ es un offset VISUAL; la
                // lane 'y' no cambia en el aire), asi que la profundidad y el
                // orden de dibujo siguen siendo los del piso.
                whiteJumpStart(e);
                enemyRestartAnim(e, WHITE_ANIM_JUMP, FALSE);
            } else {
                u8 atkAnim;
                if (e->attackType == ENEMY_ATTACK_KICK)
                    atkAnim = enemyAnimKick(e);
                else if (e->attackType == ENEMY_ATTACK_FRONT)
                    atkAnim = enemyAnimPunchFront(e);
                else if (e->attackType == ENEMY_ATTACK_SHURIKEN)
                    atkAnim = ORANGE_ANIM_SHURIKEN;
                else if (e->attackType == ENEMY_ATTACK_BOOMERANG)
                    atkAnim = YELLOW_ANIM_THROW;
                else if (e->attackType == ENEMY_ATTACK_GUN)
                    atkAnim = GUN_ANIM_SHOOT;
                else if (e->attackType == ENEMY_ATTACK_TAUNT)
                    atkAnim = GUN_ANIM_TAUNT;
                else if (e->attackType == ENEMY_ATTACK_SPEAR_THROW)
                    atkAnim = SPEAR_ANIM_THROW;
                else
                    atkAnim = enemyAnimUppercut(e);
                enemyRestartAnim(e, atkAnim, FALSE);
            }
        }
    }

    // (02/12) Agarrando a una tortuga el morado se dibuja como sprite propio (ENEMY_ANIM_HELD) pegado a ella y
    // detras: posicion, espejo, cuadro y profundidad los pone la tortuga (player.c heldFootFollow, desde
    // playerSetSpritePos), asi sigue a quien la ubique con cualquier camara. (08/11: antes se ocultaba porque la
    // hoja de la tortuga ya lo traia.) Si la tortuga no se hace cargo (sin sprite, cambio de estado), se oculta:
    // por codigo y no con una fila vacia, que rescomp descarta corriendo todos los indices siguientes.
    bool heldFootDrawn = FALSE;
    if (e->type == ENEMY_TYPE_FOOT_SOLDIER && e->state == ENEMY_STATE_GRAB) {
        heldFootDrawn = (e->grabbed && playerHeldFootOn(e->grabbed, e->sprite));
        if (!heldFootDrawn) SPR_setVisibility(e->sprite, HIDDEN);
    }
    if (heldFootDrawn) return;
    SPR_setHFlip(e->sprite, (e->dir < 0));
    SPR_setPosition(e->sprite, e->x - e->cameraOffsetX + enemyShakeX(e), e->y - e->footOffset - e->jumpZ - e->hopZ - stageCamY);
    SPR_setDepth(e->sprite, -(e->y));
}

bool enemyHeldFootDrawn(const Enemy* e) {
    return e->type == ENEMY_TYPE_FOOT_SOLDIER && e->state == ENEMY_STATE_GRAB && e->grabbed &&
           e->grabbed->heldFoot == e->sprite && e->grabbed->heldFootT;
}

// ---------------------------------------------------------------------------
// SEPARACIÓN DE GRUPO
// ---------------------------------------------------------------------------
static bool enemyIsSeparable(const Enemy* e) {
    return (e->state == ENEMY_STATE_PATROL || e->state == ENEMY_STATE_CHASE);
}

void separateEnemies(Enemy* list, u16 count) {
    // (26/11) Se arma una vez la lista de los que se pueden separar (antes enemyIsSeparable se llamaba
    // por cada par: 8 + 28 llamadas por cuadro aunque no hubiera nadie caminando).
    static u8 idx[16];   // (26/11) static: es stack que se suma al del nivel (pila de 2,5 KB al limite)
    u16 n = 0;
    if (count > 16) count = 16;
    for (u16 i = 0; i < count; i++)
        if (enemyIsSeparable(&list[i])) idx[n++] = i;
    if (n < 2) return;
    for (u16 a = 0; a < n; a++) {
        const u16 i = idx[a];
        for (u16 b = a + 1; b < n; b++) {
            const u16 j = idx[b];

            s16 dx = list[j].x - list[i].x;
            s16 dy = list[j].y - list[i].y;
            if (absS16(dx) >= ENEMY_SEPARATE_X || absS16(dy) >= ENEMY_SEPARATE_Y)
                continue;

            s16 push = (dx > 0 || (dx == 0 && (i & 1))) ? 1 : -1;
            list[i].x = clampS16(list[i].x - push, enemyMinX(&list[i]), enemyMaxX(&list[i]));
            list[j].x = clampS16(list[j].x + push, enemyMinX(&list[j]), enemyMaxX(&list[j]));

            if (dy != 0) {
                s16 pushY = (dy > 0) ? 1 : -1;
                list[i].y = clampS16(list[i].y - pushY, list[i].laneTop, list[i].laneBottom);
                list[j].y = clampS16(list[j].y + pushY, list[j].laneTop, list[j].laneBottom);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// HITBOX DE ATAQUE — enemigo → jugador
// ---------------------------------------------------------------------------
bool enemyTryHitPlayer(Enemy* e, s16 px, s16 py) {
    return enemyTryHitPlayerBox(e, px, py, 0);
}

bool enemyTryHitPlayerBox(Enemy* e, s16 px, s16 py, s16 targetHalfW) {
    if (e->state != ENEMY_STATE_ATTACK || e->attackHit || !e->sprite)
        return FALSE;

    // Shuriken y boomerang no tienen hitbox melee
    if (attackIsRanged(e->attackType))
        return FALSE;

    bool active;
    s16  reach;
    if (e->comboLen > 0) {
        // Combo del morado: la ventana y el alcance los da el paso actual.
        const ComboStep* step = &comboStepsFor(e->type, e->attackType)[e->comboStep];
        if (step->nbox) {
            // (08/11) Cajas por cuadro (espada del arcade): cada tramo tiene su
            // rango x0..x1 hacia adelante; se cruza con el cuerpo de la tortuga.
            s16 ex  = getEnemyCenterX(e);
            s16 pcx = px + PLAYER_SPRITE_W / 2;
            s16 dx  = (e->dir >= 0) ? (pcx - ex) : (ex - pcx);
            bool hit = FALSE;
            for (u8 i = 0; i < step->nbox; i++) {
                const AtkBox* b = &step->box[i];
                if (e->timer <= b->hi && e->timer >= b->lo &&
                    dx - targetHalfW <= b->x1 && dx + targetHalfW >= b->x0) { hit = TRUE; break; }
            }
            if (!hit || absS16(py - e->y) > WHITE_ARC_TOL_Y) return FALSE;
            e->attackHit = 1;
            if (e->type == ENEMY_TYPE_FOOT_SOLDIER_SPEAR && e->spearHits > 0) e->spearHits--;
            return TRUE;
        }
        active = (e->timer >= step->hitStart && e->timer <= step->hitEnd);
        reach  = step->reach;
    } else if (e->attackType == ENEMY_ATTACK_JUMP) {
        // El blanco solo pega en la BAJADA, con la espada ya sacada: subiendo
        // es un ovillo que gira y no tiene filo.
        active = (e->jumpVel < 0);
        reach  = WHITE_AIR_SLASH_REACH;
    } else if (e->attackType == ENEMY_ATTACK_KICK) {
        u16 kickLunge = (e->type == ENEMY_TYPE_FOOT_SOLDIER_ORANGE)
                        ? ORANGE_KICK_LUNGE : ENEMY_KICK_LUNGE;
        u16 kickTime  = enemyAttackTime(e);
        active = (e->timer > kickTime - kickLunge);
        reach  = ENEMY_HIT_RANGE_X;
    } else {
        active = (e->timer >= ENEMY_PUNCH_HIT_START && e->timer <= ENEMY_PUNCH_HIT_END);
        reach  = enemyAttackReach(e);
    }
    if (!active)
        return FALSE;

    s16 ex  = getEnemyCenterX(e);
    s16 pcx = px + PLAYER_SPRITE_W / 2;
    s16 dx  = (e->dir >= 0) ? (pcx - ex) : (ex - pcx);
    // Solape horizontal: ataque [-BACK_X, +reach] vs cuerpo del jugador
    // [dx-halfW, dx+halfW]. Con halfW = 0 es el chequeo puntual de siempre.
    if (dx - targetHalfW > reach)
        return FALSE;
    if (dx + targetHalfW < -ENEMY_HIT_BACK_X)
        return FALSE;

    if (absS16(py - e->y) > ENEMY_HIT_TOL_Y)
        return FALSE;

    e->attackHit = 1;
    return TRUE;
}

// (28/10) Fila del salto del escalon segun el tipo (ver enemy.h). -1 = esa hoja no la tiene.
s16 enemyLedgeJumpAnim(const Enemy* e);
// (03/12) Pose del salto del escalon, la misma para el motor generico de niveles (stage_level.c) y para la
// trepada a la cornisa del 2-1. phase: 0 parado, 1 inicio, 2 en el aire, 3 aterrizaje (el blanco de espada
// trae 3 cuadros: agachado, aire, agachado, y se remapea). Subiendo (up) y en el aire usa enemyLedgeAirPose
// (el cuadro de "subiendo" de cada tipo) si lo tiene; bajando, el cuadro de aire de la propia fila del salto.
// FALSE = ese tipo no tiene fila de salto: el cuadro queda como estaba.
bool enemyLedgeJumpPose(Enemy* e, u8 phase, bool up) {
    s16 a = enemyLedgeJumpAnim(e);
    if (a < 0) return FALSE;
    u8 fr = phase;
    if (e->sprite->definition->animations[a]->numFrame == 3) {
        static const u8 fr3[4] = { 0, 0, 1, 2 };
        fr = fr3[fr & 3];
    }
    SPR_setAutoAnimation(e->sprite, FALSE);
    s16 airAnim; u8 airFrame;
    if (phase == 2 && up && enemyLedgeAirPose(e, &airAnim, &airFrame)) {
        SPR_setAnimAndFrame(e->sprite, airAnim, airFrame);
        e->anim = (u8)airAnim;
    } else {
        SPR_setAnimAndFrame(e->sprite, a, fr);
        e->anim = (u8)a;
    }
    e->manualAnim = 1;            // la proxima enemySetAnim vuelve a prender la auto-animacion
    return TRUE;
}

s16 enemyLedgeJumpAnim(const Enemy* e) {
    s16 a;
    switch (e->type) {
    case ENEMY_TYPE_FOOT_SOLDIER:        a = ENEMY_LEDGE_ANIM_PURPLE; break;
    case ENEMY_TYPE_FOOT_SOLDIER_YELLOW: a = ENEMY_LEDGE_ANIM_YELLOW; break;
    case ENEMY_TYPE_FOOT_SOLDIER_ORANGE: a = ENEMY_LEDGE_ANIM_ORANGE; break;
    case ENEMY_TYPE_FOOT_SOLDIER_FAN:
    case ENEMY_TYPE_FOOT_SOLDIER_GUN:    a = ENEMY_LEDGE_ANIM_GUN;    break;
    case ENEMY_TYPE_FOOT_SOLDIER_WHITE:  a = ENEMY_LEDGE_ANIM_WHITE;  break;
    case ENEMY_TYPE_FOOT_SOLDIER_KNIFE:  a = ENEMY_LEDGE_ANIM_KNIFE;  break;
    case ENEMY_TYPE_FOOT_SOLDIER_HAMMER: a = ENEMY_LEDGE_ANIM_HAMMER; break;
    case ENEMY_TYPE_FOOT_SOLDIER_SPEAR:  a = ENEMY_LEDGE_ANIM_SPEAR;  break;
    default: return -1;
    }
    if (!e->sprite || !e->sprite->definition) return -1;
    if (a >= (s16)e->sprite->definition->numAnimation) return -1;   // la hoja no la trae
    return a;
}

// (25/11) Ver enemy.h: un solo pool para los 5 niveles (ahorra ~4.5 KB de heap).
static Enemy gEnemyPool[MAX_ENEMIES];
// (03/12) TRUE desde que un nivel lo pide hasta que el siguiente inicializa a sus jugadores sin pedirlo (los niveles que no lo
// usan lo dejarian con soldiers del nivel anterior). Solo lo lee la IA del co-op CPU (enemyPool).
static bool gEnemyPoolLive = FALSE;
Enemy* enemyPoolAcquire(void) {
    memset(gEnemyPool, 0, sizeof(gEnemyPool));
    gEnemyPoolLive = TRUE;
    return gEnemyPool;
}
Enemy* enemyPool(void) { return gEnemyPoolLive ? gEnemyPool : NULL; }
bool enemyPoolLive(void) { return gEnemyPoolLive; }
void enemyPoolSetLive(bool on) { gEnemyPoolLive = on; }
// (09/12) TRUE si hay algun soldier del pool en juego (en cualquier estado menos INACTIVE) con el centro del cuerpo dentro
// de la pantalla. Lo usa hurry.c: con enemigos a la vista no aparece el cartel HURRY UP!. x es el borde izquierdo del
// frame; el cuerpo queda ~48 px a la derecha (los frames miden 96-152 px).
bool enemyAnyOnScreen(s16 camX) {
    for (u16 i = 0; i < MAX_ENEMIES; i++) {
        const Enemy* e = &gEnemyPool[i];
        if (e->state == ENEMY_STATE_INACTIVE) continue;
        s16 cx = (s16)(e->x + 48 - camX);
        if (cx >= 0 && cx < 320) return TRUE;
    }
    return FALSE;
}

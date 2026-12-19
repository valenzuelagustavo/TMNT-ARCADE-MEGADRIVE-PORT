// cpu_ally.c -- IA de la tortuga companera (co-op CPU). Ver cpu_ally.h.
#include "cpu_ally.h"
#include "enemy.h"
#include "hud.h"      // numJugadores
#include "scenes.h"   // (10/12) demoMode: en la demo del modo atracto la IA maneja al P1, sin nadie a quien seguir

bool coopCpu = FALSE;

// --- Ajustes (px / cuadros) ---------------------------------------------------------------
#define AI_PERIOD        4     // la IA decide cada 4 cuadros y mantiene la entrada entre decisiones
#define ATK_DX           36    // distancia entre centros a la que pega
#define STAND_DX         30    // se acerca hasta esta distancia (menor que ATK_DX: sin vaivén)
#define ATK_DY           6     // diferencia de carril para pegar
#define LANE_DY          3     // y se acomoda hasta esta
#define FOLLOW_FAR       90    // sin enemigos: si el P1 esta mas lejos que esto, lo alcanza
#define FOLLOW_NEAR      56    // ...y para al llegar a esta distancia
#define FOLLOW_LANE_DY   10
#define SCREEN_W         320
#define TARGET_MARGIN    0     // (19/12) solo cuentan los enemigos DENTRO de la pantalla (antes 16 afuera: iba a pegarse contra el borde de la camara esperandolo)
#define OFF_R            160   // (19/12) enemigo vivo hasta esta distancia FUERA de la pantalla: si ella esta pegada a ese borde, retrocede
#define EDGE_BACK        56    // ...hasta quedar a esta distancia del borde, para que el enemigo vuelva a entrar
#define LEAD_HIT_DX      44    // un enemigo a esta distancia del P1 que esta pegando se penaliza
#define LEAD_HIT_PEN     60
#define HURT_PEN         30    // el que esta siendo golpeado (HURT) tambien
#define STUCK_JUMP       24    // cuadros sin avanzar -> salta (y cada tanto repite)
#define STUCK_JUMP_CD    24    // espera entre saltos del atasco (= STUCK_JUMP: como en la primera version)
#define STUCK_TELEPORT   120   // 2 s atascada -> teletransporte
#define FAR_DX           220   // a esta distancia del P1 ...
#define FAR_TELEPORT     180   // ... durante 3 s -> teletransporte
#define TELE_BEHIND_DX   40    // aparece detras del P1
#define TELE_IFRAMES     60
#define TELE_BLINK       45
#define JUMP_DX_MIN      58    // patada voladora contra un objetivo a esta distancia ...
#define JUMP_DX_MAX      110   // ... hasta esta
#define JUMP_CD          150   // cuadros (2,5 s) entre saltos de ataque
#define JUMP_CD_HELI     45    // (18/12) contra un helicoptero (CPU_T_LANE): el salto es lo unico que lo toca y el helicoptero se va a los 8 s
#define HELI_STAND_DX    24    // (18/12) helicoptero: se acerca hasta aca (la patada llega a 64 px; contra la pared no alcanza a 14)
#define HELI_JUMP_DX     40    // ...y desde esta distancia ya salta (en el aire sigue al helicoptero)
#define JUMP_CHANCE      3     // 1 de cada tantas decisiones salta cuando se dan las condiciones
#define ENGAGE_LEAD_R    150   // (19/12) correa: solo va por enemigos a esta distancia del P1 (estuvo en 120, despues sin correa: perseguia de mas) ...
#define ENGAGE_NEAR_R    50    // ... o que ya le caen encima (a esta distancia de ella)
#define REACT_FRAMES     0     // (sin pausa; antes 30) // pausa al ver un enemigo nuevo antes de moverse
#define COMBO_HITS       3     // golpes seguidos y despues descansa
#define COMBO_REST       0     // (B sin descanso; antes 45) // cuadros de descanso entre combos
#define AIR_DX           14    // objetivo volador (nave de Baxter): se para debajo a esta distancia
#define AIR_DY           10
#define EAT_MAX_HEALTH   3     // la CPU solo agarra pizza con la barra en 3 o menos (de 10)

typedef struct { s16 cx, y; u8 flags; } Tgt;   // objetivo elegido (centro X, carril, CPU_T_*)

static Player* s_me   = NULL;   // la CPU
static Player* s_lead = NULL;   // el jugador 1 (persona)

static u8   s_tick;        // contador de cuadros
static u16  s_joy;         // entrada mantenida
static bool s_bHeld;       // el golpe estuvo apretado en la decision anterior (hay que soltarlo)
static bool s_follow;      // histeresis del seguimiento
static s16  s_lx, s_ly;    // donde estaba en la decision anterior
static u16  s_noProg;      // cuadros queriendo moverse sin avanzar
static u16  s_far;         // cuadros lejos del P1
static u8   s_contT;       // reloj del START virtual del continue
static u16  s_jumpCd;      // espera (cuadros) para el proximo salto de ataque / del atasco
static u8   s_react;       // cuadros que le quedan de "reaccion" ante un enemigo nuevo
static u8   s_rest;        // cuadros de descanso entre combos
static u8   s_hits;        // golpes del combo en curso
static bool s_hadTgt;      // la decision anterior tenia objetivo
static bool s_airKick;     // el salto en curso es de ataque (patada voladora)
static Tgt  s_tgt;         // el objetivo de la ultima decision (para la patada en el aire)

static inline s16 iabs(s16 v) { return (v < 0) ? (s16)-v : v; }

// --- Registro de objetivos que NO son soldiers del pool (jefes, Mousers, ...) -----------------
// Cada modulo llama a cpuAllyTarget() desde su update, una vez por cuadro por cada uno que este vivo y se pueda
// golpear. La entrada vale TGT_FRESH cuadros (si el modulo deja de llamar, sale sola).
#define TGT_MAX    10
#define TGT_FRESH  3
typedef struct { s16 cx, y; u8 flags; u32 stamp; } TgtReg;
static TgtReg s_reg[TGT_MAX];
static u8     s_regN;
void cpuAllyTarget(s16 cx, s16 feetY, u8 flags) {
    if (!coopCpu && !demoMode) return;
    const u32 now = vtimer;
    u8 slot = TGT_MAX;
    for (u8 i = 0; i < s_regN; i++) {
        if ((u32)(now - s_reg[i].stamp) > TGT_FRESH) { slot = i; break; }   // reusar una vencida
    }
    if (slot == TGT_MAX) { if (s_regN >= TGT_MAX) return; slot = s_regN++; }
    s_reg[slot].cx = cx; s_reg[slot].y = feetY; s_reg[slot].flags = flags; s_reg[slot].stamp = now;
}


bool cpuAllyActive(void) {
    return coopCpu && numJugadores() == 2;
}

void cpuAllyRegister(Player* p) {
    if (p->cpu) {
        s_me = p;
        s_tick = 0; s_joy = 0; s_bHeld = FALSE; s_follow = FALSE;
        s_lx = p->x; s_ly = p->y; s_noProg = 0; s_far = 0;
        s_jumpCd = 0; s_airKick = FALSE; s_regN = 0;
        s_react = 0; s_rest = 0; s_hits = 0; s_hadTgt = FALSE;
        if (demoMode) s_lead = NULL;   // (10/12) demo: nadie a quien seguir (think() avanza a la derecha y pelea)
    } else {
        s_lead = p;
        if (coopCpu) enemyPoolSetLive(FALSE);   // arranque de nivel: lo reactiva enemyPoolAcquire (revivePlayer lo restituye)
    }
}

bool cpuAllyMayEat(const Player* p) {
    if (!p->cpu) return TRUE;
    return (p->health <= EAT_MAX_HEALTH);
}

u16 cpuAllyContJoy(bool humanIn) {
    if (!humanIn) { s_contT = 0; return 0; }
    s_contT++;
    if (s_contT >= 90) s_contT = 0;
    return (s_contT == 60) ? BUTTON_START : 0;     // un cuadro cada 1,5 s: confirma y despues elige
}

// Una tortuga al azar distinta de la del P1.
u8 cpuAllyPickChar(u8 taken) {
    for (u8 i = 0; i < 12; i++) {
        u8 c = (u8)(random() & 3);
        if (c != taken) return c;
    }
    return (u8)((taken + 1) & 3);
}

static inline bool enemyLive(const Enemy* e) {
    switch (e->state) {
        case ENEMY_STATE_PATROL:
        case ENEMY_STATE_CHASE:
        case ENEMY_STATE_ATTACK:
        case ENEMY_STATE_HURT:
        case ENEMY_STATE_TURN:
        case ENEMY_STATE_GRAB:
            return (e->sprite != NULL);
        default:
            return FALSE;
    }
}

// (19/12) Lado (-1 izquierda / +1 derecha) del enemigo vivo mas cercano que esta FUERA de la camara (a OFF_R o menos del borde); 0 si no hay.
static s8 offscreenSide(const Player* me) {
    Enemy* pool = enemyPool();
    if (!pool) return 0;
    const s16 l = me->boundLeft, r = (s16)(me->boundLeft + SCREEN_W);
    s16 best = (s16)(OFF_R + 1);
    s8  side = 0;
    for (u8 i = 0; i < MAX_ENEMIES; i++) {
        const Enemy* e = &pool[i];
        if (!enemyLive(e)) continue;
        const s16 ecx = (s16)(e->x + e->w / 2);
        s16 d; s8 s;
        if (ecx < l)      { d = (s16)(l - ecx); s = -1; }
        else if (ecx > r) { d = (s16)(ecx - r); s = 1; }
        else continue;
        if (d < best) { best = d; side = s; }
    }
    return side;
}

// Objetivo al que ir: el de menor "costo" (distancia + 2 x carril + penalidades), entre los que estan en
// pantalla: soldiers del pool y todo lo registrado con cpuAllyTarget (jefes, Mousers, ...).
static bool pickTarget(const Player* me, s16 mcx, Tgt* out) {
    const bool leadOk   = (s_lead && !isPlayerGameOver(s_lead));
    const bool leadHits = (leadOk && isPlayerAttackActive(s_lead));
    const s16 lcx = s_lead ? (s16)(s_lead->x + PLAYER_SPRITE_W / 2) : 0;
    bool found = FALSE;
    s16 bestCost = 0x7FFF;

    Enemy* pool = enemyPool();
    if (pool) {
        for (u8 i = 0; i < MAX_ENEMIES; i++) {
            Enemy* e = &pool[i];
            if (!enemyLive(e)) continue;
            s16 ecx = (s16)(e->x + e->w / 2);
            if (ecx < me->boundLeft - TARGET_MARGIN || ecx > me->boundLeft + SCREEN_W + TARGET_MARGIN) continue;
            if (leadOk && iabs((s16)(ecx - lcx)) > ENGAGE_LEAD_R && iabs((s16)(ecx - mcx)) > ENGAGE_NEAR_R) continue;   // no se aleja del P1 a buscarlo
            s16 cost = (s16)(iabs((s16)(ecx - mcx)) + 2 * iabs((s16)(e->y - me->y)));
            if (e->state == ENEMY_STATE_HURT) cost = (s16)(cost + HURT_PEN);
            if (leadHits && iabs((s16)(ecx - lcx)) < LEAD_HIT_DX && iabs((s16)(e->y - s_lead->y)) < 10)
                cost = (s16)(cost + LEAD_HIT_PEN);
            if (cost < bestCost) { bestCost = cost; out->cx = ecx; out->y = e->y; out->flags = 0; found = TRUE; }
        }
    }
    const u32 now = vtimer;
    for (u8 i = 0; i < s_regN; i++) {
        const TgtReg* r = &s_reg[i];
        if ((u32)(now - r->stamp) > TGT_FRESH) continue;
        if (r->cx < me->boundLeft - TARGET_MARGIN || r->cx > me->boundLeft + SCREEN_W + TARGET_MARGIN) continue;
        if (leadOk && iabs((s16)(r->cx - lcx)) > ENGAGE_LEAD_R && iabs((s16)(r->cx - mcx)) > ENGAGE_NEAR_R) continue;
        s16 dy = ((r->flags & CPU_T_AIR) && !(r->flags & CPU_T_LANE)) ? 0 : (s16)(r->y - me->y);   // el volador no obliga a cambiar de carril (salvo CPU_T_LANE)
        s16 cost = (s16)(iabs((s16)(r->cx - mcx)) + 2 * iabs(dy));
        if (leadHits && iabs((s16)(r->cx - lcx)) < LEAD_HIT_DX && iabs((s16)(r->y - s_lead->y)) < 10)
            cost = (s16)(cost + LEAD_HIT_PEN);
        if (cost < bestCost) {
            bestCost = cost; out->cx = r->cx;
            out->y = ((r->flags & CPU_T_AIR) && !(r->flags & CPU_T_LANE)) ? me->y : r->y;
            out->flags = r->flags; found = TRUE;
        }
    }
    return found;
}

static void teleportToLead(Player* me) {
    s16 nx = (s16)(s_lead->x - s_lead->dir * TELE_BEHIND_DX);
    if (nx < me->boundLeft)  nx = me->boundLeft;
    if (nx > me->boundRight) nx = me->boundRight;
    me->x = nx;
    me->y = s_lead->y;
    me->invincible = TELE_IFRAMES;
    me->blinkTimer = TELE_BLINK;
    s_noProg = 0; s_far = 0;
    s_lx = me->x; s_ly = me->y;
}

// Una decision (cada AI_PERIOD cuadros).
static void think(Player* me) {
    const bool leadOk = (s_lead && !isPlayerGameOver(s_lead));
    const s16  mcx = (s16)(me->x + PLAYER_SPRITE_W / 2);
    u16  j = 0;
    bool wantMove = FALSE;
    s8   goDir = 0;        // hacia donde quiere ir (para el salto del atasco)
    bool goUp  = FALSE;    // el destino esta en un carril mas arriba

    s_airKick = FALSE;

    Tgt tg;
    bool hasTgt = FALSE;
    if (pickTarget(me, mcx, &tg)) {
        hasTgt = TRUE;
        s_tgt = tg;
        const bool air = (tg.flags & CPU_T_AIR) != 0;
        const s16 dx = (s16)(tg.cx - mcx);
        const s16 dy = (s16)(tg.y - me->y);
        const s16 adx = iabs(dx), ady = iabs(dy);
        const s8  side = (dx >= 0) ? 1 : -1;
        const bool heli = (tg.flags & CPU_T_LANE) != 0;   // (18/12) helicoptero del skate
        const s16 standDx = air ? (heli ? HELI_STAND_DX : AIR_DX) : STAND_DX;
        const s16 laneTol = air ? AIR_DY : LANE_DY;
        if (ady > laneTol) { j |= (dy > 0) ? BUTTON_DOWN : BUTTON_UP; wantMove = TRUE; goUp = (dy < 0); }
        if (adx > standDx) { j |= (side > 0) ? BUTTON_RIGHT : BUTTON_LEFT; wantMove = TRUE; goDir = side; }
        const bool grounded = (me->state == STATE_IDLE || me->state == STATE_WALKING);
        if (air) {
            // Volador: nada de golpes en el suelo; debajo de el, salta y patea (la altura del salto lo alcanza).
            s_bHeld = FALSE;
            if (grounded && !s_jumpCd && adx <= (heli ? HELI_JUMP_DX : AIR_DX + 6) && ady <= AIR_DY) {
                j = BUTTON_C; s_airKick = TRUE; s_jumpCd = (tg.flags & CPU_T_LANE) ? JUMP_CD_HELI : JUMP_CD; wantMove = FALSE;
            }
        } else if (adx <= ATK_DX && ady <= ATK_DY) {
            if (me->dir != side) {
                j |= (side > 0) ? BUTTON_RIGHT : BUTTON_LEFT;      // se da vuelta hacia el objetivo
            } else if (s_bHeld) {
                s_bHeld = FALSE;                                   // suelta: el siguiente apretado es otro golpe
            } else if (!s_rest) {
                j |= BUTTON_B;
                s_bHeld = TRUE;
                if (++s_hits >= COMBO_HITS) { s_hits = 0; s_rest = COMBO_REST; }   // combo de 3 y descansa
            }
        } else {
            s_bHeld = FALSE;
            // Patada voladora: alineada y a media distancia, de vez en cuando salta hacia el.
            if (grounded && !s_jumpCd && adx >= JUMP_DX_MIN && adx <= JUMP_DX_MAX && ady <= ATK_DY &&
                (random() % JUMP_CHANCE) == 0) {
                j = BUTTON_C | ((side > 0) ? BUTTON_RIGHT : BUTTON_LEFT);
                s_airKick = TRUE; s_jumpCd = JUMP_CD; wantMove = FALSE;
            }
        }
        s_follow = FALSE;
    } else if (leadOk) {
        s_hits = 0;
        const s16 dx = (s16)((s_lead->x + PLAYER_SPRITE_W / 2) - mcx);
        const s16 dy = (s16)(s_lead->y - me->y);
        const s16 adx = iabs(dx);
        if (adx > FOLLOW_FAR) s_follow = TRUE;
        else if (adx < FOLLOW_NEAR) s_follow = FALSE;
        if (s_follow) { j |= (dx > 0) ? BUTTON_RIGHT : BUTTON_LEFT; wantMove = TRUE; goDir = (dx > 0) ? 1 : -1; }
        if (iabs(dy) > FOLLOW_LANE_DY) { j |= (dy > 0) ? BUTTON_DOWN : BUTTON_UP; wantMove = TRUE; goUp = (dy < 0); }
        // (19/12) Hay un enemigo esperando FUERA de la camara y ella esta pegada a ese borde: retrocede (sin alejarse mucho del P1)
        // para que el enemigo vuelva a entrar, en lugar de quedarse contra el borde empujando.
        const s8 os = offscreenSide(me);
        if (os) {
            const s16 edge   = (os > 0) ? (s16)(me->boundLeft + SCREEN_W) : me->boundLeft;
            const s16 inside = (os > 0) ? (s16)(edge - mcx) : (s16)(mcx - edge);
            if (inside < EDGE_BACK && adx < FOLLOW_FAR) {
                j &= (u16)~(BUTTON_LEFT | BUTTON_RIGHT);
                j |= (os > 0) ? BUTTON_LEFT : BUTTON_RIGHT;
                wantMove = TRUE; goDir = (s8)-os; s_follow = FALSE;
            }
        }
        s_bHeld = FALSE;
    } else {
        // El P1 esta fuera de juego: la camara la sigue a ella; avanza para que el nivel no se trabe.
        j |= BUTTON_RIGHT; wantMove = TRUE; goDir = 1;
        s_bHeld = FALSE;
    }

    // Enemigo recien visto: se queda un instante (no sale disparada).
    if (hasTgt && !s_hadTgt) s_react = REACT_FRAMES;
    s_hadTgt = hasTgt;
    if (hasTgt && s_react) { j = 0; wantMove = FALSE; s_bHeld = FALSE; s_airKick = FALSE; }

    // --- Atasco: sin avanzar mientras queria moverse ---
    if (wantMove && me->x == s_lx && me->y == s_ly && me->state != STATE_ATTACKING) {
        s_noProg = (u16)(s_noProg + AI_PERIOD);
        if (s_noProg >= STUCK_JUMP && !s_jumpCd && me->state != STATE_JUMPING) {
            j |= BUTTON_C;                                         // C = salto (TYPE A, sin remap): solo para destrabarse, sin patada
            s_jumpCd = STUCK_JUMP_CD;
            if (goUp) j |= BUTTON_UP;                              // subir al piso de arriba
            if (goDir > 0) j |= BUTTON_RIGHT; else if (goDir < 0) j |= BUTTON_LEFT;
        }
        if (s_noProg >= STUCK_TELEPORT && leadOk && me->state != STATE_JUMPING) teleportToLead(me);
    } else {
        s_noProg = 0;
    }
    s_lx = me->x; s_ly = me->y;

    // --- Muy lejos del P1 un buen rato (se quedo atras del todo) ---
    if (leadOk && iabs((s16)(s_lead->x - me->x)) > FAR_DX) {
        s_far = (u16)(s_far + AI_PERIOD);
        if (s_far >= FAR_TELEPORT && me->state != STATE_JUMPING) teleportToLead(me);
    } else {
        s_far = 0;
    }

    s_joy = j;
}

u16 cpuAllyHeld(const Player* p) {
    return (p == s_me) ? s_joy : 0;
}

u16 cpuAllyJoy(Player* p) {
    if (p != s_me) return 0;
    // Los relojes corren por CUADRO, tambien en el aire.
    if (s_jumpCd) s_jumpCd--;
    if (s_react)  s_react--;
    if (s_rest)   s_rest--;
    switch (p->state) {
        case STATE_GRABBED:
            // Agarrada por un soldier: machacar un boton (alterna cada cuadro).
            s_tick++;
            return (s_tick & 1) ? BUTTON_B : 0;
        case STATE_IDLE:
        case STATE_WALKING:
        case STATE_ATTACKING:
            if ((s_tick++ % AI_PERIOD) == 0) think(p);
            return s_joy;
        case STATE_JUMPING: {
            s_tick++;
            u16 j = (u16)(s_joy & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT));   // en el aire solo direcciones
            // El salto tiene altura variable (como el arcade): si C se suelta antes de PLAYER_AJ_RISE_F cuadros la subida
            // se corta y queda un saltito. Hay que MANTENERLO durante la subida recta.
            if (p->jumpT < PLAYER_AJ_RISE_F && !p->isJumpKicking) j |= BUTTON_C;
            if (s_airKick) {
                // Salto de ataque: vuela hacia el objetivo y, al llegar a la altura de la patada media (la altura elige el
                // golpe, ver PLAYER_AJ_KICK_*), aprieta B una sola vez (el cuadro anterior no tenia B: es un apretado nuevo).
                // (18/12) Helicoptero (CPU_T_LANE): se mueve mientras ella esta en el aire; se sigue donde esta ahora.
                if (s_tgt.flags & CPU_T_LANE) {
                    Tgt t;
                    if (pickTarget(p, (s16)(p->x + PLAYER_SPRITE_W / 2), &t) && (t.flags & CPU_T_LANE)) s_tgt = t;
                }
                const s16 dx = (s16)(s_tgt.cx - (p->x + PLAYER_SPRITE_W / 2));
                j &= (u16)~(BUTTON_LEFT | BUTTON_RIGHT);
                if (iabs(dx) > AIR_DX) j |= (dx > 0) ? BUTTON_RIGHT : BUTTON_LEFT;
                if (!p->isJumpKicking && p->jumpZ >= PLAYER_AJ_KICK_LOW_Z) j |= BUTTON_B;
            }
            // La entrada mantenida NO conserva C ni B del despegue: think() no corre en el aire, y al aterrizar esos botones
            // viejos daban un salto nuevo (con patada, s_airKick seguia prendido) hasta que una decision los pisaba: la rafaga de 3.
            s_joy  = (u16)(j & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT));
            s_tick = 0;      // al aterrizar decide en el primer cuadro
            return j;
        }
        default:
            s_tick++;
            s_bHeld = FALSE;
            return 0;
    }
}

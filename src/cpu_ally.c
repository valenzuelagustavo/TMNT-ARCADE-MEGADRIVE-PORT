// cpu_ally.c -- IA de la tortuga companera (co-op CPU). Ver cpu_ally.h.
#include "cpu_ally.h"
#include "enemy.h"
#include "hud.h"      // numJugadores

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
#define TARGET_MARGIN    16    // enemigos hasta este margen fuera de la pantalla cuentan
#define LEAD_HIT_DX      44    // un enemigo a esta distancia del P1 que esta pegando se penaliza
#define LEAD_HIT_PEN     60
#define HURT_PEN         30    // el que esta siendo golpeado (HURT) tambien
#define STUCK_JUMP       24    // cuadros sin avanzar -> salta (y cada tanto repite)
#define STUCK_TELEPORT   120   // 2 s atascada -> teletransporte
#define FAR_DX           220   // a esta distancia del P1 ...
#define FAR_TELEPORT     180   // ... durante 3 s -> teletransporte
#define TELE_BEHIND_DX   40    // aparece detras del P1
#define TELE_IFRAMES     60
#define TELE_BLINK       45
#define EAT_MAX_HEALTH   3     // la CPU solo agarra pizza con la barra en 3 o menos (de 10)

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

static inline s16 iabs(s16 v) { return (v < 0) ? (s16)-v : v; }

bool cpuAllyActive(void) {
    return coopCpu && numJugadores() == 2;
}

void cpuAllyRegister(Player* p) {
    if (p->cpu) {
        s_me = p;
        s_tick = 0; s_joy = 0; s_bHeld = FALSE; s_follow = FALSE;
        s_lx = p->x; s_ly = p->y; s_noProg = 0; s_far = 0;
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

// Soldier al que ir: el de menor "costo" (distancia + 2 x carril + penalidades), entre los que
// estan en pantalla.
static Enemy* pickTarget(const Player* me, s16 mcx) {
    Enemy* pool = enemyPool();
    if (!pool) return NULL;
    const bool leadHits = (s_lead && !isPlayerGameOver(s_lead) && isPlayerAttackActive(s_lead));
    const s16 lcx = s_lead ? (s16)(s_lead->x + PLAYER_SPRITE_W / 2) : 0;
    Enemy* best = NULL;
    s16 bestCost = 0x7FFF;
    for (u8 i = 0; i < MAX_ENEMIES; i++) {
        Enemy* e = &pool[i];
        if (!enemyLive(e)) continue;
        s16 ecx = (s16)(e->x + e->w / 2);
        if (ecx < me->boundLeft - TARGET_MARGIN || ecx > me->boundLeft + SCREEN_W + TARGET_MARGIN) continue;
        s16 cost = (s16)(iabs((s16)(ecx - mcx)) + 2 * iabs((s16)(e->y - me->y)));
        if (e->state == ENEMY_STATE_HURT) cost = (s16)(cost + HURT_PEN);
        if (leadHits && iabs((s16)(ecx - lcx)) < LEAD_HIT_DX && iabs((s16)(e->y - s_lead->y)) < 10)
            cost = (s16)(cost + LEAD_HIT_PEN);
        if (cost < bestCost) { bestCost = cost; best = e; }
    }
    return best;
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

    Enemy* tg = pickTarget(me, mcx);
    if (tg) {
        const s16 dx = (s16)((tg->x + tg->w / 2) - mcx);
        const s16 dy = (s16)(tg->y - me->y);
        const s16 adx = iabs(dx), ady = iabs(dy);
        const s8  side = (dx >= 0) ? 1 : -1;
        if (ady > LANE_DY) { j |= (dy > 0) ? BUTTON_DOWN : BUTTON_UP; wantMove = TRUE; goUp = (dy < 0); }
        if (adx > STAND_DX) { j |= (side > 0) ? BUTTON_RIGHT : BUTTON_LEFT; wantMove = TRUE; goDir = side; }
        if (adx <= ATK_DX && ady <= ATK_DY) {
            if (me->dir != side) {
                j |= (side > 0) ? BUTTON_RIGHT : BUTTON_LEFT;      // se da vuelta hacia el soldier
            } else if (s_bHeld) {
                s_bHeld = FALSE;                                   // suelta: el siguiente apretado es otro golpe
            } else {
                j |= BUTTON_B;
                s_bHeld = TRUE;
            }
        } else {
            s_bHeld = FALSE;
        }
        s_follow = FALSE;
    } else if (leadOk) {
        const s16 dx = (s16)((s_lead->x + PLAYER_SPRITE_W / 2) - mcx);
        const s16 dy = (s16)(s_lead->y - me->y);
        const s16 adx = iabs(dx);
        if (adx > FOLLOW_FAR) s_follow = TRUE;
        else if (adx < FOLLOW_NEAR) s_follow = FALSE;
        if (s_follow) { j |= (dx > 0) ? BUTTON_RIGHT : BUTTON_LEFT; wantMove = TRUE; goDir = (dx > 0) ? 1 : -1; }
        if (iabs(dy) > FOLLOW_LANE_DY) { j |= (dy > 0) ? BUTTON_DOWN : BUTTON_UP; wantMove = TRUE; goUp = (dy < 0); }
        s_bHeld = FALSE;
    } else {
        // El P1 esta fuera de juego: la camara la sigue a ella; avanza para que el nivel no se trabe.
        j |= BUTTON_RIGHT; wantMove = TRUE; goDir = 1;
        s_bHeld = FALSE;
    }

    // --- Atasco: sin avanzar mientras queria moverse ---
    if (wantMove && me->x == s_lx && me->y == s_ly && me->state != STATE_ATTACKING) {
        s_noProg = (u16)(s_noProg + AI_PERIOD);
        if (s_noProg >= STUCK_JUMP && (s_noProg % STUCK_JUMP) == 0 && me->state != STATE_JUMPING) {
            j |= BUTTON_C;                                         // C = salto (TYPE A, sin remap)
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
        case STATE_JUMPING:
            s_tick++;
            return (u16)(s_joy & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT));   // en el aire solo direcciones
        default:
            s_tick++;
            s_bHeld = FALSE;
            return 0;
    }
}

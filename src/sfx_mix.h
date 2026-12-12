#ifndef _SFX_MIX_H_
#define _SFX_MIX_H_

#include <genesis.h>
#include "audio.h"      // foot_soldier_explode, rodney_shoot_sfx, machinegun_sfx (rescomp)

// ===========================================================================
// MEZCLA DE SFX (06/11) -- explosiones y disparos por CH2
// ===========================================================================
// Reporte de la comunidad (0.4.2): "las explosiones de los foot soldiers y los
// disparos casi no se oyen, solo los golpes de las tortugas".
//
// Causa: la explosion (1,04 s) y casi todos los golpes (hit_turtles 0,3 s,
// hit_foot_sfx, mouser_hit_sfx, boss_hit...) iban por CH3 con prioridad 15.
// XGM2 deja pasar un sonido nuevo si su prioridad es >= a la del que suena
// (XGM2_playPCMEx), asi que el siguiente golpe cortaba la explosion casi al
// instante. Los disparos (CH3, prioridad 6-14) ni siquiera podian cortar a un
// golpe de prioridad 15.
//
// Ahora: explosiones por CH2 (el canal de las voces) con prioridad 12 y los
// disparos tambien por CH2 con prioridad 11. En CH2 los golpes no las pisan
// (van por CH3); las voces (15) si las cortan y los gritos de ataque (8) y los
// loops de ascensor/tractor (6, se relanzan solos) no las cortan a ellas.
// Si CH2 esta ocupado por algo de prioridad mayor, XGM2_playPCMEx devuelve
// FALSE y se cae al CH3 con la prioridad que tenia cada llamada (fallbackPrio).
// ===========================================================================
#define SFX_BOOM_CH2_PRIO   12
#define SFX_SHOT_CH2_PRIO   11

static inline void sfxBoom(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(foot_soldier_explode, sizeof(foot_soldier_explode),
                        SOUND_PCM_CH2, SFX_BOOM_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(foot_soldier_explode, sizeof(foot_soldier_explode),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}

static inline void sfxShot(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(rodney_shoot_sfx, sizeof(rodney_shoot_sfx),
                        SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(rodney_shoot_sfx, sizeof(rodney_shoot_sfx),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}

// (14/11) AMETRALLADORA (machinegun.wav, 0,56 s): una vez por RAFAGA, no por bala. La usan
// Rocksteady (ronda de 3 tiros), los foot soldiers de la pistola (4 tiros) y los helicopteros
// rosas del skate (3 balas). Mismo canal y prioridad que los demas disparos (CH2, 11) y, si CH2
// esta ocupado, CH3 con la prioridad que se pase.
static inline void sfxMachinegun(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(machinegun_sfx, sizeof(machinegun_sfx),
                        SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(machinegun_sfx, sizeof(machinegun_sfx),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}

// (16/11) Disparo de Bebop (bebop_gun.wav, 0,57 s): una vez por ronda de 3 aros, al primero. Mismo canal y
// prioridad que los demas disparos (CH2, 11) y, si CH2 esta ocupado, CH3 con la prioridad que se pase.
static inline void sfxBebopGun(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(bebop_gun_sfx, sizeof(bebop_gun_sfx),
                        SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(bebop_gun_sfx, sizeof(bebop_gun_sfx),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}

// (11/12) Reporte de testers ("missing SFX"): tres efectos sintetizados (tools/gen_sfx_tester.py). Mismo canal y prioridad que
// los demas disparos (CH2, 11) y, si CH2 esta ocupado, CH3 con la prioridad que se pase.
#if TMNT_FULL      // LITE no lleva la nieve ni el dojo: sus WAV no estan en audio.res (gen_lite_res.py)
// El misil que sale de la nariz de un snowman (frosty.c, 3-1).
static inline void sfxMissileLaunch(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(missile_launch_sfx, sizeof(missile_launch_sfx),
                        SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(missile_launch_sfx, sizeof(missile_launch_sfx),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}

// El tajo de la lanza de Shogun (shogun.c, dojo).
static inline void sfxSlash(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(slash_swing_sfx, sizeof(slash_swing_sfx),
                        SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(slash_swing_sfx, sizeof(slash_swing_sfx),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}
#endif

// Gesto de Traag con el arma (traag.c, 6-1): se repite cada vez que lo hace. Sonido del arcade (comando 0xA6 del port de PC).
static inline void sfxTraagTaunt(u8 fallbackPrio)
{
    if (!XGM2_playPCMEx(traag_taunt_sfx, sizeof(traag_taunt_sfx),
                        SOUND_PCM_CH2, SFX_SHOT_CH2_PRIO, TRUE, FALSE))
        XGM2_playPCMEx(traag_taunt_sfx, sizeof(traag_taunt_sfx),
                       SOUND_PCM_CH3, fallbackPrio, TRUE, FALSE);
}

#endif

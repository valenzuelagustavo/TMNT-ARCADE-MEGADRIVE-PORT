// GENERADO por tools/gen_music_pack.py (desde tools/music_pack.txt): NO editar a mano.
// (28/11) Los temas del paquete XGM2 multi-pista `music_pack` (res/audio.res). music_<nombre> es un puntero DENTRO de
// music_pack (music_pack + indice de pista): sirve para playMusicVol / tablas / comparar, y playMusicRaw (scenes.c)
// lo traduce a XGM2_load(music_pack) + XGM2_playTrack(indice). NO se puede pasar a XGM2_play directo.
#ifndef MUSIC_IDS_H
#define MUSIC_IDS_H

#include "audio.h"      // music_pack (lo declara rescomp)

#define MUSIC_PACK_COUNT  31
#define MUSIC_PACK_TRACK(n)  ((const u8*)music_pack + (n))

#define music_level1               MUSIC_PACK_TRACK( 0)   /* music/fire prueba samples switch bank.vgm */
#define music_level2               MUSIC_PACK_TRACK( 1)   /* music/aprils room prueba samples switch bank.vgm */
#define music_charselect           MUSIC_PACK_TRACK( 2)   /* music/03 - Choose Your Turtle.vgm */
#define music_profiles             MUSIC_PACK_TRACK( 3)   /* music/02 - Character Profiles.vgm */
#define music_credits              MUSIC_PACK_TRACK( 4)   /* music/00 - SanSenpai Credit.vgm */
#define music_gameover             MUSIC_PACK_TRACK( 5)   /* music/28 - Game Over.vgm */
#define music_continue             MUSIC_PACK_TRACK( 6)   /* music/27 - Continue.vgm */
#define music_ending               MUSIC_PACK_TRACK( 7)   /* music/07 - April is Kidnapped.vgm */
#define music_level3               MUSIC_PACK_TRACK( 8)   /* music/10 - The Sewers.vgm */
#define music_garage               MUSIC_PACK_TRACK( 9)   /* music/14 - Parking Garage - The Factory (Scene 3-2 & Scene 5-1).vgm */
#define music_freeway              MUSIC_PACK_TRACK(10)   /* music/15 - Highway Blockade (Scene 4-1).vgm */
#define music_skate                MUSIC_PACK_TRACK(11)   /* music/16 - Highway Chaser.vgm */
#define music_technodrome          MUSIC_PACK_TRACK(12)   /* music/17 - The Technodrome.vgm */
#define music_stage2_1             MUSIC_PACK_TRACK(13)   /* music/08 - Downtown.vgm */
#define music_scene_clear2         MUSIC_PACK_TRACK(14)   /* music/19 - Scene Clear Theme 2.vgm */
#define music_splinter_thanks      MUSIC_PACK_TRACK(15)   /* music/21 - Thank You My Turtles (Cutscene).vgm */
#define music_spring               MUSIC_PACK_TRACK(16)   /* music/15 - Spring is Here (Cutscene).vgm */
#define music_turtle_soup          MUSIC_PACK_TRACK(17)   /* music/12 - Tonight I dine on Turtle Soup (Cutscene).vgm */
#define music_techno_cutscene      MUSIC_PACK_TRACK(18)   /* music/18 - It's Technodrome (Cutscene).vgm */
#define music_boss                 MUSIC_PACK_TRACK(19)   /* music/06 - Fight! (Boss Fight).vgm */
#define music_vs_krang             MUSIC_PACK_TRACK(20)   /* music/20 - VS. Krank.vgm */
#define music_vs_shredder          MUSIC_PACK_TRACK(21)   /* music/22 - VS. Shredder.vgm */
#define music_shogun               MUSIC_PACK_TRACK(22)   /* music/24 - Shogun.vgm */
#define music_winter               MUSIC_PACK_TRACK(23)   /* music/13 - Winter's Here (Scene 3-1).vgm */
#define music_epilogue             MUSIC_PACK_TRACK(24)   /* music/25 - Epilogue.vgm */
#define music_turtle_boogie        MUSIC_PACK_TRACK(25)   /* music/26 - Turtle Boogie.vgm */
#define music_scene_clear          MUSIC_PACK_TRACK(26)   /* music/09 - Scene Clear Theme 1.vgm */
#define music_konami               MUSIC_PACK_TRACK(27)   /* music/23 - Konami Logo.vgm */
#define music_hiscore              MUSIC_PACK_TRACK(28)   /* music/29 - Enter Your Name.vgm */
#define music_level3_mega          MUSIC_PACK_TRACK(29)   /* music/30 - The Sewers (Mega Mode).vgm */
#define music_skate_mega           MUSIC_PACK_TRACK(30)   /* music/31 - Highway Chaser (Mega Mode).vgm */

#endif

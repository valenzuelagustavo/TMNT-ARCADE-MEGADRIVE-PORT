// GENERADO por tools/gen_baxter_fly.py (19/11). No editar a mano.
#ifndef _BAXTER_FLY_ART_H_
#define _BAXTER_FLY_ART_H_
#define BXF_CW 112
#define BXF_CH 104
#define BXF_HX 64   // el pelo, en la celda (cuerpo mirando a la derecha)
#define BXF_HY 44
#define BXF_ANIM_FLY 0
#define BXF_N_FLY 4
#define BXF_ANIM_FIRE 1
#define BXF_N_FIRE 5
#define BXF_ANIM_WALK 2
#define BXF_N_WALK 3
#define BXF_ANIM_SHOOTG 3
#define BXF_N_SHOOTG 2
#define BXF_ANIM_BEAMG 4
#define BXF_N_BEAMG 3
#define BXF_ANIM_BEAMA 5
#define BXF_N_BEAMA 2
#define BXF_ANIM_HURT 6
#define BXF_N_HURT 3
#define BXF_ANIM_FALL 7
#define BXF_N_FALL 4
#define BXF_ANIM_DOWN 8
#define BXF_N_DOWN 1
#define BXF_ANIM_DIVE 9
#define BXF_N_DIVE 2
#define BXF_BH_W 120
#define BXF_BH_H 32
#define BXF_BEAMH_DX 35   // celda de la mano horizontal, desde el pelo (mirando a la derecha)
#define BXF_BEAMH_DY -2
#define BXF_BEAMH_N 7
static const u8 BXF_BEAMH_LEN[7] = { 15, 39, 52, 71, 87, 103, 119 };   // largo de cada cuadro (px)
#define BXF_BD_W 104
#define BXF_BD_H 104
#define BXF_BEAMD_DX -1   // origen de la celda del rayo diagonal, desde el pelo
#define BXF_BEAMD_DY 12
#define BXF_BEAMD_N 7
#define BXF_BEAMD_TIP_X 103   // la mano del ultimo cuadro, desde el origen de la celda
#define BXF_BEAMD_TIP_Y 99
static const u8 BXF_BEAMD_TX[7] = { 24, 33, 48, 71, 87, 95, 103 };
static const u8 BXF_BEAMD_TY[7] = { 22, 31, 47, 67, 83, 91, 99 };
// boca de la pistola, desde el pelo (mirando a la derecha): en vuelo (FIRE) y de pie (SHOOTG)
#define BXF_MUZZLE_DX 18
#define BXF_MUZZLE_DY 35
#define BXF_MUZZLE_GDX 31
#define BXF_MUZZLE_GDY 18
#endif

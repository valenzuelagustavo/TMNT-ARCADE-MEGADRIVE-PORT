# -*- coding: utf-8 -*-
"""
rip_arcade_foot.py (08/11) -- animaciones del foot soldier sacadas de la ROM del arcade
=======================================================================================
Arma los cuadros de las animaciones del foot soldier sin arma (kind 00) DIRECTO de la
ROM 'tmnt' de MAME (World 4 Players), con la paleta del arcade (sprites, area 0;
color 4 = el morado). Usa las herramientas de la decompilacion tmnt-port de Sebastian
Toyos (BSD-3): tmnt_rom.py (la ROM) y tmnt_graphics.py (los sprites del K051960).

Formato de la ROM (registros al reves que los struct de ram.h):
  cuadro de animacion (10 bytes, +8 si attack_depth >= 0): tiempo, ultimo sprite,
      puntero a los sprites, caja del cuerpo, attack_depth; tiempo 0 = fin.
  sprite (8 bytes): tamano (3 bits) + codigo alto (5), codigo bajo, color, flips,
      x (borde IZQUIERDO), y (borde de ARRIBA, positivo hacia arriba), desde los pies.
  Celdas de 16x16 del K051960 por tamano: 1x1 2x1 1x2 2x2 4x2 2x4 4x4 8x8, codigos
      code + xoffset[x] + yoffset[y] (0,1,4,5,16,17,20,21 / 0,2,8,10,32,34,40,42).

Salida (carpeta del argumento): una tira PNG por animacion (celdas iguales, pies en
feet_x / feet_y de la celda), foot_purple_anims.json (tamano de celda, pies, secuencia
[cuadro, ticks] del arcade) y _preview.png.

Uso:  python3 tools/rip_arcade_foot.py CARPETA_SALIDA [tmnt-port] [tmnt.zip]
"""
import sys, struct
from pathlib import Path
T=Path(sys.argv[2] if len(sys.argv)>2 else str(Path.home()/'Downloads/tmnt-port-1.0.5'))/'tools'
sys.path.insert(0,str(T))
import tmnt_rom as rom, tmnt_graphics as gfx
from PIL import Image
sets=rom.load_set(sys.argv[3] if len(sys.argv)>3 else 'G:/mame/roms/tmnt.zip')
prog=rom.build_program(sets)
spr=gfx.sprites_for_chips(rom.build_sprites(sets), rom.build_proms(sets))
def r8(a): return prog[a]
def r16(a): return struct.unpack('>H',prog[a:a+2])[0]
def s16(a): return struct.unpack('>h',prog[a:a+2])[0]
def r32(a): return struct.unpack('>I',prog[a:a+4])[0]
def rgb555(v): return ((v&31)*255//31, ((v>>5)&31)*255//31, ((v>>10)&31)*255//31)
def sprite_palettes(area=0):
    bank=3
    base=(r32(0x0095D6+4*bank)-0x80000)//4
    cols={}
    st=r32(0x009F56+4*area); listed=r32(st+4*bank)
    count=(r8(0x0095D2+bank)+1)*2
    pals=[]
    for i in range(count):
        p=r32(listed+4*i); pals.append([rgb555(r16(p+2*c)) for c in range(16)])
    return base,pals
W=[1,2,1,2,4,2,4,8]; H=[1,1,2,2,2,4,4,8]
XO=[0,1,4,5,16,17,20,21]; YO=[0,2,8,10,32,34,40,42]
SIZES=0x04716E
def frames_of(a):
    out=[]
    if prog[a]==0 and prog[a+1]!=0xFF:
        return [(a,0)]                      # un solo cuadro fijo (tiempo 0)
    while True:
        t=prog[a]
        if t==0: return out
        out.append((a,t)); ad=s16(a+8); a+=10+(8 if ad>=0 else 0)
def draw_frame(fa, objcol, pals, canvas, ox, oy, oflip=False):
    last=prog[fa+1]; sp=r32(fa+2)
    for i in reversed(range(last+1)):   # (08/11) el primero de la lista queda ARRIBA
        s=sp+8*i
        size_code=prog[s]; code=prog[s+1]; col=prog[s+2]; flips=prog[s+3]; x=s16(s+4); y=s16(s+6)
        sz=(size_code&0xE0)>>5; w=W[sz]; h=H[sz]
        width=s16(SIZES+sz*8+4)
        if oflip: x=-x-width
        c=((size_code&0x1F)<<8)|code
        attr = col if (objcol is None or col==0xF) else (objcol | (col & 0x90))
        c |= (attr & 0x10) << 9
        pal=pals[attr & 0x0F] if (attr&0x0F) < len(pals) else pals[0]
        fx=bool((flips&0x80)!=0) ^ oflip; fy=bool(flips&0x40)
        if w>=2: c&=~1
        if h>=2: c&=~2
        if w>=4: c&=~4
        if h>=4: c&=~8
        if w>=8: c&=~0x10
        if h>=8: c&=~0x20
        X=ox+x; Y=oy-y
        for yy in range(h):
            for xx in range(w):
                cc=c+(XO[w-1-xx] if fx else XO[xx])+(YO[h-1-yy] if fy else YO[yy])
                pens=gfx.sprite_pens(spr, cc)
                for py in range(16):
                    for px in range(16):
                        pen=pens[py][px] if isinstance(pens[0],(list,tuple)) else pens[py*16+px]
                        if pen==0: continue
                        sx=X+xx*16+(15-px if fx else px); sy=Y+yy*16+(15-py if fy else py)
                        if 0<=sx<canvas.width and 0<=sy<canvas.height:
                            canvas.putpixel((sx,sy), pal[pen]+(255,))

import json
base,pals=sprite_palettes(0)
import os
# (08/11) Color y nombre por entorno: FOOT_COL=5 FOOT_NAME=orange (el de los shuriken,
# kind 0D: el mismo set del morado con el color 5 + sus animaciones propias).
COL=int(os.environ.get('FOOT_COL','4'))      # 4 = morado, 5 = naranja, 6 = amarillo, 7 = blanco
NAME=os.environ.get('FOOT_NAME','purple')
A=[('run_in',0x054908),('run_a',0x054954),('run_b',0x054978),('run_c',0x05499C),('run_d',0x0549C0),
   ('dash',0x054A78),('crouch_walk',0x0549E4),('shuffle_start',0x054A18),('shuffle_step',0x054A38),
   ('shuffle_turn',0x054A62),('high_kick',0x054D76),('wall_spin',0x054EAC),('wall_slide_down',0x054ECC),
   ('knocked_back',0x054C54),('knocked_back_fly',0x054C6A),
   # (08/11) el resto
   ('walk',0x0547C6),('walk_turn',0x05481C),('grab',0x054872),
   ('flinch_back',0x054B4E),('flinch_bent',0x054B82),('flinch_reel',0x054BAC),('flinch_hunched',0x054BD6),
   ('knocked_forward',0x054BEC),('knocked_forward_fly',0x054BF6),('knocked_forward_lie_getup',0x054C16),
   ('knocked_back_lie_getup',0x054C94),
   ('jab',0x054CC8),('chop',0x054D02),('swing',0x054D3C),('jump_kick',0x054B1C),
   ('die',0x054DBA),('die_on_back',0x054E16),
   ('wall_forward',0x054E62),('wall_forward_slide_down',0x054E82),
   ('throw_low',0x054F36),('crouch',0x054ACE),('leap',0x054ADA),
   ('dive_in_uncurl',0x054AE4),('dive_in_curl',0x054AEE),('dive_in_dive',0x05C566),
   ('hang_in_start',0x05C52C),('hang_in',0x04CF68),('walk_in_walk',0x05C5A4),
   ('step_out',0x04C7B2),('step_out_bomber',0x0547F8),('step_down',0x04C444),
   ('drop',0x04CB1E),('hop_up',0x04CF5E),('crouch_to_hop',0x04CF3E)]
# Propias del naranja (FOOT_NAME=orange): tirar el shuriken y el shuriken (con su color propio).
EXTRA={'orange':[('throw_shuriken',0x055A24),('shuriken_spin',0x055A62,None),
                 ('shuriken_fly',0x055AA8,None),('shuriken_struck',0x055A9E,None)]}
A=A+EXTRA.get(NAME,[])
# (08/11) FOOT_ADD = JSON [[nombre, direccion, color|null], ...]: animaciones propias del tipo (armas),
# se suman a las comunes (tools/rip_arcade_foot_weapons.py las arma). null = el color del propio sprite.
if os.environ.get('FOOT_ADD'):
    A=A+[tuple(x) for x in json.load(open(os.environ['FOOT_ADD']))]
ONLY=os.environ.get('RIP_ONLY','').split(',') if os.environ.get('RIP_ONLY') else None
out=Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
JF=out/f'foot_{NAME}_anims.json'
info=json.load(open(JF)) if JF.exists() else {}
sheet_rows=[]
for ent in A:
    name,addr=ent[0],ent[1]; col=ent[2] if len(ent)>2 else COL
    if ONLY and name not in ONLY: continue
    frs=frames_of(addr)
    # unique frames in order (same sprite list -> same picture)
    imgs=[]; seq=[]; seen={}
    for fa,t in frs:
        key=r32(fa+2)
        if key not in seen:
            c=Image.new('RGBA',(256,256),(0,0,0,0)); draw_frame(fa,col,pals,c,128,200)
            seen[key]=len(imgs); imgs.append(c)
        seq.append([seen[key],t])
    # union bbox
    bb=None
    for c in imgs:
        b=c.getbbox()
        if b: bb=b if bb is None else (min(bb[0],b[0]),min(bb[1],b[1]),max(bb[2],b[2]),max(bb[3],b[3]))
    # anchor (128,200) = pies; cell symmetric around anchor x, bottom at anchor y + a bit
    half=max(128-bb[0], bb[2]-128); half=(half+7)//8*8
    top=(200-bb[1]+7)//8*8; bot=max(0,bb[3]-200); bot=(bot+7)//8*8
    cw=2*half; ch=top+bot
    strip=Image.new('RGBA',(cw*len(imgs),ch),(0,0,0,0))
    for i,c in enumerate(imgs):
        strip.alpha_composite(c.crop((128-half,200-top,128+half,200+bot)),(i*cw,0))
    strip.save(out/f'foot_{NAME}_{name}.png')
    info[name]={'rom_animation':hex(addr),'cell_w':cw,'cell_h':ch,'feet_x':half,'feet_y':top,'frames':len(imgs),
                'sequence_[frame,ticks]':seq,'total_ticks':sum(t for _,t in seq)}
    sheet_rows.append((name,strip))
    print(name, len(imgs),'frames', cw,'x',ch, 'ticks',sum(t for _,t in seq))
json.dump(info,open(JF,'w'),indent=1)
# preview: 2x on dark background with labels
from PIL import ImageDraw
sheet_rows=[(e[0],Image.open(out/f'foot_{NAME}_{e[0]}.png')) for e in A if (out/f'foot_{NAME}_{e[0]}.png').exists()]
W=max(s.width for _,s in sheet_rows)*2+170; Hh=sum(s.height*2+10 for _,s in sheet_rows)
pv=Image.new('RGBA',(W,Hh),(40,60,40,255)); d=ImageDraw.Draw(pv); y=0
for n,s in sheet_rows:
    d.text((4,y+4),n,fill=(255,255,255,255))
    pv.alpha_composite(s.resize((s.width*2,s.height*2),Image.NEAREST),(170,y)); y+=s.height*2+10
pv.save(out/'_preview.png')

# -*- coding: utf-8 -*-
"""
rip_arcade.py (08/11) -- animaciones de la ROM del arcade (generico)
====================================================================
Lo mismo que tools/rip_arcade_foot.py pero para cualquier tabla de animaciones
del arcade (un jefe, un objeto): lee la ROM 'tmnt' de MAME con tmnt_rom.py /
tmnt_graphics.py de la decompilacion tmnt-port (Sebastian Toyos, BSD-3) y arma
cada cuadro con sus sprites del K051960 y la paleta de sprites del area.

  python3 tools/rip_arcade.py SALIDA PREFIJO AREA COLOR nombre=0xDIRECCION ... [--port DIR] [--zip ROM]
    COLOR: -1 = el color de cada sprite (objetos con colour 0xFF, como los jefes)
    nombre=0xTABLA:N  toma las N entradas de una tabla de punteros a animaciones
    nombre=0xANIM     una animacion suelta

Sale: PREFIJO_nombre.png (tira de celdas iguales, pies en feet_x/feet_y),
PREFIJO_anims.json (celda, pies, secuencia [cuadro, ticks]) y PREFIJO_preview.png.
Formato de la ROM: ver tools/rip_arcade_foot.py.
"""
import sys, struct, json
from pathlib import Path
args=[a for a in sys.argv[1:] if not a.startswith('--')]
opts=dict(a[2:].split('=',1) for a in sys.argv[1:] if a.startswith('--'))
PORT=Path(opts.get('port', str(Path.home()/'Downloads/tmnt-port-1.0.5')))
sys.path.insert(0,str(PORT/'tools'))
import tmnt_rom as rom, tmnt_graphics as gfx
from PIL import Image, ImageDraw
sets=rom.load_set(opts.get('zip','G:/mame/roms/tmnt.zip'))
prog=rom.build_program(sets)
spr=gfx.sprites_for_chips(rom.build_sprites(sets), rom.build_proms(sets))
def r8(a): return prog[a]
def r16(a): return struct.unpack('>H',prog[a:a+2])[0]
def s16(a): return struct.unpack('>h',prog[a:a+2])[0]
def r32(a): return struct.unpack('>I',prog[a:a+4])[0]
def rgb555(v): return ((v&31)*255//31, ((v>>5)&31)*255//31, ((v>>10)&31)*255//31)
def sprite_palettes(area):
    listed=r32(r32(0x009F56+4*area)+4*3); count=(r8(0x0095D2+3)+1)*2
    return [[rgb555(r16(r32(listed+4*i)+2*c)) for c in range(16)] for i in range(count)]
W=[1,2,1,2,4,2,4,8]; H=[1,1,2,2,2,4,4,8]
XO=[0,1,4,5,16,17,20,21]; YO=[0,2,8,10,32,34,40,42]
SIZES=0x04716E
cache={}
def pens_of(c):
    if c not in cache: cache[c]=gfx.sprite_pens(spr,c)
    return cache[c]
def frames_of(a):
    out=[]
    if prog[a]==0 and prog[a+1]!=0xFF: return [(a,0)]
    for _ in range(64):
        t=prog[a]
        if t==0: return out
        out.append((a,t)); a+=10+(8 if s16(a+8)>=0 else 0)
    return out
def draw_frame(fa, objcol, pals, canvas, ox, oy):
    last=prog[fa+1]; sp=r32(fa+2)
    px_=canvas.load()
    for i in reversed(range(last+1)):   # (08/11) el primero de la lista queda ARRIBA
        s=sp+8*i
        size_code=prog[s]; code=prog[s+1]; col=prog[s+2]; flips=prog[s+3]; x=s16(s+4); y=s16(s+6)
        sz=(size_code&0xE0)>>5; w=W[sz]; h=H[sz]
        c=((size_code&0x1F)<<8)|code
        attr = col if (objcol<0 or col==0xF) else (objcol | (col & 0x90))
        c |= (attr & 0x10) << 9
        pal=pals[attr & 0x0F]
        fx=bool(flips&0x80); fy=bool(flips&0x40)
        for b,m in ((w>=2,1),(h>=2,2),(w>=4,4),(h>=4,8),(w>=8,0x10),(h>=8,0x20)):
            if b: c&=~m
        X=ox+x; Y=oy-y
        for yy in range(h):
            for xx in range(w):
                cc=c+(XO[w-1-xx] if fx else XO[xx])+(YO[h-1-yy] if fy else YO[yy])
                pens=pens_of(cc)
                for py in range(16):
                    row=pens[py]
                    for pxx in range(16):
                        pen=row[pxx]
                        if pen==0: continue
                        sx=X+xx*16+(15-pxx if fx else pxx); sy=Y+yy*16+(15-py if fy else py)
                        if 0<=sx<canvas.width and 0<=sy<canvas.height:
                            px_[sx,sy]=pal[pen]+(255,)
out=Path(args[0]); prefix=args[1]; area=int(args[2]); colour=int(args[3])
out.mkdir(parents=True, exist_ok=True)
pals=sprite_palettes(area)
jobs=[]
for spec in args[4:]:
    name,addr=spec.split('=')
    if ':' in addr:
        tab,n=addr.split(':'); tab=int(tab,16)
        for i in range(int(n)): jobs.append((f'{name}{i:02d}', r32(tab+4*i)))
    else: jobs.append((name,int(addr,16)))
jf=out/f'{prefix}_anims.json'
info=json.load(open(jf)) if jf.exists() else {}
for name,addr in jobs:
    frs=frames_of(addr)
    imgs=[]; seq=[]; seen={}
    for fa,t in frs:
        key=r32(fa+2)
        if key not in seen:
            c=Image.new('RGBA',(320,320),(0,0,0,0)); draw_frame(fa,colour,pals,c,160,240)
            seen[key]=len(imgs); imgs.append(c)
        seq.append([seen[key],t])
    bb=None
    for c in imgs:
        b=c.getbbox()
        if b: bb=b if bb is None else (min(bb[0],b[0]),min(bb[1],b[1]),max(bb[2],b[2]),max(bb[3],b[3]))
    if bb is None: print(name,'vacia'); continue
    half=(max(160-bb[0], bb[2]-160)+7)//8*8; top=(240-bb[1]+7)//8*8; bot=(max(0,bb[3]-240)+7)//8*8
    cw=2*half; ch=top+bot
    strip=Image.new('RGBA',(cw*len(imgs),ch),(0,0,0,0))
    for i,c in enumerate(imgs): strip.alpha_composite(c.crop((160-half,240-top,160+half,240+bot)),(i*cw,0))
    strip.save(out/f'{prefix}_{name}.png')
    info[name]={'rom_animation':hex(addr),'cell_w':cw,'cell_h':ch,'feet_x':half,'feet_y':top,'frames':len(imgs),
                'sequence_[frame,ticks]':seq,'total_ticks':sum(t for _,t in seq)}
    print(name,hex(addr),len(imgs),'cuadros',cw,'x',ch,'ticks',sum(t for _,t in seq))
json.dump(info,open(jf,'w'),indent=1)
rows=[(n,Image.open(out/f'{prefix}_{n}.png')) for n in info if (out/f'{prefix}_{n}.png').exists()]
Wd=max(s.width for _,s in rows)*2+170; Hd=sum(s.height*2+10 for _,s in rows)
pv=Image.new('RGBA',(Wd,Hd),(40,60,40,255)); d=ImageDraw.Draw(pv); y=0
for n,s in rows:
    d.text((4,y+4),n,fill=(255,255,255,255)); pv.alpha_composite(s.resize((s.width*2,s.height*2),Image.NEAREST),(170,y)); y+=s.height*2+10
pv.save(out/f'{prefix}_preview.png')

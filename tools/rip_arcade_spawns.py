# -*- coding: utf-8 -*-
"""
rip_arcade_spawns.py (08/11) -- listas de spawn de enemigos del arcade, por area.
Lee de la ROM (MAME tmnt.zip + tools/tmnt_rom.py de la decompilacion tmnt-port 1.0.5) las tablas
area_spawn_lists (047 96A), area_spawn_scrolls (047992), area_spawn_starts (0479E2) y
spawn_offsets (053A5E), y volca cada registro de 8 bytes (spawn_record): x (u16, posicion del scroll de spawn que lo dispara),
y (u16, lane), height (u8), flags (u8: bits 0-3 dificultad minima, 4-5 grupo de objetos, 6 = entra
por la derecha), kind (u8), param (u8), tal como los consume spawn_enemies (objects/spawns.c).
Uso: python3 tools/rip_arcade_spawns.py [area ...] [--zip=...] [--port=...]
Salida: res/images/rip_arcade/spawns/area_N.json y un listado por pantalla.
"""
import sys, struct, json
from pathlib import Path
args=[a for a in sys.argv[1:] if not a.startswith('--')]
opts=dict(a[2:].split('=',1) for a in sys.argv[1:] if a.startswith('--'))
PORT=Path(opts.get('port', str(Path.home()/'Downloads/tmnt-port-1.0.5')))
sys.path.insert(0,str(PORT/'tools'))
import tmnt_rom as rom
sets=rom.load_set(opts.get('zip','G:/mame/roms/tmnt.zip'))
prog=rom.build_program(sets)
def r8(a): return prog[a]
def r16(a): return struct.unpack('>H',prog[a:a+2])[0]
def s16(a): return struct.unpack('>h',prog[a:a+2])[0]
def r32(a): return struct.unpack('>I',prog[a:a+4])[0]
OUT=Path(__file__).resolve().parent.parent/'res/images/rip_arcade/spawns'; OUT.mkdir(parents=True,exist_ok=True)
areas=[int(a) for a in args] if args else range(0,9)
for ar in areas:
    lst=r32(0x04796A+ar*4)
    sp=r32(0x047992+ar*8); dr=r32(0x047992+ar*8+4)
    st=(r32(0x0479E2+ar*8), r32(0x0479E2+ar*8+4))
    recs=[]; a=lst
    while r16(a)!=0xFFFF and len(recs)<400:
        # la ROM guarda el registro al reves que el struct: x(u16) y(u16) height flags kind param
        x=s16(a); y=s16(a+2); h=r8(a+4); fl=r8(a+5); kind=r8(a+6); par=r8(a+7)
        mo=0x053A5E+((kind&0x7F)<<2)
        recs.append(dict(addr=hex(a),kind=kind,param=par,diff=fl&15,group=(fl&0x30)>>4,from_right=bool(fl&0x40),
                         flags=fl,height=h,y=y,x=x,margin_y=r16(mo),margin_x=r16(mo+2)))
        a+=8
    info=dict(area=ar,list=hex(lst),speeds=hex(sp),dirs=hex(dr),start_x=st[0]/256,start_y=st[1]/256,
              speeds_is_ram_layer=True,dir_x=(r8(dr) if dr<len(prog) else None),dir_y=(r8(dr+1) if dr<len(prog) else None),records=recs)
    json.dump(info,open(OUT/('area_%d.json'%ar),'w'),indent=1)
    print('AREA',ar,'lista',hex(lst),'scroll de spawn: start x=%.1f y=%.1f'%(info['start_x'],info['start_y']),
          'speeds(RAM)',hex(sp),'dir x=%s y=%s'%(info['dir_x'],info['dir_y']),'registros',len(recs))
    for r in recs:
        print('  x=%5d y=%4d h=%3d kind=%02X par=%02X diff>=%d grp=%d %s margen(y%d,x%d)'%(r['x'],r['y'],r['height'],r['kind'],r['param'],r['diff'],r['group'],'DER' if r['from_right'] else 'izq',r['margin_y'],r['margin_x']))

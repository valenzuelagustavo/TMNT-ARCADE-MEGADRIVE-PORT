# -*- coding: utf-8 -*-
"""
gen_level3_waves.py (08/11) -- oleadas de la cloaca (res/level3_1: waves31) desde la ROM del arcade.
Lee res/images/rip_arcade/spawns/area_3.json (tools/rip_arcade_spawns.py; area 3 = la cloaca) y arma
las oleadas con los registros de spawn del arcade:
  * camara del port = x del registro - 352 (el scroll de spawn arranca en 352; Baxter, x 1276 -> 924).
  * lado: bit 6 de flags SIN poner = entra por la DERECHA (x = x + margen); puesto = por la IZQUIERDA.
  * tipo: 00 morado, 01 espada (blanco), 02 martillo, 03 cuchillo; 17 = ondulacion del agua (de ahi
    salta un morado, 90 cuadros despues, en x = x + 64 - 45); 00 con parametro 05 y altura 128 = el
    morado que baja de los caños; 4F = hueco de Mousers (parametro & 15 = cual hueco).
  * dificultad: un registro sale si la dificultad >= su 'diff' (spawns.c). BASE = la de 1 jugador del
    port (las tiers de jugadores y el Arcade Mode suman soldados con diffWaveExtra).
  * Mousers por hueco = mouser_hole_counts[hueco*8 + dificultad] de la ROM.
Uso: python3 tools/gen_level3_waves.py [--diff=3]   (imprime waves31 para pegar en src/level3_1.c)
"""
import json, sys
from pathlib import Path
opts=dict(a[2:].split('=',1) for a in sys.argv[1:] if a.startswith('--'))
DIFF=int(opts.get('diff',3))
J=json.load(open(Path(__file__).resolve().parent.parent/'res/images/rip_arcade/spawns/area_3.json'))
R=J['records']
HOLE_COUNTS=[[2,2,4,4,5,6,8,8],[3,3,5,7,8,9,9,9],[2,2,5,6,6,6,6,6],[3,3,5,5,7,7,8,8],[3,3,5,5,6,7,7,7]]
NAME={0:'P',1:'WA_',2:'H',3:'KN'}
TYPE={0:'P',1:'SWD',2:'H',3:'KN'}
# (lock, x_min, x_max, [huecos]) -- agrupado por donde queda la camara del port
GROUPS=[(0,0,358,[]),(32,384,390,[]),(160,512,520,[]),(224,576,583,[0]),
        (368,624,720,[1]),(486,0,0,[2]),(576,928,948,[]),(672,1024,1030,[3]),
        (800,1087,1158,[4]),(896,1184,1254,[])]
out=[]
for lock,x0,x1,holes in GROUPS:
    ent=[]
    for r in R:
        if not (x0<=r['x']<=x1) or r['diff']>DIFF: continue
        k=r['kind']; left=bool(r['flags']&0x40)
        if k==0x17:
            wx=min(r['x']+19, lock+300); ent.append(('P','WA',wx))
        elif k==0 and r['param']==5: ent.append(('P','-1' if left else '+1',0))
        elif k in (0,1,2,3): ent.append((TYPE[k],'-1' if left else '+1',0))
    for h in holes: ent.append(('MO',str(HOLE_COUNTS[h][DIFF]),h))
    # ondulaciones muy juntas: separarlas para que no se amontonen
    seen={}
    for i,(t,s,x) in enumerate(ent):
        if s=='WA':
            while any(abs(x-y)<26 for y in seen): x-=26
            seen[x]=1; ent[i]=(t,s,x)
    trig=0 if lock==0 else lock+172
    out.append((trig,lock,ent))
def tn(t): return t
for trig,lock,ent in out:
    ty=', '.join(tn(t) for t,_,_ in ent); sd=', '.join(s if s!='WA' else 'WA' for _,s,_ in ent)
    xs=', '.join(str(x) for _,_,x in ent)
    print('    { %4d, %4d, %d, { %s }, { %s }, { %s } },'%(trig,lock,len(ent),ty,sd,xs))

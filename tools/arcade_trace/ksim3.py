Q=256
def sim(d, raph=False):
    zq=11*Q; vq=-1280; t=0; z=11; kick=None; x=0; carry=0; res=None; n=0
    zhist=[11]
    while True:
        n+=1
        zBefore=z; zqBefore=zq
        zq-=vq; z=zq>>8; t+=1
        if kick:
            vq+=64; vq=min(vq,8*Q)
        elif t>=14:
            vq+=80; vq=min(vq,5*Q)
        if kick:
            carry+=kick['vx']; mx=carry>>4; carry&=15; x+=mx
        if n==d and not kick:
            low=56  # (10/11) Raph usaba 32 (arcade); el port lo igualo a 56
            alto=zBefore>=96; mid=(not alto) and zBefore>=low
            kick=dict(vx=32 if alto else (64 if mid else 40), typ='alta' if alto else ('media' if mid else 'baja'))
            vq=-(Q if (alto or mid) else 960)
            zq=zqBefore-4*Q if zqBefore>5*Q else zqBefore; z=zq>>8
            res=dict(zb=zBefore,typ=kick['typ'],n0=n,x0=x,zmax=z)
        if res: res['zmax']=max(res['zmax'],z)
        if zq<=0: break
        if n>300: break
    res['air']=n-res['n0']; res['dx']=x-res['x0']
    return res
arc={2:(15,'baja',41,34,85),4:(25,'baja',51,36,90),6:(35,'baja',61,38,95),9:(50,'baja',76,41,102.5),12:(65,'media',65.5,30,120),15:(80,'media',77.5,29,116),18:(93.1,'media',90.6,31,124),22:(106.2,'alta',103.8,33,66),26:(114.4,'alta',111.9,34,68),30:(117.5,'alta',115,34,68),36:(113.1,'alta',110.6,34,68),42:(97.2,'alta',94.7,32,64),48:(70.3,'media',67.8,27,108),54:(40.3,'baja',66.3,39,97.5)}
print('d | arcade: zpress type maxh air dx | ours: zpress type maxh air dx')
for d,(zp,ty,mh,air,dx) in arc.items():
    r=sim(d)
    print('%2d | %5.1f %-5s %5.1f %2d %5.1f | %5.1f %-5s %5.1f %2d %5.1f'%(d,zp,ty,mh,air,dx,r['zb'],r['typ'],r['zmax'],r['air'],r['dx']))

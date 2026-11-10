import subprocess,re,sys,os
T0=1700
def run(name, events, end=1960):
    txt="700 press coin1 4\n760 press jump1 4\n"+"\n".join(events)+"\n%d end\n"%end
    open(name+'.txt','w').write(txt)
    out=subprocess.run(['./trace','--assets','assets','--script',name+'.txt'],env=dict(os.environ,TRACE='1'),capture_output=True,text=True).stdout
    rows=[]
    for l in out.splitlines():
        if not l.startswith('T '): continue
        d=dict(re.findall(r'(\w+)=(\S+)',l)); f=int(l.split()[1])
        rows.append(dict(f=f,x=int(d['x'])/256,y=int(d['y'])/256,h=int(d['h'])/256,r=int(d['routine']),s=int(d['state']),js=int(d['js']),fall=int(d['fall']),mt=int(d['mt'])))
    return rows
def analyse(rows, tj=T0+1, tatk=None):
    air=[r for r in rows if r['f']>=tj]
    # landing = first frame after takeoff+3 with h==0
    land=next((r['f'] for r in air if r['f']>tj+3 and r['h']<=0.01),None)
    seg=[r for r in air if land is None or r['f']<=land]
    st=[r for r in seg if r['f']>=tatk] if tatk else seg
    atk_state=None; atk_row=None
    for r in seg:
        if tatk and r['f']>=tatk and r['r']==3: atk_state=r['s']; atk_row=r; break
    return seg,land,atk_state,atk_row
if __name__=='__main__':
    pass

"""Finished DRY kit: art -> [layers][round robin] -> stereo hit. Everything comes from CC0 recordings."""
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from shape import *; import json
rd=lambda p: sf.read(p,always_2d=True)[0]
def un(s,z,mics):                                     # Unruly: mic/rrN/name_vlN_rrN
    def get(v,r):
        out=[]
        for m in mics: 
            p=UN+f'{s}/{m}/rr{r}/{z}_vl{v}_rr{r}.flac'
            if not os.path.exists(p): return None
            out.append(rd(p))
        return out
    n=0
    while glob.glob(UN+f'{s}/{mics[0]}/rr1/{z}_vl{n+1}_rr1.flac'): n+=1
    return n,4,get
def br(d,mics,sub=''):
    fs=[os.path.basename(f) for f in glob.glob(BR+d+'/'+mics[0]+'/*.flac')]; pre=re.sub(r'vl\d+_rr\d+\.flac','',[f for f in fs if re.search(r'vl\d+_rr\d+\.flac',f)][0])
    vs=max(int(re.search(r'vl(\d+)',f).group(1)) for f in fs)
    return vs,4,lambda v,r:[rd(BR+f'{d}/{m}/{pre}vl{v}_rr{r}.flac') for m in mics] if os.path.exists(BR+f'{d}/{mics[0]}/{pre}vl{v}_rr{r}.flac') else None
hp=lambda f:(('hp',f),)
# ring: RT60 per octave 31..16k, None = as recorded.  curve: octave balance 63..8k in dB (free scale)
SN=dict(ring=[None,.30,.46,.52,.50,.46,.43,.40,.34,.28], lo=[-9,-5]+[-14]*6)
KIT={
 'kick':  dict(src=un('k20','kick_clean',('in','out','oh')), g=[0,-3,-9], e=[(),(),hp(60)], p=.76, ring=[None,.42,.32,.30,.28,.26,.24,.22,.2,.2], pk=-1.0, dyn=.9, drive=5),
 'snare': dict(src=un('s14','s14_center',('top','btm','ohl','ohr')), under=(un('s14','s14_rimshot',('top','btm','ohl','ohr')),-1), snap=[0,0,0,1,3,7,10,8,6,2], g=[0,-9,0,0], e=[(),hp(180),hp(90),hp(90)], p=1.25, pk=0, dyn=1.0, drive=5, ring=[None,.25,.42,.55,.50,.46,.43,.40,.34,.28], post=[('pk',182,1.6,3.5),('pk',420,1.6,-3)]),
 'rim':   dict(src=un('s14','s14_rimshot',('top','btm','ohl','ohr')), g=[0,-9,0,0], e=[(),hp(180),hp(90),hp(90)], p=1.25, pk=-.5, dyn=.9, drive=5, ring=[None,.25,.42,.55,.50,.46,.43,.40,.34,.28], post=[('pk',182,1.6,3.5),('pk',420,1.6,-3)]),
 'stick': dict(src=un('s14','s14_sstick',('top','btm','ohl','ohr')), g=[0,-14,0,0], e=[(),hp(180),hp(120),hp(120)], p=.92, ring=[None,.3,.3,.35,.35,.35,.35,.32,.28,.2], pk=-7, dyn=.8, drive=2),
 'hat':   dict(src=un('h14','hh_tight_tip',('cl','ohl','ohr')), g=[0,-4,-4], e=[hp(320)]*3, p=.95, ring=[None,.1,.15,.25,.33,.34,.33,.33,.32,.28], top=-12, pk=-11, dyn=.7, drive=2, pan=.24),
 'hatc':  dict(src=un('h14','hh_closed_shank',('cl','ohl','ohr')), g=[0,-4,-4], e=[hp(320)]*3, p=.95, ring=[None,.1,.15,.25,.36,.38,.38,.36,.34,.3], top=-12, pk=-9.5, dyn=.7, drive=2.5, pan=.24),
 'hato':  dict(src=un('h14','hh_half_shank',('cl','ohl','ohr')), g=[0,-3,-3], e=[hp(320)]*3, p=.95, ring=[None,.1,.2,.4,.9,1.1,1.1,1.0,.85,.6], top=-12, pk=-11, dyn=.7, drive=2.5, pan=.24),
 'hatf':  dict(src=un('h14','hh_footchik',('cl','ohl','ohr')), g=[0,-4,-4], e=[hp(320)]*3, p=.95, ring=[None,.1,.15,.25,.3,.3,.3,.3,.28,.25], top=-12, pk=-14, dyn=.7, drive=1, pan=.3),
 't14':   dict(src=br('tom_14/center',('cl','oh')), g=[0,-5], e=[(),hp(80)], p=1.16, ring=[None,.6,.95,.5,.58,.5,.46,.42,.36,.3], pk=-1.5, dyn=.75, drive=4, pan=.18),
 't15':   dict(src=br('tom_15/center',('cl','oh')), g=[0,-5], e=[(),hp(70)], p=.92, ring=[None,1.0,.95,.62,.56,.5,.46,.42,.36,.3], pk=-1.5, dyn=.75, drive=4, pan=-.16),
 't18':   dict(src=br('tom_18/center',('cl','oh')), g=[0,-6], e=[(),hp(50)], p=.98, ring=[None,.95,.5,.5,.5,.48,.44,.4,.34,.3], pk=-1, dyn=.75, drive=4, pan=-.36),
 'crash': dict(src=br('crash_17/cr',('cl','oh')), g=[-5,0], e=[hp(300),hp(220)], p=.92, ring=[None,.3,.5,1.2,2.2,2.6,2.4,2.0,1.5,1.0], pk=-7.5, dyn=.8, drive=3, pan=.32),
 'ride':  dict(src=br('ride_22/rd',('cl','oh')), g=[-3,0], e=[hp(300),hp(250)], p=.94, ring=[None,.3,.5,1,1.8,2.2,2,1.8,1.3,.9], pk=-11, dyn=.75, drive=2, pan=-.4),
 'bell':  dict(src=br('ride_22/bl',('cl','oh')), g=[-3,0], e=[hp(300),hp(250)], p=.94, ring=[None,.3,.5,1,1.8,2.2,2,1.8,1.3,.9], pk=-9.5, dyn=.75, drive=2, pan=-.4),
 'china': dict(src=br('china_18/cn',('cl','oh')), g=[-5,0], e=[hp(300),hp(220)], p=.9, ring=[None,.3,.5,1,1.4,1.5,1.4,1.2,.9,.6], pk=-8.5, dyn=.8, drive=4, pan=-.28)}
def raw(a,v,r):
    k=KIT[a]; parts=k['src'][2](v,r)
    if parts is None: return None
    if len(parts)>=3 and a!='kick':                    # last two are the left and right overhead
        L,R_=parts[-2][:,0],parts[-1][:,0]; n=min(len(L),len(R_)); parts=parts[:-2]+[np.stack([L[:n],R_[:n]],1)]
    x=mixmics([(p,db(g),e) for p,g,e in zip(parts,k['g'],k['e'])])
    if 'under' in k:
        (n,_,get),g=k['under']; q=get(int(np.clip(round(v*n/k['src'][0]),1,n)),r); L,R_=q[-2][:,0],q[-1][:,0]; m=min(len(L),len(R_)); y=mixmics([(p,db(g2+g-9*(1-v/k['src'][0])),e) for p,g2,e in zip(q[:-2]+[np.stack([L[:m],R_[:m]],1)],k['g'],k['e'])]); n=max(len(x),len(y)); z=np.zeros((n,2)); z[:len(x)]+=x; z[:len(y)]+=y; x=z
    return tune(x,k['p'])
TABLE=json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'dry.json')))
def fit(a): return TABLE[a]['ring'],np.array(TABLE[a]['eq'])
def hitof(a,v,r):
    k=KIT[a]; x=raw(a,v,r)
    if x is None: return None
    h,e=fit(a); g=np.concatenate([[e[0]],e,[e[-1]+k.get('top',-5)]]); bs=ring(split(x),h,k['ring']); y=sum(b*db(q) for b,q in zip(bs,g))
    if 'snap' in k:                                   # more crack in the first moment only
        m=np.abs(y).max(1); on=np.argmax(m>.05*m.max()); t=(np.arange(len(y))-on)/SR; w=np.where(t<0,1,np.exp(-np.maximum(t,0)/.016)); y=sum(b*db(q)*(1+(db(z)-1)*w)[:,None] for b,q,z in zip(bs,g,k['snap']))
    if 'post' in k: y=eq(y,*k['post'])
    m=np.abs(y).max(1); on=np.argmax(m>.02*m.max()); y=y[max(0,on-24):]; y[:12]*=np.linspace(0,1,12)[:,None]
    return bal2(y,k.get('pan',0))
def bal2(x,p): m=x.mean(1,keepdims=True); s=x-m; return pan(m,p*.8)+s*.38     # narrower: weight in the middle
def build(arts=None,rr=4):
    lib={}
    for a in arts or KIT:
        k=KIT[a]; n=k['src'][0]; L=[]
        for v in range(1,n+1): L.append([y for r in range(1,rr+1) if (y:=hitof(a,v,r)) is not None])
        top=np.median([np.abs(y).max() for y in L[-1]]); out=[]
        for v,l in enumerate(L):
            q=[]
            for y in l:
                p=np.abs(y).max(); lv=20*np.log10(p/top); y=y/p*db(lv*k['dyn'])           # dynamics a little tighter than real life
                d=k['drive']; y=tape(y,d); y=y*db(k['pk'])/max(1e-9,1)
                e=np.abs(y).max(1); i=len(e)-np.argmax(e[::-1]>db(-66)); y=y[:min(len(y),i+800)].copy(); f=min(len(y)//3,3000); y[-f:]*=np.linspace(1,0,f)[:,None]**2; q.append(y.astype(np.float32))
            out.append(q)
        lib[a]=out
    return lib
if __name__=='__main__':
    import pickle,time; t=time.time(); lib=build(sys.argv[1:] or None); 
    old=pickle.load(open('out/lib.pkl','rb')) if os.path.exists('out/lib.pkl') and sys.argv[1:] else {}
    old.update(lib); pickle.dump(old,open('out/lib.pkl','wb')); print('%.0fs'%(time.time()-t),{a:(len(l),len(l[0]),round(np.abs(l[-1][0]).max(),2),'%.1fs'%(len(l[-1][0])/SR)) for a,l in lib.items()}, '%.0f MB'%(sum(y.nbytes for l in old.values() for q in l for y in q)/1e6))

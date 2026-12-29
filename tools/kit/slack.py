"""The slack kit: old loose skins nobody has tuned for years. Several drums per stroke, each copy a little out of tune."""
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from shape import *
rd=lambda p: sf.read(p,always_2d=True)[0]
import make as M
U=lambda s,z,m=('top','btm','ohl','ohr'): M.un(s,z,m)
H=lambda z: M.un('h14',z,('cl','ohl','ohr'))
B=lambda d,m: M.br(d,m)
hp=M.hp
# layers: (source, gain, mic gains, mic eqs, pitch).  loose: [(pitch, dB, ms)] copies = lugs that do not agree
HAT=dict(wide=1.0, eq=[-22,-20,-9,-2,-1,+2,+2,+1,-2.5,-6])
KIT={
 'kick': dict(L=[(B('kick_24_nodamp/kick',('kick','oh','sn')),0,[0,-2,-9],[(),hp(45),hp(150)],.93),(B('tom_22/center',('cl','oh')),-4.5,[0,-5],[(),hp(40)],1.0),(U('k20','kick_dirty',('in','out','oh')),-9,[0,-3,-8],[hp(70),hp(70),hp(90)],.85)],
              ring=[None,.42,.50,.40,.34,.3,.28,.26,.22,.2], eq=[-12,-5,+2.5,+1,-1,+5,+10,+12,+8,-3], loose=[(.955,-9,3)], pk=-2, dyn=.95, drive=6, wide=.4, post=[('hp',34),('pk',47,1.4,-4),('pk',84,1.5,2)]),
 'snare':dict(L=[(U('s14','s14_center'),0,[0,-7,0,0],[(),hp(180),hp(80),hp(80)],1.16),(U('s22','s22_center'),-3.5,[0,-7,-1,-1],[(),hp(170),hp(70),hp(70)],1.10),(U('s14','s14_rimshot'),-5,[0,-9,0,0],[hp(150)]+[hp(180)]*3,1.16)],
              ring=[None,.2,.45,.52,.56,.60,.60,.56,.46,.34], eq=[-24,-14,+1,+3.5,+0,+2,+5,+9,+7,-1], loose=[(.962,-9,4),(1.031,-13,7)], snap=[0,0,0,1,3,6,8,6,3,0], pk=0, dyn=1.0, drive=9, wide=.75, post=[('hp',78),('pk',170,1.3,2.5)]),
 'rim':  dict(L=[(U('s14','s14_rimshot'),0,[0,-7,0,0],[(),hp(180),hp(80),hp(80)],1.16),(U('s22','s22_center'),-4,[0,-7,-1,-1],[(),hp(170),hp(70),hp(70)],1.10)],
              ring=[None,.2,.45,.52,.56,.60,.60,.56,.46,.34], eq=[-24,-14,+1,+3.5,0,+1,+4,+7,+6,-1], loose=[(.962,-9,4),(1.031,-13,7)], pk=0, dyn=.9, drive=9, wide=.75, post=[('hp',78),('pk',170,1.3,2.5)]),
 'stick':dict(L=[(U('s14','s14_sstick'),0,[0,-10,0,0],[(),hp(180),hp(110),hp(110)],1.0)], ring=[None,.3,.35,.4,.4,.4,.38,.34,.28,.2], eq=[-12,-6,0,+2,+1,0,0,0,-2,-8], loose=[(.96,-9,4)], pk=-6, dyn=.8, drive=6, wide=.6),
 'hat':  dict(L=[(H('hh_closed_tip'),0,[-7,0,0],[hp(220)]*3,.86),(H('hh_loose_tip'),-7,[-9,0,0],[hp(220)]*3,.82)], ring=[None,.1,.2,.5,.62,.62,.58,.52,.42,.3], loose=[(.93,-8,9)], pk=-9, dyn=.65, drive=7, **HAT),
 'hatc': dict(L=[(H('hh_loose_shank'),0,[-7,0,0],[hp(220)]*3,.84),(H('hh_closed_shank'),-3,[-9,0,0],[hp(220)]*3,.88)], ring=[None,.1,.25,.8,1.15,1.15,1.05,.9,.65,.4], loose=[(.93,-8,9)], pk=-7.5, dyn=.65, drive=8, **HAT),
 'hato': dict(L=[(H('hh_half_shank'),0,[-6,0,0],[hp(220)]*3,.84)], ring=[None,.1,.3,.7,1.2,1.7,1.7,1.5,1.1,.7], loose=[(.94,-7,9)], pk=-7.5, dyn=.65, drive=8, post=[('pk',450,1.1,-7),('pk',540,2,-4)], **HAT),
 'hatf': dict(L=[(H('hh_footchik'),0,[-7,0,0],[hp(220)]*3,.86)], ring=[None,.1,.2,.5,.6,.6,.55,.5,.4,.3], loose=[(.93,-8,9)], pk=-12, dyn=.7, drive=5, **HAT),
 't14':  dict(L=[(B('tom_14/center',('cl','oh','sn')),0,[0,-4,-9],[(),hp(70),hp(180)],1.03)], ring=[None,.6,.95,.6,.55,.5,.46,.42,.36,.3], eq=[-6,-6,0,+2,0,0,+3,+7,+6,-4], loose=[(.957,-6,5)], pk=-1, dyn=.8, drive=7, pan=.16, wide=.7),
 't15':  dict(L=[(B('tom_15/center',('cl','oh','sn')),0,[0,-4,-9],[(),hp(60),hp(180)],.86)], ring=[None,1.0,.9,.6,.55,.5,.46,.42,.36,.3], eq=[-6,0,+1,+3,0,0,+4,+9,+8,-4], loose=[(1.045,-7,5)], pk=-1, dyn=.8, drive=7, pan=-.16, wide=.7),
 't18':  dict(L=[(B('tom_18/center',('cl','oh','sn')),0,[0,-4,-9],[(),hp(45),hp(180)],.90)], ring=[None,1.0,.6,.55,.5,.46,.44,.4,.34,.3], eq=[-3,+1,-1,+4,+3,+2,+5,+9,+8,-4], loose=[(.95,-6,6)], pk=-.5, dyn=.8, drive=7, pan=-.32, wide=.7),
 'crash':dict(L=[(B('crash_17/cr',('cl','oh')),0,[-6,0],[hp(240),hp(200)],.84)], ring=[None,.3,.5,1.4,2.4,2.6,2.3,1.8,1.2,.8], eq=[-14,-12,-6,0,+1,+1,+1,0,-2,-6], loose=[(.95,-7,8)], pk=-7, dyn=.8, drive=7, pan=.22, wide=1.0),
 'ride': dict(L=[(B('ride_22/rd',('cl','oh')),0,[-4,0],[hp(240),hp(200)],.87)], ring=[None,.3,.5,1.2,2.0,2.2,1.9,1.5,1.0,.7], eq=[-14,-12,-6,0,+1,+1,+1,+.5,-1.5,-6], loose=[(.95,-8,8)], pk=-10, dyn=.75, drive=6, pan=-.26, wide=1.0),
 'bell': dict(L=[(B('ride_22/bl',('cl','oh')),0,[-4,0],[hp(240),hp(200)],.87)], ring=[None,.3,.5,1.2,2.0,2.2,1.9,1.5,1.0,.7], eq=[-14,-12,-6,0,0,0,0,-2,-5,-9], loose=[(.96,-9,8)], pk=-9, dyn=.75, drive=6, pan=-.26, wide=1.0),
 'china':dict(L=[(B('china_18/cn',('cl','oh')),0,[-6,0],[hp(220),hp(180)],.82)], ring=[None,.3,.5,1.2,1.6,1.6,1.4,1.1,.8,.5], eq=[-14,-12,-5,0,+1,+1,0,-1,-3,-7], loose=[(.95,-7,8)], pk=-8, dyn=.8, drive=8, pan=-.2, wide=1.0)}
def ring(bs,have,want,start=.012,maxup=18):         # like in shape.py, but a band that has rung out is let go: no hum, no hiss
    out=[]
    for b,h,w in zip(bs,have,want):
        t=np.maximum(0,np.arange(len(b))/SR-start); w=w or .25; g=np.clip((60/h-60/w)*t,-90,maxup)-np.maximum(0,t-1.0*w)*70/(.45*w); out.append(b*db(np.maximum(g,-120))[:,None])
    return out
def onset(x,lv=.03): m=np.abs(x).max(1); return int(np.argmax(m>lv*m.max()))
def lay(src,v,r,g,e,p):
    n,_,get=src; q=get(int(np.clip(v,1,n)),r) or get(int(np.clip(v,1,n)),1)
    if q is None: return None
    if len(q)>=3 and q[-1].shape[1]==1 and q[-2].shape[1]==1 and len(q)==len(g) and len(g) in(3,4) and g[-1]==g[-2]:
        a,b=q[-2][:,0],q[-1][:,0]; m=min(len(a),len(b)); q=q[:-2]+[np.stack([a[:m],b[:m]],1)*1.0]; g=g[:-1]; e=e[:-1]
    x=mixmics([(w,db(z),f) for w,z,f in zip(q,g,e)]); return tune(x,p)
def hitof(a,v,r,cache={}):
    k=KIT[a]; n0=k['L'][0][0][0]; X=[]
    for j,(src,gn,g,e,p) in enumerate(k['L']):
        x=lay(src,round(v*src[0]/n0),(r+j-1)%4+1 if j else r,g,e,p)
        if x is None: return None
        # every layer at the loudness of the first, then its own gain
        t=lay(src,src[0],1,g,e,p) if (a,j) not in cache else None
        if t is not None: cache[(a,j)]=np.abs(t).max()
        X.append(x[max(0,onset(x)-24):]*db(gn)/cache[(a,j)])
    n=max(map(len,X)); y=sum(np.pad(x,((0,n-len(x)),(0,0))) for x in X)
    for p,g,ms in k.get('loose',()):
        z=tune(y,p); d=int(ms*.001*SR); z=np.pad(z,((d,0),(0,0)))[:n]; y=y+np.pad(z,((0,n-len(z)),(0,0)))[:, ::-1]*db(g)      # the copy sits on the other side
    bs=split(y)
    if a not in cache:
        t=split(y) if v==n0 else bs; cache[a]=[rt(b) for b in t]
    bs=ring(bs,cache[a],k['ring'],maxup=18); w=np.ones(len(y))
    if 'snap' in k: t=(np.arange(len(y))-onset(y,.05))/SR; w=np.where(t<0,1,np.exp(-np.maximum(t,0)/.016)); sn=k['snap']
    else: sn=[0]*10
    y=sum(b*db(q)*(1+(db(z)-1)*w)[:,None] for b,q,z in zip(bs,k['eq'],sn))
    if 'post' in k: y=eq(y,*k['post'])
    y=y[max(0,onset(y,.02)-24):]; y[:12]*=np.linspace(0,1,12)[:,None]; m=y.mean(1,keepdims=True); return pan(m,k.get('pan',0)*.8)+(y-m)*k.get('wide',.5)
def build(arts=None,rr=4):
    lib={}
    for a in arts or KIT:
        k=KIT[a]; n=k['L'][0][0][0]; hitof(a,n,1); L=[[y for r in range(1,rr+1) if (y:=hitof(a,v,r)) is not None] for v in range(1,n+1)]; top=np.median([np.abs(y).max() for y in L[-1]]); out=[]
        for l in L:
            q=[]
            for y in l:
                p=np.abs(y).max(); y=tape(y/p*db(20*np.log10(p/top)*k['dyn']),k['drive'])*db(k['pk']); e=np.abs(y).max(1); i=len(e)-np.argmax(e[::-1]>db(-62)); y=y[:min(len(y),i+800,int(5*SR))].copy(); f=min(len(y)//3,4000); y[-f:]*=np.linspace(1,0,f)[:,None]**2; q.append(y.astype(np.float32))
            out.append(q)
        lib[a]=out; print(a,len(out),'x',len(out[-1]),'%.1fs'%(len(out[-1][0])/SR),end=' | ',flush=True)
    return lib
if __name__=='__main__':
    import pickle; f='out/slack.pkl'; old=pickle.load(open(f,'rb')) if os.path.exists(f) and sys.argv[1:] else {}; old.update(build(sys.argv[1:] or None)); pickle.dump(old,open(f,'wb')); print()

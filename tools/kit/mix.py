"""The mixer of the plugin: finished hits -> dark little room -> glue. Same steps the C++ will do."""
import sys,pickle; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from dry import *
rng=np.random.default_rng(34)
MAP={'h_t':'hat','h_c':'hatc','h_h':'hato','h_l':'hatc','h_f':'hatf','rim':'rim'}
SEND={'kick':-13,'snare':0,'rim':0,'stick':-2,'hat':-12,'hatc':-12,'hato':-14,'hatf':-10,'t14':-3,'t15':-3,'t18':-4,'crash':-16,'ride':-16,'bell':-16,'china':-16}
def room_ir(rts=(.42,.5,.5,.46,.40,.33,.26,.18,.12,.08),tilt=(-8,-3,0,0,-2,-5,-9,-14,-20,-26),L=.9):
    from shape import split
    n=int(L*SR); w=rng.normal(size=(n,2)); w[:,1]=.75*w[:,0]+.66*w[:,1]; t=np.arange(n)/SR; bs=split(w); tail=sum(b*(10**(-3*t/r))[:,None]*db(g) for b,r,g in zip(bs,rts,tilt)); tail*=np.clip((t-.006)/.012,0,1)[:,None]
    early=np.zeros((n,2)); 
    for d,a,p in((.0047,.9,-.5),(.0071,-.75,.6),(.0102,.65,.2),(.0139,-.55,-.7),(.0178,.5,.5),(.0231,-.4,-.2),(.0297,.3,.7)): i=int(d*SR); early[i]+=a*np.array([1-max(0,p),1+min(0,p)])
    early=eq(early,('lp',2600),('hp',140)); early/=np.sqrt((early**2).sum()); tail/=np.sqrt((tail**2).sum()); return early*.55+tail
TRIM={'hat':-3,'hatc':-3,'hato':-3.5,'hatf':-2,'crash':-2,'china':-1.5}
def play(lib,ev,dur,room=-17.,dirt=1.,gains=TRIM):
    n=int(dur*SR); dry_=np.zeros((n,2)); snd=np.zeros((n,2)); last={}; evs=sorted(ev); hats=[t for t,k,_ in evs if k.startswith('h_')]
    for t,k,v in evs:
        a=MAP.get(k,k)
        u=v
        L=lib[a]; N=len(L); q=float(np.clip(u,0,1))*(N-1); i=int(np.clip(round(q+rng.uniform(-.3,.3)),0,N-1)); r=[j for j in range(len(L[i])) if j!=last.get((a,i))]; r=int(rng.choice(r)); last[(a,i)]=r
        x=L[i][r]*db((q-i)*1.5+gains.get(a,0)+(-7 if k=='snare' and v<.2 else 0)); s=int(t*SR); e=min(n,s+len(x)); x=x[:e-s].copy()
        if k in('h_h','h_c','h_l','h_t'):
            nx=[h for h in hats if h>t+.02]
            if nx: c=int((nx[0]-t)*SR); f=int(.022*SR); x[c:c+f]*=np.linspace(1,0,len(x[c:c+f]))[:,None]; x[c+f:]=0
        dry_[s:e]+=x; snd[s:e]+=x*db(SEND[a])
    ir=room_ir(); R=np.stack([fftconvolve(snd[:,j],ir[:,j])[:n] for j in(0,1)],1); R=tape(R,3)
    mix=dry_+R*db(room)
    par,_=comp(eq(mix,('hp',70),('lp',5200)),-34,8,.004,.09,12); par=tape(par,8)*db(-15)*dirt          # dirt sits in the body, never in the air
    mix=mix+par; mix,gr=comp(mix,-14,2.2,.012,.10,1.5); mix=tape(eq(mix,('ls',90,.7,1.0)),3+3.5*dirt); return eq(mix,('hp',26),('pk',560,.9,-2.5),('pk',3800,.7,-1.5),('hs',9500,.7,-4),('lp',14000)),gr
def clip(y):
    th=db(-3.5); a=np.abs(y); return np.sign(y)*np.where(a>th,th+(db(-1)-th)*np.tanh((a-th)/(db(-1)-th)),a)
def level(m): return db(-.6)/np.sort(np.abs(m).ravel())[-400]
if __name__=='__main__':
    lib=pickle.load(open('out/lib.pkl','rb')); ev=[tuple(e) for e in __import__('json').load(open('demo.json'))]; m,gr=play(lib,ev,36.5); f=int(1.6*SR); m[-f:]*=(np.cos(np.linspace(0,np.pi,f))[:,None]+1)/2; g=level(m); sf.write('out/BADUMTSSS_dry_kit.wav',clip(m*g),SR,subtype='PCM_24'); np.save('out/gain.npy',g); print('Kompression %.1f dB'%gr,'Pegel %.2f'%g)

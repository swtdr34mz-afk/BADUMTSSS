"""SAG, one per drum. It belongs to the playing: when a stroke lands, how its skin gives way, what it drags down and how it blooms again.
   late   ms behind the beat          lazy   ms more for a soft stroke        drift  ms the hand wanders (slowly, never at random)
   up     semitones too high at the stroke, gone after up_t s        down   semitones it sinks while ringing, over down_t s
   pull   dB this drum takes from the others at a hard stroke        give   how much this drum gives way when others pull
   glue   s the old sound sticks under the next stroke (hats)        bloom  dB it swells after the stroke, over bloom_t s"""
import sys,pickle; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from dry import *
from scipy.ndimage import map_coordinates
import mix
P={
 'kick':  dict(late=4,  lazy=8,  drift=3,  up=2.6, up_t=.040, down=.55, down_t=.28, pull=3.6, give=.15, bloom=1.5, bloom_t=.09),
 'snare': dict(late=17, lazy=20, drift=5,  up=1.1, up_t=.050, down=.85, down_t=.22, pull=3.0, give=.10, bloom=2.5, bloom_t=.08),
 'hat':   dict(late=11, lazy=16, drift=9,  up=0,   up_t=.05,  down=.70, down_t=.30, pull=0,   give=1.0, bloom=2.0, bloom_t=.05, glue=.16),
 'tom':   dict(late=13, lazy=14, drift=6,  up=1.9, up_t=.075, down=1.0, down_t=.40, pull=2.2, give=.25, bloom=2.0, bloom_t=.10),
 'crash': dict(late=9,  lazy=10, drift=6,  up=0,   up_t=.05,  down=.60, down_t=1.1, pull=1.6, give=.80, bloom=4.0, bloom_t=.22),
 'ride':  dict(late=10, lazy=14, drift=8,  up=0,   up_t=.05,  down=.45, down_t=1.0, pull=0,   give=.80, bloom=2.0, bloom_t=.10),
 'china': dict(late=10, lazy=10, drift=6,  up=0,   up_t=.05,  down=.90, down_t=.60, pull=1.8, give=.60, bloom=2.5, bloom_t=.12)}
OWN={'kick':'kick','snare':'snare','rim':'snare','stick':'snare','hat':'hat','hatc':'hat','hato':'hat','hatf':'hat','t14':'tom','t15':'tom','t16':'tom','t18':'tom','crash':'crash','ride':'ride','bell':'ride','china':'china'}
AMOUNT={'kick':.55,'snare':.7,'hat':.8,'tom':.7,'crash':.6,'ride':.6,'china':.6}          # where the knobs stand when you open it
SEND={'kick':-13,'snare':-1,'rim':-1,'stick':-3,'hat':-13,'hatc':-14,'hato':-16,'hatf':-10,'t14':-4,'t15':-4,'t16':-5,'t18':-5,'crash':-18,'ride':-18,'bell':-18,'china':-18}
TRIM={'hat':-1,'hatc':-3,'hato':-1.5,'hatf':-1.5,'crash':-2,'ride':-2,'china':-2}
def bend(x,p,s,v):                                                       # the skin gives way: starts sharp, sinks while it rings
    n=len(x); t=np.arange(n)/SR; st=s*(p['up']*(.35+.65*v)*np.exp(-t/p['up_t'])-p['down']*(1-np.exp(-t/p['down_t']))); pos=np.cumsum(2**(st/12)); pos-=pos[0]; m=pos<n-1
    y=np.stack([map_coordinates(x[:,c],[pos[m]],order=3,mode='nearest') for c in(0,1)],1); b=1+(db(s*p['bloom'])-1)*(1-np.exp(-t[:len(y)]/p['bloom_t'])); return y*b[:,None]/db(s*p['bloom']*.35)
class Hand:                                                              # a slow, stubborn wander
    def __init__(s,seed): s.r=np.random.default_rng(seed); s.x=0.
    def __call__(s): s.x=.86*s.x+.51*s.r.normal(); return float(np.clip(s.x,-2,2))
DULL={'kick':(7000,3400),'snare':(9000,4800),'hat':(8500,4600),'tom':(6500,3600),'crash':(8000,4400),'ride':(8000,4400),'china':(8000,4400)}
ROOM_RT=(.5,.62,.62,.56,.46,.37,.28,.19,.12,.08); ROOM_EQ=(-8,-3,0,0,-2,-5,-10,-16,-23,-30)      # the dark little room: seconds and dB per octave
SMEAR=(900,1500,2300,3300,4600,6200)                                     # all-pass steps: the edge of every stroke runs a little, nothing is doubled
def age_lane(x,o,age):                                                   # worn heads and greasy metal: the top is gone, the body stays
    if not age: return x
    x=eq(x,('lp',DULL[o][age-1],.62)); return eq(x,('pk',1500,.8,1.5*age)) if o in('hat','crash','ride','china') else eq(x,('pk',{'kick':130,'snare':200,'tom':140}[o],.9,.7*age))
def allpass(x,f,q=1.1): w=2*np.pi*f/SR; al=np.sin(w)/(2*q); c=np.cos(w); b=np.array([1-al,-2*c,1+al])/(1+al); return lfilter(b,b[::-1],x,axis=0)
def age_mix(m,age):                                                      # old tape: loud treble gives up first
    for f in SMEAR[:3*age]: m=allpass(m,f)
    return m
def play(lib,ev,dur,amount=AMOUNT,room=-15.5,dirt=1.5,seed=5,off=False,age=1,rts=ROOM_RT,tilt=ROOM_EQ,size=.9):
    n=int(dur*SR); rng=np.random.default_rng(seed); hands={o:Hand(seed+i) for i,o in enumerate(P)}; loose=Hand(99); bus={o:np.zeros((n,2)) for o in P}; snd=np.zeros((n,2)); H=[]; last={}
    for t,k,v in sorted(ev):
        a={'h_t':'hat','h_c':'hatc','h_h':'hato','h_l':'hatc','h_f':'hatf'}.get(k,k); o=OWN[a]; p=P[o]; s=0 if off else amount[o]; d=hands[o]()
        if k in('hat','h_t') and not off: a='hatc' if v+.16*s*loose()>.66 else 'hat'                                 # the foot is lazy too
        late=max(0,s*(p['late']+p['lazy']*(1-v)+p['drift']*d))*.001; H.append((t+late,a,o,s,float(np.clip(v*(1+.10*s*d),0,1))))
    H.sort(); hats=[h[0] for h in H if h[2]=='hat']
    for t,a,o,s,v in H:
        L=lib[a]; N=len(L); q=v*(N-1); i=int(np.clip(round(q+rng.uniform(-.3,.3)),0,N-1)); c=[j for j in range(len(L[i])) if j!=last.get((a,i))]; r=int(rng.choice(c)); last[(a,i)]=r
        ghost=-9 if a=='snare' and v<.2 else 0; x=bend(L[i][r].astype(float),P[o],s,v)*db((q-i)*1.5+TRIM.get(a,0)+ghost); b=int(t*SR); e=min(n,b+len(x)); x=x[:e-b]
        if o=='hat':
            nx=[h for h in hats if h>t+.02]
            if nx:                                                       # the next stroke does not cut this one off, it smears into it
                c=int((nx[0]-t)*SR); g=np.ones(len(x)); T=.02+s*P[o]['glue']; u=np.arange(max(0,len(x)-c))/SR; g[c:]=np.exp(-u/T*2.2); x=x*g[:,None]
        bus[o][b:e]+=x; snd[b:e]+=x*db(SEND[a])
    pull=np.zeros(n)                                                     # what the hard strokes take from the others
    for t,a,o,s,v in H:
        q=P[o]['pull']*s*v**2
        if q>.05: b=int(t*SR); u=np.arange(min(n-b,int(1.2*SR)))/SR; pull[b:b+len(u)]=np.maximum(pull[b:b+len(u)],q*(1-np.exp(-u/.012))*np.exp(-np.maximum(0,u-.045)/.17))
    if not off: bus={o:age_lane(bus[o],o,age) for o in P}
    dry_=sum(bus[o]*db(-pull*P[o]['give']*1.5)[:,None] for o in P)
    ir=mix.room_ir(rts=rts,tilt=tilt,L=size); R=np.stack([fftconvolve(snd[:,j],ir[:,j])[:n] for j in(0,1)],1)*db(-pull*.8)[:,None]; R=tape(R,6)
    if not off: R=eq(R,('lp',(5200,3400,2400)[age]))
    m=dry_+R*db(room); par,_=comp(eq(m,('hp',60),('lp',3800)),-34,8,.004,.12,12); m=m+tape(par,11)*db(-14)*dirt*.8
    m,gr=comp(m,-13,1.8,.018,.16,1); e=0 if off else (0,7,10)[age]; m=age_mix(m,0 if off else age); m=eq(tape(eq(m,('ls',95,.7,.5),('hs',2600,.6,e)),6+2*dirt),('hs',2600,.6,-e)); m=eq(m,('hp',27),('pk',3300,.7,-1),('hs',8000,.7,-2),('lp',13500))
    if not off and age:                                                  # warped like an old tape: slow wow, a little flutter
        t=np.arange(n)/SR; w=np.mean(list(amount.values()))/.7*(0,.5,1)[age]; dl=.004+w*(.0011*np.sin(2*np.pi*.47*t+.8)+.0006*np.sin(2*np.pi*.83*t+2)+.000035*np.sin(2*np.pi*6.3*t)); pos=np.clip(np.arange(n)-dl*SR,0,n-1); m=np.stack([map_coordinates(m[:,c],[pos],order=3) for c in(0,1)],1)
    return m,gr
if __name__=='__main__':
    lib=pickle.load(open('out/slack.pkl','rb')); ev=[tuple(e) for e in __import__('json').load(open('demo.json'))]; m,gr=play(lib,ev,37.); f=int(1.8*SR); m[-f:]*=(np.cos(np.linspace(0,np.pi,f))[:,None]+1)/2; g=mix.level(m)*db(-1.5); np.save('out/gain4.npy',g); sf.write('out/BADUMTSSS_dry_kit.wav',mix.clip(m*g),SR,subtype='PCM_24'); print('Kompression %.1f dB Pegel %.2f'%(gr,g))

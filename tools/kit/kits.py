"""The five kits. DRY is the slack kit itself, the other four are the same idea with other drums, other tunings and other rooms.
   Layers of one stroke are tuned to the same note, so nothing beats or sounds loose."""
import sys,pickle; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import slack; from slack import *; from copy import deepcopy
FS=FR+'karoryfer.frankensnare/Samples/'
def F(d,z='sn'):                                     # Frankensnare: folder/mic/sn_vlN_rrN
    n=max(int(re.search(r'vl(\d+)',f).group(1)) for f in glob.glob(FS+f'{d}/top/{z}_vl*_rr1.flac')); p=lambda m,v,r: FS+f'{d}/{m}/{z}_vl{v}_rr{r}.flac'
    return n,4,lambda v,r: [rd(p(m,v,r)) for m in('top','btm','oh')] if os.path.exists(p('top',v,r)) else None
S3=[(),hp(180),hp(80)]; S4=[(),hp(180),hp(80),hp(80)]; N3=[0,-7,-1]; N4=[0,-7,0,0]
KO=('kick','oh','sn'); KG=[0,-2,-9]; KE=[(),hp(45),hp(150)]; UK=('in','out','oh'); TM=('cl','oh','sn'); TG=[0,-4,-20]
def kit(**over):
    k=deepcopy(slack.KIT)
    for a,o in over.items(): k[a].update(o)
    return k
def tom(d,p,ring,eq,hz=70,**o): return dict(L=[(B(d+'/center',TM),0,TG,[(),hp(hz),hp(180)],p)],ring=ring,eq=eq,**o)
def hats(p,w,ringc,ringl,ringo,eq,drive,kinds=('hh_closed_tip','hh_loose_tip','hh_loose_shank','hh_closed_shank','hh_half_shank')):
    h=lambda z,g,q: (H(z),g,[-7,0,0],[hp(220)]*3,q); c=dict(wide=w,eq=eq)
    return dict(hat=dict(L=[h(kinds[0],0,p*1.0),h(kinds[1],-7,p*.97)],ring=ringc,drive=drive,**c),hatc=dict(L=[h(kinds[2],0,p*.98),h(kinds[3],-3,p)],ring=ringl,drive=drive+1,**c),hato=dict(L=[h(kinds[4],0,p*.98)],ring=ringo,drive=drive+1,**c),hatf=dict(L=[h('hh_footchik',0,p)],**c))
def snares(L,rimL,ring,eq,snap,post,drive,wide=.75): return dict(snare=dict(L=L,ring=ring,eq=eq,snap=snap,post=post,drive=drive,wide=wide),rim=dict(L=rimL,ring=ring,eq=eq,post=post,drive=drive,wide=wide))
KITS={'DRY':slack.KIT}
# HALL: wooden and long, the mids sing, a big dark hall behind it
KITS['HALL']=kit(
 kick=dict(L=[(B('kick_24/kick',KO),0,KG,KE,1.0),(B('tom_22/center',('cl','oh')),-5,[0,-4],[(),hp(40)],1.12)],ring=[None,.42,.5,.55,.55,.5,.48,.42,.36,.3],eq=[-14,-8,+3,+12,+10,+10,+13,+13,+8,-5],wide=.6),
 **snares([(F('14d_basic'),0,N3,S3,.93),(U('s22','s22_center'),-6,N4,S4,1.25)],[(F('13b_rimshot'),0,N3,S3,1.55),(F('14d_basic'),-3,N3,S3,.93)],[None,.2,.4,.62,.98,.9,.78,.64,.5,.36],[-24,-18,0,+4,+1,+1,+2,+4,+3,-5],[0,0,0,1,2,4,6,5,2,0],[('hp',85),('pk',205,1.3,2)],8,.9),
 **hats(.82,1.6,[None,.1,.2,.55,.85,.85,.8,.68,.52,.36],[None,.1,.25,.9,1.5,1.5,1.35,1.15,.8,.5],[None,.1,.3,1.0,2.0,2.6,2.5,2.1,1.5,.9],[-22,-20,-9,0,+1,+3,+2,+.5,-3,-8],7),
 t14=tom('tom_14',1.17,[None,.8,1.3,.8,.95,.85,.72,.6,.48,.36],[-8,-9,+2,-2,+2,+1,+4,+7,+5,-6]),t15=tom('tom_15',1.10,[None,1.2,1.25,.9,.9,.8,.7,.58,.46,.36],[-7,-4,+1,+4.5,+2,+1,+5,+8,+6,-6],60),
 t16=tom('tom_18',1.24,[None,1.2,.95,.9,.9,.8,.68,.56,.44,.34],[-5,-1,0,+5,+3,+2,+6,+8,+6,-6],50),t18=tom('tom_18',1.02,[None,1.2,.95,.9,.85,.78,.66,.54,.42,.34],[-4,-1,-1,+5,+3,+2,+6,+8,+6,-6],45),
 crash=dict(L=[(B('crash_17/cr',('cl','oh')),0,[-6,0],[hp(240),hp(200)],.90)],ring=[None,.3,.5,1.8,3.0,3.3,3.0,2.4,1.6,1.0]),ride=dict(L=[(U('r20','ride_bow',('cl','oh')),0,[-4,0],[hp(240),hp(200)],.90)],ring=[None,.3,.5,1.6,2.8,3.0,2.7,2.1,1.4,.9]),bell=dict(L=[(U('r20','ride_bell',('cl','oh')),0,[-4,0],[hp(240),hp(200)],.90)]))
# DARK: everything as low and as dull as it gets, long bottom
KITS['DARK']=kit(
 kick=dict(L=[(B('kick_24_nodamp/kick',KO),0,KG,KE,.86),(B('tom_22/center',('cl','oh')),-6,[0,-5],[(),hp(36)],.90)],ring=[None,.72,.66,.55,.45,.38,.32,.28,.22,.2],eq=[-11,-4,+4,+4,+3,+5,+8,+8,+3,-8],post=[('hp',30),('pk',52,1.3,+1)]),
 **snares([(F('20_prep'),0,N3,S3,1.0),(U('s14','s14_center'),-3,N4,S4,1.04),(U('s22','s22_center'),-7,N4,S4,.92)],[(U('s14','s14_rimshot'),0,N4,S4,.72),(F('20_prep'),-3,N3,S3,1.0)],[None,.3,.55,.68,.78,.76,.68,.55,.42,.3],[-24,-13,+1,+5,+2,+3,+5,+6,+2,-7],[0,0,0,1,3,5,6,3,0,0],[('hp',68),('pk',151,1.3,2)],9,.7),
 **hats(.74,1.5,[None,.1,.2,.55,.8,.8,.7,.58,.44,.3],[None,.1,.25,.9,1.3,1.3,1.15,.95,.65,.4],[None,.1,.3,.8,1.6,2.0,1.9,1.6,1.1,.7],[-22,-20,-9,+1,+2,+4,+2,-1,-5,-10],8),
 t14=tom('tom_14',.94,[None,.9,1.1,.75,.7,.6,.5,.42,.34,.3],[-6,-8,0,+4,+2,+1,+3,+5,+2,-8]),t15=tom('tom_15',.86,[None,1.2,1.05,.75,.7,.6,.5,.42,.34,.3],[-5,-2,+1,+4.5,+2,+1,+4,+5,+3,-8],55),
 t16=tom('tom_18',.98,[None,1.1,.8,.7,.6,.55,.48,.4,.34,.3],[-3,0,0,+5,+3,+2,+5,+5,+3,-8],45),t18=tom('tom_18',.80,[None,1.2,.8,.7,.6,.55,.48,.4,.34,.3],[-2,0,0,+5,+3,+3,+5,+5,+3,-8],40),
 crash=dict(L=[(B('crash_17/cr',('cl','oh')),0,[-6,0],[hp(220),hp(180)],.72)],ring=[None,.3,.5,1.8,2.8,2.9,2.4,1.8,1.1,.7],eq=[-14,-12,-5,+2,+3,+3,+1,-1,-4,-9]),ride=dict(L=[(B('ride_22/rd',('cl','oh')),0,[-4,0],[hp(220),hp(180)],.76)]),bell=dict(L=[(B('ride_22/bl',('cl','oh')),0,[-4,0],[hp(220),hp(180)],.76)]),china=dict(L=[(B('china_18/cn',('cl','oh')),0,[-6,0],[hp(200),hp(170)],.72)]))
# HARD: short, deep, nailed down; beater and wires stand in front
KITS['HARD']=kit(
 kick=dict(L=[(B('kick_24/kick',KO),0,[0,-6,-14],KE,.78),(U('k20','kick_dirtiest',UK),-6,[0,-4,-10],[hp(60)]*3,.62),(U('k20','kick_clean',UK),-9,[0,-6,-14],[hp(900)]*3,1.0)],ring=[None,.30,.34,.32,.26,.24,.22,.24,.24,.2],eq=[-10,-1,+4,+2,-3,+1,+3,+6,+2,-8],drive=9,wide=.3,post=[('hp',30),('pk',47,1.4,1)]),
 **snares([(U('s14','s14_rimshot'),0,N4,S4,.89),(B('snare_14/trimshot',('top','btm','oh')),-4,N3,S3,1.26),(U('s14','s14_center'),-6,N4,S4,1.33)],[(U('s13','s13_rimshot'),0,N4,S4,.72),(U('s14','s14_rimshot'),-2,N4,S4,.89)],[None,.18,.30,.32,.5,.56,.6,.56,.44,.32],[-24,-18,+3,+8,-1,0,0,+4.5,+3,-6],[0,0,0,2,4,6,7,6,3,0],[('hp',85),('pk',193,1.4,3)],12,.7),
 **hats(.90,1.45,[None,.1,.2,.42,.48,.48,.44,.4,.34,.26],[None,.1,.25,.7,.95,.95,.88,.76,.56,.36],[None,.1,.3,.7,1.3,1.9,1.8,1.5,1.1,.7],[-22,-20,-9,-2,-1,+3,+3,+1.5,-2,-7],11),
 t14=tom('tom_14',1.21,[None,.6,.62,.55,.5,.44,.36,.3,.26,.24],[-8,-9,0,+3,0,+1,+7,+11,+8,-5],drive=10),t15=tom('tom_15',1.19,[None,.8,.6,.52,.48,.42,.35,.3,.26,.24],[-7,-4,+1,+4,0,+1,+7,+11,+8,-5],60,drive=10),
 t16=tom('tom_18',1.42,[None,.8,.5,.48,.45,.4,.34,.28,.26,.24],[-5,-1,+2,+1,+2,+2,+8,+11,+8,-5],50,drive=10),t18=tom('tom_18',1.16,[None,.8,.5,.48,.45,.4,.34,.28,.26,.24],[-4,-1,0,+5,+2,+2,+8,+11,+8,-5],45,drive=10),
 crash=dict(L=[(U('c16','cr_edge',('cl','oh')),0,[-6,0],[hp(240),hp(200)],.82)],ring=[None,.3,.5,1.4,2.2,2.4,2.2,1.8,1.2,.8],eq=[-14,-12,-6,+1,+1,+2,+1.5,+2,+4,-2],drive=10),ride=dict(L=[(U('r20','ride_bow',('cl','oh')),0,[-4,0],[hp(240),hp(200)],.84)]),bell=dict(L=[(U('r20','ride_bell',('cl','oh')),0,[-4,0],[hp(240),hp(200)],.84)]))
# SNAP: small and fast, but still heavy; the body is gone before you know it
KITS['SNAP']=kit(
 kick=dict(L=[(U('k20','kick_clean',UK),0,[0,-3,-12],[(),(),hp(80)],.93),(B('kick_24/kick',KO),-7,[0,-8,-14],KE,1.28)],ring=[None,.32,.32,.36,.3,.28,.24,.22,.22,.2],eq=[-10,-2,+2,+3,+1,+9,+18,+20,+12,-4],drive=6,wide=.35,post=[('hp',36),('pk',80,1.4,1.5)]),
 **snares([(F('14s_basic'),0,N3,S3,.97),(F('14a_rimshot','sr'),-5,N3,S3,.91)],[(F('14a_rimshot','sr'),0,N3,S3,.91),(F('14s_basic'),-4,N3,S3,.97)],[None,.18,.24,.24,.36,.42,.44,.4,.34,.26],[-24,-18,+1,+6,0,-1,+1,+5,+4,-5],[0,0,0,1,3,5,6,6,3,0],[('hp',90),('pk',187,1.3,2.5)],8,.7),
 **hats(.80,1.4,[None,.1,.18,.32,.36,.36,.34,.32,.28,.22],[None,.1,.22,.55,.75,.75,.7,.6,.46,.32],[None,.1,.3,.6,1.0,1.4,1.4,1.2,.9,.6],[-22,-20,-6,+2,-1,+1,+2,+1.5,-1.5,-7],7,('hh_tight_tip','hh_closed_tip','hh_loose_shank','hh_closed_shank','hh_half_shank')),
 t14=tom('tom_14',1.33,[None,.4,.44,.38,.36,.32,.28,.25,.22,.2],[-10,-10,+1,+3,-1,-1,+4,+8,+6,-6]),t15=tom('tom_15',1.28,[None,.45,.44,.38,.36,.32,.28,.25,.22,.2],[-9,-6,+2,+4,0,0,+5,+8,+6,-6],70),
 t16=tom('tom_18',1.58,[None,.5,.42,.36,.34,.32,.28,.25,.22,.2],[-7,-2,+3,+1,+1,+1,+6,+9,+7,-6],60),t18=tom('tom_18',1.36,[None,.5,.42,.36,.34,.32,.28,.25,.22,.2],[-6,0,+2,+1,+1,+1,+6,+9,+7,-6],50),
 crash=dict(L=[(U('c16','cr_edge',('cl','oh')),0,[-6,0],[hp(260),hp(220)],.92)],ring=[None,.3,.4,1.0,1.5,1.7,1.6,1.3,.9,.6],eq=[-14,-12,-6,+1,0,+1.5,+1.5,+2,+4,-2]),ride=dict(L=[(B('ride_22/rd',('cl','oh')),0,[-4,0],[hp(260),hp(220)],.98)],ring=[None,.3,.4,.9,1.4,1.6,1.5,1.2,.8,.6]),bell=dict(L=[(B('ride_22/bl',('cl','oh')),0,[-4,0],[hp(260),hp(220)],.98)],ring=[None,.3,.4,.9,1.4,1.6,1.5,1.2,.8,.6]))
_R=(.5,.62,.62,.56,.46,.37,.28,.19,.12,.08); _T=(-8,-3,0,0,-2,-5,-10,-16,-23,-30)
# what the mixer does differently: room level and length, how sticky the glue, how far the SAG knobs stand open
MIX={'DRY': dict(room=-15.5,rts=_R,tilt=_T,size=.9,dirt=1.5,sag=1.0,gain=0.),
     'HALL':dict(room=-12.0,rts=(.8,1.2,1.4,1.4,1.25,1.0,.7,.45,.28,.15),tilt=(-12,-7,-3,-3,-3,-6,-11,-17,-24,-32),size=2.4,dirt=1.2,sag=1.0,gain=0.),
     'DARK':dict(room=-14.0,rts=tuple(r*1.35 for r in _R),tilt=(-8,-3,0,0,-3,-7,-13,-20,-28,-36),size=1.2,dirt=1.6,sag=1.15,gain=-.2),
     'HARD':dict(room=-14.5,rts=tuple(r*.8 for r in _R),tilt=(-10,-5,-1,0,-1,-3,-7,-13,-20,-28),size=.8,dirt=2.3,sag=.8,gain=1.3),
     'SNAP':dict(room=-18.0,rts=tuple(r*.6 for r in _R),tilt=_T,size=.6,dirt=1.3,sag=.65,gain=1.9)}
def load(n): return pickle.load(open('out/slack.pkl' if n=='DRY' else f'out/{n}.pkl','rb'))
def opts(n):                                         # what play() needs for this kit
    from sag import AMOUNT
    o=dict(MIX[n]); s=o.pop('sag'); o.pop('gain'); o['amount']={k:round(min(1,v*s),3) for k,v in AMOUNT.items()}; return o
def one(job): n,a=job; slack.KIT=KITS[n]; slack.hitof.__defaults__[0].clear(); return n,build([a])
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor
    want=[w for w in sys.argv[1:] if w in KITS] or [k for k in KITS if k!='DRY']; arts=[w for w in sys.argv[1:] if w not in KITS]
    libs={n:(pickle.load(open(f'out/{n}.pkl','rb')) if os.path.exists(f'out/{n}.pkl') and arts else {}) for n in want}
    with ProcessPoolExecutor() as ex:
        for n,l in ex.map(one,[(n,a) for n in want for a in arts or KITS[n]]): libs[n].update(l)
    for n in want: pickle.dump(libs[n],open(f'out/{n}.pkl','wb'))
    print()

"""Preview sounds: one file with all strokes of a kit and a table where each one starts.   preview.py DRY HALL ..."""
import sys,json,pickle; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from sag import *
import kits
NAME=sys.argv[1]; Q=dict(DRY=1,HALL=1.35,DARK=1.25,HARD=.95,SNAP=.8)[NAME]; O=kits.opts(NAME); M_=kits.MIX[NAME]
lib=kits.load(NAME); G0=float(np.load('out/gain4.npy'))*db(M_['gain']); out=[]; idx={}; pos=int(.25*SR); mark=np.zeros((pos,2)); mark[int(.1*SR):int(.1*SR)+8]=.9; out.append(mark)
def put(x):
    global pos
    at=pos/SR; out.append(x); out.append(np.zeros((int(.04*SR),2))); pos+=len(x)+int(.04*SR); return round(at,5),round(len(x)/SR,3)
def add(name,k,vs,dur,rr=2):
    dur=round(dur*Q,3)
    for v in vs:
        for r in range(rr):
            m,_=play(lib,[(.004,k,v)],dur,room=-200,dirt=O['dirt'],off=True,seed=5+r*7+int(v*100)); y=mix.clip(m*G0); f=int(min(.35,dur*.35)*SR); y[-f:]*=((np.cos(np.linspace(0,np.pi,f))+1)/2)[:,None]; idx.setdefault(name,[]).append([round(v,2),*put(y)])
add('kick','kick',(.35,.65,.95),.65); add('snare','snare',(.03,.14,.45,.7,.92),.75); add('rim','rim',(.9,),.8); add('stick','stick',(.8,),.5)
add('hat','h_t',(.3,.55,.8),.55,3); add('hatloose','h_c',(.55,.9),1.1,3); add('hatopen','h_h',(.45,.85),1.5); add('hatfoot','h_f',(.55,),.6)
for t in('t14','t15','t18'): add(t,t,(.4,.88),1.2)
add('crash','crash',(.45,.95),2.2,1); add('ride','ride',(.35,.75),2.0); add('bell','bell',(.8,),2.0,1); add('china','china',(.5,.95),1.6,1)
mix.rng=np.random.default_rng(34); ir=mix.room_ir(rts=O['rts'],tilt=O['tilt'],L=O['size']); pk=np.abs(ir).max(); at,ln=put(ir/pk*.8); ev=__import__('json').load(open('demo.json')); G=10.45
g=[[round(t-G,4),k,round(v,2)] for t,k,v in ev if t>10.3 and t-G<20.868]; x=np.concatenate(out); sf.write(f'../../ui/kit-{NAME.lower()}.wav',x,SR,subtype='PCM_16')
send={'kick':-13,'snare':-1,'rim':-1,'stick':-3,'hat':-13,'hatloose':-14,'hatopen':-16,'hatfoot':-10,'t14':-4,'t15':-4,'t18':-5,'crash':-18,'ride':-18,'bell':-18,'china':-18}
own={'kick':'kick','snare':'snare','hat':'hat','t14':'tom','t15':'tom','t18':'tom','crash':'crash','ride':'ride','china':'china'}
json.dump({'sr':SR,'room':M_['room'],'mark':.1,'hits':idx,'ir':[at,ln,round(pk/.8,4)],'send':send,'age':{'dull':{k:DULL[o] for k,o in own.items()},'smear':SMEAR,'room':[5200,3400,2400],'emph':[0,7,10],'wow':[0,.5,1]},'sag':{k:dict(P[o],amount=O['amount'][o]) for k,o in own.items()},'groove':g,'len':round(8*4*60/92,5)},open(f'../../ui/kit-{NAME.lower()}.json','w'),separators=(',',':')); print('%.1fs'%(len(x)/SR))

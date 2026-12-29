import sys,json,pickle; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import mix; from mix import *
lib=pickle.load(open('out/lib.pkl','rb')); G0=float(np.load('out/gain.npy')); out=[]; idx={}; pos=int(.25*SR); mark=np.zeros((pos,2)); mark[int(.1*SR):int(.1*SR)+8]=.9; out.append(mark)
def put(x):
    global pos
    at=pos/SR; out.append(x); out.append(np.zeros((int(.04*SR),2))); pos+=len(x)+int(.04*SR); return round(at,5),round(len(x)/SR,3)
def add(name,k,vs,dur,rr=2):
    for v in vs:
        for r in range(rr):
            m,_=play(lib,[(.004,k,v)],dur,room=-200); y=clip(m*G0); f=int(min(.35,dur*.35)*SR); y[-f:]*=((np.cos(np.linspace(0,np.pi,f))+1)/2)[:,None]; idx.setdefault(name,[]).append([round(v,2),*put(y)])
add('kick','kick',(.35,.65,.95),.6); add('snare','snare',(.03,.14,.45,.7,.92),.6); add('rim','rim',(.9,),.6); add('stick','stick',(.8,),.5)
add('hat','h_t',(.3,.55,.85),.45); add('hatopen','h_h',(.45,.85),1.0); add('hatfoot','h_f',(.55,),.4)
for t in('t14','t15','t18'): add(t,t,(.4,.88),1.3)
add('crash','crash',(.45,.95),3.4,1); add('ride','ride',(.35,.75),2.4); add('bell','bell',(.8,),2.4,1); add('china','china',(.5,.95),1.8,1)
ir=room_ir(); pk=np.abs(ir).max(); at,ln=put(ir/pk*.8); ev=json.load(open('demo.json')); G=10.45
g=[[round(t-G,4),k,round(v,2)] for t,k,v in ev if t>10.3 and t-G<20.868]; x=np.concatenate(out); sf.write('../../ui/kit.wav',x,SR,subtype='PCM_16')
json.dump({'sr':SR,'mark':.1,'hits':idx,'ir':[at,ln,round(pk/.8,4)],'send':{k:v for k,v in SEND.items()},'groove':g,'len':round(8*4*60/92,5)},open('../../ui/kit.json','w'),separators=(',',':')); print('%.1fs'%(len(x)/SR))

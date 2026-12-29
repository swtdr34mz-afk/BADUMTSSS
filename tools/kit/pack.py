"""Packs a finished kit for the plugin: one OGG per kind of stroke, one table, the room.   pack.py DRY HALL ...
   table:  art layer round start length gain     (samples at 44.1 kHz; the strokes lie in the file at full level, `gain` puts them back)"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from sag import *
import kits
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../res/kits'); os.makedirs(OUT,exist_ok=True); GAP=1200
from concurrent.futures import ProcessPoolExecutor
def pack(n):
    lib=kits.load(n); T=[]; M=kits.MIX[n]
    for a,L in lib.items():
        out=[np.zeros((GAP,2))]; pos=GAP
        for i,l in enumerate(L):
            for r,x in enumerate(l):
                x=np.asarray(x,float); pk=np.abs(x).max(); e=np.sqrt(np.convolve((x**2).mean(1),np.ones(441)/441,'same')); k=np.nonzero(e>e.max()*db(-74))[0]; m=min(len(x),(k[-1] if len(k) else len(x)-1)+441); x=x[:m].copy(); f=min(m//4,1500); x[-f:]*=((np.cos(np.linspace(0,np.pi,f))+1)/2)[:,None]
                g=pk/.89; T.append(f'{a} {i} {r} {pos} {m} {g:.6g}'); out+=[x/g,np.zeros((GAP,2))]; pos+=m+GAP
        y=np.concatenate(out).astype(np.float32); p=f'{OUT}/{n}_{a}.ogg'
        with sf.SoundFile(p,'w',SR,2,format='OGG',subtype='VORBIS',compression_level=.42) as f:
            for j in range(0,len(y),8192): f.write(y[j:j+8192])
    mix.rng=np.random.default_rng(34); ir=mix.room_ir(rts=M['rts'],tilt=M['tilt'],L=M['size']); pk=np.abs(ir).max(); (np.clip(ir/pk,-1,1)*32767).round().astype('<i2').tofile(f'{OUT}/{n}_room.bin'); T.append(f'room 0 0 0 {len(ir)} {pk:.6g}')
    open(f'{OUT}/{n}.txt','w').write('\n'.join(T)+'\n'); return n,sum(os.path.getsize(f'{OUT}/{f}') for f in os.listdir(OUT) if f.startswith(n))/1e6
if __name__=='__main__':
    with ProcessPoolExecutor(2) as ex:
        for n,mb in ex.map(pack,sys.argv[1:] or list(kits.MIX)): print(n,'%.1f MB'%mb)

"""One-shot workshop: free multi-mic recordings in, finished stereo hits out.
   bands -> tuned -> every octave gets its own ring time -> octave EQ -> a little tape."""
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from dry import *
from scipy.signal import resample_poly
from fractions import Fraction
FR='free/'; BR=FR+'karoryfer.big-rusty-drums/Samples/'; UN=FR+'karoryfer.unruly-drums/Samples/'
OC=np.array([31.5,63,125,250,500,1000,2000,4000,8000,16000])
def split(x):                                   # octave bands that add up to exactly the input
    n=len(x); N=int(2**np.ceil(np.log2(n+4096))); X=np.fft.rfft(x,N,axis=0); f=np.maximum(np.fft.rfftfreq(N,1/SR),1); l=np.log2(f/OC[0]); out=[]
    for i in range(len(OC)):
        w=np.clip(1-np.abs(l-i),0,1); w=np.where((i==0)&(l<0),1,w); w=np.where((i==len(OC)-1)&(l>i),1,w); w=.5-.5*np.cos(np.pi*w) ; out.append(np.fft.irfft(X*w[:,None],N,axis=0)[:n])
    return out
def rt(b,lo=-4,hi=-24):
    m=np.sqrt((b**2).mean(1)); k=int(.014*SR); e=np.sqrt(np.convolve(m**2,np.ones(k)/k,'same')+1e-15); e=20*np.log10(e); s=e[:int(.12*SR)].argmax(); d=e[s:]-e[s]
    a=np.argmax(d<lo) if (d<lo).any() else 0; c=np.argmax(d<hi) if (d<hi).any() else len(d)-1; return max(.03,(c-a)/SR*60/(lo-hi))
def tune(x,r):
    if abs(r-1)<.004: return x
    q=Fraction(r).limit_denominator(60); return resample_poly(x,q.denominator,q.numerator,axis=0)    # r>1 = higher and shorter
def ring(bs,have,want,start=.012,maxup=24):
    out=[]
    for b,h,w in zip(bs,have,want):
        if w is None: out.append(b); continue
        t=np.maximum(0,np.arange(len(b))/SR-start); g=np.clip((60/h-60/w)*t,-90,maxup); out.append(b*db(g)[:,None])
    return out
def energy(bs,L=.45): return np.array([10*np.log10((b[:int(L*SR)]**2).sum()+1e-12) for b in bs])
def stereo(x): return np.repeat(x,2,1) if x.shape[1]==1 else x
def mixmics(parts):                              # [(array, gain, (eq bands))]
    n=max(len(p[0]) for p in parts); y=np.zeros((n,2))
    for x,g,e in parts: x=stereo(x); y[:len(x)]+=eq(x,*e)*g
    return y

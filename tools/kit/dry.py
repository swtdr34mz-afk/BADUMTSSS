import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from lib import *
from scipy.signal import lfilter,fftconvolve
SR=44100; rng=np.random.default_rng(7)
def db(x): return 10**(x/20)
# --- filters (RBJ)
def bq(kind,f,q=.707,g=0):
    A=10**(g/40); w=2*np.pi*f/SR; c,s=np.cos(w),np.sin(w); al=s/(2*q)
    if kind=='hp': b=[(1+c)/2,-(1+c),(1+c)/2]; a=[1+al,-2*c,1-al]
    elif kind=='lp': b=[(1-c)/2,1-c,(1-c)/2]; a=[1+al,-2*c,1-al]
    elif kind=='pk': b=[1+al*A,-2*c,1-al*A]; a=[1+al/A,-2*c,1-al/A]
    elif kind=='ls':
        r=2*np.sqrt(A)*al; b=[A*((A+1)-(A-1)*c+r),2*A*((A-1)-(A+1)*c),A*((A+1)-(A-1)*c-r)]; a=[(A+1)+(A-1)*c+r,-2*((A-1)+(A+1)*c),(A+1)+(A-1)*c-r]
    elif kind=='hs':
        r=2*np.sqrt(A)*al; b=[A*((A+1)+(A-1)*c+r),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-r)]; a=[(A+1)-(A-1)*c+r,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-r]
    return np.array(b)/a[0],np.array(a)/a[0]
def eq(x,*bands):
    for b in bands: x=lfilter(*bq(*b),x,axis=0)
    return x
# --- compressor, linked stereo; smooth gain in dB
def comp(x,thr,ratio,att,rel,mk=0,knee=6):
    lv=20*np.log10(np.abs(x).max(1)+1e-7); ov=lv-thr
    gr=np.where(ov<=-knee/2,0,np.where(ov>=knee/2,ov*(1-1/ratio),(ov+knee/2)**2/(2*knee)*(1-1/ratio)))
    a,r=np.exp(-1/(att*SR)),np.exp(-1/(rel*SR)); y=np.empty_like(gr); s=0.
    for i,g in enumerate(gr.tolist()):
        k=a if g>s else r; s=k*s+(1-k)*g; y[i]=s
    return x*db(mk-y)[:,None],y.max()
def tape(x,d):  # soft, slightly uneven, 4x oversampled
    from scipy.signal import resample_poly
    u=resample_poly(x,4,1,axis=0)*db(d); u=np.tanh(u+.06)-np.tanh(.06); return resample_poly(u,1,4,axis=0)*db(-d*.82)
cache={}
def bank(path):
    if path not in cache:
        b={}
        for f in sorted(glob.glob(R+path+'/*.flac')):
            v,r=map(int,re.search(r'vl(\d+)_rr(\d+)',f).groups()); x,_=sf.read(f,always_2d=True); b.setdefault(v,[]).append(x)
        cache[path]=b
    return cache[path]
last={}
def hit(tr,mics,t,vel,gdb=0):
    """tr: bus dict, mics: [(folder,bus)]; vel 0..1. same layer + round robin on every mic"""
    ref=bank(mics[0][0]); n=len(ref); p=1+vel*(n-1); v=int(np.clip(np.floor(p+rng.uniform(0,1)),1,n))
    key=(mics[0][0],v); ch=[r for r in range(len(ref[v])) if r!=last.get(key)]; r=int(rng.choice(ch)); last[key]=r
    g=db((p-v)*2.2+gdb)
    for m,bus in mics:
        b=bank(m); x=b[v][min(r,len(b[v])-1)]
        if x.shape[1]==1: x=np.repeat(x,2,1)
        i=int(t*SR); e=min(len(tr[bus]),i+len(x)); tr[bus][i:e]+=x[:e-i]*g
def pan(x,p): a=(p+1)*np.pi/4; return x*np.array([np.cos(a),np.sin(a)])*np.sqrt(2)

import numpy as np,soundfile as sf,glob,os,re
R='free/karoryfer.big-rusty-drums/Samples/'
def meas(p):
    x,sr=sf.read(p,always_2d=True); m=x.mean(1); pk=np.abs(m).max(); 
    on=np.argmax(np.abs(m)>.1*pk)/sr; h=int(.005*sr); e=np.sqrt(np.convolve(m**2,np.ones(h)/h,'same'))[::h]; k=e.argmax(); d=20*np.log10(e[k:]/e[k]+1e-9)
    t=lambda l:(np.argmax(d<l)*h/sr if (d<l).any() else len(d)*h/sr)
    S=np.abs(np.fft.rfft(m[:sr],sr if len(m)<sr else sr)); f=np.arange(len(S)); lo=S[30:800].argmax()+30
    return dict(sr=sr,ch=x.shape[1],len=len(x)/sr,pk=20*np.log10(pk+1e-9),on=on*1000,t20=t(-20),t40=t(-40),f0=lo,cent=(S*f).sum()/S.sum())

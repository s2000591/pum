import sys, glob, os, numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfiltfilt, hilbert, find_peaks
def load(p):
    fs,x=wavfile.read(p)
    if x.dtype==np.int16: x=x/32768.0
    elif x.dtype==np.int32: x=x/2147483648.0
    elif x.dtype==np.uint8: x=(x-128)/128.0
    if x.ndim>1: x=x.mean(1)
    return fs,x.astype(float)
def env(x,fs,ms=5):
    n=max(1,int(fs*ms/1000)); return np.sqrt(np.convolve(x*x,np.ones(n)/n,'same'))
def decay(x,fs):
    e=env(x,fs,10); pk=e.argmax(); p=e[pk]
    def t(db):
        thr=p*10**(db/20); i=np.where(e[pk:]<thr)[0]
        return (i[0]/fs*1000) if len(i) else float('nan')
    return t(-20),t(-40)
def peaks(x,fs,n=8,lo=20,seg=None):
    if seg: x=x[int(seg[0]*fs):int(seg[1]*fs)]
    N=1<<int(np.ceil(np.log2(max(len(x),1)*4)))
    X=np.abs(np.fft.rfft(x*np.hanning(len(x)),N)); f=np.fft.rfftfreq(N,1/fs)
    db=20*np.log10(X/X.max()+1e-9)
    pk,_=find_peaks(db,height=-40,distance=int(15/(fs/N)),prominence=6)
    pk=[i for i in pk if f[i]>lo]; pk=sorted(pk,key=lambda i:-db[i])[:n]
    return sorted([(round(f[i],1),round(db[i],1)) for i in pk])
def centroid(x,fs):
    X=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/fs); return (X*f).sum()/X.sum()
def bands(x,fs):
    X=np.abs(np.fft.rfft(x))**2; f=np.fft.rfftfreq(len(x),1/fs); t=X.sum()
    ed=[0,100,300,1000,3000,6000,10000,fs/2]
    return [round(10*np.log10(X[(f>=a)&(f<b)].sum()/t+1e-12),1) for a,b in zip(ed[:-1],ed[1:])]
def f0track(x,fs,lo,hi,times):
    sos=butter(4,[lo,hi],'bp',fs=fs,output='sos'); y=sosfiltfilt(sos,x); ph=np.unwrap(np.angle(hilbert(y)))
    fi=np.diff(ph)*fs/2/np.pi; n=int(fs*0.004); fi=np.convolve(fi,np.ones(n)/n,'same')
    return [round(fi[min(int(t*fs),len(fi)-1)],1) if t*fs<len(fi)-n else None for t in times]
if __name__=='__main__':
    for p in sys.argv[1:]:
        fs,x=load(p); d20,d40=decay(x,fs)
        print(f"{os.path.basename(p):14s} len {len(x)/fs*1000:6.0f} pk {20*np.log10(abs(x).max()+1e-9):5.1f} t20 {d20:6.0f} t40 {d40:6.0f} cen {centroid(x,fs):6.0f} bands {bands(x,fs)}")

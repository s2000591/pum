import warnings,glob,os,sys,re,json; warnings.filterwarnings('ignore'); sys.path.insert(0,'/tmp/an'); sys.argv=['x']
from an import *
def onsets(x,fs):
    e=env(x,fs,3); e=e/(e.max()+1e-12); d=np.diff(e,prepend=0); d[d<0]=0
    n=int(0.004*fs); d=np.convolve(d,np.ones(n),'same')
    pk,_=find_peaks(d,height=0.06*d.max(),distance=int(0.045*fs))
    out=[]
    for i in pk:
        j0=max(0,i-int(0.02*fs)); j1=min(len(e),i+int(0.03*fs)); seg=e[j0:j1]; th=seg.min()+0.2*(seg.max()-seg.min())
        out.append(((j0+np.argmax(seg>th))/fs, float(seg.max())))
    return out
def swing(p,bpm):
    fs,x=load(p); step=60/bpm/4; on=onsets(x,fs)
    ev=[];od=[]
    for t,a in on:
        k=round(t/step); d=(t-k*step)
        if abs(d)>0.45*step: continue
        (od if k%2 else ev).append(d)
    if len(od)<5 or len(ev)<4: return None
    return 50+ (np.median(od)-np.median(ev))/step*50, len(od), float(np.std(od)/step*50)
def beatprof(x,fs,bpm,nb=8):
    e=env(x,fs,8); L=int(60/bpm*fs); n=len(e)//L
    if n<2: return None
    m=e[:n*L].reshape(n,L).mean(0); seg=L//nb; v=np.array([m[i*seg:(i+1)*seg].mean() for i in range(nb)]); return v/v.mean()
def swing2(p,bpm):
    """palauttaa (tyyppi '16'|'8'|'-', svengi%, selitysosuus, n)"""
    fs,x=load(p); q=60/bpm; on=onsets(x,fs)
    if len(on)<8: return None
    ph=np.array([(t%q)/q for t,a in on]); w=np.array([a for t,a in on]); w=w/w.sum()
    def score(pos,sig=0.014):
        d=np.abs(ph[:,None]-np.array(pos)[None,:]); d=np.minimum(d,1-d).min(1)
        return float((w*np.exp(-0.5*(d/sig)**2)).sum())
    best=('-',50.0,score([0,0.25,0.5,0.75]))
    s0=best[2]
    for s in np.arange(51,76,0.5):
        sc=score([0,s/200,0.5,0.5+s/200])
        if sc>best[2]+0.02: best=('16',float(s),sc)
    for r in np.arange(54,76,0.5):
        sc=score([0,r/100, r/200, r/100+(1-r/100)/2])
        if sc>best[2]+0.04: best=('8',float(r),sc)
    # onko parittomia 16-osia / takapotkuja ylipäätään
    odd=np.abs(ph-0.25); odd=((odd<0.14)|(np.abs(ph-0.75)<0.14)|(np.abs(ph-0.62)<0.1)).sum()
    return best[0],best[1],best[2],s0,int(odd),len(on)

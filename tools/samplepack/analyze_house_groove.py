import warnings,glob,os,sys,re,collections,json; warnings.filterwarnings('ignore'); sys.path.insert(0,'/tmp/an'); sys.argv=['x']
from an import *
BPM=127.0; STEP=60/BPM/4
def onsets(x,fs):
    # spektrivuo-tyyppinen: verhon nousu 3 ms ikkunalla
    e=env(x,fs,3); e=e/(e.max()+1e-12); d=np.diff(e,prepend=0); d[d<0]=0
    n=int(0.004*fs); d=np.convolve(d,np.ones(n),'same')
    pk,_=find_peaks(d,height=0.08*d.max(),distance=int(0.05*fs))
    out=[]
    for i in pk:
        # tarkka alku: kohta jossa verho ylittää 20 % paikallisesta huipusta
        j0=max(0,i-int(0.02*fs)); j1=min(len(e),i+int(0.03*fs)); seg=e[j0:j1]; th=seg.min()+0.2*(seg.max()-seg.min())
        k=np.argmax(seg>th); out.append(((j0+k)/fs, seg.max()))
    return out
res=[]
for p in sorted(glob.glob('individual-parts/*/*.wav')):
    fs,x=load(p); on=onsets(x,fs)
    if len(on)<3: continue
    cen=centroid(x,fs)
    devs=[]
    for t,a in on:
        k=round(t/STEP); devs.append((k%16, (t-k*STEP)*1000, a))
    res.append({'f':os.path.basename(p),'cen':float(cen),'n':len(on),'devs':devs})
json.dump(res,open('parts.json','w'))
# luokittelu: backbeat-osat (iskut pääosin 4 ja 12), kick (0,4,8,12, matala), hatit (korkea)
allodd=[];alleven=[];bb=[];kick=[]
swing_per=[]
for r in res:
    ks=[d[0] for d in r['devs']]
    odd=[d[1] for d in r['devs'] if d[0]%2==1]; even=[d[1] for d in r['devs'] if d[0]%2==0]
    ref=np.median(even) if even else 0
    if len(odd)>=4 and len(even)>=4: swing_per.append((np.median(odd)-ref, r['f'], r['cen'], len(odd)))
    frac_bb=sum(1 for k in ks if k in (4,12))/len(ks)
    frac_q=sum(1 for k in ks if k%4==0)/len(ks)
    if frac_bb>0.7 and r['cen']>600: bb.append((np.median([d[1] for d in r['devs'] if d[0] in (4,12)]), r['f'], r['cen']))
    if frac_q>0.8 and r['cen']<300: kick.append((np.median([d[1] for d in r['devs']]), r['f']))
sw=np.array([s[0] for s in swing_per])
print('parts with 16th offbeats:',len(sw)); print('offbeat-16th delay vs even (ms): percentiles 10/25/50/75/90',np.round(np.percentile(sw,[10,25,50,75,90]),1))
print('as swing % (delay/step*100 -> 50%=straight):',np.round(50+np.percentile(sw,[10,25,50,75,90])/STEP/1000*50,1))
h=np.histogram(sw,bins=[-30,-10,-4,4,10,20,30,45,70])[0]; print('hist bins ms [-30,-10,-4,4,10,20,30,45,70]:',h)
print('kick parts:',len(kick),'median onset dev ms',np.round(np.median([k[0] for k in kick]),1) if kick else None)
print('backbeat (clap/snare) parts:',len(bb)); 
for b in sorted(bb): print('   %6.1f ms  cen %5.0f  %s'%b)

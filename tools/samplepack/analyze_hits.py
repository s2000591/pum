# Rumpupaketin iskujen mittaus: kategoria nimestä, pituudet (-20/-60 dB), painopiste, kaistan yläraja, ksamp-analyysi
# (perussävel, jakokohta), clapin purskeet. Käyttö:
#   g++ -O2 -std=c++17 -I ../../lib/kirjasto/include ksa.cpp -o ksa
#   python3 -I analyze_hits.py "<paketti>/Hits" tulos.json
import sys, os, glob, subprocess, json, re
import numpy as np
R=sys.argv[1] if len(sys.argv) > 1 else 'Hits'; fs=int(os.environ.get("FS","44100"))   # hakemisto: <kone>/<ääni>.wav (EI repoon)
def load(p):
    raw=subprocess.run(['ffmpeg','-v','error','-i',p,'-f','f32le','-ac','1','-'],capture_output=True).stdout
    return np.frombuffer(raw,np.float32).astype(float)
CATS=[('clap','clap'),('openhat','open hat|openhat|open_hat'),('pedal','pedal'),('closedhat','closed hat|closedhat'),('cymbal','crash|cymbal|ride|splash'),
      ('kick','kick'),('snare','snare'),('tom','tom|timp'),('rim','rim'),('cowbell','cowbell|bell'),('conga','conga|bongo|timbale'),
      ('shaker','shaker|tamb'),('metallic','metalic|metallic'),('hat','hat'),('wood','block|clave|dit|snap|pop|bottle|glass|pipe|metal'),('other','')]
def cat(n):
    n=n.lower()
    for c,pat in CATS:
        if pat=='' or re.search(pat,n): return c
def envdb(x,w):
    n=len(x)//w; e=np.sqrt(np.mean(x[:n*w].reshape(n,w)**2,1)); return 20*np.log10(e+1e-9)
def zc_hz(x,a,b):
    s=x[int(a*fs):int(b*fs)]
    if len(s)<10: return 0
    z=np.where((s[:-1]<0)&(s[1:]>=0))[0]
    return fs*(len(z)-1)/(z[-1]-z[0]) if len(z)>2 else 0
out=[]
for p in sorted(glob.glob(R+'/*/*.wav')):
    m=p.split('/')[-2]; n=os.path.basename(p)[:-4]; x=load(p)
    i0=np.argmax(np.abs(x)>0.02*np.abs(x).max()); x=x[max(0,i0-5):]
    pk=np.abs(x).max(); x=x/pk
    e=envdb(x,44); ip=int(np.argmax(e))
    def tdrop(db):
        j=np.where(e[ip:]<e[ip]-db)[0]; return (ip+j[0])*1.0 if len(j) else len(e)*1.0
    t20,t40,t60=tdrop(20),tdrop(40),tdrop(60)
    seg=x[:min(len(x),int(0.15*fs))]; S=np.abs(np.fft.rfft(seg*np.hanning(len(seg))))**2; f=np.fft.rfftfreq(len(seg),1/fs)
    cen=float((f*S).sum()/S.sum())
    Sd=10*np.log10(S/S.max()+1e-20); 
    # kaistan yläraja: korkein taajuus, jonka 1/3-oktaavin energia on yli -50 dB huipusta
    top=0
    for c in [500*2**(k/3) for k in range(0,30)]:
        if c>21000: break
        b=(f>=c*2**(-1/6))&(f<c*2**(1/6))
        if b.any() and 10*np.log10(S[b].mean()/S.max()+1e-20)>-50: top=c
    x.astype(np.float32).tofile('/tmp/samplepack_t.f32')
    r=subprocess.run([os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ksa'),'/tmp/samplepack_t.f32',str(fs)],capture_output=True,text=True).stdout.split()
    root,split=float(r[0]),float(r[1])
    # kick: sävel lp-suodatetusta
    kp=None
    if cat(n) in ('kick','tom','conga'):
        from scipy.signal import hilbert, butter, sosfiltfilt
        lo, hi = (25, 300) if cat(n) == 'kick' else (40, 1500)
        y=sosfiltfilt(butter(4,[lo,hi],'bp',fs=fs,output='sos'),x); an=hilbert(y)
        fi=np.diff(np.unwrap(np.angle(an)))*fs/(2*np.pi); en=np.abs(an)
        def g(ms):
            i=int(ms*fs/1000); s_=slice(i,i+int(0.004*fs))
            return round(float(np.median(fi[s_]))) if len(fi[s_]) and en[s_].mean()>en.max()*0.05 else 0
        kp=[g(ms) for ms in (2,10,30,80,150)]
    # clap: purskeet 0-70 ms (0,5 ms verho, huiput yli -12 dB)
    bursts=None
    if cat(n)=='clap':
        ee=envdb(x[:int(0.08*fs)],22); from scipy.signal import find_peaks
        pk2,_=find_peaks(ee,prominence=3,height=ee.max()-14,distance=8)
        bursts=[round(v*0.5,1) for v in pk2]
    out.append(dict(machine=m,name=n,cat=cat(n),len=round(t60),t20=round(t20),t40=round(t40),cen=round(cen),top=round(top),root=round(root,1),split=round(split,1),kp=kp,bursts=bursts))
json.dump(out,open(sys.argv[2] if len(sys.argv) > 2 else 'hits.json','w'),indent=0)
print(len(out))

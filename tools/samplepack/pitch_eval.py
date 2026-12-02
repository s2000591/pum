# ksamp::analyze-sävelen arviointi rumpupaketilla: vertaa loppu- ja alkusäveltä Hilbert-referenssiin
# (kaistanpäästö 25-300 Hz kickeille, 40-1500 Hz muille; alku 3-10 ms, loppu 40 ms ennen -30 dB:n kohtaa).
#   python3 pitch_eval.py <Hits-kansio> <hits.json analyze_hits.py:ltä> <ksa> <tulos.json>; tiivistelmä: pitch_sum.py tulos.json
import json, subprocess, numpy as np, glob, os, sys
from scipy.signal import hilbert, butter, sosfiltfilt
R=sys.argv[1]; fs=44100
H={ (h['machine'],h['name']):h for h in json.load(open(sys.argv[2]))}
def load(p):
    raw=subprocess.run(['ffmpeg','-v','error','-i',p,'-f','f32le','-ac','1','-'],capture_output=True).stdout
    return np.frombuffer(raw,np.float32).astype(float)
out=[]
for p in sorted(glob.glob(R+'/*/*.wav')):
    m=p.split('/')[-2]; n=os.path.basename(p)[:-4]; h=H[(m,n)]; x=load(p)
    x=x/np.abs(x).max(); x.astype(np.float32).tofile('/tmp/samplepack_ev.f32')
    r=subprocess.run([sys.argv[3],'/tmp/samplepack_ev.f32',str(fs)],capture_output=True,text=True).stdout.split()
    root,split,_,st,gl,ton,sf=map(float,r)
    ref=None
    if h['cat'] in ('kick','tom','conga','cowbell'):
        lo,hi=(25,300) if h['cat']=='kick' else (40,1500)
        y=sosfiltfilt(butter(4,[lo,hi],'band',fs=fs,output='sos'),x)
        a=hilbert(y); f=np.diff(np.unwrap(np.angle(a)))*fs/2/np.pi; env=np.abs(a)
        w=441; e=np.array([env[i:i+w].mean() for i in range(0,len(env)-w,w)]); ip=e.argmax()
        j=np.where(e[ip:]<e[ip]*0.0316)[0]; te=(ip+j[0])*10 if len(j) else len(e)*10; te=min(te,600)
        def med(a0,b0):
            s=f[int(a0*fs/1000):int(b0*fs/1000)]; return float(np.median(s)) if len(s) else 0
        ref=(med(3,10), med(max(5,te-40),te))
    out.append(dict(m=m,n=n,cat=h['cat'],root=root,split=split,st=st,gl=gl,ton=ton,sf=int(sf),ref=ref,old=h['root'],oldsplit=h['split']))
json.dump(out,open(sys.argv[4],'w'))

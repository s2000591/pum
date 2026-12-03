# Iskujen syvempi mittaus (täydentää analyze_hits.py:tä): stereoleveys, isku (attack, transientin osuus), kirkkauden
# kulku ajassa, verhon muoto (t40 / t20), huippukerroin, kickin sävelverhon sovitus ja särö, virvelin runko / matto,
# hatin metallisuus (spektrin tasaisuus), aaltomuodon epäsymmetria. Käyttö:
#   python3 -I analyze_deep.py tulos.json nimi=hakemisto [nimi=hakemisto ...]
import sys, os, subprocess, json, re
import numpy as np
fs = 44100
CATS = [('clap', 'clap'), ('openhat', 'open ?hat|openhat|open_hat|ohh|hh_?o|hat_?open'), ('closedhat', 'closed ?hat|closedhat|chh|hh_?c|hat_?closed'),
        ('cymbal', 'crash|cymbal|ride|splash'), ('kick', 'kick|bd|bass ?drum'), ('snare', 'snare|sd_|snr'), ('tom', 'tom|timp'),
        ('rim', 'rim'), ('hat', 'hat|hh'), ('perc', 'perc|conga|bongo|shaker|tamb|cowbell|clave|block'), ('other', '')]
def cat(path):
    n = path.lower()
    base = os.path.basename(n)
    for c, pat in CATS:
        if pat == '' or re.search(pat, base): return c
    return 'other'
def cat2(path):
    c = cat(path)
    if c != 'other': return c
    d = os.path.dirname(path).lower()
    for c, pat in CATS:
        if pat and re.search(pat, os.path.basename(d)): return c
    return 'other'
def load(p):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-f', 'f32le', '-ac', '2', '-ar', str(fs), '-'], capture_output=True).stdout
    x = np.frombuffer(raw, np.float32).astype(float)
    return x.reshape(-1, 2) if len(x) >= 2 else np.zeros((0, 2))
def rms(x): return float(np.sqrt(np.mean(x ** 2) + 1e-20))
def centroid(x):
    if len(x) < 64: return 0.0
    X = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / fs)
    return float((X * f).sum() / (X.sum() + 1e-20))
def flatness(x, lo, hi):
    X = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / fs)
    b = X[(f >= lo) & (f <= hi)]
    if len(b) < 16: return None
    # tasoitus 1/6 oktaavin tasolle ei tarvita: kohinalla ~0.56 (Hann + |X|^2), metallisilla huipuilla selvästi alle
    return float(np.exp(np.mean(np.log(b + 1e-20))) / (np.mean(b) + 1e-20))
def env(x, w=32):
    n = len(x) // w
    return np.sqrt(np.mean(x[:n * w].reshape(n, w) ** 2, 1) + 1e-20), w
def tdb(e, w, db):
    le = 20 * np.log10(e / e.max()); ip = int(np.argmax(le))
    idx = np.where(le[ip:] < -db)[0]
    return float((idx[0] if len(idx) else len(le) - ip) * w * 1000 / fs)
def pitch_track(x, t0, t1, hop=0.004):
    # nollanylitysjakso alipäästetystä signaalista (kick): palauttaa (t ms, Hz)
    from scipy.signal import butter, sosfiltfilt
    y = sosfiltfilt(butter(4, 400, 'lowpass', fs=fs, output='sos'), x)
    z = np.where((y[:-1] < 0) & (y[1:] >= 0))[0]
    if len(z) < 4: return []
    zt = (z + y[z] / (y[z] - y[z + 1] + 1e-20)) / fs
    return [((zt[i] + zt[i + 1]) / 2 * 1000, 1 / (zt[i + 1] - zt[i])) for i in range(len(zt) - 1) if t0 <= zt[i] * 1000 <= t1 and 20 < 1 / (zt[i + 1] - zt[i]) < 800]
def harm(x, f0):
    # harmonisten tasot (dB perussäveleen) ikkunasta
    if f0 <= 0 or len(x) < 1024: return None
    X = np.abs(np.fft.rfft(x * np.hanning(len(x)), 1 << 16)); f = np.fft.rfftfreq(1 << 16, 1 / fs)
    def pk(h):
        m = (f > h * f0 * 0.93) & (f < h * f0 * 1.07); return X[m].max() if m.any() else 1e-20
    b = pk(1)
    return [round(float(20 * np.log10(pk(h) / b + 1e-12)), 1) for h in (2, 3, 4, 5)]
def analyze(p, pack='', forcecat=None):
    st = load(p)
    if len(st) < 400: return None
    m = st.mean(1)
    pk0 = np.abs(st).max()
    if pk0 < 1e-4: return None
    i0 = int(np.argmax(np.abs(m) > 0.02 * np.abs(m).max())); i0 = max(0, i0 - 8)
    st = st[i0:]; m = m[i0:] / (np.abs(m[i0:]).max() + 1e-20)
    if len(m) / fs > 6.0 or len(m) < 400: return None
    e, w = env(m)
    ipk = int(np.argmax(e)) * w
    r = {'pack': pack, 'group': os.path.basename(os.path.dirname(p)), 'name': os.path.basename(p)[:-4], 'cat': forcecat or cat2(p)}
    r['peak_dbfs'] = round(float(20 * np.log10(pk0)), 1)
    r['crest_db'] = round(float(20 * np.log10(1.0 / rms(m[:max(1, int(tdb(e, w, 40) / 1000 * fs))]))), 1)
    r['attack_ms'] = round(ipk * 1000 / fs, 2)                       # alusta verhon huippuun
    r['t20'] = round(tdb(e, w, 20), 1); r['t40'] = round(tdb(e, w, 40), 1); r['t60'] = round(tdb(e, w, 60), 1)
    r['shape'] = round(r['t40'] / max(1.0, r['t20']), 2)             # 2 = puhdas eksponentti, > 2 pitkä häntä, < 2 portitettu
    n5 = int(0.005 * fs)
    r['trans_pct'] = round(100 * float((m[:n5] ** 2).sum() / ((m ** 2).sum() + 1e-20)), 1)   # 5 ms:n osuus energiasta
    r['cen_0_5'] = round(centroid(m[:n5 * 1]), 0); r['cen_20_60'] = round(centroid(m[int(.02 * fs):int(.06 * fs)]), 0)
    r['cen_100_200'] = round(centroid(m[int(.1 * fs):int(.2 * fs)]), 0)
    mid, side = (st[:, 0] + st[:, 1]) / 2, (st[:, 0] - st[:, 1]) / 2
    r['width_db'] = round(float(20 * np.log10(rms(side) / rms(mid))), 1) if rms(mid) > 1e-9 else None
    na = int(.02 * fs)
    if len(mid) > 3 * na: r['width_att_db'] = round(float(20 * np.log10(rms(side[:na]) / rms(mid[:na]))), 1); r['width_tail_db'] = round(float(20 * np.log10(rms(side[na:]) / rms(mid[na:]))), 1)
    r['asym'] = round(float(m.max() / (-m.min() + 1e-9)), 2)        # > 1: positiivinen huippu suurempi
    if r['cat'] == 'kick':
        tr = pitch_track(m, 0, 400)
        if len(tr) >= 5:
            t = np.array([a for a, _ in tr]); f = np.array([b for _, b in tr])
            fend = float(np.median(f[t > 0.6 * t.max()])) if (t > 0.6 * t.max()).any() else float(f[-1])
            r['f_end'] = round(fend, 1); r['f_start'] = round(float(f[:2].max()), 1)
            d = f - fend; ok = d > 0.05 * max(1e-9, d.max())
            if ok.sum() >= 3 and d.max() > 3:
                A = np.polyfit(t[ok], np.log(d[ok]), 1)
                r['pitch_tau_ms'] = round(float(-1 / A[0]), 1) if A[0] < 0 else None
                # sovitteen laatu: yksi eksponentti vai kaksi vaihetta
                res = np.log(d[ok]) - np.polyval(A, t[ok]); r['pitch_fit_rms'] = round(float(np.sqrt(np.mean(res ** 2))), 2)
            # harmoniset vasta, kun sävel on asettunut (alle 4 % loppusävelestä): muuten pyyhkäisy vuotaa 2. harmonisen
            # kaistalle. Ikkuna 4096 näytettä; jos taso on jo yli 30 dB alle huipun, ei mitata.
            st_ = t[np.abs(f / fend - 1) < 0.04]
            if len(st_):
                i_s = int(st_[0] / 1000 * fs); seg = m[i_s:i_s + 4096]
                r['harm_at_ms'] = round(float(st_[0]), 0)
                r['harm'] = harm(seg, fend) if len(seg) == 4096 and rms(seg) > 0.03 else None
            from scipy.signal import butter, sosfilt
            hi = sosfilt(butter(4, 1500, 'highpass', fs=fs, output='sos'), m)
            r['click_db'] = round(float(20 * np.log10(np.abs(hi[:n5 * 2]).max() + 1e-9)), 1)      # iskun yläpään huippu rungon huippuun
            r['click_ms'] = round(tdb(*env(hi, 16), 20), 1)
    if r['cat'] in ('snare', 'clap'):
        from scipy.signal import butter, sosfilt
        lo = sosfilt(butter(4, [120, 400], 'bandpass', fs=fs, output='sos'), m); hi = sosfilt(butter(4, 2000, 'highpass', fs=fs, output='sos'), m)
        r['body_wire_db'] = round(float(20 * np.log10(rms(lo) / rms(hi))), 1)
        r['body_t20'] = round(tdb(*env(lo), 20), 1); r['wire_t20'] = round(tdb(*env(hi), 20), 1)
    if r['cat'] in ('closedhat', 'openhat', 'hat', 'cymbal'):
        seg = m[int(.005 * fs):int(.005 * fs) + 4096]
        if len(seg) == 4096:
            r['flat'] = flatness(seg, 3000, 16000)
            X = np.abs(np.fft.rfft(seg * np.hanning(4096))) ** 2; f = np.fft.rfftfreq(4096, 1 / fs); c = np.cumsum(X) / X.sum()
            r['roll5'] = round(float(f[np.searchsorted(c, 0.05)]), 0); r['roll95'] = round(float(f[np.searchsorted(c, 0.95)]), 0)
    return r

if __name__ == '__main__':
    out = []
    for arg in sys.argv[2:]:
        pack, root = arg.split('=', 1)
        files = []
        for dp, _, fn in os.walk(root):
            files += [os.path.join(dp, f) for f in fn if f.lower().endswith(('.wav', '.aif', '.aiff', '.flac'))]
        for p in sorted(files):
            r = analyze(p, pack)
            if r: out.append(r)
    json.dump(out, open(sys.argv[1], 'w'))
    print(len(out), 'iskua')

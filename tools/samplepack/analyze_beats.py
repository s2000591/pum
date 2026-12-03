# Rumpuloopin (break) analyysi: iskut, luokitus (kick / snare / hat) kaistaenergiasta, 16-osaruudukko, mikroajoitus
# ja voimakkuus (haamuiskut). Tempo tiedostonimestä "(170BPM)". Käyttö:
#   python3 -I analyze_beats.py "<paketti>/Beats" tulos.json
import sys, os, glob, subprocess, json, re
import numpy as np
from scipy.signal import butter, sosfilt
fs = 44100
def load(p):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-f', 'f32le', '-ac', '1', '-ar', str(fs), '-'], capture_output=True).stdout
    return np.frombuffer(raw, np.float32).astype(float)
def band(x, lo, hi):
    if lo <= 0: sos = butter(4, hi, 'lowpass', fs=fs, output='sos')
    elif hi <= 0: sos = butter(4, lo, 'highpass', fs=fs, output='sos')
    else: sos = butter(4, [lo, hi], 'bandpass', fs=fs, output='sos')
    return sosfilt(sos, x)
H = 128   # ~2,9 ms
def env(x):
    n = len(x) // H
    return np.sqrt(np.mean(x[:n * H].reshape(n, H) ** 2, 1))
def onsets(e, thr):
    # nousu: log-energian kasvu, paikallinen huippu, vähintään 40 ms väli
    le = 20 * np.log10(e + 1e-7); d = np.diff(le, prepend=le[0]); d = np.maximum(d, 0)
    d = np.convolve(d, np.ones(3), 'same')
    peaks = []
    gap = int(0.05 * fs / H)
    for i in range(2, len(d) - 2):
        if d[i] > thr and d[i] == d[max(0, i - gap):i + gap].max() and le[min(len(le) - 1, i + 3)] > le.max() - 40:
            peaks.append(i)
    return peaks
out = []
for p in sorted(glob.glob(sys.argv[1] + '/*.wav')):
    n = os.path.basename(p)[:-4]
    m = re.search(r'\((\d+)BPM\)', n); bpm = float(m.group(1)) if m else 170.0
    x = load(p); x /= np.abs(x).max() + 1e-9
    pad = int(0.02 * fs); x = np.concatenate([np.zeros(pad), x])   # alun isku näkyy nousuna
    step = 60.0 / bpm / 4.0
    bars = max(1, round(len(x) / fs / (step * 16)))
    lo, mid, hi = env(band(x, 0, 120)), env(band(x, 900, 5000)), env(band(x, 7000, 0))
    full = env(x)
    hits = []
    for i in onsets(full, 6.0):
        t = i * H / fs - pad / fs
        w = slice(i, i + int(0.03 * fs / H))
        el, em, eh = lo[w].max(), mid[w].max(), hi[w].max()
        # ennen iskua oleva taso pois (kaistan kasvu ratkaisee)
        b = slice(max(0, i - 4), i)
        gl = el - (lo[b].mean() if i > 4 else 0); gm = em - (mid[b].mean() if i > 4 else 0); gh = eh - (hi[b].mean() if i > 4 else 0)
        if gl > 0.6 * max(gm, 1e-9) and gl > 0.05: k = 'K'
        elif gm > 0.05 and gm > 0.5 * gh: k = 'S'
        else: k = 'H'
        q = t / step; s = int(round(q))
        hits.append({'t': round(t, 4), 'step': s, 'off_ms': round((t - s * step) * 1000, 1), 'kind': k,
                     'lvl_db': round(20 * np.log10(full[w].max() + 1e-9), 1)})
    # rivit: 16-osat, iso kirjain = korostettu, pieni = haamu (yli 12 dB huippua hiljempi)
    total = bars * 16
    rows = {k: ['.'] * total for k in 'KSH'}
    top = max([h['lvl_db'] for h in hits] or [0])
    for h in hits:
        if 0 <= h['step'] < total:
            c = h['kind'] if h['lvl_db'] > top - 12 else h['kind'].lower()
            if rows[h['kind']][h['step']] in '.' or c.isupper(): rows[h['kind']][h['step']] = c
    offs = [h['off_ms'] for h in hits]
    # swing: parittomien 16-osien keskimääräinen myöhästys parillisiin nähden
    ev = [h['off_ms'] for h in hits if h['step'] % 2 == 0]; od = [h['off_ms'] for h in hits if h['step'] % 2 == 1]
    out.append({'name': n, 'bpm': bpm, 'bars': bars, 'hits': len(hits),
                'K': ''.join(rows['K']), 'S': ''.join(rows['S']), 'H': ''.join(rows['H']),
                'ghosts': sum(1 for h in hits if h['lvl_db'] <= top - 12),
                'off_abs_ms': round(float(np.median(np.abs(offs))) if offs else 0, 1),
                'swing_ms': round(float(np.median(od) - np.median(ev)) if ev and od else 0, 1),
                'per16': round(len(hits) / total, 2), 'hitlist': [[h['step'], h['off_ms'], h['kind'], h['lvl_db']] for h in hits]})
json.dump(out, open(sys.argv[2] if len(sys.argv) > 2 else 'beats.json', 'w'), indent=0)
for o in out:
    print(f"{o['name'][:34]:34s} {o['bars']}t {o['hits']:3d} isk. {o['per16']:.2f}/16 haamu {o['ghosts']:2d} poikk {o['off_abs_ms']:4.1f} ms swing {o['swing_ms']:+5.1f}")
    for k in 'KSH': print('   ', k, ' '.join(o[k][i:i + 16] for i in range(0, min(len(o[k]), 32), 16)))

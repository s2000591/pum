#pragma once
// Pumin äänimoottori (ei JUCEa). Ensimmäinen generaattori: taputus.
//
// Taputus = monta pientä ääntä ajassa:
//   taputtajat (1-8) × purskeet (1-8): jokainen tapahtuma on kohinaa × BURST-verho, ja jokaisella
//   taputtajalla on oma kämmenresonanssi (kaistanpäästö, jonka sävy siirtyy purskeittain).
//   → ylipäästö → runko (puhdas BP / klassikkosuodin / Z-plane) → + kohinahäntä ja swell
//   → lovi → alipäästö → transientti → huone (FDN, portti) → särö → exciter → kampa → Haas/leveys
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Layout.h"
#include "Classics.h"
#include "Fx.h"

namespace pum
{
constexpr double kPi = 3.14159265358979323846;

struct Rng
{
    uint32_t s = 1;
    explicit Rng (uint32_t seed = 1) : s (seed * 2654435761u + 0x9E3779B9u) { if (s == 0) s = 1; next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // 0..1
    float bi() { return uni() * 2.0f - 1.0f; }                              // -1..1
};

// Taulukoitu verho (256 askelta) nopeaan lukuun äänisäikeessä
struct EnvTable
{
    static constexpr int N = 256;
    float v[N + 1] {};
    void build (const EnvPts& e) { for (int i = 0; i <= N; ++i) v[i] = evalEnv (e, (float) i / N); }
    float at (double x) const
    {
        if (x <= 0.0) return v[0];
        if (x >= 1.0) return v[N];
        const double p = x * N; const int i = (int) p; const float f = (float) (p - i);
        return v[i] + (v[i + 1] - v[i]) * f;
    }
};

// ---------------------------------------------------------------------------
// Kohinalähteet. Tasot on kalibroitu niin, että tehollisarvo on noin 0,3 kaikilla tyypeillä.
struct NoiseGen
{
    int type = 0;
    double fs = 48000;
    Rng r;
    float pb[7] {};
    float brown = 0;
    // velvet
    double velP = 16, velCnt = 0; int velK = 0; float velAmp = 1;
    // rätinä
    float crProb = 0.01f, crZ = 0, crZ2 = 0;
    // metalli: kuusi kanttiaaltoa (808-hatin suhteet)
    double ph[6] {}, inc[6] {};
    // NES-LFSR
    uint32_t reg = 1; double lph = 0, linc = 0.5; bool shortMode = false; float lout = 1;

    void init (int t, double sampleRate, uint32_t seed, float velvetHz, float crackleHz, float metalHz, float lfsrHz)
    {
        type = t; fs = sampleRate; r = Rng (seed);
        for (auto& b : pb) b = 0; brown = 0;
        velP = std::max (1.5, fs / velvetHz); velCnt = 0; velK = (int) (r.uni() * velP); velAmp = 0.3f * (float) std::sqrt (velP);
        crProb = (float) (crackleHz / fs); crZ = crZ2 = 0;
        static const double ratio[6] = { 1.0, 1.4827, 1.8003, 2.5460, 2.6303, 3.8968 };
        for (int i = 0; i < 6; ++i)
        {
            ph[i] = r.uni(); inc[i] = std::min (0.45, metalHz * ratio[i] / fs);
        }
        reg = 1 + (r.next() & 0x7ffe); lph = 0; linc = lfsrHz / fs; shortMode = (t == 7); lout = 1;
    }
    static float blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }
    float tick()
    {
        switch (type)
        {
            case 1: // vaaleanpunainen (Kellet)
            {
                const float w = r.bi();
                pb[0] = 0.99886f * pb[0] + w * 0.0555179f; pb[1] = 0.99332f * pb[1] + w * 0.0750759f;
                pb[2] = 0.96900f * pb[2] + w * 0.1538520f; pb[3] = 0.86650f * pb[3] + w * 0.3104856f;
                pb[4] = 0.55000f * pb[4] + w * 0.5329522f; pb[5] = -0.7616f * pb[5] - w * 0.0168980f;
                const float y = pb[0] + pb[1] + pb[2] + pb[3] + pb[4] + pb[5] + pb[6] + w * 0.5362f;
                pb[6] = w * 0.115926f;
                return y * 0.166f;
            }
            case 2: // ruskea
                brown = 0.995f * brown + 0.06f * r.bi();
                return brown * 0.82f;
            case 3: // velvet: yksi satunnaismerkkinen impulssi satunnaisessa kohdassa jokaista jaksoa
            {
                float y = 0.0f;
                if ((int) velCnt == velK) y = (r.next() & 1) ? velAmp : -velAmp;
                velCnt += 1.0;
                if (velCnt >= velP) { velCnt -= velP; velK = (int) (r.uni() * velP); }
                return y;
            }
            case 4: // rätinä: harvoja eri kokoisia napsuja, lyhyt soiva häntä + ohut pohja
            {
                if (r.uni() < crProb) crZ += (r.next() & 1 ? 1.0f : -1.0f) * (0.4f + 1.6f * r.uni() * r.uni());
                crZ2 = 0.55f * crZ2 + crZ; crZ *= 0.35f;
                return crZ2 * 0.55f * (float) std::sqrt (0.0125 / std::max (1e-4, (double) crProb)) * 2.0f + 0.03f * r.bi();
            }
            case 5: // metalli
            {
                float y = 0.0f;
                for (int i = 0; i < 6; ++i)
                {
                    double& p = ph[i];
                    float sq = p < 0.5 ? 1.0f : -1.0f;
                    sq += blep (p, inc[i]);
                    double p2 = p + 0.5; if (p2 >= 1.0) p2 -= 1.0;
                    sq -= blep (p2, inc[i]);
                    y += sq;
                    p += inc[i]; if (p >= 1.0) p -= 1.0;
                }
                return y * 0.125f;
            }
            case 6: case 7: // NES: 15-bittinen siirtorekisteri, lyhyt tila = 93 askeleen jakso (sävyllinen)
            {
                lph += linc;
                int guard = 0;
                while (lph >= 1.0 && guard++ < 8)
                {
                    lph -= 1.0;
                    const uint32_t fb = (reg ^ (reg >> (shortMode ? 6 : 1))) & 1u;
                    reg = (reg >> 1) | (fb << 14);
                    lout = (reg & 1u) ? -1.0f : 1.0f;
                }
                if (lph >= 1.0) lph -= std::floor (lph);
                return lout * 0.3f;
            }
            default: return r.bi() * 0.52f; // valkoinen
        }
    }
};

// bittimurska + näytetaajuuden pudotus
struct Crush
{
    double ph = 0, inc = 1; float hold = 0, q = 0; bool on = false;
    void set (float bits, float rate, double fs)
    {
        inc = std::min (1.0, rate / fs);
        q = bits < 15.5f ? std::pow (2.0f, bits - 1.0f) : 0.0f;
        on = inc < 0.999 || q > 0.0f;
        ph = 1.0; hold = 0;
    }
    float process (float x)
    {
        if (! on) return x;
        ph += inc;
        if (ph >= 1.0)
        {
            ph -= 1.0;
            hold = q > 0.0f ? std::round (std::clamp (x, -2.0f, 2.0f) * q) / q : x;
        }
        return hold;
    }
};

// ---------------------------------------------------------------------------
// Purskeiden aikataulu (yhteinen äänelle ja editorin aikajanalle)
struct Schedule
{
    int n = 0;
    float t[kMaxBursts] {}, lvl[kMaxBursts] {}, len[kMaxBursts] {}, shift[kMaxBursts] {};   // ms / 0..2 / ms / st
    float t0 = 0, tailStart = 0, tailLen = 0, swellStart = 0, swellLen = 0;
};

inline float threshTime (const EnvTable& tab, float thr)
{
    // ensimmäinen kohta huipun jälkeen, jossa verho on laskenut kynnykseen
    int peak = 0;
    for (int i = 1; i <= EnvTable::N; ++i) if (tab.v[i] > tab.v[peak]) peak = i;
    const float lim = tab.v[peak] * thr;
    for (int i = peak; i <= EnvTable::N; ++i) if (tab.v[i] <= lim) return (float) i / EnvTable::N;
    return 1.0f;
}

inline Schedule computeSchedule (const LayerSnap& s, const EnvTable& burstTab, Rng* hit)
{
    Schedule sc;
    auto P = [&] (int i) { return s[(size_t) i]; };
    const bool swell = P (iSwellLevel) > 0.001f;
    sc.swellStart = P (iDelay);
    sc.swellLen = swell ? P (iSwellLen) : 0.0f;
    sc.t0 = sc.swellStart + sc.swellLen;
    sc.n = std::clamp ((int) std::lround (P (iBursts)), 1, kMaxBursts);
    const float thrX = threshTime (burstTab, P (iThreshold));
    float prev = sc.t0;
    for (int b = 0; b < sc.n; ++b)
    {
        const float len = std::max (1.0f, P (iBurstLen) * std::pow (1.0f + P (iLenSkew), (float) b));
        float t;
        if (b == 0) t = sc.t0;
        else if (P (iThreshMode) > 0.5f) t = prev + thrX * sc.len[b - 1];
        else t = prev + P (iSpacing) * std::pow (1.0f + P (iSpaceSkew), (float) (b - 1));
        const float nominal = t;
        t += P (iBarT + b);
        if (hit) t += hit->bi() * P (iLifeTime);
        t = std::max (t, sc.swellStart);
        prev = nominal + P (iBarT + b);  // seuraava väli lasketaan siirretystä paikasta ilman satunnaisuutta
        float lv = sc.n > 1 ? 1.0f + P (iTilt) * (2.0f * b / (sc.n - 1) - 1.0f) : 1.0f;
        lv = std::max (0.0f, lv) * std::max (0.0f, P (iBarL + b));
        if (hit) lv *= std::max (0.0f, 1.0f + 0.6f * P (iLifeBurst) * hit->bi());
        sc.t[b] = t; sc.len[b] = len; sc.lvl[b] = std::min (2.0f, lv); sc.shift[b] = P (iBurstShift) * b;
    }
    float last = sc.t[0];
    for (int b = 1; b < sc.n; ++b) last = std::max (last, sc.t[b]);
    sc.tailStart = std::max (sc.swellStart, last + P (iTailStart));
    sc.tailLen = P (iTailLevel) > 0.001f ? P (iTailLen) : 0.0f;
    return sc;
}

// ---------------------------------------------------------------------------
// Lyhyt huone: neljän viiveen FDN (Hadamard), vaimennus silmukassa
struct Room
{
    std::vector<float> buf[4];
    int len[4] {}, pos[4] {};
    float g[4] {}, lp[4] {}, a = 0.5f;
    void allocate (double fs) { for (auto& b : buf) b.assign ((size_t) (fs * 0.12) + 8, 0.0f); }
    void set (float size, float damp, double fs)
    {
        static const float base[4] = { 23.1f, 29.3f, 33.7f, 41.9f };
        const float rt = 0.1f + 0.9f * size;
        for (int i = 0; i < 4; ++i)
        {
            const float ms = base[i] * (0.35f + 1.3f * size);
            len[i] = std::clamp ((int) (ms * 0.001 * fs), 8, (int) buf[i].size() - 2);
            g[i] = std::pow (10.0f, -3.0f * (ms * 0.001f) / rt);
            pos[i] = 0; lp[i] = 0;
            std::fill (buf[i].begin(), buf[i].end(), 0.0f);
        }
        const float fc = 16000.0f * (1.0f - damp) + 1500.0f * damp;
        a = 1.0f - std::exp (-2.0f * (float) kPi * std::min (fc, 0.45f * (float) fs) / (float) fs);
    }
    void process (float in, float& outL, float& outR)
    {
        float d[4];
        for (int i = 0; i < 4; ++i)
        {
            int rp = pos[i] - len[i]; if (rp < 0) rp += (int) buf[i].size();
            d[i] = buf[i][(size_t) rp];
            lp[i] += a * (d[i] - lp[i]);
            d[i] = lp[i];
        }
        const float h0 = 0.5f * (d[0] + d[1] + d[2] + d[3]), h1 = 0.5f * (d[0] - d[1] + d[2] - d[3]);
        const float h2 = 0.5f * (d[0] + d[1] - d[2] - d[3]), h3 = 0.5f * (d[0] - d[1] - d[2] + d[3]);
        const float h[4] = { h0, h1, h2, h3 };
        static const float sgn[4] = { 1, -1, 1, -1 };
        for (int i = 0; i < 4; ++i)
        {
            buf[i][(size_t) pos[i]] = in * sgn[i] * 0.5f + h[i] * g[i];
            if (++pos[i] >= (int) buf[i].size()) pos[i] = 0;
        }
        outL = 0.7f * (d[0] + d[2]); outR = 0.7f * (d[1] + d[3]);
    }
};

// lyhyt viivelinja (kampa, Haas, kuivan linjan viivekompensointi)
struct Delay
{
    std::vector<float> b; int w = 0;
    void allocate (int n) { b.assign ((size_t) std::max (4, n), 0.0f); w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); w = 0; }
    float read (int d) const { int r = w - d; while (r < 0) r += (int) b.size(); return b[(size_t) r]; }
    void push (float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
};

// ---------------------------------------------------------------------------
class ClapVoice
{
public:
    bool active = false;
    int pad = 0, layer = 0, choke = 0;
    uint32_t age = 0;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            sem[c].prepare (fs, 11u + (uint32_t) c); cf[c].prepare (fs, 21u + (uint32_t) c);
            dist[c].prepare (fs);
            comb[c].allocate ((int) (fs * 0.022) + 4);
            dry[c].allocate (64);
        }
        haas.allocate ((int) (fs * 0.027) + 4);
        room.allocate (fs);
        exciter.prepare (fs);
        active = false;
    }

    void start (const LayerSnap& s, int padIdx, int layerIdx, int chokeGroup, float padGainDb, float padPan, float vel, uint32_t hitSeed)
    {
        pad = padIdx; layer = layerIdx; choke = chokeGroup;
        auto P = [&] (int i) { return s[(size_t) i]; };
        burstTab.build (envFrom (s, eBurst)); tailTab.build (envFrom (s, eTail)); fenvTab.build (envFrom (s, eFilter));
        Rng hit (hitSeed * 977u + (uint32_t) layerIdx * 131u + 7u);
        sch = computeSchedule (s, burstTab, &hit);
        vel = std::clamp (vel, 0.0f, 1.0f);

        // --- sävy ja taso tälle iskulle
        const float toneOct = P (iTone) + P (iVelTone) * (vel - 1.0f) + P (iLifeTone) * hit.bi() / 12.0f;
        fm = std::exp2 (toneOct);
        float g = std::pow (10.0f, (P (iLevel) + padGainDb) / 20.0f);
        g *= 1.0f - P (iVelLevel) * (1.0f - std::pow (vel, 1.5f));
        g *= std::pow (10.0f, P (iLifeLevel) * hit.bi() * 0.5f / 20.0f);
        const float pan = std::clamp (P (iPan) + padPan, -1.0f, 1.0f);
        gL = g * std::cos ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        gR = g * std::sin ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;

        // --- taputtajat (siemen = porukka, isku = pieni elävyys)
        nCl = std::clamp ((int) std::lround (P (iClappers)), 1, kMaxClappers);
        Rng crowd ((uint32_t) std::lround (P (iSeed)) * 7919u + (uint32_t) layerIdx * 17u + 3u);
        const int nA = std::clamp ((int) P (iNoiseA), 0, kNoiseTypes - 1), nB = std::clamp ((int) P (iNoiseB), 0, kNoiseTypes - 1);
        mixB = std::clamp (P (iNoiseMix), 0.0f, 1.0f);
        const float mA = std::sqrt (1.0f - mixB), mB = std::sqrt (mixB);
        const float metal = P (iMetalHz) * fm, lfsr = P (iLfsrHz) * fm;
        palmAmt = P (iPalmAmt);
        palmQ = P (iPalmQ);
        palmGain = 0.55f * bpGain (palmQ, P (iPalmHz) * fm);
        const float palmHz = P (iPalmHz) * fm;
        clapEnd = 0;
        for (int c = 0; c < nCl; ++c)
        {
            auto& k = cl[c];
            const float off = c == 0 ? 0.0f : crowd.uni() * P (iTimeSpread);
            const float toneSt = c == 0 ? 0.0f : crowd.bi() * 0.5f * P (iToneSpread);
            const float lvDb = c == 0 ? 0.0f : -crowd.uni() * P (iLevelSpread);
            const float pn = nCl == 1 ? 0.0f : std::clamp (crowd.bi() * P (iStereoSpread), -1.0f, 1.0f);
            const uint32_t ns = crowd.next();
            k.a.init (nA, fs, ns, P (iVelvet), P (iCrackle), metal, lfsr);
            k.b.init (nB, fs, ns ^ 0x5bd1e995u, P (iVelvet), P (iCrackle), metal * 1.013f, lfsr * 0.97f);
            k.wa = mA; k.wb = mB;
            k.crush.set (P (iBits), P (iRate), fs);
            const float lv = std::pow (10.0f, lvDb / 20.0f) / std::sqrt ((float) nCl) * 1.3f;
            k.gl = std::cos ((pn + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
            k.gr = std::sin ((pn + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
            k.palmBase = palmHz * std::exp2 (toneSt / 12.0f);
            k.nEv = sch.n; k.cur = -1;
            for (int b = 0; b < sch.n; ++b)
            {
                const float jit = hit.bi() * 0.3f * P (iLifeTime);
                k.st[b] = (double) std::max (0.0f, sch.t[b] + off + jit) * 0.001 * fs;
                k.ln[b] = (double) sch.len[b] * 0.001 * fs;
                k.lv[b] = sch.lvl[b] * lv;
                k.fmul[b] = std::exp2 (sch.shift[b] / 12.0f);
                clapEnd = std::max (clapEnd, k.st[b] + k.ln[b]);
            }
            k.palm.reset(); k.palm.set (k.palmBase, palmQ, fs);
        }
        clapEnd += 0.08 * fs; // kämmenresonanssin soiminen

        // --- häntä ja swell
        tailN.init (nA, fs, hitSeed * 31u + 101u + (uint32_t) layerIdx, P (iVelvet), P (iCrackle), metal, lfsr);
        tailBp.reset(); tailBp.set (P (iTailHz) * fm, P (iTailQ), fs);
        tailGain = P (iTailLevel) * bpGain (P (iTailQ), P (iTailHz) * fm);
        swellGain = P (iSwellLevel) * bpGain (P (iTailQ), P (iTailHz) * fm);
        tS0 = sch.tailStart * 0.001 * fs; tLen = std::max (1.0, (double) sch.tailLen * 0.001 * fs);
        swS0 = sch.swellStart * 0.001 * fs; swLen = std::max (1.0, (double) sch.swellLen * 0.001 * fs);
        hasTail = sch.tailLen > 0.0f; hasSwell = sch.swellLen > 0.0f;

        // --- suodinketju
        hpF = P (iHpHz) * fm; hpQ = 0.707f + 5.0f * P (iHpRes);
        lpF = P (iLpHz) * fm; lpQ = 0.707f + 5.0f * P (iLpRes);
        notchF = P (iNotchHz) * fm; notchD = P (iNotchDepth);
        bodyType = std::clamp ((int) P (iBodyType), 0, kBodyTypes - 1);
        bodyF = P (iBodyHz) * fm; bodyQ = P (iBodyQ); bodyAmt = P (iBodyAmt);
        fenvAmt = P (iFenvAmt); fenvLen = std::max (1.0, (double) P (iFenvTime) * 0.001 * fs);
        const float drv = P (iBodyDrive), analog = P (iAnalog);
        lastDrive = drv; lastMorph = P (iBodyMorph); lastAnalog = analog;
        bodyLat = 0;
        for (int c = 0; c < 2; ++c)
        {
            hp[c].reset(); lp[c].reset(); notch[c].reset(); body[c].reset(); dry[c].clear();
            if (bodyType == 1)
            {
                sem[c].reset(); sem[c].setMode (200); sem[c].setResonance (qToRes (bodyQ)); sem[c].setDrive (drv); sem[c].setAnalog (analog);
                bodyLat = kh::Oversampler2x::latency();
            }
            else if (bodyType >= 2)
            {
                int ft = kh::cZPlane, mode = 0;
                switch (bodyType)
                {
                    case 2: ft = kh::cPolivoks; mode = 1; break;
                    case 3: ft = kh::cMs20; mode = 1; break;
                    case 4: ft = kh::cWasp; mode = 1; break;
                    case 5: ft = kh::cSteiner; mode = 1; break;
                    case 6: ft = kh::cSerge; mode = 0; break;
                    default: ft = kh::cZPlane; mode = bodyType - kBodyFirstZ; break;
                }
                cf[c].setType (ft); cf[c].reset();
                const double res = ft == kh::cSerge ? std::clamp (std::log (bodyQ / 0.5) / std::log (400.0), 0.0, 0.9) : qToRes (bodyQ);
                cf[c].set (bodyF, res, drv, mode, P (iBodyMorph), analog);
                bodyLat = cf[c].latency();
            }
        }
        bodyMakeup = bodyMakeupFor (bodyType);
        updateFilters (0.0f);

        // --- väri
        transient = P (iTransient); envF = envS = 0;
        roomMix = P (iRoomMix);
        if (roomMix > 0.001f) room.set (P (iRoomSize), P (iRoomDamp), fs);
        gateEnd = P (iRoomGate) > 0.5f ? (sch.t0 + P (iRoomGate)) * 0.001 * fs : -1.0;
        gateA = 1.0f;
        driveType = std::clamp ((int) P (iDriveType), 0, kDriveTypes - 1);
        if (driveType > 0)
            for (auto& d : dist) { d.prepare (fs); d.set (P (iDriveAmt), P (iDriveTone), 1.0, driveType - 1, 600.0, 0.0); }
        exc = P (iExciter);
        if (exc > 0.001f) { exciter.prepare (fs); exciter.set (exc, 3500.0); }
        haasD = (int) std::lround (P (iHaas) * 0.001 * fs); haas.clear();
        width = P (iWidth);
        combMix = P (iCombMix); combFb = P (iCombFb);
        combD = std::max (1, (int) std::lround (P (iCombMs) * 0.001 * fs));
        for (auto& c : comb) c.clear();

        // --- loppu
        double end = std::max (clapEnd, hasTail ? tS0 + tLen : 0.0);
        if (roomMix > 0.001f) end += gateEnd > 0 ? 0.03 * fs : (0.1 + 0.9 * P (iRoomSize)) * fs;
        if (combMix > 0.001f) end += combD * 30.0 * (combFb + 0.05);
        endS = end + 0.05 * fs;
        t = 0; fade = 1.0f; fadeStep = 0.0f; ctl = 0; quiet = 0;
        active = true;
    }

    void release() { if (active && fadeStep == 0.0f) fadeStep = 1.0f / (float) (0.004 * fs); }

    void render (float* outL, float* outR, int n)
    {
        if (! active) return;
        for (int i = 0; i < n; ++i)
        {
            if (--ctl <= 0) { ctl = 16; updateFilters ((float) fenvTab.at ((t - sch.t0 * 0.001 * fs) / fenvLen) * fenvAmt); }
            float mL = 0, mR = 0;
            if (t < clapEnd)
            {
                for (int c = 0; c < nCl; ++c)
                {
                    auto& k = cl[c];
                    float env = 0.0f; int cur = -1;
                    for (int e = 0; e < k.nEv; ++e)
                    {
                        const double dt = t - k.st[e];
                        if (dt < 0.0) continue;
                        cur = e;
                        if (dt < k.ln[e]) env = std::max (env, k.lv[e] * burstTab.at (dt / k.ln[e]));   // uusi purske laukaisee verhon uudelleen (ei summaudu)
                    }
                    if (cur != k.cur && cur >= 0) { k.cur = cur; k.palm.set (k.palmBase * k.fmul[cur], palmQ, fs); }
                    float x = 0.0f;
                    if (env > 1e-6f) x = k.crush.process (k.wa * k.a.tick() + k.wb * k.b.tick()) * env;
                    double bp, hpv;
                    k.palm.tick (x, bp, hpv);
                    const float y = x * (1.0f - palmAmt) + palmAmt * (float) (bp * k.palm.k) * palmGain;
                    mL += y * k.gl; mR += y * k.gr;
                }
            }
            // häntä ja käänteinen imu: oma kaistanpäästö, mono
            float tail = 0.0f;
            if (hasTail && t >= tS0 && t < tS0 + tLen) tail += tailGain * tailTab.at ((t - tS0) / tLen);
            if (hasSwell && t >= swS0 && t < swS0 + swLen) tail += swellGain * tailTab.at (1.0 - (t - swS0) / swLen);
            float tailSig = 0.0f;
            {
                const float x = tail > 1e-6f ? tailN.tick() * tail : 0.0f;
                double bp, hpv;
                tailBp.tick (x, bp, hpv);
                tailSig = (float) (bp * tailBp.k);
            }
            float ch[2] = { mL, mR };
            for (int c = 0; c < 2; ++c)
            {
                double bp, hv;
                float x = ch[c];
                hp[c].tick (x, bp, hv); x = (float) hv;
                // runko
                float b;
                if (bodyType == 0) { double bb, hh; body[c].tick (x, bb, hh); b = (float) (bb * body[c].k) * bodyGain; }
                else if (bodyType == 1) b = sem[c].process (x) * bodyMakeup;
                else b = cf[c].process (x) * bodyMakeup;
                const float d = bodyLat > 0 ? dry[c].read (bodyLat) : x;
                if (bodyLat > 0) dry[c].push (x);
                x = d * (1.0f - bodyAmt) + b * bodyAmt;
                x += tailSig;
                if (notchD > 0.001f) { double nb, nh; notch[c].tick (x, nb, nh); const float nt = x - (float) (notch[c].k * nb); x += notchD * (nt - x); }
                const double l = lp[c].tick (x, bp, hv); x = (float) l;
                ch[c] = x;
            }
            // transientti: nopea / hidas verhonseuraaja
            if (std::abs (transient) > 0.001f)
            {
                const float a = 0.5f * (std::abs (ch[0]) + std::abs (ch[1]));
                envF += (a > envF ? tf1 : tf2) * (a - envF);
                envS += (a > envS ? ts1 : ts2) * (a - envS);
                // ero nopean ja hitaan seuraajan välillä (-1..1): isku > 0, häntä < 0
                const float d = (envF - envS) / (envF + envS + 1e-6f);
                const float gt = std::clamp (std::exp2 (2.0f * transient * d), 0.25f, 4.0f);
                ch[0] *= gt; ch[1] *= gt;
            }
            // huone + portti
            if (roomMix > 0.001f)
            {
                float wl, wr;
                room.process (0.5f * (ch[0] + ch[1]), wl, wr);
                if (gateEnd > 0.0 && t > gateEnd) gateA = std::max (0.0f, gateA - (float) (1.0 / (0.008 * fs)));
                ch[0] += roomMix * gateA * wl; ch[1] += roomMix * gateA * wr;
            }
            for (int c = 0; c < 2; ++c)
            {
                if (driveType > 0) ch[c] = dist[c].process (ch[c]);
                if (combMix > 0.001f)
                {
                    const float y = ch[c] + combFb * comb[c].read (combD);
                    comb[c].push (y);
                    ch[c] = ch[c] * (1.0f - 0.5f * combMix) + combMix * 0.6f * y;
                }
            }
            if (exc > 0.001f) exciter.process (ch[0], ch[1]);
            if (haasD > 0) { haas.push (ch[1]); ch[1] = haas.read (haasD); }
            {
                const float m = 0.5f * (ch[0] + ch[1]), sd = 0.5f * (ch[0] - ch[1]) * width;
                ch[0] = m + sd; ch[1] = m - sd;
            }
            if (fadeStep > 0.0f) { fade -= fadeStep; if (fade <= 0.0f) { active = false; return; } }
            const float oL = ch[0] * gL * fade, oR = ch[1] * gR * fade;
            outL[i] += oL; outR[i] += oR;
            // hiljaisuus lopun jälkeen = valmis
            if (t > endS) { if (std::abs (oL) + std::abs (oR) < 2e-5f) { if (++quiet > 256) { active = false; return; } } else quiet = 0; }
            if (t > endS + 3.0 * fs) { active = false; return; }
            t += 1.0;
        }
    }

    const Schedule& schedule() const { return sch; }

private:
    struct Clapper
    {
        NoiseGen a, b; float wa = 1, wb = 0;
        Crush crush;
        kfx::Svf palm;
        float gl = 1, gr = 1, palmBase = 1000;
        double st[kMaxBursts] {}, ln[kMaxBursts] {};
        float lv[kMaxBursts] {}, fmul[kMaxBursts] {};
        int nEv = 0, cur = -1;
    };

    // kaistanpäästön tason kompensointi: kapea tai matala kaista ei hiljene kohinalla liikaa
    static float bpGain (float q, float f) { return 4.4f * std::sqrt (q / 2.0f) * std::pow (1200.0f / std::max (50.0f, f), 0.35f); }
    static double qToRes (double q) { return std::clamp (std::log (q / 0.5) / std::log (24.0), 0.0, 1.0) * 0.92; }
    // klassikkorunkojen tasot: lähtö ≈ tulon tehollisarvo valkoisella kohinalla (Q 2, 1,2 kHz)
    static float bodyMakeupFor (int t)
    {
        static const float m[kBodyTypes] = { 1.18f, 4.0f, 4.6f, 1.4f, 5.3f, 4.3f, 4.5f,
                                            2.3f, 2.0f, 2.4f, 2.3f, 1.9f, 1.75f, 1.85f, 1.4f, 1.37f, 1.6f, 2.4f };
        return m[std::clamp (t, 0, kBodyTypes - 1)];
    }

    void updateFilters (float fenvOct)
    {
        const float k = std::exp2 (std::clamp (fenvOct, -6.0f, 6.0f));
        for (int c = 0; c < 2; ++c)
        {
            hp[c].set (hpF, hpQ, fs);
            lp[c].set (std::min (lpF * k, 0.45f * (float) fs), lpQ, fs);
            if (notchD > 0.001f) notch[c].set (notchF, 2.0, fs);
            if (bodyType == 0) body[c].set (bodyF * k, bodyQ, fs);
            else if (bodyType == 1) sem[c].setCutoff (bodyF * k);
        }
        cfCut = bodyF * k;
        if (bodyType >= 2) for (auto& f : cf) f.set (cfCut, lastRes(), lastDrive, lastMode(), lastMorph, lastAnalog);
        bodyGain = bpGain (bodyQ, bodyF * k);
    }
    // ClassicFilter::set tarvitsee kaikki arvot: pidetään viimeisimmät
    double lastRes() const { return bodyType == 6 ? std::clamp (std::log (bodyQ / 0.5) / std::log (400.0), 0.0, 0.9) : qToRes (bodyQ); }
    int lastMode() const { return bodyType >= kBodyFirstZ ? bodyType - kBodyFirstZ : bodyType == 6 ? 0 : 1; }

    double fs = 48000;
    Schedule sch;
    EnvTable burstTab, tailTab, fenvTab;
    std::array<Clapper, kMaxClappers> cl;
    int nCl = 1;
    float mixB = 0, palmAmt = 0.6f, palmQ = 3, palmGain = 1, fm = 1;
    double clapEnd = 0, t = 0, endS = 0;
    NoiseGen tailN; kfx::Svf tailBp; float tailGain = 0, swellGain = 0;
    double tS0 = 0, tLen = 1, swS0 = 0, swLen = 1; bool hasTail = false, hasSwell = false;
    kfx::Svf hp[2], lp[2], notch[2], body[2];
    kh::SemSvf sem[2]; kh::ClassicFilter cf[2];
    Delay dry[2];
    int bodyType = 0, bodyLat = 0, ctl = 0, quiet = 0;
    float hpF = 600, hpQ = 0.7f, lpF = 12000, lpQ = 0.7f, notchF = 3000, notchD = 0;
    float bodyF = 1100, bodyQ = 2, bodyAmt = 0.7f, bodyGain = 1, bodyMakeup = 1, fenvAmt = 0, cfCut = 1000;
    double lastDrive = 0, lastMorph = 0.5, lastAnalog = 0.3;
    double fenvLen = 1;
    float transient = 0, envF = 0, envS = 0;
    float tf1 = 0.07f, tf2 = 0.0015f, ts1 = 0.0014f, ts2 = 0.00035f;
    Room room; float roomMix = 0; double gateEnd = -1; float gateA = 1;
    kfx::Dist dist[2]; int driveType = 0;
    kfx::Exciter exciter; float exc = 0;
    Delay haas; int haasD = 0; float width = 1;
    Delay comb[2]; int combD = 100; float combMix = 0, combFb = 0;
    float gL = 1, gR = 1, fade = 1, fadeStep = 0;

    friend class Engine;
};

// ---------------------------------------------------------------------------
class Engine
{
public:
    explicit Engine (int numVoices = 24) : voices ((size_t) numVoices) {}

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& v : voices) v.prepare (fs);
        // transienttiseuraajien kertoimet näytetaajuudesta
        for (auto& v : voices)
        {
            v.tf1 = coef (0.0003); v.tf2 = coef (0.015); v.ts1 = coef (0.012); v.ts2 = coef (0.06);
        }
    }
    double sampleRate() const { return fs; }

    // isku padille: kerrokset tilannekuvina
    void triggerPad (int pad, const std::array<LayerSnap, kLayers>& layers, int choke, float padGainDb, float padPan, float vel, uint32_t hitSeed)
    {
        if (choke > 0)
            for (auto& v : voices) if (v.active && v.choke == choke && v.pad != pad) v.release();
        for (int l = 0; l < kLayers; ++l)
        {
            const auto& s = layers[(size_t) l];
            if ((int) s[iGen] != gClap || s[iMute] > 0.5f) continue;
            // sama pad+kerros soi enintään kahdesti päällekkäin
            int same = 0; ClapVoice* oldest = nullptr;
            for (auto& v : voices)
                if (v.active && v.pad == pad && v.layer == l && v.fadeStep == 0.0f) { ++same; if (! oldest || v.age < oldest->age) oldest = &v; }
            if (same >= 2 && oldest) oldest->release();
            auto& v = freeVoice();
            v.start (s, pad, l, choke, padGainDb, padPan, vel, hitSeed);
            v.age = ++counter;
        }
    }

    void triggerFromKit (const Kit& kit, int pad, float vel, uint32_t hitSeed)
    {
        std::array<LayerSnap, kLayers> L;
        const auto& p = kit.pad[(size_t) pad];
        for (int l = 0; l < kLayers; ++l) readLayer (p.layer[(size_t) l], L[(size_t) l]);
        triggerPad (pad, L, (int) p.p[pChoke].load(), p.p[pLevel].load(), p.p[pPan].load(), vel, hitSeed);
    }

    void render (float* L, float* R, int n)
    {
        for (auto& v : voices) if (v.active) v.render (L, R, n);
    }
    bool anyActive() const { for (auto& v : voices) if (v.active) return true; return false; }
    void allOff() { for (auto& v : voices) v.active = false; }

private:
    float coef (double sec) const { return 1.0f - (float) std::exp (-1.0 / (sec * fs)); }
    ClapVoice& freeVoice()
    {
        for (auto& v : voices) if (! v.active) return v;
        ClapVoice* o = &voices[0];
        for (auto& v : voices) if (v.age < o->age) o = &v;
        return *o;
    }
    std::vector<ClapVoice> voices;
    double fs = 48000;
    uint32_t counter = 0;
};

// Tilannekuva padin kerroksista (offline-renderöintiin)
inline std::array<LayerSnap, kLayers> padSnap (const Kit& kit, int pad)
{
    std::array<LayerSnap, kLayers> L;
    for (int l = 0; l < kLayers; ++l) readLayer (kit.pad[(size_t) pad].layer[(size_t) l], L[(size_t) l]);
    return L;
}

// Renderöi yhden iskun loppuun asti (WAV-tallennus, esikatselu, testit). Palauttaa näytteiden määrän.
inline int renderHit (Engine& eng, const std::array<LayerSnap, kLayers>& layers, float padGainDb, float padPan, float vel, uint32_t seed,
                      std::vector<float>& L, std::vector<float>& R, double maxSec = 6.0)
{
    eng.allOff();
    eng.triggerPad (0, layers, 0, padGainDb, padPan, vel, seed);
    const int maxN = (int) (maxSec * eng.sampleRate());
    L.assign ((size_t) maxN, 0.0f); R.assign ((size_t) maxN, 0.0f);
    int n = 0;
    const int blk = 256;
    while (n < maxN && eng.anyActive())
    {
        const int m = std::min (blk, maxN - n);
        eng.render (L.data() + n, R.data() + n, m);
        n += m;
    }
    // loppuhiljaisuus pois (-90 dB)
    int last = 0;
    for (int i = 0; i < n; ++i) if (std::abs (L[(size_t) i]) > 3e-5f || std::abs (R[(size_t) i]) > 3e-5f) last = i;
    n = std::min (n, last + (int) (0.005 * eng.sampleRate()));
    L.resize ((size_t) std::max (1, n)); R.resize ((size_t) std::max (1, n));
    return n;
}
} // namespace pum

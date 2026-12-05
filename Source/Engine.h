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
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Layout.h"
#include "SampleGen.h"   // SAMPLER-MODUULI
#include "Mixer.h"       // MIXER-MODUULI
#include "Classics.h"
#include "Fx.h"

namespace pum
{
using kdrum::kPi; using kdrum::Rng; using kdrum::EnvTable; using kdrum::NoiseGen; using kdrum::Crush;
using Room = kdrum::SmallRoom; using Delay = kdrum::DelayLine;

// Lyhyt Schroederin all-pass-ketju (diffuusio): taputuksen SMEAR ja symbaalin WIDTH. Viiveet millisekunteina.
struct Diffuser
{
    static constexpr int kN = 3;
    Delay d[kN]; int len[kN] = { 1, 1, 1 }; float g = 0.6f;
    void allocate (double fs, double maxMs = 12.0) { for (auto& x : d) x.allocate ((int) (fs * maxMs * 0.001) + 4); }
    void set (double fs, double a, double b, double c, float gain) { const double ms[kN] = { a, b, c }; for (int i = 0; i < kN; ++i) len[i] = std::max (1, (int) std::lround (ms[i] * 0.001 * fs)); g = gain; }
    void clear() { for (auto& x : d) x.clear(); }
    float tick (float x)
    {
        for (int i = 0; i < kN; ++i)
        {
            const float z = d[i].read (len[i]), v = x + g * z;
            d[i].push (v); x = z - g * v;
        }
        return x;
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
        for (auto& d : smearD) d.allocate (fs);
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
        // väkijoukko velocitystä: hiljainen isku = yksi käsipari, täysi = kaikki taputtajat hajontoineen
        const float crowdK = 1.0f - std::clamp (P (iVelCrowd), 0.0f, 1.0f) * (1.0f - vel);
        nCl = std::clamp ((int) std::lround (1.0f + (float) (nCl - 1) * crowdK * crowdK), 1, nCl);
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
            const float off = c == 0 ? 0.0f : crowd.uni() * P (iTimeSpread) * crowdK;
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
                    case 18: ft = kh::cMs20; mode = 0; break;      // MS-20 LP (Korg35)
                    case 19: ft = kh::cMs20Ota; mode = 0; break;   // MS-20 LP (OTA)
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
        // TILT: yksinapainen jako 1,5 kHz:ssä, matala -t/2 dB ja korkea +t/2 dB
        tiltOn = std::abs (P (iClapTilt)) > 0.05f;
        tiltLoG = std::pow (10.0f, -std::clamp (P (iClapTilt), -12.0f, 12.0f) / 40.0f); tiltHiG = 1.0f / tiltLoG;
        tiltA = 1.0f - std::exp (-2.0f * (float) kPi * 1500.0f / (float) fs); tiltZ[0] = tiltZ[1] = 0.0f;
        smear = std::clamp (P (iSmear), 0.0f, 1.0f);
        if (smear > 0.001f) { smearD[0].set (fs, 3.1, 4.7, 7.3, 0.62f); smearD[1].set (fs, 3.3, 5.1, 6.9, 0.62f); for (auto& d : smearD) d.clear(); }
        combMix = P (iCombMix); combFb = P (iCombFb);
        combD = std::max (1, (int) std::lround (P (iCombMs) * 0.001 * fs));
        for (auto& c : comb) c.clear();
        // sointutaputus: viritetyt resonaattorit (kaistanpäästöt) pohjasävelestä ja soinnun sävelistä
        chordMix = std::clamp (P (iChordMix), 0.0f, 1.0f); chordN = 0;
        if (chordMix > 0.001f)
        {
            static const int iv[6][4] = { { 0, -1, -1, -1 }, { 0, 7, 12, -1 }, { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 5, 7, 12 }, { 0, 12, 24, -1 } };
            const int ty = std::clamp ((int) std::lround (P (iChordType)), 0, 5);
            const double f0 = 440.0 * std::exp2 (((P (iChordNote) >= 24.0f ? P (iChordNote) : 69.0f) - 69.0) / 12.0);   // vanhoissa tiloissa 0 -> A4
            const double q = 12.0 * std::pow (40.0, (double) std::clamp (P (iChordRing), 0.0f, 1.0f));   // 12 .. 480
            double ring = 0.0;
            for (int k = 0; k < 4; ++k)
            {
                if (iv[ty][k] < 0) continue;
                const double f = f0 * std::exp2 (iv[ty][k] / 12.0);
                if (f > 0.4 * fs) continue;
                for (int c = 0; c < 2; ++c) { chord[c][chordN].reset(); chord[c][chordN].set (f * (c == 0 ? 1.0 : 1.0015), q, fs); }
                ring = std::max (ring, 6.9 * q / (kPi * f));
                ++chordN;
            }
            chordGain = 8.0f * (float) std::sqrt (q / 12.0) / (float) std::sqrt ((double) std::max (1, chordN));
            chordRing = ring;
        }

        // --- loppu
        double end = std::max (clapEnd, hasTail ? tS0 + tLen : 0.0);
        if (roomMix > 0.001f) end += gateEnd > 0 ? 0.03 * fs : (0.1 + 0.9 * P (iRoomSize)) * fs;
        if (combMix > 0.001f) end += combD * 30.0 * (combFb + 0.05);
        if (smear > 0.001f) end += 0.06 * fs;
        if (chordMix > 0.001f && chordN > 0) end += chordRing * fs;
        endS = end + 0.05 * fs;
        t = 0; fade = 1.0f; fadeStep = 0.0f; ctl = 0; quiet = 0;
        active = true;
    }

    void release (double sec = 0.004) { if (active) fadeStep = std::max (fadeStep, 1.0f / (float) (std::max (0.001, sec) * fs)); }   // v0.37: choke-häivytys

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
            if (smear > 0.001f)   // purskeiden välit täyteen ennen suotimia
            {
                mL = mL * (1.0f - 0.35f * smear) + smear * smearD[0].tick (mL);
                mR = mR * (1.0f - 0.35f * smear) + smear * smearD[1].tick (mR);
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
                if (tiltOn) { tiltZ[c] += tiltA * (x - tiltZ[c]); x = tiltZ[c] * tiltLoG + (x - tiltZ[c]) * tiltHiG; }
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
            if (chordN > 0)
                for (int c = 0; c < 2; ++c)
                {
                    double acc = 0.0;
                    for (int k = 0; k < chordN; ++k) { double bp, hv; chord[c][k].tick (ch[c], bp, hv); acc += bp * chord[c][k].k; }
                    ch[c] = ch[c] * (1.0f - 0.7f * chordMix) + chordMix * chordGain * (float) acc;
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
            // laskettu loppu ohi: hiljaisuus = valmis, muuten lyhyt häivytys (suotimien ja särön kohinapohja ei jää soimaan)
            if (t > endS)
            {
                if (std::abs (oL) + std::abs (oR) < 2e-5f) { if (++quiet > 256) { active = false; return; } } else quiet = 0;
                if (fadeStep == 0.0f) fadeStep = 1.0f / (float) (0.06 * fs);
            }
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
                                            2.3f, 2.0f, 2.4f, 2.3f, 1.9f, 1.75f, 1.85f, 1.4f, 1.37f, 1.6f, 2.4f, 2.0f, 2.0f };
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
    int lastMode() const { return bodyType > kBodyLastZ ? 0 : bodyType >= kBodyFirstZ ? bodyType - kBodyFirstZ : bodyType == 6 ? 0 : 1; }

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
    Diffuser smearD[2]; float smear = 0;
    bool tiltOn = false; float tiltLoG = 1, tiltHiG = 1, tiltA = 0.2f, tiltZ[2] {};   // TILT
    Delay comb[2]; int combD = 100; float combMix = 0, combFb = 0;
    kfx::Svf chord[2][4]; int chordN = 0; float chordMix = 0, chordGain = 1; double chordRing = 0;
    float gL = 1, gR = 1, fade = 1, fadeStep = 0;

    friend class Engine;
};

// ---------------------------------------------------------------------------
// Symbaalien ROMit valmiiksi rakennettuina (rakennus 4–30 ms on liian raskas äänisäikeelle).
// Viestisäie kutsuu update()-funktiota, kun kitti muuttuu; äänisäie kopioi valmiin ROMin soittimeen.
// Jokaisella padin kerroksella on kaksi puskuria: toinen soitettavana, toiseen rakennetaan.
class HatRomBank
{
public:
    // viestisäie: rakentaa, jos ROMiin vaikuttavat säätimet ovat muuttuneet
    void update (int slot, const LayerSnap& s)
    {
        auto& S = slots[(size_t) slot];
        const uint64_t k = hatKey (s);
        const int r = S.ready.load();
        if (r >= 0 && S.key[r].load() == k) return;
        const int w = r == 0 ? 1 : 0;
        while (S.reading.load()) {}   // äänisäie kopioi juuri (mikrosekunteja)
        S.buf[w].build (hatShape (s));
        S.key[w].store (k);
        S.ready.store (w);
    }
    // äänisäie: kopioi valmiin ROMin, jos se vastaa tunnistetta
    bool fetch (int slot, uint64_t k, kdrum::RomCymbal& dst)
    {
        auto& S = slots[(size_t) slot];
        S.reading.store (true);
        const int r = S.ready.load();
        const bool ok = r >= 0 && S.key[r].load() == k;
        if (ok) dst.copyRomFrom (S.buf[r]);
        S.reading.store (false);
        return ok;
    }

private:
    struct Slot
    {
        kdrum::RomCymbal buf[2];
        std::atomic<uint64_t> key[2] { { 0 }, { 0 } };
        std::atomic<int> ready { -1 };
        std::atomic<bool> reading { false };
    };
    std::array<Slot, (size_t) (kPads * kLayers)> slots;
};

// ---------------------------------------------------------------------------
// Symbaali: 909-tyyppinen ROM (kdrum::RomCymbal) -> VCA -> ylipäästö -> alipäästö -> panorointi
class HatVoice
{
public:
    bool active = false;
    int pad = 0, layer = 0, choke = 0;
    uint32_t age = 0;
    static constexpr size_t kRomMax = 192000 + 16;   // 4 s × 48 kHz (v0.30: 808-symbaalin pitkä decay)

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        rc.prepare (fs);
        rc.reserveRom (kRomMax);
        wide.allocate (fs);
        built = false; active = false;
    }

    void start (const LayerSnap& s, int padIdx, int layerIdx, int chokeGroup, float padGainDb, float padPan, float vel, uint32_t hitSeed,
                HatRomBank* bank)
    {
        pad = padIdx; layer = layerIdx; choke = chokeGroup;
        auto P = [&] (int i) { return s[(size_t) i]; };
        const uint64_t k = hatKey (s);
        if (! built || k != key)
        {
            if (! (bank && bank->fetch (padIdx * kLayers + layerIdx, k, rc))) rc.build (hatShape (s));
            key = k; built = true;
        }
        vel = std::clamp (vel, 0.0f, 1.0f);
        Rng hit (hitSeed * 613u + (uint32_t) layerIdx * 97u + 5u);
        float g = kGain * std::pow (10.0f, (P (iLevel) + padGainDb + P (iHatJitter) * hit.bi() * 0.5f) / 20.0f);
        g *= 1.0f - P (iHatVelLevel) * (1.0f - std::pow (vel, 1.5f));
        const float pan = std::clamp (P (iPan) + padPan, -1.0f, 1.0f);
        gL = g * std::cos ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        gR = g * std::sin ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        // TUNE: ROM soi nopeammin; lineaarinen verho (crash, ride) kulkee 909:ssä ROMin tahdissa
        const double speed = std::exp2 (std::clamp (P (iHatTune), -24.0f, 24.0f) / 12.0);
        rc.setSpeed (speed);
        const bool lin = P (iHatLinear) > 0.5f;
        // ACOUSTIC (v0.33): OPENNESS pidentää decayta (mitattu suljettu -> avoin noin 6,7 x) ja VEL > TONE / OPENNESS tummentavat
        const float openA = std::clamp (P (iHatOpen), 0.0f, 1.0f), velTone = std::clamp (P (iHatVelTone), 0.0f, 1.0f);
        const double dec = 0.001 * std::max (10.0f, P (iHatDecay)) * std::exp2 (2.75 * openA) * (1.0 - 0.7 * P (iHatVelDecay) * (1.0 - vel)) / (lin ? speed : 1.0);
        rc.setDecay (dec, lin);
        rc.setHighpass (std::clamp (P (iHatHp), 20.0f, 4000.0f));
        curve = std::clamp (P (iHatCurve), -1.0f, 1.0f); curveLin = lin; curveT = std::max (1.0, (lin ? 1.0 : 0.7) * dec * fs); tS = 0; cg = 1.0f;
        widthAmt = std::clamp (P (iHatWidth), 0.0f, 1.0f);
        if (widthAmt > 0.001f) { wide.set (fs, 2.9, 4.3, 6.1, 0.55f); wide.clear(); }
        float lpHz = P (iHatLp);
        if (velTone > 0.001f || openA > 0.001f)   // 10 dB:n tasoero (vel ~0,32) = noin 0,8 oktaavia; avoin 0,25 oktaavia tummempi
            lpHz = std::min (lpHz, (float) (17000.0 * std::exp2 (-6.0 * velTone * (1.0 - std::pow ((double) vel, 0.5)) - 0.35 * openA)));
        lpOn = lpHz < 19500.0f;
        if (lpOn) { lp.set (std::clamp (lpHz, 800.0f, 19500.0f), 0.707, fs); }
        lp.reset();
        wait = (int) (P (iDelay) * 0.001 * fs);
        rc.trigger (1.0f);
        active = true;
    }
    void release (double sec = 0.01) { rc.choke (sec); }

    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (wait > 0) { --wait; continue; }
            double x = rc.tick();
            if (lpOn) { double bp, hp; x = lp.tick (x, bp, hp); }
            if (curve != 0.0f)
            {
                // + kupera (ks. alla); - kovera: nopea alkupudotus (enintään -14 dB), häntä ennallaan
                if ((tS & 7) == 0)
                {
                    const double u = (double) tS / curveT;
                    // kupera: eksponentti (mitattu: -60 dB noin 0,7 x DECAY) kumotaan osittain ja tilalle (1 - u)^3:
                    // 100 %:lla verho on puhdas (1 - u)^3, jolloin t40 / t20 on noin 1,5 (sample-hattien mitattu 1,3-1,7)
                    cg = curve > 0.0f ? (float) ((curveLin ? 1.0 : std::pow (10.0, 3.0 * curve * std::min (1.0, u))) * std::pow (std::max (0.0, 1.0 - u), 3.0 * curve))
                                      : (float) (1.0 + 0.8 * curve + (-0.8 * curve) * std::exp (-u * 14.0));
                }
                x *= cg; ++tS;
                if (curve > 0.0f && tS > curveT) { active = false; return; }
            }
            if (widthAmt > 0.001f)
            {
                const float sd = widthAmt * 0.4f * wide.tick ((float) x);
                outL[i] += ((float) x + sd) * gL; outR[i] += ((float) x - sd) * gR;
            }
            else { outL[i] += (float) x * gL; outR[i] += (float) x * gR; }
            if (! rc.active()) { active = false; return; }
        }
    }

private:
    static constexpr float kGain = 0.5f;   // huippu noin -6 dBFS täydellä velocityllä ja 0 dB:n tasolla
    double fs = 48000;
    kdrum::RomCymbal rc;
    kfx::Svf lp; bool lpOn = false;
    Diffuser wide; float widthAmt = 0, curve = 0, cg = 1; double curveT = 1; long tS = 0; bool curveLin = false;
    uint64_t key = 0; bool built = false;
    float gL = 1, gR = 1;
    int wait = 0;
};

// ---------------------------------------------------------------------------
// Bassorumpu: kdrum::Kick (kahdeksan mallia, isku, knock, sub, särö, rumble) -> taso ja panorointi
class KickVoice
{
public:
    bool active = false;
    int pad = 0, layer = 0, choke = 0;
    uint32_t age = 0;

    void prepare (double sampleRate) { fs = sampleRate; k.prepare (fs); active = false; }
    void start (const LayerSnap& s, int padIdx, int layerIdx, int chokeGroup, float padGainDb, float padPan, float vel, uint32_t hitSeed, double bpm)
    {
        pad = padIdx; layer = layerIdx; choke = chokeGroup;
        auto P = [&] (int i) { return s[(size_t) i]; };
        vel = std::clamp (vel, 0.0f, 1.0f);
        float g = kGain * std::pow (10.0f, (P (iLevel) + padGainDb) / 20.0f);
        g *= 1.0f - P (iKVelLevel) * (1.0f - std::pow (vel, 1.5f));
        const float pan = std::clamp (P (iPan) + padPan, -1.0f, 1.0f);
        gL = g * std::cos ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        gR = g * std::sin ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        wait = (int) (P (iDelay) * 0.001 * fs);
        k.trigger (kickParams (s, vel, bpm), hitSeed * 31u + (uint32_t) layerIdx);
        active = true;
    }
    void release (double sec = 0.005) { k.release (sec); }
    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (wait > 0) { --wait; continue; }
            float l, r; k.tick (l, r);
            outL[i] += l * gL; outR[i] += r * gR;
            if (! k.active()) { active = false; return; }
        }
    }

private:
    static constexpr float kGain = 0.55f;
    double fs = 48000;
    kdrum::Kick k;
    float gL = 1, gR = 1;
    int wait = 0;
};

// ---------------------------------------------------------------------------
// Virveli: kdrum::Snare (kalvomoodit, ehdollinen matto, purskeet, ROM-vaihe) -> taso ja panorointi
class SnareVoice
{
public:
    bool active = false;
    int pad = 0, layer = 0, choke = 0;
    uint32_t age = 0;

    void prepare (double sampleRate) { fs = sampleRate; sn.prepare (fs); active = false; }
    void start (const LayerSnap& s, int padIdx, int layerIdx, int chokeGroup, float padGainDb, float padPan, float vel, uint32_t hitSeed)
    {
        pad = padIdx; layer = layerIdx; choke = chokeGroup;
        auto P = [&] (int i) { return s[(size_t) i]; };
        vel = std::clamp (vel, 0.0f, 1.0f);
        float g = kGain * std::pow (10.0f, (P (iLevel) + padGainDb) / 20.0f);
        // tasovaikutus: virvelin oma velocity (rungon voima) on jo mallissa, tämä skaalaa loput
        g *= 1.0f - P (iSnVelLevel) * 0.6f * (1.0f - std::pow (vel, 1.5f));
        const float pan = std::clamp (P (iPan) + padPan, -1.0f, 1.0f);
        gL = g * std::cos ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        gR = g * std::sin ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        wait = (int) (P (iDelay) * 0.001 * fs);
        sn.trigger (snareParams (s, vel), hitSeed * 37u + (uint32_t) layerIdx);
        active = true;
    }
    void release (double sec = 0.005) { sn.release (sec); }
    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (wait > 0) { --wait; continue; }
            float l, r; sn.tick (l, r);
            outL[i] += l * gL; outR[i] += r * gR;
            if (! sn.active()) { active = false; return; }
        }
    }

private:
    static constexpr float kGain = 1.1f;
    double fs = 48000;
    kdrum::Snare sn;
    float gL = 1, gR = 1;
    int wait = 0;
};

// ---------------------------------------------------------------------------
// Oheisrummut: kdrum::Perc (modaalisynteesi) -> taso ja panorointi
class PercVoice
{
public:
    bool active = false;
    int pad = 0, layer = 0, choke = 0;
    uint32_t age = 0;

    void prepare (double sampleRate) { fs = sampleRate; pc.prepare (fs); active = false; }
    void start (const LayerSnap& s, int padIdx, int layerIdx, int chokeGroup, float padGainDb, float padPan, float vel, uint32_t hitSeed)
    {
        pad = padIdx; layer = layerIdx; choke = chokeGroup;
        auto P = [&] (int i) { return s[(size_t) i]; };
        const float g = kGain * std::pow (10.0f, (P (iLevel) + padGainDb) / 20.0f);
        const float pan = std::clamp (P (iPan) + padPan, -1.0f, 1.0f);
        gL = g * std::cos ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        gR = g * std::sin ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421f;
        wait = (int) (P (iDelay) * 0.001 * fs);
        pc.trigger (percParams (s, std::clamp (vel, 0.0f, 1.0f)), hitSeed * 41u + (uint32_t) layerIdx);
        active = pc.active();
    }
    void release (double sec = 0.005) { pc.release (sec); }
    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (wait > 0) { --wait; continue; }
            float l, r; pc.tick (l, r);
            outL[i] += l * gL; outR[i] += r * gR;
            if (! pc.active()) { active = false; return; }
        }
    }

private:
    static constexpr float kGain = 1.2f;
    double fs = 48000;
    kdrum::Perc pc;
    float gL = 1, gR = 1;
    int wait = 0;
};

// ---------------------------------------------------------------------------
class Engine
{
public:
    explicit Engine (int numVoices = 24, int numHats = 12, int numKicks = 8, int numSnares = 8, int numSamples = 16, int numPercs = 16) : voices ((size_t) numVoices), hats ((size_t) numHats), kicks ((size_t) numKicks), snares ((size_t) numSnares), samples ((size_t) numSamples), percs ((size_t) numPercs) {}
    void setSampleBank (const SampleBank* b) { sampleBank = b; }   // SAMPLER-MODUULI
    void setTempo (double b) { bpm = b; mixer.setTempo (b); }
    // MIXER-MODUULI: padien ketjut, väylät ja master (tilannekuva viestisäikeeltä tai lohkon alussa)
    void setMix (const MixSnap& m) { mixer.set (m, bpm); }
    void resetFx() { mixer.silence(); }   // ei äänisäikeessä (kaikujen puskurit)
    Mixer mixer;
    // reaaliaikamoottori: valmiit ROMit viestisäikeeltä (offline-moottori rakentaa itse)
    void setRomBank (HatRomBank* b) { bank = b; }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& v : voices) v.prepare (fs);
        for (auto& h : hats) h.prepare (fs);
        for (auto& k : kicks) k.prepare (fs);
        for (auto& sv : snares) sv.prepare (fs);
        for (auto& sm : samples) sm.prepare (fs);   // SAMPLER-MODUULI
        for (auto& pv : percs) pv.prepare (fs);
        mixer.prepare (fs);   // MIXER-MODUULI
        kdrum::ensureMetalNoise();   // 909 METAL -kohinan taulukko (kerran, ei äänisäikeessä)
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
        mixer.scTrigger (pad);   // MIXER-MODUULI: sidechain-verho padeille, jotka kuuntelevat tätä padia
        if (choke > 0)
        {
            // v0.37 CHOKE FADE: katkaistavan padin oma häivytysaika (0 = äänityypin nopea oletus, 4-10 ms)
            auto fd = [this] (int q, double def) { const float s = chokeSec[(size_t) std::clamp (q, 0, kPads - 1)]; return s > 0.0f ? (double) s : def; };
            for (auto& v : voices) if (v.active && v.choke == choke && v.pad != pad) v.release (fd (v.pad, 0.004));
            for (auto& h : hats) if (h.active && h.choke == choke && h.pad != pad) h.release (fd (h.pad, 0.01));
            for (auto& k : kicks) if (k.active && k.choke == choke && k.pad != pad) k.release (fd (k.pad, 0.005));
            for (auto& sv : snares) if (sv.active && sv.choke == choke && sv.pad != pad) sv.release (fd (sv.pad, 0.005));
            for (auto& sm : samples) if (sm.active && sm.choke == choke && sm.pad != pad) sm.release (fd (sm.pad, 0.005));   // SAMPLER-MODUULI
            for (auto& pv : percs) if (pv.active && pv.choke == choke && pv.pad != pad) pv.release (fd (pv.pad, 0.005));
        }
        for (int l = 0; l < kLayers; ++l)
        {
            const auto& s = layers[(size_t) l];
            if (s[iMute] > 0.5f) continue;
            if ((int) s[iGen] == gHat)
            {
                // sama pad+kerros: sama ääni alkaa alusta (909:n tapaan)
                HatVoice* hv = nullptr;
                for (auto& h : hats) if (h.active && h.pad == pad && h.layer == l) { hv = &h; break; }
                if (! hv) hv = &freeHat();
                hv->start (s, pad, l, choke, padGainDb, padPan, vel, hitSeed, bank);
                hv->age = ++counter;
                continue;
            }
            if ((int) s[iGen] == gKick)
            {
                // sama pad+kerros: edellinen kick häivytetään (monofoninen kuten rumpukoneissa)
                for (auto& k : kicks) if (k.active && k.pad == pad && k.layer == l) k.release();
                auto& kv = freeKick();
                kv.start (s, pad, l, choke, padGainDb, padPan, vel, hitSeed, bpm);
                kv.age = ++counter;
                continue;
            }
            if ((int) s[iGen] == gPerc)
            {
                if (! percParamsValid (s)) continue;
                // sama pad+kerros soi enintään kahdesti päällekkäin (käsirummut saavat soida yli)
                int same = 0; PercVoice* oldest = nullptr;
                for (auto& pv : percs) if (pv.active && pv.pad == pad && pv.layer == l) { ++same; if (! oldest || pv.age < oldest->age) oldest = &pv; }
                if (same >= 2 && oldest) oldest->release();
                PercVoice* f = nullptr;
                for (auto& pv : percs) if (! pv.active) { f = &pv; break; }
                if (! f) { f = &percs[0]; for (auto& pv : percs) if (pv.age < f->age) f = &pv; }
                f->start (s, pad, l, choke, padGainDb, padPan, vel, hitSeed);
                f->age = ++counter;
                continue;
            }
            if ((int) s[iGen] == gSample)   // SAMPLER-MODUULI
            {
                const auto* d = sampleBank ? sampleBank->get ((int) std::lround (s[iSmId])) : nullptr;
                if (d == nullptr || ! sampleParamsValid (s)) continue;
                for (auto& sm : samples) if (sm.active && sm.pad == pad && sm.layer == l) sm.release();
                SampleVoice* f = nullptr;
                for (auto& sm : samples) if (! sm.active) { f = &sm; break; }
                if (! f) { f = &samples[0]; for (auto& sm : samples) if (sm.age < f->age) f = &sm; }
                f->start (s, d, pad, l, choke, padGainDb, padPan, vel);
                f->age = ++counter;
                continue;
            }
            if ((int) s[iGen] == gSnare)
            {
                if (! snareParamsValid (s)) continue;
                // sama pad+kerros: edellinen häivytetään (nopeat rullaukset eivät puuroudu)
                for (auto& sv : snares) if (sv.active && sv.pad == pad && sv.layer == l) sv.release();
                SnareVoice* f = nullptr;
                for (auto& sv : snares) if (! sv.active) { f = &sv; break; }
                if (! f) { f = &snares[0]; for (auto& sv : snares) if (sv.age < f->age) f = &sv; }
                f->start (s, pad, l, choke, padGainDb, padPan, vel, hitSeed);
                f->age = ++counter;
                continue;
            }
            if ((int) s[iGen] != gClap) continue;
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

    // step >= 0: sekvensserin askel, jonka parametrilukot (v0.38, Steps.h) korvaavat arvot tämän iskun ajaksi
    void triggerFromKit (const Kit& kit, int pad, float vel, uint32_t hitSeed, float extraDb = 0.0f, int step = -1)
    {
        std::array<LayerSnap, kLayers> L;
        const auto& p = kit.pad[(size_t) pad];
        for (int l = 0; l < kLayers; ++l) readLayer (p.layer[(size_t) l], L[(size_t) l]);
        float panNow = p.p[pPan].load();
        if (step >= 0 && step < kSteps)
        {
            const auto& x = kit.seqx[(size_t) pad][(size_t) step];
            for (int i = 0; i < steps::kLocks; ++i)
            {
                const int t = x.lt[(size_t) i].load();
                if (t == steps::ltNone) continue;
                const float v = x.lv[(size_t) i].load();
                if (t == steps::ltLevel) extraDb += std::clamp (v, -60.0f, 24.0f);
                else if (t == steps::ltPan) panNow = std::clamp (v, -1.0f, 1.0f);
                else if (t >= steps::ltLayer)
                {
                    const int li = (t - steps::ltLayer) / kLayerFloats, idx = (t - steps::ltLayer) % kLayerFloats;
                    if (li < kLayers && idx != iGen) L[(size_t) li][(size_t) idx] = v;
                }
            }
        }
        // v0.36: padin velocity-käyrä (+ = hiljaiset iskut kovempaa: eksponentti alle 1; - = päinvastoin)
        if (const float vc = std::clamp (p.p[pVelCurve].load(), -1.0f, 1.0f); std::abs (vc) > 0.005f) vel = std::pow (std::clamp (vel, 0.0f, 1.0f), std::exp2 (-2.0f * vc));
        const int ch = (int) p.p[pChoke].load();
        if (ch > 0) for (int q = 0; q < kPads; ++q) chokeSec[(size_t) q] = 0.001f * std::clamp (kit.pad[(size_t) q].p[pChokeFade].load(), 0.0f, 2000.0f);   // v0.37
        triggerPad (pad, L, ch, p.p[pLevel].load() + extraDb, panNow, vel, hitSeed);
    }

    // MIXER-MODUULI: äänet renderöidään padikohtaisiin puskureihin, sitten padin ketju, väylät ja master
    // auxL / auxR: multi-out-väylät (kAuxOuts kpl, nullptr = ei käytössä -> pääväylä). Osoittimet tämän kutsun alkuun.
    void render (float* L, float* R, int n, float* const* auxL = nullptr, float* const* auxR = nullptr)
    {
        for (int off = 0; off < n; off += Mixer::kBlk)
        {
            const int m = std::min (Mixer::kBlk, n - off);
            for (int p = 0; p < kPads; ++p) used[(size_t) p] = false;
            auto into = [&] (auto& v) {
                const int p = std::clamp (v.pad, 0, kPads - 1);
                if (! used[(size_t) p]) { used[(size_t) p] = true; std::fill_n (pL[(size_t) p].data(), m, 0.0f); std::fill_n (pR[(size_t) p].data(), m, 0.0f); }
                v.render (pL[(size_t) p].data(), pR[(size_t) p].data(), m); };
            for (auto& v : voices) if (v.active) into (v);
            for (auto& h : hats) if (h.active) into (h);
            for (auto& k : kicks) if (k.active) into (k);
            for (auto& sv : snares) if (sv.active) into (sv);
            for (auto& sm : samples) if (sm.active) into (sm);   // SAMPLER-MODUULI
            for (auto& pv : percs) if (pv.active) into (pv);
            mixer.beginBlock (m);
            for (int p = 0; p < kPads; ++p)
            {
                if (! used[(size_t) p]) { std::fill_n (pL[(size_t) p].data(), m, 0.0f); std::fill_n (pR[(size_t) p].data(), m, 0.0f); }
                const int o = mixer.padOut (p) - 1;
                const bool aux = o >= 0 && auxL != nullptr && auxL[o] != nullptr;
                mixer.mixPad (p, pL[(size_t) p].data(), pR[(size_t) p].data(), aux ? auxL[o] + off : L + off, aux ? auxR[o] + off : R + off, m, used[(size_t) p]);
            }
            mixer.endBlock (L + off, R + off, m);
        }
    }
    bool anyActive() const
    {
        for (auto& v : voices) if (v.active) return true;
        for (auto& h : hats) if (h.active) return true;
        for (auto& k : kicks) if (k.active) return true;
        for (auto& sv : snares) if (sv.active) return true;
        for (auto& sm : samples) if (sm.active) return true;
        for (auto& pv : percs) if (pv.active) return true;
        return mixer.tailActive();   // MIXER-MODUULI: kaikujen ja viiveen häntä
    }
    void allOff() { for (auto& v : voices) v.active = false; for (auto& h : hats) h.active = false; for (auto& k : kicks) k.active = false; for (auto& sv : snares) sv.active = false; for (auto& sm : samples) sm.active = false; for (auto& pv : percs) pv.active = false; }

private:
    float coef (double sec) const { return 1.0f - (float) std::exp (-1.0 / (sec * fs)); }
    ClapVoice& freeVoice()
    {
        for (auto& v : voices) if (! v.active) return v;
        ClapVoice* o = &voices[0];
        for (auto& v : voices) if (v.age < o->age) o = &v;
        return *o;
    }
    HatVoice& freeHat()
    {
        for (auto& h : hats) if (! h.active) return h;
        HatVoice* o = &hats[0];
        for (auto& h : hats) if (h.age < o->age) o = &h;
        return *o;
    }
    std::vector<ClapVoice> voices;
    std::vector<HatVoice> hats;
    std::vector<KickVoice> kicks;
    std::vector<SnareVoice> snares;
    std::vector<SampleVoice> samples;   // SAMPLER-MODUULI
    std::vector<PercVoice> percs;
    std::array<std::array<float, Mixer::kBlk>, kPads> pL {}, pR {};   // MIXER-MODUULI
    std::array<bool, kPads> used {};
    const SampleBank* sampleBank = nullptr;
    double bpm = 120.0;
    KickVoice& freeKick()
    {
        // vapaa (ei soi tai häipyy), muuten vanhin
        for (auto& k : kicks) if (! k.active) return k;
        KickVoice* o = &kicks[0];
        for (auto& k : kicks) if (k.age < o->age) o = &k;
        return *o;
    }
    HatRomBank* bank = nullptr;
    double fs = 48000;
    uint32_t counter = 0;
    std::array<float, kPads> chokeSec {};   // v0.37: padien choke-häivytys s (0 = oletus), päivitetään iskussa kitistä
};

// Tilannekuva padin kerroksista (offline-renderöintiin)
inline std::array<LayerSnap, kLayers> padSnap (const Kit& kit, int pad)
{
    std::array<LayerSnap, kLayers> L;
    for (int l = 0; l < kLayers; ++l) readLayer (kit.pad[(size_t) pad].layer[(size_t) l], L[(size_t) l]);
    return L;
}

// Renderöi yhden iskun loppuun asti (WAV-tallennus, esikatselu, testit). Palauttaa näytteiden määrän.
// pad = padin numero (sen ketju ja sendit); kutsuja asettaa mikserin (setMix) ensin, muuten ketjut ovat neutraalit.
inline int renderHit (Engine& eng, const std::array<LayerSnap, kLayers>& layers, float padGainDb, float padPan, float vel, uint32_t seed,
                      std::vector<float>& L, std::vector<float>& R, double maxSec = 6.0, int pad = 0)
{
    eng.allOff();
    eng.resetFx();   // MIXER-MODUULI: edellisen iskun kaiut pois
    eng.triggerPad (std::clamp (pad, 0, kPads - 1), layers, 0, padGainDb, padPan, vel, seed);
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

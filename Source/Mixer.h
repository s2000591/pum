// MIXER-MODUULI: padien insert-ketjut, send-väylät (kaiku, viive) ja master (kompressori, monikaista, limitteri).
// Ei JUCEa. Engine renderöi äänet padikohtaisiin puskureihin ja kutsuu Mixeriä. Parametrit:
//   padin taulukossa (PadData::p) indeksit 4..25: EQ (3 kaistaa), kompressori, clipperi, sendit
//   kitin mikseritaulukossa (Kit::mix): väylät ja master
// Neutraaleilla arvoilla padi summautuu suoraan (ei laskentaa). Katso docs/SUUNNITELMA.md (Efektit ja mikseri).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "Comps.h"
#include "ParamEq.h"
#include "Reverbs.h"
#include "Delays.h"
#include "Phase.h"
#include "Stretch.h"

namespace pum
{
// --- padin efektit (PadData::p)
enum PadFxIdx
{
    pEqBase = 4,                     // kaista b: tyyppi, taajuus, vahvistus, Q = pEqBase + 4 * b + 0..3
    pCompModel = 16, pCompThr, pCompRatio, pCompAtk, pCompRel, pCompMakeup, pCompMix,
    pClip = 23, pSendRev = 24, pSendDly = 25,
    pOut = 26,                       // lähtö: 0 = MAIN, 1..7 = OUT 2..8 (multi-out)
    pFxBypass = 27,                  // 1 = padin ketju ja sendit ohi (äänen suunnittelu kuivana)
    pRotate = 28, pDisperse = 29, pDispHz = 30, pPhaseBand = 31,   // vaiheenkiertäjä (EQ:n jälkeen, ennen kompressoria)
    pStretch = 32, pGrainMs = 33, pStretchMix = 34, pStretchJit = 35,   // aikavenytys (ketjun alussa)
    pMute = 36, pSolo = 37,          // mikserinäkymä: 1 = päällä (ei koske WAV-tallennusta)
    pQuick1 = 38, pQuick2 = 39,      // mikserinäkymän omat pikasäätimet: kerroksen parametri + 1 (0 = tyhjä)
    pTrAtk = 40, pTrSus = 41,        // v0.24 transienttimuokkain -1..1 (vaiheenkiertäjän jälkeen, ennen kompressoria)
    pGroup = 42,                     // v0.24 mikserin kanavaryhmä 0 = ei, 1..4
    pScSrc = 43, pScDepth = 44,      // v0.29 sidechain: lähdepadi (0 = pois, 1..16) ja syvyys dB; verho ks. mScHold / mScRel / mScShape
    pSendPre = 45,                   // v0.36 sendit: 0 = POST (mute, solo ja sidechain vaikuttavat), 1 = PRE (ennen niitä)
    pVelCurve = 46,                  // v0.36 padin velocity-käyrä -1..1 (+ = hiljaiset iskut kovempaa, - = vain kovat iskut kuuluvat)
    pChokeFade = 47,                 // v0.37 choke-häivytys ms (tämä padi katkaistaessa; 0 = nopea oletus 4-10 ms)
    pFxFirst = pEqBase, pFxLast = pChokeFade,   // kaikki 48 paikkaa käytössä
};
constexpr int kAuxOuts = 7;
inline const char* const* outNames() { static const char* n[] = { "MAIN", "OUT 2", "OUT 3", "OUT 4", "OUT 5", "OUT 6", "OUT 7", "OUT 8" }; return n; }
constexpr int pEq (int band, int k) { return pEqBase + 4 * band + k; }
enum { eqT = 0, eqF, eqG, eqQ };

// --- kitin mikseri (Kit::mix)
enum MixIdx
{
    mRevType = 0, mRevSize, mRevDecay, mRevTone, mRevLevel,
    mDlyTime, mDlyFb, mDlyTone, mDlyMode, mDlyLevel,
    mCompModel, mCompThr, mCompRatio, mCompAtk, mCompRel, mCompMakeup, mCompMix,
    mMbLow, mMbMid, mMbHigh, mMbSpeed, mMbMix, mMbXLo, mMbXHi, mMbModel,
    mLimit,
    mBypass,                         // 1 = kaikki efektit ohi (padien ketjut, väylät, master)
    mPhRot, mPhBand,                 // v0.24 masterin vaihekierto (asteet) ja kaista (Hz, 0 = koko signaali); ennen monikaistaa
    mScHold, mScRel, mScShape,       // v0.29 sidechain-verho (yhteinen): pito ms, palautuminen ms, muoto 0 = COMP, 1 = GATE
    mTape,                           // v0.30 masterin nauhaväri 0..1 (kompressorin jälkeen, ennen limitteriä)
    mRevGate,                        // v0.36 gated reverb: kaiun paluu sulkeutuu näin monta ms viimeisen iskun jälkeen (0 = pois)
    mRevScSrc, mRevScDepth, mDlyScSrc, mDlyScDepth,   // v0.39 paluuväylien sidechain: lähdepadi (0 = pois, 1..16) ja syvyys dB
    kMixUsed,
};
constexpr int kMixFloats = 48;   // v0.30: 32 -> 48 (vanhat tilat: puuttuvat arvot = oletukset)
static_assert (kMixUsed <= kMixFloats, "mikseri ei mahdu");

inline const char* const* scSrcNames() { static const char* n[] = { "OFF", "PAD 01", "PAD 02", "PAD 03", "PAD 04", "PAD 05", "PAD 06", "PAD 07", "PAD 08", "PAD 09", "PAD 10", "PAD 11", "PAD 12", "PAD 13", "PAD 14", "PAD 15", "PAD 16" }; return n; }   // v0.39
inline const char* const* fxOnNames() { static const char* n[] = { "ON", "BYPASS" }; return n; }
inline const char* const* revTypeNames() { static const char* n[] = { "ROOM", "PLATE", "HALL" }; return n; }
inline const char* const* dlyModeNames() { static const char* n[] = { "STEREO", "PING-PONG", "CROSS" }; return n; }
inline const char* const* dlyTimeNames()
{
    static const char* n[] = { "1/32", "1/16 T", "1/16", "1/8 T", "1/16 D", "1/8", "1/4 T", "1/8 D", "1/4", "1/4 D", "1/2" };
    return n;
}
constexpr int kDlyTimes = 11;
inline double dlyQuarters (int i)
{
    static const double q[] = { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.375, 0.5, 2.0 / 3.0, 0.75, 1.0, 1.5, 2.0 };
    return q[std::clamp (i, 0, kDlyTimes - 1)];
}
inline const char* const* compModelNames()
{
    static const char* n[kfx::cmCount]; static bool init = false;
    if (! init) { for (int i = 0; i < kfx::cmCount; ++i) n[i] = kfx::compModelName (i); init = true; }
    return n;
}
inline const char* const* eqTypeNames()
{
    static const char* n[kfx::eqCount]; static bool init = false;
    if (! init) { for (int i = 0; i < kfx::eqCount; ++i) n[i] = kfx::eqTypeName (i); init = true; }
    return n;
}

// oletukset: kaistat valmiina (shelf, peak, shelf) mutta 0 dB = ohi; kompressori suhteella 1 = ohi
inline void padFxDefaults (float* p)
{
    const float t[3] = { (float) kfx::eqLowShelf, (float) kfx::eqPeak, (float) kfx::eqHighShelf };
    const float f[3] = { 100.0f, 1000.0f, 6000.0f }, q[3] = { 0.707f, 1.0f, 0.707f };
    for (int b = 0; b < 3; ++b) { p[pEq (b, eqT)] = t[b]; p[pEq (b, eqF)] = f[b]; p[pEq (b, eqG)] = 0.0f; p[pEq (b, eqQ)] = q[b]; }
    p[pCompModel] = 0; p[pCompThr] = -18; p[pCompRatio] = 1; p[pCompAtk] = 5; p[pCompRel] = 150; p[pCompMakeup] = 0; p[pCompMix] = 1;
    p[pClip] = 0; p[pSendRev] = 0; p[pSendDly] = 0; p[pOut] = 0; p[pFxBypass] = 0;
    p[pRotate] = 0; p[pDisperse] = 0; p[pDispHz] = 150; p[pPhaseBand] = 0;
    p[pStretch] = 1; p[pGrainMs] = 40; p[pStretchMix] = 1; p[pStretchJit] = 0;
    p[pMute] = 0; p[pSolo] = 0; p[pQuick1] = 0; p[pQuick2] = 0; p[pTrAtk] = 0; p[pTrSus] = 0; p[pGroup] = 0;
    p[pScSrc] = 0; p[pScDepth] = 12; p[pSendPre] = 0; p[pVelCurve] = 0; p[pChokeFade] = 0;
}
inline void mixDefaults (float* m)
{
    for (int i = 0; i < kMixFloats; ++i) m[i] = 0.0f;
    m[mRevType] = 0; m[mRevSize] = 0.5f; m[mRevDecay] = 1.2f; m[mRevTone] = 0.5f; m[mRevLevel] = 0;
    m[mDlyTime] = 5; m[mDlyFb] = 0.35f; m[mDlyTone] = 0.5f; m[mDlyMode] = 1; m[mDlyLevel] = 0;
    m[mCompModel] = (float) kfx::cmVcaBus; m[mCompThr] = -18; m[mCompRatio] = 1; m[mCompAtk] = 10; m[mCompRel] = 300; m[mCompMakeup] = 0; m[mCompMix] = 1;
    m[mMbLow] = 0; m[mMbMid] = 0; m[mMbHigh] = 0; m[mMbSpeed] = 0.5f; m[mMbMix] = 1; m[mMbXLo] = 150; m[mMbXHi] = 2500; m[mMbModel] = 0;
    m[mLimit] = 0;
    m[mPhRot] = 0; m[mPhBand] = 120;
    m[mScHold] = 20; m[mScRel] = 250; m[mScShape] = 0;
    m[mRevScSrc] = 0; m[mRevScDepth] = 12; m[mDlyScSrc] = 0; m[mDlyScDepth] = 12;
}

// tilannekuva äänisäikeelle
struct MixSnap
{
    std::array<std::array<float, kPadFloats>, 16> pad {};   // padin taulukko
    std::array<float, kMixFloats> mix {};
};

// EQ:n kaista padin arvoista (myös käyrän piirto)
inline kfx::ParamEq::Band eqBandFrom (const float* p, int b)
{
    kfx::ParamEq::Band k;
    k.type = std::clamp ((int) std::lround (p[pEq (b, eqT)]), 0, (int) kfx::eqCount - 1);
    k.hz = std::clamp ((double) p[pEq (b, eqF)], 20.0, 20000.0);
    k.db = std::clamp ((double) p[pEq (b, eqG)], -24.0, 24.0);
    k.q = std::clamp ((double) p[pEq (b, eqQ)], 0.1, 18.0);
    return k;
}

class Mixer
{
public:
    static constexpr int kPadsN = 16, kBlk = 256;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& c : pads) { c.eq.prepare (fs); c.ph.prepare (fs); c.st.prepare (fs, 4.0); c.comp.prepare (fs); c.tail = 0; }
        room.prepare (fs); plate.prepare (fs); hall.prepare (fs);
        dly.prepare (fs, 4.0);
        mComp.prepare (fs); mb.prepare (fs); lim.prepare (fs); mPh.prepare (fs);
        auto cf = [this] (double sec) { return 1.0 - std::exp (-1.0 / (sec * fs)); };
        trF1 = cf (0.0003); trF2 = cf (0.02); trS1 = cf (0.015); trS2 = cf (0.25);
        last = {}; first = true; revTail = dlyTail = 0;
        set (cur, bpm);
    }
    void setTempo (double b) { if (std::abs (b - bpm) > 1e-6) { bpm = b; dirtyDly = true; } }

    // uusi tilannekuva (kertoimet lasketaan vain muuttuneille)
    void set (const MixSnap& s, double tempo)
    {
        setTempo (tempo);
        if (! first && s.mix[mBypass] != last.mix[mBypass]) for (auto& pa : last.pad) pa[pFxBypass] = -1.0f;   // ohituksen muutos: padit uudelleen
        for (int p = 0; p < kPadsN; ++p)
        {
            const auto& a = s.pad[(size_t) p];
            if (! first && std::equal (a.begin() + pFxFirst, a.begin() + pFxLast + 1, last.pad[(size_t) p].begin() + pFxFirst)) continue;
            auto& c = pads[(size_t) p];
            for (int b = 0; b < 3; ++b) c.eq.set (b, eqBandFrom (a.data(), b));
            kfx::KompMalli::Params cp;
            cp.model = std::clamp ((int) std::lround (a[pCompModel]), 0, (int) kfx::cmCount - 1);
            cp.thrDb = a[pCompThr]; cp.ratio = std::max (1.0f, a[pCompRatio]); cp.attackMs = a[pCompAtk]; cp.releaseMs = a[pCompRel];
            cp.makeupDb = a[pCompMakeup]; cp.mix = a[pCompMix];
            c.comp.set (cp);
            kfx::Vaihekierto::Params vp;
            vp.rotateDeg = a[pRotate]; vp.stages = std::clamp ((int) std::lround (a[pDisperse]), 0, 32);
            vp.dispHz = a[pDispHz] >= 20.0f ? a[pDispHz] : 150.0; vp.bandHz = a[pPhaseBand] >= 20.0f ? a[pPhaseBand] : 0.0;
            c.ph.set (vp);
            kfx::Venytys::Params sp;
            sp.stretch = std::clamp (a[pStretch], 1.0f, 8.0f); sp.grainMs = std::clamp (a[pGrainMs], 5.0f, 200.0f);
            sp.mix = std::clamp (a[pStretchMix], 0.0f, 1.0f); sp.jitter = std::clamp (a[pStretchJit], 0.0f, 1.0f);
            c.st.set (sp);
            c.trA = std::clamp (a[pTrAtk], -1.0f, 1.0f); c.trS = std::clamp (a[pTrSus], -1.0f, 1.0f);
            c.trOn = std::abs (c.trA) > 0.005f || std::abs (c.trS) > 0.005f;
            c.clipOn = a[pClip] > 0.01f; c.clipG = std::pow (10.0f, a[pClip] / 20.0f);
            c.sRev = std::max (0.0f, a[pSendRev]); c.sDly = std::max (0.0f, a[pSendDly]);
            c.out = std::clamp ((int) std::lround (a[pOut]), 0, kAuxOuts);
            c.scSrc = std::clamp ((int) std::lround (a[pScSrc]), 0, kPadsN); if (c.scSrc == p + 1) c.scSrc = 0;   // ei omasta iskusta
            c.scDepth = std::clamp (a[pScDepth], 0.0f, 36.0f);
            c.sendPre = a[pSendPre] > 0.5f;
            c.fx = c.st.active() || c.eq.active() || c.ph.active() || c.trOn || c.comp.active() || c.clipOn;
            if (a[pFxBypass] > 0.5f || s.mix[mBypass] > 0.5f) { c.fx = false; c.sRev = c.sDly = 0.0f; }   // ohitus
        }
        // mute / solo: tavoitetaso padille (pehmeä häivytys mixPadissa)
        bool anySolo = false;
        for (auto& a : s.pad) anySolo = anySolo || a[pSolo] > 0.5f;
        for (int p = 0; p < kPadsN; ++p)
        {
            const auto& a = s.pad[(size_t) p];
            pads[(size_t) p].gT = (a[pMute] > 0.5f || (anySolo && a[pSolo] <= 0.5f)) ? 0.0f : 1.0f;
            if (first) pads[(size_t) p].g = pads[(size_t) p].gT;
        }
        const auto& m = s.mix;
        bypassAll = m[mBypass] > 0.5f;
        if (first || ! std::equal (m.begin(), m.end(), last.mix.begin()) || dirtyDly)
        {
            revType = std::clamp ((int) std::lround (m[mRevType]), 0, 2);
            const double size = std::clamp ((double) m[mRevSize], 0.0, 1.0), dec = std::clamp ((double) m[mRevDecay], 0.1, 10.0), tone = std::clamp ((double) m[mRevTone], 0.0, 1.0);
            room.set (size, std::min (3.0, dec), 1.0 - tone, 0.5, 0.35, 0.8, 1.0);
            plate.set (size, std::clamp ((dec - 0.2) / 5.0, 0.0, 1.0), 0.8 * (1.0 - tone), 0.85, 0.75, 0.3, 1.0);
            hall.set (size, dec, tone, 0.7, 0.3, 1.0, 0.4, 1.0);
            revG = m[mRevLevel] <= -59.9f ? 0.0f : std::pow (10.0f, m[mRevLevel] / 20.0f);
            const double sec = dlyQuarters ((int) std::lround (m[mDlyTime])) * 60.0 / std::clamp (bpm, 30.0, 300.0);
            dly.set (std::clamp (sec, 0.005, 3.9), 1.0, std::clamp ((double) m[mDlyFb], 0.0, 1.0), 1.0);
            dly.setMode (std::clamp ((int) std::lround (m[mDlyMode]), 0, 2));
            const double t = std::clamp ((double) m[mDlyTone], 0.0, 1.0);
            dly.setFilters (40.0 + 360.0 * (1.0 - t) * (1.0 - t), 2000.0 * std::pow (8.0, t));
            dlyG = m[mDlyLevel] <= -59.9f ? 0.0f : std::pow (10.0f, m[mDlyLevel] / 20.0f);
            kfx::KompMalli::Params cp;
            cp.model = std::clamp ((int) std::lround (m[mCompModel]), 0, (int) kfx::cmCount - 1);
            cp.thrDb = m[mCompThr]; cp.ratio = std::max (1.0f, m[mCompRatio]); cp.attackMs = m[mCompAtk]; cp.releaseMs = m[mCompRel];
            cp.makeupDb = m[mCompMakeup]; cp.mix = m[mCompMix];
            mComp.set (cp);
            {
                kfx::Vaihekierto::Params vp; vp.rotateDeg = m[mPhRot]; vp.stages = 0; vp.dispHz = 150.0; vp.bandHz = m[mPhBand] >= 20.0f ? m[mPhBand] : 0.0;
                mPh.set (vp); mPhOn = std::abs (m[mPhRot]) > 0.5f && std::abs (m[mPhRot] - 360.0f) > 0.5f;
            }
            {
                const double ta = std::clamp ((double) m[mTape], 0.0, 1.0);
                tapeOn = ta > 0.005;
                tpLoA = 1.0 - std::exp (-2.0 * 3.141592653589793 * 60.0 / fs); tpLoG = (std::pow (10.0, 3.7 / 20.0) - 1.0) * ta;
                tpHiA = 1.0 - std::exp (-2.0 * 3.141592653589793 * 5000.0 / fs); tpHiG = 0.22 * ta; tpD = 1.0 + 0.8 * ta;
            }
            rvGateN = m[mRevGate] >= 1.0f ? (int) (std::clamp ((double) m[mRevGate], 1.0, 2000.0) * 0.001 * fs) : 0;
            rvGateA = (float) (1.0 - std::exp (-1.0 / (0.005 * fs)));
            scHoldN = std::clamp ((double) m[mScHold], 0.0, 500.0) * 0.001 * fs;
            scRelN = (m[mScRel] < 1.0f ? 250.0 : std::clamp ((double) m[mScRel], 10.0, 2000.0)) * 0.001 * fs;
            scGate = m[mScShape] > 0.5f; scSm = 1.0 - std::exp (-1.0 / (0.0015 * fs));   // 1,5 ms:n pehmennys: ei naksu pudotuksessa
            for (int b = 0; b < 2; ++b)   // v0.39 paluuväylät
            {
                retSc[(size_t) b].src = std::clamp ((int) std::lround (m[b == 0 ? mRevScSrc : mDlyScSrc]), 0, kPadsN);
                retSc[(size_t) b].depth = std::clamp (m[b == 0 ? mRevScDepth : mDlyScDepth], 0.0f, 36.0f);
            }
            kfx::Monikaista::Params mp;
            mp.low = m[mMbLow]; mp.mid = m[mMbMid]; mp.high = m[mMbHigh]; mp.speed = m[mMbSpeed]; mp.mix = m[mMbMix];
            mp.xLo = std::clamp ((double) m[mMbXLo], 40.0, 1000.0); mp.xHi = std::clamp ((double) m[mMbXHi], 500.0, 12000.0);
            mp.model = std::clamp ((int) std::lround (m[mMbModel]), 0, (int) kfx::cmCount - 1);
            mb.set (mp);
            bAlo = 1.0 - std::exp (-2.0 * 3.141592653589793 * mp.xLo / fs); bAhi = 1.0 - std::exp (-2.0 * 3.141592653589793 * mp.xHi / fs);   // v0.39
            // limitteri: tulon vahvistus kohti -0,3 dBFS:n kattoa
            limOn = m[mLimit] > 0.01f;
            limIn = std::pow (10.0f, m[mLimit] / 20.0f);
            kfx::KompMalli::Params lp; lp.model = kfx::cmClean; lp.thrDb = -1.0; lp.ratio = 50.0; lp.attackMs = 0.05; lp.releaseMs = 60.0; lp.makeupDb = 0.0;
            lim.set (lp);
            dirtyDly = false;
        }
        last = s; first = false; cur = s;
    }

    // SIDECHAIN (v0.29): lähdepadin isku käynnistää verhon; sitä kuuntelevat padit vaimenevat DEPTH dB ja palautuvat.
    // Verho on mitattu oikeista sidechain-luupeista (docs/SAMPLEPAKETIT.md): nopea pudotus, pito, sitten COMP = tasainen
    // eksponentiaalinen palautuminen (dbx) tai GATE = pohja pysyy ja palautuu nopeasti lopussa (DS201).
    void scTrigger (int p) { if (p >= 0 && p < kPadsN) scAge[(size_t) p] = -(double) prevN; }
    double scEnv (double age) const
    {
        if (age < scHoldN) return 1.0;
        const double t = (age - scHoldN) / scRelN;
        if (scGate) return t < 0.7 ? 1.0 - 0.15 * (t / 0.7) : std::max (0.0, 0.85 * (1.0 - (t - 0.7) / 0.3));
        return t > 4.0 ? 0.0 : std::exp (-2.3 * t);   // REL = aika, jossa vaimennuksesta on jäljellä 10 %
    }
    float scGainDb (int p) const { return pads[(size_t) p].duckDb; }   // mittari: nykyinen vaimennus dB (>= 0)
    float retScDb (int b) const { return retSc[(size_t) b].duckDb; }    // v0.39: paluuväylä 0 = REV, 1 = DLY
    // v0.39: paluuväylän sidechain (sama verho kuin padeilla), näyte i lohkon alusta
    struct RetSc { int src = 0; float depth = 12, duckDb = 0; double g = 1.0; bool on = false; };
    void retScBegin (RetSc& d)
    {
        const double a = d.src > 0 ? scAge[(size_t) (d.src - 1)] : 1e12;
        d.on = d.src > 0 && d.depth > 0.05f && ! bypassAll && (a < scHoldN + 4.0 * scRelN || d.g < 0.9995);
        if (! d.on) { d.g = 1.0; d.duckDb = 0.0f; }
    }
    float retScGain (RetSc& d, int i)
    {
        if (! d.on) return 1.0f;
        const double tg = std::pow (10.0, -d.depth * scEnv (scAge[(size_t) (d.src - 1)] + i) / 20.0);
        d.g += scSm * (tg - d.g);
        return (float) d.g;
    }
    void retScEnd (RetSc& d) { if (d.on) d.duckDb = (float) (-20.0 * std::log10 (std::max (1e-6, d.g))); }


    // lähtö padille: multi-out-väylä, jos se on käytössä (auxL/R != nullptr), muuten pääväylä
    int padOut (int p) const { return pads[(size_t) p].out; }
    // padin puskuri lisätään summaan (L, R) ketjun ja sendien kautta. used = padin ääni soi tässä lohkossa.
    // Sendit menevät aina pääväylän kaikuun ja viiveeseen; padin oma ääni L/R:ään (pää- tai multi-out-väylä).
    void mixPad (int p, const float* inL, const float* inR, float* L, float* R, int n, bool used)
    {
        auto& c = pads[(size_t) p];
        if (used) c.tail = (int) ((c.st.active() ? 2.5 : 0.5) * fs);   // venytetty häntä soi pidempään
        else if (c.tail <= 0) { c.g = c.gT; return; }   // hiljainen padi: mute / solo heti (ei vuotoa seuraavaan iskuun)
        else c.tail -= n;
        const bool sends = c.sRev > 0.0f || c.sDly > 0.0f;
        const double scA = c.scSrc > 0 ? scAge[(size_t) (c.scSrc - 1)] : 1e12;
        const bool duck = c.scSrc > 0 && c.scDepth > 0.05f && ! bypassAll && (scA < scHoldN + 4.0 * scRelN || c.duckG < 0.9995);
        if (! duck) { c.duckG = 1.0; c.duckDb = 0.0f; }
        float inPk = 0.0f;
        const float gStep = 1.0f / (float) (0.005 * fs);   // mute / solo: 5 ms:n häivytys
        float pk = 0.0f;
        if (! c.fx && ! sends && ! duck && c.g == 1.0f && c.gT == 1.0f)
        {
            for (int i = 0; i < n; ++i) { L[i] += inL[i]; R[i] += inR[i]; pk = std::max (pk, std::max (std::abs (inL[i]), std::abs (inR[i]))); }
            pkPad[(size_t) p] = std::max (pkPad[(size_t) p], pk);
            return;
        }
        if (c.g == 0.0f && c.gT == 0.0f && ! c.fx && ! (c.sendPre && sends)) return;   // vaimennettu (ketjun tila jatkuu, jos efektejä; PRE-sendit soivat)
        for (int i = 0; i < n; ++i)
        {
            double l = inL[i], r = inR[i];
            if (c.fx)
            {
                c.st.process (l, r);
                c.eq.process (l, r);
                c.ph.process (l, r);
                if (c.trOn)
                {
                    // nopea ja hidas verhonseuraaja: ero > 0 = isku, < 0 = häntä (tasosta riippumaton)
                    const double a = 0.5 * (std::abs (l) + std::abs (r));
                    c.eF += (a > c.eF ? trF1 : trF2) * (a - c.eF);
                    c.eS += (a > c.eS ? trS1 : trS2) * (a - c.eS);
                    const double d = (c.eF - c.eS) / (c.eF + c.eS + 1e-9);
                    const double gt = std::clamp (std::exp2 (4.0 * (c.trA * std::max (0.0, d) + c.trS * std::max (0.0, -d))), 0.06, 8.0);
                    l *= gt; r *= gt;
                }
                inPk = std::max (inPk, (float) std::max (std::abs (l), std::abs (r)));
                c.comp.process (l, r);
                if (c.clipOn) { l = clip (l * c.clipG); r = clip (r * c.clipG); }
            }
            const double preL = l, preR = r;   // PRE-sendit: ketjun jälkeen, ennen sidechainia ja mutea
            if (duck)
            {
                const double tg = std::pow (10.0, -c.scDepth * scEnv (scA + i) / 20.0);
                c.duckG += scSm * (tg - c.duckG); l *= c.duckG; r *= c.duckG;
            }
            if (c.g != c.gT) c.g = c.g < c.gT ? std::min (c.gT, c.g + gStep) : std::max (c.gT, c.g - gStep);
            l *= c.g; r *= c.g;
            pk = std::max (pk, (float) std::max (std::abs (l), std::abs (r)));
            L[i] += (float) l; R[i] += (float) r;
            if (sends)
            {
                const double sl = c.sendPre ? preL : l, sr = c.sendPre ? preR : r;
                revL[i] += (float) sl * c.sRev; revR[i] += (float) sr * c.sRev; dlyL[i] += (float) sl * c.sDly; dlyR[i] += (float) sr * c.sDly;
            }
        }
        if (sends) { revUsed = true; dlyUsed = true; }
        if (duck) c.duckDb = (float) (-20.0 * std::log10 (std::max (1e-6, c.duckG)));
        grPad[(size_t) p] = (float) c.comp.gainReductionDb();
        pkPad[(size_t) p] = std::max (pkPad[(size_t) p], pk);
        inPad[(size_t) p] = std::max (inPad[(size_t) p], inPk);
    }

    void beginBlock (int n)
    {
        for (auto& a : scAge) if (a < 1e9) a += prevN;
        prevN = n;
        std::fill (revL.begin(), revL.begin() + n, 0.0f); std::fill (revR.begin(), revR.begin() + n, 0.0f);
        std::fill (dlyL.begin(), dlyL.begin() + n, 0.0f); std::fill (dlyR.begin(), dlyR.begin() + n, 0.0f);
        revUsed = dlyUsed = false;
    }

    // väylät ja master summaan
    void endBlock (float* L, float* R, int n)
    {
        if (revUsed) revTail = (int) (12.0 * fs);
        if (revTail > 0 && revG > 0.0f)
        {
            float pk = 0;
            retScBegin (retSc[0]);
            for (int i = 0; i < n; ++i)
            {
                float l = revL[i], r = revR[i];
                if (rvGateN > 0)   // gated reverb: tulo avaa portin, portti sulkeutuu GATE ms viimeisen iskun jälkeen (5 ms:n häivytys)
                {
                    if (std::max (std::abs (l), std::abs (r)) > 0.01f) rvGateT = rvGateN; else if (rvGateT > 0) --rvGateT;
                    rvGateG += rvGateA * ((rvGateT > 0 ? 1.0f : 0.0f) - rvGateG);
                }
                if (revType == 0) room.process (l, r); else if (revType == 1) plate.process (l, r); else hall.process (l, r);
                if (rvGateN > 0) { l *= rvGateG; r *= rvGateG; }
                { const float sg = retScGain (retSc[0], i); l *= sg; r *= sg; }   // v0.39
                L[i] += l * revG; R[i] += r * revG; pk = std::max (pk, std::max (std::abs (l), std::abs (r)));
            }
            pkRev = std::max (pkRev, pk * revG);
            retScEnd (retSc[0]);
            revTail = revUsed || pk > 3e-6f ? revTail - n : 0;
        }
        else { revTail = 0; retSc[0].duckDb = 0.0f; retSc[0].g = 1.0; }
        if (dlyUsed) dlyTail = (int) (30.0 * fs);
        if (dlyTail > 0 && dlyG > 0.0f)
        {
            float pk = 0;
            retScBegin (retSc[1]);
            for (int i = 0; i < n; ++i)
            {
                float l = dlyL[i], r = dlyR[i];
                dly.process (l, r);
                { const float sg = retScGain (retSc[1], i); l *= sg; r *= sg; }   // v0.39
                L[i] += l * dlyG; R[i] += r * dlyG; pk = std::max (pk, std::max (std::abs (l), std::abs (r)));
            }
            pkDly = std::max (pkDly, pk * dlyG);
            retScEnd (retSc[1]);
            dlyTail = dlyUsed || pk > 3e-6f ? dlyTail - n : 0;
        }
        else { dlyTail = 0; retSc[1].duckDb = 0.0f; retSc[1].g = 1.0; }
        {   // v0.35: masterin tulon taso (ennen master-ketjua) kompressorin AUTOa varten, kun ääni tulee isännän MIDI-soitosta
            float pk = 0; double sq = 0;
            for (int i = 0; i < n; ++i) { pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i]))); sq += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]); }
            prePk = std::max (prePk, pk); preSq += sq; preN += n;
            // v0.39: kaistojen huiput monikaistan AUTOa varten (rajat X LOW / X HIGH; kaksi yksinapaista kaskadissa)
            for (int i = 0; i < n; ++i)
            {
                const double x = 0.5 * ((double) L[i] + (double) R[i]);
                bLo1 += bAlo * (x - bLo1); bLo2 += bAlo * (bLo1 - bLo2);
                bHi1 += bAhi * (x - bHi1); bHi2 += bAhi * (bHi1 - bHi2);
                const double lo = bLo2, hi = x - bHi2, mid = x - lo - hi;
                preBandPk[0] = std::max (preBandPk[0], (float) std::abs (lo)); preBandPk[1] = std::max (preBandPk[1], (float) std::abs (mid)); preBandPk[2] = std::max (preBandPk[2], (float) std::abs (hi));
            }
        }
        // master: monikaista -> kompressori -> limitteri
        const bool mbOn = cur.mix[mMbLow] > 0.0005f || cur.mix[mMbMid] > 0.0005f || cur.mix[mMbHigh] > 0.0005f;
        if (bypassAll) { grMaster = grLim = 0; grMb[0] = grMb[1] = grMb[2] = 0; return; }
        if (mbOn || mComp.active() || limOn || mPhOn || tapeOn)
        {
            float gm = 0, gb[3] = {}, gl = 0;
            for (int i = 0; i < n; ++i)
            {
                double l = L[i], r = R[i];
                if (mPhOn) mPh.process (l, r);
                if (mbOn) { mb.process (l, r); for (int b = 0; b < 3; ++b) gb[b] = std::max (gb[b], (float) mb.gainReductionDb (b)); }
                inMaster = std::max (inMaster, (float) std::max (std::abs (l), std::abs (r)));
                if (mComp.active()) { mComp.process (l, r); gm = std::max (gm, (float) mComp.gainReductionDb()); }
                if (tapeOn)
                {
                    // nauhaväri (mitattu Vintage House & Techno -paketin Tape-versioista: 20-60 Hz +3,7 dB, 2-8 kHz -1 dB,
                    // crest -2,4 dB): matala korostus, pehmeä yläpää ja tanh-kyllästys (pienet tasot ennallaan)
                    tpLoL += tpLoA * (l - tpLoL); tpLoR += tpLoA * (r - tpLoR);
                    l += tpLoG * tpLoL; r += tpLoG * tpLoR;
                    tpHiL += tpHiA * (l - tpHiL); tpHiR += tpHiA * (r - tpHiR);
                    l -= tpHiG * (l - tpHiL); r -= tpHiG * (r - tpHiR);
                    l = std::tanh (tpD * l) / tpD; r = std::tanh (tpD * r) / tpD;
                }
                if (limOn) { l *= limIn; r *= limIn; lim.process (l, r); gl = std::max (gl, (float) lim.gainReductionDb()); l = std::clamp (l, -0.966, 0.966); r = std::clamp (r, -0.966, 0.966); }
                L[i] = (float) l; R[i] = (float) r;
            }
            grMaster = gm; grLim = gl; for (int b = 0; b < 3; ++b) grMb[b] = gb[b];
        }
        else { grMaster = grLim = 0; grMb[0] = grMb[1] = grMb[2] = 0; }
    }

    bool tailActive() const
    {
        if ((revTail > 0 && revG > 0.0f) || (dlyTail > 0 && dlyG > 0.0f)) return true;
        for (auto& c : pads) if (c.tail > 0 && c.fx) return true;
        return false;
    }
    void silence()
    {
        for (auto& c : pads) { c.eq.prepare (fs); c.ph.reset(); c.st.reset(); c.comp.reset(); c.tail = 0; }
        room.prepare (fs); plate.prepare (fs); hall.prepare (fs); dly.prepare (fs, 4.0); set (cur, bpm);
        mComp.reset(); mb.prepare (fs); lim.reset(); mPh.reset(); revTail = dlyTail = 0;
        for (auto& c : pads) c.eF = c.eS = 0;
    }

    // mittarit (äänisäie kirjoittaa, käyttöliittymä lukee kopion kautta)
    std::array<float, 16> grPad {};
    float grMaster = 0, grMb[3] {}, grLim = 0;
    // huipputasot (kasvavat; lukija nollaa): padi ketjun jälkeen (mute mukana), paluuväylät tason jälkeen
    std::array<float, 16> pkPad {};
    float pkRev = 0, pkDly = 0;
    // kompressorien tulotaso (huippu juuri ennen kompressoria; threshold-viivaa varten)
    std::array<float, 16> inPad {};
    float inMaster = 0;
    float prePk = 0; double preSq = 0; int preN = 0;   // v0.35: kertyy, prosessori nollaa
    std::array<float, 3> preBandPk {};                 // v0.39: kaistojen huiput (LOW, MID, HIGH), prosessori nollaa

private:
    static double clip (double x) { const double a = std::abs (x); return x / std::pow (1.0 + std::pow (a, 8.0), 0.125); }
    struct PadChain
    {
        kfx::ParamEq eq; kfx::Vaihekierto ph; kfx::Venytys st; kfx::KompMalli comp;
        bool clipOn = false, fx = false, trOn = false; float clipG = 1, sRev = 0, sDly = 0, g = 1, gT = 1, trA = 0, trS = 0; int tail = 0, out = 0;
        int scSrc = 0; float scDepth = 0, duckDb = 0; double duckG = 1.0;   // sidechain
        bool sendPre = false;
        double eF = 0, eS = 0;
    };
    double fs = 48000, bpm = 120;
    std::array<double, kPadsN> scAge = [] { std::array<double, kPadsN> a; a.fill (1e12); return a; }();
    int prevN = 0; double scHoldN = 960, scRelN = 12000, scSm = 0.02; bool scGate = false;
    std::array<RetSc, 2> retSc {};   // v0.39
    double bAlo = 0.02, bAhi = 0.3, bLo1 = 0, bLo2 = 0, bHi1 = 0, bHi2 = 0;   // v0.39 kaistojen mittaus
    int rvGateN = 0, rvGateT = 0; float rvGateG = 0, rvGateA = 0.01f;
    bool tapeOn = false; double tpLoA = 0, tpLoG = 0, tpHiA = 0, tpHiG = 0, tpD = 1, tpLoL = 0, tpLoR = 0, tpHiL = 0, tpHiR = 0;
    std::array<PadChain, kPadsN> pads;
    std::array<float, kBlk> revL {}, revR {}, dlyL {}, dlyR {};
    bool revUsed = false, dlyUsed = false, first = true, dirtyDly = true, limOn = false, bypassAll = false;
    int revType = 0, revTail = 0, dlyTail = 0;
    float revG = 1, dlyG = 1, limIn = 1;
    kfx::Huone room; kfx::Levy plate; kfx::Sali hall;
    kfx::Perusviive dly;
    kfx::KompMalli mComp, lim;
    kfx::Vaihekierto mPh; bool mPhOn = false;
    double trF1 = 0.1, trF2 = 0.001, trS1 = 0.01, trS2 = 0.0005;
    kfx::Monikaista mb;
    MixSnap last, cur;
};
} // namespace pum

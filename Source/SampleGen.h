// SAMPLER-MODUULI: samplet (SampleBank) ja SAMPLE-generaattorin ääni (SampleVoice). Ei JUCEa: tiedostojen luku on
// PluginProcessorissa (loadSample). Moottori on kirjaston Sampler.h (ksamp), joten tämän voi siirtää omaksi
// pluginikseen. Katso docs/SAMPLERI.md (Toteutettu).
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include "Layout.h"
#include "Sampler.h"

namespace pum
{
// Samplet tunnisteella (1..kSlots). Kerros tallentaa vain tunnisteen (iSmId), joten kerroksen kopio soittaa samaa
// samplea. Äänisäie lukee osoittimen; viestisäie lisää ja vaihtaa. Vaihdettu sample poistetaan vasta, kun mikään ääni
// ei voi enää soittaa sitä (60 s).
class SampleBank
{
public:
    static constexpr int kSlots = 128;
    const ksamp::SampleData* get (int id) const
    {
        return id >= 1 && id <= kSlots ? ptr[(size_t) id - 1].load (std::memory_order_acquire) : nullptr;
    }
    // viestisäie
    int add (std::unique_ptr<ksamp::SampleData> d, const std::string& path, double now)
    {
        for (int i = 0; i < kSlots; ++i) if (! own[(size_t) i]) { put (i + 1, std::move (d), path, now); return i + 1; }
        return 0;
    }
    void put (int id, std::unique_ptr<ksamp::SampleData> d, const std::string& path, double now)
    {
        if (id < 1 || id > kSlots) return;
        auto& o = own[(size_t) id - 1];
        ptr[(size_t) id - 1].store (d.get(), std::memory_order_release);
        if (o) grave.push_back ({ std::move (o), now });
        o = std::move (d);
        paths[(size_t) id - 1] = path;
    }
    void clear (double now) { for (int i = 1; i <= kSlots; ++i) if (own[(size_t) i - 1]) put (i, nullptr, {}, now); }
    std::string path (int id) const { return id >= 1 && id <= kSlots ? paths[(size_t) id - 1] : std::string(); }
    bool used (int id) const { return id >= 1 && id <= kSlots && own[(size_t) id - 1] != nullptr; }
    void collect (double now)
    {
        for (size_t i = 0; i < grave.size();)
            if (now - grave[i].second > 60.0) { grave[i] = std::move (grave.back()); grave.pop_back(); } else ++i;
    }

private:
    std::array<std::atomic<const ksamp::SampleData*>, kSlots> ptr {};
    std::array<std::unique_ptr<ksamp::SampleData>, kSlots> own;
    std::array<std::string, kSlots> paths;
    std::vector<std::pair<std::unique_ptr<ksamp::SampleData>, double>> grave;
};

inline ksamp::Params sampleParams (const LayerSnap& s, float vel)
{
    auto P = [&] (int i) { return (double) s[(size_t) i]; };
    ksamp::Params p;
    p.start = P (iSmStart); p.end = P (iSmEnd); p.fadeInMs = P (iSmFadeIn); p.fadeOutMs = P (iSmFadeOut);
    p.reverse = P (iSmReverse) > 0.5; p.normalize = P (iSmNorm) > 0.5;
    p.tune = P (iSmTune); p.fine = P (iSmFine); p.pitchEnv = P (iSmPEnv); p.pitchEnvMs = P (iSmPEnvT);
    p.attackMs = P (iSmAttack); p.holdMs = P (iSmHold); p.decayMs = P (iSmDecay); p.curve = P (iSmCurve); p.velLevel = P (iSmVelLevel);
    p.split = P (iSmSplit) > 0.5; p.splitMs = P (iSmSplitMs); p.xfadeMs = P (iSmXfade);
    p.hitDb = P (iSmHitDb); p.bodyDb = P (iSmBodyDb); p.hitTune = P (iSmHitTune); p.hitOffsetMs = P (iSmHitOff);
    p.listen = std::clamp ((int) std::lround (P (iSmListen)), 0, 2);
    p.filter = std::clamp ((int) std::lround (P (iSmFilter)), 0, 3); p.cutoff = P (iSmCutoff); p.reso = P (iSmReso);
    p.fenvOct = P (iSmFEnv); p.fenvMs = P (iSmFEnvT); p.velCutoff = P (iSmVelCut);
    p.drive = std::clamp ((int) std::lround (P (iSmDrive)), 0, 3); p.driveAmt = P (iSmDriveAmt);
    p.bits = P (iSmBits); p.lofiRate = P (iSmRate);
    p.interp = std::clamp ((int) std::lround (P (iSmInterp)), 0, (int) ksamp::inCount - 1);
    p.splitMode = P (iSmSplitMode) > 0.5 ? ksamp::smFreq : ksamp::smTime; p.xoverHz = std::clamp (P (iSmXover), 20.0, 20000.0);
    auto chain = [&] (int b) {
        ksamp::ChainParams c;
        c.lowHz = P (b + cLowHz); c.lowDb = P (b + cLow); c.midHz = P (b + cMidHz); c.midDb = P (b + cMid);
        c.midQ = std::max (0.1, P (b + cMidQ)); c.highHz = P (b + cHighHz); c.highDb = P (b + cHigh);
        c.thrDb = P (b + cThr); c.ratio = std::max (1.0, P (b + cRatio)); c.attackMs = P (b + cAtk); c.releaseMs = P (b + cRel);
        c.makeupDb = P (b + cMakeup); c.clipDb = P (b + cClip);
        return c; };
    p.hitChain = chain (iSmHitCh); p.bodyChain = chain (iSmBodyCh);
    p.vel = vel;
    return p;
}
// vanhoissa tiloissa samplen arvot ovat nollia
inline bool sampleParamsValid (const LayerSnap& s) { return s[iSmEnd] > 0.0f && s[iSmRate] >= 1000.0f; }

// Ääni: SampleVoice -> taso ja panorointi
class SampleVoice
{
public:
    bool active = false;
    int pad = 0, layer = 0, choke = 0;
    uint32_t age = 0;

    void prepare (double sampleRate) { fs = sampleRate; v.prepare (fs); active = false; }
    void start (const LayerSnap& s, const ksamp::SampleData* d, int padIdx, int layerIdx, int chokeGroup, float padGainDb, float padPan, float vel)
    {
        pad = padIdx; layer = layerIdx; choke = chokeGroup;
        auto P = [&] (int i) { return s[(size_t) i]; };
        const float g = std::pow (10.0f, (P (iLevel) + padGainDb) / 20.0f);
        const float pan = std::clamp (P (iPan) + padPan, -1.0f, 1.0f);
        gL = g * std::cos ((pan + 1.0f) * 0.25f * 3.14159265f) * 1.41421f;
        gR = g * std::sin ((pan + 1.0f) * 0.25f * 3.14159265f) * 1.41421f;
        wait = (int) (P (iDelay) * 0.001 * fs);
        v.trigger (d, sampleParams (s, std::clamp (vel, 0.0f, 1.0f)));
        active = v.active();
    }
    void release (double sec = 0.005) { v.release (sec); }
    void render (float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (wait > 0) { --wait; continue; }
            float l, r; v.tick (l, r);
            outL[i] += l * gL; outR[i] += r * gR;
            if (! v.active()) { active = false; return; }
        }
    }

private:
    double fs = 48000;
    ksamp::Voice v;
    float gL = 1, gR = 1;
    int wait = 0;
};
} // namespace pum

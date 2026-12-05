// v0.37 (erä 5): padin ketjupresetit ja padin snapshotit. Ei JUCEa (tiedostot ja tilan tallennus: PluginProcessor.cpp).
//
// KETJUPRESET = padin efektiketju (F12 CHAIN): EQ, kompressori, clip, sendit, vaihekierto, venytys, transientti,
// sidechainin syvyys ja velocity-käyrä. EI mukana: lähtö (OUTPUT), FX CHAIN -ohitus, mute / solo, pikasäätimet,
// kanavaryhmä, sidechainin lähdepadi eikä CHOKE FADE: ne kuuluvat padin paikkaan kitissä, eivät ketjun ääneen.
//
// SNAPSHOT = koko padi (kaikki neljä kerrosta, padin arvot ja nimi) yhteen neljästä paikasta. Mute / solo eivät
// muutu palautuksessa (mikserin hetkellinen tila). Samplen tiedosto ei ole snapshotissa, vain viittaus samplepaikkaan.
#pragma once
#include <array>
#include <utility>
#include <vector>
#include "Layout.h"
#include "Mixer.h"

namespace pum::padtools
{
// --- ketjupresetit
inline bool inChain (int i)
{
    if (i < pFxFirst || i > pFxLast) return false;
    switch (i)
    {
        case pOut: case pFxBypass: case pMute: case pSolo: case pQuick1: case pQuick2: case pGroup: case pScSrc: case pChokeFade:
            return false;
        default: return true;
    }
}

struct FactoryChain { const char* name; const char* help; std::vector<std::pair<int, float>> v; };   // v: muutokset oletuksiin

inline const std::vector<FactoryChain>& factoryChains()
{
    using kfx::eqLowCut; using kfx::eqLowShelf; using kfx::eqPeak; using kfx::eqHighShelf; using kfx::eqHighCut;
    auto eq = [] (int b, int t, float hz, float db, float q) { return std::vector<std::pair<int, float>> { { pEq (b, eqT), (float) t }, { pEq (b, eqF), hz }, { pEq (b, eqG), db }, { pEq (b, eqQ), q } }; };
    auto cat = [] (std::initializer_list<std::vector<std::pair<int, float>>> parts) { std::vector<std::pair<int, float>> r; for (auto& p : parts) r.insert (r.end(), p.begin(), p.end()); return r; };
    static const std::vector<FactoryChain> c = {
        { "CLEAN (RESET)", "Kaikki ketjun arvot oletuksiin (EQ 0 dB, kompressori pois).", {} },
        { "PSY KICK", "Alapään siivous, mudan lovi 250 Hz, FET-kompressori, kevyt clip ja tiukempi häntä.",
          cat ({ eq (0, eqLowCut, 28, 0, 0.707f), eq (1, eqPeak, 250, -4, 1.2f), eq (2, eqHighShelf, 8000, 2, 0.707f),
                 { { pCompModel, (float) kfx::cmFet }, { pCompThr, -14 }, { pCompRatio, 4 }, { pCompAtk, 10 }, { pCompRel, 80 }, { pCompMakeup, 3 },
                   { pClip, 3 }, { pTrAtk, 0.3f }, { pTrSus, -0.2f } } }) },
        { "HOUSE CLAP ROOM", "Ylipäästö 180 Hz, läsnäolo ja ilma, pehmeä OPTO rinnakkain ja kaikua.",
          cat ({ eq (0, eqLowCut, 180, 0, 0.707f), eq (1, eqPeak, 1200, 2, 1.0f), eq (2, eqHighShelf, 7000, 3, 0.707f),
                 { { pCompModel, (float) kfx::cmOpto }, { pCompThr, -20 }, { pCompRatio, 3 }, { pCompRel, 200 }, { pCompMakeup, 2 }, { pCompMix, 0.7f },
                   { pSendRev, 0.25f } } }) },
        { "HAT CRISP", "Ylipäästö 300 Hz, ilma 10 kHz, nopea VCA BUS ja terävämpi isku.",
          cat ({ eq (0, eqLowCut, 300, 0, 0.707f), eq (2, eqHighShelf, 10000, 2.5f, 0.707f),
                 { { pCompModel, (float) kfx::cmVcaBus }, { pCompThr, -16 }, { pCompRatio, 2 }, { pCompAtk, 3 }, { pCompRel, 60 }, { pCompMakeup, 1 },
                   { pTrAtk, 0.2f } } }) },
        { "80S GATED SNARE", "Runko 200 Hz, kirkkaus 6 kHz, isku esiin ja paljon kaikua. Portti: BUS REV GATE (esim. 180 ms).",
          cat ({ eq (0, eqLowCut, 70, 0, 0.707f), eq (1, eqPeak, 200, 3, 1.0f), eq (2, eqHighShelf, 6000, 2, 0.707f),
                 { { pTrAtk, 0.25f }, { pSendRev, 0.45f } } }) },
        { "JUNGLE STRETCH", "Vanhan samplerin venytys (häntä x2,5) ja kevyt clip: jungle-virveli.",
          { { pStretch, 2.5f }, { pGrainMs, 45 }, { pStretchJit, 0.15f }, { pClip, 4 } } },
        { "LO-FI CRUNCH", "Alipäästö 7 kHz, ylipäästö 80 Hz, FET ALL rinnakkain ja clip.",
          cat ({ eq (0, eqLowCut, 80, 0, 0.707f), eq (2, eqHighCut, 7000, 0, 0.707f),
                 { { pCompModel, (float) kfx::cmFetAll }, { pCompThr, -20 }, { pCompRatio, 20 }, { pCompMix, 0.5f }, { pClip, 8 } } }) },
        { "PARALLEL PUNCH", "Raju FET ALL -kompressio 35 % rinnakkain: runko paksummaksi, isku säilyy.",
          { { pCompModel, (float) kfx::cmFetAll }, { pCompThr, -30 }, { pCompRatio, 20 }, { pCompAtk, 0.5f }, { pCompRel, 60 }, { pCompMakeup, 6 }, { pCompMix, 0.35f } } },
        { "DISPERSE ZAP", "Dispersio 12 astetta 200 Hz:ssä: isku venyy chirpiksi (zap-kick, laser-tom).",
          { { pDisperse, 12 }, { pDispHz, 200 }, { pTrAtk, 0.2f } } },
        { "TIGHT & DRY", "Lyhyt häntä ja tiukka isku ilman EQ:ta (minimal, kuiva perkussio).",
          { { pTrAtk, 0.2f }, { pTrSus, -0.5f } } },
    };
    return c;
}

// tehdaspreset täysiin arvoihin (oletukset + muutokset)
inline std::array<float, kPadFloats> factoryValues (int i)
{
    std::array<float, kPadFloats> p {}; padFxDefaults (p.data());
    const auto& f = factoryChains();
    if (i >= 0 && i < (int) f.size()) for (auto& [k, v] : f[(size_t) i].v) p[(size_t) k] = v;
    return p;
}

// ketjun arvot padille (vain inChain-indeksit)
inline void applyChain (PadData& pd, const float* src)
{
    for (int i = pFxFirst; i <= pFxLast; ++i) if (inChain (i)) pd.p[(size_t) i].store (src[i]);
}
inline std::array<float, kPadFloats> readPad (const PadData& pd)
{
    std::array<float, kPadFloats> a {};
    for (int i = 0; i < kPadFloats; ++i) a[(size_t) i] = pd.p[(size_t) i].load();
    return a;
}

// --- padin snapshotit
constexpr int kSnapSlots = 4;
struct PadSnapshot
{
    bool used = false;
    std::array<LayerSnap, kLayers> L {};
    std::array<float, kPadFloats> P {};
    std::string name;
};
inline bool keepOnRecall (int i) { return i == pMute || i == pSolo; }   // mikserin hetkellinen tila ei palaudu

inline PadSnapshot capture (const PadData& pd, const std::string& name)
{
    PadSnapshot s; s.used = true; s.name = name;
    for (int l = 0; l < kLayers; ++l) readLayer (pd.layer[(size_t) l], s.L[(size_t) l]);
    s.P = readPad (pd);
    return s;
}
inline void restore (PadData& pd, const PadSnapshot& s)
{
    if (! s.used) return;
    for (int l = 0; l < kLayers; ++l) writeLayer (pd.layer[(size_t) l], s.L[(size_t) l]);
    for (int i = 0; i < kPadFloats; ++i) if (! keepOnRecall (i)) pd.p[(size_t) i].store (s.P[(size_t) i]);
}
inline bool sameSound (const PadSnapshot& a, const PadSnapshot& b)
{
    if (a.L != b.L) return false;
    for (int i = 0; i < kPadFloats; ++i) if (! keepOnRecall (i) && a.P[(size_t) i] != b.P[(size_t) i]) return false;
    return true;
}
} // namespace pum::padtools

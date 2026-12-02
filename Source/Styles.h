// TYYLI-MODUULI: satunnaistuksen tyylit (F2 RAND). Ei JUCEa.
//
// FREE = vanha satunnaistus: jokainen parametri rumpualueensa (typLo..typHi) sisällä.
// Muut tyylit arpovat VAIN taulukossa luetellut parametrit niille mitatuilla alueilla; muut pysyvät ennallaan, joten
// tyyli muuttaa äänen luonnetta mutta ei rikko sitä. Lukitut parametrit pysyvät aina.
//
// 80S ROM: alueet SampleRadarin "Obscure Drum Machines" -paketin mittauksista (14 konetta, 331 iskua; 20 % .. 80 %
// -persentiilit, docs/SAMPLEPAKETIT.md): taputuksessa 3-4 pursketta ~11 ms välein, kickin loppusävel 50-75 Hz ja
// -60 dB 100-330 ms, suljettu hatti 90-200 ms, avoin 400-1000 ms, ROM-näytetaajuus 22-32 kHz ja 8-12 bittiä.
//
// Moduulin voi poistaa: Styles.h + editorin randomize()-haara ja F2:n oikea klikkaus / Shift+F2.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "Layout.h"

namespace pum
{
enum RandStyle { rsFree = 0, rsRom80s, rsCount };
inline const char* randStyleName (int s) { static const char* n[] = { "FREE", "80S ROM" }; return n[s >= 0 && s < rsCount ? s : 0]; }

struct StyleRange
{
    int idx;
    float lo, hi;
    enum Kind { abs = 0, rel, hatType } kind = abs;   // rel: kerroin nykyarvoon (mallin oletus pysyy pohjana)
    int when = -1;                                    // hatType: vain kun symbaalin TYPE == when
};

inline const std::vector<StyleRange>& styleRanges (int style)
{
    static const std::vector<StyleRange> none;
    static const std::vector<StyleRange> rom = {
        // taputus
        { iBursts, 3, 4 }, { iSpacing, 9.5f, 12 }, { iBurstLen, 10, 16 }, { iBodyHz, 1100, 1500 }, { iHpHz, 400, 700 },
        { iTailHz, 1100, 1600 }, { iTailLen, 120, 400 }, { iTailLevel, 0.3f, 0.55f }, { iBits, 8, 12 }, { iRate, 22000, 32000 },
        { iRoomMix, 0, 0.15f },
        // symbaalit: pituus tyypin mukaan
        { iHatDecay, 90, 200, StyleRange::hatType, 0 }, { iHatDecay, 400, 1000, StyleRange::hatType, 1 },
        { iHatDecay, 700, 1600, StyleRange::hatType, 2 }, { iHatDecay, 700, 1600, StyleRange::hatType, 3 },
        { iHatRomRate, 22000, 32000 }, { iHatBits, 5, 8 }, { iHatTone, -0.2f, 0.2f }, { iHatLp, 10000, 16000 },
        // kick: ~150 Hz -> 50-75 Hz, lyhyt ja ROMin katkaisema
        { iKTune, 50, 75 }, { iKPitch, 9, 15 }, { iKPitchT, 6, 20 }, { iKDecay, 100, 330 }, { iKCurve, 0, 0.5f },
        // virveli
        { iSnTune, 160, 240 }, { iSnBodyDecay, 80, 200 }, { iSnWireDecay, 150, 380 }, { iSnBits, 8, 12 }, { iSnRate, 20000, 32000 },
        { iSnLp, 9000, 15000 },
        // oheisrummut: pituus mallin oletuksesta, kova isku, ROMin kaista
        { iPcDecay, 0.6f, 1.3f, StyleRange::rel }, { iPcTune, 0.94f, 1.06f, StyleRange::rel }, { iPcHard, 0.8f, 1 },
        { iPcNoise, 0.1f, 0.35f }, { iPcLp, 6000, 14000 }, { iPcLife, 0, 0.05f },
        // sampleri: ROMin näytetaajuus ja bitit
        { iSmRate, 22000, 32000 }, { iSmBits, 8, 12 },
    };
    return style == rsRom80s ? rom : none;
}

// arpoo tyylin parametrit; get / set / rnd01 / locked annetaan kutsujalta. Palauttaa muutettujen määrän.
template <typename Get, typename Set, typename Rnd, typename Locked>
inline int randomizeStyle (int style, int gen, Get get, Set set, Rnd rnd01, Locked locked)
{
    int n = 0;
    for (const auto& r : styleRanges (style))
    {
        if (locked (r.idx) || ! descForGen (r.idx, gen)) continue;
        if (r.kind == StyleRange::hatType && (int) std::lround (get (iHatType)) != r.when) continue;
        const Desc* d = nullptr;
        for (const auto& x : descs()) if (x.idx == r.idx) { d = &x; break; }
        if (d == nullptr) continue;
        float v = r.lo + (r.hi - r.lo) * rnd01();
        if (r.kind == StyleRange::rel) v *= get (r.idx);
        if (d->unit == uInt) v = std::round (v);
        set (r.idx, std::clamp (v, d->lo, d->hi));
        ++n;
    }
    return n;
}
} // namespace pum

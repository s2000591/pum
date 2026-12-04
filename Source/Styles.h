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
// MODERN HW: alueet SampleRadarin "Hardware Drum Machines" -paketin mittauksista (Jomox AirBase 99, TR-8, DrumBrute,
// Nord Drum, HR-16B; 277 iskua; 20 % .. 80 %): pidemmät kickit (-60 dB 220-860 ms) ja suurempi sävelpudotus, kirkkaammat
// virvelit, täysi kaista (ei ROM-bittisyyttä), taputuksen välit 5,5-10,5 ms.
//
// TRANCE: alueet SampleRadarin "Trance Basics" -paketin mittauksista (75 iskua; 20 % .. 80 %): viritetty kick
// 50-61 Hz, iso pudotus ja punch-käyrä, -60 dB 120-290 ms; virveli lyhyt (137-157 ms); avoin hatti tiukka
// (270-440 ms), suljettu 45-160 ms; taputuksen välit 5-11 ms (kerrostettu), häntä 150-300 ms.
//
// TECHNO: alueet SampleRadarin "Techno Drum and FX" -paketin mittauksista (99 teknoiskua; 20 % .. 80 %): lyhyt tiukka kick
// (-60 dB 90-250 ms), loppusävel 48-58 Hz; hyvin lyhyet hatit (suljettu 35-90, avoin 140-240 ms); clap pärisee
// 4-6 ms välein ja häntä on pitkä; virveli kirkas.
//
// DNB / JUNGLE: alueet SampleRadarin "Drum & Bass Essentials" -paketin mittauksista (196 iskua; 20 % .. 80 %): lyhyt
// kick (-60 dB 115-240 ms), loppusävel 55-72 Hz; virveli 2,4-4,5 kHz, rungon sävel ~215 Hz, osin 12-bittinen (break);
// hatit 50-140 ms, ride pitkä.
//
// Moduulin voi poistaa: Styles.h + editorin randomize()-haara ja F2:n oikea klikkaus / Shift+F2.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "Layout.h"

namespace pum
{
enum RandStyle { rsFree = 0, rsRom80s, rsModern, rsTrance, rsTechno, rsDnb, rsHouse, rsMinimal, rsCount };
inline const char* randStyleName (int s) { static const char* n[] = { "FREE", "80S ROM", "MODERN HW", "TRANCE", "TECHNO", "DNB / JUNGLE", "HOUSE", "MINIMAL" }; return n[s >= 0 && s < rsCount ? s : 0]; }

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
    static const std::vector<StyleRange> modern = {
        // taputus: täysi kaista, välit 5,5-10,5 ms, kirkkaampi runko ja pidempi häntä
        { iBursts, 3, 5 }, { iSpacing, 5.5f, 10.5f }, { iSpaceSkew, -0.05f, 0.2f }, { iBodyHz, 1800, 2600 }, { iTailHz, 1700, 2500 },
        { iTailLen, 160, 350 }, { iTailLevel, 0.35f, 0.55f }, { iBits, 16, 16 }, { iRate, 44100, 48000 }, { iRoomMix, 0, 0.2f },
        // symbaalit: pituus tyypin mukaan, täysi kaista
        { iHatDecay, 75, 240, StyleRange::hatType, 0 }, { iHatDecay, 430, 1000, StyleRange::hatType, 1 },
        { iHatDecay, 700, 1460, StyleRange::hatType, 2 }, { iHatDecay, 700, 1460, StyleRange::hatType, 3 },
        { iHatTone, -0.1f, 0.35f }, { iHatLp, 14000, 18000 },
        // kick: loppusävel 49-74 Hz, pudotus 9-25 st, pitkä ja vaihteleva
        { iKTune, 49, 74 }, { iKPitch, 9, 25 }, { iKPitchT, 6, 30 }, { iKDecay, 220, 860 }, { iKCurve, -0.4f, 0.2f },
        // virveli: kirkkaampi, kohinahäntä vaihtelee
        { iSnTune, 170, 260 }, { iSnBodyDecay, 60, 200 }, { iSnWireDecay, 150, 450 }, { iSnWireHz, 3800, 8000 },
        { iSnBits, 16, 16 }, { iSnRate, 44100, 48000 }, { iSnLp, 14000, 18000 },
        // oheisrummut
        { iPcDecay, 0.8f, 1.5f, StyleRange::rel }, { iPcTune, 0.94f, 1.06f, StyleRange::rel }, { iPcNoise, 0.05f, 0.3f }, { iPcLp, 12000, 18000 },
        // sampleri: ei lo-fiä
        { iSmRate, 44100, 48000 }, { iSmBits, 16, 16 },
    };
    static const std::vector<StyleRange> trance = {
        // taputus: kerrostettu, kirkas, lyhyt häntä
        { iBursts, 4, 6 }, { iSpacing, 5, 11 }, { iSpaceSkew, 0, 0.25f }, { iBodyHz, 2200, 3000 }, { iTailHz, 2000, 2900 },
        { iTailLen, 120, 260 }, { iTailLevel, 0.35f, 0.55f }, { iBits, 16, 16 }, { iRate, 44100, 48000 }, { iRoomMix, 0.05f, 0.2f },
        // symbaalit (decay-arvo, ei suoraan -60 dB:n aika: avoin 560 = noin 380 ms)
        { iHatDecay, 70, 150, StyleRange::hatType, 0 }, { iHatDecay, 420, 680, StyleRange::hatType, 1 },
        { iHatDecay, 900, 1800, StyleRange::hatType, 2 }, { iHatDecay, 900, 1800, StyleRange::hatType, 3 },
        { iHatTune, 0, 2 }, { iHatLp, 14000, 16500 },
        // kick: viritetty, iso pudotus, punch
        { iKTune, 50, 61 }, { iKPitch, 20, 24 }, { iKPitchT, 18, 32 }, { iKDecay, 120, 360 }, { iKCurve, 0.3f, 0.65f },
        // virveli: lyhyt, runkoa enemmän kuin mattoa
        { iSnTune, 150, 205 }, { iSnBodyDecay, 90, 150 }, { iSnWireDecay, 90, 150 }, { iSnWireHz, 2500, 4500 },
        { iSnBits, 16, 16 }, { iSnRate, 44100, 48000 }, { iSnLp, 14000, 16500 },
        // sampleri: ei lo-fiä
        { iSmRate, 44100, 48000 }, { iSmBits, 16, 16 },
    };
    static const std::vector<StyleRange> techno = {
        // taputus: tiheä pärinä, pitkä häntä
        { iBursts, 5, 8 }, { iSpacing, 4, 6 }, { iSpaceSkew, -0.05f, 0.1f }, { iBurstLen, 6, 10 }, { iBodyHz, 1700, 2400 }, { iTailHz, 1600, 2300 },
        { iTailLen, 180, 330 }, { iTailLevel, 0.35f, 0.55f }, { iBits, 16, 16 }, { iRate, 44100, 48000 }, { iRoomMix, 0.05f, 0.25f },
        // symbaalit (decay-arvo: suljettu 65 = noin 57 ms, avoin 290 = noin 196 ms)
        { iHatDecay, 45, 100, StyleRange::hatType, 0 }, { iHatDecay, 220, 380, StyleRange::hatType, 1 },
        { iHatDecay, 700, 1500, StyleRange::hatType, 2 }, { iHatDecay, 700, 1500, StyleRange::hatType, 3 },
        { iHatTune, 0, 3 }, { iHatLp, 15000, 19000 },
        // kick: lyhyt ja tiukka
        { iKTune, 48, 58 }, { iKPitch, 12, 18 }, { iKPitchT, 6, 14 }, { iKDecay, 90, 250 }, { iKCurve, -0.2f, 0.3f },
        { iKOutDrive, 0, 0.35f },
        // virveli: kirkas
        { iSnTune, 170, 240 }, { iSnBodyDecay, 60, 140 }, { iSnWireDecay, 120, 260 }, { iSnWireHz, 4500, 8000 },
        { iSnBits, 16, 16 }, { iSnRate, 44100, 48000 }, { iSnLp, 15000, 19000 },
        // sampleri: ei lo-fiä
        { iSmRate, 44100, 48000 }, { iSmBits, 16, 16 },
    };
    static const std::vector<StyleRange> dnb = {
        // taputus (harvinainen DnB:ssä): lyhyt ja kuiva
        { iBursts, 3, 5 }, { iSpacing, 5, 9 }, { iBodyHz, 1800, 2600 }, { iTailLen, 90, 200 }, { iTailLevel, 0.3f, 0.5f }, { iRoomMix, 0, 0.15f },
        // symbaalit
        { iHatDecay, 60, 160, StyleRange::hatType, 0 }, { iHatDecay, 250, 500, StyleRange::hatType, 1 },
        { iHatDecay, 700, 1500, StyleRange::hatType, 2 }, { iHatDecay, 700, 1400, StyleRange::hatType, 3 },
        { iHatTune, 0, 4 }, { iHatBits, 6, 12 }, { iHatRomRate, 24000, 40000 },
        // kick: lyhyt, iso pudotus
        { iKTune, 55, 72 }, { iKPitch, 15, 22 }, { iKPitchT, 8, 18 }, { iKDecay, 100, 220 }, { iKCurve, 0.2f, 0.6f },
        { iKOutDrive, 0.1f, 0.4f },
        // virveli: kirkas tai sampleroidun breakin tumma, haamuja varten velocity täysillä
        { iSnTune, 195, 240 }, { iSnBodyDecay, 70, 140 }, { iSnWireDecay, 110, 200 }, { iSnWireHz, 2800, 6500 },
        { iSnSnap, 0.3f, 0.7f }, { iSnBits, 10, 16 }, { iSnRate, 22000, 44100 }, { iSnLp, 9000, 17000 }, { iSnVelLevel, 0.9f, 1.0f },
        // sampleri: kevyt lo-fi (breakin sävy)
        { iSmRate, 26000, 44100 }, { iSmBits, 12, 16 },
    };
    // HOUSE: House Percussion-, Vintage House & Techno-, Ultimate Hi-hat- ja Drum Samples -pakettien mittauksista (5.12.2026):
    // clapin purskeet tiheässä (runko 12-25 ms iskun jälkeen), häntä 200-350 ms ja pieni huone; suljettu hatti -20 dB 40-80 ms
    // (VCA 110-230 ms), avoin 150-450 ms; kick 50-58 Hz, keskipitkä; virveli 180-210 Hz, matto ~2-3 kHz.
    static const std::vector<StyleRange> house = {
        { iBursts, 3, 4 }, { iSpacing, 6, 8 }, { iBurstLen, 7, 10 }, { iBodyHz, 950, 1400 }, { iTailLen, 200, 350 }, { iTailLevel, 0.2f, 0.4f },
        { iLpHz, 8000, 11000 }, { iRoomMix, 0.1f, 0.3f }, { iRoomSize, 0.35f, 0.55f },
        { iHatDecay, 110, 230, StyleRange::hatType, 0 }, { iHatDecay, 420, 1200, StyleRange::hatType, 1 },
        { iHatDecay, 800, 1800, StyleRange::hatType, 2 }, { iHatDecay, 800, 1800, StyleRange::hatType, 3 }, { iHatTone, -0.15f, 0.2f },
        { iKTune, 50, 58 }, { iKPitch, 18, 30 }, { iKPitchT, 8, 18 }, { iKDecay, 250, 480 }, { iKCurve, 0, 0.4f },
        { iSnTune, 180, 210 }, { iSnBodyDecay, 110, 190 }, { iSnWireDecay, 170, 300 }, { iSnWireHz, 2200, 3600 }, { iSnSnap, 0.15f, 0.45f },
        { iPcDecay, 0.7f, 1.2f, StyleRange::rel }, { iPcHard, 0.6f, 0.95f },
    };
    // MINIMAL: Minimal House- ja Minimal Percussion -pakettien mittauksista: kaikki lyhyttä ja kuivaa. Perkussiot -40 dB 55-140 ms,
    // clap pieni ja kuiva (runko ~12 ms), hatit hyvin lyhyitä, kick tiukka ja puhdas.
    static const std::vector<StyleRange> minimal = {
        { iBursts, 2, 3 }, { iSpacing, 5, 7 }, { iBurstLen, 5, 8 }, { iBodyHz, 1300, 2200 }, { iBodyQ, 1.5f, 3 }, { iHpHz, 450, 800 },
        { iTailLen, 70, 150 }, { iTailLevel, 0.05f, 0.2f }, { iLpHz, 7000, 10000 }, { iRoomMix, 0, 0.08f },
        { iHatDecay, 50, 120, StyleRange::hatType, 0 }, { iHatDecay, 180, 420, StyleRange::hatType, 1 },
        { iHatDecay, 500, 1000, StyleRange::hatType, 2 }, { iHatDecay, 500, 1000, StyleRange::hatType, 3 }, { iHatHp, 600, 2500 },
        { iKTune, 48, 56 }, { iKPitch, 12, 24 }, { iKPitchT, 6, 14 }, { iKDecay, 160, 300 }, { iKClick, 0.05f, 0.3f },
        { iSnTune, 190, 260 }, { iSnBodyDecay, 60, 120 }, { iSnWireDecay, 90, 180 }, { iSnWireHz, 2500, 5000 }, { iSnSnap, 0.2f, 0.6f },
        { iPcDecay, 0.25f, 0.7f, StyleRange::rel }, { iPcHard, 0.8f, 1 }, { iPcNoise, 0, 0.2f }, { iPcLife, 0.05f, 0.25f },
    };
    return style == rsRom80s ? rom : style == rsModern ? modern : style == rsTrance ? trance : style == rsTechno ? techno : style == rsDnb ? dnb
         : style == rsHouse ? house : style == rsMinimal ? minimal : none;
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

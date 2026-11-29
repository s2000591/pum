#pragma once
// Taputuksen lähtöpisteet (ei JUCEa). Jokainen palauttaa padin neljä kerrosta.
#include "Layout.h"

namespace pum
{
struct Start
{
    const char* name;
    std::array<LayerSnap, kLayers> (*make)();
};

namespace st
{
using Pads = std::array<LayerSnap, kLayers>;
inline Pads one (const LayerSnap& a) { return { a, emptyLayer(), emptyLayer(), emptyLayer() }; }
inline void bars (LayerSnap& s, std::initializer_list<float> levels)
{
    int b = 0; for (float l : levels) if (b < kMaxBursts) s[(size_t) (iBarL + b++)] = l;
}

inline Pads init() { return one (defaultLayer()); }

// TR-808: valkoinen kohina, sahaverho kolmesti 10 ms:n välein, 1 kHz:n kaistanpäästö, "kaikuhäntä"
inline Pads tr808()
{
    auto s = defaultLayer();
    s[iNoiseA] = 0; s[iNoiseMix] = 0; s[iClappers] = 1; s[iPalmAmt] = 0;
    s[iBursts] = 3; s[iSpacing] = 10; s[iBurstLen] = 10; s[iTilt] = 0;
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.01f, 1, 0 }, { 1, 0, 0.5f } }));
    s[iHpHz] = 380; s[iBodyType] = 0; s[iBodyHz] = 1000; s[iBodyQ] = 1.7f; s[iBodyAmt] = 1.0f;
    s[iLpHz] = 9000; s[iTailLevel] = 0.55f; s[iTailLen] = 210; s[iTailHz] = 1000; s[iTailQ] = 1.7f;
    envTo (s, eTail, makeEnv ({ { 0, 0, 0 }, { 0.015f, 1, 0 }, { 1, 0, 0.55f } }));
    s[iFenvAmt] = 0; s[iRoomMix] = 0; s[iLifeTime] = 0.2f; s[iLifeTone] = 0.1f; s[iLifeLevel] = 0.5f; s[iLifeBurst] = 0.05f;
    return one (s);
}

// TR-909: nopeammat purskeet, kirkkaampi runko, pidempi häntä
inline Pads tr909()
{
    auto s = defaultLayer();
    s[iNoiseA] = 0; s[iNoiseMix] = 0; s[iClappers] = 1; s[iPalmAmt] = 0;
    s[iBursts] = 4; s[iSpacing] = 7.5f; s[iBurstLen] = 9; s[iTilt] = -0.2f;
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.02f, 1, 0 }, { 1, 0, 0.55f } }));
    s[iHpHz] = 700; s[iBodyType] = 0; s[iBodyHz] = 1350; s[iBodyQ] = 1.2f; s[iBodyAmt] = 0.85f;
    s[iLpHz] = 11000; s[iTailLevel] = 0.6f; s[iTailLen] = 260; s[iTailHz] = 1250; s[iTailQ] = 1.3f;
    s[iFenvAmt] = 0.3f; s[iFenvTime] = 40; s[iRoomMix] = 0; s[iLifeTime] = 0.2f;
    return one (s);
}

// LinnDrum-henkinen: oikea taputus näytteenä -> muutama taputtaja, vahva kämmenresonanssi, pieni huone
inline Pads linn()
{
    auto s = defaultLayer();
    s[iNoiseA] = 1; s[iNoiseB] = 3; s[iNoiseMix] = 0.4f; s[iVelvet] = 4000;
    s[iClappers] = 3; s[iTimeSpread] = 5; s[iToneSpread] = 3; s[iLevelSpread] = 4; s[iStereoSpread] = 0.3f;
    s[iPalmHz] = 1450; s[iPalmQ] = 4.5f; s[iPalmAmt] = 0.85f; s[iSeed] = 12;
    s[iBursts] = 2; s[iSpacing] = 6; s[iBurstLen] = 18;
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.04f, 1, 0 }, { 0.25f, 0.4f, 0.5f }, { 1, 0, 0.4f } }));
    s[iHpHz] = 450; s[iBodyHz] = 1300; s[iBodyQ] = 1.4f; s[iBodyAmt] = 0.6f; s[iLpHz] = 10000;
    s[iTailLevel] = 0.25f; s[iTailLen] = 120; s[iTailHz] = 1500;
    s[iRoomMix] = 0.3f; s[iRoomSize] = 0.3f; s[iRoomDamp] = 0.55f;
    return one (s);
}

// Porukka: kahdeksan taputtajaa, iso hajonta ajassa, sävyssä ja stereokuvassa, huone
inline Pads crowd()
{
    auto s = defaultLayer();
    s[iNoiseA] = 1; s[iNoiseB] = 3; s[iNoiseMix] = 0.5f; s[iVelvet] = 2500;
    s[iClappers] = 8; s[iTimeSpread] = 24; s[iToneSpread] = 7; s[iLevelSpread] = 6; s[iStereoSpread] = 0.9f;
    s[iPalmHz] = 1300; s[iPalmQ] = 3.5f; s[iPalmAmt] = 0.85f; s[iSeed] = 77;
    s[iBursts] = 1; s[iBurstLen] = 28;
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.03f, 1, 0 }, { 0.2f, 0.35f, 0.6f }, { 1, 0, 0.3f } }));
    s[iHpHz] = 350; s[iBodyHz] = 1200; s[iBodyQ] = 1.0f; s[iBodyAmt] = 0.5f; s[iLpHz] = 9000;
    s[iTailLevel] = 0.15f; s[iTailLen] = 150;
    s[iRoomMix] = 0.4f; s[iRoomSize] = 0.6f; s[iRoomDamp] = 0.5f;
    s[iLevel] = 3; s[iLifeTime] = 2.0f; s[iLifeTone] = 1.0f; s[iLifeLevel] = 2.0f; s[iLifeBurst] = 0.3f;
    return one (s);
}

// Chip (NES): LFSR-kohina, porrastettu (pito + katkaisu) verho, bittimurska
inline Pads chip()
{
    auto s = defaultLayer();
    s[iNoiseA] = 6; s[iNoiseB] = 7; s[iNoiseMix] = 0.15f; s[iLfsrHz] = 42000; s[iBits] = 5; s[iRate] = 32000;
    s[iClappers] = 1; s[iPalmAmt] = 0;
    s[iBursts] = 3; s[iSpacing] = 16.7f; s[iBurstLen] = 14; s[iTilt] = -0.3f;
    envTo (s, eBurst, makeEnv ({ { 0, 1, 0 }, { 0.5f, 1, 0 }, { 0.52f, 0.5f, 0 }, { 0.9f, 0.5f, 0 }, { 0.92f, 0, 0 }, { 1, 0, 0 } }));
    s[iHpHz] = 900; s[iBodyHz] = 2000; s[iBodyQ] = 0.7f; s[iBodyAmt] = 0.3f; s[iLpHz] = 14000;
    s[iTailLevel] = 0.35f; s[iTailLen] = 110; s[iTailHz] = 2200; s[iTailQ] = 0.8f;
    envTo (s, eTail, makeEnv ({ { 0, 1, 0 }, { 0.25f, 1, 0 }, { 0.27f, 0.6f, 0 }, { 0.5f, 0.6f, 0 }, { 0.52f, 0.3f, 0 }, { 0.75f, 0.3f, 0 }, { 0.77f, 0, 0 }, { 1, 0, 0 } }));
    s[iFenvAmt] = 0; s[iRoomMix] = 0; s[iLevel] = -5; s[iLifeTime] = 0; s[iLifeTone] = 0; s[iLifeLevel] = 0; s[iLifeBurst] = 0;
    return one (s);
}

// Tekno-metalli: metallikohina, MS-20-ylipäästö soimaan, RAT, portitettu huone
inline Pads technoMetal()
{
    auto s = defaultLayer();
    s[iNoiseA] = 5; s[iNoiseB] = 0; s[iNoiseMix] = 0.5f; s[iMetalHz] = 310;
    s[iClappers] = 2; s[iTimeSpread] = 2; s[iPalmAmt] = 0.3f;
    s[iBursts] = 4; s[iSpacing] = 7; s[iBurstLen] = 8; s[iTilt] = 0.2f;
    s[iHpHz] = 500; s[iBodyType] = 3; s[iBodyHz] = 1100; s[iBodyQ] = 6; s[iBodyDrive] = 0.4f; s[iBodyAmt] = 0.9f;
    s[iLpHz] = 13000; s[iTailLevel] = 0.4f; s[iTailLen] = 140; s[iTailHz] = 1800;
    s[iRoomMix] = 0.35f; s[iRoomSize] = 0.5f; s[iRoomGate] = 120;
    s[iTransient] = 0.4f; s[iLevel] = 6; s[iDriveType] = 1; s[iDriveAmt] = 0.35f; s[iDriveTone] = 0.55f;
    return one (s);
}

// Trap-pino: kolme kerrosta pienin viivein, eri sävyt ja suunnat
inline Pads trapStack()
{
    auto a = tr909()[0];
    a[iBursts] = 3; a[iSpacing] = 6; a[iTailLen] = 130; a[iLevel] = -2;
    auto b = crowd()[0];
    b[iClappers] = 5; b[iTimeSpread] = 9; b[iDelay] = 7; b[iTone] = 0.35f; b[iRoomMix] = 0.2f; b[iLevel] = -5; b[iPan] = 0.15f;
    auto c = defaultLayer();
    c[iNoiseA] = 3; c[iVelvet] = 1800; c[iClappers] = 2; c[iBursts] = 2; c[iSpacing] = 5; c[iBodyHz] = 800; c[iBodyQ] = 2.5f;
    c[iDelay] = 14; c[iTailLevel] = 0.3f; c[iTailLen] = 90; c[iLevel] = -6; c[iPan] = -0.2f; c[iExciter] = 0.35f;
    return { a, b, c, emptyLayer() };
}

// Goa: tiukka ja kirkas, kynnysketju, Z-plane-partaterä, huone, Haas ja kiilto
inline Pads goa()
{
    auto s = defaultLayer();
    s[iNoiseA] = 0; s[iNoiseB] = 3; s[iNoiseMix] = 0.3f; s[iVelvet] = 6000;
    s[iClappers] = 2; s[iTimeSpread] = 3; s[iPalmAmt] = 0.4f; s[iPalmHz] = 1700;
    s[iBursts] = 4; s[iThreshMode] = 1; s[iThreshold] = 0.1f; s[iBurstLen] = 11; s[iTilt] = -0.15f;
    s[iHpHz] = 800; s[iBodyType] = 16; s[iBodyHz] = 1600; s[iBodyQ] = 2.5f; s[iBodyMorph] = 0.6f; s[iBodyAmt] = 0.8f;
    s[iLpHz] = 15000; s[iTailLevel] = 0.5f; s[iTailLen] = 300; s[iTailHz] = 1800; s[iTailQ] = 1.2f;
    s[iRoomMix] = 0.25f; s[iRoomSize] = 0.5f; s[iRoomDamp] = 0.35f;
    s[iHaas] = 6; s[iExciter] = 0.3f; s[iTransient] = 0.25f; s[iLevel] = -4;
    return one (s);
}
} // namespace st

inline const std::vector<Start>& starts()
{
    static const std::vector<Start> s {
        { "INIT", st::init }, { "808", st::tr808 }, { "909", st::tr909 }, { "LINN", st::linn }, { "CROWD", st::crowd },
        { "CHIP NES", st::chip }, { "TECHNO METAL", st::technoMetal }, { "TRAP STACK", st::trapStack }, { "GOA", st::goa },
    };
    return s;
}

// Uuden kitin oletus: padit 1-8 = lähtöpisteet, loput INIT
inline void initKit (Kit& kit)
{
    const auto& s = starts();
    for (int p = 0; p < kPads; ++p)
    {
        auto& pd = kit.pad[(size_t) p];
        for (auto& x : pd.p) x.store (0.0f);
        pd.p[pCategory].store ((float) catClap);
        const auto L = p + 1 < (int) s.size() ? s[(size_t) (p + 1)].make() : s[0].make();
        for (int l = 0; l < kLayers; ++l) writeLayer (pd.layer[(size_t) l], L[(size_t) l]);
        for (auto& stp : kit.seq[(size_t) p]) stp.store (0);
    }
    // sekvensseriin peruskuvio: taputus 2 ja 4
    kit.seq[0][4].store (1); kit.seq[0][12].store (1);
    kit.bpm.store (120.0f); kit.swing.store (0.0f);
}
} // namespace pum

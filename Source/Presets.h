#pragma once
// Taputuksen lähtöpisteet (ei JUCEa). Jokainen palauttaa padin neljä kerrosta.
#include "Layout.h"

namespace pum
{
inline bool sameName (const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
struct Start
{
    const char* name;
    const char* group;   // valikon alaryhmä
    std::array<LayerSnap, kLayers> (*make)();
    int category = catClap;   // ladattaessa padin kategoria
    int choke = -1;           // ladattaessa padin choke-ryhmä (-1 = ei muuteta)
    void (*padFx) (float*) = nullptr;   // MIXER-MODUULI: ladattaessa padin efektit (esim. aikavenytys), nullptr = ei muuteta
};
inline float startTrim (int i);

namespace st
{
using Pads = std::array<LayerSnap, kLayers>;
inline Pads one (const LayerSnap& a) { return { a, emptyLayer(), emptyLayer(), emptyLayer() }; }
inline void bars (LayerSnap& s, std::initializer_list<float> levels)
{
    int b = 0; for (float l : levels) if (b < kMaxBursts) s[(size_t) (iBarL + b++)] = l;
}

inline Pads init() { return one (defaultLayer()); }

// Vanha 808-mukaelma (ennen v0.26:n kalibrointia): johdettujen lähtöpisteiden pohja, jotta ne eivät muutu.
// Valkoinen kohina, sahaverho kolmesti 10 ms:n välein, 1 kHz:n kaistanpäästö, "kaikuhäntä"
inline Pads tr808Base()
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

// TR-808: valkoinen kohina, sahaverho kolmesti ~12 ms:n välein, 1 kHz:n kaistanpäästö, "kaikuhäntä".
// Kalibroitu oikeaan 808:aan 4.12.2026 (purskeet 0,7 / 12 / 25,4 / 36,6 ms; häntä -16 dB 80 ms, -27 dB 150 ms, -36 dB 300 ms,
// -42 dB 500 ms: nopea alku ja pitkä hiljainen loppu)
inline Pads tr808()
{
    auto s = defaultLayer();
    s[iNoiseA] = 0; s[iNoiseMix] = 0; s[iClappers] = 1; s[iPalmAmt] = 0;
    s[iBursts] = 3; s[iSpacing] = 12; s[iBurstLen] = 12; s[iTilt] = 0;
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.01f, 1, 0 }, { 1, 0, 0.5f } }));
    s[iHpHz] = 380; s[iBodyType] = 0; s[iBodyHz] = 1000; s[iBodyQ] = 1.7f; s[iBodyAmt] = 1.0f;
    s[iLpHz] = 9000; s[iTailLevel] = 0.8f; s[iTailLen] = 700; s[iTailHz] = 1000; s[iTailQ] = 1.7f;
    envTo (s, eTail, makeEnv ({ { 0, 0, 0 }, { 0.006f, 1, 0 }, { 0.07f, 0.2f, 0.4f }, { 0.25f, 0.055f, 0.3f }, { 0.6f, 0.014f, 0.2f }, { 1, 0, 0 } }));
    s[iFenvAmt] = 0; s[iRoomMix] = 0; s[iLifeTime] = 0.2f; s[iLifeTone] = 0.1f; s[iLifeLevel] = 0.5f; s[iLifeBurst] = 0.05f;
    return one (s);
}

// TR-909: kalibroitu oikeita 909-taputuksia vasten (verhot 1 ms / 10 ms ja purske- ja häntäspektrit).
// Neljä purskettava 0, 11, 23 ja 32 ms:n kohdalla (1. hiljaisempi), jokainen putoaa ~4 dB/ms. Häntä alkaa heti,
// lattia purskeiden välissä ~-20 dB, ja se kaartuu alas ~450 ms:ssa. Häntä on leveä kaistanpäästö ~700 Hz:ssä,
// purskeet tasaisia 400 Hz – 7 kHz.
inline Pads tr909()
{
    auto s = defaultLayer();
    s[iNoiseA] = 0; s[iNoiseMix] = 0; s[iClappers] = 1; s[iPalmAmt] = 0;
    s[iBursts] = 4; s[iSpacing] = 11; s[iBurstLen] = 9; s[iTilt] = 0;
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.005f, 1, 0 }, { 1, 0, 0.41f } }));
    s[iBarT + 2] = 1; s[iBarT + 3] = -1;
    bars (s, { 0.51f, 0.97f, 1.0f, 0.6f });
    s[iHpHz] = 320; s[iBodyType] = 0; s[iBodyHz] = 900; s[iBodyQ] = 1.08f; s[iBodyAmt] = 0;
    s[iLpHz] = 10000; s[iTailLevel] = 0.17f; s[iTailLen] = 450; s[iTailHz] = 725; s[iTailQ] = 1.03f; s[iTailStart] = -30;
    envTo (s, eTail, makeEnv ({ { 0, 0, 0 }, { 0.04f, 1, 0 }, { 1, 0, 0.35f } }));
    s[iFenvAmt] = 0; s[iRoomMix] = 0; s[iLifeTime] = 0.2f;
    return one (s);
}

// TR-909 B: kalibroitu Rob Royn 909-sarjan taputuksiin (1995, kuiva). Kapeampi ja tummempi kuin 909:
// purskeet kaistanpäästettyinä ~1 kHz:n ympäriltä, neljäs purske venyy häntään, häntä kapea ~1 kHz.
inline Pads tr909b()
{
    auto s = tr909()[0];
    s[iBarT + 2] = 2; s[iBarT + 3] = -1;
    bars (s, { 0.9f, 1.0f, 0.75f, 0.8f });
    s[iBodyType] = 0; s[iBodyHz] = 950; s[iBodyQ] = 1.0f; s[iBodyAmt] = 0.62f;
    s[iHpHz] = 600; s[iLpHz] = 16000;
    s[iTailLevel] = 0.3f; s[iTailLen] = 700; s[iTailHz] = 950; s[iTailQ] = 5.0f; s[iTailStart] = -30;
    envTo (s, eTail, makeEnv ({ { 0, 0, 0 }, { 0.015f, 0.4f, 0 }, { 0.07f, 1, 0 }, { 0.14f, 0.25f, 0 }, { 0.3f, 0.08f, 0 }, { 1, 0, 0.6f } }));
    envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.005f, 1, 0 }, { 1, 0, 0.1f } }));
    return one (s);
}

// Vanha 909-lähtöpiste (ennen kalibrointia); TRAP STACKin pohja pysyy ennallaan
inline Pads tr909Old()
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
    auto a = tr909Old()[0];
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

// ---------------------------------------------------------------------------
// Lisää lähtöpisteitä genreittäin
namespace W { enum { white = 0, pink, brown, velvet, crackle, metal, nesL, nesS }; }
namespace B { enum { clean = 0, sem, pol, ms20, wasp, steiner, serge, zVowel, zPhaser, zComb, zPhone, zFat, zDrop, zMetal, zDiss, zHarm, zRazor, zRadio }; }
namespace D { enum { off = 0, rat, od, fuzz, fold, crush, ts808, muff, ds1, distp, fface, octavia, hm2, klon }; }
inline EnvPts expDecay (float att, float c) { return makeEnv ({ { 0, 0, 0 }, { att, 1, 0 }, { 1, 0, c } }); }

// --- klassikot
// 707: sovitettu mitattuun ROM-taputukseen (docs/SAMPLEPAKETIT.md): 4 pursketta ~11 ms välein, -40 dB ~150 ms,
// painopiste ~2 kHz
inline Pads tr707()
{
    auto s = tr909Old()[0];
    s[iNoiseA] = W::white; s[iNoiseB] = W::velvet; s[iNoiseMix] = 0.35f; s[iVelvet] = 5000;
    s[iBursts] = 4; s[iSpacing] = 10; s[iBurstLen] = 14; s[iBodyHz] = 1250; s[iBodyQ] = 1.4f; s[iHpHz] = 500;
    s[iTailLen] = 230; s[iTailLevel] = 0.45f; s[iTailHz] = 1300; s[iRoomMix] = 0.15f; s[iRoomSize] = 0.25f; s[iBits] = 10; s[iRate] = 25000;
    return one (s);
}
inline Pads dmx()
{
    auto s = linn()[0];
    s[iClappers] = 2; s[iBursts] = 3; s[iSpacing] = 8; s[iBodyHz] = 1050; s[iPalmHz] = 1150; s[iBits] = 8; s[iRate] = 24000;
    s[iLpHz] = 8000; s[iTailLevel] = 0.35f; s[iTailLen] = 170; s[iRoomMix] = 0.2f;
    return one (s);
}
inline Pads sp1200()
{
    auto s = linn()[0];
    s[iBits] = 12; s[iRate] = 26040; s[iLpHz] = 9500; s[iLpRes] = 0.25f; s[iDriveType] = D::ts808; s[iDriveAmt] = 0.2f; s[iDriveTone] = 0.4f;
    s[iRoomMix] = 0.18f; s[iTransient] = 0.2f;
    return one (s);
}

// --- akustinen
inline Pads soloHand()
{
    auto s = defaultLayer();
    s[iNoiseA] = W::pink; s[iNoiseB] = W::velvet; s[iNoiseMix] = 0.4f; s[iVelvet] = 3500;
    s[iClappers] = 1; s[iPalmHz] = 1250; s[iPalmQ] = 5; s[iPalmAmt] = 0.9f;
    s[iBursts] = 1; s[iBurstLen] = 22; envTo (s, eBurst, makeEnv ({ { 0, 0, 0 }, { 0.03f, 1, 0 }, { 0.2f, 0.3f, 0.6f }, { 1, 0, 0.3f } }));
    s[iHpHz] = 300; s[iBodyAmt] = 0.4f; s[iTailLevel] = 0.1f; s[iTailLen] = 80; s[iRoomMix] = 0.22f; s[iRoomSize] = 0.25f; s[iRoomDamp] = 0.6f;
    s[iLifeTime] = 0.3f; s[iLifeTone] = 0.6f; s[iLifeLevel] = 1.5f;
    return one (s);
}
inline Pads cupped()
{
    auto s = soloHand()[0];
    s[iPalmHz] = 780; s[iPalmQ] = 7; s[iBodyHz] = 800; s[iBodyQ] = 2.5f; s[iLpHz] = 6000; s[iBurstLen] = 26;
    return one (s);
}
inline Pads flatSlap()
{
    auto s = soloHand()[0];
    s[iPalmHz] = 2300; s[iPalmQ] = 2; s[iBodyHz] = 2400; s[iBodyQ] = 1; s[iHpHz] = 700; s[iBurstLen] = 12; s[iTransient] = 0.35f;
    return one (s);
}
inline Pads stadium()
{
    auto s = crowd()[0];
    s[iTimeSpread] = 30; s[iClappers] = 8; s[iSeed] = 401; s[iRoomMix] = 0.55f; s[iRoomSize] = 0.9f; s[iRoomDamp] = 0.65f;
    s[iTailLevel] = 0.3f; s[iTailLen] = 500; s[iTailHz] = 1100; s[iWidth] = 1.4f;
    return one (s);
}
inline Pads fingerSnap()
{
    auto s = defaultLayer();
    s[iNoiseA] = W::white; s[iNoiseB] = W::velvet; s[iNoiseMix] = 0.5f; s[iVelvet] = 6000;
    s[iClappers] = 1; s[iPalmHz] = 2800; s[iPalmQ] = 8; s[iPalmAmt] = 0.9f;
    s[iBursts] = 1; s[iBurstLen] = 6; envTo (s, eBurst, expDecay (0.02f, 0.7f));
    s[iHpHz] = 1500; s[iBodyHz] = 3000; s[iBodyQ] = 1.5f; s[iBodyAmt] = 0.6f;
    s[iTailLevel] = 0.2f; s[iTailLen] = 50; s[iTailHz] = 3000; s[iRoomMix] = 0.12f; s[iRoomSize] = 0.2f; s[iTransient] = 0.3f;
    return one (s);
}

// --- 80-luku
inline Pads gated80s()
{
    auto s = tr909Old()[0];
    s[iRoomMix] = 0.7f; s[iRoomSize] = 0.85f; s[iRoomDamp] = 0.35f; s[iRoomGate] = 230; s[iTailLevel] = 0.3f;
    s[iTransient] = 0.3f; s[iWidth] = 1.3f;
    return one (s);
}
inline Pads reverse()
{
    auto s = tr909Old()[0];
    s[iSwellLevel] = 0.8f; s[iSwellLen] = 180; s[iTailLevel] = 0.15f; s[iTailLen] = 80;
    envTo (s, eTail, makeEnv ({ { 0, 0, 0 }, { 0.02f, 1, 0 }, { 1, 0, 0.3f } }));
    s[iRoomMix] = 0.2f;
    return one (s);
}
inline Pads powerClap()
{
    auto s = tr909Old()[0];
    s[iRoomMix] = 0.5f; s[iRoomSize] = 0.7f; s[iRoomGate] = 160; s[iDriveType] = D::ts808; s[iDriveAmt] = 0.4f;
    s[iExciter] = 0.35f; s[iTransient] = 0.45f; s[iHaas] = 8;
    return one (s);
}

// --- chip
inline Pads gameBoy()
{
    auto s = chip()[0];
    s[iNoiseA] = W::nesL; s[iNoiseMix] = 0; s[iLfsrHz] = 16000; s[iBits] = 4; s[iRate] = 16384; s[iBursts] = 2; s[iSpacing] = 15.6f;
    s[iBodyAmt] = 0; s[iHpHz] = 500; s[iLpHz] = 10000; s[iTailLen] = 90;
    return one (s);
}
inline Pads c64()
{
    auto s = chip()[0];
    s[iNoiseA] = W::nesL; s[iNoiseMix] = 0; s[iLfsrHz] = 60000; s[iBits] = 8; s[iRate] = 44100;
    s[iBodyType] = B::sem; s[iBodyHz] = 1800; s[iBodyQ] = 4; s[iBodyAmt] = 0.9f; s[iFenvAmt] = 1.0f; s[iFenvTime] = 80;
    envTo (s, eBurst, expDecay (0.01f, 0.4f));
    return one (s);
}
inline Pads amiga()
{
    auto s = tr909Old()[0];
    s[iBits] = 8; s[iRate] = 16726; s[iLpHz] = 7000; s[iRoomMix] = 0;
    return one (s);
}

// --- tekno
inline Pads warehouse()
{
    auto s = tr909Old()[0];
    s[iRoomMix] = 0.38f; s[iRoomSize] = 0.75f; s[iRoomDamp] = 0.6f; s[iDriveType] = D::rat; s[iDriveAmt] = 0.18f; s[iDriveTone] = 0.45f;
    s[iTailLen] = 320;
    return one (s);
}
inline Pads minimalClick()
{
    auto s = defaultLayer();
    s[iNoiseA] = W::velvet; s[iVelvet] = 2500; s[iClappers] = 1; s[iPalmAmt] = 0.3f; s[iPalmHz] = 2500;
    s[iBursts] = 2; s[iSpacing] = 4; s[iBurstLen] = 3; envTo (s, eBurst, expDecay (0.02f, 0.8f));
    s[iHpHz] = 2000; s[iBodyHz] = 3500; s[iBodyQ] = 1; s[iBodyAmt] = 0.5f; s[iTailLevel] = 0.25f; s[iTailLen] = 45; s[iTailHz] = 4000;
    s[iRoomMix] = 0.1f; s[iRoomSize] = 0.15f;
    return one (s);
}
inline Pads industrial()
{
    auto s = technoMetal()[0];
    s[iMetalHz] = 180; s[iDriveType] = D::hm2; s[iDriveAmt] = 0.6f; s[iCombMs] = 3.3f; s[iCombFb] = 0.6f; s[iCombMix] = 0.4f;
    s[iBodyQ] = 9; s[iRoomGate] = 0; s[iRoomMix] = 0.3f; s[iRoomSize] = 0.6f; s[iLevel] = 0;
    return one (s);
}
inline Pads hardTechno()
{
    auto s = tr909Old()[0];
    s[iBursts] = 3; s[iSpacing] = 6; s[iBurstLen] = 7; s[iDriveType] = D::muff; s[iDriveAmt] = 0.45f; s[iDriveTone] = 0.6f;
    s[iTransient] = 0.5f; s[iTailLen] = 180; s[iHpHz] = 900;
    return one (s);
}

// --- house
inline Pads garage()
{
    auto a = fingerSnap()[0]; a[iLevel] = -3;
    auto b = tr909Old()[0]; b[iDelay] = 4; b[iLevel] = -4; b[iTailLen] = 200; b[iPan] = 0.1f;
    return { a, b, emptyLayer(), emptyLayer() };
}
inline Pads deepHouse()
{
    auto s = linn()[0];
    s[iLpHz] = 6000; s[iBodyHz] = 1000; s[iTailLevel] = 0.35f; s[iTailLen] = 260; s[iRoomMix] = 0.35f; s[iRoomSize] = 0.55f; s[iRoomDamp] = 0.7f;
    s[iTransient] = -0.2f;
    return one (s);
}
// House-clapit mitatun ajoituksen mukaan (docs/SAMPLEPAKETIT.md, House Percussion): ensimmäinen purske on ruudussa, mutta
// voimakkain kohta tulee 12-35 ms myöhemmin (purskeiden tasot nousevat loppua kohti), jolloin kick lyö ensin ja clap täyttää
inline Pads houseLate()
{
    auto s = tr909()[0];
    s[iBursts] = 4; s[iSpacing] = 7; s[iBurstLen] = 8; s[iBarT + 2] = 0; s[iBarT + 3] = 0;
    bars (s, { 0.3f, 0.45f, 0.7f, 1.0f });
    s[iBodyHz] = 1100; s[iBodyAmt] = 0.4f; s[iLpHz] = 9000; s[iTailLevel] = 0.3f; s[iTailLen] = 300; s[iRoomMix] = 0.2f; s[iRoomSize] = 0.45f;
    return one (s);
}
inline Pads minimalClap()   // rominimal / minimal: lyhyt, kuiva, pieni; runko ~12 ms iskun jälkeen
{
    auto s = tr909()[0];
    s[iBursts] = 3; s[iSpacing] = 6; s[iBurstLen] = 6; s[iBarT + 2] = 0; s[iBarT + 3] = 0;
    bars (s, { 0.35f, 0.6f, 1.0f });
    s[iHpHz] = 500; s[iBodyHz] = 1500; s[iBodyAmt] = 0.5f; s[iBodyQ] = 2.0f; s[iLpHz] = 8000; s[iTailLevel] = 0.1f; s[iTailLen] = 110; s[iRoomMix] = 0;
    return one (s);
}
inline Pads lofiHouseClap()   // lofi house: sama ajoitus, 12-bittinen ja tumma, kevyt särö ja huone
{
    auto s = houseLate()[0];
    s[iBits] = 10; s[iRate] = 18000; s[iLpHz] = 5200; s[iDriveType] = D::ts808; s[iDriveAmt] = 0.3f; s[iDriveTone] = 0.4f; s[iRoomMix] = 0.3f; s[iRoomSize] = 0.5f;
    return one (s);
}
inline Pads disco()
{
    auto s = crowd()[0];
    s[iClappers] = 4; s[iTimeSpread] = 12; s[iRoomMix] = 0.3f; s[iRoomSize] = 0.45f; s[iBodyHz] = 1400; s[iLpHz] = 11000; s[iSeed] = 23;
    return one (s);
}

// --- goa / psy
inline Pads psyTight()
{
    auto s = goa()[0];
    s[iTailLevel] = 0.15f; s[iTailLen] = 70; s[iRoomMix] = 0.08f; s[iHpHz] = 1200; s[iBursts] = 3; s[iTransient] = 0.4f;
    return one (s);
}
inline Pads fullOn()
{
    auto a = goa()[0];
    auto b = tr909Old()[0]; b[iDelay] = 3; b[iLevel] = -5; b[iRoomMix] = 0.4f; b[iRoomSize] = 0.7f; b[iHaas] = 11; b[iExciter] = 0.4f;
    return { a, b, emptyLayer(), emptyLayer() };
}
inline Pads darkPsy()
{
    auto s = technoMetal()[0];
    s[iBodyType] = B::zRadio; s[iBodyMorph] = 0.35f; s[iBodyQ] = 3; s[iBodyDrive] = 0.3f; s[iDriveType] = D::off;
    s[iCombMs] = 7.5f; s[iCombFb] = 0.55f; s[iCombMix] = 0.35f; s[iTailLevel] = 0.5f; s[iTailLen] = 380; s[iRoomGate] = 0; s[iLevel] = 0;
    return one (s);
}

// --- trap / hiphop
inline Pads lofiHiphop()
{
    auto s = linn()[0];
    s[iNoiseB] = W::crackle; s[iNoiseMix] = 0.35f; s[iBits] = 10; s[iRate] = 22050; s[iLpHz] = 5000; s[iRoomMix] = 0.3f;
    s[iDriveType] = D::klon; s[iDriveAmt] = 0.3f;
    return one (s);
}
inline Pads boomBap()
{
    auto s = linn()[0];
    s[iDriveType] = D::ts808; s[iDriveAmt] = 0.35f; s[iDriveTone] = 0.45f; s[iLpHz] = 7000; s[iTransient] = 0.25f; s[iRoomMix] = 0.15f;
    return one (s);
}
inline Pads drill()
{
    auto a = fingerSnap()[0]; a[iLevel] = -2;
    auto b = tr909Old()[0]; b[iBursts] = 2; b[iSpacing] = 5; b[iTailLen] = 110; b[iDelay] = 2; b[iLevel] = -5; b[iExciter] = 0.4f; b[iHpHz] = 1100;
    return { a, b, emptyLayer(), emptyLayer() };
}

// --- kokeelliset
inline Pads phaserClap()
{
    auto s = tr909Old()[0];
    s[iBodyType] = B::zPhaser; s[iBodyMorph] = 0.2f; s[iBodyQ] = 4; s[iFenvAmt] = 2.0f; s[iFenvTime] = 220; s[iTailLen] = 300;
    envTo (s, eFilter, makeEnv ({ { 0, 0, 0 }, { 1, 1, -0.3f } }));
    return one (s);
}
inline Pads vowelClap()
{
    auto s = crowd()[0];
    s[iBodyType] = B::zVowel; s[iBodyMorph] = 0.7f; s[iBodyQ] = 3; s[iBodyAmt] = 1; s[iClappers] = 4; s[iTimeSpread] = 10;
    return one (s);
}
inline Pads metalBell()
{
    auto s = tr909Old()[0];
    s[iBodyType] = B::zMetal; s[iBodyMorph] = 0.4f; s[iBodyQ] = 5; s[iCombMs] = 2.2f; s[iCombFb] = 0.7f; s[iCombMix] = 0.35f; s[iTailLen] = 350;
    return one (s);
}
inline Pads radioClap()
{
    auto s = tr808Base()[0];
    s[iBodyType] = B::zRadio; s[iBodyMorph] = 0.8f; s[iBodyQ] = 2.5f; s[iBits] = 7; s[iRate] = 11000; s[iLpHz] = 6000;
    return one (s);
}
inline Pads sergePing()
{
    auto s = tr808Base()[0];
    s[iBodyType] = B::serge; s[iBodyHz] = 1300; s[iBodyQ] = 10; s[iBodyAmt] = 1; s[iFenvAmt] = -0.8f; s[iFenvTime] = 120; s[iTailLevel] = 0.3f;
    return one (s);
}
inline Pads rust()
{
    auto s = soloHand()[0];
    s[iNoiseA] = W::crackle; s[iNoiseB] = W::brown; s[iNoiseMix] = 0.4f; s[iCrackle] = 1500; s[iClappers] = 3; s[iTimeSpread] = 7;
    s[iDriveType] = D::fuzz; s[iDriveAmt] = 0.5f; s[iDriveTone] = 0.4f; s[iBodyType] = B::pol; s[iBodyHz] = 1100; s[iBodyQ] = 3;
    return one (s);
}
// --- Symbaalit: 909-tyyppinen ROM ilman näytteitä (kdrum::RomCymbal), kalibroitu oikeisiin 909-näytteisiin
inline LayerSnap cym (int type, float levelDb)
{
    auto s = defaultLayer (gHat);
    hatTypeDefaults (s, type);
    s[iLevel] = levelDb;
    return s;
}
inline Pads hat909c() { return one (cym (0, 0)); }
inline Pads hat909o() { return one (cym (1, 0)); }
inline Pads crash909() { return one (cym (2, 0)); }
inline Pads ride909() { return one (cym (3, 0)); }
// avoimen hatin vertailuversiot A-D (E = 909 OPEN): A raaka (FM-vaellus, napakka alku, ei kallistusta)
inline LayerSnap openA()
{
    auto s = cym (1, 0);
    s[iHatMetal] = 0.85f; s[iHatFm] = 1.0f; s[iHatTilt] = -2.5f; s[iHatAttack] = 0.0f; s[iHatClick] = 0.25f;
    return s;
}
inline Pads openAp() { return one (openA()); }
inline Pads openB() { auto s = openA(); s[iHatMetal] = 1.0f; return one (s); }
inline Pads openC() { auto s = openA(); s[iHatMetal] = 1.0f; s[iHatFm] = 0.1f; return one (s); }
inline Pads openD() { auto s = openA(); s[iHatMetal] = 1.0f; s[iHatFm] = 0.1f; s[iHatModes] = 100; return one (s); }
inline Pads darkClosed()
{
    auto s = cym (0, 0); s[iHatTone] = -0.4f; s[iHatTilt] = -2.0f; s[iHatDarken] = 0.4f; s[iHatDecay] = 160;
    return one (s);
}
inline Pads pedalHat()
{
    auto s = cym (0, 0); s[iHatAttack] = 6.0f; s[iHatHit] = 0.5f; s[iHatClick] = 0.0f; s[iHatDecay] = 70; s[iHatTone] = -0.15f;
    return one (s);
}
inline Pads longOpen()
{
    auto s = cym (1, 0); s[iHatRomLen] = 0.9f; s[iHatCore] = 1.4f; s[iHatDecay] = 900; s[iHatSwing] = 0.35f;
    return one (s);
}
inline Pads lofiHat()
{
    auto s = cym (0, 0); s[iHatBits] = 4; s[iHatRomRate] = 16000; s[iHatModes] = 60; s[iHatHp] = 600;
    return one (s);
}
inline Pads china()
{
    auto s = cym (2, 0); s[iHatModes] = 70; s[iHatTilt] = 2.0f; s[iHatShimmer] = 0.8f; s[iHatFm] = 0.6f; s[iHatBell] = 0.2f; s[iHatTone] = -0.2f;
    return one (s);
}
inline Pads rideBell()
{
    auto s = cym (3, 0); s[iHatBell] = 0.9f; s[iHatModes] = 120; s[iHatTilt] = -1.0f;
    return one (s);
}
// --- Hattilähtöpisteet (2.12.2026): 909:n avoimen ja suljetun hatin muunnelmia ja muita koneita mukailevia
inline LayerSnap hatv (int type, std::initializer_list<std::pair<int, float>> v)
{
    auto s = cym (type, 0);
    for (auto& x : v) s[(size_t) x.first] = x.second;
    return s;
}
// 909:n decay-nupin asennot ja viritys
inline Pads hatOpenShort() { return one (hatv (1, { { iHatDecay, 800 } })); }                     // avoin, decay-nuppi 0
inline Pads hatHalfOpen() { return one (hatv (1, { { iHatDecay, 280 }, { iHatVelDecay, 0.3f } })); }
inline Pads hatTight() { return one (hatv (0, { { iHatDecay, 80 } })); }                          // suljettu, decay-nuppi 0
inline Pads hatOpenLow() { return one (hatv (1, { { iHatTune, -4 }, { iHatDecay, 1300 } })); }    // technon alas viritetty avoin
inline Pads hatClosedLow() { return one (hatv (0, { { iHatTune, -4 } })); }
inline Pads hatClosedHigh() { return one (hatv (0, { { iHatTune, 5 }, { iHatDecay, 120 }, { iHatHp, 900 } })); }
// muita koneita mukaillen (eivät tarkkoja kopioita)
inline Pads hat808c()   // TR-808: WAVE 808 = kuusi kanttiaaltoa + kaistanpäästöt, kalibroitu oikeaan 808:aan 4.12.2026 (CH: -20 dB 41 ms, -40 dB 75 ms)
{
    return one (hatv (0, { { iHatWave, 4 }, { iHatShimmer, 0.05f }, { iHatFm, 0 }, { iHatBits, 16 }, { iHatRomRate, 48000 }, { iHatTone, 0 }, { iHatTilt, 0 },
                           { iHatHp, 300 }, { iHatCore, 3 }, { iHatDecay, 118 }, { iHatAttack, 0.3f }, { iHatClick, 0 }, { iHatHit, 0 }, { iHatSplash, 0 },
                           { iHatBloom, 0 }, { iHatSwing, 0 }, { iHatBell, 0 } }));
}
inline Pads hat808o()   // OH: DECAY-nupin keskikohta (-5 dB 150 ms, -10 dB 300 ms)
{
    return one (hatv (1, { { iHatWave, 4 }, { iHatShimmer, 0.05f }, { iHatFm, 0 }, { iHatBits, 16 }, { iHatRomRate, 48000 }, { iHatTone, 0 }, { iHatTilt, 0 },
                           { iHatHp, 300 }, { iHatCore, 4 }, { iHatRomLen, 1.6f }, { iHatDecay, 1300 }, { iHatCurve, 0.5f }, { iHatAttack, 0.3f }, { iHatClick, 0 }, { iHatHit, 0 },
                           { iHatSplash, 0 }, { iHatBloom, 0 }, { iHatSwing, 0 }, { iHatBell, 0 } }));
}
// 808-symbaali: sama lähde, kaksi kaistaa (~3,4 kHz soi pitkään, ~7 kHz lyhyesti). TILT = 808:n TONE, CORE DECAY = DECAY.
inline Pads cym808()
{
    return one (hatv (2, { { iHatWave, 4 }, { iHatShimmer, 0.05f }, { iHatFm, 0 }, { iHatBits, 16 }, { iHatRomRate, 48000 }, { iHatTone, 0 }, { iHatTilt, 0 },
                           { iHatHp, 300 }, { iHatCore, 3.4f }, { iHatRomLen, 3.6f }, { iHatLinear, 0 }, { iHatDecay, 9000 }, { iHatAttack, 2 }, { iHatClick, 0 },
                           { iHatHit, 0 }, { iHatSplash, 0 }, { iHatBloom, 0 }, { iHatSwing, 0 }, { iHatBell, 0 } }));
}
inline Pads hatNoise()   // CR-78 / 606-henkinen kohinahatti: lähes pelkkää suodatettua kohinaa
{
    return one (hatv (0, { { iHatMetal, 0.15f }, { iHatBits, 16 }, { iHatRomRate, 48000 }, { iHatHp, 3500 }, { iHatTilt, 2.0f }, { iHatDecay, 70 },
                           { iHatAttack, 0.5f }, { iHatHit, 0 } }));
}
inline Pads hat12bit()   // 80-luvun näytekone: 12 bittiä, 26 kHz, tumma ja paksu
{
    return one (hatv (0, { { iHatBits, 12 }, { iHatRomRate, 26040 }, { iHatTune, -2 }, { iHatLp, 11000 }, { iHatDecay, 140 }, { iHatHit, 0.4f } }));
}
// tyylit
inline Pads hatPsy()     // psy/goa: lyhyt, kirkas, terävä tikki 16-osiin
{
    return one (hatv (0, { { iHatDecay, 45 }, { iHatTilt, 2.0f }, { iHatHp, 1800 }, { iHatClick, 0.25f }, { iHatAttack, 0.5f }, { iHatTune, 2 },
                           { iHatVelDecay, 0.4f } }));
}
inline Pads hatGoaOpen() { return one (hatv (1, { { iHatTune, 3 }, { iHatDecay, 420 }, { iHatHp, 900 }, { iHatTilt, 1.0f } })); }
inline Pads hatMinimalTick() { return one (hatv (0, { { iHatDecay, 22 }, { iHatRomLen, 0.06f }, { iHatHp, 2500 }, { iHatModes, 120 }, { iHatClick, 0.4f }, { iHatAttack, 0 } })); }
inline Pads hatHouseOpen()   // house: pehmeä, hieman tumma avoin, joka ei pistä läpi
{
    return one (hatv (1, { { iHatTune, -2 }, { iHatDecay, 500 }, { iHatTilt, -1.5f }, { iHatAttack, 5.0f }, { iHatLp, 14000 }, { iHatClick, 0 } }));
}
inline Pads hatSizzle()      // pitkä, elävä ja keinuva: lähempänä oikeaa peltiä
{
    return one (hatv (1, { { iHatRomLen, 1.6f }, { iHatCore, 2.2f }, { iHatDecay, 1800 }, { iHatSwing, 0.5f }, { iHatShimmer, 1.0f }, { iHatBloom, 0.5f },
                           { iHatBits, 12 }, { iHatMetal, 0.9f } }));
}
inline Pads hatShaker()      // hidas nousu ja kohinaa: shaker / hengittävä hatti
{
    return one (hatv (0, { { iHatMetal, 0.35f }, { iHatAttack, 14.0f }, { iHatDecay, 95 }, { iHatHp, 2200 }, { iHatClick, 0 }, { iHatHit, 0 }, { iHatBits, 10 },
                           { iHatJitter, 1.5f } }));
}
inline Pads hatSquareMetal()   // kanttiaalto-osasävelet tiheänä: karkea, sähköinen metalli
{
    return one (hatv (1, { { iHatWave, 2 }, { iHatModes, 80 }, { iHatPartials, -1 }, { iHatShimmer, 0.3f }, { iHatFm, 0.3f }, { iHatDecay, 450 }, { iHatTone, -0.3f }, { iHatHp, 1200 } }));
}
inline Pads hatSawFizz()       // saha-aallot: sihisevä, analoginen "fizz"
{
    return one (hatv (0, { { iHatWave, 3 }, { iHatModes, 40 }, { iHatPartials, -1 }, { iHatShimmer, 0.4f }, { iHatDecay, 110 }, { iHatTone, -0.5f }, { iHatHp, 2500 }, { iHatBits, 12 } }));
}
inline Pads hatGritOpen()      // 909 OPEN, jonka häntä hajoaa 6-bittiseksi kohinaksi
{
    return one (hatv (1, { { iHatGrit, 1 }, { iHatDecay, 2250 } }));
}
inline Pads hatCrunch()      // murskattu: 3 bittiä ja 11 kHz, peilikuvat mukana
{
    return one (hatv (1, { { iHatBits, 3 }, { iHatRomRate, 11000 }, { iHatDecay, 350 }, { iHatModes, 200 }, { iHatHp, 500 } }));
}
inline Pads hatBellTick()    // harvat osasävelet ja kelloa: helisevä metallinen tikki
{
    return one (hatv (0, { { iHatModes, 30 }, { iHatBell, 0.45f }, { iHatShimmer, 0.2f }, { iHatFm, 0.2f }, { iHatDecay, 180 }, { iHatTone, 0.2f }, { iHatBits, 8 } }));
}
// --- Virvelit (kdrum::Snare)
inline LayerSnap snare (std::initializer_list<std::pair<int, float>> v = {})
{
    auto s = defaultLayer (gSnare);
    for (auto& x : v) s[(size_t) x.first] = x.second;
    return s;
}
inline Pads snInit() { return one (snare()); }
inline Pads snTight() { return one (snare ({ { iSnTune, 215 }, { iSnBodyDecay, 80 }, { iSnWireDecay, 110 }, { iSnPos, 0.45f }, { iSnWireHz, 5200 }, { iSnSnap, 0.45f } })); }
inline Pads snFat() { return one (snare ({ { iSnTune, 150 }, { iSnBodyDecay, 220 }, { iSnPos, 0.1f }, { iSnOvertones, 0.35f }, { iSnWireDecay, 260 }, { iSnWireHz, 3200 }, { iSnDrive, 0.25f }, { iSnPitch, 14 } })); }
inline Pads snPiccolo() { return one (snare ({ { iSnTune, 290 }, { iSnBodyDecay, 90 }, { iSnPos, 0.6f }, { iSnOvertones, 0.7f }, { iSnWireDecay, 150 }, { iSnWireHz, 6000 }, { iSnWireTone, 0.8f }, { iSnPitch, 6 } })); }
// TR-808-virveli, kalibroitu oikeaan 808:aan 4.12.2026 (TONE ja SNAPPY keskellä): soinnit 172 ja 339 Hz (808 TONE), kohina ~3 kHz
inline Pads sn808ish() { return one (snare ({ { iSnTune, 172 }, { iSnTone2, 0.6f }, { iSnPos, 0.0f }, { iSnOvertones, 0.0f }, { iSnPitch, 2.5f }, { iSnPitchT, 3 }, { iSnBodyDecay, 180 },
                                              { iSnWire, 1.0f }, { iSnWireHz, 3200 }, { iSnWireTone, 0.5f }, { iSnWireDecay, 215 }, { iSnSnap, 0.05f }, { iSnLp, 5500 }, { iSnWidth, 0.0f } })); }
// ehdollinen matto: räminän pituus tulee iskun voimasta
inline Pads snRattle() { return one (snare ({ { iSnRattle, 1.0f }, { iSnThresh, 0.1f }, { iSnBodyDecay, 260 }, { iSnPos, 0.25f }, { iSnWireHz, 3800 } })); }
inline Pads snBuzz() { return one (snare ({ { iSnRattle, 1.0f }, { iSnBuzz, 0.75f }, { iSnThresh, 0.06f }, { iSnBodyDecay, 320 }, { iSnTune, 165 }, { iSnPitch, 5 }, { iSnWireHz, 3000 }, { iSnWireTone, 0.3f } })); }
inline Pads snGhost() { return one (snare ({ { iSnRattle, 0.8f }, { iSnThresh, 0.3f }, { iSnBodyDecay, 150 }, { iSnVelLevel, 0.9f }, { iSnSnap, 0.2f } })); }
// ROM-virvelit
inline Pads snRom8() { return one (snare ({ { iSnBits, 8 }, { iSnRate, 15000 }, { iSnTune, 200 }, { iSnWireDecay, 150 }, { iSnDrive, 0.15f }, { iSnWidth, 0.0f } })); }
inline Pads snRom12() { return one (snare ({ { iSnBits, 12 }, { iSnRate, 26040 }, { iSnTune, 170 }, { iSnBodyDecay, 170 }, { iSnPos, 0.15f }, { iSnLp, 11000 }, { iSnDrive, 0.2f }, { iSnWidth, 0.0f } })); }
inline Pads snCrushed() { return one (snare ({ { iSnBits, 4 }, { iSnRate, 9000 }, { iSnWireDecay, 240 }, { iSnHp, 150 } })); }
// taputusvirveli, kanttilyönnit, lyöntikohta
inline Pads snClap() { return one (snare ({ { iSnBursts, 3 }, { iSnBurstMs, 10 }, { iSnWireHz, 2600 }, { iSnWireTone, 0.25f }, { iSnWireDecay, 230 }, { iSnBody, 0.6f }, { iSnWidth, 0.6f } })); }
inline Pads snRimshot() { return one (snare ({ { iSnRim, 1.0f }, { iSnPos, 0.7f }, { iSnBody, 0.7f }, { iSnWire, 0.6f }, { iSnSnap, 0.6f }, { iSnWireDecay, 150 } })); }
inline Pads snSideStick() { return one (snare ({ { iSnRim, 1.0f }, { iSnBody, 0.15f }, { iSnWire, 0.06f }, { iSnSnap, 0.7f }, { iSnWireDecay, 60 }, { iSnHp, 250 } })); }
inline Pads snEdge() { return one (snare ({ { iSnPos, 0.95f }, { iSnOvertones, 0.8f }, { iSnBodyDecay, 200 }, { iSnWire, 0.5f }, { iSnWireTone, 0.7f } })); }
// viritetty: sama virveli kvinttiä ylempänä (kopioi padeille ja muuta NOTE +/-)
inline Pads snNote() { return one (snare ({ { iSnSemi, 7 }, { iSnBodyDecay, 260 }, { iSnOvertones, 0.25f }, { iSnPos, 0.1f }, { iSnPitch, 3 }, { iSnWire, 0.45f }, { iSnRattle, 0.6f } })); }
// --- Uudet taputukset (2.12.2026)
inline Pads clapMetal()   // purskeiden sisältö on 909-hatin metallia
{
    auto s = tr909()[0];
    s[iNoiseA] = 8; s[iNoiseMix] = 0.0f; s[iMetalHz] = 205; s[iBodyAmt] = 0.35f; s[iLpHz] = 15000; s[iHpHz] = 700; s[iPalmAmt] = 0.2f;
    return one (s);
}
inline Pads clapMetalLow() { auto s = clapMetal()[0]; s[iMetalHz] = 120; s[iNoiseB] = 0; s[iNoiseMix] = 0.25f; s[iBodyAmt] = 0.5f; return one (s); }
inline Pads clapChord()   // A-duuri soi taputuksen alla
{
    auto s = tr909()[0];
    s[iChordMix] = 0.6f; s[iChordNote] = 69; s[iChordType] = 2; s[iChordRing] = 0.55f;
    return one (s);
}
inline Pads clapBell() { auto s = tr808Base()[0]; s[iChordMix] = 0.85f; s[iChordNote] = 76; s[iChordType] = 5; s[iChordRing] = 0.9f; s[iTailLevel] = 0.2f; return one (s); }
inline Pads clapBounce()  // kimpoava: välit lyhenevät, purskeet lyhenevät ja kirkastuvat
{
    auto s = defaultLayer();
    s[iClappers] = 1; s[iBursts] = 8; s[iSpacing] = 34; s[iSpaceSkew] = -0.24f; s[iBurstLen] = 16; s[iLenSkew] = -0.16f; s[iTilt] = -0.55f; s[iBurstShift] = 1.2f;
    s[iTailLevel] = 0.0f; s[iRoomMix] = 0.12f; s[iLifeTime] = 0.0f; s[iLifeBurst] = 0.0f;
    return one (s);
}
inline Pads clapCrowdVel() // velocity = väkijoukon koko
{
    auto s = defaultLayer();
    s[iClappers] = 8; s[iVelCrowd] = 1.0f; s[iTimeSpread] = 14; s[iToneSpread] = 5; s[iStereoSpread] = 0.8f; s[iLevelSpread] = 4; s[iRoomMix] = 0.2f; s[iRoomSize] = 0.6f;
    return one (s);
}
// --- Oheisrummut (kdrum::Perc)
inline LayerSnap perc (int model, std::initializer_list<std::pair<int, float>> v = {})
{
    auto s = defaultLayer (gPerc);
    percModelDefaults (s, model);
    for (auto& x : v) s[(size_t) x.first] = x.second;
    return s;
}
using PM = kdrum::Perc;
inline Pads pcKlop() { return one (perc (PM::mKlop)); }
inline Pads pcKlopLow() { return one (perc (PM::mKlop, { { iPcTune, 480 }, { iPcDecay, 140 }, { iPcHard, 0.45f } })); }
inline Pads pcKlopRoll() { return one (perc (PM::mKlop, { { iPcRoll, 2 }, { iPcRollMs, 55 }, { iPcLife, 0.4f } })); }
inline Pads pcKlip() { return one (perc (PM::mKlip)); }
inline Pads pcKlup() { return one (perc (PM::mKlup)); }
inline Pads pcDrops() { return one (perc (PM::mKlup, { { iPcTune, 520 }, { iPcPitch, -19 }, { iPcPitchT, 90 }, { iPcRoll, 1 }, { iPcRollMs, 70 }, { iPcLife, 0.8f }, { iPcWidth, 0.6f } })); }
inline Pads pcKlonk() { return one (perc (PM::mKlonk)); }
inline Pads pcTomLow() { return one (perc (PM::mTom, { { iPcTune, 85 }, { iPcDecay, 520 } })); }
inline Pads pcTomHigh() { return one (perc (PM::mTom, { { iPcTune, 160 }, { iPcDecay, 330 } })); }
inline Pads pcConga() { return one (perc (PM::mConga)); }
inline Pads pcCongaSlap() { return one (perc (PM::mConga, { { iPcTune, 360 }, { iPcDecay, 120 }, { iPcHard, 1.0f }, { iPcStrike, 0.9f }, { iPcNoise, 0.4f }, { iPcNoiseHz, 4000 } })); }
inline Pads pcBongo() { return one (perc (PM::mBongo)); }
inline Pads pcTabla() { return one (perc (PM::mTabla)); }
inline Pads pcCowbell() { return one (perc (PM::mCowbell)); }
inline Pads pcBell() { return one (perc (PM::mBell)); }
inline Pads pcMarimba() { return one (perc (PM::mMarimba)); }
inline Pads pcLogDrum() { return one (perc (PM::mMarimba, { { iPcTune, 98 }, { iPcDecay, 900 }, { iPcHard, 0.3f }, { iPcPitch, 2 }, { iPcPitchT, 40 }, { iPcDrive, 0.25f } })); }
inline Pads pcTriangle() { return one (perc (PM::mTriangle)); }
inline Pads pcShaker() { return one (perc (PM::mShaker, { { iPcLife, 0.5f } })); }
inline Pads pcPsyTick() { return one (perc (PM::mKlip, { { iPcTune, 3800 }, { iPcDecay, 18 }, { iPcSpread, 0.3f }, { iPcNoise, 0.3f }, { iPcNoiseHz, 9000 }, { iPcLife, 0.1f } })); }
// v0.39: KELLO + METAL (kello -> symbaali)
inline Pads kelloBell() { return one (perc (PM::mKello, { { iPcTune, 620 }, { iPcDecay, 2200 }, { iPcMaterial, 2.0f } })); }
inline Pads kelloRideBell() { return one (perc (PM::mKello, { { iPcTune, 760 }, { iPcDecay, 1800 }, { iPcMaterial, 2.4f }, { iPcMetal, 0.4f }, { iPcHard, 0.85f }, { iPcStrike, 0.2f }, { iPcHp, 300 } })); }
inline Pads kelloCymbal() { return one (perc (PM::mKello, { { iPcTune, 420 }, { iPcDecay, 3200 }, { iPcMaterial, 2.6f }, { iPcMetal, 0.85f }, { iPcHard, 0.9f }, { iPcStrike, 0.7f }, { iPcSpread, 0.15f }, { iPcHp, 400 }, { iPcWidth, 0.6f } })); }
inline Pads kelloGong() { return one (perc (PM::mKello, { { iPcTune, 140 }, { iPcDecay, 4500 }, { iPcMaterial, 2.2f }, { iPcMetal, 0.6f }, { iPcHard, 0.4f }, { iPcPitch, -1.5f }, { iPcPitchT, 900 }, { iPcWidth, 0.5f } })); }
inline Pads kelloMetalHat() { return one (perc (PM::mKello, { { iPcTune, 1350 }, { iPcDecay, 140 }, { iPcMaterial, 3.0f }, { iPcMetal, 1.0f }, { iPcHard, 1.0f }, { iPcHp, 2500 } })); }
inline Pads pcAlienKlonk() { return one (perc (PM::mKlonk, { { iPcTune, 340 }, { iPcSpread, -0.45f }, { iPcPitch, 12 }, { iPcPitchT, 120 }, { iPcDecay, 260 }, { iPcDrive, 0.3f } })); }
// --- 80-luvun ROM-koneet: sovitettu SampleRadarin "Obscure Drum Machines" -paketin mittauksiin
// (sävel, pituus -20/-40/-60 dB, painopiste, purskeiden välit; luvut docs/SAMPLEPAKETIT.md). Ei tarkkoja kopioita,
// vaan samat mittasuhteet: ROM-cowbellit ovat perussävelvoittoisia, congat lähes puhtaita, tomeissa iso liuku.
inline Pads rom707Cowbell() { return one (perc (PM::mCowbell, { { iPcTune, 542 }, { iPcTone, -0.88f }, { iPcDecay, 210 }, { iPcLp, 6000 } })); }
inline Pads rom505CowLo() { return one (perc (PM::mCowbell, { { iPcTune, 465 }, { iPcSpread, -0.05f }, { iPcTone, -1.0f }, { iPcDecay, 230 }, { iPcLp, 4000 } })); }
inline Pads rom505CowHi() { return one (perc (PM::mCowbell, { { iPcTune, 465 }, { iPcSpread, -0.05f }, { iPcTone, -0.38f }, { iPcDecay, 200 } })); }
inline Pads rom505CongaLo() { return one (perc (PM::mConga, { { iPcTune, 318 }, { iPcDecay, 200 }, { iPcNoise, 0.15f }, { iPcNoiseHz, 1500 }, { iPcNoiseT, 20 } })); }
inline Pads rom505CongaHi() { return one (perc (PM::mConga, { { iPcTune, 724 }, { iPcDecay, 135 }, { iPcHard, 0.9f }, { iPcNoise, 0.35f }, { iPcNoiseHz, 3500 }, { iPcNoiseT, 12 } })); }
inline Pads rom505Timbale() { return one (perc (PM::mKlonk, { { iPcTune, 360 }, { iPcDecay, 450 }, { iPcTone, 0.8f }, { iPcDamp, 0.0f }, { iPcSpread, -0.03f } })); }
inline Pads rom505Rim() { return one (perc (PM::mKlip, { { iPcTune, 950 }, { iPcDecay, 95 }, { iPcTone, 0.9f }, { iPcHard, 1.0f }, { iPcNoise, 0.4f }, { iPcNoiseHz, 5000 }, { iPcNoiseT, 10 } })); }
inline Pads rom707Rim() { return one (perc (PM::mKlip, { { iPcTune, 940 }, { iPcDecay, 60 }, { iPcTone, 0.5f }, { iPcHard, 1.0f }, { iPcNoise, 0.3f }, { iPcNoiseHz, 4000 }, { iPcNoiseT, 8 } })); }
// --- TR-808-perkussiot, kalibroitu oikeaan 808:aan 4.12.2026 (docs/SAMPLEPAKETIT.md): tomit ja kongat ovat lähes puhdasta siniä
inline Pads tom808 (float hz, float dec, float pitch) { return one (perc (PM::mTom, { { iPcTune, hz }, { iPcDecay, dec }, { iPcPitch, pitch }, { iPcPitchT, 6 }, { iPcNoise, 0.03f }, { iPcTone, -1 }, { iPcStrike, 0 }, { iPcHard, 0.5f } })); }
inline Pads tom808Lo() { return tom808 (88, 560, 6); }
inline Pads tom808Mid() { return tom808 (135, 390, 5); }
inline Pads tom808Hi() { return tom808 (188, 305, 4); }
inline Pads conga808Lo() { return tom808 (200, 540, 2); }
inline Pads conga808Mid() { return tom808 (281, 270, 1.5f); }
inline Pads conga808Hi() { return tom808 (412, 240, 1); }
inline Pads cowbell808() { return one (perc (PM::mCowbell, { { iPcTune, 540 }, { iPcTone, -0.6f }, { iPcDamp, 1.0f }, { iPcDecay, 700 } })); }
inline Pads clave808() { return one (perc (PM::mKlip, { { iPcTune, 2400 }, { iPcDecay, 60 }, { iPcTone, -1 }, { iPcStrike, 0 }, { iPcNoise, 0 }, { iPcHard, 1 } })); }
inline Pads rim808()   // kaksi kerrosta: 468 + 930 Hz ja erikseen ylin osasävel 1715 Hz (mitattu -7,5 dB; yhdellä KLIP-kerroksella jäi -20 dB:iin)
{
    auto a = perc (PM::mKlip, { { iPcTune, 468 }, { iPcDecay, 24 }, { iPcSpread, -0.44f }, { iPcTone, 1 }, { iPcStrike, 1 }, { iPcNoise, 0.3f }, { iPcNoiseHz, 2500 }, { iPcNoiseT, 5 }, { iPcHard, 1 }, { iPcDamp, 0 } });
    auto b = perc (PM::mKlip, { { iPcTune, 1715 }, { iPcDecay, 20 }, { iPcTone, -1 }, { iPcStrike, 0 }, { iPcNoise, 0 }, { iPcHard, 1 } }); b[iLevel] = -12;
    return { a, b, emptyLayer(), emptyLayer() };
}
// --- v0.30: minimal-perkussiot (Minimal Percussion -paketin mittauksista: -20 dB 9-23 ms, -40 dB 55-140 ms, painopiste 0,5-8 kHz,
//     kolmannes sävelellisiä 400-1000 Hz), klikkikerros, akustiset hatit (kova isku pidempi) ja DR-110-hatit
inline Pads minClick() { return one (perc (PM::mKlip, { { iPcTune, 3200 }, { iPcDecay, 55 }, { iPcTone, 0.3f }, { iPcNoise, 0.25f }, { iPcNoiseHz, 6000 }, { iPcNoiseT, 3 }, { iPcHard, 1 }, { iPcLife, 0.1f } })); }
inline Pads minTick() { return one (perc (PM::mKlop, { { iPcTune, 1400 }, { iPcDecay, 85 }, { iPcHard, 0.9f }, { iPcDamp, 0.6f }, { iPcLife, 0.1f } })); }
inline Pads minBlip() { return one (perc (PM::mKlup, { { iPcTune, 620 }, { iPcDecay, 140 }, { iPcPitch, -5 }, { iPcPitchT, 40 }, { iPcHard, 0.5f } })); }
inline Pads minPop() { return one (perc (PM::mTom, { { iPcTune, 420 }, { iPcDecay, 110 }, { iPcPitch, 9 }, { iPcPitchT, 10 }, { iPcTone, -1 }, { iPcStrike, 0 }, { iPcNoise, 0.05f }, { iPcHard, 0.7f } })); }
inline Pads minScratch() { return one (perc (PM::mShaker, { { iPcTune, 4200 }, { iPcDecay, 70 }, { iPcLife, 0.3f } })); }
inline Pads clickLayer() { return one (hatv (0, { { iHatDecay, 25 }, { iHatHp, 3500 }, { iHatAttack, 0 }, { iHatClick, 0.6f } })); }
// ACOUSTIC-tila (v0.33): avoimen hatin ROM (pitkä), DECAY = suljetun pituus, OPENNESS avaa; kova isku kirkkaampi ja pidempi
inline LayerSnap acHat (float open) { return hatv (1, { { iHatDecay, 250 }, { iHatOpen, open }, { iHatVelDecay, 0.6f }, { iHatVelTone, 0.7f }, { iHatVelLevel, 0.8f }, { iHatBits, 16 },
                                                         { iHatRomRate, 48000 }, { iHatTone, 0.4f }, { iHatRomLen, 2.0f }, { iHatCore, 8 }, { iHatHit, 0.3f } }); }
inline Pads acHatClosed() { return one (acHat (0.0f)); }
inline Pads acHatHalf() { return one (acHat (0.45f)); }
inline Pads acHatOpen() { return one (acHat (1.0f)); }
inline Pads dr110Closed() { auto p = hat808c(); p[0][iHatWave] = 5; p[0][iHatDecay] = 170; return p; }
inline Pads dr110Open() { auto p = hat808o(); p[0][iHatWave] = 5; p[0][iHatDecay] = 1900; return p; }
inline Pads maracas808() { return one (perc (PM::mShaker, { { iPcTune, 10500 }, { iPcDecay, 28 } })); }
inline Pads romClave() { return one (perc (PM::mKlip, { { iPcTune, 2150 }, { iPcDecay, 60 } })); }
inline Pads romBlock() { return one (perc (PM::mKlop, { { iPcTune, 1050 }, { iPcDecay, 125 } })); }
inline Pads romTom (float hz, float dec, float glide, float glideMs)
{
    return one (perc (PM::mTom, { { iPcTune, hz }, { iPcDecay, dec }, { iPcPitch, glide }, { iPcPitchT, glideMs }, { iPcNoise, 0.25f }, { iPcNoiseHz, 2200 }, { iPcNoiseT, 15 } }));
}
inline Pads rom707TomHi() { return romTom (150, 750, 7, 200); }
inline Pads rom707TomMid() { return romTom (118, 780, 6, 200); }
inline Pads rom707TomLo() { return romTom (94, 760, 6, 200); }
inline Pads rom505TomHi() { return romTom (160, 400, 9, 150); }
inline Pads rom505TomLo() { return romTom (76, 450, 9, 150); }
inline Pads rom505Clap()
{
    auto s = tr707()[0];
    s[iBodyHz] = 1300; s[iHpHz] = 600; s[iTailHz] = 1500; s[iTailLen] = 220; s[iTailLevel] = 0.5f; s[iRate] = 30000; s[iBits] = 8;
    return one (s);
}
inline Pads romDr110Clap()   // analoginen: ei bittimurskaa, välit hidastuvat, pitkä hiljainen häntä
{
    auto s = tr707()[0];
    s[iSpacing] = 10.5f; s[iSpaceSkew] = 0.1f; s[iBodyHz] = 1250; s[iHpHz] = 450; s[iTailHz] = 1250; s[iTailLen] = 480; s[iTailLevel] = 0.22f;
    s[iRate] = 48000; s[iBits] = 16;
    return one (s);
}
// --- Bassorummut (kdrum::Kick)
inline LayerSnap kick (int model, std::initializer_list<std::pair<int, float>> v = {})
{
    auto s = defaultLayer (gKick);
    kickModelDefaults (s, model);
    for (auto& x : v) s[(size_t) x.first] = x.second;
    return s;
}
using KM = kdrum::Kick;
inline float k909t (float knob) { return (float) KM::tr909PitchTime (knob); }
inline float k909d (float knob) { return (float) KM::tr909Decay (knob); }
inline Pads kick909() { return one (kick (KM::m909)); }
inline Pads kick909Long() { return one (kick (KM::m909, { { iKPitchT, k909t (10) }, { iKDecay, k909d (10) }, { iKClick, 0.35f } })); }
inline Pads kick909Short() { return one (kick (KM::m909, { { iKPitchT, k909t (0) }, { iKDecay, k909d (3) } })); }
inline Pads kick808() { return one (kick (KM::m808)); }
inline Pads kick808Short() { return one (kick (KM::m808, { { iKDecay, 320 }, { iKTune, 58 }, { iKClick, 0.2f } })); }
inline Pads kickSine() { return one (kick (KM::mSine)); }
// psy: tiukka, decay kuudestoistaosina tempon mukaan (loppuu ennen bassoa), knock ja napakka isku
inline Pads kickPsy()
{
    return one (kick (KM::mSine, { { iKTune, 46.25f }, { iKPitch, 36 }, { iKPitchT, 6 }, { iKDecayUnit, 1 }, { iKDecaySteps, 1.6f },
                                   { iKCurve, 0.45f }, { iKKnock, 0.35f }, { iKKnockHz, 170 }, { iKKnockDecay, 35 },
                                   { iKClickType, KM::cImpulse }, { iKClick, 0.35f }, { iKClickHz, 2500 }, { iKPhase, 30 },
                                   { iKDriveType, KM::dTube }, { iKOutDrive, 0.2f } }));
}
inline Pads kickGoa()
{
    return one (kick (KM::mSine, { { iKTune, 49 }, { iKPitch, 30 }, { iKPitchT, 9 }, { iKDecayUnit, 1 }, { iKDecaySteps, 2.5f },
                                   { iKKnock, 0.25f }, { iKKnockHz, 140 }, { iKKnockDecay, 50 }, { iKSub, 0.2f }, { iKSubDecay, 300 },
                                   { iKClickType, KM::cNoise }, { iKClick, 0.25f }, { iKClickHz, 4000 }, { iKDriveType, KM::dTape }, { iKOutDrive, 0.15f } }));
}
inline Pads kickFullOn()
{
    return one (kick (KM::mFm, { { iKTune, 48 }, { iKPitch, 32 }, { iKPitchT, 7 }, { iKFmRatio, 2 }, { iKFmIndex, 2.5f }, { iKFmDecay, 8 },
                                 { iKDecayUnit, 1 }, { iKDecaySteps, 1.8f }, { iKCurve, 0.4f }, { iKKnock, 0.3f }, { iKKnockHz, 200 },
                                 { iKClickType, KM::cImpulse }, { iKClick, 0.3f }, { iKDriveType, KM::dSoft }, { iKOutDrive, 0.25f } }));
}
inline Pads kickRumble()
{
    return one (kick (KM::m909, { { iKPitchT, k909t (5) }, { iKDecay, 300 }, { iKRumble, 0.45f }, { iKRumbleSize, 0.75f }, { iKRumbleLp, 220 },
                                  { iKRumbleDuck, 0.85f }, { iKDriveType, KM::dTube }, { iKOutDrive, 0.3f } }));
}
inline Pads kickHardTechno()
{
    return one (kick (KM::m909, { { iKPitch, 33 }, { iKPitchT, 14 }, { iKDecay, 450 }, { iKDriveType, KM::dHard }, { iKOutDrive, 0.55f },
                                  { iKLp, 7000 }, { iKRumble, 0.3f }, { iKRumbleSize, 0.6f }, { iKRumbleLp, 300 } }));
}
inline Pads kickHardstyle() { return one (kick (KM::mHard)); }
inline Pads kickGabber()
{
    return one (kick (KM::m909, { { iKTune, 55 }, { iKPitchT, k909t (8) }, { iKDecay, 500 }, { iKDriveType, KM::dHard }, { iKBodyDrive, 0.6f },
                                  { iKOutDrive, 0.6f }, { iKLp, 8000 } }));
}
inline Pads kickFm() { return one (kick (KM::mFm)); }
inline Pads kickAcoustic() { return one (kick (KM::mMembrane)); }
inline Pads kickAcousticDead() { return one (kick (KM::mMembrane, { { iKDecay, 180 }, { iKPort, 0.6f }, { iKModes, 0.25f }, { iKTune, 55 } })); }
// 2010-luvun klikkikerros: sävelletty tikki hieman ennen runkoa
inline Pads kickEdmClick()
{
    return one (kick (KM::mSine, { { iKTune, 50 }, { iKPitch, 28 }, { iKPitchT, 10 }, { iKDecay, 380 }, { iKCurve, 0.3f },
                                   { iKClickType, KM::cTick }, { iKClick, 0.6f }, { iKClickLen, 2.5f }, { iKClickHz, 1800 }, { iKTickDrop, 2.5f },
                                   { iKClickOffset, -1.5f }, { iKKnock, 0.2f }, { iKKnockHz, 120 }, { iKDriveType, KM::dSoft }, { iKOutDrive, 0.35f } }));
}
inline Pads kickPsyTik()
{
    auto L = kickPsy();
    auto& s = L[0];
    s[iKClickType] = KM::cTick; s[iKClick] = 0.45f; s[iKClickLen] = 1.2f; s[iKClickHz] = 2500; s[iKTickDrop] = 2.0f; s[iKClickOffset] = 0;
    return L;
}
inline Pads kickNes() { return one (kick (KM::mNes)); }
// --- Moderni rumpukonelaitteisto: sovitettu SampleRadarin "Hardware Drum Machines" -paketin mittauksiin
// (kickin sävel 2 / 10 / 30 / 80 / 150 ms kohdalla, pituus -20 / -60 dB, painopiste, purskeiden välit;
// docs/SAMPLEPAKETIT.md). Ei kopioita, vaan samat mittasuhteet.
// Jomox: hidas pitkä pyyhkäisy 210 -> 184 -> 84 -> 50 -> 41 Hz (aikavakio ~30 ms), -60 dB ~320 ms
inline Pads hwJomoxKick() { return one (kick (KM::m909, { { iKTune, 42 }, { iKPitch, 28 }, { iKPitchT, 30 }, { iKDecay, 420 }, { iKClick, 0.25f } })); }
inline Pads hwJomoxKickLong() { return one (kick (KM::m909, { { iKTune, 40 }, { iKPitch, 29 }, { iKPitchT, 34 }, { iKDecay, 900 }, { iKClick, 0.2f }, { iKSub, 0.25f }, { iKSubDecay, 900 } })); }
// TR-8: nopea isku 176 -> 82 Hz (~6 ms), sitten lähes tasainen ja hidas lisäpudotus, -60 dB ~300 ms
inline Pads hwTr8Kick() { return one (kick (KM::m909, { { iKTune, 52 }, { iKPitch, 20 }, { iKPitchT, 6 }, { iKPitch2, 5 }, { iKPitch2T, 120 }, { iKDecay, 345 }, { iKClick, 0.35f } })); }
// DrumBrute: lyhyt isku 140 -> 80 Hz, korkea runko joka liukuu hitaasti 55 Hz:iin, pitkä hiljainen häntä (-20 dB jo 34 ms)
inline Pads hwBruteKick() { return one (kick (KM::mSine, { { iKTune, 49 }, { iKPitch, 18 }, { iKPitchT, 4 }, { iKPitch2, 7 }, { iKPitch2T, 110 }, { iKDecay, 660 }, { iKCurve, -0.45f },
                                                                    { iKClickType, KM::cPulse }, { iKClick, 0.3f }, { iKDriveType, KM::dSoft }, { iKOutDrive, 0.15f } })); }
// Nord Drum: mallinnuksen klikki ennen pudotusta (sävel nousee ensin), sitten 185 -> 63 Hz, -60 dB ~500 ms
inline Pads hwNordKick() { return one (kick (KM::mSine, { { iKTune, 63 }, { iKPitch, 19 }, { iKPitchT, 28 }, { iKAttack, 2.5f }, { iKDecay, 590 },
                                                                   { iKClickType, KM::cBeater }, { iKClick, 0.35f }, { iKClickHz, 900 }, { iKClickOffset, -1.5f } })); }
// virvelit: Jomox lyhyt ja keskikirkas, DrumBrute kirkas ja pitkä kohinahäntä, TR-8 909-henkinen
inline Pads hwJomoxSnare() { return one (snare ({ { iSnTune, 210 }, { iSnBodyDecay, 90 }, { iSnWireDecay, 150 }, { iSnWireHz, 4800 }, { iSnSnap, 0.55f } })); }
inline Pads hwBruteSnare() { return one (snare ({ { iSnTune, 192 }, { iSnBodyDecay, 60 }, { iSnWireDecay, 420 }, { iSnWireHz, 8000 }, { iSnSnap, 0.6f }, { iSnPos, 0.3f } })); }
inline Pads hwTr8Snare() { return one (snare ({ { iSnTune, 175 }, { iSnBodyDecay, 110 }, { iSnWireDecay, 230 }, { iSnWireHz, 3800 }, { iSnSnap, 0.4f } })); }
// clapit: DrumBrute tasavälinen 10,5 ms ja lyhyt häntä, Jomox epätasainen (5-10 ms) ja pidempi häntä
inline Pads hwBruteClap()
{
    auto s = tr808Base()[0];
    s[iBursts] = 4; s[iSpacing] = 10.5f; s[iSpaceSkew] = 0.0f; s[iBodyHz] = 1900; s[iTailHz] = 1800; s[iTailLen] = 160; s[iTailLevel] = 0.45f; s[iRoomMix] = 0.0f;
    return one (s);
}
inline Pads hwJomoxClap()
{
    auto s = tr808Base()[0];
    s[iBursts] = 5; s[iSpacing] = 7.5f; s[iSpaceSkew] = 0.18f; s[iBodyHz] = 2300; s[iTailHz] = 2200; s[iTailLen] = 260; s[iTailLevel] = 0.5f;
    return one (s);
}
// tomit: Jomox matala ja pitkä (sävel laskee 144 -> 52 Hz), TR-8 220 -> 120 Hz, Nord tasainen 140 Hz ja lyhyt
inline Pads hwJomoxTom() { return romTom (95, 600, 9, 90); }
inline Pads hwTr8Tom() { return romTom (130, 360, 9, 70); }
inline Pads hwNordTom() { return romTom (140, 310, 1, 50); }
// --- Trance: sovitettu SampleRadarin "Trance Basics" -paketin mittauksiin (docs/SAMPLEPAKETIT.md). Kick: viritetty
// ~54 Hz, sävel pysyy korkealla ~10 ms (195 -> 170 Hz) ja putoaa sitten nopeasti (106 Hz 30 ms, 54 Hz 80 ms);
// -20 dB vasta ~77 ms mutta -60 dB jo ~228 ms (punch: täysi isku ja nopea katkaisu bassolle tilaa).
inline Pads trKick() { return one (kick (KM::m909, { { iKTune, 54 }, { iKPitch, 22 }, { iKPitchT, 24 }, { iKDecay, 235 }, { iKCurve, 0.2f },
                                                       { iKClickType, KM::cImpulse }, { iKClick, 0.3f }, { iKClickHz, 3000 } })); }
inline Pads trKickLong() { return one (kick (KM::m909, { { iKTune, 52 }, { iKPitch, 23 }, { iKPitchT, 30 }, { iKDecay, 460 }, { iKCurve, 0.3f },
                                                           { iKClickType, KM::cImpulse }, { iKClick, 0.25f } })); }
inline Pads trKickShort() { return one (kick (KM::m909, { { iKTune, 58 }, { iKPitch, 21 }, { iKPitchT, 18 }, { iKDecay, 110 }, { iKCurve, 0.65f },
                                                            { iKClickType, KM::cImpulse }, { iKClick, 0.35f } })); }
// (3.12.2026 tarkennus, analyze_deep.py: matto tummempi ja kapeampi, napsahdus pienempi; trance-paketin virveli on runkovoittoinen)
inline Pads trSnare() { return one (snare ({ { iSnTune, 176 }, { iSnBodyDecay, 160 }, { iSnWireDecay, 160 }, { iSnWireHz, 1500 }, { iSnWireTone, 0.3f }, { iSnSnap, 0.6f }, { iSnHold, 25 } })); }
inline Pads trClap()   // kerrostettu: epätasaiset välit, kirkas runko, lyhyt häntä
{
    auto s = tr808Base()[0];
    // kaksi taputtajaa: purskeet limittyvät epätasaisiksi (4-9 ms välit), kuten paketin kerrostetuissa clapeissa
    s[iClappers] = 2; s[iBursts] = 5; s[iSpacing] = 7.0f; s[iSpaceSkew] = 0.15f; s[iBodyHz] = 2200; s[iTailHz] = 2100; s[iTailLen] = 130; s[iTailLevel] = 0.5f;
    s[iRoomMix] = 0.05f; s[iLpHz] = 7000;
    return one (s);
}
// --- Psykickit: sovitettu Ghosthackin "20 Free Psy Kicks" -paketin mittauksiin. Loppusävel matala (32-45 Hz, mediaani 38),
// pitkä pyyhkäisy 208 -> 129 -> 72 -> 44 Hz (2 / 10 / 30 / 80 ms, aikavakio ~28 ms), -60 dB ~310 ms, painopiste ~48 Hz.
// Huom: Pumin vanha PSY KICK on paljon tiukempi (aikavakio 6 ms).
// (3.12.2026 tarkennus: psy-paketin iskun yläpää on -3 dB rungosta ja kestää 2,4 ms; aiemmin -9..-13 dB ja 1,1 ms)
inline Pads psyKickDeep() { return one (kick (KM::mSine, { { iKTune, 37 }, { iKPitch, 30 }, { iKPitchT, 28 }, { iKDecay, 370 }, { iKCurve, 0.0f },
                                                             { iKClickType, KM::cImpulse }, { iKClick, 0.5f }, { iKClickLen, 3 }, { iKClickHz, 3000 }, { iKDriveType, KM::dTube }, { iKOutDrive, 0.15f } })); }
inline Pads psyKickLow() { return one (kick (KM::mSine, { { iKTune, 31 }, { iKPitch, 32 }, { iKPitchT, 30 }, { iKDecay, 400 }, { iKCurve, 0.2f },
                                                            { iKClickType, KM::cImpulse }, { iKClick, 0.5f }, { iKClickLen, 3 }, { iKDriveType, KM::dTube }, { iKOutDrive, 0.15f } })); }
inline Pads psyKickHigh() { return one (kick (KM::mSine, { { iKTune, 45 }, { iKPitch, 27 }, { iKPitchT, 24 }, { iKDecay, 290 }, { iKCurve, 0.3f },
                                                             { iKClickType, KM::cImpulse }, { iKClick, 0.5f }, { iKClickLen, 3 }, { iKDriveType, KM::dTube }, { iKOutDrive, 0.2f } })); }
// Videon (psytrance kick + basso) "sweet spot": häntä 45-50 Hz kappaleen sävellajissa (47 Hz ~ F#1 +32 snt).
// Vertailukohta mitatuille 31-45 Hz:n psy-kickeille. HEAD: sama isku lyhyenä, häntä jätetään bassolle.
inline Pads psyKick47() { return one (kick (KM::mSine, { { iKTune, 47 }, { iKPitch, 28 }, { iKPitchT, 25 }, { iKDecay, 300 }, { iKCurve, 0.25f },
                                                            { iKClickType, KM::cImpulse }, { iKClick, 0.5f }, { iKClickLen, 3 }, { iKDriveType, KM::dTube }, { iKOutDrive, 0.2f } })); }
inline Pads psyKickHead() { return one (kick (KM::mSine, { { iKTune, 47 }, { iKPitch, 28 }, { iKPitchT, 25 }, { iKDecay, 120 }, { iKCurve, 0.5f },
                                                              { iKClickType, KM::cImpulse }, { iKClick, 0.5f }, { iKClickLen, 3 }, { iKDriveType, KM::dTube }, { iKOutDrive, 0.2f } })); }
// --- Tekno: sovitettu SampleRadarin "Techno Drum and FX" -paketin mittauksiin. Kick lyhyt ja tiukka (-60 dB ~141 ms,
// -20 dB ~57 ms), 174 -> 109 -> 81 -> 56 Hz, loppusävel ~53 Hz; hatit hyvin lyhyitä (57 / 196 ms); clap pärisee
// tasaisesti ~4,5 ms välein ja häntä on pitkä (~300 ms); virveli kirkas (~3,2 kHz), ~178 ms.
inline Pads tkKick() { return one (kick (KM::m909, { { iKTune, 53 }, { iKPitch, 14 }, { iKPitchT, 9 }, { iKPitch2, 7 }, { iKPitch2T, 40 }, { iKDecay, 160 },
                                                       { iKClick, 0.35f }, { iKDriveType, KM::dSoft }, { iKOutDrive, 0.2f } })); }
inline Pads tkSnare() { return one (snare ({ { iSnTune, 200 }, { iSnBody, 0.5f }, { iSnBodyDecay, 180 }, { iSnWire, 1.0f }, { iSnWireDecay, 165 }, { iSnWireHz, 4000 }, { iSnWireTone, 0.15f },
                                                { iSnBodyDecay, 185 }, { iSnSnap, 0.6f }, { iSnHold, 15 } })); }
inline Pads tkClap()
{
    auto s = tr808Base()[0];
    s[iClappers] = 1; s[iBursts] = 7; s[iSpacing] = 4.5f; s[iSpaceSkew] = 0.05f; s[iBurstLen] = 8; s[iBodyHz] = 2000; s[iTailHz] = 1900;
    s[iTailLen] = 230; s[iTailLevel] = 0.45f; s[iRoomMix] = 0.1f;
    return one (s);
}
inline Pads tkClosedHat() { return one (hatv (0, { { iHatDecay, 85 }, { iHatCurve, 1.0f }, { iHatTune, 2 }, { iHatHp, 1500 } })); }   // HP: pakettien hatit alkavat 2,5-4 kHz:stä
inline Pads tkOpenHat() { return one (hatv (1, { { iHatDecay, 330 }, { iHatCurve, 1.0f }, { iHatTune, 1 }, { iHatHp, 4000 } })); }
inline Pads trOpenHat() { return one (hatv (1, { { iHatDecay, 462 }, { iHatLinear, 1 }, { iHatTune, 1 }, { iHatHp, 4000 } })); }     // välikahdeksasosien tiukka avoin
inline Pads trClosedHat() { return one (hatv (0, { { iHatDecay, 260 }, { iHatTune, 1 }, { iHatHp, 800 } })); }
inline Pads kickGb() { return one (kick (KM::mGb)); }
// --- Drum & bass / jungle: sovitettu SampleRadarin "Drum & Bass Essentials" -paketin mittauksiin (docs/SAMPLEPAKETIT.md).
// D&B-kick lyhyt (-60 dB ~140 ms), 195 -> 120 -> 70 -> 60 Hz; jungle-kick breakista: lyhyempi runko, kohinainen isku ja
// huoneen yläpää (kaista 8 kHz:iin); sub-kick 808-tyyppinen ~700 ms, ~45 Hz. Virvelit: D&B kirkas (3,8 kHz), jungle
// tummempi ja 12-bittinen (sampleroitu break), haamu lyhyt. Virveleissä velocity vaikuttaa täysin (haamuiskut).
inline Pads dnbKick() { return one (kick (KM::m909, { { iKTune, 60 }, { iKPitch, 20 }, { iKPitchT, 14 }, { iKDecay, 150 }, { iKCurve, 0.4f },
                                                        { iKClickType, KM::cImpulse }, { iKClick, 0.35f }, { iKDriveType, KM::dSoft }, { iKOutDrive, 0.25f } })); }
inline Pads jungleKick() { return one (kick (KM::m909, { { iKTune, 68 }, { iKPitch, 17 }, { iKPitchT, 10 }, { iKDecay, 170 }, { iKCurve, 0.5f },
                                                           { iKClickType, KM::cNoise }, { iKClick, 0.55f }, { iKClickLen, 12 }, { iKClickHz, 6000 },
                                                           { iKKnock, 0.3f }, { iKDriveType, KM::dTape }, { iKOutDrive, 0.3f }, { iKLp, 9000 } })); }
inline Pads jumpUpKick() { return one (kick (KM::m909, { { iKTune, 66 }, { iKPitch, 18 }, { iKPitchT, 7 }, { iKDecay, 140 }, { iKCurve, -0.15f },
                                                           { iKClickType, KM::cImpulse }, { iKClick, 0.45f }, { iKDriveType, KM::dHard }, { iKOutDrive, 0.3f } })); }
inline Pads subKick() { return one (kick (KM::m808, { { iKTune, 45 }, { iKPitch, 14 }, { iKPitchT, 25 }, { iKPitch2, 0 }, { iKFollow, 1.5f }, { iKDecay, 820 }, { iKCurve, 0.1f },
                                                        { iKClick, 0.15f } })); }
inline Pads dnbSnare() { return one (snare ({ { iSnTune, 214 }, { iSnBody, 0.5f }, { iSnBodyDecay, 135 }, { iSnWire, 1.0f }, { iSnWireDecay, 130 }, { iSnWireHz, 4000 }, { iSnWireTone, 0.15f }, { iSnSnap, 0.05f }, { iSnHold, 40 },
                                                 { iSnVelLevel, 1.0f }, { iSnVelWire, 0.6f } })); }
inline Pads jungleSnare() { return one (snare ({ { iSnTune, 218 }, { iSnBody, 0.5f }, { iSnBodyDecay, 150 }, { iSnWire, 1.0f }, { iSnWireDecay, 125 }, { iSnWireHz, 5000 }, { iSnWireTone, 0.7f }, { iSnSnap, 0.05f }, { iSnHold, 40 },
                                                    { iSnBits, 12 }, { iSnRate, 26000 }, { iSnLp, 10000 }, { iSnDrive, 0.2f },
                                                    { iSnVelLevel, 1.0f }, { iSnVelWire, 0.6f } })); }
inline Pads ghostSnare() { return one (snare ({ { iSnTune, 220 }, { iSnBodyDecay, 60 }, { iSnWireDecay, 90 }, { iSnWireHz, 5000 }, { iSnSnap, 0.3f },
                                                   { iSnVelLevel, 1.0f }, { iSnVelWire, 0.7f } })); }
inline Pads dnbHat() { return one (hatv (0, { { iHatDecay, 160 }, { iHatCurve, 0.6f }, { iHatTune, 2 }, { iHatHp, 1500 }, { iHatVelDecay, 0.4f } })); }
inline Pads jungleHat() { return one (hatv (0, { { iHatDecay, 135 }, { iHatCurve, 1.0f }, { iHatTune, 3 }, { iHatBits, 12 }, { iHatRomRate, 26000 }, { iHatVelDecay, 0.4f } })); }
// aikavenytetty virveli: mitattu ~1 s, painopiste ~1 kHz (Time Stretch Snare); runko + venytys padin ketjussa
inline Pads stretchSnare() { return one (snare ({ { iSnTune, 225 }, { iSnBodyDecay, 160 }, { iSnWireDecay, 200 }, { iSnWireHz, 2600 }, { iSnSnap, 0.4f },
                                                     { iSnBits, 12 }, { iSnRate, 22000 }, { iSnLp, 8000 }, { iSnVelLevel, 1.0f } })); }
inline void stretchSnareFx (float* p) { p[pStretch] = 6.0f; p[pGrainMs] = 38.0f; p[pStretchMix] = 1.0f; p[pStretchJit] = 0.05f; }
inline Pads jungleRide() { return one (hatv (3, { { iHatDecay, 900 }, { iHatTune, 1 } })); }
// v0.39: kickin tasainen runko (SUUNNITELMA.md, ideat mittauksista 8): HOLD 20-25 ms ennen decayta, decay vastaavasti lyhyempi,
// jotta kokonaispituus pysyy. Runko soi täydellä tasolla pidempään: paksumpi ja "kompressoidumpi" ilman kompressoria.
inline Pads psyKick47Hold() { auto p = psyKick47(); p[0][iKHold] = 25; p[0][iKDecay] = 275; return p; }
inline Pads trKickHold() { auto p = trKick(); p[0][iKHold] = 25; p[0][iKDecay] = 210; return p; }
inline Pads dnbKickHold() { auto p = dnbKick(); p[0][iKHold] = 20; p[0][iKDecay] = 130; return p; }
} // namespace st

inline const std::vector<Start>& starts()
{
    using namespace st;
    static const std::vector<Start> s {
        { "INIT", "", init },
        { "808", "CLASSIC", tr808 }, { "909", "CLASSIC", tr909 }, { "LINN", "CLASSIC", linn }, { "CROWD", "ACOUSTIC", crowd },
        { "CHIP NES", "CHIP", chip }, { "TECHNO METAL", "TECHNO", technoMetal }, { "TRAP STACK", "TRAP / HIPHOP", trapStack }, { "GOA", "GOA / PSY", goa },
        { "707", "CLASSIC", tr707 }, { "DMX", "CLASSIC", dmx }, { "SP-1200", "CLASSIC", sp1200 },
        { "SOLO HAND", "ACOUSTIC", soloHand }, { "CUPPED", "ACOUSTIC", cupped }, { "FLAT SLAP", "ACOUSTIC", flatSlap },
        { "STADIUM", "ACOUSTIC", stadium }, { "FINGER SNAP", "ACOUSTIC", fingerSnap },
        { "GATED 80S", "80S", gated80s }, { "REVERSE", "80S", reverse }, { "POWER CLAP", "80S", powerClap },
        { "GAME BOY", "CHIP", gameBoy }, { "C64", "CHIP", c64 }, { "AMIGA", "CHIP", amiga },
        { "WAREHOUSE", "TECHNO", warehouse }, { "MINIMAL CLICK", "TECHNO", minimalClick }, { "INDUSTRIAL", "TECHNO", industrial }, { "HARD TECHNO", "TECHNO", hardTechno },
        { "GARAGE", "HOUSE", garage }, { "DEEP HOUSE", "HOUSE", deepHouse }, { "DISCO", "HOUSE", disco },
        { "PSY TIGHT", "GOA / PSY", psyTight }, { "FULL-ON", "GOA / PSY", fullOn }, { "DARK PSY", "GOA / PSY", darkPsy },
        { "LOFI HIPHOP", "TRAP / HIPHOP", lofiHiphop }, { "BOOM BAP", "TRAP / HIPHOP", boomBap }, { "DRILL", "TRAP / HIPHOP", drill },
        { "PHASER", "EXPERIMENTAL", phaserClap }, { "VOWEL", "EXPERIMENTAL", vowelClap }, { "METAL BELL", "EXPERIMENTAL", metalBell },
        { "RADIO", "EXPERIMENTAL", radioClap }, { "SERGE PING", "EXPERIMENTAL", sergePing }, { "RUST", "EXPERIMENTAL", rust },
        { "909 CLOSED", "CYMBAL", hat909c, catHat, 1 }, { "909 OPEN", "CYMBAL", hat909o, catHat, 1 },
        { "909 CRASH", "CYMBAL", crash909, catCymbal, 0 }, { "909 RIDE", "CYMBAL", ride909, catCymbal, 0 },
        { "OPEN A (RAW)", "CYMBAL", openAp, catHat, 1 }, { "OPEN B", "CYMBAL", openB, catHat, 1 },
        { "OPEN C", "CYMBAL", openC, catHat, 1 }, { "OPEN D", "CYMBAL", openD, catHat, 1 },
        { "DARK CLOSED", "CYMBAL", darkClosed, catHat, 1 }, { "PEDAL", "CYMBAL", pedalHat, catHat, 1 },
        { "LONG OPEN", "CYMBAL", longOpen, catHat, 1 }, { "LOFI HAT", "CYMBAL", lofiHat, catHat, 1 },
        { "CHINA", "CYMBAL", china, catCymbal, 0 }, { "RIDE BELL", "CYMBAL", rideBell, catCymbal, 0 },
        { "909 KICK", "KICK", kick909, catKick, 0 }, { "909 LONG", "KICK", kick909Long, catKick, 0 }, { "909 SHORT", "KICK", kick909Short, catKick, 0 },
        { "808 KICK", "KICK", kick808, catKick, 0 }, { "808 SHORT", "KICK", kick808Short, catKick, 0 }, { "SINE KICK", "KICK", kickSine, catKick, 0 },
        { "PSY KICK", "KICK", kickPsy, catKick, 0 }, { "GOA KICK", "KICK", kickGoa, catKick, 0 }, { "FULL-ON KICK", "KICK", kickFullOn, catKick, 0 },
        { "RUMBLE KICK", "KICK", kickRumble, catKick, 0 }, { "HARD TECHNO KICK", "KICK", kickHardTechno, catKick, 0 },
        { "HARDSTYLE", "KICK", kickHardstyle, catKick, 0 }, { "GABBER", "KICK", kickGabber, catKick, 0 }, { "FM KICK", "KICK", kickFm, catKick, 0 },
        { "ACOUSTIC KICK", "KICK", kickAcoustic, catKick, 0 }, { "DEAD KICK", "KICK", kickAcousticDead, catKick, 0 },
        { "NES KICK", "KICK", kickNes, catKick, 0 }, { "GB KICK", "KICK", kickGb, catKick, 0 },
        { "EDM CLICK KICK", "KICK", kickEdmClick, catKick, 0 }, { "PSY TIK", "KICK", kickPsyTik, catKick, 0 },
        { "909 B (ROB ROY)", "CLASSIC", tr909b },
        { "909 OPEN SHORT", "HAT", hatOpenShort, catHat, 1 }, { "909 HALF OPEN", "HAT", hatHalfOpen, catHat, 1 }, { "909 TIGHT", "HAT", hatTight, catHat, 1 },
        { "909 OPEN LOW", "HAT", hatOpenLow, catHat, 1 }, { "909 CLOSED LOW", "HAT", hatClosedLow, catHat, 1 }, { "909 CLOSED HIGH", "HAT", hatClosedHigh, catHat, 1 },
        { "808 CLOSED", "HAT", hat808c, catHat, 1 }, { "808 OPEN", "HAT", hat808o, catHat, 1 }, { "NOISE HAT", "HAT", hatNoise, catHat, 1 },
        { "12-BIT HAT", "HAT", hat12bit, catHat, 1 }, { "PSY HAT", "HAT", hatPsy, catHat, 1 }, { "GOA OPEN", "HAT", hatGoaOpen, catHat, 1 },
        { "MINIMAL TICK", "HAT", hatMinimalTick, catHat, 1 }, { "HOUSE OPEN", "HAT", hatHouseOpen, catHat, 1 }, { "SIZZLE", "HAT", hatSizzle, catHat, 1 },
        { "SHAKER HAT", "HAT", hatShaker, catHat, 1 }, { "CRUNCH HAT", "HAT", hatCrunch, catHat, 1 }, { "BELL TICK", "HAT", hatBellTick, catHat, 1 },
        { "SQUARE METAL", "HAT", hatSquareMetal, catHat, 1 }, { "SAW FIZZ", "HAT", hatSawFizz, catHat, 1 }, { "GRIT OPEN", "HAT", hatGritOpen, catHat, 1 },
        { "SNARE", "SNARE", snInit, catSnare, 0 }, { "TIGHT SNARE", "SNARE", snTight, catSnare, 0 }, { "FAT SNARE", "SNARE", snFat, catSnare, 0 },
        { "PICCOLO", "SNARE", snPiccolo, catSnare, 0 }, { "808 SNARE", "SNARE", sn808ish, catSnare, 0 },
        { "RATTLE SNARE", "SNARE", snRattle, catSnare, 0 }, { "BUZZ SNARE", "SNARE", snBuzz, catSnare, 0 }, { "GHOST SNARE", "SNARE", snGhost, catSnare, 0 },
        { "ROM SNARE 8", "SNARE", snRom8, catSnare, 0 }, { "ROM SNARE 12", "SNARE", snRom12, catSnare, 0 }, { "CRUSHED SNARE", "SNARE", snCrushed, catSnare, 0 },
        { "CLAP SNARE", "SNARE", snClap, catSnare, 0 }, { "RIMSHOT", "SNARE", snRimshot, catSnare, 0 }, { "SIDE STICK", "SNARE", snSideStick, catSnare, 0 },
        { "EDGE SNARE", "SNARE", snEdge, catSnare, 0 }, { "NOTE SNARE", "SNARE", snNote, catSnare, 0 },
        { "METAL CLAP", "NEW CLAPS", clapMetal }, { "METAL CLAP LOW", "NEW CLAPS", clapMetalLow }, { "CHORD CLAP", "NEW CLAPS", clapChord },
        { "BELL CLAP", "NEW CLAPS", clapBell }, { "BOUNCE CLAP", "NEW CLAPS", clapBounce }, { "CROWD BY VELOCITY", "NEW CLAPS", clapCrowdVel },
        { "KLOP", "PERC", pcKlop, catPerc, 0 }, { "KLOP LOW", "PERC", pcKlopLow, catPerc, 0 }, { "KLOP ROLL", "PERC", pcKlopRoll, catPerc, 0 },
        { "KLIP", "PERC", pcKlip, catPerc, 0 }, { "KLUP", "PERC", pcKlup, catPerc, 0 }, { "WATER DROPS", "PERC", pcDrops, catPerc, 0 },
        { "KLONK", "PERC", pcKlonk, catPerc, 0 }, { "TOM LOW", "PERC", pcTomLow, catTom, 0 }, { "TOM HIGH", "PERC", pcTomHigh, catTom, 0 },
        { "CONGA", "PERC", pcConga, catPerc, 0 }, { "CONGA SLAP", "PERC", pcCongaSlap, catPerc, 0 }, { "BONGO", "PERC", pcBongo, catPerc, 0 },
        { "TABLA", "PERC", pcTabla, catPerc, 0 }, { "COWBELL", "PERC", pcCowbell, catPerc, 0 }, { "AGOGO BELL", "PERC", pcBell, catPerc, 0 },
        { "MARIMBA", "PERC", pcMarimba, catPerc, 0 }, { "LOG DRUM", "PERC", pcLogDrum, catPerc, 0 }, { "TRIANGLE", "PERC", pcTriangle, catPerc, 0 },
        { "SHAKER", "PERC", pcShaker, catPerc, 0 }, { "PSY TICK", "PERC", pcPsyTick, catPerc, 0 }, { "ALIEN KLONK", "PERC", pcAlienKlonk, catPerc, 0 },
        { "707 COWBELL", "ROM 80S", rom707Cowbell, catPerc, 0 }, { "505 COWBELL LO", "ROM 80S", rom505CowLo, catPerc, 0 }, { "505 COWBELL HI", "ROM 80S", rom505CowHi, catPerc, 0 },
        { "505 CONGA LO", "ROM 80S", rom505CongaLo, catPerc, 0 }, { "505 CONGA HI", "ROM 80S", rom505CongaHi, catPerc, 0 }, { "505 TIMBALE", "ROM 80S", rom505Timbale, catPerc, 0 },
        { "505 RIM", "ROM 80S", rom505Rim, catPerc, 0 }, { "707 RIM", "ROM 80S", rom707Rim, catPerc, 0 }, { "ROM CLAVE", "ROM 80S", romClave, catPerc, 0 },
        { "ROM BLOCK", "ROM 80S", romBlock, catPerc, 0 }, { "707 TOM HI", "ROM 80S", rom707TomHi, catTom, 0 }, { "707 TOM MID", "ROM 80S", rom707TomMid, catTom, 0 },
        { "707 TOM LO", "ROM 80S", rom707TomLo, catTom, 0 }, { "505 TOM HI", "ROM 80S", rom505TomHi, catTom, 0 }, { "505 TOM LO", "ROM 80S", rom505TomLo, catTom, 0 },
        { "505 CLAP", "ROM 80S", rom505Clap }, { "DR-110 CLAP", "ROM 80S", romDr110Clap },
        { "JOMOX KICK", "HARDWARE", hwJomoxKick, catKick, 0 }, { "JOMOX KICK LONG", "HARDWARE", hwJomoxKickLong, catKick, 0 },
        { "TR-8 KICK", "HARDWARE", hwTr8Kick, catKick, 0 }, { "DRUMBRUTE KICK", "HARDWARE", hwBruteKick, catKick, 0 }, { "NORD KICK", "HARDWARE", hwNordKick, catKick, 0 },
        { "JOMOX SNARE", "HARDWARE", hwJomoxSnare, catSnare, 0 }, { "DRUMBRUTE SNARE", "HARDWARE", hwBruteSnare, catSnare, 0 }, { "TR-8 SNARE", "HARDWARE", hwTr8Snare, catSnare, 0 },
        { "DRUMBRUTE CLAP", "HARDWARE", hwBruteClap }, { "JOMOX CLAP", "HARDWARE", hwJomoxClap },
        { "PSY KICK DEEP", "PSY (MEASURED)", psyKickDeep, catKick, 0 }, { "PSY KICK LOW", "PSY (MEASURED)", psyKickLow, catKick, 0 },
        { "PSY KICK HIGH", "PSY (MEASURED)", psyKickHigh, catKick, 0 },
        { "DNB KICK", "DNB / JUNGLE", dnbKick, catKick, 0 }, { "JUNGLE KICK", "DNB / JUNGLE", jungleKick, catKick, 0 },
        { "JUMP UP KICK", "DNB / JUNGLE", jumpUpKick, catKick, 0 }, { "SUB KICK", "DNB / JUNGLE", subKick, catKick, 0 },
        { "DNB SNARE", "DNB / JUNGLE", dnbSnare, catSnare, 0 }, { "JUNGLE SNARE", "DNB / JUNGLE", jungleSnare, catSnare, 0 },
        { "GHOST SNARE", "DNB / JUNGLE", ghostSnare, catSnare, 0 }, { "DNB HAT", "DNB / JUNGLE", dnbHat, catHat, 1 },
        { "JUNGLE HAT", "DNB / JUNGLE", jungleHat, catHat, 1 }, { "TIME STRETCH SNARE", "DNB / JUNGLE", stretchSnare, catSnare, 0, stretchSnareFx }, { "JUNGLE RIDE", "DNB / JUNGLE", jungleRide, catCymbal, 0 },
        { "PSY KICK 47", "PSY (MEASURED)", psyKick47, catKick, 0 }, { "PSY KICK HEAD", "PSY (MEASURED)", psyKickHead, catKick, 0 },
        { "TECHNO KICK", "TECHNO HITS", tkKick, catKick, 0 }, { "TECHNO SNARE", "TECHNO HITS", tkSnare, catSnare, 0 }, { "TECHNO CLAP", "TECHNO HITS", tkClap },
        { "TECHNO CLOSED HAT", "TECHNO HITS", tkClosedHat, catHat, 1 }, { "TECHNO OPEN HAT", "TECHNO HITS", tkOpenHat, catHat, 1 },
        { "TRANCE KICK", "TRANCE", trKick, catKick, 0 }, { "TRANCE KICK LONG", "TRANCE", trKickLong, catKick, 0 }, { "TRANCE KICK SHORT", "TRANCE", trKickShort, catKick, 0 },
        { "TRANCE SNARE", "TRANCE", trSnare, catSnare, 0 }, { "TRANCE CLAP", "TRANCE", trClap }, { "TRANCE OPEN HAT", "TRANCE", trOpenHat, catHat, 1 },
        { "TRANCE CLOSED HAT", "TRANCE", trClosedHat, catHat, 1 },
        { "JOMOX TOM", "HARDWARE", hwJomoxTom, catTom, 0 }, { "TR-8 TOM", "HARDWARE", hwTr8Tom, catTom, 0 }, { "NORD TOM", "HARDWARE", hwNordTom, catTom, 0 },
        // v0.26: oikeasta TR-808:sta mitatut (lista jatkuu lopusta, jotta vanhat indeksit ja tasokorjaukset pysyvät)
        { "808 CYMBAL", "TR-808", cym808, catCymbal, 0 }, { "808 COWBELL", "TR-808", cowbell808, catPerc, 0 }, { "808 CLAVES", "TR-808", clave808, catPerc, 0 },
        { "808 RIMSHOT", "TR-808", rim808, catPerc, 0 }, { "808 MARACAS", "TR-808", maracas808, catPerc, 0 },
        { "808 TOM LO", "TR-808", tom808Lo, catTom, 0 }, { "808 TOM MID", "TR-808", tom808Mid, catTom, 0 }, { "808 TOM HI", "TR-808", tom808Hi, catTom, 0 },
        { "808 CONGA LO", "TR-808", conga808Lo, catPerc, 0 }, { "808 CONGA MID", "TR-808", conga808Mid, catPerc, 0 }, { "808 CONGA HI", "TR-808", conga808Hi, catPerc, 0 },
        // v0.28: house-clapit mitatulla ajoituksella (runko 12-25 ms iskun jälkeen)
        { "HOUSE CLAP LATE", "HOUSE", houseLate }, { "MINIMAL CLAP", "HOUSE", minimalClap }, { "LOFI HOUSE CLAP", "HOUSE", lofiHouseClap },
        // v0.30
        { "MIN CLICK", "MINIMAL", minClick, catPerc, 0 }, { "MIN TICK", "MINIMAL", minTick, catPerc, 0 }, { "MIN BLIP", "MINIMAL", minBlip, catPerc, 0 },
        { "MIN POP", "MINIMAL", minPop, catPerc, 0 }, { "MIN SCRATCH", "MINIMAL", minScratch, catPerc, 0 }, { "CLICK LAYER", "MINIMAL", clickLayer, catHat, 0 },
        { "ACOUSTIC HAT CLOSED", "ACOUSTIC", acHatClosed, catHat, 1 }, { "ACOUSTIC HAT OPEN", "ACOUSTIC", acHatOpen, catHat, 1 },
        { "DR-110 CLOSED", "ROM 80S", dr110Closed, catHat, 1 }, { "DR-110 OPEN", "ROM 80S", dr110Open, catHat, 1 },
        { "ACOUSTIC HAT HALF", "ACOUSTIC", acHatHalf, catHat, 1 },   // v0.33
        // v0.39: KELLO kohti symbaalia (METAL)
        { "KELLO BELL", "KELLO METAL", kelloBell, catPerc, 0 }, { "KELLO RIDE BELL", "KELLO METAL", kelloRideBell, catCymbal, 0 },
        { "KELLO CYMBAL", "KELLO METAL", kelloCymbal, catCymbal, 0 }, { "KELLO GONG", "KELLO METAL", kelloGong, catCymbal, 0 },
        { "KELLO METAL HAT", "KELLO METAL", kelloMetalHat, catHat, 0 },
        { "PSY KICK 47 HOLD", "KICK HOLD", psyKick47Hold, catKick, 0 }, { "TRANCE KICK HOLD", "KICK HOLD", trKickHold, catKick, 0 },
        { "DNB KICK HOLD", "KICK HOLD", dnbKickHold, catKick, 0 },
    };
    return s;
}

// Lähtöpisteen kerrokset tasokorjauksella (kaikki noin samalla huipputasolla)
inline std::array<LayerSnap, kLayers> makeStart (int i)
{
    const auto& s = starts()[(size_t) i];
    auto L = s.make();
    for (auto& l : L) l[iLevel] += startTrim (i);
    return L;
}

// Uuden kitin oletus: padit 1-8 = taputuksen lähtöpisteet, 9-12 = kickit, 13-16 = 909 CLOSED, OPEN (choke 1), CRASH, RIDE
inline int kitStart (int p)
{
    if (p >= 8)
    {
        static const char* n[] = { "909 KICK", "808 KICK", "PSY KICK", "RUMBLE KICK", "909 CLOSED", "909 OPEN", "909 CRASH", "909 RIDE" };
        const auto& s = starts();
        for (int i = 0; i < (int) s.size(); ++i) if (sameName (s[(size_t) i].name, n[std::min (p - 8, 7)])) return i;
    }
    return p + 1 < (int) starts().size() ? p + 1 : 0;
}
inline void initKit (Kit& kit)
{
    const auto& s = starts();
    for (int p = 0; p < kPads; ++p)
    {
        auto& pd = kit.pad[(size_t) p];
        for (auto& x : pd.p) x.store (0.0f);
        { float fx[kPadFloats] {}; padFxDefaults (fx); for (int i = pFxFirst; i <= pFxLast; ++i) pd.p[(size_t) i].store (fx[i]); }   // MIXER-MODUULI
        const int si = kitStart (p);
        pd.p[pCategory].store ((float) s[(size_t) si].category);
        if (s[(size_t) si].choke > 0) pd.p[pChoke].store ((float) s[(size_t) si].choke);
        const auto L = makeStart (si);
        for (int l = 0; l < kLayers; ++l) writeLayer (pd.layer[(size_t) l], L[(size_t) l]);
        for (auto& stp : kit.seq[(size_t) p]) stp.store (0);
        for (auto& x : kit.seqx[(size_t) p]) x.reset();   // v0.38
        kit.trackLen[(size_t) p].store (0);
    }
    // sekvensseriin peruskuvio: kick neljäsosin (pad 9), taputus 2 ja 4, suljettu hatti välikahdeksasosin
    kit.seq[0][4].store (1); kit.seq[0][12].store (1);
    for (int st = 0; st < 16; st += 4) kit.seq[8][(size_t) st].store (2);
    for (int st = 2; st < 16; st += 4) kit.seq[12][(size_t) st].store (1);
    kit.bpm.store (120.0f); kit.swing.store (0.0f);
    kit.seqLen.store (16); kit.groove.store (0.0f); kit.vary.store (0.0f);
    { float m[kMixFloats]; mixDefaults (m); for (int i = 0; i < kMixFloats; ++i) kit.mix[(size_t) i].store (m[i]); }   // MIXER-MODUULI
}
// tasokorjaukset (dB), mitattu: huippu noin -4 dBFS täydellä velocityllä
inline float startTrim (int i)
{
    static const float t[] = { -1.0f, 0.6f, 3.8f, -0.0f, 2.7f, -3.2f, -1.7f, 3.2f, 1.1f, -3.6f, -1.6f, -1.5f, 0.4f, 1.0f, 7.0f, -0.3f, 0.0f, -3.1f, 0.3f, -6.6f, -1.2f, -3.0f, -5.8f, 12.3f, 4.3f, 0.2f, -0.1f, 1.1f, 2.0f, 5.3f, -0.8f, 1.2f, -3.8f, 3.4f, -2.1f, 1.1f, -2.6f, -1.3f, -4.6f, -7.7f, 1.7f, 0.4f, 3.1f, 3.2f, 1.2f, 1.7f, 3.8f, 3.4f, 4.0f, 2.4f, 3.8f, 7.1f, 4.4f, 2.6f, 0.9f, 1.5f, -2.0f, -2.1f, -1.7f, -7.0f, -5.9f, -2.1f, -9.2f, -4.1f, -7.5f, -6.9f, -7.4f, -12.9f, -9.3f, -2.1f, 1.0f, 1.1f, -1.3f, -0.9f, -7.9f, -9.2f, 1.9f, 4.5f, 5.9f, 4.2f, 4.0f, 2.3f, 4.5f, 6.6f, 3.3f, 8.4f, 4.9f, 6.1f, 5.8f, 7.4f, 5.2f, 5.1f, 12.7f, 4.3f, 3.6f, 7.3f, 5.3f, 2.1f, 0.2f, 0.9f, 0.2f, -2.2f, 0.0f, -1.7f, -0.4f, -0.5f, 0.2f, 0.5f, -1.0f, 4.0f, -1.8f, -2.0f, -4.4f, -0.9f, 1.6f, 2.0f, 6.8f, 6.9f, -1.3f, 2.0f, 0.2f, 0.0f, 0.2f, -1.5f, -2.6f, -2.0f, 1.2f, -0.3f, 0.2f, -1.1f, -0.1f, -1.3f, -1.3f, -0.0f, -1.0f, -2.0f, -4.7f, 1.1f, 1.1f, -2.0f, -2.4f, -2.8f, -3.2f, 0.7f, -1.2f, -1.4f, 1.6f, 0.7f, -0.7f, -1.8f, 0.3f, 0.4f, -0.0f, -0.2f, 0.7f, -0.2f, -2.5f, -1.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.6f, 1.7f, -3.6f, -2.2f, -0.9f, -2.9f, -2.9f, -2.7f, -2.8f, -2.4f, -2.1f, 5.5f, 5.0f, 1.0f, -0.7f, -0.9f, -2.6f, -2.5f, 3.5f, 9.0f, 6.5f, 6.1f, 6.3f, 3.1f, 5.8f,
                              2.0f, 4.2f, 2.2f, 2.7f, 5.8f, -3.3f, 0.8f, -0.7f };   // v0.39: KELLO METAL, KICK HOLD
    return i >= 0 && i < (int) (sizeof (t) / sizeof (t[0])) ? t[i] : 0.0f;
}
} // namespace pum

#pragma once
// Pumin datarakenne ja parametritaulukko (ei JUCEa).
//
// Äänen data ei ole DAW-parametreja: jokaisella kerroksella on tasainen float-taulukko
// (parametrit + verhojen pisteet + purskepylväät). Editori kirjoittaa atomisesti, äänisäie lukee
// vain iskun alussa (tilannekuva). Indeksejä EI koskaan muuteta, koska tallennettu tila viittaa niihin;
// uudet lisätään vapaisiin indekseihin.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>
#include "Steps.h"
#include "Drums.h"
#include "Kicks.h"
#include "Snares.h"
#include "Percs.h"

namespace pum
{
constexpr int kPads = 16, kLayers = 4, kLayerFloats = 512, kPadFloats = 48, kSteps = 32;   // sekvensseri: enintään 32 askelta (2 tahtia), pituus Kit::seqLen
constexpr int kMaxClappers = 8, kMaxBursts = 8, kEnvPoints = kdrum::kBpMax, kNumEnvs = 3;
constexpr int kFirstNote = 36; // C1 = pad 1

enum Generator { gOff = 0, gClap = 1, gHat = 2, gKick = 3, gSnare = 4, gSample = 5, gPerc = 6, gCount };

// --- Kerroksen indeksit. 0..7 yhteiset kaikille generaattoreille.
enum Idx
{
    iGen = 0, iLevel, iPan, iDelay, iMute,
    // taputus 8..
    iNoiseA = 8, iNoiseB, iNoiseMix, iVelvet, iCrackle, iMetalHz, iLfsrHz, iBits, iRate,
    iClappers = 20, iTimeSpread, iToneSpread, iLevelSpread, iStereoSpread, iPalmHz, iPalmQ, iPalmAmt, iSeed,
    iBursts = 32, iSpacing, iSpaceSkew, iTilt, iBurstLen, iLenSkew, iBurstShift, iThreshMode, iThreshold,
    iHpHz = 44, iHpRes, iBodyType, iBodyHz, iBodyQ, iBodyDrive, iBodyMorph, iBodyAmt, iNotchHz, iNotchDepth,
    iLpHz, iLpRes, iTone, iFenvAmt, iFenvTime, iAnalog,
    iTailLevel = 64, iTailLen, iTailHz, iTailQ, iTailStart, iSwellLevel, iSwellLen,
    iRoomMix, iRoomSize, iRoomDamp, iRoomGate,
    iTransient = 80, iDriveType, iDriveAmt, iDriveTone, iExciter, iHaas, iWidth, iCombMs, iCombFb, iCombMix,
    // taputuksen jatko (2.12.2026): 0 = pois, joten vanhat tilat soivat ennallaan
    iVelCrowd = 90, iChordMix, iChordNote, iChordType, iChordRing,
    iLifeTime = 96, iLifeTone, iLifeLevel, iLifeBurst, iVelLevel, iVelTone,
    // symbaali (kdrum::RomCymbal) 102..127
    iHatType = 102, iHatTone, iHatTilt, iHatSeed, iHatDecay, iHatLinear, iHatHp, iHatLp,
    iHatMetal = 110, iHatModes, iHatBell, iHatDarken, iHatCore, iHatRomLen, iHatRomRate, iHatBits,
    iHatShimmer = 118, iHatFm, iHatSwing, iHatBloom,
    iHatHit = 122, iHatClick, iHatAttack,
    iHatVelLevel = 125, iHatVelDecay, iHatJitter, iHatTune,
    iHatFirst = iHatType, iHatLast = iHatTune,
    // bassorumpu (kdrum::Kick) 129..159 ja 326..
    iKModel = 129, iKTune, iKSnap, iKPhase,
    iKPitch = 133, iKPitchT, iKPitch2, iKPitch2T, iKFollow, iKVelPitch,
    iKShape = 139, iKFmRatio, iKFmIndex, iKFmDecay, iKModes, iKPort, iKWave,
    iKAttack = 146, iKHold, iKDecay, iKDecayUnit, iKDecaySteps, iKCurve, iKVelLevel,
    iKClickType = 153, iKClick, iKClickLen, iKClickHz, iKVelClick,
    iKKnock = 158, iKKnockHz,
    // verhot: 3 kpl, kukin [määrä, 16 × (aika, taso, käyrä)]
    iEnvBase = 160, kEnvStride = 1 + 3 * kEnvPoints,
    // purskepylväät: 8 aikasiirtoa (ms) + 8 tasokerrointa
    iBarT = 310, iBarL = 318,
    // bassorummun jatko purskepylväiden jälkeen
    iKKnockDecay = 326, iKSub, iKSubDecay, iKDriveType, iKBodyDrive, iKOutDrive, iKLp, iKHp,
    iKRumble = 334, iKRumbleSize, iKRumbleLp, iKRumbleDuck,
    iKClickOffset = 338, iKTickDrop,
    iKLast = iKTickDrop,
    // symbaalin jatko (2.12.2026): 0 = tyypin oletus kaikissa, jotta vanhat tilat soivat ennallaan
    iHatWave = 340, iHatPartials, iHatSplash, iHatGrit,
    iHat2Last = iHatGrit,
    // virveli (kdrum::Snare) 344..370
    iSnTune = 344, iSnSemi, iSnPitch, iSnPitchT, iSnPos, iSnRim,
    iSnBody, iSnBodyDecay, iSnOvertones,
    iSnWire, iSnWireDecay, iSnWireHz, iSnWireTone, iSnRattle, iSnThresh, iSnBuzz,
    iSnBursts, iSnBurstMs, iSnBits, iSnRate,
    iSnSnap, iSnDrive, iSnHp, iSnLp, iSnWidth, iSnVelLevel, iSnVelWire,
    iSnFirst = iSnTune, iSnLast = iSnVelWire,
    // generaattorien jatko (3.12.2026, samplepakettien mittauksista): 0 = pois, joten vanhat tilat soivat ennallaan.
    // Samplerin jatko päättyy 478:aan.
    iSnWireDamp = 480, iSnHold, iHatCurve, iHatWidth, iSmear,
    iClapTilt = 485,                 // 4.12.2026: taputuksen sävynkallistus (0 = pois)
    iSnGhost = 486,                  // v0.24: virvelin haamuvaste (hiljainen isku lyhyempi ja pehmeämpi; 0 = pois)
    iPcMaterial = 487,               // v0.24: PERC KELLO -mallin materiaali 0..3 (kieli, puu, kello, lasi)
    iSnTone2 = 488,                  // v0.26: TR-808-virvelin toinen sointi (0 = pois)
    iHatVelTone = 490, iHatOpen = 491,   // v0.33 hatin ACOUSTIC-tila: velocity -> kirkkaus, OPENNESS (kiinni -> auki)
    iSnDampLo = 489,                 // v0.31 (väliaikainen vertailu): WIRE DAMPin alaraja 0 = 700 Hz, 1 = 1500 Hz
    iPcMetal = 492,                  // v0.39: PERC KELLO -mallin metallikäsittely 0..1 (kello -> symbaali; 0 = pois)
};
enum EnvId { eBurst = 0, eTail = 1, eFilter = 2 };
constexpr int envIdx (int e) { return iEnvBase + e * kEnvStride; }
static_assert (envIdx (kNumEnvs) <= iBarT, "verhot eivät mahdu");
static_assert (iBarL + kMaxBursts <= iKKnockDecay, "pylväät eivät mahdu");
static_assert (iKLast < kLayerFloats, "bassorumpu ei mahdu");
static_assert (iKLast < iHatWave && iHat2Last < iSnFirst && iSnLast < kLayerFloats, "symbaalin jatko tai virveli ei mahdu");

// --- Padin indeksit
enum PadIdx { pCategory = 0, pLevel, pPan, pChoke };
enum Category { catClap = 0, catKick, catSnare, catHat, catTom, catPerc, catFx, catCymbal, catCount };
inline const char* categoryName (int c)
{
    static const char* n[] = { "CLAP", "KICK", "SNARE", "HAT", "TOM", "PERC", "FX", "CYMBAL" };
    return n[std::clamp (c, 0, catCount - 1)];
}
inline const char* categoryFile (int c)
{
    static const char* n[] = { "clap", "kick", "snare", "hat", "tom", "perc", "fx", "cymbal" };
    return n[std::clamp (c, 0, catCount - 1)];
}
inline const char* categoryShort (int c)
{
    static const char* n[] = { "CP", "BD", "SD", "HH", "TM", "PC", "FX", "CY" };
    return n[std::clamp (c, 0, catCount - 1)];
}

// --- Parametrikuvaus
enum Unit { uPlain, uMs, uHz, uDb, uPct, uSemi, uOct, uInt, uChoice, uRatio, uSec, uDbOct, uNote, uDeg };

struct Desc
{
    int idx;
    const char* section;
    const char* name;
    float lo, hi, def, centre;   // centre = palkin keskikohta (logaritminen tuntuma), 0 = lineaarinen
    Unit unit;
    float typLo, typHi;          // tyypillinen rumpualue (näkyy palkissa, satunnaistuksen raja)
    const char* const* choices;
    int nChoices;
    const char* help;            // tooltip (suomeksi)
};
} // namespace pum
#include "SampleParams.h"   // SAMPLER-MODUULI: SAMPLE-generaattorin indeksit ja rivit
namespace pum
{
static_assert ((int) iSnLast < (int) iSmFirst && (int) iSmLast < kLayerFloats, "sampleri ei mahdu");
// oheisrummut (kdrum::Perc) 418..439
enum PercIdx
{
    iPcModel = 418, iPcTune, iPcDecay, iPcTone, iPcSpread, iPcDamp, iPcHard, iPcStrike, iPcPitch, iPcPitchT,
    iPcNoise, iPcNoiseHz, iPcNoiseT, iPcRoll, iPcRollMs, iPcLife, iPcWidth, iPcDrive, iPcHp, iPcLp, iPcVelLevel, iPcVelTone,
    iPcFirst = iPcModel, iPcLast = iPcVelTone,
};
static_assert ((int) iSmLast < (int) iPcFirst && (int) iPcLast < kLayerFloats, "oheisrummut eivät mahdu");
static_assert ((int) iPcLast < (int) iSm2First && (int) iSm2Last < kLayerFloats, "samplerin jatko ei mahdu");   // SAMPLER-MODUULI
inline bool isPercIdx (int idx) { return (idx >= iPcFirst && idx <= iPcLast) || idx == iPcMaterial || idx == iPcMetal; }
inline const char* const* percModelNames()
{
    static const char* n[kdrum::Perc::mCount]; static bool init = false;
    if (! init) { for (int i = 0; i < kdrum::Perc::mCount; ++i) n[i] = kdrum::Perc::modelName (i); init = true; }
    return n;
}


inline const char* const* noiseNames()
{
    static const char* n[] = { "WHITE", "PINK", "BROWN", "VELVET", "CRACKLE", "METAL", "NES LONG", "NES SHORT", "909 METAL" };
    return n;
}
constexpr int kNoiseTypes = 9;
inline const char* const* chordNames() { static const char* n[] = { "NOTE", "FIFTH", "MAJOR", "MINOR", "SUS4", "OCTAVES" }; return n; }
inline const char* const* bodyNames()
{
    static const char* n[] = { "CLEAN BP", "SEM BP", "POLIVOKS BP", "MS-20 HP", "WASP BP", "STEINER BP", "SERGE BP",
                               "Z VOWEL", "Z PHASER", "Z COMB BELL", "Z PHONE AIR", "Z FAT", "Z DROPLET",
                               "Z METAL BELL", "Z DISSONANT", "Z HARM COMB", "Z RAZOR", "Z RADIO", "MS-20 LP", "MS-20 OTA LP" };
    return n;
}
constexpr int kBodyTypes = 20, kBodyFirstZ = 7, kBodyLastZ = 17;   // 18, 19 = MS-20 LP (Korg35, OTA; v0.24)
inline const char* const* driveNames()
{
    static const char* n[] = { "OFF", "RAT", "OVERDRIVE", "FUZZ", "FOLD", "CRUSH", "TS808", "BIG MUFF", "DS-1",
                               "DIST+", "FUZZ FACE", "OCTAVIA", "HM-2", "KLON" };
    return n;
}
constexpr int kDriveTypes = 14;
inline const char* const* threshNames() { static const char* n[] = { "TIME", "THRESHOLD" }; return n; }
inline const char* const* genNames() { static const char* n[] = { "OFF", "CLAP", "CYMBAL", "KICK", "SNARE", "SAMPLE", "PERC" }; return n; }
inline const char* const* kickModelNames() { static const char* n[] = { "SINE", "909", "808", "FM", "MEMBRANE", "NES", "GB", "HARD" }; return n; }
inline const char* const* kickClickNames() { static const char* n[] = { "PULSE", "NOISE", "IMPULSE", "BEATER", "TICK" }; return n; }
inline const char* const* kickDriveNames() { static const char* n[] = { "CLEAN", "SOFT", "TUBE", "TAPE", "FOLD", "HARD" }; return n; }
inline const char* const* chipWaveNames() { static const char* n[] = { "SINE", "TRIANGLE", "SAW", "PULSE 25", "DOUBLE SAW", "HOLLOW" }; return n; }
inline const char* const* decayUnitNames() { static const char* n[] = { "MS", "1/16 STEPS" }; return n; }
inline const char* const* cymbalNames() { static const char* n[] = { "909 CLOSED", "909 OPEN", "909 CRASH", "909 RIDE" }; return n; }
inline const char* const* expLin() { static const char* n[] = { "EXP", "LINEAR" }; return n; }
// kuuluuko parametri generaattorille (editorin rivit, satunnaistus, variaatiot)
inline bool isHatIdx (int idx) { return (idx >= iHatFirst && idx <= iHatLast) || (idx >= iHatWave && idx <= iHat2Last) || idx == iHatCurve || idx == iHatWidth || idx == iHatVelTone || idx == iHatOpen; }
inline bool isKickIdx (int idx) { return (idx >= iKModel && idx <= iKKnockHz) || (idx >= iKKnockDecay && idx <= iKLast); }
inline bool isSnareIdx (int idx) { return (idx >= iSnFirst && idx <= iSnLast) || idx == iSnWireDamp || idx == iSnHold || idx == iSnGhost || idx == iSnTone2 || idx == iSnDampLo; }
// generaattorit, joilla ei ole taputuksen purskeverhoja (oma näkymä editorissa)
inline bool isSynthGen (int gen) { return gen == gHat || gen == gKick || gen == gSnare || gen == gSample || gen == gPerc; }
inline bool descForGen (int idx, int gen)
{
    if (idx < iNoiseA) return true;
    if (gen == gHat) return isHatIdx (idx);
    if (gen == gKick) return isKickIdx (idx);
    if (gen == gSnare) return isSnareIdx (idx);
    if (gen == gSample) return isSampleIdx (idx);
    if (gen == gPerc) return isPercIdx (idx);
    return ! isHatIdx (idx) && ! isKickIdx (idx) && ! isSnareIdx (idx) && ! isSampleIdx (idx) && ! isPercIdx (idx);
}
inline const char* const* snDampNames() { static const char* n[] = { "700 Hz", "1500 Hz" }; return n; }
inline const char* const* hatWaveNames() { static const char* n[] = { "SINE", "TRI", "SQUARE", "SAW", "808", "DR-110" }; return n; }
inline const char* const* offOn() { static const char* n[] = { "OFF", "ON" }; return n; }

// Taulukon järjestys = näyttöjärjestys osioittain.
inline const std::vector<Desc>& descs()
{
    static const std::vector<Desc> d {
        // LAYER
        { iGen, "LAYER", "GENERATOR", 0, gCount - 1, gClap, 0, uChoice, 0, gCount - 1, genNames(), gCount, "Kerroksen äänilähde." },
        { iLevel, "LAYER", "LEVEL", -36, 6, 0, 0, uDb, -12, 0, nullptr, 0, "Kerroksen taso." },
        { iPan, "LAYER", "PAN", -1, 1, 0, 0, uPlain, -0.3f, 0.3f, nullptr, 0, "Kerroksen panorointi." },
        { iDelay, "LAYER", "DELAY", 0, 100, 0, 15, uMs, 0, 20, nullptr, 0, "Kerroksen viive: pinoa kerroksia pienin siirroin (trap-pino, flam)." },
        { iMute, "LAYER", "MUTE", 0, 1, 0, 0, uChoice, 0, 0, offOn(), 2, "Hiljentää kerroksen." },
        // NOISE
        { iNoiseA, "NOISE", "SOURCE A", 0, kNoiseTypes - 1, 0, 0, uChoice, 0, kNoiseTypes - 1, noiseNames(), kNoiseTypes,
          "Kohinalähde A. VELVET = harvat satunnaiset impulssit (terävä, rapiseva), CRACKLE = pöly, METAL = 808-hatin kuusi kanttiaaltoa, NES = chip-kohina (SHORT on jaksollinen ja sävyllinen)." },
        { iNoiseB, "NOISE", "SOURCE B", 0, kNoiseTypes - 1, 1, 0, uChoice, 0, kNoiseTypes - 1, noiseNames(), kNoiseTypes, "Kohinalähde B, sekoitetaan A:han." },
        { iNoiseMix, "NOISE", "A / B", 0, 1, 0.25f, 0, uPct, 0, 0.6f, nullptr, 0, "Lähteiden A ja B suhde." },
        { iVelvet, "NOISE", "VELVET DENS", 300, 20000, 3000, 3000, uHz, 1500, 9000, nullptr, 0, "Velvet-kohinan impulssitiheys: pieni = rapiseva, suuri = lähes valkoinen." },
        { iCrackle, "NOISE", "CRACKLE DENS", 50, 4000, 700, 700, uHz, 200, 2000, nullptr, 0, "Rätinän napsujen tiheys sekunnissa." },
        { iMetalHz, "NOISE", "METAL TUNE", 100, 1200, 205, 300, uHz, 150, 500, nullptr, 0, "Metallikohinan perustaajuus (808: 205 Hz, muut osat epäharmonisin suhtein)." },
        { iLfsrHz, "NOISE", "NES CLOCK", 1000, 100000, 28000, 14000, uHz, 6000, 60000, nullptr, 0, "NES-kohinan kello: pieni = karhea ja matala, suuri = kirkas." },
        { iBits, "NOISE", "BITS", 2, 16, 16, 0, uInt, 6, 16, nullptr, 0, "Bittimurska kohinalle (16 = pois)." },
        { iRate, "NOISE", "RATE", 2000, 48000, 48000, 16000, uHz, 8000, 48000, nullptr, 0, "Näytetaajuuden pudotus kohinalle (48 kHz = pois)." },
        // CLAPPERS
        { iClappers, "CLAPPERS", "CLAPPERS", 1, kMaxClappers, 2, 0, uInt, 1, 5, nullptr, 0, "Taputtajien määrä. Jokainen taputtaa vähän eri aikaan, eri sävyllä ja eri suunnasta." },
        { iTimeSpread, "CLAPPERS", "TIME SPREAD", 0, 30, 4, 6, uMs, 1, 10, nullptr, 0, "Taputtajien ajallinen hajonta (luonnollinen flam)." },
        { iToneSpread, "CLAPPERS", "TONE SPREAD", 0, 12, 2, 0, uSemi, 0.5f, 5, nullptr, 0, "Taputtajien kämmenresonanssien hajonta puolisävelinä." },
        { iLevelSpread, "CLAPPERS", "LEVEL SPREAD", 0, 12, 3, 0, uDb, 1, 6, nullptr, 0, "Taputtajien tasohajonta." },
        { iStereoSpread, "CLAPPERS", "STEREO SPREAD", 0, 1, 0.4f, 0, uPct, 0.1f, 0.7f, nullptr, 0, "Taputtajien sijoittelu stereokuvaan." },
        { iPalmHz, "CLAPPERS", "PALM RES", 400, 4000, 1200, 1200, uHz, 800, 2200, nullptr, 0, "Kämmenten väliin jäävän ilmataskun resonanssi. Matala = ontto, korkea = läpsyvä." },
        { iPalmQ, "CLAPPERS", "PALM Q", 0.5f, 20, 3, 3, uRatio, 1.5f, 7, nullptr, 0, "Kämmenresonanssin kapeus. Suuri = soiva, sävyllinen taputus." },
        { iPalmAmt, "CLAPPERS", "PALM AMT", 0, 1, 0.6f, 0, uPct, 0.3f, 0.9f, nullptr, 0, "Kämmenresonanssin osuus." },
        { iSeed, "CLAPPERS", "SEED", 0, 999, 1, 0, uInt, 0, 999, nullptr, 0, "Arpoo porukan: taputtajien ajoitukset, sävyt ja paikat. Sama siemen = sama porukka." },
        // BURSTS
        { iBursts, "BURSTS", "COUNT", 1, kMaxBursts, 4, 0, uInt, 3, 5, nullptr, 0, "Purskeiden määrä yhdessä taputuksessa (808/909: 3-4)." },
        { iSpacing, "BURSTS", "SPACING", 1, 60, 10, 12, uMs, 6, 18, nullptr, 0, "Purskeiden väli." },
        { iSpaceSkew, "BURSTS", "SPACE SKEW", -0.5f, 0.5f, 0, 0, uPct, -0.25f, 0.25f, nullptr, 0, "Välit kiihtyvät (-) tai hidastuvat (+) purske purskeelta." },
        { iTilt, "BURSTS", "BURST DYNAMICS", -1, 1, 0, 0, uPct, -0.6f, 0.4f, nullptr, 0, "Purskeiden tasot hiljenevät (-) tai voimistuvat (+) purskeesta toiseen. Ei sävynsäätö: sävy = FILTER TONE ja TILT." },
        { iBurstLen, "BURSTS", "LENGTH", 2, 80, 12, 15, uMs, 6, 25, nullptr, 0, "Yhden purskeen pituus (muoto piirretään BURST-verhoon)." },
        { iLenSkew, "BURSTS", "LEN SKEW", -0.5f, 0.5f, 0, 0, uPct, -0.25f, 0.3f, nullptr, 0, "Myöhemmät purskeet lyhenevät (-) tai pitenevät (+)." },
        { iBurstShift, "BURSTS", "TONE SHIFT", -4, 4, 0, 0, uSemi, -1.5f, 1.5f, nullptr, 0, "Jokainen purske hieman eri sävyinen: kämmenresonanssin siirto purskeittain." },
        { iThreshMode, "BURSTS", "TRIGGER", 0, 1, 0, 0, uChoice, 0, 1, threshNames(), 2, "TIME = purskeet välin mukaan. THRESHOLD = seuraava purske laukeaa, kun edellinen on laskenut kynnykseen (Doepfer A-143-1 -henkinen ketju)." },
        { iThreshold, "BURSTS", "THRESHOLD", 0.02f, 0.9f, 0.15f, 0, uPct, 0.05f, 0.4f, nullptr, 0, "THRESHOLD-tilan kynnys." },
        // FILTER
        { iTone, "FILTER", "TONE", -2, 2, 0, 0, uOct, -0.7f, 0.7f, nullptr, 0, "Siirtää koko ketjua (kämmen, runko, suotimet, häntä) oktaaveina." },
        { iClapTilt, "FILTER", "TILT", -12, 12, 0, 0, uDb, -6, 6, nullptr, 0, "Sävyn kallistus 1,5 kHz:n ympäri: - = tummempi, + = kirkkaampi. Arvo = korkean ja matalan pään ero (dB), taso pysyy suunnilleen samana." },
        { iHpHz, "FILTER", "HP FREQ", 20, 4000, 600, 600, uHz, 300, 1500, nullptr, 0, "Ylipäästö: poistaa alapään (taputuksessa harvoin mitään alle 300 Hz)." },
        { iHpRes, "FILTER", "HP RES", 0, 1, 0.1f, 0, uPct, 0, 0.5f, nullptr, 0, "Ylipäästön resonanssi." },
        { iBodyType, "FILTER", "BODY TYPE", 0, kBodyTypes - 1, 0, 0, uChoice, 0, kBodyTypes - 1, bodyNames(), kBodyTypes,
          "Rungon suodin: puhdas kaistanpäästö, kirjaston klassikkosuotimet tai Z-plane-kuutiot." },
        { iBodyHz, "FILTER", "BODY FREQ", 300, 6000, 1100, 1200, uHz, 700, 2500, nullptr, 0, "Rungon taajuus: taputuksen 'sävelkorkeus'." },
        { iBodyQ, "FILTER", "BODY Q", 0.5f, 12, 2, 2, uRatio, 0.8f, 5, nullptr, 0, "Rungon kapeus / resonanssi." },
        { iBodyDrive, "FILTER", "BODY DRIVE", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Rungon suotimen sisäinen säröytys." },
        { iBodyMorph, "FILTER", "BODY MORPH", 0, 1, 0.5f, 0, uPct, 0, 1, nullptr, 0, "Z-plane-kuution morph." },
        { iBodyAmt, "FILTER", "BODY AMT", 0, 1, 0.7f, 0, uPct, 0.4f, 1, nullptr, 0, "Rungon osuus (loput kulkee suodattamattomana)." },
        { iNotchHz, "FILTER", "NOTCH FREQ", 200, 8000, 3000, 2500, uHz, 1500, 6000, nullptr, 0, "Lovisuodin: poista kirkuva tai nenäinen kohta." },
        { iNotchDepth, "FILTER", "NOTCH DEPTH", 0, 1, 0, 0, uPct, 0, 0.8f, nullptr, 0, "Loven syvyys (0 = pois)." },
        { iLpHz, "FILTER", "LP FREQ", 1000, 20000, 12000, 6000, uHz, 5000, 16000, nullptr, 0, "Alipäästö: tummentaa." },
        { iLpRes, "FILTER", "LP RES", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Alipäästön resonanssi." },
        { iFenvAmt, "FILTER", "FENV AMT", -3, 3, 0.5f, 0, uOct, -0.5f, 1.5f, nullptr, 0, "Suodinverhon (FILTER) määrä oktaaveina: siirtää runkoa ja alipäästöä." },
        { iFenvTime, "FILTER", "FENV TIME", 5, 500, 60, 60, uMs, 20, 200, nullptr, 0, "Suodinverhon pituus." },
        { iAnalog, "FILTER", "ANALOG", 0, 1, 0.3f, 0, uPct, 0, 0.7f, nullptr, 0, "Klassikkosuotimien komponenttihajonta ja ajelehtiminen." },
        // TAIL
        { iTailLevel, "TAIL", "TAIL LEVEL", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Kohinahännän taso." },
        { iTailLen, "TAIL", "TAIL LEN", 10, 1000, 180, 200, uMs, 80, 400, nullptr, 0, "Hännän pituus (muoto piirretään TAIL-verhoon)." },
        { iTailHz, "TAIL", "TAIL FREQ", 400, 6000, 1000, 1200, uHz, 700, 2500, nullptr, 0, "Hännän oma kaistanpäästö." },
        { iTailQ, "TAIL", "TAIL Q", 0.5f, 8, 1.5f, 1.5f, uRatio, 0.8f, 3, nullptr, 0, "Hännän kaistanpäästön kapeus." },
        { iTailStart, "TAIL", "TAIL START", -30, 50, 0, 0, uMs, -10, 10, nullptr, 0, "Hännän alku viimeiseen purskeeseen nähden." },
        { iSwellLevel, "TAIL", "SWELL", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Käänteinen imu ennen iskua (isku viivästyy swellin verran)." },
        { iSwellLen, "TAIL", "SWELL LEN", 10, 400, 80, 80, uMs, 30, 200, nullptr, 0, "Imun pituus." },
        { iRoomMix, "TAIL", "ROOM", 0, 1, 0.15f, 0, uPct, 0, 0.5f, nullptr, 0, "Lyhyen huoneen määrä." },
        { iRoomSize, "TAIL", "ROOM SIZE", 0, 1, 0.4f, 0, uPct, 0.1f, 0.7f, nullptr, 0, "Huoneen koko." },
        { iRoomDamp, "TAIL", "ROOM DAMP", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Huoneen tummuus." },
        { iRoomGate, "TAIL", "ROOM GATE", 0, 500, 0, 100, uMs, 0, 250, nullptr, 0, "80-luvun portitettu kaiku: huone katkaistaan näin pitkän ajan jälkeen (0 = pois)." },
        // COLOUR
        { iTransient, "COLOUR", "TRANSIENT", -1, 1, 0, 0, uPct, -0.4f, 0.6f, nullptr, 0, "Isku esiin (+) tai pehmeämmäksi (-)." },
        { iDriveType, "COLOUR", "DRIVE", 0, kDriveTypes - 1, 0, 0, uChoice, 0, kDriveTypes - 1, driveNames(), kDriveTypes, "Särö kirjaston pedaalimalleista (RAT antaa läimäyksen)." },
        { iDriveAmt, "COLOUR", "DRIVE AMT", 0, 1, 0.3f, 0, uPct, 0.1f, 0.6f, nullptr, 0, "Särön määrä." },
        { iDriveTone, "COLOUR", "DRIVE TONE", 0, 1, 0.6f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Särön sävy." },
        { iExciter, "COLOUR", "EXCITER", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Korg-henkinen exciter: kiiltoa yläpäähän." },
        { iHaas, "COLOUR", "HAAS", 0, 25, 0, 6, uMs, 0, 12, nullptr, 0, "Oikean kanavan pieni viive: leveys." },
        { iWidth, "COLOUR", "WIDTH", 0, 2, 1, 0, uPct, 0.6f, 1.5f, nullptr, 0, "Stereoleveys (0 = mono)." },
        { iSmear, "COLOUR", "SMEAR", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Purskeiden välit täyttyvät (lyhyt diffuusio): tiheämpi, märempi taputus ilman huonetta. Oikeissa taputussampleissa välit eivät tyhjene." },
        { iCombMs, "COLOUR", "COMB TIME", 0.5f, 20, 5, 4, uMs, 1, 10, nullptr, 0, "Lyhyen kampasuotimen viive (tuplaus, metallisuus)." },
        { iCombFb, "COLOUR", "COMB FB", 0, 0.9f, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Kampasuotimen takaisinkytkentä." },
        { iCombMix, "COLOUR", "COMB MIX", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Kampasuotimen osuus (0 = pois)." },
        // LIFE
        { iLifeTime, "LIFE", "TIME JITTER", 0, 5, 0.5f, 0, uMs, 0, 2, nullptr, 0, "Joka iskussa pieni ajoitusero (ei konekivääriä)." },
        { iLifeTone, "LIFE", "TONE JITTER", 0, 3, 0.3f, 0, uSemi, 0, 1, nullptr, 0, "Joka iskussa pieni sävyero." },
        { iLifeLevel, "LIFE", "LEVEL JITTER", 0, 6, 1, 0, uDb, 0, 2, nullptr, 0, "Joka iskussa pieni tasoero." },
        { iLifeBurst, "LIFE", "BURST JITTER", 0, 1, 0.2f, 0, uPct, 0, 0.4f, nullptr, 0, "Purskeiden tasot vaihtelevat iskusta toiseen." },
        { iVelLevel, "LIFE", "VEL > LEVEL", 0, 1, 0.7f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        { iVelTone, "LIFE", "VEL > TONE", 0, 1, 0.3f, 0, uOct, 0, 0.6f, nullptr, 0, "Velocityn vaikutus sävyyn: kovempi isku = kirkkaampi." },
        // taputuksen jatko: sointuresonaattorit ja velocityn ohjaama väkijoukko
        { iChordMix, "CHORD", "CHORD MIX", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Sointutaputus: purskeet herättävät viritetyt resonaattorit, jolloin taputus soi sävelenä tai sointuna (0 = pois)." },
        { iChordNote, "CHORD", "CHORD NOTE", 36, 96, 69, 0, uNote, 57, 81, nullptr, 0, "Soinnun pohjasävel." },
        { iChordType, "CHORD", "CHORD TYPE", 0, 5, 2, 0, uChoice, 0, 5, chordNames(), 6, "NOTE = yksi sävel, FIFTH = kvintti, MAJOR / MINOR / SUS4 = kolmisointu, OCTAVES = kolme oktaavia." },
        { iChordRing, "CHORD", "CHORD RING", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Resonaattorien soiton pituus: vähän = sävytetty taputus, paljon = soiva kello." },
        { iVelCrowd, "CROWD", "VEL > CROWD", 0, 1, 0, 0, uPct, 0, 0.8f, nullptr, 0, "Velocity ohjaa väkijoukon kokoa: hiljainen isku on yksi käsipari, täysi isku kaikki CLAPPERS-säätimen taputtajat hajontoineen." },
        // PERC (kdrum::Perc): oheisrummut
        { iPcModel, "PERC", "MODEL", 0, kdrum::Perc::mCount - 1, 0, 0, uChoice, 0, 0, percModelNames(), kdrum::Perc::mCount,
          "Malli. Vaihto lataa mallin sävelen, decayn, kovuuden, kohinan ja sävelverhon. KLOP = puupalikka, KLIP = klaavit, KLUP = vesipisara, KLONK = peltipurkki, KELLO = Kello-syntikan kellot (MATERIAL)." },
        { iPcTune, "PERC", "TUNE", 20, 12000, 820, 600, uHz, 100, 3000, nullptr, 0, "Perussävel." },
        { iPcDecay, "PERC", "DECAY", 5, 5000, 90, 300, uMs, 30, 1000, nullptr, 0, "Perussävelen soiton pituus (-60 dB)." },
        { iPcTone, "PERC", "TONE", -1, 1, 0, 0, uPlain, -0.5f, 0.5f, nullptr, 0, "Osasävelten kallistus: - = tumma, + = kirkas." },
        { iPcMaterial, "PERC", "MATERIAL", 0, 3, 2, 0, uPlain, 0.5f, 3, nullptr, 0, "Vain KELLO-mallissa (Kello-syntikan materiaalit): 0 = kieli (harmoninen), 1 = puu, 2 = kirkonkello, 3 = lasi; väliarvot liukuvat. SPREAD venyttää, POSITION on iskukohta, DAMP sammuttaa ylemmät." },
        { iPcMetal, "PERC", "METAL", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Vain KELLO-mallissa (v0.39): kellosta kohti symbaalia. Moodit kahdentuvat huojuviksi pareiksi, suhteet hajoavat, perussävel vaimenee, yläpää nousee ja soi pidempään, kohinapesu 7,5 kHz:n ympärillä ja moodien summan särö tihentää spektrin (909-hattien tapaan). 30-50 % = ride-kupu, 70-100 % = crash / gong-symbaali. DECAY pitkäksi (1-4 s) symbaalia varten." },
        { iPcSpread, "PERC", "SPREAD", -0.5f, 0.5f, 0, 0, uPlain, -0.2f, 0.2f, nullptr, 0, "Osasävelten suhteiden venytys: muuttaa materiaalia (puu, pelti, kalvo)." },
        { iPcDamp, "PERC", "DAMP", 0, 1, 0.3f, 0, uPct, 0.1f, 0.7f, nullptr, 0, "Korkeat osasävelet vaimenevat nopeammin (pehmeä materiaali)." },
        { iPcHard, "STRIKE", "HARDNESS", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Kapulan kovuus: pehmeä = tumma ja pyöreä, kova = napsakka." },
        { iPcStrike, "STRIKE", "POSITION", 0, 1, 0.3f, 0, uPct, 0.1f, 0.7f, nullptr, 0, "Lyöntikohta: keskellä perussävel, reunalla osasävelet." },
        { iPcPitch, "STRIKE", "PITCH ENV", -24, 24, 0, 0, uSemi, -12, 12, nullptr, 0, "Sävelverho: isku alkaa näin monta puolisäveltä ylempää (+, tom) tai alempaa (-, KLUP ja tabla nousevat)." },
        { iPcPitchT, "STRIKE", "PITCH TIME", 1, 1000, 10, 60, uMs, 5, 250, nullptr, 0, "Sävelverhon pituus." },
        { iPcNoise, "NOISE", "NOISE", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Kaistanpäästetty kohinapurske iskuun (käsi, kapulan raapaisu)." },
        { iPcNoiseHz, "NOISE", "NOISE FREQ", 100, 16000, 3000, 2000, uHz, 1000, 8000, nullptr, 0, "Kohinan kaista." },
        { iPcNoiseT, "NOISE", "NOISE DECAY", 1, 500, 10, 30, uMs, 3, 60, nullptr, 0, "Kohinapurskeen pituus (SHAKER: ravistuksen pituus on DECAY)." },
        { iPcRoll, "ROLL", "ROLL", 0, 4, 0, 0, uInt, 0, 2, nullptr, 0, "Lisäiskut (klop-klop-klop): 0-4, jokainen edellistä hiljaisempi." },
        { iPcRollMs, "ROLL", "ROLL TIME", 5, 200, 30, 40, uMs, 15, 80, nullptr, 0, "Lisäiskujen väli." },
        { iPcLife, "OUT", "LIFE", 0, 1, 0.2f, 0, uPct, 0, 0.5f, nullptr, 0, "Joka iskulla pieni vaihtelu sävelessä, tasossa ja pituudessa (käsin soitettu)." },
        { iPcWidth, "OUT", "WIDTH", 0, 1, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Osasävelet hajautetaan stereokuvaan." },
        { iPcDrive, "OUT", "DRIVE", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Särö." },
        { iPcHp, "OUT", "HP FREQ", 10, 5000, 30, 200, uHz, 20, 400, nullptr, 0, "Ylipäästö." },
        { iPcLp, "OUT", "LP FREQ", 200, 20000, 20000, 6000, uHz, 4000, 20000, nullptr, 0, "Alipäästö." },
        { iPcVelLevel, "OUT", "VEL > LEVEL", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        { iPcVelTone, "OUT", "VEL > TONE", 0, 1, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Hiljaisempi isku = tummempi ja pehmeämpi." },
        // SNARE (kdrum::Snare)
        { iSnTune, "SNARE", "TUNE", 80, 400, 185, 180, uHz, 140, 260, nullptr, 0, "Kalvon perustaajuus." },
        { iSnSemi, "SNARE", "NOTE +/-", -24, 24, 0, 0, uSemi, 0, 0, nullptr, 0, "Viritetty virveli: rungon sävel puolisävelinä, matto pysyy paikallaan. Eri padeille eri sävel = melodiset fillit." },
        { iSnPitch, "SNARE", "PITCH DROP", 0, 36, 10, 0, uSemi, 3, 18, nullptr, 0, "Sävelen pudotus iskun hetkellä." },
        { iSnPitchT, "SNARE", "DROP TIME", 1, 120, 14, 20, uMs, 5, 40, nullptr, 0, "Pudotuksen nopeus." },
        { iSnPos, "SNARE", "POSITION", 0, 1, 0.3f, 0, uPct, 0.1f, 0.8f, nullptr, 0, "Lyöntikohta: 0 % = keskellä (tumma ja kuiva), 100 % = kehällä (soiva ja ohut)." },
        { iSnRim, "SNARE", "RIM", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Kanttilyönti: metallinen napsahdus ja korkeat osasävelet (rimshot)." },
        { iSnBody, "BODY", "BODY", 0, 1, 0.8f, 0, uPct, 0.4f, 1, nullptr, 0, "Rungon taso. Ehdollinen matto seuraa kalvoa, vaikka runko olisi hiljennetty." },
        { iSnBodyDecay, "BODY", "BODY DECAY", 20, 1500, 130, 200, uMs, 70, 300, nullptr, 0, "Rungon vaimeneminen. Ehdollisella matolla tämä määrää myös räminän pituuden." },
        { iSnHold, "BODY", "HOLD", 0, 80, 0, 20, uMs, 0, 40, nullptr, 0, "Runko ja matto pysyvät täydellä tasolla tämän ajan ennen vaimenemista: tiivis, kompressoidun kuuloinen virveli (iskun kärki ei hallitse)." },
        { iSnOvertones, "BODY", "OVERTONES", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Ylempien kalvomoodien määrä." },
        { iSnTone2, "BODY", "808 TONE", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "TR-808:n toinen sointi (1,97 × perussävel, sammuu nopeasti). Kuten 808:n TONE: 0 = vain perussävel, täysillä ylempi sointi hallitsee. Mitattu oikeasta 808:sta (172 ja 339 Hz)." },
        { iSnSnap, "BODY", "SNAP", 0, 1, 0.3f, 0, uPct, 0.1f, 0.6f, nullptr, 0, "Kapulan napsahdus." },
        { iSnWire, "WIRES", "WIRES", 0, 1, 0.8f, 0, uPct, 0.4f, 1, nullptr, 0, "Virvelimaton taso." },
        { iSnWireDecay, "WIRES", "WIRE DECAY", 20, 2000, 190, 250, uMs, 90, 400, nullptr, 0, "Maton oman verhon vaimeneminen (RATTLE 0 %)." },
        { iSnWireHz, "WIRES", "WIRE FREQ", 500, 12000, 4200, 3500, uHz, 2500, 7000, nullptr, 0, "Maton suotimen taajuus." },
        { iSnWireTone, "WIRES", "WIRE TONE", 0, 1, 0.5f, 0, uPct, 0.2f, 0.9f, nullptr, 0, "0 % = kapea kaista (nenäinen), 100 % = ylipäästö (sihisevä)." },
        { iSnRattle, "WIRES", "RATTLE", 0, 1, 0, 0, uPct, 0, 1, nullptr, 0, "Ehdollinen matto: 0 % = matolla oma verho, 100 % = matto rämisee vain, kun kalvon liike ylittää kynnyksen. Kova isku rämisee pitkään, hiljainen tuskin lainkaan." },
        { iSnWireDamp, "WIRES", "WIRE DAMP", 0, 1, 0, 0, uPct, 0, 0.7f, nullptr, 0, "Maton häntä tummenee vaimetessaan (alipäästö laskee verhon mukana). Oikeissa virveleissä häntä tummenee; 0 % = häntä pysyy kirkkaana." },
        { iSnDampLo, "WIRES", "DAMP TO", 0, 1, 0, 0, uChoice, 0, 0, snDampNames(), 2, "Väliaikainen vertailu (käyttäjän pyyntö 5.12.2026): WIRE DAMPin alaraja, johon maton häntä tummenee. 700 Hz = alkuperäinen (tumma loppu), 1500 Hz = kokeilu (kirkkaampi häntä). Vaikuttaa vain, kun WIRE DAMP on yli 0. Toinen poistetaan, kun on päätetty kumpi jää." },
        { iSnThresh, "WIRES", "THRESHOLD", 0, 0.9f, 0.12f, 0, uPct, 0.05f, 0.4f, nullptr, 0, "Kynnys, jonka yli kalvon liike saa maton rämisemään." },
        { iSnBuzz, "WIRES", "BUZZ", 0, 1, 0, 0, uPct, 0, 0.7f, nullptr, 0, "Räminä sykkii kalvon värähtelyn tahdissa (matto lyö kalvoon kerran jaksossa): pörisevä, sävelinen matto." },
        { iSnBursts, "BURSTS", "BURSTS", 1, 4, 1, 0, uInt, 1, 3, nullptr, 0, "Taputusvirveli: maton kohina tulee 1-4 nopeana purskeena." },
        { iSnBurstMs, "BURSTS", "SPACING", 2, 40, 9, 0, uMs, 6, 16, nullptr, 0, "Purskeiden väli." },
        { iSnBits, "ROM", "BITS", 2, 16, 16, 0, uInt, 6, 16, nullptr, 0, "ROM-virveli: bittisyys (16 = pois). Koko ääni kvantisoidaan kuin näytekoneessa." },
        { iSnRate, "ROM", "ROM RATE", 4000, 48000, 48000, 20000, uHz, 12000, 48000, nullptr, 0, "ROM-virveli: näytetaajuus ilman jälkisuodinta (48 kHz = pois). Peilikuvat kuuluvat." },
        { iSnDrive, "OUT", "DRIVE", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Särö." },
        { iSnHp, "OUT", "HP FREQ", 20, 1000, 90, 150, uHz, 60, 250, nullptr, 0, "Ylipäästö lähdössä." },
        { iSnLp, "OUT", "LP FREQ", 1000, 20000, 16000, 8000, uHz, 6000, 20000, nullptr, 0, "Alipäästö lähdössä." },
        { iSnWidth, "OUT", "WIDTH", 0, 1, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Maton stereoleveys (runko pysyy keskellä)." },
        { iSnVelLevel, "OUT", "VEL > LEVEL", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        { iSnGhost, "OUT", "GHOST FEEL", 0, 1, 0, 0, uPct, 0, 0.8f, nullptr, 0, "Haamuvaste: hiljainen isku (haamu) on myös lyhyempi, pehmeämpi ja tummempi, kuten oikeassa virvelissä (vähemmän napsahdusta, matto ja runko sammuvat nopeammin). 0 = vain taso muuttuu." },
        { iSnVelWire, "OUT", "VEL > WIRES", 0, 1, 0.4f, 0, uPct, 0, 0.8f, nullptr, 0, "Hiljainen isku = vähemmän mattoa (oma verho; ehdollinen matto riippuu iskusta jo itsestään)." },
        // CYMBAL (909-tyyppinen ROM-symbaali ilman näytteitä: kdrum::RomCymbal)
        { iHatType, "CYMBAL", "TYPE", 0, 3, 1, 0, uChoice, 0, 3, cymbalNames(), 4,
          "Symbaalin tyyppi. Vaihto lataa tyypin 909-arvot kaikkiin CORE-, MOTION- ja STRIKE-säätimiin sekä AMP-decayhin." },
        { iHatTone, "CYMBAL", "TONE", -1, 1, 0, 0, uOct, -0.4f, 0.4f, nullptr, 0, "Siirtää koko profiilia oktaaveina: - = tummempi ja pienempi, + = kirkkaampi." },
        { iHatTilt, "CYMBAL", "TILT", -6, 6, 0, 0, uDbOct, -3, 3, nullptr, 0, "Spektrin kallistus dB/oktaavi 5 kHz:n ympäri (lisäys tyypin omaan). - = pehmeä, + = sihisevä." },
        { iHatTune, "CYMBAL", "TUNE", -12, 12, 0, 0, uSemi, -4, 7, nullptr, 0,
          "Soittonopeus kuten 909:n TUNE: ROM soi nopeammin tai hitaammin (sävel ja pituus yhdessä; crashin ja riden verho seuraa). 909:n nuppi 0 / 2 / 4 / 6 / 8 / 10 = crash -3,4 / -2,3 / 0 / +3,5 / +6,4 / +8,8 st, ride -6,4 / -5,2 / -2,6 / 0 / +3,4 / +6,7 st." },
        { iHatSeed, "CYMBAL", "SEED", 0, 999, 909, 0, uInt, 0, 999, nullptr, 0, "Osasävelten arvonta: eri siemen = eri symbaali samalla sävyllä. ROM on sama joka iskulla kuten 909:ssä." },
        // CORE
        { iHatMetal, "CORE", "METAL", 0, 1, 1, 0, uPct, 0.7f, 1, nullptr, 0, "Osasävelet (100 %) vai kohina (0 %). Pienempi = suhisevampi." },
        { iHatModes, "CORE", "MODES", 20, 1000, 250, 200, uInt, 80, 400, nullptr, 0, "Osasävelten määrä: vähän = helisevä ja sointuva, paljon = tiheä ja sihisevä." },
        { iHatBell, "CORE", "BELL", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Kellon iskuosat (riden kupu)." },
        { iHatDarken, "CORE", "DARKEN", -0.5f, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Korkeat osasävelet vaimenevat nopeammin (lisäys tyypin omaan): soitto tummuu ajan myötä." },
        { iHatCore, "CORE", "CORE DECAY", 0.05f, 10, 0.75f, 1, uSec, 0.2f, 6, nullptr, 0, "Ytimen oma soiton pituus sekunteina (ennen VCA:ta ja ROMin loppua)." },
        { iHatRomLen, "CORE", "ROM LEN", 0.02f, 4, 0.519f, 0.3f, uSec, 0.1f, 1.2f, nullptr, 0, "ROMin pituus sekunteina: ääni katkeaa tähän, vaikka VCA olisi pidempi (909: suljettu 260 ms, avoin 519 ms, crash ja ride 32 K näytettä)." },
        { iHatRomRate, "CORE", "ROM RATE", 8000, 48000, 31570, 25000, uHz, 22000, 40000, nullptr, 0, "ROMin näytetaajuus. Ilman jälkisuodinta sen puolikkaan yli peilautuu 'heleys' (909: hatit 31,6 kHz, crash 33,7 kHz, ride 38,6 kHz)." },
        { iHatBits, "CORE", "BITS", 2, 16, 6, 0, uInt, 5, 8, nullptr, 0, "ROMin bittisyys (909: 6). Vähemmän = rakeisempi." },
        // MOTION
        { iHatWave, "CORE", "WAVE", 0, 5, 0, 0, uChoice, 0, 0, hatWaveNames(), 6,
          "Osasävelten aaltomuoto. SINE = 909. TRI, SQUARE ja SAW lisäävät jokaiselle osasävelelle yläsäveliä: vähillä osasävelillä helisevä, monilla karkea ja tiheä metalli. 808 = oikean TR-808:n lähde: kuusi kanttiaaltoa ja kaistanpäästöt (MODES, METAL ja PARTIALS eivät vaikuta; TONE virittää, crash ja ride: TILT painottaa ala- tai yläkaistaa, CORE DECAY = alakaistan pituus). DR-110 = sama periaate Boss DR-110:n mitatuilla viivoilla (1114 Hz:n kerrannaiset 5,6 / 6,7 / 7,8 kHz ja 7,1-7,2 kHz; likiarvo neljästä mitatusta viivasta)." },
        { iHatPartials, "CORE", "PARTIALS +/-", -1, 1, 0, 0, uPct, -0.3f, 0.3f, nullptr, 0, "Oikeasta 909:stä mitattujen kiinteiden osasävelten taso (lisäys tyypin omaan; vain hatit). - = pelkkä sihinä, + = soivampi ja metallisempi." },
        { iHatGrit, "CORE", "GRIT TAIL", 0, 1, 0, 0, uChoice, 0, 0, offOn(), 2, "ON = vaimeneminen tallennetaan ROMiin, jolloin häntä hajoaa 6-bittiseksi kohinaksi (suhiseva, likainen loppu). OFF = verho tehdään soitossa kuten 909:ssä." },
        { iHatShimmer, "MOTION", "SHIMMER", 0, 1, 0.5f, 0, uPct, 0.2f, 0.7f, nullptr, 0, "Osasävelten nopea huojunta: elävä pinta." },
        { iHatFm, "MOTION", "FM SHARE", 0, 1, 0.1f, 0, uPct, 0, 1, nullptr, 0, "Huojunnasta taajuusvaellusta (100 %) vai pelkkää tason aaltoilua (0 %)." },
        { iHatSwing, "MOTION", "SWING", 0, 1, 0.15f, 0, uPct, 0, 0.6f, nullptr, 0, "Heilahdus: kaistat aaltoilevat hitaasti iskun jälkeen (symbaalin keinunta)." },
        { iHatBloom, "MOTION", "BLOOM", 0, 1, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Diskantit nousevat hetken iskun jälkeen: energia siirtyy ylös." },
        // STRIKE
        { iHatHit, "STRIKE", "HIT", 0, 1, 0.2f, 0, uPct, 0, 0.6f, nullptr, 0, "Matala-keskialueen jysähdys iskun hetkellä." },
        { iHatClick, "STRIKE", "CLICK", 0, 1, 0.05f, 0, uPct, 0, 0.3f, nullptr, 0, "Kapulan napsahdus." },
        { iHatSplash, "STRIKE", "SPLASH +/-", -1, 1, 0, 0, uPct, -0.3f, 0.3f, nullptr, 0, "Roiske: diskantti on iskun jälkeen hetken rungon yläpuolella (lisäys tyypin omaan)." },
        { iHatAttack, "STRIKE", "ATTACK", 0, 20, 2.5f, 3, uMs, 0, 5, nullptr, 0, "Nousuaika: pehmentää alun. Liian jyrkkä alku kuulostaa säröltä." },
        // AMP
        { iHatDecay, "AMP", "DECAY", 10, 10000, 2250, 400, uMs, 60, 3000, nullptr, 0, "VCA:n decay (EXP: aika -60 dB:iin, LINEAR: aika nollaan). 909:n decay-nuppi 0 / 2 / 4 / 6 / 8 / 10 = suljettu 80 / 160 / 250 / 350 / 400 / 400 ms, avoin 0,8 / 1,3 / 2 / 2,5 / 6 / 10 s." },
        { iHatLinear, "AMP", "DECAY SHAPE", 0, 1, 0, 0, uChoice, 0, 1, expLin(), 2, "EXP = hatit, LINEAR = 909:n crash ja ride (hidas alku, kiihtyvä loppu)." },
        { iHatCurve, "AMP", "DECAY CURVE", -1, 1, 0, 0, uPct, -0.3f, 0.7f, nullptr, 0, "Verhon muoto: + = kupera (pysyy ja sammuu lopussa nopeasti, kuten useimmat sample-hatit; lyhentää hieman), - = kovera (nopea pudotus ja pitkä hiljainen häntä), 0 = ennallaan." },
        { iHatHp, "AMP", "HP FREQ", 20, 4000, 300, 400, uHz, 150, 1000, nullptr, 0, "Ylipäästö lähdössä." },
        { iHatLp, "AMP", "LP FREQ", 1000, 20000, 20000, 8000, uHz, 8000, 20000, nullptr, 0, "Alipäästö lähdössä (20 kHz = pois)." },
        { iHatWidth, "AMP", "WIDTH", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Stereoleveys: häntä levenee, isku pysyy keskellä. Monona summa ei muutu." },
        { iHatVelLevel, "AMP", "VEL > LEVEL", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        { iHatVelDecay, "AMP", "VEL > DECAY", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Hiljaisempi isku = lyhyempi decay." },
        { iHatVelTone, "AMP", "VEL > TONE", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "ACOUSTIC: hiljaisempi isku = tummempi (alipäästö laskee velocityn mukana). Mitattu akustisesta kitistä: 10 dB hiljaisempi isku on noin 0,8 oktaavia tummempi mitatussa kitissä; 100 % vastaa suunnilleen sitä (painopiste 11 -> 6,4 kHz). 0 = pois (909: sama sävy joka iskulla)." },
        { iHatOpen, "AMP", "OPENNESS", 0, 1, 0, 0, uPct, 0, 0, nullptr, 0, "ACOUSTIC: hatin avautuminen yhdellä säätimellä: 0 = kiinni (DECAY sellaisenaan), 100 % = auki (decay noin 6,7-kertainen ja sävy hieman tummempi, kuten mitatuissa akustisissa hateissa: suljettu -20 dB 73 ms / 8,2 kHz, avoin 487 ms / 6,9 kHz). Väliarvot = puoliavoin. ROM LEN rajoittaa pituutta: käytä avoimen hatin tyyppiä tai pitkää ROMia. F2 ei arvo tätä." },
        { iHatJitter, "AMP", "LEVEL JITTER", 0, 6, 0, 0, uDb, 0, 1.5f, nullptr, 0, "Joka iskussa pieni tasoero." },
        // KICK (kdrum::Kick)
        { iKModel, "KICK", "MODEL", 0, 7, 0, 0, uChoice, 0, 7, kickModelNames(), 8,
          "Rungon malli. Vaihto lataa mallin lähtöarvot. SINE puhdas, 909 mitattu oikeasta (kolmio + muotoilu), 808 bridged-T-resonaattori, FM, MEMBRANE kalvon moodit, NES kolmiokanava, GB aaltokanava, HARD saha ja kova särö." },
        { iKTune, "KICK", "TUNE", 25, 200, 50, 55, uNote, 40, 70, nullptr, 0, "Loppusävel: sävelen nimi ja taajuus. Viritä basson sävellajiin." },
        { iKSnap, "KICK", "SNAP", 0, 1, 0, 0, uChoice, 0, 0, offOn(), 2, "Pyöristä loppusävel lähimpään tasavireiseen säveleen (A4 = 440 Hz)." },
        { iKPhase, "KICK", "PHASE", 0, 180, 0, 0, uDeg, 0, 90, nullptr, 0, "Rungon alkuvaihe: 90 = alkaa huipusta (kova isku, napsahdus), 0 = nollasta." },
        // PITCH
        { iKPitch, "PITCH", "AMOUNT", 0, 48, 24, 0, uSemi, 12, 36, nullptr, 0, "Alkusävel puolisävelinä loppusävelen yläpuolella (909: 29 st)." },
        { iKPitchT, "PITCH", "TIME", 1, 200, 15, 20, uMs, 5, 40, nullptr, 0, "Pudotuksen aikavakio (909:n TUNE-nuppi 0 / 3 / 7 / 10 = 8 / 11 / 18 / 30 ms)." },
        { iKPitch2, "PITCH", "AMOUNT 2", 0, 24, 0, 0, uSemi, 0, 7, nullptr, 0, "Toinen, hidas pudotus (pitkä 808 / hardstyle)." },
        { iKPitch2T, "PITCH", "TIME 2", 10, 1000, 150, 150, uMs, 60, 400, nullptr, 0, "Hitaan pudotuksen aikavakio." },
        { iKFollow, "PITCH", "FOLLOW", -12, 12, 0, 0, uSemi, 0, 3, nullptr, 0, "Sävel seuraa tasoa kuten kalvon jännitys: täydellä tasolla näin monta puolisäveltä ylempänä. Velocity muuttaa pudotusta luonnostaan." },
        { iKVelPitch, "PITCH", "VEL > PITCH", 0, 1, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Hiljaisempi isku = pienempi pudotus." },
        // MODEL
        { iKShape, "MODEL", "SHAPE", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "SINE: pyöristys kohti kanttia; 909: kolmio (0) .. sini (100 %); HARD: saha .. kantti." },
        { iKFmRatio, "MODEL", "FM RATIO", 0.25f, 8, 1.5f, 1.5f, uRatio, 0.5f, 3, nullptr, 0, "FM: modulaattorin taajuussuhde." },
        { iKFmIndex, "MODEL", "FM INDEX", 0, 10, 2, 2, uRatio, 0.5f, 4, nullptr, 0, "FM: modulaation määrä iskun hetkellä." },
        { iKFmDecay, "MODEL", "FM DECAY", 1, 300, 30, 30, uMs, 10, 80, nullptr, 0, "FM: modulaation häipymisen aikavakio." },
        { iKModes, "MODEL", "MODES", 0, 1, 0.4f, 0, uPct, 0.2f, 0.7f, nullptr, 0, "MEMBRANE: kalvon yläosasävelet (Besselin moodit)." },
        { iKPort, "MODEL", "PORT", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "MEMBRANE: aukollisen etukalvon matala boom." },
        { iKWave, "MODEL", "CHIP WAVE", 0, 5, 1, 0, uChoice, 0, 5, chipWaveNames(), 6, "GB: aaltokanavan 4-bittinen taulukko." },
        // AMP
        { iKAttack, "AMP", "ATTACK", 0, 20, 0.3f, 2, uMs, 0, 2, nullptr, 0, "Nousuaika." },
        { iKHold, "AMP", "HOLD", 0, 200, 0, 30, uMs, 0, 40, nullptr, 0, "Pito täydellä tasolla ennen decayta." },
        { iKDecay, "AMP", "DECAY", 20, 3000, 400, 400, uMs, 150, 900, nullptr, 0, "Aika -60 dB:iin (909:n DECAY-nuppi 0 / 3 / 7 / 10 = 80 / 210 / 390 / 635 ms)." },
        { iKDecayUnit, "AMP", "DECAY UNIT", 0, 1, 0, 0, uChoice, 0, 0, decayUnitNames(), 2, "MS = DECAY millisekunteina, 1/16 STEPS = DECAY STEPS kuudestoistaosina tempon mukaan (psy: kick loppuu ennen bassoa)." },
        { iKDecaySteps, "AMP", "DECAY STEPS", 0.25f, 16, 2, 2, uRatio, 1, 4, nullptr, 0, "Decay kuudestoistaosina (kun DECAY UNIT = 1/16 STEPS)." },
        { iKCurve, "AMP", "CURVE", -1, 1, 0, 0, uPct, -0.3f, 0.6f, nullptr, 0, "- = nopea alku, 0 = eksponentti, + = pitää ja putoaa lopussa (punch)." },
        { iKVelLevel, "AMP", "VEL > LEVEL", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        // CLICK
        { iKClickType, "CLICK", "TYPE", 0, 4, 0, 0, uChoice, 0, 4, kickClickNames(), 5, "PULSE = 909:n tapainen porras, NOISE = kohinapurske, IMPULSE = terävät napsut, BEATER = kapulan tömähdys, TICK = sävelletty tikki (2010-luvun klikkikerros: putoava sini)." },
        { iKClick, "CLICK", "LEVEL", 0, 1, 0.3f, 0, uPct, 0.1f, 0.6f, nullptr, 0, "Iskun taso." },
        { iKClickLen, "CLICK", "LENGTH", 0.2f, 20, 2, 2, uMs, 0.5f, 6, nullptr, 0, "Iskun pituus." },
        { iKClickHz, "CLICK", "FREQ", 200, 12000, 3000, 2500, uHz, 1000, 6000, nullptr, 0, "Iskun suodin (NOISE kaistanpäästö, IMPULSE ylipäästö, PULSE ja BEATER alipäästö)." },
        { iKTickDrop, "CLICK", "TICK DROP", 0, 5, 3, 0, uOct, 1, 4, nullptr, 0, "TICK: alkusävel näin monta oktaavia FREQ:n yläpuolella. Pieni = 'tok', suuri = 'tsik'." },
        { iKClickOffset, "CLICK", "OFFSET", -10, 10, 0, 0, uMs, -3, 3, nullptr, 0, "Iskun ajoitus rungon suhteen: - = isku ennen runkoa (runko viivästyy), + = isku rungon jälkeen. Muutama ms erottaa iskun omaksi kerroksekseen." },
        { iKVelClick, "CLICK", "VEL > CLICK", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Kovempi isku = enemmän napsua." },
        // KNOCK
        { iKKnock, "KNOCK", "LEVEL", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Iskulla soiva resonanssi: psy- ja goa-kickien 'nakutus'." },
        { iKKnockHz, "KNOCK", "FREQ", 60, 800, 180, 180, uHz, 120, 300, nullptr, 0, "Nakutuksen taajuus." },
        { iKKnockDecay, "KNOCK", "DECAY", 5, 300, 40, 40, uMs, 15, 80, nullptr, 0, "Nakutuksen soiton pituus." },
        // SUB
        { iKSub, "SUB", "LEVEL", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Puhdas sini loppusävelessä: pidempi sub-häntä." },
        { iKSubDecay, "SUB", "DECAY", 50, 3000, 600, 600, uMs, 200, 1200, nullptr, 0, "Sub-hännän pituus." },
        // DRIVE
        { iKDriveType, "DRIVE", "TYPE", 0, 5, 0, 0, uChoice, 0, 5, kickDriveNames(), 6, "Särön tyyppi. TUBE lisää parillisia, FOLD taittaa (hardstyle), HARD leikkaa." },
        { iKBodyDrive, "DRIVE", "BODY", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Särö rungolle ennen tasoverhoa (sävy pysyy samana koko soiton)." },
        { iKOutDrive, "DRIVE", "OUT", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Särö koko kickille iskun jälkeen (alku särkyy eniten)." },
        // OUT
        { iKLp, "OUT", "LP FREQ", 200, 20000, 20000, 3000, uHz, 2000, 20000, nullptr, 0, "Alipäästö (20 kHz = pois)." },
        { iKHp, "OUT", "HP FREQ", 10, 200, 20, 30, uHz, 15, 40, nullptr, 0, "Ylipäästö (subsonic)." },
        // RUMBLE
        { iKRumble, "RUMBLE", "LEVEL", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Techno-rumble: kick kaikuun, alipäästö ja duckaus kickin tahdissa." },
        { iKRumbleSize, "RUMBLE", "SIZE", 0, 1, 0.6f, 0, uPct, 0.3f, 0.9f, nullptr, 0, "Kaiun koko ja pituus." },
        { iKRumbleLp, "RUMBLE", "LP FREQ", 40, 2000, 250, 250, uHz, 120, 500, nullptr, 0, "Rumblen alipäästö." },
        { iKRumbleDuck, "RUMBLE", "DUCK", 0, 1, 0.8f, 0, uPct, 0.5f, 1, nullptr, 0, "Kuinka paljon kick painaa rumblea alas." },
    };
    // SAMPLER-MODUULI: SAMPLE-generaattorin rivit perään
    static const std::vector<Desc> all = [] { auto v = d; for (auto& x : sampleDescs()) v.push_back (x); return v; }();
    return all;
}
inline const Desc* descFor (int idx)
{
    for (auto& d : descs()) if (d.idx == idx) return &d;
    return nullptr;
}

// --- Palkin 0..1 <-> arvo (centre > 0: logaritminen tuntuma, keskikohta = centre)
inline float toNorm (const Desc& d, float v)
{
    v = std::clamp (v, d.lo, d.hi);
    if (d.centre > 0 && d.lo > 0)
    {
        // potenssikäyrä niin, että centre osuu keskelle
        const float skew = std::log (0.5f) / std::log ((d.centre - d.lo) / (d.hi - d.lo));
        return std::pow ((v - d.lo) / (d.hi - d.lo), skew);
    }
    return (v - d.lo) / (d.hi - d.lo);
}
inline float fromNorm (const Desc& d, float n)
{
    n = std::clamp (n, 0.0f, 1.0f);
    float v;
    if (d.centre > 0 && d.lo > 0)
    {
        const float skew = std::log (0.5f) / std::log ((d.centre - d.lo) / (d.hi - d.lo));
        v = d.lo + (d.hi - d.lo) * std::pow (n, 1.0f / skew);
    }
    else
        v = d.lo + (d.hi - d.lo) * n;
    if (d.unit == uInt || d.unit == uChoice) v = std::round (v);
    return std::clamp (v, d.lo, d.hi);
}

// verhot ja kohinat tulevat kirjastosta (Drums.h)
using kdrum::EnvPts; using kdrum::curveShape; using kdrum::evalEnv;

// --- Koko kitin data (atomeina: editori kirjoittaa, äänisäie lukee iskun alussa)
struct LayerData { std::array<std::atomic<float>, kLayerFloats> v {}; };
struct PadData
{
    std::array<std::atomic<float>, kPadFloats> p {};
    std::array<LayerData, kLayers> layer;
};
struct Kit
{
    Kit();   // MIXER-MODUULI: padien efektien ja mikserin oletukset (Mixer.h)
    std::array<PadData, kPads> pad;
    std::array<std::atomic<float>, 48> mix {};   // MIXER-MODUULI: väylät ja master (Mixer.h, kMixFloats)
    // sekvensseri: askeleen arvo, ks. Steps.h (voimakkuus 0 tyhjä / 1 isku / 2 aksentti / 3 haamu, rulla, crescendo)
    std::array<std::array<std::atomic<uint8_t>, kSteps>, kPads> seq {};
    std::atomic<float> bpm { 120.0f }, swing { 0.0f };
    std::atomic<int> seqLen { 16 };                     // 16 tai 32 askelta
    std::atomic<int> seqGroup { 4 };                    // korostettava iskuryhmä (askelta), 2..8: 4 = 4/4, 3 = kolmijakoinen
    std::atomic<float> groove { 0.0f }, vary { 0.0f };  // BREAK-groove (0..1) ja soiton muunnelma (0..1)
    // v0.38 (erä 6): askeleen lisätiedot (Steps.h: StepX), raitakohtainen pituus (0 = kuvion pituus, 1..32) ja FILL
    std::array<std::array<steps::StepX, kSteps>, kPads> seqx;
    std::array<std::atomic<uint8_t>, kPads> trackLen {};
    std::atomic<bool> fill { false };                   // FILL-nappi (ehdot FILL / NOT FILL)
    std::atomic<int> fillEvery { 0 };                   // AUTO FILL: 0 = ei, N = joka N:s kuvion kierros on fill
    int trackLenOf (int p, int len) const { const int t = trackLen[(size_t) p].load(); return t > 0 ? std::min<int> (t, kSteps) : len; }
};

// tavallinen kopio kerroksesta (tilannekuva, presetit, renderöinti)
using LayerSnap = std::array<float, kLayerFloats>;
inline void readLayer (const LayerData& l, LayerSnap& s) { for (int i = 0; i < kLayerFloats; ++i) s[(size_t) i] = l.v[(size_t) i].load (std::memory_order_relaxed); }
inline void writeLayer (LayerData& l, const LayerSnap& s) { for (int i = 0; i < kLayerFloats; ++i) l.v[(size_t) i].store (s[(size_t) i], std::memory_order_relaxed); }

inline EnvPts envFrom (const LayerSnap& s, int e)
{
    EnvPts p;
    const int b = envIdx (e);
    p.n = std::clamp ((int) s[(size_t) b], 2, kEnvPoints);
    for (int i = 0; i < p.n; ++i)
    {
        p.t[i] = std::clamp (s[(size_t) (b + 1 + 3 * i)], 0.0f, 1.0f);
        p.v[i] = std::clamp (s[(size_t) (b + 2 + 3 * i)], 0.0f, 1.0f);
        p.c[i] = std::clamp (s[(size_t) (b + 3 + 3 * i)], -1.0f, 1.0f);
    }
    for (int i = 1; i < p.n; ++i) p.t[i] = std::max (p.t[i], p.t[i - 1]);
    return p;
}
inline void envTo (LayerSnap& s, int e, const EnvPts& p)
{
    const int b = envIdx (e);
    s[(size_t) b] = (float) p.n;
    for (int i = 0; i < kEnvPoints; ++i)
    {
        s[(size_t) (b + 1 + 3 * i)] = i < p.n ? p.t[i] : 1.0f;
        s[(size_t) (b + 2 + 3 * i)] = i < p.n ? p.v[i] : 0.0f;
        s[(size_t) (b + 3 + 3 * i)] = i < p.n ? p.c[i] : 0.0f;
    }
}
inline EnvPts makeEnv (std::initializer_list<std::array<float, 3>> pts)
{
    EnvPts e; e.n = 0;
    for (auto& p : pts) if (e.n < kEnvPoints) { e.t[e.n] = p[0]; e.v[e.n] = p[1]; e.c[e.n] = p[2]; ++e.n; }
    return e;
}
inline EnvPts defaultEnv (int e)
{
    switch (e)
    {
        case eBurst:  return makeEnv ({ { 0, 0, 0 }, { 0.03f, 1, 0 }, { 1, 0, 0.6f } });
        case eTail:   return makeEnv ({ { 0, 0, 0 }, { 0.02f, 1, 0 }, { 1, 0, 0.6f } });
        default:      return makeEnv ({ { 0, 1, 0 }, { 1, 0, 0.5f } });
    }
}

// symbaalityypin 909-arvot kerrokseen (CORE, MOTION, STRIKE, AMP-decay; TONE, TILT ja DARKEN ovat lisäyksiä -> 0)
inline void hatTypeDefaults (LayerSnap& s, int type)
{
    using C = kdrum::RomCymbal;
    const auto r = C::resolved (type);
    s[iHatType] = (float) type;
    s[iHatTone] = 0; s[iHatTilt] = 0; s[iHatDarken] = 0; s[iHatTune] = 0;
    s[iHatPartials] = 0; s[iHatSplash] = 0; s[iHatGrit] = 0;   // WAVE säilyy tyypin vaihdossa
    s[iHatMetal] = (float) r.metal; s[iHatModes] = (float) r.modes; s[iHatBell] = (float) r.bell;
    s[iHatCore] = (float) r.coreDecay; s[iHatRomLen] = (float) r.romLen; s[iHatRomRate] = (float) r.romRate; s[iHatBits] = (float) r.bits;
    s[iHatShimmer] = (float) r.shimmer; s[iHatFm] = (float) r.fmShare; s[iHatSwing] = (float) r.swing; s[iHatBloom] = (float) r.bloom;
    s[iHatHit] = (float) r.hit; s[iHatClick] = (float) r.click; s[iHatAttack] = (float) r.attack;
    bool lin = false;
    s[iHatDecay] = (float) (1000.0 * C::defaultDecay (type, lin));
    s[iHatLinear] = lin ? 1.0f : 0.0f;
}
// kerroksen symbaaliparametrit -> RomCymbal-muoto
inline kdrum::RomCymbal::Shape hatShape (const LayerSnap& s)
{
    kdrum::RomCymbal::Shape h;
    h.type = std::clamp ((int) std::lround (s[iHatType]), 0, 3);
    h.tone = s[iHatTone]; h.tilt = s[iHatTilt]; h.seed = (uint32_t) std::lround (std::max (0.0f, s[iHatSeed]));
    h.metal = std::clamp (s[iHatMetal], 0.0f, 1.0f); h.modes = std::clamp ((int) std::lround (s[iHatModes]), 8, 1000);
    h.bell = std::clamp (s[iHatBell], 0.0f, 1.0f); h.darken = s[iHatDarken];
    h.coreDecay = std::clamp (s[iHatCore], 0.05f, 10.0f); h.romLen = std::clamp (s[iHatRomLen], 0.02f, 4.0f);
    h.romRate = std::clamp (s[iHatRomRate], 8000.0f, 48000.0f); h.bits = std::clamp (s[iHatBits], 2.0f, 16.0f);
    h.shimmer = std::clamp (s[iHatShimmer], 0.0f, 1.0f); h.fmShare = std::clamp (s[iHatFm], 0.0f, 1.0f);
    h.swing = std::clamp (s[iHatSwing], 0.0f, 1.0f); h.bloom = std::clamp (s[iHatBloom], 0.0f, 1.0f);
    h.hit = std::clamp (s[iHatHit], 0.0f, 1.0f); h.click = std::clamp (s[iHatClick], 0.0f, 1.0f); h.attack = std::clamp (s[iHatAttack], 0.0f, 20.0f);
    // jatko: 0 = tyypin oletus (vanhoissa tiloissa nämä ovat nollia)
    h.wave = std::clamp ((int) std::lround (s[iHatWave]), 0, 5);
    if (s[iHatPartials] != 0.0f) h.partials = std::clamp (kdrum::RomCymbal::typePartials (h.type) + 2.0 * (double) s[iHatPartials], 0.0, 2.0);
    if (s[iHatSplash] != 0.0f) h.splash = std::clamp (kdrum::RomCymbal::typeSplash (h.type) + 2.0 * (double) s[iHatSplash], 0.0, 2.0);
    if (s[iHatGrit] >= 0.5f) h.romFlat = 0.0;
    return h;
}
// ROMin tunniste: muuttuu vain, kun ROMiin vaikuttava säädin muuttuu (FNV-1a)
inline uint64_t hatKey (const LayerSnap& s)
{
    uint64_t h = 1469598103934665603ull;
    for (int i : { iHatType, iHatTone, iHatTilt, iHatSeed, iHatMetal, iHatModes, iHatBell, iHatDarken, iHatCore, iHatRomLen, iHatRomRate,
                   iHatBits, iHatShimmer, iHatFm, iHatSwing, iHatBloom, iHatHit, iHatClick, iHatAttack, iHatWave, iHatPartials, iHatSplash, iHatGrit })
    {
        uint32_t b; const float v = s[(size_t) i]; std::memcpy (&b, &v, 4);
        for (int k = 0; k < 4; ++k) { h ^= (b >> (8 * k)) & 0xffu; h *= 1099511628211ull; }
    }
    return h;
}
// vanhoissa tiloissa symbaalin indeksit ovat nollia
inline bool hatParamsValid (const LayerSnap& s) { return s[iHatRomRate] >= 8000.0f && s[iHatDecay] >= 10.0f; }

// bassorummun mallin lähtöarvot (kaikki KICK-säätimet; muut generaattorit ennallaan)
inline void kickModelDefaults (LayerSnap& s, int model)
{
    for (auto& d : descs()) if (isKickIdx (d.idx)) s[(size_t) d.idx] = d.def;
    s[iKModel] = (float) model;
    auto set = [&] (std::initializer_list<std::pair<int, float>> v) { for (auto& x : v) s[(size_t) x.first] = x.second; };
    using K = kdrum::Kick;
    switch (model)
    {
        case K::m909:   // nupit TUNE 7, DECAY 7 (mitattu Rob Royn 909-sarjasta)
            set ({ { iKTune, 49.4f }, { iKPitch, 29.4f }, { iKPitchT, (float) K::tr909PitchTime (7) }, { iKDecay, (float) K::tr909Decay (7) },
                   { iKShape, 0.15f }, { iKClick, 0.25f }, { iKClickLen, 1.3f }, { iKClickHz, 3000 }, { iKVelPitch, 0 },
                   { iKDriveType, K::dSoft }, { iKBodyDrive, 0.15f } }); break;
        case K::m808:
            // kalibroitu oikeaan 808:aan 4.12.2026: häntä 49,8 Hz; sävel ~140 Hz (3 ms) -> 66 (10 ms) -> 58 (20 ms) -> 52,4 (40 ms)
            set ({ { iKTune, 49.8f }, { iKPitch, 24 }, { iKPitchT, 2.5f }, { iKPitch2, 3 }, { iKPitch2T, 30 }, { iKFollow, 0 }, { iKDecay, 1200 }, { iKClick, 0.12f },
                   { iKClickLen, 1 }, { iKClickHz, 1500 }, { iKAttack, 0.5f } }); break;
        case K::mFm:
            set ({ { iKTune, 50 }, { iKPitch, 24 }, { iKPitchT, 12 }, { iKFmRatio, 1.5f }, { iKFmIndex, 3 }, { iKFmDecay, 25 },
                   { iKDecay, 450 }, { iKClick, 0 } }); break;
        case K::mMembrane:
            set ({ { iKTune, 60 }, { iKPitch, 5 }, { iKPitchT, 8 }, { iKFollow, 3 }, { iKModes, 0.45f }, { iKPort, 0.3f },
                   { iKDecay, 350 }, { iKClickType, K::cBeater }, { iKClick, 0.5f }, { iKClickLen, 4 }, { iKClickHz, 2500 }, { iKCurve, -0.2f } }); break;
        case K::mNes:
            set ({ { iKTune, 55 }, { iKPitch, 30 }, { iKPitchT, 25 }, { iKDecay, 300 }, { iKClick, 0 }, { iKAttack, 0 }, { iKVelPitch, 0 } }); break;
        case K::mGb:
            set ({ { iKTune, 55 }, { iKPitch, 30 }, { iKPitchT, 25 }, { iKWave, 1 }, { iKDecay, 350 }, { iKClick, 0 }, { iKAttack, 0 }, { iKVelPitch, 0 } }); break;
        case K::mHard:
            set ({ { iKTune, 50 }, { iKPitch, 30 }, { iKPitchT, 8 }, { iKPitch2, 5 }, { iKPitch2T, 120 }, { iKShape, 0.2f },
                   { iKDriveType, K::dFold }, { iKBodyDrive, 0.55f }, { iKOutDrive, 0.3f }, { iKDecay, 500 }, { iKCurve, 0.5f },
                   { iKHold, 20 }, { iKClickType, K::cImpulse }, { iKClick, 0.3f }, { iKLp, 9000 } }); break;
        default:
            set ({ { iKTune, 50 }, { iKPitch, 24 }, { iKPitchT, 15 }, { iKClick, 0.25f }, { iKClickLen, 1.5f }, { iKClickHz, 4000 }, { iKDecay, 450 } }); break;
    }
}
inline bool kickParamsValid (const LayerSnap& s) { return s[iKTune] >= 20.0f && s[iKDecay] >= 10.0f; }
// kerros -> kdrum::Kick-parametrit (velocity ja tempo mukana)
inline kdrum::Kick::Params kickParams (const LayerSnap& s, float vel, double bpm)
{
    kdrum::Kick::Params p;
    p.model = std::clamp ((int) std::lround (s[iKModel]), 0, kdrum::Kick::mModelCount - 1);
    p.tune = s[iKTune]; p.snap = s[iKSnap] > 0.5f; p.phase = s[iKPhase];
    const float v = std::clamp (vel, 0.0f, 1.0f);
    p.pitch = s[iKPitch] * (1.0f - s[iKVelPitch] * (1.0f - v)); p.pitchTime = s[iKPitchT];
    p.pitch2 = s[iKPitch2]; p.pitch2Time = s[iKPitch2T]; p.follow = s[iKFollow];
    p.shape = s[iKShape]; p.fmRatio = s[iKFmRatio]; p.fmIndex = s[iKFmIndex]; p.fmDecay = s[iKFmDecay];
    p.modes = s[iKModes]; p.port = s[iKPort]; p.chipWave = (int) std::lround (s[iKWave]);
    p.attack = s[iKAttack]; p.hold = s[iKHold]; p.curve = s[iKCurve];
    p.decay = s[iKDecayUnit] > 0.5f ? s[iKDecaySteps] * 60000.0 / (4.0 * std::clamp (bpm, 30.0, 300.0)) : s[iKDecay];
    p.clickType = (int) std::lround (s[iKClickType]); p.click = s[iKClick] * (1.0f - s[iKVelClick] * (1.0f - v));
    p.clickLen = s[iKClickLen]; p.clickHz = s[iKClickHz]; p.tickDrop = s[iKTickDrop]; p.clickOffset = s[iKClickOffset];
    p.knock = s[iKKnock]; p.knockHz = s[iKKnockHz]; p.knockDecay = s[iKKnockDecay];
    p.sub = s[iKSub]; p.subDecay = s[iKSubDecay];
    p.driveType = (int) std::lround (s[iKDriveType]); p.bodyDrive = s[iKBodyDrive]; p.outDrive = s[iKOutDrive];
    p.lp = s[iKLp]; p.hp = s[iKHp];
    p.rumble = s[iKRumble]; p.rumbleSize = s[iKRumbleSize]; p.rumbleLp = s[iKRumbleLp]; p.rumbleDuck = s[iKRumbleDuck];
    return p;
}

// virveli: kerroksen parametrit -> kdrum::Snare (vanhoissa tiloissa virvelin arvot ovat nollia)
inline bool snareParamsValid (const LayerSnap& s) { return s[iSnTune] >= 40.0f && s[iSnRate] >= 1000.0f; }
inline kdrum::Snare::Params snareParams (const LayerSnap& s, float vel)
{
    kdrum::Snare::Params p;
    p.tune = s[iSnTune]; p.semis = s[iSnSemi]; p.pitchAmt = s[iSnPitch]; p.pitchMs = s[iSnPitchT]; p.position = s[iSnPos]; p.rim = s[iSnRim];
    p.body = s[iSnBody]; p.bodyMs = s[iSnBodyDecay]; p.overtones = s[iSnOvertones]; p.snap = s[iSnSnap];
    p.wire = s[iSnWire]; p.wireMs = s[iSnWireDecay]; p.wireHz = s[iSnWireHz]; p.wireTone = s[iSnWireTone];
    p.rattle = s[iSnRattle]; p.thresh = s[iSnThresh]; p.buzz = s[iSnBuzz];
    p.bursts = std::clamp ((int) std::lround (s[iSnBursts]), 1, 4); p.burstMs = s[iSnBurstMs];
    p.bits = s[iSnBits]; p.romRate = s[iSnRate];
    p.drive = s[iSnDrive]; p.hp = s[iSnHp]; p.lp = s[iSnLp]; p.width = s[iSnWidth]; p.velWire = s[iSnVelWire];
    p.wireDamp = s[iSnWireDamp]; p.holdMs = s[iSnHold]; p.tone2 = s[iSnTone2]; p.wireDampLo = s[iSnDampLo] > 0.5f ? 1500.0 : 700.0;
    p.vel = vel;
    if (const float gf = std::clamp (s[iSnGhost], 0.0f, 1.0f); gf > 0.0f)   // haamuvaste: hiljainen = lyhyempi, pehmeämpi, tummempi
    {
        const double q = 1.0 - gf * (1.0 - std::clamp (vel, 0.0f, 1.0f));
        p.snap *= q * q; p.wireMs *= 0.4 + 0.6 * q; p.bodyMs *= 0.6 + 0.4 * q; p.wireHz *= 0.75 + 0.25 * q;
    }
    return p;
}
// virvelin oletusarvot kerrokseen (generaattorin vaihto vanhassa tilassa)
inline void snareDefaults (LayerSnap& s) { for (auto& d : descs()) if (isSnareIdx (d.idx)) s[(size_t) d.idx] = d.def; }
// oheisrummut: mallin oletukset kerrokseen ja kerros -> kdrum::Perc
inline bool percParamsValid (const LayerSnap& s) { return s[iPcTune] >= 20.0f && s[iPcDecay] >= 5.0f; }
inline void percModelDefaults (LayerSnap& s, int model)
{
    for (auto& d : descs()) if (isPercIdx (d.idx)) s[(size_t) d.idx] = d.def;
    const auto& D = kdrum::Perc::def (model);
    s[iPcModel] = (float) model; s[iPcTune] = (float) D.tune; s[iPcDecay] = (float) D.decayMs; s[iPcHard] = (float) D.hard;
    s[iPcNoise] = (float) D.noise; s[iPcNoiseHz] = (float) D.noiseHz; s[iPcNoiseT] = (float) D.noiseMs; s[iPcPitch] = (float) D.pitch; s[iPcPitchT] = (float) D.pitchMs;
}
inline kdrum::Perc::Params percParams (const LayerSnap& s, float vel)
{
    kdrum::Perc::Params p;
    auto P = [&] (int i) { return (double) s[(size_t) i]; };
    p.model = std::clamp ((int) std::lround (P (iPcModel)), 0, kdrum::Perc::mCount - 1);
    p.tune = P (iPcTune); p.decayMs = P (iPcDecay); p.tone = P (iPcTone); p.spread = P (iPcSpread); p.damp = P (iPcDamp);
    p.hard = P (iPcHard); p.strike = P (iPcStrike); p.pitch = P (iPcPitch); p.pitchMs = P (iPcPitchT);
    p.noise = P (iPcNoise); p.noiseHz = P (iPcNoiseHz); p.noiseMs = P (iPcNoiseT);
    p.roll = std::clamp ((int) std::lround (P (iPcRoll)), 0, 4); p.rollMs = P (iPcRollMs);
    p.life = P (iPcLife); p.width = P (iPcWidth); p.drive = P (iPcDrive); p.hp = P (iPcHp); p.lp = P (iPcLp);
    p.velLevel = P (iPcVelLevel); p.velTone = P (iPcVelTone); p.vel = vel;
    p.material = P (iPcMaterial);
    p.metal = P (iPcMetal);
    return p;
}
// oletuskerros generaattorille
inline LayerSnap defaultLayer (int gen = gClap)
{
    LayerSnap s {};
    for (auto& d : descs()) if (d.idx >= 0) s[(size_t) d.idx] = d.def;
    s[iGen] = (float) gen;
    hatTypeDefaults (s, 1);
    kickModelDefaults (s, kdrum::Kick::m909);
    percModelDefaults (s, kdrum::Perc::mKlop);
    for (int e = 0; e < kNumEnvs; ++e) envTo (s, e, defaultEnv (e));
    for (int b = 0; b < kMaxBursts; ++b) { s[(size_t) (iBarT + b)] = 0.0f; s[(size_t) (iBarL + b)] = 1.0f; }
    return s;
}
inline LayerSnap emptyLayer() { auto s = defaultLayer (gClap); s[iGen] = gOff; return s; }
} // namespace pum

// MIXER-MODUULI: padin efektien ja mikserin indeksit ja oletukset
#include "Mixer.h"
namespace pum
{
static_assert (kPadFloats == 48 && pFxLast < kPadFloats && pGroup < kPadFloats, "padin efektit eivät mahdu");
inline Kit::Kit()
{
    for (auto& pd : pad)
    {
        float p[kPadFloats] {}; padFxDefaults (p);
        for (int i = pFxFirst; i <= pFxLast; ++i) pd.p[(size_t) i].store (p[i]);
    }
    float m[kMixFloats]; mixDefaults (m);
    for (int i = 0; i < kMixFloats; ++i) mix[(size_t) i].store (m[i]);
}
} // namespace pum

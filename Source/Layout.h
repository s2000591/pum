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
#include "Drums.h"

namespace pum
{
constexpr int kPads = 16, kLayers = 4, kLayerFloats = 384, kPadFloats = 16, kSteps = 16;
constexpr int kMaxClappers = 8, kMaxBursts = 8, kEnvPoints = kdrum::kBpMax, kNumEnvs = 3;
constexpr int kFirstNote = 36; // C1 = pad 1

enum Generator { gOff = 0, gClap = 1, gHat = 2, gCount };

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
    iLifeTime = 96, iLifeTone, iLifeLevel, iLifeBurst, iVelLevel, iVelTone,
    // symbaali (kdrum::RomCymbal) 102..127
    iHatType = 102, iHatTone, iHatTilt, iHatSeed, iHatDecay, iHatLinear, iHatHp, iHatLp,
    iHatMetal = 110, iHatModes, iHatBell, iHatDarken, iHatCore, iHatRomLen, iHatRomRate, iHatBits,
    iHatShimmer = 118, iHatFm, iHatSwing, iHatBloom,
    iHatHit = 122, iHatClick, iHatAttack,
    iHatVelLevel = 125, iHatVelDecay, iHatJitter, iHatTune,
    iHatFirst = iHatType, iHatLast = iHatTune,
    // verhot: 3 kpl, kukin [määrä, 16 × (aika, taso, käyrä)]
    iEnvBase = 160, kEnvStride = 1 + 3 * kEnvPoints,
    // purskepylväät: 8 aikasiirtoa (ms) + 8 tasokerrointa
    iBarT = 310, iBarL = 318,
};
enum EnvId { eBurst = 0, eTail = 1, eFilter = 2 };
constexpr int envIdx (int e) { return iEnvBase + e * kEnvStride; }
static_assert (envIdx (kNumEnvs) <= iBarT, "verhot eivät mahdu");
static_assert (iBarL + kMaxBursts <= kLayerFloats, "pylväät eivät mahdu");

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
enum Unit { uPlain, uMs, uHz, uDb, uPct, uSemi, uOct, uInt, uChoice, uRatio, uSec, uDbOct };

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

inline const char* const* noiseNames()
{
    static const char* n[] = { "WHITE", "PINK", "BROWN", "VELVET", "CRACKLE", "METAL", "NES LONG", "NES SHORT" };
    return n;
}
constexpr int kNoiseTypes = 8;
inline const char* const* bodyNames()
{
    static const char* n[] = { "CLEAN BP", "SEM BP", "POLIVOKS BP", "MS-20 HP", "WASP BP", "STEINER BP", "SERGE BP",
                               "Z VOWEL", "Z PHASER", "Z COMB BELL", "Z PHONE AIR", "Z FAT", "Z DROPLET",
                               "Z METAL BELL", "Z DISSONANT", "Z HARM COMB", "Z RAZOR", "Z RADIO" };
    return n;
}
constexpr int kBodyTypes = 18, kBodyFirstZ = 7;
inline const char* const* driveNames()
{
    static const char* n[] = { "OFF", "RAT", "OVERDRIVE", "FUZZ", "FOLD", "CRUSH", "TS808", "BIG MUFF", "DS-1",
                               "DIST+", "FUZZ FACE", "OCTAVIA", "HM-2", "KLON" };
    return n;
}
constexpr int kDriveTypes = 14;
inline const char* const* threshNames() { static const char* n[] = { "TIME", "THRESHOLD" }; return n; }
inline const char* const* genNames() { static const char* n[] = { "OFF", "CLAP", "CYMBAL" }; return n; }
inline const char* const* cymbalNames() { static const char* n[] = { "909 CLOSED", "909 OPEN", "909 CRASH", "909 RIDE" }; return n; }
inline const char* const* expLin() { static const char* n[] = { "EXP", "LINEAR" }; return n; }
// kuuluuko parametri generaattorille (editorin rivit, satunnaistus, variaatiot)
inline bool isHatIdx (int idx) { return idx >= iHatFirst && idx <= iHatLast; }
inline bool descForGen (int idx, int gen) { return idx < iNoiseA || (gen == gHat ? isHatIdx (idx) : ! isHatIdx (idx)); }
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
        { iTilt, "BURSTS", "LEVEL TILT", -1, 1, 0, 0, uPct, -0.6f, 0.4f, nullptr, 0, "Purskeiden tasot hiljenevät (-) tai voimistuvat (+)." },
        { iBurstLen, "BURSTS", "LENGTH", 2, 80, 12, 15, uMs, 6, 25, nullptr, 0, "Yhden purskeen pituus (muoto piirretään BURST-verhoon)." },
        { iLenSkew, "BURSTS", "LEN SKEW", -0.5f, 0.5f, 0, 0, uPct, -0.25f, 0.3f, nullptr, 0, "Myöhemmät purskeet lyhenevät (-) tai pitenevät (+)." },
        { iBurstShift, "BURSTS", "TONE SHIFT", -4, 4, 0, 0, uSemi, -1.5f, 1.5f, nullptr, 0, "Jokainen purske hieman eri sävyinen: kämmenresonanssin siirto purskeittain." },
        { iThreshMode, "BURSTS", "TRIGGER", 0, 1, 0, 0, uChoice, 0, 1, threshNames(), 2, "TIME = purskeet välin mukaan. THRESHOLD = seuraava purske laukeaa, kun edellinen on laskenut kynnykseen (Doepfer A-143-1 -henkinen ketju)." },
        { iThreshold, "BURSTS", "THRESHOLD", 0.02f, 0.9f, 0.15f, 0, uPct, 0.05f, 0.4f, nullptr, 0, "THRESHOLD-tilan kynnys." },
        // FILTER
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
        { iTone, "FILTER", "TONE", -2, 2, 0, 0, uOct, -0.7f, 0.7f, nullptr, 0, "Siirtää koko ketjua (kämmen, runko, suotimet, häntä) oktaaveina." },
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
        { iHatRomLen, "CORE", "ROM LEN", 0.02f, 2, 0.519f, 0.3f, uSec, 0.1f, 1.2f, nullptr, 0, "ROMin pituus sekunteina: ääni katkeaa tähän, vaikka VCA olisi pidempi (909: suljettu 260 ms, avoin 519 ms, crash ja ride 32 K näytettä)." },
        { iHatRomRate, "CORE", "ROM RATE", 8000, 48000, 31570, 25000, uHz, 22000, 40000, nullptr, 0, "ROMin näytetaajuus. Ilman jälkisuodinta sen puolikkaan yli peilautuu 'heleys' (909: hatit 31,6 kHz, crash 33,7 kHz, ride 38,6 kHz)." },
        { iHatBits, "CORE", "BITS", 2, 16, 6, 0, uInt, 5, 8, nullptr, 0, "ROMin bittisyys (909: 6). Vähemmän = rakeisempi." },
        // MOTION
        { iHatShimmer, "MOTION", "SHIMMER", 0, 1, 0.5f, 0, uPct, 0.2f, 0.7f, nullptr, 0, "Osasävelten nopea huojunta: elävä pinta." },
        { iHatFm, "MOTION", "FM SHARE", 0, 1, 0.1f, 0, uPct, 0, 1, nullptr, 0, "Huojunnasta taajuusvaellusta (100 %) vai pelkkää tason aaltoilua (0 %)." },
        { iHatSwing, "MOTION", "SWING", 0, 1, 0.15f, 0, uPct, 0, 0.6f, nullptr, 0, "Heilahdus: kaistat aaltoilevat hitaasti iskun jälkeen (symbaalin keinunta)." },
        { iHatBloom, "MOTION", "BLOOM", 0, 1, 0.3f, 0, uPct, 0, 0.6f, nullptr, 0, "Diskantit nousevat hetken iskun jälkeen: energia siirtyy ylös." },
        // STRIKE
        { iHatHit, "STRIKE", "HIT", 0, 1, 0.2f, 0, uPct, 0, 0.6f, nullptr, 0, "Matala-keskialueen jysähdys iskun hetkellä." },
        { iHatClick, "STRIKE", "CLICK", 0, 1, 0.05f, 0, uPct, 0, 0.3f, nullptr, 0, "Kapulan napsahdus." },
        { iHatAttack, "STRIKE", "ATTACK", 0, 20, 2.5f, 3, uMs, 0, 5, nullptr, 0, "Nousuaika: pehmentää alun. Liian jyrkkä alku kuulostaa säröltä." },
        // AMP
        { iHatDecay, "AMP", "DECAY", 10, 10000, 2250, 400, uMs, 60, 3000, nullptr, 0, "VCA:n decay (EXP: aika -60 dB:iin, LINEAR: aika nollaan). 909:n decay-nuppi 0 / 2 / 4 / 6 / 8 / 10 = suljettu 80 / 160 / 250 / 350 / 400 / 400 ms, avoin 0,8 / 1,3 / 2 / 2,5 / 6 / 10 s." },
        { iHatLinear, "AMP", "DECAY SHAPE", 0, 1, 0, 0, uChoice, 0, 1, expLin(), 2, "EXP = hatit, LINEAR = 909:n crash ja ride (hidas alku, kiihtyvä loppu)." },
        { iHatHp, "AMP", "HP FREQ", 20, 4000, 300, 400, uHz, 150, 1000, nullptr, 0, "Ylipäästö lähdössä." },
        { iHatLp, "AMP", "LP FREQ", 1000, 20000, 20000, 8000, uHz, 8000, 20000, nullptr, 0, "Alipäästö lähdössä (20 kHz = pois)." },
        { iHatVelLevel, "AMP", "VEL > LEVEL", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        { iHatVelDecay, "AMP", "VEL > DECAY", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Hiljaisempi isku = lyhyempi decay." },
        { iHatJitter, "AMP", "LEVEL JITTER", 0, 6, 0, 0, uDb, 0, 1.5f, nullptr, 0, "Joka iskussa pieni tasoero." },
    };
    return d;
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
    std::array<PadData, kPads> pad;
    // sekvensseri: 0 = tyhjä, 1 = isku, 2 = aksentti
    std::array<std::array<std::atomic<uint8_t>, kSteps>, kPads> seq {};
    std::atomic<float> bpm { 120.0f }, swing { 0.0f };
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
    h.coreDecay = std::clamp (s[iHatCore], 0.05f, 10.0f); h.romLen = std::clamp (s[iHatRomLen], 0.02f, 2.0f);
    h.romRate = std::clamp (s[iHatRomRate], 8000.0f, 48000.0f); h.bits = std::clamp (s[iHatBits], 2.0f, 16.0f);
    h.shimmer = std::clamp (s[iHatShimmer], 0.0f, 1.0f); h.fmShare = std::clamp (s[iHatFm], 0.0f, 1.0f);
    h.swing = std::clamp (s[iHatSwing], 0.0f, 1.0f); h.bloom = std::clamp (s[iHatBloom], 0.0f, 1.0f);
    h.hit = std::clamp (s[iHatHit], 0.0f, 1.0f); h.click = std::clamp (s[iHatClick], 0.0f, 1.0f); h.attack = std::clamp (s[iHatAttack], 0.0f, 20.0f);
    return h;
}
// ROMin tunniste: muuttuu vain, kun ROMiin vaikuttava säädin muuttuu (FNV-1a)
inline uint64_t hatKey (const LayerSnap& s)
{
    uint64_t h = 1469598103934665603ull;
    for (int i : { iHatType, iHatTone, iHatTilt, iHatSeed, iHatMetal, iHatModes, iHatBell, iHatDarken, iHatCore, iHatRomLen, iHatRomRate,
                   iHatBits, iHatShimmer, iHatFm, iHatSwing, iHatBloom, iHatHit, iHatClick, iHatAttack })
    {
        uint32_t b; const float v = s[(size_t) i]; std::memcpy (&b, &v, 4);
        for (int k = 0; k < 4; ++k) { h ^= (b >> (8 * k)) & 0xffu; h *= 1099511628211ull; }
    }
    return h;
}
// vanhoissa tiloissa symbaalin indeksit ovat nollia
inline bool hatParamsValid (const LayerSnap& s) { return s[iHatRomRate] >= 8000.0f && s[iHatDecay] >= 10.0f; }

// oletuskerros generaattorille
inline LayerSnap defaultLayer (int gen = gClap)
{
    LayerSnap s {};
    for (auto& d : descs()) if (d.idx >= 0) s[(size_t) d.idx] = d.def;
    s[iGen] = (float) gen;
    hatTypeDefaults (s, 1);
    for (int e = 0; e < kNumEnvs; ++e) envTo (s, e, defaultEnv (e));
    for (int b = 0; b < kMaxBursts; ++b) { s[(size_t) (iBarT + b)] = 0.0f; s[(size_t) (iBarL + b)] = 1.0f; }
    return s;
}
inline LayerSnap emptyLayer() { auto s = defaultLayer (gClap); s[iGen] = gOff; return s; }
} // namespace pum

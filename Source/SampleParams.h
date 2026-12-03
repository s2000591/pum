// SAMPLER-MODUULI: SAMPLE-generaattorin parametrit (kerroksen liukulukutaulukon indeksit 384..)
// Layout.h ottaa tämän mukaan Desc-määrittelyn jälkeen. Katso docs/SAMPLERI.md (Toteutettu) ja SampleGen.h.
#pragma once
#include <cmath>
#include <deque>
#include <string>
#include <vector>

namespace pum
{
enum SampleIdx
{
    iSmId = 384,                                                           // samplen tunniste (SampleBank), 0 = ei samplea
    iSmStart, iSmEnd, iSmFadeIn, iSmFadeOut, iSmReverse, iSmNorm,
    iSmTune, iSmFine, iSmPEnv, iSmPEnvT,
    iSmAttack, iSmHold, iSmDecay, iSmCurve, iSmVelLevel,
    iSmSplit, iSmSplitMs, iSmXfade, iSmHitDb, iSmBodyDb, iSmHitTune, iSmHitOff, iSmListen,
    iSmFilter, iSmCutoff, iSmReso, iSmFEnv, iSmFEnvT, iSmVelCut,
    iSmDrive, iSmDriveAmt, iSmBits, iSmRate,
    iSmFirst = iSmId, iSmLast = iSmRate,
};

// jatko (v0.10.0): laatukytkin, jakotapa ja iskun ja rungon ketjut. Taulukko kasvoi 448 -> 512; vanhat kitit saavat
// oletukset (neutraali ketju, NORMAL-interpolointi), joten ne soivat kuten ennen.
constexpr int kChainN = 13;   // ketjun parametrit järjestyksessä: ks. ChainK
enum ChainK { cLowHz = 0, cLow, cMidHz, cMid, cMidQ, cHighHz, cHigh, cThr, cRatio, cAtk, cRel, cMakeup, cClip };
enum SampleIdx2
{
    iSmInterp = 448, iSmSplitMode, iSmXover,
    iSmHitCh, iSmBodyCh = iSmHitCh + kChainN,
    iSm2First = iSmInterp, iSm2Last = iSmBodyCh + kChainN - 1,
};

inline bool isSampleIdx (int idx) { return (idx >= iSmFirst && idx <= iSmLast) || (idx >= iSm2First && idx <= iSm2Last); }

inline const char* const* smFilterNames() { static const char* n[] = { "OFF", "LOW PASS", "HIGH PASS", "BAND PASS" }; return n; }
inline const char* const* smDriveNames() { static const char* n[] = { "OFF", "SOFT", "HARD CLIP", "FOLD" }; return n; }
inline const char* const* smListenNames() { static const char* n[] = { "BOTH", "HIT ONLY", "BODY ONLY" }; return n; }
inline const char* const* smOffOn() { static const char* n[] = { "OFF", "ON" }; return n; }
inline const char* const* smInterpNames() { static const char* n[] = { "NORMAL", "HQ", "VINTAGE" }; return n; }
inline const char* const* smSplitModeNames() { static const char* n[] = { "TIME", "FREQ" }; return n; }

// iskun tai rungon ketjun rivit (osio "HIT CHAIN" / "BODY CHAIN")
inline void addChainDescs (std::vector<Desc>& d, int base, const char* sec, const char* who)
{
    static std::deque<std::string> tips;   // tekstit pysyvät paikallaan (deque ei siirrä alkioita)
    auto T = [&] (const std::string& t) { tips.push_back (t); return tips.back().c_str(); };
    const std::string w (who);
    d.push_back ({ base + cLowHz, sec, "LOW FREQ", 20, 1000, 100, 150, uHz, 60, 250, nullptr, 0, T ("Matalan hyllysuotimen taajuus (" + w + ").") });
    d.push_back ({ base + cLow, sec, "LOW", -18, 18, 0, 0, uDb, -4, 4, nullptr, 0, T ("Matalan hyllyn korostus tai vaimennus (" + w + ").") });
    d.push_back ({ base + cMidHz, sec, "MID FREQ", 40, 16000, 1000, 1000, uHz, 200, 5000, nullptr, 0, T ("Keskikaistan taajuus (" + w + ").") });
    d.push_back ({ base + cMid, sec, "MID", -18, 18, 0, 0, uDb, -4, 4, nullptr, 0, T ("Keskikaistan korostus tai vaimennus (" + w + ").") });
    d.push_back ({ base + cMidQ, sec, "MID Q", 0.3f, 10, 1, 1.5f, uPlain, 0.7f, 2, nullptr, 0, T ("Keskikaistan leveys: pieni = leveä, suuri = kapea (resonanssien poisto).") });
    d.push_back ({ base + cHighHz, sec, "HIGH FREQ", 1000, 18000, 6000, 5000, uHz, 3000, 10000, nullptr, 0, T ("Korkean hyllysuotimen taajuus (" + w + ").") });
    d.push_back ({ base + cHigh, sec, "HIGH", -18, 18, 0, 0, uDb, -4, 4, nullptr, 0, T ("Korkean hyllyn korostus tai vaimennus (" + w + ").") });
    d.push_back ({ base + cThr, sec, "THRESHOLD", -48, 0, 0, -12, uDb, -24, -6, nullptr, 0, T ("Kompressorin kynnys (" + w + "). 0 dB tai RATIO 1 = pois.") });
    d.push_back ({ base + cRatio, sec, "RATIO", 1, 20, 1, 4, uPlain, 1, 6, nullptr, 0, T ("Kompressorin suhde (1 = pois, 20 = lähes limitteri).") });
    d.push_back ({ base + cAtk, sec, "ATTACK", 0.05f, 100, 2, 10, uMs, 0.5f, 20, nullptr, 0, T ("Kompressorin attack. Pitkä päästää iskun alun läpi.") });
    d.push_back ({ base + cRel, sec, "RELEASE", 5, 2000, 100, 150, uMs, 30, 300, nullptr, 0, T ("Kompressorin palautuminen.") });
    d.push_back ({ base + cMakeup, sec, "MAKEUP", -12, 24, 0, 0, uDb, 0, 6, nullptr, 0, T ("Tasonkorjaus kompressorin jälkeen (" + w + ").") });
    d.push_back ({ base + cClip, sec, "CLIP", 0, 24, 0, 0, uDb, 0, 6, nullptr, 0, T ("Clipperin ajo (0 = pois). Katto 0 dBFS: lisää tiheyttä ja tasoa, leikkaa huiput.") });
}

// SAMPLE-generaattorin rivit (descs() liittää nämä listansa loppuun)
inline const std::vector<Desc>& sampleDescs()
{
    static std::vector<Desc> d {
        // SAMPLE
        { iSmStart, "SAMPLE", "START", 0, 1, 0, 0, uPct, 0, 0.2f, nullptr, 0, "Alkukohta (osuus samplesta). Vedä myös kuvasta." },
        { iSmEnd, "SAMPLE", "END", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Loppukohta (osuus samplesta)." },
        { iSmFadeIn, "SAMPLE", "FADE IN", 0, 100, 0, 10, uMs, 0, 2, nullptr, 0, "Alun häivytys (napsun poisto, kun alkua siirretään)." },
        { iSmFadeOut, "SAMPLE", "FADE OUT", 0, 500, 2, 40, uMs, 1, 30, nullptr, 0, "Lopun häivytys ennen loppukohtaa." },
        { iSmReverse, "SAMPLE", "REVERSE", 0, 1, 0, 0, uChoice, 0, 0, smOffOn(), 2, "Takaperin (alue luetaan lopusta alkuun)." },
        { iSmNorm, "SAMPLE", "NORMALIZE", 0, 1, 0, 0, uChoice, 0, 0, smOffOn(), 2, "Huippu 0 dB:iin (samplen analyysistä)." },
        // PITCH
        { iSmTune, "PITCH", "TUNE", -48, 48, 0, 0, uSemi, -12, 12, nullptr, 0, "Sävel puolisävelinä (pituus muuttuu kuten levyllä). Perussävel näkyy samplepaneelissa." },
        { iSmFine, "PITCH", "FINE", -100, 100, 0, 0, uPlain, -50, 50, nullptr, 0, "Hienoviritys sentteinä." },
        { iSmPEnv, "PITCH", "P.ENV", -48, 48, 0, 0, uSemi, 0, 24, nullptr, 0, "Sävelverho: isku alkaa näin monta puolisäveltä ylempää (tai alempaa) ja liukuu sävelelle." },
        { iSmPEnvT, "PITCH", "P.ENV TIME", 1, 1000, 40, 60, uMs, 10, 150, nullptr, 0, "Sävelverhon pituus." },
        { iSmInterp, "PITCH", "QUALITY", 0, 2, 0, 0, uChoice, 0, 0, smInterpNames(), 3, "Interpolointi: NORMAL (Hermite), HQ (sinc, estää laskostumisen ylös viritettäessä, raskaampi), VINTAGE (näytteen toisto, SP-1200 / Amiga -laskostuminen)." },
        // AMP
        { iSmAttack, "AMP", "ATTACK", 0, 200, 0, 20, uMs, 0, 5, nullptr, 0, "Nousuaika." },
        { iSmHold, "AMP", "HOLD", 0, 2000, 0, 150, uMs, 0, 200, nullptr, 0, "Pito ennen decayta." },
        { iSmDecay, "AMP", "DECAY", 0, 10000, 0, 500, uMs, 0, 1500, nullptr, 0, "Decay nollaan. 0 = ei decayta: sample soi loppuun." },
        { iSmCurve, "AMP", "CURVE", -1, 1, 0, 0, uPlain, -0.6f, 0.6f, nullptr, 0, "Decayn muoto: - = putoaa heti, + = pysyy pitkään ja putoaa lopussa." },
        { iSmVelLevel, "AMP", "VEL > LEVEL", 0, 1, 0.6f, 0, uPct, 0.3f, 1, nullptr, 0, "Velocityn vaikutus tasoon." },
        // SPLIT
        { iSmSplit, "SPLIT", "HIT / BODY", 0, 1, 0, 0, uChoice, 0, 0, smOffOn(), 2, "Iskun ja rungon jako. Kummallakin oma taso ja oma ketju (HIT CHAIN, BODY CHAIN)." },
        { iSmSplitMode, "SPLIT", "MODE", 0, 1, 0, 0, uChoice, 0, 0, smSplitModeNames(), 2, "TIME: isku jakokohtaan asti, runko siitä eteenpäin (iskulla oma sävel ja ajoitus). FREQ: jakotaajuuden yläpuoli = isku, alapuoli = runko." },
        { iSmSplitMs, "SPLIT", "SPLIT AT", 0.5f, 300, 10, 30, uMs, 2, 40, nullptr, 0, "Jakokohta alueen alusta. AUTO-nappi ehdottaa transientin loppua. Vedä myös kuvasta." },
        { iSmXfade, "SPLIT", "CROSSFADE", 0.1f, 50, 2, 8, uMs, 0.5f, 6, nullptr, 0, "Ristihäivytyksen pituus jakokohdassa." },
        { iSmHitDb, "SPLIT", "HIT LEVEL", -60, 12, 0, 0, uDb, -12, 6, nullptr, 0, "Iskun taso." },
        { iSmBodyDb, "SPLIT", "BODY LEVEL", -60, 12, 0, 0, uDb, -12, 6, nullptr, 0, "Rungon taso." },
        { iSmHitTune, "SPLIT", "HIT TUNE", -24, 24, 0, 0, uSemi, -7, 7, nullptr, 0, "Iskun sävel rungosta riippumatta (klikin viritys)." },
        { iSmHitOff, "SPLIT", "HIT OFFSET", -20, 20, 0, 0, uMs, -3, 3, nullptr, 0, "Iskun ajoitus: + = isku myöhemmin, - = runko myöhemmin." },
        { iSmXover, "SPLIT", "CROSSOVER", 40, 12000, 2000, 1000, uHz, 150, 5000, nullptr, 0, "FREQ-jaon jakotaajuus (Linkwitz-Riley, summa tasainen)." },
        { iSmListen, "SPLIT", "LISTEN", 0, 2, 0, 0, uChoice, 0, 0, smListenNames(), 3, "Kuuntele vain iskua tai vain runkoa." },
        // FILTER
        { iSmFilter, "FILTER", "TYPE", 0, 3, 0, 0, uChoice, 0, 0, smFilterNames(), 4, "Suotimen tyyppi." },
        { iSmCutoff, "FILTER", "CUTOFF", 20, 20000, 8000, 1000, uHz, 300, 12000, nullptr, 0, "Rajataajuus." },
        { iSmReso, "FILTER", "RESONANCE", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Resonanssi." },
        { iSmFEnv, "FILTER", "F.ENV", -6, 6, 0, 0, uOct, 0, 3, nullptr, 0, "Suodinverho oktaaveina: isku alkaa näin paljon ylempää (tai alempaa)." },
        { iSmFEnvT, "FILTER", "F.ENV TIME", 1, 2000, 80, 100, uMs, 20, 300, nullptr, 0, "Suodinverhon pituus." },
        { iSmVelCut, "FILTER", "VEL > CUTOFF", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Hiljaisempi isku = tummempi (enintään 3 oktaavia)." },
        // DRIVE, LO-FI
        { iSmDrive, "DRIVE", "TYPE", 0, 3, 0, 0, uChoice, 0, 0, smDriveNames(), 4, "Särö: SOFT (tanh), HARD CLIP (psy- ja techno-kickit), FOLD (metallinen)." },
        { iSmDriveAmt, "DRIVE", "AMOUNT", 0, 1, 0.3f, 0, uPct, 0.1f, 0.7f, nullptr, 0, "Särön määrä." },
        { iSmBits, "LO-FI", "BITS", 2, 16, 16, 0, uInt, 8, 16, nullptr, 0, "Bittisyys (16 = pois)." },
        { iSmRate, "LO-FI", "RATE", 1000, 48000, 48000, 16000, uHz, 12000, 48000, nullptr, 0, "Näytetaajuus ilman suodinta (48 kHz = pois)." },
    };
    static const bool chains = [] { addChainDescs (d, iSmHitCh, "HIT CHAIN", "isku"); addChainDescs (d, iSmBodyCh, "BODY CHAIN", "runko"); return true; }();
    (void) chains;
    return d;
}

// Lo-fi-konehahmot (samplepaneelin LO-FI-valikko): näytetaajuus mitatusta kaistan ylärajasta (noin 2,1 x raja;
// docs/SAMPLEPAKETIT.md). Kaista on mitattu, bitit eivät: ne ovat aikakauden tyypillinen arvaus, paitsi TR-707,
// jonka ROM on 6-bittinen. RATE ilman suodinta antaa ROMin peilitaajuudet, kuten alkuperäisissä koneissa.
struct MachineChar { const char* name; const char* shortName; float rate, bits; };
inline const std::vector<MachineChar>& machineChars()
{
    static const std::vector<MachineChar> m = {
        { "OFF", "OFF", 48000, 16 },
        { "KAWAI R-50E (10 kHz)", "R-50E", 21000, 8 },
        { "ALESIS HR-16B (12.7 kHz)", "HR-16B", 26700, 12 },
        { "DYNACORD P20 (13 kHz)", "P20", 27300, 10 },
        { "XE8 / DR-220 (13-16 kHz)", "XE8", 30000, 8 },
        { "TR-505 (14 kHz)", "505", 29400, 8 },
        { "YAMAHA RX11 (15 kHz)", "RX11", 31500, 12 },
        { "YAMAHA RY8 (16 kHz)", "RY8", 33600, 16 },
        { "TR-707 (6-BIT)", "707", 44100, 6 },
    };
    return m;
}
// valikon kohta, joka vastaa nykyisiä arvoja (-1 = oma)
inline int machineCharFor (float rate, float bits)
{
    const auto& m = machineChars();
    for (int i = 0; i < (int) m.size(); ++i)
        if (std::abs (m[(size_t) i].rate - rate) < 1.0f && std::abs (m[(size_t) i].bits - bits) < 0.5f) return i;
    return -1;
}
} // namespace pum

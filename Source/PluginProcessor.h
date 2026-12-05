#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <atomic>
#include <unordered_map>
#include "Layout.h"
#include "Engine.h"
#include "Presets.h"
#include "Steps.h"
#include "SafetyChain.h"
#include "Dynamics.h"
#include "LogicSeq.h"   // LOGIC-MODUULI
#include "PadTools.h"   // v0.37: ketjupresetit ja padin snapshotit

namespace pum
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
constexpr int kStateVersion = 1;
}

class PumProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    // KEVYT VERSIO: lite = Pum Sampler (vain SAMPLE-generaattori näkyvissä; sama tilamuoto, kitit yhteensopivia)
    explicit PumProcessor (bool liteVersion = false);
    const bool lite;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Pum"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Kit"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- data (editori kirjoittaa, äänisäie lukee iskun alussa)
    pum::Kit kit;
    juce::StringArray padNames;
    juce::AudioProcessorValueTreeState apvts;

    // editorista: soita padi (velocity; 0 = ei mitään)
    void hitFromUi (int pad, float vel) { pendingHit[(size_t) pad].store (vel); }
    std::array<std::atomic<float>, pum::kPads> padFlash {};      // äänisäie merkitsee iskut
    std::array<std::atomic<uint32_t>, pum::kPads> lastSeed {};
    std::array<std::atomic<float>, pum::kPads> lastVel {};
    std::atomic<bool> seqPlaying { false };
    std::atomic<int> seqStepUi { -1 };
    std::atomic<long> seqKUi { -1 };   // v0.38: soiva 16-osa kuvion alusta (raitakohtaisten pituuksien soittokohta)
    // v0.38 (erä 6): kuvion iskut 16-osilta k0 .. k1-1 (ehdot, todennäköisyys, rullat, mikroajoitus, raitojen pituudet)
    struct SeqHit { double t; int pad; float vel, db; int step; };
    std::vector<SeqHit> seqHits (long k0, long k1) const;
    int seqCycleSteps() const;            // montako 16-osaa, ennen kuin kaikki raidat ja ehdot ovat alussa (enintään 1024)
    juce::File midiFolder() const;
    juce::File saveMidi();                // kuvio MIDI-tiedostoksi ilman dialogia (pattern001.mid); tyhjä = epäonnistui
    juce::String lastMidiInfo;
    // LOGIC-MODUULI: logiikkasekvensserin asetukset ja soittokohta (askel alusta, -1 = pysähdyksissä)
    pum::logic::Data logic;
    // LOGIC-MODUULI: MIDI-paikat (isännän nuotti aktivoi tallennetun logiikka-asetuksen)
    std::array<pum::logic::Data, pum::logic::kSlots> logicSlots;
    std::array<std::atomic<bool>, pum::logic::kSlots> logicSlotUsed {};
    std::atomic<int> logicSlotUi { -1 };   // soiva paikka (käyttöliittymä)
    void storeLogicSlot (int k);           // nykyinen logiikka paikkaan k (viestisäie)
    void recallLogicSlot (int k);          // paikka k editoriin (paikkojen asetukset säilyvät)
    // SAMPLER-MODUULI: samplet tunnisteella (kerros tallentaa tunnisteen iSmId). loadSample lukee tiedoston, analysoi
    // sen ja kytkee kerrokseen (generaattoriksi SAMPLE, jos ei jo ollut). Palauttaa virheen tai tyhjän.
    pum::SampleBank sampleBank;
    juce::String loadSample (int pad, int layer, const juce::File& f);
    // vaihda vain sample (kerroksen säätimet säilyvät: selaus); muu kuin SAMPLE-kerros -> loadSample
    juce::String loadSampleKeep (int pad, int layer, const juce::File& f);
    void releaseIfUnused (int id);
    std::unique_ptr<ksamp::SampleData> readSampleFile (const juce::File& f, juce::String& err);
    // SAMPLER-MODUULI: upotus (sample kitin sisään FLAC-muodossa, base64)
    std::unique_ptr<ksamp::SampleData> readSampleReader (std::unique_ptr<juce::AudioFormatReader> r, const juce::String& name, juce::String& err);
    juce::String encodeSample (int id);
    std::unique_ptr<ksamp::SampleData> decodeSample (const juce::String& b64);
    bool embedOn() const;
    juce::AudioFormatManager formats;
    std::atomic<long> logicStepUi { -1 };
    std::atomic<int> dataVersion { 0 };                          // kasvaa, kun tila ladataan (editori päivittää)

    // --- asetukset (koneen omia, ei tallenneta kittiin)
    juce::ApplicationProperties settings;
    mutable std::array<std::vector<int>, 16> favCache; mutable bool favLoaded = false;
    juce::File outputFolder() const;
    void setOutputFolder (const juce::File& f);
    bool normalizeOn() const;
    int theme() const;
    bool crtOn() const;
    // SUOSIKKIPARAMETRIT (v0.27): generaattorityypin mukaan koneen asetuksissa, enintään kFavMax; näkyvät mikserin FAVS-sivulla
    static constexpr int kFavMax = 5;
    const std::vector<int>& favs (int gen) const;
    bool isFav (int gen, int idx) const;
    bool toggleFav (int gen, int idx);   // false = lista täynnä
    bool anyFavs() const;
    juce::String settingString (const juce::String& key) const;   // koneen asetus tekstinä (tyhjä = ei asetettu)
    bool newMarkersOn() const;   // uusien ominaisuuksien NEW-merkit (Uutta.h)
    double uiScale() const;
    juce::CriticalSection embedLock;
    struct EmbedKey { const void* p = nullptr; int len = 0; float rms = 0; juce::String b64; };
    std::array<EmbedKey, 128> embedCache {};   // sample -> koodattu (tilan tallennus on usein)   // käyttöliittymän koko (0 = sovita näyttöön ensimmäisellä avauksella)
    void setSetting (const juce::String& key, const juce::var& v);
    // --- sessio: koko tila tiedostoon ja takaisin (SETUP: SESSION SAVE / LOAD). Lataus tekee ensin varmuuskopion
    // nykyisestä tilasta tiedostoon sessionFolder()/_ennen_latausta.pumsession, joten mitään ei menetetä huomaamatta.
    juce::File sessionFolder() const;
    juce::File lastSession() const;
    bool saveSession (const juce::File& f);
    bool loadSession (const juce::File& f);

    // --- v0.37 ketjupresetit (F12 CHAIN: PRESETS). Tallennus ilman dialogia: chainFolder()/<padin nimi>-chainNNN.pumchain
    juce::File chainFolder() const;
    juce::Array<juce::File> chainFiles() const;            // käyttäjän presetit nimen mukaan
    juce::File saveChain (int pad);                        // tyhjä = epäonnistui
    bool loadChain (const juce::File& f, int pad);
    // --- v0.37 padin snapshotit (vasen sarake: SNAP 1-4). Viestisäie. Tallentuvat kittiin / sessioon (erotuksina).
    // keossa (noin 0,7 Mt): prosessori voi olla pinossa (testit)
    std::vector<std::array<pum::padtools::PadSnapshot, pum::padtools::kSnapSlots>> padSnaps = std::vector<std::array<pum::padtools::PadSnapshot, pum::padtools::kSnapSlots>> (pum::kPads);
    std::vector<pum::padtools::PadSnapshot> snapUndo = std::vector<pum::padtools::PadSnapshot> (pum::kPads);   // tila ennen viimeisintä palautusta (yksi taso)
    std::array<int, pum::kPads> snapLast = [] { std::array<int, pum::kPads> a; a.fill (-1); return a; }();   // viimeksi tallennettu / palautettu paikka
    void snapStore (int pad, int slot);
    bool snapRecall (int pad, int slot);
    bool snapUndoRecall (int pad);
    void snapClear (int pad, int slot);
    int snapModified (int pad) const;                      // snapLast-paikka, jos padi on muuttunut sen jälkeen; muuten -1

    // --- WAV-tallennus (viestisäie). Palauttaa tallennetun tiedoston tai tyhjän.
    juce::File nextFileFor (int pad) const;
    juce::File saveWav (int pad);
    juce::File saveLoop();   // sekvensserin kuvio WAViksi (cue-pisteet, luuppi)
    int lastLoopCues = 0;
    juce::Array<juce::File> saveVariations (int pad, int count);
    // esikatselu: sama isku kuin viimeksi soitettu (editorin aaltomuoto)
    int renderPreview (int pad, std::vector<float>& L, std::vector<float>& R);
    double currentSampleRate() const { return sr > 0 ? sr : 48000.0; }
    // symbaalien ROMit valmiiksi (viestisäie): kutsutaan ajastimesta ja kun kitti vaihtuu
    void refreshRoms();
    std::atomic<float> compGrDb { 0.0f };
    // MIXER-MODUULI: mittarit käyttöliittymälle
    std::array<std::atomic<float>, pum::kPads> grPad {};
    std::array<std::atomic<float>, pum::kPads + 2> scDb {};   // v0.39: sidechain-vaimennus dB (padit, REV, DLY) mikserin mittariin
    std::atomic<float> grMaster { 0.0f }, grLim { 0.0f };
    // MIXER-MODUULI: huipputasot mikserinäkymälle (äänisäie kasvattaa, käyttöliittymä lukee ja nollaa: exchange (0))
    std::array<std::atomic<float>, pum::kPads> pkPad {};
    std::atomic<float> pkRev { 0.0f }, pkDly { 0.0f }, pkOutL { 0.0f }, pkOutR { 0.0f };
    std::array<std::atomic<float>, pum::kPads> inPad {};   // kompressorin tulohuippu (threshold-viiva)
    std::atomic<float> inMaster { 0.0f };
    // v0.35: soivan äänen taso masterin tulossa (noin 8 s:n ikkuna): huippu ja RMS (dB) sekä viimeisin hetki, jolloin ääntä kuului
    std::atomic<float> playPeakDb { -120.0f }, playRmsDb { -120.0f }; std::atomic<juce::uint32> playStamp { 0 };
    std::array<std::atomic<float>, 3> playBandDb { -120.0f, -120.0f, -120.0f };   // v0.39: soineen äänen kaistojen liukuva huippu (MULTIBAND AUTO)
    double playPk = 0, playMs = 0;   // äänisäikeen omat
    std::array<double, 3> playBandPk {};   // v0.39
    // LUFS (ITU-R BS.1770, K-painotus, päälähtö ennen päävoimakkuutta ja turvaketjua): hetkellinen 400 ms,
    // lyhyt 3 s ja integroitu (portit -70 LUFS ja -10 LU) histogrammista. Käyttöliittymä nollaa (lufsReset).
    std::atomic<float> lufsM { -100.0f }, lufsS { -100.0f };
    std::atomic<bool> lufsReset { false };
    float lufsIntegrated() const;
    void testLufs (const float* L, const float* R, int n) { if (! prepared) prepareLufs(); processLufs (L, R, n); }   // testeille
    // miksauksen A/B: kaksi tallennetta (padien taso, pan, sendit, ketjut ja kitin mikseri); aktiivinen = live
    int mixSlot = 0; bool mixSlotUsed[2] { true, false };
    std::vector<float> mixStore[2];
    void mixAB (int slot);
    // PHASE AUTO (viestisäie): kokeilee padin ROTATE-kulmat 0..355. ref < 0: pienin huippu (headroom). ref >= 0: padin ääni
    // summataan padin ref iskuun (ref alkaa offsetSec aiemmin) ja valitaan kulma, jolla alapää (< 200 Hz) on voimakkain.
    // Palauttaa kulman; gainDb = säästö (huippu) tai lisäys (alapään energia) verrattuna kulmaan 0.
    // KOMPRESSORIN AUTO (v0.27, kertapainallus): renderöi sekvenssin kuvion offline ja hakee globaalin kompressorin asetukset.
    // which 0 = MASTER COMP (kynnys haetaan niin, että vaimennus on ~4 dB), 1 = MULTIBAND (kaistojen määrät ~3 dB:iin),
    // 2 = MASTER COMP GLUE (v0.28: house-tyyppinen "hengitys": ATTACK 3 / 10 ms ja RELEASE puolikas / koko 16-osa kokeillaan, valitaan
    // se, jolla iskujen välit nousevat eniten suhteessa iskuihin; vaimennus ~6 dB).
    // Palauttaa selityksen tilariville; tyhjä kuvio = ei muutoksia. prev saa aiemmat arvot (kumoaminen).
    juce::String compAuto (int which, std::array<float, 8>& prev, float glueGr = 6.0f);
    void compAutoUndo (int which, const std::array<float, 8>& prev);
    // PADIN KOMPRESSORIN AUTO (v0.32, kertapainallus): renderöi padin iskun ja asettaa lähtöpisteen sen huipun ja pituuden mukaan.
    juce::String padCompAuto (int pad, std::array<float, 8>& prev);
    void padCompAutoUndo (int pad, const std::array<float, 8>& prev);
    float phaseSearch (int pad, int ref, double offsetSec, double& gainDb);   // vaihtaa: nykyinen talteen, toinen käyttöön (tyhjä B = kopio A:sta)
    std::array<std::atomic<float>, 3> grMb {};
    std::atomic<double> tempoNow { 120.0 };                      // isännän tai sekvensserin tempo (kickin 1/16-decay)                        // lopun kompressorin vaimennus (näyttö)

private:
    bool writeWavFile (const juce::File& f, std::vector<float>& L, std::vector<float>& R, int n, const std::unordered_map<juce::String, juce::String>* meta = nullptr);
    static void seqRoles (const pum::Kit& kit, int* roles);
    template <typename F> static double seqStepEvents (const pum::Kit& kit, long k, int len, double swing, double groove, double varyAmt, const int* roles, F&& f);
    void renderLayersToWav (int pad, const std::array<pum::LayerSnap, pum::kLayers>& layers, uint32_t seed, float vel, const juce::File& f);
    void trigger (int pad, float vel, float extraDb = 0.0f, int step = -1);
    uint32_t newSeed() { hitCounter = hitCounter * 1664525u + 1013904223u; return hitCounter >> 4; }

    void timerCallback() override { refreshRoms(); sampleBank.collect (juce::Time::getMillisecondCounterHiRes() * 0.001); }
    pum::logic::Player logicPlayer;   // LOGIC-MODUULI
    pum::logic::SlotPlayer slotPlayer;
    double freePos = 0.0;             // paikkojen kello, kun isäntä ja sekvensseri eivät soi
    pum::HatRomBank romBank;
    pum::Engine engine { 24 };
    pum::Engine offline { 8 };
    double offlineRate = 0.0;
    juce::CriticalSection offlineLock;   // vain viestisäikeen omat kutsut (ei äänisäie)
    kh::SafetyChain safety;
    // LUFS: K-painotus (kaksi biquadia kanavaa kohti), 100 ms:n osalohkot, histogrammi integroidulle
    struct Bq { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
                double run (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
    std::array<Bq, 4> kw;
    double lufsAcc = 0.0; int lufsN = 0, lufsLen = 4800, lufsPos = 0, lufsFill = 0;
    std::array<double, 30> lufsSub {};
public:
    static constexpr int kLufsBins = 800;   // -70 .. +10 LUFS, 0,1 LU
    std::array<std::atomic<uint32_t>, kLufsBins> lufsHist {};
private:
    void prepareLufs();
    void processLufs (const float* L, const float* R, int n);
    std::array<kh::SafetyChain, pum::kAuxOuts> safetyAux;   // MIXER-MODUULI: multi-outit
    std::array<float, pum::kAuxOuts> volAux {};
    double sr = 0.0;
    bool prepared = false;
    uint32_t hitCounter = 12345u;
    std::array<std::atomic<float>, pum::kPads> pendingHit {};
    double seqPos = 0.0;
    bool wasHostPlaying = false;
    std::atomic<float>* volume = nullptr;
    std::atomic<float>* compAmt = nullptr;
    std::atomic<float>* compSpeed = nullptr;
    kfx::Kompressori comp;
    float volSmooth = 0.5f;
    pum::MixSnap mixRt, mixOff;   // MIXER-MODUULI: äänisäikeen ja offline-renderöinnin tilannekuvat
    void readMix (pum::MixSnap& m, bool forExport = false) const
    {
        for (int p = 0; p < pum::kPads; ++p) for (int i = 0; i < pum::kPadFloats; ++i) m.pad[(size_t) p][(size_t) i] = kit.pad[(size_t) p].p[(size_t) i].load (std::memory_order_relaxed);
        if (forExport) for (auto& a : m.pad) a[pum::pMute] = a[pum::pSolo] = 0.0f;   // mute / solo ei koske WAV-tallennusta
        for (int i = 0; i < pum::kMixFloats; ++i) m.mix[(size_t) i] = kit.mix[(size_t) i].load (std::memory_order_relaxed);
    }

public:
    juce::ThreadPool autoPool { 1 };   // v0.35: AUTO / GLUE -haku taustalla (viimeisenä jäsenenä: tuhoutuu ensin ja odottaa työn loppuun)
private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PumProcessor)
};

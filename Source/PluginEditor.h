#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
namespace ui { class LogicView; class PageTabs; }   // LOGIC-MODUULI
namespace ui { class SamplePanel; class SampleBrowser; }   // SAMPLER-MODUULI
namespace ui { class EqGraph; class MixerView; class MixTabs; }   // MIXER-MODUULI

// 80-luvun pääte: musta pohja, yksi fosforiväri kolmena kirkkautena. Väriteemoissa (NEON, MIAMI, VECTOR, VGA, AMIGA)
// lisäksi kuusi korostusväriä: jokainen alue (padit, osion sarakkeet, näkymät) saa oman värinsä, joka hehkuu tummalla.
namespace ui
{
struct Pal
{
    juce::Colour bg, dim, mid, bright, name;
    std::array<juce::Colour, 6> acc {};   // alueiden korostusvärit (vain väriteemoissa)
    bool colored = false;
};
const Pal& pal();                  // nykyisen alueen paletti (PalScope), muuten perusvärit
const Pal& basePal();
// Alue maalauksen ajaksi: 0 = padit ja vasen sarake, 1-5 = sarakkeet ja näkymät. Yksiväriteemoissa ei vaikutusta.
struct PalScope
{
    explicit PalScope (int area);
    ~PalScope();
    int prev;
};
int areaForX (int designX);        // suunnittelukoordinaatin x -> alue (vasen sarake 0, parametrisarakkeet 1..5)
void glowFrame (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col, bool glow, float radius = 4.0f);
void setTheme (int t);
int numThemes();
const char* themeName (int t);
juce::Font mono (float h, bool medium = false);
// v0.38.1: yhteiset piirtoapurit (UiCommon.cpp), aiemmin PluginEditor.cpp:n sisäisiä
void header (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t);   // osion otsikko ja viiva
void box (juce::Graphics& g, juce::Rectangle<float> r);                           // himmeä kehys
juce::Font title (float h);

// yhteinen tila editorin osille
struct Ctx
{
    PumProcessor& proc;
    int pad = 0, layer = 0;
    std::array<bool, pum::kLayerFloats> locks {};
    int hoverIdx = -1;
    std::function<void()> dataChanged;       // arvo muuttui (esikatselu, nimi)
    std::function<void()> selectionChanged;  // padi tai kerros vaihtui
    std::function<void (const juce::String&)> status;
    std::atomic<float>& at (int idx) { return proc.kit.pad[(size_t) pad].layer[(size_t) layer].v[(size_t) idx]; }
    float get (int idx) { return at (idx).load(); }
    void set (int idx, float v) { at (idx).store (v); if (dataChanged) dataChanged(); }
    pum::LayerSnap snap() { pum::LayerSnap s; pum::readLayer (proc.kit.pad[(size_t) pad].layer[(size_t) layer], s); return s; }
};

juce::String formatValue (const pum::Desc& d, float v);
// uusien ominaisuuksien korostus (Uutta.h): NEW-merkki ja reunaviiva, jos SETUP: NEW MARKERS on päällä
bool newOn (const Ctx& c);
juce::String buildTime (bool full);   // käännösaika paikallisena aikana (full: vuosi ja commit)
void newBadge (juce::Graphics& g, juce::Rectangle<float> r, bool frame = true);   // r = korostettava alue (merkki oikeaan yläkulmaan)

// Tekstipalkki: nimi, arvo ja palkki taustalla. Veto, shift = hieno, tuplaklikkaus = oletus,
// rulla, oikea klikkaus = lukitus. Tyypillinen alue näkyy alareunan viivana.
class BarRow : public juce::Component, public juce::SettableTooltipClient
{
public:
    BarRow (Ctx& c, const pum::Desc& d, std::function<float()> get, std::function<void (float)> set, int lockIndex = -1);
    int area = -1;   // väriteeman alue (-1 = sijainnin mukaan)
    bool fresh = false;   // uusi ominaisuus (Uutta.h): NEW-merkki
    std::vector<std::pair<juce::String, float>> quick;   // oikean klikkauksen valikon pikavalinnat (v0.28: esim. SWING)
    int favGen = -1;      // kerroksen parametri, jonka voi lisätä mikserin suosikkeihin (generaattori; -1 = ei)
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { ctx.hoverIdx = lockIdx; }
    void mouseExit (const juce::MouseEvent&) override { if (ctx.hoverIdx == lockIdx) ctx.hoverIdx = -1; }
    const pum::Desc desc;
private:
    void setNorm (float n);
    Ctx& ctx;
    std::function<float()> getter;
    std::function<void (float)> setter;
    int lockIdx;
    float startNorm = 0;
    bool dragging = false;
};

class PadGrid : public juce::Component
{
public:
    explicit PadGrid (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::array<float, pum::kPads> flash {};
private:
    juce::Rectangle<int> cell (int p) const;
    Ctx& ctx;
};

class LayerList : public juce::Component
{
public:
    explicit LayerList (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    Ctx& ctx;
    pum::LayerSnap clip {}; bool hasClip = false;
};

// v0.37 padin snapshotit: SNAP [1] [2] [3] [4]. Klikkaus tyhjään = tallenna, täyteen = palauta; shift = tallenna päälle;
// oikea klikkaus = valikko (tallenna, palauta, tyhjennä, kumoa palautus). Täysi paikka täytettynä, viimeisin kehystettynä;
// tähti viimeisimmän perässä = padia on muutettu sen jälkeen.
class SnapStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit SnapStrip (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int slot, int action)> onAction;   // action: 0 = tallenna, 1 = palauta, 2 = tyhjennä, 3 = kumoa palautus
    juce::Rectangle<int> slotRect (int k) const { return { 52 + k * 40, 0, 36, getHeight() }; }
private:
    Ctx& ctx;
};

class HitView : public juce::Component
{
public:
    explicit HitView (Ctx& c) : ctx (c) {}
    void setPreview (std::vector<float> l, std::vector<float> r, int n, double fs);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    struct Bar { float x, top, bottom; };
    void layoutBars (std::vector<Bar>& out, pum::Schedule& sc) const;
    juce::Rectangle<float> waveArea() const;
    juce::Rectangle<float> specArea() const;
    float viewMs() const;
    juce::Rectangle<int> zoomTab (int i) const { return { getWidth() - 140 + i * 68, 3, 64, 16 }; }
    bool full = false;
    Ctx& ctx;
    std::vector<float> L, R, spec;
    int len = 0; double rate = 48000;
    int hoverBar = -1, dragBar = -1;
    float dragT0 = 0, dragL0 = 0;
    float peakDb = -100;
};

class EnvEditor : public juce::Component
{
public:
    explicit EnvEditor (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> plot() const;
    juce::Rectangle<int> tab (int i) const;
    void paintCymbal (juce::Graphics&);
    void paintKick (juce::Graphics&); void paintSnare (juce::Graphics&); void paintPerc (juce::Graphics&);
    pum::EnvPts read();
    void write (const pum::EnvPts&);
    int hitPoint (juce::Point<float> p, const pum::EnvPts& e) const;
    void playhead (juce::Graphics&, juce::Rectangle<float> r, float pos) const;   // pos 0..1 näkymän leveydestä
public:
    double hitAt = -1.0;   // valitun padin viimeisen iskun aika (ms, Time::getMillisecondCounterHiRes), -1 = ei
    float playMs() const { return hitAt < 0.0 ? -1.0f : (float) (juce::Time::getMillisecondCounterHiRes() - hitAt); }
    bool playing = false;  // osoitin näkyvissä (editori päivittää 30 Hz)
private:
    Ctx& ctx;
    int env = pum::eBurst, drag = -1, hover = -1;
    float c0 = 0, hatDec0 = 0;
};

class SeqView : public juce::Component
{
public:
    explicit SeqView (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::Rectangle<int> grid() const { return getLocalBounds().withTrimmedTop (34).withTrimmedLeft (150).withTrimmedRight (8); }
    int step = -1;
    long kNow = -1;                       // v0.38: soiva 16-osa (raitakohtaisten pituuksien soittokohta)
    int selPad = -1, selStep = -1;        // v0.38: askelpaneelin valittu askel
    std::function<void()> onSelect;       // valinta tai askeleen sisältö muuttui
    std::function<void (int)> openPad;   // oikea klikkaus nimeen: padin editori
private:
    Ctx& ctx;
};

// v0.38 (erä 6) askelpaneeli: SEQ-sivulla verhoeditorin paikalla. Valitun askeleen taso, todennäköisyys, ehto,
// mikroajoitus, rulla, raidan pituus ja enintään neljä parametrilukkoa.
class StepPanel : public juce::Component
{
public:
    explicit StepPanel (Ctx& c);
    void paint (juce::Graphics&) override;
    void select (int pad, int step);     // rakentaa rivit uudelleen
    void rebuild() { select (pad, step); }
    std::function<void()> changed;       // askel muuttui: ruudukko piirretään uudelleen
    int pad = -1, step = -1;
private:
    void lockMenu (int i);
    Ctx& ctx;
    std::vector<std::unique_ptr<BarRow>> rows;
    std::array<juce::TextButton, pum::steps::kLocks> lockBtn;
    juce::TextButton clearBtn { "CLEAR STEP" }, allBtn { "TO ALL HITS" };
};

// nappi, josta voi myös vetää (MIDI-tiedosto DAWiin)
class DragButton : public juce::TextButton
{
public:
    using juce::TextButton::TextButton;
    std::function<void()> onDragOut;
    bool draggedOut = false;
    void mouseDown (const juce::MouseEvent& e) override { draggedOut = false; juce::TextButton::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! draggedOut && e.getDistanceFromDragStart() > 10 && ! getLocalBounds().contains (e.getPosition())) { draggedOut = true; if (onDragOut) onDragOut(); }
        juce::TextButton::mouseDrag (e);
    }
};

class TextPanel : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    juce::StringArray lines;
};

class SetupPanel : public juce::Component
{
public:
    explicit SetupPanel (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> themeChanged;
    std::function<void()> scaleNext;   // UI SIZE: seuraava koko
private:
    juce::Rectangle<int> row (int i) const { return { 20, 50 + i * 34, getWidth() - 40, 28 }; }
    Ctx& ctx;
    std::unique_ptr<juce::FileChooser> chooser;
};

// v0.39 lähtöpisteiden tekstihaku (F8 > SEARCH tai Ctrl+F): kirjoita nimen, ryhmän tai tyypin osia (kaikki sanat
// täsmättävä), nuolet valitsevat, Enter / klikkaus lataa padille (ikkuna jää auki: kokeile seuraavaa), Esc sulkee.
class StartSearch : public juce::Component, private juce::KeyListener
{
public:
    explicit StartSearch (Ctx& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void open();
    int setQuery (const juce::String& t) { ed.setText (t, false); sel = 0; top = 0; update(); return (int) hits.size(); }   // testit
    std::function<void (int)> onPick;       // lähtöpisteen indeksi starts()-listassa
    std::function<bool (int)> isMeasured;   // * = sovitettu mittauksiin
    std::function<void()> onClose;
private:
    bool keyPressed (const juce::KeyPress&, juce::Component*) override;
    void update();
    void pick();
    juce::Rectangle<int> rowArea() const { return getLocalBounds().reduced (10).withTrimmedTop (60).withTrimmedBottom (20); }
    static constexpr int kRowH = 20;
    Ctx& ctx;
    juce::TextEditor ed;
    std::vector<int> hits;
    int sel = 0, top = 0;
};

class FKeyBar : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int)> onKey;   // 1..12
    std::function<void (int)> onAltKey;   // oikea klikkaus
    std::array<bool, 13> lit {};
    std::array<juce::String, 13> sub;
    std::array<bool, 13> off {};   // piilotettu näppäin (kevyt versio)   // lisäteksti nimen perään (F2: satunnaistuksen tyyli)
private:
    juce::Rectangle<int> key (int k) const;
};

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void refresh();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override;
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override;
    juce::Font getPopupMenuFont() override { return mono (15.0f); }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override;
};
} // namespace ui

class PumEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    // SAMPLER-MODUULI: äänitiedoston pudotus padille
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;
    explicit PumEditor (PumProcessor&);
    ~PumEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    // testeille
    void pollNow() { timerCallback(); }
    // käyttöliittymän skaalaus: kaikki asettelu on suunnittelukoossa (kW x kH), ja koko näkymä skaalataan
    static constexpr int kW = 1240, kH = 806;
    float scale() const { return (float) getWidth() / (float) kW; }
    void setScale (double s);
    void repaintD (juce::Rectangle<int> r) { repaint (r.toFloat().transformedBy (juce::AffineTransform::scale (scale())).getSmallestIntegerContainer().expanded (1)); }
    void testTheme (int t) { proc.setSetting ("theme", t); if (setup.themeChanged) setup.themeChanged(); }
    void testSelectStep (int p, int st) { seq.selPad = p; seq.selStep = st; stepPanel.select (p, st); seq.repaint(); }   // v0.38
    void testMode (int m) { showMode (m); }
    int testMixerTooltips();   // v0.40.1: mikserinäkymän jokaisen elementin vihje (kaatumisen regressiotesti)
    int testStartSearch (const juce::String& q) { openStartSearch(); if (q.isEmpty()) { startSearch->setVisible (false); return 0; } return startSearch->setQuery (q); }   // v0.39
    void testSelect (int pad, int layer) { ctx.pad = pad; ctx.layer = layer; refreshAll(); }
    void testPlayhead (double msAgo) { envEd.hitAt = juce::Time::getMillisecondCounterHiRes() - msAgo; timerCallback(); }

private:
    void timerCallback() override;
    void buildRows();
    void fkey (int k);
    void breakMenu();                 // BREAK: generaattori, DNB-äänet, kumoa
    void applyBreak (int style, double variation);
    void loadDnbSounds();
    void saveLoopNow();
    void saveSeqUndo (bool withSounds);
    void showMode (int m);   // 0 = parametrit, 1 = sekvensseri, 2 = ohje, 3 = asetukset, 4 = logiikkasekvensseri, 5 = samplejen selain, 6 = mikseri (ketju), 7 = mikserinäkymä
    void randomize();
    void chooseRandStyle();   // TYYLI-MODUULI
    void applyStart();
    void loadStart (int i);   // v0.39: lähtöpiste valitulle padille (F8-valikko ja haku)
    static bool startMeasured (int i);
    std::unique_ptr<ui::StartSearch> startSearch;
    void openStartSearch();
    void refreshAll();
    int viewGen();                       // näkyvä parametriasettelu: gClap tai gHat
    void setLayerValue (int idx, float v);

    PumProcessor& proc;
    ui::Look look;
    ui::Ctx ctx;
    juce::TooltipWindow tips { this, 600 };

    ui::PadGrid pads { ctx };
    ui::LayerList layers { ctx };
    ui::SnapStrip snaps { ctx };   // v0.37
    juce::TextButton chainBtn { "CHAIN PRESETS" };   // v0.37: F12 CHAIN -sivun ketjupresetit
    void chainMenu();
    std::array<float, pum::kPadFloats> chainClip {}, chainUndo {}; bool hasChainClip = false; int chainUndoPad = -1;
    void snapAction (int slot, int action);
    ui::HitView hit { ctx };
    ui::EnvEditor envEd { ctx };
    ui::SeqView seq { ctx };
    // LOGIC-MODUULI: logiikkasekvensseri sekvensserisivun toisena välilehtenä
    std::unique_ptr<ui::LogicView> logicView;
    std::unique_ptr<ui::PageTabs> seqTabs;
    int seqPage = 1;
    std::unique_ptr<ui::SamplePanel> samplePanel;   // SAMPLER-MODUULI
    std::unique_ptr<ui::SampleBrowser> browser;      // tila 5
    // MIXER-MODUULI: tila 6 (F12): padin ketju, väylät ja master
    std::unique_ptr<ui::EqGraph> eqGraph;
    std::unique_ptr<ui::MixerView> mixerView;   // tila 7 (F12, välilehti MIXER)
    std::unique_ptr<ui::MixTabs> mixTabs;
    int mixPage = 6;                            // F12 avaa viimeksi käytetyn: 6 = CHAIN, 7 = MIXER
    std::vector<std::unique_ptr<ui::BarRow>> mixRows;
    struct MixSec { juce::String name; juce::Rectangle<int> r; bool pad; int gr; };   // gr: -1 = ei mittaria, 0..15 = padi, 16 = master, 17 = monikaista
    std::vector<MixSec> mixSections;
    void buildMixRows();
    float inHoldPad = -100.0f, inHoldMaster = -100.0f;   // kompressorien tulotason näyttö (laskeutuu)
    juce::TextButton padAuto { "AUTO" };   // v0.32: padin kompressorin AUTO
    std::array<float, 8> padPrev {}; int padPrevPad = -1;
    juce::TextButton cmpGlue { "GLUE" };   // v0.28: house-tyyppinen väyläkompressio (kertapainallus)
    juce::TextButton cmpAuto { "AUTO" }, mbAuto { "AUTO" };   // v0.27: globaalien kompressorien AUTO (kertapainallus; oikea klikkaus = kumoa)
    std::array<float, 8> cmpPrev {}, mbPrev {}; bool cmpHasPrev = false, mbHasPrev = false;
    void compAutoNow (int which, bool undo);
    float glueGr = 6.0f;
    bool autoBusy = false;   // v0.35: haku käynnissä taustalla
    void mouseDown (const juce::MouseEvent& e) override   // AUTO-nappien oikea klikkaus = kumoa
    {
        if (! e.mods.isPopupMenu()) return;
        if (e.eventComponent == &padAuto) { compAutoNow (3, true); return; }
        if (e.eventComponent == &cmpAuto || e.eventComponent == &cmpGlue) compAutoNow (0, true); else if (e.eventComponent == &mbAuto) compAutoNow (1, true);
    }
    juce::TextButton phAuto { "AUTO" }, phAlign { "ALIGN" };   // MIXER-MODUULI: PHASE AUTO ja kohdistus (v0.24)
    void phaseAutoNow();
    void phaseAlignMenu();
    void updateGenPanels();   // F5 avaa viimeksi käytetyn: 1 = STEP, 4 = LOGIC
    ui::TextPanel help;
    ui::SetupPanel setup { ctx };
    ui::FKeyBar fbar;
    juce::TextEditor padName;
    std::vector<std::unique_ptr<ui::BarRow>> rows, padRows, seqRows;
    juce::TextButton breakBtn { "BREAK" };
    // v0.38 (erä 6)
    ui::StepPanel stepPanel { ctx };
    juce::TextButton fillBtn { "FILL" };
    ui::DragButton midiBtn { "MIDI" };
    juce::File exportMidi();
    struct SeqUndo
    {
        bool valid = false, sounds = false;
        juce::String what;
        std::array<std::array<uint8_t, pum::kSteps>, pum::kPads> seq {};
        std::array<std::array<pum::steps::StepXV, pum::kSteps>, pum::kPads> x {};   // v0.38
        std::array<uint8_t, pum::kPads> tl {};
        int len = 16;
        std::array<std::array<pum::LayerSnap, pum::kLayers>, 6> layers {};
        std::array<float, 6> cat {}, choke {};
        juce::StringArray names;
    } seqUndo;
    uint32_t breakSeed = 1;
    bool constructing = false;   // koon tallennus pois rakentamisen aikana
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> sections;
    std::vector<int> rowGen, sectionGen;
    juce::Rectangle<int> paramArea, leftArea;

    int mode = 0;
    bool dirty = true;
    juce::uint32 lastChange = 0;
    uint32_t shownSeed = 0;
    int shownVersion = -1, shownPad = -1;
    juce::String nextName, statusText;
    juce::uint32 statusTime = 0;
    std::array<pum::LayerSnap, pum::kLayers> padClip {};
    std::array<float, pum::kPadFloats> padClipP {};
    bool hasPadClip = false;
    juce::String padClipName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PumEditor)
};

// MIXER-MODUULI: EQ-käyrä (F12 MIX -näkymä). Rivit rakentaa PumEditor::buildMixRows. Katso Mixer.h.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginEditor.h"

namespace ui
{
// Valitun padin EQ: vaste piirretään samoista kertoimista kuin ääni (kfx::ParamEq::magnitudeDb).
// Pisteen veto: vaaka = taajuus, pysty = vahvistus (cut-tyypeillä vain taajuus). Rulla = Q, tuplaklikkaus = 0 dB,
// oikea klikkaus = tyyppivalikko. Shift = hieno.
class EqGraph : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit EqGraph (Ctx& c) : ctx (c)
    {
        setTooltip (juce::String::fromUTF8 ("Padin EQ: vedä pistettä (vaaka = taajuus, pysty = vahvistus), rulla = Q, "
                                            "tuplaklikkaus = 0 dB, oikea klikkaus = tyyppi. Käyrä on täsmälleen se, mitä kuulet."));
    }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { drag = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void()> changed;   // editori: esikatselu ja rivit

private:
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (6.0f).withTrimmedTop (16.0f).withTrimmedBottom (12.0f); }
    float xOf (double hz) const;
    double hzOf (float x) const;
    float yOf (double db) const;
    double dbOf (float y) const;
    juce::Point<float> point (int band) const;
    int hitBand (juce::Point<float> p) const;
    float get (int idx) const;
    void set (int idx, float v);
    Ctx& ctx;
    int drag = -1;
    static constexpr double kMaxDb = 18.0;
};
} // namespace ui

namespace ui
{
// MIXER-MODUULI: perinteinen mikserinäkymä (F12, välilehti MIXER). 16 padin kanavaliuskaa, paluuväylät (REV, DLY)
// ja master. Liuskassa: nimi (klikkaus = soita, tuplaklikkaus = padin editori), 2-5 pikasäädintä generaattorin mukaan
// (padin ensimmäinen käytössä oleva kerros), FX-ledit (klikkaus = padin ketju ohi / päälle), sendit, pan, fader ja
// huipputasomittari (padin ketjun jälkeen), kompressorin vaimennusledi, MUTE / SOLO, lähtö ja choke-ryhmä.
// Säätö: pystyveto (shift = hieno), rulla, tuplaklikkaus = oletus. Padin taso (fader) lasketaan iskuhetkellä.
class MixerView : public juce::Component, public juce::TooltipClient
{
public:
    explicit MixerView (Ctx& c) : ctx (c) { lvl.fill (-100.0f); hold.fill (-100.0f); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { drag = {}; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override { return tooltipAt (getMouseXYRelative()); }
    juce::String tooltipAt (juce::Point<int> p);   // v0.40.1: erillään testiä varten
    int testAllTooltips();                         // jokaisen elementin vihje (testit); palauttaa käydyt kohdat
    void poll();                                  // mittarit (editorin ajastin, 30 Hz)
    void resetMeters();                           // näkymään tultaessa: vanhat huiput pois
    std::function<void()> changed;                // arvo muuttui (esikatselu, muut näkymät)
    std::function<void (int)> openPad;            // tuplaklikkaus nimeen: padin editori

    // liuskat: 0..15 padit, 16 = REV, 17 = DLY, 18 = master
    static constexpr int kRev = 16, kDly = 17, kMaster = 18, kStrips = 19;
    // eQ0..eQ4 = kiinteät pikasäätimet, eQ5..eQ6 = omat (padi: pQuick1, pQuick2; master: A/B ja LUFS)
    enum Elem { eNone = -1, eName = 0, eQ0, eQ1, eQ2, eQ3, eQ4, eQ5, eQ6, eFx, eRev, eDly, ePan, eFader, eMute, eSolo, eInfo };
    struct Hit { int strip = -1, elem = eNone; };

private:
    struct Ctl { const pum::Desc* d = nullptr; std::function<float()> get; std::function<void (float)> set; };
    juce::Rectangle<int> stripRect (int s) const;
    juce::Rectangle<int> elemRect (int s, int e) const;
    Hit hitTest (juce::Point<int> p) const;
    Ctl control (int s, int e) const;             // säädettävä arvo (d == nullptr: ei säädintä)
    int layerOf (int pad) const;                  // ensimmäinen käytössä oleva kerros, -1 = ei
    float yOfDb (juce::Rectangle<int> track, float db) const;
    void paintStrip (juce::Graphics&, int s);
    void paintMini (juce::Graphics&, juce::Rectangle<int> r, const Ctl& c, const char* label, bool hover);
    void paintMeter (juce::Graphics&, juce::Rectangle<int> r, float db, float holdDb);
    void groupDelta (int strip, float deltaDb);   // kanavaryhmä: muut saman ryhmän faderit samaa matkaa
    void slotMenu (int strip, int slot);          // oma pikasäädin: valitse kerroksen parametri
    Ctx& ctx;
    Hit drag; float dragNorm = 0, dragY0 = 0;
    bool favPage = false;                         // pikasäädinrivit 1-5: false = oletukset, true = generaattorin suosikit (v0.27)
    juce::Rectangle<int> favRect() const;         // sivunvaihdin alarivillä (näkyy vain, kun suosikkeja on)
    std::array<float, kStrips> lvl {}, hold {}, holdAge {};   // dB
    float lvlR = -100, holdR = -100, holdAgeR = 0;           // masterin oikea kanava
    bool clip = false;
    std::array<float, 16> gr {};
    std::array<float, 18> sc {};   // v0.39: sidechain-vaimennus (padit, REV, DLY)
    float lufsMv = -100, lufsSv = -100, lufsIv = -100;
    int lufsTick = 0;
};

// välilehdet F12-näkymän yläpuolelle: CHAIN (valitun padin ketju) | MIXER
class MixTabs : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { const int p = e.x < 66 ? 0 : 1; if (onPage) onPage (p); }
    int page = 0;
    std::function<void (int)> onPage;
};
} // namespace ui

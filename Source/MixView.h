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

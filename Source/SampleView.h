// SAMPLER-MODUULI: samplepaneeli (oikea yläkulma, kun kerroksen generaattori on SAMPLE). Katso SampleGen.h.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginEditor.h"

namespace ui
{
class SamplePanel : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    explicit SamplePanel (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { drag = -1; }
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    std::function<void()> loaded;          // editori: päivitä kaikki
    // lataa tiedosto padin kerrokseen ja kerro tulos tilarivillä (myös padiruudukon pudotus käyttää tätä)
    static void loadInto (Ctx& ctx, int pad, int layer, const juce::File& f);
    static bool isAudioFile (const juce::String& path);

private:
    enum Btn { bLoad = 0, bZoom, bAuto, bListen, bCount };
    juce::Rectangle<int> wave() const { return { 8, 26, getWidth() - 16, 134 }; }
    juce::Rectangle<int> btn (int b) const;
    const ksamp::SampleData* data() const;
    // näkyvä alue lähdenäytteinä
    void viewRange (const ksamp::SampleData& d, double& a, double& b) const;
    double xToSample (float x, double a, double b) const;
    float sampleToX (double s, double a, double b) const;
    void markers (const ksamp::SampleData& d, double& st, double& en, double& sp) const;
    void chooseFile();

    Ctx& ctx;
    bool zoom = false, dropHover = false;
    int drag = -1;   // 0 = alku, 1 = loppu, 2 = jako
    std::unique_ptr<juce::FileChooser> chooser;
    // aaltomuodon välimuisti
    const ksamp::SampleData* cacheData = nullptr; double cacheA = -1, cacheB = -1; int cacheW = 0;
    std::vector<float> cacheMin, cacheMax;
};
} // namespace ui

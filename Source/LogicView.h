// LOGIC-MODUULI: logiikkasekvensserin näkymä (sekvensserisivun LOGIC-välilehti). Katso LogicSeq.h.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace ui
{
// STEP / LOGIC -välilehdet sekvensserisivun otsikkorivillä
class PageTabs : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int page = 0;                       // 0 = STEP, 1 = LOGIC
    std::function<void (int)> onPage;
private:
    juce::Rectangle<int> tab (int i) const { return { i * 66, 0, 62, getHeight() }; }
};

class LogicView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit LogicView (PumProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override { layout(); }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void poll();                        // editorin ajastimesta: soittokohta
    std::function<void (const juce::String&)> status;

private:
    enum Style { sRow, sValue, sBox, sBit, sButton, sSlot };
    struct Cell { juce::Rectangle<int> r; int idx; int bit; Style style; const char* label; };
    void layout();
    int cellAt (juce::Point<int> p) const;
    float get (int idx) const { return proc.logic.get (idx); }
    void set (int idx, float v);
    void stepValue (int idx, int delta, bool wrap);
    juce::String valueText (int idx) const;
    void button (int which);
    void paintPattern (juce::Graphics&);
    juce::Rectangle<int> patternArea() const { return { 0, 252, getWidth(), getHeight() - 252 }; }

    PumProcessor& proc;
    std::vector<Cell> cells;
    int hover = -1, dragCell = -1, dragStart = 0;
    float dragValue = 0; bool dragged = false;
    long shownStep = -2;
    int exampleShown = -1;
    int shownSlot = -2;
};
} // namespace ui

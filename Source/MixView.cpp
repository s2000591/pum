// MIXER-MODUULI: EQ-käyrä. Katso MixView.h.
#include "MixView.h"
#include "Mixer.h"

namespace ui
{
using namespace pum;

float EqGraph::get (int idx) const { return ctx.proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].load(); }
void EqGraph::set (int idx, float v) { ctx.proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].store (v); if (changed) changed(); repaint(); }

float EqGraph::xOf (double hz) const
{
    const auto r = plot();
    return r.getX() + r.getWidth() * (float) (std::log (std::clamp (hz, 20.0, 20000.0) / 20.0) / std::log (1000.0));
}
double EqGraph::hzOf (float x) const
{
    const auto r = plot();
    return 20.0 * std::pow (1000.0, std::clamp ((double) (x - r.getX()) / r.getWidth(), 0.0, 1.0));
}
float EqGraph::yOf (double db) const { const auto r = plot(); return r.getCentreY() - (float) (db / kMaxDb) * r.getHeight() * 0.5f; }
double EqGraph::dbOf (float y) const { const auto r = plot(); return std::clamp ((double) (r.getCentreY() - y) / (r.getHeight() * 0.5) * kMaxDb, -kMaxDb, kMaxDb); }

juce::Point<float> EqGraph::point (int b) const
{
    const int t = (int) std::lround (get (pEq (b, eqT)));
    const bool cut = t == kfx::eqLowCut || t == kfx::eqHighCut;
    return { xOf (get (pEq (b, eqF))), yOf (cut ? 0.0 : get (pEq (b, eqG))) };
}
int EqGraph::hitBand (juce::Point<float> p) const
{
    int best = -1; float bd = 14.0f;
    for (int b = 0; b < 3; ++b)
    {
        if ((int) std::lround (get (pEq (b, eqT))) == kfx::eqOff) continue;
        const float d = point (b).getDistanceFrom (p);
        if (d < bd) { bd = d; best = b; }
    }
    return best;
}

void EqGraph::paint (juce::Graphics& g)
{
    PalScope ps (areaForX (getX()));
    const auto& c = pal();
    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.5f)); g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.0f);
    g.setFont (mono (12.0f));
    // ruudukko
    for (double hz : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const float x = xOf (hz);
        g.setColour (c.dim.withAlpha (0.35f)); g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        if (hz == 100.0 || hz == 1000.0 || hz == 10000.0)
        { g.setColour (c.dim); g.drawText (hz >= 1000 ? juce::String ((int) (hz / 1000)) + "k" : juce::String ((int) hz), (int) x - 20, (int) r.getBottom(), 40, 12, juce::Justification::centred); }
    }
    for (double db : { -12.0, -6.0, 0.0, 6.0, 12.0 })
    {
        g.setColour (c.dim.withAlpha (db == 0.0 ? 0.7f : 0.3f)); g.drawHorizontalLine ((int) yOf (db), r.getX(), r.getRight());
        if (db != 0.0) { g.setColour (c.dim); g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), (int) r.getX() + 2, (int) yOf (db) - 12, 30, 12, juce::Justification::left); }
    }
    // vaste samoista kertoimista kuin ääni
    kfx::ParamEq eq; eq.prepare (ctx.proc.currentSampleRate() > 0 ? ctx.proc.currentSampleRate() : 48000.0);
    float p[kPadFloats]; for (int i = 0; i < kPadFloats; ++i) p[i] = get (i);
    for (int b = 0; b < 3; ++b) eq.set (b, eqBandFrom (p, b));
    juce::Path path; juce::Path fill;
    for (int i = 0; i <= (int) r.getWidth(); i += 2)
    {
        const float x = r.getX() + (float) i;
        const float y = juce::jlimit (r.getY(), r.getBottom(), yOf (eq.magnitudeDb (hzOf (x))));
        if (i == 0) { path.startNewSubPath (x, y); fill.startNewSubPath (x, yOf (0.0)); }
        path.lineTo (x, y); fill.lineTo (x, y);
    }
    fill.lineTo (r.getRight(), yOf (0.0)); fill.closeSubPath();
    g.setColour (c.mid.withAlpha (0.18f)); g.fillPath (fill);
    g.setColour (c.bright); g.strokePath (path, juce::PathStrokeType (1.6f));
    // pisteet
    for (int b = 0; b < 3; ++b)
    {
        const int t = (int) std::lround (get (pEq (b, eqT)));
        if (t == kfx::eqOff) continue;
        const auto pt = point (b);
        g.setColour (drag == b ? c.bright : c.mid); g.fillEllipse (pt.x - 6, pt.y - 6, 12, 12);
        g.setColour (c.bg); g.setFont (mono (11.0f, true));
        g.drawText (juce::String (b + 1), (int) pt.x - 6, (int) pt.y - 6, 12, 12, juce::Justification::centred);
    }
    g.setColour (c.mid); g.setFont (mono (12.5f, true));
    g.drawText ("PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + " EQ", 8, 2, 200, 14, juce::Justification::left);
    if (drag >= 0)
    {
        g.setColour (c.bright); g.setFont (mono (12.5f));
        const double hz = get (pEq (drag, eqF));
        g.drawText (juce::String (kfx::eqTypeName ((int) std::lround (get (pEq (drag, eqT))))) + "  "
                    + (hz >= 1000 ? juce::String (hz / 1000.0, 2) + " kHz" : juce::String (hz, 0) + " Hz") + "  "
                    + juce::String (get (pEq (drag, eqG)), 1) + " dB  Q " + juce::String (get (pEq (drag, eqQ)), 2),
                    getWidth() - 330, 2, 322, 14, juce::Justification::right);
    }
}

void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    drag = hitBand (e.position);
    if (e.mods.isPopupMenu())
    {
        const int b = drag >= 0 ? drag : [&] { int best = 0; float bd = 1e9f; for (int k = 0; k < 3; ++k) { const float d = std::abs (point (k).x - e.position.x); if (d < bd) { bd = d; best = k; } } return best; }();
        drag = -1;
        juce::PopupMenu m;
        for (int t = 0; t < kfx::eqCount; ++t) m.addItem (t + 1, kfx::eqTypeName (t), true, (int) std::lround (get (pEq (b, eqT))) == t);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, b] (int r) { if (r > 0) set (pEq (b, eqT), (float) (r - 1)); });
        return;
    }
    repaint();
}
void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (drag < 0) return;
    const bool fine = e.mods.isShiftDown();
    const auto pt = point (drag);
    const float tx = fine ? pt.x + (e.position.x - pt.x) * 0.2f : e.position.x;
    const float ty = fine ? pt.y + (e.position.y - pt.y) * 0.2f : e.position.y;
    set (pEq (drag, eqF), (float) hzOf (tx));
    const int t = (int) std::lround (get (pEq (drag, eqT)));
    if (t != kfx::eqLowCut && t != kfx::eqHighCut) set (pEq (drag, eqG), (float) (std::round (dbOf (ty) * 10.0) / 10.0));
}
void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int b = hitBand (e.position);
    if (b >= 0) set (pEq (b, eqG), 0.0f);
}
void EqGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int b = hitBand (e.position);
    if (b < 0) return;
    const float q = get (pEq (b, eqQ)) * std::pow (1.25f, w.deltaY > 0 ? 1.0f : -1.0f);
    set (pEq (b, eqQ), juce::jlimit (0.1f, 10.0f, q));
}
} // namespace ui

// Iskun aaltomuoto ja spektri (HitView).
// Jaettu PluginEditor.cpp:stä v0.38.1 (ei toiminnallisia muutoksia).
#include "PluginEditor.h"
#include "LogicView.h"   // LOGIC-MODUULI
#include "SampleView.h"  // SAMPLER-MODUULI
#include "MixView.h"     // MIXER-MODUULI
#include "Uutta.h"      // uusien ominaisuuksien NEW-merkit
#include "Styles.h"      // TYYLI-MODUULI
#include "BinaryData.h"
#include "ui/Tooltip.h"
#include <complex>

using namespace pum;

namespace ui
{
// ---------------------------------------------------------------------------
// Iskunäkymä: aaltomuoto, purskepylväät (vedettävät), hännän alku ja spektri
void HitView::setPreview (std::vector<float> l, std::vector<float> r, int n, double fs)
{
    L = std::move (l); R = std::move (r); len = n; rate = fs;
    float pk = 0; for (int i = 0; i < len; ++i) pk = std::max (pk, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
    peakDb = 20.0f * std::log10 (pk + 1e-9f);
    // spektri: FFT (Hann-ikkuna) ja tehon keskiarvo logaritmisilla kaistoilla -> tasainen käyrä
    spec.assign (120, -120.0f);
    int N = 1;
    while (N < std::min (len, 32768)) N <<= 1;
    if (len > 64)
    {
        std::vector<std::complex<float>> x ((size_t) N);
        for (int i = 0; i < N; ++i)
        {
            const float v = i < len ? 0.5f * (L[(size_t) i] + R[(size_t) i]) : 0.0f;
            const float w = i < len ? 0.5f - 0.5f * std::cos (2.0f * (float) kPi * i / (float) std::max (1, len - 1)) : 0.0f;
            x[(size_t) i] = { v * w, 0.0f };
        }
        for (int i = 1, j = 0; i < N; ++i)   // bittikääntö
        {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (x[(size_t) i], x[(size_t) j]);
        }
        for (int m = 2; m <= N; m <<= 1)
        {
            const std::complex<float> wm = std::polar (1.0f, -2.0f * (float) kPi / (float) m);
            for (int k = 0; k < N; k += m)
            {
                std::complex<float> w (1.0f, 0.0f);
                for (int j = 0; j < m / 2; ++j)
                {
                    const auto t = w * x[(size_t) (k + j + m / 2)], u = x[(size_t) (k + j)];
                    x[(size_t) (k + j)] = u + t; x[(size_t) (k + j + m / 2)] = u - t;
                    w *= wm;
                }
            }
        }
        const double binHz = rate / N;
        std::vector<float> raw (120, -120.0f);
        for (int b = 0; b < 120; ++b)
        {
            const double f0 = 40.0 * std::pow (500.0, b / 120.0), f1 = 40.0 * std::pow (500.0, (b + 1) / 120.0);
            int k0 = (int) (f0 / binHz), k1 = std::max (k0 + 1, (int) (f1 / binHz));
            k1 = std::min (k1, N / 2);
            double pw = 0; int cnt = 0;
            for (int k = k0; k < k1; ++k) { pw += std::norm (x[(size_t) k]); ++cnt; }
            if (cnt > 0) raw[(size_t) b] = (float) (10.0 * std::log10 (pw / cnt + 1e-14));
        }
        for (int b = 0; b < 120; ++b)
        {
            float acc = 0; int n = 0;
            for (int k = b - 1; k <= b + 1; ++k) if (k >= 0 && k < 120) { acc += raw[(size_t) k]; ++n; }
            spec[(size_t) b] = acc / (float) n;
        }
    }
    repaint();
}
juce::Rectangle<float> HitView::waveArea() const { return getLocalBounds().toFloat().withTrimmedTop (22).withTrimmedBottom (getHeight() * 0.3f).withTrimmedLeft (10).withTrimmedRight (2); }
juce::Rectangle<float> HitView::specArea() const { auto r = getLocalBounds().toFloat(); return r.withTrimmedTop (r.getHeight() * 0.7f + 4).withTrimmedBottom (14).withTrimmedLeft (10).withTrimmedRight (2); }
float HitView::viewMs() const
{
    auto s = const_cast<HitView*> (this)->ctx.snap();
    if (isSynthGen ((int) s[iGen]))   // symbaali / kick / virveli: alku lähikuvana tai koko soitto
        return full ? juce::jlimit (60.0f, 2500.0f, (float) (len * 1000.0 / rate) * 1.05f) : ((int) s[iGen] == gKick ? 80.0f : 60.0f);
    EnvTable bt; bt.build (envFrom (s, eBurst));
    const auto sc = computeSchedule (s, bt, nullptr);
    float end = 0;
    for (int b = 0; b < sc.n; ++b) end = std::max (end, sc.t[b] + sc.len[b]);
    if (! full) return juce::jlimit (40.0f, 400.0f, end * 1.5f + 30.0f);   // purskeet lähikuvana
    end = std::max (end, (float) (len * 1000.0 / rate));
    return juce::jlimit (60.0f, 2500.0f, end * 1.1f);
}
void HitView::layoutBars (std::vector<Bar>& out, Schedule& sc) const
{
    auto s = const_cast<HitView*> (this)->ctx.snap();
    out.clear();
    if ((int) s[iGen] != gClap) { sc = Schedule(); return; }   // purskeet vain taputuksella
    EnvTable bt; bt.build (envFrom (s, eBurst));
    sc = computeSchedule (s, bt, nullptr);
    const auto a = waveArea();
    const float vm = viewMs();
    out.clear();
    for (int b = 0; b < sc.n; ++b)
    {
        const float x = a.getX() + a.getWidth() * sc.t[b] / vm;
        out.push_back ({ x, a.getBottom() - a.getHeight() * 0.48f * sc.lvl[b], a.getBottom() });
    }
}
void HitView::paint (juce::Graphics& g)
{
    PalScope ps (1);
    const auto& c = pal();
    const bool crt = ctx.proc.crtOn();
    auto all = getLocalBounds().toFloat();
    box (g, all);
    const auto a = waveArea();
    const float vm = viewMs();
    const int gnow = (int) ctx.get (iGen);
    const bool cym = isSynthGen (gnow);
    // ruudukko
    const float gridMs = vm > 1200 ? 200 : vm > 500 ? 100 : vm > 200 ? 50 : vm > 80 ? 20 : 10;
    g.setFont (mono (11.5f));
    for (float ms = 0; ms <= vm; ms += gridMs)
    {
        const float x = a.getX() + a.getWidth() * ms / vm;
        g.setColour (c.dim.withAlpha (0.35f)); g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        g.setColour (c.dim); g.drawText (juce::String ((int) ms), (int) x + 2, (int) a.getY() - 1, 50, 12, juce::Justification::left);
    }
    g.setColour (c.dim.withAlpha (0.5f)); g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());
    // otsikko
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText ("HIT", 6, 3, 40, 16, juce::Justification::left);
    g.setColour (c.bright);
    g.drawText (juce::String (juce::roundToInt (len * 1000.0 / rate)) + " ms   peak " + juce::String (peakDb, 1) + " dB", 46, 3, 300, 16, juce::Justification::left);
    // zoom: purskeet / koko isku
    for (int i = 0; i < 2; ++i)
    {
        const auto zr = zoomTab (i);
        if ((i == 1) == full) { g.setColour (c.mid); g.fillRect (zr); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (zr, 1); g.setColour (c.mid); }
        g.setFont (mono (11.5f, true));
        g.drawText (i == 0 ? (cym ? "ATTACK" : "BURSTS") : "FULL", zr, juce::Justification::centred);
    }
    g.setColour (c.dim); g.setFont (mono (11.5f));
    g.drawText (gnow == gHat ? "909 ROM cymbal" : gnow == gPerc ? juce::String ("perc ") + percModelNames()[juce::jlimit (0, kdrum::Perc::mCount - 1, (int) ctx.get (iPcModel))] : gnow == gSample ? juce::String ("sample") : gnow == gSnare ? juce::String ("snare") : gnow == gKick ? juce::String ("kick ") + kickModelNames()[juce::jlimit (0, 7, (int) ctx.get (iKModel))] : "drag bars: time / level", getWidth() - 330, 3, 180, 16, juce::Justification::right);

    // aaltomuoto (min/max pikselisarakkeittain)
    if (len > 1)
    {
        juce::Path p;
        const int W = (int) a.getWidth();
        std::vector<float> mx ((size_t) W), mn ((size_t) W);
        for (int x = 0; x < W; ++x)
        {
            const int i0 = (int) ((double) x / W * vm * 0.001 * rate), i1 = (int) ((double) (x + 1) / W * vm * 0.001 * rate);
            float hi = 0, lo = 0;
            for (int i = i0; i < std::min (i1 + 1, len); ++i) { const float v = 0.5f * (L[(size_t) i] + R[(size_t) i]); hi = std::max (hi, v); lo = std::min (lo, v); }
            mx[(size_t) x] = hi; mn[(size_t) x] = lo;
        }
        const float half = a.getHeight() * 0.5f, cy = a.getCentreY();
        p.startNewSubPath (a.getX(), cy);
        for (int x = 0; x < W; ++x) p.lineTo (a.getX() + x, cy - half * std::min (1.0f, mx[(size_t) x]));
        for (int x = W - 1; x >= 0; --x) p.lineTo (a.getX() + x, cy - half * std::max (-1.0f, mn[(size_t) x]));
        p.closeSubPath();
        g.setColour (c.mid.withAlpha (0.28f)); g.fillPath (p);
        if (crt) { g.setColour (c.mid.withAlpha (0.18f)); g.strokePath (p, juce::PathStrokeType (3.0f)); }
        g.setColour (c.mid); g.strokePath (p, juce::PathStrokeType (1.0f));
    }

    // purskepylväät + häntä + swell
    std::vector<Bar> bars; Schedule sc;
    layoutBars (bars, sc);
    if (sc.swellLen > 0)
    {
        const float x0 = a.getX() + a.getWidth() * sc.swellStart / vm, x1 = a.getX() + a.getWidth() * sc.t0 / vm;
        g.setColour (c.dim.withAlpha (0.25f)); g.fillRect (juce::Rectangle<float> (x0, a.getY(), x1 - x0, a.getHeight()));
        g.setColour (c.dim); g.drawText ("SWELL", (int) x0 + 2, (int) a.getBottom() - 14, 60, 12, juce::Justification::left);
    }
    if (sc.tailLen > 0)
    {
        const float x = a.getX() + a.getWidth() * sc.tailStart / vm, x2 = a.getX() + a.getWidth() * (sc.tailStart + sc.tailLen) / vm;
        g.setColour (c.dim);
        const float dash[] = { 3.0f, 3.0f };
        g.drawDashedLine ({ x, a.getY() + 12, x, a.getBottom() }, dash, 2, 1.0f);
        g.drawLine (x, a.getBottom() - 3, std::min (x2, a.getRight()), a.getBottom() - 3, 1.0f);
        g.drawText ("TAIL", (int) x + 3, (int) a.getY() + 12, 40, 12, juce::Justification::left);
    }
    for (int b = 0; b < (int) bars.size(); ++b)
    {
        const auto& br = bars[(size_t) b];
        const bool hot = b == hoverBar || b == dragBar;
        g.setColour (hot ? c.bright : c.mid);
        g.drawLine (br.x, br.top, br.x, br.bottom, hot ? 2.0f : 1.5f);
        g.fillRect (juce::Rectangle<float> (br.x - 4, br.top - 4, 8, 8));
        g.setColour (c.bg); g.setFont (mono (9.5f, true));
        g.drawText (juce::String (b + 1), juce::Rectangle<float> (br.x - 4, br.top - 4, 8, 8), juce::Justification::centred);
    }

    // spektri
    const auto s = specArea();
    g.setColour (c.dim.withAlpha (0.5f)); g.drawHorizontalLine ((int) s.getY() - 2, s.getX(), s.getRight());
    g.setFont (mono (11.0f)); g.setColour (c.dim);
    for (float f : { 100.0f, 1000.0f, 10000.0f })
    {
        const float x = s.getX() + s.getWidth() * std::log (f / 40.0f) / std::log (500.0f);
        g.drawVerticalLine ((int) x, s.getY(), s.getBottom());
        g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x + 2, (int) s.getBottom(), 30, 12, juce::Justification::left);
    }
    g.drawText ("SPECTRUM", (int) s.getRight() - 70, (int) s.getBottom(), 70, 12, juce::Justification::right);
    if (! spec.empty())
    {
        float top = -200; for (float v : spec) top = std::max (top, v);
        juce::Path p;
        for (int b = 0; b < (int) spec.size(); ++b)
        {
            const float x = s.getX() + s.getWidth() * b / 119.0f;
            const float y = s.getBottom() - s.getHeight() * juce::jlimit (0.0f, 1.0f, (spec[(size_t) b] - (top - 60.0f)) / 60.0f);
            if (b == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        if (crt) { g.setColour (c.mid.withAlpha (0.2f)); g.strokePath (p, juce::PathStrokeType (3.0f)); }
        g.setColour (c.mid); g.strokePath (p, juce::PathStrokeType (1.2f));
    }
    if (crt)
    {
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        for (int y = 1; y < getHeight(); y += 3) g.drawHorizontalLine (y, 1.0f, (float) getWidth() - 1);
    }
}
void HitView::mouseMove (const juce::MouseEvent& e)
{
    std::vector<Bar> bars; Schedule sc; layoutBars (bars, sc);
    int h = -1;
    for (int b = 0; b < (int) bars.size(); ++b)
        if (std::abs (e.position.x - bars[(size_t) b].x) < 7 && e.position.y >= bars[(size_t) b].top - 8 && e.position.y <= bars[(size_t) b].bottom) h = b;
    if (h != hoverBar) { hoverBar = h; repaint(); }
    setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}
void HitView::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 2; ++i) if (zoomTab (i).contains (e.getPosition())) { full = i == 1; repaint(); return; }
    mouseMove (e);
    dragBar = hoverBar;
    if (dragBar >= 0) { dragT0 = ctx.get (iBarT + dragBar); dragL0 = ctx.get (iBarL + dragBar); }
    else if (! e.mods.isPopupMenu()) ctx.proc.hitFromUi (ctx.pad, ctx.proc.lastVel[(size_t) ctx.pad].load());   // klikkaus tyhjään = soita
}
void HitView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragBar < 0) return;
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    const float dms = (float) e.getDistanceFromDragStartX() / waveArea().getWidth() * viewMs() * fine;
    const float dl = -(float) e.getDistanceFromDragStartY() / (waveArea().getHeight() * 0.48f) * fine;
    ctx.set (iBarT + dragBar, juce::jlimit (-30.0f, 30.0f, dragT0 + dms));
    ctx.set (iBarL + dragBar, juce::jlimit (0.0f, 2.0f, dragL0 + dl));
    repaint();
}
void HitView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (hoverBar < 0) return;
    ctx.set (iBarT + hoverBar, 0.0f); ctx.set (iBarL + hoverBar, 1.0f); repaint();
}
} // namespace ui

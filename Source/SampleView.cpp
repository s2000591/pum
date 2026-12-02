// SAMPLER-MODUULI: samplepaneeli. Katso SampleView.h ja docs/SAMPLERI.md (Toteutettu).
#include "SampleView.h"

namespace ui
{
using namespace pum;

static juce::String noteName (double hz)
{
    if (hz <= 0.0) return "-";
    int n; double c; ksamp::hzToNote (hz, n, c);
    static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int oct = n / 12 - 1;
    return juce::String (nm[((n % 12) + 12) % 12]) + juce::String (oct) + " " + (c >= 0 ? "+" : "") + juce::String (juce::roundToInt (c)) + "c  ("
           + juce::String (hz, 1) + " Hz)";
}

bool SamplePanel::isAudioFile (const juce::String& path)
{
    const auto e = juce::File (path).getFileExtension().toLowerCase();
    return e == ".wav" || e == ".aif" || e == ".aiff" || e == ".flac" || e == ".ogg" || e == ".mp3";
}

void SamplePanel::loadInto (Ctx& ctx, int pad, int layer, const juce::File& f)
{
    const auto err = ctx.proc.loadSample (pad, layer, f);
    if (ctx.status) ctx.status (err.isNotEmpty() && ! err.startsWith ("CUT") ? err : "LOADED " + f.getFileName() + " TO PAD " + juce::String (pad + 1) + " LAYER " + juce::String (layer + 1) + (err.isNotEmpty() ? "  (" + err + ")" : juce::String()));
    if (ctx.dataChanged) ctx.dataChanged();
}

const ksamp::SampleData* SamplePanel::data() const
{
    const auto* d = ctx.proc.sampleBank.get ((int) std::lround (const_cast<Ctx&> (ctx).get (iSmId)));
    return d;
}

juce::Rectangle<int> SamplePanel::btn (int b) const
{
    if (b == bLoad) return { getWidth() - 70, 3, 62, 18 };
    const int w[] = { 0, 90, 100, 130 }, x[] = { 0, 8, 104, 210 };
    return { x[b], 210, w[b], 18 };
}

void SamplePanel::markers (const ksamp::SampleData& d, double& st, double& en, double& sp) const
{
    auto& c = const_cast<Ctx&> (ctx);
    st = std::min (c.get (iSmStart), c.get (iSmEnd)) * d.length;
    en = std::max (c.get (iSmStart), c.get (iSmEnd)) * d.length;
    const double s = c.get (iSmSplitMs) * 0.001 * d.rate;
    sp = c.get (iSmReverse) > 0.5f ? en - s : st + s;
}

void SamplePanel::viewRange (const ksamp::SampleData& d, double& a, double& b) const
{
    a = 0; b = d.length;
    if (! zoom) return;
    double st, en, sp; markers (d, st, en, sp);
    const double span = std::max (0.05 * d.rate, 4.0 * std::abs (sp - (const_cast<Ctx&> (ctx).get (iSmReverse) > 0.5f ? en : st)));
    if (const_cast<Ctx&> (ctx).get (iSmReverse) > 0.5f) { b = en; a = std::max (0.0, en - span); }
    else { a = st; b = std::min ((double) d.length, st + span); }
}
double SamplePanel::xToSample (float x, double a, double b) const { const auto w = wave(); return a + (b - a) * juce::jlimit (0.0, 1.0, (double) (x - w.getX()) / w.getWidth()); }
float SamplePanel::sampleToX (double s, double a, double b) const { const auto w = wave(); return (float) (w.getX() + w.getWidth() * (s - a) / std::max (1.0, b - a)); }

void SamplePanel::paint (juce::Graphics& g)
{
    const auto& c = pal();
    g.setColour (c.dim); g.drawRect (getLocalBounds().toFloat(), 1.0f);
    const auto* d = data();
    const int id = (int) std::lround (ctx.get (iSmId));
    const juce::String path (ctx.proc.sampleBank.path (id));
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText ("SAMPLE", 8, 3, 70, 18, juce::Justification::left);
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText (path.isEmpty() ? juce::String ("-") : juce::File (path).getFileName(), 78, 3, getWidth() - 160, 18, juce::Justification::left);
    // napit
    static const char* bn[] = { "LOAD", "", "AUTO SPLIT", "" };
    const int listen = juce::roundToInt (ctx.get (iSmListen));
    for (int b = 0; b < bCount; ++b)
    {
        const auto r = btn (b);
        const bool lit = (b == bZoom && zoom) || (b == bListen && listen != 0);
        if (lit) { g.setColour (c.mid); g.fillRect (r); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (r, 1); g.setColour (c.mid); }
        g.setFont (mono (12.5f, true));
        juce::String t = bn[b];
        if (b == bZoom) t = zoom ? "ZOOM: HIT" : "ZOOM: FULL";
        if (b == bListen) t = "LISTEN: " + juce::String (listen == 1 ? "HIT" : listen == 2 ? "BODY" : "BOTH");
        g.drawText (t, r, juce::Justification::centred);
    }
    const auto w = wave();
    g.setColour (c.dim.withAlpha (0.5f)); g.drawRect (w.toFloat(), 1.0f);
    if (d == nullptr || d->length < 4)
    {
        g.setColour (dropHover ? c.bright : c.mid); g.setFont (mono (14.0f));
        g.drawFittedText (id > 0 && path.isNotEmpty() ? "MISSING FILE:\n" + path : juce::String ("drop an audio file here or on a pad,\nor click LOAD"),
                          w.reduced (10), juce::Justification::centred, 3);
        return;
    }
    double a, b; viewRange (*d, a, b);
    // aaltomuoto (min / max pikselisarakkeittain, välimuistissa)
    const int W = w.getWidth();
    if (cacheData != d || cacheA != a || cacheB != b || cacheW != W)
    {
        cacheData = d; cacheA = a; cacheB = b; cacheW = W;
        cacheMin.assign ((size_t) W, 0.0f); cacheMax.assign ((size_t) W, 0.0f);
        for (int x = 0; x < W; ++x)
        {
            const int i0 = (int) (a + (b - a) * x / W), i1 = std::max (i0 + 1, (int) (a + (b - a) * (x + 1) / W));
            float mn = 0, mx = 0;
            for (int i = i0; i < i1 && i < d->length; ++i)
                for (int ch = 0; ch < d->channels; ++ch) { const float v = d->ch[ch][(size_t) i]; mn = std::min (mn, v); mx = std::max (mx, v); }
            cacheMin[(size_t) x] = mn; cacheMax[(size_t) x] = mx;
        }
    }
    double st, en, sp; markers (*d, st, en, sp);
    const float sc = 0.5f * (float) w.getHeight() / std::max (0.05f, d->peak);
    const float cy = (float) w.getCentreY();
    for (int x = 0; x < W; ++x)
    {
        const double si = a + (b - a) * (x + 0.5) / W;
        const bool in = si >= st && si <= en;
        const bool hit = ctx.get (iSmSplit) > 0.5f && in && (ctx.get (iSmReverse) > 0.5f ? si >= sp : si <= sp);
        g.setColour (! in ? c.dim.withAlpha (0.5f) : hit ? c.bright : c.mid);
        g.drawVerticalLine (w.getX() + x, cy - cacheMax[(size_t) x] * sc, cy - cacheMin[(size_t) x] * sc + 1.0f);
    }
    // merkit
    // teksti: START alhaalla oikealla, END alhaalla vasemmalla, SPLIT ylhäällä
    auto mark = [&] (double s, const juce::String& t, bool dashed, bool hot, int where)
    {
        if (s < a || s > b) return;
        const float x = sampleToX (s, a, b);
        g.setColour (hot ? c.bright : c.mid);
        if (dashed) { const float dash[] = { 3.0f, 3.0f }; g.drawDashedLine ({ x, (float) w.getY(), x, (float) w.getBottom() }, dash, 2, 1.0f); }
        else g.drawVerticalLine ((int) x, (float) w.getY(), (float) w.getBottom());
        g.setFont (mono (11.5f));
        if (where == 0) g.drawText (t, (int) x + 3, w.getBottom() - 14, 90, 12, juce::Justification::left);
        else if (where == 1) g.drawText (t, (int) x - 93, w.getBottom() - 14, 90, 12, juce::Justification::right);
        else g.drawText (t, (int) x + 3, w.getY() + 2, 110, 12, juce::Justification::left);
    };
    mark (st, "START", false, drag == 0, 0);
    mark (en, "END", false, drag == 1, 1);
    if (ctx.get (iSmSplit) > 0.5f) mark (sp, "SPLIT " + juce::String (ctx.get (iSmSplitMs), 1) + " ms", true, drag == 2, 2);
    if (ctx.get (iSmReverse) > 0.5f) { g.setColour (c.mid); g.setFont (mono (11.5f)); g.drawText ("REVERSED", w.getRight() - 72, w.getY() + 2, 68, 12, juce::Justification::right); }
    // analyysi
    g.setFont (mono (12.5f)); g.setColour (c.mid);
    const juce::String l1 = juce::String (d->lengthMs(), 0) + " ms   " + juce::String (d->rate / 1000.0, 1) + " kHz " + (d->channels > 1 ? "stereo" : "mono")
                            + "   peak " + juce::String (20.0 * std::log10 (std::max (1e-6f, d->peak)), 1) + " dB   rms " + juce::String (20.0 * std::log10 (std::max (1e-6f, d->rms)), 1) + " dB";
    g.drawText (l1, 8, 164, getWidth() - 16, 16, juce::Justification::left);
    g.setColour (c.bright);
    g.drawText ("root " + noteName (d->rootHz) + "   hit ends ~" + juce::String (d->splitMs, 1) + " ms", 8, 182, getWidth() - 16, 16, juce::Justification::left);
    g.setColour (c.dim); g.setFont (mono (11.5f));
    g.drawText ("drag START / END / SPLIT   drop files here or on pads", 8, getHeight() - 18, getWidth() - 16, 16, juce::Justification::left);
}

void SamplePanel::mouseMove (const juce::MouseEvent& e)
{
    juce::String tip;
    if (btn (bLoad).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Lataa sample (WAV, AIFF, FLAC, OGG, MP3) tähän kerrokseen.");
    else if (btn (bZoom).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Koko sample tai iskun lähikuva (jakokohdan säätöön).");
    else if (btn (bAuto).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Jako päälle ja jakokohta transientin loppuun (analyysi).");
    else if (btn (bListen).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Kuuntele molemmat, vain isku tai vain runko.");
    else if (wave().contains (e.getPosition())) tip = juce::String::fromUTF8 ("Vedä alku-, loppu- tai jakokohtaa. Kirkas osa on isku.");
    setTooltip (tip);
}

void SamplePanel::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    juce::Component::SafePointer<SamplePanel> sp (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& fc)
    {
        if (sp == nullptr || ! fc.getResult().existsAsFile()) return;
        loadInto (sp->ctx, sp->ctx.pad, sp->ctx.layer, fc.getResult());
        sp->repaint();
        if (sp->loaded) sp->loaded();
    });
}

void SamplePanel::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (btn (bLoad).contains (p)) { chooseFile(); return; }
    if (btn (bZoom).contains (p)) { zoom = ! zoom; repaint(); return; }
    const auto* d = data();
    if (btn (bAuto).contains (p))
    {
        if (d) { ctx.set (iSmSplit, 1.0f); ctx.set (iSmSplitMs, (float) d->splitMs); if (loaded) loaded(); }
        repaint(); return;
    }
    if (btn (bListen).contains (p)) { ctx.set (iSmListen, (float) ((juce::roundToInt (ctx.get (iSmListen)) + 1) % 3)); if (loaded) loaded(); repaint(); return; }
    drag = -1;
    if (! d || ! wave().contains (p)) return;
    double a, b; viewRange (*d, a, b);
    double st, en, sp; markers (*d, st, en, sp);
    const float x = (float) p.x;
    float best = 8.0f;
    auto tryM = [&] (int m, double s) { const float dx = std::abs (sampleToX (s, a, b) - x); if (dx < best) { best = dx; drag = m; } };
    if (ctx.get (iSmSplit) > 0.5f) tryM (2, sp);
    tryM (0, st); tryM (1, en);
    repaint();
}

void SamplePanel::mouseDrag (const juce::MouseEvent& e)
{
    const auto* d = data();
    if (drag < 0 || ! d) return;
    double a, b; viewRange (*d, a, b);
    const double s = xToSample ((float) e.x, a, b);
    double st, en, sp; markers (*d, st, en, sp);
    const double minLen = 0.002 * d->rate;
    if (drag == 0) ctx.set (iSmStart, (float) (juce::jlimit (0.0, en - minLen, s) / d->length));
    else if (drag == 1) ctx.set (iSmEnd, (float) (juce::jlimit (st + minLen, (double) d->length, s) / d->length));
    else
    {
        const double ms = (ctx.get (iSmReverse) > 0.5f ? en - s : s - st) * 1000.0 / d->rate;
        ctx.set (iSmSplitMs, (float) juce::jlimit (0.5, 300.0, ms));
    }
    repaint();
    if (loaded) loaded();
}

bool SamplePanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (isAudioFile (f)) return true;
    return false;
}
void SamplePanel::filesDropped (const juce::StringArray& files, int, int)
{
    dropHover = false;
    for (auto& f : files) if (isAudioFile (f)) { loadInto (ctx, ctx.pad, ctx.layer, juce::File (f)); break; }
    repaint();
    if (loaded) loaded();
}
} // namespace ui

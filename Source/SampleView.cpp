// SAMPLER-MODUULI: samplepaneeli. Katso SampleView.h ja docs/SAMPLERI.md (Toteutettu).
#include "SampleView.h"
#include "Uutta.h"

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

juce::Array<juce::File> SamplePanel::audioFilesIn (const juce::File& dir)
{
    juce::Array<juce::File> out;
    for (const auto& e : juce::RangedDirectoryIterator (dir, false, "*", juce::File::findFiles))
        if (isAudioFile (e.getFile().getFullPathName()) && ! e.isHidden()) out.add (e.getFile());
    struct Cmp { static int compareElements (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()); } } cmp;
    out.sort (cmp);
    return out;
}

int SamplePanel::targetLayer (Ctx& ctx, int pad)
{
    auto gen = [&] (int l) { return (int) ctx.proc.kit.pad[(size_t) pad].layer[(size_t) l].v[iGen].load(); };
    if (pad == ctx.pad && gen (ctx.layer) == gSample) return ctx.layer;
    for (int l = 0; l < kLayers; ++l) if (gen (l) == gSample) return l;
    for (int l = 0; l < kLayers; ++l) if (gen (l) == gOff) return l;
    return pad == ctx.pad ? ctx.layer : 0;
}

void SamplePanel::stepFile (int delta)
{
    const juce::File cur (juce::String (ctx.proc.sampleBank.path ((int) std::lround (ctx.get (iSmId)))));
    if (cur.getFullPathName().isEmpty()) { if (ctx.status) ctx.status ("NO SAMPLE: load one first (BROWSE or LOAD)"); return; }
    const auto files = audioFilesIn (cur.getParentDirectory());
    if (files.isEmpty()) { if (ctx.status) ctx.status ("FOLDER NOT FOUND: " + cur.getParentDirectory().getFullPathName()); return; }
    int i = files.indexOf (cur);
    i = i < 0 ? 0 : (i + delta + files.size()) % files.size();
    const auto err = ctx.proc.loadSampleKeep (ctx.pad, ctx.layer, files[i]);
    if (ctx.status) ctx.status (err.isNotEmpty() ? err : juce::String (i + 1) + "/" + juce::String (files.size()) + "  " + files[i].getFileName());
    ctx.proc.hitFromUi (ctx.pad, 0.9f);
    if (ctx.dataChanged) ctx.dataChanged();
    repaint();
    if (loaded) loaded();
}

const ksamp::SampleData* SamplePanel::data() const
{
    const auto* d = ctx.proc.sampleBank.get ((int) std::lround (const_cast<Ctx&> (ctx).get (iSmId)));
    return d;
}

juce::Rectangle<int> SamplePanel::btn (int b) const
{
    if (b == bLoad) return { getWidth() - 56, 3, 50, 18 };
    if (b == bBrowse) return { getWidth() - 128, 3, 68, 18 };
    if (b == bNext) return { getWidth() - 156, 3, 24, 18 };
    if (b == bPrev) return { getWidth() - 184, 3, 24, 18 };
    const int w[] = { 0, 80, 86, 104 }, x[] = { 0, 8, 92, 182 };
    if (b == bLofi) return { 290, 210, std::max (60, getWidth() - 298), 18 };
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
    PalScope ps (areaForX (getX()));
    const auto& c = pal();
    g.setColour (c.dim); g.drawRect (getLocalBounds().toFloat(), 1.0f);
    const auto* d = data();
    const int id = (int) std::lround (ctx.get (iSmId));
    const juce::String path (ctx.proc.sampleBank.path (id));
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText ("SAMPLE", 8, 3, 70, 18, juce::Justification::left);
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText (path.isEmpty() ? juce::String ("-") : juce::File (path).getFileName(), 70, 3, getWidth() - 70 - 190, 18, juce::Justification::left);
    // napit
    static const char* bn[] = { "LOAD", "", "AUTO SPLIT", "", "<", ">", "BROWSE", "" };
    const int listen = juce::roundToInt (ctx.get (iSmListen));
    for (int b = 0; b < bCount; ++b)
    {
        const auto r = btn (b);
        const int mc = machineCharFor (ctx.get (iSmRate), ctx.get (iSmBits));
        const bool lit = (b == bZoom && zoom) || (b == bListen && listen != 0) || (b == bLofi && mc != 0);
        if (lit) { g.setColour (c.mid); g.fillRect (r); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (r, 1); g.setColour (c.mid); }
        g.setFont (mono (12.5f, true));
        juce::String t = bn[b];
        if (b == bZoom) t = zoom ? "ZOOM: HIT" : "ZOOM: FULL";
        if (b == bListen) t = "LISTEN: " + juce::String (listen == 1 ? "HIT" : listen == 2 ? "BODY" : "BOTH");
        if (b == bLofi) t = "LO-FI " + (mc < 0 ? juce::String ("CUSTOM") : juce::String (machineChars()[(size_t) mc].shortName));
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
        const bool hit = ctx.get (iSmSplit) > 0.5f && ctx.get (iSmSplitMode) < 0.5f && in && (ctx.get (iSmReverse) > 0.5f ? si >= sp : si <= sp);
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
    if (ctx.get (iSmSplit) > 0.5f && ctx.get (iSmSplitMode) < 0.5f) mark (sp, "SPLIT " + juce::String (ctx.get (iSmSplitMs), 1) + " ms", true, drag == 2, 2);
    if (ctx.get (iSmReverse) > 0.5f) { g.setColour (c.mid); g.setFont (mono (11.5f)); g.drawText ("REVERSED", w.getRight() - 72, w.getY() + 2, 68, 12, juce::Justification::right); }
    if (newOn (ctx) && pum::uutta::key ("env.sample")) newBadge (g, { (float) w.getX() + 2.0f, (float) w.getY() + 2.0f, 28.0f, 10.0f }, false);
    // soittokohta (v0.24): aika iskusta x näytetaajuus x sävel (sävelverhoa ei huomioida)
    if (playMs)
        if (const float ms = playMs(); ms >= 0.0f)
        {
            const double rate = d->rate * std::exp2 ((ctx.get (iSmTune) + ctx.get (iSmFine) / 100.0) / 12.0);
            const double pos = ctx.get (iSmReverse) > 0.5f ? en - ms * 0.001 * rate : st + ms * 0.001 * rate;
            if (pos >= st && pos <= en && pos >= a && pos <= b)
            {
                const float x = sampleToX (pos, a, b);
                g.setColour (c.bright.withAlpha (0.25f)); g.fillRect (juce::Rectangle<float> (x - 2.0f, (float) w.getY(), 4.0f, (float) w.getHeight()));
                g.setColour (c.bright); g.fillRect (juce::Rectangle<float> (x - 0.5f, (float) w.getY(), 1.5f, (float) w.getHeight()));
            }
        }
    // analyysi
    g.setFont (mono (12.5f)); g.setColour (c.mid);
    const juce::String l1 = juce::String (d->lengthMs(), 0) + " ms   " + juce::String (d->rate / 1000.0, 1) + " kHz " + (d->channels > 1 ? "stereo" : "mono")
                            + "   peak " + juce::String (20.0 * std::log10 (std::max (1e-6f, d->peak)), 1) + " dB   rms " + juce::String (20.0 * std::log10 (std::max (1e-6f, d->rms)), 1) + " dB";
    g.drawText (l1, 8, 164, getWidth() - 16, 16, juce::Justification::left);
    g.setColour (c.bright);
    juce::String l2 = "root " + noteName (d->rootHz);
    if (d->rootHz > 0 && std::abs (d->glide) >= 1.0)
        l2 << " (from " << noteName (d->startHz) << ", glide " << juce::String (d->glide, 1) << " st)";
    l2 << (d->splitFound ? "   hit ends ~" + juce::String (d->splitMs, 1) + " ms" : juce::String ("   no hit/body split"));
    g.drawText (l2, 8, 182, getWidth() - 16, 16, juce::Justification::left);
    g.setColour (c.dim); g.setFont (mono (11.5f));
    g.drawText ("drag START / END / SPLIT   drop files here or on pads", 8, getHeight() - 18, getWidth() - 16, 16, juce::Justification::left);
}

void SamplePanel::mouseMove (const juce::MouseEvent& e)
{
    juce::String tip;
    if (btn (bLoad).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Lataa sample (WAV, AIFF, FLAC, OGG, MP3) tähän kerrokseen järjestelmän tiedostoikkunasta.");
    else if (btn (bPrev).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Saman kansion edellinen sample (säätimet säilyvät). Pikanäppäin [");
    else if (btn (bNext).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Saman kansion seuraava sample (säätimet säilyvät). Pikanäppäin ]");
    else if (btn (bBrowse).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Samplejen selain (Ctrl+B): klikkaus lataa ja soittaa, nuolet selaavat.");
    else if (btn (bZoom).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Koko sample tai iskun lähikuva (jakokohdan säätöön).");
    else if (btn (bAuto).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Jako päälle ja jakokohta transientin loppuun (analyysi).");
    else if (btn (bListen).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Kuuntele molemmat, vain isku tai vain runko.");
    else if (btn (bLofi).contains (e.getPosition())) tip = juce::String::fromUTF8 ("Konehahmo: LO-FI-näytetaajuus mitatusta 80-luvun koneen kaistasta ja bitit. Asettaa RATE- ja BITS-palkit.");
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
    if (btn (bPrev).contains (p)) { stepFile (-1); return; }
    if (btn (bNext).contains (p)) { stepFile (1); return; }
    if (btn (bBrowse).contains (p)) { if (browse) browse(); return; }
    if (btn (bZoom).contains (p)) { zoom = ! zoom; repaint(); return; }
    const auto* d = data();
    if (btn (bAuto).contains (p))
    {
        if (d)
        {
            // jako vain, jos analyysi löysi iskun ja rungon (kohinaäänillä AUTO SPLIT kytkee jaon pois)
            ctx.set (iSmSplit, d->splitFound ? 1.0f : 0.0f);
            if (d->splitFound) ctx.set (iSmSplitMs, (float) d->splitMs);
            if (loaded) loaded();
        }
        repaint(); return;
    }
    if (btn (bLofi).contains (p))
    {
        juce::PopupMenu m;
        m.addSectionHeader ("LO-FI MACHINE (rate from measured bandwidth)");
        const int cur = machineCharFor (ctx.get (iSmRate), ctx.get (iSmBits));
        const auto& mc = machineChars();
        for (int i = 0; i < (int) mc.size(); ++i)
            m.addItem (i + 1, juce::String (mc[(size_t) i].name) + (i > 0 ? "   " + juce::String (mc[(size_t) i].rate / 1000.0f, 1) + " kHz " + juce::String ((int) mc[(size_t) i].bits) + " bit" : juce::String()), true, i == cur);
        juce::Component::SafePointer<SamplePanel> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            const auto& c = machineChars()[(size_t) r - 1];
            sp->ctx.set (iSmRate, c.rate); sp->ctx.set (iSmBits, c.bits);
            if (sp->loaded) sp->loaded();
            sp->repaint();
        });
        return;
    }
    if (btn (bListen).contains (p)) { ctx.set (iSmListen, (float) ((juce::roundToInt (ctx.get (iSmListen)) + 1) % 3)); if (loaded) loaded(); repaint(); return; }
    drag = -1;
    if (! d || ! wave().contains (p)) return;
    double a, b; viewRange (*d, a, b);
    double st, en, sp; markers (*d, st, en, sp);
    const float x = (float) p.x;
    float best = 8.0f;
    auto tryM = [&] (int m, double s) { const float dx = std::abs (sampleToX (s, a, b) - x); if (dx < best) { best = dx; drag = m; } };
    if (ctx.get (iSmSplit) > 0.5f && ctx.get (iSmSplitMode) < 0.5f) tryM (2, sp);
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

// ---------------------------------------------------------------------------
// Samplejen selain
struct SampleBrowser::Places : juce::ListBoxModel
{
    SampleBrowser& b;
    explicit Places (SampleBrowser& o) : b (o) {}
    int getNumRows() override { return (int) b.places.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        const auto& c = pal();
        if (row < 0 || row >= (int) b.places.size()) return;
        const bool here = b.places[(size_t) row].second == b.dir;
        if (sel || here) { g.setColour (here ? c.mid : c.dim); g.fillRect (0, 0, w, h); }
        g.setColour (here ? c.bg : row < b.numFixedPlaces ? c.mid : c.bright);
        g.setFont (mono (13.0f));
        g.drawText (b.places[(size_t) row].first, 6, 0, w - 8, h, juce::Justification::centredLeft);
    }
    void listBoxItemClicked (int row, const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) b.placeMenu (row); else b.pickPlace (row); }
};
struct SampleBrowser::Files : juce::ListBoxModel
{
    SampleBrowser& b;
    explicit Files (SampleBrowser& o) : b (o) {}
    int getNumRows() override { return b.entries.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        const auto& c = pal();
        if (! juce::isPositiveAndBelow (row, b.entries.size())) return;
        const auto& f = b.entries.getReference (row);
        const bool isDir = row < b.numDirs, cur = f == b.current;
        if (sel) { g.setColour (c.mid); g.fillRect (0, 0, w, h); }
        g.setColour (sel ? c.bg : isDir ? c.mid : c.bright);
        g.setFont (mono (13.0f, cur));
        g.drawText ((cur ? "> " : "  ") + f.getFileName() + (isDir ? "/" : ""), 4, 0, w - 120, h, juce::Justification::centredLeft);
        if (! isDir)
        {
            g.setColour (sel ? c.bg : c.dim);
            g.drawText (juce::String ((int) ((f.getSize() + 512) / 1024)) + " kB", w - 112, 0, 104, h, juce::Justification::centredRight);
        }
    }
    void selectedRowsChanged (int row) override { b.pickFile (row); }
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override { b.openRow (row); }
    void returnKeyPressed (int row) override { b.openRow (row); }
    void deleteKeyPressed (int) override { if (b.dir.getParentDirectory() != b.dir) b.setDir (b.dir.getParentDirectory(), b.dir); }
    void backgroundClicked (const juce::MouseEvent&) override {}
};

SampleBrowser::SampleBrowser (Ctx& c) : ctx (c)
{
    placesModel = std::make_unique<Places> (*this);
    filesModel = std::make_unique<Files> (*this);
    for (auto* l : { &placeList, &fileList })
    {
        l->setRowHeight (19);
        l->setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour (juce::ListBox::outlineColourId, pal().dim);
        l->setOutlineThickness (1);
        addAndMakeVisible (*l);
    }
    placeList.setModel (placesModel.get());
    fileList.setModel (filesModel.get());
    fileList.setWantsKeyboardFocus (true);
    refreshPlaces();
}
SampleBrowser::~SampleBrowser() { placeList.setModel (nullptr); fileList.setModel (nullptr); }

juce::Rectangle<int> SampleBrowser::btn (int b) const
{
    switch (b)
    {
        case bUp: return { 0, 0, 44, 20 };
        case bAdd: return { getWidth() - 336, 0, 110, 20 };
        case bAuto: return { getWidth() - 220, 0, 140, 20 };
        default: return { getWidth() - 74, 0, 74, 20 };
    }
}

void SampleBrowser::resized()
{
    const int h = getHeight() - 26 - 22;
    placeList.setBounds (0, 26, 200, h);
    fileList.setBounds (208, 26, getWidth() - 208, h);
}

void SampleBrowser::paint (juce::Graphics& g)
{
    PalScope ps (2);
    const auto& c = pal();
    static const char* bn[] = { "UP", "ADD PLACE", "", "CLOSE" };
    for (int b = 0; b < bCount; ++b)
    {
        const auto r = btn (b);
        const bool lit = b == bAuto && autoPlay;
        if (lit) { g.setColour (c.mid); g.fillRect (r); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (r, 1); g.setColour (c.mid); }
        g.setFont (mono (12.5f, true));
        g.drawText (b == bAuto ? juce::String (autoPlay ? "AUTO PLAY: ON" : "AUTO PLAY: OFF") : juce::String (bn[b]), r, juce::Justification::centred);
    }
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText (dir.getFullPathName(), 52, 0, getWidth() - 52 - 344, 20, juce::Justification::centredLeft);
    const int pad = ctx.pad, layer = SamplePanel::targetLayer (ctx, pad);
    g.setColour (c.mid); g.setFont (mono (12.5f));
    g.drawText ("TO PAD " + juce::String (pad + 1) + " LAYER " + juce::String (layer + 1) + "   " + juce::String (entries.size() - numDirs) + " samples",
                0, getHeight() - 18, 320, 16, juce::Justification::left);
    g.setColour (c.dim);
    g.drawText (juce::String::fromUTF8 ("click / arrows = load + play   enter / double-click = open folder   backspace = up   right-click place = remove"),
                320, getHeight() - 18, getWidth() - 320, 16, juce::Justification::right);
}

void SampleBrowser::refreshPlaces()
{
    places.clear();
    auto add = [&] (const juce::String& n, const juce::File& f) { if (f.isDirectory()) places.push_back ({ n, f }); };
    using F = juce::File;
    add ("HOME", F::getSpecialLocation (F::userHomeDirectory));
    add ("DESKTOP", F::getSpecialLocation (F::userDesktopDirectory));
    add ("DOCUMENTS", F::getSpecialLocation (F::userDocumentsDirectory));
    add ("DOWNLOADS", F::getSpecialLocation (F::userHomeDirectory).getChildFile ("Downloads"));
    add ("MUSIC", F::getSpecialLocation (F::userMusicDirectory));
    add ("PUM OUTPUT", ctx.proc.outputFolder());
    juce::Array<F> roots; F::findFileSystemRoots (roots);
    for (auto& r : roots) add (r.getFullPathName(), r);
    numFixedPlaces = (int) places.size();
    if (auto* st = ctx.proc.settings.getUserSettings())
        for (auto& p : juce::StringArray::fromTokens (st->getValue ("browserPlaces"), "|", ""))
            if (p.isNotEmpty()) places.push_back ({ "* " + F (p).getFileName(), F (p) });
    placeList.updateContent(); placeList.repaint();
}

void SampleBrowser::open()
{
    const juce::File cur (juce::String (ctx.proc.sampleBank.path ((int) std::lround (ctx.get (iSmId)))));
    juce::File d;
    if (cur.existsAsFile()) d = cur.getParentDirectory();
    else if (auto* st = ctx.proc.settings.getUserSettings()) d = juce::File (st->getValue ("browserDir"));
    if (! d.isDirectory()) d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    current = cur;
    setDir (d, cur);
    fileList.grabKeyboardFocus();
}

void SampleBrowser::setDir (const juce::File& d, const juce::File& select)
{
    if (! d.isDirectory()) return;
    dir = d;
    entries.clear();
    juce::Array<juce::File> dirs;
    for (const auto& e : juce::RangedDirectoryIterator (d, false, "*", juce::File::findDirectories))
        if (! e.isHidden()) dirs.add (e.getFile());
    struct Cmp { static int compareElements (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()); } } cmp;
    dirs.sort (cmp);
    numDirs = dirs.size();
    entries.addArray (dirs);
    entries.addArray (SamplePanel::audioFilesIn (d));
    ctx.proc.setSetting ("browserDir", d.getFullPathName());
    fileList.updateContent();
    const int i = entries.indexOf (select);
    if (i >= 0) { fileList.selectRow (i, false, true); fileList.scrollToEnsureRowIsOnscreen (i); }
    else { fileList.deselectAllRows(); fileList.scrollToEnsureRowIsOnscreen (0); }
    placeList.repaint();
    repaint();
}

void SampleBrowser::pickFile (int row)
{
    if (row < numDirs || ! juce::isPositiveAndBelow (row, entries.size())) return;
    const auto f = entries[row];
    if (f == current) return;   // sama tiedosto (esim. avattaessa valittuna)
    const int pad = ctx.pad, layer = SamplePanel::targetLayer (ctx, pad);
    const bool wasSample = (int) ctx.proc.kit.pad[(size_t) pad].layer[(size_t) layer].v[iGen].load() == gSample;
    const auto err = wasSample ? ctx.proc.loadSampleKeep (pad, layer, f) : ctx.proc.loadSample (pad, layer, f);
    current = f;
    ctx.layer = layer;
    if (ctx.status) ctx.status (err.isNotEmpty() ? err : juce::String (row - numDirs + 1) + "/" + juce::String (entries.size() - numDirs) + "  " + f.getFileName());
    if (autoPlay) ctx.proc.hitFromUi (pad, 0.9f);
    if (ctx.dataChanged) ctx.dataChanged();
    fileList.repaintRow (row);
    if (loaded) loaded();
}

void SampleBrowser::openRow (int row)
{
    if (! juce::isPositiveAndBelow (row, entries.size())) return;
    if (row < numDirs) { setDir (entries[row]); return; }
    if (autoPlay) ctx.proc.hitFromUi (ctx.pad, 0.9f);   // enter tiedoston kohdalla: soita uudelleen
}

void SampleBrowser::pickPlace (int row)
{
    if (row >= 0 && row < (int) places.size()) { setDir (places[(size_t) row].second); fileList.grabKeyboardFocus(); }
}

void SampleBrowser::placeMenu (int row)
{
    if (row < numFixedPlaces || row >= (int) places.size()) return;
    juce::PopupMenu m; m.addItem (1, "Remove place");
    juce::Component::SafePointer<SampleBrowser> sp (this);
    const auto f = places[(size_t) row].second;
    m.showMenuAsync (juce::PopupMenu::Options(), [sp, f] (int r)
    {
        if (sp == nullptr || r != 1) return;
        auto* st = sp->ctx.proc.settings.getUserSettings();
        if (! st) return;
        auto list = juce::StringArray::fromTokens (st->getValue ("browserPlaces"), "|", "");
        list.removeString (f.getFullPathName());
        sp->ctx.proc.setSetting ("browserPlaces", list.joinIntoString ("|"));
        sp->refreshPlaces();
    });
}

void SampleBrowser::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (btn (bUp).contains (p)) { if (dir.getParentDirectory() != dir) setDir (dir.getParentDirectory(), dir); fileList.grabKeyboardFocus(); return; }
    if (btn (bAuto).contains (p)) { autoPlay = ! autoPlay; repaint(); return; }
    if (btn (bClose).contains (p)) { if (closed) closed(); return; }
    if (btn (bAdd).contains (p))
    {
        auto* st = ctx.proc.settings.getUserSettings();
        if (! st) return;
        auto list = juce::StringArray::fromTokens (st->getValue ("browserPlaces"), "|", "");
        list.removeEmptyStrings();
        list.addIfNotAlreadyThere (dir.getFullPathName());
        ctx.proc.setSetting ("browserPlaces", list.joinIntoString ("|"));
        refreshPlaces();
        if (ctx.status) ctx.status ("PLACE ADDED: " + dir.getFileName());
    }
}

bool SampleBrowser::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::backspaceKey || k == juce::KeyPress::leftKey) { if (dir.getParentDirectory() != dir) setDir (dir.getParentDirectory(), dir); return true; }
    if (k == juce::KeyPress::rightKey) { openRow (fileList.getSelectedRow()); return true; }
    if (k == juce::KeyPress::escapeKey) { if (closed) closed(); return true; }
    return false;
}
} // namespace ui

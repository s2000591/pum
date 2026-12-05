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
// Teemat: tumma = rajat ja otsikot, keski = tekstit, kirkas = arvot. Väriteemoissa acc = alueiden korostusvärit.
static juce::Colour C (uint32_t v) { return juce::Colour (v); }
static const Pal kThemes[] = {
    { C (0xff0b0906), C (0xff6e4d1c), C (0xffe0a040), C (0xffffcf7a), juce::Colour() },  // meripihka (VT220)
    { C (0xff050a06), C (0xff22603a), C (0xff4fd36a), C (0xffb4ffc0), juce::Colour() },  // vihreä fosfori
    { C (0xff0a0a0a), C (0xff5a5a5a), C (0xffc8c8c8), C (0xffffffff), juce::Colour() },  // valkoinen
    { C (0xff2a2170), C (0xff5b4fb8), C (0xff9d93f0), C (0xffd8d2ff), juce::Colour() },  // C64
    // 80-luvun neon: pinkki, syaani, violetti, keltainen, vihreä, oranssi mustanvioletilla
    { C (0xff0c0614), C (0xff3a2a58), C (0xffd9ccf2), C (0xffffffff), juce::Colour(),
      { C (0xffff2fa8), C (0xff22e6ff), C (0xffb066ff), C (0xffffe14d), C (0xff3dff9a), C (0xffff8a3d) }, true },
    // Miami / vaporwave: pastellit tummalla turkoosilla
    { C (0xff071418), C (0xff1f4650), C (0xffcfeef0), C (0xffffffff), juce::Colour(),
      { C (0xffff71ce), C (0xff01cdfe), C (0xff05ffa1), C (0xffb967ff), C (0xfffffb96), C (0xffff9e7a) }, true },
    // vektorinäyttö: kylmä valkosininen, voimakas hehku
    { C (0xff020308), C (0xff1c2a44), C (0xffc8dcff), C (0xffffffff), juce::Colour(),
      { C (0xff9fd0ff), C (0xffffffff), C (0xff8cffd8), C (0xffffa0a0), C (0xffffe28a), C (0xffd0a8ff) }, true },
    // VGA / DOS: sininen pohja, 16-värin paletti
    { C (0xff0000a8), C (0xff5454fc), C (0xffa8a8a8), C (0xffffffff), juce::Colour(),
      { C (0xff54fcfc), C (0xfffcfc54), C (0xfffc54fc), C (0xff54fc54), C (0xfffc5454), C (0xffffffff) }, true },
    // Amiga Workbench 1.3: sininen, valkoinen, oranssi
    { C (0xff0055aa), C (0xff3a7fc4), C (0xffe8eef6), C (0xffffffff), juce::Colour(),
      { C (0xffff8800), C (0xffffffff), C (0xffffcc66), C (0xffa8d8ff), C (0xffff8800), C (0xffffffff) }, true },
    // Game Boy (DMG): neljä vihreää
    { C (0xff0f380f), C (0xff306230), C (0xff8bac0f), C (0xffc4dc5a), juce::Colour() },
    // Windows 3.1 "Hot Dog Stand": punainen, keltainen, musta, valkoinen (vitsi, kuten alkuperäinenkin)
    { C (0xffff0000), C (0xff000000), C (0xffffff00), C (0xffffffff), juce::Colour() },
    // CGA paletti 1: musta, syaani, magenta, valkoinen
    { C (0xff000000), C (0xff555555), C (0xffaaaaaa), C (0xffffffff), juce::Colour(),
      { C (0xffff55ff), C (0xff55ffff), C (0xffffffff), C (0xffff55ff), C (0xff55ffff), C (0xffffffff) }, true },
    // ZX Spectrum: musta pohja, kirkkaat perusvärit
    { C (0xff000000), C (0xff3a3a3a), C (0xffd7d7d7), C (0xffffffff), juce::Colour(),
      { C (0xffff3030), C (0xff00d7d7), C (0xffffff00), C (0xff00ff00), C (0xffff40ff), C (0xff4060ff) }, true },
    // TR-808: tumma harmaa paneeli, näppäinten punainen, oranssi, keltainen ja kermanvalkoinen
    { C (0xff1a1a1c), C (0xff4a4a4e), C (0xffd8d2c4), C (0xfffff8e8), juce::Colour(),
      { C (0xffe03a22), C (0xffef7a1a), C (0xfff2c81a), C (0xfff1ead8), C (0xffe03a22), C (0xffef7a1a) }, true },
    // LCD: vanhan samplerin vihertävänharmaa nestekidenäyttö, tumma teksti (vaalea teema)
    { C (0xffb4c2a0), C (0xff7f8e6c), C (0xff2c3a20), C (0xff0c1406), juce::Colour() },
    // Solarized dark: silmille lempeä, hillityt korostusvärit
    { C (0xff002b36), C (0xff2f5560), C (0xff93a1a1), C (0xfffdf6e3), juce::Colour(),
      { C (0xffd33682), C (0xff2aa198), C (0xff6c71c4), C (0xffb58900), C (0xff859900), C (0xffcb4b16) }, true },
    // Nord: viileä siniharmaa, pastellit
    { C (0xff2e3440), C (0xff4c566a), C (0xffd8dee9), C (0xffeceff4), juce::Colour(),
      { C (0xffb48ead), C (0xff88c0d0), C (0xff81a1c1), C (0xffebcb8b), C (0xffa3be8c), C (0xffd08770) }, true },
};
static const char* kThemeNames[] = { "AMBER", "GREEN", "WHITE", "C64", "NEON", "MIAMI", "VECTOR", "VGA", "AMIGA", "GAME BOY",
                                     "HOT DOG", "CGA", "SPECTRUM", "TR-808", "LCD", "SOLAR", "NORD" };
constexpr int kNumThemes = (int) (sizeof (kThemes) / sizeof (kThemes[0]));
static int themeIdx = 0, curArea = -1;
static Pal tinted[6];
static void buildTinted()
{
    const auto& b = kThemes[themeIdx];
    for (int a = 0; a < 6; ++a)
    {
        auto& t = tinted[a];
        t = b;
        if (! b.colored) continue;
        const auto ac = b.acc[(size_t) a];
        t.mid = ac;
        t.dim = ac.interpolatedWith (b.bg, 0.55f);
        t.bright = ac.interpolatedWith (juce::Colours::white, 0.55f);
    }
}
const Pal& basePal() { return kThemes[themeIdx]; }
const Pal& pal() { return curArea >= 0 && kThemes[themeIdx].colored ? tinted[curArea] : kThemes[themeIdx]; }
PalScope::PalScope (int area) : prev (curArea) { curArea = area < 0 ? -1 : area % 6; }
PalScope::~PalScope() { curArea = prev; }
int areaForX (int x) { return x < 258 ? 0 : 1 + juce::jlimit (0, 4, (x - 258) / 194); }
void glowFrame (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col, bool glow, float radius)
{
    if (glow)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (col.withAlpha (0.07f * (float) (4 - i)));
            g.drawRoundedRectangle (r, radius, 1.0f + 2.5f * (float) i);
        }
    g.setColour (col);
    g.drawRoundedRectangle (r, radius, 1.2f);
}
void setTheme (int t) { themeIdx = juce::jlimit (0, numThemes() - 1, t); buildTinted(); }
int numThemes() { return kNumThemes; }
const char* themeName (int t) { return kThemeNames[juce::jlimit (0, kNumThemes - 1, t)]; }

static juce::Typeface::Ptr tfRegular()
{
    static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::IBMPlexMonoRegular_ttf, BinaryData::IBMPlexMonoRegular_ttfSize);
    return t;
}
static juce::Typeface::Ptr tfMedium()
{
    static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::IBMPlexMonoMedium_ttf, BinaryData::IBMPlexMonoMedium_ttfSize);
    return t;
}
static juce::Typeface::Ptr tfTitle()
{
    static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize);
    return t;
}
juce::Font mono (float h, bool medium) { return juce::Font (juce::FontOptions (medium ? tfMedium() : tfRegular()).withHeight (h)); }
juce::Font title (float h) { return juce::Font (juce::FontOptions (tfTitle()).withHeight (h)); }

static void header (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    g.setColour (pal().colored ? pal().mid : pal().dim);
    g.setFont (mono (13.0f, true));
    g.drawText (t, r.removeFromLeft (r.getWidth()), juce::Justification::bottomLeft);
}
static void box (juce::Graphics& g, juce::Rectangle<float> r) { g.setColour (pal().dim); g.drawRect (r, 1.0f); }

// ---------------------------------------------------------------------------
// käännösaika paikallisena aikana: CMake antaa UTC-ajan (PUM_BUILD_UTC "YYYY-MM-DD HH:MM"), näytetään koneen ajassa
juce::String buildTime (bool full)
{
    const juce::String t (PUM_BUILD_UTC);
    const juce::Time utc (t.substring (0, 4).getIntValue(), t.substring (5, 7).getIntValue() - 1, t.substring (8, 10).getIntValue(),
                          t.substring (11, 13).getIntValue(), t.substring (14, 16).getIntValue(), 0, 0, false);
    const auto pad = [] (int v) { return juce::String (v).paddedLeft ('0', 2); };
    juce::String s = juce::String (utc.getDayOfMonth()) + "." + juce::String (utc.getMonth() + 1) + ". " + pad (utc.getHours()) + ":" + pad (utc.getMinutes());
    if (full) s = juce::String (utc.getDayOfMonth()) + "." + juce::String (utc.getMonth() + 1) + "." + juce::String (utc.getYear()) + " " + pad (utc.getHours()) + ":" + pad (utc.getMinutes()) + ", commit " PUM_GIT;
    return s;
}
bool newOn (const Ctx& c) { return c.proc.newMarkersOn(); }
void newBadge (juce::Graphics& g, juce::Rectangle<float> r, bool frame)
{
    // kirkas korostusväri: väriteemoissa oma korostus, yksiväriteemoissa kirkkain sävy
    const auto& p = pal();
    const auto col = p.colored ? p.acc[5].interpolatedWith (p.bright, 0.3f) : p.bright;
    if (frame) { g.setColour (col.withAlpha (0.85f)); g.fillRect (juce::Rectangle<float> (r.getX(), r.getY() + 1.0f, 2.0f, r.getHeight() - 2.0f)); }
    const auto b = juce::Rectangle<float> (r.getRight() - 26.0f, r.getY(), 26.0f, 9.0f);
    g.setColour (col); g.fillRect (b);
    g.setColour (p.bg); g.setFont (mono (8.5f, true));
    g.drawText ("NEW", b, juce::Justification::centred, false);
}

// ---------------------------------------------------------------------------
juce::String formatValue (const Desc& d, float v)
{
    switch (d.unit)
    {
        case uMs:
            if (v >= 1000.0f) return juce::String (v / 1000.0f, 2) + " s";
            return (std::abs (v) < 10.0f ? juce::String (v, 1) : juce::String (juce::roundToInt (v))) + " ms";
        case uHz:
            if (v >= 10000.0f) return juce::String (v / 1000.0f, 1) + " kHz";
            if (v >= 1000.0f) return juce::String (v / 1000.0f, 2) + " kHz";
            return juce::String (juce::roundToInt (v)) + " Hz";
        case uDb: return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
        case uPct: return juce::String (juce::roundToInt (v * 100.0f)) + " %";
        case uSemi: return (v > 0.005f ? "+" : "") + juce::String (v, 1) + " st";
        case uOct: return (v > 0.005f ? "+" : "") + juce::String (v, 2) + " oct";
        case uInt: return juce::String (juce::roundToInt (v));
        case uRatio: return juce::String (v, 1);
        case uSec: return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
        case uNote:
        {
            static const char* nn[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const double m = 69.0 + 12.0 * std::log2 (std::max (1.0f, v) / 440.0);
            const int k = (int) std::lround (m); const int c = (int) std::lround ((m - k) * 100.0);
            juce::String t = juce::String (nn[((k % 12) + 12) % 12]) + juce::String (k / 12 - 1);
            if (c != 0) t << (c > 0 ? "+" : "") << c;
            return t + "  " + juce::String (v, v < 100 ? 1 : 0) + " Hz";
        }
        case uDeg: return juce::String (juce::roundToInt (v)) + juce::String::fromUTF8 (" °");
        case uDbOct: return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB/oct";
        case uChoice: return d.choices ? juce::String (d.choices[juce::jlimit (0, d.nChoices - 1, juce::roundToInt (v))]) : juce::String (juce::roundToInt (v));
        default:
            if (juce::String (d.name) == "PAN")
                return std::abs (v) < 0.01f ? juce::String ("C") : (v < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (v) * 100.0f));
            return juce::String (v, 2);
    }
}

// ---------------------------------------------------------------------------
BarRow::BarRow (Ctx& c, const Desc& d, std::function<float()> get, std::function<void (float)> set, int lockIndex)
    : desc (d), ctx (c), getter (std::move (get)), setter (std::move (set)), lockIdx (lockIndex)
{
    juce::String tip = juce::String::fromUTF8 (d.help);
    if (d.unit != uChoice)
        tip << "\n\n" << juce::String::fromUTF8 ("Rumpualue: ") << formatValue (d, d.typLo) << " .. " << formatValue (d, d.typHi)
            << "   (" << formatValue (d, d.lo) << " .. " << formatValue (d, d.hi) << ")";
    tip << juce::String::fromUTF8 ("\nVeto = säätö, shift = hieno, tuplaklikkaus = oletus")
        << (lockIdx >= 0 ? juce::String::fromUTF8 (", oikea klikkaus = lukitus (RAND ei muuta)") : juce::String());
    setTooltip (tip);
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

void BarRow::paint (juce::Graphics& g)
{
    PalScope ps (area >= 0 ? area : areaForX (getX()));
    const auto& p = pal();
    auto r = getLocalBounds().toFloat();
    const float v = getter();
    const float n = toNorm (desc, v);
    const bool bip = desc.lo < 0 && desc.hi > 0 && desc.unit != uChoice;
    const float z = bip ? toNorm (desc, 0.0f) : 0.0f;
    const bool hot = isMouseOverOrDragging();
    // palkki taustalla
    if (desc.unit != uChoice)
    {
        const float x0 = r.getX() + r.getWidth() * std::min (z, n), x1 = r.getX() + r.getWidth() * std::max (z, n);
        g.setColour (p.colored ? p.mid.withAlpha (hot ? 0.45f : 0.3f) : p.dim.withAlpha (hot ? 0.75f : 0.55f));
        g.fillRect (juce::Rectangle<float> (x0, r.getY() + 1, std::max (1.0f, x1 - x0), r.getHeight() - 3));
        // tyypillinen alue: ohut viiva alareunassa
        const float a = r.getX() + r.getWidth() * toNorm (desc, desc.typLo), b = r.getX() + r.getWidth() * toNorm (desc, desc.typHi);
        g.setColour (p.mid.withAlpha (0.5f));
        g.fillRect (juce::Rectangle<float> (a, r.getBottom() - 2, std::max (1.0f, b - a), 1.0f));
    }
    else if (hot)
    {
        g.setColour (p.dim.withAlpha (0.4f));
        g.fillRect (r.reduced (0, 1));
    }
    const bool locked = lockIdx >= 0 && ctx.locks[(size_t) lockIdx];
    auto t = getLocalBounds().reduced (5, 0);
    g.setFont (mono (13.5f));
    g.setColour (p.mid);
    if (locked) { g.setColour (p.bright); g.fillRect (t.getX() - 4, t.getCentreY() - 3, 3, 6); }
    g.setColour (p.mid);
    g.drawText (desc.name, t, juce::Justification::centredLeft, false);
    if (favGen >= 0 && ctx.proc.isFav (favGen, desc.idx))   // mikserin suosikki: pieni merkki nimen perässä
    {
        const float fx = (float) t.getX() + juce::GlyphArrangement::getStringWidth (mono (13.5f), desc.name) + (fresh && newOn (ctx) ? 34.0f : 6.0f);
        g.setColour (p.bright); g.setFont (mono (9.0f, true));
        g.drawText ("FAV", juce::Rectangle<float> (fx, (float) t.getY(), 24.0f, (float) t.getHeight()), juce::Justification::centredLeft, false);
        g.setFont (mono (13.5f));
    }
    g.setColour (p.bright);
    g.setFont (mono (13.5f, true));
    g.drawText (desc.unit == uChoice ? "< " + formatValue (desc, v) + " >" : formatValue (desc, v), t, juce::Justification::centredRight, false);
    if (fresh && newOn (ctx))   // uusi ominaisuus: reunaviiva ja NEW nimen perään
    {
        const auto& p0 = pal();
        g.setColour ((p0.colored ? p0.acc[5].interpolatedWith (p0.bright, 0.3f) : p0.bright).withAlpha (0.85f));
        g.fillRect (juce::Rectangle<float> (r.getX(), r.getY() + 1.0f, 2.0f, r.getHeight() - 2.0f));
        const float nx = 5.0f + juce::GlyphArrangement::getStringWidth (mono (13.5f), desc.name) + 6.0f;
        const auto& pp = pal();
        g.setColour (pp.colored ? pp.acc[5].interpolatedWith (pp.bright, 0.3f) : pp.bright); g.setFont (mono (9.0f, true));
        g.drawText ("NEW", juce::Rectangle<float> (nx, r.getY(), 26.0f, r.getHeight()), juce::Justification::centredLeft, false);
    }
}

void BarRow::setNorm (float n) { setter (fromNorm (desc, n)); repaint(); }

void BarRow::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        // v0.27: oikea klikkaus avaa valikon (ennen: lukitsi suoraan). Pelkkä klikkaus ei muuta mitään.
        if (lockIdx < 0 && favGen < 0 && quick.empty()) return;
        juce::PopupMenu m;
        m.addSectionHeader (juce::String (desc.section) + " " + desc.name);
        if (lockIdx >= 0) m.addItem (1, "LOCK (randomize skips this)", true, ctx.locks[(size_t) lockIdx]);
        if (favGen >= 0)
        {
            const bool on = ctx.proc.isFav (favGen, desc.idx);
            const int n = (int) ctx.proc.favs (favGen).size();
            if (on) m.addItem (2, "REMOVE FROM MIXER FAVORITES");
            else m.addItem (2, n >= PumProcessor::kFavMax ? "MIXER FAVORITES FULL (5 / 5): remove one first" : "ADD TO MIXER FAVORITES (" + juce::String (n) + " / 5)", n < PumProcessor::kFavMax);
        }
        for (int q = 0; q < (int) quick.size(); ++q) m.addItem (100 + q, quick[(size_t) q].first, true, std::abs (getter() - quick[(size_t) q].second) < 0.005f);
        juce::Component::SafePointer<BarRow> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r >= 100 && r - 100 < (int) sp->quick.size()) sp->setter (sp->quick[(size_t) (r - 100)].second);
            if (r == 1) sp->ctx.locks[(size_t) sp->lockIdx] = ! sp->ctx.locks[(size_t) sp->lockIdx];
            if (r == 2)
            {
                const bool was = sp->ctx.proc.isFav (sp->favGen, sp->desc.idx);
                sp->ctx.proc.toggleFav (sp->favGen, sp->desc.idx);
                sp->ctx.status (was ? "REMOVED FROM MIXER FAVORITES: " + juce::String (sp->desc.name) : "MIXER FAVORITE: " + juce::String (sp->desc.name) + "  (F12 MIXER > QUICK: FAVS)");
            }
            if (auto* top = sp->getTopLevelComponent()) top->repaint();
        });
        return;
    }
    dragging = false;
    startNorm = toNorm (desc, getter());
    if (desc.unit == uChoice)
    {
        juce::PopupMenu m;
        const int cur = juce::roundToInt (getter());
        for (int i = 0; i < desc.nChoices; ++i) m.addItem (i + 1, desc.choices[i], true, i == cur);
        juce::Component::SafePointer<BarRow> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                         [sp] (int r) { if (sp != nullptr && r > 0) { sp->setter ((float) (r - 1)); sp->repaint(); } });
    }
}
void BarRow::mouseDrag (const juce::MouseEvent& e)
{
    if (desc.unit == uChoice || e.mods.isPopupMenu()) return;
    dragging = true;
    const float fine = e.mods.isShiftDown() ? 0.1f : 1.0f;
    const float dn = ((float) e.getDistanceFromDragStartX() / (float) juce::jmax (60, getWidth()) - (float) e.getDistanceFromDragStartY() / 300.0f) * fine;
    setNorm (startNorm + dn);
}
void BarRow::mouseUp (const juce::MouseEvent&) { dragging = false; }
void BarRow::mouseDoubleClick (const juce::MouseEvent& e) { if (desc.unit != uChoice && ! e.mods.isPopupMenu()) { setter (desc.def); repaint(); } }
void BarRow::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float dir = (w.deltaY != 0 ? w.deltaY : w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    if (dir == 0) return;
    if (desc.unit == uChoice || desc.unit == uInt)
    {
        const float v = juce::jlimit (desc.lo, desc.hi, std::round (getter()) + (dir > 0 ? 1.0f : -1.0f));
        setter (v); repaint(); return;
    }
    setNorm (toNorm (desc, getter()) + dir * (e.mods.isShiftDown() ? 0.01f : 0.05f));
}

// ---------------------------------------------------------------------------
juce::Rectangle<int> PadGrid::cell (int p) const
{
    const int w = (getWidth() - 3 * 4) / 4, h = (getHeight() - 3 * 4) / 4;
    return { (p % 4) * (w + 4), (p / 4) * (h + 4), w, h };
}
void PadGrid::paint (juce::Graphics& g)
{
    PalScope ps (0);
    const auto& c = pal();
    for (int p = 0; p < kPads; ++p)
    {
        PalScope pc ((int) ctx.proc.kit.pad[(size_t) p].p[pCategory].load() % 6);   // väriteemoissa padin väri kategoriasta
        const auto& c = pal();
        auto r = cell (p);
        const bool sel = p == ctx.pad;
        bool any = false;
        for (int l = 0; l < kLayers; ++l) if ((int) ctx.proc.kit.pad[(size_t) p].layer[(size_t) l].v[iGen].load() != gOff) any = true;
        const float f = flash[(size_t) p];
        if (sel) { g.setColour (c.mid); g.fillRect (r); }
        else if (f > 0.01f) { g.setColour (c.dim.withAlpha (0.4f + 0.6f * f)); g.fillRect (r); }
        g.setColour (sel ? c.mid : c.dim);
        g.drawRect (r, 1);
        const bool lit = sel || f > 0.5f;
        g.setColour (lit ? c.bg : (any ? c.mid : c.dim));
        if (! sel && f > 0.5f) g.setColour (c.bright);
        g.setFont (mono (15.0f, true));
        g.drawText (categoryShort ((int) ctx.proc.kit.pad[(size_t) p].p[pCategory].load()), r.withTrimmedBottom (r.getHeight() / 2 - 4), juce::Justification::centredBottom);
        g.setFont (mono (11.5f));
        g.setColour (sel ? c.bg : (f > 0.5f ? c.bright : c.dim));
        g.drawText (juce::String (p + 1).paddedLeft ('0', 2) + " " + ctx.proc.padNames[p].substring (0, 6), r.withTrimmedTop (r.getHeight() / 2 + 2).reduced (2, 0),
                    juce::Justification::centredTop, false);
    }
}
void PadGrid::mouseDown (const juce::MouseEvent& e)
{
    for (int p = 0; p < kPads; ++p)
        if (cell (p).contains (e.getPosition()))
        {
            const bool changed = p != ctx.pad;
            ctx.pad = p;
            if (! e.mods.isShiftDown() && ! e.mods.isPopupMenu())
            {
                // velocity padin korkeudesta: yläreuna = 1.0, alareuna = 0.4
                const auto r = cell (p);
                const float vel = juce::jlimit (0.4f, 1.0f, 1.0f - 0.6f * (float) (e.y - r.getY()) / (float) r.getHeight());
                ctx.proc.hitFromUi (p, vel);
            }
            if (changed && ctx.selectionChanged) ctx.selectionChanged();
            repaint();
            return;
        }
}

// ---------------------------------------------------------------------------
void LayerList::paint (juce::Graphics& g)
{
    PalScope ps (0);
    const auto& c = pal();
    const int h = getHeight() / kLayers;
    for (int l = 0; l < kLayers; ++l)
    {
        auto r = juce::Rectangle<int> (0, l * h, getWidth(), h - 2);
        auto& v = ctx.proc.kit.pad[(size_t) ctx.pad].layer[(size_t) l].v;
        const int gen = (int) v[iGen].load();
        const bool sel = l == ctx.layer, mute = v[iMute].load() > 0.5f;
        if (sel) { g.setColour (c.mid); g.fillRect (r); }
        g.setColour (sel ? c.bg : (gen != gOff ? c.mid : c.dim));
        g.setFont (mono (14.0f, sel));
        juce::String t = juce::String (l + 1) + " " + (gen == gOff ? juce::String ("---") : juce::String (genNames()[gen]));
        if (gen != gOff) t << "  " << formatValue (*descFor (iLevel), v[iLevel].load());
        g.drawText (t, r.reduced (6, 0), juce::Justification::centredLeft);
        if (mute && gen != gOff) g.drawText ("MUTE", r.reduced (6, 0), juce::Justification::centredRight);
    }
}
// v0.37 padin snapshotit
void SnapStrip::paint (juce::Graphics& g)
{
    PalScope ps (0);
    const auto& c = pal();
    const int pad = ctx.pad, last = ctx.proc.snapLast[(size_t) pad], mod = ctx.proc.snapModified (pad);
    g.setFont (mono (13.0f, true));
    g.setColour (c.colored ? c.mid : c.dim);
    g.drawText ("SNAP", juce::Rectangle<int> (5, 0, 46, getHeight()), juce::Justification::centredLeft);
    for (int k = 0; k < pum::padtools::kSnapSlots; ++k)
    {
        const auto r = slotRect (k);
        const bool used = ctx.proc.padSnaps[(size_t) pad][(size_t) k].used;
        if (used) { g.setColour (k == last ? c.bright : c.mid); g.fillRect (r); }
        else { g.setColour (c.dim); g.drawRect (r, 1); }
        if (k == last) { g.setColour (c.bright); g.drawRect (r.expanded (1), 1); }
        g.setColour (used ? c.bg : c.dim);
        g.setFont (mono (13.0f, used));
        g.drawText (juce::String (k + 1) + (k == mod ? "*" : ""), r, juce::Justification::centred);
    }
    if (ctx.proc.snapUndo[(size_t) pad].used) { g.setColour (c.dim); g.setFont (mono (11.0f)); g.drawText ("R=UNDO", juce::Rectangle<int> (52 + 4 * 40, 0, getWidth() - 52 - 4 * 40, getHeight()), juce::Justification::centredRight); }
    if (newOn (ctx) && pum::uutta::key ("pad.snap")) newBadge (g, getLocalBounds().toFloat(), false);
}
void SnapStrip::mouseDown (const juce::MouseEvent& e)
{
    int k = -1;
    for (int i = 0; i < pum::padtools::kSnapSlots; ++i) if (slotRect (i).contains (e.getPosition())) k = i;
    const bool used = k >= 0 && ctx.proc.padSnaps[(size_t) ctx.pad][(size_t) k].used;
    if (! e.mods.isPopupMenu())
    {
        if (k >= 0 && onAction) onAction (k, (used && ! e.mods.isShiftDown()) ? 1 : 0);
        return;
    }
    juce::PopupMenu m;
    const bool hasUndo = ctx.proc.snapUndo[(size_t) ctx.pad].used;
    if (k >= 0)
    {
        m.addSectionHeader ("PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + "  SNAP " + juce::String (k + 1));
        m.addItem (1, used ? "STORE (overwrite)" : "STORE");
        m.addItem (2, "RECALL", used);
        m.addItem (3, "CLEAR", used);
    }
    m.addItem (4, "UNDO LAST RECALL", hasUndo);
    juce::Component::SafePointer<SnapStrip> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp, k] (int r)
    {
        if (sp == nullptr || r <= 0 || ! sp->onAction) return;
        sp->onAction (k, r == 1 ? 0 : r == 2 ? 1 : r == 3 ? 2 : 3);
    });
}

void LayerList::mouseDown (const juce::MouseEvent& e)
{
    const int l = juce::jlimit (0, kLayers - 1, e.y / juce::jmax (1, getHeight() / kLayers));
    ctx.layer = l;
    if (ctx.selectionChanged) ctx.selectionChanged();
    repaint();
    if (! e.mods.isPopupMenu()) return;
    juce::PopupMenu m;
    m.addItem (1, "Init clap"); m.addItem (6, "Init cymbal"); m.addItem (7, "Init kick"); m.addItem (8, "Init snare"); m.addItem (9, "Init sample"); m.addItem (10, "Init perc"); m.addItem (2, "Copy layer"); m.addItem (3, "Paste layer", hasClip); m.addItem (4, "Clear (off)"); m.addItem (5, "Mute / unmute");
    juce::Component::SafePointer<LayerList> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp, l] (int r)
    {
        if (sp == nullptr || r == 0) return;
        auto& cx = sp->ctx;
        auto& ld = cx.proc.kit.pad[(size_t) cx.pad].layer[(size_t) l];
        if (r == 1) writeLayer (ld, defaultLayer (gClap));
        else if (r == 6) writeLayer (ld, defaultLayer (gHat));
        else if (r == 7) writeLayer (ld, defaultLayer (gKick));
        else if (r == 8) writeLayer (ld, defaultLayer (gSnare));
        else if (r == 9) writeLayer (ld, defaultLayer (gSample));
        else if (r == 10) writeLayer (ld, defaultLayer (gPerc));
        else if (r == 2) { readLayer (ld, sp->clip); sp->hasClip = true; }
        else if (r == 3 && sp->hasClip) writeLayer (ld, sp->clip);
        else if (r == 4) writeLayer (ld, emptyLayer());
        else if (r == 5) ld.v[iMute].store (ld.v[iMute].load() > 0.5f ? 0.0f : 1.0f);
        if (cx.dataChanged) cx.dataChanged();
        if (cx.selectionChanged) cx.selectionChanged();
        sp->repaint();
    });
}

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

// ---------------------------------------------------------------------------
// Piirrettävä verho: klikkaus lisää pisteen, veto siirtää, tuplaklikkaus poistaa, alt-veto = käyrä
juce::Rectangle<int> EnvEditor::tab (int i) const { return { 6 + i * 76, 3, 72, 18 }; }
juce::Rectangle<float> EnvEditor::plot() const { return getLocalBounds().toFloat().withTrimmedTop (30).withTrimmedBottom (20).reduced (10, 4); }
EnvPts EnvEditor::read() { return envFrom (ctx.snap(), env); }
void EnvEditor::write (const EnvPts& e)
{
    auto s = ctx.snap();
    envTo (s, env, e);
    const int b = envIdx (env);
    for (int i = b; i < b + kEnvStride; ++i) ctx.at (i).store (s[(size_t) i]);
    if (ctx.dataChanged) ctx.dataChanged();
    repaint();
}
int EnvEditor::hitPoint (juce::Point<float> p, const EnvPts& e) const
{
    const auto r = plot();
    for (int i = 0; i < e.n; ++i)
        if (juce::Point<float> (r.getX() + r.getWidth() * e.t[i], r.getBottom() - r.getHeight() * e.v[i]).getDistanceFrom (p) < 8.0f) return i;
    return -1;
}
void EnvEditor::playhead (juce::Graphics& g, juce::Rectangle<float> r, float pos) const
{
    if (! playing || ! (pos >= 0.0f && pos <= 1.0f)) return;
    const auto& c = pal();
    const float x = r.getX() + r.getWidth() * pos;
    g.setColour (c.bright.withAlpha (0.25f)); g.fillRect (juce::Rectangle<float> (x - 2.0f, r.getY(), 4.0f, r.getHeight()));
    g.setColour (c.bright); g.fillRect (juce::Rectangle<float> (x - 0.5f, r.getY(), 1.5f, r.getHeight()));
}
void EnvEditor::paint (juce::Graphics& g)
{
    PalScope ps (2);
    const auto& c = pal();
    box (g, getLocalBounds().toFloat());
    if ((int) ctx.get (iGen) == gHat) { paintCymbal (g); return; }
    if ((int) ctx.get (iGen) == gKick) { paintKick (g); return; }
    if ((int) ctx.get (iGen) == gSnare) { paintSnare (g); return; }
    if ((int) ctx.get (iGen) == gPerc) { paintPerc (g); return; }
    if ((int) ctx.get (iGen) == gSample) return;
    static const char* names[] = { "BURST", "TAIL", "FILTER" };
    for (int i = 0; i < 3; ++i)
    {
        const auto t = tab (i);
        if (i == env) { g.setColour (c.mid); g.fillRect (t); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (t, 1); g.setColour (c.mid); }
        g.setFont (mono (13.0f, true));
        g.drawText (names[i], t, juce::Justification::centred);
    }
    const int lenIdx = env == eBurst ? iBurstLen : env == eTail ? iTailLen : iFenvTime;
    const float lenMs = ctx.get (lenIdx);
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText ("LEN " + formatValue (*descFor (lenIdx), lenMs), getWidth() - 120, 3, 114, 18, juce::Justification::right);

    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.35f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * i / 4), r.getX(), r.getRight());
    for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * i / 8), r.getY(), r.getBottom());
    g.setColour (c.dim); g.drawRect (r, 1.0f);
    const auto e = read();
    juce::Path p;
    for (int i = 0; i <= 240; ++i)
    {
        const float x = i / 240.0f;
        const auto pt = juce::Point<float> (r.getX() + r.getWidth() * x, r.getBottom() - r.getHeight() * evalEnv (e, x));
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    if (ctx.proc.crtOn()) { g.setColour (c.mid.withAlpha (0.2f)); g.strokePath (p, juce::PathStrokeType (3.5f)); }
    g.setColour (c.mid); g.strokePath (p, juce::PathStrokeType (1.5f));
    for (int i = 0; i < e.n; ++i)
    {
        const auto pt = juce::Point<float> (r.getX() + r.getWidth() * e.t[i], r.getBottom() - r.getHeight() * e.v[i]);
        g.setColour (i == hover || i == drag ? c.bright : c.mid);
        g.fillRect (juce::Rectangle<float> (7, 7).withCentre (pt));
    }
    if (playing)   // soittokohta: purskeessa (viimeisin alkanut purske), hännässä tai suodinverhossa
    {
        const auto sn = ctx.snap();
        EnvTable bt; bt.build (envFrom (sn, eBurst));
        const auto sc = computeSchedule (sn, bt, nullptr);
        const float ms = playMs();
        float pos = -1.0f;
        if (env == eBurst) { for (int b = 0; b < sc.n; ++b) if (ms >= sc.t[b] && sc.len[b] > 0.0f) pos = (ms - sc.t[b]) / sc.len[b]; }
        else if (env == eTail) pos = sc.tailLen > 0.0f ? (ms - sc.tailStart) / sc.tailLen : -1.0f;
        else pos = (ms - sc.t0) / std::max (1.0f, ctx.get (iFenvTime));
        playhead (g, r, pos);
    }
    g.setColour (c.dim); g.setFont (mono (11.0f));
    g.drawText ("click add  drag move  dbl-click del  alt-drag curve", 6, getHeight() - 18, getWidth() - 12, 16, juce::Justification::left);
}
// symbaali: VCA-käyrä (EXP / LINEAR) ja ROMin loppu (ääni katkeaa siihen)
void EnvEditor::paintCymbal (juce::Graphics& g)
{
    const auto& c = pal();
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText ("VCA", 8, 3, 60, 18, juce::Justification::left);
    const bool lin = ctx.get (iHatLinear) > 0.5f;
    const float speed = std::exp2 (ctx.get (iHatTune) / 12.0f);
    const float decMs = ctx.get (iHatDecay) / (lin ? speed : 1.0f), romMs = 1000.0f * ctx.get (iHatRomLen) / speed;
    const float viewMs = juce::jlimit (50.0f, 6000.0f, std::max (std::min (decMs, romMs * 1.6f), romMs) * 1.15f);
    const float curve = juce::jlimit (-1.0f, 1.0f, ctx.get (iHatCurve)), curveT = std::max (1.0f, (lin ? 1.0f : 0.7f) * decMs);
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText (juce::String (lin ? "LINEAR " : "EXP ") + (std::abs (curve) > 0.005f ? "CURVE " + juce::String (juce::roundToInt (curve * 100.0f)) + "% " : juce::String())
                    + formatValue (*descFor (iHatDecay), decMs) + "   ROM " + formatValue (*descFor (iHatRomLen), romMs / 1000.0f),
                60, 3, getWidth() - 66, 18, juce::Justification::right);
    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.35f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * i / 4), r.getX(), r.getRight());
    g.setColour (c.dim); g.drawRect (r, 1.0f);
    juce::Path p, pdb;
    for (int i = 0; i <= 240; ++i)
    {
        const float t = viewMs * i / 240.0f;
        float v = lin ? std::max (0.0f, 1.0f - t / decMs) : std::exp (-6.9078f * t / decMs);
        if (curve != 0.0f)   // DECAY CURVE: sama muoto kuin moottorissa (Engine.h, hatin ääni)
        {
            const float u = t / curveT;
            v *= curve > 0.0f ? (u >= 1.0f ? 0.0f : (lin ? 1.0f : std::pow (10.0f, 3.0f * curve * std::min (1.0f, u))) * std::pow (1.0f - u, 3.0f * curve))
                              : 1.0f + 0.8f * curve + (-0.8f * curve) * std::exp (-u * 14.0f);
        }
        if (t > romMs) v = 0.0f;
        // kiinteä = amplitudi (LINEAR näyttää suoralta, EXP kaarelta), katkoviiva = desibelit (-60..0 dB, kuten korva kuulee)
        const float x = r.getX() + r.getWidth() * i / 240.0f;
        const float yDb = juce::jlimit (0.0f, 1.0f, 1.0f + 20.0f * std::log10 (std::max (1e-6f, v)) / 60.0f);
        const auto pt = juce::Point<float> (x, r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, v));
        const auto pd = juce::Point<float> (x, r.getBottom() - r.getHeight() * yDb);
        if (i == 0) { p.startNewSubPath (pt); pdb.startNewSubPath (pd); } else { p.lineTo (pt); pdb.lineTo (pd); }
    }
    {
        juce::Path dashed; const float dl[] = { 4.0f, 4.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, pdb, dl, 2);
        g.setColour (c.dim); g.fillPath (dashed);
    }
    if (ctx.proc.crtOn()) { g.setColour (c.mid.withAlpha (0.2f)); g.strokePath (p, juce::PathStrokeType (3.5f)); }
    g.setColour (c.mid); g.strokePath (p, juce::PathStrokeType (1.5f));
    playhead (g, r, playMs() / viewMs);
    if (romMs < viewMs)
    {
        const float x = r.getX() + r.getWidth() * romMs / viewMs;
        const float dash[] = { 3.0f, 3.0f };
        g.setColour (c.dim); g.drawDashedLine ({ x, r.getY(), x, r.getBottom() }, dash, 2, 1.0f);
        g.drawText ("ROM END", (int) x + 3, (int) r.getY() + 2, 70, 12, juce::Justification::left);
    }
    g.setColour (c.dim); g.setFont (mono (11.0f));
    {   // vetokahva (v0.25): käyrän kohta DECAY / 2; vaaka = DECAY, pysty = DECAY CURVE
        const float tH = std::min ({ viewMs * 0.95f, decMs * 0.5f, romMs * 0.6f });
        float vh = lin ? std::max (0.0f, 1.0f - tH / decMs) : std::exp (-6.9078f * tH / decMs);
        if (curve != 0.0f)
        {
            const float u = tH / curveT;
            vh *= curve > 0.0f ? (u >= 1.0f ? 0.0f : (lin ? 1.0f : std::pow (10.0f, 3.0f * curve * std::min (1.0f, u))) * std::pow (1.0f - u, 3.0f * curve))
                               : 1.0f + 0.8f * curve + (-0.8f * curve) * std::exp (-u * 14.0f);
        }
        if (tH > romMs) vh = 0.0f;
        const auto hp = juce::Point<float> (r.getX() + r.getWidth() * tH / viewMs, r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, vh));
        g.setColour (isMouseOverOrDragging() ? c.bright : c.mid);
        g.fillRect (juce::Rectangle<float> (8.0f, 8.0f).withCentre (hp));
        if (newOn (ctx) && pum::uutta::key ("env.hatdrag")) newBadge (g, { r.getRight() - 30.0f, r.getY() + 2.0f, 28.0f, 10.0f }, false);
    }
    g.drawText ("drag: x = DECAY, y = CURVE, dbl-click = curve 0   solid = amp, dashed = dB", 6, getHeight() - 18, getWidth() - 12, 16, juce::Justification::left);
}

// oheisrumpu: moodit taajuusakselilla (korkeus = taso, kirkkaus = soiton pituus), sävel ja nuotti
void EnvEditor::paintPerc (juce::Graphics& g)
{
    const auto& c = pal();
    const auto p = percParams (ctx.snap(), 1.0f);
    const auto& D = kdrum::Perc::def (p.model);
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText (juce::String ("MODES  ") + kdrum::Perc::modelName (p.model), 8, 3, 200, 18, juce::Justification::left);
    {
        const double m = 69.0 + 12.0 * std::log2 (std::max (1.0, p.tune) / 440.0);
        const int n = (int) std::lround (m);
        static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        g.setColour (c.bright); g.setFont (mono (13.0f));
        g.drawText (juce::String (nm[((n % 12) + 12) % 12]) + juce::String (n / 12 - 1) + "  " + juce::String (p.tune, 1) + " Hz   " + juce::String (juce::roundToInt (p.decayMs)) + " ms",
                    150, 3, getWidth() - 156, 18, juce::Justification::right);
    }
    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.35f));
    auto xf = [&] (double f) { return r.getX() + r.getWidth() * (float) juce::jlimit (0.0, 1.0, std::log2 (f / 40.0) / std::log2 (20000.0 / 40.0)); };
    g.setFont (mono (11.0f));
    for (double f : { 100.0, 1000.0, 10000.0 }) { g.drawVerticalLine ((int) xf (f), r.getY(), r.getBottom()); g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) xf (f) + 2, (int) r.getBottom() - 12, 40, 12, juce::Justification::left); }
    g.setColour (c.dim); g.drawRect (r, 1.0f);
    if (newOn (ctx) && pum::uutta::key ("env.perc")) newBadge (g, { r.getX() + 2.0f, r.getY() + 2.0f, 28.0f, 10.0f }, false);   // soittokohta (uusi)
    // soittokohta: iskun jälkeen jokainen moodi kutistuu omaa vaimenemistaan (ääriviiva = isku, täyte = nyt)
    const float tMs = playing ? playMs() : -1.0f;
    auto bar = [&] (double f, double a, double decRel)
    {
        if (f > 20000.0) return;
        const float x = xf (f), h = r.getHeight() * (float) juce::jlimit (0.03, 1.0, a);
        const auto col = c.mid.interpolatedWith (c.bright, (float) juce::jlimit (0.0, 1.0, decRel));
        if (tMs >= 0.0f)
        {
            const double dk = std::max (5.0, p.decayMs * std::max (0.02, decRel));
            const float now = h * (float) std::exp (-6.9078 * tMs / dk);
            g.setColour (col.withAlpha (0.35f)); g.drawRect (juce::Rectangle<float> (x - 1.5f, r.getBottom() - h, 3.0f, h), 0.8f);
            g.setColour (col); g.fillRect (juce::Rectangle<float> (x - 1.5f, r.getBottom() - now, 3.0f, now));
            return;
        }
        g.setColour (col);
        g.fillRect (juce::Rectangle<float> (x - 1.5f, r.getBottom() - h, 3.0f, h));
    };
    if (p.model == kdrum::Perc::mCowbell)
        for (double base : { p.tune, p.tune * 800.0 / 540.0 })
            for (int h = 1; h <= 15; h += 2) { const double bpf = p.tune * 2640.0 / 540.0, f = base * h; bar (f, 1.0 / (1.0 + std::pow ((f / bpf - bpf / f) * 1.6, 2.0)) / h * 2.5, 0.6); }
    else if (p.model == kdrum::Perc::mShaker)
    {
        g.setColour (c.mid.withAlpha (0.5f));
        g.fillRect (juce::Rectangle<float> (xf (p.tune / 1.4), r.getY() + r.getHeight() * 0.4f, xf (p.tune * 1.4) - xf (p.tune / 1.4), r.getHeight() * 0.6f));
    }
    else if (p.model == kdrum::Perc::mKello)   // sama laskenta kuin kirjastossa (Percs.h)
    {
        const double st = 1.0 + 0.7 * juce::jlimit (-0.5, 0.5, p.spread), pos = 0.02 + 0.48 * juce::jlimit (0.0, 1.0, p.strike);
        double a[16] {}, rr[16] {}, mx = 0;
        for (int k = 0; k < 16; ++k)
        {
            rr[k] = std::pow (kfx::modeRatio (p.material, k), st);
            a[k] = std::pow (rr[k], -0.6 + 0.9 * p.tone) * (0.15 + 0.85 * std::abs (std::sin (kPi * pos * rr[k])));
            a[k] /= std::sqrt (1.0 + std::pow (p.tune * rr[k] / (150.0 * std::exp2 (p.hard * 7.5)), 4.0));
            mx = std::max (mx, a[k]);
        }
        for (int k = 0; k < 16; ++k)
            bar (p.tune * rr[k], a[k] / std::max (1e-6, mx), 1.0 / (1.0 + 4.0 * p.damp * std::pow (std::max (0.0, rr[k] - 1.0), 0.8)));
    }
    else
    {
        double mx = 0;
        for (int k = 0; k < D.n; ++k) mx = std::max (mx, D.a[k] * std::pow (1.0 + (D.r[k] - 1.0) * (1.0 + p.spread), p.tone * 1.5));
        for (int k = 0; k < D.n; ++k)
        {
            const double rr = 1.0 + (D.r[k] - 1.0) * (1.0 + p.spread);
            double a = D.a[k] * std::pow (rr, p.tone * 1.5) * (k > 0 ? 0.3 + 1.4 * p.strike : 1.0 - 0.4 * p.strike);
            a /= std::sqrt (1.0 + std::pow (p.tune * rr / (150.0 * std::exp2 (p.hard * 7.5)), 4.0));
            bar (p.tune * rr, a / std::max (1e-6, mx), D.d[k] * std::pow (rr, -p.damp * 1.5));
        }
    }
    if (p.noise > 0.001 && p.model != kdrum::Perc::mShaker)
    {
        g.setColour (c.dim.withAlpha (0.6f));
        g.fillRect (juce::Rectangle<float> (xf (p.noiseHz / 1.5), r.getBottom() - r.getHeight() * (float) p.noise * 0.5f, xf (p.noiseHz * 1.5) - xf (p.noiseHz / 1.5), r.getHeight() * (float) p.noise * 0.5f));
    }
    g.setColour (c.dim); g.setFont (mono (11.5f));
    if (tMs >= 0.0f) { g.setColour (c.bright); g.setFont (mono (12.0f)); g.drawText (juce::String (juce::roundToInt (tMs)) + " ms", (int) r.getRight() - 80, (int) r.getY() + 2, 76, 14, juce::Justification::right); g.setColour (c.dim); g.setFont (mono (11.5f)); }
    g.drawText ("40 Hz .. 20 kHz   height = level, bright = long ring" + (p.roll > 0 ? juce::String ("   roll ") + juce::String (p.roll + 1) + " x " + juce::String (juce::roundToInt (p.rollMs)) + " ms" : juce::String()),
                6, getHeight() - 18, getWidth() - 12, 16, juce::Justification::left);
}
// virveli: rungon ja maton verhot (dB) samassa kuvassa
void EnvEditor::paintSnare (juce::Graphics& g)
{
    const auto& c = pal();
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText ("BODY / WIRES", 8, 3, 140, 18, juce::Justification::left);
    const float bodyMs = ctx.get (iSnBodyDecay), wireMs = ctx.get (iSnWireDecay), rattle = ctx.get (iSnRattle), th = ctx.get (iSnThresh);
    const float viewMs = juce::jlimit (60.0f, 2500.0f, std::max (bodyMs, wireMs) * 1.1f);
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText (juce::String ("BODY ") + formatValue (*descFor (iSnBodyDecay), bodyMs) + "   WIRES " + (rattle > 0.5f ? juce::String ("follow body") : formatValue (*descFor (iSnWireDecay), wireMs)),
                150, 3, getWidth() - 156, 18, juce::Justification::right);
    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.35f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * i / 4), r.getX(), r.getRight());
    // -60 dB:n asteikko: verho on suora viiva
    auto yDb = [&] (float db) { return r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, -db / 60.0f); };
    auto xMs = [&] (float ms) { return r.getX() + r.getWidth() * juce::jlimit (0.0f, 1.0f, ms / viewMs); };
    juce::Path pb; pb.startNewSubPath (xMs (0), yDb (0)); pb.lineTo (xMs (bodyMs), yDb (-60));
    g.setColour (c.bright); g.strokePath (pb, juce::PathStrokeType (1.6f));
    // matto: oma verho, tai ehdollisena katkeaa siinä kohdassa, jossa runko laskee kynnyksen alle
    juce::Path pw;
    const float thDb = 20.0f * std::log10 (std::max (0.001f, th));
    const float gateMs = bodyMs * juce::jlimit (0.0f, 1.0f, -thDb / 60.0f);
    const int burstN = juce::jlimit (1, 4, juce::roundToInt (ctx.get (iSnBursts))); const float sp = ctx.get (iSnBurstMs);
    for (int b = 0; b < burstN - 1; ++b) { pw.startNewSubPath (xMs (b * sp), yDb (-3)); pw.lineTo (xMs (b * sp + sp * 0.9f), yDb (-48)); }
    const float t0 = (burstN - 1) * sp;
    pw.startNewSubPath (xMs (t0), yDb (-3));
    const float endOwn = t0 + wireMs, endGate = gateMs;
    const float endMs = endOwn + rattle * (endGate - endOwn);
    pw.lineTo (xMs (endMs), yDb (-3.0f - 57.0f * (1.0f - 0.6f * rattle)));
    if (rattle > 0.05f) pw.lineTo (xMs (endMs), yDb (-60));
    g.setColour (c.mid); g.strokePath (pw, juce::PathStrokeType (1.3f));
    g.setColour (c.dim); g.setFont (mono (11.5f));
    playhead (g, r, playMs() / viewMs);
    g.drawText ("0 .. -60 dB   bright = body, dim = wires   0 .. " + juce::String (juce::roundToInt (viewMs)) + " ms", 6, getHeight() - 18, getWidth() - 12, 16, juce::Justification::left);
}
// kick: sävelen (Hz, log) ja tason (dB) käyrät
void EnvEditor::paintKick (juce::Graphics& g)
{
    const auto& c = pal();
    auto s = ctx.snap();
    const auto p = kickParams (s, 1.0f, ctx.proc.tempoNow.load());
    g.setColour (c.mid); g.setFont (mono (13.0f, true));
    g.drawText ("PITCH / AMP", 8, 3, 120, 18, juce::Justification::left);
    const double fe = p.snap ? kdrum::Kick::snapHz (p.tune) : p.tune;
    g.setColour (c.bright); g.setFont (mono (13.0f));
    g.drawText (formatValue (*descFor (iKTune), (float) fe) + "  decay " + juce::String (juce::roundToInt (p.decay)) + " ms",
                120, 3, getWidth() - 126, 18, juce::Justification::right);
    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.35f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * i / 4), r.getX(), r.getRight());
    g.setColour (c.dim); g.drawRect (r, 1.0f);
    const double viewS = std::clamp ((p.attack + p.hold + p.decay) * 0.0011, 0.06, 3.0);
    const double f0 = fe * std::pow (2.0, (p.pitch + p.pitch2) / 12.0) * 1.1, fLo = fe * 0.8;
    juce::Path pp, pa;
    const double att = std::max (0.00002, p.attack * 0.001), hold = p.hold * 0.001, dec = std::max (0.005, p.decay * 0.001);
    const double kexp = p.curve >= 0 ? 1.0 + 2.5 * p.curve : 1.0 / (1.0 + 2.0 * -p.curve);
    for (int i = 0; i <= 240; ++i)
    {
        const double t = viewS * i / 240.0;
        double env = t < att ? t / att : (t - att - hold <= 0 ? 1.0 : std::exp (-6.9078 * std::pow ((t - att - hold) / dec, p.model == kdrum::Kick::m808 ? 1.0 : kexp)));
        double f = fe + (fe * std::pow (2.0, p.pitch / 12.0) - fe) * std::exp (-t / std::max (0.0003, p.pitchTime * 0.001))
                      + (fe * std::pow (2.0, p.pitch2 / 12.0) - fe) * std::exp (-t / std::max (0.001, p.pitch2Time * 0.001));
        f *= std::pow (2.0, p.follow * env / 12.0);
        const float x = r.getX() + r.getWidth() * i / 240.0f;
        const float yf = r.getBottom() - r.getHeight() * (float) juce::jlimit (0.0, 1.0, std::log (f / fLo) / std::log (f0 / fLo));
        const float ya = r.getBottom() - r.getHeight() * (float) juce::jlimit (0.0, 1.0, 1.0 + 20.0 * std::log10 (std::max (1e-6, env)) / 60.0);
        if (i == 0) { pp.startNewSubPath (x, yf); pa.startNewSubPath (x, ya); } else { pp.lineTo (x, yf); pa.lineTo (x, ya); }
    }
    g.setColour (c.dim); g.strokePath (pa, juce::PathStrokeType (1.2f));
    if (ctx.proc.crtOn()) { g.setColour (c.mid.withAlpha (0.2f)); g.strokePath (pp, juce::PathStrokeType (3.5f)); }
    g.setColour (c.mid); g.strokePath (pp, juce::PathStrokeType (1.6f));
    g.setColour (c.dim); g.setFont (mono (11.0f));
    playhead (g, r, (float) (playMs() / (viewS * 1000.0)));
    g.drawText ("bright = pitch (log Hz)   dim = amp (0 .. -60 dB)   " + juce::String (juce::roundToInt (viewS * 1000)) + " ms",
                6, getHeight() - 18, getWidth() - 12, 16, juce::Justification::left);
}

void EnvEditor::mouseMove (const juce::MouseEvent& e)
{
    if (isSynthGen ((int) ctx.get (iGen))) return;
    const int h = hitPoint (e.position, read());
    if (h != hover) { hover = h; repaint(); }
}
void EnvEditor::mouseDown (const juce::MouseEvent& e)
{
    if ((int) ctx.get (iGen) == gHat && plot().contains (e.position))
    {
        // hatin VCA (v0.25): vaaka = DECAY, pysty = DECAY CURVE
        hatDec0 = ctx.get (iHatDecay); c0 = ctx.get (iHatCurve); drag = 0; return;
    }
    if (isSynthGen ((int) ctx.get (iGen))) return;
    for (int i = 0; i < 3; ++i) if (tab (i).contains (e.getPosition())) { env = i; repaint(); return; }
    auto pts = read();
    drag = hitPoint (e.position, pts);
    const auto r = plot();
    if (drag < 0 && r.contains (e.position) && pts.n < kEnvPoints)
    {
        // uusi piste oikeaan kohtaan aikajärjestyksessä
        const float t = juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth());
        const float v = juce::jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight());
        int at = 1; while (at < pts.n && pts.t[at] < t) ++at;
        for (int i = pts.n; i > at; --i) { pts.t[i] = pts.t[i - 1]; pts.v[i] = pts.v[i - 1]; pts.c[i] = pts.c[i - 1]; }
        pts.t[at] = t; pts.v[at] = v; pts.c[at] = 0; ++pts.n;
        write (pts);
        drag = at;
    }
    if (drag >= 0) c0 = pts.c[drag];
}
void EnvEditor::mouseDrag (const juce::MouseEvent& e)
{
    if ((int) ctx.get (iGen) == gHat)
    {
        if (drag != 0) return;
        const float k = e.mods.isShiftDown() ? 0.2f : 1.0f;
        const auto* dd = descFor (iHatDecay);
        ctx.set (iHatDecay, juce::jlimit (dd->lo, dd->hi, hatDec0 * std::exp2 (k * (float) e.getDistanceFromDragStartX() / 90.0f)));
        ctx.set (iHatCurve, juce::jlimit (-1.0f, 1.0f, c0 - k * (float) e.getDistanceFromDragStartY() / 100.0f));
        repaint();
        return;
    }
    if (isSynthGen ((int) ctx.get (iGen))) return;
    if (drag < 0) return;
    auto pts = read();
    if (drag >= pts.n) return;
    const auto r = plot();
    if (e.mods.isAltDown() || e.mods.isCommandDown())
    {
        if (drag > 0) pts.c[drag] = juce::jlimit (-1.0f, 1.0f, c0 - (float) e.getDistanceFromDragStartY() / 120.0f);
    }
    else
    {
        float t = juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth());
        if (drag == 0) t = 0.0f;
        else if (drag == pts.n - 1) t = 1.0f;
        else t = juce::jlimit (pts.t[drag - 1], pts.t[drag + 1], t);
        pts.t[drag] = t;
        pts.v[drag] = juce::jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight());
    }
    write (pts);
}
void EnvEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if ((int) ctx.get (iGen) == gHat) { ctx.set (iHatCurve, 0.0f); repaint(); return; }   // DECAY CURVE takaisin 0
    if (isSynthGen ((int) ctx.get (iGen))) return;
    auto pts = read();
    const int i = hitPoint (e.position, pts);
    if (i <= 0 || i >= pts.n - 1) return;
    for (int k = i; k < pts.n - 1; ++k) { pts.t[k] = pts.t[k + 1]; pts.v[k] = pts.v[k + 1]; pts.c[k] = pts.c[k + 1]; }
    --pts.n; drag = -1;
    write (pts);
}

// ---------------------------------------------------------------------------
// Sekvensseri: klikkaus = isku päälle/pois, Shift = aksentti, Alt = haamu, oikea klikkaus = valikko (voimakkuus, rullat)
static int seqLenOf (const Ctx& ctx) { return ctx.proc.kit.seqLen.load() > 16 ? 32 : 16; }
void SeqView::paint (juce::Graphics& g)
{
    PalScope ps (4);
    const auto& c = pal();
    const auto gr = grid();
    const int len = seqLenOf (ctx);
    const float cw = gr.getWidth() / (float) len, ch = gr.getHeight() / (float) kPads;
    g.setFont (mono (len > 16 ? 11.0f : 13.0f));
    const int grp = juce::jlimit (2, 8, ctx.proc.kit.seqGroup.load());
    for (int s = 0; s < len; ++s)
    {
        const float x = gr.getX() + s * cw;
        if (s % grp == 0)   // iskun alku: sarake hieman vaaleampi (kuten trackerin joka 4. rivi), tahdin alku selvemmin
        {
            g.setColour (c.dim.withAlpha (s % 16 == 0 ? 0.30f : 0.17f));
            g.fillRect (juce::Rectangle<float> (x, (float) gr.getY(), cw, (float) gr.getHeight()));
        }
        if (s == step) { g.setColour (c.dim.withAlpha (0.5f)); g.fillRect (juce::Rectangle<float> (x, (float) gr.getY(), cw, (float) gr.getHeight())); }
        if (s == 16) { g.setColour (c.mid.withAlpha (0.6f)); g.fillRect (juce::Rectangle<float> (x - 1.0f, (float) gr.getY() - 16, 1.5f, (float) gr.getHeight() + 16)); }
        g.setColour (s % grp == 0 ? c.mid : c.dim);
        g.drawText (juce::String (s % 16 + 1), juce::Rectangle<float> (x, (float) gr.getY() - 16, cw, 14), juce::Justification::centred);
    }
    for (int p = 0; p < kPads; ++p)
    {
        PalScope pc ((int) ctx.proc.kit.pad[(size_t) p].p[pCategory].load() % 6);
        const auto& c = pal();
        const float y = gr.getY() + p * ch;
        g.setColour (p == ctx.pad ? c.bright : c.mid);
        g.setFont (mono (13.0f));
        g.drawText (juce::String (p + 1).paddedLeft ('0', 2) + " " + categoryShort ((int) ctx.proc.kit.pad[(size_t) p].p[pCategory].load()) + " "
                        + ctx.proc.padNames[p].substring (0, 6),
                    juce::Rectangle<float> (4, y, (float) gr.getX() - 48, ch), juce::Justification::centredLeft);
        {   // M / S (v0.25)
            const auto ms = juce::Rectangle<float> ((float) gr.getX() - 40.0f, y + 2.0f, 36.0f, ch - 4.0f);
            const auto& pp = ctx.proc.kit.pad[(size_t) p].p;
            for (int k = 0; k < 2; ++k)
            {
                const auto b = ms.withWidth (17.0f).translated (k * 19.0f, 0.0f);
                const bool on = (k == 0 ? pp[pMute] : pp[pSolo]).load() > 0.5f;
                g.setColour (on ? c.bright : c.dim.withAlpha (0.5f));
                if (on) g.fillRect (b); else g.drawRect (b, 1.0f);
                g.setColour (on ? c.bg : c.mid); g.setFont (mono (10.0f, true));
                g.drawText (k == 0 ? "M" : "S", b, juce::Justification::centred, false);
            }
            if (p == 0 && newOn (ctx) && pum::uutta::key ("seq.mutesolo")) newBadge (g, { ms.getX() + 4.0f, y - 9.0f, 28.0f, 9.0f }, false);
            g.setFont (mono (13.0f));
        }
        // v0.38: raitakohtainen pituus (askeleet sen jälkeen himmeinä, rajaviiva) ja raidan oma soittokohta
        const int tl = ctx.proc.kit.trackLenOf (p, len);
        const bool ownLen = ctx.proc.kit.trackLen[(size_t) p].load() > 0;
        if (ownLen && tl < len) { g.setColour (c.bright.withAlpha (0.8f)); g.fillRect (juce::Rectangle<float> (gr.getX() + tl * cw - 1.0f, y + 1.0f, 2.0f, ch - 2.0f)); }
        if (ownLen && kNow >= 0)
        {
            const int ps = (int) (kNow % tl);
            if (ps < len) { g.setColour (c.mid.withAlpha (0.45f)); g.drawRect (juce::Rectangle<float> (gr.getX() + ps * cw, y, cw, ch).reduced (1.0f), 1.0f); }
        }
        for (int s = 0; s < len; ++s)
        {
            const auto r = juce::Rectangle<float> (gr.getX() + s * cw, y, cw, ch).reduced (2.0f);
            const uint8_t v = ctx.proc.kit.seq[(size_t) p][(size_t) s].load();
            const int lv = steps::level (v);
            const bool sel = p == selPad && s == selStep;
            if (sel) { g.setColour (c.bright); g.drawRect (r.expanded (1.5f), 1.0f); }
            const float fade = s >= tl ? 0.3f : 1.0f;
            if (lv == 0) { g.setColour ((s % grp == 0 ? c.dim : c.dim.withAlpha (0.55f)).withMultipliedAlpha (fade)); g.fillRect (r.withSizeKeepingCentre (3, 3)); continue; }
            const auto x = ctx.proc.kit.seqx[(size_t) p][(size_t) s].get();
            const int n = steps::totalHits (v, x.roll);
            const auto col = lv == steps::lvAccent ? c.bright : lv == steps::lvGhost ? c.dim : c.mid;
            auto body = lv == steps::lvAccent ? r : lv == steps::lvGhost ? r.reduced (r.getWidth() * 0.3f, r.getHeight() * 0.3f)
                                                                        : r.reduced (r.getWidth() * 0.15f, r.getHeight() * 0.15f);
            body.translate (0.01f * (float) x.micro * cw * 0.6f, 0.0f);   // mikroajoitus: runko siirtyy
            g.setColour (col.withMultipliedAlpha (fade * (x.prob < 100 ? 0.45f + 0.0055f * (float) x.prob : 1.0f)));   // todennäköisyys: haaleampi
            if (n == 1) g.fillRect (body);
            else
            {
                // rulla: n pystypalkkia ajoituksen mukaan, voimistuva / hiljenevä = korkeus
                const float bw = body.getWidth() / (float) (2 * n - 1);
                const int rt = steps::rollTime (x.roll);
                for (int i = 0; i < n; ++i)
                {
                    const float k = steps::decrescendo (x.roll) ? (float) (n - i) / (float) n : steps::crescendo (v) ? (float) (i + 1) / (float) n : 1.0f;
                    const float hgt = body.getHeight() * (0.35f + 0.65f * k);
                    const float bx = juce::jmin (body.getRight() - bw, body.getX() + (float) steps::rollPos (i, n, rt) * body.getWidth() * (float) (2 * n) / (float) (2 * n - 1));
                    g.fillRect (juce::Rectangle<float> (bx, body.getBottom() - hgt, juce::jmax (1.0f, bw), hgt));
                }
            }
            // merkit askeleen yläreunassa: vasen = ehto / todennäköisyys, oikea = parametrilukko
            g.setColour (c.bright.withMultipliedAlpha (fade));
            if (x.cond != 0 || x.prob < 100) g.fillRect (juce::Rectangle<float> (r.getX(), r.getY() - 3.0f, r.getWidth() * 0.4f, 2.5f));
            if (x.lt != std::array<uint16_t, steps::kLocks> {}) g.fillRect (juce::Rectangle<float> (r.getRight() - r.getWidth() * 0.4f, r.getY() - 3.0f, r.getWidth() * 0.4f, 2.5f));
        }
    }
}
void SeqView::mouseDown (const juce::MouseEvent& e)
{
    const auto gr = grid();
    if (e.x < gr.getX() && e.y >= gr.getY() && e.y < gr.getBottom())
    {
        const int p = (int) ((e.y - gr.getY()) / (gr.getHeight() / (float) kPads));
        if (! juce::isPositiveAndBelow (p, kPads)) return;
        // M / S -napit nimen oikealla puolella (v0.25; sama tila kuin mikserinäkymässä)
        const float ch = gr.getHeight() / (float) kPads;
        const auto ms = juce::Rectangle<float> ((float) gr.getX() - 40.0f, gr.getY() + p * ch + 2.0f, 36.0f, ch - 4.0f);
        if (ms.contains (e.position))
        {
            const bool solo = e.position.x >= ms.getCentreX();
            auto& a = ctx.proc.kit.pad[(size_t) p].p[(size_t) (solo ? pSolo : pMute)];
            if (e.mods.isPopupMenu()) { for (auto& pd : ctx.proc.kit.pad) pd.p[(size_t) (solo ? pSolo : pMute)].store (0.0f); }
            else a.store (a.load() > 0.5f ? 0.0f : 1.0f);
            repaint(); return;
        }
        if (e.mods.isPopupMenu()) { if (openPad) openPad (p); return; }   // oikea klikkaus: padin editori (v0.25)
        ctx.proc.hitFromUi (p, 1.0f);   // vasen: vain soittaa (valittu padi ei vaihdu)
        return;
    }
    if (! gr.contains (e.getPosition())) return;
    const int len = seqLenOf (ctx);
    const int s = (int) ((e.x - gr.getX()) / (gr.getWidth() / (float) len));
    const int p = (int) ((e.y - gr.getY()) / (gr.getHeight() / (float) kPads));
    if (! juce::isPositiveAndBelow (s, len) || ! juce::isPositiveAndBelow (p, kPads)) return;
    auto& cell = ctx.proc.kit.seq[(size_t) p][(size_t) s];
    const uint8_t v = cell.load();
    const int lv = steps::level (v);
    // v0.38: klikattu askel valitaan askelpaneeliin (ctrl / cmd-klikkaus = vain valinta, askel ei muutu)
    selPad = p; selStep = s;
    if (e.mods.isCommandDown() && ! e.mods.isPopupMenu()) { if (onSelect) onSelect(); repaint(); return; }
    if (e.mods.isPopupMenu())
    {
        if (onSelect) onSelect();
        repaint();
        juce::PopupMenu m;
        m.addSectionHeader ("STEP " + juce::String (s + 1));
        m.addItem (1, "OFF", true, lv == 0);
        m.addItem (2, "HIT", true, lv == steps::lvOn);
        m.addItem (3, "ACCENT", true, lv == steps::lvAccent);
        m.addItem (4, "GHOST (-14 dB)", true, lv == steps::lvGhost);
        m.addSeparator();
        for (int n = 1; n <= 4; ++n) m.addItem (10 + n, n == 1 ? juce::String ("SINGLE HIT") : "ROLL x" + juce::String (n), lv != 0, steps::hits (v) == n);
        m.addItem (20, "ROLL CRESCENDO", lv != 0 && steps::hits (v) > 1, steps::crescendo (v));
        juce::Component::SafePointer<SeqView> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [sp, p, s] (int r)
        {
            if (sp == nullptr || r == 0) return;
            auto& c2 = sp->ctx.proc.kit.seq[(size_t) p][(size_t) s];
            const uint8_t w = c2.load();
            if (r >= 1 && r <= 4) c2.store (r == 1 ? (uint8_t) 0 : steps::make (r == 2 ? steps::lvOn : r == 3 ? steps::lvAccent : steps::lvGhost, steps::hits (w), steps::crescendo (w)));
            else if (r > 10 && r <= 14) c2.store (steps::make (steps::level (w), r - 10, steps::crescendo (w) && r > 11));
            else if (r == 20) c2.store (steps::make (steps::level (w), steps::hits (w), ! steps::crescendo (w)));
            if (steps::level (c2.load()) == 0) sp->ctx.proc.kit.seqx[(size_t) p][(size_t) s].reset();
            if (sp->onSelect) sp->onSelect();
            sp->repaint();
        });
        return;
    }
    if (e.mods.isShiftDown()) cell.store (steps::make (lv == steps::lvAccent ? steps::lvOn : steps::lvAccent, steps::hits (v), steps::crescendo (v)));
    else if (e.mods.isAltDown()) cell.store (lv == steps::lvGhost ? (uint8_t) 0 : steps::make (steps::lvGhost));
    else cell.store (lv == 0 ? steps::make (steps::lvOn) : (uint8_t) 0);
    if (steps::level (cell.load()) == 0) ctx.proc.kit.seqx[(size_t) p][(size_t) s].reset();   // poistettu askel: lisätiedot nollataan
    if (onSelect) onSelect();
    repaint();
}

// ---------------------------------------------------------------------------
// v0.38 (erä 6) askelpaneeli
StepPanel::StepPanel (Ctx& c) : ctx (c)
{
    for (int i = 0; i < steps::kLocks; ++i)
    {
        addChildComponent (lockBtn[(size_t) i]);
        lockBtn[(size_t) i].onClick = [this, i] { lockMenu (i); };
        lockBtn[(size_t) i].setTooltip (juce::String::fromUTF8 ("Parametrilukko: valitse kohde (askeleen taso, panorointi, velocity tai minkä tahansa kerroksen parametri). Arvo korvaa padin arvon vain tämän askeleen iskun ajaksi; padin oma ääni ei muutu. Esim. hatin DECAY pidemmäksi yhdellä askeleella, kickin TUNE alas fillissä."));
    }
    addChildComponent (clearBtn); addChildComponent (allBtn);
    clearBtn.setTooltip (juce::String::fromUTF8 ("Nollaa valitun askeleen lisätiedot (todennäköisyys, ehto, mikroajoitus, rullan muoto, lukot). Askel jää päälle."));
    allBtn.setTooltip (juce::String::fromUTF8 ("Kopioi valitun askeleen lisätiedot (todennäköisyys, ehto, mikroajoitus, rullan muoto, lukot) raidan kaikille iskuille."));
    clearBtn.onClick = [this]
    {
        if (pad < 0) return;
        ctx.proc.kit.seqx[(size_t) pad][(size_t) step].reset();
        rebuild(); if (changed) changed();
    };
    allBtn.onClick = [this]
    {
        if (pad < 0) return;
        const auto x = ctx.proc.kit.seqx[(size_t) pad][(size_t) step].get();
        int n = 0;
        for (int s = 0; s < kSteps; ++s)
            if (s != step && steps::level (ctx.proc.kit.seq[(size_t) pad][(size_t) s].load()) != 0) { ctx.proc.kit.seqx[(size_t) pad][(size_t) s].set (x); ++n; }
        if (ctx.status) ctx.status ("STEP SETTINGS COPIED TO " + juce::String (n) + " HITS");
        if (changed) changed();
    };
}
void StepPanel::paint (juce::Graphics& g)
{
    PalScope ps (2);
    const auto& c = pal();
    g.setColour (c.dim); g.drawRect (getLocalBounds(), 1);
    g.setFont (mono (14.0f, true)); g.setColour (c.bright);
    if (pad < 0)
    {
        g.drawText ("STEP", 10, 6, 200, 18, juce::Justification::centredLeft);
        g.setFont (mono (13.0f)); g.setColour (c.mid);
        const char* t[] = { "Click a step in the grid to select it.", "", "click          = step on / off (and select)", "ctrl-click     = select only", "shift-click    = accent", "alt-click      = ghost",
                            "right click    = level / roll menu", "", "Here: probability, condition, micro timing,", "roll shape, track length, parameter locks." };
        int y = 34; for (auto* l : t) { g.drawText (l, 10, y, getWidth() - 20, 16, juce::Justification::centredLeft); y += 18; }
    }
    else
    {
        const int cat = (int) ctx.proc.kit.pad[(size_t) pad].p[pCategory].load();
        g.drawText ("STEP " + juce::String (step + 1) + "   PAD " + juce::String (pad + 1).paddedLeft ('0', 2) + " " + categoryShort (cat) + " " + ctx.proc.padNames[pad].substring (0, 12),
                    10, 6, getWidth() - 60, 18, juce::Justification::centredLeft);
        g.setFont (mono (12.0f)); g.setColour (c.mid);
        g.drawText ("LOCKS", 202, 28, 100, 14, juce::Justification::centredLeft);
        if (steps::level (ctx.proc.kit.seq[(size_t) pad][(size_t) step].load()) == 0)
        { g.setColour (c.dim); g.drawText ("(step is off)", getWidth() - 150, 6, 100, 18, juce::Justification::centredRight); }
    }
    if (newOn (ctx) && pum::uutta::key ("seq.steppanel")) newBadge (g, getLocalBounds().toFloat().reduced (2.0f), false);
}
void StepPanel::select (int p, int s)
{
    namespace S = pum::steps;
    pad = juce::isPositiveAndBelow (p, kPads) && juce::isPositiveAndBelow (s, kSteps) ? p : -1; step = pad < 0 ? -1 : s;
    rows.clear();
    for (auto& b : lockBtn) b.setVisible (pad >= 0);
    clearBtn.setVisible (pad >= 0); allBtn.setVisible (pad >= 0);
    if (pad < 0) { repaint(); return; }
    auto& kit = ctx.proc.kit;
    auto* cell = &kit.seq[(size_t) pad][(size_t) step];
    auto* x = &kit.seqx[(size_t) pad][(size_t) step];
    auto touch = [this] { if (changed) changed(); };
    static const char* lvN[] = { "OFF", "HIT", "ACCENT", "GHOST" };
    static const char* rtN[] = { "EVEN", "ACCEL", "DECEL" };
    static const char* rvN[] = { "FLAT", "CRESC", "DECRESC" };
    static const char* tlN[] = { "PATTERN", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32" };
    static const Desc dLv { 0, "STEP", "LEVEL", 0, 3, 1, 0, uChoice, 0, 3, lvN, 4, "Askeleen voimakkuus: OFF, HIT, ACCENT tai GHOST (hiljainen haamuisku)." };
    static const Desc dPr { 0, "STEP", "PROBABILITY", 0, 1, 1, 0, uPct, 0.25f, 1, nullptr, 0, "Todennäköisyys, jolla askel soi. Arvotaan joka kierroksella erikseen (sama kohta kappaleessa antaa saman tuloksen, joten isännän luuppi toistuu samana). Ruudukossa askel on sitä haaleampi, mitä pienempi todennäköisyys." };
    static const Desc dCd { 0, "STEP", "CONDITION", 0, S::cdCount - 1, 0, 0, uChoice, 0, S::cdCount - 1, S::condNames(), S::cdCount, "Ehto: A:B = soi raidan B kierroksen jaksossa kierroksella A (1:2 = joka toinen kierros, ensimmäisellä; 4:4 = joka neljännen lopuksi). FILL = vain kun FILL on päällä (nappi tai AUTOFILL), NOT FILL = vain kun ei. FIRST = vain ensimmäisellä kierroksella käynnistyksen jälkeen, NOT FIRST = muilla." };
    static const Desc dMi { 0, "STEP", "MICRO", -0.5f, 0.5f, 0, 0, uPct, -0.2f, 0.2f, nullptr, 0, "Mikroajoitus: askel aikaisemmin (-) tai myöhemmin (+), prosentteina 16-osasta. 120 BPM:ssä 10 % = 12,5 ms. Laahaava virveli +5 .. +15 %, kiirehtivä hatti -5 %. Lisätään swingiin ja grooveen." };
    static const Desc dRo { 0, "STEP", "ROLL HITS", 1, 8, 1, 0, uInt, 1, 4, nullptr, 0, "Iskuja askeleen sisällä (rulla / ratchet): 1 = yksi isku, enintään 8." };
    static const Desc dRt { 0, "STEP", "ROLL TIME", 0, 2, 0, 0, uChoice, 0, 2, rtN, 3, "Rullan ajoitus: EVEN = tasavälein, ACCEL = kiihtyvä (välit lyhenevät), DECEL = hidastuva (välit pitenevät, pomppiva pallo)." };
    static const Desc dRv { 0, "STEP", "ROLL VELOCITY", 0, 2, 0, 0, uChoice, 0, 2, rvN, 3, "Rullan voimakkuus: FLAT = tasainen, CRESC = voimistuu, DECRESC = hiljenee." };
    static const Desc dTl { 0, "STEP", "TRACK LENGTH", 0, 32, 0, 0, uChoice, 0, 32, tlN, 33, "Tämän padin raidan pituus askelina (polymetria). PATTERN = kuvion pituus (STEPS). Esim. hatti 12 ja kick 16: hatin kuvio kiertää kickin yli ja palaa kohdalleen 3 tahdin välein. Ehtojen kierros lasketaan raidan omasta pituudesta." };
    auto add = [this] (const Desc& d, std::function<float()> get, std::function<void (float)> set, int col, int row)
    {
        auto r = std::make_unique<BarRow> (ctx, d, std::move (get), std::move (set));
        r->area = 2;
        r->setBounds (col == 0 ? 8 : 200, (col == 0 ? 30 : 44) + row * 22, col == 0 ? 182 : 184, 18);
        addAndMakeVisible (*r);
        rows.push_back (std::move (r));
    };
    add (dLv, [cell] { return (float) S::level (cell->load()); }, [this, cell, x, touch] (float v)
         {
             const int lv = juce::jlimit (0, 3, juce::roundToInt (v)); const uint8_t w = cell->load();
             cell->store (lv == 0 ? (uint8_t) 0 : S::make (lv, S::hits (w), S::crescendo (w)));
             if (lv == 0) x->reset();
             touch(); repaint();
         }, 0, 0);
    add (dPr, [x] { return 0.01f * (float) x->prob.load(); }, [x, touch] (float v) { x->prob.store ((uint8_t) juce::jlimit (0, 100, juce::roundToInt (v * 100.0f))); touch(); }, 0, 1);
    add (dCd, [x] { return (float) x->cond.load(); }, [x, touch] (float v) { x->cond.store ((uint8_t) juce::jlimit (0, (int) S::cdCount - 1, juce::roundToInt (v))); touch(); }, 0, 2);
    add (dMi, [x] { return 0.01f * (float) x->micro.load(); }, [x, touch] (float v) { x->micro.store ((int8_t) juce::jlimit (-50, 50, juce::roundToInt (v * 100.0f))); touch(); }, 0, 3);
    add (dRo, [cell, x] { return (float) S::totalHits (cell->load(), x->roll.load()); }, [cell, x, touch] (float v)
         {
             const int n = juce::jlimit (1, 8, juce::roundToInt (v)); const uint8_t w = cell->load(), r = x->roll.load();
             if (S::level (w) != 0) cell->store (S::make (S::level (w), juce::jmin (4, n), S::crescendo (w)));
             x->roll.store (S::makeRoll (S::rollTime (r), S::decrescendo (r), n));
             touch();
         }, 0, 4);
    add (dRt, [x] { return (float) S::rollTime (x->roll.load()); }, [cell, x, touch] (float v)
         { const uint8_t r = x->roll.load(); x->roll.store (S::makeRoll (juce::roundToInt (v), S::decrescendo (r), S::totalHits (cell->load(), r))); touch(); }, 0, 5);
    add (dRv, [cell, x] { return S::decrescendo (x->roll.load()) ? 2.0f : S::crescendo (cell->load()) ? 1.0f : 0.0f; }, [cell, x, touch] (float v)
         {
             const int m = juce::jlimit (0, 2, juce::roundToInt (v)); const uint8_t w = cell->load(), r = x->roll.load();
             if (S::level (w) != 0) cell->store (S::make (S::level (w), S::hits (w), m == 1));
             x->roll.store (S::makeRoll (S::rollTime (r), m == 2, S::totalHits (w, r)));
             touch();
         }, 0, 6);
    const int pd = pad;
    add (dTl, [this, pd] { return (float) ctx.proc.kit.trackLen[(size_t) pd].load(); }, [this, pd, touch] (float v) { ctx.proc.kit.trackLen[(size_t) pd].store ((uint8_t) juce::jlimit (0, kSteps, juce::roundToInt (v))); touch(); }, 0, 7);
    // lukot
    static const Desc dLl { 0, "LOCK", "STEP LEVEL", -24, 12, 0, 0, uDb, -12, 6, nullptr, 0, "Tämän askeleen taso desibeleinä padin tason päälle." };
    static const Desc dLp { 0, "LOCK", "PAN", -1, 1, 0, 0, uPlain, -1, 1, nullptr, 0, "Tämän askeleen panorointi (korvaa padin panoroinnin)." };
    static const Desc dLvel { 0, "LOCK", "VELOCITY", 0.02f, 1, 0.72f, 0, uPct, 0.2f, 1, nullptr, 0, "Tämän askeleen velocity (korvaa HIT / ACCENT / GHOST -voimakkuuden; vaikuttaa ääneen kuten koskettimilta soitettu velocity)." };
    for (int i = 0; i < S::kLocks; ++i)
    {
        const int t = x->lt[(size_t) i].load();
        auto& b = lockBtn[(size_t) i];
        b.setBounds (200, 44 + i * 44, 184, 18);
        const Desc* d = nullptr; juce::String nm = "(none)";
        if (t == S::ltLevel) { d = &dLl; nm = "STEP LEVEL"; }
        else if (t == S::ltPan) { d = &dLp; nm = "PAN"; }
        else if (t == S::ltVel) { d = &dLvel; nm = "VELOCITY"; }
        else if (t >= S::ltLayer)
        {
            const int li = (t - S::ltLayer) / kLayerFloats, idx = (t - S::ltLayer) % kLayerFloats;
            d = descFor (idx);
            if (d) nm = "L" + juce::String (li + 1) + " " + genNames()[juce::jlimit (0, (int) gCount - 1, (int) kit.pad[(size_t) pad].layer[(size_t) juce::jmin (li, kLayers - 1)].v[iGen].load())] + ": " + d->section;
        }
        b.setButtonText ("LOCK " + juce::String (i + 1) + " > " + nm);
        if (d) add (*d, [x, i] { return x->lv[(size_t) i].load(); }, [x, i, touch] (float v) { x->lv[(size_t) i].store (v); touch(); }, 1, 2 * i + 1);
    }
    clearBtn.setBounds (8, 224, 88, 18); allBtn.setBounds (102, 224, 88, 18);
    repaint();
}
void StepPanel::lockMenu (int i)
{
    namespace S = pum::steps;
    if (pad < 0) return;
    auto& kit = ctx.proc.kit;
    juce::PopupMenu m;
    const int cur = kit.seqx[(size_t) pad][(size_t) step].lt[(size_t) i].load();
    m.addItem (9999, "NONE (remove lock)", true, cur == 0);
    m.addItem (S::ltLevel, "STEP LEVEL (dB)", true, cur == S::ltLevel);
    m.addItem (S::ltPan, "PAN", true, cur == S::ltPan);
    m.addItem (S::ltVel, "VELOCITY", true, cur == S::ltVel);
    m.addSeparator();
    for (int l = 0; l < kLayers; ++l)
    {
        const int gen = (int) kit.pad[(size_t) pad].layer[(size_t) l].v[iGen].load();
        if (gen == gOff) continue;
        juce::PopupMenu lm; juce::PopupMenu sec; juce::String secName;
        auto flush = [&] { if (secName.isNotEmpty()) lm.addSubMenu (secName, sec); sec = {}; };
        for (auto& d : descs())
        {
            if (d.idx == iGen || ! descForGen (d.idx, gen)) continue;
            if (secName != d.section) { flush(); secName = d.section; }
            const int code = S::ltLayer + l * kLayerFloats + d.idx;
            sec.addItem (code, d.name, true, cur == code);
        }
        flush();
        m.addSubMenu ("LAYER " + juce::String (l + 1) + "  " + genNames()[juce::jlimit (0, (int) gCount - 1, gen)], lm);
    }
    juce::Component::SafePointer<StepPanel> sp (this);
    const int p = pad, s = step;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&lockBtn[(size_t) i]), [sp, p, s, i] (int r)
    {
        if (sp == nullptr || r <= 0 || sp->pad != p || sp->step != s) return;
        auto& k = sp->ctx.proc.kit;
        auto& x = k.seqx[(size_t) p][(size_t) s];
        float v = 0.0f;
        if (r == 9999) r = 0;
        else if (r == S::ltPan) v = k.pad[(size_t) p].p[pPan].load();
        else if (r == S::ltVel) v = S::velocity (juce::jmax (1, S::level (k.seq[(size_t) p][(size_t) s].load())));
        else if (r >= S::ltLayer) v = k.pad[(size_t) p].layer[(size_t) ((r - S::ltLayer) / kLayerFloats)].v[(size_t) ((r - S::ltLayer) % kLayerFloats)].load();   // alkuarvo = padin nykyinen arvo
        x.lv[(size_t) i].store (v); x.lt[(size_t) i].store ((uint16_t) r);
        sp->rebuild(); if (sp->changed) sp->changed();
    });
}

// ---------------------------------------------------------------------------
void TextPanel::paint (juce::Graphics& g)
{
    const auto& c = pal();
    box (g, getLocalBounds().toFloat());
    g.setFont (mono (14.0f));
    int y = 12;
    for (auto& l : lines)
    {
        g.setColour (l.startsWith ("#") ? c.bright : c.mid);
        g.drawText (l.startsWith ("#") ? l.substring (1) : l, 16, y, getWidth() - 32, 18, juce::Justification::left);
        y += l.startsWith ("#") ? 22 : 18;
    }
}

void SetupPanel::paint (juce::Graphics& g)
{
    const auto& c = pal();
    box (g, getLocalBounds().toFloat());
    g.setColour (c.bright); g.setFont (mono (15.0f, true));
    g.drawText ("SETUP", 20, 14, 200, 20, juce::Justification::left);
    auto& pr = ctx.proc;
    const juce::String items[] = {
        "OUTPUT FOLDER   " + pr.outputFolder().getFullPathName(),
        "                [ CHANGE ]   [ OPEN ]",
        juce::String ("NORMALIZE       ") + (pr.normalizeOn() ? "ON  (-0.3 dBFS)" : "OFF"),
        juce::String ("THEME           ") + themeName (pr.theme()),
        juce::String ("CRT GLOW        ") + (pr.crtOn() ? "ON" : "OFF"),
        juce::String ("UI SIZE         ") + juce::String (juce::roundToInt ((pr.uiScale() > 0 ? pr.uiScale() : 1.0) * 100.0)) + " %   (click = next size, or drag the window corner)",
        juce::String ("EMBED SAMPLES   ") + (pr.embedOn() ? "ON  (samples saved inside the kit / project)" : "OFF (kit remembers file paths only)"),
        "SESSION         [ SAVE ]   [ LOAD ]   " + (pr.lastSession().existsAsFile() ? pr.lastSession().getFileName() : juce::String ("(whole program state to a file)")),
        juce::String ("NEW MARKERS     ") + (pr.newMarkersOn() ? "ON  (new features of v" + juce::String (pum::uutta::kVersion) + " marked for testing)" : juce::String ("OFF")),
        "FORMAT          WAV 24-bit, " + juce::String (juce::roundToInt (pr.currentSampleRate())) + " Hz, stereo",
        "VERSION         v" PUM_VERSION "   build " + buildTime (true),
    };
    g.setFont (mono (14.5f));
    for (int i = 0; i < 11; ++i)
    {
        const auto r = row (i);
        if (i == 8 && newOn (ctx) && pum::uutta::key ("setup.newmarkers")) newBadge (g, r.toFloat(), true);
        if (r.contains (getMouseXYRelative()) && i >= 1 && i <= 8) { g.setColour (c.dim.withAlpha (0.4f)); g.fillRect (r); }
        g.setColour (i == 0 ? c.bright : c.mid);
        g.drawText (items[i], r.reduced (6, 0), juce::Justification::centredLeft, true);
    }
    g.setColour (c.dim); g.setFont (mono (12.5f));
    g.drawText (juce::String::fromUTF8 ("Tallennus: F10 = kuultu isku, F3 = kahdeksan variaatiota. Numerointi jatkuu kansion suurimmasta."),
                20, getHeight() - 30, getWidth() - 40, 18, juce::Justification::left);
}
void SetupPanel::mouseDown (const juce::MouseEvent& e)
{
    auto& pr = ctx.proc;
    if (row (1).contains (e.getPosition()))
    {
        if (e.x < row (1).getX() + 330)
        {
            chooser = std::make_unique<juce::FileChooser> ("Output folder", pr.outputFolder());
            juce::Component::SafePointer<SetupPanel> sp (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp] (const juce::FileChooser& fc)
            {
                if (sp == nullptr) return;
                const auto f = fc.getResult();
                if (f.isDirectory()) { sp->ctx.proc.setOutputFolder (f); if (sp->ctx.selectionChanged) sp->ctx.selectionChanged(); }
                sp->repaint();
            });
        }
        else
        {
            pr.outputFolder().createDirectory();
            pr.outputFolder().startAsProcess();
        }
    }
    else if (row (2).contains (e.getPosition())) pr.setSetting ("normalize", ! pr.normalizeOn());
    else if (row (3).contains (e.getPosition())) { pr.setSetting ("theme", (pr.theme() + 1) % numThemes()); if (themeChanged) themeChanged(); }
    else if (row (4).contains (e.getPosition())) { pr.setSetting ("crt", ! pr.crtOn()); if (themeChanged) themeChanged(); }
    else if (row (5).contains (e.getPosition()) && scaleNext) scaleNext();
    else if (row (6).contains (e.getPosition())) pr.setSetting ("embed", ! pr.embedOn());
    else if (row (8).contains (e.getPosition())) { pr.setSetting ("newMarkers", ! pr.newMarkersOn()); if (themeChanged) themeChanged(); }
    else if (row (7).contains (e.getPosition()) && e.x >= row (7).getX() + 130 && e.x < row (7).getX() + 360)
    {
        // SESSION: koko ohjelman tila tiedostoon / tiedostosta (lataus tekee varmuuskopion nykyisestä)
        const bool save = e.x < row (7).getX() + 245;
        const auto start = pr.lastSession().existsAsFile() ? pr.lastSession() : pr.sessionFolder().getChildFile ("pum.pumsession");
        pr.sessionFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> (save ? "Save session" : "Load session", start, "*.pumsession");
        juce::Component::SafePointer<SetupPanel> sp (this);
        const int flags = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                               : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        chooser->launchAsync (flags, [sp, save] (const juce::FileChooser& fc)
        {
            if (sp == nullptr) return;
            auto f = fc.getResult();
            if (f == juce::File()) return;
            auto& p = sp->ctx.proc;
            if (save)
            {
                if (! f.hasFileExtension ("pumsession")) f = f.withFileExtension ("pumsession");
                const bool ok = p.saveSession (f);
                if (sp->ctx.status) sp->ctx.status (ok ? "SESSION SAVED > " + f.getFileName() : juce::String ("SESSION SAVE FAILED"));
            }
            else
            {
                const bool ok = p.loadSession (f);
                if (sp->ctx.status) sp->ctx.status (ok ? "SESSION LOADED < " + f.getFileName() + "   (previous state: _ennen_latausta.pumsession)" : juce::String ("NOT A PUM SESSION"));
            }
            sp->repaint();
        });
    }
    repaint();
}

// ---------------------------------------------------------------------------
static const char* kFNames[] = { "", "HELP", "RAND", "VAR x8", "LOCK", "SEQ", "COPY", "PASTE", "INIT", "PLAY", "SAVE WAV", "SETUP", "MIX" };
juce::Rectangle<int> FKeyBar::key (int k) const { const int w = getWidth() / 12; return { (k - 1) * w, 0, w - 4, getHeight() }; }
void FKeyBar::paint (juce::Graphics& g)
{
    PalScope ps (-1);
    const auto& c = pal();
    for (int k = 1; k <= 12; ++k)
    {
        if (off[(size_t) k]) continue;
        auto r = key (k);
        const bool hot = r.contains (getMouseXYRelative()) && isMouseOver();
        auto kr = r.removeFromLeft (32).reduced (0, 3);
        g.setColour (lit[(size_t) k] ? c.bright : c.dim); g.fillRect (kr);
        g.setColour (c.bg); g.setFont (mono (13.0f, true));
        g.drawText ("F" + juce::String (k), kr, juce::Justification::centred);
        g.setColour (hot || lit[(size_t) k] ? c.bright : c.mid); g.setFont (mono (13.5f));
        g.drawText (sub[(size_t) k].isEmpty() ? juce::String (kFNames[k]) : juce::String (kFNames[k]) + " " + sub[(size_t) k], r.withTrimmedLeft (5), juce::Justification::centredLeft);
    }
}
void FKeyBar::mouseDown (const juce::MouseEvent& e)
{
    for (int k = 1; k <= 12; ++k)
        if (key (k).contains (e.getPosition()))
        {
            if (e.mods.isPopupMenu() && onAltKey) onAltKey (k);
            else if (onKey) onKey (k);
            return;
        }
}

// ---------------------------------------------------------------------------
Look::Look() { refresh(); }
void Look::refresh()
{
    const auto& c = pal();
    setColour (juce::TooltipWindow::backgroundColourId, c.bg.brighter (0.06f));
    setColour (juce::TooltipWindow::outlineColourId, c.mid);
    setColour (juce::TooltipWindow::textColourId, c.bright);
    setColour (juce::PopupMenu::backgroundColourId, c.bg);
    setColour (juce::PopupMenu::textColourId, c.mid);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, c.mid);
    setColour (juce::PopupMenu::highlightedTextColourId, c.bg);
    setColour (juce::TextEditor::backgroundColourId, c.bg);
    setColour (juce::TextEditor::textColourId, c.bright);
    setColour (juce::TextEditor::outlineColourId, c.dim);
    setColour (juce::TextEditor::focusedOutlineColourId, c.mid);
    setColour (juce::TextEditor::highlightColourId, c.dim);
    setColour (juce::CaretComponent::caretColourId, c.bright);
    setColour (juce::ResizableWindow::backgroundColourId, c.bg);
    setColour (juce::DocumentWindow::textColourId, c.mid);
    setColour (juce::TextButton::buttonColourId, c.bg);
    setColour (juce::TextButton::textColourOffId, c.mid);
    setColour (juce::ComboBox::backgroundColourId, c.bg);
    setColour (juce::ComboBox::textColourId, c.mid);
    setColour (juce::ComboBox::outlineColourId, c.dim);
    setColour (juce::ListBox::backgroundColourId, c.bg);
    setColour (juce::ListBox::textColourId, c.mid);
    setColour (juce::Label::textColourId, c.mid);
    setColour (juce::ScrollBar::thumbColourId, c.dim);
    getCurrentColourScheme().setUIColour (juce::LookAndFeel_V4::ColourScheme::windowBackground, c.bg);
    getCurrentColourScheme().setUIColour (juce::LookAndFeel_V4::ColourScheme::widgetBackground, c.bg);
    getCurrentColourScheme().setUIColour (juce::LookAndFeel_V4::ColourScheme::menuBackground, c.bg);
    getCurrentColourScheme().setUIColour (juce::LookAndFeel_V4::ColourScheme::defaultText, c.mid);
    getCurrentColourScheme().setUIColour (juce::LookAndFeel_V4::ColourScheme::highlightedFill, c.mid);
    getCurrentColourScheme().setUIColour (juce::LookAndFeel_V4::ColourScheme::outline, c.dim);
}
juce::Typeface::Ptr Look::getTypefaceForFont (const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName() || f.getTypefaceName() == juce::Font::getDefaultMonospacedFontName())
        return f.isBold() ? tfMedium() : tfRegular();
    return LookAndFeel_V4::getTypefaceForFont (f);
}
juce::Rectangle<int> Look::getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) { return kh::ui::tooltipBounds (t, p, a); }
void Look::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) { kh::ui::drawTooltip (*this, g, t, w, h); }
void Look::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (pal().bg);
    g.setColour (pal().mid); g.drawRect (0, 0, w, h, 1);
}
} // namespace ui

// ===========================================================================
// TYYLI-MODUULI: valittu satunnaistuksen tyyli asetuksista
static int randStyleSetting (PumProcessor& pr)
{
    auto* st = pr.settings.getUserSettings();
    return st ? juce::jlimit (0, (int) rsCount - 1, st->getIntValue ("randStyle", 0)) : 0;
}

PumEditor::PumEditor (PumProcessor& p) : AudioProcessorEditor (&p), proc (p), ctx { p }
{
    ui::setTheme (proc.theme());
    look.refresh();
    setLookAndFeel (&look);

    ctx.dataChanged = [this] { dirty = true; lastChange = juce::Time::getMillisecondCounter(); };
    ctx.selectionChanged = [this] { envEd.hitAt = -1.0; refreshAll(); };
    ctx.status = [this] (const juce::String& s) { statusText = s; statusTime = juce::Time::getMillisecondCounter(); repaintD ({ 0, 0, kW, 46 }); };

    for (auto* c : std::initializer_list<juce::Component*> { &pads, &layers, &snaps, &hit, &envEd, &seq, &help, &setup, &fbar })
        addAndMakeVisible (c);
    fbar.onKey = [this] (int k) { fkey (k); };
    fbar.onAltKey = [this] (int k) { if (k == 2) chooseRandStyle(); };   // TYYLI-MODUULI
    if (const int st = randStyleSetting (proc); st != rsFree) fbar.sub[2] = randStyleName (st);
    // SAMPLER-MODUULI
    samplePanel = std::make_unique<ui::SamplePanel> (ctx);
    samplePanel->loaded = [this] { refreshAll(); };
    samplePanel->playMs = [this] { return envEd.playing ? envEd.playMs() : -1.0f; };
    samplePanel->browse = [this] { showMode (mode == 5 ? 0 : 5); };
    addChildComponent (*samplePanel);
    browser = std::make_unique<ui::SampleBrowser> (ctx);
    browser->loaded = [this] { refreshAll(); };
    browser->closed = [this] { showMode (0); };
    addChildComponent (*browser);
    // LOGIC-MODUULI
    logicView = std::make_unique<ui::LogicView> (proc);
    logicView->status = ctx.status;
    seqTabs = std::make_unique<ui::PageTabs>();
    seqTabs->onPage = [this] (int pg) { showMode (pg == 1 && ! proc.lite ? 4 : 1); };
    if (proc.lite) fbar.off[5] = fbar.off[9] = true;   // KEVYT VERSIO: ei sekvenssereitä (mikseri ja efektit mukana)
    addChildComponent (*logicView); addChildComponent (*seqTabs);
    setup.scaleNext = [this]
    {
        static const double steps[] = { 0.6, 0.7, 0.75, 0.8, 0.9, 1.0, 1.1, 1.25, 1.5 };
        const double cur = scale();
        double next = steps[0];
        for (double st : steps) if (st > cur + 0.01) { next = st; break; }
        setScale (next);
        ctx.status ("UI SIZE " + juce::String (juce::roundToInt (next * 100.0)) + " %");
    };
    setup.themeChanged = [this] { ui::setTheme (proc.theme()); look.refresh(); padName.applyColourToAllText (ui::pal().bright); refreshAll(); repaint(); };

    padName.setFont (ui::mono (14.5f));
    padName.setJustification (juce::Justification::centredLeft);
    padName.setInputRestrictions (16);
    padName.setTooltip (juce::String::fromUTF8 ("Padin nimi (näkyy ruudukossa ja sekvensserissä)."));
    padName.onTextChange = [this] { proc.padNames.set (ctx.pad, padName.getText().toUpperCase()); pads.repaint(); };
    addAndMakeVisible (padName);

    help.lines = {
        "#PUM - drum synth for sound design",
        juce::String::fromUTF8 ("PADS: klikkaa = soita (ylä = kova, ala = hiljainen). Shift-klikkaus = valitse ilman ääntä. MIDI C1-D#2."),
        juce::String::fromUTF8 ("LAYERS: 1-4 kerrosta padissa. Oikea klikkaus: init, kopioi, liitä, tyhjennä, mute."),
        juce::String::fromUTF8 ("PALKIT: veto vaaka tai pysty, shift = hieno, tuplaklikkaus = oletus, rulla."),
        juce::String::fromUTF8 ("         Alareunan viiva = rumpualue. Oikea klikkaus tai F4 hiiren alla = lukitus."),
        juce::String::fromUTF8 ("HIT: purskepylväät vedettävissä (aika ja taso), tuplaklikkaus palauttaa. Klikkaus tyhjään = soita."),
        juce::String::fromUTF8 ("VERHOT: BURST = yhden purskeen muoto, TAIL = hännän muoto, FILTER = suotimen liike."),
        juce::String::fromUTF8 ("CYMBAL: 909-tyyppinen ROM-symbaali. TYPE lataa tyypin arvot; oikealla VCA-käyrä ja ROMin loppu."),
        juce::String::fromUTF8 ("KICK: MODEL lataa mallin arvot; DECAY UNIT 1/16 = decay tempon mukaan; oikealla sävel- ja tasokäyrä."),
        juce::String::fromUTF8 ("MASTER: COMP = pieni kompressori lopussa kuunteluun (ei vaikuta tallennuksiin)."),
        "#KEYS",
        juce::String::fromUTF8 ("F2 RAND     satunnaistaa kerroksen rumpualueen sisällä (lukitut pysyvät)"),
        juce::String::fromUTF8 ("            oikea klikkaus / Shift+F2 = tyyli: FREE tai 80S ROM (mitattujen 80-luvun koneiden alueet)"),
        juce::String::fromUTF8 ("F3 VAR x8   kahdeksan pientä muunnelmaa suoraan WAVeiksi"),
        juce::String::fromUTF8 ("F5 SEQ      sekvensseri: klikkaus = isku, Shift = aksentti, Alt = haamu, oikea klikkaus = valikko (rullat); nimi = soita; STEPS, GROUP, GROOVE, VARY, BREAK"),
        juce::String::fromUTF8 ("             askelpaneeli (oikea yläkulma): klikattu askel valitaan (Ctrl-klikkaus = vain valinta): todennäköisyys, ehto, mikroajoitus, rulla, raidan pituus, lukot; FILL, AUTOFILL, MIDI"),
        juce::String::fromUTF8 ("            LOGIC-välilehti: rytmit Boolen logiikalla (jakajat, AND / XOR -matriisi, laskuri); EXAMPLES"),
        juce::String::fromUTF8 ("SAMPLE      pudota tiedosto padille; Ctrl+B = selain (nuolet selaavat ja soittavat); [ ] = kansion edellinen / seuraava"),
        juce::String::fromUTF8 ("F6/F7       kopioi / liitä koko padi"),
        juce::String::fromUTF8 ("F8 INIT     lähtöpisteet genreittäin: classic, acoustic, 80s, chip, techno, house, goa/psy, trap, experimental, cymbal, hat, kick, snare, perc, rom 80s, trance, psy, techno, dnb / jungle"),
        juce::String::fromUTF8 ("F10 SAVE    tallentaa juuri kuullun iskun: <kansio>/<kategoria><nnn>.wav; sekvensserissä (F5) kuvion luupiksi loopNNN_BPMbpm.wav"),
        juce::String::fromUTF8 ("F11 SETUP   tallennuskansio, normalisointi, teema, SESSION SAVE / LOAD (koko tila tiedostoon)"),
        juce::String::fromUTF8 ("F12 MIX     CHAIN: padin EQ (vedä pisteitä), kompressori, clip, sendit; kaiku, viive, master. Mukana WAV-tallennuksessa"),
        juce::String::fromUTF8 ("            MIXER: kaikki padit rinnakkain: pikasäätimet (+ = oma), sendit, pan, fader, mittarit, MUTE / SOLO, G = ryhmä;"),
        juce::String::fromUTF8 ("            nimen tuplaklikkaus = padi. Masterissa MIX A / B ja LUFS. CHAIN: PHASE AUTO / ALIGN, TRANSIENT, MASTER PHASE"),
        juce::String::fromUTF8 ("NEW         kirkas reunaviiva ja NEW = uusi ominaisuus testattavaksi (SETUP: NEW MARKERS)"),
        juce::String::fromUTF8 ("SPACE       soita valittu padi"),
    };

    buildRows();
    buildMixRows();   // MIXER-MODUULI
    mixerView = std::make_unique<ui::MixerView> (ctx);
    mixerView->changed = [this] { dirty = true; lastChange = juce::Time::getMillisecondCounter(); };
    mixerView->openPad = [this] (int p) { ctx.pad = p; envEd.hitAt = -1.0; refreshAll(); showMode (0); };
    seq.openPad = [this] (int p) { ctx.pad = p; ctx.layer = 0; envEd.hitAt = -1.0; pads.repaint(); refreshAll(); showMode (0); };
    phAuto.setTooltip (juce::String::fromUTF8 ("PHASE AUTO: kokeilee ROTATE-kulmat 0-355° (5° välein) ja valitsee sen, jolla padin huippu on pienin: sama ääni ja energia, enemmän tilaa (headroom). Kertoo säästetyt desibelit."));
    phAlign.setTooltip (juce::String::fromUTF8 ("ALIGN: kiertää tämän padin vaihetta niin, että sen alapää (< 200 Hz) summautuu toisen padin kanssa voimakkaimmin (esim. basso kickiin). Valitse padi ja kuinka paljon myöhemmin tämä padi soi."));
    phAuto.onClick = [this] { phaseAutoNow(); };
    phAlign.onClick = [this] { phaseAlignMenu(); };
    addChildComponent (phAuto); addChildComponent (phAlign);
    // v0.37: padin snapshotit ja ketjupresetit
    snaps.setTooltip (juce::String::fromUTF8 ("PAD SNAPSHOTS: neljä tallennuspaikkaa valitulle padille (kaikki kerrokset, padin arvot, ketju ja nimi). Klikkaus tyhjään = tallenna, täyteen = palauta (A/B-vertailu: tallenna 1, muokkaa, tallenna 2, vaihda). Shift-klikkaus = tallenna päälle. Oikea klikkaus = valikko (tyhjennä, kumoa palautus). * = padia muutettu viimeksi käytetyn paikan jälkeen. Tallentuvat kittiin ja sessioon. Mute / solo eivät palaudu; samplen tiedosto ei ole mukana (vain viittaus)."));
    snaps.onAction = [this] (int slot, int action) { snapAction (slot, action); };
    chainBtn.setTooltip (juce::String::fromUTF8 ("CHAIN PRESETS: kopioi / liitä ketju, liitä kaikkiin saman kategorian padeihin, tehdaspresetit ja omat presetit (tallennus ilman dialogia: Dokumentit/Pum/chains, nimi padin mukaan). Ketju = EQ, kompressori, clip, sendit, vaihe, venytys, transientti, sidechainin syvyys ja velocity-käyrä; lähtö, mute / solo, ryhmä, sidechainin lähde ja choke eivät kuulu ketjuun."));
    chainBtn.onClick = [this] { chainMenu(); };
    addChildComponent (chainBtn);
    for (auto* b : { &cmpAuto, &mbAuto })
    {
        const int which = b == &cmpAuto ? 0 : 1;
        b->setTooltip (juce::String::fromUTF8 (which == 0
            ? "MASTER COMP AUTO (kertapainallus): renderöi sekvenssin kuvion ja asettaa lähtöpisteen: RATIO ja ATTACK materiaalin huippuisuuden mukaan, RELEASE tempon mukaan (kaksi 16-osaa), THRESHOLD niin, että vaimennus on noin 4 dB, MAKEUP palauttaa äänekkyyden. MODEL ja MIX eivät muutu. Ei jää päälle. Oikea klikkaus = kumoa."
            : "MULTIBAND AUTO (kertapainallus): hakee LOW / MID / HIGH -määrät niin, että kukin kaista vaimentaa noin 3 dB sekvenssin kuviolla. Tyhjä kaista jää pois. Oikea klikkaus = kumoa."));
        b->onClick = [this, which] { compAutoNow (which, false); };
        addChildComponent (*b);
    }
    cmpAuto.addMouseListener (this, false); mbAuto.addMouseListener (this, false);
    padAuto.setTooltip (juce::String::fromUTF8 ("PAD COMP AUTO (kertapainallus): renderöi valitun padin iskun ja asettaa lähtöpisteen: THRESHOLD 8 dB huipun alle, RATIO 4, ATTACK 3 tai 10 ms äänen pituuden mukaan, RELEASE äänen pituudesta, MAKEUP palauttaa huipun. MODEL ja MIX eivät muutu. Oikea klikkaus = kumoa."));
    padAuto.onClick = [this] { compAutoNow (3, false); };
    padAuto.addMouseListener (this, false); addChildComponent (padAuto);
    cmpGlue.setTooltip (juce::String::fromUTF8 ("MASTER COMP GLUE (kertapainallus): house-tyyppinen väyläkompressio, joka saa clapin ja hatit hengittämään kickin tahdissa. Kokeilee nopean ATTACKin (3 / 10 ms) ja lyhyen RELEASEn (puolikas / koko 16-osa tempon mukaan) ja valitsee parin, jolla iskujen välit nousevat eniten; RATIO 4, THRESHOLD niin että vaimennus on noin 6 dB, MAKEUP palauttaa äänekkyyden. Tilarivi kertoo, paljonko iskujen välit nousivat (mitatuissa house-luupeissa +1,5...3,5 dB). Oikea klikkaus = kumoa."));
    cmpGlue.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("MASTER COMP GLUE");
        m.addItem (1, "LIGHT   (GR 4 dB)"); m.addItem (2, "MEDIUM  (GR 6 dB)"); m.addItem (3, "HEAVY   (GR 10 dB, like the measured house loops)");
        m.addSeparator(); m.addItem (9, "UNDO", cmpHasPrev);
        juce::Component::SafePointer<PumEditor> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&cmpGlue), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r == 9) { sp->compAutoNow (0, true); return; }
            sp->glueGr = r == 1 ? 4.0f : r == 2 ? 6.0f : 10.0f; sp->compAutoNow (2, false);
        });
    };
    cmpGlue.addMouseListener (this, false); addChildComponent (cmpGlue);
    mixTabs = std::make_unique<ui::MixTabs>();
    mixTabs->onPage = [this] (int pg) { showMode (pg == 1 ? 7 : 6); };
    addChildComponent (*mixerView); addChildComponent (*mixTabs);
    showMode (0);
    setWantsKeyboardFocus (true);
    // koko: tallennettu UI SIZE tai ensimmäisellä kerralla näyttöön sopiva (esim. 1080p ja Windowsin skaalaus)
    // tallennettu koko luetaan ennen rajoja: setResizeLimits muuttaa kokoa (resized), mikä ei saa tallentua
    double sc = proc.uiScale();
    constructing = true;
    setResizable (true, true);
    setResizeLimits (kW / 2, kH / 2, kW * 2, kH * 2);
    if (auto* cons = getConstrainer()) cons->setFixedAspectRatio ((double) kW / (double) kH);
    if (sc <= 0.0)
    {
        sc = 1.0;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            sc = juce::jlimit (0.5, 1.0, std::min ((d->userArea.getHeight() - 90.0) / kH, (d->userArea.getWidth() - 40.0) / kW));
    }
    constructing = false;
    setSize (juce::roundToInt (kW * sc), juce::roundToInt (kH * sc));
    refreshAll();
    startTimerHz (30);
}

PumEditor::~PumEditor()
{
    setLookAndFeel (nullptr);
}

int PumEditor::viewGen()
{
    const int g = (int) ctx.get (iGen);
    if (proc.lite) return g == gSample || g == gOff ? gSample : -1;   // KEVYT VERSIO: täyden Pumin kerrosta ei muokata
    return isSynthGen (g) ? g : gClap;
}

void PumEditor::setLayerValue (int idx, float v)
{
    const int before = viewGen();
    ctx.set (idx, v);
    if (idx == iHatType || (idx == iGen && (int) v == gHat && ! hatParamsValid (ctx.snap())))
    {
        // tyypin vaihto lataa sen 909-arvot (vanhoissa tiloissa symbaalin arvot ovat nollia)
        auto s = ctx.snap();
        hatTypeDefaults (s, juce::jlimit (0, 3, juce::roundToInt (idx == iHatType ? v : s[iHatType])));
        for (int i = iHatFirst; i <= iHatLast; ++i) ctx.at (i).store (s[(size_t) i]);
        for (int i = iHatWave; i <= iHat2Last; ++i) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iKModel || (idx == iGen && (int) v == gKick && ! kickParamsValid (ctx.snap())))
    {
        // mallin vaihto lataa sen lähtöarvot
        auto s = ctx.snap();
        kickModelDefaults (s, juce::jlimit (0, 7, juce::roundToInt (idx == iKModel ? v : s[iKModel])));
        for (int i = 0; i < kLayerFloats; ++i) if (isKickIdx (i)) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iPcModel || (idx == iGen && (int) v == gPerc && ! percParamsValid (ctx.snap())))
    {
        // mallin vaihto lataa sen oletukset
        auto s = ctx.snap();
        percModelDefaults (s, juce::jlimit (0, kdrum::Perc::mCount - 1, juce::roundToInt (idx == iPcModel ? v : s[iPcModel])));
        for (int i = iPcFirst; i <= iPcLast; ++i) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iGen && (int) v == gSample && ! sampleParamsValid (ctx.snap()))   // SAMPLER-MODUULI
    {
        auto s = ctx.snap();
        for (auto& d : sampleDescs()) s[(size_t) d.idx] = d.def;
        for (int i = 0; i < kLayerFloats; ++i) if (isSampleIdx (i)) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iGen && (int) v == gSnare && ! snareParamsValid (ctx.snap()))
    {
        // vanhassa tilassa virvelin arvot ovat nollia: ladataan oletukset
        auto s = ctx.snap();
        snareDefaults (s);
        for (int i = iSnFirst; i <= iSnLast; ++i) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iGen || idx == iLevel || idx == iMute) layers.repaint();
    if (viewGen() != before || idx == iHatType || idx == iKModel || idx == iPcModel) { refreshAll(); envEd.repaint(); }
    if (viewGen() == gKick || viewGen() == gHat || viewGen() == gSnare || viewGen() == gPerc) envEd.repaint();
    updateGenPanels();
}

// MIXER-MODUULI: F12-näkymän rivit. Padin rivit lukevat valittua padia (ctx.pad), väylät ja master kitin mikseriä.
void PumEditor::buildMixRows()
{
    using namespace pum;
    eqGraph = std::make_unique<ui::EqGraph> (ctx);
    eqGraph->changed = [this] { dirty = true; lastChange = juce::Time::getMillisecondCounter(); for (auto& r : mixRows) r->repaint(); };
    addChildComponent (*eqGraph);
    const int x0 = 264, y0 = 314, colW = 186, gap = 8, rowH = 19, hdrH = 22;
    eqGraph->setBounds (x0, y0, 2 * colW + gap, 170);
    static std::vector<Desc> padD, mixD;
    static const char* bandSec[3] = { "EQ 1", "EQ 2", "EQ 3" };
    if (padD.empty())
    {
        for (int b = 0; b < 3; ++b)
        {
            padD.push_back ({ pEq (b, eqT), bandSec[b], "TYPE", 0, (float) kfx::eqCount - 1, 0, 0, uChoice, 0, 0, eqTypeNames(), kfx::eqCount, "Kaistan tyyppi (myös oikea klikkaus käyrän pisteeseen)." });
            padD.push_back ({ pEq (b, eqF), bandSec[b], "FREQ", 20, 20000, 1000, 1000, uHz, 60, 10000, nullptr, 0, "Kaistan taajuus (vedä pistettä vaakasuunnassa)." });
            padD.push_back ({ pEq (b, eqG), bandSec[b], "GAIN", -18, 18, 0, 0, uDb, -6, 6, nullptr, 0, "Vahvistus (vedä pistettä pystysuunnassa). Cut-tyypeillä ei käytössä." });
            padD.push_back ({ pEq (b, eqQ), bandSec[b], "Q", 0.1f, 10, 0.707f, 1.5f, uPlain, 0.5f, 3, nullptr, 0, "Leveys: pieni = leveä. Cut-tyypeillä jyrkkyyden kohouma. Rulla käyrän pisteen päällä." });
        }
        padD.push_back ({ pSendRev, "SENDS", "REVERB", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Lähetys kaikuväylälle (ketjun jälkeen)." });
        static const char* prePostN[] = { "POST", "PRE" };
        padD.push_back ({ pSendPre, "SENDS", "SEND TAP", 0, 1, 0, 0, uChoice, 0, 0, prePostN, 2, "Sendien ottokohta. POST = mute, solo ja sidechain vaikuttavat myös kaiku- ja viivelähetykseen. PRE = lähetys otetaan ennen niitä (ketjun jälkeen): esim. sidechainattu padi, jonka kaiku ei pumppaa, tai mykistetty padi, josta kuuluu vain kaiku." });
        padD.push_back ({ pSendDly, "SENDS", "DELAY", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Lähetys viiveväylälle (ketjun jälkeen)." });
        padD.push_back ({ pOut, "SENDS", "OUTPUT", 0, (float) kAuxOuts, 0, 0, uChoice, 0, 0, outNames(), kAuxOuts + 1,
            "Padin lähtö: MAIN tai multi-out OUT 2-8 (ota väylät käyttöön isännässä, esim. Renoisen instrumentin lähdöt). Multi-outissa padi ohittaa masterin; sendit soivat pääväylän kaiussa ja viiveessä. WAV-tallennus sisältää aina kaiken." });
        auto comp = [] (std::vector<Desc>& d, const char* sec, int model, int thr, int ratio, int atk, int rel, int mk, int mix, float defModel, float defAtk, float defRel)
        {
            d.push_back ({ model, sec, "MODEL", 0, (float) kfx::cmCount - 1, defModel, 0, uChoice, 0, 0, compModelNames(), kfx::cmCount,
                "Luonne: CLEAN (puhdas), FET (1176, nopea), FET ALL (1176 kaikki napit: rajua), OPTO (LA-2A, pehmeä, muistava), VCA BUS (SSL-väylä, auto-release), VARI-MU (Fairchild, suhde kasvaa tason mukana)." });
            d.push_back ({ thr, sec, "THRESHOLD", -48, 0, -18, -12, uDb, -30, -6, nullptr, 0, "Kynnys." });
            d.push_back ({ ratio, sec, "RATIO", 1, 20, 1, 4, uPlain, 1, 8, nullptr, 0, "Suhde (1 = pois). VARI-MU: suurin suhde. FET ALL: lähes ääretön." });
            d.push_back ({ atk, sec, "ATTACK", 0.05f, 200, defAtk, 10, uMs, 0.5f, 30, nullptr, 0, "Isku. FET: skaalautuu 20-800 mikrosekuntiin. OPTO: noin 10 ms." });
            d.push_back ({ rel, sec, "RELEASE", 5, 3000, defRel, 200, uMs, 50, 600, nullptr, 0, "Palautuminen. OPTO ja VARI-MU pidentävät sitä pitkässä kompressiossa, VCA BUS lyhentää piikeillä." });
            d.push_back ({ mk, sec, "MAKEUP", -12, 24, 0, 0, uDb, 0, 6, nullptr, 0, "Tasonkorjaus." });
            d.push_back ({ mix, sec, "MIX", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Rinnakkaiskompressio (0 = kuiva)." });
        };
        comp (padD, "COMP", pCompModel, pCompThr, pCompRatio, pCompAtk, pCompRel, pCompMakeup, pCompMix, 0, 5, 150);
        padD.push_back ({ pRotate, "PHASE", "ROTATE", 0, 360, 0, 90, uDeg, 0, 360, nullptr, 0, "Vaihekierto kaikilla taajuuksilla (taso ei muutu). Kickin ja basson yhteensovitus: kierrä, kunnes alapää summautuu paksuimmin. Myös epäsymmetristen huippujen tasaus ennen kompressoria." });
        padD.push_back ({ pDisperse, "PHASE", "DISPERSE", 0, 32, 0, 8, uInt, 0, 16, nullptr, 0, "All-pass-asteet (0 = pois): ryhmäviive kasautuu taajuudelle FREQ, isku venyy chirpiksi (Disperser)." });
        padD.push_back ({ pDispHz, "PHASE", "FREQ", 20, 5000, 150, 150, uHz, 60, 800, nullptr, 0, "Dispersion keskitaajuus." });
        padD.push_back ({ pPhaseBand, "PHASE", "BAND", 0, 2000, 0, 250, uHz, 0, 400, nullptr, 0, "Vain tämän alapuoli käsitellään (0 = koko signaali). Esim. 250 Hz: kiertää alapään, isku pysyy." });
        padD.push_back ({ pStretch, "STRETCH", "STRETCH", 1, 8, 1, 2, uRatio, 1, 6, nullptr, 0, "Vanhan samplerin aikavenytys (jungle-virveli): häntä venyy tämän verran, sävel pysyy. 1 = pois. Jokainen isku venytetään alusta. Ketjun alussa." });
        padD.push_back ({ pGrainMs, "STRETCH", "GRAIN", 5, 200, 40, 40, uMs, 20, 80, nullptr, 0, "Jyvän pituus: määrää hännän pörinän (noin 2000 / GRAIN Hz, esim. 40 ms = 50 Hz). Lyhyt = metallinen, pitkä = kaikuisa." });
        padD.push_back ({ pStretchMix, "STRETCH", "MIX", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Venytetyn osuus." });
        padD.push_back ({ pStretchJit, "STRETCH", "JITTER", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Jyvien paikan hajonta: pehmeämpi, vähemmän sointuva häntä." });
        padD.push_back ({ pTrAtk, "TRANSIENT", "ATTACK", -1, 1, 0, 0, uPct, -0.5f, 0.5f, nullptr, 0, "Transienttimuokkain: iskun voimistus (+) tai pehmennys (-). Tasosta riippumaton (nopea ja hidas verhonseuraaja). Vaihekierron jälkeen, ennen kompressoria." });
        padD.push_back ({ pTrSus, "TRANSIENT", "SUSTAIN", -1, 1, 0, 0, uPct, -0.5f, 0.5f, nullptr, 0, "Hännän voimistus (+) tai lyhennys (-): esim. tiukempi kick, pidempi virvelin matto, huone esiin." });
        padD.push_back ({ pClip, "CLIP", "DRIVE", 0, 24, 0, 0, uDb, 0, 6, nullptr, 0, "Clipperin ajo (0 = pois). Katto 0 dBFS." });
        padD.push_back ({ pVelCurve, "CLIP", "VEL CURVE", -1, 1, 0, 0, uPct, -0.5f, 0.5f, nullptr, 0, "Padin velocity-käyrä (ennen ääntä): + = hiljaisetkin iskut soivat kovempaa (tasaisempi), - = vain kovat iskut kuuluvat kunnolla (dynaamisempi). 0 = suora. Vaikuttaa kaikkeen, mihin velocity vaikuttaa (taso, sävy, pituus)." });
        padD.push_back ({ pChokeFade, "CLIP", "CHOKE FADE", 0, 1000, 0, 120, uMs, 0, 250, nullptr, 0, "Choke-häivytys (v0.37): kun saman choke-ryhmän toinen padi iskee, TÄMÄ padi häivytetään näin monessa millisekunnissa. Aseta katkaistavalle padille, esim. avoimelle hatille 40-150 ms: suljettu hatti ei enää naksauta avointa poikki. 0 = nopea katkaisu (4-10 ms, vanha toiminta). Choke-ryhmä valitaan vasemmalta (PAD: CHOKE)." });
        static const char* scSrcN[] = { "OFF", "PAD 01", "PAD 02", "PAD 03", "PAD 04", "PAD 05", "PAD 06", "PAD 07", "PAD 08", "PAD 09", "PAD 10", "PAD 11", "PAD 12", "PAD 13", "PAD 14", "PAD 15", "PAD 16" };
        padD.push_back ({ pScSrc, "SIDECHAIN", "SOURCE", 0, 16, 0, 0, uChoice, 0, 0, scSrcN, 17, "Sidechain: tämä padi vaimenee aina, kun valittu lähdepadi (esim. kick) iskee, ja palautuu verhon mukaan (SC HOLD, SC RELEASE, SC SHAPE alla; yhteiset koko kitille). Ei audioreititystä: lähdepadin isku käynnistää verhon, joten toimii myös, vaikka lähde olisi mykistetty. Vaimennus on ketjun lopussa, joten myös padin sendit vaimenevat." });
        padD.push_back ({ pScDepth, "SIDECHAIN", "DEPTH", 1, 30, 12, 0, uDb, 3, 18, nullptr, 0, "Vaimennuksen syvyys. Mitatuissa sidechain-luupeissa (padit, atmosfäärit) 15-23 dB; rummuille ja bassolle 3-9 dB riittää hengitykseen." });
        // kitin mikseri
        mixD.push_back ({ mRevType, "REVERB", "TYPE", 0, 2, 0, 0, uChoice, 0, 0, revTypeNames(), 3, "ROOM (kuvalähdehuone), PLATE (Dattorro), HALL (FDN)." });
        mixD.push_back ({ mRevSize, "REVERB", "SIZE", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Tilan koko." });
        mixD.push_back ({ mRevDecay, "REVERB", "DECAY", 0.1f, 10, 1.2f, 1.5f, uSec, 0.4f, 3, nullptr, 0, "Jälkikaiunta-aika (ROOM enintään 3 s)." });
        mixD.push_back ({ mRevTone, "REVERB", "TONE", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Tumma - kirkas." });
        mixD.push_back ({ mRevLevel, "REVERB", "LEVEL", -60, 6, 0, -12, uDb, -12, 0, nullptr, 0, "Kaikuväylän paluutaso (-60 = pois)." });
        mixD.push_back ({ mDlyTime, "DELAY", "TIME", 0, (float) kDlyTimes - 1, 5, 0, uChoice, 0, 0, dlyTimeNames(), kDlyTimes, "Viive nuottiarvona (tempo: isäntä tai SEQ BPM)." });
        mixD.push_back ({ mDlyFb, "DELAY", "FEEDBACK", 0, 1, 0.35f, 0, uPct, 0.1f, 0.6f, nullptr, 0, "Toistojen määrä." });
        mixD.push_back ({ mDlyTone, "DELAY", "TONE", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Toistojen suodatus: tumma (nauhamainen) - kirkas." });
        mixD.push_back ({ mDlyMode, "DELAY", "MODE", 0, 2, 1, 0, uChoice, 0, 0, dlyModeNames(), 3, "STEREO, PING-PONG tai CROSS." });
        mixD.push_back ({ mDlyLevel, "DELAY", "LEVEL", -60, 6, 0, -12, uDb, -12, 0, nullptr, 0, "Viiveväylän paluutaso (-60 = pois)." });
        comp (mixD, "MASTER COMP", mCompModel, mCompThr, mCompRatio, mCompAtk, mCompRel, mCompMakeup, mCompMix, (float) kfx::cmVcaBus, 10, 300);
        mixD.push_back ({ mMbLow, "MULTIBAND", "LOW", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Matalan kaistan kompressio (0 = pois). Tasonkorjaus automaattinen." });
        mixD.push_back ({ mMbMid, "MULTIBAND", "MID", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Keskikaistan kompressio." });
        mixD.push_back ({ mMbHigh, "MULTIBAND", "HIGH", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Korkean kaistan kompressio." });
        mixD.push_back ({ mMbSpeed, "MULTIBAND", "SPEED", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Hidas (iskut läpi) - nopea (tasoittaa)." });
        mixD.push_back ({ mMbMix, "MULTIBAND", "MIX", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Rinnakkainen sekoitus." });
        mixD.push_back ({ mMbXLo, "MULTIBAND", "X LOW", 40, 1000, 150, 200, uHz, 80, 300, nullptr, 0, "Matalan ja keskikaistan raja." });
        mixD.push_back ({ mMbXHi, "MULTIBAND", "X HIGH", 500, 12000, 2500, 2500, uHz, 1500, 6000, nullptr, 0, "Keski- ja korkean kaistan raja." });
        mixD.push_back ({ mMbModel, "MULTIBAND", "MODEL", 0, (float) kfx::cmCount - 1, 0, 0, uChoice, 0, 0, compModelNames(), kfx::cmCount, "Kaistojen kompressorien luonne." });
        mixD.push_back ({ mPhRot, "MASTER PHASE", "ROTATE", 0, 360, 0, 90, uDeg, 0, 360, nullptr, 0, "Masterin vaihekierto (taso ei muutu), ennen monikaistaa ja kompressoria: koko kitin alapää kerralla, esim. kickin ja basson yhteensovitus tai huipun tasaus." });
        mixD.push_back ({ mPhBand, "MASTER PHASE", "BAND", 0, 2000, 120, 250, uHz, 60, 300, nullptr, 0, "Vain tämän alapuoli kierretään (0 = koko signaali). Oletus 120 Hz: alapää, iskut ennallaan." });
        mixD.push_back ({ mLimit, "LIMITER", "DRIVE", 0, 18, 0, 0, uDb, 0, 6, nullptr, 0, "Limitteri: tulon vahvistus kattoon -0,3 dBFS (0 = pois)." });
        mixD.push_back ({ mTape, "LIMITER", "TAPE", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Masterin nauhaväri (kompressorin jälkeen, ennen limitteriä): matala pää +3,7 dB (60 Hz:n alapuoli), yläpää pehmeämpi ja huiput kyllästyvät. Mitattu samojen luuppien Tape-versioista (crest -2,4 dB). 0 = pois." });
        mixD.push_back ({ mRevGate, "BUS", "REV GATE", 0, 1000, 0, 150, uMs, 80, 300, nullptr, 0, "Gated reverb (80-luvun virveli): kaiun paluu sulkeutuu näin monta millisekuntia viimeisen kaikuun lähetetyn iskun jälkeen. 0 = pois (kaiku soi loppuun)." });
        static const char* scShapeN[] = { "COMP", "GATE" };
        mixD.push_back ({ mScHold, "~SC", "SC HOLD", 0, 300, 20, 60, uMs, 0, 80, nullptr, 0, "Sidechain-verho (kaikille padeille yhteinen): täysi vaimennus pysyy näin kauan iskun jälkeen." });
        mixD.push_back ({ mScRel, "~SC", "SC RELEASE", 20, 1500, 250, 300, uMs, 100, 500, nullptr, 0, "Palautumisaika. COMP: aika, jossa vaimennuksesta on jäljellä 10 %. GATE: aika pidosta täyteen tasoon. Neljäsosapumppu 125 BPM:ssä: noin 250-350 ms (mitattu: -3 dB:iin noin puolessa iskuvälistä)." });
        mixD.push_back ({ mScShape, "~SC", "SC SHAPE", 0, 1, 0, 0, uChoice, 0, 0, scShapeN, 2, "COMP = tasainen eksponentiaalinen palautuminen (mitattu dbx-kompressorista). GATE = pohja pysyy lähes loppuun ja palautuu nopeasti (mitattu Drawmer DS201 -gatesta)." });
    }
    // sarakkeet: { osiot }, alku-y
    struct Col { std::vector<const char*> secs; int y; bool pad; int xc = -1; };   // xc: sarakkeen paikka (-1 = oma järjestysnumero)
    const std::vector<Col> cols = {
        { { "EQ 1", "EQ 2" }, y0 + 180, true }, { { "EQ 3", "SENDS", "TRANSIENT" }, y0 + 180, true }, { { "COMP", "CLIP", "PHASE", "STRETCH" }, y0, true },
        { { "REVERB", "DELAY", "MASTER PHASE" }, y0, false }, { { "MASTER COMP", "MULTIBAND", "LIMITER", "BUS" }, y0, false },
        { { "SIDECHAIN" }, y0 + 312, true, 3 }, { { "~SC" }, y0 + 312 + hdrH + 2 * rowH + 2, false, 3 } };   // v0.29: padin sidechain ja yhteinen verho REVERB-sarakkeen alla
    for (int ci = 0; ci < (int) cols.size(); ++ci)
    {
        int y = cols[(size_t) ci].y;
        const int x = x0 + (cols[(size_t) ci].xc >= 0 ? cols[(size_t) ci].xc : ci) * (colW + gap);
        const bool isPad = cols[(size_t) ci].pad;
        for (auto* sec : cols[(size_t) ci].secs)
        {
            const juce::String name (sec);
            const int gr = name == "COMP" ? 0 : name == "MASTER COMP" ? 16 : name == "MULTIBAND" ? 17 : -1;
            const bool noHdr = name.startsWith ("~");   // jatko-osio ilman otsikkoa
            if (! noHdr) mixSections.push_back ({ name, { x, y, colW, hdrH - 2 }, isPad, gr });
            if (name == "MASTER COMP") { cmpAuto.setBounds (x + colW - 48, y + 2, 48, 16); cmpGlue.setBounds (x + colW - 98, y + 2, 48, 16); }
            if (name == "COMP") padAuto.setBounds (x + colW - 48, y + 2, 48, 16);
            if (name == "MULTIBAND") mbAuto.setBounds (x + colW - 48, y + 2, 48, 16);
            if (name == "PHASE") { phAuto.setBounds (x + colW - 98, y + 2, 46, 16); phAlign.setBounds (x + colW - 48, y + 2, 48, 16); }
            if (! noHdr) y += hdrH;
            for (const auto& d : isPad ? padD : mixD)
            {
                if (name != d.section) continue;
                const int idx = d.idx;
                std::unique_ptr<ui::BarRow> r;
                if (isPad)
                    r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].load(); },
                                                      [this, idx] (float v) { proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].store (v); dirty = true; lastChange = juce::Time::getMillisecondCounter(); eqGraph->repaint(); });
                else
                    r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return proc.kit.mix[(size_t) idx].load(); },
                                                      [this, idx] (float v) { proc.kit.mix[(size_t) idx].store (v); dirty = true; lastChange = juce::Time::getMillisecondCounter(); });
                r->fresh = isPad ? pum::uutta::pad (idx) : pum::uutta::mix (idx);
                r->setBounds (x, y, colW, rowH - 1);
                addChildComponent (*r);
                mixRows.push_back (std::move (r));
                y += rowH;
            }
            y += 6;
        }
    }
}

void PumEditor::buildRows()
{
    // kerroksen parametrit osioittain viiteen sarakkeeseen
    // generaattorikohtaiset sarakkeet: rivit rakennetaan kerran, näkyvyys vaihtuu kerroksen generaattorin mukaan
    static const std::vector<std::vector<juce::String>> clapCols = {
        { "LAYER", "NOISE" }, { "CLAPPERS", "BURSTS" }, { "FILTER" }, { "TAIL", "CHORD", "CROWD" }, { "COLOUR", "LIFE" } };
    static const std::vector<std::vector<juce::String>> hatCols = {
        { "LAYER", "CYMBAL" }, { "CORE" }, { "MOTION", "STRIKE" }, { "AMP" } };
    static const std::vector<std::vector<juce::String>> kickCols = {
        { "LAYER", "KICK" }, { "PITCH", "MODEL" }, { "AMP" }, { "CLICK", "KNOCK", "SUB" }, { "DRIVE", "OUT", "RUMBLE" } };
    const int x0 = 264, y0 = 314, colW = 186, gap = 8, rowH = 19, hdrH = 22;
    static const std::vector<std::vector<juce::String>> percCols = {
        { "LAYER", "PERC" }, { "STRIKE", "ROLL" }, { "NOISE" }, { "OUT" } };
    static const std::vector<std::vector<juce::String>> sampleCols = {   // SAMPLER-MODUULI
        { "LAYER", "SAMPLE" }, { "PITCH", "AMP", "DRIVE", "LO-FI" }, { "SPLIT", "FILTER" }, { "HIT CHAIN" }, { "BODY CHAIN" } };
    static const std::vector<std::vector<juce::String>> snareCols = {
        { "LAYER", "SNARE" }, { "BODY", "BURSTS", "ROM" }, { "WIRES" }, { "OUT" } };
    for (int gview : { gClap, gHat, gKick, gSnare, gSample, gPerc })
    {
    const auto& cols = gview == gHat ? hatCols : gview == gKick ? kickCols : gview == gSnare ? snareCols : gview == gSample ? sampleCols : gview == gPerc ? percCols : clapCols;
    for (int ci = 0; ci < (int) cols.size(); ++ci)
    {
        int y = y0;
        const int x = x0 + ci * (colW + gap);
        for (auto& sec : cols[(size_t) ci])
        {
            sections.push_back ({ sec, { x, y, colW, hdrH - 2 } });
            sectionGen.push_back (gview);
            y += hdrH;
            for (auto& d : descs())
            {
                if (sec != d.section || ! descForGen (d.idx, gview)) continue;
                const int idx = d.idx;
                std::unique_ptr<ui::BarRow> r;
                if (proc.lite && idx == iGen)
                {
                    // KEVYT VERSIO: OFF / SAMPLE (täyden Pumin kerros näkyy nimellä FULL PUM, ei muokattavissa)
                    static const char* ln[] = { "OFF", "SAMPLE", "FULL PUM" };
                    static const Desc ld { iGen, "LAYER", "GENERATOR", 0, 2, 1, 0, uChoice, 0, 1, ln, 3, "Kerroksen äänilähde: OFF tai SAMPLE. FULL PUM = täyden Pumin synteesikerros: soi, mutta muokataan täydessä Pumissa." };
                    r = std::make_unique<ui::BarRow> (ctx, ld, [this] { const int g = (int) ctx.get (iGen); return g == gOff ? 0.0f : g == gSample ? 1.0f : 2.0f; },
                                                      [this] (float v) { const int c = juce::roundToInt (v); if (c <= 1) setLayerValue (iGen, c == 0 ? (float) gOff : (float) gSample); }, iGen);
                }
                else
                    r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return ctx.get (idx); },
                                                      [this, idx] (float v) { setLayerValue (idx, v); }, idx);
                r->fresh = pum::uutta::layer (r->desc.idx) && r->desc.idx >= iNoiseA;
                if (! proc.lite && idx >= iNoiseA && d.unit != uChoice) r->favGen = gview;
                r->setBounds (x, y, colW, rowH - 1);
                addChildComponent (*r);
                rows.push_back (std::move (r));
                rowGen.push_back (gview);
                y += rowH;
            }
            y += 6;
        }
    }
    }

    // padin rivit (vasen sarake)
    static const char* chokeNames[] = { "OFF", "1", "2", "3", "4" };
    static const char* catNames[] = { "CLAP", "KICK", "SNARE", "HAT", "TOM", "PERC", "FX", "CYMBAL" };
    static const Desc padDescs[] = {
        { pCategory, "PAD", "CATEGORY", 0, catCount - 1, 0, 0, uChoice, 0, catCount - 1, catNames, catCount, "Kategoria: tiedostonimen etuliite (clap001.wav) ja ruudukon lyhenne." },
        { pLevel, "PAD", "LEVEL", -36, 6, 0, 0, uDb, -12, 0, nullptr, 0, "Padin taso." },
        { pPan, "PAD", "PAN", -1, 1, 0, 0, uPlain, -0.5f, 0.5f, nullptr, 0, "Padin panorointi." },
        { pChoke, "PAD", "CHOKE", 0, 4, 0, 0, uChoice, 0, 4, chokeNames, 5, "Choke-ryhmä: saman ryhmän padit katkaisevat toisensa (avoin / suljettu hatti)." },
        { pFxBypass, "PAD", "FX CHAIN", 0, 1, 0, 0, uChoice, 0, 0, fxOnNames(), 2,
          "Padin efektiketju (F12 MIX: EQ, kompressori, clip, sendit): ON tai BYPASS. Ohitus koskee myös WAV-tallennusta: äänen voi suunnitella ja tallentaa kuivana." },   // MIXER-MODUULI
    };
    int y = 332;
    for (auto& d : padDescs)
    {
        const int idx = d.idx;
        auto r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].load(); },
                                               [this, idx] (float v) { proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].store (v); dirty = true; pads.repaint(); if (idx == pCategory) refreshAll(); });
        r->setBounds (12, y, 240, 18);
        addAndMakeVisible (*r);
        padRows.push_back (std::move (r));
        y += 19;
    }
    // päävoimakkuus (DAW-parametri)
    static const Desc volDesc { 0, "MASTER", "VOLUME", -30, 6, -6, 0, uDb, -18, 0, nullptr, 0, "Päävoimakkuus (ei vaikuta tallennettuihin WAVeihin)." };
    auto* vp = proc.apvts.getParameter ("volume");
    auto vr = std::make_unique<ui::BarRow> (ctx, volDesc, [vp] { return vp->convertFrom0to1 (vp->getValue()); },
                                            [vp] (float v) { vp->setValueNotifyingHost (vp->convertTo0to1 (v)); });
    vr->setBounds (12, 596, 240, 18);
    addAndMakeVisible (*vr);
    padRows.push_back (std::move (vr));
    // pieni kompressori ketjun lopussa (testausta varten, ei vaikuta WAVeihin)
    static const Desc compDesc { 0, "MASTER", "COMP", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0,
        "Pieni kompressori ketjun lopussa: kuuntele kittiä valmiimpana ilman erillistä efektiä (0 = pois). Automaattinen tasonkorjaus. Ei vaikuta tallennettuihin WAVeihin." };
    static const Desc compSpDesc { 0, "MASTER", "COMP SPEED", 0, 1, 0.7f, 0, uPct, 0.3f, 0.9f, nullptr, 0, "Kompressorin nopeus: pieni = hidas (isku läpi, pumppaa), suuri = nopea (tasoittaa)." };
    // MIXER-MODUULI: kaikkien efektien ohitus (padien ketjut, väylät, master)
    {
        static const Desc byDesc { mBypass, "MASTER", "ALL FX", 0, 1, 0, 0, uChoice, 0, 0, fxOnNames(), 2,
            "Kaikki efektit (F12 MIX: padien ketjut, kaiku, viive, master) päälle tai ohi. Ohitus koskee myös WAV-tallennusta." };
        auto br = std::make_unique<ui::BarRow> (ctx, byDesc, [this] { return proc.kit.mix[mBypass].load(); },
                                                [this] (float v) { proc.kit.mix[mBypass].store (v); dirty = true; lastChange = juce::Time::getMillisecondCounter(); });
        br->setBounds (12, 653, 240, 18);
        addAndMakeVisible (*br);
        padRows.push_back (std::move (br));
    }
    for (auto pr : { std::make_pair (&compDesc, "comp"), std::make_pair (&compSpDesc, "compSpeed") })
    {
        auto* cp = proc.apvts.getParameter (pr.second);
        auto cr = std::make_unique<ui::BarRow> (ctx, *pr.first, [cp] { return cp->convertFrom0to1 (cp->getValue()); },
                                                [cp] (float v) { cp->setValueNotifyingHost (cp->convertTo0to1 (v)); });
        cr->setBounds (12, pr.first == &compDesc ? 615 : 634, 240, 18);
        addAndMakeVisible (*cr);
        padRows.push_back (std::move (cr));
    }

    // sekvensserin rivit
    static const Desc bpmDesc { 0, "SEQ", "BPM", 40, 240, 120, 0, uInt, 70, 180, nullptr, 0, "Sekvensserin tempo (isännän tempo, jos isäntä soittaa)." };
    static const Desc swDesc { 0, "SEQ", "SWING", 0, 0.75f, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Joka toinen kuudestoistaosa myöhemmin. Oikea klikkaus = pikavalinnat. HOUSE 24 % = MPC:n 56 % (mitattu house-luupeista: 16-osat +14 ms 127 BPM:ssä). MPC-prosentti = 50 + arvo / 4." };
    auto b = std::make_unique<ui::BarRow> (ctx, bpmDesc, [this] { return proc.kit.bpm.load(); }, [this] (float v) { proc.kit.bpm.store (v); });
    auto s = std::make_unique<ui::BarRow> (ctx, swDesc, [this] { return proc.kit.swing.load(); }, [this] (float v) { proc.kit.swing.store (v); });
    s->quick = { { "STRAIGHT  0 %", 0.0f }, { "LIGHT  12 %  (MPC 53)", 0.12f }, { "HOUSE  24 %  (MPC 56, measured)", 0.24f }, { "MPC 58  32 %", 0.32f }, { "MPC 62  48 %", 0.48f }, { "TRIPLET  67 %  (MPC 66)", 0.667f } };
    s->fresh = pum::uutta::key ("seq.swingquick");
    static const char* lenNames[] = { "16", "32" };
    static const Desc lenDesc { 0, "SEQ", "STEPS", 0, 1, 0, 0, uChoice, 0, 1, lenNames, 2, "Kuvion pituus: 16 tai 32 askelta (2 tahtia). Askeleet 17-32 säilyvät, vaikka pituus olisi 16." };
    static const Desc grDesc { 0, "SEQ", "GROOVE", 0, 1, 0, 0, uPct, 0, 1, nullptr, 0, "BREAK-groove: mikroajoitus mitatuista nopeutetuista funk-breakeistä (noin 9 ms, osa 16-osista myöhässä). 100 % = mitattu." };
    static const Desc vaDesc { 0, "SEQ", "VARY", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Soiton muunnelma tahti kerrallaan: haamut tulevat ja menevät, virveli tuplaa, joka 4. tahdin lopussa fill-rulla. Kuvio ei muutu (vaikuttaa vain soittoon). Rooli padin kategoriasta." };
    auto ln = std::make_unique<ui::BarRow> (ctx, lenDesc, [this] { return proc.kit.seqLen.load() > 16 ? 1.0f : 0.0f; }, [this] (float v) { proc.kit.seqLen.store (v > 0.5f ? 32 : 16); seq.repaint(); });
    auto gv = std::make_unique<ui::BarRow> (ctx, grDesc, [this] { return proc.kit.groove.load(); }, [this] (float v) { proc.kit.groove.store (v); });
    auto va = std::make_unique<ui::BarRow> (ctx, vaDesc, [this] { return proc.kit.vary.load(); }, [this] (float v) { proc.kit.vary.store (v); });
    static const Desc grpDesc { 0, "SEQ", "GROUP", 2, 8, 4, 0, uInt, 3, 6, nullptr, 0, "Korostettavien sarakkeiden väli (askelta): 4 = neljäsosat (4/4), 3 = kolmijakoinen / 12/8-tuntuma, 6 = puolitahdit kolmijakoisessa. Vain näyttö, ei vaikuta soittoon." };
    auto gp = std::make_unique<ui::BarRow> (ctx, grpDesc, [this] { return (float) proc.kit.seqGroup.load(); }, [this] (float v) { proc.kit.seqGroup.store (juce::jlimit (2, 8, juce::roundToInt (v))); seq.repaint(); });
    b->setBounds (264 + 150, 314, 180, 18); s->setBounds (264 + 336, 314, 180, 18); ln->setBounds (264 + 522, 314, 80, 18);
    // toinen rivi ruudukon numeroiden yläpuolella (sekvensserin ylälaidan tyhjä kaista)
    gv->setBounds (264 + 150, 335, 180, 16); va->setBounds (264 + 336, 335, 180, 16); gp->setBounds (264 + 612, 335, 128, 16);
    for (auto* r : { b.get(), s.get(), ln.get(), gv.get(), va.get(), gp.get() }) addChildComponent (*r);
    seqRows.push_back (std::move (b)); seqRows.push_back (std::move (s)); seqRows.push_back (std::move (ln));
    seqRows.push_back (std::move (gv)); seqRows.push_back (std::move (va)); seqRows.push_back (std::move (gp));
    breakBtn.setBounds (264 + 522, 334, 80, 18);
    breakBtn.setTooltip (juce::String::fromUTF8 ("Break-generaattori: kuvio tyylin mukaan padeille kategorian perusteella (kick, virveli/taputus, hatti, symbaali), DNB-äänet padeille 1-6, kumoa."));
    breakBtn.onClick = [this] { breakMenu(); };
    addChildComponent (breakBtn);
    // v0.38 (erä 6): AUTOFILL, FILL, MIDI ja askelpaneeli
    static const char* afNames[] = { "OFF", "2", "4", "8" };
    static const Desc afDesc { 0, "SEQ", "AUTOFILL", 0, 3, 0, 0, uChoice, 0, 3, afNames, 4, "Automaattinen fill: joka 2., 4. tai 8. kuvion kierros on fill-kierros (viimeinen kierros jaksosta). Fill-kierroksella soivat askeleet, joiden ehto on FILL, ja NOT FILL -askeleet ovat hiljaa." };
    auto af = std::make_unique<ui::BarRow> (ctx, afDesc, [this] { const int fe = proc.kit.fillEvery.load(); return fe == 2 ? 1.0f : fe == 4 ? 2.0f : fe == 8 ? 3.0f : 0.0f; },
                                            [this] (float v) { static const int n[] = { 0, 2, 4, 8 }; proc.kit.fillEvery.store (n[juce::jlimit (0, 3, juce::roundToInt (v))]); });
    af->setBounds (264 + 748, 335, 216, 16); af->fresh = pum::uutta::key ("seq.fill");
    addChildComponent (*af); seqRows.push_back (std::move (af));
    fillBtn.setBounds (264 + 748, 314, 42, 18); midiBtn.setBounds (264 + 794, 314, 48, 18);
    fillBtn.setClickingTogglesState (true);
    fillBtn.setTooltip (juce::String::fromUTF8 ("FILL: kun päällä, soivat askeleet, joiden ehto on FILL (ja NOT FILL -askeleet ovat hiljaa). Ehto valitaan askelpaneelista (CONDITION). AUTOFILL tekee saman automaattisesti joka N:nnellä kierroksella."));
    fillBtn.onClick = [this] { proc.kit.fill.store (fillBtn.getToggleState()); };
    midiBtn.setTooltip (juce::String::fromUTF8 ("Kuvion vienti MIDInä. Klikkaus = tallenna ilman dialogia (Dokumentit/Pum/midi/pattern001_120bpm.mid). Veto napista = tallenna ja vedä tiedosto DAWiin. Nuotit C1 + padi (sama kartta, jolla Pum soi isännästä), velocity, swing, groove, mikroajoitus ja rullat mukana. Pituus: kunnes raitojen pituudet ja ehdot palaavat alkuun (enintään 64 tahtia). Parametrilukot eivät siirry."));
    midiBtn.onClick = [this] { if (midiBtn.draggedOut) { midiBtn.draggedOut = false; return; } exportMidi(); };
    midiBtn.onDragOut = [this]
    {
        const auto f = exportMidi();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &midiBtn);
    };
    addChildComponent (fillBtn); addChildComponent (midiBtn);
    addChildComponent (stepPanel);
    stepPanel.changed = [this] { dirty = true; seq.repaint(); };
    seq.onSelect = [this] { dirty = true; stepPanel.select (seq.selPad, seq.selStep); };
}

void PumEditor::setScale (double s)
{
    s = juce::jlimit (0.5, 2.0, s);
    proc.setSetting ("uiScale", s);
    setSize (juce::roundToInt (kW * s), juce::roundToInt (kH * s));
}

void PumEditor::resized()
{
    // kaikki lapset suunnittelukoordinaateissa, koko näkymä skaalataan
    {
        const float s = scale();
        for (auto* ch : getChildren()) if (ch != resizableCorner.get()) ch->setTransform (juce::AffineTransform::scale (s));   // kulmakahva pysyy kulmassa
        if (! constructing && s > 0.0f) proc.setSetting ("uiScale", (double) s);
    }
    leftArea = { 12, 52, 240, 700 };
    pads.setBounds (12, 70, 240, 200);
    padName.setBounds (12, 302, 240, 24);
    layers.setBounds (12, 446 + 18, 240, 92);
    snaps.setBounds (12, 558, 240, 16);   // v0.37 (kerrosten ja MASTER-paneelin väliin)
    chainBtn.setBounds (264, 718, 128, 18);   // v0.37: CHAIN / MIXER -välilehtien yläpuolella (EQ 2:n alla tyhjää)
    hit.setBounds (264, 52, 562, 250);
    envEd.setBounds (836, 52, 392, 250);
    stepPanel.setBounds (836, 52, 392, 250);   // v0.38: SEQ-sivulla verhoeditorin paikalla
    if (samplePanel) samplePanel->setBounds (envEd.getBounds());   // SAMPLER-MODUULI
    paramArea = { 264, 312, 964, 450 };
    seq.setBounds (paramArea.withTrimmedTop (22));
    logicView->setBounds (paramArea.withTrimmedTop (22));   // LOGIC-MODUULI
    if (browser) browser->setBounds (paramArea.withTrimmedTop (22));   // SAMPLER-MODUULI
    seqTabs->setBounds (paramArea.getX() + 612, paramArea.getY(), 128, 18);
    mixerView->setBounds (paramArea.getX(), 52, paramArea.getWidth(), 690);   // MIXER-MODUULI
    mixTabs->setBounds (paramArea.getX(), 744, 128, 18);
    help.setBounds (paramArea);
    setup.setBounds (paramArea);
    fbar.setBounds (12, kH - 32, kW - 24, 26);
}

void PumEditor::paint (juce::Graphics& g)
{
    const auto& c = ui::pal();
    g.fillAll (c.bg);
    g.addTransform (juce::AffineTransform::scale (scale()));   // suunnittelukoordinaatit
    // otsikkorivi
    g.setColour (c.bright);
    g.setFont (ui::title (34.0f));
    g.drawText ("PUM", 12, 4, 80, 36, juce::Justification::left);
    if (proc.lite) { g.setColour (c.mid); g.setFont (ui::mono (13.0f, true)); g.drawText ("SAMPLER", 12, 30, 80, 14, juce::Justification::left); }   // KEVYT VERSIO
    // versio ja käännösaika selvästi (v0.25): testataanko oikeaa versiota
    g.setFont (ui::mono (13.0f, true));
    g.setColour (c.mid);
    g.drawText ("v" PUM_VERSION, 74, 6, 76, 16, juce::Justification::left);
    g.setFont (ui::mono (10.5f));
    g.setColour (c.dim);
    g.drawText ("build " + ui::buildTime (false), 74, 22, 104, 14, juce::Justification::left);
    if (ui::newOn (ctx) && pum::uutta::key ("header.version")) ui::newBadge (g, { 128.0f, 8.0f, 28.0f, 10.0f }, false);
    g.setFont (ui::mono (14.0f));
    const auto& pd = proc.kit.pad[(size_t) ctx.pad];
    juce::String mid;
    mid << "PAD " << juce::String (ctx.pad + 1).paddedLeft ('0', 2) << " " << categoryName ((int) pd.p[pCategory].load())
        << "  |  LAYER " << (ctx.layer + 1) << "/" << kLayers << "  |  " << proc.padNames[ctx.pad];
    g.setColour (c.mid);
    g.drawText (mid, 184, 12, 476, 20, juce::Justification::left);
    const bool fresh = statusText.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime < 5000;
    g.setColour (fresh ? c.bright : c.mid);
    g.drawText (fresh ? statusText : ("SAVE > " + nextName), 660, 12, kW - 672, 20, juce::Justification::right);
    g.setColour (c.dim);
    g.drawHorizontalLine (44, 12.0f, (float) kW - 12);
    g.drawHorizontalLine (kH - 38, 12.0f, (float) kW - 12);

    // väriteemat: hehkuvat paneelien reunat (vasen sarake, parametrisarakkeet tai koko näkymä)
    if (c.colored)
    {
        const bool glow = proc.crtOn();
        {
            ui::PalScope ps (0);
            for (auto r : { juce::Rectangle<float> (5, 47, 254, 229), { 5, 279, 254, 289 }, { 5, 574, 254, 112 } })
                ui::glowFrame (g, r, ui::pal().dim, glow);
        }
        std::array<bool, 5> cols {};
        if (mode == 0) { for (size_t si = 0; si < sections.size(); ++si) if (sectionGen[si] == viewGen()) cols[(size_t) (ui::areaForX (sections[si].second.getX()) - 1)] = true; }
        else if (mode == 6) { for (const auto& ms : mixSections) cols[(size_t) (ui::areaForX (ms.r.getX()) - 1)] = true; }
        if (mode == 0 || mode == 6)
        {
            const bool eqWide = mode == 6;   // mikserin EQ-käyrä kahden sarakkeen levyinen: yksi kehys
            for (int i = 0; i < 5; ++i)
            {
                if (! cols[(size_t) i] || (eqWide && i == 1)) continue;
                const float w = eqWide && i == 0 ? 384.0f : 190.0f;
                ui::PalScope ps (i + 1);
                ui::glowFrame (g, { 259.0f + 194.0f * (float) i, 311.0f, w, (float) (kH - 44 - 311) }, ui::pal().dim, glow);
            }
        }
        else if (mode == 1 || mode == 4 || mode == 5)
        {
            ui::PalScope ps (mode == 5 ? 2 : 4);
            ui::glowFrame (g, paramArea.toFloat().expanded (4.0f, 2.0f).withBottom ((float) kH - 44), ui::pal().dim, glow);
        }
    }
    // vasemman sarakkeen otsikot
    {
        ui::PalScope ps (0);
        ui::header (g, { 12, 50, 240, 18 }, "PADS");
        ui::header (g, { 12, 282, 240, 18 }, "PAD");
        ui::header (g, { 12, 444, 240, 18 }, "LAYERS");
        ui::header (g, { 12, 576, 240, 18 }, "MASTER");
    }
    if (proc.compGrDb.load() > 0.05f)
    {
        g.setColour (c.mid); g.setFont (ui::mono (12.0f));
        g.drawText ("GR -" + juce::String (proc.compGrDb.load(), 1) + " dB", 12, 576, 236, 18, juce::Justification::right);
    }
    g.setColour (c.dim); g.setFont (ui::mono (12.0f));
    g.drawText (proc.lite ? juce::String ("F8 = init layer") : juce::String::fromUTF8 ("F8 = starting points"), 12, 427, 240, 18, juce::Justification::left);
    if (mode == 0 && viewGen() < 0)   // KEVYT VERSIO: täyden Pumin kerros
    {
        g.setColour (c.mid); g.setFont (ui::mono (14.0f));
        g.drawFittedText (juce::String ("LAYER ") + juce::String (ctx.layer + 1) + ": " + genNames()[juce::jlimit (0, gCount - 1, (int) ctx.get (iGen))]
                          + " (FULL PUM LAYER)\nIt plays as in the full Pum but is edited there. Choose OFF or SAMPLE to replace it.",
                          paramArea.reduced (8), juce::Justification::topLeft, 3);
    }
    if (mode == 0)
        for (size_t si = 0; si < sections.size(); ++si)
        {
            const auto& s = sections[si];
            if (sectionGen[si] != viewGen()) continue;
            ui::PalScope ps (ui::areaForX (s.second.getX()));
            ui::header (g, s.second, s.first);
            g.setColour (ui::pal().dim.withAlpha (0.6f));
            g.drawHorizontalLine (s.second.getBottom(), (float) s.second.getX() + 80, (float) s.second.getRight());
        }
    if (mode == 5) ui::header (g, { paramArea.getX(), paramArea.getY(), 300, 18 }, "SAMPLE BROWSER");   // SAMPLER-MODUULI
    if (mode == 6)   // MIXER-MODUULI: osioiden otsikot ja vaimennusmittarit
        for (const auto& s : mixSections)
        {
            ui::PalScope ps (ui::areaForX (s.r.getX()));
            ui::header (g, s.r, s.pad ? "PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + " " + s.name : s.name);
            g.setColour (ui::pal().dim.withAlpha (0.6f));
            g.drawHorizontalLine (s.r.getBottom(), (float) s.r.getX() + 120, (float) s.r.getRight());
            if (ui::newOn (ctx))   // uudet (Uutta.h): PHASE AUTO / ALIGN, kynnysviiva
            {
                if (s.name == "EQ 1" && pum::uutta::key ("chain.presets")) ui::newBadge (g, { (float) chainBtn.getRight() - 30.0f, (float) chainBtn.getY() - 9.0f, 28.0f, 10.0f }, false);   // v0.37
                if (s.name == "COMP" && pum::uutta::key ("chain.padauto")) ui::newBadge (g, { (float) padAuto.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "MASTER COMP" && pum::uutta::key ("chain.glue")) ui::newBadge (g, { (float) cmpGlue.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "MASTER COMP" && pum::uutta::key ("chain.compauto")) ui::newBadge (g, { (float) cmpAuto.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "MULTIBAND" && pum::uutta::key ("chain.compauto")) ui::newBadge (g, { (float) mbAuto.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "PHASE" && pum::uutta::key ("chain.phaseauto")) ui::newBadge (g, { (float) phAuto.getX(), (float) s.r.getY() - 5.0f, 28.0f, 10.0f }, false);
                if ((s.gr == 0 || s.gr == 16) && pum::uutta::key ("chain.threshold")) ui::newBadge (g, { (float) s.r.getX() + 70.0f, (float) s.r.getY() + 1.0f, 28.0f, 10.0f }, false);
            }
            // vaimennusmittari: palkki oikealta vasemmalle (0 .. -12 dB), ledi syttyy yli 0,5 dB:n vaimennuksella, lukema
            if (s.gr < 0) continue;
            float v[3] {}; int nb = 1;
            if (s.gr < 16) v[0] = proc.grPad[(size_t) ctx.pad].load();
            else if (s.gr == 16) v[0] = proc.grMaster.load();
            else { nb = 3; for (int b = 0; b < 3; ++b) v[b] = proc.grMb[(size_t) b].load(); }
            const auto& pc = ui::pal();
            const int w = nb == 1 ? 50 : 16, x1 = s.r.getRight();
            for (int b = 0; b < nb; ++b)
            {
                const auto bar = juce::Rectangle<float> ((float) (x1 - (nb - b) * (w + 3)), (float) s.r.getBottom() - 9.0f, (float) w, 6.0f);
                g.setColour (pc.dim.withAlpha (0.5f)); g.drawRect (bar, 1.0f);
                const float f = juce::jlimit (0.0f, 1.0f, v[b] / 12.0f);
                g.setColour (v[b] > 6.0f ? pc.bright : pc.mid);
                g.fillRect (bar.withLeft (bar.getRight() - bar.getWidth() * f));
            }
            const float mx = std::max (v[0], std::max (v[1], v[2]));
            const auto led = juce::Rectangle<float> ((float) (x1 - nb * (w + 3) - 10), (float) s.r.getBottom() - 9.5f, 7.0f, 7.0f);
            g.setColour (mx > 0.5f ? pc.bright : pc.dim.withAlpha (0.5f)); g.fillEllipse (led);
            // tulotaso ja kynnys (v0.24): ohut mittari otsikon alla, kirkas pystyviiva = THRESHOLD; täyttö kirkastuu yli kynnyksen
            if (s.gr == 0 || s.gr == 16)
            {
                const float in = s.gr == 0 ? proc.inPad[(size_t) ctx.pad].exchange (0.0f) : proc.inMaster.exchange (0.0f);
                auto& hold = s.gr == 0 ? inHoldPad : inHoldMaster;
                const float db = in > 1e-6f ? 20.0f * std::log10 (in) : -100.0f;
                hold = std::max (db, hold - 1.5f);
                const float thr = s.gr == 0 ? proc.kit.pad[(size_t) ctx.pad].p[pCompThr].load() : proc.kit.mix[mCompThr].load();
                const auto m = juce::Rectangle<float> ((float) s.r.getX() + 2.0f, (float) s.r.getBottom() + 1.0f, (float) s.r.getWidth() - 4.0f, 3.0f);
                auto xOf = [&] (float d) { return m.getX() + m.getWidth() * juce::jlimit (0.0f, 1.0f, (d + 48.0f) / 54.0f); };
                g.setColour (pc.dim.withAlpha (0.35f)); g.fillRect (m);
                const float xt = xOf (thr), xl = xOf (hold);
                g.setColour (pc.mid); g.fillRect (m.withRight (std::min (xl, xt)));
                if (xl > xt) { g.setColour (pc.bright); g.fillRect (juce::Rectangle<float> (xt, m.getY(), xl - xt, m.getHeight())); }
                g.setColour (pc.bright); g.fillRect (juce::Rectangle<float> (xt - 0.75f, m.getY() - 3.0f, 1.5f, m.getHeight() + 5.0f));
            }
            if (mx > 0.05f)
            {
                g.setColour (pc.bright); g.setFont (ui::mono (11.0f));
                g.drawText ("-" + juce::String (mx, 1), juce::Rectangle<int> ((int) led.getX() - 36, s.r.getY(), 33, s.r.getHeight()), juce::Justification::bottomRight);
            }
        }
    if (mode == 1 || mode == 4)
    {
        ui::header (g, { paramArea.getX(), paramArea.getY(), 140, 18 }, "SEQUENCER");
        if (mode == 1 && ! proc.lite && ui::newOn (ctx) && pum::uutta::key ("seq.midi"))   // v0.38
        { ui::newBadge (g, { (float) midiBtn.getRight() - 30.0f, (float) midiBtn.getY() - 9.0f, 28.0f, 9.0f }, false); ui::newBadge (g, { (float) fillBtn.getRight() - 30.0f, (float) fillBtn.getY() - 9.0f, 28.0f, 9.0f }, false); }
        g.setColour (proc.seqPlaying.load() ? c.bright : c.mid); g.setFont (ui::mono (14.0f, true));
        g.drawText (proc.seqPlaying.load() ? "> PLAYING" : "STOPPED  (F9)", paramArea.getRight() - 300, paramArea.getY(), 300, 18, juce::Justification::right);
    }
}

void PumEditor::showMode (int m)
{
    mode = m;
    for (size_t i = 0; i < rows.size(); ++i) rows[i]->setVisible (m == 0 && rowGen[i] == viewGen());
    for (auto& r : seqRows) r->setVisible (m == 1 || m == 4);
    breakBtn.setVisible (m == 1 && ! proc.lite);
    fillBtn.setVisible (m == 1 && ! proc.lite); midiBtn.setVisible (m == 1 && ! proc.lite);   // v0.38
    seqRows.back()->setVisible (m == 1 && ! proc.lite);   // AUTOFILL vain askelsekvensserissä
    if (m == 1 || m == 4) { for (auto& r : seqRows) r->toFront (false); breakBtn.toFront (false); fillBtn.toFront (false); midiBtn.toFront (false); }
    seq.setVisible (m == 1);
    // LOGIC-MODUULI
    if (m == 1 || m == 4) seqPage = m;
    logicView->setVisible (m == 4);
    browser->setVisible (m == 5);   // SAMPLER-MODUULI
    if (m == 5) browser->open();
    seqTabs->setVisible ((m == 1 || m == 4) && ! proc.lite);
    seqTabs->page = m == 4 ? 1 : 0; seqTabs->repaint();
    help.setVisible (m == 2);
    setup.setVisible (m == 3);
    for (auto& r : mixRows) r->setVisible (m == 6);   // MIXER-MODUULI
    eqGraph->setVisible (m == 6);
    phAuto.setVisible (m == 6); phAlign.setVisible (m == 6); cmpAuto.setVisible (m == 6); mbAuto.setVisible (m == 6); cmpGlue.setVisible (m == 6); padAuto.setVisible (m == 6); if (m == 6) padAuto.toFront (false);
    if (m == 6) { cmpAuto.toFront (false); mbAuto.toFront (false); cmpGlue.toFront (false); }
    if (m == 6) { phAuto.toFront (false); phAlign.toFront (false); }
    chainBtn.setVisible (m == 6); if (m == 6) chainBtn.toFront (false);   // v0.37
    if (m == 6 || m == 7) mixPage = m;
    if (m == 7 && ! mixerView->isVisible()) mixerView->resetMeters();
    mixerView->setVisible (m == 7); if (m == 7) mixerView->toFront (false);
    mixTabs->setVisible (m == 6 || m == 7); mixTabs->page = m == 7 ? 1 : 0; mixTabs->toFront (false); mixTabs->repaint();
    fbar.lit.fill (false);
    fbar.lit[1] = m == 2; fbar.lit[5] = m == 1 || m == 4; fbar.lit[11] = m == 3; fbar.lit[9] = proc.seqPlaying.load(); fbar.lit[12] = m == 6 || m == 7;
    fbar.repaint();
    updateGenPanels();   // v0.38: SEQ-sivulla askelpaneeli verhoeditorin paikalla
    repaint();
}

void PumEditor::refreshAll()
{
    padName.setText (proc.padNames[ctx.pad], juce::dontSendNotification);
    nextName = proc.nextFileFor (ctx.pad).getFileName();
    if (mode == 0) for (size_t i = 0; i < rows.size(); ++i) rows[i]->setVisible (rowGen[i] == viewGen());
    for (auto& r : rows) r->repaint();
    for (auto& r : padRows) r->repaint();
    for (auto& r : mixRows) r->repaint();   // MIXER-MODUULI
    if (eqGraph) eqGraph->repaint();
    repaintD (paramArea);
    pads.repaint(); layers.repaint(); envEd.repaint(); seq.repaint(); setup.repaint();
    updateGenPanels();
    dirty = true;
    repaintD ({ 0, 0, kW, 46 });
}

// TYYLI-MODUULI: F2:n oikea klikkaus tai Shift+F2 = satunnaistuksen tyyli
void PumEditor::chooseRandStyle()
{
    juce::PopupMenu m;
    m.addSectionHeader ("F2 RAND STYLE");
    const int cur = randStyleSetting (proc);
    for (int s = 0; s < rsCount; ++s) m.addItem (s + 1, juce::String (randStyleName (s)) + ((s == rsHouse || s == rsMinimal) && ui::newOn (ctx) && pum::uutta::key ("styles.house") ? "   [NEW]" : ""), true, s == cur);
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fbar), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        sp->proc.setSetting ("randStyle", r - 1);
        sp->fbar.sub[2] = r - 1 == rsFree ? juce::String() : juce::String (randStyleName (r - 1));
        sp->fbar.repaint();
        sp->ctx.status (juce::String ("F2 RAND STYLE: ") + randStyleName (r - 1));
    });
}

void PumEditor::randomize()
{
    juce::Random rnd;
    if (const int style = randStyleSetting (proc); style != rsFree)
    {
        const int n = randomizeStyle (style, viewGen(),
                                      [this] (int i) { return ctx.get (i); },
                                      [this] (int i, float v) { ctx.at (i).store (v); },
                                      [&rnd] { return rnd.nextFloat(); },
                                      [this] (int i) { return (bool) ctx.locks[(size_t) i]; });
        ctx.dataChanged();
        ctx.status ("RANDOMIZED LAYER " + juce::String (ctx.layer + 1) + " IN STYLE " + randStyleName (style) + " (" + juce::String (n) + " params, locked kept)");
        refreshAll();
        proc.hitFromUi (ctx.pad, 1.0f);
        return;
    }
    for (const auto& d : descs())
    {
        if (d.idx < iNoiseA || ctx.locks[(size_t) d.idx] || ! descForGen (d.idx, viewGen()) || d.idx == iHatType || d.idx == iKModel || d.idx == iKDecayUnit || d.idx == iSmListen || d.idx == iPcModel) continue;
        if (d.unit == uChoice)
        {
            if (rnd.nextFloat() < 0.3f) ctx.at (d.idx).store ((float) rnd.nextInt (d.nChoices));
            continue;
        }
        // tyypillisen alueen sisällä
        const float a = toNorm (d, d.typLo), b = toNorm (d, d.typHi);
        ctx.at (d.idx).store (fromNorm (d, a + (b - a) * rnd.nextFloat()));
    }
    ctx.dataChanged();
    ctx.status ("RANDOMIZED LAYER " + juce::String (ctx.layer + 1) + " (locked kept)");
    refreshAll();
    proc.hitFromUi (ctx.pad, 1.0f);
}

void PumEditor::applyStart()
{
    if (proc.lite)
    {
        // KEVYT VERSIO: INIT = tyhjä SAMPLE-kerros
        writeLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) ctx.layer], defaultLayer (gSample));
        ctx.dataChanged(); refreshAll(); ctx.status ("LAYER INIT (SAMPLE)");
        return;
    }
    // lähtöpisteet genreittäin alavalikkoihin
    juce::PopupMenu m;
    const auto& s = starts();
    m.addItem (1, "INIT");
    // v0.34: lähtöpisteitä on yli 240, joten löytämisen avuksi SUOSIKIT, VIIMEISIMMÄT ja TYYPIN MUKAAN (koneen asetukset).
    // Merkki * nimen perässä = sovitettu mittauksiin (oikea kone tai samplepaketti, docs/SAMPLEPAKETIT.md); muut ovat mukaelmia.
    auto measured = [] (const Start& st)
    {
        static const char* grp[] = { "TR-808", "PSY (MEASURED)", "ROM 80S", "HARDWARE", "DNB / JUNGLE", "TECHNO HITS", "TRANCE" };
        static const char* nm[] = { "909", "909 B (ROB ROY)", "909 KICK", "909 LONG", "909 SHORT", "909 CLOSED", "909 OPEN", "909 CRASH", "909 RIDE", "707", "808", "808 KICK", "808 SNARE",
                                    "808 CLOSED", "808 OPEN", "ACOUSTIC HAT CLOSED", "ACOUSTIC HAT HALF", "ACOUSTIC HAT OPEN", "HOUSE CLAP LATE", "MINIMAL CLAP", "DR-110 CLOSED", "DR-110 OPEN" };
        for (auto* g : grp) if (juce::String (st.group) == g) return true;
        for (auto* n : nm) if (juce::String (st.name) == n) return true;
        return false;
    };
    auto label = [&] (int i) { return juce::String (s[(size_t) i].name) + (measured (s[(size_t) i]) ? " *" : ""); };
    auto indexOf = [&] (const juce::String& n) { for (int i = 0; i < (int) s.size(); ++i) if (n == s[(size_t) i].name) return i; return -1; };
    juce::StringArray favs, recent;
    favs.addTokens (proc.settingString ("startFavs"), "|", ""); recent.addTokens (proc.settingString ("startRecent"), "|", "");
    favs.removeEmptyStrings(); recent.removeEmptyStrings();
    const juce::String curName = proc.padNames[ctx.pad];
    {
        juce::PopupMenu fm;
        for (auto& f : favs) if (const int i = indexOf (f); i >= 0) fm.addItem (i + 1, label (i));
        if (indexOf (curName) >= 0) { fm.addSeparator(); fm.addItem (900001, (favs.contains (curName) ? "REMOVE \"" : "ADD \"") + curName + (favs.contains (curName) ? "\" FROM FAVORITES" : "\" TO FAVORITES")); }
        m.addSubMenu ("FAVORITES (" + juce::String (favs.size()) + ")" + (ui::newOn (ctx) && pum::uutta::key ("starts.find") ? "   [NEW]" : ""), fm);
        juce::PopupMenu rm; for (auto& f : recent) if (const int i = indexOf (f); i >= 0) rm.addItem (i + 1, label (i));
        m.addSubMenu ("RECENT", rm, recent.size() > 0);
        juce::PopupMenu tm;
        for (int c = 0; c < 8; ++c)
        {
            juce::PopupMenu cm; int n = 0;
            for (int i = 1; i < (int) s.size(); ++i) if (s[(size_t) i].category == c) { cm.addItem (i + 1, label (i)); ++n; }
            if (n > 0) tm.addSubMenu (juce::String (categoryName (c)) + " (" + juce::String (n) + ")", cm);
        }
        m.addSubMenu ("BY TYPE", tm);
        m.addSeparator();
        m.addSectionHeader ("BY STYLE   (* = calibrated to measurements)");
    }
    juce::StringArray groups;
    for (auto& st : s) if (juce::String (st.group).isNotEmpty()) groups.addIfNotAlreadyThere (st.group);
    for (auto& gname : groups)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) s.size(); ++i) if (gname == s[(size_t) i].group) sub.addItem (i + 1, label (i));
        const bool fresh = ui::newOn (ctx) && ((gname == "TR-808" && pum::uutta::key ("starts.tr808")) || (gname == "HOUSE" && pum::uutta::key ("starts.house")) || (gname == "MINIMAL" && pum::uutta::key ("starts.minimal")));
        m.addSubMenu (fresh ? gname + "   [NEW]" : gname, sub);
    }
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fbar), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& e = *sp;
        if (r == 900001)   // suosikki päälle / pois (nykyisen padin lähtöpiste)
        {
            juce::StringArray f; f.addTokens (e.proc.settingString ("startFavs"), "|", ""); f.removeEmptyStrings();
            const juce::String n = e.proc.padNames[e.ctx.pad];
            if (f.contains (n)) f.removeString (n); else f.add (n);
            e.proc.setSetting ("startFavs", f.joinIntoString ("|"));
            e.ctx.status ((f.contains (n) ? "START FAVORITE ADDED: " : "START FAVORITE REMOVED: ") + n);
            return;
        }
        const auto& st = starts()[(size_t) r - 1];
        {
            juce::StringArray rc; rc.addTokens (e.proc.settingString ("startRecent"), "|", ""); rc.removeEmptyStrings();
            rc.removeString (st.name); rc.insert (0, st.name); while (rc.size() > 10) rc.remove (rc.size() - 1);
            e.proc.setSetting ("startRecent", rc.joinIntoString ("|"));
        }
        const auto L = makeStart (r - 1);
        for (int l = 0; l < kLayers; ++l) writeLayer (e.proc.kit.pad[(size_t) e.ctx.pad].layer[(size_t) l], L[(size_t) l]);
        e.proc.padNames.set (e.ctx.pad, st.name);
        auto& pp = e.proc.kit.pad[(size_t) e.ctx.pad].p;
        if (st.category != catClap) pp[pCategory].store ((float) st.category);
        if (st.choke >= 0) pp[pChoke].store ((float) st.choke);
        if (st.padFx != nullptr)   // MIXER-MODUULI
        {
            float f[kPadFloats]; for (int i = 0; i < kPadFloats; ++i) f[i] = pp[(size_t) i].load();
            st.padFx (f); for (int i = pFxFirst; i <= pFxLast; ++i) pp[(size_t) i].store (f[i]);
        }
        e.ctx.layer = 0;
        e.ctx.dataChanged();
        e.refreshAll();
        e.ctx.status (juce::String ("LOADED ") + st.name);
        e.proc.hitFromUi (e.ctx.pad, 1.0f);
    });
}

// ---------------------------------------------------------------------------
// BREAK (sekvensseri): generaattori, DNB-äänet ja yhden tason kumoa (ei tuhoja huomaamatta)
void PumEditor::saveSeqUndo (bool withSounds)
{
    seqUndo.valid = true; seqUndo.sounds = withSounds;
    for (int p = 0; p < kPads; ++p) for (int s = 0; s < kSteps; ++s) seqUndo.seq[(size_t) p][(size_t) s] = proc.kit.seq[(size_t) p][(size_t) s].load();
    seqUndo.len = proc.kit.seqLen.load();
    for (int p = 0; p < kPads; ++p) { seqUndo.tl[(size_t) p] = proc.kit.trackLen[(size_t) p].load(); for (int s = 0; s < kSteps; ++s) seqUndo.x[(size_t) p][(size_t) s] = proc.kit.seqx[(size_t) p][(size_t) s].get(); }   // v0.38
    if (withSounds)
    {
        seqUndo.names.clear();
        for (int p = 0; p < 6; ++p)
        {
            for (int l = 0; l < kLayers; ++l) readLayer (proc.kit.pad[(size_t) p].layer[(size_t) l], seqUndo.layers[(size_t) p][(size_t) l]);
            seqUndo.cat[(size_t) p] = proc.kit.pad[(size_t) p].p[pCategory].load(); seqUndo.choke[(size_t) p] = proc.kit.pad[(size_t) p].p[pChoke].load();
            seqUndo.names.add (proc.padNames[p]);
        }
    }
}
void PumEditor::loadDnbSounds()
{
    saveSeqUndo (true); seqUndo.what = "DNB SOUNDS";
    static const char* n[] = { "DNB KICK", "DNB SNARE", "GHOST SNARE", "DNB HAT", "JUNGLE RIDE", "SUB KICK" };
    const auto& s = starts();
    for (int p = 0; p < 6; ++p)
        for (int i = 0; i < (int) s.size(); ++i)
            if (juce::String (s[(size_t) i].name) == n[p])
            {
                const auto L = makeStart (i);
                for (int l = 0; l < kLayers; ++l) writeLayer (proc.kit.pad[(size_t) p].layer[(size_t) l], L[(size_t) l]);
                proc.padNames.set (p, n[p]);
                proc.kit.pad[(size_t) p].p[pCategory].store ((float) s[(size_t) i].category);
                proc.kit.pad[(size_t) p].p[pChoke].store ((float) std::max (0, s[(size_t) i].choke));
            }
    ctx.dataChanged(); refreshAll(); seq.repaint();
    ctx.status ("LOADED DNB SOUNDS TO PADS 1-6 (BREAK > UNDO restores)");
}
void PumEditor::applyBreak (int style, double variation)
{
    // roolit kategoriasta: ensimmäinen kick, virveli/taputus (toinen virveli = haamupadi), hatti, symbaali
    int kick = -1, sn = -1, sn2 = -1, hat = -1, ride = -1;
    for (int p = 0; p < kPads; ++p)
    {
        const int c = (int) proc.kit.pad[(size_t) p].p[pCategory].load();
        if (c == catKick && kick < 0) kick = p;
        else if (c == catSnare) { if (sn < 0) sn = p; else if (sn2 < 0) sn2 = p; }
        else if (c == catHat && hat < 0) hat = p;
        else if (c == catCymbal && ride < 0) ride = p;
    }
    if (sn < 0) for (int p = 0; p < kPads && sn < 0; ++p) if ((int) proc.kit.pad[(size_t) p].p[pCategory].load() == catClap) sn = p;
    if (kick < 0 || sn < 0) { ctx.status ("BREAK: NEEDS A KICK AND A SNARE/CLAP PAD (BREAK > LOAD DNB SOUNDS)"); return; }
    saveSeqUndo (false); seqUndo.what = juce::String ("BREAK ") + steps::breakStyleName (style);
    const auto pt = steps::generate (style, variation, breakSeed++);
    auto put = [this] (int pad, const std::array<uint8_t, 32>& a, bool merge)
    {
        if (pad < 0) return;
        for (int s = 0; s < kSteps; ++s)
            if (! merge || a[(size_t) s]) { proc.kit.seq[(size_t) pad][(size_t) s].store (a[(size_t) s]); proc.kit.seqx[(size_t) pad][(size_t) s].reset(); }   // v0.38: uusi kuvio, lisätiedot pois
        proc.kit.trackLen[(size_t) pad].store (0);
    };
    put (kick, pt.kick, false); put (sn, pt.snare, false);
    if (sn2 >= 0) put (sn2, pt.ghost, false); else put (sn, pt.ghost, true);
    put (hat, pt.hat, false);
    if (ride >= 0) put (ride, pt.ride, false);
    proc.kit.seqLen.store (32);
    seq.repaint();
    ctx.status (juce::String ("GENERATED ") + steps::breakStyleName (style) + " (32 STEPS, BREAK > UNDO restores)");
}
void PumEditor::saveLoopNow()
{
    const auto f = proc.saveLoop();
    ctx.status (f.existsAsFile() ? "SAVED LOOP " + f.getFileName() + " (" + juce::String (proc.lastLoopCues) + " CUES, LOOP MARKERS)" : juce::String ("SAVE FAILED: check folder (F11)"));
    refreshAll();
}
void PumEditor::breakMenu()
{
    juce::PopupMenu m, gen;
    for (int s = 0; s < steps::bsCount; ++s) gen.addItem (100 + s, steps::breakStyleName (s));
    juce::PopupMenu var;
    for (int s = 0; s < steps::bsCount; ++s) var.addItem (200 + s, steps::breakStyleName (s));
    m.addSubMenu ("GENERATE", gen);
    m.addSubMenu ("GENERATE + VARIATION", var);
    m.addSeparator();
    m.addItem (3, "SAVE LOOP WAV (F10)");
    m.addItem (1, "LOAD DNB SOUNDS TO PADS 1-6");
    m.addItem (2, "UNDO " + (seqUndo.valid ? seqUndo.what : juce::String()), seqUndo.valid);
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&breakBtn), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& e = *sp;
        if (r >= 100 && r < 200) e.applyBreak (r - 100, 0.0);
        else if (r >= 200) e.applyBreak (r - 200, 0.6);
        else if (r == 1) e.loadDnbSounds();
        else if (r == 3) e.saveLoopNow();
        else if (r == 2 && e.seqUndo.valid)
        {
            auto& u = e.seqUndo;
            for (int p = 0; p < kPads; ++p) for (int s = 0; s < kSteps; ++s) e.proc.kit.seq[(size_t) p][(size_t) s].store (u.seq[(size_t) p][(size_t) s]);
            e.proc.kit.seqLen.store (u.len);
            for (int p = 0; p < kPads; ++p) { e.proc.kit.trackLen[(size_t) p].store (u.tl[(size_t) p]); for (int s = 0; s < kSteps; ++s) e.proc.kit.seqx[(size_t) p][(size_t) s].set (u.x[(size_t) p][(size_t) s]); }
            if (u.sounds)
                for (int p = 0; p < 6; ++p)
                {
                    for (int l = 0; l < kLayers; ++l) writeLayer (e.proc.kit.pad[(size_t) p].layer[(size_t) l], u.layers[(size_t) p][(size_t) l]);
                    e.proc.kit.pad[(size_t) p].p[pCategory].store (u.cat[(size_t) p]); e.proc.kit.pad[(size_t) p].p[pChoke].store (u.choke[(size_t) p]);
                    e.proc.padNames.set (p, u.names[p]);
                }
            e.ctx.status ("UNDONE " + u.what);
            u.valid = false;
            e.ctx.dataChanged(); e.refreshAll(); e.seq.repaint();
        }
    });
}

void PumEditor::fkey (int k)
{
    switch (k)
    {
        case 1: showMode (mode == 2 ? 0 : 2); break;
        case 2: randomize(); break;
        case 3:
        {
            const auto files = proc.saveVariations (ctx.pad, 8);
            ctx.status (files.isEmpty() ? juce::String ("SAVE FAILED: check folder (F11)")
                                        : "SAVED " + files.getFirst().getFileName() + " .. " + files.getLast().getFileName());
            refreshAll();
            break;
        }
        case 4:
            if (ctx.hoverIdx >= 0) { ctx.locks[(size_t) ctx.hoverIdx] = ! ctx.locks[(size_t) ctx.hoverIdx]; for (auto& r : rows) r->repaint(); }
            else ctx.status ("LOCK: point the mouse at a parameter");
            break;
        case 5: if (! proc.lite) showMode (mode == 1 || mode == 4 ? 0 : seqPage); break;
        case 6:
            for (int l = 0; l < kLayers; ++l) readLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) l], padClip[(size_t) l]);
            for (int i = 0; i < kPadFloats; ++i) padClipP[(size_t) i] = proc.kit.pad[(size_t) ctx.pad].p[(size_t) i].load();
            padClipName = proc.padNames[ctx.pad];
            hasPadClip = true;
            ctx.status ("COPIED PAD " + juce::String (ctx.pad + 1));
            break;
        case 7:
            if (! hasPadClip) { ctx.status ("NOTHING TO PASTE"); break; }
            for (int l = 0; l < kLayers; ++l) writeLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) l], padClip[(size_t) l]);
            for (int i = 0; i < kPadFloats; ++i) proc.kit.pad[(size_t) ctx.pad].p[(size_t) i].store (padClipP[(size_t) i]);
            proc.padNames.set (ctx.pad, padClipName);
            ctx.dataChanged(); refreshAll();
            ctx.status ("PASTED TO PAD " + juce::String (ctx.pad + 1));
            break;
        case 8: applyStart(); break;
        case 9: if (! proc.lite) { proc.seqPlaying.store (! proc.seqPlaying.load()); showMode (mode); } break;
        case 10:
        {
            if (mode == 1 && ! proc.lite) { saveLoopNow(); break; }   // sekvensserinäkymässä: kuvio luupiksi
            const auto f = proc.saveWav (ctx.pad);
            ctx.status (f.existsAsFile() ? "SAVED " + f.getFileName() : juce::String ("SAVE FAILED: check folder (F11)"));
            refreshAll();
            break;
        }
        case 11: showMode (mode == 3 ? 0 : 3); break;
        case 12: showMode (mode == 6 || mode == 7 ? 0 : mixPage); break;   // MIXER-MODUULI
        default: break;
    }
}

bool PumEditor::keyPressed (const juce::KeyPress& k)
{
    if (padName.hasKeyboardFocus (true) && ! (k.getKeyCode() >= juce::KeyPress::F1Key && k.getKeyCode() <= juce::KeyPress::F12Key)) return false;
    if (k.getKeyCode() == juce::KeyPress::F2Key && k.getModifiers().isShiftDown()) { chooseRandStyle(); return true; }   // TYYLI-MODUULI
    for (int i = 1; i <= 12; ++i)
        if (k.getKeyCode() == juce::KeyPress::F1Key + (i - 1)) { fkey (i); return true; }
    if (k == juce::KeyPress::spaceKey) { proc.hitFromUi (ctx.pad, 1.0f); return true; }
    // SAMPLER-MODUULI: Ctrl+B = selain, [ ja ] = saman kansion edellinen / seuraava sample
    if (k == juce::KeyPress ('b', juce::ModifierKeys::commandModifier, 0)) { showMode (mode == 5 ? 0 : 5); return true; }
    if ((k.getTextCharacter() == '[' || k.getTextCharacter() == ']') && (int) ctx.get (iGen) == gSample) { samplePanel->stepFile (k.getTextCharacter() == ']' ? 1 : -1); return true; }
    return false;
}

void PumEditor::timerCallback()
{
    // iskujen välähdykset
    for (int p = 0; p < kPads; ++p)
    {
        if (proc.padFlash[(size_t) p].exchange (0.0f) > 0.0f)
        {
            pads.flash[(size_t) p] = 1.0f;
            if (p == ctx.pad) envEd.hitAt = juce::Time::getMillisecondCounterHiRes();   // verhonäytön soittokohta
        }
        else pads.flash[(size_t) p] *= 0.82f;
    }
    pads.repaint();
    // verhonäytön soittokohdan osoitin: päivitys niin kauan kuin isku voi soida (enintään 6 s)
    {
        const bool on = mode == 0 && envEd.hitAt >= 0.0 && envEd.playMs() < 6000.0f;
        if (on || envEd.playing) { envEd.playing = on; envEd.repaint(); if (samplePanel->isVisible()) samplePanel->repaint(); }
    }
    // tila ladattu (DAW) -> päivitä kaikki
    if (proc.dataVersion.load() != shownVersion) { shownVersion = proc.dataVersion.load(); refreshAll(); }
    // sekvensserin askel
    const int st = proc.seqStepUi.load();
    if (st != seq.step) { seq.step = st; seq.kNow = proc.seqKUi.load(); if (mode == 1) seq.repaint(); }
    if (mode == 4) logicView->poll();   // LOGIC-MODUULI
    if (mode == 6) { for (const auto& s : mixSections) if (s.gr >= 0) repaintD (s.r); }   // MIXER-MODUULI: mittarit
    if (mode == 7) mixerView->poll();
    // uusi isku valitulle padille tai muutos -> esikatselu (sama siemen kuin kuultu)
    const uint32_t seed = proc.lastSeed[(size_t) ctx.pad].load();
    const bool settled = juce::Time::getMillisecondCounter() - lastChange > 60;
    if ((dirty && settled) || seed != shownSeed || shownPad != ctx.pad)
    {
        std::vector<float> l, r;
        const int n = proc.renderPreview (ctx.pad, l, r);
        hit.setPreview (std::move (l), std::move (r), n, proc.currentSampleRate());
        shownSeed = seed; shownPad = ctx.pad; dirty = false;
        envEd.repaint(); layers.repaint();
    }
    if (statusText.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime > 5000) { statusText.clear(); repaintD ({ 0, 0, kW, 46 }); }
}

// ---------------------------------------------------------------------------
// SAMPLER-MODUULI: samplepaneeli korvaa verhoeditorin, kun kerros on SAMPLE; äänitiedoston pudotus padille
void PumEditor::updateGenPanels()
{
    if (! samplePanel) return;
    const bool smp = (int) ctx.get (iGen) == gSample;
    const bool sq = mode == 1 && ! proc.lite;   // v0.38: SEQ-sivulla askelpaneeli verhoeditorin / samplepaneelin paikalla
    samplePanel->setVisible (smp && ! sq);
    envEd.setVisible (! smp && ! sq);
    stepPanel.setVisible (sq);
    if (sq) { fillBtn.setToggleState (proc.kit.fill.load(), juce::dontSendNotification); stepPanel.rebuild(); }
    if (smp) samplePanel->repaint();
    if (browser && browser->isVisible()) browser->repaint();
}
bool PumEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (ui::SamplePanel::isAudioFile (f)) return true;
    return false;
}
void PumEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    // padin päälle: sen valittuun kerrokseen, jos se on SAMPLE, muuten ensimmäiseen tyhjään (tai valittuun);
    // muualle: nykyisen padin nykyiseen kerrokseen. Useampi tiedosto täyttää seuraavat padit.
    const auto pr = pads.getBounds();
    x = juce::roundToInt ((float) x / scale()); y = juce::roundToInt ((float) y / scale());   // suunnittelukoordinaatteihin
    int pad = ctx.pad;
    if (pr.contains (x, y))
    {
        const int col = juce::jlimit (0, 3, (x - pr.getX()) * 4 / pr.getWidth()), row = juce::jlimit (0, 3, (y - pr.getY()) * 4 / pr.getHeight());
        pad = row * 4 + col;
    }
    for (auto& f : files)
    {
        if (! ui::SamplePanel::isAudioFile (f) || pad >= kPads) continue;
        int layer = ctx.layer;
        if (pad != ctx.pad || (int) proc.kit.pad[(size_t) pad].layer[(size_t) layer].v[iGen].load() != gSample)
        {
            layer = -1;
            for (int l = 0; l < kLayers && layer < 0; ++l)
                if ((int) proc.kit.pad[(size_t) pad].layer[(size_t) l].v[iGen].load() == gSample) layer = l;
            for (int l = 0; l < kLayers && layer < 0; ++l)
                if ((int) proc.kit.pad[(size_t) pad].layer[(size_t) l].v[iGen].load() == gOff) layer = l;
            if (layer < 0) layer = pad == ctx.pad ? ctx.layer : 0;
        }
        ui::SamplePanel::loadInto (ctx, pad, layer, juce::File (f));
        ctx.pad = pad; ctx.layer = layer;
        ++pad;
    }
    refreshAll();
}

// ---------------------------------------------------------------------------
// MIXER-MODUULI: PHASE AUTO ja ALIGN (PumProcessor::phaseSearch)
void PumEditor::compAutoNow (int which, bool undo)
{
    if (which == 3)   // padin kompressori
    {
        if (undo)
        {
            if (padPrevPad != ctx.pad) { if (ctx.status) ctx.status ("AUTO: nothing to undo for this pad"); return; }
            proc.padCompAutoUndo (ctx.pad, padPrev); padPrevPad = -1;
            if (ctx.status) ctx.status ("PAD COMP AUTO: undone");
        }
        else
        {
            std::array<float, 8> p {};
            const auto msg = proc.padCompAuto (ctx.pad, p);
            if (msg.isEmpty()) { if (ctx.status) ctx.status ("AUTO: this pad is silent"); return; }
            padPrev = p; padPrevPad = ctx.pad;
            if (ctx.status) ctx.status (msg);
        }
        dirty = true; lastChange = juce::Time::getMillisecondCounter();
        for (auto& r : mixRows) r->repaint();
        repaint(); return;
    }
    auto& prev = which != 1 ? cmpPrev : mbPrev; bool& has = which != 1 ? cmpHasPrev : mbHasPrev;
    if (undo)
    {
        if (! has) { if (ctx.status) ctx.status ("AUTO: nothing to undo"); return; }
        proc.compAutoUndo (which, prev); has = false;
        if (ctx.status) ctx.status (which != 1 ? "MASTER COMP: undone" : "MULTIBAND AUTO: undone");
    }
    else
    {
        // v0.35: haku taustasäikeessä (käyttöliittymä ei jäädy); tulos viestisäikeeseen
        if (autoBusy) { if (ctx.status) ctx.status ("AUTO: still measuring ..."); return; }
        autoBusy = true;
        if (ctx.status) ctx.status (which == 2 ? "GLUE: measuring the pattern ..." : "AUTO: measuring the pattern ...");
        juce::Component::SafePointer<PumEditor> sp (this);
        auto* pr = &proc; const float gg = glueGr;
        proc.autoPool.addJob ([sp, pr, which, gg]
        {
            std::array<float, 8> p {};
            const auto msg = pr->compAuto (which, p, gg);
            juce::MessageManager::callAsync ([sp, which, p, msg]
            {
                if (sp == nullptr) return;
                auto& e = *sp; e.autoBusy = false;
                if (msg.isEmpty()) { if (e.ctx.status) e.ctx.status ("AUTO: nothing to measure (empty sequencer pattern and nothing played in the last 20 s)"); return; }
                (which != 1 ? e.cmpPrev : e.mbPrev) = p; (which != 1 ? e.cmpHasPrev : e.mbHasPrev) = true;
                if (e.ctx.status) e.ctx.status (msg);
                e.dirty = true; e.lastChange = juce::Time::getMillisecondCounter();
                for (auto& r : e.mixRows) r->repaint();
                e.repaint();
            });
        });
        return;
    }
    dirty = true; lastChange = juce::Time::getMillisecondCounter();
    for (auto& r : mixRows) r->repaint();
    repaint();
}
void PumEditor::phaseAutoNow()
{
    double g = 0;
    const float a = proc.phaseSearch (ctx.pad, -1, 0.0, g);
    proc.kit.pad[(size_t) ctx.pad].p[pRotate].store (a);
    dirty = true; lastChange = juce::Time::getMillisecondCounter();
    for (auto& r : mixRows) r->repaint();
    if (ctx.status) ctx.status ("PHASE AUTO: ROTATE " + juce::String (juce::roundToInt (a)) + juce::String::fromUTF8 ("°, huippu ") + (g > 0.05 ? "-" + juce::String (g, 1) + " dB" : juce::String ("ennallaan (jo symmetrinen)")));
}
void PumEditor::phaseAlignMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("ALIGN PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + " LOW END TO");
    static const char* offN[] = { "together", "1/16 later", "2/16 later", "3/16 later" };
    for (int o = 0; o < 4; ++o)
    {
        juce::PopupMenu sub;
        for (int p = 0; p < kPads; ++p)
            if (p != ctx.pad) sub.addItem (1 + o * 100 + p, juce::String (p + 1).paddedLeft ('0', 2) + " " + proc.padNames[p]);
        m.addSubMenu (juce::String ("this pad ") + offN[o], sub);
    }
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&phAlign), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        const int o = (r - 1) / 100, ref = (r - 1) % 100;
        const double off = o * 60.0 / std::max (30.0, (double) sp->proc.tempoNow.load()) / 4.0;
        double g = 0;
        const float a = sp->proc.phaseSearch (sp->ctx.pad, ref, off, g);
        sp->proc.kit.pad[(size_t) sp->ctx.pad].p[pRotate].store (a);
        sp->dirty = true; sp->lastChange = juce::Time::getMillisecondCounter();
        for (auto& row : sp->mixRows) row->repaint();
        if (sp->ctx.status) sp->ctx.status ("ALIGN to " + juce::String (ref + 1).paddedLeft ('0', 2) + ": ROTATE " + juce::String (juce::roundToInt (a)) + juce::String::fromUTF8 ("°, alapää ")
                                           + (g > 0.05 ? "+" + juce::String (g, 1) + " dB" : juce::String ("ennallaan")));
    });
}

// ---------------------------------------------------------------------------
// v0.37 padin snapshotit
void PumEditor::snapAction (int slot, int action)
{
    const int p = ctx.pad;
    const juce::String nm = "PAD " + juce::String (p + 1).paddedLeft ('0', 2) + " SNAP " + juce::String (slot + 1);
    switch (action)
    {
        case 0: proc.snapStore (p, slot); ctx.status ("STORED " + nm); break;
        case 1:
            if (! proc.snapRecall (p, slot)) { ctx.status ("EMPTY: " + nm); break; }
            ctx.dataChanged(); refreshAll(); ctx.status ("RECALLED " + nm + "  (right click: undo)");
            break;
        case 2: proc.snapClear (p, slot); ctx.status ("CLEARED " + nm); break;
        case 3:
            if (! proc.snapUndoRecall (p)) { ctx.status ("NOTHING TO UNDO"); break; }
            ctx.dataChanged(); refreshAll(); ctx.status ("UNDO RECALL: PAD " + juce::String (p + 1).paddedLeft ('0', 2));
            break;
        default: break;
    }
    dirty = true;
    snaps.repaint(); pads.repaint();
}

// v0.37 ketjupresetit (F12 CHAIN: PRESETS)
void PumEditor::chainMenu()
{
    using namespace pum;
    const int p = ctx.pad;
    const int cat = (int) std::lround (proc.kit.pad[(size_t) p].p[pCategory].load());
    juce::PopupMenu m, fac, usr;
    m.addSectionHeader ("PAD " + juce::String (p + 1).paddedLeft ('0', 2) + " CHAIN");
    m.addItem (1, "COPY CHAIN");
    m.addItem (2, "PASTE CHAIN", hasChainClip);
    m.addItem (3, juce::String ("PASTE TO ALL ") + categoryName (cat) + " PADS", hasChainClip);
    m.addItem (4, "UNDO LAST CHAIN CHANGE", chainUndoPad >= 0);
    m.addSeparator();
    const auto& f = padtools::factoryChains();
    for (int i = 0; i < (int) f.size(); ++i) fac.addItem (100 + i, f[(size_t) i].name);
    m.addSubMenu ("FACTORY", fac);
    const auto files = proc.chainFiles();
    for (int i = 0; i < files.size() && i < 200; ++i) usr.addItem (1000 + i, files[i].getFileNameWithoutExtension());
    if (files.isEmpty()) usr.addItem (999, "(no saved chains yet)", false);
    m.addSubMenu ("USER", usr);
    m.addSeparator();
    m.addItem (5, "SAVE CHAIN  (" + proc.chainFolder().getFileName() + "/, no dialog)");
    m.addItem (6, "OPEN CHAINS FOLDER");
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&chainBtn), [sp, p, cat, files] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& e = *sp;
        auto& kit = e.proc.kit;
        auto keepUndo = [&e, &kit, p] { e.chainUndo = padtools::readPad (kit.pad[(size_t) p]); e.chainUndoPad = p; };
        auto done = [&e] (const juce::String& msg) { e.dirty = true; e.lastChange = juce::Time::getMillisecondCounter(); for (auto& row : e.mixRows) row->repaint(); e.eqGraph->repaint(); e.repaint(); e.ctx.status (msg); };
        if (r == 1) { e.chainClip = padtools::readPad (kit.pad[(size_t) p]); e.hasChainClip = true; e.ctx.status ("COPIED CHAIN OF PAD " + juce::String (p + 1)); return; }
        if (r == 2) { keepUndo(); padtools::applyChain (kit.pad[(size_t) p], e.chainClip.data()); done ("PASTED CHAIN TO PAD " + juce::String (p + 1)); return; }
        if (r == 3)
        {
            keepUndo(); int n = 0;
            for (int q = 0; q < kPads; ++q)
                if ((int) std::lround (kit.pad[(size_t) q].p[pCategory].load()) == cat) { padtools::applyChain (kit.pad[(size_t) q], e.chainClip.data()); ++n; }
            done ("PASTED CHAIN TO " + juce::String (n) + " " + categoryName (cat) + " PADS  (undo: this pad only)");
            return;
        }
        if (r == 4)
        {
            if (e.chainUndoPad < 0) return;
            const int q = e.chainUndoPad;
            const auto back = e.chainUndo;
            e.chainUndo = padtools::readPad (kit.pad[(size_t) q]);   // kumoa voi kumota
            padtools::applyChain (kit.pad[(size_t) q], back.data());
            done ("UNDO CHAIN: PAD " + juce::String (q + 1));
            return;
        }
        if (r == 5)
        {
            const auto file = e.proc.saveChain (p);
            e.ctx.status (file.existsAsFile() ? "SAVED CHAIN " + file.getFileNameWithoutExtension() : juce::String ("SAVE FAILED: ") + e.proc.chainFolder().getFullPathName());
            return;
        }
        if (r == 6) { e.proc.chainFolder().createDirectory(); e.proc.chainFolder().startAsProcess(); return; }
        if (r >= 100 && r < 100 + (int) padtools::factoryChains().size())
        {
            keepUndo();
            const auto v = padtools::factoryValues (r - 100);
            padtools::applyChain (kit.pad[(size_t) p], v.data());
            done (juce::String ("CHAIN: ") + padtools::factoryChains()[(size_t) (r - 100)].name);
            return;
        }
        if (r >= 1000 && r - 1000 < files.size())
        {
            keepUndo();
            const auto& file = files[r - 1000];
            done (e.proc.loadChain (file, p) ? "CHAIN: " + file.getFileNameWithoutExtension() : "LOAD FAILED: " + file.getFileName());
        }
    });
}

// v0.38: kuvion vienti MIDInä (ilman dialogia)
juce::File PumEditor::exportMidi()
{
    const auto f = proc.saveMidi();
    ctx.status (f.existsAsFile() ? "SAVED " + f.getFileName() + "  (" + proc.lastMidiInfo + ")" : juce::String ("MIDI SAVE FAILED: ") + proc.midiFolder().getFullPathName());
    return f;
}

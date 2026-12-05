// Käyttöliittymän yhteiset osat: teemat ja paletit, fontit, NEW-merkki, arvojen muotoilu, BarRow (parametririvi), Look.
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

void header (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    g.setColour (pal().colored ? pal().mid : pal().dim);
    g.setFont (mono (13.0f, true));
    g.drawText (t, r.removeFromLeft (r.getWidth()), juce::Justification::bottomLeft);
}
void box (juce::Graphics& g, juce::Rectangle<float> r) { g.setColour (pal().dim); g.drawRect (r, 1.0f); }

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

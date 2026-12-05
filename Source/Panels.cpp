// Ohje (TextPanel), asetukset (SetupPanel) ja F-näppäinpalkki (FKeyBar).
// Jaettu PluginEditor.cpp:stä v0.38.1 (ei toiminnallisia muutoksia).
#include "PluginEditor.h"
#include "LogicView.h"   // LOGIC-MODUULI
#include "SampleView.h"  // SAMPLER-MODUULI
#include "MixView.h"     // MIXER-MODUULI
#include "Uutta.h"      // uusien ominaisuuksien NEW-merkit
#include "Styles.h"      // TYYLI-MODUULI
#include "BinaryData.h"
#include "Presets.h"
#include "ui/Tooltip.h"
#include <complex>

using namespace pum;

namespace ui
{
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
// v0.39 lähtöpisteiden tekstihaku
StartSearch::StartSearch (Ctx& c) : ctx (c)
{
    addAndMakeVisible (ed);
    ed.setFont (mono (16.0f, true));
    ed.setTextToShowWhenEmpty ("type: name, group or type (e.g. 909 open, psy kick, metal)", pal().dim);
    ed.onTextChange = [this] { sel = 0; top = 0; update(); };
    ed.onReturnKey = [this] { pick(); };
    ed.onEscapeKey = [this] { if (onClose) onClose(); };
    ed.addKeyListener (this);
    setWantsKeyboardFocus (false);
}
void StartSearch::open()
{
    ed.setColour (juce::TextEditor::backgroundColourId, pal().bg);
    ed.setColour (juce::TextEditor::textColourId, pal().bright);
    ed.setColour (juce::TextEditor::outlineColourId, pal().mid);
    ed.setColour (juce::TextEditor::focusedOutlineColourId, pal().bright);
    ed.setColour (juce::CaretComponent::caretColourId, pal().bright);
    setVisible (true); toFront (true);
    ed.selectAll(); ed.grabKeyboardFocus();
    update();
}
void StartSearch::resized() { ed.setBounds (10, 30, getWidth() - 20, 24); }
void StartSearch::update()
{
    hits.clear();
    juce::StringArray words; words.addTokens (ed.getText().toLowerCase(), " ", ""); words.removeEmptyStrings();
    const auto& s = pum::starts();
    for (int i = 1; i < (int) s.size(); ++i)
    {
        const auto& st = s[(size_t) i];
        const juce::String hay = (juce::String (st.name) + " " + st.group + " " + pum::categoryName (st.category) + " " + pum::categoryShort (st.category)).toLowerCase();
        bool ok = true;
        for (auto& w : words) if (! hay.contains (w)) { ok = false; break; }
        if (ok) hits.push_back (i);
    }
    // nimen alusta osuvat ensin
    if (words.size() > 0)
        std::stable_sort (hits.begin(), hits.end(), [&] (int a, int b)
        { return juce::String (s[(size_t) a].name).toLowerCase().startsWith (words[0]) > juce::String (s[(size_t) b].name).toLowerCase().startsWith (words[0]); });
    sel = juce::jlimit (0, juce::jmax (0, (int) hits.size() - 1), sel);
    repaint();
}
void StartSearch::pick()
{
    if (! juce::isPositiveAndBelow (sel, (int) hits.size())) return;
    if (onPick) onPick (hits[(size_t) sel]);
    ed.grabKeyboardFocus();
    repaint();
}
bool StartSearch::keyPressed (const juce::KeyPress& k, juce::Component*)
{
    const int rows = rowArea().getHeight() / kRowH;
    auto move = [&] (int d)
    {
        sel = juce::jlimit (0, juce::jmax (0, (int) hits.size() - 1), sel + d);
        if (sel < top) top = sel;
        if (sel >= top + rows) top = sel - rows + 1;
        repaint();
    };
    if (k == juce::KeyPress::downKey) { move (1); return true; }
    if (k == juce::KeyPress::upKey) { move (-1); return true; }
    if (k == juce::KeyPress::pageDownKey) { move (rows); return true; }
    if (k == juce::KeyPress::pageUpKey) { move (-rows); return true; }
    if (k == juce::KeyPress::spaceKey && k.getModifiers().isCtrlDown()) { ctx.proc.hitFromUi (ctx.pad, 1.0f); return true; }
    return false;
}
void StartSearch::paint (juce::Graphics& g)
{
    PalScope ps (2);
    const auto& c = pal();
    g.fillAll (c.bg);
    glowFrame (g, getLocalBounds().toFloat().reduced (0.5f), c.bright, true, 4.0f);
    g.setFont (mono (14.0f, true)); g.setColour (c.bright);
    g.drawText ("FIND STARTING POINT  >  PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2), 10, 6, getWidth() - 20, 18, juce::Justification::centredLeft);
    g.setFont (mono (12.0f)); g.setColour (c.mid);
    g.drawText (juce::String ((int) hits.size()) + " found", 10, 6, getWidth() - 20, 18, juce::Justification::centredRight);
    const auto ra = rowArea();
    const int rows = ra.getHeight() / kRowH;
    const auto& s = pum::starts();
    for (int r = 0; r < rows && top + r < (int) hits.size(); ++r)
    {
        const int i = hits[(size_t) (top + r)];
        const auto row = juce::Rectangle<int> (ra.getX(), ra.getY() + r * kRowH, ra.getWidth(), kRowH);
        const bool on = top + r == sel;
        if (on) { g.setColour (c.bright); g.fillRect (row); }
        g.setColour (on ? c.bg : c.bright); g.setFont (mono (14.0f, on));
        g.drawText (juce::String (s[(size_t) i].name) + (isMeasured && isMeasured (i) ? " *" : ""), row.withTrimmedLeft (6), juce::Justification::centredLeft);
        g.setColour (on ? c.bg : c.mid); g.setFont (mono (12.0f));
        g.drawText (juce::String (pum::categoryShort (s[(size_t) i].category)) + "   " + s[(size_t) i].group, row.withTrimmedRight (6), juce::Justification::centredRight);
    }
    g.setFont (mono (11.0f)); g.setColour (c.dim);
    g.drawText ("up / down = select   enter / click = load (stays open)   ctrl+space = play   esc = close   * = calibrated",
                10, getHeight() - 18, getWidth() - 20, 14, juce::Justification::centredLeft);
    if (newOn (ctx) && pum::uutta::key ("starts.search")) newBadge (g, getLocalBounds().toFloat().reduced (3.0f), false);
}
void StartSearch::mouseDown (const juce::MouseEvent& e)
{
    const auto ra = rowArea();
    if (! ra.contains (e.getPosition())) return;
    const int r = top + (e.y - ra.getY()) / kRowH;
    if (! juce::isPositiveAndBelow (r, (int) hits.size())) return;
    sel = r; pick();
}
void StartSearch::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int rows = rowArea().getHeight() / kRowH;
    top = juce::jlimit (0, juce::jmax (0, (int) hits.size() - rows), top + (w.deltaY < 0 ? 3 : -3));
    repaint();
}
} // namespace ui

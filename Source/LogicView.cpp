// LOGIC-MODUULI: logiikkasekvensserin näkymä. Katso LogicSeq.h ja docs/LOGIIKKA.md.
#include "LogicView.h"
#include "PluginEditor.h"

namespace ui
{
using namespace pum::logic;

static void lhead (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    g.setColour (pal().dim); g.setFont (mono (13.0f, true));
    g.drawText (t, r, juce::Justification::bottomLeft);
}

// ---------------------------------------------------------------------------
void PageTabs::paint (juce::Graphics& g)
{
    PalScope ps (4);
    const auto& c = pal();
    static const char* n[] = { "STEP", "LOGIC" };
    for (int i = 0; i < 2; ++i)
    {
        const auto r = tab (i);
        if (i == page) { g.setColour (c.mid); g.fillRect (r); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (r, 1); g.setColour (c.mid); }
        g.setFont (mono (13.0f, true));
        g.drawText (n[i], r, juce::Justification::centred);
    }
}
void PageTabs::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 2; ++i) if (tab (i).contains (e.getPosition())) { page = i; repaint(); if (onPage) onPage (i); return; }
}

// ---------------------------------------------------------------------------
// asettelu (paikalliset koordinaatit, 964 × 428)
namespace
{
constexpr int rowH = 17, xA = 0, wA = 178, xB = 192, wB = 286, xC = 486;
constexpr int matLabelW = 92, matColW = 48;
// #, A, OP, B, MODE, PAD, VEL, ACCENT, PROB, VEL+-, M (xC:stä)
constexpr int laneX[] = { 0, 22, 84, 130, 192, 242, 280, 320, 378, 418, 456 };
constexpr int laneW[] = { 20, 62, 46, 62, 50, 38, 40, 58, 40, 38, 20 };
constexpr int kLaneCols = 11;
constexpr int slotY = 216, slotW = 32, cfgY = 234;
bool isFrac (int idx)
{
    return (idx >= lLane0 && idx < lLane0 + kLanes * kLaneStride && (idx - lLane0) % kLaneStride == fVel)
        || (idx >= lChance0 && idx < lHum0 + kLanes);
}
constexpr int patX = 74, patCols = 64;
enum Btn { bExamples = 0, bClear, bRandom, bUndo, bCount };
}

LogicView::LogicView (PumProcessor& p) : proc (p) { layout(); }

void LogicView::layout()
{
    cells.clear();
    auto add = [&] (juce::Rectangle<int> r, int idx, int bit, Style s, const char* label = nullptr) { cells.push_back ({ r, idx, bit, s, label }); };
    // A: kello ja sana
    const int topA[] = { lOn, lRate, lLength, lBar, lNoiseBits, lSeed };
    for (int i = 0; i < 6; ++i) add ({ xA, 18 + i * rowH, wA, rowH - 1 }, topA[i], -1, sRow);
    const int wordA[] = { lWordClock, lAdd, lDown, lRotate };
    for (int i = 0; i < 4; ++i) add ({ xA, 142 + i * rowH, wA, rowH - 1 }, wordA[i], -1, sRow);
    for (int b = 0; b < 8; ++b)
    {
        add ({ xA + 54 + (7 - b) * 15, 214, 14, 15 }, lInvert, b, sBit);
        add ({ xA + 54 + (7 - b) * 15, 232, 14, 15 }, lKeep, b, sBit);
    }
    // B: matriisi
    add ({ xB, 18, wB, rowH - 1 }, lInAll, -1, sRow);
    for (int r = 0; r < kRows; ++r)
    {
        add ({ xB, 57 + r * rowH, matLabelW - 4, rowH - 1 }, lRow0 + r, -1, sValue, r == 0 ? "A" : r == 1 ? "B" : "C");
        for (int c = 0; c < kCols; ++c) add ({ xB + matLabelW + c * matColW + 16, 57 + r * rowH + 1, 14, 14 }, lNode0 + r * kCols + c, -1, sBox);
    }
    for (int c = 0; c < kCols; ++c)
    {
        const int x = xB + matLabelW + c * matColW;
        add ({ x, 112, matColW - 4, rowH - 1 }, lOp0 + c, -1, sValue);
        add ({ x, 129, matColW - 4, rowH - 1 }, lDivMode0 + c, -1, sValue);
        add ({ x, 146, matColW - 4, rowH - 1 }, lDiv0 + c, -1, sValue);
        add ({ x + 16, 164, 14, 14 }, lNot0 + c, -1, sBox);
        add ({ x + 16, 181, 14, 14 }, lFree0 + c, -1, sBox);
    }
    // C: kaistat
    for (int k = 0; k < kLanes; ++k)
    {
        const int y = 35 + k * rowH;
        const int f[] = { laneIdx (k, fA), laneIdx (k, fOp), laneIdx (k, fB), laneIdx (k, fEdge), laneIdx (k, fPad), laneIdx (k, fVel), laneIdx (k, fAcc),
                          laneChance (k), laneHum (k) };
        for (int i = 0; i < 9; ++i) add ({ xC + laneX[i + 1], y, laneW[i + 1] - 2, rowH - 1 }, f[i], -1, sValue);
        add ({ xC + laneX[10] + 3, y + 1, 14, 14 }, laneIdx (k, fMute), -1, sBox);
    }
    const int bx[] = { 0, 116, 192, 284 }, bw[] = { 110, 70, 86, 64 };
    for (int b = 0; b < bCount; ++b) add ({ xC + bx[b], 182, bw[b], 18 }, -1, b, sButton);
    // satunnaisuus: mutaatio
    add ({ xC + 354, 182, 66, 18 }, lMutate, -1, sValue, "MUT");
    add ({ xC + 424, 182, 50, 18 }, lMutDepth, -1, sValue, "DEPTH");
    // MIDI-paikat ja niiden asetukset
    for (int k = 0; k < kSlots; ++k) add ({ xB + k * (slotW + 3), slotY, slotW, 16 }, -1, k, sSlot);
    add ({ xB, cfgY, 102, rowH - 1 }, lSlotBase, -1, sValue);
    add ({ xB + 106, cfgY, 74, rowH - 1 }, lSlotMode, -1, sValue);
    add ({ xB + 184, cfgY, 94, rowH - 1 }, lSlotStart, -1, sValue);
}

int LogicView::cellAt (juce::Point<int> p) const
{
    for (int i = 0; i < (int) cells.size(); ++i) if (cells[(size_t) i].r.contains (p)) return i;
    return -1;
}

void LogicView::set (int idx, float v)
{
    const auto d = desc (idx);
    proc.logic.set (idx, juce::jlimit (d.lo, d.hi, v));
    repaint();
}

void LogicView::stepValue (int idx, int delta, bool wrap)
{
    const auto d = desc (idx);
    const float v = get (idx);
    if (isFrac (idx)) { set (idx, v + 0.05f * (float) delta); return; }
    if (idx >= lDiv0 && idx < lDiv0 + kCols && ri (get (lDivMode0 + idx - lDiv0)) == klogic::dBin)
    {
        int n = 1; while (n * 2 <= ri (v)) n *= 2;
        set (idx, (float) juce::jlimit (1, 128, delta > 0 ? n * 2 : std::max (1, n / 2)));
        return;
    }
    const int lo = (int) d.lo, hi = (int) d.hi;
    int n = ri (v) + delta;
    if (wrap && (d.kind == kChoice || d.kind == kToggle)) { const int span = hi - lo + 1; n = lo + (((n - lo) % span) + span) % span; }
    set (idx, (float) juce::jlimit (lo, hi, n));
}

juce::String LogicView::valueText (int idx) const
{
    const auto d = desc (idx);
    const float v = get (idx);
    const int n = ri (v);
    if (idx == lOn) return n ? "ON" : "OFF";
    if (idx == lLength) return n == 0 ? juce::String ("FREE") : juce::String (n);
    if (idx >= lChance0 && idx < lChance0 + kLanes) return juce::String (juce::roundToInt (v * 100.0f)) + "%";
    if (idx >= lHum0 && idx < lHum0 + kLanes) return v < 0.005f ? juce::String ("--") : juce::String::fromUTF8 ("±") + juce::String (juce::roundToInt (v * 100.0f));
    if (idx == lMutate) { static const char* m[] = { "OFF", "1B", "2B", "4B", "8B" }; return m[juce::jlimit (0, 4, n)]; }
    if (idx == lSlotBase) return juce::String ("NOTE ") + noteName (n) + "-" + noteName (n + kSlots - 1);
    if (idx >= lDiv0 && idx < lDiv0 + kCols)
    {
        if (ri (get (lDivMode0 + idx - lDiv0)) == klogic::dBin) { int b = 1; while (b * 2 <= juce::jlimit (1, 128, n)) b *= 2; return "/" + juce::String (b); }
        return "/" + juce::String (juce::jlimit (1, 16, n));
    }
    if (idx >= lLane0 && idx < lLane0 + kLanes * kLaneStride)
    {
        const int f = (idx - lLane0) % kLaneStride;
        if (f == fPad) return "P" + juce::String (n + 1).paddedLeft ('0', 2);
        if (f == fVel) return juce::String (juce::roundToInt (v * 100.0f)) + "%";
        if ((f == fA || f == fB || f == fAcc) && n == klogic::sOff) return "--";
    }
    if (d.kind == kChoice && d.choices) return d.choices[juce::jlimit ((int) d.lo, (int) d.hi, n)];
    return juce::String (n);
}

void LogicView::paint (juce::Graphics& g)
{
    PalScope ps (4);
    const auto& c = pal();
    const bool on = get (lOn) > 0.5f;
    lhead (g, { xA, 0, wA, 16 }, "CLOCK");
    lhead (g, { xA, 124, wA, 16 }, "WORD");
    lhead (g, { xB, 0, wB, 16 }, "MATRIX");
    lhead (g, { xC, 0, 300, 16 }, "OUTPUTS");
    lhead (g, { xB, 198, wB, 16 }, "MIDI SLOTS");
    g.setFont (mono (12.5f));
    g.setColour (c.mid);
    g.drawText ("INVERT", xA, 214, 52, 15, juce::Justification::centredLeft);
    g.drawText ("KEEP", xA, 232, 52, 15, juce::Justification::centredLeft);
    // matriisin otsikot ja rivinimet
    for (int col = 0; col < kCols; ++col)
        g.drawText ("COL " + juce::String (col + 1), xB + matLabelW + col * matColW, 40, matColW - 4, 16, juce::Justification::centred);
    g.drawText ("ROWS", xB, 40, matLabelW, 16, juce::Justification::centredLeft);
    const char* rl[] = { "OP", "MODE", "DIV", "NOT", "FREE" };
    for (int i = 0; i < 5; ++i) g.drawText (rl[i], xB, 112 + i * rowH, matLabelW - 6, rowH, juce::Justification::centredLeft);
    // kaistojen otsikot
    const char* lh[] = { "#", "A", "OP", "B", "MODE", "PAD", "VEL", "ACCENT", "PROB", "VEL+-", "M" };
    g.setColour (c.dim);
    for (int i = 0; i < kLaneCols; ++i) g.drawText (lh[i], xC + laneX[i], 18, laneW[i], 16, juce::Justification::centredLeft);
    g.setColour (c.mid);
    for (int k = 0; k < kLanes; ++k) g.drawText (juce::String (k + 1), xC + laneX[0], 35 + k * rowH, laneW[0], rowH, juce::Justification::centredLeft);

    // solut
    static const char* bn[] = { "EXAMPLES", "CLEAR", "RANDOM", "UNDO" };
    for (int i = 0; i < (int) cells.size(); ++i)
    {
        const auto& cl = cells[(size_t) i];
        const bool hot = i == hover || i == dragCell;
        const auto r = cl.r.toFloat();
        switch (cl.style)
        {
            case sRow:
            {
                if (hot) { g.setColour (c.dim.withAlpha (0.4f)); g.fillRect (r); }
                g.setFont (mono (13.0f)); g.setColour (c.mid);
                g.drawText (desc (cl.idx).name, cl.r.reduced (4, 0), juce::Justification::centredLeft);
                g.setColour (cl.idx == lOn && on ? c.bright : c.bright.withAlpha (0.9f));
                g.drawText (valueText (cl.idx), cl.r.reduced (4, 0), juce::Justification::centredRight);
                break;
            }
            case sValue:
            {
                g.setColour (c.dim.withAlpha (hot ? 0.55f : 0.25f)); g.fillRect (r);
                g.setFont (mono (12.5f));
                juce::String t = valueText (cl.idx);
                if (cl.label != nullptr) t = juce::String (cl.label) + " " + t;
                const bool off = t == "--";
                g.setColour (off ? c.dim : c.bright);
                g.drawText (t, cl.r.reduced (3, 0), juce::Justification::centredLeft);
                break;
            }
            case sBox:
            {
                const bool v = get (cl.idx) > 0.5f;
                g.setColour (hot ? c.mid : c.dim); g.drawRect (r, 1.0f);
                if (v) { g.setColour (c.bright); g.fillRect (r.reduced (3.0f)); }
                break;
            }
            case sBit:
            {
                const bool v = (ri (get (cl.idx)) >> cl.bit) & 1;
                g.setColour (hot ? c.mid : c.dim); g.drawRect (r, 1.0f);
                if (v) { g.setColour (c.mid); g.fillRect (r.reduced (2.0f)); }
                g.setColour (v ? c.bg : c.dim); g.setFont (mono (11.0f));
                g.drawText (juce::String (cl.bit), cl.r, juce::Justification::centred);
                break;
            }
            case sSlot:
            {
                const bool used = proc.logicSlotUsed[(size_t) cl.bit].load(), playing = proc.logicSlotUi.load() == cl.bit;
                if (playing) { g.setColour (c.bright); g.fillRect (r); }
                else if (used) { g.setColour (c.mid.withAlpha (hot ? 0.8f : 0.55f)); g.fillRect (r); }
                else { g.setColour (hot ? c.mid : c.dim); g.drawRect (r, 1.0f); }
                g.setColour (playing || used ? c.bg : c.dim); g.setFont (mono (12.0f, true));
                g.drawText (juce::String (cl.bit + 1), cl.r, juce::Justification::centred);
                break;
            }
            case sButton:
            {
                g.setColour (hot ? c.mid : c.dim); g.drawRect (r, 1.0f);
                g.setColour (hot ? c.bright : c.mid); g.setFont (mono (13.0f, true));
                g.drawText (juce::String (bn[cl.bit]) + (cl.bit == bExamples ? " v" : ""), cl.r, juce::Justification::centred);
                break;
            }
        }
    }
    // selitys: esimerkki tai vihje
    {
        juce::String t = exampleShown >= 0 && exampleShown < (int) examples().size()
                           ? juce::String (examples()[(size_t) exampleShown].name) + ": " + juce::String::fromUTF8 (examples()[(size_t) exampleShown].text)
                           : juce::String::fromUTF8 (on ? "Klikkaa = seuraava, oikea klikkaus = edellinen, veto = nopeasti. Kuvio alla päivittyy heti."
                                                        : "LOGIC on pois päältä: kytke se päälle (vasen ylärivi) ja soita F9:llä.");
        g.setColour (c.mid); g.setFont (mono (12.5f));
        g.drawFittedText (t, xC, 205, getWidth() - xC - 4, 42, juce::Justification::topLeft, 3, 1.0f);
    }
    paintPattern (g);
}

void LogicView::paintPattern (juce::Graphics& g)
{
    const auto& c = pal();
    const auto pa = patternArea();
    const auto prm = toParams (proc.logic.snap());
    const long j = proc.logicStepUi.load();
    const int L = prm.length;
    int page = 0; long pos = -1;
    if (j >= 0)
    {
        pos = L > 0 ? j % L : j % 4096;
        page = (int) (pos / patCols);
    }
    const int count = page * patCols + patCols;
    std::vector<klogic::StepInfo> st ((size_t) count);
    klogic::Machine::preview (prm, st.data(), count);
    const int s0 = page * patCols;

    const float cw = std::floor ((float) (pa.getWidth() - patX - 2) / (float) patCols);
    const int y0 = pa.getY() + 14;
    const int laneH = 11, colH = 7, bitH = 4;
    const int yCols = y0 + kLanes * laneH + 5, yBits = yCols + kCols * colH + 4;
    const int yEnd = yBits + 8 * bitH;
    auto xs = [&] (int s) { return (float) patX + (float) s * cw; };
    // ruudukko: tahdit, iskut, jakson raja, soittokohta
    for (int s = 0; s < patCols; ++s)
    {
        const int abs = s0 + s;
        const bool cycle = L > 0 && abs > 0 && abs % L == 0;
        const bool now = pos >= 0 && (L > 0 ? (abs % L) == pos : abs == pos);
        if (now) { g.setColour (c.dim.withAlpha (0.55f)); g.fillRect (juce::Rectangle<float> (xs (s), (float) y0, cw, (float) (yEnd - y0))); }
        if (abs % 4 == 0) { g.setColour (c.dim.withAlpha (abs % 16 == 0 ? 0.5f : 0.22f)); g.drawVerticalLine ((int) xs (s), (float) y0, (float) yEnd); }
        if (cycle) { g.setColour (c.mid); g.drawVerticalLine ((int) xs (s), (float) y0 - 4, (float) yEnd); }
        if (abs % 8 == 0) { g.setColour (c.dim); g.setFont (mono (11.0f)); g.drawText (juce::String (abs + 1), (int) xs (s) + 2, pa.getY(), 40, 12, juce::Justification::left); }
    }
    g.setFont (mono (11.5f));
    // kaistat
    for (int k = 0; k < kLanes; ++k)
    {
        const int y = y0 + k * laneH;
        const bool used = prm.lane[k].a != klogic::sOff, mute = prm.lane[k].mute;
        g.setColour (! used ? c.dim.withAlpha (0.5f) : mute ? c.dim : c.mid);
        g.drawText (juce::String (k + 1) + " " + (used ? "P" + juce::String (ri (get (laneIdx (k, fPad))) + 1).paddedLeft ('0', 2) : juce::String ("--")) + (mute ? " M" : ""),
                    2, y, patX - 6, laneH, juce::Justification::centredLeft);
        for (int s = 0; s < patCols; ++s)
        {
            const auto& o = st[(size_t) (s0 + s)];
            const auto r = juce::Rectangle<float> (xs (s) + 1.0f, (float) y + 1.0f, cw - 2.0f, (float) laneH - 2.0f);
            if ((o.trig >> k) & 1u) { g.setColour (mute ? c.dim : ((o.accent >> k) & 1u) ? c.bright : c.mid); g.fillRect ((o.accent >> k) & 1u ? r : r.reduced (1.5f, 1.5f)); }
        }
    }
    // sarakkeet ja sanan bitit
    g.setColour (c.dim);
    g.drawText ("COL 1-4", 2, yCols, patX - 6, kCols * colH, juce::Justification::centredLeft);
    g.drawText ("BIT 0-7", 2, yBits, patX - 6, 8 * bitH, juce::Justification::centredLeft);
    for (int s = 0; s < patCols; ++s)
    {
        const auto& o = st[(size_t) (s0 + s)];
        for (int col = 0; col < kCols; ++col)
            if ((o.cols >> col) & 1u) { g.setColour (c.mid.withAlpha (0.8f)); g.fillRect (juce::Rectangle<float> (xs (s), (float) (yCols + col * colH + 1), cw, (float) colH - 2.0f)); }
        for (int b = 0; b < 8; ++b)
            if ((o.word >> b) & 1u) { g.setColour (c.dim.withAlpha (0.9f)); g.fillRect (juce::Rectangle<float> (xs (s), (float) (yBits + b * bitH), cw, (float) bitH - 1.0f)); }
    }
}

void LogicView::poll()
{
    const long j = proc.logicStepUi.load();
    if (j != shownStep) { shownStep = j; repaint (patternArea()); }
    const int sl = proc.logicSlotUi.load();
    if (sl != shownSlot) { shownSlot = sl; repaint (xB, slotY, wB, 16); }
}

void LogicView::mouseMove (const juce::MouseEvent& e)
{
    const int h = cellAt (e.getPosition());
    if (h != hover)
    {
        hover = h;
        juce::String tip;
        if (h >= 0)
        {
            const auto& cl = cells[(size_t) h];
            if (cl.style == sSlot)
                tip = juce::String::fromUTF8 ("MIDI-paikka ") + juce::String (cl.bit + 1) + " (" + noteName (ri (get (lSlotBase)) + cl.bit) + juce::String::fromUTF8 ("): klikkaus = lataa editoriin, "
                      "shift- tai oikea klikkaus = tallenna nykyinen logiikka tähän, ctrl-klikkaus = tyhjennä. Isännän nuotti soittaa paikan kaiken muun rinnalla.");
            else if (cl.style == sButton)
            {
                static const char* bt[] = { "Valmiita esimerkkejä. Kaistat soittavat oletuskitin rumpuja: 1 = 909 KICK (P09), 2 = 909 CLAP (P02), 3 = suljettu hatti (P13), 4 = avoin hatti (P14).", "Tyhjennä logiikka (kaistat säilyvät).",
                                            "Satunnainen logiikka: matriisi, jakajat ja laskuri arvotaan, kaistat säilyvät.", "Palauta tila ennen viimeisintä EXAMPLES-, CLEAR- tai RANDOM-painallusta." };
                tip = juce::String::fromUTF8 (bt[cl.bit]);
            }
            else tip = juce::String::fromUTF8 (desc (cl.idx).help);
        }
        else if (patternArea().contains (e.getPosition()) && e.x < patX) tip = juce::String::fromUTF8 ("Klikkaa kaistan nimeä: hiljennä tai palauta.");
        setTooltip (tip);
        repaint();
    }
}

void LogicView::mouseDown (const juce::MouseEvent& e)
{
    dragged = false; dragCell = -1;
    // kaistan nimi kuviossa: mute
    if (patternArea().contains (e.getPosition()) && e.x < patX)
    {
        const int k = (e.y - (patternArea().getY() + 14)) / 11;
        if (juce::isPositiveAndBelow (k, kLanes)) set (laneIdx (k, fMute), get (laneIdx (k, fMute)) > 0.5f ? 0.0f : 1.0f);
        return;
    }
    const int h = cellAt (e.getPosition());
    if (h < 0) return;
    const auto& cl = cells[(size_t) h];
    if (cl.style == sButton) { button (cl.bit); return; }
    if (cl.style == sSlot)
    {
        const int k = cl.bit;
        if (e.mods.isCommandDown()) { proc.logicSlotUsed[(size_t) k].store (false); if (status) status ("LOGIC SLOT " + juce::String (k + 1) + " CLEARED"); }
        else if (e.mods.isPopupMenu() || e.mods.isShiftDown()) { proc.storeLogicSlot (k); if (status) status ("LOGIC STORED TO SLOT " + juce::String (k + 1) + " (" + noteName (ri (get (lSlotBase)) + k) + ")"); }
        else if (proc.logicSlotUsed[(size_t) k].load()) { proc.recallLogicSlot (k); exampleShown = -1; if (status) status ("LOGIC SLOT " + juce::String (k + 1) + " LOADED"); }
        else if (status) status ("SLOT " + juce::String (k + 1) + " IS EMPTY: shift-click stores the current logic");
        repaint();
        return;
    }
    if (cl.style == sBox) { set (cl.idx, get (cl.idx) > 0.5f ? 0.0f : 1.0f); return; }
    if (cl.style == sBit) { set (cl.idx, (float) (ri (get (cl.idx)) ^ (1 << cl.bit))); return; }
    dragCell = h; dragStart = e.y; dragValue = get (cl.idx);
}

void LogicView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragCell < 0) return;
    const int dy = dragStart - e.y;
    if (std::abs (dy) < 4 && ! dragged) return;
    dragged = true;
    const int idx = cells[(size_t) dragCell].idx;
    const auto d = desc (idx);
    if (isFrac (idx)) { set (idx, dragValue + (float) dy * 0.01f); return; }
    if (idx >= lDiv0 && idx < lDiv0 + kCols && ri (get (lDivMode0 + idx - lDiv0)) == klogic::dBin)
    {
        set (idx, juce::jlimit (1.0f, 128.0f, dragValue * std::exp2 ((float) (dy / 12))));
        return;
    }
    const float span = d.hi - d.lo;
    const float pps = span > 40 ? 2.0f : 8.0f;
    set (idx, (float) juce::roundToInt (dragValue + (float) dy / pps));
}

void LogicView::mouseUp (const juce::MouseEvent& e)
{
    if (dragCell >= 0 && ! dragged)
    {
        const int idx = cells[(size_t) dragCell].idx;
        stepValue (idx, e.mods.isPopupMenu() || e.mods.isShiftDown() ? -1 : 1, true);
    }
    dragCell = -1; dragged = false;
    repaint();
}

void LogicView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int h = cellAt (e.getPosition());
    if (h < 0) return;
    const auto& cl = cells[(size_t) h];
    if (cl.style == sRow || cl.style == sValue) set (cl.idx, desc (cl.idx).def);
}

void LogicView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int h = cellAt (e.getPosition());
    if (h < 0 || w.deltaY == 0.0f) return;
    const auto& cl = cells[(size_t) h];
    if (cl.style == sRow || cl.style == sValue) stepValue (cl.idx, w.deltaY > 0 ? 1 : -1, false);
}

void LogicView::button (int which)
{
    static Snap undo; static bool hasUndo = false;
    auto keep = [&] { undo = proc.logic.snap(); hasUndo = true; };
    if (which == bExamples)
    {
        juce::PopupMenu m;
        const auto& ex = examples();
        for (int i = 0; i < (int) ex.size(); ++i) m.addItem (i + 1, ex[(size_t) i].name);
        juce::Component::SafePointer<LogicView> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> (xC, 182, 110, 18))),
                         [sp, keep] (int r) mutable
                         {
                             if (sp == nullptr || r <= 0) return;
                             keep();
                             auto ex = makeExample (r - 1);
                             for (int i : { lSlotBase, lSlotMode, lSlotStart }) ex[(size_t) i] = sp->get (i);   // paikkojen asetukset säilyvät
                             sp->proc.logic.load (ex);
                             sp->exampleShown = r - 1;
                             sp->repaint();
                             if (sp->status) sp->status ("LOGIC EXAMPLE: " + juce::String (examples()[(size_t) (r - 1)].name));
                         });
        return;
    }
    if (which == bUndo)
    {
        if (! hasUndo) { if (status) status ("NOTHING TO UNDO"); return; }
        const auto cur = proc.logic.snap();
        proc.logic.load (undo); undo = cur;
        exampleShown = -1; repaint();
        if (status) status ("LOGIC: UNDO");
        return;
    }
    keep();
    auto s = proc.logic.snap();
    const auto def = defaults();
    // logiikka (kello, sana, matriisi) oletuksiin; kaistat ja päälle/pois säilyvät
    for (int i = lRate; i < lLane0; ++i) s[(size_t) i] = def[(size_t) i];
    if (which == bRandom)
    {
        juce::Random rnd;
        s[lAdd] = (float) (1 + rnd.nextInt (15));
        s[lRotate] = rnd.nextFloat() < 0.4f ? (float) rnd.nextInt (8) : 0.0f;
        s[lNoiseBits] = (float) (4 + rnd.nextInt (8));
        s[lSeed] = (float) (1 + rnd.nextInt (999));
        if (rnd.nextFloat() < 0.3f) s[lWordClock] = (float) (klogic::sCol1 + rnd.nextInt (4));
        for (int r = 0; r < kRows; ++r)
        {
            const float p = rnd.nextFloat();
            s[(size_t) (lRow0 + r)] = (float) (p < 0.7f ? klogic::sCol1 + rnd.nextInt (4) : p < 0.9f ? klogic::sBit0 + rnd.nextInt (8) : klogic::sNoise);
            for (int c = 0; c < kCols; ++c) s[(size_t) (lNode0 + r * kCols + c)] = rnd.nextFloat() < 0.3f ? 1.0f : 0.0f;
        }
        for (int c = 0; c < kCols; ++c)
        {
            s[(size_t) (lOp0 + c)] = (float) rnd.nextInt (3);
            const int m = rnd.nextInt (3);
            s[(size_t) (lDivMode0 + c)] = (float) m;
            s[(size_t) (lDiv0 + c)] = m == klogic::dBin ? (float) (1 << rnd.nextInt (5)) : (float) (2 + rnd.nextInt (6));
            s[(size_t) (lNot0 + c)] = rnd.nextFloat() < 0.2f ? 1.0f : 0.0f;
        }
        if (rnd.nextFloat() < 0.5f) s[lLength] = (float) (16 * (1 + rnd.nextInt (4)));
    }
    proc.logic.load (s);
    exampleShown = -1;
    repaint();
    if (status) status (which == bRandom ? "LOGIC: RANDOM (lanes kept, UNDO restores)" : "LOGIC: CLEARED (lanes kept, UNDO restores)");
}
} // namespace ui

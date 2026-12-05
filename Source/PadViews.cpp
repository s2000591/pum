// Vasen sarake: padiruudukko (PadGrid), kerroslista (LayerList) ja padin snapshotit (SnapStrip).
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
} // namespace ui

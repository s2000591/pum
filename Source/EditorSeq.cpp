// PumEditor, sekvensserin osat: BREAK-generaattori, DNB-äänet, kumoa, SAVE LOOP ja MIDI-vienti.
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

// v0.38: kuvion vienti MIDInä (ilman dialogia)
juce::File PumEditor::exportMidi()
{
    const auto f = proc.saveMidi();
    ctx.status (f.existsAsFile() ? "SAVED " + f.getFileName() + "  (" + proc.lastMidiInfo + ")" : juce::String ("MIDI SAVE FAILED: ") + proc.midiFolder().getFullPathName());
    return f;
}

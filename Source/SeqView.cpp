// Askelsekvensserin ruudukko (SeqView) ja askelpaneeli (StepPanel).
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
} // namespace ui

// Verhoeditori ja generaattorikohtaiset kuvat (EnvEditor).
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
} // namespace ui

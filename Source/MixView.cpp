// MIXER-MODUULI: EQ-käyrä. Katso MixView.h.
#include "MixView.h"
#include "Mixer.h"
#include "Uutta.h"

namespace ui
{
using namespace pum;

float EqGraph::get (int idx) const { return ctx.proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].load(); }
void EqGraph::set (int idx, float v) { ctx.proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].store (v); if (changed) changed(); repaint(); }

float EqGraph::xOf (double hz) const
{
    const auto r = plot();
    return r.getX() + r.getWidth() * (float) (std::log (std::clamp (hz, 20.0, 20000.0) / 20.0) / std::log (1000.0));
}
double EqGraph::hzOf (float x) const
{
    const auto r = plot();
    return 20.0 * std::pow (1000.0, std::clamp ((double) (x - r.getX()) / r.getWidth(), 0.0, 1.0));
}
float EqGraph::yOf (double db) const { const auto r = plot(); return r.getCentreY() - (float) (db / kMaxDb) * r.getHeight() * 0.5f; }
double EqGraph::dbOf (float y) const { const auto r = plot(); return std::clamp ((double) (r.getCentreY() - y) / (r.getHeight() * 0.5) * kMaxDb, -kMaxDb, kMaxDb); }

juce::Point<float> EqGraph::point (int b) const
{
    const int t = (int) std::lround (get (pEq (b, eqT)));
    const bool cut = t == kfx::eqLowCut || t == kfx::eqHighCut;
    return { xOf (get (pEq (b, eqF))), yOf (cut ? 0.0 : get (pEq (b, eqG))) };
}
int EqGraph::hitBand (juce::Point<float> p) const
{
    int best = -1; float bd = 14.0f;
    for (int b = 0; b < 3; ++b)
    {
        if ((int) std::lround (get (pEq (b, eqT))) == kfx::eqOff) continue;
        const float d = point (b).getDistanceFrom (p);
        if (d < bd) { bd = d; best = b; }
    }
    return best;
}

void EqGraph::paint (juce::Graphics& g)
{
    PalScope ps (areaForX (getX()));
    const auto& c = pal();
    const auto r = plot();
    g.setColour (c.dim.withAlpha (0.5f)); g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.0f);
    g.setFont (mono (12.0f));
    // ruudukko
    for (double hz : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const float x = xOf (hz);
        g.setColour (c.dim.withAlpha (0.35f)); g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        if (hz == 100.0 || hz == 1000.0 || hz == 10000.0)
        { g.setColour (c.dim); g.drawText (hz >= 1000 ? juce::String ((int) (hz / 1000)) + "k" : juce::String ((int) hz), (int) x - 20, (int) r.getBottom(), 40, 12, juce::Justification::centred); }
    }
    for (double db : { -12.0, -6.0, 0.0, 6.0, 12.0 })
    {
        g.setColour (c.dim.withAlpha (db == 0.0 ? 0.7f : 0.3f)); g.drawHorizontalLine ((int) yOf (db), r.getX(), r.getRight());
        if (db != 0.0) { g.setColour (c.dim); g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), (int) r.getX() + 2, (int) yOf (db) - 12, 30, 12, juce::Justification::left); }
    }
    // vaste samoista kertoimista kuin ääni
    kfx::ParamEq eq; eq.prepare (ctx.proc.currentSampleRate() > 0 ? ctx.proc.currentSampleRate() : 48000.0);
    float p[kPadFloats]; for (int i = 0; i < kPadFloats; ++i) p[i] = get (i);
    for (int b = 0; b < 3; ++b) eq.set (b, eqBandFrom (p, b));
    juce::Path path; juce::Path fill;
    for (int i = 0; i <= (int) r.getWidth(); i += 2)
    {
        const float x = r.getX() + (float) i;
        const float y = juce::jlimit (r.getY(), r.getBottom(), yOf (eq.magnitudeDb (hzOf (x))));
        if (i == 0) { path.startNewSubPath (x, y); fill.startNewSubPath (x, yOf (0.0)); }
        path.lineTo (x, y); fill.lineTo (x, y);
    }
    fill.lineTo (r.getRight(), yOf (0.0)); fill.closeSubPath();
    g.setColour (c.mid.withAlpha (0.18f)); g.fillPath (fill);
    g.setColour (c.bright); g.strokePath (path, juce::PathStrokeType (1.6f));
    // pisteet
    for (int b = 0; b < 3; ++b)
    {
        const int t = (int) std::lround (get (pEq (b, eqT)));
        if (t == kfx::eqOff) continue;
        const auto pt = point (b);
        g.setColour (drag == b ? c.bright : c.mid); g.fillEllipse (pt.x - 6, pt.y - 6, 12, 12);
        g.setColour (c.bg); g.setFont (mono (11.0f, true));
        g.drawText (juce::String (b + 1), (int) pt.x - 6, (int) pt.y - 6, 12, 12, juce::Justification::centred);
    }
    g.setColour (c.mid); g.setFont (mono (12.5f, true));
    g.drawText ("PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + " EQ", 8, 2, 200, 14, juce::Justification::left);
    if (drag >= 0)
    {
        g.setColour (c.bright); g.setFont (mono (12.5f));
        const double hz = get (pEq (drag, eqF));
        g.drawText (juce::String (kfx::eqTypeName ((int) std::lround (get (pEq (drag, eqT))))) + "  "
                    + (hz >= 1000 ? juce::String (hz / 1000.0, 2) + " kHz" : juce::String (hz, 0) + " Hz") + "  "
                    + juce::String (get (pEq (drag, eqG)), 1) + " dB  Q " + juce::String (get (pEq (drag, eqQ)), 2),
                    getWidth() - 330, 2, 322, 14, juce::Justification::right);
    }
}

void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    drag = hitBand (e.position);
    if (e.mods.isPopupMenu())
    {
        const int b = drag >= 0 ? drag : [&] { int best = 0; float bd = 1e9f; for (int k = 0; k < 3; ++k) { const float d = std::abs (point (k).x - e.position.x); if (d < bd) { bd = d; best = k; } } return best; }();
        drag = -1;
        juce::PopupMenu m;
        for (int t = 0; t < kfx::eqCount; ++t) m.addItem (t + 1, kfx::eqTypeName (t), true, (int) std::lround (get (pEq (b, eqT))) == t);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, b] (int r) { if (r > 0) set (pEq (b, eqT), (float) (r - 1)); });
        return;
    }
    repaint();
}
void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (drag < 0) return;
    const bool fine = e.mods.isShiftDown();
    const auto pt = point (drag);
    const float tx = fine ? pt.x + (e.position.x - pt.x) * 0.2f : e.position.x;
    const float ty = fine ? pt.y + (e.position.y - pt.y) * 0.2f : e.position.y;
    set (pEq (drag, eqF), (float) hzOf (tx));
    const int t = (int) std::lround (get (pEq (drag, eqT)));
    if (t != kfx::eqLowCut && t != kfx::eqHighCut) set (pEq (drag, eqG), (float) (std::round (dbOf (ty) * 10.0) / 10.0));
}
void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int b = hitBand (e.position);
    if (b >= 0) set (pEq (b, eqG), 0.0f);
}
void EqGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int b = hitBand (e.position);
    if (b < 0) return;
    const float q = get (pEq (b, eqQ)) * std::pow (1.25f, w.deltaY > 0 ? 1.0f : -1.0f);
    set (pEq (b, eqQ), juce::jlimit (0.1f, 10.0f, q));
}
} // namespace ui

// ---------------------------------------------------------------------------
// MIXER-MODUULI: perinteinen mikserinäkymä. Katso MixView.h.
namespace ui
{
using namespace pum;

namespace
{
struct QDef { int idx; const char* label; };
// pikasäätimet generaattorin mukaan (kiinteät, ks. docs/PALAUTE.md kohta 6)
const std::vector<QDef>& quickFor (int gen)
{
    static const std::vector<QDef> clap { { iTone, "TONE" }, { iClapTilt, "TILT" }, { iBodyHz, "BODY" }, { iTailLevel, "TAIL" }, { iTailLen, "T LEN" } };
    static const std::vector<QDef> hat { { iHatTune, "TUNE" }, { iHatDecay, "DECAY" }, { iHatTone, "TONE" }, { iHatTilt, "TILT" } };
    static const std::vector<QDef> kick { { iKTune, "TUNE" }, { iKDecay, "DECAY" }, { iKPitch, "PITCH" }, { iKClick, "CLICK" } };
    static const std::vector<QDef> snare { { iSnTune, "TUNE" }, { iSnSnap, "SNAP" }, { iSnWire, "WIRES" }, { iSnWireDecay, "W DEC" } };
    static const std::vector<QDef> smp { { iSmTune, "PITCH" }, { iSmStart, "START" }, { iSmDecay, "DECAY" } };
    static const std::vector<QDef> perc { { iPcTune, "TUNE" }, { iPcDecay, "DECAY" }, { iPcTone, "TONE" } };
    static const std::vector<QDef> none;
    switch (gen)
    {
        case gClap: return clap; case gHat: return hat; case gKick: return kick;
        case gSnare: return snare; case gSample: return smp; case gPerc: return perc;
        default: return none;
    }
}
const QDef kRevQ[] { { mRevType, "TYPE" }, { mRevSize, "SIZE" }, { mRevDecay, "DECAY" }, { mRevTone, "TONE" } };
const QDef kDlyQ[] { { mDlyTime, "TIME" }, { mDlyFb, "FDBK" }, { mDlyTone, "TONE" }, { mDlyMode, "MODE" } };
const QDef kMstQ[] { { mCompThr, "C THR" }, { mCompRatio, "C RAT" }, { mLimit, "LIMIT" }, { mPhRot, "PH ROT" } };
const Desc& mixDesc (int idx)
{
    static const Desc d[] {
        { mRevType, "REVERB", "TYPE", 0, 2, 0, 0, uChoice, 0, 0, revTypeNames(), 3, "Kaiun tyyppi: ROOM, PLATE, HALL." },
        { mRevSize, "REVERB", "SIZE", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Tilan koko." },
        { mRevDecay, "REVERB", "DECAY", 0.1f, 10, 1.2f, 1.5f, uSec, 0.4f, 3, nullptr, 0, "Jälkikaiunta-aika." },
        { mRevTone, "REVERB", "TONE", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Tumma - kirkas." },
        { mRevLevel, "REVERB", "LEVEL", -60, 6, 0, -12, uDb, -12, 0, nullptr, 0, "Kaikuväylän paluutaso (-60 = pois)." },
        { mDlyTime, "DELAY", "TIME", 0, (float) kDlyTimes - 1, 5, 0, uChoice, 0, 0, dlyTimeNames(), kDlyTimes, "Viive nuottiarvona." },
        { mDlyFb, "DELAY", "FEEDBACK", 0, 1, 0.35f, 0, uPct, 0.1f, 0.6f, nullptr, 0, "Toistojen määrä." },
        { mDlyTone, "DELAY", "TONE", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Toistojen suodatus: tumma - kirkas." },
        { mDlyMode, "DELAY", "MODE", 0, 2, 1, 0, uChoice, 0, 0, dlyModeNames(), 3, "STEREO, PING-PONG tai CROSS." },
        { mDlyLevel, "DELAY", "LEVEL", -60, 6, 0, -12, uDb, -12, 0, nullptr, 0, "Viiveväylän paluutaso (-60 = pois)." },
        { mCompThr, "MASTER COMP", "THRESHOLD", -48, 0, -18, -12, uDb, -30, -6, nullptr, 0, "Masterin kompressorin kynnys (malli ja muut F12 CHAIN -sivulla)." },
        { mCompRatio, "MASTER COMP", "RATIO", 1, 20, 1, 4, uPlain, 1, 8, nullptr, 0, "Masterin kompressorin suhde (1 = pois)." },
        { mLimit, "LIMITER", "DRIVE", 0, 18, 0, 0, uDb, 0, 6, nullptr, 0, "Limitteri: tulon vahvistus kattoon -0,3 dBFS (0 = pois)." },
        { mPhRot, "MASTER PHASE", "ROTATE", 0, 360, 0, 90, uDeg, 0, 360, nullptr, 0, "Masterin vaihekierto (BAND-taajuuden alapuoli, F12 CHAIN)." },
        { mRevScSrc, "REVERB", "SC SRC", 0, 16, 0, 0, uChoice, 0, 0, scSrcNames(), 17, "Kaikuväylän paluun sidechain (v0.39): paluu vaimenee aina, kun valittu padi (esim. kick) iskee; verho on sama kuin padeilla (F12 CHAIN: SC HOLD, SC RELEASE, SC SHAPE). Kaiku hengittää kickin tahdissa eikä puuroudu iskujen päälle." },
        { mRevScDepth, "REVERB", "SC DEPTH", 1, 30, 12, 0, uDb, 3, 18, nullptr, 0, "Kaikuväylän sidechain-vaimennuksen syvyys." },
        { mDlyScSrc, "DELAY", "SC SRC", 0, 16, 0, 0, uChoice, 0, 0, scSrcNames(), 17, "Viiveväylän paluun sidechain (v0.39): toistot vaimenevat valitun padin iskuista (klassinen ducking delay: toistot kuuluvat iskujen väleissä)." },
        { mDlyScDepth, "DELAY", "SC DEPTH", 1, 30, 12, 0, uDb, 3, 18, nullptr, 0, "Viiveväylän sidechain-vaimennuksen syvyys." },
    };
    for (auto& x : d) if (x.idx == idx) return x;
    return d[0];
}
const Desc kPadLevel { pLevel, "PAD", "LEVEL", -36, 6, 0, 0, uDb, -12, 0, nullptr, 0, "Padin taso (iskuhetkellä: muutos kuuluu seuraavasta iskusta)." };
const Desc kPadPan { pPan, "PAD", "PAN", -1, 1, 0, 0, uPlain, -0.5f, 0.5f, nullptr, 0, "Padin panorointi." };
const Desc kSendRev { pSendRev, "SENDS", "REVERB", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Lähetys kaikuväylälle (ketjun jälkeen)." };
const Desc kSendDly { pSendDly, "SENDS", "DELAY", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Lähetys viiveväylälle (ketjun jälkeen)." };
const Desc kVolume { 0, "MASTER", "VOLUME", -30, 6, -6, 0, uDb, -18, 0, nullptr, 0, "Päävoimakkuus (ei vaikuta tallennettuihin WAVeihin)." };
constexpr float kMeterLo = -48.0f, kMeterHi = 6.0f;
juce::String compact (const Desc& d, float v)
{
    if (d.unit == uNote) return formatValue (d, v).upToFirstOccurrenceOf (" ", false, false).substring (0, 6);   // sävelen nimi
    auto s = formatValue (d, v).removeCharacters (" ");
    if (s.length() > 7) s = s.upToFirstOccurrenceOf ("Hz", false, false).upToFirstOccurrenceOf ("dB", false, false);
    return s.substring (0, 8);
}
float toDb (float a) { return a > 1e-6f ? 20.0f * std::log10 (a) : -100.0f; }
} // namespace

juce::Rectangle<int> MixerView::stripRect (int s) const
{
    const int h = getHeight() - 20;   // alin rivi: ohjeteksti
    // v0.41: padien jälkeen rako, paluut (REV, DLY) ja master omina ryhminään
    if (s < 16) return { s * 47, 0, 45, h };
    if (s < kMaster) return { 768 + (s - kRev) * 47, 0, 45, h };
    return { 866, 0, getWidth() - 866, h };
}
juce::Rectangle<int> MixerView::elemRect (int s, int e) const
{
    const auto r = stripRect (s);
    const int x = r.getX(), w = r.getWidth();
    switch (e)
    {
        // v0.41: ylhäällä kategorianauha (0..13), isommat rivit ja matalampi fader
        case eName: return { x, 15, w, 30 };
        case eQ0: case eQ1: case eQ2: case eQ3: case eQ4: case eQ5: case eQ6: return { x, 48 + (e - eQ0) * 34, w, 33 };
        case eFx: return { x, 288, w, 26 };
        case eRev: return { x, 318, w, 33 };
        case eDly: return { x, 352, w, 33 };
        case ePan: return { x, 386, w, 33 };
        case eFader: return { x, 424, w, r.getHeight() - 424 - 44 };
        case eMute: return { x, r.getHeight() - 40, w / 2 - 1, 18 };
        case eSolo: return { x + w / 2 + 1, r.getHeight() - 40, w / 2 - 1, 18 };
        case eInfo: return { x, r.getHeight() - 18, w, 14 };
        default: return {};
    }
}
MixerView::Hit MixerView::hitTest (juce::Point<int> p) const
{
    for (int s = 0; s < kStrips; ++s)
        if (stripRect (s).contains (p))
            for (int e = eName; e <= eInfo; ++e)
                if (elemRect (s, e).contains (p)) return { s, e };
    return {};
}
int MixerView::layerOf (int pad) const
{
    for (int l = 0; l < kLayers; ++l)
    {
        const auto& L = ctx.proc.kit.pad[(size_t) pad].layer[(size_t) l];
        if ((int) L.v[iGen].load() != gOff && L.v[iMute].load() < 0.5f) return l;
    }
    return -1;
}
MixerView::Ctl MixerView::control (int s, int e) const
{
    auto& kit = ctx.proc.kit;
    auto padF = [&kit] (int p, int i) { return &kit.pad[(size_t) p].p[(size_t) i]; };
    auto mixF = [&kit] (int i) { return &kit.mix[(size_t) i]; };
    auto atomicCtl = [] (const Desc* d, std::atomic<float>* a) { return Ctl { d, [a] { return a->load(); }, [a] (float v) { a->store (v); } }; };
    if (s < 16)
    {
        if (e == eQ5 || e == eQ6)   // omat pikasäätimet: kerroksen parametri (tallennettu padin taulukkoon)
        {
            const int l = layerOf (s);
            const int idx = (int) std::lround (kit.pad[(size_t) s].p[(size_t) (e == eQ5 ? pQuick1 : pQuick2)].load()) - 1;
            if (l < 0 || idx < 0 || idx >= kLayerFloats) return {};
            const auto* d = descFor (idx);
            if (d == nullptr || ! descForGen (idx, (int) kit.pad[(size_t) s].layer[(size_t) l].v[iGen].load())) return {};
            return atomicCtl (d, &kit.pad[(size_t) s].layer[(size_t) l].v[(size_t) idx]);
        }
        if (e >= eQ0 && e <= eQ4)
        {
            const int l = layerOf (s);
            if (l < 0) return {};
            const int gen = (int) kit.pad[(size_t) s].layer[(size_t) l].v[iGen].load();
            const int k = e - eQ0;
            if (favPage)   // suosikit: generaattorityypin mukaan koneen asetuksista
            {
                const auto& f = ctx.proc.favs (gen);
                if (k >= (int) f.size()) return {};
                const auto* d = descFor (f[(size_t) k]);
                if (d == nullptr) return {};
                return atomicCtl (d, &kit.pad[(size_t) s].layer[(size_t) l].v[(size_t) f[(size_t) k]]);
            }
            const auto& q = quickFor (gen);
            if (k >= (int) q.size()) return {};
            return atomicCtl (descFor (q[(size_t) k].idx), &kit.pad[(size_t) s].layer[(size_t) l].v[(size_t) q[(size_t) k].idx]);
        }
        if (e == eRev) return atomicCtl (&kSendRev, padF (s, pSendRev));
        if (e == eDly) return atomicCtl (&kSendDly, padF (s, pSendDly));
        if (e == ePan) return atomicCtl (&kPadPan, padF (s, pPan));
        if (e == eFader) return atomicCtl (&kPadLevel, padF (s, pLevel));
        return {};
    }
    if (s == kRev || s == kDly)
    {
        const QDef* q = s == kRev ? kRevQ : kDlyQ;
        if (e >= eQ0 && e <= eQ3) return atomicCtl (&mixDesc (q[e - eQ0].idx), mixF (q[e - eQ0].idx));
        if (e == eQ4 || e == eQ5) { const int i = s == kRev ? (e == eQ4 ? mRevScSrc : mRevScDepth) : (e == eQ4 ? mDlyScSrc : mDlyScDepth); return atomicCtl (&mixDesc (i), mixF (i)); }   // v0.39
        if (e == eFader) { const int i = s == kRev ? mRevLevel : mDlyLevel; return atomicCtl (&mixDesc (i), mixF (i)); }
        return {};
    }
    if (e >= eQ0 && e <= eQ3) return atomicCtl (&mixDesc (kMstQ[e - eQ0].idx), mixF (kMstQ[e - eQ0].idx));
    if (e == eFader)
        if (auto* vp = ctx.proc.apvts.getParameter ("volume"))
            return Ctl { &kVolume, [vp] { return vp->convertFrom0to1 (vp->getValue()); }, [vp] (float v) { vp->setValueNotifyingHost (vp->convertTo0to1 (v)); } };
    return {};
}

float MixerView::yOfDb (juce::Rectangle<int> t, float db) const
{
    const float f = juce::jlimit (0.0f, 1.0f, (db - kMeterLo) / (kMeterHi - kMeterLo));
    return (float) t.getBottom() - f * (float) t.getHeight();
}

void MixerView::resetMeters()
{
    auto& pr = ctx.proc;
    for (auto& a : pr.pkPad) a.store (0.0f);
    pr.pkRev.store (0.0f); pr.pkDly.store (0.0f); pr.pkOutL.store (0.0f); pr.pkOutR.store (0.0f);
    lvl.fill (-100.0f); hold.fill (-100.0f); lvlR = holdR = -100.0f; clip = false;
}
void MixerView::poll()
{
    auto upd = [] (float& l, float& h, float& age, float pkLin)
    {
        const float db = toDb (pkLin);
        l = std::max (db, l - 20.0f / 30.0f);          // putoaa 20 dB/s
        if (db >= h) { h = db; age = 0.0f; } else if ((age += 1.0f / 30.0f) > 1.5f) h = std::max (l, h - 1.0f);
    };
    auto& pr = ctx.proc;
    for (int p = 0; p < 16; ++p) { upd (lvl[(size_t) p], hold[(size_t) p], holdAge[(size_t) p], pr.pkPad[(size_t) p].exchange (0.0f)); gr[(size_t) p] = pr.grPad[(size_t) p].load(); }
    for (int k = 0; k < 18; ++k) sc[(size_t) k] = pr.scDb[(size_t) k].load();   // v0.39
    upd (lvl[kRev], hold[kRev], holdAge[kRev], pr.pkRev.exchange (0.0f));
    upd (lvl[kDly], hold[kDly], holdAge[kDly], pr.pkDly.exchange (0.0f));
    const float a = pr.pkOutL.exchange (0.0f), b = pr.pkOutR.exchange (0.0f);
    if (a > 0.99f || b > 0.99f) clip = true;
    upd (lvl[kMaster], hold[kMaster], holdAge[kMaster], a);
    upd (lvlR, holdR, holdAgeR, b);
    lufsMv = pr.lufsM.load(); lufsSv = pr.lufsS.load();
    if (++lufsTick % 10 == 0) lufsIv = pr.lufsIntegrated();   // histogrammin läpikäynti 3 kertaa sekunnissa
    repaint();
}

void MixerView::paintMini (juce::Graphics& g, juce::Rectangle<int> r, const Ctl& c, const char* label, bool hover)
{
    const auto& pc = pal();
    if (c.d == nullptr) return;
    const float v = c.get(), n = toNorm (*c.d, v);
    g.setFont (mono (10.0f));
    g.setColour (pc.dim.brighter (0.35f));
    g.drawText (label, r.getX() + 1, r.getY(), r.getWidth() - 2, 12, juce::Justification::left, false);
    const auto bar = juce::Rectangle<float> ((float) r.getX() + 1.0f, (float) r.getY() + 13.0f, (float) r.getWidth() - 2.0f, (float) r.getHeight() - 14.0f);
    g.setColour (pc.dim.withAlpha (hover ? 0.9f : 0.5f)); g.drawRect (bar, 1.0f);
    const bool bip = c.d->lo < 0.0f && c.d->hi > 0.0f;
    const float z = bip ? toNorm (*c.d, 0.0f) : 0.0f;
    const float x0 = bar.getX() + bar.getWidth() * std::min (z, n), x1 = bar.getX() + bar.getWidth() * std::max (z, n);
    g.setColour (pc.dim.withAlpha (0.8f)); g.fillRect (juce::Rectangle<float> (x0, bar.getY() + 1.0f, std::max (1.0f, x1 - x0), bar.getHeight() - 2.0f));
    g.setColour (hover ? pc.bright : pc.bright.interpolatedWith (pc.mid, 0.35f)); g.setFont (mono (10.5f, true));
    g.drawText (compact (*c.d, v), bar.toNearestInt(), juce::Justification::centred, false);
}

void MixerView::paintMeter (juce::Graphics& g, juce::Rectangle<int> r, float db, float holdDb)
{
    const auto& pc = pal();
    g.setColour (pc.dim.withAlpha (0.35f)); g.fillRect (r);
    const float y = yOfDb (r, db);
    if (db > kMeterLo)
    {
        const float y0 = yOfDb (r, -6.0f);   // yli -6 dB kirkkaampi, yli 0 dB täysi
        g.setColour (pc.mid); g.fillRect (juce::Rectangle<float> ((float) r.getX(), std::max (y, y0), (float) r.getWidth(), (float) r.getBottom() - std::max (y, y0)));
        if (y < y0) { g.setColour (db > 0.0f ? pc.bright : pc.bright); g.fillRect (juce::Rectangle<float> ((float) r.getX(), y, (float) r.getWidth(), y0 - y)); }
    }
    if (holdDb > kMeterLo) { g.setColour (holdDb > 0.0f ? pc.bright : pc.bright); g.fillRect (juce::Rectangle<float> ((float) r.getX(), yOfDb (r, holdDb) - 1.0f, (float) r.getWidth(), 2.0f)); }
}

void MixerView::paintStrip (juce::Graphics& g, int s)
{
    auto& kit = ctx.proc.kit;
    const int area = s < 16 ? (int) kit.pad[(size_t) s].p[pCategory].load() % 6 : s == kMaster ? 3 : 4;
    PalScope ps (area);
    const auto& pc = pal();
    const auto r = stripRect (s);
    const auto mouse = getMouseXYRelative();
    const auto hv = isMouseOver() ? hitTest (mouse) : Hit {};
    auto hoverOn = [&] (int e) { return (drag.strip == s && drag.elem == e) || (hv.strip == s && hv.elem == e); };
    const bool sel = s == ctx.pad;
    // v0.41: joka toinen kanava eri sävyllä ja kanavien väliin viiva (erottuvat toisistaan)
    const auto body = r.withTrimmedTop (14);
    g.setColour (sel ? pc.dim.withAlpha (0.30f) : pc.dim.withAlpha ((s % 2) == 0 ? 0.08f : 0.17f)); g.fillRect (body);
    g.setColour (pc.dim.withAlpha (0.55f)); g.fillRect (r.getRight(), body.getY(), 1, body.getHeight());
    if (sel) { g.setColour (pc.mid); g.drawRect (body, 1); }

    // nimi
    {
        const auto n = elemRect (s, eName);
        g.setColour (hoverOn (eName) ? pc.bright : sel ? pc.bright : pc.mid);
        g.setFont (mono (12.5f, true));
        juce::String a, b;
        if (s < 16) { a = juce::String (s + 1).paddedLeft ('0', 2) + " " + categoryShort ((int) kit.pad[(size_t) s].p[pCategory].load()); b = ctx.proc.padNames[s].substring (0, 7); }
        else a = s == kRev ? "REV" : s == kDly ? "DLY" : "MASTER";
        g.drawText (a, n.getX() + 2, n.getY() + 1, n.getWidth() - 4, 14, juce::Justification::centredLeft, false);
        g.setFont (mono (10.5f)); g.setColour (pc.mid);
        g.drawText (b, n.getX() + 2, n.getY() + 15, n.getWidth() - 4, 13, juce::Justification::centredLeft, false);
    }
    // pikasäätimet
    for (int e = eQ0; e <= eQ6; ++e)
    {
        const auto c = control (s, e);
        if (s < 16 && (e == eQ5 || e == eQ6))   // omat paikat
        {
            const auto er = elemRect (s, e);
            if (c.d == nullptr)
            {
                if (layerOf (s) < 0) continue;
                g.setColour (pc.dim.withAlpha (hoverOn (e) ? 0.9f : 0.45f));
                const float dash[] = { 2.0f, 2.0f };
                const auto br = er.toFloat().reduced (1.0f, 0.0f).withTrimmedTop (13.0f).withTrimmedBottom (1.0f);
                g.drawDashedLine ({ br.getX(), br.getY(), br.getRight(), br.getY() }, dash, 2, 1.0f);
                g.drawDashedLine ({ br.getX(), br.getBottom(), br.getRight(), br.getBottom() }, dash, 2, 1.0f);
                g.setFont (mono (10.0f)); g.drawText ("+", br.toNearestInt(), juce::Justification::centred, false);
            }
            else paintMini (g, er, c, c.d->name, hoverOn (e));
            if (s == 0 && newOn (ctx) && pum::uutta::key ("mixer.quick")) newBadge (g, er.toFloat(), true);
            continue;
        }
        if (c.d == nullptr) continue;
        const char* lab = c.d->name;
        if (s < 16 && favPage) lab = c.d->name;
        else if (s < 16) { const int l = layerOf (s); const auto& q = quickFor ((int) kit.pad[(size_t) s].layer[(size_t) l].v[iGen].load()); lab = q[(size_t) (e - eQ0)].label; }
        else if ((s == kRev || s == kDly) && e >= eQ4) lab = e == eQ4 ? "SC SRC" : "SC DEPTH";   // v0.39
        else if (s == kRev) lab = kRevQ[e - eQ0].label; else if (s == kDly) lab = kDlyQ[e - eQ0].label; else lab = kMstQ[e - eQ0].label;
        paintMini (g, elemRect (s, e), c, lab, hoverOn (e));
    }
    if (s == kMaster)   // A / B ja LUFS
    {
        const auto ab = elemRect (s, eQ4).withTrimmedTop (12);
        for (int k = 0; k < 2; ++k)
        {
            const auto br = juce::Rectangle<int> (ab.getX() + 2 + k * (ab.getWidth() / 2), ab.getY(), ab.getWidth() / 2 - 4, ab.getHeight() - 1);
            const bool on = ctx.proc.mixSlot == k;
            g.setColour (on ? pc.bright : pc.dim.withAlpha (0.5f)); if (on) g.fillRect (br); else g.drawRect (br, 1);
            g.setColour (on ? pc.bg : (ctx.proc.mixSlotUsed[k] ? pc.mid : pc.dim)); g.setFont (mono (11.0f, true));
            g.drawText (k == 0 ? "MIX A" : "MIX B", br, juce::Justification::centred, false);
        }
        g.setFont (mono (9.5f)); g.setColour (pc.dim.brighter (0.2f));
        g.drawText ("A / B", ab.getX() + 1, ab.getY() - 12, 60, 12, juce::Justification::left, false);
        auto lu = [] (float v) { return v <= -99.0f ? juce::String ("--.-") : juce::String (v, 1); };
        const auto l1 = elemRect (s, eQ5), l2 = elemRect (s, eQ6);
        g.setColour (pc.dim.brighter (0.2f)); g.setFont (mono (9.5f));
        g.drawText ("LUFS M / S", l1.getX() + 1, l1.getY(), l1.getWidth(), 10, juce::Justification::left, false);
        g.setColour (pc.bright); g.setFont (mono (12.0f, true));
        g.drawText (lu (lufsMv) + "  " + lu (lufsSv), l1.getX() + 2, l1.getY() + 12, l1.getWidth() - 4, 16, juce::Justification::left, false);
        g.setColour (pc.dim.brighter (0.2f)); g.setFont (mono (9.5f));
        g.drawText ("LUFS I (click 0)", l2.getX() + 1, l2.getY(), l2.getWidth(), 10, juce::Justification::left, false);
        g.setColour (pc.bright); g.setFont (mono (12.0f, true));
        g.drawText (lu (lufsIv) + " LUFS", l2.getX() + 2, l2.getY() + 12, l2.getWidth() - 4, 16, juce::Justification::left, false);
        if (newOn (ctx))
        {
            if (pum::uutta::key ("mixer.ab")) newBadge (g, elemRect (s, eQ4).toFloat(), true);
            if (pum::uutta::key ("mixer.lufs")) newBadge (g, l1.getUnion (l2).toFloat(), true);
        }
    }
    if (s < 16 && layerOf (s) < 0) { g.setColour (pc.dim); g.setFont (mono (9.5f)); g.drawText ("EMPTY", elemRect (s, eQ0), juce::Justification::centred); }

    // FX-ledit / masterin vaimennukset
    {
        const auto f = elemRect (s, eFx);
        auto led = [&] (int i, const char* t, bool on, bool lit)
        {
            const auto lr = juce::Rectangle<int> (f.getX() + 1 + (i % 2) * (f.getWidth() / 2), f.getY() + (i / 2) * 13, f.getWidth() / 2 - 2, 12);
            g.setColour (lit ? pc.mid : pc.dim.withAlpha (0.35f)); g.fillRect (lr);
            g.setColour (lit ? pc.bg : on ? pc.mid : pc.dim); g.setFont (mono (9.0f, true));
            g.drawText (t, lr, juce::Justification::centred, false);
        };
        if (s < 16)
        {
            const auto& p = kit.pad[(size_t) s].p;
            const bool byp = p[pFxBypass].load() > 0.5f || kit.mix[mBypass].load() > 0.5f;
            bool eq = false; for (int b = 0; b < 3; ++b) eq = eq || std::abs (p[(size_t) pEq (b, eqG)].load()) > 0.05f || (int) std::lround (p[(size_t) pEq (b, eqT)].load()) == kfx::eqLowCut || (int) std::lround (p[(size_t) pEq (b, eqT)].load()) == kfx::eqHighCut;
            const bool cmp = p[pCompRatio].load() > 1.01f, clp = p[pClip].load() > 0.01f, st = p[pStretch].load() > 1.001f || std::abs (p[pRotate].load()) > 0.5f || p[pDisperse].load() > 0.5f || std::abs (p[pTrAtk].load()) > 0.005f || std::abs (p[pTrSus].load()) > 0.005f;
            led (0, "EQ", eq, eq && ! byp); led (1, "CMP", cmp, cmp && ! byp && gr[(size_t) s] > 0.5f);
            led (2, "CLP", clp, clp && ! byp); led (3, byp ? "BYP" : "FX", st, byp ? true : st);
        }
        else if (s == kMaster)
        {
            const bool byp = kit.mix[mBypass].load() > 0.5f;
            led (0, byp ? "FX BYP" : "FX ON", true, byp);
            led (1, clip ? "CLIP!" : "CLIP", clip, clip);
        }
    }
    // sendit ja pan (master: vaimennusmittarit)
    if (s < 16)
    {
        paintMini (g, elemRect (s, eRev), control (s, eRev), "REV", hoverOn (eRev));
        paintMini (g, elemRect (s, eDly), control (s, eDly), "DLY", hoverOn (eDly));
        paintMini (g, elemRect (s, ePan), control (s, ePan), "PAN", hoverOn (ePan));
    }
    else if (s == kMaster)
    {
        const float v[5] { ctx.proc.grMaster.load(), ctx.proc.grMb[0].load(), ctx.proc.grMb[1].load(), ctx.proc.grMb[2].load(), ctx.proc.grLim.load() };
        const char* t[5] { "COMP", "MB L", "MB M", "MB H", "LIM" };
        const auto a = elemRect (s, eRev).getUnion (elemRect (s, ePan));
        g.setFont (mono (9.5f));
        for (int i = 0; i < 5; ++i)
        {
            const auto row = juce::Rectangle<int> (a.getX() + 2, a.getY() + 6 + i * 19, a.getWidth() - 4, 14);
            g.setColour (v[i] > 0.05f ? pc.bright : pc.dim); g.drawText (t[i], row.withWidth (30), juce::Justification::centredLeft, false);
            const auto bar = row.withTrimmedLeft (32).withTrimmedRight (26).toFloat().reduced (0.0f, 3.0f);
            g.setColour (pc.dim.withAlpha (0.5f)); g.drawRect (bar, 1.0f);
            g.setColour (v[i] > 6.0f ? pc.bright : pc.mid); g.fillRect (bar.withLeft (bar.getRight() - bar.getWidth() * juce::jlimit (0.0f, 1.0f, v[i] / 12.0f)));
            if (v[i] > 0.05f) g.drawText ("-" + juce::String (v[i], 1), row.withTrimmedLeft (row.getWidth() - 25), juce::Justification::centredRight, false);
        }
    }
    // fader + mittari
    {
        const auto fr = elemRect (s, eFader);
        const auto c = control (s, eFader);
        const float v = c.d ? c.get() : 0.0f;
        g.setColour (hoverOn (eFader) ? pc.bright : pc.bright.interpolatedWith (pc.mid, 0.35f)); g.setFont (mono (11.0f, true));
        g.drawText (c.d ? compact (*c.d, v) : juce::String(), fr.getX(), fr.getY(), fr.getWidth(), 13, juce::Justification::centred, false);
        const auto track = juce::Rectangle<int> (fr.getX(), fr.getY() + 16, fr.getWidth(), fr.getHeight() - 20);
        // asteikko
        g.setFont (mono (8.5f));
        for (float db : { 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -36.0f, -48.0f })
        {
            const float y = yOfDb (track, db);
            g.setColour (db == 0.0f ? pc.mid.withAlpha (0.7f) : pc.dim.withAlpha (0.45f));
            g.drawHorizontalLine ((int) y, (float) track.getX() + 2, (float) track.getRight() - 2);
        }
        const bool stereo = s == kMaster;
        const int mw = stereo ? 10 : 7;
        const auto mL = juce::Rectangle<int> (track.getRight() - (stereo ? 2 * mw + 4 : mw + 3), track.getY(), mw, track.getHeight());
        paintMeter (g, mL, lvl[(size_t) s], hold[(size_t) s]);
        if (stereo) paintMeter (g, mL.translated (mw + 2, 0), lvlR, holdR);
        if (stereo)
        {
            g.setColour (pc.dim); g.setFont (mono (8.5f));
            for (float db : { 0.0f, -12.0f, -24.0f, -36.0f })
                g.drawText (juce::String ((int) db), track.getX() + 30, (int) yOfDb (track, db) - 6, 20, 10, juce::Justification::centredRight, false);
        }
        // faderin ura ja nuppi
        if (c.d)
        {
            const int cx = track.getX() + (stereo ? 18 : (track.getWidth() - mw - 3) / 2);
            g.setColour (pc.dim.withAlpha (0.6f)); g.fillRect (juce::Rectangle<int> (cx - 1, track.getY(), 3, track.getHeight()));
            const float y = yOfDb (track, juce::jlimit (c.d->lo, c.d->hi, v));
            const auto knob = juce::Rectangle<float> ((float) cx - 9.0f, y - 5.0f, 19.0f, 10.0f);
            g.setColour (hoverOn (eFader) ? pc.bright : pc.mid); g.fillRect (knob);
            g.setColour (pc.bg); g.drawHorizontalLine ((int) y, knob.getX() + 2, knob.getRight() - 2);
        }
        // v0.39: sidechain-vaimennus mittarin vasemmalla (palkki ylhäältä alas, 0 .. 24 dB), kun sidechain on käytössä
        {
            const int si = s < 16 ? s : s == kRev ? 16 : s == kDly ? 17 : -1;
            const bool scOn = s < 16 ? kit.pad[(size_t) s].p[pScSrc].load() > 0.5f : s == kRev ? kit.mix[mRevScSrc].load() > 0.5f : s == kDly ? kit.mix[mDlyScSrc].load() > 0.5f : false;
            if (si >= 0 && scOn)
            {
                const auto sb = juce::Rectangle<float> ((float) mL.getX() - 6.0f, (float) track.getY(), 3.0f, (float) track.getHeight());
                g.setColour (pc.dim.withAlpha (0.4f)); g.fillRect (sb);
                const float sd = juce::jlimit (0.0f, 24.0f, sc[(size_t) si]);
                g.setColour (pc.bright); g.fillRect (sb.withHeight (sb.getHeight() * sd / 24.0f));
                g.setFont (mono (8.0f, true)); g.setColour (sd > 0.5f ? pc.bright : pc.dim);
                g.drawText ("SC", (int) sb.getX() - 5, fr.getY() + 1, 14, 10, juce::Justification::centred, false);
                if (si == 16 && newOn (ctx) && pum::uutta::key ("sc.returns")) newBadge (g, elemRect (s, eQ4).getUnion (elemRect (s, eQ5)).toFloat(), true);
            }
            else if (s == kRev && newOn (ctx) && pum::uutta::key ("sc.returns")) newBadge (g, elemRect (s, eQ4).getUnion (elemRect (s, eQ5)).toFloat(), true);
        }
        if (s < 16 && gr[(size_t) s] > 0.5f)   // kompressorin vaimennusledi mittarin yläpuolella
        {
            g.setColour (pc.bright); g.fillEllipse (juce::Rectangle<float> ((float) mL.getX(), (float) fr.getY() + 3.0f, 6.0f, 6.0f));
        }
    }
    // mute / solo
    if (s < 16)
    {
        const auto& p = kit.pad[(size_t) s].p;
        auto btn = [&] (int e, const char* t, bool on)
        {
            const auto br = elemRect (s, e);
            g.setColour (on ? pc.bright : pc.dim.withAlpha (hoverOn (e) ? 0.8f : 0.45f));
            if (on) g.fillRect (br); else g.drawRect (br, 1);
            g.setColour (on ? pc.bg : pc.mid); g.setFont (mono (11.0f, true));
            g.drawText (t, br, juce::Justification::centred, false);
        };
        btn (eMute, "M", p[pMute].load() > 0.5f);
        btn (eSolo, "S", p[pSolo].load() > 0.5f);
        const int out = juce::jlimit (0, kAuxOuts, (int) std::lround (p[pOut].load())), ch = (int) std::lround (p[pChoke].load());
        g.setColour (pc.dim); g.setFont (mono (9.0f));
        const int grp = (int) std::lround (p[pGroup].load());
        g.drawText (juce::String (out == 0 ? "MAIN" : "OUT" + juce::String (out + 1)) + (ch > 0 ? " C" + juce::String (ch) : juce::String()),
                    elemRect (s, eInfo).withTrimmedRight (14), juce::Justification::centred, false);
        const auto gr = elemRect (s, eInfo).removeFromRight (14);
        g.setColour (grp > 0 ? pc.bright : pc.dim.withAlpha (hoverOn (eInfo) ? 0.9f : 0.4f)); g.setFont (mono (9.5f, true));
        g.drawText (grp > 0 ? "G" + juce::String (grp) : juce::String ("G"), gr, juce::Justification::centred, false);
        if (s == 0 && newOn (ctx) && pum::uutta::key ("mixer.group")) newBadge (g, { (float) gr.getRight() - 28.0f, (float) gr.getBottom() + 3.0f, 28.0f, 10.0f }, false);
    }
}

void MixerView::paint (juce::Graphics& g)
{
    g.fillAll (basePal().bg);   // peittää esikatselun ja verhonäytön
    for (int s = 0; s < kStrips; ++s) paintStrip (g, s);
    // v0.41: kategorianauhat: peräkkäiset saman kategorian padit yhden nauhan alla (väriteemoissa kategorian väri),
    // paluut (REV, DLY) ja master omina ryhminään
    {
        auto band = [&] (int a, int b, int area, const juce::String& txt)
        {
            PalScope bs (area);
            const auto& bc = pal();
            const auto br = stripRect (a).getUnion (stripRect (b)).withHeight (12);
            g.setColour (bc.colored ? bc.mid.withAlpha (0.85f) : bc.dim.brighter (0.15f)); g.fillRect (br);
            g.setColour (bc.bg); g.setFont (mono (10.0f, true));
            g.drawText (txt, br.reduced (3, 0), b > a ? juce::Justification::centred : juce::Justification::centredLeft, false);
        };
        auto& kit = ctx.proc.kit;
        auto cat = [&kit] (int s) { return (int) kit.pad[(size_t) s].p[pCategory].load(); };
        for (int a = 0; a < 16;)
        {
            int b = a; while (b + 1 < 16 && cat (b + 1) == cat (a)) ++b;
            band (a, b, cat (a) % 6, b > a ? juce::String (categoryName (cat (a))) : juce::String (categoryShort (cat (a))));
            a = b + 1;
        }
        band (kRev, kDly, 4, "RETURNS");
        band (kMaster, kMaster, 3, "MASTER");
        if (newOn (ctx) && pum::uutta::key ("mixer.layout")) newBadge (g, stripRect (0).withHeight (12).toFloat(), false);
    }
    PalScope ps (4);
    const auto& pc = pal();
    g.setColour (pc.dim); g.setFont (mono (11.0f));
    g.drawText (juce::String::fromUTF8 ("drag = adjust (shift = fine)   wheel   double-click = default   name: click = play, double-click = edit pad   M/S: right-click = clear all"),
                40, getHeight() - 16, getWidth() - 40 - (ctx.proc.anyFavs() ? 200 : 0), 14, juce::Justification::left, false);
    if (ctx.proc.anyFavs())   // sivunvaihdin: näkyy vain, kun suosikkeja on
    {
        const auto fr = favRect();
        g.setColour (pc.dim.brighter (0.2f)); g.setFont (mono (11.0f));
        g.drawText ("QUICK:", fr.getX() - 50, fr.getY(), 48, fr.getHeight(), juce::Justification::centredRight, false);
        for (int k = 0; k < 2; ++k)
        {
            const auto b = juce::Rectangle<int> (fr.getX() + k * (fr.getWidth() / 2), fr.getY(), fr.getWidth() / 2 - 2, fr.getHeight());
            const bool on = favPage == (k == 1);
            g.setColour (on ? pc.bright : pc.dim.withAlpha (0.6f)); if (on) g.fillRect (b); else g.drawRect (b, 1);
            g.setColour (on ? pc.bg : pc.mid); g.setFont (mono (10.5f, true));
            g.drawText (k == 0 ? "DEFAULT" : "FAVS", b, juce::Justification::centred, false);
        }
        if (newOn (ctx) && pum::uutta::key ("mixer.favs")) newBadge (g, { (float) fr.getRight() + 3.0f, (float) fr.getY() + 2.0f, 28.0f, 10.0f }, false);
    }
    else favPage = false;
}
juce::Rectangle<int> MixerView::favRect() const { return { getWidth() - 150, getHeight() - 18, 116, 15 }; }

void MixerView::groupDelta (int strip, float deltaDb)
{
    if (strip >= 16 || deltaDb == 0.0f) return;
    auto& kit = ctx.proc.kit;
    const int grp = (int) std::lround (kit.pad[(size_t) strip].p[pGroup].load());
    if (grp <= 0) return;
    for (int q = 0; q < 16; ++q)
        if (q != strip && (int) std::lround (kit.pad[(size_t) q].p[pGroup].load()) == grp)
        {
            auto& a = kit.pad[(size_t) q].p[pLevel];
            a.store (juce::jlimit (kPadLevel.lo, kPadLevel.hi, a.load() + deltaDb));
        }
}
void MixerView::slotMenu (int strip, int slot)
{
    const int l = layerOf (strip);
    if (l < 0) return;
    const int gen = (int) ctx.proc.kit.pad[(size_t) strip].layer[(size_t) l].v[iGen].load();
    juce::PopupMenu m;
    m.addSectionHeader ("PAD " + juce::String (strip + 1).paddedLeft ('0', 2) + juce::String::fromUTF8 (": oma pikasäädin"));
    std::map<std::string, juce::PopupMenu> secs; std::vector<std::string> order;
    for (const auto& d : descs())
    {
        if (d.idx < iNoiseA || ! descForGen (d.idx, gen) || d.unit == uChoice) continue;
        if (! secs.count (d.section)) order.push_back (d.section);
        secs[d.section].addItem (d.idx + 1, d.name);
    }
    for (auto& o : order) m.addSubMenu (o, secs[o]);
    juce::Component::SafePointer<MixerView> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [sp, strip, slot] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        sp->ctx.proc.kit.pad[(size_t) strip].p[(size_t) (slot == 0 ? pQuick1 : pQuick2)].store ((float) r);
        sp->repaint();
    });
}

void MixerView::mouseDown (const juce::MouseEvent& e)
{
    if (ctx.proc.anyFavs() && favRect().contains (e.getPosition())) { favPage = e.x >= favRect().getCentreX(); repaint(); return; }
    const auto h = hitTest (e.getPosition());
    if (h.strip < 0) return;
    auto& kit = ctx.proc.kit;
    if (h.strip == kMaster && h.elem == eQ4) { ctx.proc.mixAB (e.x < elemRect (kMaster, eQ4).getCentreX() ? 0 : 1); if (changed) changed(); repaint(); return; }
    if (h.strip == kMaster && h.elem == eQ6) { ctx.proc.lufsReset.store (true); lufsIv = -100; repaint(); return; }
    if (h.strip == kMaster && h.elem == eQ5) return;
    if (h.strip < 16 && (h.elem == eQ5 || h.elem == eQ6))
    {
        auto& a = kit.pad[(size_t) h.strip].p[(size_t) (h.elem == eQ5 ? pQuick1 : pQuick2)];
        if (e.mods.isPopupMenu()) { a.store (0.0f); repaint(); return; }
        if (control (h.strip, h.elem).d == nullptr) { slotMenu (h.strip, h.elem == eQ5 ? 0 : 1); return; }
    }
    if (h.strip < 16 && h.elem == eInfo && e.x >= elemRect (h.strip, eInfo).getRight() - 14)
    {
        auto& a = kit.pad[(size_t) h.strip].p[pGroup];
        a.store (e.mods.isPopupMenu() ? 0.0f : (float) (((int) std::lround (a.load()) + 1) % 5));
        repaint(); return;
    }
    if (h.elem == eName) { if (h.strip < 16 && ! e.mods.isPopupMenu()) ctx.proc.hitFromUi (h.strip, 1.0f); return; }
    if (h.strip < 16 && (h.elem == eMute || h.elem == eSolo))
    {
        const int i = h.elem == eMute ? pMute : pSolo;
        if (e.mods.isPopupMenu()) { for (auto& pd : kit.pad) pd.p[(size_t) i].store (0.0f); }
        else
        {
            auto& a = kit.pad[(size_t) h.strip].p[(size_t) i];
            const bool on = a.load() <= 0.5f;
            if (i == pSolo && on && e.mods.isCommandDown()) for (auto& pd : kit.pad) pd.p[pSolo].store (0.0f);   // ctrl = yksinoikeus
            a.store (on ? 1.0f : 0.0f);
        }
        repaint(); return;
    }
    if (h.elem == eFx)
    {
        if (h.strip < 16) { auto& a = kit.pad[(size_t) h.strip].p[pFxBypass]; a.store (a.load() > 0.5f ? 0.0f : 1.0f); }
        else if (h.strip == kMaster)
        {
            if (e.x >= elemRect (h.strip, eFx).getCentreX()) clip = false;
            else { auto& a = kit.mix[mBypass]; a.store (a.load() > 0.5f ? 0.0f : 1.0f); }
        }
        if (changed) changed();
        repaint(); return;
    }
    const auto c = control (h.strip, h.elem);
    if (c.d == nullptr) return;
    drag = h; dragNorm = toNorm (*c.d, c.get()); dragY0 = (float) e.y;
    if (h.elem == eFader)   // faderin nuppi: suhteellinen veto; uraan klikkaus siirtää suoraan
    {
        const auto fr = elemRect (h.strip, eFader);
        const auto track = juce::Rectangle<int> (fr.getX(), fr.getY() + 16, fr.getWidth(), fr.getHeight() - 20);
        const float ky = yOfDb (track, juce::jlimit (c.d->lo, c.d->hi, c.get()));
        if (std::abs ((float) e.y - ky) > 8.0f && track.contains (e.getPosition()))
        {
            const float db = kMeterLo + (kMeterHi - kMeterLo) * ((float) track.getBottom() - (float) e.y) / (float) track.getHeight();
            const float before = c.get();
            c.set (juce::jlimit (c.d->lo, c.d->hi, std::round (db * 2.0f) / 2.0f));
            groupDelta (h.strip, c.get() - before);
            dragNorm = toNorm (*c.d, c.get());
            if (changed) changed();
        }
    }
    repaint();
}
void MixerView::mouseDrag (const juce::MouseEvent& e)
{
    if (drag.strip < 0) return;
    const auto c = control (drag.strip, drag.elem);
    if (c.d == nullptr) return;
    float n;
    if (drag.elem == eFader)
    {
        // fader: sama asteikko kuin mittarissa (dB / pikseli)
        const auto fr = elemRect (drag.strip, eFader);
        const float dbPerPx = (kMeterHi - kMeterLo) / (float) (fr.getHeight() - 20) * (e.mods.isShiftDown() ? 0.2f : 1.0f);
        const float v0 = fromNorm (*c.d, dragNorm), before = c.get();
        c.set (juce::jlimit (c.d->lo, c.d->hi, v0 + (dragY0 - (float) e.y) * dbPerPx));
        groupDelta (drag.strip, c.get() - before);
    }
    else
    {
        n = juce::jlimit (0.0f, 1.0f, dragNorm + (dragY0 - (float) e.y) / (e.mods.isShiftDown() ? 600.0f : 150.0f));
        float v = fromNorm (*c.d, n);
        if (c.d->unit == uChoice || c.d->unit == uInt) v = (float) juce::roundToInt (v);
        c.set (v);
    }
    if (changed) changed();
    repaint();
}
void MixerView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto h = hitTest (e.getPosition());
    if (h.strip < 0) return;
    if (h.elem == eName) { if (h.strip < 16 && openPad) openPad (h.strip); return; }
    const auto c = control (h.strip, h.elem);
    if (c.d == nullptr) return;
    const float before = c.get();
    c.set (c.d->def);
    if (h.elem == eFader) groupDelta (h.strip, c.get() - before);
    if (changed) changed();
    repaint();
}
void MixerView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto h = hitTest (e.getPosition());
    const auto c = control (h.strip, h.elem);
    if (c.d == nullptr) return;
    const float step = (w.deltaY > 0 ? 1.0f : -1.0f) * (e.mods.isShiftDown() ? 0.005f : 0.025f);
    float v = fromNorm (*c.d, juce::jlimit (0.0f, 1.0f, toNorm (*c.d, c.get()) + step));
    if (c.d->unit == uChoice || c.d->unit == uInt) v = juce::jlimit (c.d->lo, c.d->hi, (float) juce::roundToInt (c.get()) + (w.deltaY > 0 ? 1.0f : -1.0f));
    const float before = c.get();
    c.set (v);
    if (h.elem == eFader) groupDelta (h.strip, c.get() - before);
    if (changed) changed();
    repaint();
}
int MixerView::testAllTooltips()
{
    int n = 0;
    for (int s = 0; s < kStrips; ++s)
        for (int e = eName; e <= eInfo; ++e) { (void) tooltipAt (elemRect (s, e).getCentre()); ++n; }
    return n;
}
juce::String MixerView::tooltipAt (juce::Point<int> mp)
{
    if (ctx.proc.anyFavs() && favRect().contains (mp)) return juce::String::fromUTF8 ("Pikasäädinrivit 1-5: DEFAULT = generaattorin oletusparametrit, FAVS = omat suosikit (editorissa parametrin oikea klikkaus > ADD TO MIXER FAVORITES; enintään 5 generaattorityyppiä kohti, tallentuvat koneen asetuksiin).");
    const auto h = hitTest (mp);
    if (h.strip < 0) return {};
    // v0.40.1 korjaus: tyhjä oma pikasäädin (ei valittua parametria) kaatoi isännän, kun hiiri pysähtyi sen päälle
    // (vihjeen teksti luki tyhjää säädintä). Tyhjän paikan ohje ensin.
    if (h.strip < 16 && (h.elem == eQ5 || h.elem == eQ6) && control (h.strip, h.elem).d == nullptr) return juce::String::fromUTF8 ("Oma pikasäädin: klikkaa ja valitse kerroksen parametri. Oikea klikkaus tyhjentää.");
    if (h.strip < 16 && (h.elem == eQ5 || h.elem == eQ6)) { const auto c = control (h.strip, h.elem); return juce::String (c.d->section) + " " + c.d->name + ": " + formatValue (*c.d, c.get()) + juce::String::fromUTF8 ("\nOma pikasäädin (oikea klikkaus tyhjentää)."); }
    if (h.elem == eName) return h.strip < 16 ? juce::String::fromUTF8 ("Klikkaus = soita, tuplaklikkaus = avaa padin editori.") : juce::String();
    if (h.strip == kMaster && h.elem == eQ4) return juce::String::fromUTF8 ("MIX A / B: kaksi miksausta (padien tasot, pan, ketjut ja sendit sekä master). Klikkaus vaihtaa; tyhjä B alkaa A:n kopiona. Tallentuu kittiin ja sessioon.");
    if (h.strip == kMaster && (h.elem == eQ5 || h.elem == eQ6)) return juce::String::fromUTF8 ("LUFS (ITU-R BS.1770, K-painotus) päälähdöstä ennen päävoimakkuutta: M = hetkellinen 400 ms, S = 3 s, INTEGRATED = koko kuuntelu porteilla (-70 LUFS, -10 LU). Klikkaus nollaa integroidun. Suoratoisto noin -14, klubi noin -8 .. -6.");
    if (h.strip < 16 && h.elem == eInfo) return juce::String::fromUTF8 ("Lähtö ja choke-ryhmä. G = kanavaryhmä: klikkaus 1-4 (oikea klikkaus = ei ryhmää). Saman ryhmän faderit liikkuvat yhdessä (sama dB-muutos).");
    if (h.elem == eMute) return juce::String::fromUTF8 ("MUTE (ei koske yksittäisen äänen WAV-tallennusta; SAVE LOOP noudattaa). Oikea klikkaus = kaikki pois.");
    if (h.elem == eSolo) return juce::String::fromUTF8 ("SOLO (ctrl = vain tämä). Oikea klikkaus = kaikki pois.");
    if (h.elem == eFx) return h.strip < 16 ? juce::String::fromUTF8 ("Padin ketju: EQ, CMP (syttyy vaimentaessa), CLP, FX (vaihe / venytys). Klikkaus = ketju ohi / päälle (BYP).")
                                          : h.strip == kMaster ? juce::String::fromUTF8 ("FX ON / BYP: kaikki efektit ohi. CLIP: lähtö yli -0,1 dBFS (klikkaus nollaa).") : juce::String();
    const auto c = control (h.strip, h.elem);
    if (c.d == nullptr) return {};
    return juce::String (c.d->section) + " " + c.d->name + ": " + formatValue (*c.d, c.get()) + "\n" + juce::String::fromUTF8 (c.d->help);
}

void MixTabs::paint (juce::Graphics& g)
{
    PalScope ps (4);
    const auto& c = pal();
    static const char* n[] = { "CHAIN", "MIXER" };
    for (int i = 0; i < 2; ++i)
    {
        const auto r = juce::Rectangle<int> (i * 66, 0, 62, getHeight());
        if (i == page) { g.setColour (c.mid); g.fillRect (r); g.setColour (c.bg); }
        else { g.setColour (c.dim); g.drawRect (r, 1); g.setColour (c.mid); }
        g.setFont (mono (13.0f, true));
        g.drawText (n[i], r, juce::Justification::centred);
    }
}
} // namespace ui

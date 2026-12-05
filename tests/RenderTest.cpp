// Offline-testi: iskut MIDIllä, hiljeneminen, tila, WAV-tallennus ja numerointi, sekvensseri, editorin kuva.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Styles.h"   // TYYLI-MODUULI
#include <complex>
using namespace juce;

namespace
{
constexpr double SR = 48000.0;
struct Ev { double t; int note; uint8 vel; };

AudioBuffer<float> render (PumProcessor& proc, const std::vector<Ev>& ev, double secs)
{
    const int block = 256, total = (int) (secs * SR);
    proc.setPlayConfigDetails (0, 2, SR, block);
    proc.prepareToPlay (SR, block);
    AudioBuffer<float> out (2, total), buf (2, block);
    for (int pos = 0; pos < total; pos += block)
    {
        const int len = jmin (block, total - pos);
        buf.setSize (2, len, false, false, true);
        MidiBuffer midi;
        for (auto& e : ev)
        {
            const int s = (int) std::lround (e.t * SR);
            if (s >= pos && s < pos + len) midi.addEvent (MidiMessage::noteOn (1, e.note, e.vel), s - pos);
        }
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, len);
    }
    return out;
}

void writeWav (const File& f, const AudioBuffer<float>& a)
{
    f.deleteFile();
    std::unique_ptr<OutputStream> os = std::make_unique<FileOutputStream> (f);
    WavAudioFormat wav;
    if (auto w = wav.createWriterFor (os, AudioFormatWriterOptions().withSampleRate (SR).withNumChannels (2).withBitsPerSample (24)))
        w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
}
} // namespace

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File dir = argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getCurrentWorkingDirectory();
    dir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const String& what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    { // jokainen lähtöpiste (padit 1-8) erikseen
        PumProcessor proc;
        if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
        for (int p = 0; p < 9; ++p)
        {
            auto a = render (proc, { { 0.05, pum::kFirstNote + p, 120 }, { 0.55, pum::kFirstNote + p, 70 } }, 1.2);
            float peak = 0; bool finite = true; double s = 0;
            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < a.getNumSamples(); ++n) { const float v = a.getSample (ch, n); finite &= std::isfinite (v); peak = jmax (peak, std::abs (v)); s += v * v; }
            const double rms = std::sqrt (s / (2.0 * a.getNumSamples()));
            check (finite && rms > 0.003 && peak <= 1.0f, "pad " + String (p + 1) + " " + proc.padNames[p] + String::formatted (": peak %.2f rms %.3f", peak, rms));
            writeWav (dir.getChildFile ("preset_" + String (p) + ".wav"), a);
        }
    }
    { // hiljenee
        PumProcessor proc;
        auto a = render (proc, { { 0.05, 36, 127 }, { 0.06, 37, 127 }, { 0.07, 43, 127 } }, 5.0);
        float tail = 0;
        for (int n = (int) (4.0 * SR); n < a.getNumSamples(); ++n) tail = jmax (tail, std::abs (a.getSample (0, n)));
        check (tail < 1e-4f, String::formatted ("hiljenee: häntä %.6f", tail));
    }
    { // tila
        PumProcessor a, b;
        a.kit.pad[3].layer[1].v[pum::iGen].store (1.0f);
        a.kit.pad[3].layer[1].v[pum::iBodyHz].store (2345.0f);
        a.kit.pad[3].p[pum::pCategory].store ((float) pum::catSnare);
        a.kit.seq[3][5].store (2);
        a.padNames.set (3, "TESTI");
        MemoryBlock mb; a.getStateInformation (mb); b.setStateInformation (mb.getData(), (int) mb.getSize());
        check (std::abs (b.kit.pad[3].layer[1].v[pum::iBodyHz].load() - 2345.0f) < 0.1f && b.padNames[3] == "TESTI"
                   && (int) b.kit.pad[3].p[pum::pCategory].load() == pum::catSnare && b.kit.seq[3][5].load() == 2,
               String::formatted ("tila: body %.1f, nimi %s, seq %d", b.kit.pad[3].layer[1].v[pum::iBodyHz].load(), b.padNames[3].toRawUTF8(), (int) b.kit.seq[3][5].load()));
    }
    { // WAV-tallennus: numerointi, ei dialogeja
        PumProcessor proc;
        render (proc, { { 0.01, 37, 127 } }, 0.3);
        const auto out = dir.getChildFile ("wavs");
        out.deleteRecursively(); out.createDirectory();
        proc.setOutputFolder (out);
        const auto f1 = proc.saveWav (1), f2 = proc.saveWav (1);
        proc.kit.pad[1].p[pum::pCategory].store ((float) pum::catSnare);
        const auto f3 = proc.saveWav (1);
        check (f1.getFileName() == "clap001.wav" && f2.getFileName() == "clap002.wav" && f3.getFileName() == "snare001.wav",
               "tallennus: " + f1.getFileName() + ", " + f2.getFileName() + ", " + f3.getFileName());
        AudioFormatManager fm; fm.registerBasicFormats();
        if (auto r = std::unique_ptr<AudioFormatReader> (fm.createReaderFor (f1)))
        {
            AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, (int) r->lengthInSamples, 0, true, true);
            check (r->bitsPerSample == 24 && std::abs (b.getMagnitude (0, b.getNumSamples()) - Decibels::decibelsToGain (-0.3f)) < 0.01f && r->lengthInSamples > 4800,
                   String::formatted ("WAV: %d bit, %.0f ms, huippu %.3f", (int) r->bitsPerSample, r->lengthInSamples * 1000.0 / r->sampleRate, b.getMagnitude (0, b.getNumSamples())));
        }
        else check (false, "WAV ei aukea");
        const auto vars = proc.saveVariations (1, 8);
        check (vars.size() == 8 && vars.getLast().getFileName() == "snare009.wav", "variaatiot: " + String (vars.size()) + ", viimeinen " + vars.getLast().getFileName());
    }
    { // sekvensseri
        PumProcessor proc;
        proc.seqPlaying.store (true);
        auto a = render (proc, {}, 2.1);
        int onsets = 0; float prev = 0;
        for (int n = 0; n < a.getNumSamples(); n += 64)
        {
            float m = 0; for (int i = n; i < jmin (n + 64, a.getNumSamples()); ++i) m = jmax (m, std::abs (a.getSample (0, i)));
            if (m > 0.05f && prev < 0.01f) ++onsets;
            prev = m;
        }
        check (onsets >= 2, "sekvensseri: iskuja " + String (onsets));
    }
    { // generaattorien jatko (v0.22): WIRE DAMP, HOLD, hatin DECAY CURVE ja WIDTH, taputuksen SMEAR; 0 = ennallaan
        auto hitOf = [] (const char* name, std::initializer_list<std::pair<int, float>> ov, std::vector<float>& L, std::vector<float>& R)
        {
            pum::Engine eng (8); eng.prepare (SR);
            int si = 0; for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == name) si = i;
            auto lay = pum::makeStart (si);
            for (auto& o : ov) lay[0][(size_t) o.first] = o.second;
            pum::renderHit (eng, lay, 0.0f, 0.0f, 1.0f, 1000u, L, R);
        };
        auto zcRate = [] (const std::vector<float>& x, double a, double b) { int z = 0; for (size_t i = (size_t) (a * SR) + 1; i < (size_t) (b * SR) && i < x.size(); ++i) if (x[i - 1] < 0 && x[i] >= 0) ++z; return z / (b - a); };
        auto share = [] (const std::vector<float>& x) { double a = 0, b = 0; for (size_t i = 0; i < x.size(); ++i) { b += x[i] * x[i]; if (i < (size_t) (0.005 * SR)) a += x[i] * x[i]; } return a / std::max (1e-12, b); };
        auto side = [] (const std::vector<float>& L, const std::vector<float>& R) { double m = 0, s = 0; for (size_t i = 0; i < L.size(); ++i) { m += std::pow (0.5 * (L[i] + R[i]), 2.0); s += std::pow (0.5 * (L[i] - R[i]), 2.0); } return 10.0 * std::log10 ((s + 1e-20) / (m + 1e-20)); };
        std::vector<float> L0, R0, L1, R1;
        hitOf ("SNARE", { { pum::iSnWireDamp, 0.0f }, { pum::iSnHold, 0.0f } }, L0, R0); hitOf ("SNARE", { { pum::iSnWireDamp, 0.8f } }, L1, R1);
        check (zcRate (L1, 0.08, 0.14) < 0.75 * zcRate (L0, 0.08, 0.14), String::formatted ("virveli: WIRE DAMP tummentaa hännän (nollanylitykset %.0f -> %.0f / s)", zcRate (L0, 0.08, 0.14), zcRate (L1, 0.08, 0.14)));
        hitOf ("SNARE", { { pum::iSnHold, 25.0f } }, L1, R1);
        check (share (L1) < 0.7 * share (L0), String::formatted ("virveli: HOLD pienentää iskun osuutta (%.1f %% -> %.1f %%)", 100 * share (L0), 100 * share (L1)));
        hitOf ("909 CLOSED", {}, L0, R0); hitOf ("909 CLOSED", { { pum::iHatWidth, 0.5f } }, L1, R1);
        double monoDiff = 0; for (size_t i = 0; i < std::min (L0.size(), L1.size()); ++i) monoDiff = std::max (monoDiff, (double) std::abs ((L1[i] + R1[i]) - (L0[i] + R0[i])));
        check (side (L0, R0) < -80 && side (L1, R1) > -20 && side (L1, R1) < -8 && monoDiff < 1e-4, String::formatted ("hatti: WIDTH 50 %% = sivu / keski %.1f dB, monosumma ennallaan (%.1e)", side (L1, R1), monoDiff));
        auto tDb = [] (const std::vector<float>& x, double db) { float pk = 0; for (auto v : x) pk = std::max (pk, std::abs (v)); const float th = pk * (float) std::pow (10.0, -db / 20.0); size_t last = 0; for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i]) > th) last = i; return last * 1000.0 / SR; };
        hitOf ("909 CLOSED", { { pum::iHatCurve, 1.0f } }, L1, R1);
        check (tDb (L1, 40) / tDb (L1, 20) < 0.85 * tDb (L0, 40) / tDb (L0, 20), String::formatted ("hatti: DECAY CURVE kupera (t40 / t20 %.2f -> %.2f)", tDb (L0, 40) / tDb (L0, 20), tDb (L1, 40) / tDb (L1, 20)));
        hitOf ("909", {}, L0, R0); hitOf ("909", { { pum::iSmear, 0.7f } }, L1, R1);
        // purskeiden väli: hiljaisin 2 ms:n ikkuna 3-25 ms:n välillä suhteessa huippuun
        auto gap = [] (const std::vector<float>& x) { float pk = 0; for (auto v : x) pk = std::max (pk, std::abs (v)); double mn = 1e9; const int w = (int) (0.002 * SR);
            for (int a = (int) (0.003 * SR); a + w < (int) (0.025 * SR) && a + w < (int) x.size(); a += w / 2) { double e = 0; for (int i = a; i < a + w; ++i) e += x[(size_t) i] * x[(size_t) i]; mn = std::min (mn, std::sqrt (e / w)); } return 20 * std::log10 (mn / pk + 1e-9); };
        check (gap (L1) > gap (L0) + 6.0, String::formatted ("taputus: SMEAR täyttää purskeiden välit (hiljaisin väli %.1f -> %.1f dB)", gap (L0), gap (L1)));
        // TILT (4.12.): derivaatan energia / kokonaisenergia = kirkkaus; taso pysyy suunnilleen
        auto bright = [] (const std::vector<float>& x) { double d = 0, e = 0; for (size_t i = 1; i < x.size(); ++i) { d += std::pow (x[i] - x[i - 1], 2.0); e += x[i] * x[i]; } return 10 * std::log10 (d / std::max (1e-20, e)); };
        auto rms = [] (const std::vector<float>& x) { double e = 0; for (auto v : x) e += v * v; return 10 * std::log10 (e / std::max<size_t> (1, x.size()) + 1e-20); };
        std::vector<float> L2, R2;
        hitOf ("909", { { pum::iClapTilt, 6.0f } }, L1, R1); hitOf ("909", { { pum::iClapTilt, -6.0f } }, L2, R2);
        check (bright (L1) > bright (L0) + 0.6 && bright (L2) < bright (L0) - 1.2 && std::abs (rms (L1) - rms (L0)) < 4 && std::abs (rms (L2) - rms (L0)) < 4,
               String::formatted ("taputus: TILT +6 / -6 dB kirkastaa / tummentaa (%.1f / %.1f / %.1f dB), taso %.1f / %.1f dB", bright (L2), bright (L0), bright (L1), rms (L2) - rms (L0), rms (L1) - rms (L0)));
    }
    { // sekvensseri: haamu, rulla, 32 askelta, groove, VARY ja tila
        auto setup = [] (PumProcessor& pr)
        {
            for (auto& row : pr.kit.seq) for (auto& c : row) c.store (0);
            pr.kit.bpm.store (120.0f);
            if (auto* v = pr.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
            pr.kit.pad[12].layer[0].v[pum::iHatDecay].store (8.0f);   // 909 CLOSED hyvin lyhyeksi: iskut erottuvat
            pr.seqPlaying.store (true);
        };
        auto onsetsMs = [] (const AudioBuffer<float>& x)
        {
            std::vector<double> t; float prev = 0;
            for (int n = 0; n < x.getNumSamples(); n += 32)
            {
                float m = 0; for (int i = n; i < jmin (n + 32, x.getNumSamples()); ++i) m = jmax (m, std::abs (x.getSample (0, i)));
                if (m > 0.004f && prev < 0.002f) t.push_back (n * 1000.0 / SR);
                prev = m;
            }
            return t;
        };
        auto peakIn = [] (const AudioBuffer<float>& x, double a, double b)
        { float m = 0; for (int i = (int) (a * SR); i < jmin (x.getNumSamples(), (int) (b * SR)); ++i) m = jmax (m, std::abs (x.getSample (0, i))); return m; };
        namespace S = pum::steps;
        {   // v0.38 (erä 6): ehdot, todennäköisyys, mikroajoitus, rullat, polymetria, lukot, tila, MIDI
            PumProcessor pr; setup (pr);
            auto& K = pr.kit;
            auto cnt = [&] (int pad, long k0, long k1) { int n = 0; for (auto& h : pr.seqHits (k0, k1)) if (h.pad == pad) ++n; return n; };
            auto clear = [&] { for (int p = 0; p < pum::kPads; ++p) { K.trackLen[(size_t) p].store (0); for (int s = 0; s < pum::kSteps; ++s) { K.seq[(size_t) p][(size_t) s].store (0); K.seqx[(size_t) p][(size_t) s].reset(); } } K.fill.store (false); K.fillEvery.store (0); };
            clear();
            K.seq[12][0].store (S::make (S::lvOn)); K.seqx[12][0].cond.store (S::cd1of2);
            K.seq[12][4].store (S::make (S::lvOn)); K.seqx[12][4].cond.store (S::cdFirst);
            K.seq[12][8].store (S::make (S::lvOn)); K.seqx[12][8].cond.store (S::cdFill);
            K.seq[12][12].store (S::make (S::lvOn)); K.seqx[12][12].cond.store (S::cd4of4);
            const int c0 = cnt (12, 0, 64);                       // 1:2 x2, FIRST x1, FILL x0, 4:4 x1
            K.fillEvery.store (4); const int c1 = cnt (12, 0, 64);   // + fill neljännellä kierroksella
            K.fill.store (true); const int c2 = cnt (12, 0, 64);     // fill joka kierroksella
            const int cyc = pr.seqCycleSteps();
            check (c0 == 4 && c1 == 5 && c2 == 8 && cyc == 64, String::formatted ("sekvensseri: ehdot 1:2, FIRST, FILL, 4:4 (%d / %d / %d iskua 4 kierroksella, jakso %d askelta)", c0, c1, c2, cyc));
            clear();
            K.seq[12][0].store (S::make (S::lvOn)); K.seqx[12][0].prob.store (50);
            const int p50 = cnt (12, 0, 16 * 400);
            K.seqx[12][0].prob.store (0); const int p0 = cnt (12, 0, 16 * 50);
            K.seqx[12][0].prob.store (100); const int p100 = cnt (12, 0, 16 * 50);
            check (p50 > 160 && p50 < 240 && p0 == 0 && p100 == 50, String::formatted ("sekvensseri: todennäköisyys 50 %% -> %d / 400, 0 %% -> %d, 100 %% -> %d / 50", p50, p0, p100));
            clear();
            K.seq[12][4].store (S::make (S::lvOn)); K.seqx[12][4].micro.store (25);
            K.seq[11][8].store (S::make (S::lvOn, 4)); K.seqx[11][8].roll.store (S::makeRoll (S::rtAccel, true, 8));
            const auto hh = pr.seqHits (0, 16);
            bool rollOk = hh.size() == 9 && std::abs (hh[0].t - 4.25) < 1e-9;
            for (size_t i = 2; rollOk && i + 1 < hh.size(); ++i) rollOk = (hh[i + 1].t - hh[i].t) < (hh[i].t - hh[i - 1].t) && hh[i + 1].vel < hh[i].vel && hh[i].t < 9.0;
            check (rollOk, String::formatted ("sekvensseri: mikroajoitus +25 %% -> %.2f, rulla x8 kiihtyvä ja hiljenevä (%d iskua, välit %.3f .. %.3f)",
                                              hh.empty() ? 0.0 : hh[0].t, (int) hh.size() - 1, hh.size() > 2 ? hh[2].t - hh[1].t : 0.0, hh.size() > 8 ? hh[8].t - hh[7].t : 0.0));
            clear();
            K.seq[12][0].store (S::make (S::lvOn)); K.trackLen[12].store (3);
            K.seq[8][0].store (S::make (S::lvOn));
            const int poly = cnt (12, 0, 48), kick = cnt (8, 0, 48); const int cyc3 = pr.seqCycleSteps();
            K.seqx[12][0].cond.store (S::cd1of2); const int poly2 = cnt (12, 0, 48); const int cyc6 = pr.seqCycleSteps();
            check (poly == 16 && kick == 3 && poly2 == 8 && cyc3 == 48 && cyc6 == 48, String::formatted ("sekvensseri: raidan pituus 3 -> %d iskua 48 askeleella (kick %d), ehdolla 1:2 %d; jakso %d / %d", poly, kick, poly2, cyc3, cyc6));
            {   // MIDI-vienti: nuottien määrä = iskut jakson aikana
                const auto mf = pr.saveMidi();
                int notes = 0, note0 = -1; double lastT = 0;
                if (FileInputStream is (mf); is.openedOk())
                {
                    MidiFile m; if (m.readFrom (is)) for (int t = 0; t < m.getNumTracks(); ++t) for (auto* e : *m.getTrack (t)) if (e->message.isNoteOn()) { ++notes; if (note0 < 0) note0 = e->message.getNoteNumber(); lastT = e->message.getTimeStamp(); }
                }
                check (mf.existsAsFile() && notes == poly2 + kick && note0 >= pum::kFirstNote, String::formatted ("MIDI-vienti: %s, %d nuottia (odotus %d), viimeinen tikki %.0f", mf.getFileName().toRawUTF8(), notes, poly2 + kick, lastT));
                mf.deleteFile();
            }
            {   // parametrilukot: taso, panorointi ja kerroksen parametri vain lukitulla askeleella
                clear();
                for (int st : { 0, 4, 8, 12 }) K.seq[12][(size_t) st].store (S::make (S::lvOn));
                K.seqx[12][4].lt[0].store (S::ltLevel); K.seqx[12][4].lv[0].store (-20.0f);
                K.seqx[12][8].lt[0].store (S::ltPan); K.seqx[12][8].lv[0].store (1.0f);
                K.seqx[12][12].lt[1].store ((uint16_t) (S::ltLayer + 0 * pum::kLayerFloats + pum::iLevel)); K.seqx[12][12].lv[1].store (-20.0f);
                pr.seqPlaying.store (true);
                auto x = render (pr, {}, 1.95);
                auto pk = [&] (int chn, double a) { float m = 0; for (int i = (int) (a * SR); i < jmin (x.getNumSamples(), (int) ((a + 0.1) * SR)); ++i) m = jmax (m, std::abs (x.getSample (chn, i))); return m; };
                const float h0 = pk (0, 0.0), h4 = pk (0, 0.5), l8 = pk (0, 1.0), r8 = pk (1, 1.0), h12 = pk (0, 1.5);
                const float padLevelAfter = K.pad[12].layer[0].v[pum::iLevel].load();
                check (h4 < 0.2f * h0 && h4 > 0.03f * h0 && l8 < 0.15f * r8 && h12 < 0.2f * h0 && h12 > 0.03f * h0,
                       String::formatted ("parametrilukot: taso %.1f dB, pan vasen / oikea %.1f dB, kerroksen LEVEL %.1f dB; padin oma arvo ennallaan (%.1f)",
                                          20 * std::log10 (h4 / h0), 20 * std::log10 (jmax (1e-6f, l8) / r8), 20 * std::log10 (h12 / h0), padLevelAfter));
                // tila: lisätiedot ja raidan pituus säilyvät
                K.trackLen[5].store (7); K.seqx[12][4].prob.store (35); K.seqx[12][4].cond.store (S::cdNotFill); K.seqx[12][4].micro.store (-12); K.seqx[12][4].roll.store (S::makeRoll (S::rtDecel, false, 6)); K.fillEvery.store (8);
                MemoryBlock mb; pr.getStateInformation (mb);
                PumProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
                const auto a = K.seqx[12][4].get(), b = q.kit.seqx[12][4].get(); const auto c12 = q.kit.seqx[12][12].get();
                check (a.prob == b.prob && a.cond == b.cond && a.micro == b.micro && a.roll == b.roll && a.lt == b.lt && a.lv == b.lv && q.kit.trackLen[5].load() == 7 && q.kit.fillEvery.load() == 8
                       && c12.lt[0] == S::ltLayer + pum::iLevel && c12.lv[0] == -20.0f && q.kit.seqx[12][0].get().isDefault(),
                       "sekvensserin lisätiedot: tallennus ja lataus (todennäköisyys, ehto, mikroajoitus, rulla, lukot, raidan pituus, AUTOFILL)");
            }
        }
        {
            PumProcessor pr; setup (pr);
            pr.kit.seq[12][0].store (S::make (S::lvOn)); pr.kit.seq[12][8].store (S::make (S::lvGhost));
            auto x = render (pr, {}, 1.2);
            const float h = peakIn (x, 0.0, 0.1), g = peakIn (x, 1.0, 1.1);
            check (g > 0.0f && g < 0.4f * h, String::formatted ("sekvensseri: haamu hiljaisempi (%.1f dB)", 20 * std::log10 (g / h)));
        }
        {
            PumProcessor pr; setup (pr);
            pr.kit.seq[12][0].store (S::make (S::lvOn, 4)); pr.kit.seq[12][2].store (S::make (S::lvOn, 3, true));
            auto x = render (pr, {}, 0.45);
            const auto t = onsetsMs (x);
            String ts; for (auto v : t) ts << String (v, 0) << " ";
            check (t.size() == 7, "sekvensseri: rullat x4 ja x3 = 7 iskua (" + ts.trim() + ")");
        }
        {
            PumProcessor pr; setup (pr);
            pr.kit.seq[12][4].store (S::make (S::lvOn)); pr.kit.seq[12][20].store (S::make (S::lvOn));
            pr.kit.seqLen.store (16);
            const auto t16 = onsetsMs (render (pr, {}, 3.9));
            PumProcessor pr2; setup (pr2);
            pr2.kit.seq[12][4].store (S::make (S::lvOn)); pr2.kit.seq[12][20].store (S::make (S::lvOn)); pr2.kit.seqLen.store (32);
            const auto t32 = onsetsMs (render (pr2, {}, 3.9));
            // 16: askel 4 joka tahti (500, 2500 ms); 32: askeleet 4 ja 20 (500, 2500 ms) ja seuraava kierros 4500 > 3,9 s
            const bool ok16 = t16.size() == 2 && std::abs (t16[0] - 500) < 5 && std::abs (t16[1] - 2500) < 5;
            const bool ok32 = t32.size() == 2 && std::abs (t32[0] - 500) < 5 && std::abs (t32[1] - 2500) < 5;
            pr2.kit.seq[12][20].store (0);
            const auto t32b = onsetsMs (render (pr2, {}, 3.9));
            check (ok16 && ok32 && t32b.size() == 1, String::formatted ("sekvensseri: 32 askelta (16: %d iskua, 32: %d, ilman askelta 20: %d)", (int) t16.size(), (int) t32.size(), (int) t32b.size()));
        }
        {
            PumProcessor pr; setup (pr);
            pr.kit.seq[12][5].store (S::make (S::lvOn));
            const auto a0 = onsetsMs (render (pr, {}, 0.8));
            pr.kit.groove.store (1.0f);
            const auto a1 = onsetsMs (render (pr, {}, 0.8));
            const double d = a1.empty() || a0.empty() ? 0 : a1[0] - a0[0];
            check (std::abs (d - 0.211 * 125.0) < 3.0, String::formatted ("sekvensseri: GROOVE siirtää 16-osaa 6 (%.1f ms, odotus %.1f)", d, 0.211 * 125.0));
        }
        {   // VARY: puhdas funktio (tahti, padi, askel) -> sama tulos joka kerta; määrä 0 = ei muutosta
            int changed = 0, same = 1, zeroOk = 1;
            for (long bar = 0; bar < 16; ++bar)
                for (int st = 0; st < 16; ++st)
                {
                    const uint8_t v = (st % 2 == 0) ? S::make (S::lvGhost) : (st == 4 || st == 12 ? S::make (S::lvAccent) : 0);
                    const uint8_t a1 = S::vary (v, S::roSnare, 3, st, bar, 16, 1.0, 0x51u), a2 = S::vary (v, S::roSnare, 3, st, bar, 16, 1.0, 0x51u);
                    changed += a1 != v; same &= a1 == a2; zeroOk &= S::vary (v, S::roSnare, 3, st, bar, 16, 0.0, 0x51u) == v;
                    if (S::level (v) == S::lvAccent) same &= a1 == v;   // aksentit (2 ja 4) pysyvät
                }
            check (changed > 20 && same && zeroOk, String::formatted ("sekvensseri: VARY muuttaa %d / 256 askelta toistettavasti, aksentit pysyvät", changed));
        }
        {
            PumProcessor a; a.kit.seq[3][30].store (S::make (S::lvGhost, 3, true)); a.kit.seqLen.store (32); a.kit.groove.store (0.5f); a.kit.vary.store (0.25f);
            MemoryBlock mb; a.getStateInformation (mb);
            PumProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
            const uint8_t v = b.kit.seq[3][30].load();
            check (S::level (v) == S::lvGhost && S::hits (v) == 3 && S::crescendo (v) && b.kit.seqLen.load() == 32 && std::abs (b.kit.groove.load() - 0.5f) < 1e-4f && std::abs (b.kit.vary.load() - 0.25f) < 1e-4f,
                   "sekvensseri: tila (haamu, rulla, crescendo, 32 askelta, groove, vary)");
        }
        {   // SAVE LOOP: DNB-äänet padeille 1-6, generoitu break, 32 askelta 174 BPM -> WAV kuvion mittaisena, cue-pisteet ja luuppi
            PumProcessor pr;
            if (auto* v = pr.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
            const char* nm[] = { "DNB KICK", "DNB SNARE", "GHOST SNARE", "DNB HAT", "JUNGLE RIDE", "TIME STRETCH SNARE" };
            for (int p = 0; p < 6; ++p)
                for (int i = 0; i < (int) pum::starts().size(); ++i)
                    if (String (pum::starts()[(size_t) i].name) == nm[p])
                    {
                        const auto L = pum::makeStart (i);
                        for (int l = 0; l < pum::kLayers; ++l) pum::writeLayer (pr.kit.pad[(size_t) p].layer[(size_t) l], L[(size_t) l]);
                        pr.kit.pad[(size_t) p].p[pum::pCategory].store ((float) pum::starts()[(size_t) i].category);
                        pr.padNames.set (p, nm[p]);
                        if (auto fx = pum::starts()[(size_t) i].padFx)
                        { float f2[pum::kPadFloats]; for (int k = 0; k < pum::kPadFloats; ++k) f2[k] = pr.kit.pad[(size_t) p].p[(size_t) k].load();
                          fx (f2); for (int k = pum::pFxFirst; k <= pum::pFxLast; ++k) pr.kit.pad[(size_t) p].p[(size_t) k].store (f2[k]); }
                    }
            for (int p = 0; p < pum::kPads; ++p) { pr.kit.pad[(size_t) p].p[pum::pCategory].store ((float) (p < 6 ? (int) pr.kit.pad[(size_t) p].p[pum::pCategory].load() : pum::catFx)); for (auto& c : pr.kit.seq[(size_t) p]) c.store (0); }
            const auto pt = S::generate (S::bsAmen, 0.5, 11);
            for (int st = 0; st < 32; ++st)
            {
                pr.kit.seq[0][(size_t) st].store (pt.kick[(size_t) st]); pr.kit.seq[1][(size_t) st].store (pt.snare[(size_t) st]);
                pr.kit.seq[2][(size_t) st].store (pt.ghost[(size_t) st]); pr.kit.seq[3][(size_t) st].store (pt.hat[(size_t) st]);
            }
            pr.kit.seq[5][30].store (S::make (S::lvOn));   // aikavenytetty virveli toisen tahdin loppuun
            pr.kit.seqLen.store (32); pr.kit.bpm.store (174.0f); pr.kit.groove.store (0.5f);
            pr.kit.mix[pum::mRevLevel].store (-14.0f); pr.kit.pad[1].p[pum::pSendRev].store (0.15f);
            render (pr, {}, 0.1);   // valmistelu (näytetaajuus)
            pr.tempoNow.store (174.0);
            const auto out = dir.getChildFile ("loops"); out.deleteRecursively(); out.createDirectory();
            pr.setOutputFolder (out);
            const auto f = pr.saveLoop();
            WavAudioFormat wf;
            std::unique_ptr<AudioFormatReader> rd (wf.createReaderFor (new FileInputStream (f), true));
            const int expect = (int) std::lround (32 * 60.0 / 174.0 / 4.0 * SR);
            if (rd)
            {
                const auto md = rd->metadataValues;
                const int nc = md.getValue ("NumCuePoints", "0").getIntValue();
                check (std::abs ((int) rd->lengthInSamples - expect) <= 1 && nc >= 12 && md.getValue ("Loop0End", "0").getIntValue() == expect - 1,
                       String::formatted ("SAVE LOOP: %s, %d näytettä (odotus %d), %d cue-pistettä, luuppi %s",
                                          f.getFileName().toRawUTF8(), (int) rd->lengthInSamples, expect, nc, md.getValue ("Loop0End", "-").toRawUTF8()));
                f.copyFileTo (dir.getChildFile ("dnb_break_demo.wav"));
            }
            else check (false, "SAVE LOOP: WAV ei aukea (" + f.getFullPathName() + ")");
            {   // kuuntelunäytteet: sama break kuivana ja efekteillä (padien kompressorit, kaiku, viive, master)
                using namespace pum;
                pr.kit.groove.store (0.4f);
                for (int p = 0; p < 6; ++p) { pr.kit.pad[(size_t) p].p[pSendRev].store (0.0f); pr.kit.pad[(size_t) p].p[pSendDly].store (0.0f); }
                const auto dry = pr.saveLoop(); dry.copyFileTo (dir.getChildFile ("demo_break_dry.wav"));
                auto& K = pr.kit;
                // kick: FET-kompressori ja kevyt clip; virveli: VCA + kaiku; haamu: kaiku; hatti: leveys ja viive
                K.pad[0].p[pCompModel].store (1.0f); K.pad[0].p[pCompThr].store (-16.0f); K.pad[0].p[pCompRatio].store (4.0f); K.pad[0].p[pCompAtk].store (8.0f); K.pad[0].p[pCompRel].store (80.0f); K.pad[0].p[pCompMakeup].store (2.0f);
                K.pad[0].p[pClip].store (3.0f);
                K.pad[1].p[pCompModel].store (4.0f); K.pad[1].p[pCompThr].store (-18.0f); K.pad[1].p[pCompRatio].store (4.0f); K.pad[1].p[pCompMakeup].store (3.0f);
                K.pad[1].p[pSendRev].store (0.3f); K.pad[2].p[pSendRev].store (0.35f); K.pad[5].p[pSendRev].store (0.3f);
                K.pad[3].p[pSendDly].store (0.2f); K.pad[3].layer[0].v[iHatWidth].store (0.6f);
                K.mix[mRevType].store (1.0f); K.mix[mRevDecay].store (1.1f); K.mix[mRevLevel].store (-9.0f);
                K.mix[mDlyTime].store (2.0f); K.mix[mDlyFb].store (0.3f); K.mix[mDlyMode].store (1.0f); K.mix[mDlyLevel].store (-12.0f);
                K.mix[mCompModel].store (4.0f); K.mix[mCompThr].store (-14.0f); K.mix[mCompRatio].store (2.0f); K.mix[mCompMakeup].store (2.0f);
                K.mix[mMbLow].store (0.4f); K.mix[mMbMid].store (0.25f); K.mix[mMbHigh].store (0.35f);
                K.mix[mLimit].store (3.0f);
                const auto wet = pr.saveLoop(); wet.copyFileTo (dir.getChildFile ("demo_break_fx.wav"));
            }
        }
        for (int st = 0; st < S::bsCount; ++st)
        {
            const auto pt = S::generate (st, 0.6, 7);
            int k = 0, sn = 0; for (int i = 0; i < 32; ++i) { k += pt.kick[(size_t) i] != 0; sn += S::level (pt.snare[(size_t) i]) == S::lvAccent; }
            check (k >= 4 && sn >= 2 && S::level (pt.kick[0]) != 0, String::formatted ("break-generaattori %s: kick %d, virvelin aksentit %d", S::breakStyleName (st), k, sn));
        }
    }
    { // symbaalit: padit 13-16 = 909 CLOSED, OPEN, CRASH, RIDE (ROMit valmiina viestisäikeeltä)
        PumProcessor proc;
        if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
        // suljettu hatti häipyy itse ~170 ms:ssa (sovitettu oikeaan 909:ään 2.12.2026); -60 dB:n raja ~150 ms
        const double expectMs[] = { 150, 510, 940, 840 };
        for (int p = 12; p < 16; ++p)
        {
            auto a = render (proc, { { 0.05, pum::kFirstNote + p, 127 } }, 1.5);
            float peak = 0; bool finite = true; int last = 0;
            for (int n = 0; n < a.getNumSamples(); ++n)
            {
                const float v = std::abs (a.getSample (0, n)); finite &= std::isfinite (v); peak = jmax (peak, v);
                if (v > 1e-3f) last = n;
            }
            const double ms = (last / SR - 0.05) * 1000.0;
            check (finite && peak > 0.3f && peak <= 1.0f && std::abs (ms - expectMs[p - 12]) < 0.25 * expectMs[p - 12],
                   "pad " + String (p + 1) + " " + proc.padNames[p] + String::formatted (": peak %.2f, soi %.0f ms", peak, ms));
            writeWav (dir.getChildFile ("cymbal_" + String (p) + ".wav"), a);
        }
        // choke: pitkä avoin (ROM 1 s) katkeaa, kun suljettu soi (sama choke-ryhmä 1)
        proc.kit.pad[13].layer[0].v[pum::iHatRomLen].store (1.0f);
        proc.kit.pad[13].layer[0].v[pum::iHatDecay].store (3000.0f);
        proc.refreshRoms();
        auto energy = [] (const AudioBuffer<float>& a, double t0, double t1) {
            double e = 0; for (int n = (int) (t0 * SR); n < (int) (t1 * SR); ++n) e += a.getSample (0, n) * a.getSample (0, n); return e; };
        auto alone = render (proc, { { 0.05, pum::kFirstNote + 13, 127 } }, 1.0);
        auto choked = render (proc, { { 0.05, pum::kFirstNote + 13, 127 }, { 0.2, pum::kFirstNote + 12, 127 } }, 1.0);
        const double ea = energy (alone, 0.45, 0.9), ec = energy (choked, 0.45, 0.9);
        check (ea > 1e-3 && ec < ea * 1e-4, String::formatted ("choke: avoin %.4f -> %.8f suljetun jälkeen", ea, ec));
        // säädin muuttaa ROMia (uusi rakennus viestisäikeessä)
        proc.kit.pad[13].layer[0].v[pum::iHatTone].store (-0.8f);
        proc.refreshRoms();
        auto dark = render (proc, { { 0.05, pum::kFirstNote + 13, 127 } }, 0.5);
        double d = 0; for (int n = 0; n < dark.getNumSamples(); ++n) d = jmax (d, (double) std::abs (dark.getSample (0, n) - alone.getSample (0, n)));
        check (d > 0.05, String::formatted ("TONE muuttaa ROMin: suurin ero %.3f", d));
    }
    { // bassorummut: padit 9-12, 1/16-decay seuraa tempoa
        PumProcessor proc;
        if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
        for (int p = 8; p < 12; ++p)
        {
            auto a = render (proc, { { 0.05, pum::kFirstNote + p, 127 } }, 1.5);
            float peak = 0; bool finite = true;
            for (int n = 0; n < a.getNumSamples(); ++n) { const float v = std::abs (a.getSample (0, n)); finite &= std::isfinite (v); peak = jmax (peak, v); }
            check (finite && peak > 0.2f && peak <= 1.0f, "pad " + String (p + 1) + " " + proc.padNames[p] + String::formatted (": peak %.2f", peak));
            writeWav (dir.getChildFile ("kick_" + String (p) + ".wav"), a);
        }
        auto lenAt = [&] (double bpm) {
            proc.kit.bpm.store ((float) bpm);
            auto a = render (proc, { { 0.05, pum::kFirstNote + 10, 127 } }, 1.5);   // PSY KICK: decay 1,6 × 1/16
            int last = 0; for (int n = 0; n < a.getNumSamples(); ++n) if (std::abs (a.getSample (0, n)) > 1e-3f) last = n;
            return last / SR - 0.05; };
        const double l1 = lenAt (140.0), l2 = lenAt (70.0);
        check (l2 > 1.6 * l1 && l2 < 2.4 * l1, String::formatted ("PSY KICK: 1/16-decay seuraa tempoa: 140 BPM %.0f ms, 70 BPM %.0f ms", l1 * 1000, l2 * 1000));
    }
    { // lopun kompressori: kova ja hiljainen isku lähenevät toisiaan, vaimennus näkyy
        PumProcessor proc;
        auto ratioDb = [] (const AudioBuffer<float>& a) {
            const float p1 = a.getMagnitude (0, 0, (int) (0.5 * SR)), p2 = a.getMagnitude (0, (int) (0.6 * SR), (int) (0.5 * SR));
            return Decibels::gainToDecibels (p1 / jmax (1e-6f, p2)); };
        const std::vector<Ev> ev { { 0.05, 37, 127 }, { 0.65, 37, 45 } };   // padi 2 (padin 1 808-taputus kalibroitiin v0.26: pitkä hiljainen häntä, huippu lyhyt)
        const float r0 = ratioDb (render (proc, ev, 1.2));
        if (auto* v = proc.apvts.getParameter ("comp")) v->setValueNotifyingHost (0.7f);
        const auto b = render (proc, ev, 1.2);
        const float r1 = ratioDb (b);
        check (r1 < r0 - 1.0f && b.getMagnitude (0, b.getNumSamples()) <= 1.0f,
               String::formatted ("kompressori: kova/hiljainen %.1f -> %.1f dB, GR %.1f dB", r0, r1, proc.compGrDb.load()));
    }
    { // TYYLI-MODUULI: 80S ROM arpoo vain luetellut parametrit alueidensa sisällä
        auto L = pum::defaultLayer();
        const auto before = L;
        juce::Random rnd (7);
        const int n = pum::randomizeStyle (pum::rsRom80s, pum::gClap, [&] (int i) { return L[(size_t) i]; }, [&] (int i, float v) { L[(size_t) i] = v; },
                                           [&] { return rnd.nextFloat(); }, [] (int i) { return i == pum::iBits; });
        bool inRange = true, othersKept = true;
        for (const auto& r : pum::styleRanges (pum::rsRom80s))
            if (pum::descForGen (r.idx, pum::gClap) && r.idx != pum::iBits && (L[(size_t) r.idx] < r.lo - 0.5f || L[(size_t) r.idx] > r.hi + 0.5f)) inRange = false;
        for (int i = 0; i < pum::kLayerFloats; ++i)
        {
            bool listed = false;
            for (const auto& r : pum::styleRanges (pum::rsRom80s)) if (r.idx == i) listed = true;
            if ((! listed || i == pum::iBits) && L[(size_t) i] != before[(size_t) i]) othersKept = false;
        }
        check (n >= 8 && inRange && othersKept, String::formatted ("tyyli 80S ROM: %d parametria alueillaan, muut ja lukitut ennallaan", n));
        check (pum::machineCharFor (29400.0f, 8.0f) >= 0 && pum::machineCharFor (12345.0f, 8.0f) < 0, "lo-fi-konehahmot: tunnistus arvoista");
    }
    { // v0.39: PERC KELLO METAL (kello -> symbaali): spektri tihenee ja kirkastuu, lähtöpisteet soivat
        auto spec = [] (const std::vector<float>& x, double t0, int& dense, double& cent)
        {
            const int N = 8192; std::vector<std::complex<double>> a ((size_t) N);
            for (int i = 0; i < N; ++i) { const size_t j = (size_t) (t0 * SR) + (size_t) i; const double w = 0.5 - 0.5 * std::cos (2 * MathConstants<double>::pi * i / (N - 1)); a[(size_t) i] = j < x.size() ? x[j] * w : 0.0; }
            for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[(size_t) i], a[(size_t) j]); }
            for (int len = 2; len <= N; len <<= 1) { const auto wl = std::polar (1.0, -2 * MathConstants<double>::pi / len); for (int i = 0; i < N; i += len) { std::complex<double> w (1); for (int k = 0; k < len / 2; ++k) { auto u = a[(size_t) (i + k)], v = a[(size_t) (i + k + len / 2)] * w; a[(size_t) (i + k)] = u + v; a[(size_t) (i + k + len / 2)] = u - v; w *= wl; } } }
            double mx = 0, sw = 0, sf = 0; const int b0 = (int) (500.0 * N / SR), b1 = (int) (14000.0 * N / SR);
            for (int k = b0; k < b1; ++k) mx = std::max (mx, std::abs (a[(size_t) k]));
            dense = 0; for (int k = b0; k < b1; ++k) { const double m = std::abs (a[(size_t) k]); if (m > mx * 0.0316) ++dense; sw += m * m; sf += m * m * k * SR / N; }   // -30 dB
            cent = sf / std::max (1e-20, sw);
        };
        auto hit = [] (std::initializer_list<std::pair<int, float>> ov, std::vector<float>& L, std::vector<float>& R)
        {
            pum::Engine eng (8); eng.prepare (SR);
            std::array<pum::LayerSnap, pum::kLayers> lay; for (auto& l : lay) l = pum::emptyLayer();
            lay[0] = pum::st::perc (kdrum::Perc::mKello, { { pum::iPcTune, 520 }, { pum::iPcDecay, 2500 } });
            for (auto& o : ov) lay[0][(size_t) o.first] = o.second;
            pum::renderHit (eng, lay, 0.0f, 0.0f, 1.0f, 77u, L, R);
        };
        std::vector<float> L0, R0, L1, R1; int d0 = 0, d1 = 0; double c0 = 0, c1 = 0;
        hit ({}, L0, R0); hit ({ { pum::iPcMetal, 1.0f } }, L1, R1);
        spec (L0, 0.05, d0, c0); spec (L1, 0.05, d1, c1);
        bool fin = true; float pk1 = 0; for (auto v : L1) { fin &= std::isfinite (v); pk1 = std::max (pk1, std::abs (v)); }
        check (fin && d1 > 4 * d0 && c1 > 1.5 * c0 && pk1 < 1.0f, String::formatted ("PERC KELLO METAL: tiheys %d -> %d taajuuskaistaa (-30 dB), painopiste %.0f -> %.0f Hz, huippu %.2f", d0, d1, c0, c1, pk1));
        int ok = 0, all = 0; String pks;
        for (int i = 0; i < (int) pum::starts().size(); ++i)
            if (String (pum::starts()[(size_t) i].group) == "KELLO METAL")
            {
                ++all; pum::Engine eng (8); eng.prepare (SR); std::vector<float> L, R;
                pum::renderHit (eng, pum::makeStart (i), 0.0f, 0.0f, 1.0f, 5u, L, R);
                float pk = 0; for (size_t n = 0; n < L.size(); ++n) pk = std::max ({ pk, std::abs (L[n]), std::abs (R[n]) });
                pks << String (20 * std::log10 (std::max (1e-6f, pk)), 1) << " ";
                if (pk > 0.1f && pk <= 1.0f) ++ok;
            }
        check (all == 5 && ok == all, String::formatted ("KELLO METAL -lähtöpisteet: %d / %d soi (huiput dBFS: ", ok, all) + pks.trim() + ")");
        // kickin HOLD-versiot: runko (10-60 ms) voimakkaampi kuin perusversiossa, pituus (-40 dB) lähes sama
        auto kickOf = [] (const char* name, std::vector<float>& L)
        {
            pum::Engine eng (8); eng.prepare (SR); std::vector<float> R;
            for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == name) { pum::renderHit (eng, pum::makeStart (i), 0.0f, 0.0f, 1.0f, 9u, L, R); return; }
        };
        auto rmsIn = [] (const std::vector<float>& x, double a, double b) { double e = 0; int n = 0; for (size_t i = (size_t) (a * SR); i < (size_t) (b * SR) && i < x.size(); ++i, ++n) e += x[i] * x[i]; return std::sqrt (e / std::max (1, n)); };
        auto len40 = [] (const std::vector<float>& x) { float pk = 0; for (auto v : x) pk = std::max (pk, std::abs (v)); size_t last = 0; for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i]) > pk * 0.01f) last = i; return 1000.0 * last / SR; };
        String hs; bool hok = true;
        for (auto pr : { std::pair<const char*, const char*> { "PSY KICK 47", "PSY KICK 47 HOLD" }, { "TRANCE KICK", "TRANCE KICK HOLD" }, { "DNB KICK", "DNB KICK HOLD" } })
        {
            std::vector<float> a, b; kickOf (pr.first, a); kickOf (pr.second, b);
            const double ra = rmsIn (a, 0.01, 0.06) / std::max (1e-9, rmsIn (a, 0.0, 0.01)), rb = rmsIn (b, 0.01, 0.06) / std::max (1e-9, rmsIn (b, 0.0, 0.01));
            const double la = len40 (a), lb = len40 (b);
            float pk = 0; for (auto v : b) pk = std::max (pk, std::abs (v));
            hok &= ! b.empty() && rb > ra * 1.05 && std::abs (lb - la) < 0.25 * la && pk > 0.1f && pk <= 1.0f;
            hs << String (pr.second) << String::formatted (": runko %+.1f dB, pituus %.0f -> %.0f ms, huippu %.1f dBFS; ", 20 * std::log10 (rb / ra), la, lb, 20 * std::log10 (pk));
        }
        check (hok, "kickin HOLD-versiot: " + hs.trimEnd());
    }
    { // v0.39: paluuväylien sidechain (REV / DLY vaimenevat lähdepadin iskusta) ja mittari
        auto run = [] (int revSrc, int dlySrc, float endT, float& scRev)
        {
            PumProcessor g;
            if (auto* v = g.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
            auto& K = g.kit;
            K.pad[0].p[pum::pSendRev].store (1.0f); K.pad[0].p[pum::pSendDly].store (1.0f); K.pad[0].p[pum::pSendPre].store (1.0f); K.pad[0].p[pum::pMute].store (1.0f);
            K.pad[8].p[pum::pMute].store (1.0f);   // lähdepadi ei itse kuulu
            K.mix[pum::mRevDecay].store (3.0f); K.mix[pum::mRevType].store (2.0f); K.mix[pum::mDlyFb].store (0.7f);
            K.mix[pum::mRevScSrc].store ((float) revSrc); K.mix[pum::mDlyScSrc].store ((float) dlySrc);
            K.mix[pum::mRevScDepth].store (18.0f); K.mix[pum::mDlyScDepth].store (18.0f);
            auto a = render (g, { { 0.01, pum::kFirstNote + 0, 127 }, { 0.6, pum::kFirstNote + 8, 127 } }, endT);
            scRev = g.scDb[pum::kPads].load();
            return a;
        };
        auto rms = [] (const AudioBuffer<float>& x, double t0, double t1) { return x.getRMSLevel (0, (int) (t0 * SR), (int) ((t1 - t0) * SR)); };
        float m0 = 0, m1 = 0, mEnd = 0;
        const auto off = run (0, 0, 0.75f, m0), on = run (9, 9, 0.75f, m1);
        run (9, 9, 0.64f, mEnd);
        const float before = rms (on, 0.45, 0.58) / std::max (1e-9f, rms (off, 0.45, 0.58)), after = rms (on, 0.62, 0.70) / std::max (1e-9f, rms (off, 0.62, 0.70));
        check (std::abs (Decibels::gainToDecibels (before)) < 0.5f && Decibels::gainToDecibels (after) < -10.0f && mEnd > 8.0f && m0 < 0.01f,
               String::formatted ("paluuväylien sidechain: ennen iskua %.1f dB, iskun jälkeen %.1f dB (syvyys 18), mittari %.1f dB", Decibels::gainToDecibels (before), Decibels::gainToDecibels (after), mEnd));
    }
    { // 80-luvun ROM-lähtöpisteet soivat
        int ok = 0, all = 0;
        for (int i = 0; i < (int) pum::starts().size(); ++i)
            if (String (pum::starts()[(size_t) i].group) == "ROM 80S")
            {
                ++all;
                PumProcessor proc;
                if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
                const auto L = pum::makeStart (i);
                for (int l = 0; l < pum::kLayers; ++l) pum::writeLayer (proc.kit.pad[0].layer[(size_t) l], L[(size_t) l]);
                auto a = render (proc, { { 0.01, pum::kFirstNote + 0, 127 } }, 0.6);
                const float pk = a.getMagnitude (0, a.getNumSamples());
                if (pk > 0.1f && pk <= 1.0f) ++ok;
            }
        check (all >= 15 && ok == all, String::formatted ("ROM 80S -lähtöpisteet: %d / %d soi", ok, all));
    }
    { // HARDWARE-lähtöpisteet: soivat, ja kickien pituus ja loppusävel vastaavat mittauksia (SAMPLEPAKETIT.md)
        struct Target { const char* name; double t60, hz150; };
        const Target tg[] = { { "JOMOX KICK", 322, 41 }, { "TR-8 KICK", 296, 58 }, { "DRUMBRUTE KICK", 547, 55 }, { "NORD KICK", 516, 63 } };
        int ok = 0, all = 0, fit = 0, fitAll = 0;
        for (int i = 0; i < (int) pum::starts().size(); ++i)
        {
            const auto& st = pum::starts()[(size_t) i];
            if (String (st.group) != "HARDWARE") continue;
            ++all;
            PumProcessor proc;
            if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
            const auto L = pum::makeStart (i);
            for (int l = 0; l < pum::kLayers; ++l) pum::writeLayer (proc.kit.pad[0].layer[(size_t) l], L[(size_t) l]);
            auto a = render (proc, { { 0.01, pum::kFirstNote + 0, 127 } }, 1.5);
            const float pk = a.getMagnitude (0, a.getNumSamples());
            if (pk > 0.1f && pk <= 1.0f) ++ok;
            for (const auto& t : tg)
                if (String (st.name) == t.name)
                {
                    ++fitAll;
                    // -60 dB (2 ms RMS-ikkunat) ja sävel 140-160 ms nollakohdista
                    const int w = (int) (0.002 * SR), s0 = (int) (0.01 * SR);
                    float emax = 0; std::vector<float> e;
                    for (int k = s0; k + w < a.getNumSamples(); k += w) { e.push_back (a.getRMSLevel (0, k, w)); emax = jmax (emax, e.back()); }
                    int ip = 0; for (int k = 0; k < (int) e.size(); ++k) if (e[(size_t) k] == emax) { ip = k; break; }
                    int k60 = (int) e.size(); for (int k = ip; k < (int) e.size(); ++k) if (e[(size_t) k] < emax * 0.001f) { k60 = k; break; }
                    const double t60 = k60 * 2.0;
                    const int a0 = s0 + (int) (0.12 * SR), a1 = s0 + (int) (0.18 * SR);
                    std::vector<double> z;
                    for (int k = a0; k < a1; ++k) if (a.getSample (0, k) < 0 && a.getSample (0, k + 1) >= 0) z.push_back (k - a.getSample (0, k) / (a.getSample (0, k + 1) - a.getSample (0, k)));
                    const double hz = z.size() > 1 ? SR * (double) (z.size() - 1) / (z.back() - z.front()) : 0.0;
                    const bool good = std::abs (t60 / t.t60 - 1.0) < 0.35 && std::abs (hz / t.hz150 - 1.0) < 0.2;
                    if (good) ++fit;
                    std::printf ("        %-16s -60 dB %4.0f ms (mitattu %3.0f), 120-180 ms %5.1f Hz (mitattu %2.0f)\n", t.name, t60, t.t60, hz, t.hz150);
                }
        }
        check (all >= 13 && ok == all, String::formatted ("HARDWARE-lähtöpisteet: %d / %d soi", ok, all));
        check (fit == fitAll && fitAll == 4, String::formatted ("HARDWARE-kickit vastaavat mittauksia (%d / %d)", fit, fitAll));
    }
    { // TRANCE-lähtöpisteet: pituudet ja kickin loppusävel vastaavat Trance Basics -paketin mediaaneja
        struct Target { const char* name; double t60, t20, hz; };
        const Target tg[] = { { "TRANCE KICK", 228, 77, 54 }, { "TRANCE KICK LONG", 420, 0, 0 }, { "TRANCE KICK SHORT", 121, 0, 0 },
                              { "TRANCE SNARE", 148, 0, 0 }, { "TRANCE CLAP", 208, 0, 0 }, { "TRANCE OPEN HAT", 378, 0, 0 }, { "TRANCE CLOSED HAT", 121, 0, 0 },
                              { "PSY KICK DEEP", 308, 69, 38.5 }, { "PSY KICK LOW", 372, 0, 33 }, { "PSY KICK HIGH", 281, 0, 45 },
                              { "DNB KICK", 140, 0, 60 }, { "JUNGLE KICK", 176, 0, 0 }, { "JUMP UP KICK", 148, 45, 0 }, { "SUB KICK", 693, 0, 0 },
                              { "DNB SNARE", 155, 0, 0 }, { "JUNGLE SNARE", 170, 0, 0 }, { "DNB HAT", 97, 0, 0 }, { "JUNGLE HAT", 83, 0, 0 },
                              { "PSY KICK 47", 0, 0, 47 }, { "PSY KICK HEAD", 0, 0, 0 },   // videon sweet spot (ei mitattu): vain sävel
                              { "TECHNO KICK", 141, 57, 0 }, { "TECHNO SNARE", 178, 0, 0 }, { "TECHNO CLAP", 302, 0, 0 },
                              { "TECHNO CLOSED HAT", 57, 0, 0 }, { "TECHNO OPEN HAT", 196, 0, 0 } };
        int fit = 0, n = 0;
        for (const auto& t : tg)
            for (int i = 0; i < (int) pum::starts().size(); ++i)
                if (String (pum::starts()[(size_t) i].name) == t.name)
                {
                    ++n;
                    PumProcessor proc;
                    if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
                    const auto L = pum::makeStart (i);
                    for (int l = 0; l < pum::kLayers; ++l) pum::writeLayer (proc.kit.pad[0].layer[(size_t) l], L[(size_t) l]);
                    auto a = render (proc, { { 0.01, pum::kFirstNote + 0, 127 } }, 1.5);
                    const int w = (int) (0.002 * SR), s0 = (int) (0.01 * SR);
                    float emax = 0; std::vector<float> e;
                    for (int k = s0; k + w < a.getNumSamples(); k += w) { e.push_back (a.getRMSLevel (0, k, w)); emax = jmax (emax, e.back()); }
                    int ip = 0; for (int k = 0; k < (int) e.size(); ++k) if (e[(size_t) k] == emax) { ip = k; break; }
                    auto drop = [&] (float r) { for (int k = ip; k < (int) e.size(); ++k) if (e[(size_t) k] < emax * r) return k * 2.0; return e.size() * 2.0; };
                    const double t60 = drop (0.001f), t20 = drop (0.1f);
                    double hz = 0;
                    if (t.hz > 0)
                    {
                        std::vector<double> z; const int a0 = s0 + (int) (0.09 * SR), a1 = s0 + (int) (0.18 * SR);
                        for (int k = a0; k < a1; ++k) if (a.getSample (0, k) < 0 && a.getSample (0, k + 1) >= 0) z.push_back (k - a.getSample (0, k) / (a.getSample (0, k + 1) - a.getSample (0, k)));
                        hz = z.size() > 1 ? SR * (double) (z.size() - 1) / (z.back() - z.front()) : 0.0;
                    }
                    const bool good = (t.t60 <= 0 || std::abs (t60 / t.t60 - 1.0) < 0.3) && (t.t20 <= 0 || std::abs (t20 / t.t20 - 1.0) < 0.35) && (t.hz <= 0 || std::abs (hz / t.hz - 1.0) < 0.1);
                    if (good) ++fit;
                    std::printf ("        %-18s -60 dB %4.0f ms (%3.0f)  -20 dB %4.0f (%3.0f)  %5.1f Hz (%2.0f)\n", t.name, t60, t.t60, t20, t.t20, hz, t.hz);
                }
        check (n == 25 && fit == n, String::formatted ("TRANCE-, PSY- ja TECHNO-lähtöpisteet vastaavat mittauksia (%d / %d)", fit, n));
    }
    { // SAMPLER-MODUULI: sample tiedostosta, soitto, jako, tallennus ja lataus
        const File wav = dir.getChildFile ("test_kick_in.wav");
        {
            AudioBuffer<float> k (1, (int) (0.5 * SR));
            for (int n = 0; n < k.getNumSamples(); ++n)
            {
                const double t = n / SR;
                k.setSample (0, n, (float) (0.8 * std::sin (2 * MathConstants<double>::pi * 55.0 * t) * std::exp (-t * 7.0) + (t < 0.004 ? 0.6 * std::sin (n * 1.7) : 0.0)));
            }
            writeWav (wav, k);
        }
        PumProcessor proc;
        if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
        const auto err = proc.loadSample (0, 1, wav);
        const auto* d = proc.sampleBank.get ((int) proc.kit.pad[0].layer[1].v[pum::iSmId].load());
        check (err.isEmpty() && d != nullptr && std::abs (d->rootHz - 55.0) < 1.0 && d->splitFound,
               String::formatted ("sampleri: lataus ja analyysi (perussävel %.1f Hz, jako %.1f ms)", d ? d->rootHz : 0.0, d ? d->splitMs : 0.0));
        for (int l : { 0, 2, 3 }) proc.kit.pad[0].layer[(size_t) l].v[pum::iMute].store (1.0f);
        auto a = render (proc, { { 0.05, pum::kFirstNote + 0, 127 } }, 0.8);
        const float pk = a.getMagnitude (0, a.getNumSamples());
        check (pk > 0.2f && pk <= 1.0f, String::formatted ("sampleri: soi (huippu %.2f)", pk));
        proc.kit.pad[0].layer[1].v[pum::iSmSplit].store (1.0f);
        proc.kit.pad[0].layer[1].v[pum::iSmListen].store (2.0f);   // vain runko
        auto b = render (proc, { { 0.05, pum::kFirstNote + 0, 127 } }, 0.8);
        check (b.getMagnitude (0, (int) (0.051 * SR)) < 1e-4f && b.getMagnitude (0, b.getNumSamples()) > 0.1f, "sampleri: vain runko (alku hiljaa)");
        MemoryBlock mb; proc.getStateInformation (mb);
        PumProcessor proc2; proc2.setStateInformation (mb.getData(), (int) mb.getSize());
        const auto* d2 = proc2.sampleBank.get ((int) proc2.kit.pad[0].layer[1].v[pum::iSmId].load());
        check (d2 != nullptr && d2->length == d->length, "sampleri: tila tallentuu ja sample latautuu uudelleen");
        {   // upotus: tiedosto poistetaan, kitti soi silti (FLAC tilan sisällä)
            const File moved = dir.getChildFile ("test_kick_moved.wav");
            wav.copyFileTo (moved);
            PumProcessor q; q.loadSample (0, 1, moved);
            MemoryBlock qb; q.getStateInformation (qb);
            moved.deleteFile();
            PumProcessor q2; q2.setStateInformation (qb.getData(), (int) qb.getSize());
            const auto* e2 = q2.sampleBank.get ((int) q2.kit.pad[0].layer[1].v[pum::iSmId].load());
            double maxErr = 0;
            if (e2 && e2->length == d->length) for (int i = 0; i < d->length; ++i) maxErr = std::max (maxErr, (double) std::abs (e2->ch[0][(size_t) i] - d->ch[0][(size_t) i]));
            check (e2 != nullptr && e2->length == d->length && maxErr < 1e-5 && ! moved.existsAsFile(),
                   String::formatted ("sampleri: upotettu sample latautuu ilman tiedostoa (ero %.1e, tila %d kt)", maxErr, (int) (qb.getSize() / 1024)));
        }
        {   // v0.10.0: rungon ketju ja laatukytkin tallentuvat; vanha (448 arvon) kerros saa neutraalit oletukset
            auto& L = proc.kit.pad[0].layer[1].v;
            L[pum::iSmListen].store (0.0f);
            L[pum::iSmBodyCh + pum::cClip].store (18.0f); L[pum::iSmInterp].store (1.0f);
            auto c = render (proc, { { 0.05, pum::kFirstNote + 0, 127 } }, 0.8);
            const float pc = c.getMagnitude (0, c.getNumSamples());
            auto rmsOf = [] (const AudioBuffer<float>& x, double t0, double t1) { return x.getRMSLevel (0, (int) (t0 * SR), (int) ((t1 - t0) * SR)); };
            check (rmsOf (c, 0.2, 0.4) > 1.5f * rmsOf (a, 0.2, 0.4) && pc < 1.3f, String::formatted ("sampleri: rungon clipperi tiheyttää (rms %.3f -> %.3f)", rmsOf (a, 0.2, 0.4), rmsOf (c, 0.2, 0.4)));
            MemoryBlock m2; proc.getStateInformation (m2);
            PumProcessor p3; p3.setStateInformation (m2.getData(), (int) m2.getSize());
            check (p3.kit.pad[0].layer[1].v[pum::iSmBodyCh + pum::cClip].load() == 18.0f && p3.kit.pad[0].layer[1].v[pum::iSmInterp].load() == 1.0f, "sampleri: ketju ja laatukytkin tallentuvat");
            // vanha tila: katkaistaan kerrokset 448 arvoon
            auto x = AudioProcessor::getXmlFromBinary (m2.getData(), (int) m2.getSize());
            for (auto* pe : x->getChildWithTagNameIterator ("PAD"))
                for (auto* le : pe->getChildWithTagNameIterator ("LAYER"))
                {
                    auto t = StringArray::fromTokens (le->getStringAttribute ("v"), " ,", ""); t.removeEmptyStrings();
                    t.removeRange (448, t.size()); le->setAttribute ("v", t.joinIntoString (","));
                }
            MemoryBlock m3; AudioProcessor::copyXmlToBinary (*x, m3);
            PumProcessor p4; p4.setStateInformation (m3.getData(), (int) m3.getSize());
            const auto& V = p4.kit.pad[0].layer[1].v;
            check (V[pum::iSmInterp].load() == 0.0f && V[pum::iSmBodyCh + pum::cClip].load() == 0.0f && V[pum::iSmBodyCh + pum::cRatio].load() == 1.0f
                   && V[pum::iSmHitCh + pum::cMidQ].load() == 1.0f,
                   "sampleri: vanha kitti (448 arvoa) saa neutraalit oletukset");
        }
        writeWav (dir.getChildFile ("sample_body.wav"), b);
    }
    { // LOGIC-MODUULI: MIDI-paikat, todennäköisyys, mutaatio
        namespace lg = pum::logic;
        auto rmsAt = [] (const AudioBuffer<float>& x, double t0, double t1) { return x.getRMSLevel (0, (int) (t0 * SR), (int) ((t1 - t0) * SR)); };
        PumProcessor proc;
        if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
        auto ex = lg::makeExample (0); ex[lg::lOn] = 0.0f;   // DIVIDERS; pää-LOGIC pois
        proc.logic.load (ex); proc.storeLogicSlot (0);
        proc.logic.load (lg::defaults());                    // editori tyhjäksi: paikka soi silti
        const int base = 24;
        auto none = render (proc, {}, 2.0);
        auto hold = render (proc, { { 0.05, base, 100 } }, 2.0);
        check (rmsAt (none, 0, 2) < 1e-6f && rmsAt (hold, 0.1, 2.0) > 0.01f, String::formatted ("logiikka: MIDI-paikka soi ilman sekvensseriä (rms %.3f)", rmsAt (hold, 0.1, 2.0)));
        auto rel = render (proc, { { 0.05, base, 100 }, { 0.6, base, 0 } }, 2.5);
        check (rmsAt (rel, 1.6, 2.5) < 1e-4f && rmsAt (rel, 0.1, 0.6) > 0.01f, "logiikka: HOLD, nuotin vapautus pysäyttää");
        proc.logic.set (lg::lSlotMode, 1.0f);   // LATCH
        auto lat = render (proc, { { 0.05, base, 100 }, { 0.6, base, 0 } }, 2.0);
        check (rmsAt (lat, 1.2, 2.0) > 0.01f, "logiikka: LATCH jatkuu nuotin vapautuksen jälkeen");
        auto lat2 = render (proc, { { 0.05, base, 100 }, { 0.6, base, 100 } }, 2.5);
        check (rmsAt (lat2, 1.6, 2.5) < 1e-4f, "logiikka: LATCH, sama nuotti uudelleen pysäyttää");
        // paikan nuotti ei soita padia; tyhjä paikka ei tee mitään
        auto empty = render (proc, { { 0.05, base + 3, 100 } }, 1.0);
        check (rmsAt (empty, 0, 1) < 1e-6f, "logiikka: tyhjä paikka on hiljaa");
        // isännän nuotti ja paikka yhtä aikaa
        proc.logic.set (lg::lSlotMode, 0.0f);
        auto both = render (proc, { { 0.05, base, 100 }, { 0.3, pum::kFirstNote + 4, 127 } }, 1.0);
        check (both.getMagnitude (0, (int) (0.3 * SR), (int) (0.05 * SR)) > hold.getMagnitude (0, (int) (0.3 * SR), (int) (0.05 * SR)) + 1e-3f, "logiikka: isännän nuotit soivat paikan rinnalla");
        // todennäköisyys 0 = hiljaa
        auto zero = ex; for (int k = 0; k < lg::kLanes; ++k) zero[(size_t) lg::laneChance (k)] = 0.0f;
        proc.logic.load (zero); proc.storeLogicSlot (1);
        auto z = render (proc, { { 0.05, base + 1, 100 } }, 1.5);
        check (rmsAt (z, 0, 1.5) < 1e-6f, "logiikka: PROB 0 % = ei iskuja");
        // tila: paikat tallentuvat
        MemoryBlock mb; proc.getStateInformation (mb);
        PumProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p2.logicSlotUsed[0].load() && p2.logicSlotUsed[1].load() && ! p2.logicSlotUsed[2].load()
               && p2.logicSlots[1].get (lg::laneChance (0)) == 0.0f, "logiikka: MIDI-paikat tallentuvat");
        // mutaatio: kuvio muuttuu, tallennettu asetus ei; todennäköisyys 50 %
        {
            auto base0 = lg::makeExample (1);
            auto run = [] (const lg::Snap& s, int n) { lg::Player pl; std::vector<int> hits; for (long j = 0; j < n; ++j) { int h = 0; pl.stepAt (j, s, [&] (int pad, float) { h += 1 << (pad % 16); }); hits.push_back (h); } return hits; };
            auto plain = run (base0, 512);
            auto mut = base0; mut[lg::lMutate] = 1.0f; mut[lg::lMutDepth] = 3.0f;
            const auto copy = mut;
            auto m = run (mut, 512);
            int diff = 0; for (size_t i = 0; i < plain.size(); ++i) diff += plain[i] != m[i];
            check (diff > 20 && std::equal (copy.begin(), copy.end(), mut.begin()), String::formatted ("logiikka: MUTATE muuttaa kuviota (%d / 512 askelta eri)", diff));
            auto half = base0; for (int k = 0; k < lg::kLanes; ++k) half[(size_t) lg::laneChance (k)] = 0.5f;
            int full = 0, part = 0;
            { lg::Player a1, a2; for (long j = 0; j < 4096; ++j) { a1.stepAt (j, base0, [&] (int, float) { ++full; }); a2.stepAt (j, half, [&] (int, float) { ++part; }); } }
            check (part > 0.4 * full && part < 0.6 * full, String::formatted ("logiikka: PROB 50 %% soittaa noin puolet (%d / %d)", part, full));
        }
    }
    { // KEVYT VERSIO: tyhjät SAMPLE-padit; kitit kulkevat molempiin suuntiin muuttumattomina
        PumProcessor lite (true);
        bool allSample = true;
        for (auto& pd : lite.kit.pad) allSample &= (int) pd.layer[0].v[pum::iGen].load() == pum::gSample && (int) pd.layer[1].v[pum::iGen].load() == pum::gOff;
        const File wavL = dir.getChildFile ("test_kick_in.wav");
        lite.loadSample (2, 0, wavL);
        lite.kit.pad[2].layer[0].v[pum::iSmTune].store (-3.0f); lite.kit.pad[2].p[pum::pSendRev].store (0.25f);
        MemoryBlock lb; lite.getStateInformation (lb);
        PumProcessor full; full.setStateInformation (lb.getData(), (int) lb.getSize());
        const auto* fd = full.sampleBank.get ((int) full.kit.pad[2].layer[0].v[pum::iSmId].load());
        auto a1 = render (lite, { { 0.05, pum::kFirstNote + 2, 127 } }, 0.6);
        auto a2 = render (full, { { 0.05, pum::kFirstNote + 2, 127 } }, 0.6);
        float maxd = 0; for (int i = 0; i < a1.getNumSamples(); ++i) maxd = jmax (maxd, std::abs (a1.getSample (0, i) - a2.getSample (0, i)));
        check (allSample && fd != nullptr && full.kit.pad[2].layer[0].v[pum::iSmTune].load() == -3.0f && maxd < 1e-4f && a1.getMagnitude (0, 0, a1.getNumSamples()) > 0.05f,
               String::formatted ("kevyt versio: kitti avautuu täydessä Pumissa ja soi samoin (ero %.1e)", maxd));
        // täyden Pumin kitti kevyen kautta takaisin: synteesikerrokset säilyvät
        PumProcessor full2; MemoryBlock fb; full2.getStateInformation (fb);
        PumProcessor lite2 (true); lite2.setStateInformation (fb.getData(), (int) fb.getSize());
        MemoryBlock fb2; lite2.getStateInformation (fb2);
        PumProcessor full3; full3.setStateInformation (fb2.getData(), (int) fb2.getSize());
        bool same = true;
        for (int p = 0; p < pum::kPads; ++p) for (int l = 0; l < pum::kLayers; ++l) for (int i = 0; i < pum::kLayerFloats; ++i)
            same &= full2.kit.pad[(size_t) p].layer[(size_t) l].v[(size_t) i].load() == full3.kit.pad[(size_t) p].layer[(size_t) l].v[(size_t) i].load();
        check (same, "kevyt versio: täyden Pumin kitti kulkee kevyen kautta muuttumattomana");
        lite2.seqPlaying.store (true);   // sekvensseri ei soi kevyessä versiossa
        auto sq = render (lite2, {}, 1.0);
        check (sq.getMagnitude (0, sq.getNumSamples()) < 1e-6f, "kevyt versio: ei sekvensseriä");
    }
    { // MIXER-MODUULI: padin ketju, sendit, väylät, master, WAV ja tila
        auto tailMs = [] (const AudioBuffer<float>& x) { int last = 0; for (int i = 0; i < x.getNumSamples(); ++i) if (std::abs (x.getSample (0, i)) > 1e-4f) last = i; return last * 1000.0 / SR; };
        auto finitePk = [] (const AudioBuffer<float>& x) { float pk = 0; for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < x.getNumSamples(); ++i) { const float v = x.getSample (ch, i); if (! std::isfinite (v)) return 99.0f; pk = jmax (pk, std::abs (v)); } return pk; };
        PumProcessor proc;
        if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
        const int pad = 8;   // 909 KICK
        auto dry = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 3.0);
        auto& P = proc.kit.pad[(size_t) pad].p;
        P[pum::pSendRev].store (0.5f); proc.kit.mix[pum::mRevType].store (2.0f); proc.kit.mix[pum::mRevDecay].store (2.0f);
        auto wet = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 3.0);
        check (tailMs (wet) > tailMs (dry) + 400.0 && finitePk (wet) < 1.5f, String::formatted ("mikseri: HALL-send pidentää häntää (%.0f -> %.0f ms)", tailMs (dry), tailMs (wet)));
        // EQ: low shelf -18 dB 300 Hz:ssä vaimentaa kickin
        P[pum::pSendRev].store (0.0f);
        P[pum::pEq (0, pum::eqF)].store (300.0f); P[pum::pEq (0, pum::eqG)].store (-18.0f);
        auto eq = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 1.0);
        check (eq.getRMSLevel (0, 0, eq.getNumSamples()) < 0.4f * dry.getRMSLevel (0, 0, (int) (1.0 * SR)), String::formatted ("mikseri: padin EQ vaimentaa (rms %.3f -> %.3f)", dry.getRMSLevel (0, 0, (int) SR), eq.getRMSLevel (0, 0, eq.getNumSamples())));
        P[pum::pEq (0, pum::eqG)].store (0.0f);
        // vaiheenkiertäjä: ROTATE 90 muuttaa aaltomuotoa mutta ei energiaa; DISPERSE venyttää; BAND jättää yläpään
        {
            const auto dr = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 1.0);
            P[pum::pRotate].store (90.0f);
            const auto ro = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 1.0);
            const float r0 = dr.getRMSLevel (0, 0, dr.getNumSamples()), r1 = ro.getRMSLevel (0, 0, ro.getNumSamples());
            double diff = 0; for (int i = 0; i < dr.getNumSamples(); ++i) diff += std::abs (dr.getSample (0, i) - ro.getSample (0, i));
            diff /= dr.getNumSamples();
            check (std::abs (20 * std::log10 (r1 / r0)) < 0.3 && diff > 0.2 * r0 && finitePk (ro) < 1.5f,
                   String::formatted ("mikseri: ROTATE 90 säilyttää energian (%.2f dB) ja muuttaa aaltomuotoa (ero %.3f)", 20 * std::log10 (r1 / r0), diff));
            P[pum::pRotate].store (0.0f); P[pum::pDisperse].store (24.0f); P[pum::pDispHz].store (120.0f);
            const auto di = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 1.0);
            const float r2 = di.getRMSLevel (0, 0, di.getNumSamples());
            check (std::abs (20 * std::log10 (r2 / r0)) < 0.5 && finitePk (di) < 1.5f, String::formatted ("mikseri: DISPERSE 24 säilyttää energian (%.2f dB)", 20 * std::log10 (r2 / r0)));
            P[pum::pDisperse].store (0.0f);
        }
        // aikavenytys: TIME STRETCH SNARE (lähtöpiste + padin STRETCH) soi mitatun pituisena (~1 s, painopiste ~1 kHz)
        {
            PumProcessor ps;
            if (auto* v = ps.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
            int si = -1; for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == "TIME STRETCH SNARE") si = i;
            const auto L = pum::makeStart (jmax (0, si));
            for (int l = 0; l < pum::kLayers; ++l) pum::writeLayer (ps.kit.pad[2].layer[(size_t) l], L[(size_t) l]);
            const auto dryS = render (ps, { { 0.05, pum::kFirstNote + 2, 127 } }, 2.0);
            float f[pum::kPadFloats]; for (int i = 0; i < pum::kPadFloats; ++i) f[i] = ps.kit.pad[2].p[(size_t) i].load();
            if (si >= 0 && pum::starts()[(size_t) si].padFx) pum::starts()[(size_t) si].padFx (f);
            for (int i = pum::pFxFirst; i <= pum::pFxLast; ++i) ps.kit.pad[2].p[(size_t) i].store (f[i]);
            const auto wetS = render (ps, { { 0.05, pum::kFirstNote + 2, 127 } }, 2.0);
            auto t40 = [] (const AudioBuffer<float>& x) { float pk = x.getMagnitude (0, 0, x.getNumSamples()); int last = 0;
                for (int i = 0; i < x.getNumSamples(); ++i) if (std::abs (x.getSample (0, i)) > pk * 0.01f) last = i; return last * 1000.0 / SR - 50.0; };
            check (si >= 0 && t40 (wetS) > 3.0 * t40 (dryS) && t40 (wetS) > 600 && finitePk (wetS) < 1.5f,
                   String::formatted ("mikseri: TIME STRETCH SNARE venyy (-40 dB %.0f -> %.0f ms, mitattu ~1049)", t40 (dryS), t40 (wetS)));
        }
        // kompressorimallit: kaikki soivat äärellisinä ja vaimentavat
        bool allOk = true; float worstGr = 99;
        for (int m = 0; m < kfx::cmCount; ++m)
        {
            P[pum::pCompModel].store ((float) m); P[pum::pCompThr].store (-30.0f); P[pum::pCompRatio].store (8.0f);
            auto c = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 1.0);
            allOk &= finitePk (c) < 1.5f && c.getMagnitude (0, c.getNumSamples()) < dry.getMagnitude (0, dry.getNumSamples());
            worstGr = jmin (worstGr, proc.grPad[(size_t) pad].load());
        }
        check (allOk, "mikseri: padin kompressori, kaikki mallit vaimentavat ja ovat äärellisiä");
        P[pum::pCompRatio].store (1.0f);
        // master: monikaista + limitteri, huippu katon alla
        proc.kit.mix[pum::mMbLow].store (0.8f); proc.kit.mix[pum::mMbHigh].store (0.6f); proc.kit.mix[pum::mLimit].store (12.0f);
        auto ms = render (proc, { { 0.05, pum::kFirstNote + pad, 127 }, { 0.3, pum::kFirstNote + 1, 127 } }, 1.0);
        check (finitePk (ms) <= 0.97f && ms.getRMSLevel (0, 0, ms.getNumSamples()) > 0.01f, String::formatted ("mikseri: master-limitteri katto (huippu %.3f)", finitePk (ms)));
        proc.kit.mix[pum::mMbLow].store (0.0f); proc.kit.mix[pum::mMbHigh].store (0.0f); proc.kit.mix[pum::mLimit].store (0.0f);
        // viive: tahdistettu toisto 1/8 @ 120 BPM = 250 ms
        proc.kit.mix[pum::mDlyFb].store (0.0f); proc.kit.mix[pum::mDlyMode].store (0.0f); proc.kit.bpm.store (120.0f);
        proc.kit.pad[1].p[pum::pSendDly].store (1.0f);
        auto d1 = render (proc, { { 0.05, pum::kFirstNote + 1, 127 } }, 1.0);
        proc.kit.pad[1].p[pum::pSendDly].store (0.0f);
        auto d0 = render (proc, { { 0.05, pum::kFirstNote + 1, 127 } }, 1.0);
        const int at = (int) ((0.05 + 0.25) * SR);
        check (d1.getRMSLevel (0, at, (int) (0.02 * SR)) > 3.0f * d0.getRMSLevel (0, at, (int) (0.02 * SR)) + 1e-4f, "mikseri: viive 1/8 toistaa 250 ms:n kohdalla");
        // WAV sisältää kaiun hännän
        P[pum::pSendRev].store (0.5f);
        render (proc, { { 0.01, pum::kFirstNote + pad, 127 } }, 0.2);
        proc.setSetting ("outputFolder", dir.getChildFile ("mix_out").getFullPathName());
        dir.getChildFile ("mix_out").deleteRecursively(); dir.getChildFile ("mix_out").createDirectory();
        const auto f = proc.saveWav (pad);
        double wavMs = 0;
        AudioFormatManager fm; fm.registerBasicFormats();
        if (std::unique_ptr<AudioFormatReader> r { fm.createReaderFor (f) }) wavMs = r->lengthInSamples * 1000.0 / r->sampleRate;
        check (wavMs > tailMs (dry) + 400.0, String::formatted ("mikseri: WAV sisältää kaiun hännän (%.0f ms)", wavMs));
        // multi-out: padi OUT 3:een, pääväylä hiljaa (ilman sendiä); ilman väylää padi palaa pääväylälle
        {
            PumProcessor mo;
            if (auto* v = mo.apvts.getParameter ("volume")) v->setValueNotifyingHost (v->convertTo0to1 (0.0f));
            const bool enabled = mo.enableAllBuses();
            const int nch = mo.getTotalNumOutputChannels();
            mo.prepareToPlay (SR, 256);
            mo.kit.pad[(size_t) pad].p[pum::pOut].store (2.0f);   // OUT 3 = väylä 2 = kanavat 4-5
            AudioBuffer<float> b (nch, 256);
            float mainPk = 0, auxPk = 0, otherPk = 0;
            for (int blk = 0; blk < 120; ++blk)
            {
                MidiBuffer midi; if (blk == 2) midi.addEvent (MidiMessage::noteOn (1, pum::kFirstNote + pad, (uint8) 127), 0);
                b.clear(); mo.processBlock (b, midi);
                mainPk = jmax (mainPk, b.getMagnitude (0, 0, 256), b.getMagnitude (1, 0, 256));
                if (nch >= 6) auxPk = jmax (auxPk, b.getMagnitude (4, 0, 256), b.getMagnitude (5, 0, 256));
                for (int ch = 2; ch < nch; ++ch) if (ch != 4 && ch != 5) otherPk = jmax (otherPk, b.getMagnitude (ch, 0, 256));
            }
            check (enabled && nch == 16 && mainPk < 1e-6f && auxPk > 0.1f && otherPk < 1e-6f,
                   String::formatted ("mikseri: multi-out OUT 3 (kanavia %d, pää %.4f, OUT 3 %.3f, muut %.4f)", nch, mainPk, auxPk, otherPk));
            auto fallback = render (mo, { { 0.05, pum::kFirstNote + pad, 127 } }, 0.5);   // 2 kanavaa: väylät pois -> pääväylä
            check (fallback.getMagnitude (0, fallback.getNumSamples()) > 0.1f, "mikseri: ilman multi-out-väylää padi soi pääväylällä");
        }
        // ohitus: padin ja kaikkien efektien BYPASS palauttaa kuivan äänen (kaiun häntä pois)
        {
            render (proc, {}, 0.1);
            P[pum::pFxBypass].store (1.0f);
            auto byp = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 3.0);
            P[pum::pFxBypass].store (0.0f); proc.kit.mix[pum::mBypass].store (1.0f);
            auto all = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 3.0);
            proc.kit.mix[pum::mBypass].store (0.0f);
            auto on = render (proc, { { 0.05, pum::kFirstNote + pad, 127 } }, 3.0);
            check (tailMs (byp) < tailMs (dry) + 50.0 && tailMs (all) < tailMs (dry) + 50.0 && tailMs (on) > tailMs (dry) + 400.0,
                   String::formatted ("mikseri: FX CHAIN ja ALL FX -ohitus (%.0f / %.0f ms, päällä %.0f ms)", tailMs (byp), tailMs (all), tailMs (on)));
        }
        // tila: tallennus ja lataus, vanha tila saa oletukset
        P[pum::pCompModel].store (3.0f); proc.kit.mix[pum::mRevType].store (1.0f);
        MemoryBlock mb; proc.getStateInformation (mb);
        PumProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p2.kit.pad[(size_t) pad].p[pum::pSendRev].load() == 0.5f && p2.kit.pad[(size_t) pad].p[pum::pCompModel].load() == 3.0f
               && p2.kit.mix[pum::mRevType].load() == 1.0f, "mikseri: padin ketju ja mikseri tallentuvat");
        auto x = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        if (auto* me = x->getChildByName ("MIX")) x->removeChildElement (me, true);
        for (auto* pe : x->getChildWithTagNameIterator ("PAD"))
        {
            auto t = StringArray::fromTokens (pe->getStringAttribute ("p"), ",", ""); t.removeRange (16, t.size()); pe->setAttribute ("p", t.joinIntoString (","));
        }
        MemoryBlock m3; AudioProcessor::copyXmlToBinary (*x, m3);
        PumProcessor p3; p3.setStateInformation (m3.getData(), (int) m3.getSize());
        check (p3.kit.pad[(size_t) pad].p[pum::pSendRev].load() == 0.0f && p3.kit.pad[(size_t) pad].p[pum::pCompRatio].load() == 1.0f
               && p3.kit.pad[(size_t) pad].p[pum::pEq (1, pum::eqF)].load() == 1000.0f && p3.kit.mix[pum::mRevType].load() == 0.0f && p3.kit.mix[pum::mMbXHi].load() == 2500.0f,
               "mikseri: vanha kitti saa neutraalit oletukset");
    }
    { // mikserinäkymä: mute / solo (pehmeä häivytys), mittarit, WAV-tallennus ei välitä mutesta
        PumProcessor proc;
        auto peak = [] (const AudioBuffer<float>& b) { const int a0 = (int) (0.008 * SR); return b.getMagnitude (a0, b.getNumSamples() - a0); };   // edellisen iskun häntä häivyy 5 ms:ssa
        const float a = peak (render (proc, { { 0.01, 36 + 8, 127 } }, 0.3));
        const float pk = proc.pkPad[8].exchange (0.0f);
        proc.kit.pad[8].p[pum::pMute].store (1.0f);
        const auto mb = render (proc, { { 0.01, 36 + 8, 127 } }, 0.3);
        const float m = peak (mb);
        proc.kit.pad[8].p[pum::pMute].store (0.0f); proc.kit.pad[12].p[pum::pSolo].store (1.0f);
        const float so = peak (render (proc, { { 0.01, 36 + 8, 127 } }, 0.3));
        const float so2 = peak (render (proc, { { 0.01, 36 + 12, 127 } }, 0.3));
        std::vector<float> L, R;
        proc.kit.pad[8].p[pum::pMute].store (1.0f);
        const int n = proc.renderPreview (8, L, R);
        float pv = 0; for (int i = 0; i < n; ++i) pv = std::max (pv, std::abs (L[(size_t) i]));
        check (a > 0.05f && m < 1e-4f && so < 1e-4f && so2 > 0.01f && pv > 0.05f && pk > 0.05f,
               String::formatted ("mikseri: MUTE / SOLO hiljentävät (%.3f -> %.5f / %.5f, solo-padi %.3f), mittari %.2f, esikatselu ei välitä (%.3f)", a, m, so, so2, pk, pv));
    }
    { // sessio: SETUP SESSION SAVE / LOAD (koko tila tiedostoon, lataus tekee varmuuskopion)
        PumProcessor proc;
        const File f = File::getSpecialLocation (File::tempDirectory).getChildFile ("pum_test.pumsession");
        proc.kit.pad[3].p[pum::pLevel].store (-7.5f); proc.kit.seq[3][5].store (1); proc.kit.pad[3].p[pum::pSolo].store (1.0f);
        const bool saved = proc.saveSession (f);
        proc.kit.pad[3].p[pum::pLevel].store (0.0f); proc.kit.seq[3][5].store (0); proc.kit.pad[3].p[pum::pSolo].store (0.0f);
        const bool loaded = proc.loadSession (f);
        const bool bad = proc.loadSession (File::getSpecialLocation (File::tempDirectory).getChildFile ("ei_ole.pumsession"));
        check (saved && loaded && ! bad && proc.kit.pad[3].p[pum::pLevel].load() == -7.5f && proc.kit.seq[3][5].load() == 1
               && proc.kit.pad[3].p[pum::pSolo].load() == 1.0f && proc.sessionFolder().getChildFile ("_ennen_latausta.pumsession").existsAsFile(),
               "sessio: tallennus ja lataus palauttavat tilan (taso, sekvenssi, solo), lataus tekee varmuuskopion");
        f.deleteFile();
    }
    { // v0.24: transientti, masterin vaihekierto, PHASE AUTO, ALIGN, haamuvaste, KELLO, MS-20 LP -runko, LUFS, A/B
        PumProcessor proc;
        auto peakOf = [] (const AudioBuffer<float>& b) { return b.getMagnitude (0, b.getNumSamples()); };
        auto tailOf = [] (const AudioBuffer<float>& b) { const int a = (int) (0.08 * SR); return b.getMagnitude (a, (int) (0.25 * SR) - a); };
        // transientti: 909-kick (padi 9), SUSTAIN - lyhentää häntää, ATTACK + nostaa iskua suhteessa häntään
        const auto k0 = render (proc, { { 0.01, 36 + 8, 127 } }, 0.4);
        proc.kit.pad[8].p[pum::pTrSus].store (-1.0f);
        const auto k1 = render (proc, { { 0.01, 36 + 8, 127 } }, 0.4);
        proc.kit.pad[8].p[pum::pTrSus].store (0.0f);
        check (tailOf (k1) < 0.6f * tailOf (k0), String::formatted ("transientti: SUSTAIN -100 %% lyhentää häntää (%.3f -> %.3f)", tailOf (k0), tailOf (k1)));
        // masterin vaihekierto: energia ei muutu (all-pass), aaltomuoto muuttuu
        proc.kit.mix[pum::mPhRot].store (90.0f); proc.kit.mix[pum::mPhBand].store (0.0f);
        const auto k2 = render (proc, { { 0.01, 36 + 8, 127 } }, 0.4);
        proc.kit.mix[pum::mPhRot].store (0.0f);
        double e0 = 0, e2 = 0, d = 0; for (int i = 0; i < k0.getNumSamples(); ++i) { const float a = k0.getSample (0, i), b = k2.getSample (0, i); e0 += a * a; e2 += b * b; d += (a - b) * (a - b); }
        check (std::abs (10 * std::log10 (e2 / e0)) < 0.5 && d / e0 > 0.05, String::formatted ("masterin vaihekierto: energia %+.2f dB, muoto muuttuu (%.2f)", 10 * std::log10 (e2 / e0), d / e0));
        // PHASE AUTO ei koskaan huononna; ALIGN ei koskaan heikennä alapäätä
        double g = 0; proc.phaseSearch (8, -1, 0.0, g);
        double g2 = 0; proc.phaseSearch (11, 8, 0.0, g2);
        check (g >= 0.0 && g2 >= 0.0, String::formatted ("PHASE AUTO: huippu -%.1f dB, ALIGN (padi 12 -> 9): alapää +%.1f dB", g, g2));
        // haamuvaste: hiljainen virveli lyhyempi
        {
            pum::Engine eng (8); eng.prepare (SR);
            int si = 0; for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == "SNARE") si = i;
            auto lay = pum::makeStart (si);
            std::vector<float> L, R;
            const int n0 = pum::renderHit (eng, lay, 0.0f, 0.0f, 0.3f, 7u, L, R);
            lay[0][(size_t) pum::iSnGhost] = 1.0f;
            const int n1 = pum::renderHit (eng, lay, 0.0f, 0.0f, 0.3f, 7u, L, R);
            check (n1 < 0.8 * n0, String::formatted ("virveli: GHOST FEEL lyhentää haamua (%.0f -> %.0f ms)", n0 * 1000.0 / SR, n1 * 1000.0 / SR));
            {   // v0.26: TR-808-kalibrointi. 808 TONE tuo toisen soinnin (1,97 x 172 Hz), WAVE 808 on kaistarajattu, lähtöpisteet soivat
                auto band = [&] (const std::vector<float>& x, int n, double hz) {   // Goertzel
                    double s1 = 0, s2 = 0; const double c = 2.0 * std::cos (2.0 * MathConstants<double>::pi * hz / SR);
                    for (int i = 0; i < n; ++i) { const double t = x[(size_t) i] + c * s1 - s2; s2 = s1; s1 = t; }
                    return std::sqrt (std::max (0.0, s1 * s1 + s2 * s2 - c * s1 * s2)) / std::max (1, n);
                };
                auto startOf = [&] (const char* nm) { for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == nm) return i; return -1; };
                const int sn = startOf ("808 SNARE");
                auto l8 = pum::makeStart (std::max (0, sn));
                l8[0][(size_t) pum::iSnWire] = 0.0f; l8[0][(size_t) pum::iSnTone2] = 0.0f;
                int n8 = pum::renderHit (eng, l8, 0.0f, 0.0f, 1.0f, 7u, L, R); const double a0 = band (L, std::min (n8, (int) (0.03 * SR)), 339.0);
                l8[0][(size_t) pum::iSnTone2] = 1.0f;
                n8 = pum::renderHit (eng, l8, 0.0f, 0.0f, 1.0f, 7u, L, R); const double a1 = band (L, std::min (n8, (int) (0.03 * SR)), 339.0);
                check (sn >= 0 && a1 > 4.0 * a0, String::formatted ("808 SNARE: 808 TONE tuo 339 Hz:n soinnin (%.1f dB)", 20.0 * std::log10 (a1 / std::max (1e-12, a0))));
                const int ch = startOf ("808 CLOSED");
                auto lh = pum::makeStart (std::max (0, ch));
                const int nh = pum::renderHit (eng, lh, 0.0f, 0.0f, 1.0f, 7u, L, R);
                double lo = 0, hi = 0; for (double f = 500; f < 2500; f += 100) lo += band (L, nh, f); for (double f = 6000; f < 8000; f += 100) hi += band (L, nh, f);
                check (ch >= 0 && hi > 10.0 * lo && nh < 0.3 * SR, String::formatted ("808 CLOSED (WAVE 808): 6-8 kHz on %.0f dB yli 0,5-2,5 kHz:n, %.0f ms", 20.0 * std::log10 (hi / std::max (1e-12, lo)), nh * 1000.0 / SR));
                bool all = true; String bad;
                for (auto* nm : { "808 CYMBAL", "808 COWBELL", "808 CLAVES", "808 RIMSHOT", "808 MARACAS", "808 TOM LO", "808 TOM MID", "808 TOM HI", "808 CONGA LO", "808 CONGA MID", "808 CONGA HI", "808 OPEN", "808 KICK", "808" })
                {
                    const int si8 = startOf (nm); float p8 = 0; bool f8 = si8 >= 0;
                    if (f8) { auto ll = pum::makeStart (si8); const int nn = pum::renderHit (eng, ll, 0.0f, 0.0f, 1.0f, 7u, L, R);
                              for (int i = 0; i < nn; ++i) { p8 = std::max (p8, std::abs (L[(size_t) i])); f8 &= std::isfinite (L[(size_t) i]); } }
                    if (! (f8 && p8 > 0.05f && p8 <= 1.0f)) { all = false; bad << nm << " (" << String (p8, 2) << ") "; }
                }
                check (all, "TR-808-lähtöpisteet: äärelliset, huippu 0,05..1 " + bad);
            }
            // KELLO ja MS-20 LP -runko: äärelliset ja kuuluvat
            lay = pum::makeStart (si); lay[0][(size_t) pum::iGen] = (float) pum::gPerc; pum::percModelDefaults (lay[0], kdrum::Perc::mKello);
            const int nk = pum::renderHit (eng, lay, 0.0f, 0.0f, 1.0f, 7u, L, R);
            float pk = 0; bool fin = true; for (int i = 0; i < nk; ++i) { pk = std::max (pk, std::abs (L[(size_t) i])); fin &= std::isfinite (L[(size_t) i]); }
            check (fin && pk > 0.05f && nk < 4 * SR, String::formatted ("PERC KELLO: huippu %.2f, %.0f ms", pk, nk * 1000.0 / SR));
            for (int bt : { 18, 19 })
            {
                int ci = 0; for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == "909") ci = i;
                auto c = pum::makeStart (ci); c[0][(size_t) pum::iBodyType] = (float) bt; c[0][(size_t) pum::iBodyAmt] = 1.0f; c[0][(size_t) pum::iBodyQ] = 6.0f;
                const int nc = pum::renderHit (eng, c, 0.0f, 0.0f, 1.0f, 7u, L, R);
                float pc = 0; bool f2 = true; for (int i = 0; i < nc; ++i) { pc = std::max (pc, std::abs (L[(size_t) i])); f2 &= std::isfinite (L[(size_t) i]); }
                check (f2 && pc > 0.05f && pc < 2.0f, String::formatted ("taputus: BODY %s äärellinen (huippu %.2f)", pum::bodyNames()[bt], pc));
            }
        }
        // LUFS: 997 Hz:n sini molemmissa kanavissa, huippu 0,1 -> noin -20 LUFS
        {
            PumProcessor lp; render (lp, {}, 0.05);
            std::vector<float> s ((size_t) (4 * SR)); for (size_t i = 0; i < s.size(); ++i) s[i] = 0.1f * (float) std::sin (2 * MathConstants<double>::pi * 997.0 * (double) i / SR);
            lp.lufsReset.store (true); lp.testLufs (s.data(), s.data(), (int) s.size());
            check (std::abs (lp.lufsM.load() + 20.0f) < 0.5f && std::abs (lp.lufsS.load() + 20.0f) < 0.5f && std::abs (lp.lufsIntegrated() + 20.0f) < 0.5f,
                   String::formatted ("LUFS: sini -20 dBFS -> M %.2f, S %.2f, I %.2f", lp.lufsM.load(), lp.lufsS.load(), lp.lufsIntegrated()));
        }
        // A/B: B kopioi A:n, muutos B:ssä, takaisin A:han palauttaa, tallentuu tilaan
        proc.kit.pad[2].p[pum::pLevel].store (-3.0f);
        proc.mixAB (1); proc.kit.pad[2].p[pum::pLevel].store (-9.0f);
        proc.mixAB (0); const float a = proc.kit.pad[2].p[pum::pLevel].load();
        MemoryBlock mb; proc.getStateInformation (mb);
        PumProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize()); p2.mixAB (1);
        check (a == -3.0f && p2.kit.pad[2].p[pum::pLevel].load() == -9.0f, String::formatted ("MIX A / B: A %.1f, B tilasta %.1f dB", a, p2.kit.pad[2].p[pum::pLevel].load()));
        {   // v0.27: kompressorin AUTO (kertapainallus) ja suosikkiparametrit
            namespace S = pum::steps;
            PumProcessor ca; ca.prepareToPlay (SR, 512);
            std::array<float, 8> prev {};
            for (auto& row : ca.kit.seq) for (auto& c : row) c.store (0);
            const float r00 = ca.kit.mix[pum::mCompRatio].load();
            check (ca.compAuto (0, prev).isEmpty() && ca.kit.mix[pum::mCompRatio].load() == r00, "COMP AUTO: tyhjä kuvio ei muuta mitään");
            {   // v0.35: tyhjä kuvio, mutta ääntä on juuri soinut (isännän MIDI) -> arvio soineesta tasosta
                render (ca, { { 0.05, pum::kFirstNote + 8, 127 }, { 0.3, pum::kFirstNote + 0, 127 }, { 0.55, pum::kFirstNote + 8, 127 } }, 1.0);
                std::array<float, 8> pv2 {}; const String lm = ca.compAuto (0, pv2);
                check (lm.contains ("from what just played") && ca.kit.mix[pum::mCompRatio].load() >= 2.0f && ca.kit.mix[pum::mCompThr].load() < -1.0f, "COMP AUTO soineesta äänestä: " + lm.fromFirstOccurrenceOf ("THR", true, false).upToFirstOccurrenceOf ("(", false, false));
                ca.compAutoUndo (0, pv2); ca.playStamp.store (0); ca.playPeakDb.store (-120.0f);
            }
            for (int st = 0; st < 16; st += 4) ca.kit.seq[8][(size_t) st].store (S::make (S::lvOn));     // kick
            for (int st = 2; st < 16; st += 4) ca.kit.seq[12][(size_t) st].store (S::make (S::lvOn));    // hatti
            ca.kit.seq[0][4].store (S::make (S::lvOn)); ca.kit.seq[0][12].store (S::make (S::lvOn));       // clap
            const float thr0 = ca.kit.mix[pum::mCompThr].load();
            const String msg = ca.compAuto (0, prev);
            const float thr = ca.kit.mix[pum::mCompThr].load(), ratio = ca.kit.mix[pum::mCompRatio].load();
            const int gp = msg.indexOf ("(GR "); const float gr = gp >= 0 ? msg.substring (gp + 4).getFloatValue() : 0.0f;
            check (msg.isNotEmpty() && ratio >= 2.0f && thr < 0.0f && thr > -48.0f && gr > 2.5f && gr < 6.0f && prev[0] == thr0,
                   String::formatted ("COMP AUTO: THR %.1f dB, RATIO %.0f, GR %.1f dB (tavoite 3-6)", thr, ratio, gr));
            ca.compAutoUndo (0, prev);
            check (ca.kit.mix[pum::mCompThr].load() == thr0 && ca.kit.mix[pum::mCompRatio].load() == r00, "COMP AUTO: kumoaminen palauttaa arvot");
            const String mm = ca.compAuto (1, prev);
            const float lo = ca.kit.mix[pum::mMbLow].load(), mid = ca.kit.mix[pum::mMbMid].load(), hi = ca.kit.mix[pum::mMbHigh].load();
            check (mm.isNotEmpty() && lo >= 0.0f && lo <= 1.0f && lo + mid + hi > 0.05f, "MULTIBAND AUTO: " + mm.upToFirstOccurrenceOf ("(", false, false));
            {   // v0.39: MULTIBAND AUTO soineesta äänestä (ei kuviota): sama kuvio soitetaan ja verrataan kuviohakuun
                ca.compAutoUndo (1, prev);
                ca.seqPlaying.store (true); render (ca, {}, 4.0); ca.seqPlaying.store (false);
                std::array<std::array<uint8_t, pum::kSteps>, pum::kPads> keep {};
                for (int p = 0; p < pum::kPads; ++p) for (int st = 0; st < pum::kSteps; ++st) { keep[(size_t) p][(size_t) st] = ca.kit.seq[(size_t) p][(size_t) st].load(); ca.kit.seq[(size_t) p][(size_t) st].store (0); }
                std::array<float, 8> pv {};
                const String pm = ca.compAuto (1, pv);
                const float l2 = ca.kit.mix[pum::mMbLow].load(), m2 = ca.kit.mix[pum::mMbMid].load(), h2 = ca.kit.mix[pum::mMbHigh].load();
                const float dmax = std::max ({ std::abs (l2 - lo), std::abs (m2 - mid), std::abs (h2 - hi) });
                check (pm.contains ("from what just played") && dmax <= 0.2f,
                       String::formatted ("MULTIBAND AUTO soineesta äänestä: %.0f / %.0f / %.0f %% (kuviohaku %.0f / %.0f / %.0f %%, suurin ero %.0f %%-yks.)", 100 * l2, 100 * m2, 100 * h2, 100 * lo, 100 * mid, 100 * hi, 100 * dmax)
                       + " " + pm.fromFirstOccurrenceOf ("(band", true, false).upToFirstOccurrenceOf (";", false, false));
                ca.compAutoUndo (1, pv);
                {   // toinen kuvio (yleistyykö sovitus): kick neljäsosin, avoin hatti välikahdeksasosin, clap 2 ja 4, ride 16-osin
                    PumProcessor c2; c2.prepareToPlay (SR, 512);
                    for (auto& row : c2.kit.seq) for (auto& c : row) c.store (0);
                    for (int st = 0; st < 16; st += 4) c2.kit.seq[9][(size_t) st].store (S::make (S::lvAccent));
                    for (int st = 2; st < 16; st += 4) c2.kit.seq[13][(size_t) st].store (S::make (S::lvOn));
                    for (int st = 0; st < 16; ++st) c2.kit.seq[15][(size_t) st].store (S::make (st % 2 ? S::lvGhost : S::lvOn));
                    c2.kit.seq[1][4].store (S::make (S::lvOn)); c2.kit.seq[1][12].store (S::make (S::lvOn));
                    std::array<float, 8> q {};
                    c2.compAuto (1, q);
                    const float a0 = c2.kit.mix[pum::mMbLow].load(), a1 = c2.kit.mix[pum::mMbMid].load(), a2 = c2.kit.mix[pum::mMbHigh].load();
                    c2.compAutoUndo (1, q);
                    c2.seqPlaying.store (true); render (c2, {}, 4.0); c2.seqPlaying.store (false);
                    for (auto& row : c2.kit.seq) for (auto& c : row) c.store (0);
                    c2.compAuto (1, q);
                    const float b0 = c2.kit.mix[pum::mMbLow].load(), b1 = c2.kit.mix[pum::mMbMid].load(), b2 = c2.kit.mix[pum::mMbHigh].load();
                    const float d2 = std::max ({ std::abs (b0 - a0), std::abs (b1 - a1), std::abs (b2 - a2) });
                    check (d2 <= 0.2f, String::formatted ("MULTIBAND AUTO soitosta, toinen kuvio: %.0f / %.0f / %.0f %% (kuviohaku %.0f / %.0f / %.0f %%, suurin ero %.0f %%-yks.)", 100 * b0, 100 * b1, 100 * b2, 100 * a0, 100 * a1, 100 * a2, 100 * d2));
                }
                for (int p = 0; p < pum::kPads; ++p) for (int st = 0; st < pum::kSteps; ++st) ca.kit.seq[(size_t) p][(size_t) st].store (keep[(size_t) p][(size_t) st]);
                ca.kit.mix[pum::mMbLow].store (lo); ca.kit.mix[pum::mMbMid].store (mid); ca.kit.mix[pum::mMbHigh].store (hi);
            }
            {   // v0.28: GLUE nostaa iskujen välejä suhteessa iskuihin; house-clapien runko tulee 10-30 ms iskun jälkeen
                ca.compAutoUndo (1, prev);
                const double t0g = Time::getMillisecondCounterHiRes();
                const String gm = ca.compAuto (2, prev);
                const double tg = Time::getMillisecondCounterHiRes() - t0g;
                const int lp = gm.indexOf ("gaps "); const float lift = lp >= 0 ? gm.substring (lp + 5).getFloatValue() : -99.0f;
                check (gm.startsWith ("MASTER COMP GLUE") && lift > 1.0f, String::formatted ("GLUE: iskujen välit %+.1f dB suhteessa iskuihin (ATK %.0f ms, REL %.0f ms; haku %.0f ms)", lift, ca.kit.mix[pum::mCompAtk].load(), ca.kit.mix[pum::mCompRel].load(), tg));
                ca.compAutoUndo (2, prev);
                pum::Engine e8 (8); e8.prepare (SR); std::vector<float> cl, cr; String rep; bool okc = true;
                for (auto* nm : { "HOUSE CLAP LATE", "MINIMAL CLAP", "LOFI HOUSE CLAP" })
                {
                    int si = -1; for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == nm) si = i;
                    if (si < 0) { okc = false; continue; }
                    auto ll = pum::makeStart (si); const int nn = pum::renderHit (e8, ll, 0.0f, 0.0f, 1.0f, 7u, cl, cr);
                    int pi = 0; float pv = 0; double ev = 0; const int w = (int) (0.0015 * SR);
                    for (int i = 0; i < nn; ++i) { ev += cl[(size_t) i] * cl[(size_t) i]; if (i >= w) ev -= cl[(size_t) (i - w)] * cl[(size_t) (i - w)]; if ((float) ev > pv) { pv = (float) ev; pi = i; } }
                    const double ms = pi * 1000.0 / SR; okc &= ms > 9.0 && ms < 32.0; rep << nm << " " << String (ms, 0) << " ms  ";
                }
                check (okc, "house-clapit: runko myöhässä (10-30 ms): " + rep);
            }
            {   // v0.29: sidechain. Padi 13 (hatti) kuuntelee padia 9 (kick): hatti vaimenee kickin iskun jälkeen ja palautuu
                PumProcessor sc; sc.prepareToPlay (SR, 512);
                auto lvl = [&] (const AudioBuffer<float>& a, double t0, double t1) { return a.getMagnitude (0, (int) (t0 * SR), (int) ((t1 - t0) * SR)); };
                const std::vector<Ev> ev { { 0.05, pum::kFirstNote + 12, 127 }, { 0.50, pum::kFirstNote + 12, 127 }, { 0.501, pum::kFirstNote + 8, 127 }, { 1.2, pum::kFirstNote + 12, 127 } };
                sc.kit.pad[8].p[pum::pMute].store (1.0f);   // kick mykistetty: verho laukeaa silti, ja mittaus näkee vain hatin
                const auto dry = render (sc, ev, 1.6);
                sc.kit.pad[12].p[pum::pScSrc].store (9.0f); sc.kit.pad[12].p[pum::pScDepth].store (18.0f);
                const auto wet = render (sc, ev, 1.6);
                const float h1 = Decibels::gainToDecibels (lvl (wet, 0.05, 0.12) / jmax (1e-6f, lvl (dry, 0.05, 0.12)));       // ennen kickiä: ennallaan
                const float h2 = Decibels::gainToDecibels (lvl (wet, 0.503, 0.56) / jmax (1e-6f, lvl (dry, 0.503, 0.56)));    // kickin kanssa: vaimenee
                const float h3 = Decibels::gainToDecibels (lvl (wet, 1.2, 1.27) / jmax (1e-6f, lvl (dry, 1.2, 1.27)));         // 700 ms myöhemmin: palautunut
                check (std::abs (h1) < 0.2f && h2 < -10.0f && std::abs (h3) < 1.0f, String::formatted ("sidechain: ennen %.1f dB, iskun kanssa %.1f dB, 700 ms jälkeen %.1f dB", h1, h2, h3));
                MemoryBlock sb; sc.getStateInformation (sb); PumProcessor s2; s2.setStateInformation (sb.getData(), (int) sb.getSize());
                check (s2.kit.pad[12].p[pum::pScSrc].load() == 9.0f && s2.kit.pad[12].p[pum::pScDepth].load() == 18.0f && s2.kit.mix[pum::mScRel].load() == 250.0f, "sidechain: tallentuu tilaan, verhon oletukset 20 / 250 ms");
            }
            {   // v0.30: TAPE (masterin nauhaväri) pienentää crest-kerrointa ja pysyy äärellisenä; tyylit HOUSE ja MINIMAL ovat olemassa
                PumProcessor tp; tp.prepareToPlay (SR, 512);
                const std::vector<Ev> ev { { 0.05, pum::kFirstNote + 8, 127 }, { 0.3, pum::kFirstNote + 0, 127 }, { 0.55, pum::kFirstNote + 8, 127 } };
                auto crest = [] (const AudioBuffer<float>& a) { return Decibels::gainToDecibels (a.getMagnitude (0, 0, a.getNumSamples()) / jmax (1e-9f, a.getRMSLevel (0, 0, a.getNumSamples()))); };
                const auto d0 = render (tp, ev, 1.0); tp.kit.mix[pum::mTape].store (1.0f); const auto d1 = render (tp, ev, 1.0);
                bool fin = true; for (int i = 0; i < d1.getNumSamples(); ++i) fin &= std::isfinite (d1.getSample (0, i));
                check (fin && crest (d1) < crest (d0) - 0.5f, String::formatted ("TAPE: crest %.1f -> %.1f dB", crest (d0), crest (d1)));
                check (String (pum::randStyleName (pum::rsHouse)) == "HOUSE" && ! pum::styleRanges (pum::rsMinimal).empty(), "tyylit HOUSE ja MINIMAL");
            }
            {   // v0.31: vanhojen sessioiden lataustesti. tests/sessions/v<versio>.pumstate tallennetaan kerran joka julkaisusta
                // (tunnistettavat arvot), ja jokainen tallennettu tiedosto ladataan joka ajossa: arvot paikoillaan ja ääni äärellinen.
                const File sdir = dir.getChildFile ("tests").getChildFile ("sessions"); sdir.createDirectory();
                const File cur = sdir.getChildFile (String ("v") + PUM_VERSION + ".pumstate");
                if (! cur.existsAsFile())
                {
                    PumProcessor w; w.prepareToPlay (SR, 512);
                    w.kit.pad[3].p[pum::pLevel].store (-7.5f); w.kit.pad[3].p[pum::pPan].store (0.25f); w.kit.pad[3].p[pum::pCompRatio].store (3.0f);
                    w.kit.pad[3].layer[0].v[pum::iLevel].store (-2.5f); w.kit.mix[pum::mRevDecay].store (2.25f); w.kit.swing.store (0.24f);
                    w.kit.seq[8][4].store (pum::steps::make (pum::steps::lvOn));
                    w.mixAB (1); w.kit.pad[2].p[pum::pLevel].store (-9.0f); w.mixAB (0);
                    MemoryBlock mb; w.getStateInformation (mb); cur.replaceWithData (mb.getData(), mb.getSize());
                }
                int nOk = 0, nAll = 0; String bad;
                for (const auto& de : RangedDirectoryIterator (sdir, false, "*.pumstate", File::findFiles))
                {
                    ++nAll; MemoryBlock mb; de.getFile().loadFileAsData (mb);
                    PumProcessor r; r.prepareToPlay (SR, 512); r.setStateInformation (mb.getData(), (int) mb.getSize());
                    bool ok = r.kit.pad[3].p[pum::pLevel].load() == -7.5f && r.kit.pad[3].p[pum::pPan].load() == 0.25f && r.kit.pad[3].p[pum::pCompRatio].load() == 3.0f
                           && r.kit.pad[3].layer[0].v[pum::iLevel].load() == -2.5f && r.kit.mix[pum::mRevDecay].load() == 2.25f && std::abs (r.kit.swing.load() - 0.24f) < 1e-4f
                           && r.kit.seq[8][4].load() != 0;
                    r.mixAB (1); ok = ok && r.kit.pad[2].p[pum::pLevel].load() == -9.0f && r.kit.pad[3].p[pum::pCompRatio].load() == 3.0f; r.mixAB (0);
                    const auto a = render (r, { { 0.05, pum::kFirstNote + 3, 127 } }, 0.6);
                    for (int i = 0; i < a.getNumSamples(); ++i) ok = ok && std::isfinite (a.getSample (0, i));
                    if (ok) ++nOk; else bad << de.getFile().getFileName() << " ";
                }
                check (nAll > 0 && nOk == nAll, String::formatted ("vanhat sessiot: %d / %d latautuu oikein ", nOk, nAll) + bad);
            }
            {   // v0.32: padin kompressorin AUTO
                PumProcessor pa; pa.prepareToPlay (SR, 512); std::array<float, 8> pv {};
                const float t0 = pa.kit.pad[8].p[pum::pCompThr].load();
                const String pm = pa.padCompAuto (8, pv);
                const float thr = pa.kit.pad[8].p[pum::pCompThr].load();
                check (pm.startsWith ("PAD COMP AUTO") && pa.kit.pad[8].p[pum::pCompRatio].load() == 4.0f && thr < -2.0f && thr > -40.0f && pv[0] == t0, "PAD COMP AUTO: " + pm.upToFirstOccurrenceOf ("(", false, false));
                pa.padCompAutoUndo (8, pv);
                check (pa.kit.pad[8].p[pum::pCompThr].load() == t0 && pa.kit.pad[8].p[pum::pCompRatio].load() == 1.0f, "PAD COMP AUTO: kumoaminen");
            }
            {   // v0.33: hatin ACOUSTIC-tila: OPENNESS pidentää, hiljainen isku on tummempi (VEL > TONE)
                pum::Engine e9 (8); e9.prepare (SR); std::vector<float> hl, hr;
                auto startOf = [&] (const char* nm) { for (int i = 0; i < (int) pum::starts().size(); ++i) if (String (pum::starts()[(size_t) i].name) == nm) return i; return 0; };
                auto hf = [&] (int n) { double lo = 0, hi = 0, z = 0; const double a = 1.0 - std::exp (-2.0 * MathConstants<double>::pi * 6000.0 / SR);
                                        for (int i = 0; i < n; ++i) { z += a * (hl[(size_t) i] - z); lo += z * z; const double h = hl[(size_t) i] - z; hi += h * h; } return 10.0 * std::log10 ((hi + 1e-12) / (lo + 1e-12)); };
                auto lc = pum::makeStart (startOf ("ACOUSTIC HAT CLOSED")); auto lo = pum::makeStart (startOf ("ACOUSTIC HAT OPEN"));
                const int nc = pum::renderHit (e9, lc, 0.0f, 0.0f, 1.0f, 7u, hl, hr); const double bright = hf (nc);
                const int ns = pum::renderHit (e9, lc, 0.0f, 0.0f, 0.3f, 7u, hl, hr); const double dark = hf (ns);
                const int no = pum::renderHit (e9, lo, 0.0f, 0.0f, 1.0f, 7u, hl, hr);
                check (no > 3 * nc && bright > dark + 3.0, String::formatted ("hatin ACOUSTIC-tila: avoin %.0f ms vs. suljettu %.0f ms, hiljainen isku %.1f dB tummempi (yli / alle 6 kHz)", no * 1000.0 / SR, nc * 1000.0 / SR, bright - dark));
            }
            {   // v0.36: gated reverb katkaisee kaiun hännän, PRE-send soi mykistetystä padista, velocity-käyrä nostaa hiljaista iskua
                PumProcessor g; g.prepareToPlay (SR, 512);
                auto lv = [&] (const AudioBuffer<float>& a, double t0, double t1) { return a.getRMSLevel (0, (int) (t0 * SR), (int) ((t1 - t0) * SR)); };
                g.kit.pad[0].p[pum::pSendRev].store (0.8f); g.kit.mix[pum::mRevDecay].store (3.0f);
                const std::vector<Ev> one { { 0.05, pum::kFirstNote + 0, 127 } };
                const auto open = render (g, one, 2.0); g.kit.mix[pum::mRevGate].store (150.0f); const auto gated = render (g, one, 2.0);
                const float t1 = Decibels::gainToDecibels (lv (gated, 1.0, 1.8) / jmax (1e-9f, lv (open, 1.0, 1.8)));
                g.kit.mix[pum::mRevGate].store (0.0f);
                g.kit.pad[0].p[pum::pMute].store (1.0f); const auto mutedPost = render (g, one, 1.0);
                g.kit.pad[0].p[pum::pSendPre].store (1.0f); const auto mutedPre = render (g, one, 1.0);
                g.kit.pad[0].p[pum::pMute].store (0.0f); g.kit.pad[0].p[pum::pSendPre].store (0.0f); g.kit.pad[0].p[pum::pSendRev].store (0.0f);
                const std::vector<Ev> soft { { 0.05, pum::kFirstNote + 0, 40 } };
                const float s0 = render (g, soft, 0.6).getMagnitude (0, 0, (int) (0.5 * SR)); g.kit.pad[0].p[pum::pVelCurve].store (1.0f);
                const float s1 = render (g, soft, 0.6).getMagnitude (0, 0, (int) (0.5 * SR));
                check (t1 < -20.0f && mutedPost.getMagnitude (0, 0, mutedPost.getNumSamples()) < 1e-4f && mutedPre.getMagnitude (0, 0, mutedPre.getNumSamples()) > 1e-3f && s1 > 1.5f * s0,
                       String::formatted ("mikseri v0.36: gated reverb häntä %.0f dB, PRE-send soi mykistettynä, VEL CURVE +: hiljainen isku %.1f dB kovempi", t1, Decibels::gainToDecibels (s1 / jmax (1e-9f, s0))));
            }
            {   // v0.37: CHOKE FADE (suljettu hatti katkaisee avoimen: 0 = nopea, 200 ms = häivytys), ketjupresetit, snapshotit
                PumProcessor g; g.prepareToPlay (SR, 512);
                auto lv = [&] (const AudioBuffer<float>& a, double t0, double t1) { return a.getRMSLevel (0, (int) (t0 * SR), (int) ((t1 - t0) * SR)); };
                const int op = 13, cl = 12;   // oletuskitti: 14 = 909 OPEN (choke 1), 13 = 909 CLOSED
                g.kit.pad[(size_t) cl].p[pum::pChoke].store (1.0f); g.kit.pad[(size_t) op].p[pum::pChoke].store (1.0f);
                g.kit.pad[(size_t) cl].p[pum::pMute].store (1.0f);   // vain avoin kuuluu
                const std::vector<Ev> ch { { 0.05, pum::kFirstNote + op, 127 }, { 0.15, pum::kFirstNote + cl, 127 } };
                const auto fast = render (g, ch, 0.6);
                g.kit.pad[(size_t) op].p[pum::pChokeFade].store (200.0f); const auto slow = render (g, ch, 0.6);
                const float before = lv (slow, 0.10, 0.15), fA = lv (fast, 0.18, 0.25), sA = lv (slow, 0.18, 0.25), sEnd = lv (slow, 0.40, 0.55);
                check (fA < 0.003f * before && sA > 0.03f * before && sEnd < 0.01f * before,
                       String::formatted ("CHOKE FADE: 0 ms -> %.0f dB 30-100 ms katkaisusta, 200 ms -> %.0f dB, loppu %.0f dB", Decibels::gainToDecibels (fA / before), Decibels::gainToDecibels (sA / before), Decibels::gainToDecibels (sEnd / jmax (1e-9f, before))));
                // ketjupreset: tallennus ja lataus, lähtö ja choke eivät kuulu ketjuun
                auto& P = g.kit.pad[0].p;
                P[pum::pEq (1, pum::eqG)].store (-5.5f); P[pum::pCompRatio].store (3.0f); P[pum::pClip].store (2.25f); P[pum::pOut].store (2.0f); P[pum::pChokeFade].store (77.0f);
                const auto file = g.saveChain (0);
                float def[pum::kPadFloats]; pum::padFxDefaults (def); pum::padtools::applyChain (g.kit.pad[0], def);
                P[pum::pOut].store (0.0f); P[pum::pChokeFade].store (0.0f);
                const bool loaded = g.loadChain (file, 0);
                const bool chainOk = file.existsAsFile() && loaded && std::abs (P[pum::pEq (1, pum::eqG)].load() + 5.5f) < 1e-4f && std::abs (P[pum::pCompRatio].load() - 3.0f) < 1e-4f
                                     && std::abs (P[pum::pClip].load() - 2.25f) < 1e-4f && P[pum::pOut].load() == 0.0f && P[pum::pChokeFade].load() == 0.0f;
                file.deleteFile();
                bool facOk = true; String facBad;
                for (int i = 0; i < (int) pum::padtools::factoryChains().size(); ++i)
                {
                    const auto v = pum::padtools::factoryValues (i); pum::padtools::applyChain (g.kit.pad[0], v.data());
                    const auto a = render (g, { { 0.05, pum::kFirstNote + 0, 127 } }, 0.6);
                    bool fin = true; for (int c = 0; c < 2; ++c) for (int n = 0; n < a.getNumSamples(); ++n) fin &= std::isfinite (a.getSample (c, n));
                    if (! fin || a.getMagnitude (0, 0, a.getNumSamples()) < 1e-3f) { facOk = false; facBad << pum::padtools::factoryChains()[(size_t) i].name << " "; }
                }
                check (chainOk && facOk, "ketjupresetit: tallennus / lataus (" + String (chainOk ? "ok" : "VIRHE") + "), lähtö ja CHOKE FADE eivät muutu, " + String ((int) pum::padtools::factoryChains().size()) + " tehdaspresettiä soi" + (facOk ? String() : ": " + facBad));
                // snapshotit: tallenna, muuta, palauta, kumoa, tilan tallennus (erotuksina) ja lataus
                g.kit.pad[1].layer[0].v[pum::iLevel].store (-3.0f); g.kit.pad[1].p[pum::pLevel].store (-2.0f);
                g.snapStore (1, 0);
                const auto orig = pum::padtools::capture (g.kit.pad[1], {});
                g.kit.pad[1].layer[0].v[pum::iLevel].store (-9.0f); g.kit.pad[1].p[pum::pLevel].store (-6.0f); g.kit.pad[1].p[pum::pMute].store (1.0f);
                g.snapStore (1, 2);
                const int modBefore = g.snapModified (1);
                g.snapRecall (1, 0);
                const bool rec = pum::padtools::sameSound (orig, pum::padtools::capture (g.kit.pad[1], {})) && g.kit.pad[1].p[pum::pMute].load() == 1.0f && g.snapModified (1) == -1;
                g.snapUndoRecall (1);
                const bool und = g.kit.pad[1].layer[0].v[pum::iLevel].load() == -9.0f && g.kit.pad[1].p[pum::pLevel].load() == -6.0f;
                g.kit.pad[1].p[pum::pMute].store (0.0f);
                MemoryBlock mb; g.getStateInformation (mb);
                PumProcessor h; h.setStateInformation (mb.getData(), (int) mb.getSize());
                const bool persisted = h.padSnaps[1][0].used && h.padSnaps[1][2].used && ! h.padSnaps[1][1].used && ! h.padSnaps[0][0].used
                                       && pum::padtools::sameSound (h.padSnaps[1][0], g.padSnaps[1][0]) && pum::padtools::sameSound (h.padSnaps[1][2], g.padSnaps[1][2]);
                check (modBefore == -1 && rec && und && persisted,
                       String::formatted ("snapshotit: palautus %s, kumoa %s, tallennus ja lataus %s (tila %d kt)", rec ? "ok" : "VIRHE", und ? "ok" : "VIRHE", persisted ? "ok" : "VIRHE", (int) (mb.getSize() / 1024)));
            }
            // suosikit: lisäys, raja 5, poisto (palautetaan koneen asetukset ennalleen)
            const int g = pum::gKick; const auto before = ca.favs (g);
            for (int i : before) ca.toggleFav (g, i);
            const int cand[] = { pum::iKTune, pum::iKDecay, pum::iKPitch, pum::iKPitchT, pum::iKClick, pum::iKCurve };
            bool ok5 = true; for (int k = 0; k < 5; ++k) ok5 &= ca.toggleFav (g, cand[k]);
            const bool full = ! ca.toggleFav (g, cand[5]);
            const bool isf = ca.isFav (g, pum::iKPitchT) && ! ca.isFav (g, cand[5]) && ! ca.isFav (pum::gSnare, pum::iKPitchT);
            for (int k = 0; k < 5; ++k) ca.toggleFav (g, cand[k]);
            const bool empty = ca.favs (g).empty();
            for (int i : before) ca.toggleFav (g, i);
            check (ok5 && full && isf && empty, "suosikit: 5 mahtuu, kuudes ei, generaattorikohtaiset, poisto toimii");
        }
    }
    { // editori
        PumProcessor proc;
        render (proc, { { 0.01, 36 + 4, 127 } }, 0.2);
        proc.setSetting ("uiScale", 1.0);   // kuvat täysikokoisina (edellinen ajo voi jättää pienen koon)
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        proc.snapStore (1, 0); proc.snapStore (1, 2);   // v0.37: kuvissa näkyy täysiä snapshot-paikkoja
        auto* pe = dynamic_cast<PumEditor*> (ed.get());
        std::printf ("   editori %d x %d (asetus %.2f)\n", ed->getWidth(), ed->getHeight(), proc.uiScale());
        auto shot = [&] (const String& name)
        {
            if (pe) pe->pollNow();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File f = dir.getChildFile (name); f.deleteFile();
            if (auto os = f.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);
        };
        render (proc, { { 0.01, 36 + 1, 127 } }, 0.3);
        if (pe) pe->testSelect (1, 0);
        shot ("editor.png");
        render (proc, { { 0.01, 36 + 13, 127 } }, 0.3);
        if (pe) pe->testSelect (13, 0);
        if (pe) pe->testPlayhead (120.0);   // soittokohdan osoitin 120 ms iskusta
        shot ("editor_cymbal.png");
        render (proc, { { 0.01, 36 + 10, 127 } }, 0.4);
        if (pe) pe->testSelect (10, 0);
        shot ("editor_kick.png");
        {   // v0.38: kuvaan askelpaneeli ja lisätietojen merkinnät
            namespace S = pum::steps;
            auto& K = proc.kit;
            K.seqx[12][2].prob.store (50); K.seqx[12][6].cond.store (S::cd1of2);
            K.seq[12][14].store (S::make (S::lvOn, 4)); K.seqx[12][14].roll.store (S::makeRoll (S::rtAccel, false, 6));
            K.seqx[0][4].micro.store (20);
            K.seqx[8][8].lt[0].store ((uint16_t) (S::ltLayer + pum::iLevel)); K.seqx[8][8].lv[0].store (-3.0f); K.seqx[8][8].lt[1].store (S::ltPan); K.seqx[8][8].lv[1].store (0.3f);
            K.trackLen[13].store (12); K.seq[13][0].store (S::make (S::lvOn)); K.seq[13][7].store (S::make (S::lvGhost));
        }
        if (pe)   // v0.39: lähtöpisteiden haku
        {
            const int n909 = pe->testStartSearch ("909 open"), nNone = pe->testStartSearch ("zzqq"), nKello = pe->testStartSearch ("kello metal");
            check (n909 >= 3 && nNone == 0 && nKello == 5, String::formatted ("lähtöpisteiden haku: \"909 open\" %d, \"kello metal\" %d, ei osumia %d", n909, nKello, nNone));
            pe->testStartSearch ("kick");
            shot ("editor_search.png");
            pe->testStartSearch ({});
        }
        if (pe) { pe->testSelect (7, 0); pe->testMode (1); pe->testSelectStep (8, 8); }
        shot ("editor_seq.png");
        {   // 32 askelta, haamut ja rullat
            namespace S = pum::steps;
            const auto pt = S::generate (S::bsJungle, 0.6, 3);
            for (int s = 0; s < 32; ++s) { proc.kit.seq[8][(size_t) s].store (pt.kick[(size_t) s]); proc.kit.seq[0][(size_t) s].store (pt.snare[(size_t) s]);
                                           proc.kit.seq[1][(size_t) s].store (pt.ghost[(size_t) s]); proc.kit.seq[12][(size_t) s].store (pt.hat[(size_t) s]); }
            proc.kit.seqLen.store (32);
            if (pe) pe->testMode (1);
            shot ("editor_seq32.png");
            proc.kit.seqLen.store (16);
            for (int p = 0; p < pum::kPads; ++p) { proc.kit.trackLen[(size_t) p].store (0); for (auto& x : proc.kit.seqx[(size_t) p]) x.reset(); }   // v0.38: muut kuvat ennallaan
            if (pe) pe->testSelectStep (-1, -1);
        }
        // SAMPLER-MODUULI: sample padin 1 toiseen kerrokseen ja näkymä
        {
            const File wav = dir.getChildFile ("test_kick_in.wav");
            if (pe) { pe->testMode (0); }
            proc.loadSample (0, 1, wav);
            proc.kit.pad[0].layer[1].v[pum::iSmSplit].store (1.0f);
            proc.kit.pad[0].layer[1].v[pum::iSmRate].store (29400.0f);   // lo-fi-konehahmo TR-505
            proc.kit.pad[0].layer[1].v[pum::iSmBits].store (8.0f);
            if (pe) pe->testSelect (0, 1);
            shot ("editor_sample.png");
            if (pe) pe->testMode (5);
            shot ("editor_browser.png");
            if (pe) pe->testMode (0);
        }
        // oheisrumpu (CONGA) padille 4
        {
            auto L = pum::makeStart ([] { const auto& st = pum::starts(); for (int i = 0; i < (int) st.size(); ++i) if (String (st[(size_t) i].name) == "CONGA") return i; return 0; }());
            for (int l = 0; l < pum::kLayers; ++l) pum::writeLayer (proc.kit.pad[3].layer[(size_t) l], L[(size_t) l]);
            render (proc, { { 0.01, 36 + 3, 127 } }, 0.5);
            if (pe) { pe->testMode (0); pe->testSelect (3, 0); }
            shot ("editor_perc.png");
        }
        // LOGIC-MODUULI: esimerkki päälle ja näkymä
        proc.logic.load (pum::logic::makeExample (3));
        if (pe) pe->testMode (4);
        shot ("editor_logic.png");
        if (pe) pe->testMode (2);
        shot ("editor_help.png");
        if (pe) pe->testMode (3);
        shot ("editor_setup.png");
        // MIXER-MODUULI: F12-näkymä, padin EQ ja kompressori
        {
            auto& P = proc.kit.pad[1].p;
            P[pum::pEq (0, pum::eqG)].store (4.0f); P[pum::pEq (1, pum::eqF)].store (2500.0f); P[pum::pEq (1, pum::eqG)].store (-6.0f); P[pum::pEq (1, pum::eqQ)].store (2.5f);
            P[pum::pEq (2, pum::eqT)].store ((float) kfx::eqHighCut); P[pum::pEq (2, pum::eqF)].store (12000.0f);
            P[pum::pCompModel].store ((float) kfx::cmFet); P[pum::pCompThr].store (-24.0f); P[pum::pCompRatio].store (4.0f); P[pum::pSendRev].store (0.3f);
            render (proc, { { 0.01, 36 + 1, 127 } }, 0.3);
            if (pe) { pe->testSelect (1, 0); pe->testMode (6); }
            shot ("editor_mix.png");
            // mikserinäkymä (F12 MIXER): mittarit soiton jälkeen, padi 3 mute, padi 9 solo pois
            proc.kit.pad[2].p[pum::pMute].store (1.0f);
            proc.kit.pad[1].p[pum::pScSrc].store (9.0f); proc.kit.pad[1].p[pum::pScDepth].store (18.0f);   // v0.39: SC-mittari kuvaan
            if (pe) pe->testMode (7);
            render (proc, { { 0.01, 36 + 1, 127 }, { 0.02, 36 + 8, 110 }, { 0.03, 36 + 12, 100 } }, 0.15);
            if (pe) pe->pollNow();
            shot ("editor_mixer.png");
            // v0.40.1: jokaisen mikserielementin vihje (tyhjä oma pikasäädin kaatoi isännän, kun hiiri pysähtyi sen päälle)
            if (pe)
            {
                bool okT = true; int nT = 0;
                try { nT = pe->testMixerTooltips(); } catch (...) { okT = false; }
                check (okT && nT > 300, "mikserin vihjeet: " + String (nT) + " kohtaa ilman poikkeusta");
            }
            proc.kit.pad[2].p[pum::pMute].store (0.0f);
            if (pe) pe->testMode (0);
        }
        {   // KEVYT VERSIO: näkymä
            PumProcessor lp (true);
            lp.loadSample (0, 0, dir.getChildFile ("test_kick_in.wav"));
            std::unique_ptr<AudioProcessorEditor> le (lp.createEditor());
            if (auto* lpe = dynamic_cast<PumEditor*> (le.get())) { lpe->testSelect (0, 0); lpe->pollNow(); }
            auto img = le->createComponentSnapshot (le->getLocalBounds(), true, 1.0f);
            File f = dir.getChildFile ("editor_lite.png"); f.deleteFile();
            if (auto os = f.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);
        }
        // väriteemat: perusnäkymä, mikseri ja sekvensseri (CRT-hehku päällä)
        if (pe)
        {
            const bool crt0 = proc.crtOn(); const int th0 = proc.theme();
            proc.setSetting ("crt", true);
            for (int t = 4; t < ui::numThemes(); ++t)
            {
                pe->testTheme (t);
                const auto nm = String (ui::themeName (t)).toLowerCase().replace (" ", "");
                pe->testSelect (1, 0); pe->testMode (0); shot ("theme_" + nm + ".png");
                if (t == 4) { pe->testMode (6); shot ("theme_neon_mix.png"); pe->testMode (7); shot ("theme_neon_mixer.png"); pe->testMode (1); shot ("theme_neon_seq.png"); pe->testMode (0); }
            }
            proc.setSetting ("crt", crt0); pe->testTheme (th0);
            check (ui::numThemes() == 17, String::formatted ("teemat: %d", ui::numThemes()));
        }
        // käyttöliittymän skaalaus (esim. 1080p-näyttö): 75 %
        ed->setSize (930, 605);
        shot ("editor_small.png");
        check (ed->getWidth() == 930, "editori: skaalautuu (75 %)");
        ed->setSize (1240, 806); proc.setSetting ("uiScale", 1.0);
    }
    std::printf (failures == 0 ? "KAIKKI OK\n" : "%d VIRHETTÄ\n", failures);
    return failures == 0 ? 0 : 1;
}

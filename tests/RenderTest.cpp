// Offline-testi: iskut MIDIllä, hiljeneminen, tila, WAV-tallennus ja numerointi, sekvensseri, editorin kuva.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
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
    { // editori
        PumProcessor proc;
        render (proc, { { 0.01, 36 + 4, 127 } }, 0.2);
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto* pe = dynamic_cast<PumEditor*> (ed.get());
        auto shot = [&] (const String& name)
        {
            if (pe) pe->pollNow();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File f = dir.getChildFile (name); f.deleteFile();
            if (auto os = f.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);
        };
        if (pe) pe->testSelect (4, 0);
        shot ("editor.png");
        if (pe) { pe->testSelect (7, 0); pe->testMode (1); }
        shot ("editor_seq.png");
        if (pe) pe->testMode (2);
        shot ("editor_help.png");
        if (pe) pe->testMode (3);
        shot ("editor_setup.png");
    }
    std::printf (failures == 0 ? "KAIKKI OK\n" : "%d VIRHETTÄ\n", failures);
    return failures == 0 ? 0 : 1;
}

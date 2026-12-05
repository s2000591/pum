// Rasitustesti (AddressSanitizer-buildille): soitto reaaliajassa omassa säikeessään minuutteja, editori auki
// mikserinäkymässä (viestisilmukka pyörii), mikserin arvoja muutetaan satunnaisesti kuin hiirellä.
// Käyttö: Stress [sekunnit] [sessio.pumstate]
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <thread>
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

struct LoopHead : AudioPlayHead
{
    std::atomic<double> ppq { 0.0 }; std::atomic<bool> playing { true }; double bpm = 128.0;
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq.load()); p.setIsPlaying (playing.load());
        p.setTimeSignature (TimeSignature { 4, 4 }); p.setIsLooping (true); p.setLoopPoints (LoopPoints { 0.0, 16.0 });
        return p;
    }
};

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const double secs = argc > 1 ? String (argv[1]).getDoubleValue() : 150.0;
    PumProcessor proc;
    LoopHead head;
    constexpr double SR = 48000.0; constexpr int block = 256;
    proc.setPlayConfigDetails (0, 2, SR, block);
    proc.setPlayHead (&head);
    proc.prepareToPlay (SR, block);
    if (argc > 2)
    {
        MemoryBlock mb; File::getCurrentWorkingDirectory().getChildFile (argv[2]).loadFileAsData (mb);
        proc.setStateInformation (mb.getData(), (int) mb.getSize());
        std::printf ("sessio ladattu: %s\n", argv[2]);
    }
    std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
    if (auto* pe = dynamic_cast<PumEditor*> (ed.get())) pe->testMode (7);
    ed->setVisible (true);

    std::atomic<bool> stop { false };
    std::atomic<long> blocks { 0 }; std::atomic<int> bad { 0 };
    std::thread audio ([&]
    {
        AudioBuffer<float> buf (2, block);
        const auto t0 = Time::getMillisecondCounterHiRes();
        long n = 0;
        while (! stop.load())
        {
            MidiBuffer midi;
            if (n % 600 == 0) midi.addEvent (MidiMessage::noteOn (1, pum::kFirstNote + (int) (n / 600) % 16, (uint8) 100), 0);   // käsin soitettu isku välillä
            // isäntä: 4 tahdin looppi; välillä pysäytys ja oma sekvensseri
            const double phaseSec = n * block / SR;
            const bool hostMode = std::fmod (phaseSec, 60.0) < 40.0;
            head.playing.store (hostMode);
            proc.seqPlaying.store (! hostMode);
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) if (! std::isfinite (buf.getSample (c, i))) bad.fetch_add (1);
            double q = head.ppq.load() + block / SR * head.bpm / 60.0; if (q >= 16.0) q -= 16.0; head.ppq.store (q);
            ++n; blocks.store (n);
            const double due = t0 + n * block / SR * 1000.0, now = Time::getMillisecondCounterHiRes();
            if (due > now) Thread::sleep ((int) (due - now));
        }
    });

    // "käyttäjä": mikserin arvoja satunnaisesti (taso, pan, sendit, väylät, master)
    Random rnd (7);
    const double tEnd = Time::getMillisecondCounterHiRes() + secs * 1000.0;
    int edits = 0;
    while (Time::getMillisecondCounterHiRes() < tEnd)
    {
        MessageManager::getInstance()->runDispatchLoopUntil (40);
        auto& kit = proc.kit;
        const int p = rnd.nextInt (16);
        switch (rnd.nextInt (8))
        {
            case 0: kit.pad[(size_t) p].p[pum::pLevel].store (-36.0f + 42.0f * rnd.nextFloat()); break;
            case 1: kit.pad[(size_t) p].p[pum::pPan].store (rnd.nextFloat() * 2.0f - 1.0f); break;
            case 2: kit.pad[(size_t) p].p[pum::pSendRev].store (rnd.nextFloat()); break;
            case 3: kit.pad[(size_t) p].p[pum::pSendDly].store (rnd.nextFloat()); break;
            case 4: kit.mix[pum::mRevLevel].store (-60.0f + 66.0f * rnd.nextFloat()); break;
            case 5: kit.mix[pum::mDlyLevel].store (-60.0f + 66.0f * rnd.nextFloat()); break;
            case 6: if (auto* v = proc.apvts.getParameter ("volume")) v->setValueNotifyingHost (rnd.nextFloat()); break;
            default: kit.mix[pum::mLimit].store (18.0f * rnd.nextFloat()); break;
        }
        ++edits;
        if (edits % 500 == 0) std::printf ("  %.0f s soitettu, %d muutosta\n", blocks.load() * block / SR, edits);
    }
    stop.store (true); audio.join();
    std::printf ("valmis: %.0f s, %d muutosta, ei-äärellisiä näytteitä %d\n", blocks.load() * block / SR, edits, bad.load());
    ed.reset();
    return bad.load() > 0 ? 1 : 0;
}

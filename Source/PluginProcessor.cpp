#include <numeric>
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace pum;

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (-30.0f, 6.0f), -6.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float x, int) { return String (x, 1) + " dB"; })));
    // pieni kompressori ketjun lopussa (testausta varten: kitti kuulostaa valmiimmalta ilman erillistä efektiä).
    // Ei vaikuta tallennettuihin WAVeihin.
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; });
    v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "comp", 1 }, "Comp", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "compSpeed", 1 }, "Comp Speed", NormalisableRange<float> (0.0f, 1.0f), 0.7f, pct));
    return { v.begin(), v.end() };
}

PumProcessor::PumProcessor (bool liteVersion)
    : AudioProcessor ([] {
          // MIXER-MODUULI: pääväylä + 7 multi-outia (oletuksena pois; isäntä ottaa käyttöön)
          auto b = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
          for (int i = 0; i < pum::kAuxOuts; ++i) b = b.withOutput ("Out " + juce::String (i + 2), juce::AudioChannelSet::stereo(), false);
          return b; }()),
      apvts (*this, nullptr, "PARAMS", makeLayout()),
      lite (liteVersion)
{
    initKit (kit);
    if (lite)
    {
        // kevyt versio: tyhjät SAMPLE-padit (ei synteesin lähtöpisteitä eikä kuviota)
        for (auto& pd : kit.pad)
        {
            writeLayer (pd.layer[0], defaultLayer (gSample));
            for (int l = 1; l < kLayers; ++l) writeLayer (pd.layer[(size_t) l], emptyLayer());
        }
        for (auto& row : kit.seq) for (auto& st : row) st.store (0);
    }
    for (int p = 0; p < kPads; ++p)
    {
        const auto& s = starts();
        padNames.add (lite ? juce::String ("PAD ") + juce::String (p + 1).paddedLeft ('0', 2) : juce::String (s[(size_t) kitStart (p)].name));
        lastSeed[(size_t) p].store (1000u + (uint32_t) p);
        lastVel[(size_t) p].store (1.0f);
    }
    volume = apvts.getRawParameterValue ("volume");
    compAmt = apvts.getRawParameterValue ("comp");
    compSpeed = apvts.getRawParameterValue ("compSpeed");
    engine.setRomBank (&romBank);
    engine.setSampleBank (&sampleBank); offline.setSampleBank (&sampleBank);   // SAMPLER-MODUULI
    formats.registerBasicFormats();
    refreshRoms();
    startTimerHz (15);

    juce::PropertiesFile::Options o;
    o.applicationName = "Pum";
    o.filenameSuffix = ".settings";
    o.folderName = "Pum";
    o.osxLibrarySubFolder = "Application Support";
    settings.setStorageParameters (o);
}

bool PumProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)   // multi-outit: pois tai stereo
        if (! layouts.outputBuses[i].isDisabled() && layouts.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void PumProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    slotPlayer.stop(); logicPlayer.stop(); freePos = 0.0;   // LOGIC-MODUULI
    seqPos = 0.0;   // sekvensseri alkaa alusta
    safety.prepare (sampleRate);
    for (auto& s : safetyAux) s.prepare (sampleRate);   // MIXER-MODUULI
    prepareLufs();
    volAux.fill (juce::Decibels::decibelsToGain (volume->load()));
    comp.prepare (sampleRate);
    comp.setMakeup (true);
    volSmooth = juce::Decibels::decibelsToGain (volume->load());
    prepared = true;
}

void PumProcessor::trigger (int pad, float vel, float extraDb, int step)
{
    if (! juce::isPositiveAndBelow (pad, kPads)) return;
    const uint32_t seed = newSeed();
    engine.triggerFromKit (kit, pad, vel, seed, extraDb, step);
    lastSeed[(size_t) pad].store (seed);
    lastVel[(size_t) pad].store (vel);
    padFlash[(size_t) pad].store (1.0f);
}

void PumProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const int total = buffer.getNumSamples();

    // editorin iskut lohkon alkuun
    for (int p = 0; p < kPads; ++p)
    {
        const float v = pendingHit[(size_t) p].exchange (0.0f);
        if (v > 0.0f) trigger (p, v);
    }

    // --- tapahtumat: MIDI + sekvensseri, näytetarkasti
    struct Ev { int at; int pad; float vel; float db = 0.0f; int step = -1; };
    std::array<Ev, 128> evs; int nEv = 0;
    // LOGIC-MODUULI: MIDI-paikkojen nuotit (eivät soita padia)
    const int slotBase = pum::logic::ri (logic.get (pum::logic::lSlotBase)), slotMode = pum::logic::ri (logic.get (pum::logic::lSlotMode));
    auto loadSlot = [this] (int k, pum::logic::Snap& out)
    {
        if (! logicSlotUsed[(size_t) k].load()) return false;
        out = logicSlots[(size_t) k].snap();
        return true;
    };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (! lite && m.isNoteOn() && slotPlayer.noteOn (m.getNoteNumber(), slotBase, slotMode, loadSlot)) continue;
        if (! lite && m.isNoteOff() && slotPlayer.noteOff (m.getNoteNumber(), slotBase, slotMode)) continue;
        if (m.isNoteOn() && nEv < (int) evs.size())
        {
            const int pad = m.getNoteNumber() - kFirstNote;
            if (juce::isPositiveAndBelow (pad, kPads)) evs[(size_t) nEv++] = { juce::jlimit (0, total - 1, meta.samplePosition), pad, m.getFloatVelocity() };
        }
        else if (m.isAllSoundOff())
        { engine.allOff(); slotPlayer.stop(); }
    }

    double bpm = kit.bpm.load();
    bool hostPlaying = false;
    double hostPpq = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
        }
    engine.setTempo (juce::jlimit (30.0, 300.0, bpm));
    tempoNow.store (juce::jlimit (30.0, 300.0, bpm));
    readMix (mixRt); engine.setMix (mixRt);   // MIXER-MODUULI
    if (seqPlaying.load() && ! lite)   // KEVYT VERSIO: ei sekvenssereitä (kuvio säilyy kitissä)
    {
        bpm = juce::jlimit (30.0, 300.0, bpm);
        const double sps = bpm / 60.0 * 4.0 / sr;        // kuudestoistaosia näytettä kohti
        if (hostPlaying) seqPos = hostPpq * 4.0;
        const double a = seqPos, b = seqPos + sps * total;
        const double swing = kit.swing.load(), groove = kit.groove.load(), varyAmt = kit.vary.load();
        const int len = kit.seqLen.load() > 16 ? 32 : 16;
        int roles[kPads]; seqRoles (kit, roles);
        for (long k = (long) std::floor (a) - 2; k <= (long) std::floor (b) + 1; ++k)
        {
            if (k < 0) continue;
            const double tk = seqStepEvents (kit, k, len, swing, groove, varyAmt, roles, [&] (double ti, int p, float vel, float db, int st)
            {
                if (ti < a || ti >= b || nEv >= (int) evs.size()) return;
                const int at = juce::jlimit (0, total - 1, (int) ((ti - a) / sps));
                evs[(size_t) nEv++] = { at, p, vel, db, st };
            });
            if (tk >= a && tk < b) { seqStepUi.store ((int) (k % len)); seqKUi.store (k); }
        }
        // LOGIC-MODUULI: logiikkasekvensseri omalla tahdillaan (RATE), swing vain 1/16:lla
        if (logic.get (pum::logic::lOn) > 0.5f)
        {
            const auto ls = logic.snap();
            const double r = pum::logic::rateSixteenths (pum::logic::ri (ls[pum::logic::lRate]));
            const bool sw = std::abs (r - 1.0) < 1e-9;
            for (long j = (long) std::floor (a / r) - 1; j <= (long) std::floor (b / r) + 1; ++j)
            {
                if (j < 0) continue;
                const double tj = (double) j * r + ((sw && (j & 1)) ? swing * 0.5 : 0.0);
                if (tj < a || tj >= b) continue;
                const int at = juce::jlimit (0, total - 1, (int) ((tj - a) / sps));
                logicPlayer.stepAt (j, ls, [&] (int pad, float vel) { if (nEv < (int) evs.size()) evs[(size_t) nEv++] = { at, pad, vel }; });
                logicStepUi.store (j);
            }
        }
        else { logicPlayer.stop(); logicStepUi.store (-1); }
        seqPos = b;
    }
    else
    {
        seqStepUi.store (-1); seqKUi.store (-1);
        seqPos = 0.0;
        logicPlayer.stop(); logicStepUi.store (-1);   // LOGIC-MODUULI
    }
    // LOGIC-MODUULI: aktiivinen MIDI-paikka soi kaiken muun rinnalla. Kello: isäntä, sekvensseri tai oma.
    if (slotPlayer.active() >= 0)
    {
        const double bpmC = juce::jlimit (30.0, 300.0, bpm), sps = bpmC / 60.0 * 4.0 / sr;
        const double a = hostPlaying ? hostPpq * 4.0 : seqPlaying.load() ? seqPos - sps * total : freePos;
        const double b = a + sps * total;
        const auto& ls = slotPlayer.current();
        const double r = pum::logic::rateSixteenths (pum::logic::ri (ls[pum::logic::lRate]));
        const bool sw = std::abs (r - 1.0) < 1e-9;
        const double swing = kit.swing.load();
        const bool restart = pum::logic::ri (logic.get (pum::logic::lSlotStart)) == 0;
        for (long j = (long) std::floor (a / r) - 1; j <= (long) std::floor (b / r) + 1; ++j)
        {
            if (j < 0) continue;
            const double tj = (double) j * r + ((sw && (j & 1)) ? swing * 0.5 : 0.0);
            if (tj < a || tj >= b) continue;
            const int at = juce::jlimit (0, total - 1, (int) ((tj - a) / sps));
            slotPlayer.stepAt (j, restart, [&] (int pad, float vel) { if (nEv < (int) evs.size()) evs[(size_t) nEv++] = { at, pad, vel }; });
        }
    }
    freePos += juce::jlimit (30.0, 300.0, bpm) / 60.0 * 4.0 / sr * total;
    logicSlotUi.store (slotPlayer.active());
    wasHostPlaying = hostPlaying;
    std::sort (evs.begin(), evs.begin() + nEv, [] (const Ev& x, const Ev& y) { return x.at < y.at; });

    // MIXER-MODUULI: multi-out-väylät (käytössä olevat)
    std::array<float*, pum::kAuxOuts> aL {}, aR {};
    bool anyAux = false;
    for (int i = 0; i < pum::kAuxOuts; ++i)
    {
        if (i + 1 >= getBusCount (false)) break;
        auto* bus = getBus (false, i + 1);
        if (bus == nullptr || ! bus->isEnabled()) continue;
        auto bb = getBusBuffer (buffer, false, i + 1);
        if (bb.getNumChannels() < 2) continue;
        aL[(size_t) i] = bb.getWritePointer (0); aR[(size_t) i] = bb.getWritePointer (1); anyAux = true;
    }
    auto renderAt = [&] (int from, int n)
    {
        if (! anyAux) { engine.render (L + from, R + from, n); return; }
        std::array<float*, pum::kAuxOuts> l {}, r {};
        for (int i = 0; i < pum::kAuxOuts; ++i) if (aL[(size_t) i]) { l[(size_t) i] = aL[(size_t) i] + from; r[(size_t) i] = aR[(size_t) i] + from; }
        engine.render (L + from, R + from, n, l.data(), r.data());
    };
    int cursor = 0;
    for (int e = 0; e < nEv; ++e)
    {
        const int at = evs[(size_t) e].at;
        if (at > cursor) { renderAt (cursor, at - cursor); cursor = at; }
        trigger (evs[(size_t) e].pad, evs[(size_t) e].vel, evs[(size_t) e].db, evs[(size_t) e].step);
    }
    if (cursor < total) renderAt (cursor, total - cursor);

    // MIXER-MODUULI: mittarit
    for (int p = 0; p < kPads; ++p) grPad[(size_t) p].store (engine.mixer.grPad[(size_t) p]);
    for (int p = 0; p < kPads; ++p) scDb[(size_t) p].store (engine.mixer.scGainDb (p));   // v0.39
    scDb[kPads].store (engine.mixer.retScDb (0)); scDb[kPads + 1].store (engine.mixer.retScDb (1));
    grMaster.store (engine.mixer.grMaster); grLim.store (engine.mixer.grLim);
    auto bump = [] (std::atomic<float>& a, float& v) { if (v > a.load()) a.store (v); v = 0.0f; };
    for (int p = 0; p < kPads; ++p) bump (pkPad[(size_t) p], engine.mixer.pkPad[(size_t) p]);
    bump (pkRev, engine.mixer.pkRev); bump (pkDly, engine.mixer.pkDly);
    for (int p = 0; p < kPads; ++p) bump (inPad[(size_t) p], engine.mixer.inPad[(size_t) p]);
    bump (inMaster, engine.mixer.inMaster);
    if (engine.mixer.preN > 0)   // v0.35: liukuva huippu (putoaa 6 dB / 8 s) ja RMS (aikavakio 4 s)
    {
        const double sec = engine.mixer.preN / juce::jmax (1.0, currentSampleRate());
        playPk = juce::jmax ((double) engine.mixer.prePk, playPk * std::pow (0.5, sec / 8.0));
        const double a = 1.0 - std::exp (-sec / 4.0);
        playMs += a * (engine.mixer.preSq / engine.mixer.preN - playMs);
        playPeakDb.store ((float) (20.0 * std::log10 (playPk + 1e-9))); playRmsDb.store ((float) (10.0 * std::log10 (playMs + 1e-12)));
        if (engine.mixer.prePk > 0.003f) playStamp.store (juce::Time::getMillisecondCounter());
        for (int b = 0; b < 3; ++b)   // v0.39: kaistojen huiput samalla tavalla (putoaa 6 dB / 8 s)
        {
            playBandPk[(size_t) b] = juce::jmax ((double) engine.mixer.preBandPk[(size_t) b], playBandPk[(size_t) b] * std::pow (0.5, sec / 8.0));
            playBandDb[(size_t) b].store ((float) (20.0 * std::log10 (playBandPk[(size_t) b] + 1e-9)));
            engine.mixer.preBandPk[(size_t) b] = 0.0f;
        }
        engine.mixer.prePk = 0; engine.mixer.preSq = 0; engine.mixer.preN = 0;
    }
    processLufs (L, R, total);
    for (int b = 0; b < 3; ++b) grMb[(size_t) b].store (engine.mixer.grMb[b]);

    // pieni kompressori (testausta varten; 0 = ohi)
    {
        const float a = compAmt->load();
        comp.set (0.65 * a, compSpeed->load(), 0.3, 1.0);   // 100 % = kynnys -28 dB, suhde 5:1 (ei lyttäävä)
        if (a > 0.0005f)
        {
            double gr = 0;
            for (int i = 0; i < total; ++i) { comp.process (L[i], R[i]); gr = std::max (gr, comp.gainReductionDb()); }
            compGrDb.store ((float) gr);
        }
        else compGrDb.store (0.0f);
    }

    // päävoimakkuus (pehmennetty)
    const float target = juce::Decibels::decibelsToGain (volume->load());
    const float step = (target - volSmooth) / (float) total;
    for (int i = 0; i < total; ++i) { volSmooth += step; L[i] *= volSmooth; R[i] *= volSmooth; }

    safety.process (L, R, total);
    {   // MIXER-MODUULI: päälähdön huippu
        float a = 0, b = 0; for (int i = 0; i < total; ++i) { a = std::max (a, std::abs (L[i])); b = std::max (b, std::abs (R[i])); }
        if (a > pkOutL.load()) pkOutL.store (a); if (b > pkOutR.load()) pkOutR.store (b);
    }
    // multi-outit: sama päävoimakkuus ja oma turvaketju (ei masteria eikä kompressoria)
    for (int i = 0; i < pum::kAuxOuts; ++i)
        if (aL[(size_t) i] != nullptr)
        {
            float v = volAux[(size_t) i];
            const float st = (target - v) / (float) total;
            for (int k = 0; k < total; ++k) { v += st; aL[(size_t) i][k] *= v; aR[(size_t) i][k] *= v; }
            volAux[(size_t) i] = v;
            safetyAux[(size_t) i].process (aL[(size_t) i], aR[(size_t) i], total);
        }
}

void PumProcessor::refreshRoms()
{
    LayerSnap s;
    for (int p = 0; p < kPads; ++p)
        for (int l = 0; l < kLayers; ++l)
        {
            readLayer (kit.pad[(size_t) p].layer[(size_t) l], s);
            if ((int) s[iGen] == gHat && hatParamsValid (s)) romBank.update (p * kLayers + l, s);
        }
}

juce::AudioProcessorEditor* PumProcessor::createEditor() { return new PumEditor (*this); }

// ---------------------------------------------------------------------------
// Tila: kitti XML:nä (kerrokset pilkuilla eroteltuina float-listoina)
static juce::String floatsToString (const float* v, int n)
{
    juce::String s;
    s.preallocateBytes ((size_t) n * 8);
    for (int i = 0; i < n; ++i) { if (i) s << ','; s << juce::String (v[i], 5).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); }
    return s;
}
static void stringToFloats (const juce::String& s, float* v, int n)
{
    juce::StringArray t; t.addTokens (s, ",", "");
    for (int i = 0; i < n && i < t.size(); ++i) v[i] = t[i].getFloatValue();
}

void PumProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement root ("PUM");
    root.setAttribute ("version", kStateVersion);
    root.setAttribute ("bpm", (double) kit.bpm.load());
    root.setAttribute ("swing", (double) kit.swing.load());
    root.setAttribute ("seqLen", kit.seqLen.load()); root.setAttribute ("fillEvery", kit.fillEvery.load()); root.setAttribute ("seqGroup", kit.seqGroup.load()); root.setAttribute ("groove", (double) kit.groove.load()); root.setAttribute ("vary", (double) kit.vary.load());
    if (auto x = apvts.copyState().createXml()) root.addChildElement (x.release());
    for (int p = 0; p < kPads; ++p)
    {
        auto* pe = root.createNewChildElement ("PAD");
        pe->setAttribute ("i", p);
        pe->setAttribute ("name", padNames[p]);
        float pf[kPadFloats]; for (int i = 0; i < kPadFloats; ++i) pf[i] = kit.pad[(size_t) p].p[(size_t) i].load();
        pe->setAttribute ("p", floatsToString (pf, kPadFloats));
        // "seq": vanha muoto (16 askelta, 0-2) vanhoille versioille; "steps": kaikki askeleet merkkeinä '0' + arvo
        juce::String sq, st2;
        for (int s = 0; s < 16; ++s) { const int lv = pum::steps::level (kit.seq[(size_t) p][(size_t) s].load()); sq << (lv == 3 ? 1 : lv); }
        for (int s = 0; s < kSteps; ++s) st2 << juce::String::charToString ((juce::juce_wchar) ('0' + kit.seq[(size_t) p][(size_t) s].load()));
        pe->setAttribute ("seq", sq);
        pe->setAttribute ("steps", st2);
        // v0.38 askeleen lisätiedot: vain oletuksesta poikkeavat askeleet (<SX s prob cond micro roll l="kohde:arvo,...">)
        if (const int tl = kit.trackLen[(size_t) p].load(); tl > 0) pe->setAttribute ("tlen", tl);
        for (int s = 0; s < kSteps; ++s)
        {
            const auto x = kit.seqx[(size_t) p][(size_t) s].get();
            if (x.isDefault()) continue;
            auto* se = pe->createNewChildElement ("SX");
            se->setAttribute ("s", s);
            if (x.prob != 100) se->setAttribute ("prob", (int) x.prob);
            if (x.cond != 0) se->setAttribute ("cond", (int) x.cond);
            if (x.micro != 0) se->setAttribute ("micro", (int) x.micro);
            if (x.roll != 0) se->setAttribute ("roll", (int) x.roll);
            juce::String lk;
            for (int i = 0; i < pum::steps::kLocks; ++i)
                if (x.lt[(size_t) i] != 0) { if (lk.isNotEmpty()) lk << ','; lk << (int) x.lt[(size_t) i] << ':' << juce::String (x.lv[(size_t) i], 5).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); }
            if (lk.isNotEmpty()) se->setAttribute ("l", lk);
        }
        for (int l = 0; l < kLayers; ++l)
        {
            LayerSnap snap; readLayer (kit.pad[(size_t) p].layer[(size_t) l], snap);
            auto* le = pe->createNewChildElement ("LAYER");
            le->setAttribute ("i", l);
            le->setAttribute ("v", floatsToString (snap.data(), kLayerFloats));
        }
        // v0.37 padin snapshotit: vain erot padin nykytilaan ("i:arvo", kerrokset indeksillä l * 512 + i, padi omana)
        for (int k = 0; k < pum::padtools::kSnapSlots; ++k)
        {
            const auto& sn = padSnaps[(size_t) p][(size_t) k];
            if (! sn.used) continue;
            const auto cur = pum::padtools::capture (kit.pad[(size_t) p], {});
            auto* se = pe->createNewChildElement ("SNAP");
            se->setAttribute ("slot", k); se->setAttribute ("name", juce::String::fromUTF8 (sn.name.c_str()));
            juce::String dl, dp;
            auto fmt = [] (float v) { return juce::String (v, 5).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); };
            for (int l = 0; l < kLayers; ++l)
                for (int i = 0; i < kLayerFloats; ++i)
                    if (sn.L[(size_t) l][(size_t) i] != cur.L[(size_t) l][(size_t) i]) { if (dl.isNotEmpty()) dl << ','; dl << (l * kLayerFloats + i) << ':' << fmt (sn.L[(size_t) l][(size_t) i]); }
            for (int i = 0; i < kPadFloats; ++i)
                if (sn.P[(size_t) i] != cur.P[(size_t) i]) { if (dp.isNotEmpty()) dp << ','; dp << i << ':' << fmt (sn.P[(size_t) i]); }
            se->setAttribute ("l", dl); se->setAttribute ("p", dp);
        }
    }
    {   // SAMPLER-MODUULI: samplejen polut (samplet itse luetaan uudelleen latauksessa)
        auto* se = root.createNewChildElement ("SAMPLES");
        for (int id = 1; id <= pum::SampleBank::kSlots; ++id)
            if (sampleBank.used (id))
            {
                auto* e = se->createNewChildElement ("S"); e->setAttribute ("id", id); e->setAttribute ("path", juce::String (sampleBank.path (id)));
                if (embedOn()) { const auto b = encodeSample (id); if (b.isNotEmpty()) e->setAttribute ("flac", b); }   // upotus
            }
    }
    {   // MIXER-MODUULI
        float m[kMixFloats]; for (int i = 0; i < kMixFloats; ++i) m[i] = kit.mix[(size_t) i].load();
        root.createNewChildElement ("MIX")->setAttribute ("v", floatsToString (m, kMixFloats));
        // A/B: toinen tallenne (aktiivinen on yllä)
        const int o = 1 - mixSlot;
        if (mixSlotUsed[o] && ! mixStore[o].empty())
        {
            auto* ab = root.createNewChildElement ("MIXAB");
            ab->setAttribute ("slot", mixSlot);
            ab->setAttribute ("other", floatsToString (mixStore[o].data(), (int) mixStore[o].size()));
            ab->setAttribute ("n", (int) mixStore[o].size());
        }
    }
    {   // LOGIC-MODUULI: MIDI-paikat
        auto* se = root.createNewChildElement ("LOGICSLOTS");
        for (int k = 0; k < pum::logic::kSlots; ++k)
            if (logicSlotUsed[(size_t) k].load())
            {
                const auto s = logicSlots[(size_t) k].snap();
                auto* e = se->createNewChildElement ("S"); e->setAttribute ("i", k); e->setAttribute ("v", floatsToString (s.data(), pum::logic::kLogicFloats));
            }
    }
    {   // LOGIC-MODUULI
        const auto ls = logic.snap();
        root.createNewChildElement ("LOGIC")->setAttribute ("v", floatsToString (ls.data(), pum::logic::kLogicFloats));
    }
    copyXmlToBinary (root, destData);
}

void PumProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (! xml || ! xml->hasTagName ("PUM")) return;
    kit.bpm.store ((float) xml->getDoubleAttribute ("bpm", 120.0));
    kit.swing.store ((float) xml->getDoubleAttribute ("swing", 0.0));
    kit.seqLen.store (xml->getIntAttribute ("seqLen", 16) > 16 ? 32 : 16);
    { const int fe = xml->getIntAttribute ("fillEvery", 0); kit.fillEvery.store (fe == 2 || fe == 4 || fe == 8 ? fe : 0); kit.fill.store (false); }
    kit.seqGroup.store (juce::jlimit (2, 8, xml->getIntAttribute ("seqGroup", 4)));
    kit.groove.store ((float) xml->getDoubleAttribute ("groove", 0.0)); kit.vary.store ((float) xml->getDoubleAttribute ("vary", 0.0));
    if (auto* ps = xml->getChildByName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*ps));
    for (auto* pe : xml->getChildWithTagNameIterator ("PAD"))
    {
        const int p = pe->getIntAttribute ("i", -1);
        if (! juce::isPositiveAndBelow (p, kPads)) continue;
        padNames.set (p, pe->getStringAttribute ("name", "PAD"));
        float pf[kPadFloats] {}; padFxDefaults (pf);   // MIXER-MODUULI: vanhoissa tiloissa ei padin efektejä
        {
            // vanha tila (16 arvoa): indeksit 4..15 olivat käyttämättömiä nollia, joten vain padin perusarvot luetaan
            juce::StringArray t; t.addTokens (pe->getStringAttribute ("p"), ",", "");
            const int n = t.size() <= 16 ? juce::jmin (t.size(), (int) pFxFirst) : juce::jmin (t.size(), kPadFloats);
            for (int i = 0; i < n; ++i) pf[i] = t[i].getFloatValue();
            if (pf[pDispHz] < 20.0f) pf[pDispHz] = 150.0f;   // 0.17-tiloissa paikka oli tyhjä
            if (pf[pScDepth] < 0.5f) { pf[pScSrc] = 0; pf[pScDepth] = 12.0f; }   // ennen v0.29: paikat tyhjiä
        }
        for (int i = 0; i < kPadFloats; ++i) kit.pad[(size_t) p].p[(size_t) i].store (pf[i]);
        const auto sq = pe->getStringAttribute ("seq");
        const auto st2 = pe->getStringAttribute ("steps");
        for (int s = 0; s < kSteps; ++s)
        {
            if (st2.isNotEmpty()) kit.seq[(size_t) p][(size_t) s].store (pum::steps::sanitize (s < st2.length() ? juce::jmax (0, (int) st2[s] - (int) '0') : 0));
            else kit.seq[(size_t) p][(size_t) s].store ((uint8_t) juce::jlimit (0, 2, s < sq.length() ? (int) sq[s] - (int) '0' : 0));
        }
        // v0.38 askeleen lisätiedot (puuttuvat = oletukset)
        kit.trackLen[(size_t) p].store ((uint8_t) juce::jlimit (0, kSteps, pe->getIntAttribute ("tlen", 0)));
        for (auto& x : kit.seqx[(size_t) p]) x.reset();
        for (auto* se : pe->getChildWithTagNameIterator ("SX"))
        {
            const int s = se->getIntAttribute ("s", -1);
            if (! juce::isPositiveAndBelow (s, kSteps)) continue;
            pum::steps::StepXV x;
            x.prob = (uint8_t) juce::jlimit (0, 100, se->getIntAttribute ("prob", 100));
            x.cond = (uint8_t) juce::jlimit (0, (int) pum::steps::cdCount - 1, se->getIntAttribute ("cond", 0));
            x.micro = (int8_t) juce::jlimit (-50, 50, se->getIntAttribute ("micro", 0));
            x.roll = (uint8_t) juce::jlimit (0, 63, se->getIntAttribute ("roll", 0));
            juce::StringArray t; t.addTokens (se->getStringAttribute ("l"), ",", "");
            int n = 0;
            for (auto& e : t)
            {
                const int c = e.indexOfChar (':');
                if (c <= 0 || n >= pum::steps::kLocks) continue;
                const int code = e.substring (0, c).getIntValue();
                if (code <= 0 || code >= pum::steps::ltLayer + kLayers * kLayerFloats) continue;
                x.lt[(size_t) n] = (uint16_t) code; x.lv[(size_t) n] = e.substring (c + 1).getFloatValue(); ++n;
            }
            kit.seqx[(size_t) p][(size_t) s].set (x);
        }
        for (auto* le : pe->getChildWithTagNameIterator ("LAYER"))
        {
            const int l = le->getIntAttribute ("i", -1);
            if (! juce::isPositiveAndBelow (l, kLayers)) continue;
            // puuttuvat (uudemmat) arvot saavat oletuksen
            LayerSnap snap = defaultLayer();
            stringToFloats (le->getStringAttribute ("v"), snap.data(), kLayerFloats);
            writeLayer (kit.pad[(size_t) p].layer[(size_t) l], snap);
        }
        // v0.37 snapshotit: padin ladattu tila + tallennetut erot (puuttuvat = ei snapshotteja)
        for (auto& sn : padSnaps[(size_t) p]) sn = {};
        snapUndo[(size_t) p] = {}; snapLast[(size_t) p] = -1;
        for (auto* se : pe->getChildWithTagNameIterator ("SNAP"))
        {
            const int k = se->getIntAttribute ("slot", -1);
            if (! juce::isPositiveAndBelow (k, pum::padtools::kSnapSlots)) continue;
            auto sn = pum::padtools::capture (kit.pad[(size_t) p], se->getStringAttribute ("name").toStdString());
            auto apply = [] (const juce::String& txt, auto&& set)
            {
                juce::StringArray t; t.addTokens (txt, ",", "");
                for (auto& e : t) { const int c = e.indexOfChar (':'); if (c > 0) set (e.substring (0, c).getIntValue(), e.substring (c + 1).getFloatValue()); }
            };
            apply (se->getStringAttribute ("l"), [&sn] (int i, float v) { if (juce::isPositiveAndBelow (i, kLayers * kLayerFloats)) sn.L[(size_t) (i / kLayerFloats)][(size_t) (i % kLayerFloats)] = v; });
            apply (se->getStringAttribute ("p"), [&sn] (int i, float v) { if (juce::isPositiveAndBelow (i, kPadFloats)) sn.P[(size_t) i] = v; });
            padSnaps[(size_t) p][(size_t) k] = sn;
        }
    }
    {   // SAMPLER-MODUULI: samplet uudelleen tiedostoista (puuttuva tiedosto = hiljainen kerros, polku säilyy)
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        sampleBank.clear (now);
        if (auto* se = xml->getChildByName ("SAMPLES"))
            for (auto* e : se->getChildWithTagNameIterator ("S"))
            {
                const int id = e->getIntAttribute ("id", 0);
                const juce::String path = e->getStringAttribute ("path");
                juce::String err;
                // upotettu ääni ensin (kitti on ehjä, vaikka tiedosto olisi siirtynyt), muuten tiedosto
                std::unique_ptr<ksamp::SampleData> d;
                if (e->hasAttribute ("flac")) d = decodeSample (e->getStringAttribute ("flac"));
                if (! d) d = readSampleFile (juce::File (path), err);
                if (! d) { d = std::make_unique<ksamp::SampleData>(); d->length = 0; }   // muistetaan polku, vaikka tiedosto puuttuu
                sampleBank.put (id, std::move (d), path.toStdString(), now);
            }
    }
    {   // MIXER-MODUULI: puuttuu vanhoista tiloista -> oletukset (väylät ja master neutraalit)
        float m[kMixFloats]; mixDefaults (m);
        if (auto* me = xml->getChildByName ("MIX")) stringToFloats (me->getStringAttribute ("v"), m, kMixFloats);
        if (m[mScRel] < 1.0f) { m[mScHold] = 20.0f; m[mScRel] = 250.0f; m[mScShape] = 0.0f; }   // ennen v0.29: paikat tyhjiä
        for (int i = 0; i < kMixFloats; ++i) kit.mix[(size_t) i].store (m[i]);
        mixSlot = 0; mixSlotUsed[0] = true; mixSlotUsed[1] = false; mixStore[0].clear(); mixStore[1].clear();
        if (auto* ab = xml->getChildByName ("MIXAB"))
        {
            mixSlot = juce::jlimit (0, 1, ab->getIntAttribute ("slot", 0));
            const int o = 1 - mixSlot, n = ab->getIntAttribute ("n", 0);
            mixStore[o].assign ((size_t) juce::jmax (0, n), 0.0f);
            if (n > 0) { stringToFloats (ab->getStringAttribute ("other"), mixStore[o].data(), n); mixSlotUsed[o] = true; }
        }
    }
    {   // LOGIC-MODUULI: puuttuu vanhoista tiloista -> oletukset (pois päältä)
        auto ls = pum::logic::defaults();
        if (auto* le = xml->getChildByName ("LOGIC")) stringToFloats (le->getStringAttribute ("v"), ls.data(), pum::logic::kLogicFloats);
        logic.load (ls);
        for (int k = 0; k < pum::logic::kSlots; ++k) { logicSlotUsed[(size_t) k].store (false); logicSlots[(size_t) k].load (pum::logic::defaults()); }
        if (auto* se = xml->getChildByName ("LOGICSLOTS"))
            for (auto* e : se->getChildWithTagNameIterator ("S"))
            {
                const int k = e->getIntAttribute ("i", -1);
                if (! juce::isPositiveAndBelow (k, pum::logic::kSlots)) continue;
                auto s = pum::logic::defaults(); stringToFloats (e->getStringAttribute ("v"), s.data(), pum::logic::kLogicFloats);
                logicSlots[(size_t) k].load (s); logicSlotUsed[(size_t) k].store (true);
            }
    }
    ++dataVersion;
}

// ---------------------------------------------------------------------------
// Asetukset
juce::File PumProcessor::outputFolder() const
{
    auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings();
    const auto def = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pum");
    return s ? juce::File (s->getValue ("outputFolder", def.getFullPathName())) : def;
}
void PumProcessor::setOutputFolder (const juce::File& f) { setSetting ("outputFolder", f.getFullPathName()); }
bool PumProcessor::normalizeOn() const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getBoolValue ("normalize", true) : true; }
int PumProcessor::theme() const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getIntValue ("theme", 0) : 0; }
double PumProcessor::uiScale() const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getDoubleValue ("uiScale", 0.0) : 0.0; }
bool PumProcessor::newMarkersOn() const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getBoolValue ("newMarkers", true) : true; }
bool PumProcessor::crtOn() const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getBoolValue ("crt", true) : true; }
const std::vector<int>& PumProcessor::favs (int gen) const
{
    if (! favLoaded)
    {
        favLoaded = true;
        if (auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings())
            for (int g = 0; g < (int) favCache.size(); ++g)
            {
                juce::StringArray t; t.addTokens (s->getValue ("favs" + juce::String (g)), ",", "");
                for (auto& x : t)
                {
                    const int i = x.getIntValue();
                    if (x.isNotEmpty() && i >= 0 && i < pum::kLayerFloats && pum::descFor (i) != nullptr && pum::descForGen (i, g) && (int) favCache[(size_t) g].size() < kFavMax)
                        favCache[(size_t) g].push_back (i);
                }
            }
    }
    return favCache[(size_t) juce::jlimit (0, (int) favCache.size() - 1, gen)];
}
bool PumProcessor::isFav (int gen, int idx) const { const auto& f = favs (gen); return std::find (f.begin(), f.end(), idx) != f.end(); }
bool PumProcessor::anyFavs() const { favs (0); for (auto& f : favCache) if (! f.empty()) return true; return false; }
bool PumProcessor::toggleFav (int gen, int idx)
{
    favs (gen);
    auto& f = favCache[(size_t) juce::jlimit (0, (int) favCache.size() - 1, gen)];
    if (auto it = std::find (f.begin(), f.end(), idx); it != f.end()) f.erase (it);
    else { if ((int) f.size() >= kFavMax) return false; f.push_back (idx); }
    juce::StringArray t; for (int i : f) t.add (juce::String (i));
    setSetting ("favs" + juce::String (gen), t.joinIntoString (","));
    return true;
}
juce::String PumProcessor::settingString (const juce::String& key) const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getValue (key) : juce::String(); }
void PumProcessor::setSetting (const juce::String& key, const juce::var& v)
{
    if (auto* s = settings.getUserSettings()) { s->setValue (key, v); s->saveIfNeeded(); }
}

// ---------------------------------------------------------------------------
// WAV-tallennus: <kansio>/<kategoria><nnn>.wav, numero = suurin olemassa oleva + 1, ei dialogeja
juce::File PumProcessor::nextFileFor (int pad) const
{
    const auto folder = outputFolder();
    const juce::String prefix = categoryFile ((int) kit.pad[(size_t) pad].p[pCategory].load());
    int maxN = 0;
    if (folder.isDirectory())
        for (const auto& e : juce::RangedDirectoryIterator (folder, false, prefix + "*.wav", juce::File::findFiles))
        {
            const auto name = e.getFile().getFileNameWithoutExtension();
            const auto num = name.substring (prefix.length());
            if (num.isNotEmpty() && num.containsOnly ("0123456789")) maxN = juce::jmax (maxN, num.getIntValue());
        }
    return folder.getChildFile (prefix + juce::String (maxN + 1).paddedLeft ('0', 3) + ".wav");
}

bool PumProcessor::writeWavFile (const juce::File& f, std::vector<float>& L, std::vector<float>& R, int n, const std::unordered_map<juce::String, juce::String>* meta)
{
    if (n <= 0) return false;
    if (normalizeOn())
    {
        float pk = 0.0f;
        for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (L[(size_t) i]), std::abs (R[(size_t) i]));
        if (pk > 1e-6f) { const float g = juce::Decibels::decibelsToGain (-0.3f) / pk; for (int i = 0; i < n; ++i) { L[(size_t) i] *= g; R[(size_t) i] *= g; } }
    }
    for (int i = 0; i < n; ++i) { L[(size_t) i] = juce::jlimit (-1.0f, 1.0f, L[(size_t) i]); R[(size_t) i] = juce::jlimit (-1.0f, 1.0f, R[(size_t) i]); }
    f.getParentDirectory().createDirectory();
    std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (f);
    if (! static_cast<juce::FileOutputStream*> (out.get())->openedOk()) return false;
    juce::WavAudioFormat wav;
    auto opts = juce::AudioFormatWriterOptions().withSampleRate (currentSampleRate()).withNumChannels (2).withBitsPerSample (24);
    if (meta != nullptr) opts = opts.withMetadataValues (*meta);
    auto writer = wav.createWriterFor (out, opts);
    if (! writer) return false;
    const float* chans[2] = { L.data(), R.data() };
    return writer->writeFromFloatArrays (chans, 2, n);
}

void PumProcessor::renderLayersToWav (int pad, const std::array<LayerSnap, kLayers>& layers, uint32_t seed, float vel, const juce::File& f)
{
    const juce::ScopedLock sl (offlineLock);
    if (offlineRate != currentSampleRate()) { offline.prepare (currentSampleRate()); offlineRate = currentSampleRate(); }
    std::vector<float> L, R;
    const auto& pd = kit.pad[(size_t) pad];
    offline.setTempo (tempoNow.load());
    readMix (mixOff, true); offline.setMix (mixOff);   // MIXER-MODUULI: WAV sisältää padin ketjun, väylät ja masterin
    const int n = renderHit (offline, layers, pd.p[pLevel].load(), pd.p[pPan].load(), vel, seed, L, R, 6.0, pad);
    writeWavFile (f, L, R, n);
}

// ---------------------------------------------------------------------------
// Sekvensserin askeleen iskut (reaaliaika ja SAVE LOOP): swing, groove, VARY ja rullat. Palauttaa askeleen ajan
// (16-osina). f (aika 16-osina, padi, velocity, lisätaso dB).
void PumProcessor::seqRoles (const Kit& kit, int* roles)
{
    for (int p = 0; p < kPads; ++p)
    {
        const int c = (int) kit.pad[(size_t) p].p[pCategory].load();
        roles[p] = c == catKick ? pum::steps::roKick : (c == catSnare || c == catClap) ? pum::steps::roSnare
                 : c == catHat ? pum::steps::roHat : c == catCymbal ? pum::steps::roRide : pum::steps::roNone;
    }
}
// v0.38: f (aika, padi, velocity, lisätaso dB, askel). Raitakohtainen pituus (askel ja kierros raidan omasta pituudesta),
// ehdot, todennäköisyys (deterministinen: sama 16-osa antaa saman tuloksen, joten SAVE LOOP ja MIDI vastaavat soittoa),
// mikroajoitus, rullan ajoitus ja voimakkuus. VARYn luomat iskut eivät käytä askeleen lisätietoja.
template <typename F>
double PumProcessor::seqStepEvents (const Kit& kit, long k, int len, double swing, double groove, double varyAmt, const int* roles, F&& f)
{
    namespace S = pum::steps;
    const double tk = (double) k + ((k & 1) ? swing * 0.5 : 0.0) + groove * S::grooveBreak ((int) (k % 16));
    const int fe = kit.fillEvery.load();
    const bool fill = kit.fill.load() || (fe > 1 && (k / len) % fe == fe - 1);
    for (int p = 0; p < kPads; ++p)
    {
        const int tl = kit.trackLenOf (p, len);
        const int step = (int) (k % tl);
        const uint8_t own = kit.seq[(size_t) p][(size_t) step].load();
        uint8_t st = own;
        if (varyAmt > 0.0) st = S::vary (st, roles[p], p, step, k / 16, len, varyAmt, 0x51u);
        const int lvl = S::level (st);
        if (lvl == 0) continue;
        if (S::level (own) == 0)   // VARYn lisäämä isku
        {
            const int n = S::hits (st);
            for (int i = 0; i < n; ++i) f (tk + (double) i / n, p, S::rollVel (S::velocity (lvl), i, n, S::crescendo (st)), S::levelDb (lvl), -1);
            continue;
        }
        const auto& x = kit.seqx[(size_t) p][(size_t) step];
        if (! S::condPlays (x.cond.load(), k / tl, fill)) continue;
        const int prob = x.prob.load();
        if (prob < 100 && S::uni (S::hash ((uint32_t) k, (uint32_t) p, (uint32_t) step, 0x9B0Bu)) * 100.0 >= (double) prob) continue;
        const uint8_t r = x.roll.load();
        const bool vr = st != own;   // VARY muutti askelta (esim. tuplaisku): käytä sen rullaa
        const int n = vr ? S::hits (st) : S::totalHits (st, r);
        float vel = S::velocity (lvl);
        for (int i = 0; i < S::kLocks; ++i) if (x.lt[(size_t) i].load() == S::ltVel) vel = std::clamp (x.lv[(size_t) i].load(), 0.02f, 1.0f);
        const double t0 = tk + 0.01 * (double) x.micro.load();
        for (int i = 0; i < n; ++i)
            f (t0 + S::rollPos (i, n, vr ? 0 : S::rollTime (r)), p, S::rollVelX (vel, i, n, S::crescendo (st), ! vr && S::decrescendo (r)), S::levelDb (lvl), step);
    }
    return tk;
}

std::vector<PumProcessor::SeqHit> PumProcessor::seqHits (long k0, long k1) const
{
    std::vector<SeqHit> h;
    const int len = kit.seqLen.load() > 16 ? 32 : 16;
    int roles[kPads]; seqRoles (kit, roles);
    const double swing = kit.swing.load(), groove = kit.groove.load(), varyAmt = kit.vary.load();
    for (long k = juce::jmax (0L, k0); k < k1; ++k)
        seqStepEvents (kit, k, len, swing, groove, varyAmt, roles, [&] (double t, int p, float vel, float db, int st) { h.push_back ({ t, p, vel, db, st }); });
    std::stable_sort (h.begin(), h.end(), [] (const SeqHit& a, const SeqHit& b) { return a.t < b.t; });
    return h;
}
int PumProcessor::seqCycleSteps() const
{
    namespace S = pum::steps;
    const int len = kit.seqLen.load() > 16 ? 32 : 16;
    long total = len;
    bool varies = kit.vary.load() > 0.0f;
    for (int p = 0; p < kPads; ++p)
    {
        const int tl = kit.trackLenOf (p, len);
        long mult = 1; bool used = false;
        for (int st = 0; st < tl; ++st)
        {
            if (S::level (kit.seq[(size_t) p][(size_t) st].load()) == 0) continue;
            used = true;
            const auto& x = kit.seqx[(size_t) p][(size_t) st];
            const int c = x.cond.load();
            const long m = (c >= S::cd1of2 && c <= S::cd2of2) ? 2 : (c >= S::cd1of3 && c <= S::cd3of3) ? 3 : (c >= S::cd1of4 && c <= S::cd4of4) ? 4 : 1;
            mult = std::lcm (mult, m);
            if (x.prob.load() < 100 || c == S::cdFirst || c == S::cdNotFirst) varies = true;
        }
        if (used) total = std::lcm (total, (long) tl * mult);
        if (total > 1024) return 1024;
    }
    const int fe = kit.fillEvery.load();
    if (fe > 1) total = std::lcm (total, (long) len * fe);
    if (varies) total = std::lcm (total, (long) len * 4);   // satunnaisuus ja FIRST: vähintään 4 kierrosta
    return (int) juce::jmin (1024L, total);
}

// v0.38 kuvion vienti MIDInä: nuotit C1 + padi (sama kuin Pumin oma MIDI-kartta), velocity iskun mukaan (haamu hiljaisempi),
// mikroajoitus, swing, groove ja rullat ajoituksena. Pituus: kunnes kaikki raidat ja ehdot palaavat alkuun (enintään 64 tahtia).
// Parametrilukot eivät siirry (ne soivat vain Pumin sekvensserissä).
juce::File PumProcessor::midiFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pum").getChildFile ("midi");
}
juce::File PumProcessor::saveMidi()
{
    const auto dir = midiFolder();
    if (! dir.createDirectory()) return {};
    const int total = seqCycleSteps();
    const auto hits = seqHits (0, total);
    constexpr int ppq = 960; constexpr double tick16 = ppq / 4.0;
    const double bpm = juce::jlimit (30.0, 300.0, (double) kit.bpm.load());
    juce::MidiMessageSequence tr;
    tr.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::lround (60000000.0 / bpm)), 0.0);
    tr.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    int notes = 0;
    for (const auto& h : hits)
    {
        const double t = juce::jmax (0.0, h.t);
        if (t >= (double) total) continue;
        const int note = kFirstNote + h.pad;
        const float v = juce::jlimit (0.01f, 1.0f, h.vel * juce::Decibels::decibelsToGain (0.5f * h.db));
        tr.addEvent (juce::MidiMessage::noteOn (10, note, v), std::round (t * tick16));
        tr.addEvent (juce::MidiMessage::noteOff (10, note), std::round (t * tick16) + 24.0);
        ++notes;
    }
    tr.addEvent (juce::MidiMessage::endOfTrack(), (double) total * tick16);
    tr.sort(); tr.updateMatchedPairs();
    juce::MidiFile mf; mf.setTicksPerQuarterNote (ppq); mf.addTrack (tr);
    juce::File f;
    for (int n = 1; n < 1000; ++n) { f = dir.getChildFile ("pattern" + juce::String (n).paddedLeft ('0', 3) + "_" + juce::String (juce::roundToInt (bpm)) + "bpm.mid"); if (! f.exists()) break; }
    if (f.exists()) return {};
    {
        juce::FileOutputStream os (f);
        if (! os.openedOk() || ! mf.writeTo (os, 0)) return {};
        os.flush();
    }
    lastMidiInfo = juce::String (notes) + " NOTES, " + juce::String (total / 16.0, total % 16 ? 2 : 0) + " BARS";
    return f;
}

// KOMPRESSORIN AUTO: ks. PluginProcessor.h
namespace
{
const int kAutoMaster[] = { pum::mCompThr, pum::mCompRatio, pum::mCompAtk, pum::mCompRel, pum::mCompMakeup };
const int kAutoMb[] = { pum::mMbLow, pum::mMbMid, pum::mMbHigh, pum::mMbSpeed };
// v0.39: MULTIBAND AUTO soitosta: kaistan huipun staattinen vaimennus (dB), jolla mittarin vaimennus on noin 3 dB kuten kuviohaussa.
// Sovitettu testikuvioon (kick, clap, hatti): matalan kaistan iskut ovat pitkiä (attack ei leikkaa), keski- ja yläkaistan lyhyitä.
constexpr double kMbStatic[3] = { 4.0, 8.5, 9.5 };
}
void PumProcessor::compAutoUndo (int which, const std::array<float, 8>& prev)
{
    if (which != 1) { int k = 0; for (int i : kAutoMaster) kit.mix[(size_t) i].store (prev[(size_t) k++]); }
    else { int k = 0; for (int i : kAutoMb) kit.mix[(size_t) i].store (prev[(size_t) k++]); }
}
juce::String PumProcessor::compAuto (int which, std::array<float, 8>& prev, float glueGr)
{
    const juce::ScopedLock sl (offlineLock);
    const double fsr = currentSampleRate();
    const double bpm = juce::jlimit (30.0, 300.0, (double) tempoNow.load());
    const int len = kit.seqLen.load() > 16 ? 32 : 16;
    const double spx = 60.0 / bpm / 4.0 * fsr;
    const int loopN = (int) std::lround (len * spx);
    struct E { int at; int pad; float vel, db; int step = -1; };
    std::vector<E> ev;
    int roles[kPads]; seqRoles (kit, roles);
    const double swing = kit.swing.load(), groove = kit.groove.load(), varyAmt = kit.vary.load();
    for (long k = 0; k < 2L * len; ++k)
        seqStepEvents (kit, k, len, swing, groove, varyAmt, roles, [&] (double t, int p, float vel, float db, int st)
        { ev.push_back ({ (int) std::lround (t * spx), p, vel, db, st }); });
    if (ev.empty())
    {
        // v0.35: tyhjä kuvio -> jos Pum on soinut äskettäin (isännän MIDI tai padit), arvio soineen äänen tasosta ilman hakua
        if (juce::Time::getMillisecondCounter() - playStamp.load() > 20000u || playPeakDb.load() < -50.0f) return {};
        if (which == 1)   // v0.39: MULTIBAND AUTO soineesta äänestä: kaistan huipusta staattisen käyrän mukaan (ei hakua)
        {
            { int k = 0; for (int i : kAutoMb) prev[(size_t) k++] = kit.mix[(size_t) i].load(); }
            const int idx[3] = { pum::mMbLow, pum::mMbMid, pum::mMbHigh };
            static const char* bn[3] = { " LOW ", " MID ", " HIGH " };
            juce::String s = "MULTIBAND AUTO (from what just played, estimate):";
            for (int b = 0; b < 3; ++b)
            {
                const double pk = playBandDb[(size_t) b].load();
                // Monikaista: kynnys -4 - 32 x määrä, suhde 1,5 + 4,5 x määrä. Staattinen vaimennus huipussa = (huippu - kynnys)(1 - 1/suhde);
                // tavoite kMbStatic[b] (huipun staattinen vaimennus on suurempi kuin mittarin näyttämä attackin takia; sovitettu kuviohakuun)
                auto grAt = [pk] (double a) { const double thr = -4.0 - 32.0 * a, ratio = 1.5 + 4.5 * a; return std::max (0.0, pk - thr) * (1.0 - 1.0 / ratio); };
                double lo = 0.0, hi = 1.0;
                for (int it = 0; it < 20; ++it) { const double a = 0.5 * (lo + hi); if (grAt (a) > kMbStatic[b]) hi = a; else lo = a; }
                float v = (float) std::round (0.5 * (lo + hi) * 100.0) / 100.0f;
                if (pk < -40.0 || (v > 0.97f && grAt (1.0) < 0.5 * kMbStatic[b])) v = 0.0f;   // kaistalla ei sisältöä
                kit.mix[(size_t) idx[b]].store (v);
                s << bn[b] << juce::roundToInt (v * 100.0f) << " %";
            }
            return s + "  (band peaks " + juce::String (playBandDb[0].load(), 0) + " / " + juce::String (playBandDb[1].load(), 0) + " / " + juce::String (playBandDb[2].load(), 0) + " dB; right-click = undo)";
        }
        const bool glue = which == 2;
        { int k = 0; for (int i : kAutoMaster) prev[(size_t) k++] = kit.mix[(size_t) i].load(); }
        const double pk = playPeakDb.load(), crest = pk - playRmsDb.load();
        const float ratio = glue ? 4.0f : crest > 16.0 ? 4.0f : crest > 10.0 ? 3.0f : 2.0f;
        const float gr = glue ? juce::jlimit (2.0f, 14.0f, glueGr) : 4.0f;
        const float atk = glue ? 3.0f : crest > 12.0 ? 20.0f : 10.0f;
        const float rel = (float) std::round (juce::jlimit (30.0, 400.0, (glue ? 0.5 : 2.0) * 60000.0 / bpm / 4.0));
        const float thr = std::round (juce::jlimit (-48.0f, 0.0f, (float) pk - gr / (1.0f - 1.0f / ratio) - 1.0f) * 2.0f) / 2.0f;
        const float makeup = std::round (0.4f * gr * 2.0f) / 2.0f;
        kit.mix[pum::mCompThr].store (thr); kit.mix[pum::mCompRatio].store (ratio); kit.mix[pum::mCompAtk].store (atk);
        kit.mix[pum::mCompRel].store (rel); kit.mix[pum::mCompMakeup].store (makeup);
        return juce::String (glue ? "MASTER COMP GLUE" : "MASTER COMP AUTO") + " (from what just played, estimate): THR " + juce::String (thr, 1) + " dB, RATIO " + juce::String (ratio, 0)
             + ", ATK " + juce::String (atk, 0) + " ms, REL " + juce::String (rel, 0) + " ms, MAKEUP +" + juce::String (makeup, 1) + " dB  (peak " + juce::String (pk, 1) + " dB, crest "
             + juce::String (crest, 0) + " dB; right-click = undo)";
    }
    std::stable_sort (ev.begin(), ev.end(), [] (const E& x, const E& y) { return x.at < y.at; });
    std::vector<float> L ((size_t) (2 * loopN)), R ((size_t) (2 * loopN));
    struct Res { double peakDb, rmsDb; float gr, grMb[3]; double head, gap; };   // head / gap: iskun (neljäsosan) alkuneljänneksen ja loppupuoliskon RMS (dB)
    // kuvio kahdesti, mittaus toisesta kierroksesta (hännät mukana)
    auto run = [&] (const pum::MixSnap& ms)
    {
        auto eng = std::make_unique<pum::Engine> (32, 16, 8, 8, 16, 16);
        eng->prepare (fsr); eng->setTempo (bpm); eng->setMix (ms);
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        juce::Random rnd (1234);
        Res r { -120, -120, 0, { 0, 0, 0 }, -120, -120 };
        size_t e = 0;
        for (int pos = 0; pos < 2 * loopN; )
        {
            while (e < ev.size() && ev[e].at <= pos) { eng->triggerFromKit (kit, ev[e].pad, ev[e].vel, (uint32_t) rnd.nextInt(), ev[e].db, ev[e].step); ++e; }
            int next = 2 * loopN;
            if (e < ev.size()) next = juce::jmin (next, ev[e].at);
            const int m = juce::jmin (256, juce::jmax (1, next - pos));
            eng->render (L.data() + pos, R.data() + pos, m);
            if (pos >= loopN) { r.gr = std::max (r.gr, eng->mixer.grMaster); for (int b = 0; b < 3; ++b) r.grMb[b] = std::max (r.grMb[b], eng->mixer.grMb[b]); }
            pos += m;
        }
        double pk = 0, sq = 0;
        for (int i = loopN; i < 2 * loopN; ++i) { pk = std::max (pk, (double) std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]))); sq += 0.5 * ((double) L[(size_t) i] * L[(size_t) i] + (double) R[(size_t) i] * R[(size_t) i]); }
        r.peakDb = 20.0 * std::log10 (pk + 1e-9); r.rmsDb = 10.0 * std::log10 (sq / std::max (1, loopN) + 1e-12);
        double hs = 0, gs = 0; long hn = 0, gn = 0; const double beat = 4.0 * spx;
        for (int i = loopN; i < 2 * loopN; ++i)
        {
            const double ph = std::fmod ((double) (i - loopN), beat) / beat;
            const double e = 0.5 * ((double) L[(size_t) i] * L[(size_t) i] + (double) R[(size_t) i] * R[(size_t) i]);
            if (ph < 0.25) { hs += e; ++hn; } else if (ph >= 0.5) { gs += e; ++gn; }
        }
        r.head = 10.0 * std::log10 (hs / std::max (1L, hn) + 1e-12); r.gap = 10.0 * std::log10 (gs / std::max (1L, gn) + 1e-12);
        return r;
    };
    pum::MixSnap ms; readMix (ms);
    ms.mix[pum::mLimit] = 0; ms.mix[pum::mBypass] = 0;   // limitteri ei saa peittää mittausta
    if (which == 0 || which == 2)
    {
        const bool glue = which == 2;
        { int k = 0; for (int i : kAutoMaster) prev[(size_t) k++] = kit.mix[(size_t) i].load(); }
        ms.mix[pum::mCompRatio] = 1; ms.mix[pum::mCompMakeup] = 0;
        const Res dry = run (ms);
        if (dry.peakDb < -60.0) return {};
        const double crest = dry.peakDb - dry.rmsDb;
        // huippuinen materiaali (iso crest): isompi suhde ja hitaampi attack (iskut läpi); tasainen: pieni suhde
        // GLUE (house-mittaus, docs/SAMPLEPAKETIT.md): kompressori painaa iskun kohdalla ja palautuu ennen seuraavaa 8-osaa,
        // jolloin iskujen välit nousevat (mitattu käsitellyistä house-luupeista: iskut -0,6...-1,7 dB, välit +1,5...3,5 dB).
        // ATTACK ja RELEASE haetaan alempana kokeilemalla.
        const float ratio = glue ? 4.0f : crest > 16.0 ? 4.0f : crest > 10.0 ? 3.0f : 2.0f;
        const float atk = glue ? 30.0f : crest > 12.0 ? 20.0f : 10.0f;
        const float rel = (float) juce::jlimit (80.0, 400.0, (glue ? 2.0 : 2.0) * 60000.0 / bpm / 4.0);   // kaksi 16-osaa = 8-osa: ehtii palautua iskujen välissä
        ms.mix[pum::mCompRatio] = ratio; ms.mix[pum::mCompAtk] = atk; ms.mix[pum::mCompRel] = rel;
        const float target = glue ? juce::jlimit (2.0f, 14.0f, glueGr) : 4.0f;   // tavoite 3-6 dB:n keskeltä; GLUE: LIGHT 4 / MEDIUM 6 / HEAVY 10
        float lo = -48.0f, hi = 0.0f; Res wet = dry;
        auto bisect = [&] (int iters)
        {
            lo = -48.0f; hi = 0.0f;
            for (int it = 0; it < iters; ++it)
            {
                const float thr = 0.5f * (lo + hi);
                ms.mix[pum::mCompThr] = thr; wet = run (ms);
                if (wet.gr > target) lo = thr; else hi = thr;
            }
        };
        if (glue)
        {
            // kokeillaan muutama ATTACK / RELEASE -pari ja valitaan se, jolla iskujen välit nousevat eniten suhteessa iskuihin
            const double s16 = 60000.0 / bpm / 4.0;
            const float atks[] = { 3.0f, 10.0f }; const double rels[] = { 0.5 * s16, s16 };   // hitaammat eivät ehdi palautua iskun aikana (kokeiltu)
            double best = -1e9; float bA = 10.0f, bR = (float) s16;
            for (float a : atks) for (double rl : rels)
            {
                ms.mix[pum::mCompAtk] = a; ms.mix[pum::mCompRel] = (float) juce::jlimit (30.0, 400.0, rl);
                bisect (4);
                const double lift = (wet.gap - dry.gap) - (wet.head - dry.head);
                if (lift > best) { best = lift; bA = a; bR = (float) juce::jlimit (30.0, 400.0, rl); }
            }
            ms.mix[pum::mCompAtk] = bA; ms.mix[pum::mCompRel] = std::round (bR);
        }
        bisect (8);
        const float atkF = ms.mix[pum::mCompAtk], relF = ms.mix[pum::mCompRel];
        const float thr = std::round (0.5f * (lo + hi) * 2.0f) / 2.0f;
        ms.mix[pum::mCompThr] = thr; wet = run (ms);
        const float makeup = (float) juce::jlimit (0.0, 6.0, std::round ((dry.rmsDb - wet.rmsDb) * 2.0) / 2.0);   // äänekkyys ennallaan (A/B-vertailu reilu)
        kit.mix[pum::mCompThr].store (thr); kit.mix[pum::mCompRatio].store (ratio); kit.mix[pum::mCompAtk].store (atkF);
        kit.mix[pum::mCompRel].store (relF); kit.mix[pum::mCompMakeup].store (makeup);
        if (glue) kit.mix[pum::mCompMix].store (1.0f);
        const double lift = (wet.gap - dry.gap) - (wet.head - dry.head);
        return juce::String (glue ? "MASTER COMP GLUE: THR " : "MASTER COMP AUTO: THR ") + juce::String (thr, 1) + " dB, RATIO " + juce::String (ratio, 0) + ", ATK " + juce::String (atkF, 0) + " ms, REL " + juce::String (relF, 0)
             + " ms, MAKEUP +" + juce::String (makeup, 1) + " dB  (GR " + juce::String (wet.gr, 1) + " dB, gaps " + (lift >= 0 ? "+" : "") + juce::String (lift, 1) + " dB vs. hits; right-click = undo)";
    }
    { int k = 0; for (int i : kAutoMb) prev[(size_t) k++] = kit.mix[(size_t) i].load(); }
    ms.mix[pum::mCompRatio] = 1;   // monikaista on ennen master-kompressoria: mitataan yksin
    const float target = 3.0f;
    float lo[3] = { 0, 0, 0 }, hi[3] = { 1, 1, 1 }; Res wet {};
    const int idx[3] = { pum::mMbLow, pum::mMbMid, pum::mMbHigh };
    for (int it = 0; it < 7; ++it)
    {
        for (int b = 0; b < 3; ++b) ms.mix[(size_t) idx[b]] = 0.5f * (lo[b] + hi[b]);
        wet = run (ms);
        if (wet.peakDb < -60.0) return {};
        for (int b = 0; b < 3; ++b) { if (wet.grMb[b] > target) hi[b] = 0.5f * (lo[b] + hi[b]); else lo[b] = 0.5f * (lo[b] + hi[b]); }
    }
    juce::String s = "MULTIBAND AUTO:";
    static const char* bn[3] = { " LOW ", " MID ", " HIGH " };
    for (int b = 0; b < 3; ++b)
    {
        // kaista, jossa ei ole sisältöä, ei saavuta tavoitetta täysilläkään: jätetään pois päältä
        float v = std::round (0.5f * (lo[b] + hi[b]) * 100.0f) / 100.0f;
        if (v > 0.97f && wet.grMb[b] < 0.5f * target) v = 0.0f;
        kit.mix[(size_t) idx[b]].store (v);
        s << bn[b] << juce::roundToInt (v * 100.0f) << " %";
    }
    return s + "  (target GR 3 dB per band; right-click AUTO = undo)";
}

// SAVE LOOP: kuvio (16 tai 32 askelta) WAViksi tarkalleen kuvion mittaisena. Kuvio soitetaan kahdesti ja talteen
// otetaan toinen kierros, jolloin hännät kiertyvät alkuun (saumaton luuppi). WAVissa: cue-pisteet jokaisen iskun
// kohdalla (nimet: askel ja padit), smpl-luuppi koko pituudelta. Renoisessa: Slices > tasajako 16 / 32 osaan osuu
// suoraan askeliin (ilman groovea), tai cue-pisteet ohjelmissa, jotka lukevat ne.
juce::File PumProcessor::saveLoop()
{
    const juce::ScopedLock sl (offlineLock);
    const double fsr = currentSampleRate();
    auto eng = std::make_unique<pum::Engine> (32, 16, 8, 8, 16, 16);
    eng->prepare (fsr);
    const double bpm = juce::jlimit (30.0, 300.0, (double) tempoNow.load());
    eng->setTempo (bpm);
    pum::MixSnap ms; readMix (ms); eng->setMix (ms);
    const int len = kit.seqLen.load() > 16 ? 32 : 16;
    const double spx = 60.0 / bpm / 4.0 * fsr;   // näytettä / 16-osa
    const int loopN = (int) std::lround (len * spx);
    struct E { int at; int pad; float vel, db; int step = -1; };
    std::vector<E> ev;
    int roles[kPads]; seqRoles (kit, roles);
    const double swing = kit.swing.load(), groove = kit.groove.load(), varyAmt = kit.vary.load();
    // v0.38: molemmat kierrokset lasketaan kuvion ensimmäisenä kierroksena (ehdot 1:N ja FIRST soivat, todennäköisyys sama),
    // joten hännät kiertävät oikein. Kuvion reunan yli aikaistetut / myöhästetyt iskut kiertävät toiseen päähän.
    for (int rp = 0; rp < 2; ++rp)
        for (long k = 0; k < (long) len; ++k)
            seqStepEvents (kit, k, len, swing, groove, varyAmt, roles, [&] (double t, int p, float vel, float db, int st)
            { ev.push_back ({ (int) std::lround ((std::fmod (t + len, (double) len) + rp * len) * spx), p, vel, db, st }); });
    std::stable_sort (ev.begin(), ev.end(), [] (const E& x, const E& y) { return x.at < y.at; });
    std::vector<float> L ((size_t) (2 * loopN), 0.0f), R ((size_t) (2 * loopN), 0.0f);
    juce::Random rnd (1234);
    size_t e = 0;
    for (int pos = 0; pos < 2 * loopN; )
    {
        while (e < ev.size() && ev[e].at <= pos) { eng->triggerFromKit (kit, ev[e].pad, ev[e].vel, (uint32_t) rnd.nextInt(), ev[e].db, ev[e].step); ++e; }
        int next = 2 * loopN;
        if (e < ev.size()) next = juce::jmin (next, ev[e].at);
        const int m = juce::jmin (256, juce::jmax (1, next - pos));
        eng->render (L.data() + pos, R.data() + pos, m);
        pos += m;
    }
    std::vector<float> oL (L.begin() + loopN, L.end()), oR (R.begin() + loopN, R.end());
    // cue-pisteet: toisen kierroksen iskut kuvion alusta laskettuna, yksi per isku-ajankohta
    std::unordered_map<juce::String, juce::String> md;
    int nc = 0;
    for (size_t i = 0; i < ev.size(); )
    {
        if (ev[i].at < loopN || ev[i].at >= 2 * loopN) { ++i; continue; }
        const int at = ev[i].at - loopN;
        juce::String names;
        size_t j = i;
        for (; j < ev.size() && ev[j].at == ev[i].at; ++j) names << (names.isEmpty() ? "" : "+") << padNames[ev[j].pad];
        const juce::String c = "Cue" + juce::String (nc);
        md[c + "Identifier"] = juce::String (nc + 1);
        md[c + "Offset"] = juce::String (at); md[c + "BlockStart"] = "0"; md[c + "ChunkStart"] = "0";
        const juce::String lb = "CueLabel" + juce::String (nc);
        md[lb + "Identifier"] = juce::String (nc + 1);
        md[lb + "Text"] = juce::String (at / spx + 1.0, 2) + " " + names;
        ++nc; i = j;
    }
    md["NumCuePoints"] = juce::String (nc); md["NumCueLabels"] = juce::String (nc);
    md["NumSampleLoops"] = "1"; md["Loop0Identifier"] = "0"; md["Loop0Type"] = "0";
    md["Loop0Start"] = "0"; md["Loop0End"] = juce::String (loopN - 1);
    md["MidiUnityNote"] = "60";
    const auto folder = outputFolder();
    int maxN = 0;
    if (folder.isDirectory())
        for (const auto& de : juce::RangedDirectoryIterator (folder, false, "loop*.wav", juce::File::findFiles))
        {
            const auto num = de.getFile().getFileNameWithoutExtension().substring (4).upToFirstOccurrenceOf ("_", false, false);
            if (num.containsOnly ("0123456789") && num.isNotEmpty()) maxN = juce::jmax (maxN, num.getIntValue());
        }
    const auto f = folder.getChildFile ("loop" + juce::String (maxN + 1).paddedLeft ('0', 3) + "_" + juce::String (juce::roundToInt (bpm)) + "bpm.wav");
    lastLoopCues = nc;
    return writeWavFile (f, oL, oR, loopN, &md) ? f : juce::File();
}

juce::File PumProcessor::saveWav (int pad)
{
    if (! juce::isPositiveAndBelow (pad, kPads)) return {};
    const auto f = nextFileFor (pad);
    renderLayersToWav (pad, padSnap (kit, pad), lastSeed[(size_t) pad].load(), lastVel[(size_t) pad].load(), f);
    return f.existsAsFile() ? f : juce::File();
}

// Variaatiot: pieni satunnainen muunnelma tyypillisen alueen sisällä + uusi elävyyssiemen
juce::Array<juce::File> PumProcessor::saveVariations (int pad, int count)
{
    juce::Array<juce::File> files;
    if (! juce::isPositiveAndBelow (pad, kPads)) return files;
    juce::Random rnd;
    const auto base = padSnap (kit, pad);
    for (int v = 0; v < count; ++v)
    {
        auto layers = base;
        for (auto& s : layers)
            for (const auto& d : descs())
            {
                if (d.idx < iNoiseA || d.unit == uChoice || d.unit == uInt || ! descForGen (d.idx, (int) s[iGen])) continue;   // valinnat ja määrät pysyvät
                const float n = toNorm (d, s[(size_t) d.idx]) + (rnd.nextFloat() * 2.0f - 1.0f) * 0.04f;
                s[(size_t) d.idx] = fromNorm (d, n);
            }
        const auto f = nextFileFor (pad);
        renderLayersToWav (pad, layers, (uint32_t) rnd.nextInt(), lastVel[(size_t) pad].load(), f);
        if (f.existsAsFile()) files.add (f);
    }
    return files;
}

int PumProcessor::renderPreview (int pad, std::vector<float>& L, std::vector<float>& R)
{
    const juce::ScopedLock sl (offlineLock);
    if (offlineRate != currentSampleRate()) { offline.prepare (currentSampleRate()); offlineRate = currentSampleRate(); }
    const auto& pd = kit.pad[(size_t) pad];
    offline.setTempo (tempoNow.load());
    readMix (mixOff, true); offline.setMix (mixOff);   // MIXER-MODUULI
    return renderHit (offline, padSnap (kit, pad), pd.p[pLevel].load(), pd.p[pPan].load(),
                      lastVel[(size_t) pad].load(), lastSeed[(size_t) pad].load(), L, R, 3.0, pad);
}

#ifndef PUM_NO_PLUGIN_ENTRY
#ifndef PUM_LITE
 #define PUM_LITE 0
#endif
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PumProcessor (PUM_LITE != 0); }
#endif

// ---------------------------------------------------------------------------
// SAMPLER-MODUULI: tiedoston luku ja kytkentä kerrokseen (viestisäie)
std::unique_ptr<ksamp::SampleData> PumProcessor::readSampleFile (const juce::File& f, juce::String& err)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    if (! r) { err = "CANNOT READ " + f.getFileName(); return nullptr; }
    return readSampleReader (std::move (r), f.getFileName(), err);
}

bool PumProcessor::embedOn() const { auto* s = const_cast<juce::ApplicationProperties&> (settings).getUserSettings(); return s ? s->getBoolValue ("embed", true) : true; }

juce::String PumProcessor::encodeSample (int id)
{
    const auto* d = sampleBank.get (id);
    if (d == nullptr || d->length < 16) return {};
    const juce::ScopedLock sl (embedLock);
    auto& c = embedCache[(size_t) (id - 1)];
    if (c.p == d && c.len == d->length && c.rms == d->rms) return c.b64;
    juce::MemoryBlock mb;
    juce::FlacAudioFormat flac;
    {
        std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::MemoryOutputStream> (mb, false);
        auto opts = juce::AudioFormatWriterOptions().withSampleRate (d->rate).withNumChannels (d->channels).withBitsPerSample (24);
        auto w = flac.createWriterFor (os, opts);
        if (w == nullptr) return {};
        const float* ch[2] = { d->ch[0].data(), d->channels > 1 ? d->ch[1].data() : nullptr };
        w->writeFromFloatArrays (ch, d->channels, d->length);
    }
    c = { d, d->length, d->rms, juce::Base64::toBase64 (mb.getData(), mb.getSize()) };
    return c.b64;
}

std::unique_ptr<ksamp::SampleData> PumProcessor::decodeSample (const juce::String& b64)
{
    juce::MemoryOutputStream mo;
    if (! juce::Base64::convertFromBase64 (mo, b64)) return nullptr;
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (mo.getMemoryBlock(), true), true));
    if (! r) return nullptr;
    juce::String err;
    return readSampleReader (std::move (r), "embedded", err);
}

std::unique_ptr<ksamp::SampleData> PumProcessor::readSampleReader (std::unique_ptr<juce::AudioFormatReader> r, const juce::String& name, juce::String& err)
{
    const juce::File f (name);
    const juce::int64 maxLen = (juce::int64) (r->sampleRate * 60.0);
    const int n = (int) std::min (r->lengthInSamples, maxLen);
    if (n < 16) { err = "TOO SHORT: " + f.getFileName(); return nullptr; }
    juce::AudioBuffer<float> b ((int) std::min<unsigned int> (2u, std::max (1u, r->numChannels)), n);
    r->read (&b, 0, n, 0, true, true);
    auto d = std::make_unique<ksamp::SampleData>();
    d->rate = r->sampleRate; d->length = n; d->channels = b.getNumChannels();
    for (int c = 0; c < d->channels; ++c) d->ch[c].assign (b.getReadPointer (c), b.getReadPointer (c) + n);
    // kaksi samaa kanavaa = mono
    if (d->channels == 2 && d->ch[0] == d->ch[1]) { d->channels = 1; d->ch[1].clear(); }
    ksamp::analyze (*d);
    if (r->lengthInSamples > maxLen) err = "CUT TO 60 S: " + f.getFileName();
    return d;
}

juce::String PumProcessor::loadSample (int pad, int layer, const juce::File& f)
{
    juce::String err;
    auto d = readSampleFile (f, err);
    if (! d) return err;
    const double split = d->splitMs;
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const int id = sampleBank.add (std::move (d), f.getFullPathName().toStdString(), now);
    if (id == 0) return "TOO MANY SAMPLES (128)";
    auto& ld = kit.pad[(size_t) pad].layer[(size_t) layer];
    pum::LayerSnap s; pum::readLayer (ld, s);
    const int oldId = (int) s[pum::iGen] == pum::gSample ? (int) std::lround (s[pum::iSmId]) : 0;
    if ((int) s[pum::iGen] != pum::gSample || ! pum::sampleParamsValid (s)) s = pum::defaultLayer (pum::gSample);
    s[pum::iSmId] = (float) id;
    s[pum::iSmStart] = 0.0f; s[pum::iSmEnd] = 1.0f;
    s[pum::iSmSplitMs] = (float) split;
    pum::writeLayer (ld, s);
    releaseIfUnused (oldId);
    if (padNames[pad].isEmpty() || padNames[pad] == "PAD") padNames.set (pad, f.getFileNameWithoutExtension().toUpperCase().substring (0, 16));
    return err;
}

juce::String PumProcessor::loadSampleKeep (int pad, int layer, const juce::File& f)
{
    auto& ld = kit.pad[(size_t) pad].layer[(size_t) layer];
    if ((int) ld.v[pum::iGen].load() != pum::gSample || ! pum::sampleParamsValid ([&] { pum::LayerSnap s; pum::readLayer (ld, s); return s; }()))
        return loadSample (pad, layer, f);
    juce::String err;
    auto d = readSampleFile (f, err);
    if (! d) return err;
    const int id = sampleBank.add (std::move (d), f.getFullPathName().toStdString(), juce::Time::getMillisecondCounterHiRes() * 0.001);
    if (id == 0) return "TOO MANY SAMPLES (128)";
    const int oldId = (int) std::lround (ld.v[pum::iSmId].load());
    ld.v[pum::iSmId].store ((float) id);
    releaseIfUnused (oldId);
    return err;
}

// sample pois pankista, kun mikään kerros ei enää käytä sitä (soiva ääni saa sen vielä 60 s)
void PumProcessor::releaseIfUnused (int id)
{
    if (id <= 0) return;
    for (auto& pd : kit.pad)
        for (auto& l : pd.layer)
            if ((int) l.v[pum::iGen].load() == pum::gSample && (int) std::lround (l.v[pum::iSmId].load()) == id) return;
    sampleBank.put (id, nullptr, {}, juce::Time::getMillisecondCounterHiRes() * 0.001);
}

// LOGIC-MODUULI: MIDI-paikat
void PumProcessor::storeLogicSlot (int k)
{
    if (! juce::isPositiveAndBelow (k, pum::logic::kSlots)) return;
    logicSlots[(size_t) k].load (logic.snap());
    logicSlotUsed[(size_t) k].store (true);
}
void PumProcessor::recallLogicSlot (int k)
{
    if (! juce::isPositiveAndBelow (k, pum::logic::kSlots) || ! logicSlotUsed[(size_t) k].load()) return;
    auto s = logicSlots[(size_t) k].snap();
    for (int i : { pum::logic::lSlotBase, pum::logic::lSlotMode, pum::logic::lSlotStart, pum::logic::lOn }) s[(size_t) i] = logic.get (i);
    logic.load (s);
}

// ---------------------------------------------------------------------------
// Sessio: getStateInformation tiedostoon (kitti, sekvenssi, logiikka, mikseri; samplet EMBED-asetuksen mukaan)
juce::File PumProcessor::sessionFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pum").getChildFile ("sessions");
}
juce::File PumProcessor::lastSession() const
{
    auto* p = const_cast<juce::ApplicationProperties&> (settings).getUserSettings();
    return p != nullptr ? juce::File (p->getValue ("lastSession")) : juce::File();
}
bool PumProcessor::saveSession (const juce::File& f)
{
    juce::MemoryBlock mb; getStateInformation (mb);
    f.getParentDirectory().createDirectory();
    if (! f.replaceWithData (mb.getData(), mb.getSize())) return false;
    setSetting ("lastSession", f.getFullPathName());
    return true;
}
// ---------------------------------------------------------------------------
// v0.37 ketjupresetit: XML <PUMCHAIN name="..." v="indeksi:arvo,...">, vain ketjun indeksit (padtools::inChain)
juce::File PumProcessor::chainFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pum").getChildFile ("chains");
}
juce::Array<juce::File> PumProcessor::chainFiles() const
{
    auto a = chainFolder().findChildFiles (juce::File::findFiles, false, "*.pumchain");
    std::sort (a.begin(), a.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()) < 0; });
    return a;
}
juce::File PumProcessor::saveChain (int pad)
{
    if (! juce::isPositiveAndBelow (pad, kPads)) return {};
    const auto dir = chainFolder();
    if (! dir.createDirectory()) return {};
    juce::String base;
    for (auto c : padNames[pad].toLowerCase()) base << (juce::CharacterFunctions::isLetterOrDigit (c) ? juce::String::charToString (c) : juce::String ("-"));
    while (base.contains ("--")) base = base.replace ("--", "-");
    base = base.trimCharactersAtStart ("-").trimCharactersAtEnd ("-");
    if (base.isEmpty()) base = "pad";
    juce::File f;
    for (int n = 1; n < 1000; ++n) { f = dir.getChildFile (base + "-chain" + juce::String (n).paddedLeft ('0', 3) + ".pumchain"); if (! f.exists()) break; }
    if (f.exists()) return {};
    juce::XmlElement x ("PUMCHAIN");
    x.setAttribute ("version", 1); x.setAttribute ("name", f.getFileNameWithoutExtension()); x.setAttribute ("from", padNames[pad]);
    juce::String v;
    for (int i = pFxFirst; i <= pFxLast; ++i)
        if (pum::padtools::inChain (i)) { if (v.isNotEmpty()) v << ','; v << i << ':' << juce::String (kit.pad[(size_t) pad].p[(size_t) i].load(), 5).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); }
    x.setAttribute ("v", v);
    return x.writeTo (f) ? f : juce::File();
}
bool PumProcessor::loadChain (const juce::File& f, int pad)
{
    if (! juce::isPositiveAndBelow (pad, kPads)) return false;
    auto x = juce::XmlDocument::parse (f);
    if (! x || ! x->hasTagName ("PUMCHAIN")) return false;
    float a[kPadFloats]; padFxDefaults (a);   // puuttuvat (uudemmat) arvot = oletukset
    juce::StringArray t; t.addTokens (x->getStringAttribute ("v"), ",", "");
    for (auto& e : t) { const int c = e.indexOfChar (':'), i = e.substring (0, juce::jmax (0, c)).getIntValue(); if (c > 0 && pum::padtools::inChain (i)) a[i] = e.substring (c + 1).getFloatValue(); }
    pum::padtools::applyChain (kit.pad[(size_t) pad], a);
    return true;
}

// ---------------------------------------------------------------------------
// v0.37 padin snapshotit
void PumProcessor::snapStore (int pad, int slot)
{
    if (! juce::isPositiveAndBelow (pad, kPads) || ! juce::isPositiveAndBelow (slot, pum::padtools::kSnapSlots)) return;
    padSnaps[(size_t) pad][(size_t) slot] = pum::padtools::capture (kit.pad[(size_t) pad], padNames[pad].toStdString());
    snapLast[(size_t) pad] = slot;
}
bool PumProcessor::snapRecall (int pad, int slot)
{
    if (! juce::isPositiveAndBelow (pad, kPads) || ! juce::isPositiveAndBelow (slot, pum::padtools::kSnapSlots)) return false;
    const auto& sn = padSnaps[(size_t) pad][(size_t) slot];
    if (! sn.used) return false;
    snapUndo[(size_t) pad] = pum::padtools::capture (kit.pad[(size_t) pad], padNames[pad].toStdString());
    pum::padtools::restore (kit.pad[(size_t) pad], sn);
    padNames.set (pad, juce::String::fromUTF8 (sn.name.c_str()));
    snapLast[(size_t) pad] = slot;
    return true;
}
bool PumProcessor::snapUndoRecall (int pad)
{
    if (! juce::isPositiveAndBelow (pad, kPads) || ! snapUndo[(size_t) pad].used) return false;
    const auto back = snapUndo[(size_t) pad];
    snapUndo[(size_t) pad] = pum::padtools::capture (kit.pad[(size_t) pad], padNames[pad].toStdString());   // kumoa voi kumota
    pum::padtools::restore (kit.pad[(size_t) pad], back);
    padNames.set (pad, juce::String::fromUTF8 (back.name.c_str()));
    snapLast[(size_t) pad] = -1;
    return true;
}
void PumProcessor::snapClear (int pad, int slot)
{
    if (! juce::isPositiveAndBelow (pad, kPads) || ! juce::isPositiveAndBelow (slot, pum::padtools::kSnapSlots)) return;
    padSnaps[(size_t) pad][(size_t) slot] = {};
    if (snapLast[(size_t) pad] == slot) snapLast[(size_t) pad] = -1;
}
int PumProcessor::snapModified (int pad) const
{
    if (! juce::isPositiveAndBelow (pad, kPads)) return -1;
    const int k = snapLast[(size_t) pad];
    if (k < 0 || ! padSnaps[(size_t) pad][(size_t) k].used) return -1;
    return pum::padtools::sameSound (padSnaps[(size_t) pad][(size_t) k], pum::padtools::capture (kit.pad[(size_t) pad], {})) ? -1 : k;
}

bool PumProcessor::loadSession (const juce::File& f)
{
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb) || mb.getSize() < 8) return false;
    if (getXmlFromBinary (mb.getData(), (int) mb.getSize()) == nullptr) return false;   // ei Pumin tila
    saveSession (sessionFolder().getChildFile ("_ennen_latausta.pumsession"));   // varmuuskopio
    setStateInformation (mb.getData(), (int) mb.getSize());
    setSetting ("lastSession", f.getFullPathName());
    return true;
}

// ---------------------------------------------------------------------------
// MIXER-MODUULI: LUFS (ITU-R BS.1770-4). K-painotus RBJ-biquadeina: korostus +4 dB / 1682 Hz ja ylipäästö 38 Hz.
void PumProcessor::prepareLufs()
{
    const double fs = sr > 0 ? sr : 48000.0;
    auto shelf = [fs] (Bq& q)
    {
        const double A = std::pow (10.0, 3.999843853973347 / 40.0), w = 2 * juce::MathConstants<double>::pi * 1681.974450955533 / fs;
        const double cw = std::cos (w), al = std::sin (w) / (2 * 0.7071752369554196), sA = 2 * std::sqrt (A) * al;
        const double a0 = (A + 1) - (A - 1) * cw + sA;
        q.b0 = A * ((A + 1) + (A - 1) * cw + sA) / a0; q.b1 = -2 * A * ((A - 1) + (A + 1) * cw) / a0; q.b2 = A * ((A + 1) + (A - 1) * cw - sA) / a0;
        q.a1 = 2 * ((A - 1) - (A + 1) * cw) / a0; q.a2 = ((A + 1) - (A - 1) * cw - sA) / a0; q.z1 = q.z2 = 0;
    };
    auto hp = [fs] (Bq& q)
    {
        const double w = 2 * juce::MathConstants<double>::pi * 38.13547087602444 / fs, cw = std::cos (w), al = std::sin (w) / (2 * 0.5003270373238773);
        const double a0 = 1 + al;
        q.b0 = (1 + cw) / 2 / a0; q.b1 = -(1 + cw) / a0; q.b2 = q.b0; q.a1 = -2 * cw / a0; q.a2 = (1 - al) / a0; q.z1 = q.z2 = 0;
    };
    shelf (kw[0]); hp (kw[1]); shelf (kw[2]); hp (kw[3]);
    lufsLen = std::max (1, (int) std::lround (0.1 * fs)); lufsAcc = 0; lufsN = 0; lufsPos = 0; lufsFill = 0;
}
void PumProcessor::processLufs (const float* L, const float* R, int n)
{
    if (lufsReset.exchange (false)) { for (auto& h : lufsHist) h.store (0); lufsFill = 0; lufsM.store (-100.0f); lufsS.store (-100.0f); }
    for (int i = 0; i < n; ++i)
    {
        const double l = kw[1].run (kw[0].run (L[i])), r = kw[3].run (kw[2].run (R[i]));
        lufsAcc += l * l + r * r;
        if (++lufsN < lufsLen) continue;
        lufsSub[(size_t) lufsPos] = lufsAcc / lufsLen; lufsPos = (lufsPos + 1) % 30; lufsFill = std::min (30, lufsFill + 1);
        lufsAcc = 0; lufsN = 0;
        auto meanOf = [this] (int k) { double e = 0; for (int j = 1; j <= k; ++j) e += lufsSub[(size_t) ((lufsPos - j + 60) % 30)]; return e / k; };
        auto toL = [] (double e) { return (float) (-0.691 + 10.0 * std::log10 (e + 1e-20)); };
        const float m = lufsFill >= 4 ? toL (meanOf (4)) : -100.0f;
        lufsM.store (m); lufsS.store (lufsFill >= 30 ? toL (meanOf (30)) : -100.0f);
        if (m > -70.0f) { const int b = juce::jlimit (0, kLufsBins - 1, (int) ((m + 70.0f) * 10.0f)); lufsHist[(size_t) b].fetch_add (1, std::memory_order_relaxed); }
    }
}
float PumProcessor::lufsIntegrated() const
{
    double e = 0; uint64_t c = 0;
    std::array<uint32_t, kLufsBins> h;
    for (int b = 0; b < kLufsBins; ++b) { h[(size_t) b] = lufsHist[(size_t) b].load (std::memory_order_relaxed); const double l = -70.0 + (b + 0.5) * 0.1; e += h[(size_t) b] * std::pow (10.0, (l + 0.691) / 10.0); c += h[(size_t) b]; }
    if (c == 0) return -100.0f;
    const double rel = -0.691 + 10.0 * std::log10 (e / (double) c) - 10.0;
    e = 0; c = 0;
    for (int b = 0; b < kLufsBins; ++b) { const double l = -70.0 + (b + 0.5) * 0.1; if (l < rel) continue; e += h[(size_t) b] * std::pow (10.0, (l + 0.691) / 10.0); c += h[(size_t) b]; }
    return c == 0 ? -100.0f : (float) (-0.691 + 10.0 * std::log10 (e / (double) c));
}

// miksauksen A/B: padien miksausarvot (taso, pan, ketju ja sendit, lähtö) ja kitin mikseri
// v0.30: alussa tunniste ja asettelu (kMixABMagic, pFxLast, kMixFloats), jotta tallennettu miksaus osuu oikeisiin paikkoihin,
// vaikka padin tai mikserin taulukot kasvavat. Vanha muoto (ei tunnistetta): 31 mikseriarvoa ja padin arvojen määrä päätellään pituudesta.
static constexpr float kMixABMagic = -98765.0f;
static void mixCapture (const pum::Kit& kit, std::vector<float>& v)
{
    v.clear();
    v.push_back (kMixABMagic); v.push_back ((float) pum::pFxLast); v.push_back ((float) pum::kMixFloats);
    for (int p = 0; p < pum::kPads; ++p)
    {
        v.push_back (kit.pad[(size_t) p].p[pum::pLevel].load()); v.push_back (kit.pad[(size_t) p].p[pum::pPan].load());
        for (int i = pum::pFxFirst; i <= pum::pFxLast; ++i) if (i != pum::pMute && i != pum::pSolo && i != pum::pQuick1 && i != pum::pQuick2) v.push_back (kit.pad[(size_t) p].p[(size_t) i].load());
    }
    for (int i = 0; i < pum::kMixFloats; ++i) if (i != pum::mBypass) v.push_back (kit.mix[(size_t) i].load());
}
static void mixApply (pum::Kit& kit, const std::vector<float>& v)
{
    size_t k = 0;
    auto skip = [] (int i) { return i == pum::pMute || i == pum::pSolo || i == pum::pQuick1 || i == pum::pQuick2; };
    int lastFx = pum::pFxLast, nMix = pum::kMixFloats;
    if (v.size() >= 3 && v[0] == kMixABMagic) { lastFx = (int) std::lround (v[1]); nMix = (int) std::lround (v[2]); k = 3; }
    else
    {
        // vanha muoto: 16 × (2 + n) + 31 arvoa; n kertoo, mihin indeksiin padin ketju silloin päättyi
        nMix = 32;
        const int n = ((int) v.size() - 31) / pum::kPads - 2;
        lastFx = pum::pFxFirst - 1;
        for (int i = pum::pFxFirst, c = 0; i < pum::kPadFloats && c < n; ++i) if (! skip (i)) { ++c; lastFx = i; }
    }
    auto next = [&] (std::atomic<float>* a) { if (k < v.size()) { if (a != nullptr) a->store (v[k]); ++k; } };
    for (int p = 0; p < pum::kPads; ++p)
    {
        next (&kit.pad[(size_t) p].p[pum::pLevel]); next (&kit.pad[(size_t) p].p[pum::pPan]);
        for (int i = pum::pFxFirst; i <= lastFx; ++i) if (! skip (i)) next (i < pum::kPadFloats ? &kit.pad[(size_t) p].p[(size_t) i] : nullptr);
    }
    for (int i = 0; i < nMix; ++i) if (i != pum::mBypass) next (i < pum::kMixFloats ? &kit.mix[(size_t) i] : nullptr);
}
void PumProcessor::mixAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == mixSlot) return;
    mixCapture (kit, mixStore[mixSlot]); mixSlotUsed[mixSlot] = true;
    if (mixSlotUsed[slot]) mixApply (kit, mixStore[slot]);   // tyhjä B alkaa A:n kopiona
    mixSlotUsed[slot] = true; mixSlot = slot;
}

// ---------------------------------------------------------------------------
// MIXER-MODUULI: PHASE AUTO ja kohdistus
namespace { const int kAutoPad[] = { pum::pCompThr, pum::pCompRatio, pum::pCompAtk, pum::pCompRel, pum::pCompMakeup }; }
void PumProcessor::padCompAutoUndo (int pad, const std::array<float, 8>& prev)
{
    int k = 0; for (int i : kAutoPad) kit.pad[(size_t) pad].p[(size_t) i].store (prev[(size_t) k++]);
}
juce::String PumProcessor::padCompAuto (int pad, std::array<float, 8>& prev)
{
    const juce::ScopedLock sl (offlineLock);
    if (offlineRate != currentSampleRate()) { offline.prepare (currentSampleRate()); offlineRate = currentSampleRate(); }
    const double fs = currentSampleRate();
    offline.setTempo (tempoNow.load());
    pum::MixSnap ms; readMix (ms, true);
    auto& a = ms.pad[(size_t) pad];
    a[pum::pClip] = 0; a[pum::pSendRev] = a[pum::pSendDly] = 0; a[pum::pFxBypass] = 0; a[pum::pScSrc] = 0;
    ms.mix[pum::mCompRatio] = 1; ms.mix[pum::mMbLow] = ms.mix[pum::mMbMid] = ms.mix[pum::mMbHigh] = 0; ms.mix[pum::mLimit] = 0; ms.mix[pum::mTape] = 0; ms.mix[pum::mBypass] = 0;
    std::vector<float> L, R;
    auto hit = [&] ()
    {
        const auto& pd = kit.pad[(size_t) pad];
        offline.setMix (ms);
        const int n = pum::renderHit (offline, padSnap (kit, pad), pd.p[pum::pLevel].load(), pd.p[pum::pPan].load(),
                                      lastVel[(size_t) pad].load() > 0 ? lastVel[(size_t) pad].load() : 1.0f, lastSeed[(size_t) pad].load(), L, R, 3.0, pad);
        float pk = 0; int at = 0;
        for (int i = 0; i < n; ++i) { const float v = std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])); if (v > pk) { pk = v; at = i; } }
        int end = at; for (int i = at; i < n; ++i) if (std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])) > 0.01f * pk) end = i;   // viimeinen kohta yli -40 dB
        return std::pair<float, double> (pk, (end - at) * 1000.0 / fs);
    };
    { int k = 0; for (int i : kAutoPad) prev[(size_t) k++] = kit.pad[(size_t) pad].p[(size_t) i].load(); }
    a[pum::pCompRatio] = 1; a[pum::pCompMakeup] = 0;
    const auto dry = hit();
    if (dry.first < 1e-4f) return {};
    const float pkDb = juce::Decibels::gainToDecibels (dry.first);
    // huippu ~8 dB kynnyksen yli suhteella 4 = noin 6 dB:n vaimennus huipussa; attack päästää iskun alun läpi
    const float thr = std::round (juce::jlimit (-48.0f, 0.0f, pkDb - 8.0f) * 2.0f) / 2.0f, ratio = 4.0f;
    const float atk = dry.second > 150.0 ? 10.0f : 3.0f;
    const float rel = (float) std::round (juce::jlimit (40.0, 300.0, 0.4 * dry.second));
    a[pum::pCompThr] = thr; a[pum::pCompRatio] = ratio; a[pum::pCompAtk] = atk; a[pum::pCompRel] = rel;
    const auto wet = hit();
    const float loss = pkDb - juce::Decibels::gainToDecibels (std::max (1e-6f, wet.first));
    const float makeup = std::round (juce::jlimit (0.0f, 9.0f, loss) * 2.0f) / 2.0f;   // huippu takaisin entiselle tasolle
    auto& pp = kit.pad[(size_t) pad].p;
    pp[pum::pCompThr].store (thr); pp[pum::pCompRatio].store (ratio); pp[pum::pCompAtk].store (atk); pp[pum::pCompRel].store (rel); pp[pum::pCompMakeup].store (makeup);
    return "PAD COMP AUTO: THR " + juce::String (thr, 1) + " dB, RATIO 4, ATK " + juce::String (atk, 0) + " ms, REL " + juce::String (rel, 0) + " ms, MAKEUP +" + juce::String (makeup, 1)
         + " dB  (hit peak " + juce::String (pkDb, 1) + " dB, length " + juce::String (dry.second, 0) + " ms; right-click AUTO = undo)";
}
float PumProcessor::phaseSearch (int pad, int ref, double offsetSec, double& gainDb)
{
    const juce::ScopedLock sl (offlineLock);
    if (offlineRate != currentSampleRate()) { offline.prepare (currentSampleRate()); offlineRate = currentSampleRate(); }
    const double fs = currentSampleRate();
    offline.setTempo (tempoNow.load());
    pum::MixSnap ms; readMix (ms, true);
    // mitataan vain vaihe: kompressori, clip, transientti, sendit ja master pois (ne reagoisivat muotoon)
    for (int q : { pad, ref })
    {
        if (q < 0) continue;
        auto& a = ms.pad[(size_t) q];
        a[pum::pCompRatio] = 1; a[pum::pClip] = 0; a[pum::pTrAtk] = a[pum::pTrSus] = 0; a[pum::pSendRev] = a[pum::pSendDly] = 0; a[pum::pFxBypass] = 0;
    }
    ms.mix[pum::mCompRatio] = 1; ms.mix[pum::mMbLow] = ms.mix[pum::mMbMid] = ms.mix[pum::mMbHigh] = 0; ms.mix[pum::mLimit] = 0; ms.mix[pum::mPhRot] = 0; ms.mix[pum::mBypass] = 0;
    auto hit = [&] (int q, std::vector<float>& L, std::vector<float>& R)
    {
        const auto& pd = kit.pad[(size_t) q];
        offline.setMix (ms);
        return pum::renderHit (offline, padSnap (kit, q), pd.p[pum::pLevel].load(), pd.p[pum::pPan].load(),
                               lastVel[(size_t) q].load() > 0 ? lastVel[(size_t) q].load() : 1.0f, lastSeed[(size_t) q].load(), L, R, 3.0, q);
    };
    // alipäästö 200 Hz (kaksi yksinapaista) alapään vertailuun
    auto low = [fs] (const std::vector<float>& x) { std::vector<double> y (x.size()); const double a = 1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * 200.0 / fs); double z1 = 0, z2 = 0;
        for (size_t i = 0; i < x.size(); ++i) { z1 += a * (x[i] - z1); z2 += a * (z1 - z2); y[i] = z2; } return y; };
    std::vector<float> rL, rR, L, R;
    std::vector<double> refLow;
    const int off = (int) std::lround (std::max (0.0, offsetSec) * fs);
    if (ref >= 0)
    {
        hit (ref, rL, rR);
        std::vector<float> m (rL.size()); for (size_t i = 0; i < rL.size(); ++i) m[i] = 0.5f * (rL[i] + rR[i]);
        refLow = low (m);
    }
    const float orig = ms.pad[(size_t) pad][pum::pRotate];
    double best = -1e30, at0 = 0; float bestA = 0;
    for (int deg = 0; deg < 360; deg += 5)
    {
        ms.pad[(size_t) pad][pum::pRotate] = (float) deg;
        const int n = hit (pad, L, R);
        double score;
        if (ref < 0)
        {
            float pk = 0; for (int i = 0; i < n; ++i) pk = std::max (pk, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
            score = -20.0 * std::log10 (pk + 1e-9);   // pienempi huippu = parempi
        }
        else
        {
            std::vector<float> m ((size_t) n); for (int i = 0; i < n; ++i) m[(size_t) i] = 0.5f * (L[(size_t) i] + R[(size_t) i]);
            const auto lo = low (m);
            // ikkuna: padin isku + 300 ms (ref alkoi off näytettä aiemmin)
            double e = 0;
            const int len = std::min ((int) lo.size(), (int) (0.3 * fs));
            for (int i = 0; i < len; ++i) { const size_t j = (size_t) (i + off); const double v = lo[(size_t) i] + (j < refLow.size() ? refLow[j] : 0.0); e += v * v; }
            score = 10.0 * std::log10 (e + 1e-20);
        }
        if (deg == 0) at0 = score;
        if (score > best) { best = score; bestA = (float) deg; }
    }
    ms.pad[(size_t) pad][pum::pRotate] = orig;
    gainDb = best - at0;
    return bestA;
}

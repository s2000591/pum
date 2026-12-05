// PumEditor, mikserin osat: F12-näkymän rivit, kompressorin AUTO, vaihe, padin snapshotit ja ketjupresetit.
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

// MIXER-MODUULI: F12-näkymän rivit. Padin rivit lukevat valittua padia (ctx.pad), väylät ja master kitin mikseriä.
void PumEditor::buildMixRows()
{
    using namespace pum;
    eqGraph = std::make_unique<ui::EqGraph> (ctx);
    eqGraph->changed = [this] { dirty = true; lastChange = juce::Time::getMillisecondCounter(); for (auto& r : mixRows) r->repaint(); };
    addChildComponent (*eqGraph);
    const int x0 = 264, y0 = 314, colW = 186, gap = 8, rowH = 19, hdrH = 22;
    eqGraph->setBounds (x0, y0, 2 * colW + gap, 170);
    static std::vector<Desc> padD, mixD;
    static const char* bandSec[3] = { "EQ 1", "EQ 2", "EQ 3" };
    if (padD.empty())
    {
        for (int b = 0; b < 3; ++b)
        {
            padD.push_back ({ pEq (b, eqT), bandSec[b], "TYPE", 0, (float) kfx::eqCount - 1, 0, 0, uChoice, 0, 0, eqTypeNames(), kfx::eqCount, "Kaistan tyyppi (myös oikea klikkaus käyrän pisteeseen)." });
            padD.push_back ({ pEq (b, eqF), bandSec[b], "FREQ", 20, 20000, 1000, 1000, uHz, 60, 10000, nullptr, 0, "Kaistan taajuus (vedä pistettä vaakasuunnassa)." });
            padD.push_back ({ pEq (b, eqG), bandSec[b], "GAIN", -18, 18, 0, 0, uDb, -6, 6, nullptr, 0, "Vahvistus (vedä pistettä pystysuunnassa). Cut-tyypeillä ei käytössä." });
            padD.push_back ({ pEq (b, eqQ), bandSec[b], "Q", 0.1f, 10, 0.707f, 1.5f, uPlain, 0.5f, 3, nullptr, 0, "Leveys: pieni = leveä. Cut-tyypeillä jyrkkyyden kohouma. Rulla käyrän pisteen päällä." });
        }
        padD.push_back ({ pSendRev, "SENDS", "REVERB", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Lähetys kaikuväylälle (ketjun jälkeen)." });
        static const char* prePostN[] = { "POST", "PRE" };
        padD.push_back ({ pSendPre, "SENDS", "SEND TAP", 0, 1, 0, 0, uChoice, 0, 0, prePostN, 2, "Sendien ottokohta. POST = mute, solo ja sidechain vaikuttavat myös kaiku- ja viivelähetykseen. PRE = lähetys otetaan ennen niitä (ketjun jälkeen): esim. sidechainattu padi, jonka kaiku ei pumppaa, tai mykistetty padi, josta kuuluu vain kaiku." });
        padD.push_back ({ pSendDly, "SENDS", "DELAY", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Lähetys viiveväylälle (ketjun jälkeen)." });
        padD.push_back ({ pOut, "SENDS", "OUTPUT", 0, (float) kAuxOuts, 0, 0, uChoice, 0, 0, outNames(), kAuxOuts + 1,
            "Padin lähtö: MAIN tai multi-out OUT 2-8 (ota väylät käyttöön isännässä, esim. Renoisen instrumentin lähdöt). Multi-outissa padi ohittaa masterin; sendit soivat pääväylän kaiussa ja viiveessä. WAV-tallennus sisältää aina kaiken." });
        auto comp = [] (std::vector<Desc>& d, const char* sec, int model, int thr, int ratio, int atk, int rel, int mk, int mix, float defModel, float defAtk, float defRel)
        {
            d.push_back ({ model, sec, "MODEL", 0, (float) kfx::cmCount - 1, defModel, 0, uChoice, 0, 0, compModelNames(), kfx::cmCount,
                "Luonne: CLEAN (puhdas), FET (1176, nopea), FET ALL (1176 kaikki napit: rajua), OPTO (LA-2A, pehmeä, muistava), VCA BUS (SSL-väylä, auto-release), VARI-MU (Fairchild, suhde kasvaa tason mukana)." });
            d.push_back ({ thr, sec, "THRESHOLD", -48, 0, -18, -12, uDb, -30, -6, nullptr, 0, "Kynnys." });
            d.push_back ({ ratio, sec, "RATIO", 1, 20, 1, 4, uPlain, 1, 8, nullptr, 0, "Suhde (1 = pois). VARI-MU: suurin suhde. FET ALL: lähes ääretön." });
            d.push_back ({ atk, sec, "ATTACK", 0.05f, 200, defAtk, 10, uMs, 0.5f, 30, nullptr, 0, "Isku. FET: skaalautuu 20-800 mikrosekuntiin. OPTO: noin 10 ms." });
            d.push_back ({ rel, sec, "RELEASE", 5, 3000, defRel, 200, uMs, 50, 600, nullptr, 0, "Palautuminen. OPTO ja VARI-MU pidentävät sitä pitkässä kompressiossa, VCA BUS lyhentää piikeillä." });
            d.push_back ({ mk, sec, "MAKEUP", -12, 24, 0, 0, uDb, 0, 6, nullptr, 0, "Tasonkorjaus." });
            d.push_back ({ mix, sec, "MIX", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Rinnakkaiskompressio (0 = kuiva)." });
        };
        comp (padD, "COMP", pCompModel, pCompThr, pCompRatio, pCompAtk, pCompRel, pCompMakeup, pCompMix, 0, 5, 150);
        padD.push_back ({ pRotate, "PHASE", "ROTATE", 0, 360, 0, 90, uDeg, 0, 360, nullptr, 0, "Vaihekierto kaikilla taajuuksilla (taso ei muutu). Kickin ja basson yhteensovitus: kierrä, kunnes alapää summautuu paksuimmin. Myös epäsymmetristen huippujen tasaus ennen kompressoria." });
        padD.push_back ({ pDisperse, "PHASE", "DISPERSE", 0, 32, 0, 8, uInt, 0, 16, nullptr, 0, "All-pass-asteet (0 = pois): ryhmäviive kasautuu taajuudelle FREQ, isku venyy chirpiksi (Disperser)." });
        padD.push_back ({ pDispHz, "PHASE", "FREQ", 20, 5000, 150, 150, uHz, 60, 800, nullptr, 0, "Dispersion keskitaajuus." });
        padD.push_back ({ pPhaseBand, "PHASE", "BAND", 0, 2000, 0, 250, uHz, 0, 400, nullptr, 0, "Vain tämän alapuoli käsitellään (0 = koko signaali). Esim. 250 Hz: kiertää alapään, isku pysyy." });
        padD.push_back ({ pStretch, "STRETCH", "STRETCH", 1, 8, 1, 2, uRatio, 1, 6, nullptr, 0, "Vanhan samplerin aikavenytys (jungle-virveli): häntä venyy tämän verran, sävel pysyy. 1 = pois. Jokainen isku venytetään alusta. Ketjun alussa." });
        padD.push_back ({ pGrainMs, "STRETCH", "GRAIN", 5, 200, 40, 40, uMs, 20, 80, nullptr, 0, "Jyvän pituus: määrää hännän pörinän (noin 2000 / GRAIN Hz, esim. 40 ms = 50 Hz). Lyhyt = metallinen, pitkä = kaikuisa." });
        padD.push_back ({ pStretchMix, "STRETCH", "MIX", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Venytetyn osuus." });
        padD.push_back ({ pStretchJit, "STRETCH", "JITTER", 0, 1, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Jyvien paikan hajonta: pehmeämpi, vähemmän sointuva häntä." });
        padD.push_back ({ pTrAtk, "TRANSIENT", "ATTACK", -1, 1, 0, 0, uPct, -0.5f, 0.5f, nullptr, 0, "Transienttimuokkain: iskun voimistus (+) tai pehmennys (-). Tasosta riippumaton (nopea ja hidas verhonseuraaja). Vaihekierron jälkeen, ennen kompressoria." });
        padD.push_back ({ pTrSus, "TRANSIENT", "SUSTAIN", -1, 1, 0, 0, uPct, -0.5f, 0.5f, nullptr, 0, "Hännän voimistus (+) tai lyhennys (-): esim. tiukempi kick, pidempi virvelin matto, huone esiin." });
        padD.push_back ({ pClip, "CLIP", "DRIVE", 0, 24, 0, 0, uDb, 0, 6, nullptr, 0, "Clipperin ajo (0 = pois). Katto 0 dBFS." });
        padD.push_back ({ pVelCurve, "CLIP", "VEL CURVE", -1, 1, 0, 0, uPct, -0.5f, 0.5f, nullptr, 0, "Padin velocity-käyrä (ennen ääntä): + = hiljaisetkin iskut soivat kovempaa (tasaisempi), - = vain kovat iskut kuuluvat kunnolla (dynaamisempi). 0 = suora. Vaikuttaa kaikkeen, mihin velocity vaikuttaa (taso, sävy, pituus)." });
        padD.push_back ({ pChokeFade, "CLIP", "CHOKE FADE", 0, 1000, 0, 120, uMs, 0, 250, nullptr, 0, "Choke-häivytys (v0.37): kun saman choke-ryhmän toinen padi iskee, TÄMÄ padi häivytetään näin monessa millisekunnissa. Aseta katkaistavalle padille, esim. avoimelle hatille 40-150 ms: suljettu hatti ei enää naksauta avointa poikki. 0 = nopea katkaisu (4-10 ms, vanha toiminta). Choke-ryhmä valitaan vasemmalta (PAD: CHOKE)." });
        static const char* scSrcN[] = { "OFF", "PAD 01", "PAD 02", "PAD 03", "PAD 04", "PAD 05", "PAD 06", "PAD 07", "PAD 08", "PAD 09", "PAD 10", "PAD 11", "PAD 12", "PAD 13", "PAD 14", "PAD 15", "PAD 16" };
        padD.push_back ({ pScSrc, "SIDECHAIN", "SOURCE", 0, 16, 0, 0, uChoice, 0, 0, scSrcN, 17, "Sidechain: tämä padi vaimenee aina, kun valittu lähdepadi (esim. kick) iskee, ja palautuu verhon mukaan (SC HOLD, SC RELEASE, SC SHAPE alla; yhteiset koko kitille). Ei audioreititystä: lähdepadin isku käynnistää verhon, joten toimii myös, vaikka lähde olisi mykistetty. Vaimennus on ketjun lopussa, joten myös padin sendit vaimenevat." });
        padD.push_back ({ pScDepth, "SIDECHAIN", "DEPTH", 1, 30, 12, 0, uDb, 3, 18, nullptr, 0, "Vaimennuksen syvyys. Mitatuissa sidechain-luupeissa (padit, atmosfäärit) 15-23 dB; rummuille ja bassolle 3-9 dB riittää hengitykseen." });
        // kitin mikseri
        mixD.push_back ({ mRevType, "REVERB", "TYPE", 0, 2, 0, 0, uChoice, 0, 0, revTypeNames(), 3, "ROOM (kuvalähdehuone), PLATE (Dattorro), HALL (FDN)." });
        mixD.push_back ({ mRevSize, "REVERB", "SIZE", 0, 1, 0.5f, 0, uPct, 0.2f, 0.8f, nullptr, 0, "Tilan koko." });
        mixD.push_back ({ mRevDecay, "REVERB", "DECAY", 0.1f, 10, 1.2f, 1.5f, uSec, 0.4f, 3, nullptr, 0, "Jälkikaiunta-aika (ROOM enintään 3 s)." });
        mixD.push_back ({ mRevTone, "REVERB", "TONE", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Tumma - kirkas." });
        mixD.push_back ({ mRevLevel, "REVERB", "LEVEL", -60, 6, 0, -12, uDb, -12, 0, nullptr, 0, "Kaikuväylän paluutaso (-60 = pois)." });
        mixD.push_back ({ mDlyTime, "DELAY", "TIME", 0, (float) kDlyTimes - 1, 5, 0, uChoice, 0, 0, dlyTimeNames(), kDlyTimes, "Viive nuottiarvona (tempo: isäntä tai SEQ BPM)." });
        mixD.push_back ({ mDlyFb, "DELAY", "FEEDBACK", 0, 1, 0.35f, 0, uPct, 0.1f, 0.6f, nullptr, 0, "Toistojen määrä." });
        mixD.push_back ({ mDlyTone, "DELAY", "TONE", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Toistojen suodatus: tumma (nauhamainen) - kirkas." });
        mixD.push_back ({ mDlyMode, "DELAY", "MODE", 0, 2, 1, 0, uChoice, 0, 0, dlyModeNames(), 3, "STEREO, PING-PONG tai CROSS." });
        mixD.push_back ({ mDlyLevel, "DELAY", "LEVEL", -60, 6, 0, -12, uDb, -12, 0, nullptr, 0, "Viiveväylän paluutaso (-60 = pois)." });
        comp (mixD, "MASTER COMP", mCompModel, mCompThr, mCompRatio, mCompAtk, mCompRel, mCompMakeup, mCompMix, (float) kfx::cmVcaBus, 10, 300);
        mixD.push_back ({ mMbLow, "MULTIBAND", "LOW", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Matalan kaistan kompressio (0 = pois). Tasonkorjaus automaattinen." });
        mixD.push_back ({ mMbMid, "MULTIBAND", "MID", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Keskikaistan kompressio." });
        mixD.push_back ({ mMbHigh, "MULTIBAND", "HIGH", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Korkean kaistan kompressio." });
        mixD.push_back ({ mMbSpeed, "MULTIBAND", "SPEED", 0, 1, 0.5f, 0, uPct, 0.3f, 0.8f, nullptr, 0, "Hidas (iskut läpi) - nopea (tasoittaa)." });
        mixD.push_back ({ mMbMix, "MULTIBAND", "MIX", 0, 1, 1, 0, uPct, 0.5f, 1, nullptr, 0, "Rinnakkainen sekoitus." });
        mixD.push_back ({ mMbXLo, "MULTIBAND", "X LOW", 40, 1000, 150, 200, uHz, 80, 300, nullptr, 0, "Matalan ja keskikaistan raja." });
        mixD.push_back ({ mMbXHi, "MULTIBAND", "X HIGH", 500, 12000, 2500, 2500, uHz, 1500, 6000, nullptr, 0, "Keski- ja korkean kaistan raja." });
        mixD.push_back ({ mMbModel, "MULTIBAND", "MODEL", 0, (float) kfx::cmCount - 1, 0, 0, uChoice, 0, 0, compModelNames(), kfx::cmCount, "Kaistojen kompressorien luonne." });
        mixD.push_back ({ mPhRot, "MASTER PHASE", "ROTATE", 0, 360, 0, 90, uDeg, 0, 360, nullptr, 0, "Masterin vaihekierto (taso ei muutu), ennen monikaistaa ja kompressoria: koko kitin alapää kerralla, esim. kickin ja basson yhteensovitus tai huipun tasaus." });
        mixD.push_back ({ mPhBand, "MASTER PHASE", "BAND", 0, 2000, 120, 250, uHz, 60, 300, nullptr, 0, "Vain tämän alapuoli kierretään (0 = koko signaali). Oletus 120 Hz: alapää, iskut ennallaan." });
        mixD.push_back ({ mLimit, "LIMITER", "DRIVE", 0, 18, 0, 0, uDb, 0, 6, nullptr, 0, "Limitteri: tulon vahvistus kattoon -0,3 dBFS (0 = pois)." });
        mixD.push_back ({ mTape, "LIMITER", "TAPE", 0, 1, 0, 0, uPct, 0, 0.6f, nullptr, 0, "Masterin nauhaväri (kompressorin jälkeen, ennen limitteriä): matala pää +3,7 dB (60 Hz:n alapuoli), yläpää pehmeämpi ja huiput kyllästyvät. Mitattu samojen luuppien Tape-versioista (crest -2,4 dB). 0 = pois." });
        mixD.push_back ({ mRevGate, "BUS", "REV GATE", 0, 1000, 0, 150, uMs, 80, 300, nullptr, 0, "Gated reverb (80-luvun virveli): kaiun paluu sulkeutuu näin monta millisekuntia viimeisen kaikuun lähetetyn iskun jälkeen. 0 = pois (kaiku soi loppuun)." });
        static const char* scShapeN[] = { "COMP", "GATE" };
        mixD.push_back ({ mScHold, "~SC", "SC HOLD", 0, 300, 20, 60, uMs, 0, 80, nullptr, 0, "Sidechain-verho (kaikille padeille yhteinen): täysi vaimennus pysyy näin kauan iskun jälkeen." });
        mixD.push_back ({ mScRel, "~SC", "SC RELEASE", 20, 1500, 250, 300, uMs, 100, 500, nullptr, 0, "Palautumisaika. COMP: aika, jossa vaimennuksesta on jäljellä 10 %. GATE: aika pidosta täyteen tasoon. Neljäsosapumppu 125 BPM:ssä: noin 250-350 ms (mitattu: -3 dB:iin noin puolessa iskuvälistä)." });
        mixD.push_back ({ mScShape, "~SC", "SC SHAPE", 0, 1, 0, 0, uChoice, 0, 0, scShapeN, 2, "COMP = tasainen eksponentiaalinen palautuminen (mitattu dbx-kompressorista). GATE = pohja pysyy lähes loppuun ja palautuu nopeasti (mitattu Drawmer DS201 -gatesta)." });
    }
    // sarakkeet: { osiot }, alku-y
    struct Col { std::vector<const char*> secs; int y; bool pad; int xc = -1; };   // xc: sarakkeen paikka (-1 = oma järjestysnumero)
    const std::vector<Col> cols = {
        { { "EQ 1", "EQ 2" }, y0 + 180, true }, { { "EQ 3", "SENDS", "TRANSIENT" }, y0 + 180, true }, { { "COMP", "CLIP", "PHASE", "STRETCH" }, y0, true },
        { { "REVERB", "DELAY", "MASTER PHASE" }, y0, false }, { { "MASTER COMP", "MULTIBAND", "LIMITER", "BUS" }, y0, false },
        { { "SIDECHAIN" }, y0 + 312, true, 3 }, { { "~SC" }, y0 + 312 + hdrH + 2 * rowH + 2, false, 3 } };   // v0.29: padin sidechain ja yhteinen verho REVERB-sarakkeen alla
    for (int ci = 0; ci < (int) cols.size(); ++ci)
    {
        int y = cols[(size_t) ci].y;
        const int x = x0 + (cols[(size_t) ci].xc >= 0 ? cols[(size_t) ci].xc : ci) * (colW + gap);
        const bool isPad = cols[(size_t) ci].pad;
        for (auto* sec : cols[(size_t) ci].secs)
        {
            const juce::String name (sec);
            const int gr = name == "COMP" ? 0 : name == "MASTER COMP" ? 16 : name == "MULTIBAND" ? 17 : -1;
            const bool noHdr = name.startsWith ("~");   // jatko-osio ilman otsikkoa
            if (! noHdr) mixSections.push_back ({ name, { x, y, colW, hdrH - 2 }, isPad, gr });
            if (name == "MASTER COMP") { cmpAuto.setBounds (x + colW - 48, y + 2, 48, 16); cmpGlue.setBounds (x + colW - 98, y + 2, 48, 16); }
            if (name == "COMP") padAuto.setBounds (x + colW - 48, y + 2, 48, 16);
            if (name == "MULTIBAND") mbAuto.setBounds (x + colW - 48, y + 2, 48, 16);
            if (name == "PHASE") { phAuto.setBounds (x + colW - 98, y + 2, 46, 16); phAlign.setBounds (x + colW - 48, y + 2, 48, 16); }
            if (! noHdr) y += hdrH;
            for (const auto& d : isPad ? padD : mixD)
            {
                if (name != d.section) continue;
                const int idx = d.idx;
                std::unique_ptr<ui::BarRow> r;
                if (isPad)
                    r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].load(); },
                                                      [this, idx] (float v) { proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].store (v); dirty = true; lastChange = juce::Time::getMillisecondCounter(); eqGraph->repaint(); });
                else
                    r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return proc.kit.mix[(size_t) idx].load(); },
                                                      [this, idx] (float v) { proc.kit.mix[(size_t) idx].store (v); dirty = true; lastChange = juce::Time::getMillisecondCounter(); });
                r->fresh = isPad ? pum::uutta::pad (idx) : pum::uutta::mix (idx);
                r->setBounds (x, y, colW, rowH - 1);
                addChildComponent (*r);
                mixRows.push_back (std::move (r));
                y += rowH;
            }
            y += 6;
        }
    }
}

// ---------------------------------------------------------------------------
// MIXER-MODUULI: PHASE AUTO ja ALIGN (PumProcessor::phaseSearch)
void PumEditor::compAutoNow (int which, bool undo)
{
    if (which == 3)   // padin kompressori
    {
        if (undo)
        {
            if (padPrevPad != ctx.pad) { if (ctx.status) ctx.status ("AUTO: nothing to undo for this pad"); return; }
            proc.padCompAutoUndo (ctx.pad, padPrev); padPrevPad = -1;
            if (ctx.status) ctx.status ("PAD COMP AUTO: undone");
        }
        else
        {
            std::array<float, 8> p {};
            const auto msg = proc.padCompAuto (ctx.pad, p);
            if (msg.isEmpty()) { if (ctx.status) ctx.status ("AUTO: this pad is silent"); return; }
            padPrev = p; padPrevPad = ctx.pad;
            if (ctx.status) ctx.status (msg);
        }
        dirty = true; lastChange = juce::Time::getMillisecondCounter();
        for (auto& r : mixRows) r->repaint();
        repaint(); return;
    }
    auto& prev = which != 1 ? cmpPrev : mbPrev; bool& has = which != 1 ? cmpHasPrev : mbHasPrev;
    if (undo)
    {
        if (! has) { if (ctx.status) ctx.status ("AUTO: nothing to undo"); return; }
        proc.compAutoUndo (which, prev); has = false;
        if (ctx.status) ctx.status (which != 1 ? "MASTER COMP: undone" : "MULTIBAND AUTO: undone");
    }
    else
    {
        // v0.35: haku taustasäikeessä (käyttöliittymä ei jäädy); tulos viestisäikeeseen
        if (autoBusy) { if (ctx.status) ctx.status ("AUTO: still measuring ..."); return; }
        autoBusy = true;
        if (ctx.status) ctx.status (which == 2 ? "GLUE: measuring the pattern ..." : "AUTO: measuring the pattern ...");
        juce::Component::SafePointer<PumEditor> sp (this);
        auto* pr = &proc; const float gg = glueGr;
        proc.autoPool.addJob ([sp, pr, which, gg]
        {
            std::array<float, 8> p {};
            const auto msg = pr->compAuto (which, p, gg);
            juce::MessageManager::callAsync ([sp, which, p, msg]
            {
                if (sp == nullptr) return;
                auto& e = *sp; e.autoBusy = false;
                if (msg.isEmpty()) { if (e.ctx.status) e.ctx.status ("AUTO: nothing to measure (empty sequencer pattern and nothing played in the last 20 s)"); return; }
                (which != 1 ? e.cmpPrev : e.mbPrev) = p; (which != 1 ? e.cmpHasPrev : e.mbHasPrev) = true;
                if (e.ctx.status) e.ctx.status (msg);
                e.dirty = true; e.lastChange = juce::Time::getMillisecondCounter();
                for (auto& r : e.mixRows) r->repaint();
                e.repaint();
            });
        });
        return;
    }
    dirty = true; lastChange = juce::Time::getMillisecondCounter();
    for (auto& r : mixRows) r->repaint();
    repaint();
}
void PumEditor::phaseAutoNow()
{
    double g = 0;
    const float a = proc.phaseSearch (ctx.pad, -1, 0.0, g);
    proc.kit.pad[(size_t) ctx.pad].p[pRotate].store (a);
    dirty = true; lastChange = juce::Time::getMillisecondCounter();
    for (auto& r : mixRows) r->repaint();
    if (ctx.status) ctx.status ("PHASE AUTO: ROTATE " + juce::String (juce::roundToInt (a)) + juce::String::fromUTF8 ("°, huippu ") + (g > 0.05 ? "-" + juce::String (g, 1) + " dB" : juce::String ("ennallaan (jo symmetrinen)")));
}
void PumEditor::phaseAlignMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("ALIGN PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + " LOW END TO");
    static const char* offN[] = { "together", "1/16 later", "2/16 later", "3/16 later" };
    for (int o = 0; o < 4; ++o)
    {
        juce::PopupMenu sub;
        for (int p = 0; p < kPads; ++p)
            if (p != ctx.pad) sub.addItem (1 + o * 100 + p, juce::String (p + 1).paddedLeft ('0', 2) + " " + proc.padNames[p]);
        m.addSubMenu (juce::String ("this pad ") + offN[o], sub);
    }
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&phAlign), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        const int o = (r - 1) / 100, ref = (r - 1) % 100;
        const double off = o * 60.0 / std::max (30.0, (double) sp->proc.tempoNow.load()) / 4.0;
        double g = 0;
        const float a = sp->proc.phaseSearch (sp->ctx.pad, ref, off, g);
        sp->proc.kit.pad[(size_t) sp->ctx.pad].p[pRotate].store (a);
        sp->dirty = true; sp->lastChange = juce::Time::getMillisecondCounter();
        for (auto& row : sp->mixRows) row->repaint();
        if (sp->ctx.status) sp->ctx.status ("ALIGN to " + juce::String (ref + 1).paddedLeft ('0', 2) + ": ROTATE " + juce::String (juce::roundToInt (a)) + juce::String::fromUTF8 ("°, alapää ")
                                           + (g > 0.05 ? "+" + juce::String (g, 1) + " dB" : juce::String ("ennallaan")));
    });
}

// ---------------------------------------------------------------------------
// v0.37 padin snapshotit
void PumEditor::snapAction (int slot, int action)
{
    const int p = ctx.pad;
    const juce::String nm = "PAD " + juce::String (p + 1).paddedLeft ('0', 2) + " SNAP " + juce::String (slot + 1);
    switch (action)
    {
        case 0: proc.snapStore (p, slot); ctx.status ("STORED " + nm); break;
        case 1:
            if (! proc.snapRecall (p, slot)) { ctx.status ("EMPTY: " + nm); break; }
            ctx.dataChanged(); refreshAll(); ctx.status ("RECALLED " + nm + "  (right click: undo)");
            break;
        case 2: proc.snapClear (p, slot); ctx.status ("CLEARED " + nm); break;
        case 3:
            if (! proc.snapUndoRecall (p)) { ctx.status ("NOTHING TO UNDO"); break; }
            ctx.dataChanged(); refreshAll(); ctx.status ("UNDO RECALL: PAD " + juce::String (p + 1).paddedLeft ('0', 2));
            break;
        default: break;
    }
    dirty = true;
    snaps.repaint(); pads.repaint();
}

// v0.37 ketjupresetit (F12 CHAIN: PRESETS)
void PumEditor::chainMenu()
{
    using namespace pum;
    const int p = ctx.pad;
    const int cat = (int) std::lround (proc.kit.pad[(size_t) p].p[pCategory].load());
    juce::PopupMenu m, fac, usr;
    m.addSectionHeader ("PAD " + juce::String (p + 1).paddedLeft ('0', 2) + " CHAIN");
    m.addItem (1, "COPY CHAIN");
    m.addItem (2, "PASTE CHAIN", hasChainClip);
    m.addItem (3, juce::String ("PASTE TO ALL ") + categoryName (cat) + " PADS", hasChainClip);
    m.addItem (4, "UNDO LAST CHAIN CHANGE", chainUndoPad >= 0);
    m.addSeparator();
    const auto& f = padtools::factoryChains();
    for (int i = 0; i < (int) f.size(); ++i) fac.addItem (100 + i, f[(size_t) i].name);
    m.addSubMenu ("FACTORY", fac);
    const auto files = proc.chainFiles();
    for (int i = 0; i < files.size() && i < 200; ++i) usr.addItem (1000 + i, files[i].getFileNameWithoutExtension());
    if (files.isEmpty()) usr.addItem (999, "(no saved chains yet)", false);
    m.addSubMenu ("USER", usr);
    m.addSeparator();
    m.addItem (5, "SAVE CHAIN  (" + proc.chainFolder().getFileName() + "/, no dialog)");
    m.addItem (6, "OPEN CHAINS FOLDER");
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&chainBtn), [sp, p, cat, files] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& e = *sp;
        auto& kit = e.proc.kit;
        auto keepUndo = [&e, &kit, p] { e.chainUndo = padtools::readPad (kit.pad[(size_t) p]); e.chainUndoPad = p; };
        auto done = [&e] (const juce::String& msg) { e.dirty = true; e.lastChange = juce::Time::getMillisecondCounter(); for (auto& row : e.mixRows) row->repaint(); e.eqGraph->repaint(); e.repaint(); e.ctx.status (msg); };
        if (r == 1) { e.chainClip = padtools::readPad (kit.pad[(size_t) p]); e.hasChainClip = true; e.ctx.status ("COPIED CHAIN OF PAD " + juce::String (p + 1)); return; }
        if (r == 2) { keepUndo(); padtools::applyChain (kit.pad[(size_t) p], e.chainClip.data()); done ("PASTED CHAIN TO PAD " + juce::String (p + 1)); return; }
        if (r == 3)
        {
            keepUndo(); int n = 0;
            for (int q = 0; q < kPads; ++q)
                if ((int) std::lround (kit.pad[(size_t) q].p[pCategory].load()) == cat) { padtools::applyChain (kit.pad[(size_t) q], e.chainClip.data()); ++n; }
            done ("PASTED CHAIN TO " + juce::String (n) + " " + categoryName (cat) + " PADS  (undo: this pad only)");
            return;
        }
        if (r == 4)
        {
            if (e.chainUndoPad < 0) return;
            const int q = e.chainUndoPad;
            const auto back = e.chainUndo;
            e.chainUndo = padtools::readPad (kit.pad[(size_t) q]);   // kumoa voi kumota
            padtools::applyChain (kit.pad[(size_t) q], back.data());
            done ("UNDO CHAIN: PAD " + juce::String (q + 1));
            return;
        }
        if (r == 5)
        {
            const auto file = e.proc.saveChain (p);
            e.ctx.status (file.existsAsFile() ? "SAVED CHAIN " + file.getFileNameWithoutExtension() : juce::String ("SAVE FAILED: ") + e.proc.chainFolder().getFullPathName());
            return;
        }
        if (r == 6) { e.proc.chainFolder().createDirectory(); e.proc.chainFolder().startAsProcess(); return; }
        if (r >= 100 && r < 100 + (int) padtools::factoryChains().size())
        {
            keepUndo();
            const auto v = padtools::factoryValues (r - 100);
            padtools::applyChain (kit.pad[(size_t) p], v.data());
            done (juce::String ("CHAIN: ") + padtools::factoryChains()[(size_t) (r - 100)].name);
            return;
        }
        if (r >= 1000 && r - 1000 < files.size())
        {
            keepUndo();
            const auto& file = files[r - 1000];
            done (e.proc.loadChain (file, p) ? "CHAIN: " + file.getFileNameWithoutExtension() : "LOAD FAILED: " + file.getFileName());
        }
    });
}

int PumEditor::testMixerTooltips() { return mixerView ? mixerView->testAllTooltips() : 0; }   // v0.40.1

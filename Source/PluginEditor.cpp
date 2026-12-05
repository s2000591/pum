// PumEditor: rakentaminen, parametririvit, asettelu, piirto, näkymän vaihto, F-näppäimet ja ajastin.
// Muut osat (v0.38.1): UiCommon.cpp, PadViews.cpp, HitView.cpp, EnvEditor.cpp, SeqView.cpp, Panels.cpp, EditorMix.cpp, EditorSeq.cpp.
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

// ===========================================================================
// TYYLI-MODUULI: valittu satunnaistuksen tyyli asetuksista
static int randStyleSetting (PumProcessor& pr)
{
    auto* st = pr.settings.getUserSettings();
    return st ? juce::jlimit (0, (int) rsCount - 1, st->getIntValue ("randStyle", 0)) : 0;
}

PumEditor::PumEditor (PumProcessor& p) : AudioProcessorEditor (&p), proc (p), ctx { p }
{
    ui::setTheme (proc.theme());
    look.refresh();
    setLookAndFeel (&look);

    ctx.dataChanged = [this] { dirty = true; lastChange = juce::Time::getMillisecondCounter(); };
    ctx.selectionChanged = [this] { envEd.hitAt = -1.0; refreshAll(); };
    ctx.status = [this] (const juce::String& s) { statusText = s; statusTime = juce::Time::getMillisecondCounter(); repaintD ({ 0, 0, kW, 46 }); };

    for (auto* c : std::initializer_list<juce::Component*> { &pads, &layers, &snaps, &hit, &envEd, &seq, &help, &setup, &fbar })
        addAndMakeVisible (c);
    fbar.onKey = [this] (int k) { fkey (k); };
    fbar.onAltKey = [this] (int k) { if (k == 2) chooseRandStyle(); };   // TYYLI-MODUULI
    if (const int st = randStyleSetting (proc); st != rsFree) fbar.sub[2] = randStyleName (st);
    // SAMPLER-MODUULI
    samplePanel = std::make_unique<ui::SamplePanel> (ctx);
    samplePanel->loaded = [this] { refreshAll(); };
    samplePanel->playMs = [this] { return envEd.playing ? envEd.playMs() : -1.0f; };
    samplePanel->browse = [this] { showMode (mode == 5 ? 0 : 5); };
    addChildComponent (*samplePanel);
    browser = std::make_unique<ui::SampleBrowser> (ctx);
    browser->loaded = [this] { refreshAll(); };
    browser->closed = [this] { showMode (0); };
    addChildComponent (*browser);
    // LOGIC-MODUULI
    logicView = std::make_unique<ui::LogicView> (proc);
    logicView->status = ctx.status;
    seqTabs = std::make_unique<ui::PageTabs>();
    seqTabs->onPage = [this] (int pg) { showMode (pg == 1 && ! proc.lite ? 4 : 1); };
    if (proc.lite) fbar.off[5] = fbar.off[9] = true;   // KEVYT VERSIO: ei sekvenssereitä (mikseri ja efektit mukana)
    addChildComponent (*logicView); addChildComponent (*seqTabs);
    setup.scaleNext = [this]
    {
        static const double steps[] = { 0.6, 0.7, 0.75, 0.8, 0.9, 1.0, 1.1, 1.25, 1.5 };
        const double cur = scale();
        double next = steps[0];
        for (double st : steps) if (st > cur + 0.01) { next = st; break; }
        setScale (next);
        ctx.status ("UI SIZE " + juce::String (juce::roundToInt (next * 100.0)) + " %");
    };
    setup.themeChanged = [this] { ui::setTheme (proc.theme()); look.refresh(); padName.applyColourToAllText (ui::pal().bright); refreshAll(); repaint(); };

    padName.setFont (ui::mono (14.5f));
    padName.setJustification (juce::Justification::centredLeft);
    padName.setInputRestrictions (16);
    padName.setTooltip (juce::String::fromUTF8 ("Padin nimi (näkyy ruudukossa ja sekvensserissä)."));
    padName.onTextChange = [this] { proc.padNames.set (ctx.pad, padName.getText().toUpperCase()); pads.repaint(); };
    addAndMakeVisible (padName);

    help.lines = {
        "#PUM - drum synth for sound design",
        juce::String::fromUTF8 ("PADS: klikkaa = soita (ylä = kova, ala = hiljainen). Shift-klikkaus = valitse ilman ääntä. MIDI C1-D#2."),
        juce::String::fromUTF8 ("LAYERS: 1-4 kerrosta padissa. Oikea klikkaus: init, kopioi, liitä, tyhjennä, mute."),
        juce::String::fromUTF8 ("PALKIT: veto vaaka tai pysty, shift = hieno, tuplaklikkaus = oletus, rulla."),
        juce::String::fromUTF8 ("         Alareunan viiva = rumpualue. Oikea klikkaus tai F4 hiiren alla = lukitus."),
        juce::String::fromUTF8 ("HIT: purskepylväät vedettävissä (aika ja taso), tuplaklikkaus palauttaa. Klikkaus tyhjään = soita."),
        juce::String::fromUTF8 ("VERHOT: BURST = yhden purskeen muoto, TAIL = hännän muoto, FILTER = suotimen liike."),
        juce::String::fromUTF8 ("CYMBAL: 909-tyyppinen ROM-symbaali. TYPE lataa tyypin arvot; oikealla VCA-käyrä ja ROMin loppu."),
        juce::String::fromUTF8 ("KICK: MODEL lataa mallin arvot; DECAY UNIT 1/16 = decay tempon mukaan; oikealla sävel- ja tasokäyrä."),
        juce::String::fromUTF8 ("MASTER: COMP = pieni kompressori lopussa kuunteluun (ei vaikuta tallennuksiin)."),
        "#KEYS",
        juce::String::fromUTF8 ("F2 RAND     satunnaistaa kerroksen rumpualueen sisällä (lukitut pysyvät)"),
        juce::String::fromUTF8 ("            oikea klikkaus / Shift+F2 = tyyli: FREE tai 80S ROM (mitattujen 80-luvun koneiden alueet)"),
        juce::String::fromUTF8 ("F3 VAR x8   kahdeksan pientä muunnelmaa suoraan WAVeiksi"),
        juce::String::fromUTF8 ("F5 SEQ      sekvensseri: klikkaus = isku, Shift = aksentti, Alt = haamu, oikea klikkaus = valikko (rullat); nimi = soita; STEPS, GROUP, GROOVE, VARY, BREAK"),
        juce::String::fromUTF8 ("             askelpaneeli (oikea yläkulma): klikattu askel valitaan (Ctrl-klikkaus = vain valinta): todennäköisyys, ehto, mikroajoitus, rulla, raidan pituus, lukot; FILL, AUTOFILL, MIDI"),
        juce::String::fromUTF8 ("            LOGIC-välilehti: rytmit Boolen logiikalla (jakajat, AND / XOR -matriisi, laskuri); EXAMPLES"),
        juce::String::fromUTF8 ("SAMPLE      pudota tiedosto padille; Ctrl+B = selain (nuolet selaavat ja soittavat); [ ] = kansion edellinen / seuraava"),
        juce::String::fromUTF8 ("F6/F7       kopioi / liitä koko padi"),
        juce::String::fromUTF8 ("F8 INIT     lähtöpisteet genreittäin: classic, acoustic, 80s, chip, techno, house, goa/psy, trap, experimental, cymbal, hat, kick, snare, perc, rom 80s, trance, psy, techno, dnb / jungle"),
        juce::String::fromUTF8 ("F10 SAVE    tallentaa juuri kuullun iskun: <kansio>/<kategoria><nnn>.wav; sekvensserissä (F5) kuvion luupiksi loopNNN_BPMbpm.wav"),
        juce::String::fromUTF8 ("F11 SETUP   tallennuskansio, normalisointi, teema, SESSION SAVE / LOAD (koko tila tiedostoon)"),
        juce::String::fromUTF8 ("F12 MIX     CHAIN: padin EQ (vedä pisteitä), kompressori, clip, sendit; kaiku, viive, master. Mukana WAV-tallennuksessa"),
        juce::String::fromUTF8 ("            MIXER: kaikki padit rinnakkain: pikasäätimet (+ = oma), sendit, pan, fader, mittarit, MUTE / SOLO, G = ryhmä;"),
        juce::String::fromUTF8 ("            nimen tuplaklikkaus = padi. Masterissa MIX A / B ja LUFS. CHAIN: PHASE AUTO / ALIGN, TRANSIENT, MASTER PHASE"),
        juce::String::fromUTF8 ("NEW         kirkas reunaviiva ja NEW = uusi ominaisuus testattavaksi (SETUP: NEW MARKERS)"),
        juce::String::fromUTF8 ("SPACE       soita valittu padi"),
    };

    buildRows();
    buildMixRows();   // MIXER-MODUULI
    mixerView = std::make_unique<ui::MixerView> (ctx);
    mixerView->changed = [this] { dirty = true; lastChange = juce::Time::getMillisecondCounter(); };
    mixerView->openPad = [this] (int p) { ctx.pad = p; envEd.hitAt = -1.0; refreshAll(); showMode (0); };
    seq.openPad = [this] (int p) { ctx.pad = p; ctx.layer = 0; envEd.hitAt = -1.0; pads.repaint(); refreshAll(); showMode (0); };
    phAuto.setTooltip (juce::String::fromUTF8 ("PHASE AUTO: kokeilee ROTATE-kulmat 0-355° (5° välein) ja valitsee sen, jolla padin huippu on pienin: sama ääni ja energia, enemmän tilaa (headroom). Kertoo säästetyt desibelit."));
    phAlign.setTooltip (juce::String::fromUTF8 ("ALIGN: kiertää tämän padin vaihetta niin, että sen alapää (< 200 Hz) summautuu toisen padin kanssa voimakkaimmin (esim. basso kickiin). Valitse padi ja kuinka paljon myöhemmin tämä padi soi."));
    phAuto.onClick = [this] { phaseAutoNow(); };
    phAlign.onClick = [this] { phaseAlignMenu(); };
    addChildComponent (phAuto); addChildComponent (phAlign);
    // v0.37: padin snapshotit ja ketjupresetit
    snaps.setTooltip (juce::String::fromUTF8 ("PAD SNAPSHOTS: neljä tallennuspaikkaa valitulle padille (kaikki kerrokset, padin arvot, ketju ja nimi). Klikkaus tyhjään = tallenna, täyteen = palauta (A/B-vertailu: tallenna 1, muokkaa, tallenna 2, vaihda). Shift-klikkaus = tallenna päälle. Oikea klikkaus = valikko (tyhjennä, kumoa palautus). * = padia muutettu viimeksi käytetyn paikan jälkeen. Tallentuvat kittiin ja sessioon. Mute / solo eivät palaudu; samplen tiedosto ei ole mukana (vain viittaus)."));
    snaps.onAction = [this] (int slot, int action) { snapAction (slot, action); };
    chainBtn.setTooltip (juce::String::fromUTF8 ("CHAIN PRESETS: kopioi / liitä ketju, liitä kaikkiin saman kategorian padeihin, tehdaspresetit ja omat presetit (tallennus ilman dialogia: Dokumentit/Pum/chains, nimi padin mukaan). Ketju = EQ, kompressori, clip, sendit, vaihe, venytys, transientti, sidechainin syvyys ja velocity-käyrä; lähtö, mute / solo, ryhmä, sidechainin lähde ja choke eivät kuulu ketjuun."));
    chainBtn.onClick = [this] { chainMenu(); };
    addChildComponent (chainBtn);
    for (auto* b : { &cmpAuto, &mbAuto })
    {
        const int which = b == &cmpAuto ? 0 : 1;
        b->setTooltip (juce::String::fromUTF8 (which == 0
            ? "MASTER COMP AUTO (kertapainallus): renderöi sekvenssin kuvion ja asettaa lähtöpisteen: RATIO ja ATTACK materiaalin huippuisuuden mukaan, RELEASE tempon mukaan (kaksi 16-osaa), THRESHOLD niin, että vaimennus on noin 4 dB, MAKEUP palauttaa äänekkyyden. MODEL ja MIX eivät muutu. Ei jää päälle. Oikea klikkaus = kumoa."
            : "MULTIBAND AUTO (kertapainallus): hakee LOW / MID / HIGH -määrät niin, että kukin kaista vaimentaa noin 3 dB sekvenssin kuviolla. Jos kuvio on tyhjä, arvio tehdään juuri soineesta äänestä (isännän MIDI tai padit, viimeiset 20 s; v0.39): kaistojen huiput mitataan masterin tulosta. Tyhjä kaista jää pois. Oikea klikkaus = kumoa."));
        b->onClick = [this, which] { compAutoNow (which, false); };
        addChildComponent (*b);
    }
    cmpAuto.addMouseListener (this, false); mbAuto.addMouseListener (this, false);
    padAuto.setTooltip (juce::String::fromUTF8 ("PAD COMP AUTO (kertapainallus): renderöi valitun padin iskun ja asettaa lähtöpisteen: THRESHOLD 8 dB huipun alle, RATIO 4, ATTACK 3 tai 10 ms äänen pituuden mukaan, RELEASE äänen pituudesta, MAKEUP palauttaa huipun. MODEL ja MIX eivät muutu. Oikea klikkaus = kumoa."));
    padAuto.onClick = [this] { compAutoNow (3, false); };
    padAuto.addMouseListener (this, false); addChildComponent (padAuto);
    cmpGlue.setTooltip (juce::String::fromUTF8 ("MASTER COMP GLUE (kertapainallus): house-tyyppinen väyläkompressio, joka saa clapin ja hatit hengittämään kickin tahdissa. Kokeilee nopean ATTACKin (3 / 10 ms) ja lyhyen RELEASEn (puolikas / koko 16-osa tempon mukaan) ja valitsee parin, jolla iskujen välit nousevat eniten; RATIO 4, THRESHOLD niin että vaimennus on noin 6 dB, MAKEUP palauttaa äänekkyyden. Tilarivi kertoo, paljonko iskujen välit nousivat (mitatuissa house-luupeissa +1,5...3,5 dB). Oikea klikkaus = kumoa."));
    cmpGlue.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("MASTER COMP GLUE");
        m.addItem (1, "LIGHT   (GR 4 dB)"); m.addItem (2, "MEDIUM  (GR 6 dB)"); m.addItem (3, "HEAVY   (GR 10 dB, like the measured house loops)");
        m.addSeparator(); m.addItem (9, "UNDO", cmpHasPrev);
        juce::Component::SafePointer<PumEditor> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&cmpGlue), [sp] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r == 9) { sp->compAutoNow (0, true); return; }
            sp->glueGr = r == 1 ? 4.0f : r == 2 ? 6.0f : 10.0f; sp->compAutoNow (2, false);
        });
    };
    cmpGlue.addMouseListener (this, false); addChildComponent (cmpGlue);
    mixTabs = std::make_unique<ui::MixTabs>();
    mixTabs->onPage = [this] (int pg) { showMode (pg == 1 ? 7 : 6); };
    addChildComponent (*mixerView); addChildComponent (*mixTabs);
    showMode (0);
    setWantsKeyboardFocus (true);
    // koko: tallennettu UI SIZE tai ensimmäisellä kerralla näyttöön sopiva (esim. 1080p ja Windowsin skaalaus)
    // tallennettu koko luetaan ennen rajoja: setResizeLimits muuttaa kokoa (resized), mikä ei saa tallentua
    double sc = proc.uiScale();
    constructing = true;
    setResizable (true, true);
    setResizeLimits (kW / 2, kH / 2, kW * 2, kH * 2);
    if (auto* cons = getConstrainer()) cons->setFixedAspectRatio ((double) kW / (double) kH);
    if (sc <= 0.0)
    {
        sc = 1.0;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            sc = juce::jlimit (0.5, 1.0, std::min ((d->userArea.getHeight() - 90.0) / kH, (d->userArea.getWidth() - 40.0) / kW));
    }
    constructing = false;
    setSize (juce::roundToInt (kW * sc), juce::roundToInt (kH * sc));
    refreshAll();
    startTimerHz (30);
}

PumEditor::~PumEditor()
{
    setLookAndFeel (nullptr);
}

int PumEditor::viewGen()
{
    const int g = (int) ctx.get (iGen);
    if (proc.lite) return g == gSample || g == gOff ? gSample : -1;   // KEVYT VERSIO: täyden Pumin kerrosta ei muokata
    return isSynthGen (g) ? g : gClap;
}

void PumEditor::setLayerValue (int idx, float v)
{
    const int before = viewGen();
    ctx.set (idx, v);
    if (idx == iHatType || (idx == iGen && (int) v == gHat && ! hatParamsValid (ctx.snap())))
    {
        // tyypin vaihto lataa sen 909-arvot (vanhoissa tiloissa symbaalin arvot ovat nollia)
        auto s = ctx.snap();
        hatTypeDefaults (s, juce::jlimit (0, 3, juce::roundToInt (idx == iHatType ? v : s[iHatType])));
        for (int i = iHatFirst; i <= iHatLast; ++i) ctx.at (i).store (s[(size_t) i]);
        for (int i = iHatWave; i <= iHat2Last; ++i) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iKModel || (idx == iGen && (int) v == gKick && ! kickParamsValid (ctx.snap())))
    {
        // mallin vaihto lataa sen lähtöarvot
        auto s = ctx.snap();
        kickModelDefaults (s, juce::jlimit (0, 7, juce::roundToInt (idx == iKModel ? v : s[iKModel])));
        for (int i = 0; i < kLayerFloats; ++i) if (isKickIdx (i)) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iPcModel || (idx == iGen && (int) v == gPerc && ! percParamsValid (ctx.snap())))
    {
        // mallin vaihto lataa sen oletukset
        auto s = ctx.snap();
        percModelDefaults (s, juce::jlimit (0, kdrum::Perc::mCount - 1, juce::roundToInt (idx == iPcModel ? v : s[iPcModel])));
        for (int i = iPcFirst; i <= iPcLast; ++i) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iGen && (int) v == gSample && ! sampleParamsValid (ctx.snap()))   // SAMPLER-MODUULI
    {
        auto s = ctx.snap();
        for (auto& d : sampleDescs()) s[(size_t) d.idx] = d.def;
        for (int i = 0; i < kLayerFloats; ++i) if (isSampleIdx (i)) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iGen && (int) v == gSnare && ! snareParamsValid (ctx.snap()))
    {
        // vanhassa tilassa virvelin arvot ovat nollia: ladataan oletukset
        auto s = ctx.snap();
        snareDefaults (s);
        for (int i = iSnFirst; i <= iSnLast; ++i) ctx.at (i).store (s[(size_t) i]);
        ctx.dataChanged();
    }
    if (idx == iGen || idx == iLevel || idx == iMute) layers.repaint();
    if (viewGen() != before || idx == iHatType || idx == iKModel || idx == iPcModel) { refreshAll(); envEd.repaint(); }
    if (viewGen() == gKick || viewGen() == gHat || viewGen() == gSnare || viewGen() == gPerc) envEd.repaint();
    updateGenPanels();
}

void PumEditor::buildRows()
{
    // kerroksen parametrit osioittain viiteen sarakkeeseen
    // generaattorikohtaiset sarakkeet: rivit rakennetaan kerran, näkyvyys vaihtuu kerroksen generaattorin mukaan
    static const std::vector<std::vector<juce::String>> clapCols = {
        { "LAYER", "NOISE" }, { "CLAPPERS", "BURSTS" }, { "FILTER" }, { "TAIL", "CHORD", "CROWD" }, { "COLOUR", "LIFE" } };
    static const std::vector<std::vector<juce::String>> hatCols = {
        { "LAYER", "CYMBAL" }, { "CORE" }, { "MOTION", "STRIKE" }, { "AMP" } };
    static const std::vector<std::vector<juce::String>> kickCols = {
        { "LAYER", "KICK" }, { "PITCH", "MODEL" }, { "AMP" }, { "CLICK", "KNOCK", "SUB" }, { "DRIVE", "OUT", "RUMBLE" } };
    const int x0 = 264, y0 = 314, colW = 186, gap = 8, rowH = 19, hdrH = 22;
    static const std::vector<std::vector<juce::String>> percCols = {
        { "LAYER", "PERC" }, { "STRIKE", "ROLL" }, { "NOISE" }, { "OUT" } };
    static const std::vector<std::vector<juce::String>> sampleCols = {   // SAMPLER-MODUULI
        { "LAYER", "SAMPLE" }, { "PITCH", "AMP", "DRIVE", "LO-FI" }, { "SPLIT", "FILTER" }, { "HIT CHAIN" }, { "BODY CHAIN" } };
    static const std::vector<std::vector<juce::String>> snareCols = {
        { "LAYER", "SNARE" }, { "BODY", "BURSTS", "ROM" }, { "WIRES" }, { "OUT" } };
    for (int gview : { gClap, gHat, gKick, gSnare, gSample, gPerc })
    {
    const auto& cols = gview == gHat ? hatCols : gview == gKick ? kickCols : gview == gSnare ? snareCols : gview == gSample ? sampleCols : gview == gPerc ? percCols : clapCols;
    for (int ci = 0; ci < (int) cols.size(); ++ci)
    {
        int y = y0;
        const int x = x0 + ci * (colW + gap);
        for (auto& sec : cols[(size_t) ci])
        {
            sections.push_back ({ sec, { x, y, colW, hdrH - 2 } });
            sectionGen.push_back (gview);
            y += hdrH;
            for (auto& d : descs())
            {
                if (sec != d.section || ! descForGen (d.idx, gview)) continue;
                const int idx = d.idx;
                std::unique_ptr<ui::BarRow> r;
                if (proc.lite && idx == iGen)
                {
                    // KEVYT VERSIO: OFF / SAMPLE (täyden Pumin kerros näkyy nimellä FULL PUM, ei muokattavissa)
                    static const char* ln[] = { "OFF", "SAMPLE", "FULL PUM" };
                    static const Desc ld { iGen, "LAYER", "GENERATOR", 0, 2, 1, 0, uChoice, 0, 1, ln, 3, "Kerroksen äänilähde: OFF tai SAMPLE. FULL PUM = täyden Pumin synteesikerros: soi, mutta muokataan täydessä Pumissa." };
                    r = std::make_unique<ui::BarRow> (ctx, ld, [this] { const int g = (int) ctx.get (iGen); return g == gOff ? 0.0f : g == gSample ? 1.0f : 2.0f; },
                                                      [this] (float v) { const int c = juce::roundToInt (v); if (c <= 1) setLayerValue (iGen, c == 0 ? (float) gOff : (float) gSample); }, iGen);
                }
                else
                    r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return ctx.get (idx); },
                                                      [this, idx] (float v) { setLayerValue (idx, v); }, idx);
                r->fresh = pum::uutta::layer (r->desc.idx) && r->desc.idx >= iNoiseA;
                if (! proc.lite && idx >= iNoiseA && d.unit != uChoice) r->favGen = gview;
                r->setBounds (x, y, colW, rowH - 1);
                addChildComponent (*r);
                rows.push_back (std::move (r));
                rowGen.push_back (gview);
                y += rowH;
            }
            y += 6;
        }
    }
    }

    // padin rivit (vasen sarake)
    static const char* chokeNames[] = { "OFF", "1", "2", "3", "4" };
    static const char* catNames[] = { "CLAP", "KICK", "SNARE", "HAT", "TOM", "PERC", "FX", "CYMBAL" };
    static const Desc padDescs[] = {
        { pCategory, "PAD", "CATEGORY", 0, catCount - 1, 0, 0, uChoice, 0, catCount - 1, catNames, catCount, "Kategoria: tiedostonimen etuliite (clap001.wav) ja ruudukon lyhenne." },
        { pLevel, "PAD", "LEVEL", -36, 6, 0, 0, uDb, -12, 0, nullptr, 0, "Padin taso." },
        { pPan, "PAD", "PAN", -1, 1, 0, 0, uPlain, -0.5f, 0.5f, nullptr, 0, "Padin panorointi." },
        { pChoke, "PAD", "CHOKE", 0, 4, 0, 0, uChoice, 0, 4, chokeNames, 5, "Choke-ryhmä: saman ryhmän padit katkaisevat toisensa (avoin / suljettu hatti)." },
        { pFxBypass, "PAD", "FX CHAIN", 0, 1, 0, 0, uChoice, 0, 0, fxOnNames(), 2,
          "Padin efektiketju (F12 MIX: EQ, kompressori, clip, sendit): ON tai BYPASS. Ohitus koskee myös WAV-tallennusta: äänen voi suunnitella ja tallentaa kuivana." },   // MIXER-MODUULI
    };
    int y = 332;
    for (auto& d : padDescs)
    {
        const int idx = d.idx;
        auto r = std::make_unique<ui::BarRow> (ctx, d, [this, idx] { return proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].load(); },
                                               [this, idx] (float v) { proc.kit.pad[(size_t) ctx.pad].p[(size_t) idx].store (v); dirty = true; pads.repaint(); if (idx == pCategory) refreshAll(); });
        r->setBounds (12, y, 240, 18);
        addAndMakeVisible (*r);
        padRows.push_back (std::move (r));
        y += 19;
    }
    // päävoimakkuus (DAW-parametri)
    static const Desc volDesc { 0, "MASTER", "VOLUME", -30, 6, -6, 0, uDb, -18, 0, nullptr, 0, "Päävoimakkuus (ei vaikuta tallennettuihin WAVeihin)." };
    auto* vp = proc.apvts.getParameter ("volume");
    auto vr = std::make_unique<ui::BarRow> (ctx, volDesc, [vp] { return vp->convertFrom0to1 (vp->getValue()); },
                                            [vp] (float v) { vp->setValueNotifyingHost (vp->convertTo0to1 (v)); });
    vr->setBounds (12, 596, 240, 18);
    addAndMakeVisible (*vr);
    padRows.push_back (std::move (vr));
    // pieni kompressori ketjun lopussa (testausta varten, ei vaikuta WAVeihin)
    static const Desc compDesc { 0, "MASTER", "COMP", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0,
        "Pieni kompressori ketjun lopussa: kuuntele kittiä valmiimpana ilman erillistä efektiä (0 = pois). Automaattinen tasonkorjaus. Ei vaikuta tallennettuihin WAVeihin." };
    static const Desc compSpDesc { 0, "MASTER", "COMP SPEED", 0, 1, 0.7f, 0, uPct, 0.3f, 0.9f, nullptr, 0, "Kompressorin nopeus: pieni = hidas (isku läpi, pumppaa), suuri = nopea (tasoittaa)." };
    // MIXER-MODUULI: kaikkien efektien ohitus (padien ketjut, väylät, master)
    {
        static const Desc byDesc { mBypass, "MASTER", "ALL FX", 0, 1, 0, 0, uChoice, 0, 0, fxOnNames(), 2,
            "Kaikki efektit (F12 MIX: padien ketjut, kaiku, viive, master) päälle tai ohi. Ohitus koskee myös WAV-tallennusta." };
        auto br = std::make_unique<ui::BarRow> (ctx, byDesc, [this] { return proc.kit.mix[mBypass].load(); },
                                                [this] (float v) { proc.kit.mix[mBypass].store (v); dirty = true; lastChange = juce::Time::getMillisecondCounter(); });
        br->setBounds (12, 653, 240, 18);
        addAndMakeVisible (*br);
        padRows.push_back (std::move (br));
    }
    for (auto pr : { std::make_pair (&compDesc, "comp"), std::make_pair (&compSpDesc, "compSpeed") })
    {
        auto* cp = proc.apvts.getParameter (pr.second);
        auto cr = std::make_unique<ui::BarRow> (ctx, *pr.first, [cp] { return cp->convertFrom0to1 (cp->getValue()); },
                                                [cp] (float v) { cp->setValueNotifyingHost (cp->convertTo0to1 (v)); });
        cr->setBounds (12, pr.first == &compDesc ? 615 : 634, 240, 18);
        addAndMakeVisible (*cr);
        padRows.push_back (std::move (cr));
    }

    // sekvensserin rivit
    static const Desc bpmDesc { 0, "SEQ", "BPM", 40, 240, 120, 0, uInt, 70, 180, nullptr, 0, "Sekvensserin tempo (isännän tempo, jos isäntä soittaa)." };
    static const Desc swDesc { 0, "SEQ", "SWING", 0, 0.75f, 0, 0, uPct, 0, 0.4f, nullptr, 0, "Joka toinen kuudestoistaosa myöhemmin. Oikea klikkaus = pikavalinnat. HOUSE 24 % = MPC:n 56 % (mitattu house-luupeista: 16-osat +14 ms 127 BPM:ssä). MPC-prosentti = 50 + arvo / 4." };
    auto b = std::make_unique<ui::BarRow> (ctx, bpmDesc, [this] { return proc.kit.bpm.load(); }, [this] (float v) { proc.kit.bpm.store (v); });
    auto s = std::make_unique<ui::BarRow> (ctx, swDesc, [this] { return proc.kit.swing.load(); }, [this] (float v) { proc.kit.swing.store (v); });
    s->quick = { { "STRAIGHT  0 %", 0.0f }, { "LIGHT  12 %  (MPC 53)", 0.12f }, { "HOUSE  24 %  (MPC 56, measured)", 0.24f }, { "MPC 58  32 %", 0.32f }, { "MPC 62  48 %", 0.48f }, { "TRIPLET  67 %  (MPC 66)", 0.667f } };
    s->fresh = pum::uutta::key ("seq.swingquick");
    static const char* lenNames[] = { "16", "32" };
    static const Desc lenDesc { 0, "SEQ", "STEPS", 0, 1, 0, 0, uChoice, 0, 1, lenNames, 2, "Kuvion pituus: 16 tai 32 askelta (2 tahtia). Askeleet 17-32 säilyvät, vaikka pituus olisi 16." };
    static const Desc grDesc { 0, "SEQ", "GROOVE", 0, 1, 0, 0, uPct, 0, 1, nullptr, 0, "BREAK-groove: mikroajoitus mitatuista nopeutetuista funk-breakeistä (noin 9 ms, osa 16-osista myöhässä). 100 % = mitattu." };
    static const Desc vaDesc { 0, "SEQ", "VARY", 0, 1, 0, 0, uPct, 0, 0.5f, nullptr, 0, "Soiton muunnelma tahti kerrallaan: haamut tulevat ja menevät, virveli tuplaa, joka 4. tahdin lopussa fill-rulla. Kuvio ei muutu (vaikuttaa vain soittoon). Rooli padin kategoriasta." };
    auto ln = std::make_unique<ui::BarRow> (ctx, lenDesc, [this] { return proc.kit.seqLen.load() > 16 ? 1.0f : 0.0f; }, [this] (float v) { proc.kit.seqLen.store (v > 0.5f ? 32 : 16); seq.repaint(); });
    auto gv = std::make_unique<ui::BarRow> (ctx, grDesc, [this] { return proc.kit.groove.load(); }, [this] (float v) { proc.kit.groove.store (v); });
    auto va = std::make_unique<ui::BarRow> (ctx, vaDesc, [this] { return proc.kit.vary.load(); }, [this] (float v) { proc.kit.vary.store (v); });
    static const Desc grpDesc { 0, "SEQ", "GROUP", 2, 8, 4, 0, uInt, 3, 6, nullptr, 0, "Korostettavien sarakkeiden väli (askelta): 4 = neljäsosat (4/4), 3 = kolmijakoinen / 12/8-tuntuma, 6 = puolitahdit kolmijakoisessa. Vain näyttö, ei vaikuta soittoon." };
    auto gp = std::make_unique<ui::BarRow> (ctx, grpDesc, [this] { return (float) proc.kit.seqGroup.load(); }, [this] (float v) { proc.kit.seqGroup.store (juce::jlimit (2, 8, juce::roundToInt (v))); seq.repaint(); });
    b->setBounds (264 + 150, 314, 180, 18); s->setBounds (264 + 336, 314, 180, 18); ln->setBounds (264 + 522, 314, 80, 18);
    // toinen rivi ruudukon numeroiden yläpuolella (sekvensserin ylälaidan tyhjä kaista)
    gv->setBounds (264 + 150, 335, 180, 16); va->setBounds (264 + 336, 335, 180, 16); gp->setBounds (264 + 612, 335, 128, 16);
    for (auto* r : { b.get(), s.get(), ln.get(), gv.get(), va.get(), gp.get() }) addChildComponent (*r);
    seqRows.push_back (std::move (b)); seqRows.push_back (std::move (s)); seqRows.push_back (std::move (ln));
    seqRows.push_back (std::move (gv)); seqRows.push_back (std::move (va)); seqRows.push_back (std::move (gp));
    breakBtn.setBounds (264 + 522, 334, 80, 18);
    breakBtn.setTooltip (juce::String::fromUTF8 ("Break-generaattori: kuvio tyylin mukaan padeille kategorian perusteella (kick, virveli/taputus, hatti, symbaali), DNB-äänet padeille 1-6, kumoa."));
    breakBtn.onClick = [this] { breakMenu(); };
    addChildComponent (breakBtn);
    // v0.38 (erä 6): AUTOFILL, FILL, MIDI ja askelpaneeli
    static const char* afNames[] = { "OFF", "2", "4", "8" };
    static const Desc afDesc { 0, "SEQ", "AUTOFILL", 0, 3, 0, 0, uChoice, 0, 3, afNames, 4, "Automaattinen fill: joka 2., 4. tai 8. kuvion kierros on fill-kierros (viimeinen kierros jaksosta). Fill-kierroksella soivat askeleet, joiden ehto on FILL, ja NOT FILL -askeleet ovat hiljaa." };
    auto af = std::make_unique<ui::BarRow> (ctx, afDesc, [this] { const int fe = proc.kit.fillEvery.load(); return fe == 2 ? 1.0f : fe == 4 ? 2.0f : fe == 8 ? 3.0f : 0.0f; },
                                            [this] (float v) { static const int n[] = { 0, 2, 4, 8 }; proc.kit.fillEvery.store (n[juce::jlimit (0, 3, juce::roundToInt (v))]); });
    af->setBounds (264 + 748, 335, 216, 16); af->fresh = pum::uutta::key ("seq.fill");
    addChildComponent (*af); seqRows.push_back (std::move (af));
    fillBtn.setBounds (264 + 748, 314, 42, 18); midiBtn.setBounds (264 + 794, 314, 48, 18);
    fillBtn.setClickingTogglesState (true);
    fillBtn.setTooltip (juce::String::fromUTF8 ("FILL: kun päällä, soivat askeleet, joiden ehto on FILL (ja NOT FILL -askeleet ovat hiljaa). Ehto valitaan askelpaneelista (CONDITION). AUTOFILL tekee saman automaattisesti joka N:nnellä kierroksella."));
    fillBtn.onClick = [this] { proc.kit.fill.store (fillBtn.getToggleState()); };
    midiBtn.setTooltip (juce::String::fromUTF8 ("Kuvion vienti MIDInä. Klikkaus = tallenna ilman dialogia (Dokumentit/Pum/midi/pattern001_120bpm.mid). Veto napista = tallenna ja vedä tiedosto DAWiin. Nuotit C1 + padi (sama kartta, jolla Pum soi isännästä), velocity, swing, groove, mikroajoitus ja rullat mukana. Pituus: kunnes raitojen pituudet ja ehdot palaavat alkuun (enintään 64 tahtia). Parametrilukot eivät siirry."));
    midiBtn.onClick = [this] { if (midiBtn.draggedOut) { midiBtn.draggedOut = false; return; } exportMidi(); };
    midiBtn.onDragOut = [this]
    {
        const auto f = exportMidi();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &midiBtn);
    };
    addChildComponent (fillBtn); addChildComponent (midiBtn);
    addChildComponent (stepPanel);
    stepPanel.changed = [this] { dirty = true; seq.repaint(); };
    seq.onSelect = [this] { dirty = true; stepPanel.select (seq.selPad, seq.selStep); };
}

void PumEditor::setScale (double s)
{
    s = juce::jlimit (0.5, 2.0, s);
    proc.setSetting ("uiScale", s);
    setSize (juce::roundToInt (kW * s), juce::roundToInt (kH * s));
}

void PumEditor::resized()
{
    // kaikki lapset suunnittelukoordinaateissa, koko näkymä skaalataan
    {
        const float s = scale();
        for (auto* ch : getChildren()) if (ch != resizableCorner.get()) ch->setTransform (juce::AffineTransform::scale (s));   // kulmakahva pysyy kulmassa
        if (! constructing && s > 0.0f) proc.setSetting ("uiScale", (double) s);
    }
    leftArea = { 12, 52, 240, 700 };
    pads.setBounds (12, 70, 240, 200);
    padName.setBounds (12, 302, 240, 24);
    layers.setBounds (12, 446 + 18, 240, 92);
    snaps.setBounds (12, 558, 240, 16);   // v0.37 (kerrosten ja MASTER-paneelin väliin)
    chainBtn.setBounds (264, 718, 128, 18);   // v0.37: CHAIN / MIXER -välilehtien yläpuolella (EQ 2:n alla tyhjää)
    hit.setBounds (264, 52, 562, 250);
    envEd.setBounds (836, 52, 392, 250);
    stepPanel.setBounds (836, 52, 392, 250);   // v0.38: SEQ-sivulla verhoeditorin paikalla
    if (samplePanel) samplePanel->setBounds (envEd.getBounds());   // SAMPLER-MODUULI
    paramArea = { 264, 312, 964, 450 };
    seq.setBounds (paramArea.withTrimmedTop (22));
    logicView->setBounds (paramArea.withTrimmedTop (22));   // LOGIC-MODUULI
    if (browser) browser->setBounds (paramArea.withTrimmedTop (22));   // SAMPLER-MODUULI
    seqTabs->setBounds (paramArea.getX() + 612, paramArea.getY(), 128, 18);
    mixerView->setBounds (paramArea.getX(), 52, paramArea.getWidth(), 690);   // MIXER-MODUULI
    mixTabs->setBounds (paramArea.getX(), 744, 128, 18);
    help.setBounds (paramArea);
    setup.setBounds (paramArea);
    fbar.setBounds (12, kH - 32, kW - 24, 26);
}

void PumEditor::paint (juce::Graphics& g)
{
    const auto& c = ui::pal();
    g.fillAll (c.bg);
    g.addTransform (juce::AffineTransform::scale (scale()));   // suunnittelukoordinaatit
    // otsikkorivi
    g.setColour (c.bright);
    g.setFont (ui::title (34.0f));
    g.drawText ("PUM", 12, 4, 80, 36, juce::Justification::left);
    if (proc.lite) { g.setColour (c.mid); g.setFont (ui::mono (13.0f, true)); g.drawText ("SAMPLER", 12, 30, 80, 14, juce::Justification::left); }   // KEVYT VERSIO
    // versio ja käännösaika selvästi (v0.25): testataanko oikeaa versiota
    g.setFont (ui::mono (13.0f, true));
    g.setColour (c.mid);
    g.drawText ("v" PUM_VERSION, 74, 6, 76, 16, juce::Justification::left);
    g.setFont (ui::mono (10.5f));
    g.setColour (c.dim);
    g.drawText ("build " + ui::buildTime (false), 74, 22, 104, 14, juce::Justification::left);
    if (ui::newOn (ctx) && pum::uutta::key ("header.version")) ui::newBadge (g, { 128.0f, 8.0f, 28.0f, 10.0f }, false);
    g.setFont (ui::mono (14.0f));
    const auto& pd = proc.kit.pad[(size_t) ctx.pad];
    juce::String mid;
    mid << "PAD " << juce::String (ctx.pad + 1).paddedLeft ('0', 2) << " " << categoryName ((int) pd.p[pCategory].load())
        << "  |  LAYER " << (ctx.layer + 1) << "/" << kLayers << "  |  " << proc.padNames[ctx.pad];
    g.setColour (c.mid);
    g.drawText (mid, 184, 12, 476, 20, juce::Justification::left);
    const bool fresh = statusText.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime < 5000;
    g.setColour (fresh ? c.bright : c.mid);
    g.drawText (fresh ? statusText : ("SAVE > " + nextName), 660, 12, kW - 672, 20, juce::Justification::right);
    g.setColour (c.dim);
    g.drawHorizontalLine (44, 12.0f, (float) kW - 12);
    g.drawHorizontalLine (kH - 38, 12.0f, (float) kW - 12);

    // väriteemat: hehkuvat paneelien reunat (vasen sarake, parametrisarakkeet tai koko näkymä)
    if (c.colored)
    {
        const bool glow = proc.crtOn();
        {
            ui::PalScope ps (0);
            for (auto r : { juce::Rectangle<float> (5, 47, 254, 229), { 5, 279, 254, 289 }, { 5, 574, 254, 112 } })
                ui::glowFrame (g, r, ui::pal().dim, glow);
        }
        std::array<bool, 5> cols {};
        if (mode == 0) { for (size_t si = 0; si < sections.size(); ++si) if (sectionGen[si] == viewGen()) cols[(size_t) (ui::areaForX (sections[si].second.getX()) - 1)] = true; }
        else if (mode == 6) { for (const auto& ms : mixSections) cols[(size_t) (ui::areaForX (ms.r.getX()) - 1)] = true; }
        if (mode == 0 || mode == 6)
        {
            const bool eqWide = mode == 6;   // mikserin EQ-käyrä kahden sarakkeen levyinen: yksi kehys
            for (int i = 0; i < 5; ++i)
            {
                if (! cols[(size_t) i] || (eqWide && i == 1)) continue;
                const float w = eqWide && i == 0 ? 384.0f : 190.0f;
                ui::PalScope ps (i + 1);
                ui::glowFrame (g, { 259.0f + 194.0f * (float) i, 311.0f, w, (float) (kH - 44 - 311) }, ui::pal().dim, glow);
            }
        }
        else if (mode == 1 || mode == 4 || mode == 5)
        {
            ui::PalScope ps (mode == 5 ? 2 : 4);
            ui::glowFrame (g, paramArea.toFloat().expanded (4.0f, 2.0f).withBottom ((float) kH - 44), ui::pal().dim, glow);
        }
    }
    // vasemman sarakkeen otsikot
    {
        ui::PalScope ps (0);
        ui::header (g, { 12, 50, 240, 18 }, "PADS");
        ui::header (g, { 12, 282, 240, 18 }, "PAD");
        ui::header (g, { 12, 444, 240, 18 }, "LAYERS");
        ui::header (g, { 12, 576, 240, 18 }, "MASTER");
    }
    if (proc.compGrDb.load() > 0.05f)
    {
        g.setColour (c.mid); g.setFont (ui::mono (12.0f));
        g.drawText ("GR -" + juce::String (proc.compGrDb.load(), 1) + " dB", 12, 576, 236, 18, juce::Justification::right);
    }
    g.setColour (c.dim); g.setFont (ui::mono (12.0f));
    g.drawText (proc.lite ? juce::String ("F8 = init layer") : juce::String::fromUTF8 ("F8 = starting points"), 12, 427, 240, 18, juce::Justification::left);
    if (mode == 0 && viewGen() < 0)   // KEVYT VERSIO: täyden Pumin kerros
    {
        g.setColour (c.mid); g.setFont (ui::mono (14.0f));
        g.drawFittedText (juce::String ("LAYER ") + juce::String (ctx.layer + 1) + ": " + genNames()[juce::jlimit (0, gCount - 1, (int) ctx.get (iGen))]
                          + " (FULL PUM LAYER)\nIt plays as in the full Pum but is edited there. Choose OFF or SAMPLE to replace it.",
                          paramArea.reduced (8), juce::Justification::topLeft, 3);
    }
    if (mode == 0)
        for (size_t si = 0; si < sections.size(); ++si)
        {
            const auto& s = sections[si];
            if (sectionGen[si] != viewGen()) continue;
            ui::PalScope ps (ui::areaForX (s.second.getX()));
            ui::header (g, s.second, s.first);
            g.setColour (ui::pal().dim.withAlpha (0.6f));
            g.drawHorizontalLine (s.second.getBottom(), (float) s.second.getX() + 80, (float) s.second.getRight());
        }
    if (mode == 5) ui::header (g, { paramArea.getX(), paramArea.getY(), 300, 18 }, "SAMPLE BROWSER");   // SAMPLER-MODUULI
    if (mode == 6)   // MIXER-MODUULI: osioiden otsikot ja vaimennusmittarit
        for (const auto& s : mixSections)
        {
            ui::PalScope ps (ui::areaForX (s.r.getX()));
            ui::header (g, s.r, s.pad ? "PAD " + juce::String (ctx.pad + 1).paddedLeft ('0', 2) + " " + s.name : s.name);
            g.setColour (ui::pal().dim.withAlpha (0.6f));
            g.drawHorizontalLine (s.r.getBottom(), (float) s.r.getX() + 120, (float) s.r.getRight());
            if (ui::newOn (ctx))   // uudet (Uutta.h): PHASE AUTO / ALIGN, kynnysviiva
            {
                if (s.name == "EQ 1" && pum::uutta::key ("chain.presets")) ui::newBadge (g, { (float) chainBtn.getRight() - 30.0f, (float) chainBtn.getY() - 9.0f, 28.0f, 10.0f }, false);   // v0.37
                if (s.name == "COMP" && pum::uutta::key ("chain.padauto")) ui::newBadge (g, { (float) padAuto.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "MASTER COMP" && pum::uutta::key ("chain.glue")) ui::newBadge (g, { (float) cmpGlue.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "MASTER COMP" && pum::uutta::key ("chain.compauto")) ui::newBadge (g, { (float) cmpAuto.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "MULTIBAND" && pum::uutta::key ("mb.autoplay")) ui::newBadge (g, { (float) mbAuto.getX() - 22.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);   // v0.39
                if (s.name == "MULTIBAND" && pum::uutta::key ("chain.compauto")) ui::newBadge (g, { (float) mbAuto.getX() + 10.0f, (float) s.r.getY() - 7.0f, 28.0f, 10.0f }, false);
                if (s.name == "PHASE" && pum::uutta::key ("chain.phaseauto")) ui::newBadge (g, { (float) phAuto.getX(), (float) s.r.getY() - 5.0f, 28.0f, 10.0f }, false);
                if ((s.gr == 0 || s.gr == 16) && pum::uutta::key ("chain.threshold")) ui::newBadge (g, { (float) s.r.getX() + 70.0f, (float) s.r.getY() + 1.0f, 28.0f, 10.0f }, false);
            }
            // vaimennusmittari: palkki oikealta vasemmalle (0 .. -12 dB), ledi syttyy yli 0,5 dB:n vaimennuksella, lukema
            if (s.gr < 0) continue;
            float v[3] {}; int nb = 1;
            if (s.gr < 16) v[0] = proc.grPad[(size_t) ctx.pad].load();
            else if (s.gr == 16) v[0] = proc.grMaster.load();
            else { nb = 3; for (int b = 0; b < 3; ++b) v[b] = proc.grMb[(size_t) b].load(); }
            const auto& pc = ui::pal();
            const int w = nb == 1 ? 50 : 16, x1 = s.r.getRight();
            for (int b = 0; b < nb; ++b)
            {
                const auto bar = juce::Rectangle<float> ((float) (x1 - (nb - b) * (w + 3)), (float) s.r.getBottom() - 9.0f, (float) w, 6.0f);
                g.setColour (pc.dim.withAlpha (0.5f)); g.drawRect (bar, 1.0f);
                const float f = juce::jlimit (0.0f, 1.0f, v[b] / 12.0f);
                g.setColour (v[b] > 6.0f ? pc.bright : pc.mid);
                g.fillRect (bar.withLeft (bar.getRight() - bar.getWidth() * f));
            }
            const float mx = std::max (v[0], std::max (v[1], v[2]));
            const auto led = juce::Rectangle<float> ((float) (x1 - nb * (w + 3) - 10), (float) s.r.getBottom() - 9.5f, 7.0f, 7.0f);
            g.setColour (mx > 0.5f ? pc.bright : pc.dim.withAlpha (0.5f)); g.fillEllipse (led);
            // tulotaso ja kynnys (v0.24): ohut mittari otsikon alla, kirkas pystyviiva = THRESHOLD; täyttö kirkastuu yli kynnyksen
            if (s.gr == 0 || s.gr == 16)
            {
                const float in = s.gr == 0 ? proc.inPad[(size_t) ctx.pad].exchange (0.0f) : proc.inMaster.exchange (0.0f);
                auto& hold = s.gr == 0 ? inHoldPad : inHoldMaster;
                const float db = in > 1e-6f ? 20.0f * std::log10 (in) : -100.0f;
                hold = std::max (db, hold - 1.5f);
                const float thr = s.gr == 0 ? proc.kit.pad[(size_t) ctx.pad].p[pCompThr].load() : proc.kit.mix[mCompThr].load();
                const auto m = juce::Rectangle<float> ((float) s.r.getX() + 2.0f, (float) s.r.getBottom() + 1.0f, (float) s.r.getWidth() - 4.0f, 3.0f);
                auto xOf = [&] (float d) { return m.getX() + m.getWidth() * juce::jlimit (0.0f, 1.0f, (d + 48.0f) / 54.0f); };
                g.setColour (pc.dim.withAlpha (0.35f)); g.fillRect (m);
                const float xt = xOf (thr), xl = xOf (hold);
                g.setColour (pc.mid); g.fillRect (m.withRight (std::min (xl, xt)));
                if (xl > xt) { g.setColour (pc.bright); g.fillRect (juce::Rectangle<float> (xt, m.getY(), xl - xt, m.getHeight())); }
                g.setColour (pc.bright); g.fillRect (juce::Rectangle<float> (xt - 0.75f, m.getY() - 3.0f, 1.5f, m.getHeight() + 5.0f));
            }
            if (mx > 0.05f)
            {
                g.setColour (pc.bright); g.setFont (ui::mono (11.0f));
                g.drawText ("-" + juce::String (mx, 1), juce::Rectangle<int> ((int) led.getX() - 36, s.r.getY(), 33, s.r.getHeight()), juce::Justification::bottomRight);
            }
        }
    if (mode == 1 || mode == 4)
    {
        ui::header (g, { paramArea.getX(), paramArea.getY(), 140, 18 }, "SEQUENCER");
        if (mode == 1 && ! proc.lite && ui::newOn (ctx) && pum::uutta::key ("seq.midi"))   // v0.38
        { ui::newBadge (g, { (float) midiBtn.getRight() - 30.0f, (float) midiBtn.getY() - 9.0f, 28.0f, 9.0f }, false); ui::newBadge (g, { (float) fillBtn.getRight() - 30.0f, (float) fillBtn.getY() - 9.0f, 28.0f, 9.0f }, false); }
        g.setColour (proc.seqPlaying.load() ? c.bright : c.mid); g.setFont (ui::mono (14.0f, true));
        g.drawText (proc.seqPlaying.load() ? "> PLAYING" : "STOPPED  (F9)", paramArea.getRight() - 300, paramArea.getY(), 300, 18, juce::Justification::right);
    }
}

void PumEditor::showMode (int m)
{
    mode = m;
    for (size_t i = 0; i < rows.size(); ++i) rows[i]->setVisible (m == 0 && rowGen[i] == viewGen());
    for (auto& r : seqRows) r->setVisible (m == 1 || m == 4);
    breakBtn.setVisible (m == 1 && ! proc.lite);
    fillBtn.setVisible (m == 1 && ! proc.lite); midiBtn.setVisible (m == 1 && ! proc.lite);   // v0.38
    seqRows.back()->setVisible (m == 1 && ! proc.lite);   // AUTOFILL vain askelsekvensserissä
    if (m == 1 || m == 4) { for (auto& r : seqRows) r->toFront (false); breakBtn.toFront (false); fillBtn.toFront (false); midiBtn.toFront (false); }
    seq.setVisible (m == 1);
    // LOGIC-MODUULI
    if (m == 1 || m == 4) seqPage = m;
    logicView->setVisible (m == 4);
    browser->setVisible (m == 5);   // SAMPLER-MODUULI
    if (m == 5) browser->open();
    seqTabs->setVisible ((m == 1 || m == 4) && ! proc.lite);
    seqTabs->page = m == 4 ? 1 : 0; seqTabs->repaint();
    help.setVisible (m == 2);
    setup.setVisible (m == 3);
    for (auto& r : mixRows) r->setVisible (m == 6);   // MIXER-MODUULI
    eqGraph->setVisible (m == 6);
    phAuto.setVisible (m == 6); phAlign.setVisible (m == 6); cmpAuto.setVisible (m == 6); mbAuto.setVisible (m == 6); cmpGlue.setVisible (m == 6); padAuto.setVisible (m == 6); if (m == 6) padAuto.toFront (false);
    if (m == 6) { cmpAuto.toFront (false); mbAuto.toFront (false); cmpGlue.toFront (false); }
    if (m == 6) { phAuto.toFront (false); phAlign.toFront (false); }
    chainBtn.setVisible (m == 6); if (m == 6) chainBtn.toFront (false);   // v0.37
    if (m == 6 || m == 7) mixPage = m;
    if (m == 7 && ! mixerView->isVisible()) mixerView->resetMeters();
    mixerView->setVisible (m == 7); if (m == 7) mixerView->toFront (false);
    mixTabs->setVisible (m == 6 || m == 7); mixTabs->page = m == 7 ? 1 : 0; mixTabs->toFront (false); mixTabs->repaint();
    fbar.lit.fill (false);
    fbar.lit[1] = m == 2; fbar.lit[5] = m == 1 || m == 4; fbar.lit[11] = m == 3; fbar.lit[9] = proc.seqPlaying.load(); fbar.lit[12] = m == 6 || m == 7;
    fbar.repaint();
    updateGenPanels();   // v0.38: SEQ-sivulla askelpaneeli verhoeditorin paikalla
    repaint();
}

void PumEditor::refreshAll()
{
    padName.setText (proc.padNames[ctx.pad], juce::dontSendNotification);
    nextName = proc.nextFileFor (ctx.pad).getFileName();
    if (mode == 0) for (size_t i = 0; i < rows.size(); ++i) rows[i]->setVisible (rowGen[i] == viewGen());
    for (auto& r : rows) r->repaint();
    for (auto& r : padRows) r->repaint();
    for (auto& r : mixRows) r->repaint();   // MIXER-MODUULI
    if (eqGraph) eqGraph->repaint();
    repaintD (paramArea);
    pads.repaint(); layers.repaint(); envEd.repaint(); seq.repaint(); setup.repaint();
    updateGenPanels();
    dirty = true;
    repaintD ({ 0, 0, kW, 46 });
}

// TYYLI-MODUULI: F2:n oikea klikkaus tai Shift+F2 = satunnaistuksen tyyli
void PumEditor::chooseRandStyle()
{
    juce::PopupMenu m;
    m.addSectionHeader ("F2 RAND STYLE");
    const int cur = randStyleSetting (proc);
    for (int s = 0; s < rsCount; ++s) m.addItem (s + 1, juce::String (randStyleName (s)) + ((s == rsHouse || s == rsMinimal) && ui::newOn (ctx) && pum::uutta::key ("styles.house") ? "   [NEW]" : ""), true, s == cur);
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fbar), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        sp->proc.setSetting ("randStyle", r - 1);
        sp->fbar.sub[2] = r - 1 == rsFree ? juce::String() : juce::String (randStyleName (r - 1));
        sp->fbar.repaint();
        sp->ctx.status (juce::String ("F2 RAND STYLE: ") + randStyleName (r - 1));
    });
}

void PumEditor::randomize()
{
    juce::Random rnd;
    if (const int style = randStyleSetting (proc); style != rsFree)
    {
        const int n = randomizeStyle (style, viewGen(),
                                      [this] (int i) { return ctx.get (i); },
                                      [this] (int i, float v) { ctx.at (i).store (v); },
                                      [&rnd] { return rnd.nextFloat(); },
                                      [this] (int i) { return (bool) ctx.locks[(size_t) i]; });
        ctx.dataChanged();
        ctx.status ("RANDOMIZED LAYER " + juce::String (ctx.layer + 1) + " IN STYLE " + randStyleName (style) + " (" + juce::String (n) + " params, locked kept)");
        refreshAll();
        proc.hitFromUi (ctx.pad, 1.0f);
        return;
    }
    for (const auto& d : descs())
    {
        if (d.idx < iNoiseA || ctx.locks[(size_t) d.idx] || ! descForGen (d.idx, viewGen()) || d.idx == iHatType || d.idx == iKModel || d.idx == iKDecayUnit || d.idx == iSmListen || d.idx == iPcModel) continue;
        if (d.unit == uChoice)
        {
            if (rnd.nextFloat() < 0.3f) ctx.at (d.idx).store ((float) rnd.nextInt (d.nChoices));
            continue;
        }
        // tyypillisen alueen sisällä
        const float a = toNorm (d, d.typLo), b = toNorm (d, d.typHi);
        ctx.at (d.idx).store (fromNorm (d, a + (b - a) * rnd.nextFloat()));
    }
    ctx.dataChanged();
    ctx.status ("RANDOMIZED LAYER " + juce::String (ctx.layer + 1) + " (locked kept)");
    refreshAll();
    proc.hitFromUi (ctx.pad, 1.0f);
}

void PumEditor::applyStart()
{
    if (proc.lite)
    {
        // KEVYT VERSIO: INIT = tyhjä SAMPLE-kerros
        writeLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) ctx.layer], defaultLayer (gSample));
        ctx.dataChanged(); refreshAll(); ctx.status ("LAYER INIT (SAMPLE)");
        return;
    }
    // lähtöpisteet genreittäin alavalikkoihin
    juce::PopupMenu m;
    const auto& s = starts();
    m.addItem (1, "INIT");
    m.addItem (900002, juce::String ("SEARCH...   (Ctrl+F)") + (ui::newOn (ctx) && pum::uutta::key ("starts.search") ? "   [NEW]" : ""));   // v0.39
    // v0.34: lähtöpisteitä on yli 240, joten löytämisen avuksi SUOSIKIT, VIIMEISIMMÄT ja TYYPIN MUKAAN (koneen asetukset).
    // Merkki * nimen perässä = sovitettu mittauksiin (oikea kone tai samplepaketti, docs/SAMPLEPAKETIT.md); muut ovat mukaelmia.
    auto label = [&] (int i) { return juce::String (s[(size_t) i].name) + (startMeasured (i) ? " *" : ""); };
    auto indexOf = [&] (const juce::String& n) { for (int i = 0; i < (int) s.size(); ++i) if (n == s[(size_t) i].name) return i; return -1; };
    juce::StringArray favs, recent;
    favs.addTokens (proc.settingString ("startFavs"), "|", ""); recent.addTokens (proc.settingString ("startRecent"), "|", "");
    favs.removeEmptyStrings(); recent.removeEmptyStrings();
    const juce::String curName = proc.padNames[ctx.pad];
    {
        juce::PopupMenu fm;
        for (auto& f : favs) if (const int i = indexOf (f); i >= 0) fm.addItem (i + 1, label (i));
        if (indexOf (curName) >= 0) { fm.addSeparator(); fm.addItem (900001, (favs.contains (curName) ? "REMOVE \"" : "ADD \"") + curName + (favs.contains (curName) ? "\" FROM FAVORITES" : "\" TO FAVORITES")); }
        m.addSubMenu ("FAVORITES (" + juce::String (favs.size()) + ")" + (ui::newOn (ctx) && pum::uutta::key ("starts.find") ? "   [NEW]" : ""), fm);
        juce::PopupMenu rm; for (auto& f : recent) if (const int i = indexOf (f); i >= 0) rm.addItem (i + 1, label (i));
        m.addSubMenu ("RECENT", rm, recent.size() > 0);
        juce::PopupMenu tm;
        for (int c = 0; c < 8; ++c)
        {
            juce::PopupMenu cm; int n = 0;
            for (int i = 1; i < (int) s.size(); ++i) if (s[(size_t) i].category == c) { cm.addItem (i + 1, label (i)); ++n; }
            if (n > 0) tm.addSubMenu (juce::String (categoryName (c)) + " (" + juce::String (n) + ")", cm);
        }
        m.addSubMenu ("BY TYPE", tm);
        m.addSeparator();
        m.addSectionHeader ("BY STYLE   (* = calibrated to measurements)");
    }
    juce::StringArray groups;
    for (auto& st : s) if (juce::String (st.group).isNotEmpty()) groups.addIfNotAlreadyThere (st.group);
    for (auto& gname : groups)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) s.size(); ++i) if (gname == s[(size_t) i].group) sub.addItem (i + 1, label (i));
        const bool fresh = ui::newOn (ctx) && ((gname == "TR-808" && pum::uutta::key ("starts.tr808")) || (gname == "HOUSE" && pum::uutta::key ("starts.house")) || (gname == "MINIMAL" && pum::uutta::key ("starts.minimal")) || ((gname == "KELLO METAL" || gname == "KICK HOLD") && pum::uutta::key ("starts.kello")));
        m.addSubMenu (fresh ? gname + "   [NEW]" : gname, sub);
    }
    juce::Component::SafePointer<PumEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fbar), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& e = *sp;
        if (r == 900001)   // suosikki päälle / pois (nykyisen padin lähtöpiste)
        {
            juce::StringArray f; f.addTokens (e.proc.settingString ("startFavs"), "|", ""); f.removeEmptyStrings();
            const juce::String n = e.proc.padNames[e.ctx.pad];
            if (f.contains (n)) f.removeString (n); else f.add (n);
            e.proc.setSetting ("startFavs", f.joinIntoString ("|"));
            e.ctx.status ((f.contains (n) ? "START FAVORITE ADDED: " : "START FAVORITE REMOVED: ") + n);
            return;
        }
        if (r == 900002) { e.openStartSearch(); return; }
        e.loadStart (r - 1);
    });
}

// v0.39: (siirretty F8-valikosta) lähtöpiste valitulle padille, viimeisimpiin ja soitto
bool PumEditor::startMeasured (int i)
{
    const auto& s = starts();
    if (! juce::isPositiveAndBelow (i, (int) s.size())) return false;
    const auto& st = s[(size_t) i];
    static const char* grp[] = { "TR-808", "PSY (MEASURED)", "ROM 80S", "HARDWARE", "DNB / JUNGLE", "TECHNO HITS", "TRANCE" };
    static const char* nm[] = { "909", "909 B (ROB ROY)", "909 KICK", "909 LONG", "909 SHORT", "909 CLOSED", "909 OPEN", "909 CRASH", "909 RIDE", "707", "808", "808 KICK", "808 SNARE",
                                "808 CLOSED", "808 OPEN", "ACOUSTIC HAT CLOSED", "ACOUSTIC HAT HALF", "ACOUSTIC HAT OPEN", "HOUSE CLAP LATE", "MINIMAL CLAP", "DR-110 CLOSED", "DR-110 OPEN" };
    for (auto* g : grp) if (juce::String (st.group) == g) return true;
    for (auto* n : nm) if (juce::String (st.name) == n) return true;
    return false;
}
void PumEditor::loadStart (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) starts().size())) return;
    const auto& st = starts()[(size_t) i];
    {
        juce::StringArray rc; rc.addTokens (proc.settingString ("startRecent"), "|", ""); rc.removeEmptyStrings();
        rc.removeString (st.name); rc.insert (0, st.name); while (rc.size() > 10) rc.remove (rc.size() - 1);
        proc.setSetting ("startRecent", rc.joinIntoString ("|"));
    }
    const auto L = makeStart (i);
    for (int l = 0; l < kLayers; ++l) writeLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) l], L[(size_t) l]);
    proc.padNames.set (ctx.pad, st.name);
    auto& pp = proc.kit.pad[(size_t) ctx.pad].p;
    if (st.category != catClap) pp[pCategory].store ((float) st.category);
    if (st.choke >= 0) pp[pChoke].store ((float) st.choke);
    if (st.padFx != nullptr)   // MIXER-MODUULI
    {
        float f[kPadFloats]; for (int k = 0; k < kPadFloats; ++k) f[k] = pp[(size_t) k].load();
        st.padFx (f); for (int k = pFxFirst; k <= pFxLast; ++k) pp[(size_t) k].store (f[k]);
    }
    ctx.layer = 0;
    ctx.dataChanged();
    refreshAll();
    ctx.status (juce::String ("LOADED ") + st.name);
    proc.hitFromUi (ctx.pad, 1.0f);
}
void PumEditor::openStartSearch()
{
    if (proc.lite) return;
    if (! startSearch)
    {
        startSearch = std::make_unique<ui::StartSearch> (ctx);
        startSearch->onPick = [this] (int i) { loadStart (i); };
        startSearch->isMeasured = [] (int i) { return startMeasured (i); };
        startSearch->onClose = [this] { startSearch->setVisible (false); grabKeyboardFocus(); };
        addChildComponent (*startSearch);
    }
    startSearch->setBounds (264 + 200, 312, 560, 450);
    startSearch->open();
}

void PumEditor::fkey (int k)
{
    switch (k)
    {
        case 1: showMode (mode == 2 ? 0 : 2); break;
        case 2: randomize(); break;
        case 3:
        {
            const auto files = proc.saveVariations (ctx.pad, 8);
            ctx.status (files.isEmpty() ? juce::String ("SAVE FAILED: check folder (F11)")
                                        : "SAVED " + files.getFirst().getFileName() + " .. " + files.getLast().getFileName());
            refreshAll();
            break;
        }
        case 4:
            if (ctx.hoverIdx >= 0) { ctx.locks[(size_t) ctx.hoverIdx] = ! ctx.locks[(size_t) ctx.hoverIdx]; for (auto& r : rows) r->repaint(); }
            else ctx.status ("LOCK: point the mouse at a parameter");
            break;
        case 5: if (! proc.lite) showMode (mode == 1 || mode == 4 ? 0 : seqPage); break;
        case 6:
            for (int l = 0; l < kLayers; ++l) readLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) l], padClip[(size_t) l]);
            for (int i = 0; i < kPadFloats; ++i) padClipP[(size_t) i] = proc.kit.pad[(size_t) ctx.pad].p[(size_t) i].load();
            padClipName = proc.padNames[ctx.pad];
            hasPadClip = true;
            ctx.status ("COPIED PAD " + juce::String (ctx.pad + 1));
            break;
        case 7:
            if (! hasPadClip) { ctx.status ("NOTHING TO PASTE"); break; }
            for (int l = 0; l < kLayers; ++l) writeLayer (proc.kit.pad[(size_t) ctx.pad].layer[(size_t) l], padClip[(size_t) l]);
            for (int i = 0; i < kPadFloats; ++i) proc.kit.pad[(size_t) ctx.pad].p[(size_t) i].store (padClipP[(size_t) i]);
            proc.padNames.set (ctx.pad, padClipName);
            ctx.dataChanged(); refreshAll();
            ctx.status ("PASTED TO PAD " + juce::String (ctx.pad + 1));
            break;
        case 8: applyStart(); break;
        case 9: if (! proc.lite) { proc.seqPlaying.store (! proc.seqPlaying.load()); showMode (mode); } break;
        case 10:
        {
            if (mode == 1 && ! proc.lite) { saveLoopNow(); break; }   // sekvensserinäkymässä: kuvio luupiksi
            const auto f = proc.saveWav (ctx.pad);
            ctx.status (f.existsAsFile() ? "SAVED " + f.getFileName() : juce::String ("SAVE FAILED: check folder (F11)"));
            refreshAll();
            break;
        }
        case 11: showMode (mode == 3 ? 0 : 3); break;
        case 12: showMode (mode == 6 || mode == 7 ? 0 : mixPage); break;   // MIXER-MODUULI
        default: break;
    }
}

bool PumEditor::keyPressed (const juce::KeyPress& k)
{
    if (padName.hasKeyboardFocus (true) && ! (k.getKeyCode() >= juce::KeyPress::F1Key && k.getKeyCode() <= juce::KeyPress::F12Key)) return false;
    if (k.getKeyCode() == juce::KeyPress::F2Key && k.getModifiers().isShiftDown()) { chooseRandStyle(); return true; }   // TYYLI-MODUULI
    for (int i = 1; i <= 12; ++i)
        if (k.getKeyCode() == juce::KeyPress::F1Key + (i - 1)) { fkey (i); return true; }
    if (k == juce::KeyPress::spaceKey) { proc.hitFromUi (ctx.pad, 1.0f); return true; }
    if (k == juce::KeyPress ('f', juce::ModifierKeys::commandModifier, 0)) { openStartSearch(); return true; }   // v0.39: lähtöpisteiden haku
    // SAMPLER-MODUULI: Ctrl+B = selain, [ ja ] = saman kansion edellinen / seuraava sample
    if (k == juce::KeyPress ('b', juce::ModifierKeys::commandModifier, 0)) { showMode (mode == 5 ? 0 : 5); return true; }
    if ((k.getTextCharacter() == '[' || k.getTextCharacter() == ']') && (int) ctx.get (iGen) == gSample) { samplePanel->stepFile (k.getTextCharacter() == ']' ? 1 : -1); return true; }
    return false;
}

void PumEditor::timerCallback()
{
    // iskujen välähdykset
    for (int p = 0; p < kPads; ++p)
    {
        if (proc.padFlash[(size_t) p].exchange (0.0f) > 0.0f)
        {
            pads.flash[(size_t) p] = 1.0f;
            if (p == ctx.pad) envEd.hitAt = juce::Time::getMillisecondCounterHiRes();   // verhonäytön soittokohta
        }
        else pads.flash[(size_t) p] *= 0.82f;
    }
    pads.repaint();
    // verhonäytön soittokohdan osoitin: päivitys niin kauan kuin isku voi soida (enintään 6 s)
    {
        const bool on = mode == 0 && envEd.hitAt >= 0.0 && envEd.playMs() < 6000.0f;
        if (on || envEd.playing) { envEd.playing = on; envEd.repaint(); if (samplePanel->isVisible()) samplePanel->repaint(); }
    }
    // tila ladattu (DAW) -> päivitä kaikki
    if (proc.dataVersion.load() != shownVersion) { shownVersion = proc.dataVersion.load(); refreshAll(); }
    // sekvensserin askel
    const int st = proc.seqStepUi.load();
    if (st != seq.step) { seq.step = st; seq.kNow = proc.seqKUi.load(); if (mode == 1) seq.repaint(); }
    if (mode == 4) logicView->poll();   // LOGIC-MODUULI
    if (mode == 6) { for (const auto& s : mixSections) if (s.gr >= 0) repaintD (s.r); }   // MIXER-MODUULI: mittarit
    if (mode == 7) mixerView->poll();
    // uusi isku valitulle padille tai muutos -> esikatselu (sama siemen kuin kuultu)
    const uint32_t seed = proc.lastSeed[(size_t) ctx.pad].load();
    const bool settled = juce::Time::getMillisecondCounter() - lastChange > 60;
    if ((dirty && settled) || seed != shownSeed || shownPad != ctx.pad)
    {
        std::vector<float> l, r;
        const int n = proc.renderPreview (ctx.pad, l, r);
        hit.setPreview (std::move (l), std::move (r), n, proc.currentSampleRate());
        shownSeed = seed; shownPad = ctx.pad; dirty = false;
        envEd.repaint(); layers.repaint();
    }
    if (statusText.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime > 5000) { statusText.clear(); repaintD ({ 0, 0, kW, 46 }); }
}

// ---------------------------------------------------------------------------
// SAMPLER-MODUULI: samplepaneeli korvaa verhoeditorin, kun kerros on SAMPLE; äänitiedoston pudotus padille
void PumEditor::updateGenPanels()
{
    if (! samplePanel) return;
    const bool smp = (int) ctx.get (iGen) == gSample;
    const bool sq = mode == 1 && ! proc.lite;   // v0.38: SEQ-sivulla askelpaneeli verhoeditorin / samplepaneelin paikalla
    samplePanel->setVisible (smp && ! sq);
    envEd.setVisible (! smp && ! sq);
    stepPanel.setVisible (sq);
    if (sq) { fillBtn.setToggleState (proc.kit.fill.load(), juce::dontSendNotification); stepPanel.rebuild(); }
    if (smp) samplePanel->repaint();
    if (browser && browser->isVisible()) browser->repaint();
}
bool PumEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (ui::SamplePanel::isAudioFile (f)) return true;
    return false;
}
void PumEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    // padin päälle: sen valittuun kerrokseen, jos se on SAMPLE, muuten ensimmäiseen tyhjään (tai valittuun);
    // muualle: nykyisen padin nykyiseen kerrokseen. Useampi tiedosto täyttää seuraavat padit.
    const auto pr = pads.getBounds();
    x = juce::roundToInt ((float) x / scale()); y = juce::roundToInt ((float) y / scale());   // suunnittelukoordinaatteihin
    int pad = ctx.pad;
    if (pr.contains (x, y))
    {
        const int col = juce::jlimit (0, 3, (x - pr.getX()) * 4 / pr.getWidth()), row = juce::jlimit (0, 3, (y - pr.getY()) * 4 / pr.getHeight());
        pad = row * 4 + col;
    }
    for (auto& f : files)
    {
        if (! ui::SamplePanel::isAudioFile (f) || pad >= kPads) continue;
        int layer = ctx.layer;
        if (pad != ctx.pad || (int) proc.kit.pad[(size_t) pad].layer[(size_t) layer].v[iGen].load() != gSample)
        {
            layer = -1;
            for (int l = 0; l < kLayers && layer < 0; ++l)
                if ((int) proc.kit.pad[(size_t) pad].layer[(size_t) l].v[iGen].load() == gSample) layer = l;
            for (int l = 0; l < kLayers && layer < 0; ++l)
                if ((int) proc.kit.pad[(size_t) pad].layer[(size_t) l].v[iGen].load() == gOff) layer = l;
            if (layer < 0) layer = pad == ctx.pad ? ctx.layer : 0;
        }
        ui::SamplePanel::loadInto (ctx, pad, layer, juce::File (f));
        ctx.pad = pad; ctx.layer = layer;
        ++pad;
    }
    refreshAll();
}

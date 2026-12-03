# Pum sampleriksi – ideat ja suunnitelma

Tavoite: Pum korvaa ADSR Drum Machinen (ja TAL-Drumin) omassa käytössä. Ensimmäinen versio on toteutettu (v0.7.0,
ks. Toteutettu alla); muu on yhä suunnitelmaa.

## Toteutettu (v0.7.0, 2.12.2026)

Ensimmäinen versio: SAMPLE-generaattori samaan kerrosmalliin kuin CLAP, CYMBAL, KICK ja SNARE. Kuuntelukoe tekemättä.

- **Lataus:** LOAD-nappi tai tiedoston pudotus samplepaneeliin tai padille (WAV, AIFF, FLAC, OGG, MP3; enintään 60 s).
  Pudotus padille: padin valittuun kerrokseen, jos se on SAMPLE, muuten ensimmäiseen tyhjään kerrokseen. Useampi
  tiedosto täyttää seuraavat padit. Kerroksen oikean napin valikossa Init sample.
- **Samplepaneeli** (oikea yläkulma verhoeditorin paikalla): aaltomuoto, alku-, loppu- ja jakokohta vedettävissä,
  ZOOM (iskun lähikuva), AUTO SPLIT, LISTEN (molemmat / isku / runko), analyysi: pituus, näytetaajuus, huippu, RMS,
  **perussävel nuottina** (YIN, esim. `A1 +2c (55.1 Hz)`) ja transientin loppu.
- **SAMPLE:** alku, loppu, häivytykset, takaperin, normalisointi.
- **PITCH:** sävel ja sentit (Hermite-interpolointi; sinc on yhä suunnitelmaa), sävelverho (määrä, aika).
- **AMP:** attack, hold, decay (0 = soi loppuun), käyrä, velocity.
- **SPLIT (iskun ja rungon jako, ajan mukaan):** jakokohta, ristihäivytys, iskun ja rungon tasot, iskun sävel rungosta
  riippumatta, iskun ajoitus (+ = isku myöhemmin, - = runko myöhemmin), kuuntelu erikseen. Samoilla asetuksilla tulos
  on täsmälleen alkuperäinen sample (testattu). Taajuusjako ja osien omat ketjut ovat yhä suunnitelmaa.
- **FILTER:** LP / HP / BP, resonanssi, verho (oktaavit, aika), velocity.
- **DRIVE:** soft, hard clip, fold. **LO-FI:** bitit ja näytetaajuus.
- **Tallennus:** kerros tallentaa samplen tunnisteen; kitin tilaan tallentuvat tiedostopolut (`SAMPLES`), ja samplet
  luetaan uudelleen latauksessa. Puuttuva tiedosto: kerros on hiljaa ja paneeli näyttää polun. Upotus on suunnitelmaa.
- Synteesi ja samplet samassa padissa toimivat sellaisenaan (esim. sample-runko + KICKin klikki toisessa kerroksessa).

**Moduulin rajat** (erotettavissa omaksi pluginikseen):

| Tiedosto | Sisältö |
|---|---|
| `lib/kirjasto/include/Sampler.h` | ääni (`ksamp::Voice`) ja analyysi (`ksamp::analyze`), ei JUCEa; testit kirjaston `tests/sampler_test.cpp` |
| `Source/SampleParams.h` | parametrien indeksit (kerroksen taulukossa 384–417) ja rivit |
| `Source/SampleGen.h` | samplepankki (`SampleBank`), parametrimuunnos, ääni (`SampleVoice`), ei JUCEa |
| `Source/SampleView.h/.cpp` | samplepaneeli ja lataus |

Muualla viittaukset on merkitty kommentilla `SAMPLER-MODUULI`: `Layout.h` (indeksit, rivit, generaattori; kerroksen
taulukko kasvoi 384 → 448), `Engine.h` (äänet, pankki), `PluginProcessor.h/.cpp` (pankki, tiedoston luku, tallennus),
`PluginEditor.h/.cpp` (paneeli, sarakkeet, valikko, pudotus padille), `CMakeLists.txt`, `tests/RenderTest.cpp`.

**Selain (v0.8.0):** Ctrl+B tai samplepaneelin BROWSE. Paikat (vakiokansiot, levyt, omat suosikit asetuksissa
`browserPlaces`), kansiot ja äänitiedostot luonnollisessa järjestyksessä, valinta lataa ja soittaa padin (AUTO PLAY),
nuolet selaavat, Enter / tuplaklikkaus avaa kansion, Backspace ylös, Esc sulkee. Viimeisin kansio muistetaan
(`browserDir`). Selaus vaihtaa vain samplen (`loadSampleKeep`), joten kerroksen säätimet säilyvät. Samplepaneelin
**< >** (ja [ ]) vaihtavat saman kansion seuraavaan tai edelliseen. Pankista vapautetaan sample, jota mikään kerros ei
enää käytä (`releaseIfUnused`, 60 s viive soivia ääniä varten). Selain on `SampleView.h/.cpp`:ssä (SAMPLER-MODUULI).
Ei vielä: esikuuntelu ilman latausta, tiedoston veto selaimesta padille, haku, tagit.

Seuraavat askeleet suunnitelman vaiheista: kerroksen ketju (EQ, kompressori, clipperi, transienttimuokkain), osien omat
ketjut ja taajuusjako, padin yhteinen verho, velocity-kerrokset ja round robin, upotus, sinc-interpolointi, sävel
ilman pituuden muutosta, jäädytys.

### Päivitys v0.9.0

- **Analyysi:** sävelen seuranta (loppusävel `rootHz`, alkusävel `startHz`, liuku `glide`), sävelkorkeisuus
  (`tonal`) ja `splitFound` (isku + runko). Kohinaäänillä AUTO SPLIT kytkee jaon pois. Mittaukset 331 iskulla:
  docs/SAMPLEPAKETIT.md.
- **LO-FI-konehahmot:** paneelin LO-FI-nappi asettaa RATE- ja BITS-palkit mitatun koneen mukaan.
- Interpoloinnin laatukytkin (HQ / NORMAL / VINTAGE): toteutettu v0.10.0:ssa.

### Päivitys v0.10.0 (3.12.2026)

- **Iskun ja rungon ketjut** (HIT CHAIN, BODY CHAIN): EQ (low shelf, peak + Q, high shelf) -> kompressori (threshold,
  ratio, attack, release, makeup; stereolinkki, 6 dB:n pehmeä polvi) -> clipperi (ajo dB, katto 0 dBFS). Vain jaon
  ollessa päällä; neutraali ketju ohitetaan. Ketju on ennen amp-verhoa, joten se käsittelee osaa kuin omaa samplea.
- **Taajuusjako** (MODE: FREQ, CROSSOVER): LR4, ylä = isku, ala = runko, summa tasainen. HIT TUNE ja HIT OFFSET
  koskevat vain TIME-jakoa. Molemmat yhtä aikaa (aika + taajuus) on yhä suunnitelmaa.
- **Laatukytkin** (PITCH > QUALITY): NORMAL (Hermite), HQ (Kaiser-ikkunoitu sinc 32 näytettä, rajataajuus
  min(1, 1/nopeus), suodatus 3 oktaaviin ylös asti), VINTAGE (näytteen toisto). HQ maksaa noin 6x NORMALin sävel 0:lla
  ja enemmän ylös viritettäessä (mittaus: noin 80 stereoääntä jaon kanssa reaaliajassa sävel 0:lla, noin 11 +36:lla),
  rummuille riittävä. Toteutus kirjaston `Sampler.h`:ssa (`ksamp::PartChain`, `ksamp::Crossover`, `ksamp::SincTable`).
- Indeksit 448–476 (`SampleIdx2` SampleParams.h:ssa), kerroksen taulukko 448 -> 512. Vanha kitti saa oletukset.

Seuraavaksi: upotus (samplet kitin sisään), velocity-kerrokset ja round robin, padin yhteinen verho ja ketju,
aika- ja taajuusjako yhtä aikaa, GR-mittari ketjuihin.

## Kevyt sampleriversio (käyttäjä, 3.12.2026)

Pumista tehdään myös **kevyempi, pelkkä sampleriversio** silloin, kun halutaan välttää liikaa monimutkaisuutta.

**Toteutettu v0.13.0:ssa** (Pum Sampler, CMake-kohde `PumSampler`, `PUM_LITE=1`, ajossa `PumProcessor::lite`):
vain SAMPLE-generaattori (GENERATOR: OFF / SAMPLE / FULL PUM), kaikki efektit ja mikseri (F12 MIX), ei sekvenssereitä
(STEP, LOGIC, MIDI-paikat; käyttäjä 3.12.2026: ei ainakaan aluksi), F8 =
tyhjä SAMPLE-kerros, tyhjät padit alussa. Täyden Pumin synteesikerrokset soivat ja säilyvät koskemattomina (valittu
vaihtoehto avoimeen kysymykseen). Täyden Pumin kitin sekvenssikuviot säilyvät kitissä mutta eivät soi. Samplet
upotetaan kittiin. Testattu molempiin suuntiin (RenderTest).

Vaatimukset:
- **Kitit yhteensopivia:** kevyellä versiolla tallennetut kitit pitää saada auki täysversiolla. Tämä on pakollinen.
- Sama tilamuoto (XML: `PAD`, `LAYER` ja kerroksen arvotaulukko, `SAMPLES`), samat indeksit ja samat oletukset, joten
  täysversio avaa kevyen kitin sellaisenaan. Kevyt versio ei saa koskaan keksiä omia indeksejä tai tilan osia.

Ehdotus toteutukseksi (ei vielä päätetty):
- Sama koodipohja, oma CMake-kohde (esim. `PumSampler`, käännösvalitsin `PUM_LITE`), eri pluginin tunniste, jotta
  molemmat voivat olla asennettuina yhtä aikaa. SAMPLER-MODUULIn rajat (`SampleGen.h`, `SampleParams.h`,
  `SampleView`, kirjaston `Sampler.h`) ovat jo valmiina tähän.
- Kevyessä versiossa vain SAMPLE-generaattori: ei synteesigeneraattoreita, sekvensseriä, logiikkaa eikä tyylejä.
  Näkyvissä padit, kerrokset, samplepaneeli, selain ja samplerin rivit.
- **Toiseen suuntaan** (täysversion kitti kevyessä): synteesikerrosten tiedot säilytetään koskemattomina, jotta kitti
  ei rikkoudu tallennettaessa uudelleen. Avoin kysymys: soitetaanko ne (moottori on sama kirjasto) mutta näytetään
  lukittuina, vai ovatko ne hiljaa merkinnällä "vaatii täyden Pumin"?
- Testi: kevyellä tallennettu tila avataan täysversiolla ja soi samoin (RenderTest), ja täysversion kitti kulkee
  kevyen kautta muuttumattomana.

## Käyttäjän tarpeet (2.12.2026)

- Tärkeintä: **samplejen hienosäätö mahdollisimman syvälle**. Monipuoliset verhot ja efektit, EQ, kompressori.
- Genret: konemusiikki (goa, psy, trance, techno, chip, peli- ja ambient-musiikki).
- Kitit rakennetaan itse sampleista. Valmiita kittejä ei käytetä.
- Sekvensseri vain, jos siinä on ominaisuuksia, joita DAW ei tarjoa. Nykyinen sekvensseri on testausta varten.

## Painotukset (käyttäjä, 2.12.2026)

Käyttäjä ei omista ADSR Drum Machinea, vaan on harkinnut sen ostamista: sen ominaisuuksista houkuttavat
**iskun ja rungon jako**, **hienosäätö yleensä** ja **efektit** padin vieressä, eikä se ole **paisunut kuten Battery**.
Musiikin teko on vanha harrastus, jota käyttäjä on herättelemässä henkiin.

Periaatteet, jotka seuraavat tästä:
- **Yksi näkymä padille**: sample, jako, verhot ja ketju samassa ruudussa. Ei sisäkkäisiä ikkunoita eikä
  välilehtiviidakkoa.
- **Kiinteä, järkevä ketju oletuksena** (lo-fi → suodin → särö → EQ → kompressori → clipperi), moduulit päälle ja
  pois yhdellä napilla. Järjestyksen vaihto on lisäominaisuus, ei pakko.
- **Ei kirjastoa, ei kauppaa, ei kitti-selainta** valmiskiteille. Vain kevyt tiedostoselain samplejen hakuun.
- **Jokaisella säätimellä tehtävä.** Jos jotain ei käytetä kitin rakentamisessa, se jää pois.
- Syvyys tulee **tarkkuudesta** (millisekunnit, näytteet, desibelit, käyrät, mittarit), ei säädinten määrästä.

## Vertailukohdat (lyhyesti)

- **TAL-Drum**: 64 padia, 8 kerrosta per pad, AHDSR + 2 mod-AHDSR + spline + LFO per kerros, mod-matriisi,
  lo-fi, pilkkominen, round robin. Heikkoudet: vähän efektejä, ei sekvensseriä, jokaisella kerroksella oma
  verho (käyttäjät toivovat yhteistä verhoa kerrosten jälkeen).
- **ADSR Drum Machine**: 16 padia, iskun ja rungon jako omilla efektiketjuillaan, 3-vaiheinen verho, efektit,
  sendit, väylät, sekvensseri (rullat, satunnaistus, raitakohtainen resoluutio). Heikkoudet: yksinkertainen
  verho, vain 16 padia, hidas kehitys.

Pumin etu: synteesi ja samplet samassa padissa (esim. sample-runko + synteettinen klikki tai sub-häntä).

## Rakenne

Uusi generaattori **SAMPLE** samaan kerrosmalliin kuin CLAP, CYMBAL ja KICK. Padissa 4 kerrosta, joista mikä
tahansa voi olla sample tai synteesi.

Signaalitie:

```
kerros: sample -> [isku / runko -jako] -> kerroksen ketju (6 paikkaa)
pad:    kerrokset summattuna -> padin yhteinen verho -> padin ketju -> sendit A/B -> väylä 1-4
master: väylät -> master-ketju -> lopun kompressori/limitteri -> turvaketju
```

- **Kerroksen ketju**: 6 paikkaa, järjestys vaihdettavissa (vedä). Moduulit alla.
- **Padin yhteinen verho**: kerrokset liimautuvat yhteen (TAL-käyttäjien toive).
- **Väylät**: esim. kaikki hatit yhteen kompressoriin. **Sisäinen sivuketju**: mikä tahansa pad voi duckata väylää
  (kick duckaa bassorumpujen rumblea, perkussioita tai kaikua).

## Samplen käsittely

- Ei-tuhoava alku, loppu, häivytykset. Alun **haku nollakohtaan** ja **transientin kohdalle** (napsut pois).
- Takaperin, normalisointi, DC-poisto, polariteetin kääntö.
- **Sävel**: puolisävelet ja sentit, laadukas sinc-uudelleennäytteistys. **Sävel ilman pituuden muutosta**
  (lyhyille rummuille WSOLA- tai rakeinen venytys): kickin viritys sävellajiin ilman että se lyhenee.
- **Sävelen tunnistus**: näytetään kuten KICKin TUNE (`F#1 46.2 Hz`), ja **koko kitin viritys** yhdellä säätimellä.
- **Iskun ja rungon jako** (pääominaisuus): ajan mukaan (iskuikkuna ms, ristihäivytyksen pituus ja käyrä)
  **tai** taajuuden mukaan (jakotaajuus, Linkwitz-Riley niin, että summa on tasainen) **tai molemmat**.
  Molemmilla osilla oma ketju ja oma taso, sävel ja pan. Jakokohta näkyy aaltomuodossa ja sitä vedetään hiirellä;
  automaattinen ehdotus transientin lopusta. **Kuuntele vain isku / vain runko** -napit.
  **Iskun vaihto**: samplen oma isku pois, tilalle KICKin TICK, PULSE tai NOISE, tai toisen samplen isku.
  Iskulle oma **ajoitus** (OFFSET kuten KICKissä) ja **sävel ilman rungon muutosta**.
- **Kerrosten kohdistus**: automaattinen transienttien kohdistus, viive näytteinä, **vaiheen kierto**
  (allpass) ja polariteetti. Kick-kerrostuksen ja kick + basso -yhdistelmän yleisin ongelma on vaihe.
- **Tasojen sovitus**: kerrokset ja padit samalle huippu- tai LUFS-tasolle.
- **Analyysi**: pituus, huippu, RMS, LUFS, perussävel, DC; spektri ja aaltomuoto (HitView on jo olemassa).

## Verhot

- **Amp**: AHDSR, jokaisella vaiheella oma käyrä, **tai** piirrettävä monipisteverho (EnvEditor on jo olemassa).
- **Pitch-, suodin-, drive- ja pan-verhot**, piirrettävinä.
- Pituudet millisekunteina **tai kuudestoistaosina tempon mukaan** (kuten KICKin decay).
- Velocity skaalaa verhon määrää ja aikaa.
- **Transienttimuokkain**: attack ja sustain erikseen, verhoa seuraava (ei kynnystä).
- **Mod-lähteet**: verhot, LFO (tempoon), satunnainen joka iskulle, velocity, round robin -indeksi. Pieni
  mod-matriisi (8 riviä) riittää.

## Efektimoduulit (kerroksen, padin, väylän ja masterin ketjuihin)

- **EQ**: 6 kaistaa (HP/LP 12–48 dB/okt, hylly, kello), spektri taustalla, **dynaaminen kaista**
  (vain kun ylittää kynnyksen), **resonanssien etsijä** (löytää soivat piikit ja ehdottaa notchia).
- **Kompressori**: kynnys, suhde, polvi, attack, release, **parallel mix**, sivuketjun HP, tyypit
  (VCA puhdas, opto hidas, FET nopea ja värikäs). GR-mittari.
- **Clipperi**: soft ja hard, 4× ylinäytteistetty. Psy- ja techno-kickeissä usein tärkein moduuli.
- **Särö**: tape, tube, diodi, fold, rectifier; ennen tai jälkeen suotimen; tilt ennen ja jälkeen.
- **Lo-fi**: näytetaajuus ja bitit, **SP-1200-, MPC60- ja S950-tyyppiset** värit (kirjaston Crush pohjaksi).
- **Suodin**: SVF, ladder, comb, formantti; verho ja velocity.
- **Tila**: leveys, Haas, **mono alle X Hz** (kick ja basso mono), pieni huone (kirjaston SmallRoom).
- **Sendit**: A = delay (tempoon, ping-pong, suodin palautteessa; goa-perkussiot), B = kaiku.

## Omat efektit (kirjasto)

Ketjun paikkaan voi valita minkä tahansa kirjaston efektin. Ne ovat jo olemassa, joten työ on lähinnä
kytkentää ja säädinten esittämistä:
- **Spektri** (`Spectral.h`): Pakkaus (huono MP3), Elama (Game of Life -portti), Varjo (äänen negatiivi),
  Kuiskaaja, Spektrimorph (kaksi kerrosta toisiinsa: vokooderi, ristiin, morph).
- **Delayt ja kaiut** (`Delays.h`, `Reverbs.h`): mm. Aikakone, Ilmakehä, spektrin jäädyttävä delay, Musta aukko.
- **Oudot** (`Oudot.h`): Hajoava silmukka, Muotoilija (piirrettävä waveshaper), Pakkovire, Kiertorata.
- **Radio, resonaattorit, klassikkosuotimet, West Coast -palikat.**
- Spektriefekteillä on viivettä (ikkunan pituus). Viive korvataan kerroksen sisällä, jotta isku pysyy kohdallaan.

## Jäädytys (spektrin pysäytys samplessa)

- **FREEZE-tila**: valitse kohta samplesta, ja siitä tulee loputtomasti soiva ääni (STFT, vaihe satunnaistettu
  tai etenevä). Amp-verho päättää pituuden. Rumpu-iskusta drooni tai pad.
- **Hännän jatko**: samplen loppu jäädytetään ja häivytetään pehmeästi, eli lyhyestä symbaalista, virvelistä
  tai FX:stä saa pidemmän ilman kaikua. Jäätymiskohta liukuu hitaasti eteenpäin, jolloin häntä elää.
- **Jäädytyksen säätimet**: kohta, liuku, leveys (montako ikkunaa sekoitetaan), kirkkauden kallistus ajan myötä,
  sävelsiirto ja "harvennus" (vain voimakkaimmat binit = metallisempi).

## FX-samplet kiinteällä sävelellä

- **Avaintila OFF**: sample soi aina omalla sävelellään, vaikka sen laukaisisi miltä nuotilta tahansa
  (nousijat, iskut, hälyt). Yksi kertaviritys kappaleen sävellajiin.
- **Pituus tempoon**: venytys 1/4, 1/2, 1, 2, 4 tai 8 tahtiin sävelen muuttumatta (nousija osuu tahdin vaihtoon).
- **Alku tahtiin**: laukaisu odottaa seuraavaa tahtia tai iskua (valinnainen).
- **Takaperin + esikaiku** (reverse reverb): goa-, trance- ja FX-käytön perustyökalu.
- Vastakohdaksi **kromaattinen tila**: sample soi koskettimilta sävelinä, mono ja liuku (808-basso, toomit,
  viritetyt perkussiot).

## Muita ideoita (Clauden ehdotuksia, 2.12.2026)

- **Uudelleensamplaus padissa**: padin tai kerroksen lopputulos (ketjuineen) uudeksi sampleksi samaan tai toiseen
  kerrokseen, ja siitä eteenpäin. Myös äänitys sivuketjusta (kuten TAL-Drum).
- **Vedä ääni DAWiin**: padin renderöity WAV vedetään suoraan DAWin raidalle.
- **Vertailunäyte**: lataa referenssi (esim. kaupallinen kick), tasot sovitetaan automaattisesti, A/B-kuuntelu ja
  spektrit päällekkäin. **EQ-sovitus** referenssiin yhdellä napilla (sama tapa, jolla 909-symbaalit kalibroitiin).
- **Ketjun presetit**: tallenna "psy-kickin ketju" tai "hattien väylä" ja käytä toisella padilla.
  Padikohtaiset tilannekuvat (snapshotit).
- **Sivuketjun lähtö**: kickin osuma omaan lähtöönsä (tai MIDI-lähtöön), jolla DAW:ssa duckataan basso.
- **Mono-yhteensopivuus ja vaihemittari** kerrostetuille kickeille; korrelaatiomittari padille.
- **Kitin makrot**: muutama yhteinen säädin koko kitille (kaikki decayt, kaikki kirkkaus, kitin viritys).
- **Gated reverb** (80-luvun clap ja virveli) ja **tempoon synkatut delayt** sendeissä.
- **Velocity-käyrä padikohtaisesti** ja **choke häivytysajalla** (ei pelkkä katkaisu).

## Kitin rakentaminen

- Selain: esikuuntelu **ketjun läpi** ja tempoon, suosikit, tagit, vedä ja pudota padille tai kerrokselle.
- Velocity-kerrokset ja round robin (cycle, random), **mikrovaihtelu** joka iskulle (sävel, suodin, alkukohta).
- **A/B-vertailu ja undo padikohtaisesti.**
- Tallennus: polut samplejen kansioon + **valinnainen upotus** (kitti siirrettävissä yhtenä tiedostona).
- Vienti: pad tai koko kitti WAVeiksi ketjun kanssa (F10 laajennettuna), kitti kansioksi.
- 16 tai 32 padia näkyvissä; multi-outit DAWiin (16 stereo).

## Sekvensseri (myöhempiin versioihin; vain sitä mikä on DAWissa vaikeaa)

- **Askelkohtaiset parametrilukot** (Elektronin p-lockit): sävel, decay, suodin, isku per askel.
- **Ehdot ja todennäköisyys**: 1:2, 3:4, fill, ensimmäinen kerta.
- **Rullat ja ratchetit** käyristä (kiihtyvä, hidastuva), **mikroajoitus**.
- **Raitakohtainen pituus** (polymetria) ja resoluutio.
- **Vienti DAWiin MIDInä** vetämällä (parametrilukot CC:ksi).
- **Samplen alkukohta askeleittain** (pilkkominen sekvensserissä), **909-tyyppinen accent**, euklidiset raidat.

## Vaiheet (ehdotus)

1. SAMPLE-generaattori: lataus, alku/loppu/häivytykset, sävel, amp-verho, suodin. Kerros kerrallaan.
2. Kerroksen ketju: EQ, kompressori, clipperi, särö, lo-fi, transienttimuokkain.
3. Iskun ja rungon jako, kerrosten kohdistus ja vaihe, tasojen sovitus, analyysi.
4. Padin yhteinen verho ja ketju, sendit, väylät, sisäinen sivuketju, multi-outit.
5. Selain, velocity-kerrokset, round robin, mikrovaihtelu, A/B ja undo, kitin tallennus ja vienti.
6. Sävel ilman pituuden muutosta, resonanssien etsijä, dynaaminen EQ.
7. Omat efektit ketjuun (kirjasto), jäädytys, FX-tila ja kromaattinen tila, uudelleensamplaus.
8. (Myöhemmin) sekvensserin parametrilukot, ehdot, rullat, polymetria, MIDI-vienti.

## Renoise (2.12.2026)

Käyttäjä hankkii Renoisen ja siirtyy pääosin siihen (trackerit tuttuja 90-luvulta). Vaikutukset suunnitelmaan:
- Renoisessa on jo syvä sampleri: näppäinalueet, velocity-kerrokset, modulaatiosarjat (verhot, LFO:t),
  instrumenttikohtaiset efektiketjut, pilkkominen ja multi-outit. **Sitä ei kannata rakentaa uudelleen Pumiin.**
- **Sekvensseri jää pois Pumista**: tracker on sekvensseri. Parametrilukot, rullat ja todennäköisyys ovat Renoisessa
  jo efektikomentoina.
- Pumin samplerin arvo on siinä, mitä Renoisessa ei ole: **iskun ja rungon jako**, **samplet ja synteesi samassa
  padissa**, **jäädytys ja hännän jatko**, **kirjaston efektit**, **vertailunäyte ja EQ-sovitus**.
- Vaihtoehto (ehkä parempi): tehdään nämä **erillisinä VST3-efekteinä** Renoisen instrumenttiketjuihin
  (ks. kirjaston IDEAT.md). Silloin Pum pysyy rumpusyntikkana ja Renoise hoitaa samplet.
- **Makrot Renoisen automaatiolle**: padien äänet ovat dataa eivätkä DAW-parametreja, joten Renoisen
  pattern-komennot eivät näe niitä. Muutama automatisoitava makro riittää (esim. padikohtaiset TUNE, DECAY, TONE
  tai MIDI CC). Käyttäjä: kaikkia parametreja ei missään nimessä tarvitse säätää DAWista.
- Pumin Renoise-käyttöön: multi-outit, nuottien nimet isännälle, kevyt CPU, F10:n WAVit suoraan Renoisen
  instrumentiksi (kansio, jonka Renoisen selain löytää).
- Aikataulu: kotistudion valmistumiseen (noin joulukuu 2026) asti aika käytetään työkalujen tekemiseen, sen jälkeen
  musiikkiin. ADSR Drum Machinen 30 päivän täysi kokeilu kertoo halvalla, mitä samplerilta kaipaa.

## Ehdotettu järjestys ennen studion valmistumista (2.12.2026, ei vielä päätetty)

Jokainen osa on hyödyllinen heti Renoisessa:

1. **Rumpuketju-efekti (VST3, effects-repo)**: iskun ja rungon jako (aika ja/tai taajuus), kummallekin oma EQ,
   kompressori, clipperi ja särö. Toimii minkä tahansa rumpusamplen päällä Renoisen instrumenttiketjussa, eli
   ADSR Drum Machinen tärkein ominaisuus kaikkialle. Nopein, koska efektirunko on valmis.
2. **Spektripaketti (VST3)**: jäädytys ja hännän jatko sekä kirjaston spektriefektit vaihdettavina algoritmeina
   (kuten Viive ja Kaiku).
3. **Pumin viimeistely Renoiseen**: multi-outit, nuottien nimet isännälle, 909-nuppien asennot ja symbaalien
   virityskorjaus (kun kuuntelutestin tulos tulee).
4. **Vertailu ja EQ-sovitus (VST3)**: referenssi sivuketjuun, tasojen sovitus, EQ-sovitus yhdellä napilla.

Tällä järjestyksellä Pumin sampleri jää tarpeettomaksi tai hyvin myöhäiseksi: rumpuketju ja Renoisen oma sampleri
kattavat sen yhdessä.

## Avoimet kysymykset

- FX-samplet: pituuden lukitus tahteihin (venytys, pieni laatukompromissi) vai pelkkä laukaisu tahtiin?

- Montako padia oikeasti tarvitaan (16 / 32 / 64)?
- Kiinteä ketjujärjestys vai vapaa järjestys? (vapaa on joustavampi, kiinteä nopeampi käyttää)
- Upotetaanko samplet kittiin oletuksena?
- Tarvitaanko multi-outeja, vai riittääkö pluginin oma mikseri? (Molemmat tehty: mikseri v0.11.0, multi-outit v0.12.0.)


## Kevyen version linja (käyttäjä 3.12.2026)

Pum Sampler / Lite tehdään **tuottavuus edellä**, toisin kuin täysversio (joka on kokeilualusta). Ennen kuin siihen
lisätään ominaisuus, harkitaan, käyttääkö käyttäjä sitä oikeasti työssään. Täysversion ominaisuus ei ole peruste.

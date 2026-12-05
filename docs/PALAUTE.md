# Testauspalaute ja ideat (käyttäjä)

Käyttäjän testatessa keräämä lista. **Ei toteuteta ennen kuin käyttäjä antaa luvan** (bugit saa korjata heti, mutta
nekin kirjataan tähän). Kun kohta tehdään, merkitään versio perään.

## 4.12.2026

1. **Sekvensseri (F5): padin nimen klikkaus vasemmalla aktivoi rumpuäänen.** Nyt nimipalkki ei reagoi mitenkään
   (`SeqView::mouseDown` käsittelee vain ruudukon). Tarkennus: klikkaus **vain soittaa äänen** kuultavaksi
   (ei vaihda valittua padia). **Tehty v0.23.0.**
2. **Sekvensseri: joka neljäs sarake korostettuna** (tai tahtilajin mukaan). Nyt korostus on vain sarakenumeron
   kirkkaus ja tyhjän askeleen pisteen sävy, joka hukkuu. Ehdotus: iskun alkavien sarakkeiden tausta hieman
   vaaleampi (kuten trackereissa joka 4. rivi), tahdin alku vielä selvemmin. Tahtilaji: nyt kiinteä 4/4 ja 16-osat;
   ryhmäkoko (3, 4, 6 ...) voisi olla oma asetuksensa, esim. 3 = kolmimuunteinen tai 12/8-tuntuma.
   **Tehty v0.23.0:** iskujen sarakkeet vaaleampia, tahdin alku selvemmin, GROUP 2..8 (vain näyttö, tallentuu kittiin).
3. **Mikseriin perinteinen mikserinäkymä:** kaikkien 16 padin (ja paluuväylien ja masterin) tasot rinnakkain
   pystyfadereina, mieluiten myös pan, mute / solo ja tasomittari kanavaa kohden. Nyt F12 näyttää vain valitun padin
   ketjun ja padin tason pitää säätää padikohtaisesti. Huom: mute / solo on jo SUUNNITELMA.md:ssä "ei vielä" -listalla,
   ja padikohtaisia tasomittareita ei vielä ole (moottori mittaa vain kompressorien vaimennuksen).
   **Tehty v0.23.0:** F12:n välilehti **MIXER** (CHAIN = entinen näkymä). 16 padia, REV, DLY ja master: pikasäätimet,
   FX-ledit (klikkaus = padin ketju ohi), sendit, pan, fader, huippumittari (peak hold), GR-ledi, MUTE / SOLO,
   lähtö ja choke. Masterissa stereomittari, CLIP-ledi, FX ON / BYP ja vaimennukset (COMP, MB L / M / H, LIM).
   Mute / solo: 5 ms:n häivytys; yksittäisen äänen WAV ja esikatselu eivät välitä niistä, SAVE LOOP noudattaa.
   Fader = padin LEVEL (iskuhetkellä).
4. **Kompressoreihin indikaattori, mitä ne tekevät ja milloin aktivoituvat:** vaimennusmittari (GR) palkkina tai
   LEDinä. Nyt vaimennus näkyy vain tekstinä "GR -x.x" osion otsikossa ja vain kun se on yli 0,05 dB, joten sen ohittaa
   helposti. Koskee padin kompressoria, masterin kompressoria ja monikaistaa (3 kaistaa). Moottori mittaa nämä jo
   (`grPad`, `grMaster`, `grMb`), joten kyse on lähinnä näytöstä. Hyvä lisä: threshold-viiva tulotasomittarin päällä,
   jolloin näkee, milloin signaali ylittää kynnyksen.
   **Tehty v0.23.0:** CHAIN-sivun osioiden otsikoissa palkki (0 .. -12 dB), ledi ja lukema; monikaistalla 3 palkkia.
   Mikserinäkymässä CMP-ledi ja masterin vaimennuspalkit (myös limitteri). Threshold-viiva tulotason päällä: **tehty v0.24.0** (CHAIN-sivun COMP- ja MASTER COMP -otsikoiden alla tulotaso ja kynnys).
5. **Hatin / symbaalin VCA-käyrä näyttää EXP:n suorana ja LINEARin kaarevana** (F7-näkymän käyrä). Tutkittu 4.12.:
   ääni on oikein (moottori: EXP = eksponentti, LINEAR = suora amplitudi), mutta käyrä piirretään **desibeliasteikolla**
   (0 … -60 dB), jolla eksponentti on suora viiva ja lineaarinen amplitudi kaari, joka pysyy ylhäällä ja romahtaa
   lopussa. Matemaattisesti oikein, käytännössä harhaanjohtava, koska valinnan nimet viittaavat amplitudin muotoon.
   Korjausvaihtoehdot: (a) piirretään amplitudi lineaarisella asteikolla (käyrä näyttää nimensä mukaiselta),
   (b) molemmat: amplitudi kiinteänä ja dB katkoviivana, (c) nimet vaihdetaan kuvaamaan kuulokuvaa. Ehdotus: (b).
   Sama tarkistettava muista verhonäytöistä. DECAY CURVE (v0.22) ei näkynyt käyrässä lainkaan, eikä hattinäkymä päivittynyt säätäessä: **bugi korjattu v0.22.1**
   (käyrä piirretään samalla kaavalla kuin moottori). **v0.23.0: (b) tehty:** amplitudi kiinteänä, dB katkoviivana. Kickin ja virvelin
   näytöt jäävät dB-asteikolle: niissä ei ole LIN / EXP -valintaa, joten nimet eivät johda harhaan.
6. **Mikserinäkymään (kohta 3) pikasäätimet äänelle:** jokaisen kanavan liuskassa 2–5 tärkeintä äänen parametria
   (esim. TUNE, TILT, DECAY), joilla ääntä voi viilata suoraan mikseristä menemättä padin editoriin, sekä pääsy padin
   täyteen editoriin (esim. klikkaus kanavan nimeen). Parametrit valitaan generaattorikohtaisesti, esim.:
   kick TUNE, DECAY, PITCH; virveli TUNE, SNAP, WIRE DECAY; hatti TUNE, DECAY, TONE / TILT; taputus BODY, TAIL;
   sampleri PITCH, START, DECAY. Määrä 2–5 generaattorin mukaan. **Päätös: aluksi kiinteät.** Myöhemmin (kun
   käyttäjä on käyttänyt Pumia enemmän) mahdollisesti pari omaa valittavaa paikkaa, esim. oikea klikkaus
   parametriin -> "näytä mikserissä". Se on myöhemmän toteutuksen asia.
   **Tehty v0.23.0 (kiinteät):** taputus TONE, TILT, BODY, TAIL, T LEN; hatti TUNE, DECAY, TONE, TILT; kick TUNE,
   DECAY, PITCH, CLICK; virveli TUNE, SNAP, WIRES, W DEC; sampleri PITCH, START, DECAY; perc TUNE, DECAY, TONE.
   Padin ensimmäinen käytössä oleva kerros. Paluuväylät: REV TYPE / SIZE / DECAY / TONE, DLY TIME / FDBK / TONE / MODE;
   master: kompressorin THR ja RATIO, LIMIT. Nimen tuplaklikkaus avaa padin editorin.
7. **Verhonäyttöihin soittokohdan osoitin:** kun valittu padi soi, verhokäyrän (F7) päällä liikkuu pystyviiva tai
   piste, joka näyttää, missä kohtaa verhoa ääni on menossa (kuten monissa syntikoissa). Toteutusvihje: äänisäie
   merkitsee jo iskut (`padFlash`); lisäksi tarvitaan iskun aikaleima padikohtaisesti, ja editori piirtää viivan
   kohtaan "aika iskusta" (30 Hz:n ajastin riittää). Päällekkäisillä iskuilla näytetään uusin. Koskee kaikkia
   verhonäyttöjä (kickin sävel- ja tasoverho, virveli, taputuksen purskeet, hatin VCA, samplerin verho).
   **Tehty v0.23.0:** taputus (BURST: viimeisin alkanut purske, TAIL, FILTER), hatti / symbaali, kick, virveli.
   Aika mitataan editorissa iskun havaitsemisesta (viive enintään lohko + 33 ms). **v0.24.0:** perc (jokainen moodi
   kutistuu omaa vaimenemistaan, ääriviiva = isku) ja sampleri (pystyviiva aaltomuodossa, TUNE ja FINE huomioitu).
8. **Taputukseen helppo sävynsäätö (TILT):** käyttäjä ei löytänyt sellaista. Nykytila 4.12.: lähin on FILTER-osion
   **TONE** (siirtää koko ketjua oktaaveina: kämmen, runko, suotimet, häntä) sekä LP FREQ. Taputuksen ainoa "TILT"
   on BURSTS-osion **LEVEL TILT**, joka ei ole sävyn vaan purskeiden tasojen kallistus, eli nimi johtaa harhaan.
   Ehdotus: (a) oikea spektrikallistus TILT (kuten hatissa: kirkkaampi / tummempi yhdellä nupilla, esim. ±6 dB
   1,5 kHz:n ympäri), (b) TONE ja TILT näkyvälle paikalle (osion alkuun tai omaksi pikasäädöksi, ks. kohta 6),
   (c) LEVEL TILT -> esim. BURST DYNAMICS, jotta sitä ei sekoita sävyyn. Tarkistettava sama muista generaattoreista:
   onko jokaisella yksi selvä sävynsäätö.
   **Tehty v0.23.0:** FILTER-osion alkuun TONE ja uusi **TILT** (±12 dB, 1,5 kHz:n ympäri; 0 = vanha ääni),
   LEVEL TILT -> **BURST DYNAMICS**. Muut: hatti TONE + TILT, perc TONE, kick ja virveli LP FREQ (ja virvelin
   WIRE TONE), sampleri: katso mikserin pikasäätimet.
9. **Koko ohjelman tilan tallennus ja jatkaminen myöhemmin** (nappi). SETUP-sivulle SESSION: SAVE / LOAD
   (.pum-tiedosto: kitti, sekvenssi, mikseri, asetukset; samplet tallennuksen EMBED-asetuksen mukaan).
   **Tehty v0.23.0:** SETUP-rivi SESSION [ SAVE ] [ LOAD ], tiedosto .pumsession (oletuskansio Dokumentit/Pum/sessions).
   Lataus tallentaa ensin nykyisen tilan tiedostoon _ennen_latausta.pumsession. Samplet: EMBED ON = mukana tiedostossa,
   OFF = vain polut.
10. **Mikserinäkymän jatko:** LUFS-mittari masteriin, miksauksen A/B-tallenteet, kanavaryhmät, kompressorin
    threshold-viiva tulotasomittarin päällä, verhonäytön soittokohta perciin ja sampleriin. **Kaikki tehty v0.24.0**,
    lisäksi kohdan 6 omat pikasäätimet (kaksi paikkaa padia kohti, "+" valitsee parametrin).

## 4.12.2026 (ilta)

11. **Vaihekierto:** PHASE AUTO, kick-basso-kohdistus (ALIGN) ja masterin vaihekierto. **Tehty v0.24.0.**
12. **Uudet ominaisuudet korostetaan käyttöliittymässä testausta varten, aina jatkossakin.** **Tehty v0.24.0**
    (Source/Uutta.h, SETUP: NEW MARKERS; käytäntö SUUNNITELMA.md:ssä).
13. **Haamuvirveli** (GHOST FEEL) ja **padikohtainen transienttimuokkain** (TRANSIENT). **Tehty v0.24.0.**
14. **Kellon äänet rumpuääniksi:** PERC-malli KELLO. **Tehty v0.24.0.**
15. **Uusi MS-20-suodin:** taputuksen BODY TYPE: MS-20 LP ja MS-20 OTA LP. Vanha MS-20 HP ennallaan (ylipäästötila
    ei muuttunut kirjastossa). **Tehty v0.24.0.**

## 4.12.2026 (ideoita, odottaa lupaa)

16. **Sekvensseri: oikea klikkaus raidan nimen päällä avaa sen padin editorin** (valitsee padin ja siirtyy
    parametrinäkymään, kuten mikserinäkymän nimen tuplaklikkaus). Vasen klikkaus soittaa kuten nyt.
17. **Sekvensseriin pienet MUTE- ja SOLO-napit raidoille** (nimen viereen). Samat pMute / pSolo kuin mikserinäkymässä,
    joten tila näkyy molemmissa.
18. **Versio ja käännösaika selvästi otsikkoriville** (testataanko oikeaa versiota). Käyttäjä: "kerro aina uuden
    version ilmestyttyä versio".
19. **Hatin VCA-käyrää voi vetää oikean yläkulman paneelista** (F7-näkymä).
20. **Sisäänrakennettu sidechain-kompressori** (idea, toteutustapa auki; ei tehdä vielä). Mahdollisuuksia pohdittavaksi:
    padin kompressorin sivuketjuksi toinen padi (esim. kick painaa bassoa tai kaikua), ilman audioreititystä
    "ghost trigger" -tyyppinen verho, joka laukeaa valitun padin iskusta (kuten LFO Tool / Kickstart), tai isännän
    sivuketjutulo (VST3 sidechain-väylä).

Kohdat 16-19: käyttäjä antoi luvan 4.12. ("voit aloittaa"). **Tehty v0.25.0:** 16 nimen oikea klikkaus avaa padin,
17 M / S -napit nimen vieressä (sama tila kuin mikserissä; oikea klikkaus = kaikki pois), 18 otsikossa versio ja
käännösaika paikallisena aikana, SETUP: VERSION (myös commit), 19 hatin käyrä: vaaka = DECAY, pysty = DECAY CURVE,
tuplaklikkaus = käyrä 0, shift = hieno.

## 4.12.2026 (TR-808-mittauksesta nousseet ideat, odottaa lupaa)

Mittaukset ja vertailu: docs/SAMPLEPAKETIT.md, osio TR-808.

21. **808 KICK -lähtöpisteen kalibrointi mittaukseen:** TUNE 49,8 Hz, nopea pyyhkäisy (PITCH ~20 st / 3 ms) ja hidas
    (PITCH 2 ~3 st / 25–30 ms). Onnistuu nykyisillä säätimillä, ei uutta koodia.
22. **808-virvelin toinen sointi:** 339 Hz (suhde 1,97) nopeammalla vaimenemisella, TONE-tyyppinen ristihäivytys;
    808-ISH SNAREn kohina tummemmaksi (huippu ~3 kHz).
23. **Oikea 808-metallilähde hateille ja symbaalille:** kuusi kanttiaaltoa (205,3 / 304,4 / 369,6 / 522,7 / 540 / 800 Hz)
    ja jyrkät kaistanpäästöt (hatti 6–14 kHz; symbaali kaksi kaistaa ~3 kHz pitkä ja ~7 kHz lyhyt). Samalla 808-symbaali
    lähtöpisteeksi. Clapin kohinalähteessä METAL on jo olemassa, joten lähde voisi olla yhteinen.
24. **808-clapin pitkä hiljainen häntä** (yli 500 ms, -36 dB 300 ms:n kohdalla) ja purskeväli 12 ms.
25. **808-cowbell:** 800 Hz hallitsee, 540 Hz -12 dB, kaksivaiheinen verho (nopea isku + hidas häntä).
26. **Puuttuvat 808-lähtöpisteet:** tomit ja kongat (sini + lyhyt sävelen ylitys), claves 2,4–2,5 kHz, rimshot
    (468 / 930 / 1715 Hz, 12 ms), maracas (nouseva 20 ms:n kohinaverho).
27. **Uusin silmin (yleisiä huomioita, ei ominaisuuksia):** (a) vanhojen sessioiden lataustesti oikeilla tallennetuilla
    tiedostoilla joka julkaisusta, koska tila on indeksijärjestyksessä; (b) PluginEditor.cpp (2400 riviä) jakoon
    näkymittäin; (c) lähtöpisteitä on yli 230: selaimeen suosikit tai haku; (d) "kone"-lähtöpisteille yhteinen
    tarkkuusmerkintä (mitattu / mukailtu), kuten nyt 909 vs. 808-ISH.

28. **SELVITETTÄVÄ: kirjaston Snares.h:n tallentamaton muutos.** Työkopiosta löytyi 4.12. muutos, jota ei ollut
    commitoitu eikä se ole missään julkaistussa versiossa: maton tummenemisen (WIRE DAMP) alaraja 700 Hz → 1500 Hz
    (rivit `16000.0 * std::pow (700.0 / 16000.0, ...)` ja sen kommentti). Alkuperä epäselvä (luultavasti kesken jäänyt
    kokeilu haamuvirvelin tai virvelimittausten yhteydessä). Muutos on palautettu pois työkopiosta, jotta paikalliset
    renderöinnit vastaavat julkaistua versiota. Päätettävä: kuunnellaan A/B (700 vs. 1500 Hz) ja otetaan mukaan tai hylätään.

Käyttäjä 4.12. illalla: huolet ja huomiot kirjattu (kohta 27), lupa kalibrointiin ja generaattorimuutoksiin (kohdat 21–26)
sekä pakettien lataamiseen ja analysointiin.

29. **Idea (4.12. ilta, ei tehdä vielä): AUTO-nappi kompressoreihin**, josta saa lähtöpisteen (asetukset materiaalin
    mukaan). Käyttäjä: riittää, että on vain globaaleissa kompressoreissa (master / väylät), ei padikohtaisissa.
    Pohdittavaksi: mitataan soivasta sekvenssistä huippu / RMS / transienttien tiheys ja ehdotetaan THRESHOLD, RATIO,
    ATTACK ja RELEASE (esim. tavoitteena 3–6 dB:n vaimennus); nappi asettaa arvot kerran, ei jää päälle.

30. **Idea (4.12. ilta, ei tehdä vielä): parametrin oikea nappi editorissa → valikko, josta parametrin saa
    suosikkilistaan.** Suosikkeja voi säätää myös mikserinäkymästä: 2–5 generaattorikohtaista suosikkia
    oletusparametrien (mikserin nykyiset pikasäätimet, esim. clap: TONE / TILT / BODY / TAIL / T LEN) lisäksi.
    Pelkkä oikea klikkaus ei saa lisätä mitään, vaan avaa valikon (esim. "ADD TO MIXER FAVORITES" / "REMOVE FROM
    FAVORITES"). Auki: tallentuvatko suosikit generaattorityypin mukaan koneen asetuksiin (samat joka kitissä) vai
    kittiin / padiin; mitä tapahtuu, kun viisi on täynnä (valikossa korvattavan valinta?); näkyykö editorissa merkki
    suosikkiparametrin kohdalla.

Käyttäjä 4.12. klo 21.42: kohdat 29 (kompressorin AUTO) ja 30 (suosikkiparametrit mikseriin) ovat **korkeahkon
prioriteetin tehtäviä**, tehdään samplepakettien analysoinnin jälkeen.

**Tehty v0.26.0 (4.12.2026):** kohdat 21–26 (TR-808-kalibrointi; tulokset docs/SAMPLEPAKETIT.md). Jäi auki: 808-symbaalin
pisin decay vaatisi ROM LEN -rajan noston 2 s:sta ~4 s:iin; rimshotin ylin osasävel; README:n ääninäytteet (samples/*.mp3)
ovat vielä vanhoista 808-ISH-äänistä.

**Tehty v0.27.0 (4.12.2026):** kohdat 29 ja 30. Käyttäjän päätökset: suosikit generaattorityypin mukaan (koneen asetukset,
avaimet favs0..favs15), AUTO kertapainalluksena.
- 30: BarRow'n oikea klikkaus avaa valikon (LOCK + ADD / REMOVE MIXER FAVORITES), FAV-merkki nimen perässä. Mikserissä
  QUICK: DEFAULT / FAVS (näkyy vain, kun suosikkeja on) vaihtaa rivit 1–5. Padikohtaiset omat paikat (rivit 6–7) ennallaan.
  Muutos vanhaan: lukitus ei enää tapahdu suoraan oikealla klikkauksella.
- 29: PumProcessor::compAuto (0 = MASTER COMP, 1 = MULTIBAND). Master: RATIO 2 / 3 / 4 ja ATTACK 10 / 20 ms crest-kertoimen
  mukaan, RELEASE = kaksi 16-osaa (80–400 ms), THRESHOLD puolitushaulla niin että GR ~4 dB, MAKEUP = RMS-ero (0–6 dB).
  MODEL ja MIX eivät muutu. Tyhjä kuvio = ei muutoksia. Oikea klikkaus = kumoa (yksi taso).
  Auki: AUTO mittaa vain sekvenssin kuvion (ei isännän MIDI-soittoa); padikohtaisille kompressoreille ei AUTOa.

31. **Pohdittavaa (käyttäjä 4.12. klo 22.37): housen keinuva rytmi ja clapin istuvuus.** Käyttäjä kuuntelee paljon
    housea taustalla (minimaaliset genret, rominimal, lofi house, vähän laulua) ja pitää siitä, miten clap istuu keinuvaan
    rytmiin ja kompressointiin. Mittaus: docs/SAMPLEPAKETIT.md, osio House Percussion. Ideoita Pumiin (ei tehdä ilman lupaa):
    (a) **HOUSE-svengi**: sekvensserin SWING-oletukseksi tai pikavalinnaksi 56 % (16-osat +14 ms 127 BPM:ssä); tarkistettava,
    svengaako Pumin SWING juuri parittomia 16-osia.
    (b) **Clapin LATE BODY**: ensimmäinen purske ruudussa, pääpurske 15–30 ms myöhemmin (purskeiden tasot nousevat loppua
    kohti kuten 808:ssa); tarkistettava nykyisten clap-lähtöpisteiden huipun ajoitus.
    (c) **GLUE-lähtöpiste master-kompressoriin** (tai AUTOn tavoitteeksi "house"): hidas attack (kick läpi), release noin
    8-osa, niin että iskujen välit nousevat 2–3 dB; mittarina iskun sisäinen tasoprofiili (kuten mittauksessa).
    (d) Sidechain-idea (kohta 20) liittyy tähän: sama hengitys ilman, että kickin oma taso muuttuu.

**Tehty v0.28.0 (4.12.2026), käyttäjän luvalla ("voit toteuttaa nuo ideat"):** kohdan 31 (a) SWING-pikavalinnat (BarRow::quick,
oikean klikkauksen valikko; HOUSE 24 % = MPC 56 %), (b) kolme house-clapia (pääpurske 13–22 ms; purskeiden tasot nousevat),
(c) MASTER COMP GLUE (compAuto (2)): ensimmäinen arvaus ATTACK 30 ms / RELEASE 8-osa nosti välejä vain +0,4 dB, joten nyt
kokeillaan ATTACK 3 / 10 ms × RELEASE puolikas / koko 16-osa ja valitaan paras (testikuviolla +2,0 dB, ATK 3 ms, REL 63 ms).
Auki: (d) sidechain (kohta 20) tekemättä; GLUE-haku kestää muutaman sekunnin (käyttöliittymä odottaa sen ajan).

**PYSYVÄ OHJE (käyttäjä 4.12. klo 23.23):** uusia ominaisuuksia tai niiden NEW-korostuksia EI poisteta ennen käyttäjän lupaa
("sitten kun annan luvan kun olen testannut tarpeeksi"). v0.25–v0.26 ehtivät poistaa v0.24:n ja v0.25:n merkit; ne
palautettiin v0.28.1:ssä (Source/Uutta.h), ja merkit kertyvät nyt versiosta toiseen.

32. **Ideoita seitsemän paketin mittauksesta (4.12. myöhäisilta; ei tehdä ilman lupaa):**
    (a) **Genretyylit F2-satunnaistukseen** (Styles.h, kuten 80S ROM): HOUSE (svengi 54–56, clapin runko 12–25 ms, hatit
    −20 dB 40–80 ms / avoin 150–450 ms, GLUE) ja MINIMAL (suora tai 58–66, lyhyet perkussiot −40 dB 55–140 ms, kuiva).
    Tyyli voisi asettaa myös sekvensserin SWINGin ja master-kompressorin, ei vain äänen parametreja.
    (b) **Sidechain (kohta 20) mitatulla verholla:** DEPTH 0…−24 dB, HOLD 0–30 % jaksosta, RELEASE, muoto COMP (dbx) / GATE
    (DS201); laukaisu valitusta padista tai neljäsosista.
    (c) **GLUE voimakkaammaksi / säädettäväksi** (mitattu ero jopa 4–6 dB, nyt +2 dB) ja **TAPE** master-väriksi (sub +3,7 dB,
    yläpää −1 dB, crest −2,4 dB).
    (d) **Velocity-vasteet akustisesta kitistä:** hatin VEL > DECAY ja VEL > TONE (kova = pidempi ja kirkkaampi), virvelin
    kova isku pidempi; tarkistus nykyisiin oletuksiin (GHOST FEEL osuu samaan suuntaan).
    (e) **Minimal-perkussiolähtöpisteet** PERC-generaattoriin (klikit ja napsut, −40 dB 55–140 ms).

## TYÖJONO (käyttäjän lupa 4.12. klo 23.56: "tee kaikki muut paitsi vanhemmista ideoista vain klikkikerros, sekvensserin kellot ja pillit, mikserin viimeistely")

Sidechainin laukaisu: **valittu padi** (käyttäjä 23.52). Järjestys erissä, jokaisesta oma versio:

- **Erä 1 (v0.29):** sidechain (kohta 20 / 32 b).
- **Erä 2:** kohta 32: HOUSE- ja MINIMAL-tyylit F2-satunnaistukseen (myös svengi ja master-kompressori), GLUE säädettäväksi /
  voimakkaammaksi, TAPE-väri masteriin, hatin ja virvelin velocity-vaste akustisen kitin mukaan, minimal-perkussiolähtöpisteet,
  DR-110-viritys 808-lähteelle, klikkikerros lähtöpisteeksi.
- **Erä 3:** 808-jäänteet: symbaalin pisin decay (ROM-raja 2 → 4 s), rimshotin ylin osasävel, README:n ääninäytteet uusiksi.
- **Erä 4:** huolet ja rajoitukset: vanhojen sessioiden lataustesti julkaisukohtaisilla tiedostoilla, lähtöpisteiden haku /
  suosikit selaimeen, mitattu / mukailtu -merkintä, AUTO padikohtaisille kompressoreille, AUTO / GLUE taustasäikeeseen (ei
  jäädytä käyttöliittymää), AUTO isännän MIDI-soitosta (äänitetty mittaus), PluginEditor.cpp jakoon näkymittäin,
  virvelimuutoksen (kohta 28) A/B-näyte käyttäjälle.
- **Erä 5:** mikserin viimeistely: sendien pre / post, choke häivytysajalla, padikohtainen velocity-käyrä, ketjupresetit ja padin
  snapshotit, gated reverb väylään.
- **Erä 6:** sekvensserin kellot ja pillit: askelkohtaiset parametrilukot, ehdot (1:2, fill, ensimmäinen kerta) ja
  todennäköisyys, rullat ja ratchetit, mikroajoitus, raitakohtainen pituus (polymetria), kuvion vienti MIDInä.

**Siirretty myöhemmäksi (käyttäjä: "kun olen käyttänyt softaa enemmän"):** 909-nuppien asennot, suhinapohja 909 B -clapiin,
uudelleensamplaus ja WAVin veto DAWiin, kitin makrot ja EQ-sovitus, logiikan jatko, venyvä asettelu. Symbaalien viritys:
käyttäjä palaa, kun jaksaa ("ne ovat jo erittäin hyvällä tolalla").

**Tehty v0.29.0 (5.12.2026): erä 1, sidechain.** pScSrc / pScDepth (padi), mScHold / mScRel / mScShape (kitti). Verho käynnistyy
Engine::triggerPad -> Mixer::scTrigger; vaimennus ketjun lopussa (myös sendit), 1,5 ms:n pehmennys. Auki: REV- ja DLY-paluille
ei omaa sidechainia (mikserin paikat loppuivat: kMixFloats 32 on täynnä); mikserinäkymässä ei vaimennusmittaria.

**Tehty v0.30.0 (5.12.2026): erä 2 ja osa erästä 3.** Tyylit HOUSE ja MINIMAL (Styles.h; koskevat äänen parametreja, EIVÄT muuta
svengiä tai master-kompressoria: F2 on padin satunnaistus, joten kitin asetuksiin koskeminen olisi yllätys; jos halutaan,
tehdään erillinen "kitin tyyli" -toiminto). GLUE-valikko (4 / 6 / 10 dB). TAPE (mTape; kMixFloats 32 -> 48). Lähtöpisteet:
MINIMAL-ryhmä, CLICK LAYER, ACOUSTIC HAT CLOSED / OPEN, DR-110 CLOSED / OPEN (WAVE 5, likiarvo neljästä mitatusta viivasta).
ROM LEN 4 s ja 808 CYMBAL täyteen pituuteen, 808 RIMSHOT kahdella kerroksella.
**Korjattu bugi (tuli v0.29.0:ssa):** MIX A / B -tallenne oli paikkasidonnainen ja pFxLastin kasvu siirsi vanhojen sessioiden
B-miksauksen arvot väärille paikoille. Nyt tallenteen alussa tunniste + asettelu; vanha muoto päätellään pituudesta.
Vanhan muodon lukua EI ole testattu oikealla vanhalla sessiotiedostolla (liittyy erän 4 lataustestiin).
Hatin VEL > TONE jäi tekemättä: ROM rakennetaan muodon mukaan, joten iskukohtainen sävy vaatisi ROMin uudelleenrakennuksen
tai erillisen suotimen; akustisissa hateissa on nyt vain VEL > DECAY. Virvelin "kova isku pidempi" on jo GHOST FEELissä.
**Jäljellä:** erä 3: README:n ääninäytteet; erät 4, 5 ja 6 kokonaan.

33. **Hatin ACOUSTIC-tila (käyttäjä 5.12. klo 00.43: "tehdään, laita työjonoon").** Nykyiseen hattigeneraattoriin (ei uutta
    generaattoria): iskun voimakkuus ohjaa kirkkautta ROMin jälkeisellä suotimella (VEL > TONE; mitattu akustisesta kitistä:
    painopiste 6,4 -> 11 kHz ja -20 dB 38 -> 130-170 ms, kun taso nousee 10 dB) ja yksi OPENNESS-säädin liukuu kiinni ->
    puoliavoin -> auki (decay ja sävy yhdessä), mahdollisesti pedaalin "tsik". Kalibrointi Drum Samples -paketin akustisista
    hateista (29 suljettua, 24 avointa, pedaalit). Oma generaattori vasta, jos tämä ei riitä. **Työjonoon: erä 4:n jälkeen (erä 4b).**

Käyttäjä 5.12. klo 00.41: virvelin WIRE DAMP -vertailusta "ensimmäiset neljä parempia, vaikea sanoa" -> väliaikainen valinta
parametrin kohdalle (DAMP TO 700 / 1500 Hz), käyttäjä päättää myöhemmin kokonaisuuden kannalta (kohta 28 pysyy auki).
Seuraavat paketit (ehdotettu käyttäjälle): Euphoric trance, Trance, Analogue drum, Retro drum machine, 808 drum, Hi-hat and
cymbal, Essential drum kit, Retro video game, Percussive synth, Modular percussion, Lo-fi sampler, Ultra minimal, Berlin beats.

**Tehty v0.31.0 (5.12.2026):** virvelin DAMP TO -valinta (iSnDampLo 489; kirjasto: Snare::Params::wireDampLo). Erästä 4:
vanhojen sessioiden lataustesti: RenderTest tallentaa tests/sessions/v<versio>.pumstate kerran joka versiosta ja lataa kaikki
joka ajossa (tunnistearvot, MIX B, äärellinen ääni). Lisäksi v0.28-legacy-mixab.pumstate: v0.31-tiedostosta tehty vanhan
A/B-asettelun (ei tunnistetta, 36 arvoa / padi, 31 mikseriarvoa) tiedosto, jolla vanhan muodon luku on nyt testattu
(ei aito v0.28:n tallenne, vaan sen asettelua vastaava).
**Jäljellä erästä 4:** lähtöpisteiden haku / suosikit, mitattu / mukailtu -merkintä, AUTO padien kompressoreille, AUTO / GLUE
taustasäikeeseen, AUTO isännän MIDI-soitosta, PluginEditor.cpp jakoon. Sitten erä 4b (hatin ACOUSTIC-tila, kohta 33), erä 3:n
README-näytteet, erät 5 ja 6.

**Tehty v0.32.0 (5.12.2026):** erästä 4: AUTO padin kompressorille (padCompAuto: sääntöpohjainen, kaksi renderöintiä, ei hakua).

34. **Muistiin (käyttäjä 5.12. klo 01.24): MRG Synthesizers MRG LPF/a suotimeksi (kirjastoon).**
    https://modulargrid.net/e/mrg-synthesizers-mrg-lpf-a : AS3320-pohjainen (CEM3320-klooni) alipäästö "18 dB + 6 dB": yksi
    neljästä navasta on siirretty kauemmas, joten jyrkkyys on 18 dB/okt ilman resonanssia; "acid but bass rich"; gain-säädin
    kyllästyy nopeasti. Hyvä demovideo on olemassa, käyttäjä hakee sen 6.12.: mitataan siitä ennen toteutusta. Ei tehdä ennen videota.

Käyttäjä 5.12. klo 01.24: käy ensin samplepaketit läpi (kahdeksan paketin luupit, svengi ja lo-fi-vertailu), sitten työjono
ehdotetussa järjestyksessä: hatin ACOUSTIC-tila (33), erän 4 loput, README-näytteet, erät 5 ja 6.

**Tehty v0.33.0 (5.12.2026): kohta 33, hatin ACOUSTIC-tila.** iHatVelTone (490), iHatOpen (491): OPENNESS kertoo decayn
2^(2,75 x arvo) ja tummentaa 0,35 okt; VEL > TONE laskee hatin alipäästöä (Engine, ROMin jälkeen). Sovitus: suljettu kova
-20 dB 73 ms (mitattu 73), painopiste 7,4 kHz (8,2); avoin 369 ms (487) / 6,8 kHz (6,9); hiljainen isku ~0,9 okt tummempi.
Ei tehty: pedaalin "tsik", kaksi lautasta / kapulan kohta (vaatisi oman generaattorin).

**Tehty v0.34.0 (5.12.2026):** erästä 4: lähtöpistevalikon FAVORITES / RECENT / BY TYPE (koneen asetukset startFavs, startRecent)
ja mitattu-merkki (*) ryhmän tai nimen mukaan (lista PumEditorin valikkokoodissa: pidettävä ajan tasalla, kun lähtöpisteitä
kalibroidaan). Varsinaista tekstihakua ei ole (ponnahdusvalikossa ei voi kirjoittaa). Testattu vain kääntämällä: valikkoa ei näy
kuvakaappauksissa.
**Jäljellä:** erä 4: AUTO / GLUE taustasäikeeseen, AUTO isännän MIDI-soitosta, PluginEditor.cpp jakoon; erä 3: README-näytteet;
erät 5 ja 6; kohta 34 (MRG LPF/a) odottaa videota.

**Tehty v0.35.0 (5.12.2026):** erä 4: AUTO / GLUE taustasäikeessä (PumProcessor::autoPool, tulos MessageManager::callAsync),
AUTO soineesta äänestä (Mixer: prePk / preSq ennen master-ketjua -> playPeakDb / playRmsDb, 20 s:n tuoreusraja; sääntöpohjainen
arvio, ei hakua; MULTIBAND AUTO vaatii yhä kuvion). Erä 3: README:n ääninäytteet (808-äänet uusiksi, 31 tiedostoa, uudet ryhmät).
Taustasäie on testattu vain kääntämällä ja synkronisen compAuto-kutsun testeillä: itse napin painallus ja tuloksen paluu
käyttöliittymään on käyttäjän kokeiltava.
**Jäljellä:** PluginEditor.cpp:n jako (ehdotus: oma istunto, pelkkä refaktorointi), erä 5 (mikserin viimeistely), erä 6
(sekvensserin kellot ja pillit), kohta 34 (MRG LPF/a, odottaa videota), kohta 28 (DAMP TO -päätös).

**Tehty v0.36.0 (5.12.2026): osa erästä 5.** pSendPre (45), pVelCurve (46), mRevGate (mix 33). PRE-send otetaan ketjun jälkeen
ennen sidechainia ja mutea (padin taso on jo äänessä, joten "pre-fader" ei erota tasoa). Gated reverb: portti aukeaa kaiun
tulosta (yli -40 dB) ja sulkeutuu GATE ms viimeisen iskun jälkeen, 5 ms:n häivytys.
**Jäljellä erästä 5:** choke häivytysajalla (vaatii release-ajan viiteen äänityyppiin ja kirjastoon), ketjupresetit ja padin
snapshotit. **Sitten:** erä 6 (sekvensserin kellot ja pillit), PluginEditor.cpp:n jako, kohta 34 (MRG LPF/a), kohta 28.

**Tehty v0.37.0 (5.12.2026): erän 5 loput, erä 5 valmis.**
- **CHOKE FADE** pChokeFade (47; nyt kaikki 48 padin paikkaa käytössä, pFxLast = 47). Asetetaan katkaistavalle padille (esim.
  avoin hatti). Kirjasto: release (sec) / choke (sec) viiteen äänityyppiin (Kicks, Snares, Percs, Sampler, Drums 909-ROM) ja
  taputukselle Enginessä. Lineaarinen häivytys nollaan (hatin ROM: -60 dB:iin samassa ajassa, eksponentiaalinen). Lyhyempi
  häivytys voittaa (saman padin uusi isku katkaisee nopeasti, vaikka choke-häivytys olisi kesken). 0 = vanha nopea katkaisu.
- **Ketjupresetit** (PadTools.h): F12 CHAIN: CHAIN PRESETS -valikko: COPY / PASTE / PASTE TO ALL <kategoria> PADS / UNDO (yksi
  taso), FACTORY (10 kpl), USER (Dokumentit/Pum/chains/*.pumchain, XML), SAVE CHAIN ilman dialogia (padin nimi + chainNNN),
  OPEN CHAINS FOLDER. Ketjuun eivät kuulu pOut, pFxBypass, mute / solo, pikasäätimet, ryhmä, pScSrc eikä pChokeFade.
- **Padin snapshotit:** SNAP 1-4 vasemmassa sarakkeessa (kerrokset, padin arvot, ketju, nimi; mute / solo eivät palaudu).
  Tallennus tilaan erotuksina padin nykytilasta (<SNAP slot l p>), joten tyhjät paikat eivät kasvata kittiä. "*" = padia muutettu
  viimeksi käytetyn paikan jälkeen. Samplen tiedosto ei ole snapshotissa (vain samplepaikan viittaus).
  Huom: snapshotit ovat prosessorin keossa (noin 0,7 Mt), koska prosessori voi olla pinossa (testit).
Testattu: CHOKE FADE (0 vs. 200 ms), ketjupresetin tallennus / lataus ja tehdaspresetit, snapshotin palautus / kumoa /
tilan tallennus ja lataus. Valikoita ja klikkauksia ei voi testata kuvakaappauksista: käyttäjän kokeiltavana.
**Jäljellä:** erä 6 (sekvensserin kellot ja pillit), PluginEditor.cpp:n jako, kohta 34 (MRG LPF/a, odottaa videota), kohta 28.

**Tehty v0.38.0 (5.12.2026): erä 6, sekvensserin kellot ja pillit.**
- **Data** (Steps.h): askeleen arvo ennallaan; lisätiedot erillään (StepX: prob, cond, micro, roll, 4 lukkoa), Kit::seqx,
  Kit::trackLen (0 = kuvion pituus), Kit::fill ja Kit::fillEvery. Tila: PAD-elementin tlen-attribuutti ja SX-lapset vain
  oletuksesta poikkeaville askeleille; vanhat tilat latautuvat ennallaan, ja vanha versio soittaa uuden tilan ilman lisätietoja.
- **Soitto** (PluginProcessor::seqStepEvents): raidan oma pituus ja kierros, ehdot, todennäköisyys (deterministinen hajautus
  16-osan numerosta: isännän luuppi toistuu samana, vapaa soitto vaihtelee), mikroajoitus, rullan ajoitus (potenssi 1,7) ja
  voimakkuus. VARYn lisäämät iskut eivät käytä lisätietoja. Lukot: Engine::triggerFromKit (step) korvaa kerroksen arvot iskun
  tilannekuvassa (kitti ei muutu), taso lisätään, pan ja velocity korvataan. Padin FX-ketjua ei voi lukita (jatkuva, ei iskukohtainen).
- **UI:** askelpaneeli (StepPanel) SEQ-sivulla verhoeditorin / samplepaneelin paikalla; ruudukossa valinnan kehys, merkit (vasen
  yläkulma = ehto / todennäköisyys, oikea = lukko), mikroajoitus siirtää runkoa, todennäköisyys haalentaa, raidan pituuden
  rajaviiva ja oma soittokohta. Poistettu askel nollaa lisätietonsa. BREAK-generaattori nollaa kirjoittamiensa padien lisätiedot
  (BREAK > UNDO palauttaa). FILL, AUTOFILL (OFF / 2 / 4 / 8), MIDI (klikkaus = tallenna, veto = vedä DAWiin).
- **MIDI-vienti:** seqCycleSteps laskee jakson (raitojen pituudet x ehtojen jaksot, satunnaisuudella vähintään 4 kierrosta,
  enintään 1024 askelta). Lukot eivät siirry (CC-vienti jätetty pois: kohde olisi DAWissa kuitenkin eri).
- **SAVE LOOP:** molemmat kierrokset lasketaan kuvion ensimmäisenä kierroksena, reunan yli siirtyneet iskut kiertävät.
Testattu: ehdot, todennäköisyys, mikroajoitus, rullat, polymetria, MIDI-tiedoston nuotit, lukot äänestä (taso, pan, kerroksen
LEVEL), tilan tallennus ja lataus. Ei voi testata täällä: valikot, klikkaukset, MIDIn veto DAWiin (Renoise).
Jätetty pois (SAMPLERI.md:n listasta): raitakohtainen resoluutio, samplen alkukohta askeleittain (onnistuu lukolla: SAMPLE START),
euklidiset raidat (LOGIC tekee), logiikan kuvio askelsekvensseriin.
**Jäljellä:** PluginEditor.cpp:n jako (oma istunto), kohta 34 (MRG LPF/a, odottaa videota), kohta 28 (virvelin DAMP TO).

**Tehty v0.38.1 (5.12.2026): PluginEditor.cpp:n jako näkymittäin (pelkkä refaktorointi, ei toiminnallisia muutoksia).**
3051 riviä -> PluginEditor.cpp (948: PumEditorin rakentaminen, rivit, asettelu, piirto, näkymän vaihto, F-näppäimet, ajastin),
UiCommon.cpp (teemat, fontit, NEW-merkki, formatValue, BarRow, Look), PadViews.cpp (PadGrid, LayerList, SnapStrip), HitView.cpp,
EnvEditor.cpp, SeqView.cpp (SeqView, StepPanel), Panels.cpp (TextPanel, SetupPanel, FKeyBar), EditorMix.cpp (PumEditor: mikserin
rivit, AUTO, vaihe, snapshotit, ketjupresetit) ja EditorSeq.cpp (PumEditor: BREAK, SAVE LOOP, MIDI-vienti). Koodi siirretty
sellaisenaan; ainoa muutos: ui::header ja ui::box eivät ole enää tiedoston sisäisiä (esittely PluginEditor.h:ssa).
Tarkistus: 129 testiä läpi ja 30 kuvakaappausta samat kuin ennen jakoa (erot vain soittokohdan osoittimessa ja versiotekstissä,
jotka vaihtelevat myös saman koodin kahden ajon välillä).
**Jäljellä:** kohta 34 (MRG LPF/a, odottaa videota), kohta 28 (virvelin DAMP TO 700 / 1500 Hz, käyttäjän päätös).

## 5.12.2026 (käyttäjä klo 12.57: "voit tehdä kellon metallikäsittelyn, lähtöpisteasiat, sidechain parannus, multiband auto";
## suodin MRG LPF/a myöhemmin tänään, muut tulevaisuudessa)

**Tehty v0.39.0:**
- **PERC KELLO METAL** (iPcMetal 492; kirjasto Percs.h Params::metal): moodit kahdentuvat huojuviksi pareiksi (16 x 2 = kMax 32),
  suhteet hajoavat kiinteällä mallikohtaisella hajonnalla (±2,7 st), perussävel vaimenee, yläpää nousee ja soi pidempään, kohinapesu
  7,5 kHz:n ympärillä (puolet decaysta) ja moodien summan tanh-särö (keskinäismodulaatio). Mitattu: METAL 0 -> 100 %: kaistoja
  -30 dB:n sisällä 38 -> 527, painopiste 870 -> 2 490 Hz. Lähtöpisteet KELLO METAL (5 kpl, tasokorjattu).
- **Lähtöpisteiden haku** (ui::StartSearch, Panels.cpp): F8 > SEARCH tai Ctrl+F. Sanat täsmätään nimeen, ryhmään ja tyyppiin;
  nimen alusta osuvat ensin. Lataus ei sulje ikkunaa. PumEditor::loadStart erotettu F8-valikosta (sama koodi molemmille).
- **KICK HOLD:** PSY KICK 47 HOLD, TRANCE KICK HOLD, DNB KICK HOLD (HOLD 20-25 ms, decay lyhyempi). Mitattu runko (10-60 ms
  suhteessa iskuun) +0,6 / +1,9 / +0,7 dB, pituus (-40 dB) +0-9 ms: ero on pieni, koska sävelverho hallitsee alkua.
- **Sidechain:** paluuväylät (mRevScSrc / mRevScDepth / mDlyScSrc / mDlyScDepth, mix 34-37) samalla verholla; säätimet mikserinäkymän
  REV- ja DLY-liuskoissa (CHAIN-sivulla ei tilaa). SC-mittari (PumProcessor::scDb) mikserin liuskoissa, kun sidechain on käytössä.
  Testattu: kaiun paluu -12,3 dB kickin jälkeen (syvyys 18), ennen iskua 0,0 dB.
- **MULTIBAND AUTO soineesta äänestä:** Mixer mittaa kaistojen huiput masterin tulosta (yksinapaiset kaskadit X LOW / X HIGH),
  liukuva huippu kuten v0.35:ssä. Määrä staattisesta käyrästä kaistakohtaisella tavoitteella (4 / 8,5 / 9,5 dB), sovitettu
  kuviohakuun: testikuvio ero 2 %-yks., toinen kuvio 13 %-yks. (arvio, ei haku).
**Jäljellä:** kohta 34 (MRG LPF/a, tänään myöhemmin), kohta 28 (DAMP TO), ja idealistan muut (tulevaisuudessa).

**Tehty 5.12.2026: kohta 34, MRG LPF/a** (käyttäjä liitti demovideon äänen, 3 min 45 s). Kirjasto 600dde8: `kh::MrgLpfA`,
`ClassicFilter`in tyyppi `cMrgLpfA`, testit, näytteet c19-c20, mittaus `docs/mrg-lpfa.md`. Mitattu: ei bassokompensaatiota
(päästökaista noin -13 dB demon resonanssilla), kova GAIN lukitsee tason ja tuo basson takaisin, kyllästys epäsymmetrinen.
Ei mitattavissa äänitteestä: neljännen navan etäisyys (arvio: oktaavi). Käyttäjän pyynnöstä myös Juniperiin (v0.6.2) ja
Happoon (v0.6.3). Pumiin ei lisätty (Pumin kirjastoviite on ennallaan); ei kuunneltu.

**Tehty v0.40.0 (5.12.2026): kirjaston suodin- ja efektiparannukset Pumiin** (käyttäjä 5.12.: "vie muutokset pumiin,
happoon ja juniperiin"). Kirjasto 1911dc1. Pumissa muuttuvat: taputuksen BODY-tyypit Polivoks / Wasp / Steiner-Parker /
Z-plane (viritys, laskostuminen), taputuksen DRIVE (8x) ja EXCITER (4x, viive 37), kickin ylinäytteistin (viive +8).
Ei uusia säätimiä, joten ei NEW-merkintöjä. Huomio: taputuskerros, jossa on DRIVE + EXCITER, on nyt 1,6 ms muita kerroksia
myöhemmässä (ennen 0,3 ms). Jos se kuuluu kerrosten välisenä kampasuodatuksena, tarvitaan kerroskohtainen viiveen tasaus.

**Korjattu v0.40.1 (5.12.2026): mikserinäkymä kaatoi Cubasen** (käyttäjä: kaatui mikserissä, soi taustalla 1-2 min;
Windows: Pum.vst3, poikkeus 0xc0000409 = abort). Syy: kun hiiri pysähtyi kanavan **tyhjän oman pikasäätimen** (Q5 / Q6,
ei valittua parametria) päälle, vihjeteksti luki tyhjää säädintä (std::bad_function_call, käsittelemätön poikkeus).
Vika oli mukana v0.35:stä asti. Korjaus: tyhjän paikan ohje ensin. Regressiotesti käy läpi jokaisen mikserielementin vihjeen
(vanha koodi kaatuu testissä). Uusi rasitustesti tests/Stress.cpp (-DPUM_BUILD_TESTS=ON -DPUM_ASAN=ON): soitto
reaaliajassa minuutteja mikserinäkymä auki, mikserin arvoja muutetaan; 4 min AddressSanitizerilla ilman virheitä.

**Tehty v0.41.0 (5.12.2026): mikserinäkymän luettavuus** (käyttäjä: "kanavat erottuisi toisistaan paremmin ja slidereiden ei
tarvi olla noin korkeita"; hyväksyi kohdat 1-5, "katso ettei sotke teemoja"). (1) Joka toinen kanava eri taustasävyllä ja
kanavien väliin viiva. (2) Kategorianauhat ylhäällä: peräkkäiset saman kategorian padit yhden nauhan alla (CLAP, KICK...);
väri teeman alueväristä, kuten padeissa (yksiväriteemoissa nauha erottaa ryhmät tekstillä ja raoilla). (3) Fader matalampi
(ura noin 180 px, ennen noin 280 px); vapautunut tila isompiin riveihin. (4) Paluut (RETURNS: REV, DLY) ja MASTER omina
ryhminään raon jälkeen. (5) Isommat ja kirkkaammat arvot, nimet ja otsikot. NEW-merkki CLAP-nauhan kohdalla (mixer.layout).

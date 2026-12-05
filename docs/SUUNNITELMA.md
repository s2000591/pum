# Pum – rumpusyntikka: suunnitelma

Pum on äänisuunnitteluun tehty rumpusyntikka (VST3 + Standalone, JUCE 8, Windows), ei geneerinen rumpukone.
Tavoite: tarkka säätö, luovuus ja nopea työnkulku omien rumpunäytteiden tekemiseen.

## Vaatimukset (kehittäjältä)

- Paljon parametreja, piirrettävät verhot.
- Yhden napin WAV-tallennus, numeroitu kategoriapohjaisesti (esim. `clap123.wav`), ei dialogeja.
  Tallennuskansio vaihdetaan asetuksista.
- Parametrit eivät saa karata pois rumpualueelta (FM-rumpusyntikoiden yleinen ongelma).
- Äänenvärin hienosäätö on tärkeää (esim. hi-hatit).
- Rumpuja eri genreistä: chip, tekno, goa/psy, trap/808, industrial, akustinen.
- Pieni sekvensseri äänisuunnittelun avuksi.
- Joustava rakenne.

## Rakenne

- **16 padia**, MIDI-nuotit 36–51 (C1–D#2, GM-tyyliin). Padilla nimi, kategoria (clap, kick, snare, hat, tom,
  perc, fx), taso, panorointi ja choke-ryhmä.
- **Jokaisella padilla 1–4 kerrosta.** Kerroksella on generaattorityyppi ja sen omat parametrit, taso,
  panorointi, viive (pinoamiseen) ja mute.
- **Generaattorit** (lisätään vaiheittain): taputus (ensimmäinen), sävy/pudotus (kick/tom), FM-pari,
  metalli (6 osk.), kohina, chip, modaali, KS-kieli.
- **Äänen data ei ole DAW-parametreja.** Kerroksen data on tasainen float-taulukko (parametrit + verhojen
  pisteet + purskepylväät), jota editori kirjoittaa atomisesti ja äänisäie lukee vain iskun alussa
  (isku = tilannekuva). Iskun aikana muuttuva arvo vaikuttaa seuraavaan iskuun. Tallennus pluginin tilaan.
  Automatisoitavia ovat vain päävoimakkuus ja padien tasot.
- **Parametritaulukko** kuvaa jokaisen parametrin: nimi, yksikkö, kova alue, oletus, käyrä,
  *tyypillinen alue* (rumpualue) ja ohjeteksti. Kova alue on jo rumpujen sisällä; tyypillinen alue näkyy
  palkin taustalla ja on satunnaistuksen raja.
- Moottori (`Engine.h`) on JUCE-vapaa, kuten muissakin syntikoissa (`tools/render.cpp` renderöi WAVeja
  testausta varten).

### Rumpualueen vartija

1. Kovat rajat pitävät arvot rumpujen alueella (esim. purskeväli 1–60 ms, ei sekunteja).
2. Tyypillinen alue näytetään palkissa ("ok"-alue); satunnaistus (F2) pysyy sen sisällä.
3. Lukitus (F4 / oikea klikkaus): lukittua parametria satunnaistus ei muuta.
4. Variaatiot (F3): kahdeksan pientä muunnelmaa nykyisestä äänestä suoraan WAVeiksi.

### WAV-tallennus

- F10 / SAVE: tallentaa valitun padin äänen kansioon `<kansio>/<kategoria><nnn>.wav`, numero = suurin
  olemassa oleva + 1. Ei dialogia; otsikkorivi näyttää jo seuraavan nimen.
- Tallennetaan **juuri kuultu isku** (sama elävyyssiemen kuin viimeisessä soitetussa).
- 24-bit, nykyinen näytetaajuus (oletus 48 kHz), loppuu, kun ääni on hiljentynyt (−90 dB), max 6 s.
- Normalisointi −0,3 dBFS:iin (asetus, oletus päällä).
- Kansio asetuksista (SETUP), oletus `Documents/Pum`.

### Sekvensseri

- 16 askelta × 16 padia, aksentti, tempo (seuraa isäntää, jos isäntä soittaa), swing, play/stop (F9).
- Vain kuunteluapu: ei pattern-pankkeja.

## Taputusgeneraattori (ensimmäinen generaattori)

Taputus on monta pientä ääntä ajassa: purskeet, kämmenten resonanssi, monta taputtajaa ja tila.

### Kohina
- Lähteet A ja B + sekoitus: valkoinen, vaaleanpunainen, ruskea, velvet (harvat satunnaiset impulssit),
  rätinä (pöly), metalli (808-hatin kuusi kanttiaaltoa), NES-LFSR pitkä ja lyhyt (jaksollinen, sävyllinen).
- Velvet-tiheys, rätinän tiheys, metallin viritys, LFSR-kello.
- Bittimurska (bitit) ja näytetaajuuden pudotus.

### Taputtajat (1–8)
- Ajallinen hajonta, sävyhajonta, tasohajonta, stereohajonta.
- Kämmenresonanssi: taajuus, Q, määrä (jokaisella taputtajalla oma sävyhajonnan siirtämä resonaattori).
- Siemen: arpoo taputtajien järjestyksen (sama siemen = sama porukka).

### Purskeet
- Määrä 1–8, väli, välin skew (kiihtyy/hidastuu), tasokallistus (tilt), pituus, pituuden skew,
  purskekohtainen sävysiirto.
- Kynnystila (Doepfer A-143-1 -henkinen): seuraava purske laukeaa, kun edellinen on laskenut kynnykseen.
- Purskepylväät aikajanalla: jokaista purskea voi siirtää ajassa ja tasossa hiirellä.
- Purskeen muoto = piirrettävä verho (BURST).

### Suodinketju
- Ylipäästö (taajuus, reso) → runko (kaistanpäästö: puhdas SVF, SEM BP, Polivoks BP, MS-20 HP, Wasp BP,
  Steiner-Parker BP, Serge BP tai Z-plane-kuutiot; taajuus, Q, drive, morph, määrä) → lovi → alipäästö.
- Sävy siirtää koko ketjua oktaaveina.
- Suodinverho (piirrettävä, FILTER) siirtää runkoa ja alipäästöä oktaaveina.

### Häntä ja tila
- Kohinahäntä omalla kaistanpäästöllä ja piirrettävällä verholla (TAIL), alkaa viimeisestä purskeesta
  (siirto ±).
- Swell: käänteinen imu ennen iskua (isku viivästyy swellin pituuden verran).
- Huone: lyhyt FDN (koko, tummuus, määrä), portti (80-luvun gated).

### Isku ja väri
- Transientti (isku esiin / pehmeämpi), särö (kirjaston pedaalimallit), exciter, Haas-leveys,
  lyhyt kampa (tuplaus), stereoleveys.

### Elävyys
- Jokainen isku arpoo pieniä eroja: ajoitus, sävy, taso, purskeiden tasot. Velocity → taso ja sävy.

### Verhot
- Kolme piirrettävää verhoa: BURST (yhden purskeen muoto), TAIL (hännän muoto), FILTER (suotimen liike).
- Enintään 16 pistettä, jokaisella segmentillä käyrä; aika normalisoitu ja skaalataan pituusnupilla.
- Klikkaus lisää pisteen, veto siirtää, tuplaklikkaus poistaa, alt-veto muuttaa käyrää.

### Lähtöpisteet
42 lähtöpistettä genreittäin (F8-valikossa alaryhmät): classic (808, 909, Linn, 707, DMX, SP-1200), acoustic, 80s (gated, reverse), chip (NES, Game Boy, C64, Amiga), techno, house, goa/psy, trap/hiphop ja kokeelliset. Tasot kalibroitu (puoliksi huippu −4 dB, puoliksi tehollisarvo −26 dB).

## Ulkoasu: 80-luvun pääte

- Musta pohja, yksi fosforiväri kolmena kirkkautena (tumma = rajat/otsikot, keski = tekstit,
  kirkas = arvot). Valinta käänteisenä.
- Teemat: meripihka (VT220, oletus), vihreä fosfori, valkoinen, C64-sininen.
- Fontit: IBM Plex Mono (teksti, tasalevyiset numerot) ja VT323 (otsikko). Molemmat SIL OFL.
- Säätimet ovat tekstipalkkeja: veto (vaaka tai pysty), shift = hieno, tuplaklikkaus = oletus,
  rulla, oikea klikkaus = lukitus. Tyypillinen alue näkyy palkin taustalla.
- Verhot ja purskeet piirretään viivagrafiikkana (Tektronix-henki), purskepylväissä kahvat.
- F-näppäinrivi: F1 HELP, F2 RAND, F3 VAR×8, F4 LOCK, F5 SEQ, F6 COPY, F7 PASTE, F8 INIT, F9 PLAY,
  F10 SAVE WAV, F11 SETUP. Ne ovat painikkeita; pikanäppäimet toimivat, kun ikkuna on aktiivinen.
- Luettavuus: teksti ≥ 14 px, ei vilkkumista, CRT-hehku vain aaltomuotonäkymässä ja asetuksista pois.
- Isot tooltipit (kirjaston `ui/Tooltip.h`).

## Turvallisuus
Lähtö kulkee aina kirjaston `kh::SafetyChain`in läpi (NaN-vahti, DC-esto, limitteri, leikkuri).

## Vaiheet
1. Runko, data-arkkitehtuuri, taputusgeneraattori, pääteulkoasu, WAV-tallennus, sekvensseri (v0.1).
2. Sävy/pudotus-generaattori (kick, tom) ja kohinageneraattori (snare, hat). *KICK tehty (2.12.2026, kirjaston `kdrum::Kick`).*
3. Metalli ja FM-pari (hatit, symbaalit, kellot). *909-tyyppiset ROM-symbaalit tehty (CYMBAL, 1.12.2026).*
4. Chip, modaali, KS.
5. Modulaatiomatriisi kerrosten välillä.

## Kirjasto
Yleiskäyttöiset rumpupalikat ovat kirjastossa (`Drums.h`, nimiavaruus `kdrum`): kohinalähteet, piirrettävä verho, murska, pieni huone, viivelinja. Pumin oma: taputusgeneraattori, purskeiden aikataulu, kerrosrakenne ja käyttöliittymä.

## Efektit ja mikseri (käyttäjä ja Claude, 3.12.2026)

Kolme tasoa:
1. **Kerros:** samplerin iskun ja rungon ketjut (v0.10.0).
2. **Padi:** insert-ketju padin kerrosten summan jälkeen: parametrinen EQ (2–3 kaistaa, käyrä näkyy), kompressori
   (luonnetilat FET, OPTO, VCA BUS, VARI-MU), clipperi. Send-tasot väylille.
3. **Mikseri:** send-väylät (kaiku ja viive kirjaston algoritmeista) ja master (kompressori, tarkempi multiband noin
   viidellä nupilla, limitteri). Pieni näkymä, ei konsolia.

**Toteutettu v0.11.0:ssa** (F12 MIX, `Source/Mixer.h`, `Source/MixView.*`, MIXER-MODUULI), multi-outit v0.12.0:ssa.
Vaiheenkiertäjä (PHASE: ROTATE, DISPERSE, BAND) padin ketjussa v0.18.0:ssa.
Padien mute / solo: mikserinäkymässä (F12 MIXER, v0.23.0). Padikohtainen transienttimuokkain v0.24.0. Ei vielä: sendien pre/post-valinta.

Perustelu mikserille Pumin sisällä: yhden klikkauksen WAV-vienti sisältää silloin kaiut ja väyläefektit. Renoisessa
padit voi silti viedä multi-outeilla omille raidoilleen (myöhemmin). Kompressorimallit, multiband ja EQ tehdään
kirjastoon, jotta muut pluginit voivat käyttää niitä.

## Avoimet asiat ja ideat (2.12.2026)

- **Symbaalien viritys**: käyttäjän korvaan synteettiset symbaalit kuulostavat noin askeleen matalammilta kuin oikeat.
  Mittaus ei löytänyt eroa (osasävelet arvotaan). Kuuntelutesti tehty (TONE 0 / +1 / +2 st); tulos odottaa.
  Jos siirto osuu, se tehdään profiilien oletukseksi.
- **909-nupit**: crashin ja riden TUNE sekä hattien ja kickin DECAY voisivat näkyä myös 909:n nupin asentona
  (0–10) puolisävelten ja millisekuntien rinnalla.
- **Kikka klikiksi**: toinen kerros CYMBAL, tyyppi suljettu hatti, decay 20–30 ms, HP ylös = klassinen klikkikerros.
  Voisi olla lähtöpiste.
- **Rob Royn clapin hännässä on suhinaa** (tallennusketjun kohina). Jos 909 B:hen halutaan sama tuntu,
  pieni kohinapohja hännän alle.
- **Genrekohtainen satunnaistus** (käyttäjä hyväksyi kirjattavaksi 2.12.2026): F2 arpoo nyt jokaisen säätimen
  yhdeltä "tyypilliseltä alueelta" (Desc: typLo..typHi), joka on sama kaikille genreille. Mitataan tyylipaketeista
  (esim. 20 techno- tai psy-clappia: purskeiden välit, hännän pituus, kirkkaus, kaista, kickin pitch-verho ja decay)
  genrekohtaiset alueet. Käyttäjä valitsee genren (esim. PSY, TECHNO, TRANCE, CHIP, 80s), ja F2 arpoo sen alueelta,
  jolloin jokainen variaatio on genren suuntainen mutta oma. Samoista mittauksista uusia lähtöpisteitä.
  Lähteiksi tyylipaketit (MusicRadar SampleRadar -genrepaketit ym.); tarkkuus ei ole tärkeää, käsitellyt ja
  kerrostetut äänet kelpaavat. Mp3:ssa yläpää on leikattu, joten yläpää säädetään korvalla.
  Ensimmäinen paketti (Obscure Drum Machines) on mitattu: [SAMPLEPAKETIT.md](SAMPLEPAKETIT.md).
- Kickin muut ideat (kalibroitu 808 näytteistä, kun niitä löytyy).

## Tiekartta (3.12.2026, ehdotus; käyttäjä päättää järjestyksen)

Linja (käyttäjä 3.12.2026): **täysversiossa saa olla paljon "kelloja ja pillejä"**, ja **kevyt sampleriversio** on
erikseen silloin, kun halutaan jotain yksinkertaisempaa (ks. SAMPLERI.md, kitit yhteensopivia).

Ehdotettu järjestys:
1. **(Tehty v0.13.0)** **Samplet kitin sisään (upotus)** ja **kevyt sampleriversio** (`PumSampler`, sama koodi ja tilamuoto). Upotus on
   kevyen version edellytys: kitti ei saa hiljentyä, kun tiedosto siirtyy. Testi: kevyen kitti avautuu täydessä.
2. **(Tehty v0.38.0)** **Sekvensserin kellot ja pillit** (SAMPLERI.md: Sekvensseri): askelkohtaiset parametrilukot, ehdot (1:2, fill,
   ensimmäinen kerta) ja todennäköisyys askeleille, rullat ja ratchetit, mikroajoitus, raitakohtainen pituus
   (polymetria), kuvion vienti MIDInä. Logiikan kuvio askelsekvensseriin (LOGIIKKA.md).
3. **Uudelleensamplaus** padin tai kerroksen lopputuloksesta uudeksi sampleksi ja **WAVin veto DAWiin**.
4. **(Tehty v0.23.0-v0.37.0)** **Mikserin viimeistely**: mute / solo, sendien pre / post, choke häivytysajalla, padikohtainen
   velocity-käyrä, ketjupresetit ja padin snapshotit, gated reverb väylään, GR- ja tasomittarit.
5. **Kitin makrot** (kaikki decayt, kirkkaus, viritys) ja **vertailunäyte + EQ-sovitus** referenssiin.
6. **Logiikan jatko**: kaistan lähtö MIDI-nuottina, portitettu nollaus, siirtorekisteri (Turing Machine), maskibitit
   lähteestä, kaistan sävelkorkeus sanasta.
7. **Genrekohtainen satunnaistus** (F2), kun tyylipaketteja on mitattu lisää.

**Seuraavaan erään (käyttäjä 3.12.2026): käyttöliittymän värit ja selkeys.**
- Näkymä alkaa olla täysi (17" läppärillä ahdas; tulossa ultrawide). Ei karsita ominaisuuksia, mutta selkeytetään.
- Pois puhtaasta amber-tilasta: paneeleille (tai ainakin niiden reunaviivoille) eri värejä, jotka hehkuvat mustalla
  pohjalla, jotta osiot erottuvat toisistaan (esim. kerroksen ääni, sampleri, mikseri, sekvensseri omilla väreillään).
- Teemoja lisää nykyisten (AMBER, GREEN, WHITE, C64) rinnalle: 80-luvun neon (pinkki, syaani, violetti) ja muita
  tuttuja 80- ja 90-lukujen väriteemoja (esim. vektorinäyttö, VGA- / DOS-paletit, Amiga Workbench, pelikonsolit).
- Harkittavaksi: skaalautuva tai venyvä asettelu leveälle näytölle (enemmän sarakkeita rinnakkain).

**Tehty v0.20.0:** teemat NEON, MIAMI, VECTOR, VGA, AMIGA ja GAME BOY. Väriteemoissa kuusi korostusväriä alueille
(`ui::PalScope`: vasen sarake, parametrisarakkeet 1–5, näkymät; padit ja sekvensserin rivit kategorian mukaan) ja
hehkuvat paneelien reunat (CRT GLOW). Yksiväriteemat ennallaan. Leveä asettelu ultrawidelle odottaa (ei vielä).
**v0.21.0:** HOT DOG (Windows 3.1:n Hot Dog Stand, vitsi), CGA, SPECTRUM, TR-808, LCD (vaalea), SOLAR ja NORD; yhteensä 17.

**Kellon äänet rumpusyntikkaan (käyttäjä 3.12.2026):** Kello-syntikan (s2000591/kello) muodot Pumiin
rumpuääniksi, esim. PERC-malleiksi tai omaksi generaattoriksi, ja tarvittaessa hattien metallikäsittely (909-tyyppinen
osasävelten sekoitus ja suodatus), jotta sävy liukuu kellosta kohti symbaalia. Kirjattu myös kirjaston IDEAT.md:hen.
**Tehty v0.24.0 PERC-mallina KELLO** (kirjaston `kdrum::Perc`, Kellon materiaalitaulukot `kfx::modeRatio`): MATERIAL
liukuu kielestä puuhun, kirkonkelloon ja lasiin, 16 moodia; PERCin isku, rulla, sävelverho, kohina ja elävyys
toimivat sellaisenaan. Perustelu: oma generaattori olisi toistanut PERCin koko rungon. Metallikäsittely kohti
symbaalia: **tehty v0.39.0** (PERC: METAL).

Odottaa käyttäjän kuuntelua: symbaalien viritys, samplerin HQ-tila, kompressorimallien luonne, logiikan MUTATE.



## Psytrance-kick ja basso (YouTube-video, käyttäjä ja Claude, 3.12.2026)

Videon pääkohdat: kick viritetään kappaleen sävellajiin noin 45–50 Hz:iin, kickin häntä ja basso eivät saa riidellä,
vaihetta kierretään (PEQ979, Disperser), basson oskillaattori alkaa samasta kohdasta joka nuotilla.
Käyttäjän näkökulma: helpompaa on erottaa kickistä pää ja häntä, jos häntä soisi basson päällä. Molemmat ovat nyt
kokeiltavissa:

- **Tehty v0.18.0:** PSY KICK 47 ja PSY KICK HEAD (F8), PHASE-osio padin ketjussa (F12).
- **Tehty bassosyntikoihin:** oskillaattorin aloitusvaihe (ks. Happo ja Juniper).
- **Tehty v0.24.0:** masterin vaihekierto (F12 CHAIN: MASTER PHASE, ROTATE + BAND), ennen monikaistaa.
- **Tehty v0.24.0:** kick-basso-kohdistin: PHASE-osion ALIGN valitsee ROTATE-kulman, jolla padin alapää (< 200 Hz)
  summautuu toisen padin kanssa voimakkaimmin (samaan aikaan tai 1-3 kuudestoistaosaa myöhemmin).
- **Idea:** kickin sävel nuotista (KEY TRACK): kickin TUNE seuraa MIDI-nuottia, jolloin sävellajiin viritys on helppoa.


## Breakbeatit Pumilla (käyttäjä ja Claude, 3.12.2026)

Pohjana Drum & Bass Essentials -paketin mittaukset (docs/SAMPLEPAKETIT.md). Lähtökohta: **Renoise pilkkoo
breakit jo hyvin** (slice-tila, 09xx-alkukohta, retrig), joten Pumiin ei rakenneta toista pilkkojaa. Pumin
vahvuus on syntetisoitu break, jossa jokainen isku on säädettävissä ja joka kuulostaa breakilta.

1. **BREAK-kitti (lähtöpisteet ja tyyli, halpa):** F8-ryhmä DNB / JUNGLE mittauksista: lyhyt D&B-kick (140 ms,
   195 → 60 Hz), jungle-kick yläpäällä ja huoneella, sub-kick (700 ms, ~45 Hz), kirkas virveli (3,8 kHz),
   tumma jungle-virveli (2,7 kHz), haamuvirveli (sama, hiljaisempi ja lyhyempi), hatti 85 ms, ride.
   F2-tyyli DNB. Breakin "sävy" yhteisestä ketjusta: kevyt huone (ROOM), lo-fi 12 bit / 26 kHz
   (SP-1200, Akai S950), bussikompressori.
2. **Kolme voimakkuutta askeleille:** nyt 0 / 1 / 2 (pois / päällä / aksentti). Lisätään haamu (noin -15 dB):
   ilman sitä ei saa 30–45 %:n haamuiskuja. Pieni muutos sekvensseriin ja tilaan (arvot 0–3).
3. **32 askelta (2 tahtia):** lähes kaikki loopit ovat 2 tahdin mittaisia (toinen tahti vastaa ensimmäiseen).
4. **Rullat ja ratchetit askeleelle:** 2 / 3 / 4 iskua askeleen sisällä, voimakkuus nousee tai laskee. Roll-loopit ja
   jungle-virvelisarjat.
5. **Breakin ajoitus (groove-malli):** padikohtainen mikroajoitus ja swing mitatuista nopeutetuista breakeistä
   (noin 9 ms ja +9 ms swing). Ohjelmoitu DnB on ruudukossa, joten oletus pois.
6. **Aikavenytysvirveli (generaattori tai efekti):** virvelin häntä rakeistetaan kuten vanhan samplerin
   time-stretch: lyhyet toistuvat jyvät, sävyhäntä ~1 s. Kirjastoon jyväefekti, Pumiin kerroksen tai padin efekti.
7. **Break-generaattori logiikkaan:** LOGIC-moduuli osaa jo todennäköisyydet ja mutaation. Lisäys: "break-
   permutaatio": kaksiaskeleen runko pysyy, haamut, virvelisiirrot ja rullat arvotaan tahti kerrallaan.
   MIDI-slotit (v0.13) voivat vaihtaa runkoa lennossa (two-step, amen-tyyppinen, jump up).
8. **Vienti Renoiseen:** valmiin breakin renderöinti WAViksi jo onnistuu (F-tallennus); lisäys olisi
   iskukohtien merkintä (cue-pisteet), jolloin Renoise pilkkoo sen suoraan oikeista kohdista.

Ehdotettu järjestys: 1 ja 2 (heti kuultava hyöty), sitten 3 ja 4, sitten 6, sitten 7, sitten 5 ja 8.

**Toteutettu v0.19.0:ssa (käyttäjä: "aloita tekemään koko pakettia"):**
1. F8 DNB / JUNGLE (11, RenderTest mittauksia vasten) ja F2-tyyli. 2. Haamu (velocity 0,45 ja -8 dB). 3. 32 askelta
(Kit::seqLen, tila "steps" + vanha "seq"). 4. Rullat x2–x4 ja crescendo. 5. GROOVE (BREAK-taulukko nopeutetuista
breakeistä). 6. STRETCH padin ketjussa (kirjaston `Stretch.h`), TIME STRETCH SNARE lataa padin asetukset.
7. BREAK-generaattori (5 tyyliä, vaihtelu) ja VARY soittoon; generointi ja DNB-äänet kumottavissa. 8. SAVE LOOP:
cue-pisteet ja smpl-luuppi. Huom: Renoise ei ilmeisesti lue WAVin cue-pisteitä slice-merkeiksi (foorumit), mutta
luuppi on tarkalleen kuvion mittainen, joten tasajako osuu askeliin.

Ei vielä: MIDI-slotit vaihtamaan break-runkoa lennossa (tarvitsisi useamman kuvion pankin), padikohtainen groove.


## Uusia ideoita mittauksista ja muuten (Claude, 3.12.2026; ei toteutettu, odottaa käyttäjän päätöstä)

Mittauksista (docs/SAMPLEPAKETIT.md, Syvempi mittaus):
1. **Virvelin WIRE DAMP:** maton suotimen taajuus laskee iskun jälkeen, jolloin häntä tummenee kuten oikeissa
   virveleissä (nyt häntä kirkastuu, kun runko sammuu ja kohina jää).
2. **Tiivis virveli / taputus (BODY HOLD tai DENSITY):** oikeissa moderneissa virveleissä ensimmäiset 5 ms ovat
   5–10 % energiasta, Pumissa vähintään noin 25 %. Lyhyt pito tai pehmeä kyllästys ennen vaimenemista; vaihtoehtona
   lähtöpiste lataa padin kompressorin (kuten TIME STRETCH SNARE lataa venytyksen).
3. **Hatin DECAY CURVE** jatkuvana (kupera … eksponentti … kovera) EXP / LINEAR -valinnan tilalle tai rinnalle.
4. **Hatin ja symbaalin WIDTH:** osasävelet hajautetaan vasemmalle ja oikealle, isku pysyy keskellä (häntä leveämpi).
5. **Taputuksen SMEAR:** purskeiden välit täyttyvät (lyhyt diffuusio), jolloin taputus on "märempi" ilman huonetta.
6. **PHASE AUTO:** etsii vaihekierron, jolla huippu on pienin (epäsymmetrinen aaltomuoto vie tilaa; trance-paketin
   kickeissä huippujen suhde jopa 1 : 2). Sopii sampleriin ja F12:n PHASE-osioon; näyttää säästetyt desibelit.
   **Tehty v0.24.0** (F12 CHAIN: PHASE-osion AUTO; padin koko ketju, myös samplerikerrokset).
7. **MATCH (uudelleensynteesi):** pudota sample padille, Pum hakee generaattorin parametrit, joilla mitat osuvat
   lähimmäs (sama koordinaattihaku kuin tämän päivän sovituksissa). Ensin komentorivityökaluna, sitten napiksi.
8. **Kickin tasainen runko:** lähtöpisteisiin HOLD 20–30 ms -versiot (PSY, TRANCE, DNB) kuunneltavaksi. **Tehty v0.39.0** (KICK HOLD).

Muuta:
9. **Kuviopankit A–H** ja MIDI-nuotilla vaihto (runko, fill, breakdown); breakbeat-paketista jäänyt.
10. **Oma teema asetustiedostosta:** neljä perusväriä ja kuusi korostusväriä heksakoodeina, ei editoria.
11. **Vertailukuuntelu (REF):** samplerikerroksen ja syntetisoidun kerroksen A / B samalla padilla tasot täsmäten,
    jotta sovituksen kuulee eikä vain mittaa.
12. **Ghost-automaatti virvelille:** haamuiskun voimakkuus vaikuttaa myös SNAPiin ja maton pituuteen (hiljainen
    haamu on myös lyhyempi ja pehmeämpi), nyt vain taso ja VEL > WIRES. **Tehty v0.24.0:** virvelin GHOST FEEL.


## Uusien ominaisuuksien korostus (käyttäjä 4.12.2026, pysyvä käytäntö)

Testauksen helpottamiseksi **jokainen uusi ominaisuus merkitään käyttöliittymässä** (NEW-merkki ja kirkas
reunaviiva). Näin toimitaan aina jatkossakin:
- Uusi ominaisuus lisätään `Source/Uutta.h`:hon (kerroksen, padin ketjun tai mikserin indeksi tai avain muille
  käyttöliittymän kohdille), ja sen piirtokohta kutsuu `ui::newBadge` / `BarRow::fresh`.
- Kun tehdään seuraava versio, edellisen version merkinnät poistetaan ja `kVersion` päivitetään.
- SETUP: NEW MARKERS ON / OFF (koneen asetus, oletus ON). Merkinnät eivät vaikuta ääneen eivätkä tilaan.

## Pumin tarkoitus (käyttäjä 3.12.2026)

- **Pum (täysversio) on ennen kaikkea kokeilualusta.** Sen on tarkoitus mahdollistaa kaikenlainen kokeilu, eikä
  suunnittelu ole tuottavuuslähtöistä. Siksi esim. helppo vienti sampleksi (F10, F3) on ollut mukana alusta asti:
  kokeilun tulos otetaan talteen ja käytetään muualla. Ominaisuuksia saa olla paljon, ja täysi käyttöliittymä on
  hyväksytty hinta. Uusien ominaisuuksien hamstraamista kuitenkin vältetään generaattorimuutosten (v0.22) jälkeen.
- **Pum Lite / Pum Sampler: tuottavuus ensin.** Kevyessä versiossa jokaisen lisättävän ominaisuuden kohdalla
  harkitaan, käyttääkö käyttäjä sitä oikeasti. Ei lisätä mitään vain siksi, että se on täysversiossa.

**Tehty v0.22.0 (ideat 1–5 yllä):** virvelin WIRE DAMP ja HOLD (kirjaston `Snares.h`), hatin DECAY CURVE ja WIDTH,
taputuksen SMEAR. Kaikki oletuksena 0 = ennallaan. Sovitetut lähtöpisteet käyttävät niitä: virvelin iskun osuus
energiasta DNB 9 % (mitattu 8), TECHNO 18 % (23), TRANCE 15 % (20); hattien verhot osuvat mitattuihin
(-20 / -40 / -60 dB) muutaman prosentin tarkkuudella.

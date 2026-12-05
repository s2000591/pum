# Pum

Rumpusyntikka äänisuunnitteluun (VST3 + Standalone, Windows). Ei geneerinen rumpukone, vaan tarkka säätö
ja nopea tapa tehdä omia rumpunäytteitä: soita, säädä, paina **F10**, ja WAV on kansiossa nimellä
`clap001.wav`, `clap002.wav` … ilman yhtään dialogia.

Ulkoasu on 80-luvun pääte: musta pohja, meripihkan värinen fosforiteksti (myös vihreä, valkoinen, C64 ja Game Boy).
Väriteemoissa **NEON**, **MIAMI**, **VECTOR**, **VGA** ja **AMIGA** jokainen paneeli saa oman värinsä (padit kategorian
mukaan, parametrisarakkeet, näkymät, sekvensserin rivit), ja paneelien reunat hehkuvat, kun CRT GLOW on päällä
(F11 SETUP > THEME ja CRT GLOW).

![NEON-teema](samples/teema_neon.png)

![MIAMI, VECTOR, VGA ja AMIGA](samples/teemat.png)

Lisäksi HOT DOG (Windows 3.1:n Hot Dog Stand), CGA, SPECTRUM, TR-808, LCD (vaalea), SOLAR ja NORD:

![Lisää teemoja](samples/teemat2.png)

![Käyttöliittymä](samples/kayttoliittyma.png)

Suunnitelma: [docs/SUUNNITELMA.md](docs/SUUNNITELMA.md)

## Versio 0.3: runko, taputus-, symbaali- ja bassorumpugeneraattori

- 16 padia (MIDI C1–D#2), jokaisessa 1–4 kerrosta, kategoria (tiedostonimi), taso, panorointi, choke-ryhmä.
- **Taputusgeneraattori**
  - kohina: valkoinen, vaaleanpunainen, ruskea, velvet, rätinä, metalli (808-hatin kuusi kanttiaaltoa),
    NES-LFSR pitkä ja lyhyt; kaksi lähdettä sekoitettavissa; bittimurska ja näytetaajuuden pudotus
  - taputtajat 1–8: ajallinen, sävyn, tason ja stereon hajonta, oma kämmenresonanssi, siemen (= porukka)
  - purskeet 1–8: väli, skew, tasokallistus, pituus, sävysiirto, kynnystila (Doepfer A-143-1 -henkinen
    ketju); purskepylväät vedettävissä aikajanalla
  - suotimet: ylipäästö → runko (puhdas BP, SEM, Polivoks, MS-20 HP, Wasp, Steiner-Parker, Serge tai
    11 Z-plane-kuutiota) → lovi → alipäästö, sävy siirtää kaikkea, suodinverho
  - häntä omalla suotimella, swell (käänteinen imu), huone ja portti (80-luvun gated)
  - transientti, pedaalisärö (RAT, TS808, Big Muff …), exciter, Haas, leveys, kampa
  - elävyys: joka isku hieman erilainen (ajoitus, sävy, taso, purskeet), velocity → taso ja sävy
- Kolme piirrettävää verhoa: BURST, TAIL, FILTER (16 pistettä, käyrät).
- Rumpualueen vartija: kovat rajat, tyypillinen alue palkissa, RAND pysyy alueella, lukitukset.
- **F10** tallentaa juuri kuullun iskun, **F3** kahdeksan variaatiota. Kansio vaihdetaan asetuksista (F11).
- Pieni 16 askeleen sekvensseri (F5, F9), seuraa isännän tempoa.
- Yleiskäyttöiset osat (kohinalähteet, piirrettävä verho, murska, pieni huone) ovat kirjastossa: `kirjasto/include/Drums.h`.

## Symbaaligeneraattori (CYMBAL)

909-tyyppiset hatit, crash ja ride ilman näytteitä (kirjaston `kdrum::RomCymbal`, kalibroitu oikeisiin
TR-909-näytteisiin). Ketju kuten 909:ssä: tiheä metalliydin renderöidään 6-bittiseen ROMiin omalla
näytetaajuudellaan, soitetaan ilman jälkisuodinta (peilikuvat = "heleys"), sitten VCA, ylipäästö ja alipäästö.

![Symbaali](samples/symbaali.png)

### Miten 909-hatti syntyy

Oikeassa 909:ssä hatti on lyhyt 6-bittinen äänite oikeasta pellistä, joka soitetaan muistipiiriltä. Malli rakentaa
saman äänitteen laskemalla, ilman näytteitä:

1. **Tausta.** Tuhat siniääntä eri taajuuksilla soi yhtä aikaa. Jokainen huojuu hieman sekä vireessä että
   voimakkuudessa, joten summa kuulostaa metalliselta sihinältä eikä soinnulta.
2. **Hatin "sävel".** Päälle tulee 64 voimakkaampaa siniääntä, joiden taajuudet ja voimakkuudet on mitattu oikeasta
   909:stä. Niistä hatin tunnistaa 909:ksi.
3. **Vaimeneminen kaistoittain.** Jokainen taajuusalue häipyy omaa mitattua tahtiaan: matala keskialue on iskussa
   vahva ja katoaa nopeasti, diskantti soi tasaisesti loppuun.
4. **Isku.** Alku noudattaa mitattua muotoa: kevyt kosketus, napsahdus, lyhyt notkahdus, ja täysi ääni noin
   3 millisekunnin kohdalla. Diskantti on ensimmäiset 40 ms hieman koholla.
5. **Äänite muistiin.** Tulos pakataan karkeaksi 6-bittiseksi äänitteeksi noin 31 kHz:n näytetaajuudella. Tästä
   tulee 909:n rakeisuus.
6. **Soitto.** Äänite soitetaan porrastettuna ilman pehmentävää suodinta, jolloin ylimpiin taajuuksiin syntyy
   909:lle ominainen heleä "peilikuva". Vasta tämän jälkeen ääni vaimennetaan, joten rakeisuus hiljenee äänen
   mukana eikä jää suhisemaan häntään.

Vaiheet 1–5 lasketaan kerran, kun säädintä käännetään. Jokainen isku soittaa saman äänitteen, aivan kuten oikeassa
koneessa. Tekninen kuvaus, mittaukset ja säätömuistiinpanot: `lib/kirjasto/docs/avoin-hatti-909.md`. Suljettu hatti on oma äänitteensä (ei avoimen hatin alku) ja sovitettu samalla tavalla; crash ja ride käyttävät vielä yksinkertaisempaa versiota samasta ketjusta.

Osasävelten aaltomuodon voi vaihtaa (CORE: WAVE = SINE / TRI / SQUARE / SAW). SINE on 909. Kanttiaalto vähillä osasävelillä (MODES 6–40) on 808-tyyppinen oskillaattoripankki, monilla karkea metalli. PARTIALS +/- säätää mitattujen 909-osasävelten tasoa, SPLASH +/- iskun diskanttiroisketta, ja GRIT TAIL palauttaa 6-bittiseksi kohinaksi hajoavan hännän.


- **CYMBAL**: TYPE (909 CLOSED / OPEN / CRASH / RIDE; vaihto lataa tyypin 909-arvot), TUNE (909:n tapaan
  ROMin soittonopeus; tooltipissä nupin asennot puolisävelinä), TONE, TILT, SEED
- **CORE**: METAL (osasävelet vs. kohina), MODES, BELL, DARKEN, CORE DECAY, ROM LEN, ROM RATE, BITS
- **MOTION**: SHIMMER, FM SHARE, SWING (heilahdus), BLOOM
- **STRIKE**: HIT (jysähdys), CLICK (kapula), ATTACK (pehmeä alku)
- **AMP**: DECAY, DECAY SHAPE (EXP / LINEAR), HP, LP, velocity → taso ja decay, tasovaihtelu
- Oikean yläkulman näkymä näyttää VCA-käyrän desibeleinä ja kohdan, jossa ROM loppuu.
- Sama pad soi alusta uudelleen (kuten 909), choke-ryhmä katkaisee avoimen hatin 10 ms:ssa.
- ROMit rakennetaan taustalla (4–30 ms / ROM) aina, kun ROMiin vaikuttava säädin muuttuu; äänisäie vain kopioi
  valmiin ROMin, joten säätäminen soiton aikana ei napsu.

Uuden kitin padit 13–16 ovat 909 CLOSED, OPEN (choke 1), CRASH ja RIDE. Kerroksen oikean klikkauksen
valikossa on *Init cymbal*.

Esimerkki: [groove 128 BPM](samples/cymbal_groove.mp3) (909-lähtöpisteen taputus, suljettu/avoin hatti chokella,
ride ja crash).

## Bassorumpugeneraattori (KICK)

![Kick](samples/kick.png)

Kirjaston `kdrum::Kick`: kahdeksan rungon mallia ja yhteinen ketju (isku, knock, sub, särö, suotimet, rumble).

- **KICK**: MODEL (SINE, 909, 808, FM, MEMBRANE, NES, GB, HARD; vaihto lataa mallin lähtöarvot), TUNE
  (sävelen nimi ja taajuus, esim. `F#1 46.2 Hz`), SNAP tasavireiseen, PHASE (alkuvaihe)
- **PITCH**: kaksi pudotusta, FOLLOW (sävel seuraa tasoa kuten kalvon jännitys), velocity → pudotus
- **MODEL**: SHAPE, FM RATIO / INDEX / DECAY, MODES ja PORT (kalvo), CHIP WAVE (GB)
- **AMP**: attack, hold, decay millisekunteina tai **kuudestoistaosina tempon mukaan** (psy: kick loppuu ennen
  bassoa), CURVE (punch), velocity → taso
- **CLICK** (PULSE, NOISE, IMPULSE, BEATER, **TICK** = 2010-luvun sävelletty klikki, TICK DROP), **OFFSET**
  (isku ennen tai jälkeen rungon), **KNOCK** (iskettävä resonanssi), **SUB**, **DRIVE** (rungolle ja
  lähtöön), **OUT** (LP, HP), **RUMBLE** (kaiku, alipäästö, duckaus)
- Oikean yläkulman näkymä näyttää sävelen (log Hz) ja tason käyrät.
- 909-malli on mitattu Rob Royn 909-sarjasta: alku ~270 Hz, loppu ~49,4 Hz, TUNE-nuppi muuttaa vain pudotuksen
  nopeutta (8–30 ms), DECAY-nuppi 80–635 ms. Tooltipeissä on nuppien vastineet.

Uuden kitin padit 9–12 ovat 909 KICK, 808 KICK, PSY KICK ja RUMBLE KICK. Sekvensserissä on valmiina kick
neljäsosin ja suljettu hatti välikahdeksasosin. Kerroksen valikossa on *Init kick*.

Esimerkki: [kolme groovea](samples/kick_grooves.mp3) (909 KICK 125 BPM, PSY KICK 145 BPM, RUMBLE KICK 130 BPM).

## Virveligeneraattori (SNARE)

Virveli ilman näytteitä (kirjaston `kdrum::Snare`). Runko on kuusi pyöreän kalvon moodia, joiden sävel putoaa iskun
hetkellä; matto on suodatettua kohinaa. Säätimet osioittain:

- **SNARE:** TUNE, NOTE +/- (viritys puolisävelinä, matto pysyy paikallaan), PITCH DROP, DROP TIME, POSITION
  (lyöntikohta: keskellä tumma ja kuiva, kehällä soiva ja ohut), RIM (kanttilyönti).
- **BODY:** BODY, BODY DECAY, OVERTONES, SNAP.
- **WIRES:** WIRES, WIRE DECAY, WIRE FREQ, WIRE TONE sekä ehdollinen matto: RATTLE (0 % = matolla oma verho, 100 % =
  matto rämisee vain, kun kalvon liike ylittää kynnyksen), THRESHOLD ja BUZZ (räminä sykkii kalvon tahdissa). RATTLE
  täysillä räminän pituus tulee iskun voimasta ja BODY DECAYsta, ei WIRE DECAYsta.
- **BURSTS:** BURSTS ja SPACING (maton kohina 1–4 purskeena kuin taputuksessa).
- **ROM:** BITS ja ROM RATE (koko ääni näytekoneen tapaan kvantisoituna; hiljainen häntä katkeaa kuten oikeissa).
- **OUT:** DRIVE, HP, LP, WIDTH, VEL > LEVEL, VEL > WIRES.

Kuva oikealla ylhäällä näyttää rungon (kirkas) ja maton (himmeä) verhot desibeleinä.

## Taputuksen uudet ominaisuudet

- **909 METAL** (NOISE: SOURCE A / B): purskeiden sisältö on 909-hatin metallia kohinan sijaan. METAL TUNE virittää.
- **CHORD** (CHORD MIX, NOTE, TYPE, RING): purskeet herättävät viritetyt resonaattorit. Lyhyellä RINGillä sävytetty
  taputus, pitkällä soiva kello. TYPE: NOTE, FIFTH, MAJOR, MINOR, SUS4, OCTAVES.
- **VEL > CROWD:** velocity ohjaa taputtajien määrää ja hajontaa (hiljaa yksi käsipari, täysillä koko joukko).

## Sampleri (SAMPLE)

![Sampleri](samples/sampleri.png)

Viides generaattori: sample kerrokseen. Lataus LOAD-napilla tai pudottamalla tiedosto samplepaneeliin tai padille.
Paneelissa aaltomuoto vedettävine alku-, loppu- ja jakokohtineen sekä analyysi (perussävel nuottina, huippu, RMS,
transientin loppu). Pääominaisuus on **iskun ja rungon jako** ajan (TIME) tai taajuuden (FREQ) mukaan: isku ja runko
omilla tasoillaan, kummallakin oma ketju (**HIT CHAIN**, **BODY CHAIN**: kolmikaistainen EQ, kompressori ja clipperi),
TIME-jaossa iskulla oma sävel ja ajoitus, ja kummankin voi kuunnella erikseen. Lisäksi sävel ja sävelverho,
interpoloinnin **laatukytkin** (PITCH > QUALITY: NORMAL, HQ, VINTAGE), AHD-verho, suodin verhoineen, särö ja lo-fi.
Samplet ja synteesi toimivat samassa padissa eri kerroksissa. Tarkemmin ja moduulin rajat:
[docs/SAMPLERI.md](docs/SAMPLERI.md) (Toteutettu).

**Selain** (samplepaneelin BROWSE tai Ctrl+B): paikat (koti, työpöytä, dokumentit, lataukset, musiikki, Pumin
tallennuskansio, levyt ja omat suosikit ADD PLACE -napilla), kansiot ja äänitiedostot luonnollisessa järjestyksessä.
Tiedoston valinta lataa sen padiin ja soittaa padin koko kerrosketjun läpi (AUTO PLAY), joten nuolinäppäimillä voi
käydä kansion läpi kuunnellen. Enter tai tuplaklikkaus avaa kansion, Backspace tai vasen nuoli menee ylös. Selain
lataa nykyisen padin valittuun SAMPLE-kerrokseen (tai ensimmäiseen tyhjään) ja säilyttää kerroksen säätimet.
**< >** samplepaneelissa (pikanäppäimet [ ja ]) vaihtavat saman kansion edelliseen tai seuraavaan samplea.

**Analyysi** näyttää loppusävelen, liu'un alkusävelen (kickit ja tomit) ja iskun lopun; kohinaäänillä (hatit,
symbaalit) ei ole jakoa, ja AUTO SPLIT kytkee sen silloin pois. **LO-FI**-nappi valitsee konehahmon: näytetaajuus
mitatun 80-luvun koneen kaistasta (R-50E, HR-16B, P20, XE8, 505, RX11, RY8) tai 707:n 6 bittiä.

![Selain](samples/selain.png)

## Pum Sampler (kevyt versio)

Erillinen plugin **Pum Sampler** samasta koodista: SAMPLE-generaattori, kaikki efektit ja mikseri (F12), ei
synteesigeneraattoreita eikä sekvenssereitä (STEP, LOGIC, MIDI-paikat). Padit alkavat tyhjinä SAMPLE-kerroksina, F8 tyhjentää kerroksen. **Kitit ovat yhteensopivia**:
Pum Samplerin kitti avautuu täydessä Pumissa ja soi samoin, ja täyden Pumin kitti kulkee Pum Samplerin kautta
muuttumattomana (sen synteesikerrokset soivat, mutta näkyvät nimellä FULL PUM eikä niitä muokata). Samplet
upotetaan kittiin (F11 SETUP > EMBED SAMPLES), joten kitti on ehjä, vaikka tiedostot siirtyisivät.

## Mikseri (F12 MIX)

![Mikseri](samples/mikseri.png)

Jokainen padi kulkee oman ketjunsa läpi, ja padit summautuvat väylien kautta masteriin. Kaikki on mukana
**WAV-tallennuksessa** (F10 ja F3), joten kaiun häntä ja masterin käsittely tallentuvat samplen mukana.

- **Padin ketju** (valitun padin): parametrinen **EQ** kolmella kaistalla (LOW CUT, LOW SHELF, PEAK, HIGH SHELF,
  HIGH CUT). Käyrää muokataan vetämällä pisteitä: vaaka = taajuus, pysty = vahvistus, rulla = Q, tuplaklikkaus =
  0 dB, oikea klikkaus = tyyppi. Käyrä lasketaan samoista kertoimista kuin ääni. Sen jälkeen **kompressori** ja
  **clipperi**, ja lopuksi **sendit** kaiku- ja viiveväylälle. Ketjun alussa **STRETCH** (vanhan samplerin rakeinen
  aikavenytys: jungle-virvelin surisevan sointuva häntä; STRETCH 1–8, GRAIN, MIX, JITTER; jokainen isku venytetään
  alusta) ja EQ:n jälkeen **PHASE** (ROTATE, DISPERSE, BAND).
- **Kompressorin mallit:** CLEAN, FET (1176-henkinen), FET ALL (1176:n kaikki napit), OPTO (LA-2A-henkinen,
  kaksivaiheinen palautuminen ja muisti), VCA BUS (SSL-väylä-henkinen, auto-release) ja VARI-MU (Fairchild-henkinen,
  suhde kasvaa tason mukana). Samat nupit kaikissa; vaimennus näkyy otsikon GR-lukemana.
- **Kaikuväylä:** ROOM, PLATE tai HALL kirjastosta (koko, decay, sävy, taso). **Viiveväylä:** tempoon tahdistettu
  1/32–1/2 (myös tripletit ja pisteelliset), feedback, sävy, STEREO / PING-PONG / CROSS.
- **Master:** monikaista (LOW, MID, HIGH, SPEED, MIX sekä jakotaajuudet ja malli) → kompressori → limitteri
  (DRIVE, katto -0,3 dBFS).
- **Ketjupresetit** (v0.37, nappi CHAIN PRESETS): kopioi / liitä ketju toiselle padille tai kaikille saman kategorian
  padeille, tehdaspresetit (PSY KICK, HOUSE CLAP ROOM, HAT CRISP, 80S GATED SNARE, JUNGLE STRETCH, LO-FI CRUNCH,
  PARALLEL PUNCH, DISPERSE ZAP, TIGHT & DRY, CLEAN) ja omat presetit. Oma tallennus ilman dialogia:
  `Dokumentit/Pum/chains/<padin nimi>-chain001.pumchain` (nimeä tiedosto halutessasi uudelleen). Ketjuun eivät kuulu
  lähtö, mute / solo, kanavaryhmä, sidechainin lähde eikä choke.
- **Paluuväylien sidechain** (v0.39, F12 MIXER: REV- ja DLY-liuskan SC SRC ja SC DEPTH): kaiku tai viive vaimenee
  valitun padin iskusta samalla verholla kuin padien sidechain. Mikserin liuskoissa SC-palkki mittarin vasemmalla.
- **CHOKE FADE** (v0.37, CLIP-osio): kun saman choke-ryhmän toinen padi iskee, tämä padi häivytetään asetetussa ajassa
  (esim. avoin hatti 40–150 ms). 0 = nopea katkaisu kuten ennen.
- **Multi-outit:** padin OUTPUT = MAIN tai OUT 2–8. Väylät otetaan käyttöön isännässä (Renoisessa instrumentin
  lähdöt). Multi-outin padi ohittaa masterin; sendit soivat pääväylällä.

Neutraaleilla asetuksilla padi summautuu suoraan ilman laskentaa, ja vanhat kitit soivat kuten ennen.

## Oheisrummut (PERC)

![Oheisrummut](samples/oheisrummut.png)

Kuudes generaattori: perkussiot modaalisynteesillä (kirjaston `kdrum::Perc`). Isku herättää vaimenevat moodit
mallin mukaan, lisäksi kohinapurske ja sävelverho. Mallit: **KLOP** (puupalikka), **KLIP** (klaavit), **KLUP**
(vesipisara, sävel nousee), **KLONK** (peltipurkki), TOM, CONGA, BONGO, TABLA, COWBELL (808), BELL (agogo),
MARIMBA, TRIANGLE ja SHAKER. Säätimet: sävel, decay, sävy, hajonta (materiaali), vaimennus, kapulan kovuus,
lyöntikohta, sävelverho, kohina, **ROLL** (2-5 iskua: klop-klop-klop), **LIFE** (käsin soitettu vaihtelu), leveys,
särö ja suotimet. Oikean yläkulman kuva näyttää mallin moodit. 21 lähtöpistettä PERC-valikossa.

## Sekvensseri ja breakbeatit (F5)

Askeleella on neljä tilaa: isku, **aksentti** (Shift+klikkaus), **haamu** (Alt+klikkaus; noin 10–14 dB hiljaisempi)
ja tyhjä. Oikea klikkaus avaa valikon: voimakkuus ja **rullat** x2–x4 (myös voimistuva). **STEPS 16 / 32**: kaksi
tahtia (DnB- ja jungle-breakit ovat yleensä kahden tahdin mittaisia). **GROOVE**: mikroajoitus mitatuista
nopeutetuista funk-breakeistä. **VARY**: soitto vaihtelee tahti kerrallaan (haamut, virvelin tuplaiskut, joka
neljännen tahdin fill-rulla) padin kategorian mukaan; itse kuvio ei muutu.

**Askelpaneeli** (v0.38, SEQ-sivulla verhoeditorin paikalla): klikattu askel valitaan (Ctrl-klikkaus valitsee
muuttamatta askelta). Paneelissa:

- **PROBABILITY**: todennäköisyys, jolla askel soi (ruudukossa haaleampi).
- **CONDITION**: 1:2 … 4:4 (soi raidan B kierroksen jaksossa kierroksella A), FILL / NOT FILL, FIRST / NOT FIRST.
  **FILL**-nappi tai **AUTOFILL** (joka 2., 4. tai 8. kierros) kytkee fillin.
- **MICRO**: mikroajoitus ±50 % 16-osasta (ruudukossa askel siirtyy sivulle).
- **ROLL HITS** 1–8, **ROLL TIME** (EVEN / ACCEL / DECEL) ja **ROLL VELOCITY** (FLAT / CRESC / DECRESC).
- **TRACK LENGTH**: padin raidan oma pituus 1–32 (polymetria); ruudukossa rajaviiva ja raidan oma soittokohta.
- **LOCK 1–4** (parametrilukot): askeleen taso, panorointi, velocity tai minkä tahansa kerroksen parametri vain
  tämän askeleen ajaksi. Ruudukossa merkki askeleen oikeassa yläkulmassa (ehto / todennäköisyys: vasemmassa).
- **CLEAR STEP** ja **TO ALL HITS** (kopioi asetukset raidan kaikille iskuille).

**MIDI**-nappi: kuvio MIDI-tiedostoksi ilman dialogia (`Dokumentit/Pum/midi/pattern001_120bpm.mid`); napista
vetämällä tiedoston voi pudottaa DAWiin. Nuotit C1 + padi, mukana velocity, swing, groove, mikroajoitus ja rullat;
pituus kunnes raitojen pituudet ja ehdot palaavat alkuun (enintään 64 tahtia). Parametrilukot eivät siirry MIDIin.
SAVE LOOP tallentaa kuvion ensimmäisen kierroksen (1:N-ehdoista ne, jotka soivat ensimmäisellä kierroksella).

**BREAK**-nappi: kuvion generointi tyyleillä TWO-STEP, JUNGLE, JUMP UP, AMEN-STYLE ja ROLLER (padit kategorian
mukaan: kick, virveli tai taputus, toinen virveli = haamut, hatti, symbaali), DNB-äänet padeille 1–6, **SAVE LOOP**
ja yhden tason kumoa. **F10 sekvensserinäkymässä** tallentaa kuvion luupiksi (`loopNNN_174bpm.wav`): tarkalleen
kuvion mittainen, hännät kiertyvät alkuun, cue-pisteet iskujen kohdalla ja luuppimerkit. Renoisessa tasajako 16 tai
32 osaan osuu suoraan askeliin.

Esimerkki: [AMEN-STYLE, 174 BPM, DNB-äänet](samples/159_dnb_break_amen.mp3) (generoitu, groove 50 %, viimeisenä
aikavenytetty virveli).

## Logiikkasekvensseri (LOGIC)

![Logiikkasekvensseri](samples/logiikka.png)

Sekvensserisivun (F5) toinen välilehti: rytmejä Boolen logiikalla Biopower Audio Cerebellumin ja Xaoc Devicesin
Leibniz-järjestelmän hengessä. Kahdeksanbittinen laskuri (lisäys, kierto, bittien kääntö ja maskaus), 3 × 4
-matriisi (rivit kuuntelevat sarakkeita, AND / XOR / OR, jakajat BIN / DIV / LATCH, NOT) ja kahdeksan kaistaa, jotka
soittavat padeja. Kuvio näkyy 64 askelta eteenpäin ja päivittyy heti. Kahdeksan esimerkkiä (EXAMPLES), RANDOM ja
UNDO. Oletuksena pois päältä. Tarkka kuvaus ja moduulin rajat: [docs/LOGIIKKA.md](docs/LOGIIKKA.md).

**Satunnaisuus:** kaistakohtainen PROB (iskun todennäköisyys) ja VEL+- (velocityn vaihtelu), sekä MUT ja DEPTH:
1–8 tahdin välein yksi logiikan asetus muuttuu satunnaisesti, ja DEPTH rajaa voimassa olevat muutokset (vanhin
palautuu). Tallennettu asetus ei muutu.

**MIDI-paikat** (MIDI SLOTS): kahdeksan tallennettua logiikka-asetusta, joita isännän nuotti soittaa (oletus C1–G1,
padit alkavat C2:sta). Paikka soi isännän nuottien, STEP-sekvensserin ja pää-LOGICin rinnalla, myös ilman
transporttia. HOLD tai LATCH, RESTART tai SYNC. Shift- tai oikea klikkaus tallentaa, klikkaus lataa, ctrl tyhjentää.

## Kompressori ketjun lopussa

MASTER-osiossa **COMP** ja **COMP SPEED**: pieni väyläkompressori (kirjaston `kfx::Kompressori`,
automaattinen tasonkorjaus) kittiä kuunneltaessa, ettei testaamiseen tarvita erillistä efektiä. 0 % = pois.
Vaimennus näkyy MASTER-otsikossa. Ei vaikuta F10/F3-tallennuksiin.

## Lähtöpisteet ja näytteet

42 taputusta genreittäin, 14 symbaalia ja 20 kickiä (F8). Jokaisesta neljä iskua: elävyys kuuluu, viimeinen on hiljaisempi.

- **INIT**: [INIT](samples/00_init.mp3)
- **CLASSIC**: [808](samples/01_808.mp3) · [909](samples/02_909.mp3) · [LINN](samples/03_linn.mp3) · [707](samples/09_707.mp3) · [DMX](samples/10_dmx.mp3) · [SP-1200](samples/11_sp-1200.mp3)
- **ACOUSTIC**: [CROWD](samples/04_crowd.mp3) · [SOLO HAND](samples/12_solo_hand.mp3) · [CUPPED](samples/13_cupped.mp3) · [FLAT SLAP](samples/14_flat_slap.mp3) · [STADIUM](samples/15_stadium.mp3) · [FINGER SNAP](samples/16_finger_snap.mp3)
- **80S**: [GATED 80S](samples/17_gated_80s.mp3) · [REVERSE](samples/18_reverse.mp3) · [POWER CLAP](samples/19_power_clap.mp3)
- **CHIP**: [CHIP NES](samples/05_chip_nes.mp3) · [GAME BOY](samples/20_game_boy.mp3) · [C64](samples/21_c64.mp3) · [AMIGA](samples/22_amiga.mp3)
- **DNB / JUNGLE** (mitattu, docs/SAMPLEPAKETIT.md): DNB KICK, JUNGLE KICK, JUMP UP KICK, SUB KICK, DNB SNARE, JUNGLE SNARE, GHOST SNARE, TIME STRETCH SNARE (lataa myös padin STRETCH-asetukset), DNB HAT, JUNGLE HAT, JUNGLE RIDE
- **TECHNO**: [TECHNO METAL](samples/06_techno_metal.mp3) · [WAREHOUSE](samples/23_warehouse.mp3) · [MINIMAL CLICK](samples/24_minimal_click.mp3) · [INDUSTRIAL](samples/25_industrial.mp3) · [HARD TECHNO](samples/26_hard_techno.mp3)
- **HOUSE**: [GARAGE](samples/27_garage.mp3) · [DEEP HOUSE](samples/28_deep_house.mp3) · [DISCO](samples/29_disco.mp3)
- **GOA / PSY**: [GOA](samples/08_goa.mp3) · [PSY TIGHT](samples/30_psy_tight.mp3) · [FULL-ON](samples/31_full-on.mp3) · [DARK PSY](samples/32_dark_psy.mp3)
- **TRAP / HIPHOP**: [TRAP STACK](samples/07_trap_stack.mp3) · [LOFI HIPHOP](samples/33_lofi_hiphop.mp3) · [BOOM BAP](samples/34_boom_bap.mp3) · [DRILL](samples/35_drill.mp3)
- **909 B (ROB ROY)** (CLASSIC-valikossa): [kuuntele](samples/76_909_b_rob_roy.mp3)
- **CYMBAL**: [909 CLOSED](samples/42_909_closed.mp3) · [909 OPEN](samples/43_909_open.mp3) · [909 CRASH](samples/44_909_crash.mp3) · [909 RIDE](samples/45_909_ride.mp3) · [OPEN A (RAW)](samples/46_open_a_raw.mp3) · [OPEN B](samples/47_open_b.mp3) · [OPEN C](samples/48_open_c.mp3) · [OPEN D](samples/49_open_d.mp3) · [DARK CLOSED](samples/50_dark_closed.mp3) · [PEDAL](samples/51_pedal.mp3) · [LONG OPEN](samples/52_long_open.mp3) · [LOFI HAT](samples/53_lofi_hat.mp3) · [CHINA](samples/54_china.mp3) · [RIDE BELL](samples/55_ride_bell.mp3)
- **HAT**: [909 OPEN SHORT](samples/77_909_open_short.mp3) · [909 HALF OPEN](samples/78_909_half_open.mp3) · [909 TIGHT](samples/79_909_tight.mp3) · [909 OPEN LOW](samples/80_909_open_low.mp3) · [909 CLOSED LOW](samples/81_909_closed_low.mp3) · [909 CLOSED HIGH](samples/82_909_closed_high.mp3) · [808 CLOSED](samples/83_808_closed.mp3) · [808 OPEN](samples/84_808_open.mp3) · [NOISE HAT](samples/85_noise_hat.mp3) · [12-BIT HAT](samples/86_12-bit_hat.mp3) · [PSY HAT](samples/87_psy_hat.mp3) · [GOA OPEN](samples/88_goa_open.mp3) · [MINIMAL TICK](samples/89_minimal_tick.mp3) · [HOUSE OPEN](samples/90_house_open.mp3) · [SIZZLE](samples/91_sizzle.mp3) · [SHAKER HAT](samples/92_shaker_hat.mp3) · [CRUNCH HAT](samples/93_crunch_hat.mp3) · [BELL TICK](samples/94_bell_tick.mp3) · [SQUARE METAL](samples/95_square_metal.mp3) · [SAW FIZZ](samples/96_saw_fizz.mp3) · [GRIT OPEN](samples/97_grit_open.mp3)
- **SNARE**: [SNARE](samples/98_snare.mp3) · [TIGHT SNARE](samples/99_tight_snare.mp3) · [FAT SNARE](samples/100_fat_snare.mp3) · [PICCOLO](samples/101_piccolo.mp3) · [808 SNARE](samples/102_808_snare.mp3) · [RATTLE SNARE](samples/103_rattle_snare.mp3) · [BUZZ SNARE](samples/104_buzz_snare.mp3) · [GHOST SNARE](samples/105_ghost_snare.mp3) · [ROM SNARE 8](samples/106_rom_snare_8.mp3) · [ROM SNARE 12](samples/107_rom_snare_12.mp3) · [CRUSHED SNARE](samples/108_crushed_snare.mp3) · [CLAP SNARE](samples/109_clap_snare.mp3) · [RIMSHOT](samples/110_rimshot.mp3) · [SIDE STICK](samples/111_side_stick.mp3) · [EDGE SNARE](samples/112_edge_snare.mp3) · [NOTE SNARE](samples/113_note_snare.mp3)
- **NEW CLAPS**: [METAL CLAP](samples/114_metal_clap.mp3) · [METAL CLAP LOW](samples/115_metal_clap_low.mp3) · [CHORD CLAP](samples/116_chord_clap.mp3) · [BELL CLAP](samples/117_bell_clap.mp3) · [BOUNCE CLAP](samples/118_bounce_clap.mp3) · [CROWD BY VELOCITY](samples/119_crowd_by_velocity.mp3)
- **PERC**: [KLOP](samples/120_klop.mp3) · [KLOP LOW](samples/121_klop_low.mp3) · [KLOP ROLL](samples/122_klop_roll.mp3) · [KLIP](samples/123_klip.mp3) · [KLUP](samples/124_klup.mp3) · [WATER DROPS](samples/125_water_drops.mp3) · [KLONK](samples/126_klonk.mp3) · [TOM LOW](samples/127_tom_low.mp3) · [TOM HIGH](samples/128_tom_high.mp3) · [CONGA](samples/129_conga.mp3) · [CONGA SLAP](samples/130_conga_slap.mp3) · [BONGO](samples/131_bongo.mp3) · [TABLA](samples/132_tabla.mp3) · [COWBELL](samples/133_cowbell.mp3) · [AGOGO BELL](samples/134_agogo_bell.mp3) · [MARIMBA](samples/135_marimba.mp3) · [LOG DRUM](samples/136_log_drum.mp3) · [TRIANGLE](samples/137_triangle.mp3) · [SHAKER](samples/138_shaker.mp3) · [PSY TICK](samples/139_psy_tick.mp3) · [ALIEN KLONK](samples/140_alien_klonk.mp3)
- **KICK**: [909 KICK](samples/56_909_kick.mp3) · [909 LONG](samples/57_909_long.mp3) · [909 SHORT](samples/58_909_short.mp3) · [808 KICK](samples/59_808_kick.mp3) · [808 SHORT](samples/60_808_short.mp3) · [SINE KICK](samples/61_sine_kick.mp3) · [PSY KICK](samples/62_psy_kick.mp3) · [GOA KICK](samples/63_goa_kick.mp3) · [FULL-ON KICK](samples/64_full-on_kick.mp3) · [RUMBLE KICK](samples/65_rumble_kick.mp3) · [HARD TECHNO KICK](samples/66_hard_techno_kick.mp3) · [HARDSTYLE](samples/67_hardstyle.mp3) · [GABBER](samples/68_gabber.mp3) · [FM KICK](samples/69_fm_kick.mp3) · [ACOUSTIC KICK](samples/70_acoustic_kick.mp3) · [DEAD KICK](samples/71_dead_kick.mp3) · [NES KICK](samples/72_nes_kick.mp3) · [GB KICK](samples/73_gb_kick.mp3) · [EDM CLICK KICK](samples/74_edm_click_kick.mp3) · [PSY TIK](samples/75_psy_tik.mp3)
- **ROM 80S** (mitatuista 80-luvun koneista, docs/SAMPLEPAKETIT.md): [707 COWBELL](samples/141_707_cowbell.mp3) · [505 COWBELL LO](samples/142_505_cowbell_lo.mp3) · [505 COWBELL HI](samples/143_505_cowbell_hi.mp3) · [505 CONGA LO](samples/144_505_conga_lo.mp3) · [505 CONGA HI](samples/145_505_conga_hi.mp3) · [505 TIMBALE](samples/146_505_timbale.mp3) · [505 RIM](samples/147_505_rim.mp3) · [707 RIM](samples/148_707_rim.mp3) · [ROM CLAVE](samples/149_rom_clave.mp3) · [ROM BLOCK](samples/150_rom_block.mp3) · [707 TOM HI](samples/151_707_tom_hi.mp3) · [707 TOM MID](samples/152_707_tom_mid.mp3) · [707 TOM LO](samples/153_707_tom_lo.mp3) · [505 TOM HI](samples/154_505_tom_hi.mp3) · [505 TOM LO](samples/155_505_tom_lo.mp3) · [505 CLAP](samples/156_505_clap.mp3) · [DR-110 CLAP](samples/157_dr-110_clap.mp3)
- **EXPERIMENTAL**: [PHASER](samples/36_phaser.mp3) · [VOWEL](samples/37_vowel.mp3) · [METAL BELL](samples/38_metal_bell.mp3) · [RADIO](samples/39_radio.mp3) · [SERGE PING](samples/40_serge_ping.mp3) · [RUST](samples/41_rust.mp3)
- **TR-808** (mitattu oikeasta koneesta, docs/SAMPLEPAKETIT.md): [808 CYMBAL](samples/199_808_cymbal.mp3) · [808 COWBELL](samples/200_808_cowbell.mp3) · [808 CLAVES](samples/201_808_claves.mp3) · [808 RIMSHOT](samples/202_808_rimshot.mp3) · [808 MARACAS](samples/203_808_maracas.mp3) · [808 TOM LO](samples/204_808_tom_lo.mp3) · [808 TOM MID](samples/205_808_tom_mid.mp3) · [808 TOM HI](samples/206_808_tom_hi.mp3) · [808 CONGA LO](samples/207_808_conga_lo.mp3) · [808 CONGA MID](samples/208_808_conga_mid.mp3) · [808 CONGA HI](samples/209_808_conga_hi.mp3)
- **HOUSE (v0.28)**: [HOUSE CLAP LATE](samples/210_house_clap_late.mp3) · [MINIMAL CLAP](samples/211_minimal_clap.mp3) · [LOFI HOUSE CLAP](samples/212_lofi_house_clap.mp3)
- **MINIMAL**: [MIN CLICK](samples/213_min_click.mp3) · [MIN TICK](samples/214_min_tick.mp3) · [MIN BLIP](samples/215_min_blip.mp3) · [MIN POP](samples/216_min_pop.mp3) · [MIN SCRATCH](samples/217_min_scratch.mp3) · [CLICK LAYER](samples/218_click_layer.mp3)
- **ACOUSTIC HAT** (ACOUSTIC-tila): [ACOUSTIC HAT CLOSED](samples/219_acoustic_hat_closed.mp3) · [ACOUSTIC HAT OPEN](samples/220_acoustic_hat_open.mp3) · [ACOUSTIC HAT HALF](samples/223_acoustic_hat_half.mp3)
- **DR-110**: [DR-110 CLOSED](samples/221_dr-110_closed.mp3) · [DR-110 OPEN](samples/222_dr-110_open.mp3)

## Muutokset

- **5.12.2026, v0.40.0:** kirjaston suodin- ja efektiparannukset (kirjasto 1911dc1, mittaukset kirjaston
  `docs/suotimien-parannus.md`); ei uusia säätimiä. Taputuksen BODY-suotimet **Polivoks, Wasp ja Steiner-Parker**
  uudelleen rakennettu (viritys osuu myös korkealla), Polivoks 4x- ja Z-plane 2x-ylinäytteistettynä. Taputuksen
  **DRIVE** (särö) 8x-ylinäytteistettynä (laskostuminen -30...-60 -> -43...-104 dB) ja **EXCITER** 4x (-41 -> -105 dB).
  Ajoitus: taputuskerros, jossa DRIVE on päällä, tulee 0,5 ms aiempaa myöhemmin (15 -> 38 näytettä); EXCITER lisää
  0,8 ms (ennen 0), koska kuiva viivästetään samaan aikaan märän kanssa. Kickin ylinäytteistin viivästää 0,17 ms.
  RenderTestin mittaukset: tasot ennallaan; kickien -60 dB:n pituudet heiluvat ±20 ms, mutta se johtuu 2 ms:n
  mittausikkunoista (puolen jakson hyppy, kun ääni siirtyy 8 näytettä): kickgeneraattori itse on mitattuna ennallaan.
- **5.12.2026, v0.39.0:** **PERC KELLO: METAL** (kellosta kohti symbaalia; lähtöpisteet KELLO METAL: BELL, RIDE BELL,
  CYMBAL, GONG, METAL HAT), **lähtöpisteiden haku** (F8 > SEARCH tai Ctrl+F), kickien **HOLD**-versiot (KICK HOLD),
  **sidechain kaiku- ja viivepaluille** (F12 MIXER: REV / DLY SC SRC ja SC DEPTH) ja **SC-mittari** mikserin liuskoihin,
  **MULTIBAND AUTO soineesta äänestä** (ei tarvitse sekvensserin kuviota).
- **5.12.2026, v0.38.1:** ei toiminnallisia muutoksia: käyttöliittymän lähdekoodi (PluginEditor.cpp) jaettu näkymittäin
  useaan tiedostoon.
- **5.12.2026, v0.38.0:** sekvensserin kellot ja pillit (F5 SEQ): **askelpaneeli** (todennäköisyys, ehdot 1:2 … 4:4 /
  FILL / FIRST, mikroajoitus, rullat 1–8 iskua kiihtyvinä / hidastuvina / hiljenevinä, **parametrilukot** 4 kpl / askel,
  **raitakohtainen pituus**), **FILL**-nappi ja **AUTOFILL**, kuvion **MIDI-vienti** (klikkaus tai veto DAWiin).
- **5.12.2026, v0.37.0:** mikserin viimeistely valmis: **CHOKE FADE** (choke häivytysajalla, F12 CHAIN: CLIP),
  **ketjupresetit** (F12 CHAIN: CHAIN PRESETS; kopioi / liitä, kaikkiin saman kategorian padeihin, 10 tehdaspresettiä,
  omat presetit ilman dialogia) ja **padin snapshotit** (vasen sarake: SNAP 1–4; klikkaus tyhjään = tallenna, täyteen =
  palauta, shift = tallenna päälle, oikea klikkaus = tyhjennä / kumoa palautus; tallentuvat kittiin ja sessioon).
- **5.12.2026, v0.36.0:** mikserin viimeistelyä (F12 CHAIN): **SEND TAP POST / PRE** (PRE: lähetys ennen mutea, soloa ja
  sidechainia), **VEL CURVE** (padin velocity-käyrä, CLIP-osiossa), **REV GATE** (gated reverb: kaiun paluu sulkeutuu asetetun
  ajan kuluttua viimeisestä iskusta; uusi BUS-osio).
- **5.12.2026, v0.35.0:** kompressorin **AUTO ja GLUE toimivat taustalla** (käyttöliittymä ei jäädy haun ajaksi) ja **myös
  DAWin soitosta**: jos sekvensserin kuvio on tyhjä, AUTO arvioi asetukset viimeisten sekuntien aikana soineen äänen tasosta
  (arvio ilman hakua; tilarivi kertoo kumpi). README:n ääninäytteet päivitetty 808-äänille ja uusille lähtöpisteille.
- **5.12.2026, v0.34.0:** F8-lähtöpistevalikkoon **FAVORITES** (nykyisen padin lähtöpisteen saa suosikiksi), **RECENT** (10
  viimeisintä) ja **BY TYPE** (kick, snare, hat ...). Nimen perässä **\*** = sovitettu mittauksiin (oikea kone tai samplepaketti);
  muut ovat mukaelmia.
- **5.12.2026, v0.33.0:** hatin **ACOUSTIC-tila** (AMP-osio): **VEL > TONE** (hiljainen isku on tummempi) ja **OPENNESS**
  (yksi säädin kiinni → puoliavoin → auki). Lähtöpisteet ACOUSTIC HAT CLOSED / HALF / OPEN käyttävät näitä; alueet mitattu
  akustisista hateista (suljettu -20 dB 73 ms, avoin 487 ms ja hieman tummempi).
- **5.12.2026, v0.32.0:** **PAD COMP AUTO** (F12 CHAIN, padin COMP-otsikossa): kertapainallus asettaa padin kompressorin lähtöpisteen iskun huipun ja pituuden mukaan. Oikea klikkaus = kumoa.
- **5.12.2026, v0.31.0:** virvelin WIRES-osioon väliaikainen valinta **DAMP TO 700 Hz / 1500 Hz** (WIRE DAMPin alaraja;
  vertailua varten, toinen poistuu päätöksen jälkeen). Testeihin vanhojen sessioiden lataustesti (tests/sessions/).
- **5.12.2026, v0.30.0:** F2-satunnaistukseen tyylit **HOUSE** ja **MINIMAL** (mitatuista paketeista). **GLUE** on nyt valikko
  (LIGHT / MEDIUM / HEAVY / UNDO). Masteriin **TAPE** (LIMITER-osio): nauhaväri mitatun mukaan. Uudet lähtöpisteet: ryhmä
  **MINIMAL** (MIN CLICK, TICK, BLIP, POP, SCRATCH, CLICK LAYER), ACOUSTIC HAT CLOSED / OPEN (kova isku soi pidempään),
  DR-110 CLOSED / OPEN (hattien WAVE: **DR-110**). 808 CYMBAL soi nyt täyden pituuden (ROM LEN -raja 2 → 4 s), 808 RIMSHOT sai
  ylimmän osasävelensä. **Korjaus:** v0.29.0 luki vanhoissa sessioissa tallennetun MIX B -miksauksen väärille paikoille; nyt
  tallenteessa on asettelutieto ja vanha muoto tunnistetaan pituudesta.
- **5.12.2026, v0.29.0:** **Sidechain** (F12 CHAIN, REVERB-sarakkeen alla): padin SOURCE-valinnalla padi vaimenee aina,
  kun valittu lähdepadi (esim. kick) iskee, ja palautuu verhon mukaan. DEPTH padikohtainen; SC HOLD, SC RELEASE ja SC SHAPE
  (COMP / GATE, mitattu oikeista sidechain-luupeista) ovat kitille yhteiset. Ei audioreititystä: lähdepadin isku käynnistää
  verhon (toimii myös, kun lähde on mykistetty).
- **4.12.2026, v0.28.1:** NEW-merkit palautettu kaikille v0.24–v0.28:n uusille ominaisuuksille; merkit pysyvät, kunnes käyttäjä antaa luvan poistaa.
- **4.12.2026, v0.28.0:** house-mittauksesta (docs/SAMPLEPAKETIT.md): **MASTER COMP GLUE** (F12 CHAIN, kertapainallus):
  väyläkompressio, joka nostaa iskujen välejä kickin tahdissa (tilarivi kertoo, paljonko). **SWING-pikavalinnat**
  (sekvensserin SWING-rivin oikea klikkaus): HOUSE 24 % = MPC 56 % ym. Uudet clapit ryhmään HOUSE: **HOUSE CLAP LATE,
  MINIMAL CLAP, LOFI HOUSE CLAP** (alku ruudussa, runko 13–22 ms myöhemmin, kuten mitatuissa house-clapeissa).
- **4.12.2026, v0.27.0:** **Suosikkiparametrit mikseriin:** editorissa parametrin oikea klikkaus avaa valikon (LOCK,
  ADD TO MIXER FAVORITES). Enintään 5 suosikkia generaattorityyppiä kohti, tallentuvat koneen asetuksiin. Mikserin alariville
  ilmestyy QUICK: DEFAULT / FAVS, joka vaihtaa pikasäädinrivit 1–5 suosikkeihin. Huom: parametrin lukitus (satunnaistus
  ohittaa) on nyt samassa valikossa, ei enää suoraan oikealla klikkauksella.
  **Kompressorin AUTO** (F12 CHAIN: MASTER COMP ja MULTIBAND): kertapainallus mittaa sekvenssin kuvion ja asettaa
  lähtöpisteen (master: vaimennus noin 4 dB, RELEASE tempon mukaan, MAKEUP palauttaa äänekkyyden; monikaista: noin 3 dB
  kaistaa kohti). Oikea klikkaus AUTO-napissa kumoaa.
- **4.12.2026, v0.26.0:** **TR-808 kalibroitu oikeasta koneesta mitattuihin sampleihin** (docs/SAMPLEPAKETIT.md).
  Hatit ja symbaali: CORE WAVE -valintaan **808** (kuusi kanttiaaltoa ja kaistanpäästöt). Virveli: **808 TONE** (toinen
  sointi 339 Hz). 808 KICK, 808 (clap) ja lähtöpisteet 808 CLOSED / OPEN / SNARE (ennen 808-ISH) sovitettu mittauksiin.
  Uusi lähtöpisteryhmä **TR-808**: CYMBAL, COWBELL (kaksivaiheinen verho: PERC DAMP yli 30 %), CLAVES, RIMSHOT, MARACAS,
  TOM LO / MID / HI, CONGA LO / MID / HI. 808:sta johdetut vanhat lähtöpisteet (BELL CLAP, SUB KICK ...) eivät muutu.
- **4.12.2026, v0.25.0:** **versio ja käännösaika otsikossa** (SETUP: VERSION näyttää myös vuoden ja commitin).
  Sekvensseriin pienet **M/S-napit** (oikea klikkaus nollaa kaikki), raidan nimen **oikea klikkaus avaa padin editorin**.
  Hatin VCA-käyrää voi **vetää oikean yläkulman paneelista** (vaaka DECAY, pysty CURVE, shift hienosäätö,
  tuplaklikkaus nollaa käyrän).
- **4.12.2026, v0.24.0:** **uudet ominaisuudet merkitään NEW-merkillä** testausta varten (SETUP: NEW MARKERS).
  **Vaihekierto:** F12 CHAIN: PHASE-osion **AUTO** (pienin huippu) ja **ALIGN** (alapää summautuu toisen padin kanssa
  voimakkaimmin, esim. basso kickiin), **MASTER PHASE** (ROTATE, BAND). **TRANSIENT** (ATTACK, SUSTAIN) padin ketjuun.
  Kompressoreille tulotaso ja kynnysviiva. **F12 MIXER:** omat pikasäätimet (+), kanavaryhmät (G1-4), MIX A / B ja
  LUFS (M, S, integroitu). Virveli: **GHOST FEEL**. PERC: malli **KELLO** (Kello-syntikan materiaalit, MATERIAL).
  Taputuksen BODY TYPE: **MS-20 LP** ja **MS-20 OTA LP** (kirjaston uusi MS-20-malli). Soittokohta myös perciin ja
  sampleriin.
- **4.12.2026, v0.23.0:** testauspalautteen kohdat (docs/PALAUTE.md).
  **F12 MIX -> MIXER-välilehti:** perinteinen mikserinäkymä: 16 padia, REV, DLY ja master; 2-5 pikasäädintä
  generaattorin mukaan, FX-ledit, sendit, pan, fader, huippumittarit, MUTE / SOLO (eivät koske yksittäisen äänen
  WAVia), masterin vaimennukset ja CLIP. CHAIN-sivulle kompressorien vaimennuspalkit.
  **Sekvensseri:** nimen klikkaus soittaa, iskujen sarakkeet korostettu, GROUP (2-8).
  **Taputus:** TILT (1,5 kHz:n ympäri), LEVEL TILT -> BURST DYNAMICS. **Verhonäytöt:** soittokohdan osoitin;
  hatin VCA amplitudina (dB katkoviivana). **SETUP: SESSION SAVE / LOAD** (lataus varmuuskopioi nykyisen tilan).
- **4.12.2026, v0.22.1:** bugikorjaus: hatin ja symbaalin verhonäyttö piirtää DECAY CURVE -säätimen vaikutuksen
  (sama kaava kuin äänessä) ja päivittyy hatin säätimiä käännettäessä.
- **3.12.2026, v0.22.0:** generaattorien muutokset samplepakettien mittauksista (kaikki oletuksena pois, vanhat
  äänet ennallaan). Virveli: **WIRE DAMP** (häntä tummenee) ja **HOLD** (tiivis runko, iskun kärki ei hallitse).
  Hatti ja symbaali: **DECAY CURVE** (kupera kuten sample-hateissa, tai kovera) ja **WIDTH** (häntä levenee,
  monosumma ei muutu). Taputus: **SMEAR** (purskeiden välit täyttyvät). DNB-, JUNGLE-, TECHNO- ja TRANCE-virvelit
  sekä TECHNO-, DNB- ja JUNGLE-hatit sovitettu uudelleen näillä.
  Kuuntelunäyte: [uudet äänet, break kuivana ja efekteillä](samples/160_demo_v022.mp3).
- **3.12.2026, v0.21.0:** seitsemän uutta teemaa (HOT DOG, CGA, SPECTRUM, TR-808, LCD, SOLAR, NORD; yhteensä 17).
  Samplepakettien syvempi mittaus ja vertailu Pumin omiin ääniin (docs/SAMPLEPAKETIT.md): sen perusteella
  tarkennettu lähtöpisteet DNB / JUNGLE / TECHNO / TRANCE SNARE (tummempi, kapeampi matto, pienempi napsahdus),
  TECHNO-, TRANCE- ja DNB-hatit (ylipäästö 0,8–4 kHz) ja PSY KICK -sarja (kovempi, pidempi isku).
  **Huom: nämä lähtöpisteet kuulostavat nyt erilaisilta kuin v0.20:ssa.** Uudet ideat: docs/SUUNNITELMA.md.
- **3.12.2026, v0.20.0:** teemat ja ulkoasu. Uudet teemat NEON, MIAMI, VECTOR, VGA, AMIGA ja GAME BOY (yhteensä 10).
  Väriteemoissa paneeleilla omat värit ja hehkuvat reunat: padit ja sekvensserin rivit kategorian värillä,
  parametrisarakkeet ja mikserin osiot kukin omalla värillään. Korjattu: ikkunan koko tallentui avattaessa 50 %:ksi
  (koon rajat muuttivat kokoa ennen tallennetun koon lukemista), joten Pum saattoi aueta pienenä.
- **3.12.2026, v0.19.0:** drum & bass ja breakbeatit (SampleRadarin "Drum & Bass Essentials" -mittaukset).
  - F8: ryhmä **DNB / JUNGLE** (11) ja F2-tyyli **DNB / JUNGLE**.
  - Sekvensseri: **haamuiskut**, **rullat** x2–x4 (voimistuva), **32 askelta**, **GROOVE** (mitattu break-ajoitus),
    **VARY** (tahtikohtainen muunnelma), **BREAK**-generaattori viidellä tyylillä, DNB-äänet padeille ja kumoa.
  - F10 sekvensserissä: **SAVE LOOP** (kuvion mittainen WAV, cue-pisteet ja luuppimerkit).
  - F12: padin ketjun alkuun **STRETCH** (rakeinen aikavenytys, kirjaston `kfx::Venytys`).
- **3.12.2026, v0.18.0:** psytrance-videon (kick + basso) ideat.
  - F12 MIX, padin ketju: uusi osio **PHASE** (EQ:n jälkeen, ennen kompressoria). ROTATE 0–360° kiertää vaihetta
    kaikilla taajuuksilla tasoa muuttamatta (kickin ja basson yhteensovitus), DISPERSE + FREQ venyttää iskun
    chirpiksi, BAND rajaa käsittelyn alapäähän. Oletuksena pois (ohitetaan kokonaan). Kirjaston `kfx::Vaihekierto`.
  - F8, PSY (MEASURED): **PSY KICK 47** (videon 45–50 Hz:n "sweet spot", vertailuksi mitatuille 33–45 Hz:n
    kickeille) ja **PSY KICK HEAD** (sama isku lyhyenä: pää ja häntä erillään, basso hoitaa alapään).
- **3.12.2026, v0.17.0:** "Techno Drum and FX" -paketin mittaukset käyttöön.
  - F8: uusi ryhmä **TECHNO HITS** (5): TECHNO KICK (lyhyt ja tiukka), SNARE (kirkas), CLAP (tiheä pärinä 4,5 ms
    välein), CLOSED HAT ja OPEN HAT (hyvin lyhyet). Tarkistettu RenderTestissä.
  - F2-tyyli **TECHNO**.

- **3.12.2026, v0.16.0:** Ghosthack Psy Kicks ja MIDI Klowd Trance Drum Kit mitattu.
  - F8: uusi ryhmä **PSY (MEASURED)**: PSY KICK DEEP, LOW ja HIGH (matala loppusävel 31–45 Hz, pitkä noin 28 ms:n
    pyyhkäisy). Vanha PSY KICK on paljon tiukempi (6 ms) ja säilyy ennallaan.
  - F2 TRANCE: kickin pituuden yläraja 300 -> 360 ms (MIDI Klowd -kickit ovat pidempiä).

- **3.12.2026, v0.15.0:** "Trance Basics" -paketin mittaukset käyttöön.
  - F8: uusi ryhmä **TRANCE** (7): TRANCE KICK, KICK LONG ja KICK SHORT (viritetty noin 54 Hz, punch-muoto),
    TRANCE SNARE (lyhyt, runkoa), TRANCE CLAP (kaksi taputtajaa: epätasaiset 4–9 ms välit), TRANCE OPEN HAT
    (tiukka välikahdeksasosa) ja TRANCE CLOSED HAT. Kaikkien pituudet tarkistettu RenderTestissä mittauksia vasten.
  - F2-tyyli **TRANCE**.

- **3.12.2026, v0.14.0:** "Hardware Drum Machines" -paketin mittaukset käyttöön.
  - F8: uusi ryhmä **HARDWARE** (13 lähtöpistettä): JOMOX KICK ja KICK LONG, TR-8 KICK, DRUMBRUTE KICK, NORD KICK,
    JOMOX / DRUMBRUTE / TR-8 SNARE, DRUMBRUTE CLAP (tasavälinen 10,5 ms), JOMOX CLAP, JOMOX / TR-8 / NORD TOM.
    Kickien pituus ja loppusävel on sovitettu mittauksiin ja tarkistettu RenderTestissä (alle 4 % / 1 Hz).
  - F2-tyyli **MODERN HW** (Shift+F2 tai F2:n oikea klikkaus): pidemmät kickit ja isompi sävelpudotus, kirkkaammat
    virvelit, täysi kaista, taputuksen välit 5,5–10,5 ms.

- **3.12.2026, v0.13.0:** samplejen upotus ja kevyt versio.
  - Samplet tallennetaan kitin sisään (FLAC 24-bit); latauksessa upotettu ääni ensin, sitten tiedosto.
    F11 SETUP > EMBED SAMPLES (oletus päällä).
  - **Pum Sampler** -plugin (`PUM_LITE`), sama tilamuoto. Windows-buildissa molemmat pluginit.
  - RenderTest: upotus ilman tiedostoa, kevyen kitti täydessä, täyden kitti kevyen kautta.

- **3.12.2026, v0.12.1:** käyttöliittymän skaalaus. Ikkunaa voi venyttää kulmasta (kuvasuhde säilyy, 50–200 %),
  ja F11 SETUP > UI SIZE vaihtaa kokoa (60–150 %). Koko muistetaan. Ensimmäisellä avauksella koko sovitetaan
  näyttöön, joten 1080p-näytöllä (myös Windowsin skaalauksella) koko näkymä mahtuu.

- **3.12.2026, v0.12.0:** logiikan MIDI-paikat ja satunnaisuus, multi-outit.
  - LOGIC: 8 MIDI-paikkaa (HOLD / LATCH, RESTART / SYNC), kaistakohtainen PROB ja VEL+-, MUTATE ja DEPTH.
  - Multi-outit: pääväylä + OUT 2–8 (oletuksena pois), padin OUTPUT mikserissä. Multi-outin padi ohittaa masterin,
    sendit soivat pääväylällä, puuttuva väylä palaa pääväylälle.
  - Efektien ohitus: padin FX CHAIN (ON / BYPASS) vasemmassa PAD-osiossa ja ALL FX MASTER-osiossa. Ohitus koskee
    myös WAV-tallennusta (ääni voidaan suunnitella ja tallentaa kuivana).
  - RenderTest: 13 uutta testiä.

- **3.12.2026, v0.11.0:** mikseri (F12 MIX).
  - Padikohtainen ketju: 3-kaistainen parametrinen EQ vedettävällä käyrällä, kompressori kuudella mallilla,
    clipperi, sendit. Äänet renderöidään padikohtaisiin puskureihin.
  - Väylät: kaiku (ROOM, PLATE, HALL) ja tempoon tahdistettu viive. Master: monikaista, kompressori, limitteri.
  - WAV-tallennus ja esikatselu sisältävät padin ketjun, väylät ja masterin.
  - Padin taulukko 16 -> 32 arvoa, uusi `MIX`-osio tilassa. Vanhat kitit saavat neutraalit oletukset.
  - Kirjastoon: `Comps.h` (kompressorimallit, monikaista) ja `ParamEq.h`.
  - RenderTest: 8 uutta mikseritestiä (kaiun häntä, EQ, kaikki kompressorimallit, limitterin katto, viiveen
    ajoitus, WAV:n häntä, tallennus, vanha kitti).

- **3.12.2026, v0.10.0:** samplerin iskun ja rungon ketjut ja laatukytkin.
  - **HIT CHAIN ja BODY CHAIN:** kummallekin osalle oma EQ (low shelf, peak Q:lla, high shelf), kompressori
    (threshold, ratio, attack, release, makeup; stereolinkki, pehmeä polvi) ja clipperi (katto 0 dBFS). Ketjut ovat
    käytössä, kun HIT / BODY on päällä; neutraalina ketju ohitetaan kokonaan.
  - **Jako taajuuden mukaan** (SPLIT > MODE: FREQ, CROSSOVER): Linkwitz-Riley-jakosuodin, ylä = isku, ala = runko.
  - **Laatukytkin** (PITCH > QUALITY): NORMAL = Hermite (ennallaan), HQ = ikkunoitu sinc, jonka rajataajuus seuraa
    sävelsiirtoa (ylös viritetty kirkas sample ei laskostu, raskaampi), VINTAGE = näytteen toisto ilman interpolointia.
  - Kerroksen taulukko 448 -> 512 arvoa. Vanhat kitit avautuvat ja soivat kuten ennen (neutraalit oletukset).
  - Kirjaston testit: 15 uutta (HQ:n laskostuminen alle -40 dB, ketjut, FREQ-jako); RenderTest: ketju, tallennus ja
    vanhan kitin lataus.

- **2.12.2026 (12), v0.9.0:** samplepaketin mittausten hyödyntäminen (docs/SAMPLEPAKETIT.md).
  - **Samplerin analyysi** seuraa säveltä: loppusävel, alkusävel ja liuku, sävelkorkeisuus, jako vain iskulle ja
    rungolle. 331 iskun aineistossa tomien loppusävel osuu 42/61 (ennen 12), kickit 16/41 (ennen 1); hatit
    tunnistetaan sävelettömiksi.
  - **ROM 80S** -lähtöpisteet (17) sovitettu mitattuihin koneisiin; vanha **707**-taputus sovitettu uudelleen.
    PERC-cowbelliin TONE ja SPREAD (ROM-cowbellit ovat perussävelvoittoisia).
  - **F2-tyyli 80S ROM** (oikea klikkaus F2:een tai Shift+F2): arpoo vain mitatuilla alueilla.
  - **LO-FI-konehahmot** samplepaneelissa.
  - Kirjastoon: kaikujen kalibrointi kuiva/märkä-pareista (jousikaiku ja analoginen delay).
- **2.12.2026 (2):** kickiin TICK-isku ja OFFSET, lähtöpisteet EDM CLICK KICK ja PSY TIK. Uusi taputus
  **909 B (ROB ROY)**, kalibroitu Rob Royn 909-sarjan taputukseen: kapeampi ja tummempi (purskeet
  kaistanpäästetty ~1 kHz, neljäs purske venyy, häntä kapea ~950 Hz). Ero oikeaan: spektri 3,3 dB,
  verho 2,1 dB (10 ms) / 3,7 dB (1 ms).
- **2.12.2026 (11), v0.8.0:** samplejen selain ja oheisrummut.
  - **Selain** (Ctrl+B tai BROWSE): paikat ja suosikit, kansiot, valinta lataa ja soittaa (nuolet selaavat), säätimet
    säilyvät. **< >** ja [ ] vaihtavat saman kansion seuraavaan tai edelliseen samplea. Vaihdettu sample vapautetaan
    pankista, kun mikään kerros ei käytä sitä (selaus ei täytä 128 paikkaa).
  - **PERC-generaattori** (kirjaston `kdrum::Perc`): 13 mallia ja 21 lähtöpistettä, kuva moodeista.
- **2.12.2026 (10), v0.7.0:** sampleri (SAMPLE-generaattori, kirjaston `ksamp`): lataus ja pudotus padille,
  samplepaneeli, iskun ja rungon jako, sävel, verhot, suodin, särö, lo-fi, analyysi. Erillinen moduuli (merkitty
  `SAMPLER-MODUULI`). Kerroksen parametritaulukko kasvoi 384 → 448; vanhat kitit latautuvat ennallaan. Kitin tilaan
  tallentuvat samplejen polut (ei upotusta vielä).
- **2.12.2026 (9), v0.6.0:** logiikkasekvensseri (LOGIC-välilehti sekvensserisivulla, kirjaston `klogic::Machine`).
  Erillinen moduuli (`Source/LogicSeq.h`, `Source/LogicView.*`, kytkökset merkitty `LOGIC-MODUULI`), oletuksena pois
  päältä; vanhat kitit latautuvat ennallaan. Kahdeksan esimerkkiä, jotka soittavat oletuskitin rumpuja. Lisäksi
  RenderTestin suljetun hatin odotettu pituus päivitetty (250 → 150 ms, v0.4.0:n sovituksen mukaan).
- **2.12.2026 (8), v0.5.0:** virveligeneraattori ja uudet taputusominaisuudet.
  - **SNARE-generaattori** (kirjaston `kdrum::Snare`, neljäs generaattori CLAPin, CYMBALin ja KICKin rinnalle; kerroksen
    oikean napin valikossa Init snare). Kuusi kalvomoodia, sävelen pudotus, matto. Viisi erikoisuutta:
    **RATTLE / THRESHOLD / BUZZ** (ehdollinen matto: rämisee vain, kun kalvon liike ylittää kynnyksen, joten kova isku
    rämisee pitkään ja hiljainen tuskin lainkaan), **BITS / ROM RATE** (ROM-virveli), **BURSTS** (taputusvirveli),
    **NOTE +/-** (viritetty virveli: sama ääni eri padeilla eri sävelillä) ja **POSITION / RIM** (lyöntikohta keskeltä
    kehälle, kanttilyönti). 16 lähtöpistettä SNARE-valikossa.
  - **Taputus:** kohinalähde **909 METAL** (purskeet ovat 909-hatin metallia; METAL TUNE virittää), **CHORD**-osio
    (purskeet herättävät viritetyt resonaattorit: taputus soi sävelenä tai sointuna), **VEL > CROWD** (velocity ohjaa
    väkijoukon kokoa). Kimpoava taputus onnistuu olemassa olevilla säätimillä (SPACE SKEW, LEN SKEW, TONE SHIFT) ja
    on lähtöpisteenä BOUNCE CLAP; imevä taputus oli jo olemassa (SWELL). Kuusi lähtöpistettä NEW CLAPS -valikossa.
  - Vanhat kitit soivat ennallaan: uudet säätimet ovat niissä nollassa.
- **2.12.2026 (7), v0.4.0:** symbaaligeneraattorin parannukset.
  - **Suljettu hatti sovitettu oikeaan 909:ään** (kirjaston `RomCymbal`). Vanha malli oli liian soiva ja noin 2 kHz liian
    kirkas; oikea on lähes kohinaa. Nyt 1000 moodia, 32 mitattua osasäveltä, kaistakohtainen vaimeneminen ja äänitteen
    oma loppuhäivytys (ääni loppuu ~170 ms:n kohdalla kuten oikeassa, vaikka DECAY olisi pidempi; CORE DECAY venyttää).
    Kaistaero 5,1 → 2,9 dB, hienospektrin tasaisuusero 6,3 → 0,7 dB. Kaikki suljetusta hatista johdetut lähtöpisteet
    (DARK CLOSED, PEDAL, LOFI HAT, 909 TIGHT ym.) muuttuvat mukana; vanhoissa kiteissä tallennetut säädinarvot säilyvät.
  - **Uudet säätimet:** CORE: WAVE (SINE / TRI / SQUARE / SAW), PARTIALS +/-, GRIT TAIL; STRIKE: SPLASH +/-.
    Vanhoissa tiloissa ne ovat nollassa eli ääni ei muutu.
  - **Uudet lähtöpisteet:** SQUARE METAL, SAW FIZZ, GRIT OPEN; 808-ISH CLOSED / OPEN käyttävät nyt kanttiaaltoja.
  - Ideat uusiksi taputus- ja virvelimalleiksi: `lib/kirjasto/IDEAT.md`. Ensimmäinen vertailu bassorummun ja taputuksen
    osalta BPB:n 909-näytteisiin: `lib/kirjasto/docs/avoin-hatti-909.md` (ei vielä muutoksia).
- **2.12.2026 (6), v0.3.6:** 18 uutta hattilähtöpistettä omassa HAT-valikossaan: 909:n decay- ja viritysmuunnelmat
  (OPEN SHORT, HALF OPEN, TIGHT, OPEN LOW, CLOSED LOW, CLOSED HIGH), muita koneita mukailevat (808-ISH CLOSED / OPEN,
  NOISE HAT, 12-BIT HAT) ja tyylit (PSY HAT, GOA OPEN, MINIMAL TICK, HOUSE OPEN, SIZZLE, SHAKER HAT, CRUNCH HAT,
  BELL TICK). Korjaus: avoimen hatin pitkä CORE DECAY (LONG OPEN) oli v0.3.5:ssä noin 20 dB liian hiljaa, koska ROMin
  loivennus ylitti ytimen vaimenemisen. Avoimen hatin sovituksen muistiinpanot ja työkalut ovat kirjastossa:
  `lib/kirjasto/docs/avoin-hatti-909.md`.
- **2.12.2026 (5), v0.3.5:** avoimen hatin häntä ja runko. Hännän diskantti oli mallissa 6-bittisen ROMin kohinalattiaa
  (tasainen suhina, joka toi mieleen akustisen hatin): nyt ROM on lähes tasainen ja verho tehdään soitossa, joten häntä
  pysyy metallisena loppuun asti. Vaimeneminen ja taso on sovitettu oikeaan 909:ään kolmasosaoktaaveittain; 0,4–2,5 kHz
  sai lisää runkoa (ääni oli ohut). Oletus-FM 0,8 → 1,0. `samples/43_909_open.mp3` päivitetty.
- **2.12.2026 (4), v0.3.4:** avoimen hatin matala-keskialue (0,4–1,6 kHz) alkaa voimakkaampana ja vaimenee nopeammin,
  kuten oikeassa 909:ssä: isku ei enää kuulosta aavistuksen korkeammalta kuin oikea. Spektriero 3,85 → 3,15 dB.
  `samples/43_909_open.mp3` päivitetty.
- **2.12.2026 (3), v0.3.3:** avoimen hatin aluke ja häntä (kirjaston `RomCymbal`). Alun muoto on nyt mitattu
  oikeasta 909:stä (heikko kosketus, napsahdus ~0,75 ms, vaimeampi jakso, runko täyteen ~3 ms), diskantin roiske
  on ensimmäiset ~40 ms tasanteena rungon yläpuolella, ja ROM tallennetaan loivemmin vaimenevana (soitto palauttaa
  verhon), jolloin häntä ei muutu kvantisointikohinaksi vaan pysyy metallisena loppuun asti. Alukkeen virhe
  3,4 → 0,8 dB, huipun ja rungon suhde 15 → 17–18 dB (oikea 18,2). Oletus-FM avoimelle hatille 0,5 → 0,8.
  `samples/43_909_open.mp3` päivitetty.
- **2.12.2026 (2), v0.3.2:** avoimen hatin pohjakohina uusiksi (kirjaston `RomCymbal`). Toinen, riippumaton
  909-sarja näytti, että vanha ydin oli liian harva ja vakaa (250 tasaista siniä): nyt 1000 huojuvaa moodia,
  64 oikeasta 909:stä mitattua kiinteää osasäveltä (ryppäät 3,8–7,5 kHz antavat hatille sen sävelen) ja lievä
  alun roiske. Tekstuurivirhe 15,5 → 1,2, spektriero 5,3 → 4,1 dB (satunnaissiementen välinen ero 2,8 dB).
  909 OPEN -lähtöpiste ja siitä johdetut (OPEN A–D, LONG OPEN) käyttävät uutta ydintä. Vanhoissa tallennetuissa
  kiteissä avoimen hatin omat säätimet (MODES, SHIMMER ym.) säilyvät, mutta profiili ja kiinteät osasävelet
  ovat uudet: lataa 909 OPEN uudelleen, jos haluat täsmälleen uuden oletuksen. Suljettu hatti, crash ja ride
  ennallaan. `samples/43_909_open.mp3` päivitetty (renderöity suoraan kirjaston generaattorista).
- **2.12.2026:** bassorumpugeneraattori (KICK) ja 18 lähtöpistettä, padit 9–12 kickeiksi, sekvensserin
  peruskuvio. Uusi kategoria-asetus KICK lähtöpisteille.
- **1.12.2026 (3):** symbaalit kalibroitu uudelleen täysikaistaista 909-sarjaa vasten (ensimmäisen kierroksen
  näytteet olivat yläpäästä liian tummia): oikeat ROM-taajuudet (hatit 31,6 kHz) ja -pituudet (avoin 519 ms),
  kirkkaampi yläpää, decay-nupin vaste, TUNE crashille ja ridelle. Ero oikeaan nyt 1,7–3 dB (spektri) ja
  0,7–2,2 dB (verho). Suljetun hatin oletus-decay vastaa nuppia 5.
- **1.12.2026 (2):** symbaaligeneraattori (CYMBAL) ja 14 symbaalilähtöpistettä; OPEN A–D ovat kuuntelukierroksen
  avoimen hatin vertailuversiot (E = 909 OPEN), kaikki saa säätimillä toisistaan. Uusi kategoria CYMBAL
  (`cymbal001.wav`). Lopun kompressori (COMP, COMP SPEED).

- **1.12.2026:** 909-lähtöpiste kalibroitu oikeita TR-909-taputuksia vasten (1 ms:n ja 10 ms:n verhot, purskeiden
  ja hännän spektrit). Neljä pursketta 0, 11, 23 ja 32 ms:n kohdalla, häntä alkaa heti ja kaartuu alas ~450 ms:ssa,
  häntä on leveä kaistanpäästö ~700 Hz:ssä. Mitattu ero oikeaan: spektrit 1,5–3 dB, verhot ~3–5 dB (rms).
  Vanhaan 909-pohjaan perustuvat lähtöpisteet (TRAP STACK ym.) ovat ennallaan.

## Kääntäminen

```
git clone --recursive https://github.com/s2000591/pum
cmake -B build -A x64
cmake --build build --config Release
```

GitHub Actions kääntää Windows-version jokaisesta pushista; versionumeron nosto tekee julkaisun.

Fontit: IBM Plex Mono ja VT323 (SIL Open Font License, ks. `Resources/`).

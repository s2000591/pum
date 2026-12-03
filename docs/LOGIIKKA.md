# LOGIC: logiikkasekvensseri

Rytmejä Boolen logiikalla. Askelsekvensserissä piirretään kuvio; tässä rakennetaan sääntö, ja kuvio on säännön
seuraus. Yhden kytkimen kääntö muuttaa koko kuvion loogisesti eikä satunnaisesti, ja kuviot voivat olla satojen
askelten mittaisia toistumatta. Ajatus on lainattu kahdesta Eurorack-järjestelmästä, mutta tämä ei ole kopio
kummastakaan:

- **Biopower Audio Cerebellum:** kolme riviä × neljä saraketta. Sarakkeen signaali syntyy rivien AND- tai
  XOR-yhdistelmästä, kulkee kellojakajan läpi ja voidaan kääntää. Rivit kuuntelevat oletuksena sarakkeita, joten
  yhdestä kellosta syntyy toisiinsa kytkeytyneiden signaalien verkko.
- **Xaoc Devices Leibniz:** kahdeksanbittinen sana. Laskuri lisää joka kellolla vakion (Erfurtin vaihekertymä),
  sanaa kierretään, bittejä käännetään (Lipsk) ja maskataan (Gera). Jokainen bitti on yksi rytmi.

Tila 2.12.2026: ensimmäinen versio, tarkoitettu rytmien tutkimiseen. Kuuntelukoe tekemättä.

## Käyttö

F5 avaa sekvensserin. Otsikkorivillä on välilehdet **STEP** (tavallinen askelsekvensseri) ja **LOGIC**. F5 muistaa,
kumpi oli viimeksi auki. LOGIC soi F9:llä (tai isännän soittaessa) askelsekvensserin rinnalla, kun se on kytketty
päälle (CLOCK: LOGIC = ON). Askelsekvensserin kuvio soi samaan aikaan, joten sen voi tyhjentää tai käyttää pohjana.

**EXAMPLES** lataa valmiin esimerkin, **CLEAR** palauttaa logiikan oletuksiin, **RANDOM** arpoo matriisin, jakajat ja
laskurin. Kaikki kolme säilyttävät kaistat (mitä soitetaan ja millä padilla), ja **UNDO** palauttaa edellisen tilan.

Solut: klikkaus = seuraava arvo, oikea klikkaus tai shift = edellinen, pystyveto = nopea muutos, rulla = yksi askel,
tuplaklikkaus = oletus. Ruudut (solmut, NOT, FREE, M) ja bitit vaihtuvat klikkaamalla. Kuvio alhaalla päivittyy heti.

## Signaalit

Jokainen signaali on jokaisella askeleella joko päällä tai pois.

| Lähde | Mitä se on |
|---|---|
| CLOCK | päällä joka askeleella |
| BIT 0-7 | laskurin sanan bitit (BIT 0 vaihtuu useimmin) |
| COL 1-4 | matriisin sarakkeiden lähdöt |
| ROW A-C | rivien arvot (vain kaistoille) |
| NOISE | toistuva näennäiskohina (siirtorekisteri, jakso 2^n - 1 askelta) |
| BAR | päällä BAR-askeleen välein (oletus 16) |
| BEAT | päällä joka neljännellä askeleella |

## Osat

**CLOCK:** LOGIC päälle tai pois, RATE (1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4; swing vaikuttaa vain 1/16:een),
LENGTH (askelta, jonka jälkeen kaikki alkaa alusta; FREE = ei koskaan), BAR, NOISE BITS ja SEED.

**WORD (Leibniz):** laskuri etenee, kun WORD CLOCK -lähde on päällä. ADD on lisäys (1 = tavallinen binäärilaskuri,
jolloin BIT 0 jakaa kahdella, BIT 1 neljällä ja niin edelleen; parittomat luvut tekevät epäsäännöllisiä mutta
toistuvia kuvioita). DIRECTION, ROTATE (kierto vasemmalle), INVERT (käännettävät bitit) ja KEEP (sammutettu bitti on
aina 0).

**MATRIX (Cerebellum):** jokaisen sarakkeen tulo on IN ALL (oletus CLOCK). Rivit, joiden solmu on päällä, yhdistetään
siihen sarakkeen OP-operaatiolla: AND (kaikkien pitää olla päällä), XOR (pariton määrä; CLOCK XOR rivi = rivin kääntö)
tai OR. Tulos kulkee jakajan läpi:

- **BIN:** neliöaalto, jakso N pulssia (N = 1, 2, 4 ... 128). Puolet päällä, puolet pois.
- **DIV:** päällä joka N:nnellä pulssilla (1-16).
- **LATCH:** vaihtaa tilaa joka N:nnellä pulssilla (neliöaalto, jakso 2N).

Jakaja laskee vain ne askeleet, joilla tulo on päällä: jos rivit sulkevat tulon, jakaja odottaa. NOT kääntää
lähdön, FREE ohittaa rivit (sarake laskee jokaisen kellon). Rivit lukevat sarakkeet **edelliseltä askeleelta**: tämä
on takaisinkytkentä, josta kuviot syntyvät.

**OUTPUTS:** kahdeksan kaistaa. Kaista on A yksin tai yhdistettynä B:hen (AND, OR, XOR, A&!B). LEVEL soittaa joka
askeleella, kun tulos on päällä; EDGE vain kun se kytkeytyy päälle (neliöaallosta tulee yksi isku). ACCENT-lähteen
ollessa päällä isku soi täydellä voimalla. M hiljentää kaistan (kuvio näkyy yhä; myös kaistan nimeä klikkaamalla).

Oletuspadit noudattavat oletuskittiä: kaista 1 = 909 KICK (P09), 2 = 909 CLAP (P02), 3 = suljettu hatti (P13),
4 = avoin hatti (P14), 5 = 808 KICK (P10), 6 = ride (P16), 7 = crash (P15), 8 = 808 CLAP (P01).

**Kuvio:** 64 askelta kerrallaan: kaistojen iskut (kirkas = aksentti), sarakkeet ja sanan bitit. Pitkä viiva on
LENGTH-jakson raja, korostettu sarake on soittokohta.

## Esimerkit

| Nimi | Mitä se näyttää |
|---|---|
| DIVIDERS | pelkät jakajat ja NOT: tavallinen neljän tahti, hyvä lähtökohta muutoksille |
| COUNTER ADD 3 | laskuri lisää 3: toistuu 16 askeleen välein, mutta ei ole tasajakoinen |
| ADD 5 ROTATE | lisäys 5 ja kierto 2: bitit eri paikoissa, pitkiä hattijaksoja |
| FEEDBACK DIV | sarakkeet kuuntelevat toisiaan: välit vaihtelevat 4, 5 ja 6 askeleen välillä |
| XOR WEB | rivit ristiin XORilla, jakajat 2-5 |
| LATCH POLY | LATCH-jakajat 3, 5 ja 7: polyrytmi, joka toistuu vasta 210 askeleen päästä |
| NOISE GATE | 15 askeleen toistuva kohina jakajilla portitettuna |
| COUNTER CLOCKED BY COL | laskuri etenee vain sarakkeen 2 tahdissa |

Kuuntelunäyte: `logiikka_esimerkit.mp3` (ei repossa; renderöity Pumin moottorilla ja oletuskitillä).

## Tarkka toiminta

Askeleen järjestys: (1) kohina ja sana lasketaan nykyisestä tilasta, (2) rivit luetaan (sarakkeet edelliseltä
askeleelta), (3) sarakkeet: IN ALL, rivien logiikka, jakaja, NOT, (4) kaistat lukevat tämän askeleen sarakkeet,
(5) tila etenee: laskuri, jakajat, LFSR; LENGTH-askeleen kohdalla kaikki alkaa alusta.

Jakajan lähtö on pois, kunnes ensimmäinen pulssi tulee, ja ensimmäinen pulssi kytkee sen päälle (BIN, LATCH) tai
laukaisee sen (DIV). Kaikki on deterministististä: samoilla asetuksilla sama kuvio. Kun soitto alkaa tai isäntä hyppää,
kone aloittaa alusta ja kelaa oikeaan kohtaan (LENGTH-jakson sisällä; FREE-tilassa enintään 1024 askelta).

## Moduulin rajat (erottaminen omaksi pluginikseen)

| Tiedosto | Sisältö |
|---|---|
| `lib/kirjasto/include/LogicRhythm.h` | moottori (`klogic::Machine`), ei JUCEa, ei varauksia; testit kirjaston `tests/logic_test.cpp` |
| `Source/LogicSeq.h` | parametrit, oletukset, esimerkit, soitto (`pum::logic::Player`) |
| `Source/LogicView.h/.cpp` | näkymä ja STEP/LOGIC-välilehdet |

Muualla moduuliin viitataan vain kohdissa, jotka on merkitty kommentilla `LOGIC-MODUULI`:

- `PluginProcessor.h/.cpp`: asetukset (`logic`), soittokohta (`logicStepUi`), soitto sekvensserin silmukassa,
  tallennus ja lataus (XML-elementti `LOGIC`; puuttuu vanhoista tiloista, jolloin moduuli on pois päältä)
- `PluginEditor.h/.cpp`: näkymä, välilehdet, F5:n muisti, ohjeen rivi
- `CMakeLists.txt`: `Source/LogicView.cpp`
- `tests/RenderTest.cpp`: kuvakaappaus `editor_logic.png`

Omaksi pluginikseen siirrettäessä soitto korvataan MIDI-nuoteilla (`Player::stepAt` antaa padin ja voiman).

## Satunnaisuus ja MIDI-paikat (v0.12.0)

- **PROB** (kaistakohtainen): iskun todennäköisyys. Arvotaan joka kerta, joten kuvio ei toistu täsmälleen.
- **VEL+-** (kaistakohtainen): velocityn satunnaisvaihtelu.
- **MUT** (OFF, 1B, 2B, 4B, 8B): näin usein yksi asetus muuttuu soiton aikana (solmu, OP, jakaja, NOT, ADD, ROTATE tai
  INVERT-bitti). **DEPTH** 1–8: voimassa olevien muutosten enimmäismäärä; kun raja täyttyy, vanhin palautuu, joten
  kuvio vaeltaa mutta pysyy lähellä alkuperäistä. Muutokset koskevat vain soivaa työkopiota, ja editorissa tehty
  muutos nollaa ne.
- **MIDI SLOTS**: kahdeksan paikkaa. Shift- tai oikea klikkaus tallentaa nykyisen logiikan, klikkaus lataa paikan
  editoriin (paikkojen asetukset ja LOGIC päälle/pois säilyvät), ctrl-klikkaus tyhjentää. Soiva paikka näkyy kirkkaana.
  - **SLOT NOTE**: ensimmäinen nuotti (oletus C1 = 24; padit alkavat C2 = 36). Paikkojen nuotit eivät soita padeja.
  - **SLOT MODE**: HOLD (soi nuotin ollessa pohjassa) tai LATCH (sama nuotti pysäyttää, toinen vaihtaa).
  - **SLOT START**: RESTART (kuvio alkaa alusta seuraavalla askeleella) tai SYNC (tahdissa kappaleen kanssa).
  - Paikka soi isännän nuottien, STEP-sekvensserin ja pää-LOGICin rinnalla omalla soittimellaan. Kello on isännän
    transportti, sen puuttuessa sekvensseri (F9) ja muuten oma vapaa kello.
  - Toteutus: `LogicSeq.h` (`Player`: PROB, VEL+-, MUTATE; `SlotPlayer`), `PluginProcessor` (MIDI ja tila
    `LOGICSLOTS`), `LogicView` (paikat ja asetukset).

## Ideoita jatkoon (harkittavaksi)

- **Toteutettu v0.12.0:ssa:** MIDI-paikat (alla) ja kaistakohtainen todennäköisyys.
- **Logiikkakonfiguraatiot MIDI-nuotilla** (käyttäjä, 3.12.2026): tallennettuja logiikka-asetuksia
  (matriisi, jakajat, laskuri, kaistat) voi aktivoida isännän MIDI-nuotilla, esimerkiksi erikoisempaa rumpusooloa
  varten kesken kappaleen, vaikka nuotit tulevat pääosin Renoiselta. **Isännän nuotit ja sekvensserin (STEP ja
  LOGIC) nuotit soivat samaan aikaan**, eli aktivointi lisää logiikan kuvion soittoon eikä hiljennä muuta.
  Avoimia kysymyksiä: varattu nuottialue (esim. padien alapuolinen oktaavi), soiko konfiguraatio niin kauan kuin
  nuotti on pohjassa vai vaihtuuko se pysyvästi, ja alkaako kuvio alusta vai jatkaako tahtiin lukittuna.

- kaistan lähdöksi MIDI-nuotti (Renoise, muut rumpukoneet)
- portitettu nollaus: lähde, joka nollaa laskurin tai jakajat (Cerebellumin sarakekohtaiset resetit)
- Geran tapaan maskibittejä ohjaava lähde (bitti päällä vain, kun sarake on päällä)
- siirtorekisteri, johon kirjoitetaan sarakkeen arvo (Turing Machine -tyyppinen muisti)
- kaistakohtainen todennäköisyys tai sävelkorkeus (viritetty virveli seuraa sanaa)
- kuvion tallennus askelsekvensseriin (16 askelta kerrallaan)

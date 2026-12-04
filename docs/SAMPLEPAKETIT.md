# Samplepaketit Pumin kehityksessä

Taustaa: Pumiin on suunniteltu **genrekohtainen satunnaistus** (SUUNNITELMA.md, Muita ideoita): F2 arpoisi
säätimet genren omalta alueelta, ja alueet mitattaisiin tyylipaketeista (esim. MusicRadarin SampleRadar-paketit).
Tarkkuus ei ole tärkeää. Tässä dokumentissa on pakettien mittaukset ja ehdotukset niiden käytöstä.

**Lisenssi:** samplet eivät mene mihinkään repoon (SampleRadarin samplet saa käyttää musiikissa, mutta niitä ei saa
jakaa eteenpäin sampleina). Repoon tallennetaan vain mitatut luvut (`docs/mittaukset/`) ja mittaustyökalut
(`tools/samplepack/`).

## Obscure Drum Machines (SampleRadar, mitattu 2.12.2026)

498 WAVia (24 bit, 44,1 kHz): **331 iskua** 14 koneelta (mono) ja 167 luuppia (stereo, raaka ja käsitelty).

| Kone | Iskuja | Tyyppi | Kaistan yläraja (mediaani) |
|---|---|---|---|
| Boss DR-110 | 12 | analoginen (808:n pieni sukulainen); myös Moog-faaserin läpi | 20 kHz |
| TR-707 | 13 | Roland, 6-bittinen ROM (kuten 909:n symbaalit) | 20 kHz |
| TR-505 | 32 | Roland ROM; myös Moog-delayn läpi | 14 kHz |
| Roland MC-09 | 30 | Rolandin groovebox; myös säröllä | 20 kHz |
| Korg Superdrums | 18 | myös jousikaiun läpi | 20 kHz |
| Yamaha RX11, RY8, DD5 | 25 + 47 + 12 | Yamahan ROM-koneet | 15 / 16 / 20 kHz |
| Alesis HR-16B | 47 | paljon perkussioita (block, bottle, glass, pipe, pop) | 12,7 kHz |
| Kawai R-50E | 24 | | 10 kHz |
| Dynacord P20 | 24 | paljon tomeja (4 sarjaa) | 13 kHz |
| Akai XE8, Boss DR-220A/E, Realistic Sessionmate | 13 + 22 + 12 | | 13–16 kHz |

Kaistan yläraja kertoo karkeasti koneen ROMin näytetaajuuden: noin 10–14 kHz:n raja tarkoittaa 20–30 kHz:n
näytetaajuutta. Tätä voi käyttää lo-fi-asetusten "konehahmoina".

### Mittaukset kategorioittain (mediaani, suluissa 10.–90. persentiili)

| Kategoria | n | -20 dB (ms) | -60 dB (ms) | Painopiste (Hz) |
|---|---|---|---|---|
| kick | 41 | 31 (14–76) | 207 (88–398) | 79 (53–140) |
| snare | 57 | 73 (49–155) | 333 (166–539) | 1484 (558–4434) |
| clap | 18 | 67 (12–103) | 208 (121–558) | 1906 (1594–2327) |
| closed hat | 23 | 55 (39–71) | 122 (79–256) | 7843 (5221–11335) |
| open hat | 21 | 308 (181–525) | 618 (322–1032) | 7438 (4511–10703) |
| cymbal / crash / ride | 27 | 378 (74–571) | 1272 (630–2112) | 5598 (3508–8295) |
| tom | 61 | 76 (30–174) | 523 (215–778) | 211 (121–631) |
| rim | 13 | 28 (9–48) | 91 (45–216) | 1588 (1081–3252) |
| cowbell / bell | 14 | 64 (42–139) | 158 (81–702) | 904 (522–1661) |
| conga / bongo / timbale | 13 | 75 (26–161) | 210 (114–811) | 652 (285–860) |
| shaker / tamb | 8 | 58 (32–82) | 172 (70–286) | 8376 (6630–10006) |
| wood (block, clave, ...) | 12 | 23 (8–194) | 127 (32–388) | 2175 (557–3454) |

**Kick:** sävel 2 ms:n kohdalla tyypillisesti 140–180 Hz, 30 ms:n kohdalla noin 70 Hz (pudotus noin
kaksinkertainen, 0,9–3,1). Rolandin ROM-kickit (707, 505) ovat lyhyitä: -60 dB jo 70–95 ms:ssa.

**Clap:** kolme tai neljä pursketta noin 11 ms:n välein: TR-707 10,5 / 21,5 / 32,5 ms, TR-505 0,5 / 11,5 / 22,5 / 33 ms,
DR-110 0,5 / 11,5 / 23 / 37 ms (sama kuvio kuin 808:ssa ja 909:ssä). Häntä -20 dB:iin noin 67 ms, painopiste
1,6–2,3 kHz.

**Tom ja conga:** tomien loppusävel 88–533 Hz, pudotus 2 → 30 ms noin 1,5-kertainen. Congat: matala noin 320 Hz,
korkea noin 650 Hz, timbale noin 440 Hz.

**Cowbell:** TR-505:n kaksi cowbellia ovat 467,6 ja 693,9 Hz, eli suhde 1,484 on sama kuin 808:n kanttiaalloilla
(800 / 540). ROM-koneiden cowbellien perussävel on noin 450–480 Hz, ja -60 dB tulee 140–170 ms:ssa (PERCin COWBELL:
540 Hz ja 300 ms).

**Luupit:** Sessionmaten ja DD-5:n luupit ovat tarkasti tahdissa ilman swingiä. Muiden konekohtaiset BPM-merkinnät
ovat likimääräisiä, joten luupeista ei saa luotettavaa groove-tietoa.

**Kuivat ja käsitellyt parit:** Superdrums kuiva ja jousikaiku (virveli 136 ms → 1,3 s), DR-110 kuiva ja
Moog-faaseri, TR-505 kuiva ja Moog-delay. Näistä saa kaikujen ja faaserin kalibrointiin pareja (kirjaston
kaikualgoritmit, jousikaiku).

### Löydös: samplerin analyysi ei vielä toimi oikeille rummuille

`ksamp::analyze` testattiin kaikilla 331 iskulla:
- **Perussävel:** tomeista ja congista vain 25 / 67 oikein (±1,5 puolisäveltä), 15 väärin (osa sävelen liu'un
  takia, osa oktaavivirheitä) ja 27 ei löytynyt. Kickeistä sävel löytyi vain 3 / 41.
- **Jakokohta:** kickeille järkevä (mediaani 9 ms). Hateille ja symbaaleille se osuu 50–80 ms:n ylärajaan, koska
  diskantti ei putoa 24 dB:tä nopeasti; jako ei niissä ole järkevä samassa merkityksessä.

Korjausehdotus oli: sävelen seuranta, loppusävel ja liuku, jako vain iskutyyppisille. **Toteutettu v0.9.0:ssa**
(alla).

### Korjattu analyysi (v0.9.0)

`ksamp::analyze` seuraa nyt säveltä: lyhytaikainen spektri 5 ms:n välein, voimakkaimmasta selvästä kehyksestä
seuranta molempiin suuntiin, alioktaavitarkistus ja lopuksi tarkennus täydellä näytetaajuudella. Tulokset:
`rootHz` = loppusävel, `startHz` = alkusävel (nollakohdista 3–12 ms:ssa), `glide` = liuku puolisävelinä,
`tonal` = jaksollisen osan osuus ja `splitFound` = löytyikö isku + runko.

Sama 331 iskun aineisto, verrattuna Hilbert-referenssiin (±1 puolisävel, loppusävel; `tools/samplepack/pitch_eval.py`):

| | vanha | uusi |
|---|---|---|
| tomit (61) | 12 | 42 (ja ~50 alle 1,5 puolisävelen) |
| cowbellit (14) | 9 | 11 |
| congat (13) | 4 | 6 (Hilbert-referenssi on congilla epävarma: useita yhtä vahvoja moodeja) |
| kickit (41) | 1 | 16 (kickin loppusävel liukuu yhä, joten "oikea" kohta on tulkinnanvarainen) |

Sävelettömiksi tunnistetaan nyt hatit (21/23 suljettua, 21/21 avointa), shakerit 8/8 ja symbaaleista 19/27.
Jako löytyy kickeistä 40/41, tomeista 55/61 ja congista 11/13, mutta suljetuista hateista enää 3/23 ja
symbaaleista 2/27. Kohinaäänellä AUTO SPLIT kytkee jaon pois. Paneeli näyttää esim.
`root A1 (from D#2, glide 6.2 st)   hit ends ~9.0 ms` tai `no hit/body split`.

## Ehdotukset ja toteutus (v0.9.0)

1. **Aikakausisatunnaistus "80S ROM"** — toteutettu (`Source/Styles.h`, TYYLI-MODUULI). F2:n oikea klikkaus tai
   Shift+F2 valitsee tyylin (FREE / 80S ROM); valinta näkyy F-palkissa (`F2 RAND 80S ROM`) ja säilyy asetuksissa.
   80S ROM arpoo vain luetellut parametrit mitatuilla alueilla (20–80 %:n persentiilit) ja jättää muut ennalleen:
   taputus 3–4 pursketta 9,5–12 ms välein ja häntä 120–400 ms, kick 50–75 Hz / pudotus 9–15 st / decay
   100–330 ms, suljettu hatti 90–200 ms, avoin 400–1000 ms, symbaalit 0,7–1,6 s, ROM 22–32 kHz ja 8–12 bittiä
   (symbaali 5–8), PERC-pituus 0,6–1,3 x mallin oletus. Lukitut pysyvät.
2. **Uudet lähtöpisteet** — toteutettu: ryhmä **ROM 80S** (17 kpl): 707 COWBELL, 505 COWBELL LO / HI,
   505 CONGA LO / HI, 505 TIMBALE, 505 RIM, 707 RIM, ROM CLAVE, ROM BLOCK, 707 TOM HI / MID / LO,
   505 TOM HI / LO, 505 CLAP ja DR-110 CLAP. Lisäksi vanha **707** sovitettiin: 4 pursketta ~11 ms välein,
   painopiste 2,6 → 2,0 kHz, -40 dB 85 → 136 ms (mitattu 150 ms). Sovitus mitattiin samoilla mittareilla kuin
   paketti (`tools/render.cpp` hyväksyy nyt parametrien korvaukset komentorivillä: `indeksi=arvo`).
   Esimerkkejä (lähtöpiste / mitattu kone): 707 COWBELL 542 Hz, painopiste 589 / 635 Hz; 505 COWBELL LO
   463 / 465 Hz; 505 CONGA LO 317 / 302–324 Hz, -60 dB 182 / 186 ms; 505 TIMBALE 351 / 360 Hz, painopiste
   899 / 872 Hz; 707 TOM HI 150 Hz, alku 201 Hz (mitattu 152 / 230). PERC-cowbelliin tuli tätä varten
   TONE (kaistanpäästön paikka) ja SPREAD (kanttiaaltojen suhde): ROM-cowbellit ovat perussävelvoittoisia,
   808 ei. 505:n LO- ja HI-cowbell ovat sama kaksisävel 465 + 674 Hz eri painotuksella.
   Ei tarkkoja kopioita: ROMin katkaisemaa pitoa (707:n cowbell soi tasaisesti ja loppuu äkkiä) PERC ei tee.
3. **Lo-fi-konehahmot** — toteutettu samplepaneeliin (LO-FI-nappi): OFF, R-50E 21 kHz, HR-16B 26,7 kHz,
   P20 27,3 kHz, XE8 30 kHz, 505 29,4 kHz, RX11 31,5 kHz, RY8 33,6 kHz ja 707 (6 bittiä). Näytetaajuus on
   noin 2,1 x mitattu kaista; bitit ovat arvaus (paitsi 707). Muille generaattoreille tyylisatunnaistus antaa
   saman aikakauden ROM-arvot.
4. **Samplerin analyysin korjaus** — toteutettu (yllä).
5. **Selaimen testiaineisto** — käyttöohje, ei koodia: paketin kansiot sopivat selaimen ja < > -selauksen
   kokeiluun. Ei testattu tässä erikseen.
6. **Kaikujen kalibrointi** — tehty kirjastoon: `kirjasto/docs/kaikujen-kalibrointi.md`. Superdrums-jousikaiku
   ≈ `Jousi (0.5, 4.5, 1.0, 0.3, ..., 1 jousi)` (RT ~3 s, kaista 0,7–2,6 kHz) ja TR-505 + Moog-delay ≈
   `Bbd (104 ms, fb 0.62, 2048 astetta)` (toistot 105 ms:n välein, -4,3 dB / toisto). Faaserista vain arvio
   (lovi ~230 Hz – 1 kHz, jakso ~0,5 s), koska DR-110:n kohinaäänet eivät toistu samanlaisina. Pum ei vielä
   käytä näitä efektejä; asetukset ovat valmiina, jos efektimoduuli tehdään.

Työkalut: `tools/samplepack/analyze_hits.py` mittaa minkä tahansa paketin, jossa on rakenne `Hits/<kone>/<ääni>.wav`.
Seuraava luonteva paketti on SampleRadarin "493 free hardware drum machine samples" (kalibrointi tunnetuille
koneille).

## Hardware Drum Machines (SampleRadar, mitattu 3.12.2026)

494 WAVia (24 bit, 44,1 kHz, stereo): **277 iskua** viideltä koneelta ja 217 luuppia (luuppeja ei mitattu).
Mittaustyökalu sama kuin edellä (`tools/samplepack/analyze_hits.py`; kategorioihin lisättiin `hat` ja `metallic`).
Luvut: `docs/mittaukset/hardware_drum_machines.json`.

| Kone | Iskuja | Tyyppi | Kaistan yläraja (mediaani) |
|---|---|---|---|
| Jomox AirBase 99 | 76 | analoginen, 909-henkinen (paljon kickejä ja virveleitä) | 20 kHz |
| Alesis HR-16B | 61 | ROM (sama kone kuin Obscure-paketissa) | 12,7 kHz |
| Nord Drum | 53 | mallintava (perkussiot, "metalic", "zapp") | 8 kHz |
| Arturia DrumBrute | 46 | analoginen | 20 kHz |
| Roland TR-8 | 41 | ACB-mallinnus (808 / 909 / 707 ...) | 16 kHz |

**Ristiintarkistus:** HR-16B:n kaistan yläraja on molemmissa paketeissa 12,7 kHz, joten mittaus toistuu eri
äänityksillä ja LO-FI-konehahmo HR-16B (26,7 kHz) pitää. Nord Drumin 8 kHz on yllättävän matala; se voi olla
äänityksen tai paketin käsittelyn tulos, ei koneen ominaisuus (tarkistettava ennen kuin siitä tehdään hahmo).

### Mittaukset kategorioittain (mediaani, suluissa 10.–90. persentiili)

| Kategoria | n | -20 dB (ms) | -60 dB (ms) | Painopiste (Hz) | Obscure-paketti, -60 dB / painopiste |
|---|---|---|---|---|---|
| kick | 41 | 46 (16–101) | 352 (173–957) | 72 (54–148) | 207 ms / 79 Hz |
| snare | 37 | 66 (34–101) | 289 (116–543) | 2556 (557–6006) | 333 ms / 1484 Hz |
| clap | 16 | 70 (15–125) | 276 (154–410) | 2218 (1530–2812) | 208 ms / 1906 Hz |
| closed hat | 22 | 50 (16–72) | 144 (62–291) | 8228 (5408–10867) | 122 ms / 7843 Hz |
| open hat | 20 | 204 (41–485) | 642 (381–1329) | 7742 (5120–9971) | 618 ms / 7438 Hz |
| cymbal | 24 | 364 (84–959) | 1128 (616–1753) | 7554 (3261–8651) | 1272 ms / 5598 Hz |
| tom | 24 | 58 (35–150) | 337 (180–781) | 220 (86–848) | |
| rim | 14 | 14 (5–54) | 62 (20–183) | 1154 (381–2228) | |
| cowbell | 9 | 123 (31–214) | 1007 (193–1556) | 731 (211–2234) | |

**Havainnot:**
- **Kickit ovat pidempiä** kuin 80-luvun ROM-koneissa (-60 dB: 352 vs 207 ms), ja vaihtelu on suuri (173–957 ms).
- **Virveleiden painopiste on kirkkaampi** (2,6 vs 1,5 kHz): kohinaosuus on suurempi kuin ROM-virveleissä.
  DrumBruten virvelit ovat kirkkaimmat (mediaani 5,8 kHz), HR-16B:n tummimmat (1,3 kHz).
- **Kickin sävelverho koneittain** (Hz, mitattu 2 / 10 / 30 / 80 / 150 ms kohdalla, mediaani):

| Kone | 2 ms | 10 ms | 30 ms | 80 ms | 150 ms | Luonne |
|---|---|---|---|---|---|---|
| Jomox AirBase 99 | 210 | 184 | 84 | 50 | 41 | hidas, pitkä pyyhkäisy (909-tyyli) |
| Roland TR-8 | 176 | 82 | 72 | 58 | 29 | nopea isku, sitten lähes tasainen |
| DrumBrute | 140 | 80 | 75 | 69 | 55 | lyhyt isku, korkea runko |
| HR-16B | 152 | 76 | 61 | 61 | 51 | ROM, tasainen runko |
| Nord Drum | 91 | 185 | 168 | 76 | 63 | sävel nousee ensin (mallinnuksen klikki), sitten putoaa |

- **Clapin purskeet:** DrumBrute on tasavälinen (noin 10,5 ms), TR-8 ja Jomox epätasaisempia (5–10 ms välit).
  HR-16B:n kaksi ensimmäistä clappia ovat identtiset (sama ROM-näyte).
- **Tomit:** Jomox matala ja pitkä (sävel 144 -> 52 Hz), TR-8 noin 220 -> 120 Hz, Nord tasainen noin 140 Hz.

### Toteutettu (v0.14.0)

1. **F8-ryhmä HARDWARE** (13 lähtöpistettä): JOMOX KICK ja KICK LONG, TR-8 KICK, DRUMBRUTE KICK, NORD KICK, JOMOX /
   DRUMBRUTE / TR-8 SNARE, DRUMBRUTE CLAP, JOMOX CLAP, JOMOX / TR-8 / NORD TOM. Kickien tarkistus (RenderTest,
   -60 dB ja sävel 120–180 ms): JOMOX 328 ms / 43 Hz (mitattu 322 / 41), TR-8 304 / 57 (296 / 58), DRUMBRUTE
   558 / 55 (547 / 55), NORD 530 / 64 (516 / 63).
2. **F2-tyyli MODERN HW**: tämän paketin 20.–80. persentiilit (Styles.h). Obscure-paketin profiili on 80S ROM.

**Sävelentunnistuksen tarkistus** (`pitch_eval.py`, 3.12.2026): kickien loppusävel 27 / 41 oikein (alle puolisävelen;
Obscure-paketissa 16 / 41), tomien 14 / 24. **Kickin alkusävel** vain 9 / 41 (alle 2 puolisävelen): arvio jää
systemaattisesti matalaksi nopeassa pyyhkäisyssä (esim. Jomox 99 Hz, oikea 208 Hz), koska alkuikkuna keskiarvoistaa
liian pitkältä ajalta. Ehdotus: alkusävel 1-4 ms:n ikkunasta tai pyyhkäisyn sovituksesta (ei vielä tehty).
HR-16B:n kaksi kickiä luettiin selvästi liian matalalle (30 / 33 Hz, oikea noin 50 Hz).

**Luupit (217):** iskujen tunnistus sekasoinnista oli liian epäluotettava groove- ja swing-mittaukseen, ja
rumpukoneiden luupit ovat kvantisoituja; kaikki hyödyllinen saatiin yksittäisistä iskuista. Luupit poistettiin.
Jatkossa paketeista kannattaa käyttää vain yksittäisiä iskuja (one-shots).

## Trance Basics (SampleRadar, mitattu 3.12.2026)

193 WAVia, joista **75 yksittäistä iskua** (DrumHits, mono 44,1 kHz); luupit, rullat ja efektit jätettiin pois.
Luvut: `docs/mittaukset/trance_basics.json`. Kaista loppuu noin 16 kHz:iin (todennäköisesti mp3- tai muu käsittely).

| Kategoria | n | -20 dB (ms) | -60 dB (ms) | Painopiste (Hz) | Hardware-paketti, -60 dB / painopiste |
|---|---|---|---|---|---|
| kick | 19 | 77 (32–156) | 228 (85–318) | 78 (57–93) | 352 ms / 72 Hz |
| snare | 16 | 49 (30–68) | 148 (130–175) | 1152 (442–2869) | 289 ms / 2556 Hz |
| cymbal (crash) | 11 | 655 (421–759) | 1025 (737–2009) | 6259 (4604–9721) | 1128 ms / 7554 Hz |
| open hat | 10 | 250 (164–311) | 378 (203–560) | 8345 (7608–8992) | 642 ms / 7742 Hz |
| clap | 8 | 86 (7–124) | 208 (130–800) | 2629 (2238–3383) | 276 ms / 2218 Hz |
| closed hat | 5 | 67 (28–89) | 121 (36–163) | 8370 (6914–9728) | 144 ms / 8228 Hz |
| tom | 5 | 47 (34–80) | 309 (303–382) | 100 (75–133) | 337 ms / 220 Hz |

**Havainnot:**
- **Kickit on viritetty:** loppusävel 50–61 Hz (mediaani 54, A1:n tienoilla). Sävel **pysyy korkealla noin 10 ms**
  (2 / 10 / 30 / 80 / 150 ms: 193 / 170 / 106 / 54 / 51 Hz) ja putoaa sitten nopeasti.
- **Punch-muoto:** -20 dB vasta 77 ms:n kohdalla mutta -60 dB jo 228 ms:ssa (rumpukoneilla 46 / 352 ms). Täysi isku ja
  nopea katkaisu jättävät tilaa bassolle.
- **Avoimet hatit ovat tiukkoja** (378 vs 642 ms): välikahdeksasosien hatti. Suljetut 121 ms.
- **Virvelit ovat hyvin yhdenmukaisia** (130–175 ms) ja tummia (1,2 kHz): runkoa enemmän kuin mattoa.
- **Clapit ovat kirkkaita ja kerrostettuja:** purskeiden välit epätasaiset (4–11 ms), "purskeita" jopa 80 ms asti.
- Säveltunnistus: kickien loppusävel 9 / 19, alkusävel 12 / 19 (monessa lyhyessä kickissä ei ehdi syntyä pysyvää
  loppusäveltä).

### Toteutettu (v0.15.0)

1. **F8-ryhmä TRANCE** (7 lähtöpistettä). RenderTestin tarkistus (-60 dB, suluissa mitattu mediaani): KICK 224 (228),
   -20 dB 70 (77), sävel 55 Hz (54); KICK LONG 396 (420, pitkät kickit); KICK SHORT 112 (121); SNARE 148 (148);
   CLAP 232 (208); OPEN HAT 360 (378); CLOSED HAT 112 (121).
2. **F2-tyyli TRANCE** (Styles.h), alueet 20.–80. persentiileistä.
3. **Taputuskone:** muutoksia ei tarvittu. Kerrostetun clapin epätasaiset välit syntyvät kahdella taputtajalla
   (CLAPPERS 2, välit 7 ms, SPACE SKEW +), ja pituus, painopiste ja purskeiden rakenne osuvat paketin clappeihin
   (mittaus samalla työkalulla: purskeet 1,5 / 9 / 17,5 / 21,5 / 27 / 31 ms ...). Pitkät "kaiulliset" clapit
   (yksi 1,9 s) saa ROOM- tai kaikuväylällä.

## Ghosthack: 20 Free Psy Kicks (Advent Calendar 2017, mitattu 3.12.2026)

20 kickiä (stereo 44,1 kHz). Luvut: `docs/mittaukset/ghosthack_psy_kicks.json`.

| Mitta | Mediaani (20.–80. persentiili) | Trance Basics -kick |
|---|---|---|
| Loppusävel (150 ms) | 38 Hz (32–45) | 54 Hz |
| Sävel 2 / 10 / 30 / 80 / 150 ms | 208 / 129 / 72 / 44 / 38 Hz | 193 / 170 / 106 / 54 / 51 Hz |
| -20 dB / -60 dB | 69 ms (55–93) / 308 ms (281–372) | 77 / 228 ms |
| Painopiste | 48 Hz | 78 Hz |

**Havainnot:**
- Psykickit ovat **matalia ja subivoittoisia**, ja pyyhkäisy on pitkä: aikavakio noin 28 ms ja 29 puolisäveltä
  (208 -> 38 Hz). Trancekickeistä poiketen sävel ei "pysy" alussa, vaan putoaa heti tasaisesti.
- **Pumin vanha PSY KICK on paljon tiukempi** (aikavakio 6 ms: 10 ms:n kohdalla 68 Hz, mitatuissa 129 Hz).
  Molemmat ovat käyttökelpoisia, mutta mitattu on "pyöreämpi" ja klassisempi.
- **Tiedostonimien sävellajit eivät vastaa mitattua loppusäveltä** (sama sävelluokka 4 / 20). Pumin analyysi ja
  riippumaton Hilbert-vertailu ovat keskenään yhtä mieltä (15 / 20 alle puolisävelen), joten nimet tarkoittavat
  jotain muuta (ehkä tarkoitettua sävellajia). Nimiä ei käytetä.

**Toteutettu (v0.16.0):** F8-ryhmä **PSY (MEASURED)**: PSY KICK DEEP (mediaani: -60 dB 324 ms, sävel 38,7 Hz;
mitattu 308 / 38), PSY KICK LOW (364 ms / 34 Hz; 80. persentiili 372 ms, matalimmat 32 Hz) ja PSY KICK HIGH
(284 ms / 46 Hz; 20. persentiili 281 ms, 45 Hz). Tarkistettu RenderTestissä.

## MIDI Klowd: Trance Drum Kit (mitattu 3.12.2026)

954 yksittäistä iskua (stereo 44,1 kHz) kansioittain: kick 433, snare 149, hi-hat 133 (avoimia ja suljettuja ei
eroteltu), clap 100, perkussio 93, crash 46. Luvut: `docs/mittaukset/midiklowd_trance_drum_kit.json`. Kaista
loppuu 12,7 kHz:iin (todennäköisesti mp3-lähde), joten yläpäätä ei kannata sovittaa tähän.

| Kategoria | n | -20 dB (ms) | -60 dB (ms) | Painopiste (Hz) |
|---|---|---|---|---|
| kick | 433 | 114 (38–274) | 354 (206–788) | 98 (59–431) |
| snare | 149 | 101 (59–184) | 229 (145–413) | 2722 (930–6613) |
| hi-hat | 133 | 72 (39–182) | 172 (80–428) | 8518 (6072–12841) |
| clap | 100 | 98 (46–202) | 304 (176–506) | 2679 (1731–4240) |
| crash | 46 | 664 (459–957) | 2012 (911–4007) | 6396 (4983–7921) |

**Havainnot:**
- **Vahvistaa Trance Basicsin kickin muodon:** sävel pysyy noin 150 Hz:ssä noin 10 ms (2 / 10 / 30 / 80 / 150 ms:
  148 / 152 / 112 / 67 / 53 Hz) ja loppusävel on noin 53 Hz (43–68). Kickit ovat pidempiä (-60 dB 354 ms).
- Clapien purskeväli 6,5 ms (5–8), virvelit kirkkaampia kuin Trance Basicsissa (2,7 vs 1,2 kHz).
- Säveltunnistus: kickien loppusävel vain 128 / 433. Suuressa osassa ei ole selvää pysyvää loppusäveltä
  (kerrostetut ja käsitellyt kickit), joten tämä ei kerro paljon analyysin tarkkuudesta.

**Toteutettu (v0.16.0):** F2 TRANCE -tyylin kickin pituuden yläraja 300 -> 360 ms.

## Techno Drum and FX (SampleRadar, mitattu 3.12.2026)

494 WAVia, joista **270 yksittäistä iskua**: 99 teknoiskua (Drum_Hits) ja 171 analogista bonusiskua (Jomox 79,
Vermona 67, Amdek 25). Luupit (174) ja efektit (50) jätettiin pois. Luvut: `docs/mittaukset/techno_drum_fx.json`.

| Kategoria (teknoiskut) | n | -20 dB (ms) | -60 dB (ms) | Painopiste (Hz) | Trance Basics, -60 dB |
|---|---|---|---|---|---|
| kick | 20 | 57 (29–93) | 141 (70–396) | 68 (56–107) | 228 ms |
| snare | 20 | 80 (53–103) | 178 (75–410) | 3166 (548–5278) | 148 ms |
| closed hat | 20 | 33 (20–52) | 57 (31–116) | 8714 (3827–12445) | 121 ms |
| open hat | 10 | 94 (56–141) | 196 (119–243) | 7441 (6720–12570) | 378 ms |
| clap | 7 | 70 (14–70) | 302 (134–582) | 2085 (1485–4677) | 208 ms |
| tom | 4 | 216 (96–254) | 431 (390–491) | 136 (80–200) | |

**Havainnot:**
- **Kick lyhyt ja tiukka:** -60 dB 141 ms (trance 228, rumpukoneet 352). Sävel 174 / 109 / 81 / 56 Hz (2 / 10 / 30 /
  80 ms) ja loppusävel noin 53 Hz: viritys kuin trancessa, mutta lyhyempi eikä alussa ole "pitoa".
- **Hatit hyvin lyhyitä:** suljettu 57 ms, avoin 196 ms (puolet trancen avoimesta).
- **Clap pärisee:** purskeet tasaisesti noin 4,5 ms välein (esim. 9,5 / 14 / 18,5 / 23,5 / 29,5 ms) ja häntä on pitkä
  (302 ms). Trancen clapit ovat kerrostettuja ja epätasaisia, rumpukoneiden 10 ms välein.
- **Virvelit kirkkaita** (3,2 kHz).
- **Bonusiskut:** Jomoxin kickit 245 ms ja sävel 193 / 168 / 86 / 51 Hz, linjassa Hardware-paketin Jomoxin kanssa.
  Vermonan ja Amdekin kaista loppuu 4–5 kHz:iin (äänitys tai käsittely), joten niitä ei käytetty sovitukseen.
- Säveltunnistus (kaikki 60 kickiä): loppusävel 28 / 60, alkusävel 18 / 60; tomit 9 / 13.

**Toteutettu (v0.17.0):** F8-ryhmä **TECHNO HITS** (RenderTest, -60 dB, suluissa mitattu): KICK 138 (141), -20 dB
50 (57); SNARE 176 (178); CLAP 272 (302); CLOSED HAT 58 (57); OPEN HAT 210 (196). F2-tyyli **TECHNO** (Styles.h).

## Drum & Bass Essentials (SampleRadar, mitattu 3.12.2026)

489 tiedostoa: 103 rumpuloopia (Beats), 196 iskua (Drum Hits), 52 basso- ja synaloopia, 70 FX:ää, 7 multisamplea.
44,1 kHz, 24 bit. Iskut ja loopit tallessa `/home/claude/packs/dnb` (ei repoon). Mittaukset
`docs/mittaukset/dnb_essentials.json`; iskut `analyze_hits.py`, loopit uudella `tools/samplepack/analyze_beats.py`
(iskut, luokitus kick / snare / hat kaistaenergiasta, 16-osaruudukko, mikroajoitus ja haamuiskut).

### Iskut (mediaani, suluissa 10.–90. persentiili)

| | -60 dB | -20 dB | Painopiste | Huom. |
|---|---|---|---|---|
| D&B kick (15) | 140 ms (114–238) | 104 ms | 91 Hz | sävel 195 / 205 / 120 / 70 / 60 Hz (2 / 10 / 30 / 80 / 150 ms) |
| Jungle kick (17) | 176 ms (155–277) | 61 ms | 129 Hz | kaista ulottuu 8 kHz:iin: breakista leikattu, isku ja huoneen ääni mukana |
| Jump Up kick (5) | 148 ms | 45 ms | 86 Hz | lyhin ja tiukin |
| Sub kick (10) | 693 ms (458–998) | 123 ms | 50 Hz | 808-tyyppinen, loppusävel noin 41–52 Hz |
| D&B snare (17) | 155 ms (67–212) | 82 ms | 3,8 kHz | kirkas, rungon sävel noin 214 Hz |
| Jungle snare (18) | 170 ms (139–284) | 76 ms | 2,7 kHz | tummempi, rungon sävel noin 218 Hz |
| Time Stretch snare (6) | 1049 ms (672–1754) | 255 ms | 1,0 kHz | aikavenytetty virveli: rakeinen, metallinen sävyhäntä |
| Jungle hat (9) | 83 ms | 55 ms | 9,8 kHz | |
| D&B hat (13) | 97 ms | 47 ms | 7,5 kHz | |

### Loopit (rytmi)

| Ryhmä | BPM | Iskuja / 16-osa | Haamuja | Mikroajoitus (mediaani) | Swing | Virveli 2 ja 4 |
|---|---|---|---|---|---|---|
| DnB Beat (21) | 170–180 | 1,03 | 44 % | 2,1 ms | ~0 | 17 / 21 |
| Jump Up Beat (6) | 180 | 0,98 | 41 % | 2,2 ms | ~0 | 5 / 6 |
| Jungle Beat (11) | 170–175 | 1,09 | 23 % | 3,2 ms | ~0 | 4 / 11 |
| Drum Machine Jungle (20) | 165–170 | 0,97 | 38 % | 7,2 ms | ~0 | 8 / 20 |
| Sped Up Break (13) | 160 | 1,00 | 31 % | 9,0 ms | +9 ms | 7 / 13 |

(Haamu = yli 12 dB loopin kovinta iskua hiljempi. Swing = parittomien 16-osien myöhästys parillisiin nähden.)

Löydökset:
- **Kaksiaskel (two-step) on DnB:n runko:** kick askeleilla 1 ja 11 (eli "1" ja "3:n jälkeinen 16-osa"), virveli
  askeleilla 5 ja 13 (2 ja 4). Esim. Beat 06, 09, 11, 14, 20 ja Jump Up 01 lähes sellaisenaan.
- **Haamuiskut tekevät grooven:** 30–45 % iskuista on hiljaisia virveleitä ja hatteja 16-osien väleissä. Kolme
  tasoa riittää: haamu (noin -15 dB), normaali, aksentti.
- **Ohjelmoidut beatit ovat ruudukossa** (mikroajoitus noin 2 ms, ei swingiä). **Nopeutetut breakit** (alkuperäiset
  funk-breakit) säilyttävät soittajan ajoituksen: noin 9 ms poikkeamat ja selvä swing.
- **Jungle = pilkottu break uudelleen järjesteltynä:** virvelit siirtyvät pois 2:lta ja 4:ltä, tiheitä virvelisarjoja ja
  32-osarullia (Roll-loopit: virvelit tasaisesti kiihtyen). Kickit ja virvelit ovat breakin omia, joten niissä
  kuuluu huone ja yläpää (Jungle kick 8 kHz:iin).
- **Time Stretch -virveli** on oma äänensä: vanhan samplerin aikavenytys tekee virvelin hännästä rakeisen, sointuvan
  surinan (painopiste 1 kHz, sekunnin mittainen).

**Toteutettu (v0.19.0):** F8-ryhmä **DNB / JUNGLE** (RenderTest, -60 dB, suluissa mitattu): DNB KICK 152 (140) ja
loppusävel 60,6 Hz (60); JUNGLE KICK 174 (176); JUMP UP KICK 138 (148), -20 dB 40 (45); SUB KICK 686 (693);
DNB SNARE 138 (155); JUNGLE SNARE 156 (170); DNB HAT 92 (97); JUNGLE HAT 78 (83); TIME STRETCH SNARE -40 dB noin
740 ms (~1049). Rytmilöydökset sekvensseriin ja break-generaattoriin (docs/SUUNNITELMA.md, Breakbeatit).

## Syvempi mittaus kaikista paketeista ja vertailu Pumin omiin ääniin (3.12.2026)

Uusi työkalu `tools/samplepack/analyze_deep.py` (1788 iskua: hardware, techno, trance basics, MIDI Klowd, psy, D&B) ja
sama mittaus Pumin 198 lähtöpisteestä (`tools/render.cpp --single`). Mitattu: iskun osuus energiasta (5 ms), kirkkauden
kulku ajassa (painopiste 0–5, 20–60 ja 100–200 ms), verhon muoto (t40 / t20: 2 = eksponentti, alle 2 = kupera),
stereoleveys, aaltomuodon epäsymmetria, kickin iskun yläpää ja harmoniset, virvelin runko / matto, hatin alaraja.
Yhteenveto: `docs/mittaukset/syvamittaus_yhteenveto.json` (20 / 50 / 80 %).

Menetelmähuomio: kickin harmoniset mitataan vasta, kun sävel on asettunut (alle 4 % loppusävelestä). Ensimmäinen
versio mittasi kiinteästä 60 ms:n kohdasta, jolloin sävelpyyhkäisy vuoti 2. harmonisen kaistalle ja psy-kickit
näyttivät säröisiltä (-15 dB). Oikeasti psy-kickien häntä on lähes puhdas sini (H2 -30 dB, H3 -45 dB).

| Löydös | Paketit | Pum ennen | Tehty / idea |
|---|---|---|---|
| Virvelin häntä tummenee tai pysyy (painopiste 20–60 ms 2,6–3,2 kHz, 100–200 ms 1,4–3,0 kHz) | techno, D&B, jungle | kirkastui: 6,7–7,6 kHz → 8,6–9,0 kHz | lähtöpisteet sovitettu (alla); idea WIRE DAMP |
| Virvelin iskun osuus energiasta 5–23 % | kaikki | 39–47 % | SNAP alas; alle noin 25 %:n ei päästä: idea (tiivis runko) |
| Trance-virveli on runkovoittoinen (runko / matto +11 dB, painopiste 0,9 kHz) | trance basics | +3,9 dB, 2,9 kHz | sovitettu: +9,8 dB, 1,0 kHz |
| Hattien alaraja (5 % energiasta) 2,5–3,9 kHz | techno, trance, D&B, MIDI Klowd | 1,4–1,8 kHz | HP FREQ ylös lähtöpisteissä |
| Suljettujen hattien verho on kupera (t40 / t20 = 1,3–1,7) | techno, trance, D&B | 2,0–2,5 (eksponentti) | idea: jatkuva DECAY CURVE (nyt vain EXP / LINEAR) |
| Psy-kickin iskun yläpää -3 dB rungosta, 2,4 ms | Ghosthack | -9…-13 dB, 1,1 ms | CLICK 50 %, 3 ms |
| Modernin kickin runko on tasainen: verhon huippu vasta 24–38 ms | psy, MIDI Klowd, D&B | 3–5 ms | kokeiltavaksi: HOLD 20–30 ms |
| Techno-kickeissä pariton särö (H3 -15 dB > H2 -21 dB) | techno | H2 ≈ H3 ≈ -28 dB | idea: TAPE / BODY DRIVE -versio |
| Hatit ja taputukset stereona (sivu / keski -14 dB, häntä leveämpi kuin isku) | vain MIDI Klowd (muut monoa) | hatit, symbaalit ja kickit monoa | idea: hatin WIDTH |
| Taputuksen purskeiden välit eivät tyhjene (yläpää -20 dB vasta 35–64 ms) | hardware, trance, MIDI Klowd | 8 ms (purskeiden väli putoaa yli 20 dB) | idea: SMEAR |
| Epäsymmetrinen aaltomuoto (huippujen suhde jopa 1 : 2) | trance basics: kick, virveli, tom | – | idea: PHASE AUTO (kierto, joka minimoi huipun) |

**Sovitetut lähtöpisteet** (koordinaattihaku renderöimällä, `analyze_deep.analyze`; RenderTestin pituustavoitteet ennallaan):
DNB SNARE (painopiste 20–60 ms 6671 → 3191 Hz, mitattu 3214), JUNGLE SNARE (häntä 5653 → 3316 Hz, mitattu 3016),
TECHNO SNARE (7640 → 1980 Hz, mitattu 2838; häntä 8992 → 2850, mitattu 1515), TRANCE SNARE (2911 → 1045 Hz, mitattu 929),
TECHNO CLOSED / OPEN HAT, TRANCE CLOSED / OPEN HAT ja DNB HAT (alaraja noin 2,9–3,7 kHz, mitattu 2,5–3,9),
PSY KICK DEEP / LOW / HIGH / 47 / HEAD (isku -13…-9 → noin -6 dB, 2,9 ms).

## Yhteenveto: genreprofiilit (3.12.2026)

| | Kick -60 dB | Kickin loppusävel | Avoin hatti | Clapin purskeväli | Virvelin painopiste |
|---|---|---|---|---|---|
| 80S ROM (Obscure) | 207 ms | 50–75 Hz | 618 ms | ~11 ms | 1,5 kHz |
| MODERN HW (Hardware) | 352 ms | ~55 Hz | 642 ms | ~10 ms | 2,6 kHz |
| TRANCE (Trance Basics, MIDI Klowd) | 228–354 ms | ~54 Hz, sävel pysyy alussa ~10 ms | 378 ms | 5–11 ms epätasainen | 1,2–2,7 kHz |
| PSY (Ghosthack) | 308 ms | ~38 Hz, pitkä pyyhkäisy | – | – | – |
| TECHNO (Techno Drum and FX) | 141 ms | ~53 Hz | 196 ms | ~4,5 ms tasainen | 3,2 kHz |
| DNB / JUNGLE (D&B Essentials) | 140–176 ms | ~60 Hz (sub-kick 41–52 Hz) | – (hatit 83–97 ms) | – | 2,7–3,8 kHz |

Puuttuu vielä: psytrancen muut rummut (hatit, clapit) PSY-tyyliä varten.


## TR-808 (Michael Fischer / Technopolis 1994, Dirt-Samples-kokoelmasta, mitattu 4.12.2026)

116 WAVia (16 bit, 44,1 kHz) oikeasta TR-808:sta (sarjanumero 103852) yksittäislähdöistä. Jokaisesta säätimestä viisi
asentoa: tiedostonimen numerot 00, 25, 50, 75 ja 10 (= täysi). BD: TONE + DECAY, SD: TONE + SNAPPY, CY: TONE + DECAY,
OH: DECAY, tomit ja kongat: TUNING. Lähde: github.com/tidalcycles/Dirt-Samples (kansiot 808, 808bd, 808sd, ...).
Luvut: `docs/mittaukset/tr808_fischer.json`, työkalu `tools/samplepack/analyze_808.py`. Tämä yksilö soi noin 3 %
nimellistä korkeammalta (cowbell 558 / 824 Hz, nimellinen 540 / 800 Hz).

| Ääni | Mitattu |
|---|---|
| BD | Häntä 49,8 Hz kaikilla säädöillä. Sävel: ~140 Hz (3 ms) → 108 (6 ms) → 66 (10 ms) → 58 (20 ms) → 52,4 (40 ms) → 50,3 (80 ms). DECAY: -20 dB 45 / 105 / 290–470 / 610 / 1130 ms. TONE lisää vain alun naksun (yli 1 kHz:n energia -49 → -36 dB). |
| SD | Kaksi sointia: 172 Hz ja 339 Hz (suhde 1,97). TONE ristihäivyttää (00: 172 hallitsee, 10: 339 on +10 dB). 172 Hz: -20 dB 64 ms; 339 Hz: 12–22 ms. SNAPPY: kohina kaistalla 1,5–6 kHz, huippu ~3 kHz, -20 dB 77 ms, -40 dB 145 ms. Alussa sävel ~+15 % (3 ms). |
| LT / MT / HT | 81–99 / 125–154 / 170–212 Hz. Lähes puhdas sini, sävelen ylitys alussa +30–40 % (3 ms), -20 dB 190 / 130 / 97 ms. Kohinaa yli 2 kHz -33...-39 dB. |
| LC / MC / HC | 185–225 / 259–319 / 375–466 Hz. Puhdas sini, ylitys vain +3–15 %, -20 dB 175 / 88 / 78 ms. |
| CH | Kaista 6–14 kHz (alle 3 kHz -22 dB tai alle), tiheä viivasto (96 huippua välillä 5–10 kHz). -20 dB 41 ms, -40 dB 75 ms. |
| OH | Kaista 5,5–9 kHz, yli 10 kHz -10...-20 dB (tummempi kuin CH). Verho on tasanne ja nopea loppu: OH10 -3 dB (80 ms), -7 dB (150 ms), -11 dB (300 ms). Pitkien tiedostojen loppu voi olla leikattu. |
| CY | Kaksi kaistaa: ~3 kHz (pitkä, -20 dB jopa 2 s) ja 6–8 kHz (lyhyt, 0,2–0,6 s). TONE painottaa yläkaistaa ja nopeuttaa alkua (TONE 00: nousu ~15 ms, TONE 10: heti). DECAY: -40 dB 0,6–0,8 s ... 1,7–2,5 s. |
| CP | Purskeet 0,7 / 12,0 / 25,4 / 36,6 ms (viimeinen voimakkain), kaista ~0,85–1,2 kHz. Häntä pitkä ja hiljainen: -16 dB (80 ms), -27 dB (150 ms), -36 dB (300 ms), -42 dB (500 ms). |
| CB | 558 Hz (-12 dB) + 824 Hz (0 dB) + parittomia yläsäveliä. Kaksivaiheinen verho: -17 dB (40 ms), sitten hidas: -25 dB (150 ms), -37 dB (300 ms). |
| CL / RS / MA | Claves 2422 Hz, -40 dB 33 ms. Rimshot 468 / 930 / 1715 Hz, -40 dB 12 ms. Maracas: kohina yli 8 kHz, verho NOUSEE 20 ms ja katkeaa. |

### Vertailu Pumin 808-ääniin (v0.25.0)

| Pum | Ero oikeaan |
|---|---|
| 808 KICK | Loppusävel 52,6 Hz (oikea 49,8). Alun pyyhkäisy liian pieni: 70 Hz (3 ms) vs. ~140 Hz. Nykyisillä säätimillä pääsee lähelle: TUNE 49,8, PITCH 20 st / 3 ms, PITCH 2 3–3,5 st / 25–30 ms, FOLLOW 0 → 92 / 82 / 68 / 55 / 52,4 / 50,3 Hz. |
| 808-ISH SNARE | Vain yksi sointi (176 Hz), 339 Hz:n sointi puuttuu. Kohina liian kirkas (painopiste 4,5 kHz, energia yli 10 kHz:ssä; oikeassa huippu ~3 kHz). |
| 808-ISH CLOSED / OPEN | Viivasto liian harva (6 huippua välillä 5–10 kHz, oikeassa 96; MODES 120:llakin 39) ja alapää vuotaa (1–3 kHz -14...-4 dB, oikeassa -37...-22 dB). Nykyinen hattimoottori ei taivu tähän: tarvitaan kuuden kanttiaallon lähde ja jyrkkä kaistanpäästö. |
| 808 (clap) | Kaista ja purskeet lähellä (väli 10 ms, oikea ~12 ms), mutta häntä loppuu 210 ms:ssa; oikeassa hiljainen häntä jatkuu yli 500 ms. |
| 707 COWBELL | Taajuudet 540 / 800 Hz ovat 808:n, mutta painotus väärin päin (540 hallitsee) ja verho yksivaiheinen. |
| Puuttuu kokonaan | 808-symbaali, 808-tomit ja -kongat, claves (ROM CLAVE 2145 Hz on lähin), 808-rimshot, maracas. |

### Kalibrointi v0.26.0 (4.12.2026)

| Pum | Tulos (oikea → Pum) |
|---|---|
| 808 KICK | Sävel 10 ms:stä eteenpäin: 65 / 58 / 52,4 / 50,3 / 49,8 Hz → 66 / 54 / 52,8 / 50,6 / 49,8 Hz. Alun 3–6 ms jää matalammaksi (150 / 109 → 97 / 83 Hz). |
| 808 SNARE | -20 dB 60 → 56 ms, -40 dB 130 → 125 ms; kaistat 2–3 dB:n sisällä. Uusi säädin 808 TONE (toinen sointi). |
| 808 CLOSED | -20 dB 41 → 41 ms, -40 dB 75 → 78 ms. Spektri 3–5 dB:n sisällä 3–16 kHz. |
| 808 OPEN | Spektri kuten yllä; verho kuperaksi (DECAY CURVE 0,5). |
| 808 CYMBAL | Kaksi kaistaa. ROM on enintään 2 s, joten pisin oikea DECAY (3,5 s) ei onnistu: vaatisi ROM LEN -rajan noston. |
| 808 (clap) | Purskeväli 12 ms, häntä -17 / -24 / -38 / -41 dB (80 / 150 / 300 / 500 ms; oikea -16 / -27 / -36 / -42). |
| 808 COWBELL | 540 Hz -10,9 dB, 800 Hz 0 dB, 2 × 540 Hz -10 dB (oikea -12 / 0 / -13); verho -10 / -15 / -20 / -25 / -39 dB (20 / 40 / 80 / 150 / 300 ms; oikea -11 / -17 / -21 / -25 / -37). |
| 808 TOM LO | -20 dB 183 → 178 ms, sävel 123 / 110 / 90 → 116 / 99 / 87 Hz (3 / 6 / 10 ms). |
| 808 RIMSHOT | Karkein: 930 Hz osuu, 1715 Hz jää ~12 dB liian hiljaiseksi (KLIP-mallin suhteet). |

## Dirt-Samples: Drumtraks, DR-55, DR-110, LinnDrum-hatit (mitattu 4.12.2026)

Sama lähde kuin TR-808 (github.com/tidalcycles/Dirt-Samples; kansiot drumtraks, dr55, dr2, linnhats). Pieniä ja osin
lyhyiksi leikattuja sarjoja, joten näistä saa lähinnä taajuudet ja kaistat, ei luotettavia häntiä.

| Kone | Havainnot |
|---|---|
| Sequential Drumtraks (13) | Kick 66 Hz, vain 114 ms (-40 dB 78 ms). Virveli 175 Hz + 252 / 319 Hz, kaista ~10,7 kHz. Tomit 106 ja 142 Hz, puhtaita (yläsävelet -27 dB). Cowbell 425 Hz lähes yksin (915 Hz -17 dB). Clap matala: 650–1200 Hz, kaista vain 3 kHz. Hatit 5,1 kHz:n huippu, kaista 16,5 kHz. Tamburiini 6,1–6,7 kHz. |
| Boss DR-55 (4) | Kick 59 Hz puhdas sini, -40 dB 71 ms. Virveli 319 Hz + kohina. Rimshot 1357 Hz, 15 ms. Hatti 7,7–8,6 kHz. |
| Boss DR-110 (6) | **Hatit ja symbaali käyttävät samaa kanttiaaltoperiaatetta kuin 808:** samat viivat joka äänessä (5571 / 6686 / 7101–7183 / 7800 Hz), symbaalissa lisäksi 3343 Hz. Kick 50,5 Hz, -40 dB 90 ms. Clap 820–990 Hz, häntä -40 dB 323 ms (kuten 808). Virveli 245 Hz. |
| LinnDrum-hatit (6) | Kaista 12–15,9 kHz (ROM), painopiste 7–9,5 kHz; -20 dB 54–220 ms (kuusi eri pituutta = decay-säädin). |

Mahdollinen jatko: WAVE 808 -lähteelle DR-110-viritys (eri oskillaattoritaajuudet), jos halutaan DR-110-hatit.

## House Percussion (SampleRadar, käyttäjän lataama, mitattu 4.12.2026): svengi, clapin ajoitus ja käsittely

429 WAVia: 48 neljän tahdin luuppia (kaikki 127,0 BPM) kolmena versiona (original, processed, processed no kick) ja
jokaisesta viisi sooloraitaa (individual parts), lisäksi kittikohtaisia combi-luuppeja. Samplet eivät mene repoon.
Kysymys (käyttäjä): miksi housen rytmi keinuu ja miksi clap "istuu" eikä kuulosta ulkopuoliselta.

**1. Svengi on 16-osien svengiä, noin 56 %.** Sooloraitojen iskut 16-osaruudukkoa vasten (2800–4000 iskua):
neljäsosat ja 8-osien takapotkut ovat ruudussa (huippu 0 ms), mutta **parittomat 16-osat myöhästyvät 10–15 ms**
(selvä huippu; 127 BPM:ssä 14 ms = 56 % svengi, MPC:n klassinen asetus). Luuppikohtaisesti: noin puolet luupeista
55–56 %, loput suoria (50–53 %). Svengi on siis pieni ja tasan sama kaikilla raidoilla, ei satunnaista "humanisointia".

**2. Clap alkaa tasan ruudussa, mutta sen pääosa tulee myöhässä.** Yhdeksän backbeat-raitaa (clap / snare iskuilla 2 ja 4):
ensimmäinen purske alkaa samalla hetkellä kuin kick (ero alle 2 ms), mutta **voimakkain kohta on 12–35 ms iskun jälkeen**
(mediaani 14 ms; viidessä yhdeksästä yli 12 ms). Clap ei siis kilpaile kickin transientin kanssa, vaan kick lyö ensin ja
clapin runko täyttää heti sen jälkeisen hetken. (Vrt. oikea 808-clap: pääpurske 37 ms.)

**3. Käsittely on väyläkompressiota, joka nostaa iskujen välit.** Original vs. processed (47 paria, sama huipputaso):
crest 12,7 → 9,6 dB, RMS +2,4 dB. Yhden iskun (neljäsosan) sisällä: kickin kohdalla taso laskee 0,6–1,7 dB ja **iskun
loppupuoli nousee 1,5–3,5 dB** (suurin nosto juuri ennen 8-osan takapotkua). Kick siis painaa koko väylää ja muu
materiaali "hengittää" sen tahdissa: tämä liimaa clapin, hatit ja kickin samaan liikkeeseen. Sävy: 120 Hz – 1 kHz +1 dB
(lievä saturaatio), muuten ennallaan.

Yhteenveto: keinunta = 56 %:n 16-osasvengi + väyläkompression pumppaus neljäsosien tahdissa; clapin istuvuus = alku
ruudussa, runko 15–30 ms myöhemmin, ja sama kompressori kuin kickillä.

## Seitsemän SampleRadar-pakettia (käyttäjän lataamat, mitattu 4.12.2026 myöhäisillalla)

Minimal House (350), Vintage House & Techno (364), Swung & Skippy (500), Sidechained & Gated (558), Minimal Percussion (399),
Ultimate Hi-hat (954) ja Drum Samples (934, mukana akustisia kittejä nopeuskerroksin). Työkalu: `tools/samplepack/groove.py`
(svengin tunnistus: iskujen vaihe neljäsosan sisällä sovitetaan 16-osa- ja 8-osasvengin malleihin).

### Svengi genreittäin (MPC-prosentteina, 50 = suora; Pumin SWING = (MPC − 50) × 4)

| Aineisto | Suoria | 16-osasvengi (10 / 50 / 90 %) | 8-osasvengi |
|---|---|---|---|
| House Percussion, sooloraidat (218) | 26 % | 68 %: 53 / 54,8 / 66,5 | 6 % |
| Minimal House, beatit (63) | **70 %** | 30 %: 55 / 58,5 / 66,5 | – |
| Minimal House, perkussiot (125) | **90 %** | 6 % (55–60) | 4 % |
| Vintage House & Techno (73) | 53 % | 47 %: 51 / 52,5 / 64 | – |
| Ultimate Hi-hat, luupit (276) | 54 % | 46 %: 51 / 53 / 60 | – |
| Minimal Percussion, rytmiluupit (158) | 53 % | 31 %: 54 / 60,5 / 68 | 16 % (64–74) |
| Swung: rumpukoneet (DrumBrute, DX, TR-8) | 8 % | 90 %: 59 / 66 / 71 (lähes trioli) | – |
| Swung: MPC Swing (52) | 17 % | 56 %: 55 / 59,5 / 62 | 27 % (56–74) |

Havainto: perushouse svengaa kevyesti (54–56), **minimal house on useimmiten täysin suora**, ja kun se svengaa, se svengaa
selvästi enemmän (58–66). Rumpukoneiden oma svengi on lähellä triolia (66).

### Käsittelyn vaikutus: sama luuppi neljällä tavalla (Vintage House & Techno, 82 sarjaa: Neutral / Compressed / Tape / Room)

| Käsittely (Mix-luupit, n = 30) | Crest | RMS | Iskun sisäinen profiili (8 viipaletta) | Spektri |
|---|---|---|---|---|
| Compressed | 19,6 → 17,9 dB | +1,9 dB | isku −1,7 dB, välit **+2,5 … +4,5 dB** | 250 Hz – 16 kHz +2,4 … +4,1 dB (välien sisältö nousee) |
| Tape | 19,6 → 17,2 dB | +1,1 dB | alku +1,9 dB, loppu −1,5 dB | 20–60 Hz **+3,7 dB**, 2–8 kHz −1 dB |
| Room | 19,6 → 17,1 dB | +2,9 dB | lähes ennallaan | 250–500 Hz +1,4 dB, 2–16 kHz −1 … −1,9 dB |

Compressed vahvistaa House Percussion -mittauksen: väyläkompressio painaa iskua ja nostaa välejä, tässä jopa 4–6 dB:n erolla
(Pumin GLUE antaa testikuviolla +2,0 dB, joten GLUE voisi olla voimakkaampi tai säädettävä).

### Sidechain-pumppauksen muoto (Sidechained & Gated: padit ja atmosfäärit, 558 luuppia, 1/2, 1/4 ja 1/8)

Syvyys **−15 … −23 dB** (mediaani noin −17 dB neljäsosapumpussa). Pudotus on nopea (alle 1/12 jaksosta). Laitteittain:
dbx (kompressori): välitön pudotus ja tasainen, eksponentiaalinen palautuminen, −3 dB:iin noin 50–60 % jaksosta pudotuksen
jälkeen; DS201 (gate): tasainen pohja 20–30 % jaksosta ja sitten nopea palautuminen (−3 dB 10–15 %:ssa). −1 dB saavutetaan
vasta jakson lopussa (80–95 %). Tämä on suoraan sidechain-idean (PALAUTE 20) verhon malli: DEPTH, HOLD, RELEASE ja muoto.

### Akustinen kitti nopeuskerroksin (Drum Samples, Kit 1 close / Kit 2 room)

- **Suljettu hatti:** kovempi isku on kirkkaampi ja pidempi: painopiste 6,4 → 11 kHz ja −20 dB 38 → 130–170 ms (tasoero 10 dB).
- **Virveli:** huippu −18 → −4 dB; −20 dB 67 → 88 ms (kova soi pidempään); painopiste laskee hieman (3,0 → 2,1 kHz), koska
  runko (200 Hz) kasvaa enemmän kuin matto. Ilman mattoa: 195 Hz, −20 dB 110–130 ms.
- **Kick:** 38 Hz, −40 dB 250–330 ms; kovimmissa iskuissa perustaajuus hyppää 57–60 Hz:iin.
- Kokoelman mediaanit: akustinen virveli −20 dB 77 ms / −40 dB 187 ms / 1,9 kHz; suljettu hatti 78 / 167 ms / 7,1 kHz; avoin
  hatti 430 / 746 ms; kick 73 / 246 ms, 42 Hz; rimshot 96 / 249 ms; sidestick 59 / 178 ms.

### Hatit ja minimal-perkussiot (iskut; luvut `docs/mittaukset/hihat_minimalperc_hits.json`)

- Ultimate Hi-hat: suljetut −20 dB 37–78 ms, painopiste 7,0–9,0 kHz (elektroniset ja akustiset samalla alueella); avoimet
  akustiset −20 dB 300–900 ms, elektroniset 140–200 ms (yksi sarja 680 ms).
- Minimal Percussion (171 iskua): hyvin lyhyitä (−20 dB 9–23 ms, −40 dB 55–137 ms), painopiste tasaisesti 0,5–8 kHz,
  kolmannes selvästi sävelellisiä (perustaajuus 400–1000 Hz). Sopii PERC-generaattorin KLIP / KLOP / KLUP-malleille
  lyhyellä decaylla.

## Kahdeksan pakettia lisää (käyttäjän lataamat, mitattu 5.12.2026 yöllä; pikamittaus iskuista)

Ultra Minimal (205), Lo-fi Sampler (533), Modular Percussion (500), Retro Video Game (223), Hats, Cymbals & Gongs (270),
Essential Drumkit (494, 16 kittiä), Old School Euphoria (146, lähinnä syntikoita) ja "drums" (149, trance-tyyliset iskut).
Mediaani (10–90 %). Luupit, svengi ja lo-fi-samplereiden vertailu ovat vielä mittaamatta.

| Ryhmä | n | -20 dB (ms) | -40 dB (ms) | Painopiste (Hz) |
|---|---|---|---|---|
| **Akustinen hatti, suljettu** (HCG) | 31 | 73 (44–391) | 124 (77–593) | 8176 (6624–10701) |
| **Akustinen hatti, avoin** (HCG) | 15 | 487 (226–713) | 885 (365–1226) | 6926 (3956–8009) |
| Rumpukonehatti, suljettu | 25 | 44 (25–88) | 90 (37–113) | 10123 (6139–13933) |
| Rumpukonehatti, avoin | 20 | 237 (86–333) | 326 (183–892) | 7888 (5964–11597) |
| Syntetisoitu hatti, suljettu / avoin | 12 / 20 | 38 / 308 | 53 / 522 | 9620 / 9643 |
| Akustinen symbaali | 50 | 458 (229–1123) | 1688 (744–2988) | 3399 (1463–5510) |
| Rumpukonesymbaali | 26 | 433 (200–750) | 747 (373–1902) | 5697 (3942–7094) |
| MS-20-rumpuiskut | 137 | 167 (44–621) | 245 (61–1251) | 1071 |
| Modulaariperkussio | 81 | 52 (15–527) | 228 (41–906) | 1358 (279–5544) |
| Lo-fi-samplerin rumpuiskut | 224 | 91 (41–261) | 193 (92–551) | 1484; kaistan yläraja 8,2 kHz (0,7–11,7) |
| Trance-kick ("drums") | 22 | 146 (101–220) | 180 (149–268) | 60; perustaajuus 55 Hz (51–62) |
| Trance-clap / -hatti / -virveli | 12 / 32 / 10 | 87 / 120 / 187 | – / 149 / 243 | 2105 / 6379 / 2953 |

Havaintoja: **akustinen avoin hatti on tummempi kuin suljettu** (6,9 vs. 8,2 kHz) ja akustiset hatit soivat noin 1,5–2 kertaa
pidempään kuin rumpukoneiden (suljettu 73 vs. 44 ms, avoin 487 vs. 237 ms): suoraan ACOUSTIC-tilan (PALAUTE 33) OPENNESS-säätimen
alueet. Essential Drumkitin **toisen TR-808-yksilön** kick soi 50 Hz:ssä (kuten Fischerin 49,8 Hz), mutta hatin vahvin viiva on
7172 Hz (Fischerin yksilössä 6588 / 6814 Hz): viivojen paikat ovat siis yksilökohtaisia, kaista ja pituus koneen ominaisuuksia.
Lo-fi-samplerien kaista päättyy noin 8 kHz:iin (LOFI HOUSE CLAPin 18 kHz:n RATE voisi olla matalampi).

### Samojen kahdeksan paketin luupit ja lo-fi-samplerit (5.12.2026)

| Aineisto | Suoria | 16-osasvengi (10 / 50 / 90 %) |
|---|---|---|
| Ultra Minimal, beatit (40) | **83 %** | 17 %: 52 / 57,5 / 65 |
| Retro Video Game: GameBoy-beatit (44) | **86 %** | 9 % |
| Retro Video Game: 8-bittiset beatit (30) | 40 % | 60 %: 51 / 55,5 / 63 |
| Lo-fi Sampler: S900-beatit (20) | 25 % | 60 %: 51 / 57 / 65 |
| Lo-fi Sampler: bit crusher -beatit (35) | 51 % | 37 %: 52 / 53,5 / 61 |

Ultra Minimal vahvistaa Minimal House -havainnon (minimal on suoraa), ja GameBoy-rytmit ovat lähes aina suoria. Trance-luupeissa
("drums", 38 kpl, 140 BPM) ja Old School Euphoriassa tunnistin antoi 65–70 %:n "svengin", mutta syy on todennäköisesti
viive-efektien ja rullien iskut (pisteellinen 8-osa), ei svengi: tulos epäluotettava, ei käytetä.

**Lo-fi-samplerien kaista** (taajuus, jonka alla on 99,5 % energiasta, mediaani): Casio SK-1 **1,8 kHz** (0,9–2,6), 8-bittinen
"Dirty Disco" 5,7 kHz, Bugbrand-murskain 5,1 kHz, Akai S900 7,3 kHz (5,2–9,0). Bittisyyttä ei näe tallenteista (analoginen ketju).
Lo-fi-housen väri on siis ennen kaikkea kapea kaista: Pumin LOFI HOUSE CLAP (RATE 18 kHz, LP 5,2 kHz) on S900:n luokkaa; SK-1-väri
vaatisi LP:n noin 2 kHz:iin. Ultra Minimalin rumpuiskut (133): -20 dB 107 ms (50–282), painopiste 245 Hz (matalia tömähdyksiä ja
syntetisoituja tomeja, ei klikkejä kuten Minimal Percussionissa).

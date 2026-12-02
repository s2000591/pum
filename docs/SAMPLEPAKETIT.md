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

Korjausehdotus: sävel Hilbert-taajuusseurannalla (sama, jolla tämä mittaus tehtiin), ilmoitetaan loppusävel ja
liuku (esim. `A1 55 Hz, isku +1,2 okt`); jakokohdan ehdotus vain kick-, tom- ja virvelityyppisille.

## Ehdotukset (harkittavaksi, ei toteutettu)

1. **Aikakausisatunnaistus "80S ROM"**: F2:n alueet yllä olevista luvuista (kickin pudotus ja decay, clapin
   purskevälit 10–12 ms ja häntä, hattien painopiste ja pituus, tomien sävelalue). Sama rakenne kuin
   genresatunnaistuksessa, eli tämä paketti on ensimmäinen "tyylipaketti".
2. **Uudet lähtöpisteet mitatuista koneista**: TR-707 CLAP ja TR-505 CLAP (purskeet ja häntä), DR-110 CLAP,
   ROM-cowbellit (PERC: 468 / 694 Hz, 150 ms), ROM-tomit ja -congat, rimshot ja klaavi (KLIP), puupalikka (KLOP).
   Pumin nykyinen 707-lähtöpiste kannattaa tarkistaa näitä vasten.
3. **Konehahmot lo-fi:lle**: kaistan yläraja ja näytetaajuus koneittain (Kawai 10 kHz, HR-16B 12,7 kHz,
   P20 13 kHz, TR-505 14 kHz) valmiiksi SAMPLE- ja muiden generaattorien LO-FI-asetuksiksi.
4. **Samplerin analyysin korjaus** (yllä), testiaineistona tämä paketti.
5. **Selaimen testiaineisto**: 14 kansiota ja 498 tiedostoa, sopiva selaimen ja < > -selauksen kokeiluun.
6. **Kaikujen kalibrointi** kuivista ja käsitellyistä pareista (jousikaiku, faaseri, delay).

Työkalut: `tools/samplepack/analyze_hits.py` mittaa minkä tahansa paketin, jossa on rakenne `Hits/<kone>/<ääni>.wav`.
Seuraava luonteva paketti on SampleRadarin "493 free hardware drum machine samples" (kalibrointi tunnetuille
koneille).

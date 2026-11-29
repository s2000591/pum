# Pum

Rumpusyntikka äänisuunnitteluun (VST3 + Standalone, Windows). Ei geneerinen rumpukone, vaan tarkka säätö
ja nopea tapa tehdä omia rumpunäytteitä: soita, säädä, paina **F10**, ja WAV on kansiossa nimellä
`clap001.wav`, `clap002.wav` … ilman yhtään dialogia.

Ulkoasu on 80-luvun pääte: musta pohja, meripihkan värinen fosforiteksti (myös vihreä, valkoinen ja C64-teema).

![Käyttöliittymä](samples/kayttoliittyma.png)

Suunnitelma: [docs/SUUNNITELMA.md](docs/SUUNNITELMA.md)

## Versio 0.1: runko ja taputusgeneraattori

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

## Näytteet

Jokaisesta lähtöpisteestä neljä iskua (elävyys kuuluu, viimeinen hiljaisempi):
[INIT](samples/00_init.mp3) ·
[808](samples/01_808.mp3) ·
[909](samples/02_909.mp3) ·
[LINN](samples/03_linn.mp3) ·
[CROWD](samples/04_crowd.mp3) ·
[CHIP NES](samples/05_chip_nes.mp3) ·
[TECHNO METAL](samples/06_techno_metal.mp3) ·
[TRAP STACK](samples/07_trap_stack.mp3) ·
[GOA](samples/08_goa.mp3)

## Kääntäminen

```
git clone --recursive https://github.com/s2000591/pum
cmake -B build -A x64
cmake --build build --config Release
```

GitHub Actions kääntää Windows-version jokaisesta pushista; versionumeron nosto tekee julkaisun.

Fontit: IBM Plex Mono ja VT323 (SIL Open Font License, ks. `Resources/`).

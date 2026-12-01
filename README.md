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
- Yleiskäyttöiset osat (kohinalähteet, piirrettävä verho, murska, pieni huone) ovat kirjastossa: `kirjasto/include/Drums.h`.

## Lähtöpisteet ja näytteet

42 taputusta genreittäin (F8). Jokaisesta neljä iskua: elävyys kuuluu, viimeinen on hiljaisempi.

- **INIT**: [INIT](samples/00_init.mp3)
- **CLASSIC**: [808](samples/01_808.mp3) · [909](samples/02_909.mp3) · [LINN](samples/03_linn.mp3) · [707](samples/09_707.mp3) · [DMX](samples/10_dmx.mp3) · [SP-1200](samples/11_sp-1200.mp3)
- **ACOUSTIC**: [CROWD](samples/04_crowd.mp3) · [SOLO HAND](samples/12_solo_hand.mp3) · [CUPPED](samples/13_cupped.mp3) · [FLAT SLAP](samples/14_flat_slap.mp3) · [STADIUM](samples/15_stadium.mp3) · [FINGER SNAP](samples/16_finger_snap.mp3)
- **80S**: [GATED 80S](samples/17_gated_80s.mp3) · [REVERSE](samples/18_reverse.mp3) · [POWER CLAP](samples/19_power_clap.mp3)
- **CHIP**: [CHIP NES](samples/05_chip_nes.mp3) · [GAME BOY](samples/20_game_boy.mp3) · [C64](samples/21_c64.mp3) · [AMIGA](samples/22_amiga.mp3)
- **TECHNO**: [TECHNO METAL](samples/06_techno_metal.mp3) · [WAREHOUSE](samples/23_warehouse.mp3) · [MINIMAL CLICK](samples/24_minimal_click.mp3) · [INDUSTRIAL](samples/25_industrial.mp3) · [HARD TECHNO](samples/26_hard_techno.mp3)
- **HOUSE**: [GARAGE](samples/27_garage.mp3) · [DEEP HOUSE](samples/28_deep_house.mp3) · [DISCO](samples/29_disco.mp3)
- **GOA / PSY**: [GOA](samples/08_goa.mp3) · [PSY TIGHT](samples/30_psy_tight.mp3) · [FULL-ON](samples/31_full-on.mp3) · [DARK PSY](samples/32_dark_psy.mp3)
- **TRAP / HIPHOP**: [TRAP STACK](samples/07_trap_stack.mp3) · [LOFI HIPHOP](samples/33_lofi_hiphop.mp3) · [BOOM BAP](samples/34_boom_bap.mp3) · [DRILL](samples/35_drill.mp3)
- **EXPERIMENTAL**: [PHASER](samples/36_phaser.mp3) · [VOWEL](samples/37_vowel.mp3) · [METAL BELL](samples/38_metal_bell.mp3) · [RADIO](samples/39_radio.mp3) · [SERGE PING](samples/40_serge_ping.mp3) · [RUST](samples/41_rust.mp3)

## Muutokset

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

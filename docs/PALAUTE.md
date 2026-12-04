# Testauspalaute ja ideat (käyttäjä)

Käyttäjän testatessa keräämä lista. **Ei toteuteta ennen kuin käyttäjä antaa luvan** (bugit saa korjata heti, mutta
nekin kirjataan tähän). Kun kohta tehdään, merkitään versio perään.

## 4.12.2026

1. **Sekvensseri (F5): padin nimen klikkaus vasemmalla aktivoi rumpuäänen.** Nyt nimipalkki ei reagoi mitenkään
   (`SeqView::mouseDown` käsittelee vain ruudukon). Tarkennus: klikkaus **vain soittaa äänen** kuultavaksi
   (ei vaihda valittua padia).
2. **Sekvensseri: joka neljäs sarake korostettuna** (tai tahtilajin mukaan). Nyt korostus on vain sarakenumeron
   kirkkaus ja tyhjän askeleen pisteen sävy, joka hukkuu. Ehdotus: iskun alkavien sarakkeiden tausta hieman
   vaaleampi (kuten trackereissa joka 4. rivi), tahdin alku vielä selvemmin. Tahtilaji: nyt kiinteä 4/4 ja 16-osat;
   ryhmäkoko (3, 4, 6 ...) voisi olla oma asetuksensa, esim. 3 = kolmimuunteinen tai 12/8-tuntuma.

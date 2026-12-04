// UUDET OMINAISUUDET -KOROSTUS (testauksen apu; käyttäjä 4.12.2026: "näin aina jatkossakin").
//
// Jokainen uusi ominaisuus lisätään tähän, ja käyttöliittymä merkitsee sen (NEW-merkki ja kirkas reunaviiva).
// Kun uusi versio tehdään, edellisen version merkinnät poistetaan ja tilalle tulevat uudet. SETUP: NEW MARKERS
// ON / OFF (koneen asetus, oletus ON). Merkinnät eivät vaikuta ääneen eivätkä tilaan.
#pragma once
#include <cstring>
#include "Layout.h"
#include "Mixer.h"

namespace pum::uutta
{
constexpr const char* kVersion = "0.28.0";

// kerroksen parametrit (descs-indeksit)
inline bool layer (int i) { return i == iHatWave || i == iSnTone2; }   // v0.26 (jätetty v0.27:ään: julkaistu samana iltana, testaamatta): WAVE 808, 808 TONE
// padin ketjun parametrit (F12 CHAIN)
inline bool pad (int) { return false; }
// kitin mikseri (F12 CHAIN)
inline bool mix (int) { return false; }
// muut käyttöliittymän kohdat avaimella
inline bool key (const char* k)
{
    static const char* keys[] = {
        "starts.tr808",                                                // v0.26: lähtöpisteryhmä TR-808
        "mixer.favs",                                                  // v0.27: suosikkiparametrit (editorin oikea klikkaus -> mikserin FAVS-sivu)
        "chain.glue", "seq.swingquick", "starts.house",               // v0.28: GLUE, SWING-pikavalinnat, uudet house-clapit
        "chain.compauto",                                              // v0.27: MASTER COMP ja MULTIBAND AUTO
    };
    for (auto* x : keys) if (std::strcmp (x, k) == 0) return true;
    return false;
}
} // namespace pum::uutta

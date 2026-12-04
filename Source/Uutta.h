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
constexpr const char* kVersion = "0.25.0";

// kerroksen parametrit (descs-indeksit)
inline bool layer (int) { return false; }
// padin ketjun parametrit (F12 CHAIN)
inline bool pad (int) { return false; }
// kitin mikseri (F12 CHAIN)
inline bool mix (int) { return false; }
// muut käyttöliittymän kohdat avaimella
inline bool key (const char* k)
{
    static const char* keys[] = {
        "seq.mutesolo", "seq.namemenu",                                // sekvensserin M / S, nimen oikea klikkaus
        "env.hatdrag",                                                 // hatin VCA-käyrän veto
        "header.version",                                              // versio ja käännösaika otsikossa
    };
    for (auto* x : keys) if (std::strcmp (x, k) == 0) return true;
    return false;
}
} // namespace pum::uutta

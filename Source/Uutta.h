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
constexpr const char* kVersion = "0.24.0";

// kerroksen parametrit (descs-indeksit)
inline bool layer (int idx)
{
    return idx == iSnGhost || idx == iPcMaterial || idx == iPcModel /* KELLO */ || idx == iBodyType /* MS-20 LP */;
}
// padin ketjun parametrit (F12 CHAIN)
inline bool pad (int idx) { return idx == pTrAtk || idx == pTrSus; }
// kitin mikseri (F12 CHAIN)
inline bool mix (int idx) { return idx == mPhRot || idx == mPhBand; }
// muut käyttöliittymän kohdat avaimella
inline bool key (const char* k)
{
    static const char* keys[] = {
        "chain.phaseauto", "chain.align", "chain.threshold",          // vaihekierto, kynnysviiva
        "mixer.quick", "mixer.lufs", "mixer.ab", "mixer.group",        // mikserinäkymä
        "env.perc", "env.sample",                                      // soittokohta
        "setup.newmarkers",
    };
    for (auto* x : keys) if (std::strcmp (x, k) == 0) return true;
    return false;
}
} // namespace pum::uutta

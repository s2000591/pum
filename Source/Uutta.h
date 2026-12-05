// UUDET OMINAISUUDET -KOROSTUS (testauksen apu; käyttäjä 4.12.2026: "näin aina jatkossakin").
//
// Jokainen uusi ominaisuus lisätään tähän, ja käyttöliittymä merkitsee sen (NEW-merkki ja kirkas reunaviiva).
// (Vanha käytäntö "edellisen version merkinnät poistetaan" on kumottu, ks. alla.) SETUP: NEW MARKERS
// ON / OFF (koneen asetus, oletus ON). Merkinnät eivät vaikuta ääneen eivätkä tilaan.
#pragma once
#include <cstring>
#include "Layout.h"
#include "Mixer.h"

namespace pum::uutta
{
constexpr const char* kVersion = "0.39.0";

// KÄYTTÄJÄN OHJE 4.12.2026: merkintöjä EI poisteta uuden version myötä. Ne pysyvät, kunnes käyttäjä antaa luvan
// ("kun olen testannut tarpeeksi"). Uudet lisätään vanhojen perään.

// kerroksen parametrit (descs-indeksit)
inline bool layer (int idx)
{
    if (idx == iPcMetal) return true;   // v0.39
    return idx == iSnGhost || idx == iPcMaterial || idx == iPcModel /* KELLO */ || idx == iBodyType /* MS-20 LP */   // v0.24
        || idx == iHatWave /* WAVE 808 */ || idx == iSnTone2 /* 808 TONE */
        || idx == iSnDampLo /* v0.31: DAMP TO */ || idx == iHatVelTone || idx == iHatOpen /* v0.33: ACOUSTIC */;                                        // v0.26
}
// padin ketjun parametrit (F12 CHAIN)
inline bool pad (int idx) { return idx == pTrAtk || idx == pTrSus || idx == pScSrc || idx == pScDepth || idx == pSendPre || idx == pVelCurve || idx == pChokeFade; }   // v0.29: sidechain                                                // v0.24
// kitin mikseri (F12 CHAIN)
inline bool mix (int idx) { return idx == mPhRot || idx == mPhBand || idx == mScHold || idx == mScRel || idx == mScShape || idx == mTape || idx == mRevGate; }   // v0.29: sidechain-verho                                               // v0.24
// muut käyttöliittymän kohdat avaimella
inline bool key (const char* k)
{
    static const char* keys[] = {
        "chain.phaseauto", "chain.align", "chain.threshold",          // v0.24: vaihekierto, kynnysviiva
        "mixer.quick", "mixer.lufs", "mixer.ab", "mixer.group",        // v0.24: mikserinäkymä
        "env.perc", "env.sample",                                      // v0.24: soittokohta
        "setup.newmarkers",                                            // v0.24
        "seq.mutesolo", "seq.namemenu", "env.hatdrag", "header.version",   // v0.25
        "starts.tr808",                                                // v0.26: lähtöpisteryhmä TR-808
        "mixer.favs", "chain.compauto",                                // v0.27: suosikit, kompressorien AUTO
        "starts.find",                                                 // v0.34: lähtöpisteiden FAVORITES / RECENT / BY TYPE ja mitattu-merkki
        "chain.padauto",                                               // v0.32: padin kompressorin AUTO
        "starts.minimal", "styles.house",                              // v0.30: MINIMAL-lähtöpisteet, HOUSE / MINIMAL -tyylit (F2)
        "chain.glue", "seq.swingquick", "starts.house",               // v0.28: GLUE, SWING-pikavalinnat, house-clapit
        "pad.snap", "chain.presets",                                  // v0.37: padin snapshotit, ketjupresetit
        "seq.steppanel", "seq.fill", "seq.midi",                      // v0.38: askelpaneeli, FILL / AUTOFILL, MIDI-vienti
        "starts.search", "starts.kello", "sc.returns", "mb.autoplay",  // v0.39: haku, KELLO METAL / KICK HOLD, paluiden sidechain, MB AUTO soitosta
        "mixer.layout",                                                // v0.41: mikserinäkymän luettavuus (kategorianauhat, raidat, matalampi fader)
    };
    for (auto* x : keys) if (std::strcmp (x, k) == 0) return true;
    return false;
}
} // namespace pum::uutta

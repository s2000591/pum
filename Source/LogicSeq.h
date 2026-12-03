// LOGIC-MODUULI: logiikkasekvensseri (kirjaston klogic::Machine) Pumin sisällä.
//
// Moduuli on tarkoituksella erillinen: kaikki sen koodi on tässä tiedostossa, LogicView.h/.cpp:ssä ja kirjaston
// LogicRhythm.h:ssa. Muualla siihen viitataan vain merkityissä kohdissa (hae: "LOGIC-MODUULI"), joten sen voi
// siirtää omaksi pluginikseen tai poistaa koskematta muuhun. Katso docs/LOGIIKKA.md.
#pragma once
#include <array>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <vector>
#include "LogicRhythm.h"

namespace pum::logic
{
using klogic::kLanes; using klogic::kRows; using klogic::kCols;

// --- parametrien indeksit (tallennetaan liukulukutaulukkona kuten kerrokset)
enum Idx
{
    lOn = 0, lRate, lLength, lBar, lNoiseBits, lSeed,
    lWordClock = 6, lAdd, lDown, lRotate, lInvert, lKeep,
    lInAll = 12, lRow0,                          // + rivi (3)
    lNode0 = 16,                                 // + rivi * 4 + sarake (12)
    lOp0 = 28, lDivMode0 = 32, lDiv0 = 36, lNot0 = 40, lFree0 = 44,   // + sarake (4 kutakin)
    lLane0 = 48,                                 // + kaista * kLaneStride + kenttä
    kLaneStride = 8,
    // v0.12.0: satunnaisuus ja MIDI-paikat (lisätty loppuun: vanhat tilat saavat oletukset)
    lChance0 = lLane0 + kLanes * kLaneStride,    // + kaista: iskun todennäköisyys
    lHum0 = lChance0 + kLanes,                   // + kaista: velocityn satunnaisvaihtelu
    lMutate = lHum0 + kLanes, lMutDepth,         // mutaatio: tahti, enimmäismäärä
    lSlotBase, lSlotMode, lSlotStart,            // MIDI-paikkojen asetukset (eivät kuulu paikkaan itseensä)
    kLogicFloats
};
constexpr int kSlots = 8;
constexpr int laneChance (int lane) { return lChance0 + lane; }
constexpr int laneHum (int lane) { return lHum0 + lane; }
enum LaneField { fA = 0, fOp, fB, fEdge, fPad, fVel, fAcc, fMute };
constexpr int laneIdx (int lane, int field) { return lLane0 + lane * kLaneStride + field; }

enum Kind { kInt, kChoice, kToggle, kMask };
// kaistojen oletuspadit oletuskitin mukaan: 909 KICK, 909 CLAP, suljettu ja avoin hatti, 808 KICK, ride, crash, 808 CLAP
inline int defaultPad (int lane) { static const int p[kLanes] = { 8, 1, 12, 13, 9, 15, 14, 0 }; return p[std::clamp (lane, 0, kLanes - 1)]; }
struct PDesc
{
    const char* name;
    float lo, hi, def;
    Kind kind;
    const char* const* choices;
    const char* help;
};

inline const char* const* rateNames() { static const char* n[] = { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4" }; return n; }
inline double rateSixteenths (int r) { static const double v[] = { 0.5, 2.0 / 3.0, 1.0, 4.0 / 3.0, 2.0, 4.0 }; return v[std::clamp (r, 0, 5)]; }
inline const char* const* srcNames()
{
    static const char* n[klogic::sCount]; static bool init = false;
    if (! init) { for (int i = 0; i < klogic::sCount; ++i) n[i] = klogic::srcName (i); init = true; }
    return n;
}
inline const char* const* opNames() { static const char* n[] = { "AND", "XOR", "OR" }; return n; }
inline const char* const* divModeNames() { static const char* n[] = { "BIN", "DIV", "LATCH" }; return n; }
inline const char* const* laneOpNames() { static const char* n[] = { "A", "AND", "OR", "XOR", "A&!B" }; return n; }
inline const char* const* edgeNames() { static const char* n[] = { "LEVEL", "EDGE" }; return n; }
inline const char* const* dirNames() { static const char* n[] = { "UP", "DOWN" }; return n; }
inline const char* const* mutateNames() { static const char* n[] = { "OFF", "1 BAR", "2 BARS", "4 BARS", "8 BARS" }; return n; }
inline int mutateSteps (int m) { static const int v[] = { 0, 16, 32, 64, 128 }; return v[std::clamp (m, 0, 4)]; }
inline const char* const* slotModeNames() { static const char* n[] = { "HOLD", "LATCH" }; return n; }
inline const char* const* slotStartNames() { static const char* n[] = { "RESTART", "SYNC" }; return n; }
inline const char* noteName (int n)
{
    static char buf[128][6]; static bool init = false;
    if (! init)
    {
        static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        for (int i = 0; i < 128; ++i) std::snprintf (buf[i], sizeof buf[i], "%s%d", nm[i % 12], i / 12 - 1);   // 36 = C2 (padien ensimmäinen)
        init = true;
    }
    return buf[std::clamp (n, 0, 127)];
}

// kuvaus indeksille (näyttö, oletukset, satunnaistus)
inline PDesc desc (int i)
{
    using namespace klogic;
    const float sMax = (float) (sCount - 1);
    switch (i)
    {
        case lOn: return { "LOGIC", 0, 1, 0, kToggle, nullptr, "Logiikkasekvensseri päälle: soi F9:llä (tai isännän soittaessa) askelsekvensserin rinnalla." };
        case lRate: return { "RATE", 0, 5, 2, kChoice, rateNames(), "Yhden kellopulssin pituus." };
        case lLength: return { "LENGTH", 0, 256, 0, kInt, nullptr, "Askelta, joiden jälkeen kaikki alkaa alusta (0 = ei koskaan; kuvio jatkuu niin kauan kuin logiikka antaa)." };
        case lBar: return { "BAR", 1, 64, 16, kInt, nullptr, "BAR-lähteen jakso askelina (BEAT = joka 4. askel)." };
        case lNoiseBits: return { "NOISE BITS", 3, 16, 16, kInt, nullptr, "NOISE-lähteen siirtorekisterin pituus: jakso 2^n - 1 askelta (4 bittiä = 15 askelta, toistuva kuvio)." };
        case lSeed: return { "SEED", 1, 999, 1, kInt, nullptr, "NOISE-lähteen alkutila." };
        case lWordClock: return { "WORD CLOCK", 0, sMax, sClock, kChoice, srcNames(), "Laskuri etenee, kun tämä lähde on päällä (CLOCK = joka askel)." };
        case lAdd: return { "ADD", 0, 255, 1, kInt, nullptr, "Laskuriin lisätään joka kellolla tämä (vaihekertymä). 1 = binäärilaskuri: BIT 0 jakaa kahdella, BIT 1 neljällä... Parittomat luvut tekevät epäsäännöllisiä mutta toistuvia kuvioita." };
        case lDown: return { "DIRECTION", 0, 1, 0, kChoice, dirNames(), "Laskuri ylös tai alas." };
        case lRotate: return { "ROTATE", 0, 7, 0, kInt, nullptr, "Sanan bittejä kierretään vasemmalle (bitti 0 siirtyy bitiksi 1 ...)." };
        case lInvert: return { "INVERT", 0, 255, 0, kMask, nullptr, "Käännettävät bitit (Lipsk): klikkaa bittiä." };
        case lKeep: return { "KEEP", 0, 255, 255, kMask, nullptr, "Säilytettävät bitit (Gera): sammutettu bitti on aina 0." };
        case lInAll: return { "IN ALL", 0, sMax, sClock, kChoice, srcNames(), "Kaikkien sarakkeiden tulo ennen rivien logiikkaa (CLOCK = joka askel)." };
        default: break;
    }
    if (i >= lRow0 && i < lRow0 + kRows) return { "ROW", 0, sMax, (float) (sCol1 + (i - lRow0)), kChoice, srcNames(), "Rivin lähde. Sarakkeet luetaan edelliseltä askeleelta: oletuksena rivit A-C kuuntelevat sarakkeita 1-3 (takaisinkytkentä)." };
    if (i >= lNode0 && i < lNode0 + kRows * kCols) return { "NODE", 0, 1, 0, kToggle, nullptr, "Solmu: rivi mukaan sarakkeen logiikkaan." };
    if (i >= lOp0 && i < lOp0 + kCols) return { "OP", 0, 2, 0, kChoice, opNames(), "Miten rivit yhdistetään sarakkeen tuloon: AND = kaikkien pitää olla päällä, XOR = pariton määrä, OR = mikä tahansa." };
    if (i >= lDivMode0 && i < lDivMode0 + kCols) return { "MODE", 0, 2, 0, kChoice, divModeNames(), "Jakaja: BIN = neliöaalto (jakso N pulssia, N = 1, 2, 4 ... 128), DIV = joka N:s pulssi, LATCH = vaihtaa tilaa joka N:nnellä pulssilla." };
    if (i >= lDiv0 && i < lDiv0 + kCols) { static const float d[] = { 2, 4, 8, 16 }; return { "DIV", 1, 128, d[i - lDiv0], kInt, nullptr, "Jakoluku (BIN pyöristää alas kahden potenssiin, DIV ja LATCH 1-16)." }; }
    if (i >= lNot0 && i < lNot0 + kCols) return { "NOT", 0, 1, 0, kToggle, nullptr, "Sarakkeen lähtö käännetään." };
    if (i >= lFree0 && i < lFree0 + kCols) return { "FREE", 0, 1, 0, kToggle, nullptr, "Sarake laskee jokaisen kellon (rivit ja IN ALL ohitetaan)." };
    if (i >= lChance0 && i < lChance0 + kLanes) return { "PROB", 0, 1, 1, kInt, nullptr, "Iskun todennäköisyys (100 % = aina). Satunnainen joka kerta: kuvio ei toistu täsmälleen samana." };
    if (i >= lHum0 && i < lHum0 + kLanes) return { "VEL+-", 0, 0.5f, 0, kInt, nullptr, "Velocityn satunnaisvaihtelu (eläväisyys)." };
    switch (i)
    {
        case lMutate: return { "MUTATE", 0, 4, 0, kChoice, mutateNames(), "Mutaatio: näin usein yksi logiikan asetus (solmu, OP, jakaja, NOT, ADD, ROTATE, INVERT-bitti) muuttuu satunnaisesti soiton aikana. Tallennettu asetus ei muutu." };
        case lMutDepth: return { "DEPTH", 1, 8, 2, kInt, nullptr, "Montako mutaatiota on voimassa yhtä aikaa. Kun raja täyttyy, vanhin palautuu: kuvio vaeltaa mutta pysyy lähellä alkuperäistä." };
        case lSlotBase: return { "SLOT NOTE", 0, 120, 24, kInt, nullptr, "Ensimmäisen MIDI-paikan nuotti (8 peräkkäistä nuottia; oletus C1-G1, padit alkavat C2:sta)." };
        case lSlotMode: return { "SLOT MODE", 0, 1, 0, kChoice, slotModeNames(), "HOLD = paikka soi niin kauan kuin nuotti on pohjassa. LATCH = nuotti käynnistää, sama nuotti uudelleen pysäyttää, toinen nuotti vaihtaa." };
        case lSlotStart: return { "SLOT START", 0, 1, 0, kChoice, slotStartNames(), "RESTART = kuvio alkaa alusta seuraavalla askeleella. SYNC = kuvio on tahdissa kappaleen kanssa (kuin se olisi soinut koko ajan)." };
        default: break;
    }
    if (i >= lLane0 && i < lLane0 + kLanes * kLaneStride)
    {
        const int lane = (i - lLane0) / kLaneStride;
        switch ((i - lLane0) % kLaneStride)
        {
            case fA: return { "A", 0, sMax, 0, kChoice, srcNames(), "Kaistan lähde A." };
            case fOp: return { "OP", 0, 4, 0, kChoice, laneOpNames(), "A yksin vai yhdistettynä B:hen." };
            case fB: return { "B", 0, sMax, 0, kChoice, srcNames(), "Kaistan lähde B." };
            case fEdge: return { "MODE", 0, 1, 0, kChoice, edgeNames(), "LEVEL = isku joka askeleella, kun signaali on päällä; EDGE = vain kun se kytkeytyy päälle." };
            case fPad: return { "PAD", 0, 15, (float) defaultPad (lane), kInt, nullptr, "Soitettava padi (oletuksena oletuskitin rummut: 1 = 909 KICK, 2 = 909 CLAP, 3-4 = hatit ...)." };
            case fVel: return { "VEL", 0, 1, 0.75f, kInt, nullptr, "Iskun voima." };
            case fAcc: return { "ACCENT", 0, sMax, 0, kChoice, srcNames(), "Aksentti (täysi voima), kun tämä lähde on päällä." };
            case fMute: return { "MUTE", 0, 1, 0, kToggle, nullptr, "Hiljennä kaista (kuvio näkyy yhä)." };
            default: break;
        }
    }
    return { "", 0, 1, 0, kInt, nullptr, "" };
}

using Snap = std::array<float, kLogicFloats>;
inline Snap defaults() { Snap s {}; for (int i = 0; i < kLogicFloats; ++i) s[(size_t) i] = desc (i).def; return s; }

struct Data
{
    std::array<std::atomic<float>, kLogicFloats> v {};
    Data() { load (defaults()); }
    Snap snap() const { Snap s; for (int i = 0; i < kLogicFloats; ++i) s[(size_t) i] = v[(size_t) i].load (std::memory_order_relaxed); return s; }
    void load (const Snap& s) { for (int i = 0; i < kLogicFloats; ++i) v[(size_t) i].store (s[(size_t) i], std::memory_order_relaxed); }
    float get (int i) const { return v[(size_t) i].load (std::memory_order_relaxed); }
    void set (int i, float x) { v[(size_t) i].store (x, std::memory_order_relaxed); }
};

inline int ri (float x) { return (int) std::lround (x); }
inline klogic::Params toParams (const Snap& s)
{
    klogic::Params p;
    auto S = [&] (int i) { return s[(size_t) i]; };
    p.length = std::clamp (ri (S (lLength)), 0, 256); p.barSteps = std::clamp (ri (S (lBar)), 1, 64);
    p.noiseBits = std::clamp (ri (S (lNoiseBits)), 3, 16); p.seed = (uint32_t) std::clamp (ri (S (lSeed)), 1, 999);
    p.wordClock = std::clamp (ri (S (lWordClock)), 0, klogic::sCount - 1); p.add = std::clamp (ri (S (lAdd)), 0, 255);
    p.down = S (lDown) > 0.5f; p.rotate = std::clamp (ri (S (lRotate)), 0, 7);
    p.invert = (uint8_t) std::clamp (ri (S (lInvert)), 0, 255); p.keep = (uint8_t) std::clamp (ri (S (lKeep)), 0, 255);
    p.inAll = std::clamp (ri (S (lInAll)), 0, klogic::sCount - 1);
    for (int r = 0; r < kRows; ++r)
    {
        p.row[r] = std::clamp (ri (S (lRow0 + r)), 0, klogic::sCount - 1);
        for (int c = 0; c < kCols; ++c) p.node[r][c] = S (lNode0 + r * kCols + c) > 0.5f;
    }
    for (int c = 0; c < kCols; ++c)
    {
        p.op[c] = std::clamp (ri (S (lOp0 + c)), 0, 2); p.divMode[c] = std::clamp (ri (S (lDivMode0 + c)), 0, 2);
        p.div[c] = std::clamp (ri (S (lDiv0 + c)), 1, 128); p.invertCol[c] = S (lNot0 + c) > 0.5f; p.free[c] = S (lFree0 + c) > 0.5f;
    }
    for (int k = 0; k < kLanes; ++k)
    {
        auto& L = p.lane[k];
        L.a = std::clamp (ri (S (laneIdx (k, fA))), 0, klogic::sCount - 1); L.op = std::clamp (ri (S (laneIdx (k, fOp))), 0, 4);
        L.b = std::clamp (ri (S (laneIdx (k, fB))), 0, klogic::sCount - 1); L.edge = S (laneIdx (k, fEdge)) > 0.5f;
        L.accent = std::clamp (ri (S (laneIdx (k, fAcc))), 0, klogic::sCount - 1); L.mute = S (laneIdx (k, fMute)) > 0.5f;
    }
    return p;
}

// Soitto äänisäikeessä: pysyy tahdissa sekvensserin askelten kanssa. Jos askel ei ole seuraava odotettu
// (aloitus, isännän hyppy), kone aloittaa alusta ja kelaa paikalleen (LENGTH-jakson sisällä, muuten enintään 1024).
class Player
{
public:
    explicit Player (uint32_t seed = 0x9e3779b9u) : rng (seed | 1u) {}
    template <typename Emit>
    void stepAt (long k, const Snap& src, Emit&& emit)
    {
        // muokattu asetus nollaa mutaatiot; muuten soitetaan mutatoitua työkopiota
        if (! std::equal (src.begin(), src.end(), last.begin())) { last = src; work = src; nMut = 0; mutClock = 0; }
        const int every = mutateSteps (ri (src[lMutate]));
        if (every > 0 && k == next && ++mutClock >= every) { mutClock = 0; mutate (std::clamp (ri (src[lMutDepth]), 1, 8)); }
        const Snap& s = work;
        const auto p = toParams (s);
        m.setParams (p);
        if (k != next)
        {
            m.reset();
            const long L = p.length > 0 ? p.length : 1024;
            const long ff = ((k % L) + L) % L;
            for (long i = 0; i < ff; ++i) m.step();
        }
        const auto o = m.step();
        next = k + 1;
        for (int lane = 0; lane < kLanes; ++lane)
        {
            if (! ((o.trig >> lane) & 1u)) continue;
            const float chance = std::clamp (s[(size_t) laneChance (lane)], 0.0f, 1.0f);
            if (chance < 0.999f && uni() >= chance) continue;
            const int pad = std::clamp (ri (s[(size_t) laneIdx (lane, fPad)]), 0, 15);
            float vel = ((o.accent >> lane) & 1u) ? 1.0f : std::clamp (s[(size_t) laneIdx (lane, fVel)], 0.05f, 1.0f);
            const float hum = std::clamp (s[(size_t) laneHum (lane)], 0.0f, 0.5f);
            if (hum > 0.001f) vel = std::clamp (vel + hum * (2.0f * uni() - 1.0f), 0.05f, 1.0f);
            emit (pad, vel);
        }
    }
    void stop() { next = LONG_MIN; }
    int mutations() const { return nMut; }

private:
    float uni() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng >> 8) / 16777216.0f; }
    int pick (int n) { return std::min (n - 1, (int) (uni() * (float) n)); }
    void mutate (int depth)
    {
        // vanhin palautuu, kun raja on täynnä
        while (nMut >= depth && nMut > 0)
        {
            work[(size_t) mut[0].idx] = mut[0].old;
            for (int i = 1; i < nMut; ++i) mut[i - 1] = mut[i];
            --nMut;
        }
        int idx = -1; float v = 0;
        switch (pick (7))
        {
            case 0: idx = lNode0 + pick (kRows * kCols); v = work[(size_t) idx] > 0.5f ? 0.0f : 1.0f; break;
            case 1: idx = lOp0 + pick (kCols); v = (float) ((ri (work[(size_t) idx]) + 1 + pick (2)) % 3); break;
            case 2:
            {
                const int c = pick (kCols); idx = lDiv0 + c;
                const int d = ri (work[(size_t) idx]);
                if (ri (work[(size_t) (lDivMode0 + c)]) == klogic::dBin) v = (float) std::clamp (pick (2) ? d * 2 : d / 2, 1, 128);
                else v = (float) std::clamp (d + (pick (2) ? 1 : -1), 1, 16);
                break;
            }
            case 3: idx = lNot0 + pick (kCols); v = work[(size_t) idx] > 0.5f ? 0.0f : 1.0f; break;
            case 4: idx = lAdd; v = (float) std::clamp (ri (work[lAdd]) + (pick (2) ? 1 : -1) * (1 + pick (3)), 0, 255); break;
            case 5: idx = lRotate; v = (float) ((ri (work[lRotate]) + (pick (2) ? 1 : 7)) % 8); break;
            default: idx = lInvert; v = (float) (ri (work[lInvert]) ^ (1 << pick (8))); break;
        }
        mut[nMut++] = { idx, work[(size_t) idx] };
        work[(size_t) idx] = v;
    }
    klogic::Machine m;
    long next = LONG_MIN;
    Snap last {}, work {};
    struct Mut { int idx; float old; };
    std::array<Mut, 8> mut {};
    int nMut = 0, mutClock = 0;
    uint32_t rng;
};

// MIDI-paikat: isännän nuotti aktivoi tallennetun logiikka-asetuksen, joka soi isännän nuottien, askelsekvensserin ja
// pää-LOGICin rinnalla. Äänisäie: noteOn / noteOff lohkon alussa, sitten stepAt omalla soittimellaan.
class SlotPlayer
{
public:
    SlotPlayer() : player (0x2545f491u) {}
    int active() const { return slot; }
    // palauttaa true, jos nuotti kuului paikoille (padia ei soiteta)
    template <typename Load>
    bool noteOn (int note, int base, int mode, Load&& load)
    {
        const int k = note - base;
        if (k < 0 || k >= kSlots) return false;
        if (mode == 1 && slot == k) { slot = -1; player.stop(); return true; }
        if (! load (k, snap)) return true;   // tyhjä paikka: ei tehdä mitään
        slot = k; held = note; pendingStart = true; player.stop();
        return true;
    }
    bool noteOff (int note, int base, int mode)
    {
        const int k = note - base;
        if (k < 0 || k >= kSlots) return false;
        if (mode == 0 && slot == k) { slot = -1; player.stop(); }
        return true;
    }
    // askel j (logiikan kellossa); restart = kuvio alkaa ensimmäisestä askeleesta aktivoinnin jälkeen
    template <typename Emit>
    void stepAt (long j, bool restart, Emit&& emit)
    {
        if (slot < 0) return;
        if (pendingStart) { startStep = j; pendingStart = false; }
        player.stepAt (restart ? j - startStep : j, snap, emit);
    }
    void stop() { slot = -1; player.stop(); }
    const Snap& current() const { return snap; }

private:
    Player player;
    Snap snap {};
    int slot = -1, held = -1;
    bool pendingStart = false;
    long startStep = 0;
};

// --- esimerkkikuviot (LogicView: EXAMPLES). Kaistat soittavat oletuskitin rumpuja (defaultPad).
struct Example { const char* name; const char* text; void (*make) (Snap&); };
inline void lane (Snap& s, int k, int a, int op = 0, int b = 0, bool edge = false, int pad = -1, float vel = 0.75f, int acc = 0)
{
    s[(size_t) laneIdx (k, fA)] = (float) a; s[(size_t) laneIdx (k, fOp)] = (float) op; s[(size_t) laneIdx (k, fB)] = (float) b;
    s[(size_t) laneIdx (k, fEdge)] = edge ? 1.0f : 0.0f; s[(size_t) laneIdx (k, fPad)] = (float) defaultPad (k); (void) pad;
    s[(size_t) laneIdx (k, fVel)] = vel; s[(size_t) laneIdx (k, fAcc)] = (float) acc;
}
inline const std::vector<Example>& examples()
{
    using namespace klogic;
    static const std::vector<Example> e {
        { "DIVIDERS", "Sarakkeet jakavat kelloa 2, 4, 8 ja 16. Pelkillä jakajilla ja NOTilla syntyy tavallinen neljän tahti: tästä on hyvä lähteä muuttamaan.",
          [] (Snap& s) { lane (s, 0, sCol2, lA, 0, true); lane (s, 1, sClock, lAndNot, sCol3, true, 1); lane (s, 2, sCol1, lA, 0, false, 2, 0.55f, sBeat); lane (s, 3, sCol1, lAndNot, sCol2, false, 3); s[lLength] = 16; } },
        { "COUNTER ADD 3", "Laskuri lisää 3 joka askeleella. Bitit 0-3 soittavat: rytmi toistuu 16 askeleen välein, mutta ei ole tasajakoinen.",
          [] (Snap& s) { s[lAdd] = 3; lane (s, 0, sBit3, lA, 0, true); lane (s, 1, sBit2, lAnd, sBit3, true, 1); lane (s, 2, sBit0, lA, 0, false, 2); lane (s, 3, sBit1, lXor, sBit2, true, 3); s[lLength] = 0; } },
        { "ADD 5 ROTATE", "Lisäys 5 ja kierto 2: sama laskuri, eri bitit eri paikoissa.",
          [] (Snap& s) { s[lAdd] = 5; s[lRotate] = 2; lane (s, 0, sBit4, lA, 0, true); lane (s, 1, sBit2, lAndNot, sBit4, true, 1); lane (s, 2, sBit0, lA, 0, false, 2, 0.55f, sBit6); lane (s, 3, sBit6, lAnd, sBit3, true, 3); } },
        { "FEEDBACK DIV", "Rivit kuuntelevat sarakkeita (edellinen askel), ja sarakkeet jakavat niistä tulevia pulsseja. Jokainen sarake vaikuttaa muihin: välit vaihtelevat 4, 5 ja 6 askeleen välillä.",
          [] (Snap& s) { const int nd[3][4] = { { 0, 1, 0, 1 }, { 0, 0, 1, 0 }, { 1, 1, 0, 0 } };
                         for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) s[(size_t) (lNode0 + r * 4 + c)] = (float) nd[r][c];
                         const int op[4] = { opXor, opXor, opXor, opAnd }, dv[4] = { 4, 2, 4, 5 };
                         for (int c = 0; c < 4; ++c) { s[(size_t) (lOp0 + c)] = (float) op[c]; s[(size_t) (lDivMode0 + c)] = dDiv; s[(size_t) (lDiv0 + c)] = (float) dv[c]; }
                         lane (s, 0, sCol1, lA, 0, true); lane (s, 1, sCol3, lA, 0, true, 1); lane (s, 2, sCol2, lA, 0, true, 2, 0.6f, sBeat); lane (s, 3, sCol4, lA, 0, true, 3); s[lLength] = 0; } },
        { "XOR WEB", "Kaikki rivit kytketty ristiin XORilla: neljä toisiinsa sidottua kuviota yhdestä kellosta.",
          [] (Snap& s) { for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) s[(size_t) (lNode0 + r * 4 + c)] = (r + c) % 2 ? 1.0f : 0.0f;
                         for (int c = 0; c < 4; ++c) { s[(size_t) (lOp0 + c)] = opXor; s[(size_t) (lDivMode0 + c)] = dDiv; s[(size_t) (lDiv0 + c)] = (float) (c + 2); }
                         lane (s, 0, sCol1, lA, 0, true); lane (s, 1, sCol2, lA, 0, true, 1); lane (s, 2, sCol3, lA, 0, false, 2); lane (s, 3, sCol4, lA, 0, true, 3); s[lLength] = 64; } },
        { "LATCH POLY", "LATCH-jakajat 3, 5 ja 7 rinnakkain: polyrytmi, joka toistuu vasta 210 askeleen päästä.",
          [] (Snap& s) { for (int c = 0; c < 3; ++c) { s[(size_t) (lDivMode0 + c)] = dLatch; } s[lDiv0 + 0] = 3; s[lDiv0 + 1] = 5; s[lDiv0 + 2] = 7;
                         lane (s, 0, sCol1, lA, 0, true); lane (s, 1, sCol2, lA, 0, true, 1); lane (s, 2, sCol3, lA, 0, true, 2); lane (s, 3, sClock, lA, 0, false, 3, 0.45f, sBeat); } },
        { "NOISE GATE", "Toistuva kohina (4 bittiä = 15 askeleen jakso) portitettuna jakajilla: satunnaiselta kuulostava mutta toistuva.",
          [] (Snap& s) { s[lNoiseBits] = 4; s[lSeed] = 5; lane (s, 0, sCol2, lAnd, sNoise, true); lane (s, 1, sNoise, lAndNot, sCol1, false, 1);
                         lane (s, 2, sCol1, lA, 0, false, 2, 0.6f, sNoise); lane (s, 3, sCol4, lA, 0, true, 3); s[lLength] = 0; } },
        { "COUNTER CLOCKED BY COL", "Laskuri etenee vain, kun sarake 2 on päällä: laskurin rytmi venyy ja kutistuu.",
          [] (Snap& s) { s[lWordClock] = sCol2; s[lAdd] = 7; s[lDivMode0 + 1] = dDiv; s[lDiv0 + 1] = 3;
                         lane (s, 0, sBit2, lA, 0, true); lane (s, 1, sBit1, lAnd, sCol2, false, 1); lane (s, 2, sBit0, lXor, sCol1, false, 2); lane (s, 3, sBit4, lA, 0, true, 3); } },
    };
    return e;
}
inline Snap makeExample (int i)
{
    Snap s = defaults();
    s[lOn] = 1.0f;
    const auto& e = examples();
    if (i >= 0 && i < (int) e.size()) e[(size_t) i].make (s);
    return s;
}
} // namespace pum::logic

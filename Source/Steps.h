// Sekvensserin askeleet, groove ja break-generaattori (ei JUCEa).
//
// Askeleen arvo (uint8): bitit 0-1 = voimakkuus (0 tyhjä, 1 isku, 2 aksentti, 3 haamu), bitit 2-3 = rulla
// (0 = yksi isku, 1..3 = 2..4 iskua askeleen sisällä), bitti 4 = rulla voimistuu (crescendo). Vanhat tilat (0..2)
// ovat sellaisenaan kelvollisia.
//
// Groove BREAK: mikroajoitus 16-osittain, mitattu SampleRadarin "Drum & Bass Essentials" -paketin nopeutetuista
// breakeistä (Sped Up Break, 13 looppia, mediaani 16-osan osuuksina). Määrä 0..1 skaalaa taulukkoa.
//
// Break-generaattori: rakentaa 32 askeleen (2 tahtia) kuvion rooleittain (kick, virveli, haamuvirveli, hatti, ride)
// tyylin mukaan; VARY arpoo soitossa tahti kerrallaan haamuja, virvelin siirtoja ja rullia (kuvio ei muutu).
//
// v0.38 (erä 6) askeleen lisätiedot (StepX, erillään askeleen arvosta, joten vanhat tilat ja break-generaattori toimivat):
// todennäköisyys, ehto (1:2 .. 4:4, FILL, FIRST), mikroajoitus, rullan ajoitus (tasainen / kiihtyvä / hidastuva),
// rullan voimakkuus (laskeva), rullan iskumäärä 5-8 ja enintään neljä parametrilukkoa. Raitakohtainen pituus: Kit::trackLen.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace pum::steps
{
enum Level { lvOff = 0, lvOn, lvAccent, lvGhost };
inline int level (uint8_t v) { return v & 3; }
inline int hits (uint8_t v) { return 1 + ((v >> 2) & 3); }
inline bool crescendo (uint8_t v) { return (v & 16) != 0; }
inline uint8_t make (int lvl, int nHits = 1, bool cresc = false)
{
    return (uint8_t) ((lvl & 3) | ((std::clamp (nHits, 1, 4) - 1) << 2) | (cresc ? 16 : 0));
}
inline uint8_t sanitize (int v) { return (uint8_t) (v & 31); }
inline float velocity (int lvl) { return lvl == lvAccent ? 1.0f : lvl == lvGhost ? 0.45f : lvl == lvOn ? 0.72f : 0.0f; }
// haamu: velocityn lisäksi tasonpudotus, jotta myös velocityyn heikosti reagoivat äänet hiljenevät (-10 .. -14 dB)
constexpr float kGhostDb = -8.0f;
inline float levelDb (int lvl) { return lvl == lvGhost ? kGhostDb : 0.0f; }
// rullan i:nnen iskun voimakkuus
inline float rollVel (float v, int i, int n, bool cresc) { return cresc && n > 1 ? v * (0.3f + 0.7f * (float) (i + 1) / (float) n) : v; }

// --- v0.38 askeleen lisätiedot
constexpr int kLocks = 4;
enum Cond { cdAlways = 0, cd1of2, cd2of2, cd1of3, cd2of3, cd3of3, cd1of4, cd2of4, cd3of4, cd4of4, cdFill, cdNotFill, cdFirst, cdNotFirst, cdCount };
inline const char* const* condNames()
{
    static const char* n[] = { "ALWAYS", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "FILL", "NOT FILL", "FIRST", "NOT FIRST" };
    return n;
}
// cycle = monesko raidan kierros (0 = ensimmäinen), fill = FILL päällä
inline bool condPlays (int cond, long cycle, bool fill)
{
    switch (cond)
    {
        case cd1of2: case cd2of2: return (cycle % 2) == cond - cd1of2;
        case cd1of3: case cd2of3: case cd3of3: return (cycle % 3) == cond - cd1of3;
        case cd1of4: case cd2of4: case cd3of4: case cd4of4: return (cycle % 4) == cond - cd1of4;
        case cdFill: return fill;
        case cdNotFill: return ! fill;
        case cdFirst: return cycle == 0;
        case cdNotFirst: return cycle != 0;
        default: return true;
    }
}
// roll-tavu: bitit 0-1 = ajoitus (0 tasainen, 1 kiihtyvä, 2 hidastuva), bitti 2 = voimakkuus laskee,
// bitit 3-5 = iskumäärä 5..8 (0 = askeleen arvon 1..4)
enum RollTime { rtEven = 0, rtAccel, rtDecel };
inline int rollTime (uint8_t r) { return std::min (2, r & 3); }
inline bool decrescendo (uint8_t r) { return (r & 4) != 0; }
inline int rollHitsExt (uint8_t r) { const int n = (r >> 3) & 7; return n >= 1 && n <= 4 ? n + 4 : 0; }
inline uint8_t makeRoll (int time, bool decresc, int hitsTotal)
{
    return (uint8_t) ((std::clamp (time, 0, 2)) | (decresc ? 4 : 0) | (hitsTotal > 4 ? (std::clamp (hitsTotal, 5, 8) - 4) << 3 : 0));
}
inline int totalHits (uint8_t v, uint8_t r) { const int e = rollHitsExt (r); return e > 0 ? e : hits (v); }
// rullan i:nnen iskun paikka askeleen sisällä (0..1): kiihtyvä = välit lyhenevät, hidastuva = välit pitenevät
inline double rollPos (int i, int n, int time)
{
    const double x = (double) i / (double) std::max (1, n);
    return time == rtAccel ? 1.0 - std::pow (1.0 - x, 1.7) : time == rtDecel ? std::pow (x, 1.7) : x;
}
inline float rollVelX (float v, int i, int n, bool cresc, bool decresc)
{
    if (n <= 1) return v;
    if (decresc) return v * (0.3f + 0.7f * (float) (n - i) / (float) n);
    return rollVel (v, i, n, cresc);
}
// parametrilukon kohde: 0 = ei, 1 = askeleen taso (dB, lisätään), 2 = panorointi (korvaa padin), 3 = velocity (korvaa),
// 16 + kerros * 512 + indeksi = kerroksen parametri (korvaa arvon tämän iskun ajaksi)
enum LockTarget { ltNone = 0, ltLevel = 1, ltPan = 2, ltVel = 3, ltLayer = 16 };
struct StepXV   // tavallinen kopio (tila, kumoa, editori)
{
    uint8_t prob = 100, cond = 0, roll = 0; int8_t micro = 0;   // micro: % 16-osasta, -50..+50
    std::array<uint16_t, kLocks> lt {}; std::array<float, kLocks> lv {};
    bool isDefault() const { return prob == 100 && cond == 0 && roll == 0 && micro == 0 && lt == std::array<uint16_t, kLocks> {}; }
};
struct StepX    // atomeina kitissä
{
    std::atomic<uint8_t> prob { 100 }, cond { 0 }, roll { 0 };
    std::atomic<int8_t> micro { 0 };
    std::array<std::atomic<uint16_t>, kLocks> lt {};
    std::array<std::atomic<float>, kLocks> lv {};
    StepXV get() const
    {
        StepXV v; v.prob = prob.load(); v.cond = cond.load(); v.roll = roll.load(); v.micro = micro.load();
        for (int i = 0; i < kLocks; ++i) { v.lt[(size_t) i] = lt[(size_t) i].load(); v.lv[(size_t) i] = lv[(size_t) i].load(); }
        return v;
    }
    void set (const StepXV& v)
    {
        prob.store ((uint8_t) std::min<int> (100, v.prob)); cond.store ((uint8_t) (v.cond < cdCount ? v.cond : 0)); roll.store (v.roll);
        micro.store ((int8_t) std::clamp<int> (v.micro, -50, 50));
        for (int i = 0; i < kLocks; ++i) { lv[(size_t) i].store (v.lv[(size_t) i]); lt[(size_t) i].store (v.lt[(size_t) i]); }
    }
    void reset() { set ({}); }
};

// groove: 16-osan siirto (osuus 16-osasta), positiivinen = myöhässä
inline double grooveBreak (int step16)
{
    static const double t[16] = { 0.003, -0.005, -0.023, 0.099, -0.028, 0.211, -0.021, 0.062,
                                  -0.003, -0.062, -0.052, -0.042, -0.039, 0.106, -0.062, -0.009 };
    return t[((step16 % 16) + 16) % 16];
}

// pieni deterministinen satunnaisluku (tahti, padi, askel, siemen)
inline uint32_t hash (uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du ^ d * 0x27D4EB2Fu;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}
inline double uni (uint32_t h) { return (double) (h >> 8) * (1.0 / 16777216.0); }

enum Role { roNone = 0, roKick, roSnare, roHat, roRide };
// VARY: soittohetken muunnelma. step = kuvion askel, bar = monesko tahti (kuvion 16-osasta laskettuna),
// len = kuvion pituus. Palauttaa uuden askeleen arvon (0 = ei iskua).
inline uint8_t vary (uint8_t v, int role, int pad, int step, long bar, int len, double amount, uint32_t seed)
{
    if (amount <= 0.0 || role == roNone) return v;
    const int lvl = level (v), s16 = step % 16;
    const auto r = [&] (uint32_t salt) { return uni (hash ((uint32_t) bar, (uint32_t) pad, (uint32_t) step, seed + salt)); };
    const bool fillBar = (bar % 4) == 3; (void) len;   // joka neljäs tahti: fill
    if (role == roSnare)
    {
        if (lvl == lvGhost && r (1) < 0.5 * amount) return 0;                                          // haamu pois
        if (lvl == lvOff && (s16 & 1) && r (2) < 0.22 * amount) return make (lvGhost);                 // uusi haamu
        if (lvl == lvOff && fillBar && s16 >= 12 && r (3) < 0.6 * amount) return make (lvOn, 2 + (int) (r (4) * 2.0), true);   // fill-rulla
        if (lvl == lvOn && s16 != 4 && s16 != 12 && r (5) < 0.3 * amount) return make (lvOn, 2, false);   // tuplaisku
    }
    else if (role == roHat)
    {
        if (lvl != lvOff && lvl != lvAccent && r (6) < 0.25 * amount) return 0;
        if (lvl == lvOff && r (7) < 0.15 * amount) return make (lvGhost);
        if (lvl != lvOff && r (8) < 0.12 * amount) return make (lvl, 2, false);
    }
    else if (role == roKick)
    {
        if (lvl == lvOff && (s16 == 7 || s16 == 9 || s16 == 15) && r (9) < 0.2 * amount) return make (lvOn);
        if (lvl == lvOn && s16 != 0 && r (10) < 0.25 * amount) return 0;
    }
    return v;
}

// --- generaattori
enum BreakStyle { bsTwoStep = 0, bsJungle, bsJumpUp, bsAmen, bsRoller, bsCount };
inline const char* breakStyleName (int s)
{
    static const char* n[] = { "TWO-STEP", "JUNGLE", "JUMP UP", "AMEN-STYLE", "ROLLER" };
    return n[std::clamp (s, 0, bsCount - 1)];
}
struct Pattern { std::array<uint8_t, 32> kick {}, snare {}, ghost {}, hat {}, ride {}; };

// kuviot 32 askeleena ("K" isku, "A" aksentti, "g" haamu, "r" rulla 2, "R" rulla 3 voimistuva, "." tyhjä);
// pohjana mitatut loopit (kaksiaskel: kick 1 ja 11, virveli 5 ja 13)
inline uint8_t ch (char c)
{
    switch (c)
    {
        case 'K': return make (lvOn);
        case 'A': return make (lvAccent);
        case 'g': return make (lvGhost);
        case 'r': return make (lvOn, 2);
        case 'R': return make (lvOn, 3, true);
        case 'q': return make (lvGhost, 2);
        default: return 0;
    }
}
inline void fill (std::array<uint8_t, 32>& a, const char* s) { for (int i = 0; i < 32 && s[i]; ++i) a[(size_t) i] = ch (s[i]); }

inline Pattern generate (int style, double variation, uint32_t seed)
{
    Pattern p;
    switch (style)
    {
        case bsJungle:
            fill (p.kick,  "K.K.......K.....K.K.....K.K.....");
            fill (p.snare, "....A..K.K..A..K....A.....K.A.R.");
            fill (p.ghost, "......g.....g.g.......g.g.......");
            fill (p.hat,   "..K.....K.K...K...K.....K.....K.");
            fill (p.ride,  "K...K...K...K...K...K...K...K...");
            break;
        case bsJumpUp:
            fill (p.kick,  "KK........K.....KK........K.....");
            fill (p.snare, "....A.......A.......A.......A...");
            fill (p.ghost, "...........g.........g......g...");
            fill (p.hat,   "..K...K...K...K...K...K...K...K.");
            break;
        case bsAmen:   // amen-tyyppinen: kick 1 ja 3+, virvelit ja haamut 16-osien väleissä, toisen tahdin lopussa vaihdos
            fill (p.kick,  "K.K.......KK......K.......KK....");
            fill (p.snare, "....A..K.K..A..K....A..K.K....A.");
            fill (p.ghost, ".......g.g.....g.......g.g..g...");
            fill (p.hat,   "K.K.K.K.K.K.K.K.K.K.K.K.K.K.K.K.");
            break;
        case bsRoller:   // tiheä hattirulla, kaksiaskel
            fill (p.kick,  "K.........K.....K.........K.....");
            fill (p.snare, "....A.......A.......A.......A...");
            fill (p.ghost, "..g....g.g....g...g....g.g...g.g");
            fill (p.hat,   "KgKgKgKgKgKgKgKgKgKgKgKgKgKgKgKg");
            break;
        default:   // TWO-STEP
            fill (p.kick,  "K.........K.....K.........K.....");
            fill (p.snare, "....A.......A.......A.......A...");
            fill (p.ghost, ".......g.......g.......g..g....g");
            fill (p.hat,   "..K...K...K...K...K...K...K...K.");
            break;
    }
    // vaihtelu: haamuja lisää / pois, hattirullia, virvelin siirto toisen tahdin lopussa
    if (variation > 0.0)
    {
        for (int i = 0; i < 32; ++i)
        {
            const auto r = [&] (uint32_t salt) { return uni (hash ((uint32_t) i, 77, salt, seed)); };
            if (! p.ghost[(size_t) i] && ! p.snare[(size_t) i] && (i & 1) && r (1) < 0.25 * variation) p.ghost[(size_t) i] = make (lvGhost);
            else if (p.ghost[(size_t) i] && r (2) < 0.3 * variation) p.ghost[(size_t) i] = 0;
            if (p.hat[(size_t) i] && r (3) < 0.15 * variation) p.hat[(size_t) i] = make (lvOn, 2);
            if (! p.kick[(size_t) i] && (i % 16 == 7 || i % 16 == 9) && r (4) < 0.2 * variation) p.kick[(size_t) i] = make (lvOn);
        }
        if (uni (hash (1, 2, 3, seed)) < 0.6 * variation) { p.snare[28] = 0; p.snare[29] = make (lvAccent); p.snare[30] = make (lvOn, 3, true); }
    }
    return p;
}
} // namespace pum::steps

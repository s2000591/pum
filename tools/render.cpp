// Komentorivityökalu: renderöi lähtöpisteet WAVeiksi ja tulostaa tasot (testaus ilman JUCEa).
//   g++ -O2 -std=c++17 -I Source -I lib/kirjasto/include tools/render.cpp -o /tmp/pum_render
//   /tmp/pum_render out/ --single   (yksi isku per lähtöpiste: <kategoria>_<nimi>.wav, analyze_deep.py:n vertailuun)
//   /tmp/pum_render out/   [nimi]  [indeksi=arvo ...]   (arvot korvaavat kerroksen 0 parametreja: sovitus ilman käännöstä)
#include <cstdio>
#include <cstring>
#include <string>
#include "Engine.h"
#include "Presets.h"

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int fs)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) L.size(), data = n * 4, riff = 36 + data;
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (riff); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 ((uint32_t) fs); u32 ((uint32_t) fs * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (data);
    for (uint32_t i = 0; i < n; ++i)
        for (float x : { L[i], R[i] }) { const int16_t s = (int16_t) std::lround (std::clamp (x, -1.0f, 1.0f) * 32767.0f); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : "out/";
    const char* only = argc > 2 ? argv[2] : nullptr;
    const int fs = 48000;
    pum::Engine eng (8);
    eng.prepare (fs);
    std::vector<float> L, R;
    int idx = 0;
    const bool trims = only && std::strcmp (only, "--trims") == 0;
    std::string trimList;
    const bool single = only && std::strcmp (only, "--single") == 0;
    static const char* catN[] = { "clap", "kick", "snare", "hat", "tom", "perc", "fx", "cymbal" };
    for (auto& s : pum::starts())
    {
        ++idx;
        if (single)
        {
            if (argc > 3 && std::strcmp (argv[3], s.name) != 0) continue;   // --single NIMI [indeksi=arvo ...]
            auto lay = pum::makeStart (idx - 1);
            for (int a = 4; a < argc; ++a)
            {
                int k = -1; float v = 0;
                if (std::sscanf (argv[a], "%d=%f", &k, &v) == 2 && k >= 0 && k < pum::kLayerFloats) lay[0][(size_t) k] = v;
            }
            pum::renderHit (eng, lay, 0.0f, 0.0f, 1.0f, 1000u, L, R);
            std::string fn = std::string (catN[std::clamp (s.category, 0, 7)]) + "_" + s.name + ".wav";
            for (auto& c : fn) if (c == ' ' || c == '/') c = '-';
            writeWav (out + fn, L, R, fs);
            continue;
        }
        if (only && ! trims && std::strcmp (only, s.name) != 0) continue;
        auto layers = trims ? s.make() : pum::makeStart (idx - 1);
        for (int a = 3; a < argc && ! trims; ++a)
        {
            int k = -1; float v = 0;
            if (std::sscanf (argv[a], "%d=%f", &k, &v) == 2 && k >= 0 && k < pum::kLayerFloats) layers[0][(size_t) k] = v;
        }
        // neljä iskua peräkkäin (elävyys näkyy), 0,5 s välein
        std::vector<float> AL, AR;
        double rms = 0; float peak = 0; int len = 0;
        for (int h = 0; h < 4; ++h)
        {
            const int n = pum::renderHit (eng, layers, 0.0f, 0.0f, h == 3 ? 0.6f : 1.0f, 1000u + (uint32_t) h, L, R);
            if (h == 0) len = n;
            AL.resize ((size_t) (fs / 2 * (h + 1)) + (size_t) n, 0.0f); AR.resize (AL.size(), 0.0f);
            for (int i = 0; i < n; ++i)
            {
                AL[(size_t) (fs / 2 * h + i)] += L[(size_t) i]; AR[(size_t) (fs / 2 * h + i)] += R[(size_t) i];
                if (h == 0) { rms += L[(size_t) i] * L[(size_t) i] + R[(size_t) i] * R[(size_t) i]; peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]))); }
            }
        }
        // RMS 50 ms:n ikkunassa huipun ympäriltä
        std::printf ("%-14s len %5.0f ms  peak %6.1f dB  rms %6.1f dB\n", s.name, len * 1000.0 / fs,
                     20 * std::log10 (peak + 1e-9), 10 * std::log10 (rms / std::max (1, 2 * len) + 1e-12));
        {
            // puoliksi huipun (-4 dB), puoliksi tehollisarvon (-26 dB) mukaan, huippu enintään -1 dB
            const double pk = 20 * std::log10 (peak + 1e-9), rm = 10 * std::log10 (rms / std::max (1, 2 * len) + 1e-12);
            double tr = 0.5 * (-4.0 - pk) + 0.5 * (-26.0 - rm);
            tr = std::min (tr, -1.0 - pk);
            char t[32]; std::snprintf (t, sizeof t, "%s%.1ff", idx > 1 ? ", " : "", tr); trimList += t;
        }
        if (trims) continue;
        char name[64]; std::snprintf (name, sizeof name, "%02d_%s.wav", idx - 1, s.name);
        std::string fn = name; for (auto& c : fn) if (c == ' ') c = '_';
        writeWav (out + fn, AL, AR, fs);
    }
    if (trims) std::printf ("TRIMS %s\n", trimList.c_str());
    return 0;
}

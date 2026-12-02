// samplepack-mittausten apu: ksamp::analyze yhdelle f32-tiedostolle. Katso analyze_hits.py.
// lukee 32-bit float mono raakadatan (fs argv[2]) ja tulostaa ksamp::analyze-tulokset
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "Sampler.h"
int main (int argc, char** argv)
{
    FILE* f = fopen (argv[1], "rb"); if (! f) return 1;
    std::vector<float> x; float v; while (fread (&v, 4, 1, f) == 1) x.push_back (v); fclose (f);
    ksamp::SampleData d; d.rate = atof (argv[2]); d.length = (int) x.size(); d.channels = 1; d.ch[0] = x;
    ksamp::analyze (d);
    printf ("%.2f %.2f %.4f %.2f %.2f %.2f %d\n", d.rootHz, d.splitMs, d.peak, d.startHz, d.glide, d.tonal, (int) d.splitFound);
}

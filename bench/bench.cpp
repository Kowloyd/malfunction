// mf_bench — mjeri CPU cijenu engine-a (offline, jedna nit). Ne zamjenjuje mjerenje u DAW-u.
//   mf_bench [sekunde=10] [blok=256]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "dsp/MalfunctionEngine.h"
#include "dsp/presets/FactoryBank.h"

using namespace mf::dsp;

static double run (const char* label, int presetIndex, int profile, int voices, double seconds, int block)
{
    MalfunctionEngine e;
    e.prepare (48000.0, block);
    if (presetIndex >= 0)
    {
        const auto p = FactoryBank::make (presetIndex);
        e.params().base = p.values;
        if (p.hasPattern) e.setPattern (p.pattern);
    }
    e.params().base[pi::perf_profile] = static_cast<float> (profile);
    e.reset();
    const int total = static_cast<int> (seconds * 48000.0);
    std::vector<float> L (static_cast<size_t> (block)), R (static_cast<size_t> (block));
    std::vector<MidiEvent> ev;
    const int chord[] = { 36, 43, 48, 52, 55, 60, 64, 67, 72, 76, 79, 84, 88, 91, 96, 100 };
    const auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        ev.clear();
        if (pos == 0)
            for (int v = 0; v < voices && v < 16; ++v) ev.push_back (MidiEvent::noteOn (0, chord[v], 100));
        Transport tr { true, pos / 48000.0 * 2.0, 120.0 };
        e.process (L.data(), R.data(), block, ev, tr, true);
    }
    const double used = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    const double pct = 100.0 * used / seconds;
    std::printf ("%-34s profil %d  glasova %2d  →  %6.2f %% jednog jezgra (%.1fx realtime)\n", label, profile, voices, pct, seconds / used);
    return pct;
}

int main (int argc, char** argv)
{
    const double seconds = argc > 1 ? std::atof (argv[1]) : 10.0;
    const int block = argc > 2 ? std::atoi (argv[2]) : 256;
    std::printf ("MALFUNCTION bench · 48 kHz · blok %d · %.0f s audio po testu\n\n", block, seconds);
    run ("INIT (default parametri)", -1, 1, 1, seconds, block);
    run ("INIT, 8 nota", -1, 1, 8, seconds, block);
    run ("INIT, 16 nota, EXTREME (4x OS)", -1, 2, 16, seconds, block);
    run ("ANALOG preset #0", 0, 1, 8, seconds, block);
    run ("GRANULAR preset #400", 400, 1, 8, seconds, block);
    run ("DIGITAL preset #500", 500, 1, 8, seconds, block);
    run ("FEEDBACK preset #600", 600, 1, 8, seconds, block);
    run ("SOUND DESIGN preset #700", 700, 2, 8, seconds, block);
    run ("DRUMS preset #900 (sekvencer)", 900, 1, 0, seconds, block);
    run ("ECO profil, 16 nota", 0, 0, 16, seconds, block);
    return 0;
}

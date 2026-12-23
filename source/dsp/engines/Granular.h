#pragma once
// E2 — Granular (globalni). Interni stereo bafer (do 8 s, bez sampleova), fond od 1024 zrna,
// Hann prozor, Hermite interpolacija, pitch/reverse/scatter/fragment, freeze, adaptivno ograničenje zrna.

#include <array>
#include <vector>

#include "../core/Primitives.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
class Granular
{
public:
    static constexpr int kMaxGrains = 1024;
    static constexpr double kMaxSeconds = 8.0;

    void prepare (double sampleRate);
    void reset (std::uint32_t seed) noexcept;

    /** Jednom po kontrolnom koraku. grainLimit = gornja granica iz profila / adaptivnog schedulera. */
    void control (const ParamFrame& f, int grainLimit) noexcept;

    void process (float inL, float inR, float& outL, float& outR) noexcept;

    int activeGrains() const noexcept { return active; }

private:
    struct Grain { bool on = false; double pos = 0; float inc = 1, len = 1, age = 0, gL = 1, gR = 1, gain = 1; };

    float read (const std::vector<float>& b, double pos) const noexcept;
    void spawn() noexcept;

    double sr = 48000.0;
    std::vector<float> bufL, bufR;
    int size = 0, w = 0, validLen = 0;
    std::array<Grain, kMaxGrains> grains {};
    std::array<float, 1025> window {};
    Rng rng;
    int active = 0, limit = 128, hi = 0;   // hi = gornja granica zauzetih slotova (brža petlja)
    double toNext = 0;
    float norm = 1;

    struct Ctl
    {
        float sizeS = 0.06f, density = 24, pos = 0.3f, scatter = 0.2f, pitchRnd = 0, overlap = 0.5f, stereo = 0.6f, frag = 0;
        float bufSeconds = 2, mix = 0.5f;
        bool reverse = false, freeze = false, randPat = false, capture = true;
    } c;
};
} // namespace mf::dsp

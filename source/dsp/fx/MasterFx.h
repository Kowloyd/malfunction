#pragma once
// Interni master efekti MALFUNCTION-a (originalni, nisu preuzeti iz drugih projekata):
// COMP → EQ (3 opsega) → SAT (tape/tube) → DELAY (sync, ping-pong) → REVERB (FDN 8, freeze).
// Zatim OUTPUT: width (M/S), DC blok, ceiling limiter, safety, dither.

#include <array>

#include "../core/Primitives.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
class MasterFx
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    void control (const ParamFrame& f, double bpm) noexcept;
    void process (float& l, float& r) noexcept;

    float gainReduction() const noexcept { return grDb; }   // dB (≥ 0)

private:
    float compress (float& l, float& r) noexcept;
    void saturate (float& l, float& r) noexcept;
    void delay (float& l, float& r) noexcept;
    void reverb (float& l, float& r) noexcept;
    void output (float& l, float& r) noexcept;

    double sr = 48000.0;
    // comp
    float env = 0, grDb = 0, compAtt = 0, compRel = 0;
    // eq
    std::array<Biquad, 2> eqLo, eqMid, eqHi;
    // sat
    std::array<OnePole, 2> satTone;
    // delay
    std::array<DelayLine, 2> dly;
    std::array<OnePole, 2> dlyLp, dlyHp;
    double dlyMod = 0;
    float dlyTime = 0;
    // reverb
    static constexpr int kLines = 8;
    std::array<DelayLine, kLines> fdn;
    std::array<float, kLines> fdnLen {}, fdnGain {}, fdnLp {};
    DelayLine preL, preR;
    // output
    std::array<DcBlocker, 2> dc;
    float limGain = 1;
    Rng ditherRng { 12345 };

    struct Ctl
    {
        bool compOn = true, eqOn = true, satOn = false, dlyOn = false, revOn = true, freeze = false, ping = false;
        float thr = -14, ratio = 3, make = 2, compMix = 1;
        float satDrive = .2f, satTone = 0, satBias = 0, satMix = 1; int satType = 0;
        float dlySamples = 18000, dlyFb = .35f, dlyTone = -.2f, dlyModAmt = .1f, dlyWidth = .6f, dlyMix = .2f;
        float revSize = .6f, revDecay = 2.8f, revDamp = .4f, revPre = 18, revWidth = .8f, revMix = .22f;
        float width = 1, ceiling = 0.966f, masterGain = 1;
        bool outDc = true, limit = true, dither = false, safeDc = true, safeLimit = true;
    } c;
};
} // namespace mf::dsp

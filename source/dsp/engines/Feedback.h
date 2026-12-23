#pragma once
// E4 — Feedback (globalni sloj) + feedback matrica 4×4 između engine-a.
// Garancija ograničenosti: saturacija u petlji (|y| ≤ 1), loop-gain guard (envelope follower),
// DC blocker u svakoj petlji, NaN/Inf reset, izlazni safe limit.

#include <array>

#include "../core/Primitives.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
class FeedbackEngine
{
public:
    void prepare (double sampleRate);
    void reset (std::uint32_t seed) noexcept;
    void control (const ParamFrame& f) noexcept;
    void process (float inL, float inR, float& outL, float& outR) noexcept;

    /** Trenutno pojačanje petlje (0..1+) za FB metar u GUI-ju. */
    float loopGain() const noexcept { return envelope; }

private:
    double sr = 48000.0;
    std::array<DelayLine, 2> line;
    std::array<OnePole, 2> tone;
    std::array<Biquad, 2> resoBp;
    std::array<DcBlocker, 2> dc;
    Rng rng;
    double modPhase = 0;
    float instabV = 0, instabT = 0, envelope = 0, guardGain = 1, delaySmoothed = 0;
    std::array<float, 2> last {};

    struct Ctl
    {
        float amount = 0, color = 0, reso = 0, delaySamples = 576, xmod = 0, instab = 0, sat = 0, modDepth = 0, modRate = 0.5f;
        float polarity = 1;
        bool dcOn = true, limit = true;
    } c;
};

/** Feedback matrica: izlazi engine-a (prethodni odbirak) → ulazi engine-a, sa zaštitom. */
class FeedbackMatrix
{
public:
    void control (const ParamFrame& f) noexcept;

    /** out[i] = izlaz engine-a i (mono suma), in[j] = ubrizgavanje u engine j. */
    void process (const float out[4], float in[4]) noexcept;

private:
    std::array<std::array<float, 4>, 4> m {};
    float env = 0, guard = 1;
    bool any = false;
};
} // namespace mf::dsp

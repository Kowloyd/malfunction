#pragma once
// Rhythm engine — sinteza bubnjeva (100 % sintetizovano, bez sampleova).
// 8 tipova (traka 0–7) × 3 modela: KICK, SNARE, HI-HAT, CLAP, TOM, METAL, INDUSTRIAL, GLITCH.

#include <array>

#include "../core/Primitives.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
struct DrumParams
{
    int model = 0;
    float tune = 0, decayMs = 350, penv = 0.1f, tone = 0.5f, noise = 0, trans = 0.4f, reso = 0.2f, drive = 0.15f,
          corrupt = 0, levelDb = 0, pan = 0, send = 0;
};

class DrumVoice
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; }
    void trigger (int lane, const DrumParams& p, float velocity, float pitchSemis, std::uint32_t seed) noexcept;
    void choke() noexcept { if (on) chokeFade = 1.0f; }

    bool isOn() const noexcept { return on; }
    int lane() const noexcept { return type; }
    float send() const noexcept { return p.send; }

    /** Vraća stereo odbirak (L, R) i uključuje se sam kad utihne. */
    void process (float& l, float& r) noexcept;

private:
    float noise() noexcept { return rng.bipolar(); }
    static float sq (double phase) noexcept { return phase - static_cast<double> (static_cast<long long> (phase)) < 0.5 ? 1.0f : -1.0f; }

    double sr = 48000.0, t = 0;
    bool on = false;
    int type = 0;
    DrumParams p;
    float vel = 1, baseHz = 100, gL = 0.7f, gR = 0.7f, chokeFade = 0, holdS = 0;
    double ph1 = 0, ph2 = 0, ph3 = 0, holdPh = 0;
    Rng rng;
    Biquad bp1, bp2, hp1, lp1;
    std::array<float, 2400> comb {};
    int combW = 0, combLen = 100;
    std::array<float, 6> ap {};   // disperzija (clap)
};

class DrumKit
{
public:
    static constexpr int kVoices = 24, kLanes = 8;

    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void control (const ParamFrame& f) noexcept;
    void hit (int lane, float velocity, float pitchSemis) noexcept;

    /** Glavni izlaz bubnjeva i send bus (za FX rack). */
    void process (float& l, float& r, float& sendL, float& sendR) noexcept;

private:
    std::array<DrumVoice, kVoices> voices;
    std::array<DrumParams, kLanes> lanes {};
    std::uint32_t hitCounter = 0;
};
} // namespace mf::dsp

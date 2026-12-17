#pragma once
// ADSR: linearni attack, eksponencijalni decay/release ("analogna" kriva).
// Vremena u ms. Release iz bilo koje faze kreće od trenutnog nivoa (bez skoka).

#include "../core/Math.h"

namespace mf::dsp
{
class Adsr
{
public:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    void prepare (double sampleRate) noexcept { sr = sampleRate; recalc(); }

    void setParameters (float attackMs, float decayMs, float sustain, float releaseMs) noexcept
    {
        aMs = attackMs; dMs = decayMs; sus = clamp (sustain, 0.0f, 1.0f); rMs = releaseMs;
        recalc();
    }

    void noteOn() noexcept { stage = Stage::Attack; }           // retrigger kreće od trenutnog nivoa
    void noteOff() noexcept { if (stage != Stage::Idle) stage = Stage::Release; }
    void reset() noexcept { stage = Stage::Idle; level = 0.0f; }

    bool isActive() const noexcept { return stage != Stage::Idle; }
    Stage getStage() const noexcept { return stage; }
    float getLevel() const noexcept { return level; }

    float process() noexcept
    {
        switch (stage)
        {
            case Stage::Idle: break;
            case Stage::Attack:
                level += attackStep;
                if (level >= 1.0f) { level = 1.0f; stage = Stage::Decay; }
                break;
            case Stage::Decay:
                level = sus + (level - sus) * decayCoeff;
                if (level - sus < 1.0e-5f) { level = sus; stage = Stage::Sustain; }
                break;
            case Stage::Sustain:
                level = sus;
                break;
            case Stage::Release:
                level *= releaseCoeff;
                if (level < kSilence) { level = 0.0f; stage = Stage::Idle; }
                break;
        }
        return level;
    }

    static constexpr float kSilence = 1.0e-4f; // −80 dB

private:
    void recalc() noexcept
    {
        const auto samples = [this] (float ms) { return std::max (1.0, static_cast<double> (ms) * 0.001 * sr); };
        attackStep = static_cast<float> (1.0 / samples (aMs));
        // vremenska konstanta = vrijeme/4.6 → nakon zadatog vremena ostaje ~1 % (−40 dB)
        decayCoeff = static_cast<float> (std::exp (-4.6 / samples (dMs)));
        // release: od 1.0 do kSilence (−80 dB) za zadato vrijeme
        releaseCoeff = static_cast<float> (std::exp (std::log (kSilence) / samples (rMs)));
    }

    double sr = 48000.0;
    float aMs = 5.0f, dMs = 300.0f, sus = 0.7f, rMs = 400.0f;
    float attackStep = 0.0f, decayCoeff = 0.0f, releaseCoeff = 0.0f, level = 0.0f;
    Stage stage = Stage::Idle;
};
} // namespace mf::dsp

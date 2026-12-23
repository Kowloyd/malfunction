#pragma once
// Step sekvencer (8 traka × 64 koraka) + proceduralni generator + one-note trigger.
// Tajming: pozicija koraka se računa iz PPQ pozicije (double) za svaki odbirak — nema akumuliranog drift-a,
// isti rezultat za svaku veličinu bloka. Bez host transporta radi interni sat na istom principu.

#include <array>
#include <cstdint>

#include "../core/Math.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
struct Step
{
    bool on = false, accent = false;
    float vel = 0.8f, prob = 1.0f, ratchet = 0.0f, pitch = 0.5f, mod = 0.0f;
};

struct Pattern
{
    static constexpr int kLanes = 8, kSteps = 64;
    using Lane = std::array<Step, kSteps>;
    std::array<Lane, kLanes> lanes {};
};

/** Deterministički generator: isti seed + isti parametri = isti obrazac (spec 7.3). */
struct PatternGenerator
{
    struct Settings { int style = 0, length = 16; float density = .5f, complexity = .4f, randomness = .3f, probability = .8f, variation = .3f, repeat = .6f, instability = .2f; std::uint32_t seed = 4219; };
    static void generate (Pattern& p, const Settings& s) noexcept;
    static void mutate (Pattern& p, int length, float amount, std::uint32_t seed) noexcept;
};

struct Transport
{
    bool hostPlaying = false;
    double ppq = 0.0;      // pozicija na početku bloka (četvrtine)
    double bpm = 120.0;
};

class Sequencer
{
public:
    struct Hit { int lane; int offset; float velocity; float pitchSemis; float mod; bool accent; };
    static constexpr int kMaxHits = 512;

    void prepare (double sampleRate) noexcept { sr = sampleRate; }
    void reset() noexcept;
    void setPattern (const Pattern& p) noexcept { pattern = p; }
    const Pattern& getPattern() const noexcept { return pattern; }

    /** One-note trigger (trig.note): gate/latch/one-shot. */
    void triggerOn() noexcept;
    void triggerOff() noexcept;

    /** Računa udare za blok od n odbiraka. Vraća broj udara (offset relativan na početak bloka). */
    int process (const ParamFrame& f, const Transport& tr, int n, Hit* out) noexcept;

    int currentStep() const noexcept { return lastStep; }
    bool isRunning() const noexcept { return running; }

private:
    float stepDelay (long long globalStep, int lane, float swing, float human) const noexcept;

    double sr = 48000.0;
    Pattern pattern;
    double internalPpq = 0.0, startPpq = 0.0;
    bool running = false, trigGate = false, trigLatch = false, oneShot = false, wasRunning = false, pendingOn = false, pendingOff = false;
    long long oneShotEnd = 0;
    std::array<long long, Pattern::kLanes> lastFired {};
    std::array<int, Pattern::kLanes> ratchetDone {};
    int lastStep = -1;
    std::uint32_t seed = 1;
};
} // namespace mf::dsp

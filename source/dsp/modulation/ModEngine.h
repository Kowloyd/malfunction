#pragma once
// Modulacija na kontrolnoj stopi (32 odbirka): globalni izvori, Chaos Mod Matrix (24 slota),
// makro mape (MUSICAL / MALFUNCTION), STATE ENGINE i RHYTHM → MOD. Sve se svodi na offsete u ParamFrame.

#include <array>

#include "../core/Math.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"
#include "ModTypes.h"

namespace mf::dsp
{
enum class MachineState : int { Normal = 0, Unstable, Degrading, Collapse, Recovery, Count };

class ModEngine
{
public:
    static constexpr int kSlots = 24;

    void prepare (double sampleRate, int controlInterval) noexcept;
    void reset (std::uint32_t seed) noexcept;

    void noteOn() noexcept { retrigPending = true; }
    void setMidi (float aftertouch01, float modWheel01) noexcept { at = aftertouch01; wheel = modWheel01; }
    void setRhythm (float gate, float accent, float vel, float step) noexcept { rGate = gate; rAcc = accent; rVel = vel; rStep = step; }
    void setTransport (double bpmIn, double ppqIn, bool playingIn) noexcept { bpm = bpmIn > 0 ? bpmIn : 120.0; ppq = ppqIn; playing = playingIn; }

    /** Jedan kontrolni korak: računa izvore i upisuje f.offset. lastVoice = izvori poslednjeg aktivnog glasa. */
    void process (ParamFrame& f, const ModSourceValues& lastVoice) noexcept;

    const ModSourceValues& globals() const noexcept { return g; }
    const ModRoute* routes() const noexcept { return compiled.data(); }
    int numRoutes() const noexcept { return nCompiled; }
    float globalPitchSemis() const noexcept { return pitchExtra; }
    int currentState() const noexcept { return static_cast<int> (state); }
    float stateAmount() const noexcept { return stateBlend; }

private:
    void advanceState (const ParamFrame& f) noexcept;
    void addStateOffsets (ParamFrame& f, float scale) const noexcept;
    static void addMacroOffsets (ParamFrame& f, float scale, float chaosValue) noexcept;

    double sr = 48000.0, dt = 32.0 / 48000.0;
    ModSourceValues g;
    std::array<ModRoute, kSlots> compiled {};
    int nCompiled = 0;
    Rng rng;

    // LFO
    std::array<double, 4> lfoPhase {};
    std::array<float, 4> lfoOut {}, lfoRnd {}, lfoRndPrev {}, lfoWalk {}, lfoChaos {};
    std::array<std::uint32_t, 4> lfoCycle {};
    std::array<Rng, 4> lfoRng;
    bool retrigPending = false;
    // RND / DRIFT / PROB
    std::array<double, 4> rndPhase {};
    std::array<float, 4> rndA {}, rndB {};
    std::array<float, 2> driftV {}, driftT {};
    std::array<float, 2> probGate {};
    long long lastProbStep = -1;
    double internalClock = 0;
    // Lorenz
    double lx = 0.1, ly = 0.0, lz = 0.0;
    // MIDI / rhythm
    float at = 0, wheel = 0, rGate = 0, rAcc = 0, rVel = 0, rStep = 0, pitchExtra = 0;
    // transport
    double bpm = 120, ppq = 0;
    bool playing = false;
    // state engine
    MachineState state = MachineState::Normal, from = MachineState::Normal;
    float stateBlend = 1.0f, stateTimer = 0.0f, dwell = 6.0f;
    int lastStateParam = 0;
};
} // namespace mf::dsp

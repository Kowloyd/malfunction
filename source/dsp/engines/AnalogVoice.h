#pragma once
// E1 — Unstable Analog: jedan glas.
// OSC A + OSC B (sync, X-mod), SUB, NOISE → nelinearni model (drift, instability, aging, thermal, leakage,
// saturation) → filter (Ladder/SVF/Diode/Resonator, 12/24 dB, self-osc, 1×/2×/4× oversampling) → VCA,
// opciono kratka per-voice feedback petlja (E4 scope = VOICE).

#include <array>

#include "../core/Primitives.h"
#include "../core/Rng.h"
#include "../env/Adsr.h"
#include "../filter/Filters.h"
#include "../modulation/ModTypes.h"
#include "../osc/PolyBlepOscillator.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
/** Stanje koje je zajedničko svim glasovima u jednom kontrolnom koraku. */
struct VoiceShared
{
    float bendSemis = 0;          // globalni pitch bend (non-MPE)
    float mpeBendRange = 48;
    bool mpe = false;
    std::array<float, 17> chanBend {}, chanTimbre {}, chanPressure {};   // MPE po kanalu (1..16), bend −1..1
    float aftertouch = 0;
    int osFactor = 2;             // 1, 2, 4
    float velCurve = 0;           // −1..1
    float spread = 0.3f;          // mix.pan
    float a4 = 440;
    float globalAge = 0, temperature = 25, tolerance = 0.1f, voiceVar = 0.15f;
    bool legato = false, envReset = true, envLoop = false;
    const ModRoute* routes = nullptr;
    int numRoutes = 0;
    const ModSourceValues* globalSources = nullptr;
};

class AnalogVoice
{
public:
    void prepare (double sampleRate, int controlInterval, int index, std::uint32_t unitSeed) noexcept;
    void reseed (std::uint32_t unitSeed) noexcept;
    void reset() noexcept;

    void start (int note, float velocity, int channel, int unisonIndex, int unisonCount, bool glide, const VoiceShared& sh) noexcept;
    void retarget (int note, float velocity) noexcept;
    void release() noexcept;

    bool isActive() const noexcept { return active; }
    bool isReleasing() const noexcept { return amp.getStage() == Adsr::Stage::Release; }
    int getNote() const noexcept { return note; }
    int getChannel() const noexcept { return channel; }
    float level() const noexcept { return amp.getLevel(); }

    /** Jednom po kontrolnom koraku (32 odbirka): mod izvori glasa, mod rute, efektivni parametri. */
    void control (const ParamFrame& f, const VoiceShared& sh) noexcept;

    /** Dodaje izlaz u L/R. fbIn = ubrizgavanje iz feedback matrice (može biti nullptr). Vraća false kad utihne. */
    bool render (float* L, float* R, int n, const float* fbIn) noexcept;

    const ModSourceValues& sources() const noexcept { return src; }

private:
    float processFilterOS (float x) noexcept;

    double sr = 48000.0;
    int controlInterval = 32, index = 0;
    PolyBlepOscillator oscA, oscB;
    FilterBank filter;
    Adsr amp, fenv;
    std::array<Adsr, 4> modEnv;   // ENV 1–4 (rade na kontrolnoj stopi)
    Rng rng;
    std::array<HalfbandStage, 2> up, down;   // do 4× oversampling
    OnePole hpPre, cutSmooth;
    DelayLine comb;
    DcBlocker dc;

    // stanje
    bool active = false;
    int note = 60, channel = 1;
    float velocity = 1, pitch = 60, targetPitch = 60, unisonPos = 0, unisonGain = 1;
    float driftA = 0, driftB = 0, driftTgtA = 0, driftTgtB = 0, jitter = 0, jitterTgt = 0;
    float ageDetuneA = 0, ageDetuneB = 0, agePw = 0, ageCut = 0;   // statične tolerancije (seed)
    double subPhase = 0;
    int ctlCounter = 0, osFactor = 2;
    float offA = 0, offB = 0, a4 = 440, glideCoeff = 1;
    ModSourceValues src;

    // efektivne vrijednosti (računa control())
    struct Ctl
    {
        float freqA = 440, freqB = 440, pwA = .5f, pwB = .5f, levA = .8f, levB = 0, sub = 0, noise = 0;
        float sat = 0, leak = 0, thermal = 0, cutoffHz = 2000, reso = 0, drive = 0, fenvOct = 0, hpHz = 20;
        float gain = 0.25f, gL = 0.7f, gR = 0.7f, combAmt = 0, combDelay = 64, combSat = 0, combPol = 1, fbIn = 0;
        FilterType ftype = FilterType::Ladder;
        bool sync = false, ring = false, slope24 = true, selfOsc = false, comb = false;
        float envCurve = 0, velAmp = 0.6f;
    } c;
};
} // namespace mf::dsp

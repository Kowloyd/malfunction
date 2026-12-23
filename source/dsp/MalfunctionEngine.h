#pragma once
// MALFUNCTION — kompletan DSP engine (bez JUCE-a).
//
//   MIDI/MPE ──► VoiceAllocator ──► 32 × AnalogVoice (E1) ─────────────┐
//                                                                     ▼
//   E2 Granular (izvor: E1/E3/E4/BUS) · E3 Digital Corrupt · E4 Feedback  ← feedback matrica 4×4
//                                                                     ▼
//   Sequencer ──► DrumKit (24 glasa) ──────────────────────────► ENGINE MIX ──► FX RACK (8) ──► MASTER FX ──► OUTPUT
//   ModEngine (LFO/RND/ENV/Chaos, 24 slota, makroi, STATE ENGINE) ──► offseti svih parametara (kontrolna stopa 32)

#include <array>
#include <span>
#include <vector>

#include "engines/AnalogVoice.h"
#include "engines/Corrupt.h"
#include "engines/Feedback.h"
#include "engines/Granular.h"
#include "fx/FxRack.h"
#include "fx/MasterFx.h"
#include "modulation/ModEngine.h"
#include "params/ParamFrame.h"
#include "rhythm/Drums.h"
#include "rhythm/Sequencer.h"
#include "synth/MidiEvent.h"
#include "voice/VoiceAllocator.h"

namespace mf::dsp
{
struct EngineStatus
{
    int activeVoices = 0, seqStep = -1, machineState = 0, grains = 0;
    float fbLoop = 0, grDb = 0;
    bool seqRunning = false;
};

class MalfunctionEngine
{
public:
    static constexpr int kControl = 32;
    static constexpr int kVoices = VoiceAllocator::kMaxVoices;

    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;

    /** Host upisuje vrijednosti u base[] prije process() (offset[] računa engine). */
    ParamFrame& params() noexcept { return frame; }
    const ParamFrame& params() const noexcept { return frame; }

    void setPattern (const Pattern& p) noexcept { seq.setPattern (p); }
    const Pattern& getPattern() const noexcept { return seq.getPattern(); }

    /** Renderuje n odbiraka (prepisuje L/R). Događaji sortirani po sampleOffset. realtime=false → HQ offline. */
    void process (float* L, float* R, int n, std::span<const MidiEvent> events, const Transport& tr, bool realtime = true) noexcept;

    /** AUDITION dugme: odmah okida traku bubnja (poziva se sa audio niti, prije process()). */
    void audition (int lane) noexcept { drums.control (frame); drums.hit (lane, 1.0f, 0.0f); }

    const EngineStatus& status() const noexcept { return st; }
    double sampleRate() const noexcept { return sr; }

private:
    void processChunk (float* L, float* R, int n, std::span<const MidiEvent> events, const Transport& tr) noexcept;
    void readConfig (bool realtime) noexcept;
    void controlStep() noexcept;
    void handleMidi (const MidiEvent& e) noexcept;
    void applyCommands (int count, int channel) noexcept;
    void renderSegment (int start, int n) noexcept;

    double sr = 48000.0;
    int maxBlock = 512;
    long long sampleCounter = 0;

    ParamFrame frame;
    VoiceAllocator allocator;
    std::array<AnalogVoice, kVoices> voices;
    std::array<VoiceCommand, VoiceAllocator::kMaxCommands> cmds {};
    VoiceShared shared;
    ModEngine mod;
    Granular granular;
    Corrupt corrupt;
    FeedbackEngine feedback;
    FeedbackMatrix fbMatrix;
    DrumKit drums;
    Sequencer seq;
    FxRack rack;
    MasterFx master;

    std::vector<float> vL, vR, busL, busR, sendL, sendR, fbSeg;
    std::array<float, 128> injRing {};
    std::array<Sequencer::Hit, Sequencer::kMaxHits> hits {};

    // stanje između odbiraka
    float e3pL = 0, e3pR = 0, e4pL = 0, e4pR = 0, busPL = 0, busPR = 0;
    float inj[4] {};
    float rGate = 0, rAcc = 0, rVel = 0, rStep = 0;
    float wheel = 0, at = 0, pbRaw = 0;
    int lastVoice = -1, trigNote = 36;
    bool panicLatched = false;
    std::uint32_t lastUnitSeed = 0;
    double ppqNow = 0, bpmNow = 120;
    bool hostPlaying = false;
    float adaptive = 1.0f;
    int grainLimit = 256;

    // keširane vrijednosti po bloku
    struct Mix { float e1 = 1, e2 = .5f, e3 = .25f, e4 = .25f, rhy = 1; int e2src = 0; bool e1gran = true, rhygran = false, busCorr = true; } mx;

    EngineStatus st;
};
} // namespace mf::dsp

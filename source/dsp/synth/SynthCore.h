#pragma once
// SynthCore: MIDI → alokator glasova → glasovi → master. Sample-tačna obrada događaja.
// Bez JUCE-a, bez alokacije u render() (sve se priprema u prepare()).

#include <array>
#include <span>

#include "../core/Smoother.h"
#include "../voice/VoiceAllocator.h"
#include "MidiEvent.h"
#include "SynthParams.h"
#include "SynthVoice.h"

namespace mf::dsp
{
class SynthCore
{
public:
    void prepare (double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;

    /** Postavlja parametre za naredni render (poziva se jednom po bloku). */
    void setParams (const SynthParams& p) noexcept;

    /** Renderuje numSamples u L/R (prepisuje sadržaj). Događaji moraju biti sortirani po sampleOffset. */
    void render (float* L, float* R, int numSamples, std::span<const MidiEvent> events) noexcept;

    int activeVoiceCount() const noexcept;
    const VoiceAllocator& getAllocator() const noexcept { return allocator; }

private:
    void handle (const MidiEvent& e) noexcept;
    void apply (int numCommands) noexcept;
    void renderSegment (float* L, float* R, int numSamples) noexcept;

    SynthParams params;
    VoiceAllocator allocator;
    std::array<SynthVoice, VoiceAllocator::kMaxVoices> voices;
    std::array<VoiceCommand, VoiceAllocator::kMaxCommands> commands {};
    LinearSmoother master;
    double sr = 48000.0;
    float bendSemitones = 0.0f;
    int bendRaw = 0;
};
} // namespace mf::dsp

#include "SynthCore.h"

#include <algorithm>

#include "../core/Denormals.h"

namespace mf::dsp
{
void SynthCore::prepare (double sampleRate, int /*maxBlockSize*/) noexcept
{
    sr = sampleRate;
    for (size_t v = 0; v < voices.size(); ++v)
        voices[v].prepare (sampleRate, static_cast<int> (v));
    master.prepare (sampleRate, 20.0f);
    reset();
}

void SynthCore::reset() noexcept
{
    allocator.reset();
    for (auto& v : voices) v.reset();
    master.reset (dbToGain (params.masterDb));
    bendRaw = 0;
    bendSemitones = 0.0f;
}

void SynthCore::setParams (const SynthParams& p) noexcept
{
    if (allocator.configure (p.mode, p.maxVoices, p.unison))
        for (auto& v : voices) v.reset();   // promjena moda: kratak prekid je očekivan i dokumentovan
    allocator.setLegato (p.legato);
    params = p;
    master.setTarget (dbToGain (p.masterDb));
    bendSemitones = static_cast<float> (bendRaw) / 8192.0f * static_cast<float> (params.pitchBendRange);
}

int SynthCore::activeVoiceCount() const noexcept
{
    return static_cast<int> (std::count_if (voices.begin(), voices.end(), [] (const SynthVoice& v) { return v.isActive(); }));
}

void SynthCore::apply (int n) noexcept
{
    const bool glide = params.glideMs > 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const auto& c = commands[static_cast<size_t> (i)];
        auto& voice = voices[static_cast<size_t> (c.voice)];
        switch (c.type)
        {
            case VoiceCommand::Type::Start:    voice.start (c.note, c.velocity, c.unisonIndex, c.unisonCount, glide); break;
            case VoiceCommand::Type::Retarget: voice.retarget (c.note, c.velocity); break;
            case VoiceCommand::Type::Release:  voice.release(); break;
        }
    }
}

void SynthCore::handle (const MidiEvent& e) noexcept
{
    const std::span<VoiceCommand> out (commands);
    switch (e.type)
    {
        case MidiEvent::Type::NoteOn:
            if (e.data2 == 0) apply (allocator.noteOff (e.data1, out));
            else apply (allocator.noteOn (e.data1, static_cast<float> (e.data2) / 127.0f, out));
            break;
        case MidiEvent::Type::NoteOff:
            apply (allocator.noteOff (e.data1, out));
            break;
        case MidiEvent::Type::Controller:
            if (e.data1 == 64) apply (allocator.setSustain (e.data2 >= 64, out));
            else if (e.data1 == 120 || e.data1 == 123) apply (allocator.allNotesOff (out));
            break;
        case MidiEvent::Type::AllNotesOff:
            apply (allocator.allNotesOff (out));
            break;
        case MidiEvent::Type::PitchBend:
            bendRaw = e.bend;
            bendSemitones = static_cast<float> (bendRaw) / 8192.0f * static_cast<float> (params.pitchBendRange);
            break;
        case MidiEvent::Type::ChannelPressure:
            break; // faza 8: mod izvor
    }
}

void SynthCore::renderSegment (float* L, float* R, int n) noexcept
{
    if (n <= 0) return;
    for (size_t v = 0; v < voices.size(); ++v)
        if (voices[v].isActive() && ! voices[v].render (L, R, n, params, bendSemitones))
            allocator.voiceFinished (static_cast<int> (v));
}

void SynthCore::render (float* L, float* R, int numSamples, std::span<const MidiEvent> events) noexcept
{
    const ScopedFlushDenormals noDenormals;
    std::fill (L, L + numSamples, 0.0f);
    std::fill (R, R + numSamples, 0.0f);

    int pos = 0;
    for (const auto& e : events)
    {
        const int at = std::clamp (e.sampleOffset, pos, numSamples);
        renderSegment (L + pos, R + pos, at - pos);
        pos = at;
        handle (e);
    }
    renderSegment (L + pos, R + pos, numSamples - pos);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = master.next();
        L[i] *= g;
        R[i] *= g;
    }
}
} // namespace mf::dsp

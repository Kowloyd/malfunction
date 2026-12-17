#pragma once
// Platformski nezavisan MIDI događaj (plugin sloj prevodi juce::MidiMessage u ovo).

#include <cstdint>

namespace mf::dsp
{
struct MidiEvent
{
    enum class Type : std::uint8_t { NoteOn, NoteOff, Controller, PitchBend, ChannelPressure, AllNotesOff };

    int sampleOffset = 0;     // pozicija unutar bloka
    Type type = Type::NoteOn;
    std::uint8_t channel = 1; // 1–16
    std::uint8_t data1 = 0;   // nota ili CC broj
    std::uint8_t data2 = 0;   // velocity ili CC vrijednost (0–127)
    std::int16_t bend = 0;    // pitch bend −8192 … 8191

    static MidiEvent noteOn (int offset, int note, int velocity, int ch = 1) noexcept
    {
        return { offset, Type::NoteOn, static_cast<std::uint8_t> (ch), static_cast<std::uint8_t> (note), static_cast<std::uint8_t> (velocity), 0 };
    }
    static MidiEvent noteOff (int offset, int note, int ch = 1) noexcept
    {
        return { offset, Type::NoteOff, static_cast<std::uint8_t> (ch), static_cast<std::uint8_t> (note), 0, 0 };
    }
    static MidiEvent cc (int offset, int number, int value, int ch = 1) noexcept
    {
        return { offset, Type::Controller, static_cast<std::uint8_t> (ch), static_cast<std::uint8_t> (number), static_cast<std::uint8_t> (value), 0 };
    }
    static MidiEvent pitchBend (int offset, int value14 /* −8192…8191 */, int ch = 1) noexcept
    {
        return { offset, Type::PitchBend, static_cast<std::uint8_t> (ch), 0, 0, static_cast<std::int16_t> (value14) };
    }
};
} // namespace mf::dsp

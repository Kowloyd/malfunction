#pragma once
// Alokacija glasova: POLY, MONO (last-note priority + legato) i UNISON (N glasova po noti).
// Čista logika bez audio obrade → potpuno testabilna. Bez alokacije memorije.

#include <array>
#include <cstdint>
#include <span>

namespace mf::dsp
{
enum class VoiceMode : int { Poly = 0, Mono = 1, Unison = 2 };

struct VoiceCommand
{
    enum class Type : std::uint8_t { Start, Retarget, Release };

    Type type = Type::Start;
    int voice = 0;
    int note = 60;
    float velocity = 1.0f;
    int unisonIndex = 0;
    int unisonCount = 1;
};

class VoiceAllocator
{
public:
    static constexpr int kMaxVoices = 32;
    static constexpr int kMaxUnison = 8;
    static constexpr int kMaxCommands = 64;   // dovoljno za najgori slučaj jednog poziva

    /** Vraća true ako se konfiguracija promijenila (pozivalac tada resetuje glasove). */
    bool configure (VoiceMode mode, int maxVoices, int unison) noexcept;

    int noteOn (int note, float velocity, std::span<VoiceCommand> out) noexcept;
    int noteOff (int note, std::span<VoiceCommand> out) noexcept;
    int setSustain (bool down, std::span<VoiceCommand> out) noexcept;
    int allNotesOff (std::span<VoiceCommand> out) noexcept;

    void setLegato (bool on) noexcept { legato = on; }
    /** false = kad su svi glasovi zauzeti, nova nota se ignoriše (voice.steal). */
    void setStealing (bool on) noexcept { stealing = on; }

    /** Glas javlja da mu je envelope završio (tišina). */
    void voiceFinished (int voice) noexcept;

    void reset() noexcept;

    // --- upiti (testovi, metri) ---
    int activeVoiceCount() const noexcept;
    bool isVoiceActive (int v) const noexcept { return slots[static_cast<size_t> (v)].active; }
    int voiceNote (int v) const noexcept { return slots[static_cast<size_t> (v)].note; }
    VoiceMode getMode() const noexcept { return mode; }
    int getMaxVoices() const noexcept { return maxVoices; }
    int voicesPerNote() const noexcept { return mode == VoiceMode::Unison ? unison : 1; }

private:
    struct Slot
    {
        bool active = false;     // proizvodi zvuk (uklj. release)
        bool held = false;       // taster pritisnut
        bool sustained = false;  // pušten dok je sustain pedala dolje
        int note = -1;
        std::uint64_t age = 0;   // veći = noviji
    };

    int pickVoice (const bool* taken) const noexcept;
    int releaseSlot (int v, std::span<VoiceCommand> out, int n) noexcept;
    int monoNoteOn (int note, float velocity, std::span<VoiceCommand> out) noexcept;
    int monoNoteOff (int note, std::span<VoiceCommand> out) noexcept;

    std::array<Slot, kMaxVoices> slots {};
    std::array<int, 128> monoStack {};  // držane note u MONO modu, poslednja = aktivna
    std::array<float, 128> monoVel {};
    int monoCount = 0;

    VoiceMode mode = VoiceMode::Poly;
    int maxVoices = 16, unison = 1;
    bool sustainDown = false, legato = false, stealing = true;
    std::uint64_t counter = 0;
};
} // namespace mf::dsp

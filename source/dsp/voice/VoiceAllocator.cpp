#include "VoiceAllocator.h"

#include <algorithm>

namespace mf::dsp
{
namespace
{
    int push (std::span<VoiceCommand> out, int n, const VoiceCommand& c) noexcept
    {
        if (n < static_cast<int> (out.size()))
            out[static_cast<size_t> (n++)] = c;
        return n;
    }
} // namespace

bool VoiceAllocator::configure (VoiceMode newMode, int newMax, int newUnison) noexcept
{
    newMax = std::clamp (newMax, 1, kMaxVoices);
    newUnison = std::clamp (newUnison, 1, kMaxUnison);
    if (newMode == mode && newMax == maxVoices && newUnison == unison)
        return false;
    mode = newMode;
    maxVoices = newMax;
    unison = newUnison;
    reset();
    return true;
}

void VoiceAllocator::reset() noexcept
{
    slots = {};
    monoCount = 0;
    sustainDown = false;
}

int VoiceAllocator::activeVoiceCount() const noexcept
{
    return static_cast<int> (std::count_if (slots.begin(), slots.end(), [] (const Slot& s) { return s.active; }));
}

void VoiceAllocator::voiceFinished (int v) noexcept
{
    if (v < 0 || v >= kMaxVoices) return;
    auto& s = slots[static_cast<size_t> (v)];
    if (! s.held && ! s.sustained)   // držani glas (sustain nivo 0) ostaje rezervisan za noteOff
        s = {};
}

int VoiceAllocator::pickVoice (const bool* taken) const noexcept
{
    // 1) slobodan  2) najstariji u release-u  3) najstariji držani
    int best = -1;
    for (int pass = 0; pass < (stealing ? 3 : 1) && best < 0; ++pass)
    {
        std::uint64_t bestAge = ~std::uint64_t { 0 };
        for (int v = 0; v < maxVoices; ++v)
        {
            if (taken[v]) continue;
            const auto& s = slots[static_cast<size_t> (v)];
            const bool ok = pass == 0 ? ! s.active : pass == 1 ? (s.active && ! s.held) : true;
            if (! ok) continue;
            if (pass == 0) return v;
            if (s.age < bestAge) { bestAge = s.age; best = v; }
        }
    }
    return best;
}

int VoiceAllocator::noteOn (int note, float velocity, std::span<VoiceCommand> out) noexcept
{
    if (mode == VoiceMode::Mono)
        return monoNoteOn (note, velocity, out);

    const int per = voicesPerNote();
    int n = 0;
    bool taken[kMaxVoices] {};

    // ista nota već svira (npr. u release-u ili sustain-u) → retrigger tih glasova
    int reuse[kMaxUnison] {}, nReuse = 0;
    for (int v = 0; v < maxVoices && nReuse < per; ++v)
        if (slots[static_cast<size_t> (v)].active && slots[static_cast<size_t> (v)].note == note)
            reuse[nReuse++] = v;

    ++counter;
    for (int i = 0; i < per; ++i)
    {
        const int v = i < nReuse ? reuse[i] : pickVoice (taken);
        if (v < 0) break;
        taken[v] = true;
        slots[static_cast<size_t> (v)] = { true, true, false, note, counter };
        n = push (out, n, { VoiceCommand::Type::Start, v, note, velocity, i, per });
    }
    return n;
}

int VoiceAllocator::releaseSlot (int v, std::span<VoiceCommand> out, int n) noexcept
{
    auto& s = slots[static_cast<size_t> (v)];
    s.held = false;
    if (sustainDown) { s.sustained = true; return n; }
    s.sustained = false;
    return push (out, n, { VoiceCommand::Type::Release, v, s.note, 0.0f, 0, 1 });
}

int VoiceAllocator::noteOff (int note, std::span<VoiceCommand> out) noexcept
{
    if (mode == VoiceMode::Mono)
        return monoNoteOff (note, out);

    int n = 0;
    for (int v = 0; v < maxVoices; ++v)
    {
        const auto& s = slots[static_cast<size_t> (v)];
        if (s.active && s.held && s.note == note)
            n = releaseSlot (v, out, n);
    }
    return n;
}

int VoiceAllocator::setSustain (bool down, std::span<VoiceCommand> out) noexcept
{
    sustainDown = down;
    int n = 0;
    if (! down)
        for (int v = 0; v < kMaxVoices; ++v)
        {
            auto& s = slots[static_cast<size_t> (v)];
            if (s.active && s.sustained && ! s.held)
            {
                s.sustained = false;
                n = push (out, n, { VoiceCommand::Type::Release, v, s.note, 0.0f, 0, 1 });
            }
        }
    return n;
}

int VoiceAllocator::allNotesOff (std::span<VoiceCommand> out) noexcept
{
    int n = 0;
    monoCount = 0;
    sustainDown = false;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        auto& s = slots[static_cast<size_t> (v)];
        if (! s.active) continue;
        s.held = s.sustained = false;
        n = push (out, n, { VoiceCommand::Type::Release, v, s.note, 0.0f, 0, 1 });
    }
    return n;
}

// ---------------------------------------------------------------- MONO
int VoiceAllocator::monoNoteOn (int note, float velocity, std::span<VoiceCommand> out) noexcept
{
    const bool wasHolding = monoCount > 0;
    // ukloni duplikat pa stavi na vrh
    int w = 0;
    for (int i = 0; i < monoCount; ++i)
        if (monoStack[static_cast<size_t> (i)] != note) { monoStack[static_cast<size_t> (w)] = monoStack[static_cast<size_t> (i)]; monoVel[static_cast<size_t> (w)] = monoVel[static_cast<size_t> (i)]; ++w; }
    monoCount = std::min (w, 127);
    monoStack[static_cast<size_t> (monoCount)] = note;
    monoVel[static_cast<size_t> (monoCount)] = velocity;
    ++monoCount;

    ++counter;
    auto& s = slots[0];
    const bool glideOnly = legato && wasHolding && s.active;
    s = { true, true, false, note, counter };
    return push (out, 0, { glideOnly ? VoiceCommand::Type::Retarget : VoiceCommand::Type::Start, 0, note, velocity, 0, 1 });
}

int VoiceAllocator::monoNoteOff (int note, std::span<VoiceCommand> out) noexcept
{
    int idx = -1;
    for (int i = 0; i < monoCount; ++i)
        if (monoStack[static_cast<size_t> (i)] == note) idx = i;
    if (idx < 0) return 0;

    const bool wasTop = idx == monoCount - 1;
    for (int i = idx; i < monoCount - 1; ++i)
    {
        monoStack[static_cast<size_t> (i)] = monoStack[static_cast<size_t> (i + 1)];
        monoVel[static_cast<size_t> (i)] = monoVel[static_cast<size_t> (i + 1)];
    }
    --monoCount;
    if (! wasTop) return 0;

    auto& s = slots[0];
    if (monoCount > 0)
    {
        // vrati se na prethodno držanu notu
        const int prev = monoStack[static_cast<size_t> (monoCount - 1)];
        s.note = prev;
        s.held = true;
        return push (out, 0, { legato ? VoiceCommand::Type::Retarget : VoiceCommand::Type::Start, 0, prev,
                               monoVel[static_cast<size_t> (monoCount - 1)], 0, 1 });
    }
    return s.active ? releaseSlot (0, out, 0) : 0;
}
} // namespace mf::dsp

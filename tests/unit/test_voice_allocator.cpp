#include <catch2/catch_test_macros.hpp>

#include <array>
#include <set>

#include "dsp/voice/VoiceAllocator.h"

using namespace mf::dsp;
using Cmds = std::array<VoiceCommand, VoiceAllocator::kMaxCommands>;

TEST_CASE ("Poly: 32 note zauzimaju 32 različita glasa", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 32, 1);
    Cmds c;
    std::set<int> used;
    for (int k = 0; k < 32; ++k)
    {
        REQUIRE (a.noteOn (40 + k, 1.0f, c) == 1);
        REQUIRE (c[0].type == VoiceCommand::Type::Start);
        used.insert (c[0].voice);
    }
    REQUIRE (used.size() == 32);
    REQUIRE (a.activeVoiceCount() == 32);
}

TEST_CASE ("Poly: 33. nota krade najstariji glas", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 4, 1);
    Cmds c;
    int first = -1;
    for (int k = 0; k < 4; ++k) { a.noteOn (60 + k, 1.0f, c); if (k == 0) first = c[0].voice; }
    REQUIRE (a.noteOn (80, 1.0f, c) == 1);
    REQUIRE (c[0].voice == first);
    REQUIRE (a.voiceNote (first) == 80);
}

TEST_CASE ("Poly: krađa prvo bira glas u release-u", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 3, 1);
    Cmds c;
    a.noteOn (60, 1.0f, c);
    a.noteOn (62, 1.0f, c); const int released = c[0].voice;
    a.noteOn (64, 1.0f, c);
    a.noteOff (62, c);
    a.noteOn (70, 1.0f, c);
    REQUIRE (c[0].voice == released);
}

TEST_CASE ("Poly: maxVoices ograničava broj glasova", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 8, 1);
    Cmds c;
    for (int k = 0; k < 20; ++k) { a.noteOn (40 + k, 1.0f, c); REQUIRE (c[0].voice < 8); }
    REQUIRE (a.activeVoiceCount() == 8);
}

TEST_CASE ("NoteOff šalje Release samo za tu notu", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 16, 1);
    Cmds c;
    a.noteOn (60, 1.0f, c); const int v60 = c[0].voice;
    a.noteOn (64, 1.0f, c);
    REQUIRE (a.noteOff (60, c) == 1);
    REQUIRE (c[0].type == VoiceCommand::Type::Release);
    REQUIRE (c[0].voice == v60);
    REQUIRE (a.noteOff (61, c) == 0);
}

TEST_CASE ("Sustain pedala odlaže release do podizanja pedale", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 16, 1);
    Cmds c;
    a.setSustain (true, c);
    a.noteOn (60, 1.0f, c);
    a.noteOn (67, 1.0f, c);
    REQUIRE (a.noteOff (60, c) == 0);
    REQUIRE (a.noteOff (67, c) == 0);
    REQUIRE (a.setSustain (false, c) == 2);
    REQUIRE (c[0].type == VoiceCommand::Type::Release);
}

TEST_CASE ("Unison: N glasova po noti sa indeksima 0..N-1", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Unison, 32, 4);
    Cmds c;
    REQUIRE (a.noteOn (60, 1.0f, c) == 4);
    std::set<int> idx, vox;
    for (int i = 0; i < 4; ++i) { idx.insert (c[static_cast<size_t> (i)].unisonIndex); vox.insert (c[static_cast<size_t> (i)].voice); REQUIRE (c[static_cast<size_t> (i)].unisonCount == 4); }
    REQUIRE (idx == std::set<int> { 0, 1, 2, 3 });
    REQUIRE (vox.size() == 4);
    REQUIRE (a.noteOff (60, c) == 4);
}

TEST_CASE ("Unison 8 × 32 glasa = 4 note istovremeno", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Unison, 32, 8);
    Cmds c;
    for (int k = 0; k < 4; ++k) REQUIRE (a.noteOn (60 + k, 1.0f, c) == 8);
    REQUIRE (a.activeVoiceCount() == 32);
    a.noteOn (72, 1.0f, c);                  // peta nota krade 8 najstarijih
    REQUIRE (a.activeVoiceCount() == 32);
}

TEST_CASE ("Mono: last-note priority i povratak na držanu notu", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Mono, 16, 1);
    Cmds c;
    a.noteOn (60, 0.5f, c);
    REQUIRE (c[0].type == VoiceCommand::Type::Start);
    a.noteOn (64, 0.7f, c);
    REQUIRE (c[0].voice == 0);
    REQUIRE (c[0].note == 64);
    REQUIRE (a.noteOff (64, c) == 1);
    REQUIRE (c[0].note == 60);               // vraća se na 60
    REQUIRE (c[0].type == VoiceCommand::Type::Start);
    REQUIRE (a.noteOff (60, c) == 1);
    REQUIRE (c[0].type == VoiceCommand::Type::Release);
}

TEST_CASE ("Mono legato: druga nota ne retriggeruje envelope", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Mono, 16, 1);
    a.setLegato (true);
    Cmds c;
    a.noteOn (60, 1.0f, c);
    REQUIRE (c[0].type == VoiceCommand::Type::Start);
    a.noteOn (67, 1.0f, c);
    REQUIRE (c[0].type == VoiceCommand::Type::Retarget);
    a.noteOff (67, c);
    REQUIRE (c[0].type == VoiceCommand::Type::Retarget);
    REQUIRE (c[0].note == 60);
}

TEST_CASE ("Mono: puštanje note koja nije na vrhu ne mijenja ton", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Mono, 16, 1);
    Cmds c;
    a.noteOn (60, 1.0f, c);
    a.noteOn (64, 1.0f, c);
    REQUIRE (a.noteOff (60, c) == 0);
}

TEST_CASE ("All notes off oslobađa sve glasove", "[voice]")
{
    VoiceAllocator a;
    a.configure (VoiceMode::Poly, 16, 1);
    Cmds c;
    for (int k = 0; k < 10; ++k) a.noteOn (50 + k, 1.0f, c);
    REQUIRE (a.allNotesOff (c) == 10);
}

TEST_CASE ("Promjena konfiguracije resetuje stanje", "[voice]")
{
    VoiceAllocator a;
    REQUIRE_FALSE (a.configure (VoiceMode::Poly, 16, 1));   // default
    Cmds c;
    a.noteOn (60, 1.0f, c);
    REQUIRE (a.configure (VoiceMode::Mono, 16, 1));
    REQUIRE (a.activeVoiceCount() == 0);
}

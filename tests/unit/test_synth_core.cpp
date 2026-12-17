#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <vector>

#include "dsp/synth/SynthCore.h"

using namespace mf::dsp;

namespace
{
struct Render
{
    std::vector<float> L, R;
};

/** Renderuje "scenarij" (note na zadatim apsolutnim odbircima) u blokovima zadate veličine. */
Render run (double sr, int blockSize, int totalSamples, const std::vector<MidiEvent>& absEvents, SynthParams p = {})
{
    SynthCore core;
    core.prepare (sr, blockSize);
    core.setParams (p);
    Render out { std::vector<float> (static_cast<size_t> (totalSamples)), std::vector<float> (static_cast<size_t> (totalSamples)) };
    std::vector<MidiEvent> block;
    size_t ei = 0;
    for (int pos = 0; pos < totalSamples; pos += blockSize)
    {
        const int n = std::min (blockSize, totalSamples - pos);
        block.clear();
        while (ei < absEvents.size() && absEvents[ei].sampleOffset < pos + n)
        {
            auto e = absEvents[ei++];
            e.sampleOffset -= pos;
            block.push_back (e);
        }
        core.setParams (p);
        core.render (out.L.data() + pos, out.R.data() + pos, n, block);
    }
    return out;
}
} // namespace

TEST_CASE ("SynthCore: tišina bez nota", "[core]")
{
    const auto r = run (48000.0, 256, 48000, {});
    for (float s : r.L) REQUIRE (s == 0.0f);
}

TEST_CASE ("SynthCore: nota počinje tačno na zadatom odbirku", "[core]")
{
    const int at = GENERATE (0, 1, 100, 255, 256, 1000);
    const auto r = run (48000.0, 256, 4096, { MidiEvent::noteOn (at, 60, 100) });
    int first = -1;
    for (int i = 0; i < 4096; ++i) if (r.L[static_cast<size_t> (i)] != 0.0f) { first = i; break; }
    REQUIRE (first >= at);
    REQUIRE (first <= at + 1);   // prvi odbirak attack rampe može biti tačno 0 za saw u fazi 0
}

TEST_CASE ("SynthCore: izlaz je ograničen i bez NaN pri 32 glasa", "[core]")
{
    SynthParams p;
    p.maxVoices = 32;
    p.oscLevel = 1.0f;
    std::vector<MidiEvent> ev;
    for (int k = 0; k < 32; ++k) ev.push_back (MidiEvent::noteOn (k * 10, 36 + k * 2, 127));
    const auto r = run (48000.0, 512, 48000, ev, p);
    float peak = 0.0f;
    for (size_t i = 0; i < r.L.size(); ++i)
    {
        REQUIRE (std::isfinite (r.L[i]));
        peak = std::max ({ peak, std::fabs (r.L[i]), std::fabs (r.R[i]) });
    }
    INFO ("peak " << peak);
    REQUIRE (peak > 0.05f);
    REQUIRE (peak < 8.0f);   // bez master limitera u fazi 1; faza 2+ dodaje safety limiter
}

TEST_CASE ("SynthCore: nota utihne nakon release-a i glas se oslobađa", "[core]")
{
    SynthParams p;
    p.releaseMs = 50.0f;
    SynthCore core;
    core.prepare (48000.0, 512);
    core.setParams (p);
    std::vector<float> L (48000), R (48000);
    const MidiEvent on[] = { MidiEvent::noteOn (0, 60, 100) };
    core.render (L.data(), R.data(), 4800, on);
    REQUIRE (core.activeVoiceCount() == 1);
    const MidiEvent off[] = { MidiEvent::noteOff (0, 60) };
    core.render (L.data(), R.data(), 4800, off);   // 100 ms > 50 ms release
    REQUIRE (core.activeVoiceCount() == 0);
    core.render (L.data(), R.data(), 512, {});
    for (int i = 0; i < 512; ++i) REQUIRE (L[static_cast<size_t> (i)] == 0.0f);
}

TEST_CASE ("SynthCore: rezultat ne zavisi od veličine bloka (determinizam)", "[core][determinism]")
{
    const double sr = GENERATE (44100.0, 48000.0, 96000.0);
    SynthParams p;
    p.mode = VoiceMode::Unison;
    p.unison = 4;
    p.glideMs = 30.0f;
    const int total = static_cast<int> (sr);   // 1 s
    std::vector<MidiEvent> ev = {
        MidiEvent::noteOn (17, 48, 90), MidiEvent::noteOn (5000, 55, 110),
        MidiEvent::pitchBend (9000, 4096), MidiEvent::noteOff (20000, 48), MidiEvent::cc (25000, 64, 127),
        MidiEvent::noteOff (26000, 55), MidiEvent::cc (40000, 64, 0),
    };
    const auto ref = run (sr, 64, total, ev, p);
    for (int bs : { 1, 37, 128, 512, 1024 })
    {
        const auto r = run (sr, bs, total, ev, p);
        INFO ("block " << bs << " sr " << sr);
        REQUIRE (r.L == ref.L);
        REQUIRE (r.R == ref.R);
    }
}

TEST_CASE ("SynthCore: pitch bend mijenja visinu za zadati opseg", "[core]")
{
    SynthParams p;
    p.wave = Wave::Sine;
    p.pitchBendRange = 12;
    p.attackMs = 0.1f;
    p.sustain = 1.0f;
    const int sr = 48000;
    const auto r = run (sr, 512, sr * 2, { MidiEvent::pitchBend (0, 8191), MidiEvent::noteOn (0, 57, 127) }, p);   // A3 + ~12 st ≈ 440 Hz
    int crossings = 0;
    for (size_t i = static_cast<size_t> (sr) + 1; i < r.L.size(); ++i)
        if (r.L[i - 1] < 0.0f && r.L[i] >= 0.0f) ++crossings;
    INFO ("crossings in 1 s: " << crossings);
    REQUIRE (std::abs (crossings - 440) <= 1);
}

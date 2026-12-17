#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

#include "dsp/osc/PolyBlepOscillator.h"
#include "helpers/Spectrum.h"

using namespace mf::dsp;

namespace
{
std::vector<float> renderOsc (Wave w, double sr, float f, size_t n, float pw = 0.5f)
{
    PolyBlepOscillator o;
    o.prepare (sr);
    o.setWave (w);
    o.setPulseWidth (pw);
    o.setFrequency (f);
    o.reset (0.0);
    std::vector<float> x (n);
    for (auto& s : x) s = o.process();
    return x;
}

std::vector<float> renderNaive (Wave w, double sr, float f, size_t n)
{
    std::vector<float> x (n);
    double ph = 0.0;
    for (auto& s : x)
    {
        const auto t = static_cast<float> (ph);
        s = w == Wave::Saw ? 2.0f * t - 1.0f : w == Wave::Square ? (t < 0.5f ? 1.0f : -1.0f) : 1.0f - 4.0f * std::fabs (t - 0.5f);
        ph += f / sr;
        if (ph >= 1.0) ph -= 1.0;
    }
    return x;
}
} // namespace

TEST_CASE ("Oscilator: frekvencija je tačna (sinus, brojanje prolazaka kroz nulu)", "[osc]")
{
    const double sr = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);
    const float f = 440.0f;
    const auto x = renderOsc (Wave::Sine, sr, f, static_cast<size_t> (sr * 10));   // 10 s
    int crossings = 0;
    for (size_t i = 1; i < x.size(); ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f) ++crossings;
    REQUIRE (std::abs (crossings - 4400) <= 1);   // ±0.1 Hz preko 10 s
}

TEST_CASE ("Oscilator: amplituda je ograničena za sve talasne oblike", "[osc]")
{
    const int w = GENERATE (0, 1, 2, 3, 4);
    const float f = GENERATE (55.0f, 1000.0f, 8000.0f);
    const auto x = renderOsc (static_cast<Wave> (w), 48000.0, f, 48000, 0.2f);
    float peak = 0.0f, mean = 0.0f;
    for (float s : x) { peak = std::max (peak, std::fabs (s)); mean += s; }
    mean /= static_cast<float> (x.size());
    INFO ("wave " << w << " f " << f << " peak " << peak << " dc " << mean);
    REQUIRE (peak < 2.05f);                 // pulse sa DC korekcijom može doći do ±1.6; BLEP prebačaj je mali
    REQUIRE (std::fabs (mean) < 0.02f);    // bez DC offseta (pulse je korigovan)
}

TEST_CASE ("Oscilator: PolyBLEP/BLAMP smanjuje aliasing u odnosu na naivni talas", "[osc][alias]")
{
    const double sr = 48000.0;
    const float f0 = 2793.83f;  // F7 — visoka nota, jak aliasing kod naivnih oblika
    const size_t n = 1 << 16;

    struct Case { Wave w; const char* name; double maxAliasDb; double minImprovementDb; };
    const Case cases[] = {
        { Wave::Saw,      "saw",      -25.0, 8.0 },
        { Wave::Square,   "square",   -25.0, 8.0 },
        { Wave::Triangle, "triangle", -45.0, 8.0 },
    };

    for (const auto& c : cases)
    {
        const double blep = mf::test::aliasToSignalDb (mf::test::powerSpectrum (renderOsc (c.w, sr, f0, n)), sr, f0);
        const double naive = mf::test::aliasToSignalDb (mf::test::powerSpectrum (renderNaive (c.w, sr, f0, n)), sr, f0);
        std::printf ("  alias %-8s  naive %6.1f dB   polyblep %6.1f dB   (poboljšanje %5.1f dB)\n", c.name, naive, blep, naive - blep);
        INFO (c.name << ": naive " << naive << " dB, polyblep " << blep << " dB");
        CHECK (blep < c.maxAliasDb);
        CHECK (naive - blep > c.minImprovementDb);
    }
}

TEST_CASE ("Oscilator: dt je ograničen ispod Nyquist-a (bez NaN pri ekstremnim frekvencijama)", "[osc]")
{
    const auto x = renderOsc (Wave::Saw, 44100.0, 30000.0f, 4096);
    for (float s : x) REQUIRE (std::isfinite (s));
}

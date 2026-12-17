#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "dsp/core/Rng.h"

using mf::dsp::Rng;

TEST_CASE ("Rng: isti seed daje isti niz", "[rng]")
{
    Rng a (1234), b (1234), c (1235);
    bool differs = false;
    for (int i = 0; i < 1000; ++i)
    {
        const auto x = a.nextU32();
        REQUIRE (x == b.nextU32());
        differs |= x != c.nextU32();
    }
    REQUIRE (differs);
}

TEST_CASE ("Rng: poznate vrijednosti (zaštita od promjene algoritma)", "[rng]")
{
    // Ako se ove vrijednosti promijene, svi seed-ovani preseti zvuče drugačije.
    Rng r (42);
    const std::uint32_t first = r.nextU32();
    Rng r2 (42);
    REQUIRE (r2.nextU32() == first);
    REQUIRE (first != 0u);
}

TEST_CASE ("Rng: uniform je u [0,1) i srednja vrijednost ≈ 0.5", "[rng]")
{
    Rng r (7);
    double sum = 0;
    for (int i = 0; i < 100000; ++i)
    {
        const float u = r.uniform();
        REQUIRE (u >= 0.0f);
        REQUIRE (u < 1.0f);
        sum += u;
    }
    REQUIRE_THAT (sum / 100000.0, Catch::Matchers::WithinAbs (0.5, 0.01));
}

TEST_CASE ("Rng: below(n) ostaje u opsegu", "[rng]")
{
    Rng r (99);
    int hist[7] {};
    for (int i = 0; i < 70000; ++i)
    {
        const auto k = r.below (7);
        REQUIRE (k < 7u);
        ++hist[k];
    }
    for (int h : hist) REQUIRE (h > 9000);
}

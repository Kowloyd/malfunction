#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "dsp/env/Adsr.h"

using mf::dsp::Adsr;

TEST_CASE ("ADSR: attack dostiže 1.0 za zadato vrijeme", "[adsr]")
{
    Adsr e;
    e.prepare (48000.0);
    e.setParameters (10.0f, 100.0f, 0.5f, 100.0f);
    e.noteOn();
    int n = 0;
    while (e.getStage() == Adsr::Stage::Attack && n < 100000) { e.process(); ++n; }
    REQUIRE (std::abs (n - 480) <= 1);
}

TEST_CASE ("ADSR: decay prilazi sustain nivou i ostaje na njemu", "[adsr]")
{
    Adsr e;
    e.prepare (48000.0);
    e.setParameters (1.0f, 50.0f, 0.3f, 100.0f);
    e.noteOn();
    for (int i = 0; i < 48000; ++i) e.process();
    REQUIRE (e.getStage() == Adsr::Stage::Sustain);
    REQUIRE_THAT (e.getLevel(), Catch::Matchers::WithinAbs (0.3, 1e-6));
}

TEST_CASE ("ADSR: release završava u tišini i prelazi u Idle", "[adsr]")
{
    Adsr e;
    e.prepare (48000.0);
    e.setParameters (1.0f, 10.0f, 0.8f, 200.0f);
    e.noteOn();
    for (int i = 0; i < 4800; ++i) e.process();
    e.noteOff();
    int n = 0;
    float prev = e.getLevel();
    while (e.isActive() && n < 200000)
    {
        const float y = e.process();
        REQUIRE (y <= prev + 1e-7f);   // monotono opada
        prev = y;
        ++n;
    }
    REQUIRE_FALSE (e.isActive());
    // 200 ms do −80 dB, počinje od 0.8 → nešto kraće od 9600 odbiraka
    REQUIRE (n <= 9600 + 1);
    REQUIRE (n > 8000);
}

TEST_CASE ("ADSR: retrigger tokom release-a kreće od trenutnog nivoa (bez skoka)", "[adsr]")
{
    Adsr e;
    e.prepare (48000.0);
    e.setParameters (5.0f, 50.0f, 0.6f, 300.0f);
    e.noteOn();
    for (int i = 0; i < 4800; ++i) e.process();
    e.noteOff();
    for (int i = 0; i < 2000; ++i) e.process();
    const float before = e.getLevel();
    e.noteOn();
    const float after = e.process();
    REQUIRE (after >= before);
    REQUIRE (after - before < 0.01f);
}

// Testovi kompletnog MALFUNCTION engine-a: tišina, tajming, granice, determinizam, stabilnost.
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <vector>

#include "dsp/MalfunctionEngine.h"
#include "dsp/presets/FactoryBank.h"

using namespace mf::dsp;

namespace
{
struct Render
{
    std::vector<float> L, R;
    float peak() const
    {
        float p = 0;
        for (size_t i = 0; i < L.size(); ++i) p = std::max ({ p, std::abs (L[i]), std::abs (R[i]) });
        return p;
    }
    bool finite() const
    {
        for (size_t i = 0; i < L.size(); ++i)
            if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) return false;
        return true;
    }
    double rms (size_t from, size_t to) const
    {
        double s = 0;
        for (size_t i = from; i < to && i < L.size(); ++i) s += double (L[i]) * L[i] + double (R[i]) * R[i];
        return std::sqrt (s / double (std::max<size_t> (1, 2 * (to - from))));
    }
};

using Setup = void (*) (MalfunctionEngine&);

/** Renderuje `seconds` sa nota-on na 0 (opciono) i nota-off na noteOffAt. */
Render render (MalfunctionEngine& e, double seconds, int block, bool note, double noteOffAt = 1e9, Transport tr = {}, int noteNum = 60)
{
    const int total = int (seconds * e.sampleRate());
    Render r;
    r.L.resize (size_t (total));
    r.R.resize (size_t (total));
    const int offAt = int (noteOffAt * e.sampleRate());
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        std::array<MidiEvent, 2> ev {};
        size_t ne = 0;
        if (note && pos == 0) ev[ne++] = MidiEvent::noteOn (0, noteNum, 100);
        if (note && offAt >= pos && offAt < pos + n) ev[ne++] = MidiEvent::noteOff (offAt - pos, noteNum);
        if (tr.hostPlaying) tr.ppq = (pos / e.sampleRate()) * tr.bpm / 60.0;
        e.process (r.L.data() + pos, r.R.data() + pos, n, std::span<const MidiEvent> (ev.data(), ne), tr, true);
    }
    return r;
}

void make (MalfunctionEngine& e, double sr = 48000.0, int maxBlock = 512)
{
    e.prepare (sr, maxBlock);
    e.params().resetToDefaults();
    e.params().base[pi::out_dither] = 0;   // determinizam poređenja
    e.reset();
}
} // namespace

TEST_CASE ("engine: tišina bez nota", "[engine]")
{
    MalfunctionEngine e;
    make (e);
    e.params().base[pi::seq_run] = 0;
    auto r = render (e, 1.0, 256, false);
    REQUIRE (r.finite());
    CHECK (r.peak() < 1e-3f);
}

TEST_CASE ("engine: nota proizvodi zvuk i staje nakon releasea", "[engine]")
{
    MalfunctionEngine e;
    make (e);
    e.params().base[pi::seq_run] = 0;
    e.params().base[pi::amp_r] = 100;
    e.params().base[pi::mfx_rev_on] = 0;
    e.params().base[pi::mfx_dly_on] = 0;
    auto r = render (e, 2.5, 256, true, 0.5);
    REQUIRE (r.finite());
    CHECK (r.rms (2400, 24000) > 1e-3);
    CHECK (r.peak() <= 1.0f);
    CHECK (r.rms (int (2.2 * 48000), int (2.5 * 48000)) < 2e-3);
}

TEST_CASE ("engine: izlaz je nezavisan od veličine bloka", "[engine][determinism]")
{
    const int blk = GENERATE (32, 64, 100, 512);
    MalfunctionEngine a, b;
    make (a);
    make (b);
    for (auto* e : { &a, &b })
    {
        e->params().base[pi::seq_run] = 0;
        e->params().base[pi::mix_e2] = -6;
        e->params().base[pi::mix_e3] = -6;
    }
    auto ra = render (a, 0.6, 256, true, 0.3);
    auto rb = render (b, 0.6, blk, true, 0.3);
    double maxDiff = 0;
    for (size_t i = 0; i < ra.L.size(); ++i) maxDiff = std::max (maxDiff, double (std::abs (ra.L[i] - rb.L[i])));
    CHECK (maxDiff < 1e-4);
}

TEST_CASE ("engine: tajming note je tačan na odbirak", "[engine][timing]")
{
    MalfunctionEngine e;
    make (e);
    e.params().base[pi::seq_run] = 0;
    e.params().base[pi::amp_a] = 0.1f;
    e.params().base[pi::mix_e2] = -48;
    e.params().base[pi::mix_e3] = -48;
    e.params().base[pi::mix_e4] = -48;
    e.params().base[pi::mfx_rev_on] = 0;
    e.params().base[pi::mfx_dly_on] = 0;
    std::vector<float> L (1024), R (1024);
    const MidiEvent ev[] = { MidiEvent::noteOn (300, 60, 127) };
    e.process (L.data(), R.data(), 1024, ev, Transport {}, true);
    float before = 0;
    for (int i = 0; i < 300; ++i) before = std::max (before, std::abs (L[size_t (i)]));
    float after = 0;
    for (int i = 300; i < 400; ++i) after = std::max (after, std::abs (L[size_t (i)]));
    CHECK (before < 1e-4f);
    CHECK (after > 1e-3f);
}

TEST_CASE ("engine: feedback na maksimumu ostaje ograničen 60 s", "[engine][safety]")
{
    MalfunctionEngine e;
    make (e, 48000.0, 512);
    auto& b = e.params().base;
    b[pi::seq_run] = 0;
    b[pi::mix_e4] = 6;
    b[pi::e4_amount] = 1;
    b[pi::e4_reso] = 1;
    b[pi::e4_sat] = 1;
    b[pi::e4_instab] = 1;
    b[pi::macro_feedback] = 1;
    b[pi::macro_chaos] = 1;
    b[pi::macro_destruction] = 1;
    for (int i = pi::fb_0_0; i <= pi::fb_3_3; ++i) b[size_t (i)] = pi::meta[i].max;
    auto r = render (e, 60.0, 512, true);
    REQUIRE (r.finite());
    CHECK (r.peak() <= 1.0f);
}

TEST_CASE ("engine: ekstremni parametri ne daju NaN ni klip", "[engine][safety]")
{
    const std::uint32_t seed = GENERATE (1u, 2u, 3u, 4u, 5u, 6u);
    MalfunctionEngine e;
    make (e);
    mf::dsp::Rng rng (seed);
    auto& b = e.params().base;
    for (int i = 0; i < pi::kCount; ++i)
    {
        const auto& m = pi::meta[i];
        const float u = rng.uniform();
        b[size_t (i)] = u < 0.3f ? m.min : (u > 0.7f ? m.max : m.min + rng.uniform() * (m.max - m.min));
    }
    b[pi::out_limit] = 1;
    b[pi::master_level] = 0;
    b[pi::perf_profile] = 0;   // ECO — da test bude brz
    auto r = render (e, 3.0, 512, true, 2.0, Transport { true, 0.0, 128.0 });
    REQUIRE (r.finite());
    CHECK (r.peak() <= 1.0f);
}

TEST_CASE ("engine: sekvencer pokreće bubnjeve deterministički", "[engine][seq]")
{
    auto run = [] {
        MalfunctionEngine e;
        make (e);
        Pattern p;
        PatternGenerator::Settings s;
        s.seed = 77;
        s.density = 0.7f;
        PatternGenerator::generate (p, s);
        e.setPattern (p);
        e.params().base[pi::seq_run] = 1;
        return render (e, 2.0, 333, false, 1e9, Transport { true, 0.0, 120.0 });
    };
    auto a = run(), b = run();
    REQUIRE (a.finite());
    CHECK (a.rms (0, a.L.size()) > 1e-3);
    CHECK (a.L == b.L);
}

TEST_CASE ("sekvencer: korak 16-tine pada na tačan odbirak", "[seq][timing]")
{
    Sequencer s;
    s.prepare (48000.0);
    s.reset();
    Pattern p {};
    p.lanes[0][0].on = true;
    p.lanes[0][0].prob = 1.0f;
    p.lanes[0][0].vel = 1.0f;
    p.lanes[0][4].on = true;
    p.lanes[0][4].prob = 1.0f;
    p.lanes[0][4].vel = 1.0f;
    s.setPattern (p);
    ParamFrame f;
    f.base[pi::seq_run] = 1;
    f.base[pi::seq_swing] = 0;
    f.base[pi::seq_human] = 0;
    std::array<Sequencer::Hit, Sequencer::kMaxHits> hits {};
    // 120 BPM: četvrtina = 24000 odbiraka; korak 4 (16-tina) = četvrtina
    std::vector<int> at;
    for (int pos = 0; pos < 48000; pos += 500)
    {
        Transport tr { true, pos / 48000.0 * 2.0, 120.0 };
        const int n = s.process (f, tr, 500, hits.data());
        for (int i = 0; i < n; ++i)
            if (hits[size_t (i)].lane == 0) at.push_back (pos + hits[size_t (i)].offset);
    }
    REQUIRE (at.size() >= 2);
    CHECK (at[0] == 0);
    CHECK (std::abs (at[1] - 24000) <= 1);
}

TEST_CASE ("generator: isti seed → isti pattern", "[seq]")
{
    Pattern a, b, c;
    PatternGenerator::Settings s;
    s.seed = 1234;
    PatternGenerator::generate (a, s);
    PatternGenerator::generate (b, s);
    s.seed = 1235;
    PatternGenerator::generate (c, s);
    auto same = [] (const Pattern& x, const Pattern& y) {
        for (int l = 0; l < Pattern::kLanes; ++l)
            for (int st = 0; st < Pattern::kSteps; ++st)
                if (x.lanes[size_t (l)][size_t (st)].on != y.lanes[size_t (l)][size_t (st)].on) return false;
        return true;
    };
    CHECK (same (a, b));
    CHECK_FALSE (same (a, c));
}

TEST_CASE ("fabrička banka: 1000 preseta, deterministično, ispravni", "[presets]")
{
    CHECK (FactoryBank::make (17).name == FactoryBank::make (17).name);
    CHECK (FactoryBank::make (17).values == FactoryBank::make (17).values);
    int counts[FactoryBank::kCategories] {};
    for (int i = 0; i < FactoryBank::kCount; ++i) counts[FactoryBank::categoryOf (i)]++;
    CHECK (counts[0] == 100);
    CHECK (counts[9] == 150);
    for (int i = 0; i < FactoryBank::kCount; i += 37)
    {
        const auto p = FactoryBank::make (i);
        for (int k = 0; k < pi::kCount; ++k)
        {
            INFO ("preset " << i << " param " << k);
            CHECK (p.values[size_t (k)] >= pi::meta[k].min - 1e-4f);
            CHECK (p.values[size_t (k)] <= pi::meta[k].max + 1e-4f);
        }
    }
}

TEST_CASE ("fabrička banka: uzorak preseta zvuči i ne klipuje", "[presets][engine]")
{
    const int idx = GENERATE (0, 150, 290, 330, 420, 520, 620, 700, 830, 900);
    const auto p = FactoryBank::make (idx);
    MalfunctionEngine e;
    make (e);
    e.params().base = p.values;
    e.params().base[pi::out_dither] = 0;
    if (p.hasPattern) e.setPattern (p.pattern);
    e.reset();
    auto r = render (e, 2.0, 512, true, 1.2, Transport { true, 0.0, 120.0 }, 48);
    INFO (p.name);
    REQUIRE (r.finite());
    CHECK (r.peak() <= 1.0f);
    CHECK (r.rms (0, r.L.size()) > 1e-4);
}

TEST_CASE ("FX: CHESTITKA! i PROSTOR? adapteri daju konačan izlaz", "[fx]")
{
    for (auto make : { &makeChestitka, &makeProstor })
    {
        auto fx = make();
        fx->prepare (48000.0, 512);
        fx->reset();
        float p[12];
        for (float& v : p) v = 0.6f;
        fx->setParams (p, 0.7f);
        std::vector<float> L (512), R (512);
        float peak = 0;
        bool ok = true;
        for (int b = 0; b < 200; ++b)
        {
            for (int i = 0; i < 512; ++i) L[size_t (i)] = R[size_t (i)] = (b < 20) ? 0.5f * std::sin (float (b * 512 + i) * 0.05f) : 0.0f;
            fx->process (L.data(), R.data(), 512);
            for (int i = 0; i < 512; ++i)
            {
                ok = ok && std::isfinite (L[size_t (i)]) && std::isfinite (R[size_t (i)]);
                peak = std::max (peak, std::abs (L[size_t (i)]));
            }
        }
        INFO (fx->name());
        CHECK (ok);
        CHECK (peak > 1e-4f);
        CHECK (peak < 4.0f);
    }
}

#include "dsp/rhythm/PatternCodec.h"

TEST_CASE ("pattern codec: encode → decode je identitet (na 3 decimale)", "[seq]")
{
    Pattern a, b;
    PatternGenerator::Settings s;
    s.seed = 99;
    s.length = 64;
    PatternGenerator::generate (a, s);
    REQUIRE (codec::decode (codec::encode (a), b));
    for (int l = 0; l < Pattern::kLanes; ++l)
        for (int st = 0; st < Pattern::kSteps; ++st)
        {
            const auto& x = a.lanes[size_t (l)][size_t (st)];
            const auto& y = b.lanes[size_t (l)][size_t (st)];
            CHECK (x.on == y.on);
            if (x.on)
            {
                CHECK (x.accent == y.accent);
                CHECK (std::abs (x.vel - y.vel) < 1e-3f);
                CHECK (std::abs (x.ratchet - y.ratchet) < 1e-3f);
            }
        }
    Pattern c;
    CHECK_FALSE (codec::decode ("1,0,abc", c));
}

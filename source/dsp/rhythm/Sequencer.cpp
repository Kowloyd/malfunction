#include "Sequencer.h"

#include <cmath>

namespace mf::dsp
{
namespace
{
    float hash01 (std::uint32_t a, std::uint32_t b, std::uint32_t c) noexcept
    {
        std::uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 1u) * 0xC2B2AE3Du;
        h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
        return static_cast<float> (h >> 8) * (1.0f / 16777216.0f);
    }
    constexpr int kPolyLen[8] = { 0, 1, 3, 4, 5, 7, 9, 11 };   // polimetar: traka L je kraća za ovoliko koraka
} // namespace

// ------------------------------------------------------------------ generator
void PatternGenerator::generate (Pattern& pat, const Settings& s) noexcept
{
    static constexpr int base[8][16] = {
        { 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1 },
        { 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1 }, { 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0 }, { 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 },
        { 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0 }, { 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0 } };
    static constexpr int polyPeriod[8] = { 16, 12, 10, 7, 9, 5, 11, 13 };
    static constexpr int irregPeriod[8] = { 16, 15, 13, 11, 14, 9, 7, 12 };
    Rng r (s.seed);
    const int n = clamp (s.length, 1, Pattern::kSteps);
    for (int l = 0; l < Pattern::kLanes; ++l)
    {
        const int period = s.style == 5 ? polyPeriod[l] : s.style == 3 ? irregPeriod[l] : 16;
        std::array<bool, 16> motif {};
        for (int i = 0; i < period; ++i)
        {
            const bool b = base[l][i % 16] != 0;
            const float p = b ? 0.75f + s.density * 0.25f : s.density * (0.08f + s.complexity * 0.35f);
            const float pp = s.style == 4 ? p * 0.4f : s.style == 1 ? p * (1.0f + s.randomness) : s.style == 7 ? s.density * 0.45f : p;
            motif[static_cast<size_t> (i)] = r.uniform() < pp;
        }
        const int pulses = std::max (1, static_cast<int> (std::lround (s.density * static_cast<float> (period) * 0.5f)) - l / 3);
        for (int i = 0; i < Pattern::kSteps; ++i)
        {
            auto& st = pat.lanes[static_cast<size_t> (l)][static_cast<size_t> (i)];
            if (i >= n) { st = {}; continue; }
            const bool varied = r.uniform() < (1.0f - s.repeat) * 0.4f;
            bool on = varied ? r.uniform() < s.density * 0.4f : motif[static_cast<size_t> (i % period)];
            if (s.style == 6) on = (i % period) * pulses / period != ((i % period) + period - 1) * pulses / period || (i % period) == 0;   // Euclid
            st.on = on;
            st.vel = 0.55f + r.uniform() * 0.45f * (1.0f - s.repeat * 0.5f);
            st.accent = on && r.uniform() < s.complexity * 0.25f;
            st.prob = 1.0f - r.uniform() * s.randomness * 0.6f * (1.0f - s.probability * 0.5f);
            st.ratchet = (s.style == 1 || s.style == 8) && r.uniform() < s.complexity * 0.5f ? std::round (r.uniform() * 3.0f) / 3.0f : 0.0f;
            st.pitch = 0.5f + (r.uniform() - 0.5f) * s.instability;
            st.mod = r.uniform() * s.randomness;
        }
    }
}

void PatternGenerator::mutate (Pattern& pat, int length, float amount, std::uint32_t seedIn) noexcept
{
    Rng r (seedIn);
    for (auto& lane : pat.lanes)
        for (int i = 0; i < std::min (length, Pattern::kSteps); ++i)
            if (r.uniform() < amount) lane[static_cast<size_t> (i)].on = ! lane[static_cast<size_t> (i)].on;
}

// ------------------------------------------------------------------ sekvencer
void Sequencer::reset() noexcept
{
    internalPpq = startPpq = 0.0;
    running = trigGate = trigLatch = oneShot = wasRunning = false;
    lastFired.fill (-1);
    ratchetDone.fill (0);
    lastStep = -1;
}

void Sequencer::triggerOn() noexcept { pendingOn = true; }
void Sequencer::triggerOff() noexcept { pendingOff = true; }

float Sequencer::stepDelay (long long g, int lane, float swing, float human) const noexcept
{
    float d = (g & 1) ? swing : 0.0f;
    if (human > 0.0f) d += hash01 (seed, static_cast<std::uint32_t> (g), static_cast<std::uint32_t> (lane + 100)) * human * 0.15f;
    return clamp (d, 0.0f, 0.45f);
}

int Sequencer::process (const ParamFrame& f, const Transport& tr, int n, Hit* out) noexcept
{
    static constexpr int lengths[3] = { 16, 32, 64 };
    static constexpr double spqTable[4] = { 2.0, 4.0, 8.0, 6.0 };   // 1/8, 1/16, 1/32, 1/16T
    const int len = lengths[clamp (f.choice (pi::seq_length), 0, 2)];
    const double spq = spqTable[clamp (f.choice (pi::seq_res), 0, 3)];
    const float swing = f.get (pi::seq_swing) * 0.33f, human = f.get (pi::seq_human);
    const bool poly = f.on (pi::seq_poly);
    const int mode = f.choice (pi::trig_mode);
    seed = static_cast<std::uint32_t> (f.raw (pi::gen_seed)) + 1u;
    const double inc = tr.bpm / 60.0 / sr;
    const double blockBeat = tr.hostPlaying ? tr.ppq : internalPpq;

    // one-note trigger
    if (pendingOn)
    {
        pendingOn = false;
        if (mode == 0) trigGate = true;
        else if (mode == 1) trigLatch = ! trigLatch;
        else oneShot = true;
        if (f.on (pi::trig_quant))
        {
            startPpq = std::floor (blockBeat * spq) / spq;
            lastFired.fill (-1);
        }
        if (mode == 2) oneShotEnd = static_cast<long long> (std::floor ((blockBeat - startPpq) * spq)) + len;
    }
    if (pendingOff) { pendingOff = false; if (mode == 0) trigGate = false; }

    running = f.on (pi::seq_run) || trigGate || trigLatch || oneShot;
    if (! running) { wasRunning = false; lastStep = -1; return 0; }
    if (! wasRunning)
    {
        wasRunning = true;
        if (! tr.hostPlaying) { internalPpq = 0.0; startPpq = 0.0; }
        lastFired.fill (-1);
    }

    static constexpr pi::Id mute[8] = { pi::seq_mute_0, pi::seq_mute_1, pi::seq_mute_2, pi::seq_mute_3, pi::seq_mute_4, pi::seq_mute_5, pi::seq_mute_6, pi::seq_mute_7 };
    int nh = 0;
    for (int i = 0; i < n; ++i)
    {
        const double beat = (tr.hostPlaying ? tr.ppq : internalPpq) + i * inc;
        const double pos = (beat - startPpq) * spq;
        if (pos < 0.0) continue;
        const long long g = static_cast<long long> (std::floor (pos));
        const auto frac = static_cast<float> (pos - static_cast<double> (g));
        if (oneShot && g >= oneShotEnd) { oneShot = false; running = f.on (pi::seq_run) || trigGate || trigLatch; if (! running) break; }

        for (int lane = 0; lane < Pattern::kLanes; ++lane)
        {
            const int L = poly ? std::max (3, len - kPolyLen[lane]) : len;
            const int s = static_cast<int> (((g % L) + L) % L);
            const auto& st = pattern.lanes[static_cast<size_t> (lane)][static_cast<size_t> (s)];
            const float delay = stepDelay (g, lane, swing, human);
            auto& fired = lastFired[static_cast<size_t> (lane)];
            auto& rd = ratchetDone[static_cast<size_t> (lane)];
            const int ratchets = 1 + static_cast<int> (std::lround (st.ratchet * 3.0f));

            bool fire = false;
            if (fired != g && frac >= delay) { fired = g; rd = 1; fire = true; }
            else if (fired == g && rd < ratchets && frac >= delay + static_cast<float> (rd) * (1.0f - delay) / static_cast<float> (ratchets)) { ++rd; fire = true; }

            if (fire && st.on && f.on (mute[lane]) && hash01 (seed, static_cast<std::uint32_t> (g), static_cast<std::uint32_t> (lane * 8 + rd)) < st.prob && nh < kMaxHits)
                out[nh++] = { lane, i, st.vel * (st.accent ? 1.25f : 1.0f) * (rd > 1 ? 0.8f : 1.0f), (st.pitch - 0.5f) * 24.0f, st.mod, st.accent };
        }
        lastStep = static_cast<int> (((g % len) + len) % len);
    }
    if (! tr.hostPlaying) internalPpq += n * inc;
    return nh;
}
} // namespace mf::dsp

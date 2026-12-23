#include "Granular.h"

namespace mf::dsp
{
void Granular::prepare (double sampleRate)
{
    sr = sampleRate;
    size = static_cast<int> (sr * kMaxSeconds) + 8;
    bufL.assign (static_cast<size_t> (size), 0.0f);
    bufR.assign (static_cast<size_t> (size), 0.0f);
    for (int i = 0; i <= 1024; ++i)
        window[static_cast<size_t> (i)] = 0.5f - 0.5f * std::cos (kTwoPi * static_cast<float> (i) / 1024.0f);
    reset (1);
}

void Granular::reset (std::uint32_t seed) noexcept
{
    std::fill (bufL.begin(), bufL.end(), 0.0f);
    std::fill (bufR.begin(), bufR.end(), 0.0f);
    for (auto& g : grains) g.on = false;
    hi = 0;
    rng.setSeed (seed * 31u + 3u);
    w = 0; validLen = 0; active = 0; toNext = 0; norm = 1;
}

void Granular::control (const ParamFrame& f, int grainLimit) noexcept
{
    c.sizeS = f.get (pi::e2_size) * 0.001f;
    c.density = f.get (pi::e2_density);
    c.pos = clamp (f.get (pi::e2_pos), 0.0f, 1.0f);
    c.scatter = clamp (f.get (pi::e2_scatter), 0.0f, 1.0f);
    c.pitchRnd = f.get (pi::e2_pitchRnd);
    c.overlap = f.get (pi::e2_overlap);
    c.stereo = f.get (pi::e2_stereo);
    c.frag = clamp (f.get (pi::e2_frag), 0.0f, 1.0f);
    c.bufSeconds = clamp (f.raw (pi::e2_buf), 0.25f, static_cast<float> (kMaxSeconds) - 0.1f);
    c.mix = f.get (pi::e2_mix);
    c.reverse = f.on (pi::e2_reverse);
    c.freeze = f.on (pi::e2_freeze);
    c.randPat = f.on (pi::e2_randPat);
    c.capture = f.on (pi::e2_capture);
    limit = clamp (std::min (static_cast<int> (f.raw (pi::e2_maxGrains)), grainLimit), 1, kMaxGrains);
}

float Granular::read (const std::vector<float>& b, double pos) const noexcept
{
    const int i = static_cast<int> (pos);
    const float fr = static_cast<float> (pos - i);
    const auto at = [&] (int k) { int j = k % size; if (j < 0) j += size; return b[static_cast<size_t> (j)]; };
    const float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
    const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * fr + c2) * fr + c1) * fr + x0;
}

void Granular::spawn() noexcept
{
    if (active >= limit) return;
    // fragment: preskoči ili skrati zrno
    float lenScale = 0.5f + c.overlap;
    if (c.frag > 0.0f)
    {
        const float r = rng.uniform();
        if (r < c.frag * 0.45f) return;
        if (r < c.frag * 0.75f) lenScale *= 0.25f;
    }
    Grain* g = nullptr;
    int gi = 0;
    for (; gi < kMaxGrains; ++gi) if (! grains[static_cast<size_t> (gi)].on) { g = &grains[static_cast<size_t> (gi)]; break; }
    if (g == nullptr) return;

    const float len = std::max (32.0f, c.sizeS * lenScale * static_cast<float> (sr));
    float semis = 0.0f;
    if (c.pitchRnd > 0.0f) semis = std::round (rng.bipolar() * c.pitchRnd);
    float inc = std::exp2 (semis / 12.0f);
    if (c.reverse && rng.uniform() < 0.5f) inc = -inc;

    const double maxBack = std::min (static_cast<double> (validLen), c.bufSeconds * sr) - 4.0;
    if (maxBack < len * 2.0) return;   // još nema dovoljno snimljenog zvuka
    double back = (c.pos + (rng.uniform() - 0.5f) * c.scatter) * (maxBack - len * std::fabs (inc));
    const double ahead = inc > 1.0f ? len * (inc - 1.0f) + 4.0 : 4.0;   // ne čitaj ispred glave za upis
    back = clamp (back, ahead, maxBack - len * std::fabs (inc));
    double start = w - back;
    if (inc < 0.0f) start += len * (-inc);

    const float pan = clamp (0.5f + rng.bipolar() * 0.5f * c.stereo, 0.0f, 1.0f);
    *g = { true, start, inc, len, 0.0f, std::cos (pan * kPi * 0.5f), std::sin (pan * kPi * 0.5f), 1.0f };
    ++active;
    hi = std::max (hi, gi + 1);
}

void Granular::process (float inL, float inR, float& outL, float& outR) noexcept
{
    if (c.capture && ! c.freeze)
    {
        bufL[static_cast<size_t> (w)] = inL;
        bufR[static_cast<size_t> (w)] = inR;
        w = w + 1 == size ? 0 : w + 1;
        if (validLen < size) ++validLen;
    }

    // scheduler: sinhrono (fiksni razmak) ili slučajno (Poisson)
    toNext -= 1.0;
    if (toNext <= 0.0)
    {
        const double interval = sr / std::max (0.5f, c.density);
        toNext += c.randPat ? -std::log (std::max (1.0e-6, static_cast<double> (rng.uniform()))) * interval : interval;
        spawn();
    }

    float l = 0, r = 0;
    int count = 0;
    for (int gi = 0; gi < hi; ++gi)
    {
        auto& g = grains[static_cast<size_t> (gi)];
        if (! g.on) continue;
        const float ph = g.age / g.len * 1024.0f;
        const int wi = static_cast<int> (ph);
        const float win = window[static_cast<size_t> (std::min (wi, 1023))] + (window[static_cast<size_t> (std::min (wi + 1, 1024))] - window[static_cast<size_t> (std::min (wi, 1023))]) * (ph - static_cast<float> (wi));
        const float sL = read (bufL, g.pos) * win, sR = read (bufR, g.pos) * win;
        l += (sL * 0.7f + sR * 0.3f) * g.gL;
        r += (sR * 0.7f + sL * 0.3f) * g.gR;
        g.pos += g.inc;
        if (g.pos < 0) g.pos += size;
        if (g.pos >= size) g.pos -= size;
        g.age += 1.0f;
        ++count;
        if (g.age >= g.len) { g.on = false; --active; }
    }
    if (active == 0) hi = 0;
    // normalizacija: jačina ne zavisi od gustine
    const float target = 1.0f / std::sqrt (std::max (1.0f, static_cast<float> (count) * 0.5f));
    norm += (target - norm) * 0.002f;
    outL = l * norm * c.mix * 1.4f;
    outR = r * norm * c.mix * 1.4f;
}
} // namespace mf::dsp

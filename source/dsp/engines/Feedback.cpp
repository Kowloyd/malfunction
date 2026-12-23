#include "Feedback.h"

namespace mf::dsp
{
void FeedbackEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& l : line) l.prepare (static_cast<int> (sr * 2.2));
    for (auto& d : dc) d.prepare (sr, 12.0f);
    reset (1);
}

void FeedbackEngine::reset (std::uint32_t seed) noexcept
{
    for (auto& l : line) l.reset();
    for (auto& t : tone) t.reset();
    for (auto& b : resoBp) b.reset();
    for (auto& d : dc) d.reset();
    rng.setSeed (seed * 613u + 11u);
    modPhase = 0; instabV = instabT = 0; envelope = 0; guardGain = 1; last.fill (0);
    delaySmoothed = c.delaySamples;
}

void FeedbackEngine::control (const ParamFrame& f) noexcept
{
    c.amount = clamp (f.get (pi::e4_amount), 0.0f, 1.0f);
    c.color = f.get (pi::e4_color);
    c.reso = f.get (pi::e4_reso);
    c.delaySamples = clamp (f.get (pi::e4_delay), 0.1f, 2000.0f) * static_cast<float> (sr) * 0.001f;
    c.xmod = f.get (pi::e4_xmod);
    c.instab = f.get (pi::e4_instab);
    c.sat = f.get (pi::e4_sat);
    c.modDepth = f.get (pi::e4_modDepth);
    c.modRate = f.get (pi::e4_modRate);
    c.polarity = f.on (pi::e4_polarity) ? 1.0f : -1.0f;
    c.dcOn = f.on (pi::e4_dc);
    c.limit = f.on (pi::e4_limit);
    // color: < 0 tamnije (LP), > 0 svjetlije (HP komponenta)
    const float lpHz = c.color < 0 ? 18000.0f * std::exp2 (c.color * 6.0f) : 18000.0f;
    for (auto& t : tone) t.setLowpass (sr, lpHz);
    const float bpHz = clamp (static_cast<float> (sr) / std::max (1.0f, c.delaySamples) * 4.0f, 80.0f, 6000.0f);
    for (auto& b : resoBp) b.set (Biquad::Type::BandPass, sr, bpHz, 0.7f + c.reso * 6.0f);
}

void FeedbackEngine::process (float inL, float inR, float& outL, float& outR) noexcept
{
    // modulacija kašnjenja: sinusni LFO + slučajna nestabilnost
    modPhase += c.modRate / sr;
    if (modPhase >= 1.0) modPhase -= 1.0;
    if (rng.uniform() < 6.0f / static_cast<float> (sr)) instabT = rng.bipolar();
    instabV += (instabT - instabV) * 0.0004f;
    delaySmoothed += (c.delaySamples - delaySmoothed) * 0.0005f;
    const float mod = 1.0f + 0.25f * c.modDepth * std::sin (kTwoPi * static_cast<float> (modPhase)) + 0.15f * c.instab * instabV;
    const float d = std::max (1.0f, delaySmoothed * mod);

    const float gain = c.amount * 0.98f * c.polarity * guardGain;
    float y[2];
    const float in[2] = { inL, inR };
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto C = static_cast<size_t> (ch);
        float v = line[C].read (ch == 0 ? d : d * 1.07f);
        float t = tone[C].lp (v);
        if (c.color > 0.0f) t = t + (v - t) * c.color;                 // HP tilt
        if (c.reso > 0.0f) t += resoBp[C].process (t) * c.reso * 1.5f;
        t = fastTanh (t * (1.0f + c.sat * 4.0f)) / (1.0f + c.sat * 0.6f);
        if (c.dcOn) t = dc[C].process (t);
        y[ch] = t;
    }
    // cross-modulacija između kanala (X-MOD) + upis u petlju
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto C = static_cast<size_t> (ch);
        const float other = y[1 - ch];
        const float fb = y[ch] + (other - y[ch]) * c.xmod * 0.5f;
        float wv = fastTanh (in[ch] + gain * fb);
        if (isBad (wv)) { line[C].reset(); wv = 0.0f; }
        line[C].push (wv);
    }
    // loop-gain guard: kad RMS petlje pređe prag, pojačanje se spušta
    const float lvl = 0.5f * (std::fabs (y[0]) + std::fabs (y[1]));
    envelope += (lvl - envelope) * (lvl > envelope ? 0.01f : 0.0002f);
    const float targetGuard = envelope > 0.6f ? 0.6f / envelope : 1.0f;
    guardGain += (targetGuard - guardGain) * 0.001f;

    outL = c.limit ? softLimit (y[0], 0.9f) : y[0];
    outR = c.limit ? softLimit (y[1], 0.9f) : y[1];
}

// ------------------------------------------------------------------ matrica
void FeedbackMatrix::control (const ParamFrame& f) noexcept
{
    static constexpr pi::Id ids[4][4] = {
        { pi::fb_0_0, pi::fb_0_1, pi::fb_0_2, pi::fb_0_3 }, { pi::fb_1_0, pi::fb_1_1, pi::fb_1_2, pi::fb_1_3 },
        { pi::fb_2_0, pi::fb_2_1, pi::fb_2_2, pi::fb_2_3 }, { pi::fb_3_0, pi::fb_3_1, pi::fb_3_2, pi::fb_3_3 } };
    any = false;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
        {
            const float v = f.raw (ids[i][j]);
            m[static_cast<size_t> (i)][static_cast<size_t> (j)] = v;
            any |= std::fabs (v) > 0.001f;
        }
}

void FeedbackMatrix::process (const float out[4], float in[4]) noexcept
{
    for (int j = 0; j < 4; ++j) in[j] = 0.0f;
    if (! any) return;
    float level = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        const float s = fastTanh (out[i]);
        level = std::max (level, std::fabs (s));
        for (int j = 0; j < 4; ++j) in[j] += s * m[static_cast<size_t> (i)][static_cast<size_t> (j)] * 0.5f;
    }
    env += (level - env) * (level > env ? 0.01f : 0.0003f);
    const float tg = env > 0.7f ? 0.7f / env : 1.0f;
    guard += (tg - guard) * 0.002f;
    for (int j = 0; j < 4; ++j) in[j] = softLimit (in[j] * guard, 0.8f);
}
} // namespace mf::dsp

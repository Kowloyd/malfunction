#include "Drums.h"

namespace mf::dsp
{
namespace
{
    static_assert (pi::drum_1_corrupt == pi::drum_0_corrupt + 13 && pi::drum_7_tune == pi::drum_0_corrupt + 103,
                   "drum.N.* parametri moraju biti kontinualni blokovi od 13");
    constexpr float kBaseHz[8] = { 50.0f, 185.0f, 8000.0f, 1200.0f, 110.0f, 330.0f, 70.0f, 600.0f };
}

void DrumVoice::trigger (int laneIndex, const DrumParams& params, float velocity, float pitchSemis, std::uint32_t seed) noexcept
{
    type = clamp (laneIndex, 0, 7);
    p = params;
    vel = clamp (velocity, 0.0f, 1.5f) * dbToGain (p.levelDb);
    baseHz = kBaseHz[type] * std::exp2 ((p.tune + pitchSemis) / 12.0f);
    const float pan = clamp (0.5f + 0.5f * p.pan, 0.0f, 1.0f);
    gL = std::cos (pan * kPi * 0.5f);
    gR = std::sin (pan * kPi * 0.5f);
    rng.setSeed (seed);
    t = 0; ph1 = 0; ph2 = 0.25; ph3 = 0.5; holdPh = 0; holdS = 0;
    chokeFade = 0;
    bp1.reset(); bp2.reset(); hp1.reset(); lp1.reset();
    comb.fill (0.0f); combW = 0;
    ap.fill (0.0f);
    const auto srf = static_cast<double> (sr);

    switch (type)
    {
        case 1: bp1.set (Biquad::Type::BandPass, srf, 1500.0f + 3000.0f * p.tone, 0.7f + p.reso * 4.0f); hp1.set (Biquad::Type::HighPass, srf, 400, 0.7f); break;
        case 2: bp1.set (Biquad::Type::BandPass, srf, 6000.0f + 6000.0f * p.tone, 1.0f + p.reso * 3.0f); hp1.set (Biquad::Type::HighPass, srf, 5000.0f + 3000.0f * p.tone, 0.7f); break;
        case 3: bp1.set (Biquad::Type::BandPass, srf, baseHz * (0.7f + p.tone), 1.2f + p.reso * 4.0f); break;
        case 4: bp1.set (Biquad::Type::BandPass, srf, baseHz * 2.0f, 2.0f + p.reso * 10.0f); break;
        case 5: bp1.set (Biquad::Type::BandPass, srf, baseHz * 3.1f, 4.0f + p.reso * 20.0f); break;
        case 6: lp1.set (Biquad::Type::LowPass, srf, 400.0f + 3000.0f * p.tone, 0.8f + p.reso * 3.0f); break;
        default: break;
    }
    combLen = clamp (static_cast<int> (sr / std::max (20.0f, baseHz)), 8, 2399);
    on = true;
}

void DrumVoice::process (float& l, float& r) noexcept
{
    if (! on) { l = r = 0; return; }
    const auto tf = static_cast<float> (t);
    const float dec = std::max (0.005f, p.decayMs * 0.001f);
    const float srf = static_cast<float> (sr);
    float y = 0.0f;
    float env = std::exp (-tf / dec);
    const int m = p.model;

    switch (type)
    {
        case 0:   // KICK: ANALOG | FM | SUB+CLICK
        {
            const float f = baseHz * (1.0f + (p.penv * 6.0f + 0.5f) * std::exp (-tf / (0.012f + dec * 0.05f)));
            ph1 += f / srf;
            float s = std::sin (kTwoPi * static_cast<float> (ph1 - std::floor (ph1)));
            if (m == 1) { ph2 += f * 1.5f / srf; s = std::sin (kTwoPi * static_cast<float> (ph1) + 2.0f * p.tone * std::exp (-tf / 0.03f) * std::sin (kTwoPi * static_cast<float> (ph2))); }
            if (m == 2) s = s * 0.9f + std::sin (kTwoPi * static_cast<float> (ph1 * 0.5)) * 0.4f;
            const float click = tf < 0.004f ? noise() * p.trans * (1.0f - tf / 0.004f) * (m == 2 ? 1.6f : 1.0f) : 0.0f;
            y = s * env + click + noise() * p.noise * 0.2f * std::exp (-tf / 0.02f);
            break;
        }
        case 1:   // SNARE: NOISE+OSC | RESON | BROKEN
        {
            ph1 += baseHz * (1.0f + p.penv * std::exp (-tf / 0.01f)) / srf;
            const float tone = std::sin (kTwoPi * static_cast<float> (ph1 - std::floor (ph1))) * std::exp (-tf / (dec * 0.25f));
            float nz = bp1.process (noise()) * 1.5f + hp1.process (noise()) * 0.5f;
            if (m == 1) nz = bp1.process (noise()) * (2.0f + p.reso * 4.0f);
            y = tone * (1.0f - p.noise * 0.6f) + nz * (0.4f + p.noise) * env;
            if (m == 2) { holdPh += 0.15 + 0.35 * p.tone; if (holdPh >= 1.0) { holdPh -= 1.0; holdS = y; } y = std::round (holdS * 6.0f) / 6.0f; }
            y += tf < 0.002f ? noise() * p.trans : 0.0f;
            break;
        }
        case 2:   // HI-HAT: METAL 6OSC | NOISE HP | RING
        {
            static constexpr double fr[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
            const double k = baseHz / 8000.0 * 2.6;
            float s = 0;
            if (m == 0) { for (double q : fr) s += sq (t * q * k); s *= 0.2f; }
            else if (m == 1) s = noise();
            else { ph1 += 540.0 * k / srf; ph2 += 800.0 * k / srf; s = sq (ph1) * sq (ph2); }
            s += noise() * p.noise * 0.5f;
            y = hp1.process (bp1.process (s)) * 2.0f * env;
            break;
        }
        case 3:   // CLAP: MULTI-TRANS | DISPERS | NOISE LAYER
        {
            float e = 0;
            for (int i = 0; i < 4; ++i)
            {
                const float ti = tf - static_cast<float> (i) * (0.008f + 0.006f * p.trans);
                if (ti >= 0) e += std::exp (-ti / (i == 3 ? dec : 0.006f));
            }
            float s = bp1.process (noise()) * e * 1.6f;
            if (m == 1) for (auto& a : ap) { const float yy = -0.6f * s + a; a = s + 0.6f * yy; s = yy; }
            if (m == 2) s += noise() * p.noise * env * 0.6f;
            y = s;
            break;
        }
        case 4:   // TOM: TUNED | PITCH ENV | RESON
        {
            const float pe = m == 1 ? 1.0f + p.penv * 2.0f : 0.3f + p.penv * 0.5f;
            ph1 += baseHz * (1.0f + pe * std::exp (-tf / 0.05f)) / srf;
            y = std::sin (kTwoPi * static_cast<float> (ph1 - std::floor (ph1))) * env;
            if (m == 2) y = y * 0.5f + bp1.process (noise() * std::exp (-tf / 0.01f) + y * 0.3f) * 2.0f;
            y += tf < 0.003f ? noise() * p.trans * 0.6f : 0.0f;
            break;
        }
        case 5:   // METAL: FM BELL | INHARM | RESONATOR
        {
            if (m == 0)
            {
                ph2 += baseHz * 1.414 / srf;
                const float idx = (4.0f * p.tone + 0.5f) * std::exp (-tf / 0.08f) + 0.4f;
                ph1 += (baseHz + idx * baseHz * std::sin (kTwoPi * static_cast<float> (ph2))) / srf;
                y = (std::sin (kTwoPi * static_cast<float> (ph1)) + 0.4f * std::sin (kTwoPi * static_cast<float> (ph1 * 2.76))) * 0.6f;
            }
            else if (m == 1)
            {
                static constexpr float part[5] = { 1.0f, 2.32f, 4.25f, 6.63f, 9.38f };
                for (int i = 0; i < 5; ++i) y += std::sin (kTwoPi * baseHz * part[i] * tf) * std::exp (-tf / (dec / (1.0f + static_cast<float> (i) * 0.6f))) * 0.3f;
                env = 1.0f;
            }
            else
            {
                const float in = tf < 0.01f ? noise() : 0.0f;
                const float c = comb[static_cast<size_t> ((combW - combLen + 2400) % 2400)];
                const float o = fastTanh (in + c * (0.9f + p.reso * 0.09f));
                comb[static_cast<size_t> (combW)] = o;
                combW = (combW + 1) % 2400;
                y = bp1.process (o) * 2.0f;
            }
            y *= env;
            break;
        }
        case 6:   // INDUSTRIAL: NONLIN OSC | NOISE BURST | CORRUPT
        {
            if (m == 0) { ph1 += baseHz * (1.0f + p.penv * 3.0f * std::exp (-tf / 0.03f)) / srf; y = fastTanh (std::sin (kTwoPi * static_cast<float> (ph1)) * (3.0f + p.drive * 8.0f)); }
            else
            {
                const float in = tf < 0.012f ? noise() : 0.0f;
                const float c = comb[static_cast<size_t> ((combW - combLen + 2400) % 2400)];
                const float o = fastTanh (in + c * (0.88f + p.reso * 0.1f));
                comb[static_cast<size_t> (combW)] = o;
                combW = (combW + 1) % 2400;
                y = o;
                if (m == 2) y = std::round (y * 4.0f) / 4.0f;
            }
            y = lp1.process (y) * 0.9f + y * 0.3f;
            y = y * env + noise() * p.noise * 0.3f * env;
            break;
        }
        default:  // GLITCH: ARTIFACT | FRAGMENT | STUTTER
        {
            const auto seg = static_cast<std::uint32_t> (tf / (m == 2 ? 0.018f : 0.006f));
            std::uint32_t h = seg * 2654435761u ^ static_cast<std::uint32_t> (baseHz);
            h ^= h >> 13;
            const float f = baseHz * (0.5f + static_cast<float> (h % 13) * 0.35f);
            ph1 += f / srf;
            float s = sq (ph1);
            if (m == 0 && h % 5 == 0) s = 0;
            if (m == 1) s *= (h % 3 == 0) ? 0.0f : 1.0f;
            if (m == 2) s = sq (ph1) * ((seg & 1) ? 1.0f : 0.3f);
            y = std::round (s * 3.0f) / 3.0f * env * 0.6f + noise() * p.noise * env * 0.3f;
            break;
        }
    }

    // zajednički dio: saturacija, korupcija, choke
    if (p.drive > 0.0f) y = fastTanh (y * (1.0f + p.drive * 4.0f)) / (1.0f + p.drive * 0.5f);
    if (p.corrupt > 0.0f)
    {
        holdPh += std::exp2 (-p.corrupt * 5.0f);
        if (holdPh >= 1.0) { holdPh -= std::floor (holdPh); holdS = y; }
        const float q = std::exp2 (12.0f - p.corrupt * 9.0f);
        y = std::round (holdS * q) / q;
    }
    if (chokeFade > 0.0f) { chokeFade -= 1.0f / (0.004f * srf); if (chokeFade <= 0.0f) { on = false; } y *= std::max (0.0f, chokeFade); }
    y *= vel;
    if (isBad (y)) y = 0.0f;
    l = y * gL;
    r = y * gR;
    t += 1.0 / sr;
    if (t > dec * 9.0f + 0.05f) on = false;
}

// ------------------------------------------------------------------ kit
void DrumKit::prepare (double sampleRate) noexcept
{
    for (auto& v : voices) v.prepare (sampleRate);
    reset();
}

void DrumKit::reset() noexcept
{
    for (auto& v : voices) v.choke();
    hitCounter = 0;
}

void DrumKit::control (const ParamFrame& f) noexcept
{
    for (int lane = 0; lane < kLanes; ++lane)
    {
        // drum.N.* su u tabeli abecedno: corrupt, decay, drive, level, model, noise, pan, penv, reso, send, tone, trans, tune
        const int b = static_cast<int> (pi::drum_0_corrupt) + lane * 13;
        auto P = [&] (int off) { return f.get (static_cast<pi::Id> (b + off)); };
        auto& d = lanes[static_cast<size_t> (lane)];
        d.corrupt = P (0); d.decayMs = P (1); d.drive = P (2); d.levelDb = P (3);
        d.model = static_cast<int> (std::lround (f.raw (static_cast<pi::Id> (b + 4))));
        d.noise = P (5); d.pan = P (6); d.penv = P (7); d.reso = P (8); d.send = P (9); d.tone = P (10); d.trans = P (11); d.tune = P (12);
    }
}

void DrumKit::hit (int lane, float velocity, float pitchSemis) noexcept
{
    lane = clamp (lane, 0, kLanes - 1);
    if (lane == 2) for (auto& v : voices) if (v.isOn() && v.lane() == 2) v.choke();   // hi-hat choke
    DrumVoice* free = nullptr;
    for (auto& v : voices) if (! v.isOn()) { free = &v; break; }
    if (free == nullptr) free = &voices[hitCounter % kVoices];
    free->trigger (lane, lanes[static_cast<size_t> (lane)], velocity, pitchSemis, 0xD0u + ++hitCounter * 7919u);
}

void DrumKit::process (float& l, float& r, float& sendL, float& sendR) noexcept
{
    l = r = sendL = sendR = 0;
    for (auto& v : voices)
    {
        if (! v.isOn()) continue;
        float a, b;
        v.process (a, b);
        l += a; r += b;
        sendL += a * v.send(); sendR += b * v.send();
    }
}
} // namespace mf::dsp

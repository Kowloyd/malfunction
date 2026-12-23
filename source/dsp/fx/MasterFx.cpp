#include "MasterFx.h"

#include <cmath>

namespace mf::dsp
{
void MasterFx::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& d : dly) d.prepare (static_cast<int> (sr * 2.1));
    for (auto& l : fdn) l.prepare (static_cast<int> (sr * 0.2));
    preL.prepare (static_cast<int> (sr * 0.26));
    preR.prepare (static_cast<int> (sr * 0.26));
    for (auto& d : dc) d.prepare (sr, 5.0f);
    reset();
}

void MasterFx::reset() noexcept
{
    env = 0; grDb = 0; limGain = 1; dlyMod = 0;
    for (auto* b : { &eqLo, &eqMid, &eqHi }) for (auto& q : *b) q.reset();
    for (auto& d : dly) d.reset();
    for (auto& l : fdn) l.reset();
    fdnLp.fill (0);
    preL.reset(); preR.reset();
    for (auto& d : dc) d.reset();
    for (auto& t : satTone) t.reset();
    for (auto& t : dlyLp) t.reset();
    for (auto& t : dlyHp) t.reset();
}

void MasterFx::control (const ParamFrame& f, double bpm) noexcept
{
    // COMP
    c.compOn = f.on (pi::mfx_comp_on);
    c.thr = f.get (pi::mfx_comp_thr);
    c.ratio = std::max (1.0f, f.get (pi::mfx_comp_ratio));
    c.make = f.get (pi::mfx_comp_make);
    c.compMix = f.get (pi::mfx_comp_mix);
    compAtt = std::exp (-1.0f / (f.get (pi::mfx_comp_att) * 0.001f * static_cast<float> (sr)));
    compRel = std::exp (-1.0f / (f.get (pi::mfx_comp_rel) * 0.001f * static_cast<float> (sr)));
    // EQ
    c.eqOn = f.on (pi::mfx_eq_on);
    if (c.eqOn)
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto C = static_cast<size_t> (ch);
            eqLo[C].set (Biquad::Type::LowShelf, sr, f.get (pi::mfx_eq_loF), 0.7f, f.get (pi::mfx_eq_lo));
            eqMid[C].set (Biquad::Type::Peak, sr, f.get (pi::mfx_eq_midF), 0.9f, f.get (pi::mfx_eq_mid));
            eqHi[C].set (Biquad::Type::HighShelf, sr, f.get (pi::mfx_eq_hiF), 0.7f, f.get (pi::mfx_eq_hi));
        }
    // SAT
    c.satOn = f.on (pi::mfx_sat_on);
    c.satDrive = f.get (pi::mfx_sat_drive);
    c.satTone = f.get (pi::mfx_sat_tone);
    c.satBias = f.get (pi::mfx_sat_bias);
    c.satMix = f.get (pi::mfx_sat_mix);
    c.satType = f.choice (pi::mfx_sat_type);
    for (auto& t : satTone) t.setLowpass (sr, 2000.0f * std::exp2 ((c.satTone + 1.0f) * 2.6f));
    // DELAY
    c.dlyOn = f.on (pi::mfx_dly_on);
    float ms = f.get (pi::mfx_dly_time);
    if (f.on (pi::mfx_dly_sync) && bpm > 0)
    {
        static constexpr double divs[12] = { 0.125, 1.0 / 6, 0.25, 1.0 / 3, 0.375, 0.5, 2.0 / 3, 0.75, 1.0, 1.5, 2.0, 4.0 };
        const double beatMs = 60000.0 / bpm;
        double best = divs[0];
        for (double d : divs) if (std::fabs (std::log (d * beatMs / ms)) < std::fabs (std::log (best * beatMs / ms))) best = d;
        ms = static_cast<float> (best * beatMs);
    }
    c.dlySamples = clamp (ms, 1.0f, 2000.0f) * 0.001f * static_cast<float> (sr);
    c.dlyFb = std::min (0.95f, f.get (pi::mfx_dly_fb));
    c.dlyTone = f.get (pi::mfx_dly_tone);
    c.dlyModAmt = f.get (pi::mfx_dly_mod);
    c.dlyWidth = f.get (pi::mfx_dly_width);
    c.dlyMix = f.get (pi::mfx_dly_mix);
    c.ping = f.on (pi::mfx_dly_ping);
    for (auto& t : dlyLp) t.setLowpass (sr, c.dlyTone < 0 ? 16000.0f * std::exp2 (c.dlyTone * 5.0f) : 16000.0f);
    for (auto& t : dlyHp) t.setLowpass (sr, c.dlyTone > 0 ? 40.0f * std::exp2 (c.dlyTone * 5.0f) : 20.0f);
    // REVERB
    c.revOn = f.on (pi::mfx_rev_on);
    c.revSize = f.get (pi::mfx_rev_size);
    c.revDecay = f.get (pi::mfx_rev_decay);
    c.revDamp = f.get (pi::mfx_rev_damp);
    c.revPre = f.get (pi::mfx_rev_pre);
    c.revWidth = f.get (pi::mfx_rev_width);
    c.revMix = f.get (pi::mfx_rev_mix);
    c.freeze = f.on (pi::mfx_rev_freeze);
    static constexpr float baseMs[kLines] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.0f, 59.9f, 67.7f, 73.1f };
    for (int i = 0; i < kLines; ++i)
    {
        const auto I = static_cast<size_t> (i);
        fdnLen[I] = baseMs[i] * (0.45f + c.revSize * 1.3f) * 0.001f * static_cast<float> (sr);
        fdnGain[I] = c.freeze ? 1.0f : std::pow (10.0f, -3.0f * fdnLen[I] / (std::max (0.1f, c.revDecay) * static_cast<float> (sr)));
    }
    // OUTPUT
    c.width = f.get (pi::out_width) * 2.0f;
    c.ceiling = dbToGain (f.get (pi::out_ceiling));
    c.outDc = f.on (pi::out_dc);
    c.limit = f.on (pi::out_limit);
    c.dither = f.on (pi::out_dither);
    c.safeDc = f.on (pi::safe_dc);
    c.safeLimit = f.on (pi::safe_limit);
    c.masterGain = dbToGain (f.get (pi::master_level));
}

float MasterFx::compress (float& l, float& r) noexcept
{
    const float peak = std::max (std::fabs (l), std::fabs (r));
    const float lvl = gainToDb (peak);
    env = lvl > env ? compAtt * env + (1.0f - compAtt) * lvl : compRel * env + (1.0f - compRel) * lvl;
    const float over = env - c.thr, knee = 6.0f;
    float gr = 0.0f;
    if (over > knee * 0.5f) gr = over * (1.0f - 1.0f / c.ratio);
    else if (over > -knee * 0.5f) { const float x = over + knee * 0.5f; gr = (1.0f - 1.0f / c.ratio) * x * x / (2.0f * knee); }
    grDb = gr;
    const float g = dbToGain (c.make - gr);
    l += (l * g - l) * c.compMix;
    r += (r * g - r) * c.compMix;
    return gr;
}

void MasterFx::saturate (float& l, float& r) noexcept
{
    const float drive = 1.0f + c.satDrive * 12.0f, outK = 1.0f / (1.0f + c.satDrive * 3.0f);
    float* ch[2] = { &l, &r };
    for (int i = 0; i < 2; ++i)
    {
        const float x = *ch[i];
        float y;
        if (c.satType == 0) y = fastTanh (x * drive) * outK * 1.6f;                                       // TAPE
        else { const float b = c.satBias * 0.5f; y = (fastTanh (x * drive + b) - fastTanh (b)) * outK * 1.6f; }   // TUBE
        y = satTone[static_cast<size_t> (i)].lp (y);
        *ch[i] = x + (y - x) * c.satMix;
    }
}

void MasterFx::delay (float& l, float& r) noexcept
{
    dlyMod += 0.37 / sr;
    if (dlyMod >= 1.0) dlyMod -= 1.0;
    const float m = 1.0f + 0.01f * c.dlyModAmt * std::sin (kTwoPi * static_cast<float> (dlyMod));
    const float tL = c.dlySamples * m, tR = c.dlySamples * m * (1.0f + 0.12f * c.dlyWidth);
    float yL = dly[0].read (tL), yR = dly[1].read (tR);
    yL = dlyLp[0].lp (yL); yL -= dlyHp[0].lp (yL);
    yR = dlyLp[1].lp (yR); yR -= dlyHp[1].lp (yR);
    const float inL = c.ping ? 0.5f * (l + r) : l, inR = c.ping ? 0.0f : r;
    dly[0].push (softLimit (inL + (c.ping ? yR : yL) * c.dlyFb, 1.2f));
    dly[1].push (softLimit (inR + (c.ping ? yL : yR) * c.dlyFb, 1.2f));
    l += yL * c.dlyMix;
    r += yR * c.dlyMix;
}

void MasterFx::reverb (float& l, float& r) noexcept
{
    preL.push (l); preR.push (r);
    const float pd = std::max (1.0f, c.revPre * 0.001f * static_cast<float> (sr));
    const float inL = c.freeze ? 0.0f : preL.read (pd), inR = c.freeze ? 0.0f : preR.read (pd);

    std::array<float, kLines> y {};
    for (int i = 0; i < kLines; ++i)
    {
        const auto I = static_cast<size_t> (i);
        float v = fdn[I].read (fdnLen[I]);
        if (! c.freeze) { fdnLp[I] += (v - fdnLp[I]) * (1.0f - 0.85f * c.revDamp); v = fdnLp[I]; }
        y[I] = v * fdnGain[I];
    }
    // brzi Hadamard 8×8 (normalizovan)
    for (int h = 1; h < kLines; h <<= 1)
        for (int i = 0; i < kLines; i += h * 2)
            for (int j = i; j < i + h; ++j)
            {
                const float a = y[static_cast<size_t> (j)], b = y[static_cast<size_t> (j + h)];
                y[static_cast<size_t> (j)] = a + b;
                y[static_cast<size_t> (j + h)] = a - b;
            }
    const float norm = 0.35355339f;   // 1/sqrt(8)
    float oL = 0, oR = 0;
    for (int i = 0; i < kLines; ++i)
    {
        const auto I = static_cast<size_t> (i);
        const float v = y[I] * norm;
        fdn[I].push (softLimit (v + ((i & 1) ? inR : inL) * 0.5f, 4.0f));
        ((i & 1) ? oR : oL) += v;
    }
    oL *= 0.35f; oR *= 0.35f;
    const float mid = 0.5f * (oL + oR), side = 0.5f * (oL - oR) * c.revWidth;
    l += (mid + side) * c.revMix;
    r += (mid - side) * c.revMix;
}

void MasterFx::output (float& l, float& r) noexcept
{
    const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * c.width;
    l = (mid + side) * c.masterGain;
    r = (mid - side) * c.masterGain;
    if (c.outDc || c.safeDc) { l = dc[0].process (l); r = dc[1].process (r); }
    if (c.limit)
    {
        const float peak = std::max (std::fabs (l), std::fabs (r));
        if (peak * limGain > c.ceiling) limGain = c.ceiling / peak;
        else limGain += (1.0f - limGain) * 0.0003f;
        l = clamp (l * limGain, -c.ceiling, c.ceiling);
        r = clamp (r * limGain, -c.ceiling, c.ceiling);
    }
    if (c.safeLimit) { l = softLimit (l, 0.999f); r = softLimit (r, 0.999f); }
    if (c.dither)
    {
        const float lsb = 1.0f / 8388608.0f;
        l += (ditherRng.uniform() - ditherRng.uniform()) * lsb;
        r += (ditherRng.uniform() - ditherRng.uniform()) * lsb;
    }
    if (isBad (l) || isBad (r)) { l = r = 0.0f; reset(); }
}

void MasterFx::process (float& l, float& r) noexcept
{
    if (c.compOn) compress (l, r); else grDb = 0;
    if (c.eqOn)
    {
        l = eqHi[0].process (eqMid[0].process (eqLo[0].process (l)));
        r = eqHi[1].process (eqMid[1].process (eqLo[1].process (r)));
    }
    if (c.satOn) saturate (l, r);
    if (c.dlyOn) delay (l, r);
    if (c.revOn) reverb (l, r);
    output (l, r);
}
} // namespace mf::dsp

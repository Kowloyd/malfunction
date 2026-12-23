#include "Corrupt.h"

namespace mf::dsp
{
void Corrupt::Hilbert::process (float x, float& re, float& im) noexcept
{
    static constexpr float A1[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
    static constexpr float A2[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
    float u = x, v = x;
    for (int k = 0; k < 4; ++k)
    {
        const auto K = static_cast<size_t> (2 * k);
        const float a = A1[k] * A1[k];
        const float y = a * (u + y1[K + 1]) - x1[K + 1];
        x1[K + 1] = x1[K]; x1[K] = u; y1[K + 1] = y1[K]; y1[K] = y; u = y;
        const float b = A2[k] * A2[k];
        const float z = b * (v + y2[K + 1]) - x2[K + 1];
        x2[K + 1] = x2[K]; x2[K] = v; y2[K + 1] = y2[K]; y2[K] = z; v = z;
    }
    re = delayed;   // put 1 je zakašnjen jedan odbirak
    delayed = u;
    im = v;
}

void Corrupt::prepare (double sampleRate)
{
    sr = sampleRate;
    fft.prepare (kMaxFft);
    window.assign (kMaxFft, 0.0f);
    for (auto& s : spec)
    {
        s.inFifo.assign (kMaxFft, 0.0f);
        s.outAccum.assign (kMaxFft, 0.0f);
        s.frozen.assign (kMaxFft / 2 + 1, 0.0f);
        s.smeared.assign (kMaxFft / 2 + 1, 0.0f);
        s.frame.assign (kMaxFft, {});
    }
    stutL.assign (static_cast<size_t> (sr) + 8, 0.0f);
    stutR.assign (static_cast<size_t> (sr) + 8, 0.0f);
    winSize = 0;
    reset (1);
}

void Corrupt::reset (std::uint32_t seed) noexcept
{
    rng.setSeed (seed * 977u + 5u);
    for (auto& s : spec)
    {
        std::fill (s.inFifo.begin(), s.inFifo.end(), 0.0f);
        std::fill (s.outAccum.begin(), s.outAccum.end(), 0.0f);
        std::fill (s.frozen.begin(), s.frozen.end(), 0.0f);
        std::fill (s.smeared.begin(), s.smeared.end(), 0.0f);
        s.fifoPos = s.outPos = s.hopCounter = 0;
    }
    for (auto& h : hil) h.reset();
    for (auto& a : apState) a.fill (0.0f);
    std::fill (stutL.begin(), stutL.end(), 0.0f);
    std::fill (stutR.begin(), stutR.end(), 0.0f);
    stutW = stutLen = stutPos = stutLeft = stutStart = 0;
    dropGain = dropTarget = 1; dropCount = 0; artifLeft = 0;
    holdL = holdR = 0; holdPhase = 0; shiftPhase = 0;
    spectralMix = spectralTarget = 0;
}

void Corrupt::control (const ParamFrame& f) noexcept
{
    c.bits = f.on (pi::e3_bits_on);       c.bitsV = f.get (pi::e3_bits);
    c.rate = f.on (pi::e3_rate_on);       c.rateV = f.get (pi::e3_rate);
    c.drop = f.on (pi::e3_drop_on);       c.dropV = f.get (pi::e3_drop);
    c.glitch = f.on (pi::e3_glitch_on);   c.glitchV = f.get (pi::e3_glitch);
    c.fold = f.on (pi::e3_fold_on);       c.foldV = f.get (pi::e3_fold);
    c.sfreeze = f.on (pi::e3_sfreeze_on); c.sfreezeV = f.get (pi::e3_sfreeze);
    c.smear = f.on (pi::e3_smear_on);     c.smearV = f.get (pi::e3_smear);
    c.shift = f.on (pi::e3_shift_on);     c.shiftV = f.get (pi::e3_shift);
    c.phase = f.on (pi::e3_phase_on);     c.phaseV = f.get (pi::e3_phase);
    c.artif = f.on (pi::e3_artif_on);     c.artifV = f.get (pi::e3_artif);
    c.loss = f.on (pi::e3_loss_on);       c.lossV = f.get (pi::e3_loss);
    c.collapse = f.on (pi::e3_collapse_on); c.collapseV = f.get (pi::e3_collapse);
    c.guard = f.on (pi::e3_guard);
    c.mix = f.get (pi::e3_mix);

    static constexpr int sizes[4] = { 512, 1024, 2048, 4096 };
    const int n = sizes[clamp (f.choice (pi::dsp_fft), 0, 3)];
    if (n != fftSize || winSize != n)
    {
        fftSize = n;
        winSize = n;
        for (int i = 0; i < n; ++i) window[static_cast<size_t> (i)] = 0.5f - 0.5f * std::cos (kTwoPi * static_cast<float> (i) / static_cast<float> (n));
        for (auto& s : spec)
        {
            std::fill (s.inFifo.begin(), s.inFifo.end(), 0.0f);
            std::fill (s.outAccum.begin(), s.outAccum.end(), 0.0f);
            s.fifoPos = s.outPos = s.hopCounter = 0;
        }
    }
    const bool spectral = (c.sfreeze && c.sfreezeV > 0.001f) || (c.smear && c.smearV > 0.001f) || (c.loss && c.lossV > 0.001f)
                       || (c.collapse && c.collapseV > 0.001f);
    spectralTarget = spectral ? 1.0f : 0.0f;
}

void Corrupt::spectralFrame (Spectral& s, int n) noexcept
{
    auto* fr = s.frame.data();
    for (int i = 0; i < n; ++i)
        fr[i] = { s.inFifo[static_cast<size_t> ((s.fifoPos + i) % n)] * window[static_cast<size_t> (i)], 0.0f };
    fft.transform (fr, n, false);

    const int half = n / 2;
    const float fz = c.sfreeze ? c.sfreezeV : 0.0f, sm = c.smear ? c.smearV : 0.0f;
    const float loss = c.loss ? c.lossV : 0.0f, col = c.collapse ? c.collapseV : 0.0f;
    const bool frameLoss = loss > 0.0f && rng.uniform() < loss * 0.2f;
    float maxMag = 0.0f;
    for (int k = 0; k <= half; ++k) maxMag = std::max (maxMag, std::abs (fr[k]));
    const float thresh = maxMag * std::pow (col, 1.5f) * 0.6f;

    float prevMag = 0.0f;
    for (int k = 0; k <= half; ++k)
    {
        float mag = std::abs (fr[k]);
        const float ph = std::arg (fr[k]);
        if (fz < 0.05f) s.frozen[static_cast<size_t> (k)] = mag;   // freeze hvata dok je skoro isključen
        if (sm > 0.0f)
        {
            auto& acc = s.smeared[static_cast<size_t> (k)];
            acc = acc * (sm * 0.97f) + mag * (1.0f - sm * 0.97f);
            const float nextMag = k < half ? std::abs (fr[k + 1]) : mag;
            const float blur = 0.25f * prevMag + 0.5f * acc + 0.25f * nextMag;
            prevMag = mag;
            mag = mag + (blur - mag) * sm;
        }
        std::complex<float> out = std::polar (mag * (1.0f - fz), ph);
        if (fz > 0.0f) out += std::polar (s.frozen[static_cast<size_t> (k)] * fz, rng.uniform() * kTwoPi);
        if ((loss > 0.0f && (frameLoss || rng.uniform() < loss * 0.85f)) || std::abs (out) < thresh) out = {};
        fr[k] = out;
    }
    for (int k = 1; k < half; ++k) fr[n - k] = std::conj (fr[k]);
    fft.transform (fr, n, true);

    const float scale = 1.0f / (static_cast<float> (n) * 1.5f);   // Hann² OLA pri hop = N/4
    for (int i = 0; i < n; ++i)
        s.outAccum[static_cast<size_t> ((s.outPos + i) % n)] += fr[i].real() * window[static_cast<size_t> (i)] * scale;
}

float Corrupt::spectralProcess (Spectral& s, float x) noexcept
{
    const int n = fftSize;
    s.inFifo[static_cast<size_t> (s.fifoPos)] = x;
    s.fifoPos = (s.fifoPos + 1) % n;
    const float y = s.outAccum[static_cast<size_t> (s.outPos)];
    s.outAccum[static_cast<size_t> (s.outPos)] = 0.0f;
    s.outPos = (s.outPos + 1) % n;
    if (++s.hopCounter >= n / 4)
    {
        s.hopCounter = 0;
        spectralFrame (s, n);
    }
    return isBad (y) ? 0.0f : y;
}

void Corrupt::process (float inL, float inR, float& outL, float& outR) noexcept
{
    float l = inL, r = inR;

    // 1 — bit depth
    if (c.bits && c.bitsV < 23.5f)
    {
        const float q = std::exp2 (std::max (1.0f, c.bitsV) - 1.0f);
        l = std::round (l * q) / q;
        r = std::round (r * q) / q;
    }
    // 2 — sample-rate reduction (sample & hold sa frakcionim fazorom)
    if (c.rate && c.rateV > 0.001f)
    {
        holdPhase += std::exp2 (-c.rateV * 7.0f);
        if (holdPhase >= 1.0) { holdPhase -= std::floor (holdPhase); holdL = l; holdR = r; }
        l = holdL; r = holdR;
    }
    // 5 — wavefold
    if (c.fold && c.foldV > 0.001f)
    {
        const float gn = 1.0f + c.foldV * 6.0f;
        l = std::sin (l * gn * kPi * 0.5f) * 0.85f;
        r = std::sin (r * gn * kPi * 0.5f) * 0.85f;
    }
    // 8 — frequency shift (Hilbert × kompleksni oscilator)
    if (c.shift && std::fabs (c.shiftV) > 0.001f)
    {
        const float hz = (c.shiftV < 0 ? -1.0f : 1.0f) * c.shiftV * c.shiftV * 2000.0f;
        shiftPhase += hz / sr;
        shiftPhase -= std::floor (shiftPhase);
        const float cs = std::cos (kTwoPi * static_cast<float> (shiftPhase)), sn = std::sin (kTwoPi * static_cast<float> (shiftPhase));
        float re, im;
        hil[0].process (l, re, im); l = re * cs - im * sn;
        hil[1].process (r, re, im); r = re * cs - im * sn;
    }
    // 9 — phase disruption (6 allpass stepeni sa slučajno modulisanim koeficijentom)
    if (c.phase && c.phaseV > 0.001f)
    {
        if (rng.uniform() < 2.0f / static_cast<float> (sr)) apLfoTgt = rng.bipolar();
        apLfo += (apLfoTgt - apLfo) * 0.0005f;
        const float a = clamp (-0.6f + 0.55f * apLfo * c.phaseV + 0.4f * c.phaseV, -0.95f, 0.95f);
        float* ch[2] = { &l, &r };
        for (int s = 0; s < 2; ++s)
        {
            float x = *ch[s];
            auto& st = apState[static_cast<size_t> (s)];
            for (int k = 0; k < 6; ++k)
            {
                const auto K = static_cast<size_t> (2 * k);
                const float y = a * x + st[K] - a * st[K + 1];
                st[K] = x; st[K + 1] = y; x = y;
            }
            *ch[s] = *ch[s] + (x - *ch[s]) * c.phaseV;
        }
    }
    // 6, 7, 11, 12 — spektralni moduli (zajednički STFT), crossfade pri uključenju
    spectralMix += (spectralTarget - spectralMix) * 0.0008f;
    if (spectralMix > 0.0005f)
    {
        const float sl = spectralProcess (spec[0], l), srr = spectralProcess (spec[1], r);
        l += (sl - l) * spectralMix;
        r += (srr - r) * spectralMix;
    }
    // 4 — buffer glitch / stutter
    stutL[static_cast<size_t> (stutW)] = l;
    stutR[static_cast<size_t> (stutW)] = r;
    const int stutSize = static_cast<int> (stutL.size());
    stutW = (stutW + 1) % stutSize;
    if (c.glitch && stutLeft == 0 && c.glitchV > 0.001f && rng.uniform() < c.glitchV * 6.0f / static_cast<float> (sr))
    {
        stutLen = static_cast<int> (sr * (0.02 + 0.1 * rng.uniform()));
        stutLeft = stutLen * (2 + static_cast<int> (rng.below (6)));
        stutStart = (stutW - stutLen + stutSize) % stutSize;
        stutPos = 0;
    }
    if (stutLeft > 0)
    {
        const int ph = stutPos % stutLen, k = (stutStart + ph) % stutSize;
        const float xf = std::min (1.0f, static_cast<float> (std::min (ph, stutLen - ph)) / 64.0f);   // crossfade na granicama petlje
        l = l + (stutL[static_cast<size_t> (k)] - l) * xf;
        r = r + (stutR[static_cast<size_t> (k)] - r) * xf;
        ++stutPos;
        --stutLeft;
    }
    // 3 — dropouts (data loss u vremenu), fade ~2 ms
    if (--dropCount <= 0)
    {
        dropCount = static_cast<int> (sr * (0.03 + 0.08 * rng.uniform()));
        dropTarget = (c.drop && rng.uniform() < c.dropV * 0.7f) ? 0.0f : 1.0f;
    }
    dropGain += (dropTarget - dropGain) * static_cast<float> (1.0 / (0.002 * sr));
    l *= dropGain;
    r *= dropGain;
    // 10 — digitalni artefakti (kratki klikovi / paketi šuma, ograničenog nivoa)
    if (c.artif && artifLeft == 0 && c.artifV > 0.001f && rng.uniform() < c.artifV * 20.0f / static_cast<float> (sr))
    {
        artifLeft = static_cast<int> (sr * (0.0005 + 0.0025 * rng.uniform()));
        artifAmp = 0.3f * c.artifV;
    }
    if (artifLeft > 0) { const float z = rng.bipolar() * artifAmp; l += z; r += z * 0.8f; --artifLeft; }

    if (c.guard) { l = softLimit (l, 0.966f); r = softLimit (r, 0.966f); }
    outL = l * c.mix;
    outR = r * c.mix;
}
} // namespace mf::dsp

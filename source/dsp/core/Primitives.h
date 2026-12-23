#pragma once
// Osnovni DSP blokovi: DC blocker, biquad (RBJ), jednopolni filteri, frakcione delay linije,
// soft clip, lock-free TripleBuffer. Sve bez alokacije nakon prepare().

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

#include "Math.h"

namespace mf::dsp
{
// ------------------------------------------------------------------ nelinearnosti
/** tanh aproksimacija (Padé 7/6), |greška| < 2e-4 za |x| < 4, tačno ograničena na ±1. */
inline float fastTanh (float x) noexcept
{
    if (x > 4.0f) return 1.0f;
    if (x < -4.0f) return -1.0f;
    const float x2 = x * x;
    const float y = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
    return clamp (y, -1.0f, 1.0f);
}

/** Meki limiter: linearan ispod praga, asimptotski ka ceil iznad njega. */
inline float softLimit (float x, float ceil = 1.0f) noexcept
{
    const float knee = 0.8f * ceil, a = std::fabs (x);
    if (a <= knee) return x;
    const float y = knee + (ceil - knee) * fastTanh ((a - knee) / (ceil - knee));
    return x < 0.0f ? -y : y;
}

// ------------------------------------------------------------------ filteri
struct DcBlocker
{
    float x1 = 0, y1 = 0, r = 0.9995f;
    void prepare (double sr, float hz = 8.0f) noexcept { r = static_cast<float> (std::exp (-kTwoPi * hz / sr)); }
    void reset() noexcept { x1 = y1 = 0; }
    float process (float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = isBad (y) ? 0.0f : y; return y1; }
};

struct OnePole
{
    float z = 0, a = 1;
    void setLowpass (double sr, float hz) noexcept { a = static_cast<float> (1.0 - std::exp (-kTwoPi * clamp (static_cast<double> (hz), 1.0, sr * 0.49) / sr)); }
    float lp (float x) noexcept { z += a * (x - z); return z; }
    float hp (float x) noexcept { return x - lp (x); }
    void reset() noexcept { z = 0; }
};

/** RBJ biquad (Direct Form II transposed). */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    enum class Type { LowPass, HighPass, BandPass, Peak, LowShelf, HighShelf };

    void set (Type t, double sr, float hz, float q, float gainDb = 0.0f) noexcept
    {
        const double w = kTwoPi * clamp (static_cast<double> (hz), 10.0, sr * 0.49) / sr;
        const double cw = std::cos (w), sw = std::sin (w), alpha = sw / (2.0 * std::max (0.05f, q));
        const double A = std::pow (10.0, gainDb / 40.0);
        double B0 = 1, B1 = 0, B2 = 0, A0 = 1, A1 = 0, A2 = 0;
        switch (t)
        {
            case Type::LowPass:  B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = B0; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case Type::HighPass: B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = B0; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case Type::BandPass: B0 = alpha; B1 = 0; B2 = -alpha; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case Type::Peak:     B0 = 1 + alpha * A; B1 = -2 * cw; B2 = 1 - alpha * A; A0 = 1 + alpha / A; A1 = -2 * cw; A2 = 1 - alpha / A; break;
            case Type::LowShelf:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                B0 = A * ((A + 1) - (A - 1) * cw + s); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - s);
                A0 = (A + 1) + (A - 1) * cw + s; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - s;
                break;
            }
            case Type::HighShelf:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                B0 = A * ((A + 1) + (A - 1) * cw + s); B1 = -2 * A * ((A - 1) + (A + 1) * cw); B2 = A * ((A + 1) + (A - 1) * cw - s);
                A0 = (A + 1) - (A - 1) * cw + s; A1 = 2 * ((A - 1) - (A + 1) * cw); A2 = (A + 1) - (A - 1) * cw - s;
                break;
            }
        }
        b0 = static_cast<float> (B0 / A0); b1 = static_cast<float> (B1 / A0); b2 = static_cast<float> (B2 / A0);
        a1 = static_cast<float> (A1 / A0); a2 = static_cast<float> (A2 / A0);
    }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        if (isBad (y)) { reset(); return 0.0f; }
        return y;
    }
    void reset() noexcept { z1 = z2 = 0; }
};

// ------------------------------------------------------------------ delay linija
/** Kružni bafer, stepen dvojke; čitanje sa frakcionim kašnjenjem (Hermite). */
class DelayLine
{
public:
    void prepare (int maxSamples)
    {
        int n = 1;
        while (n < maxSamples + 4) n <<= 1;
        buf.assign (static_cast<size_t> (n), 0.0f);
        mask = n - 1;
        w = 0;
    }
    void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) noexcept { buf[static_cast<size_t> (w)] = x; w = (w + 1) & mask; }
    float tap (int d) const noexcept { return buf[static_cast<size_t> ((w - 1 - d) & mask)]; }

    float read (float d) const noexcept
    {
        d = clamp (d, 1.0f, static_cast<float> (mask - 4));
        const int i = static_cast<int> (d);
        const float f = d - static_cast<float> (i);
        const float xm1 = tap (i - 1), x0 = tap (i), x1 = tap (i + 1), x2 = tap (i + 2);
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    int capacity() const noexcept { return mask + 1; }

private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

// ------------------------------------------------------------------ lock-free razmjena
/** Jedan pisac, jedan čitalac; čitalac uvijek dobija najnoviji kompletan objekat. Bez lock-a i alokacije. */
template <typename T>
class TripleBuffer
{
public:
    T& writeBuffer() noexcept { return slots[static_cast<size_t> (back)]; }

    void publish() noexcept
    {
        const int prev = mid.exchange (back | kDirty, std::memory_order_acq_rel);
        back = prev & kIndex;
    }

    /** Vraća true ako je stiglo nešto novo od prethodnog čitanja. */
    bool acquire() noexcept
    {
        if ((mid.load (std::memory_order_acquire) & kDirty) == 0) return false;
        const int prev = mid.exchange (front, std::memory_order_acq_rel);
        front = prev & kIndex;
        return true;
    }

    const T& readBuffer() const noexcept { return slots[static_cast<size_t> (front)]; }

private:
    static constexpr int kDirty = 4, kIndex = 3;
    std::array<T, 3> slots {};
    std::atomic<int> mid { 1 };
    int back = 0, front = 2;
};

// ------------------------------------------------------------------ oversampling
/** 2× halfband (polyphase FIR, 31 tap), kaskada za 4×. Za nelinearne dijelove (saturacija, filter). */
class HalfbandStage
{
public:
    static constexpr int kTaps = 31;

    float upFirst (float x) noexcept { return interp (x, true); }   // vraća prvi od dva izlazna odbirka
    float upSecond() noexcept { return interp (0.0f, false); }

    float down (float a, float b) noexcept
    {
        push (dhist, dpos, a);
        push (dhist, dpos, b);
        return conv (dhist, dpos);
    }
    void reset() noexcept { uhist.fill (0); dhist.fill (0); upos = dpos = 0; }

private:
    static const std::array<float, kTaps>& coeffs() noexcept
    {
        static const std::array<float, kTaps> c = [] {
            std::array<float, kTaps> h {};
            const int M = kTaps - 1;
            double sum = 0;
            for (int n = 0; n < kTaps; ++n)
            {
                const double k = n - M / 2.0;
                const double sinc = k == 0 ? 0.5 : std::sin (0.5 * 3.14159265358979 * k) / (3.14159265358979 * k);
                const double w = 0.42 - 0.5 * std::cos (2 * 3.14159265358979 * n / M) + 0.08 * std::cos (4 * 3.14159265358979 * n / M);
                h[static_cast<size_t> (n)] = static_cast<float> (sinc * w);
                sum += sinc * w;
            }
            for (auto& v : h) v = static_cast<float> (v / sum);
            return h;
        }();
        return c;
    }

    using Hist = std::array<float, 2 * kTaps>;   // svaki odbirak upisan dvaput → kontinualno čitanje bez modulo

    static void push (Hist& h, int& pos, float x) noexcept
    {
        h[static_cast<size_t> (pos)] = x;
        h[static_cast<size_t> (pos + kTaps)] = x;
        pos = pos + 1 == kTaps ? 0 : pos + 1;
    }

    static float conv (const Hist& h, int pos) noexcept
    {
        const auto& c = coeffs();
        const float* x = h.data() + pos;   // x[0] najstariji … x[kTaps-1] najnoviji (FIR je simetričan)
        float s = 0;
        for (int k = 0; k < kTaps; ++k) s += c[static_cast<size_t> (k)] * x[k];
        return s;
    }

    float interp (float x, bool first) noexcept
    {
        push (uhist, upos, first ? x * 2.0f : 0.0f);
        return conv (uhist, upos);
    }

    Hist uhist {}, dhist {};
    int upos = 0, dpos = 0;
};
} // namespace mf::dsp

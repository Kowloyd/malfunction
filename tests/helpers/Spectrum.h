#pragma once
// Pomoćni alati za testove: radix-2 FFT, Blackman-Harris prozor, mjerenje aliasinga.

#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

namespace mf::test
{
inline void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * std::numbers::pi / static_cast<double> (len);
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

/** Snaga po binu (Blackman-Harris 4-term), dužina = stepen dvojke. */
inline std::vector<double> powerSpectrum (const std::vector<float>& x)
{
    const size_t n = x.size();
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double t = 2.0 * std::numbers::pi * static_cast<double> (i) / static_cast<double> (n - 1);
        const double w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t);
        a[i] = x[i] * w;
    }
    fft (a);
    std::vector<double> p (n / 2);
    for (size_t k = 0; k < n / 2; ++k) p[k] = std::norm (a[k]);
    return p;
}

/** Odnos (dB) snage koja NIJE na harmonicima f0 prema snazi harmonika. Niže = manje aliasinga.
    Harmonik k·f0 ispod Nyquist-a broji se kao "željeni" signal (±halfWidth binova). */
inline double aliasToSignalDb (const std::vector<double>& p, double sampleRate, double f0, int halfWidth = 6)
{
    const size_t n2 = p.size();
    const double binHz = sampleRate / (2.0 * static_cast<double> (n2));
    std::vector<bool> harmonic (n2, false);
    for (double f = f0; f < sampleRate * 0.5; f += f0)
    {
        const long c = std::lround (f / binHz);
        for (long k = c - halfWidth; k <= c + halfWidth; ++k)
            if (k >= 0 && static_cast<size_t> (k) < n2) harmonic[static_cast<size_t> (k)] = true;
    }
    double sig = 0, alias = 0;
    for (size_t k = 3; k < n2; ++k) (harmonic[k] ? sig : alias) += p[k];   // preskoči DC binove
    return 10.0 * std::log10 (alias / sig);
}
} // namespace mf::test

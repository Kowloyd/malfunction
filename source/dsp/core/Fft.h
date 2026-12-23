#pragma once
// Radix-2 kompleksni FFT (iterativni), tabele se prave u prepare() za maksimalnu veličinu.
// Dovoljno brz za STFT od 512–4096 sa hop-om N/4 (≈ 100–400 transformacija u sekundi po kanalu).

#include <cmath>
#include <complex>
#include <vector>

namespace mf::dsp
{
class Fft
{
public:
    using C = std::complex<float>;

    void prepare (int maxSize)
    {
        maxN = 1;
        while (maxN < maxSize) maxN <<= 1;
        tw.resize (static_cast<size_t> (maxN / 2));
        for (int k = 0; k < maxN / 2; ++k)
        {
            const double a = -2.0 * 3.14159265358979323846 * k / maxN;
            tw[static_cast<size_t> (k)] = C (static_cast<float> (std::cos (a)), static_cast<float> (std::sin (a)));
        }
    }

    /** In-place; n mora biti stepen dvojke ≤ maxN. inverse = true daje NEskalirani inverzni FFT. */
    void transform (C* a, int n, bool inverse) const noexcept
    {
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (a[i], a[j]);
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const int step = maxN / len;
            for (int i = 0; i < n; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    C w = tw[static_cast<size_t> (k * step)];
                    if (inverse) w = std::conj (w);
                    const C u = a[i + k], v = a[i + k + len / 2] * w;
                    a[i + k] = u + v;
                    a[i + k + len / 2] = u - v;
                }
        }
    }

    int maxSize() const noexcept { return maxN; }

private:
    int maxN = 0;
    std::vector<C> tw;
};
} // namespace mf::dsp

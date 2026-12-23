#pragma once
// E1 filteri: Ladder (Huovilainen/TPT, tanh po stepenu), SVF (Zavalishin TPT), Diode (asimetrični ladder),
// Resonator (dva rezonantna bandpass-a). Svi: ograničena rezonanca, self-osc opciono, NaN zaštita.

#include "../core/Math.h"
#include "../core/Primitives.h"

namespace mf::dsp
{
enum class FilterType : int { Ladder = 0, Svf = 1, Diode = 2, Resonator = 3 };

class FilterBank
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept { s.fill (0.0f); svf1 = svf2 = {}; res1 = res2 = {}; }

    /** cutoff u Hz, reso 0..1, drive 0..1, slope24 = 4-polni / 12 dB kad je false, selfOsc dozvoljava k > 1. */
    void set (FilterType t, float cutoffHz, float reso, float drive, bool slope24, bool selfOsc) noexcept
    {
        type = t;
        fc = clamp (cutoffHz, 16.0f, static_cast<float> (sr * 0.45));
        r = clamp (reso, 0.0f, 1.0f);
        dr = 1.0f + 4.0f * clamp (drive, 0.0f, 1.0f);
        poles4 = slope24;
        selfOscOn = selfOsc;
        const float g = std::tan (kPi * fc / static_cast<float> (sr));
        G = g / (1.0f + g);
        gSvf = g;
        if (t == FilterType::Resonator)
        {
            gRes1 = g;
            gRes2 = std::tan (kPi * clamp (fc * 2.01f, 16.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr));
        }
    }

    float process (float x) noexcept
    {
        float y = 0.0f;
        switch (type)
        {
            case FilterType::Ladder: y = ladder (x, false); break;
            case FilterType::Diode:  y = ladder (x, true); break;
            case FilterType::Svf:    y = svf (x); break;
            case FilterType::Resonator: y = resonator (x); break;
        }
        if (isBad (y) || std::fabs (y) > 32.0f) { reset(); return 0.0f; }
        return y;
    }

private:
    float ladder (float x, bool diode) noexcept
    {
        // k: 0 … 3.6 (stabilno) ili do 4.15 (self-oscilacija, ograničena tanh-om)
        const float kMax = selfOscOn ? 4.15f : 3.6f;
        const float k = r * r * kMax;
        const float comp = 1.0f + 0.5f * k;   // gubitak basa pri rezonanci
        float u = fastTanh ((x * dr - k * (poles4 ? s[3] : s[1])) * (diode ? 1.15f : 1.0f));
        if (diode) u = u > 0.0f ? u : u * 0.85f;   // asimetrija diodnog lanca
        for (int i = 0; i < 4; ++i)
        {
            const float v = (u - s[static_cast<size_t> (i)]) * G;
            const float yy = v + s[static_cast<size_t> (i)];
            s[static_cast<size_t> (i)] = yy + v;
            u = diode ? fastTanh (yy * 1.05f) : yy;
        }
        return (poles4 ? u : s[1]) * comp / dr * (diode ? 1.2f : 1.0f);
    }

    struct SvfState { float ic1 = 0, ic2 = 0; };

    static float svfStep (SvfState& st, float x, float g, float k) noexcept
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - st.ic2, v1 = a1 * st.ic1 + a2 * v3, v2 = st.ic2 + a2 * st.ic1 + a3 * v3;
        st.ic1 = 2.0f * v1 - st.ic1;
        st.ic2 = 2.0f * v2 - st.ic2;
        return v2;
    }

    float svf (float x) noexcept
    {
        const float k = 2.0f - 1.98f * r * (selfOscOn ? 1.0f : 0.97f);
        const float in = fastTanh (x * dr) / std::min (dr, 2.0f);
        const float y = svfStep (svf1, in, gSvf, k);
        return poles4 ? svfStep (svf2, y, gSvf, 2.0f - 1.4f * r) : y;
    }

    float resonator (float x) noexcept
    {
        // dva bandpass-a: fc i 2.01·fc (blago neharmonijski), visok Q
        const float in = fastTanh (x * dr) / std::min (dr, 2.0f);
        const float q = 2.0f + 38.0f * r;
        auto bp = [&] (SvfState& st, float g) {
            const float k = 1.0f / q;
            const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            const float v3 = in - st.ic2, v1 = a1 * st.ic1 + a2 * v3, v2 = st.ic2 + a2 * st.ic1 + a3 * v3;
            st.ic1 = 2.0f * v1 - st.ic1;
            st.ic2 = 2.0f * v2 - st.ic2;
            return v1 * k;   // normalizovan bandpass
        };
        return (bp (res1, gRes1) + 0.6f * bp (res2, gRes2)) * 2.0f;
    }

    double sr = 48000.0;
    FilterType type = FilterType::Ladder;
    float fc = 1000, r = 0, dr = 1, G = 0.1f, gSvf = 0.1f, gRes1 = 0.1f, gRes2 = 0.2f;
    bool poles4 = true, selfOscOn = false;
    std::array<float, 4> s {};
    SvfState svf1, svf2, res1, res2;
};
} // namespace mf::dsp

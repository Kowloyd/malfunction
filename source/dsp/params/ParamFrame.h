#pragma once
// ParamFrame: vrijednosti svih parametara za jedan blok + normalizovani offseti modulacije.
// Makroi, State Engine i Chaos Mod Matrix svi upisuju u isti niz offseta (0..1 prostor odredišta),
// pa se modulacija uvijek ponaša isto bez obzira na jedinice parametra (Hz, ms, dB …).

#include <array>
#include <cmath>

#include "ParamIndex.h"

namespace mf::dsp
{
inline float paramNorm (pi::Id id, float v) noexcept
{
    const auto& m = pi::meta[id];
    if (m.max <= m.min) return 0.0f;
    if (m.log) return std::log (std::max (v, m.min) / m.min) / std::log (m.max / m.min);
    return (v - m.min) / (m.max - m.min);
}

inline float paramDenorm (pi::Id id, float n) noexcept
{
    const auto& m = pi::meta[id];
    n = n < 0.0f ? 0.0f : (n > 1.0f ? 1.0f : n);
    if (m.log) return m.min * std::pow (m.max / m.min, n);
    return m.min + n * (m.max - m.min);
}

struct ParamFrame
{
    std::array<float, pi::kCount> base {};    // vrijednosti iz hosta (realne jedinice)
    std::array<float, pi::kCount> offset {};  // normalizovani offseti (−1 … +1), računaju se po kontrolnom koraku

    ParamFrame() noexcept { resetToDefaults(); }

    void resetToDefaults() noexcept
    {
        for (int i = 0; i < pi::kCount; ++i) base[static_cast<size_t> (i)] = pi::meta[i].def;
        offset.fill (0.0f);
    }

    /** Sirova vrijednost (bez modulacije) — za diskretne parametre (izbori, prekidači, koraci). */
    float raw (pi::Id id) const noexcept { return base[static_cast<size_t> (id)]; }
    int choice (pi::Id id) const noexcept { return static_cast<int> (std::lround (base[static_cast<size_t> (id)])); }
    bool on (pi::Id id) const noexcept { return base[static_cast<size_t> (id)] > 0.5f; }

    /** Modulisana vrijednost (base + offset u normalizovanom prostoru). */
    float get (pi::Id id) const noexcept
    {
        const float o = offset[static_cast<size_t> (id)];
        if (o == 0.0f) return base[static_cast<size_t> (id)];
        return paramDenorm (id, paramNorm (id, base[static_cast<size_t> (id)]) + o);
    }

    /** Modulisana vrijednost sa dodatnim (npr. per-voice) offsetom. */
    float get (pi::Id id, float extraOffset) const noexcept
    {
        const float o = offset[static_cast<size_t> (id)] + extraOffset;
        if (o == 0.0f) return base[static_cast<size_t> (id)];
        return paramDenorm (id, paramNorm (id, base[static_cast<size_t> (id)]) + o);
    }

    float norm (pi::Id id) const noexcept { return paramNorm (id, get (id)); }
};
} // namespace mf::dsp

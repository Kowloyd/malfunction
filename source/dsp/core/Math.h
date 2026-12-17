#pragma once
// MALFUNCTION · mf_dsp — osnovne matematičke pomoćne funkcije (bez zavisnosti).

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>

namespace mf::dsp
{
inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 6.28318530717958647692f;

template <typename T>
constexpr T clamp (T x, T lo, T hi) noexcept { return x < lo ? lo : (x > hi ? hi : x); }

/** MIDI nota → Hz; a4 = referentni ton (cal.tune, 415–466 Hz). */
inline float noteToHz (float note, float a4 = 440.0f) noexcept
{
    return a4 * std::exp2 ((note - 69.0f) * (1.0f / 12.0f));
}

inline float centsToRatio (float cents) noexcept { return std::exp2 (cents * (1.0f / 1200.0f)); }

inline float dbToGain (float db) noexcept { return db <= -120.0f ? 0.0f : std::pow (10.0f, db * 0.05f); }

inline float gainToDb (float g) noexcept { return g <= 1.0e-6f ? -120.0f : 20.0f * std::log10 (g); }

/** true ako je x NaN ili ±Inf (bez oslanjanja na -ffast-math semantiku). */
inline bool isBad (float x) noexcept
{
    const auto u = std::bit_cast<std::uint32_t> (x);
    return (u & 0x7f800000u) == 0x7f800000u;
}
} // namespace mf::dsp

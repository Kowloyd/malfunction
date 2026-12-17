#pragma once
// Deterministički PRNG: xoshiro128** (Blackman & Vigna), inicijalizovan preko splitmix32.
// Isti seed → isti niz na svim platformama i kompajlerima (spec 7.3, 8).

#include <cstdint>

namespace mf::dsp
{
class Rng
{
public:
    explicit Rng (std::uint32_t seed = 0x9E3779B9u) noexcept { setSeed (seed); }

    void setSeed (std::uint32_t seed) noexcept
    {
        auto sm = seed;
        for (auto& w : s)
            w = splitmix32 (sm);
    }

    std::uint32_t nextU32() noexcept
    {
        const auto result = rotl (s[1] * 5u, 7) * 9u;
        const auto t = s[1] << 9;
        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];
        s[2] ^= t;
        s[3] = rotl (s[3], 11);
        return result;
    }

    /** [0, 1) sa 24 bita preciznosti. */
    float uniform() noexcept { return static_cast<float> (nextU32() >> 8) * (1.0f / 16777216.0f); }

    /** [-1, 1) */
    float bipolar() noexcept { return uniform() * 2.0f - 1.0f; }

    /** cijeli broj u [0, n) */
    std::uint32_t below (std::uint32_t n) noexcept
    {
        return static_cast<std::uint32_t> ((static_cast<std::uint64_t> (nextU32()) * n) >> 32);
    }

private:
    static constexpr std::uint32_t rotl (std::uint32_t x, int k) noexcept { return (x << k) | (x >> (32 - k)); }

    static std::uint32_t splitmix32 (std::uint32_t& x) noexcept
    {
        auto z = (x += 0x9E3779B9u);
        z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
        z = (z ^ (z >> 13)) * 0xC2B2AE35u;
        return z ^ (z >> 16);
    }

    std::uint32_t s[4] {};
};
} // namespace mf::dsp

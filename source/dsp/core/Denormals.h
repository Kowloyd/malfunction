#pragma once
// RAII: uključuje flush-to-zero / denormals-are-zero za trajanje obrade bloka.
// x86/x64: MXCSR (FTZ + DAZ). ARM64 (Apple Silicon): FPCR.FZ. Ostalo: bez efekta.

#include <cstdint>

#if defined(__SSE__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1)
 #include <immintrin.h>
 #define MF_DENORMALS_X86 1
#elif defined(__aarch64__) || defined(_M_ARM64)
 #define MF_DENORMALS_ARM64 1
 #if defined(_MSC_VER) && ! defined(__clang__)
  #include <intrin.h>
 #endif
#endif

namespace mf::dsp
{
class ScopedFlushDenormals
{
public:
    ScopedFlushDenormals() noexcept
    {
#if MF_DENORMALS_X86
        saved = _mm_getcsr();
        _mm_setcsr (static_cast<unsigned int> (saved) | 0x8040u); // FTZ (bit 15) | DAZ (bit 6)
#elif MF_DENORMALS_ARM64
        saved = readFpcr();
        writeFpcr (saved | (std::uint64_t { 1 } << 24)); // FZ
#endif
    }

    ~ScopedFlushDenormals() noexcept
    {
#if MF_DENORMALS_X86
        _mm_setcsr (static_cast<unsigned int> (saved));
#elif MF_DENORMALS_ARM64
        writeFpcr (saved);
#endif
    }

    ScopedFlushDenormals (const ScopedFlushDenormals&) = delete;
    ScopedFlushDenormals& operator= (const ScopedFlushDenormals&) = delete;

private:
#if MF_DENORMALS_ARM64
    static std::uint64_t readFpcr() noexcept
    {
 #if defined(_MSC_VER) && ! defined(__clang__)
        return static_cast<std::uint64_t> (_ReadStatusReg (ARM64_FPCR));
 #else
        std::uint64_t v;
        asm volatile ("mrs %0, fpcr" : "=r"(v));
        return v;
 #endif
    }

    static void writeFpcr (std::uint64_t v) noexcept
    {
 #if defined(_MSC_VER) && ! defined(__clang__)
        _WriteStatusReg (ARM64_FPCR, static_cast<__int64> (v));
 #else
        asm volatile ("msr fpcr, %0" : : "r"(v));
 #endif
    }
#endif

    [[maybe_unused]] std::uint64_t saved = 0;
};
} // namespace mf::dsp

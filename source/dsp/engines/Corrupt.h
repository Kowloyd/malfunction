#pragma once
// E3 — Digital Corrupt (globalni sloj), 12 modula:
//  1 bit depth · 2 S/R reduce · 3 dropout · 4 buffer glitch · 5 wavefold · 6 spectral freeze · 7 spectral smear
//  8 freq shift · 9 phase disruption · 10 artifacts · 11 data loss · 12 spectral collapse
// Spektralni moduli (6, 7, 11, 12) dijele JEDAN STFT po kanalu (veličina iz dsp.fft, hop N/4).
// Izlaz prolazi kroz peak guard (−0.3 dBFS) kad je e3.guard uključen.

#include <array>
#include <complex>
#include <vector>

#include "../core/Fft.h"
#include "../core/Primitives.h"
#include "../core/Rng.h"
#include "../params/ParamFrame.h"

namespace mf::dsp
{
class Corrupt
{
public:
    static constexpr int kMaxFft = 4096;

    void prepare (double sampleRate);
    void reset (std::uint32_t seed) noexcept;
    void control (const ParamFrame& f) noexcept;
    void process (float inL, float inR, float& outL, float& outR) noexcept;

private:
    struct Hilbert   // dva lanca allpass filtera (Olli Niemitalo), ~90° razlike faze 20 Hz–20 kHz
    {
        std::array<float, 4> a1 {}, a2 {};
        std::array<float, 8> x1 {}, y1 {}, x2 {}, y2 {};
        float delayed = 0;
        void reset() noexcept { x1.fill (0); y1.fill (0); x2.fill (0); y2.fill (0); delayed = 0; }
        void process (float x, float& re, float& im) noexcept;
    };

    struct Spectral
    {
        std::vector<float> inFifo, outAccum, frozen, smeared;
        std::vector<std::complex<float>> frame;
        int fifoPos = 0, outPos = 0, hopCounter = 0;
        double frozenPhase = 0;
    };

    void spectralFrame (Spectral& s, int n) noexcept;
    float spectralProcess (Spectral& s, float x) noexcept;

    double sr = 48000.0;
    Rng rng;
    Fft fft;
    std::vector<float> window;
    std::array<Spectral, 2> spec;
    int fftSize = 2048, winSize = 0;
    float spectralMix = 0, spectralTarget = 0;

    // vremenski moduli
    float holdL = 0, holdR = 0;
    double holdPhase = 0;
    std::array<Hilbert, 2> hil;
    double shiftPhase = 0;
    std::array<std::array<float, 12>, 2> apState {};   // 6 allpass stepeni × (x1, y1)
    float apLfo = 0, apLfoTgt = 0;
    std::vector<float> stutL, stutR;
    int stutW = 0, stutLen = 0, stutPos = 0, stutLeft = 0, stutStart = 0;
    float dropGain = 1, dropTarget = 1;
    int dropCount = 0;
    int artifLeft = 0;
    float artifAmp = 0;

    struct Ctl
    {
        bool bits = true, rate = true, drop = true, glitch = true, fold = true, sfreeze = true, smear = true, shift = true,
             phase = true, artif = true, loss = true, collapse = true, guard = true;
        float bitsV = 24, rateV = 0, dropV = 0, glitchV = 0, foldV = 0, sfreezeV = 0, smearV = 0, shiftV = 0, phaseV = 0,
              artifV = 0, lossV = 0, collapseV = 0, mix = 1;
        int fft = 2048;
    } c;
};
} // namespace mf::dsp

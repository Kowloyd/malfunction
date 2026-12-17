#pragma once
// Band-limited oscilator: PolyBLEP (saw, square, pulse) i PolyBLAMP (triangle).
// Faza se akumulira u double → nema drift-a frekvencije ni pri dugim notama.

#include "../core/Math.h"

namespace mf::dsp
{
enum class Wave : int { Saw = 0, Square = 1, Triangle = 2, Sine = 3, Pulse = 4 };

class PolyBlepOscillator
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; setFrequency (freq); }

    void reset (double startPhase = 0.0) noexcept { phase = startPhase - static_cast<double> (static_cast<long long> (startPhase)); }

    void setWave (Wave w) noexcept { wave = w; }

    void setFrequency (float hz) noexcept
    {
        freq = hz;
        // ograničeno ispod Nyquist-a: na dt ≥ 0.5 PolyBLEP korekcije se preklapaju
        inc = clamp (static_cast<double> (hz) / sr, 0.0, 0.49);
    }

    /** širina impulsa 0.05–0.95, koristi se za Wave::Pulse */
    void setPulseWidth (float pw) noexcept { pulseWidth = clamp (pw, 0.05f, 0.95f); }

    double getPhase() const noexcept { return phase; }

    float process() noexcept
    {
        const auto t = static_cast<float> (phase);
        const auto dt = static_cast<float> (inc);
        float y = 0.0f;

        switch (wave)
        {
            case Wave::Saw:
                y = 2.0f * t - 1.0f - blep (t, dt);
                break;

            case Wave::Square:
            case Wave::Pulse:
            {
                const float pw = wave == Wave::Square ? 0.5f : pulseWidth;
                float t2 = t - pw;
                if (t2 < 0.0f) t2 += 1.0f;
                y = (t < pw ? 1.0f : -1.0f) + blep (t, dt) - blep (t2, dt);
                // DC korekcija za asimetrični impuls
                y -= 2.0f * pw - 1.0f;
                break;
            }

            case Wave::Triangle:
            {
                // naivni trougao: minimum na t=0, maksimum na t=0.5; nagib ±4 po periodu
                y = 1.0f - 4.0f * std::fabs (t - 0.5f);
                float t2 = t + 0.5f;
                if (t2 >= 1.0f) t2 -= 1.0f;
                // promjena nagiba po odbirku je ±8·dt; blamp() je integral BLEP-a za skok visine 2,
                // pa je faktor 8·dt / 2 = 4·dt (provjereno testom aliasinga: −35 dB → −46 dB)
                y += 4.0f * dt * (blamp (t, dt) - blamp (t2, dt));
                break;
            }

            case Wave::Sine:
                y = std::sin (kTwoPi * t);
                break;
        }

        phase += inc;
        if (phase >= 1.0) phase -= 1.0;
        return y;
    }

    /** PolyBLEP rezidual (2 odbirka) za skok od −2 (normalizovan na skok jedinične visine × 2). */
    static float blep (float t, float dt) noexcept
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    /** PolyBLAMP rezidual (integral PolyBLEP-a) za jediničnu promjenu nagiba po odbirku. */
    static float blamp (float t, float dt) noexcept
    {
        if (t < dt)
        {
            t = t / dt - 1.0f;
            return -(1.0f / 3.0f) * t * t * t;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt + 1.0f;
            return (1.0f / 3.0f) * t * t * t;
        }
        return 0.0f;
    }

private:
    double sr = 48000.0, phase = 0.0, inc = 0.0;
    float freq = 440.0f, pulseWidth = 0.5f;
    Wave wave = Wave::Saw;
};
} // namespace mf::dsp

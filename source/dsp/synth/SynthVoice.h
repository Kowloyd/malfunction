#pragma once
// Jedan glas faze 1: PolyBLEP oscilator → VCA (ADSR), glide, unison detune/pan.
// U fazi 2 ovdje ulazi kompletan E1 lanac (nelinearni model, filteri, oversampling).

#include "../core/Math.h"
#include "../core/Rng.h"
#include "../env/Adsr.h"
#include "../osc/PolyBlepOscillator.h"
#include "SynthParams.h"

namespace mf::dsp
{
class SynthVoice
{
public:
    void prepare (double sampleRate, int voiceIndex) noexcept
    {
        sr = sampleRate;
        osc.prepare (sampleRate);
        env.prepare (sampleRate);
        rng.setSeed (0xA5A5u + static_cast<std::uint32_t> (voiceIndex) * 7919u);
        reset();
    }

    void reset() noexcept
    {
        env.reset();
        active = false;
        osc.reset (rng.uniform());
    }

    void start (int newNote, float vel, int uIndex, int uCount, bool glideFromCurrent) noexcept
    {
        const bool wasActive = active;
        note = newNote;
        velocity = vel;
        targetPitch = static_cast<float> (newNote);
        unisonPos = uCount > 1 ? (static_cast<float> (uIndex) / static_cast<float> (uCount - 1)) * 2.0f - 1.0f : 0.0f;
        unisonGain = 1.0f / std::sqrt (static_cast<float> (uCount));
        if (! wasActive || ! glideFromCurrent)
            currentPitch = targetPitch;
        if (! wasActive)
            osc.reset (rng.uniform());   // slobodna faza (analogno ponašanje); deterministički seed po glasu
        env.noteOn();                     // retrigger od trenutnog nivoa → bez klika pri krađi glasa
        active = true;
    }

    void retarget (int newNote, float vel) noexcept
    {
        note = newNote;
        velocity = vel;
        targetPitch = static_cast<float> (newNote);
    }

    void release() noexcept { env.noteOff(); }

    bool isActive() const noexcept { return active; }
    int getNote() const noexcept { return note; }

    /** Dodaje izlaz u L/R. Vraća false kad je glas utihnuo (za alokator). */
    bool render (float* L, float* R, int numSamples, const SynthParams& p, float bendSemitones) noexcept
    {
        if (! active) return false;

        env.setParameters (p.attackMs, p.decayMs, p.sustain, p.releaseMs);
        osc.setWave (p.wave);
        osc.setPulseWidth (p.pulseWidth);

        const float glideCoeff = p.glideMs <= 0.0f ? 1.0f
                               : 1.0f - std::exp (-1.0f / (p.glideMs * 0.001f * static_cast<float> (sr) / 4.6f));
        const float unisonCents = unisonPos * p.unisonDetune * 50.0f;
        const float pan = 0.5f + 0.5f * unisonPos * p.unisonSpread;               // 0 … 1
        const float gL = std::cos (pan * kPi * 0.5f), gR = std::sin (pan * kPi * 0.5f);
        const float gain = 0.25f * p.oscLevel * velocity * unisonGain;            // 0.25 = headroom za polifoniju
        const float offset = static_cast<float> (p.octave * 12) + p.detuneSemitones + bendSemitones + unisonCents * 0.01f;

        for (int i = 0; i < numSamples; ++i)
        {
            currentPitch += (targetPitch - currentPitch) * glideCoeff;
            osc.setFrequency (noteToHz (currentPitch + offset, p.a4Hz));
            const float y = osc.process() * env.process() * gain;
            L[i] += y * gL;
            R[i] += y * gR;
        }

        if (! env.isActive())
            active = false;
        return active;
    }

private:
    PolyBlepOscillator osc;
    Adsr env;
    Rng rng;
    double sr = 48000.0;
    float currentPitch = 60.0f, targetPitch = 60.0f, velocity = 1.0f, unisonPos = 0.0f, unisonGain = 1.0f;
    int note = -1;
    bool active = false;
};
} // namespace mf::dsp

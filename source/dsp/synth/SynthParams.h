#pragma once
// Snimak parametara koje SynthCore koristi u jednom bloku (faza 1: osnovni oscilator engine).
// Plugin sloj ga puni iz APVTS-a jednom po bloku; DSP ne zna za JUCE.

#include "../osc/PolyBlepOscillator.h"
#include "../voice/VoiceAllocator.h"

namespace mf::dsp
{
struct SynthParams
{
    // OSC A (e1.oscA.*)
    Wave wave = Wave::Saw;
    int octave = 0;              // −3 … +3
    float detuneSemitones = 0.0f;
    float pulseWidth = 0.5f;
    float oscLevel = 0.8f;       // 0 … 1

    // AMP ENV (amp.*) — ms / 0…1
    float attackMs = 3.0f, decayMs = 400.0f, sustain = 0.7f, releaseMs = 500.0f;

    // VOICE (voice.*)
    VoiceMode mode = VoiceMode::Poly;
    int maxVoices = 16;
    int unison = 1;
    float unisonDetune = 0.2f;   // 0 … 1 → do ±50 centi
    float unisonSpread = 0.5f;   // stereo širina unisona 0 … 1
    float glideMs = 0.0f;
    bool legato = false;
    int pitchBendRange = 2;      // polutonova

    // GLOBAL
    float a4Hz = 440.0f;         // cal.tune
    float masterDb = 0.0f;       // master.level
};
} // namespace mf::dsp

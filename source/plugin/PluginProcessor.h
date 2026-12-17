#pragma once

#include <array>
#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>

#include "app/ParamLayout.h"
#include "dsp/synth/SynthCore.h"

namespace mf
{
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();
    ~PluginProcessor() override = default;

    // --- AudioProcessor --------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Init"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- za editor -------------------------------------------------------
    juce::AudioProcessorValueTreeState& getApvts() noexcept { return apvts; }
    app::StateParams& getStateParams() noexcept { return stateParams; }

    float getPeakL() const noexcept { return peakL.load (std::memory_order_relaxed); }
    float getPeakR() const noexcept { return peakR.load (std::memory_order_relaxed); }
    int getActiveVoices() const noexcept { return activeVoices.load (std::memory_order_relaxed); }
    double getCpuLoad() const { return loadMeasurer.getLoadAsPercentage(); }

    /** Veličina editora (čuva se u stanju projekta). */
    int editorWidth = 1396, editorHeight = 900;

private:
    void readParams (dsp::SynthParams& p) const noexcept;
    float get (const std::atomic<float>* a, float fallback) const noexcept { return a ? a->load (std::memory_order_relaxed) : fallback; }

    juce::AudioProcessorValueTreeState apvts;
    app::StateParams stateParams;
    dsp::SynthCore core;

    // keširani pokazivači na parametre faze 1 (čitaju se jednom po bloku)
    struct Cache
    {
        const std::atomic<float>* wave {}, * oct {}, * detune {}, * pw {}, * level {};
        const std::atomic<float>* a {}, * d {}, * s {}, * r {};
        const std::atomic<float>* uDetune {}, * uSpread {}, * glide {}, * pbRange {}, * legato {}, * tune {}, * master {};
        const std::atomic<float>* mode {}, * poly {}, * unison {}, * power {};
    } cache;

    std::array<dsp::MidiEvent, 4096> midiEvents {};
    juce::AudioProcessLoadMeasurer loadMeasurer;
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };
    std::atomic<int> activeVoices { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
} // namespace mf

#pragma once

#include <array>
#include <atomic>
#include <functional>
#include <optional>

#include <juce_audio_processors/juce_audio_processors.h>

#include "app/ParamLayout.h"
#include "app/PresetManager.h"
#include "dsp/MalfunctionEngine.h"
#include "dsp/core/Primitives.h"

namespace mf
{
/** Audio nit: samo MalfunctionEngine + lock-free razmjena. Sve ostalo (preseti, MIDI learn) na message niti. */
class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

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
    double getTailLengthSeconds() const override { return 12.0; }   // reverb freeze/feedback repovi

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return currentPresetName; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- za editor (message nit) -------------------------------------------
    juce::AudioProcessorValueTreeState& getApvts() noexcept { return apvts; }
    app::StateParams& getStateParams() noexcept { return stateParams; }
    app::PresetManager& getPresets() noexcept { return presets; }

    /** Postavlja jedan parametar (APVTS ili StateParams) u realnim jedinicama. */
    void setParamValue (const juce::String& id, float value, bool notifyHost = true);
    float getParamValue (int tableIndex) const noexcept;

    const dsp::Pattern& getPattern() const noexcept { return uiPattern; }
    void setPattern (const dsp::Pattern& p);
    void setLane (int lane, const dsp::Pattern::Lane& steps);

    int getPresetIndex() const noexcept { return presetIndex; }
    bool loadPreset (int index);
    int saveCurrentPreset (int targetSlot, const juce::String& name);   // vraća slot ili −1
    app::PresetData captureCurrent (const juce::String& name) const;
    void applyPreset (const app::PresetData& d, bool includeGlobals = false);
    void toggleAB();

    void requestAudition (int lane) noexcept { auditionLane.store (lane, std::memory_order_relaxed); }

    // MIDI learn (spec 10.4): GUI dodir kontrole dok je LEARN uključen
    void setLearnEnabled (bool on) noexcept { learnEnabled = on; if (! on) learnTarget = {}; }
    bool isLearnEnabled() const noexcept { return learnEnabled; }
    void armLearn (const juce::String& id) { if (learnEnabled) learnTarget = id; }
    void clearMidiMap() { for (auto& s : ccMap) s = {}; }
    std::function<void (int cc, const juce::String& id)> onLearned;   // editor prikazuje potvrdu

    struct Status { float peakL = 0, peakR = 0, fb = 0, gr = 0; int voices = 0, step = -1, state = 0; bool running = false; };
    Status getStatus() const noexcept;
    double getCpuLoad() const { return loadMeasurer.getLoadAsPercentage(); }
    /** Poslednjih kScope odbiraka izlaza (mono, decimirano ×4). Vraća false ako nema novog. */
    static constexpr int kScope = 256;
    bool readScope (std::array<float, kScope>& out);

    /** Veličina editora (čuva se u stanju projekta). */
    int editorWidth = 1396, editorHeight = 900;

private:
    void timerCallback() override;   // MIDI learn / CC mapiranje

    juce::AudioProcessorValueTreeState apvts;
    app::StateParams stateParams;
    app::PresetManager presets;
    dsp::MalfunctionEngine engine;

    // tabela pokazivača u redoslijedu dsp::pi (APVTS raw vrijednost ili StateParams atomik)
    std::array<const std::atomic<float>*, dsp::pi::kCount> paramPtr {};
    std::array<juce::RangedAudioParameter*, dsp::pi::kCount> apvtsParam {};

    dsp::Pattern uiPattern;
    dsp::TripleBuffer<dsp::Pattern> patternBuf;
    dsp::TripleBuffer<std::array<float, kScope>> scopeBuf;
    std::array<float, kScope * 4> scopeRing {};
    int scopePos = 0;

    std::array<dsp::MidiEvent, 4096> midiEvents {};
    juce::AudioProcessLoadMeasurer loadMeasurer;
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f }, fbLoop { 0.0f }, grDb { 0.0f };
    std::atomic<int> activeVoices { 0 }, seqStep { -1 }, machineState { 0 }, auditionLane { -1 };
    std::atomic<bool> seqRunning { false };

    // CC FIFO audio → message nit
    juce::AbstractFifo ccFifo { 512 };
    std::array<std::uint16_t, 512> ccData {};
    std::array<juce::String, 128> ccMap;
    juce::String learnTarget;
    bool learnEnabled = false;

    int presetIndex = 0;
    juce::String currentPresetName { "INIT" };
    std::optional<app::PresetData> abOther;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
} // namespace mf

#pragma once
// Editor: WebView GUI (gui/ iz BinaryData) ili, kad je MF_WEB_GUI=0, generički JUCE editor.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <array>
#include <set>
#include <vector>

#include "PluginProcessor.h"

namespace mf
{
#if MF_WEB_GUI

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void resized() override;

    static constexpr int kBaseWidth = 1396, kBaseHeight = 900;   // 7U, zoom 100 %

private:
    void timerCallback() override;
    void handleMessage (const juce::var& message);
    void send (const juce::var& message);
    void sendFullState();
    void sendPresetList();
    void sendPattern (int lane = -1);
    void sendPresetIndex();
    void handleAction (const juce::var& m);
    void handleSeq (const juce::var& m);
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url) const;
    static juce::WebBrowserComponent::Options makeOptions (PluginEditor& self);

    PluginProcessor& processor;
    std::vector<juce::RangedAudioParameter*> params;
    std::vector<float> lastSent;                 // poslednja vrijednost poslata u GUI (realne jedinice)
    std::set<juce::String> activeGestures;
    bool uiReady = false;
    int tick = 0, lastStep = -2, lastState = -1;
    std::array<float, PluginProcessor::kScope> scope {};
    std::unique_ptr<juce::FileChooser> chooser;
    juce::WebBrowserComponent browser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

#else

class PluginEditor final : public juce::GenericAudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor& p) : juce::GenericAudioProcessorEditor (p) { setSize (720, 600); }
};

#endif
} // namespace mf

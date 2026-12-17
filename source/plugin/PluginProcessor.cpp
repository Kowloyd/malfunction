#include "PluginProcessor.h"

#include "PluginEditor.h"
#include "app/ParamIds.h"

namespace mf
{
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MALFUNCTION", app::createParameterLayout())
{
    const auto p = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    const auto s = [this] (const char* id) { return stateParams.raw (id); };

    cache.wave = p (pid::e1_oscA_wave);     cache.oct = p (pid::e1_oscA_oct);
    cache.detune = p (pid::e1_oscA_detune); cache.pw = p (pid::e1_oscA_pw);     cache.level = p (pid::e1_oscA_level);
    cache.a = p (pid::amp_a); cache.d = p (pid::amp_d); cache.s = p (pid::amp_s); cache.r = p (pid::amp_r);
    cache.uDetune = p (pid::voice_uDetune); cache.uSpread = p (pid::voice_uSpread); cache.glide = p (pid::voice_glide);
    cache.pbRange = p (pid::voice_pbRange); cache.legato = p (pid::env_legato);    cache.tune = p (pid::cal_tune);
    cache.master = p (pid::master_level);
    cache.mode = s (pid::voice_mode); cache.poly = s (pid::voice_poly); cache.unison = s (pid::voice_unison); cache.power = s (pid::power);

    // Svaki parametar faze 1 mora postojati — inače je tabela neusklađena sa kodom.
    jassert (cache.wave && cache.a && cache.master && cache.mode && cache.poly && cache.unison && cache.power);
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    core.prepare (sampleRate, samplesPerBlock);
    loadMeasurer.reset (sampleRate, samplesPerBlock);
    dsp::SynthParams sp;
    readParams (sp);
    core.setParams (sp);
}

void PluginProcessor::readParams (dsp::SynthParams& p) const noexcept
{
    p.wave = static_cast<dsp::Wave> (juce::jlimit (0, 4, juce::roundToInt (get (cache.wave, 0.0f))));
    p.octave = juce::roundToInt (get (cache.oct, 0.0f));
    p.detuneSemitones = get (cache.detune, 0.0f);
    p.pulseWidth = get (cache.pw, 0.5f);
    p.oscLevel = get (cache.level, 0.8f);
    p.attackMs = get (cache.a, 3.0f);
    p.decayMs = get (cache.d, 400.0f);
    p.sustain = get (cache.s, 0.7f);
    p.releaseMs = get (cache.r, 500.0f);
    p.unisonDetune = get (cache.uDetune, 0.2f);
    p.unisonSpread = get (cache.uSpread, 0.5f);
    p.glideMs = get (cache.glide, 0.0f);
    p.pitchBendRange = juce::roundToInt (get (cache.pbRange, 2.0f));
    p.legato = get (cache.legato, 0.0f) > 0.5f;
    p.a4Hz = get (cache.tune, 440.0f);
    p.masterDb = get (cache.master, 0.0f);
    p.mode = static_cast<dsp::VoiceMode> (juce::jlimit (0, 2, juce::roundToInt (get (cache.mode, 0.0f))));
    p.maxVoices = juce::roundToInt (get (cache.poly, 16.0f));
    p.unison = juce::roundToInt (get (cache.unison, 1.0f));
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::AudioProcessLoadMeasurer::ScopedTimer timer (loadMeasurer, buffer.getNumSamples());
    const juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // MIDI → platformski nezavisni događaji (fiksni niz, bez alokacije)
    size_t count = 0;
    for (const auto meta : midi)
    {
        if (count >= midiEvents.size()) break;
        const auto m = meta.getMessage();
        const int at = juce::jlimit (0, n - 1, meta.samplePosition);
        dsp::MidiEvent e;
        e.sampleOffset = at;
        e.channel = static_cast<std::uint8_t> (juce::jmax (1, m.getChannel()));
        if (m.isNoteOn()) { e.type = dsp::MidiEvent::Type::NoteOn; e.data1 = static_cast<std::uint8_t> (m.getNoteNumber()); e.data2 = m.getVelocity(); }
        else if (m.isNoteOff()) { e.type = dsp::MidiEvent::Type::NoteOff; e.data1 = static_cast<std::uint8_t> (m.getNoteNumber()); }
        else if (m.isController()) { e.type = dsp::MidiEvent::Type::Controller; e.data1 = static_cast<std::uint8_t> (m.getControllerNumber()); e.data2 = static_cast<std::uint8_t> (m.getControllerValue()); }
        else if (m.isPitchWheel()) { e.type = dsp::MidiEvent::Type::PitchBend; e.bend = static_cast<std::int16_t> (m.getPitchWheelValue() - 8192); }
        else if (m.isChannelPressure()) { e.type = dsp::MidiEvent::Type::ChannelPressure; e.data2 = static_cast<std::uint8_t> (m.getChannelPressureValue()); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { e.type = dsp::MidiEvent::Type::AllNotesOff; }
        else continue;
        midiEvents[count++] = e;
    }

    dsp::SynthParams sp;
    readParams (sp);
    core.setParams (sp);

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    core.render (L, R, n, std::span<const dsp::MidiEvent> (midiEvents.data(), count));

    if (get (cache.power, 1.0f) < 0.5f)
        buffer.clear();

    peakL.store (buffer.getMagnitude (0, 0, n), std::memory_order_relaxed);
    peakR.store (buffer.getNumChannels() > 1 ? buffer.getMagnitude (1, 0, n) : peakL.load(), std::memory_order_relaxed);
    activeVoices.store (core.activeVoiceCount(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    stateParams.writeTo (state);
    state.setProperty ("editorWidth", editorWidth, nullptr);
    state.setProperty ("editorHeight", editorHeight, nullptr);
    state.setProperty ("formatVersion", 1, nullptr);
    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    const auto tree = juce::ValueTree::fromXml (*xml);
    stateParams.readFrom (tree);
    editorWidth = tree.getProperty ("editorWidth", 1396);
    editorHeight = tree.getProperty ("editorHeight", 900);
    auto copy = tree.createCopy();
    copy.removeChild (copy.getChildWithName ("STATE"), nullptr);
    apvts.replaceState (copy);
}
} // namespace mf

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new mf::PluginProcessor(); }

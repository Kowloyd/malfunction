#include "PluginProcessor.h"

#include "PluginEditor.h"
#include "dsp/rhythm/PatternCodec.h"

namespace mf
{
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MALFUNCTION", app::createParameterLayout())
{
    // Tabela parametara i dsp::pi indeks su generisani istim skriptom, istim redoslijedom.
    const auto table = app::paramTable();
    jassert (static_cast<int> (table.size()) == dsp::pi::kCount);
    for (int i = 0; i < dsp::pi::kCount && i < static_cast<int> (table.size()); ++i)
    {
        const auto& info = table[static_cast<size_t> (i)];
        if (info.scope == app::Scope::Automate)
        {
            paramPtr[static_cast<size_t> (i)] = apvts.getRawParameterValue (info.id);
            apvtsParam[static_cast<size_t> (i)] = apvts.getParameter (info.id);
        }
        else
        {
            paramPtr[static_cast<size_t> (i)] = stateParams.raw (info.id);
        }
        jassert (paramPtr[static_cast<size_t> (i)] != nullptr);
    }

    // početni pattern: isti generator kao GUI dugme GENERATE (seed iz gen.seed)
    dsp::PatternGenerator::Settings s;
    dsp::PatternGenerator::generate (uiPattern, s);
    setPattern (uiPattern);
    startTimerHz (30);
}

PluginProcessor::~PluginProcessor() { stopTimer(); }

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, juce::jmax (32, samplesPerBlock));
    auto& f = engine.params();
    for (int i = 0; i < dsp::pi::kCount; ++i)
        f.base[static_cast<size_t> (i)] = paramPtr[static_cast<size_t> (i)] ? paramPtr[static_cast<size_t> (i)]->load (std::memory_order_relaxed) : dsp::pi::meta[i].def;
    engine.reset();
    engine.setPattern (uiPattern);
    loadMeasurer.reset (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

float PluginProcessor::getParamValue (int i) const noexcept
{
    const auto* p = paramPtr[static_cast<size_t> (i)];
    return p != nullptr ? p->load (std::memory_order_relaxed) : dsp::pi::meta[i].def;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::AudioProcessLoadMeasurer::ScopedTimer timer (loadMeasurer, buffer.getNumSamples());
    const int n = buffer.getNumSamples();
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
    if (n <= 0) return;

    // parametri: jedan snimak svih 670 vrijednosti po bloku
    auto& f = engine.params();
    for (int i = 0; i < dsp::pi::kCount; ++i)
        f.base[static_cast<size_t> (i)] = getParamValue (i);

    if (patternBuf.acquire()) engine.setPattern (patternBuf.readBuffer());
    if (const int lane = auditionLane.exchange (-1, std::memory_order_relaxed); lane >= 0) engine.audition (lane);

    // MIDI → platformski nezavisni događaji (fiksni niz, bez alokacije)
    size_t count = 0;
    for (const auto meta : midi)
    {
        if (count >= midiEvents.size()) break;
        const auto m = meta.getMessage();
        dsp::MidiEvent e;
        e.sampleOffset = juce::jlimit (0, n - 1, meta.samplePosition);
        e.channel = static_cast<std::uint8_t> (juce::jmax (1, m.getChannel()));
        if (m.isNoteOn()) { e.type = dsp::MidiEvent::Type::NoteOn; e.data1 = static_cast<std::uint8_t> (m.getNoteNumber()); e.data2 = m.getVelocity(); }
        else if (m.isNoteOff()) { e.type = dsp::MidiEvent::Type::NoteOff; e.data1 = static_cast<std::uint8_t> (m.getNoteNumber()); }
        else if (m.isController())
        {
            e.type = dsp::MidiEvent::Type::Controller;
            e.data1 = static_cast<std::uint8_t> (m.getControllerNumber());
            e.data2 = static_cast<std::uint8_t> (m.getControllerValue());
            const auto scope = ccFifo.write (1);
            if (scope.blockSize1 > 0) ccData[static_cast<size_t> (scope.startIndex1)] = static_cast<std::uint16_t> ((e.data1 << 8) | e.data2);
        }
        else if (m.isPitchWheel()) { e.type = dsp::MidiEvent::Type::PitchBend; e.bend = static_cast<std::int16_t> (m.getPitchWheelValue() - 8192); }
        else if (m.isChannelPressure()) { e.type = dsp::MidiEvent::Type::ChannelPressure; e.data2 = static_cast<std::uint8_t> (m.getChannelPressureValue()); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { e.type = dsp::MidiEvent::Type::AllNotesOff; }
        else continue;
        midiEvents[count++] = e;
    }

    // host transport
    dsp::Transport tr;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            tr.hostPlaying = pos->getIsPlaying();
            if (const auto ppq = pos->getPpqPosition()) tr.ppq = *ppq;
            if (const auto bpm = pos->getBpm()) tr.bpm = *bpm;
        }

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    engine.process (L, R, n, std::span<const dsp::MidiEvent> (midiEvents.data(), count), tr, ! isNonRealtime());

    // osciloskop (mono, ×4 decimacija)
    for (int i = 0; i < n; i += 4)
    {
        scopeRing[static_cast<size_t> (scopePos)] = 0.5f * (L[i] + R[i]);
        scopePos = (scopePos + 1) % kScope;
    }
    auto& sb = scopeBuf.writeBuffer();
    for (int i = 0; i < kScope; ++i) sb[static_cast<size_t> (i)] = scopeRing[static_cast<size_t> ((scopePos + i) % kScope)];
    scopeBuf.publish();

    const auto& st = engine.status();
    peakL.store (buffer.getMagnitude (0, 0, n), std::memory_order_relaxed);
    peakR.store (buffer.getNumChannels() > 1 ? buffer.getMagnitude (1, 0, n) : peakL.load(), std::memory_order_relaxed);
    activeVoices.store (st.activeVoices, std::memory_order_relaxed);
    seqStep.store (st.seqStep, std::memory_order_relaxed);
    seqRunning.store (st.seqRunning, std::memory_order_relaxed);
    machineState.store (st.machineState, std::memory_order_relaxed);
    fbLoop.store (st.fbLoop, std::memory_order_relaxed);
    grDb.store (st.grDb, std::memory_order_relaxed);
}

PluginProcessor::Status PluginProcessor::getStatus() const noexcept
{
    Status s;
    s.peakL = peakL.load (std::memory_order_relaxed);
    s.peakR = peakR.load (std::memory_order_relaxed);
    s.fb = fbLoop.load (std::memory_order_relaxed);
    s.gr = grDb.load (std::memory_order_relaxed);
    s.voices = activeVoices.load (std::memory_order_relaxed);
    s.step = seqStep.load (std::memory_order_relaxed);
    s.state = machineState.load (std::memory_order_relaxed);
    s.running = seqRunning.load (std::memory_order_relaxed);
    return s;
}

bool PluginProcessor::readScope (std::array<float, kScope>& out)
{
    if (! scopeBuf.acquire()) return false;
    out = scopeBuf.readBuffer();
    return true;
}

// ------------------------------------------------------------------ parametri / pattern (message nit)
void PluginProcessor::setParamValue (const juce::String& id, float value, bool notifyHost)
{
    if (auto* p = apvts.getParameter (id))
    {
        const float norm = p->convertTo0to1 (value);
        if (notifyHost) { p->beginChangeGesture(); p->setValueNotifyingHost (norm); p->endChangeGesture(); }
        else p->setValue (norm);
        return;
    }
    stateParams.set (id, value);
}

void PluginProcessor::setPattern (const dsp::Pattern& p)
{
    uiPattern = p;
    patternBuf.writeBuffer() = p;
    patternBuf.publish();
}

void PluginProcessor::setLane (int lane, const dsp::Pattern::Lane& steps)
{
    if (lane < 0 || lane >= dsp::Pattern::kLanes) return;
    auto p = uiPattern;
    p.lanes[static_cast<size_t> (lane)] = steps;
    setPattern (p);
}

// ------------------------------------------------------------------ preseti
app::PresetData PluginProcessor::captureCurrent (const juce::String& name) const
{
    app::PresetData d;
    d.name = name;
    for (int i = 0; i < dsp::pi::kCount; ++i)
    {
        d.values[static_cast<size_t> (i)] = getParamValue (i);
        d.has[static_cast<size_t> (i)] = ! app::PresetManager::isGlobalParam (app::paramTable()[static_cast<size_t> (i)].id);
    }
    d.pattern = uiPattern;
    return d;
}

void PluginProcessor::applyPreset (const app::PresetData& d, bool includeGlobals)
{
    const auto table = app::paramTable();
    for (int i = 0; i < dsp::pi::kCount; ++i)
    {
        if (! d.has[static_cast<size_t> (i)]) continue;
        const auto& info = table[static_cast<size_t> (i)];
        if (! includeGlobals && app::PresetManager::isGlobalParam (info.id)) continue;
        const float v = d.values[static_cast<size_t> (i)];
        if (auto* p = apvtsParam[static_cast<size_t> (i)])
        {
            const float norm = p->convertTo0to1 (v);
            if (! juce::approximatelyEqual (norm, p->getValue())) p->setValueNotifyingHost (norm);
        }
        else
        {
            stateParams.set (info.id, v);
        }
    }
    if (d.pattern) setPattern (*d.pattern);
    currentPresetName = d.name;
}

bool PluginProcessor::loadPreset (int index)
{
    const auto d = presets.load (index);
    if (! d) return false;
    applyPreset (*d);
    presetIndex = index;
    abOther.reset();
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
    return true;
}

int PluginProcessor::saveCurrentPreset (int targetSlot, const juce::String& name)
{
    int slot = targetSlot;
    if (! app::PresetManager::isUser (slot)) slot = presets.firstEmptyUserSlot();
    if (slot < 0) return -1;
    auto n = name.trim().toUpperCase();
    if (n.isEmpty()) n = currentPresetName.isNotEmpty() ? currentPresetName : juce::String ("USER");
    if (! presets.save (slot, captureCurrent (n))) return -1;
    presetIndex = slot;
    currentPresetName = n;
    return slot;
}

void PluginProcessor::toggleAB()
{
    auto now = captureCurrent (currentPresetName);
    if (abOther) applyPreset (*abOther);
    abOther = std::move (now);
}

// ------------------------------------------------------------------ MIDI learn / CC mape
void PluginProcessor::timerCallback()
{
    const auto scope = ccFifo.read (ccFifo.getNumReady());
    auto handle = [this] (int start, int size) {
        for (int k = 0; k < size; ++k)
        {
            const auto v = ccData[static_cast<size_t> (start + k)];
            const int cc = v >> 8, val = v & 0x7f;
            if (cc < 0 || cc >= 128) continue;
            if (learnEnabled && learnTarget.isNotEmpty())
            {
                for (auto& s : ccMap) if (s == learnTarget) s = {};
                ccMap[static_cast<size_t> (cc)] = learnTarget;
                if (onLearned) onLearned (cc, learnTarget);
                learnTarget = {};
                continue;
            }
            const auto& id = ccMap[static_cast<size_t> (cc)];
            if (id.isEmpty()) continue;
            if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (static_cast<float> (val) / 127.0f);
            else
                for (const auto& info : app::paramTable())
                    if (id == info.id) { stateParams.set (id, info.min + (info.max - info.min) * static_cast<float> (val) / 127.0f); break; }
        }
    };
    handle (scope.startIndex1, scope.blockSize1);
    handle (scope.startIndex2, scope.blockSize2);
}

// ------------------------------------------------------------------ stanje projekta
juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    stateParams.writeTo (state);
    state.setProperty ("editorWidth", editorWidth, nullptr);
    state.setProperty ("editorHeight", editorHeight, nullptr);
    state.setProperty ("formatVersion", 2, nullptr);
    state.setProperty ("presetIndex", presetIndex, nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);

    juce::ValueTree pat ("PATTERN");
    pat.setProperty ("data", juce::String (dsp::codec::encode (uiPattern)), nullptr);
    state.appendChild (pat, nullptr);

    juce::ValueTree map ("MIDIMAP");
    for (int cc = 0; cc < 128; ++cc)
        if (ccMap[static_cast<size_t> (cc)].isNotEmpty())
        {
            juce::ValueTree m ("CC");
            m.setProperty ("cc", cc, nullptr);
            m.setProperty ("id", ccMap[static_cast<size_t> (cc)], nullptr);
            map.appendChild (m, nullptr);
        }
    state.appendChild (map, nullptr);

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
    presetIndex = juce::jlimit (0, app::PresetManager::kTotal - 1, static_cast<int> (tree.getProperty ("presetIndex", 0)));
    currentPresetName = tree.getProperty ("presetName", "INIT").toString();

    if (const auto pat = tree.getChildWithName ("PATTERN"); pat.isValid())
    {
        dsp::Pattern p;
        if (dsp::codec::decode (pat.getProperty ("data").toString().toStdString(), p)) setPattern (p);
    }
    for (auto& s : ccMap) s = {};
    for (const auto& m : tree.getChildWithName ("MIDIMAP"))
    {
        const int cc = m.getProperty ("cc", -1);
        if (cc >= 0 && cc < 128) ccMap[static_cast<size_t> (cc)] = m.getProperty ("id").toString();
    }

    auto copy = tree.createCopy();
    for (const auto* name : { "STATE", "PATTERN", "MIDIMAP" })
        copy.removeChild (copy.getChildWithName (name), nullptr);
    apvts.replaceState (copy);
}
} // namespace mf

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new mf::PluginProcessor(); }

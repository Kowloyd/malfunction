#include "PluginEditor.h"

#if MF_WEB_GUI

 #include "BinaryData.h"

namespace mf
{
namespace
{
    const juce::Identifier kToHost { "mf.toHost" };
    const juce::Identifier kToUi { "mf.toUI" };

    juce::String mimeFor (const juce::String& file)
    {
        const auto ext = file.fromLastOccurrenceOf (".", false, false).toLowerCase();
        if (ext == "html") return "text/html";
        if (ext == "css") return "text/css";
        if (ext == "js") return "text/javascript";
        if (ext == "json") return "application/json";
        if (ext == "svg") return "image/svg+xml";
        if (ext == "png") return "image/png";
        return "application/octet-stream";
    }

    juce::var obj (std::initializer_list<std::pair<const char*, juce::var>> props)
    {
        auto* o = new juce::DynamicObject();
        for (const auto& [k, v] : props) o->setProperty (k, v);
        return juce::var (o);
    }

    juce::var stepToVar (const dsp::Step& st)
    {
        return obj ({ { "on", st.on }, { "vel", st.vel }, { "prob", st.prob }, { "acc", st.accent }, { "ratch", st.ratchet }, { "pitch", st.pitch }, { "mod", st.mod } });
    }

    dsp::Step varToStep (const juce::var& v)
    {
        dsp::Step st;
        auto f = [&v] (const char* k, float def) { const auto x = v[k]; return x.isVoid() ? def : juce::jlimit (0.0f, 1.0f, static_cast<float> (static_cast<double> (x))); };
        st.on = static_cast<bool> (v["on"]);
        st.accent = static_cast<bool> (v["acc"]);
        st.vel = f ("vel", 0.8f);
        st.prob = f ("prob", 1.0f);
        st.ratchet = f ("ratch", 0.0f);
        st.pitch = f ("pitch", 0.5f);
        st.mod = f ("mod", 0.0f);
        return st;
    }

    bool laneFromVar (const juce::var& arr, dsp::Pattern::Lane& out)
    {
        if (! arr.isArray()) return false;
        for (int i = 0; i < dsp::Pattern::kSteps; ++i)
            out[static_cast<size_t> (i)] = i < arr.size() ? varToStep (arr[i]) : dsp::Step {};
        return true;
    }

    /** linearni vrh → pozicija VU igle (GUI skala: 0 = −20 dB, 0.78 = 0 dB, 1 = +3 dB) */
    float peakToMeter (float peak)
    {
        const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
        return db <= 0.0f ? juce::jmax (0.0f, 0.78f * (db + 20.0f) / 20.0f) : juce::jmin (1.05f, 0.78f + 0.22f * db / 3.0f);
    }
} // namespace

juce::WebBrowserComponent::Options PluginEditor::makeOptions (PluginEditor& self)
{
    auto opts = juce::WebBrowserComponent::Options {}
                    .withNativeIntegrationEnabled()
                    .withKeepPageLoadedWhenBrowserIsHidden()
                    .withResourceProvider ([&self] (const juce::String& url) { return self.getResource (url); })
                    .withEventListener (kToHost, [&self] (const juce::var& m) { self.handleMessage (m); });
 #if JUCE_WINDOWS
    opts = opts.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}
                   .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("MALFUNCTION-WebView2")));
 #endif
    return opts;
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p), processor (p), browser (makeOptions (*this))
{
    for (auto* ap : p.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (ap))
            params.push_back (rp);
    lastSent.assign (params.size(), std::numeric_limits<float>::quiet_NaN());

    addAndMakeVisible (browser);
    browser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (kBaseWidth) / kBaseHeight);
    setResizeLimits (kBaseWidth / 2, kBaseHeight / 2, kBaseWidth * 3 / 2, kBaseHeight * 3 / 2);
    setSize (juce::jlimit (kBaseWidth / 2, kBaseWidth * 3 / 2, processor.editorWidth),
             juce::jlimit (kBaseHeight / 2, kBaseHeight * 3 / 2, processor.editorHeight));
    processor.onLearned = [this] (int cc, const juce::String& id) {
        if (uiReady) send (obj ({ { "type", "learned" }, { "cc", cc }, { "id", id } }));
    };
    startTimerHz (30);
}

PluginEditor::~PluginEditor()
{
    processor.onLearned = nullptr;
    stopTimer();
}

void PluginEditor::resized()
{
    browser.setBounds (getLocalBounds());
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();
    if (uiReady)
        send (obj ({ { "type", "zoom" }, { "zoom", static_cast<double> (getWidth()) / kBaseWidth } }));
}

std::optional<juce::WebBrowserComponent::Resource> PluginEditor::getResource (const juce::String& url) const
{
    auto path = url.fromFirstOccurrenceOf (juce::WebBrowserComponent::getResourceProviderRoot(), false, false);
    if (path.isEmpty() || path == "/") path = "index.html";
    path = path.upToFirstOccurrenceOf ("?", false, false);
    const auto file = path.fromLastOccurrenceOf ("/", false, false);

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        if (file != BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i])) continue;
        int size = 0;
        const auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
        if (data == nullptr) break;
        std::vector<std::byte> bytes (static_cast<size_t> (size));
        std::memcpy (bytes.data(), data, static_cast<size_t> (size));
        return juce::WebBrowserComponent::Resource { std::move (bytes), mimeFor (file) };
    }
    return std::nullopt;
}

void PluginEditor::send (const juce::var& message) { browser.emitEventIfBrowserIsVisible (kToUi, message); }

void PluginEditor::sendFullState()
{
    auto* values = new juce::DynamicObject();
    for (size_t i = 0; i < params.size(); ++i)
    {
        const float v = params[i]->convertFrom0to1 (params[i]->getValue());
        values->setProperty (params[i]->getParameterID(), v);
        lastSent[i] = v;
    }
    auto& st = processor.getStateParams();
    for (size_t i = 0; i < st.infos().size(); ++i)
        values->setProperty (st.infos()[i]->id, st.get (static_cast<int> (i)));
    values->setProperty ("midi.learn", processor.isLearnEnabled() ? 1 : 0);
    send (obj ({ { "type", "state" }, { "values", juce::var (values) } }));
    send (obj ({ { "type", "zoom" }, { "zoom", static_cast<double> (getWidth()) / kBaseWidth } }));
}

void PluginEditor::sendPresetList()
{
    auto& pm = processor.getPresets();
    juce::Array<juce::var> items;
    items.ensureStorageAllocated (app::PresetManager::kTotal);
    for (int i = 0; i < app::PresetManager::kTotal; ++i)
    {
        const bool user = app::PresetManager::isUser (i);
        items.add (obj ({ { "name", pm.nameOf (i) }, { "cat", pm.categoryOf (i) }, { "bank", user ? 1 : 0 },
                          { "no", user ? i - app::PresetManager::kFactory + 1 : i + 1 },
                          { "desc", pm.descriptionOf (i) }, { "fav", pm.isFavourite (i) } }));
    }
    send (obj ({ { "type", "presetList" }, { "items", juce::var (items) } }));
    sendPresetIndex();
}

void PluginEditor::sendPresetIndex()
{
    const int idx = processor.getPresetIndex();
    send (obj ({ { "type", "param" }, { "id", "preset.bank" }, { "value", app::PresetManager::isUser (idx) ? 1 : 0 } }));
    send (obj ({ { "type", "param" }, { "id", "preset.index" }, { "value", idx } }));
}

void PluginEditor::sendPattern (int lane)
{
    const auto& p = processor.getPattern();
    for (int l = 0; l < dsp::Pattern::kLanes; ++l)
    {
        if (lane >= 0 && l != lane) continue;
        juce::Array<juce::var> steps;
        for (const auto& st : p.lanes[static_cast<size_t> (l)]) steps.add (stepToVar (st));
        send (obj ({ { "type", "seq" }, { "lane", l }, { "steps", juce::var (steps) } }));
    }
}

void PluginEditor::handleSeq (const juce::var& m)
{
    if (m["lanes"].isArray())   // cijeli pattern (GENERATE, MUTATE …)
    {
        auto p = processor.getPattern();
        for (int l = 0; l < juce::jmin (dsp::Pattern::kLanes, m["lanes"].size()); ++l)
            laneFromVar (m["lanes"][l], p.lanes[static_cast<size_t> (l)]);
        processor.setPattern (p);
        return;
    }
    dsp::Pattern::Lane lane;
    if (! m["lane"].isVoid() && laneFromVar (m["steps"], lane))
        processor.setLane (static_cast<int> (m["lane"]), lane);
}

void PluginEditor::handleAction (const juce::var& m)
{
    const auto name = m["name"].toString();
    auto& pm = processor.getPresets();
    const int idx = m["preset"].isVoid() ? processor.getPresetIndex() : static_cast<int> (m["preset"]);
    auto refreshAll = [this] { sendPresetList(); sendFullState(); sendPattern(); };

    if (name == "load") { if (processor.loadPreset (idx)) { sendFullState(); sendPattern(); sendPresetIndex(); } return; }
    if (name == "save" || name == "saveAs")
    {
        const int target = name == "save" ? idx : -1;
        if (processor.saveCurrentPreset (target, m["label"].toString()) >= 0) sendPresetList();
        else send (obj ({ { "type", "toast" }, { "text", "NEMA SLOBODNIH USER SLOTOVA" } }));
        return;
    }
    if (name == "rename") { if (pm.rename (idx, m["label"].toString().toUpperCase())) sendPresetList(); return; }
    if (name == "delete") { if (pm.remove (idx)) sendPresetList(); return; }
    if (name == "duplicate")
    {
        if (const auto d = pm.load (idx))
        {
            const int slot = pm.firstEmptyUserSlot();
            auto copy = *d;
            copy.name = d->name + " COPY";
            if (slot >= 0 && pm.save (slot, copy)) sendPresetList();
        }
        return;
    }
    if (name == "fav") { pm.setFavourite (idx, static_cast<bool> (m["fav"])); return; }
    if (name == "export" || name == "import")
    {
        const bool exp = name == "export";
        chooser = std::make_unique<juce::FileChooser> (exp ? "Export preset" : "Import preset",
                                                       pm.userFolder().getChildFile (exp ? pm.nameOf (idx) + ".mfpreset" : juce::String()), "*.mfpreset");
        const auto chooserFlags = juce::FileBrowserComponent::canSelectFiles | (exp ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                                                                            : juce::FileBrowserComponent::openMode);
        chooser->launchAsync (chooserFlags, [this, exp, idx] (const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (f == juce::File()) return;
            auto& p = processor.getPresets();
            if (exp) p.exportTo (idx, f);
            else if (p.importFrom (f) >= 0) sendPresetList();
        });
        return;
    }
    if (name == "audition") { processor.requestAudition (juce::jlimit (0, 7, static_cast<int> (m["lane"]))); return; }
    if (name == "savePattern")
    {
        handleSeq (obj ({ { "lanes", m["data"] } }));
        send (obj ({ { "type", "toast" }, { "text", "PATTERN SAČUVAN U PROJEKAT" } }));
        return;
    }
    if (name == "clearMidiMap") { processor.clearMidiMap(); send (obj ({ { "type", "toast" }, { "text", "MIDI MAPA OBRISANA" } })); return; }
    if (name == "init") { processor.applyPreset (processor.getPresets().load (0).value_or (app::PresetData {})); refreshAll(); return; }
    // saveDrum / editMacroMap: nisu implementirani u v1 (vidi docs/FINAL.md)
    send (obj ({ { "type", "toast" }, { "text", "FUNKCIJA NIJE DOSTUPNA U V1" } }));
}

void PluginEditor::handleMessage (const juce::var& m)
{
    const auto type = m["type"].toString();

    if (type == "ready") { uiReady = true; sendPresetList(); sendFullState(); sendPattern(); return; }
    if (type == "seq") { handleSeq (m); return; }
    if (type == "action") { handleAction (m); return; }

    if (type == "param")
    {
        const auto id = m["id"].toString();
        const float value = static_cast<float> (static_cast<double> (m["value"]));
        if (id == "preset.index")
        {
            if (processor.loadPreset (juce::roundToInt (value))) { sendFullState(); sendPattern(); }
            return;
        }
        if (id == "preset.ab") { processor.toggleAB(); sendFullState(); sendPattern(); return; }
        if (id == "midi.learn") { processor.setLearnEnabled (value > 0.5f); return; }
        if (id.startsWith ("preset.")) return;   // bank / favOnly: samo filter liste u GUI-ju
        if (auto* p = processor.getApvts().getParameter (id))
        {
            const bool implicitGesture = activeGestures.count (id) == 0;   // klik na taster nema gesture
            if (implicitGesture) p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            if (implicitGesture) p->endChangeGesture();
            for (size_t i = 0; i < params.size(); ++i)
                if (params[i] == p) { lastSent[i] = p->convertFrom0to1 (p->getValue()); break; }
        }
        else
        {
            processor.getStateParams().set (id, value);
        }
        return;
    }

    if (type == "gesture")
    {
        const auto id = m["id"].toString();
        if (static_cast<bool> (m["begin"])) processor.armLearn (id);
        if (auto* p = processor.getApvts().getParameter (id))
        {
            if (static_cast<bool> (m["begin"])) { if (activeGestures.insert (id).second) p->beginChangeGesture(); }
            else if (activeGestures.erase (id) > 0) p->endChangeGesture();
        }
        return;
    }

    if (type == "resize")
    {
        const int w = static_cast<int> (m["width"]), h = static_cast<int> (m["height"]);
        if (w > 0 && h > 0 && (std::abs (w - getWidth()) > 1 || std::abs (h - getHeight()) > 1))
            setSize (w, h);
        return;
    }

    // 'action', 'seq' i ostalo: faze 7 i 10 (sekvencer, preseti)
}

void PluginEditor::timerCallback()
{
    if (! uiReady) return;

    // host → GUI: parametri promijenjeni automatizacijom ili sa drugog mjesta
    juce::DynamicObject::Ptr changed;
    for (size_t i = 0; i < params.size(); ++i)
    {
        const float v = params[i]->convertFrom0to1 (params[i]->getValue());
        if (juce::exactlyEqual (v, lastSent[i])) continue;
        if (changed == nullptr) changed = new juce::DynamicObject();
        changed->setProperty (params[i]->getParameterID(), v);
        lastSent[i] = v;
    }
    if (changed != nullptr)
        send (obj ({ { "type", "state" }, { "values", juce::var (changed.get()) } }));

    const auto st = processor.getStatus();
    send (obj ({ { "type", "meter" }, { "l", peakToMeter (st.peakL) }, { "r", peakToMeter (st.peakR) },
                 { "fb", juce::jlimit (0.0f, 1.05f, st.fb) }, { "gr", juce::jlimit (0.0f, 1.0f, -st.gr / 24.0f) } }));
    if (st.step != lastStep) { lastStep = st.step; send (obj ({ { "type", "transport" }, { "step", st.running ? st.step : -1 } })); }
    if (st.state != lastState) { lastState = st.state; send (obj ({ { "type", "engine" }, { "state", st.state } })); }
    if ((++tick & 1) == 0 && processor.readScope (scope))   // 15 Hz
    {
        juce::Array<juce::var> data;
        data.ensureStorageAllocated (static_cast<int> (scope.size()));
        for (float v : scope) data.add (juce::jlimit (-1.0f, 1.0f, v));
        send (obj ({ { "type", "scope" }, { "data", juce::var (data) } }));
    }
    if (tick % 15 == 0)
        send (obj ({ { "type", "cpu" }, { "cpu", processor.getCpuLoad() }, { "voices", st.voices }, { "ram", 0 } }));
}
} // namespace mf

#endif // MF_WEB_GUI

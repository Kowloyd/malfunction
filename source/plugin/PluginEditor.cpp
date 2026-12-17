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
    startTimerHz (30);
}

PluginEditor::~PluginEditor() { stopTimer(); }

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
    send (obj ({ { "type", "state" }, { "values", juce::var (values) } }));
    send (obj ({ { "type", "zoom" }, { "zoom", static_cast<double> (getWidth()) / kBaseWidth } }));
}

void PluginEditor::handleMessage (const juce::var& m)
{
    const auto type = m["type"].toString();

    if (type == "ready") { uiReady = true; sendFullState(); return; }

    if (type == "param")
    {
        const auto id = m["id"].toString();
        const float value = static_cast<float> (static_cast<double> (m["value"]));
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

    send (obj ({ { "type", "meter" }, { "l", peakToMeter (processor.getPeakL()) }, { "r", peakToMeter (processor.getPeakR()) } }));
    send (obj ({ { "type", "cpu" }, { "cpu", processor.getCpuLoad() }, { "voices", processor.getActiveVoices() }, { "ram", 0 } }));
}
} // namespace mf

#endif // MF_WEB_GUI

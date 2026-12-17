#include "ParamLayout.h"

#include <cmath>

namespace mf::app
{
namespace
{
    constexpr ParamInfo kTable[] = {
#define MF_PARAM(kind, scope, id, label, mn, mx, df, st, skew, unit, ch) { Kind::kind, Scope::scope, id, label, mn, mx, df, st, Skew::skew, unit, ch },
#include "ParamTable.inc"
#undef MF_PARAM
    };

    constexpr int kVersionHint = 1;   // povećati samo ako se promijeni značenje postojećeg parametra

    juce::NormalisableRange<float> makeRange (const ParamInfo& p)
    {
        if (p.skew == Skew::Log)
        {
            const float lo = p.min, hi = p.max, ratio = hi / lo;
            return { lo, hi,
                     [ratio] (float start, float, float n) { return start * std::pow (ratio, n); },
                     [ratio] (float start, float, float v) { return std::log (v / start) / std::log (ratio); },
                     [] (float, float, float v) { return v; } };
        }
        return { p.min, p.max, p.step };
    }

    juce::String unitSuffix (const ParamInfo& p)
    {
        const juce::String u (p.unit);
        if (u == "bi" || u == "%") return {};
        return u;
    }
} // namespace

std::span<const ParamInfo> paramTable() { return kTable; }

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& p : kTable)
    {
        if (p.scope != Scope::Automate) continue;
        const juce::ParameterID pid { p.id, kVersionHint };
        switch (p.kind)
        {
            case Kind::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, p.label, p.def > 0.5f));
                break;
            case Kind::Choice:
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, p.label,
                    juce::StringArray::fromTokens (juce::String::fromUTF8 (p.choices), "|", ""), juce::roundToInt (p.def)));
                break;
            case Kind::Float:
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, p.label, makeRange (p), p.def,
                    juce::AudioParameterFloatAttributes().withLabel (unitSuffix (p))));
                break;
        }
    }
    return layout;
}

// ------------------------------------------------------------------ StateParams
StateParams::StateParams()
{
    for (const auto& p : kTable)
        if (p.scope == Scope::State)
            info.push_back (&p);
    values = std::make_unique<std::atomic<float>[]> (info.size());
    for (size_t i = 0; i < info.size(); ++i)
    {
        values[i].store (info[i]->def);
        indexById.emplace (info[i]->id, static_cast<int> (i));
    }
}

int StateParams::indexOf (const juce::String& id) const
{
    const auto it = indexById.find (id.toStdString());
    return it == indexById.end() ? -1 : it->second;
}

void StateParams::set (const juce::String& id, float value)
{
    const int i = indexOf (id);
    if (i < 0) return;
    const auto& p = *info[static_cast<size_t> (i)];
    value = juce::jlimit (p.min, p.max, value);
    if (p.step > 0.0f) value = p.min + std::round ((value - p.min) / p.step) * p.step;
    values[static_cast<size_t> (i)].store (value, std::memory_order_relaxed);
}

const std::atomic<float>* StateParams::raw (const juce::String& id) const
{
    const int i = indexOf (id);
    return i < 0 ? nullptr : &values[static_cast<size_t> (i)];
}

void StateParams::writeTo (juce::ValueTree& root) const
{
    auto st = root.getOrCreateChildWithName ("STATE", nullptr);
    st.removeAllProperties (nullptr);
    for (size_t i = 0; i < info.size(); ++i)
        st.setProperty (juce::Identifier (info[i]->id), values[i].load(), nullptr);
}

void StateParams::readFrom (const juce::ValueTree& root)
{
    const auto st = root.getChildWithName ("STATE");
    for (size_t i = 0; i < info.size(); ++i)
    {
        const juce::Identifier key (info[i]->id);
        set (info[i]->id, st.isValid() && st.hasProperty (key) ? static_cast<float> (st[key]) : info[i]->def);
    }
}
} // namespace mf::app

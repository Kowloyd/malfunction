#pragma once
// Parametri pluga: APVTS (automatizovani) + StateParams (čuvaju se, ali nisu vidljivi hostu).
// Izvor: generisana ParamTable.inc (tools/gen_params.py).

#include <atomic>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

namespace mf::app
{
enum class Kind { Float, Bool, Choice };
enum class Scope { Automate, State };
enum class Skew { Lin, Log };

struct ParamInfo
{
    Kind kind;
    Scope scope;
    const char* id;
    const char* label;
    float min, max, def, step;
    Skew skew;
    const char* unit;
    const char* choices;   // "A|B|C"
};

std::span<const ParamInfo> paramTable();

/** APVTS layout za sve parametre sa Scope::Automate. */
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** Neautomatizovani parametri: lock-free čitanje na audio niti, upis sa message niti. */
class StateParams
{
public:
    StateParams();

    int indexOf (const juce::String& id) const;
    bool contains (const juce::String& id) const { return indexOf (id) >= 0; }

    float get (int index) const noexcept { return values[static_cast<size_t> (index)].load (std::memory_order_relaxed); }
    float get (const juce::String& id) const { const int i = indexOf (id); return i < 0 ? 0.0f : get (i); }
    void set (const juce::String& id, float value);

    const std::atomic<float>* raw (const juce::String& id) const;

    /** Upisuje / čita kao child "STATE" u stablu stanja pluga. */
    void writeTo (juce::ValueTree& root) const;
    void readFrom (const juce::ValueTree& root);

    const std::vector<const ParamInfo*>& infos() const noexcept { return info; }

private:
    std::vector<const ParamInfo*> info;
    std::unique_ptr<std::atomic<float>[]> values;
    std::unordered_map<std::string, int> indexById;
};
} // namespace mf::app

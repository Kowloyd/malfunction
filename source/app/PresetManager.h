#pragma once
// Preset sistem (spec 13): 1000 fabričkih (generisanih iz dsp::FactoryBank) + 500 korisničkih slotova.
// Korisnički preseti su XML fajlovi u  <userAppData>/MALFUNCTION/User Presets/U001.mfpreset … U500.mfpreset
// Radi isključivo na message niti.

#include <array>
#include <optional>
#include <set>

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

#include "dsp/params/ParamIndex.h"
#include "dsp/rhythm/Sequencer.h"

namespace mf::app
{
struct PresetData
{
    juce::String name, description;
    int category = -1;                              // −1 = korisnički
    std::array<float, dsp::pi::kCount> values {};
    std::array<bool, dsp::pi::kCount> has {};       // korisnički preset može imati manje parametara (starija verzija)
    std::optional<dsp::Pattern> pattern;
};

class PresetManager
{
public:
    static constexpr int kFactory = 1000, kUser = 500, kTotal = kFactory + kUser;

    PresetManager();

    static bool isUser (int index) noexcept { return index >= kFactory; }

    /** Ime/kategorija/opis za listu u GUI-ju. */
    juce::String nameOf (int index) const;
    int categoryOf (int index) const;
    juce::String descriptionOf (int index) const;
    bool isEmpty (int index) const;

    std::optional<PresetData> load (int index) const;
    /** Upisuje u korisnički slot (index ≥ 1000). */
    bool save (int index, const PresetData& data);
    bool remove (int index);
    bool rename (int index, const juce::String& newName);
    int firstEmptyUserSlot() const;

    bool isFavourite (int index) const { return favourites.count (index) > 0; }
    void setFavourite (int index, bool on);

    bool exportTo (int index, const juce::File& file) const;
    int importFrom (const juce::File& file);   // vraća slot ili −1

    juce::File userFolder() const { return folder; }

    /** Parametri koje preset NE mijenja (globalna podešavanja instrumenta). */
    static bool isGlobalParam (const char* id);

    static juce::ValueTree toTree (const PresetData& d);
    static std::optional<PresetData> fromTree (const juce::ValueTree& t);

private:
    juce::File fileFor (int index) const;
    void scanUser();
    void saveFavourites() const;

    juce::File folder;
    std::array<juce::String, kUser> userNames;
    std::set<int> favourites;
};
} // namespace mf::app

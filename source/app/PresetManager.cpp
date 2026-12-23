#include "PresetManager.h"

#include "ParamLayout.h"
#include "dsp/presets/FactoryBank.h"
#include "dsp/rhythm/PatternCodec.h"

namespace mf::app
{
namespace
{
    const juce::Identifier kPreset { "MALFUNCTION_PRESET" }, kParam { "P" }, kPattern { "PATTERN" };
}

PresetManager::PresetManager()
{
    folder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("MALFUNCTION").getChildFile ("User Presets");
    folder.createDirectory();
    scanUser();
    juce::StringArray fav;
    fav.addTokens (folder.getChildFile ("favourites.txt").loadFileAsString(), " \n\r,", "");
    for (const auto& s : fav)
        if (s.containsOnly ("0123456789") && s.isNotEmpty()) favourites.insert (s.getIntValue());
}

bool PresetManager::isGlobalParam (const char* id)
{
    static constexpr const char* prefixes[] = { "power", "perf.", "dsp.", "midi.", "cal.tune", "out.dither", "safe.mute", "trig.note" };
    const juce::String s (id);
    for (auto* p : prefixes)
        if (s.startsWith (p)) return true;
    return false;
}

juce::File PresetManager::fileFor (int index) const
{
    return folder.getChildFile ("U" + juce::String (index - kFactory + 1).paddedLeft ('0', 3) + ".mfpreset");
}

void PresetManager::scanUser()
{
    for (int i = 0; i < kUser; ++i)
    {
        userNames[static_cast<size_t> (i)] = {};
        const auto f = fileFor (kFactory + i);
        if (! f.existsAsFile()) continue;
        if (const auto xml = juce::XmlDocument::parse (f))
            userNames[static_cast<size_t> (i)] = xml->getStringAttribute ("name", "USER " + juce::String (i + 1));
    }
}

juce::String PresetManager::nameOf (int index) const
{
    if (index < 0 || index >= kTotal) return {};
    if (! isUser (index)) return juce::String (dsp::FactoryBank::nameOf (index));
    const auto& n = userNames[static_cast<size_t> (index - kFactory)];
    return n.isEmpty() ? juce::String ("— EMPTY SLOT —") : n;
}

int PresetManager::categoryOf (int index) const { return isUser (index) ? -1 : dsp::FactoryBank::categoryOf (index); }

juce::String PresetManager::descriptionOf (int index) const
{
    if (! isUser (index)) return dsp::FactoryBank::make (index).description;   // jeftino: recept bez alokacija osim stringova
    return isEmpty (index) ? "Slobodan slot." : "Korisnički preset.";
}

bool PresetManager::isEmpty (int index) const
{
    return isUser (index) && userNames[static_cast<size_t> (index - kFactory)].isEmpty();
}

int PresetManager::firstEmptyUserSlot() const
{
    for (int i = 0; i < kUser; ++i)
        if (userNames[static_cast<size_t> (i)].isEmpty()) return kFactory + i;
    return -1;
}

juce::ValueTree PresetManager::toTree (const PresetData& d)
{
    juce::ValueTree t (kPreset);
    t.setProperty ("name", d.name, nullptr);
    t.setProperty ("version", 1, nullptr);
    const auto table = paramTable();
    for (int i = 0; i < dsp::pi::kCount; ++i)
    {
        if (! d.has[static_cast<size_t> (i)]) continue;
        juce::ValueTree p (kParam);
        p.setProperty ("id", table[static_cast<size_t> (i)].id, nullptr);
        p.setProperty ("v", d.values[static_cast<size_t> (i)], nullptr);
        t.appendChild (p, nullptr);
    }
    if (d.pattern)
    {
        juce::ValueTree p (kPattern);
        p.setProperty ("data", juce::String (dsp::codec::encode (*d.pattern)), nullptr);
        t.appendChild (p, nullptr);
    }
    return t;
}

std::optional<PresetData> PresetManager::fromTree (const juce::ValueTree& t)
{
    if (! t.hasType (kPreset)) return std::nullopt;
    PresetData d;
    d.name = t.getProperty ("name").toString();
    const auto table = paramTable();
    std::unordered_map<std::string, int> idx;
    for (int i = 0; i < dsp::pi::kCount; ++i) idx.emplace (table[static_cast<size_t> (i)].id, i);
    for (const auto& c : t)
    {
        if (c.hasType (kParam))
        {
            const auto it = idx.find (c.getProperty ("id").toString().toStdString());
            if (it == idx.end()) continue;   // nepoznat parametar (novija verzija) → preskoči
            const auto& info = table[static_cast<size_t> (it->second)];
            d.values[static_cast<size_t> (it->second)] = juce::jlimit (info.min, info.max, static_cast<float> (c.getProperty ("v")));
            d.has[static_cast<size_t> (it->second)] = true;
        }
        else if (c.hasType (kPattern))
        {
            dsp::Pattern p;
            if (dsp::codec::decode (c.getProperty ("data").toString().toStdString(), p)) d.pattern = p;
        }
    }
    return d;
}

std::optional<PresetData> PresetManager::load (int index) const
{
    if (index < 0 || index >= kTotal) return std::nullopt;
    if (! isUser (index))
    {
        const auto f = dsp::FactoryBank::make (index);
        PresetData d;
        d.name = f.name;
        d.description = f.description;
        d.category = f.category;
        d.values = f.values;
        d.has.fill (true);
        if (f.hasPattern) d.pattern = f.pattern;
        return d;
    }
    const auto xml = juce::XmlDocument::parse (fileFor (index));
    if (xml == nullptr) return std::nullopt;
    return fromTree (juce::ValueTree::fromXml (*xml));
}

bool PresetManager::save (int index, const PresetData& data)
{
    if (! isUser (index) || index >= kTotal) return false;
    const auto xml = toTree (data).createXml();
    if (xml == nullptr || ! xml->writeTo (fileFor (index))) return false;
    userNames[static_cast<size_t> (index - kFactory)] = data.name.isEmpty() ? "USER " + juce::String (index - kFactory + 1) : data.name;
    return true;
}

bool PresetManager::remove (int index)
{
    if (! isUser (index) || index >= kTotal) return false;
    fileFor (index).moveToTrash();
    userNames[static_cast<size_t> (index - kFactory)] = {};
    return true;
}

bool PresetManager::rename (int index, const juce::String& newName)
{
    auto d = load (index);
    if (! d || ! isUser (index)) return false;
    d->name = newName.substring (0, 40);
    return save (index, *d);
}

void PresetManager::setFavourite (int index, bool on)
{
    if (on) favourites.insert (index);
    else favourites.erase (index);
    saveFavourites();
}

void PresetManager::saveFavourites() const
{
    juce::StringArray s;
    for (int i : favourites) s.add (juce::String (i));
    folder.getChildFile ("favourites.txt").replaceWithText (s.joinIntoString (" "));
}

bool PresetManager::exportTo (int index, const juce::File& file) const
{
    const auto d = load (index);
    if (! d) return false;
    const auto xml = toTree (*d).createXml();
    return xml != nullptr && xml->writeTo (file);
}

int PresetManager::importFrom (const juce::File& file)
{
    const auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr) return -1;
    auto d = fromTree (juce::ValueTree::fromXml (*xml));
    const int slot = firstEmptyUserSlot();
    if (! d || slot < 0) return -1;
    if (d->name.isEmpty()) d->name = file.getFileNameWithoutExtension().toUpperCase();
    return save (slot, *d) ? slot : -1;
}
} // namespace mf::app

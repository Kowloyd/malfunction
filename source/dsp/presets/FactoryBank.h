#pragma once
// Fabrička banka: 1000 preseta u 10 kategorija (spec 13), generisanih deterministički iz recepata.
// Isti indeks → uvijek isti preset (seed = indeks). Bez fajlova: banka zauzima ~0 prostora u pluginu.
//
// VAŽNO: recepti garantuju tehničku ispravnost (testovi: bez NaN, bez klipovanja, nije tišina),
// ali ne i muzički kvalitet — konačan izbor zahtijeva slušanje (ARCHITECTURE.md, R9).

#include <array>
#include <string>

#include "../params/ParamIndex.h"
#include "../rhythm/Sequencer.h"

namespace mf::dsp
{
struct FactoryPreset
{
    std::string name, description;
    int category = 0;
    std::array<float, pi::kCount> values {};   // SVI parametri (realne jedinice)
    bool hasPattern = false;
    Pattern pattern;
};

class FactoryBank
{
public:
    static constexpr int kCategories = 10;
    static constexpr int kCount = 1000;

    static const char* categoryName (int c) noexcept;
    static int categoryOf (int index) noexcept;
    static FactoryPreset make (int index);
    /** Samo ime/kategorija (brzo, za listu u GUI-ju). */
    static std::string nameOf (int index);
};
} // namespace mf::dsp

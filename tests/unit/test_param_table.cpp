// Provjerava generisanu tabelu parametara (source/app/ParamTable.inc) bez JUCE-a.

#include <catch2/catch_test_macros.hpp>

#include <set>
#include <string>
#include <vector>

#include "app/ParamIds.h"

namespace
{
enum class Kind { Float, Bool, Choice };
enum class Scope { Automate, State };
enum class Skew { Lin, Log };

struct Row
{
    Kind kind; Scope scope; std::string id, label; float min, max, def, step; Skew skew; std::string unit, choices;
};

const std::vector<Row>& rows()
{
    using enum Kind; using enum Scope; using enum Skew;
    static const std::vector<Row> r = {
#define MF_PARAM(kind, scope, id, label, mn, mx, df, st, skew, unit, ch) Row { kind, scope, id, label, mn, mx, df, st, skew, unit, ch },
#include "app/ParamTable.inc"
#undef MF_PARAM
    };
    return r;
}
} // namespace

TEST_CASE ("ParamTable: ID-jevi su jedinstveni i broj odgovara ParamIds.h", "[params]")
{
    std::set<std::string> ids;
    int automate = 0;
    for (const auto& r : rows())
    {
        INFO (r.id);
        REQUIRE (ids.insert (r.id).second);
        automate += r.scope == Scope::Automate;
    }
    REQUIRE (static_cast<int> (rows().size()) == mf::pid::count);
    REQUIRE (automate == mf::pid::automatableCount);
}

TEST_CASE ("ParamTable: default je unutar opsega, opseg je validan", "[params]")
{
    for (const auto& r : rows())
    {
        INFO (r.id);
        REQUIRE (r.max > r.min);
        REQUIRE (r.def >= r.min);
        REQUIRE (r.def <= r.max);
        if (r.skew == Skew::Log) REQUIRE (r.min > 0.0f);
        if (r.kind == Kind::Choice) REQUIRE_FALSE (r.choices.empty());
    }
}

TEST_CASE ("ParamTable: parametri faze 1 postoje", "[params]")
{
    std::set<std::string> ids;
    for (const auto& r : rows()) ids.insert (r.id);
    for (const char* id : { mf::pid::e1_oscA_wave, mf::pid::e1_oscA_oct, mf::pid::e1_oscA_detune, mf::pid::e1_oscA_pw, mf::pid::e1_oscA_level,
                            mf::pid::amp_a, mf::pid::amp_d, mf::pid::amp_s, mf::pid::amp_r, mf::pid::voice_mode, mf::pid::voice_poly,
                            mf::pid::voice_unison, mf::pid::voice_uDetune, mf::pid::voice_glide, mf::pid::voice_pbRange,
                            mf::pid::cal_tune, mf::pid::master_level, mf::pid::env_legato })
    {
        INFO (id);
        REQUIRE (ids.count (id) == 1);
    }
}

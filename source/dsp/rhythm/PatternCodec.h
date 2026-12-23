#pragma once
// Tekstualni zapis patterna (stanje projekta, user preseti). Bez JUCE-a, da bi bio testabilan.
// Format: trake odvojene '|', koraci ';', polja ',' → on,acc,vel,prob,ratch,pitch,mod
// Prazni koraci na kraju trake se izostavljaju.

#include <cstdlib>
#include <cstdio>
#include <string>
#include <string_view>

#include "Sequencer.h"

namespace mf::dsp::codec
{
inline std::string encode (const Pattern& p)
{
    std::string out;
    out.reserve (8 * 64 * 12);
    char buf[96];
    for (int l = 0; l < Pattern::kLanes; ++l)
    {
        if (l > 0) out += '|';
        const auto& lane = p.lanes[static_cast<size_t> (l)];
        int last = -1;
        for (int s = 0; s < Pattern::kSteps; ++s)
            if (lane[static_cast<size_t> (s)].on) last = s;
        for (int s = 0; s <= last; ++s)
        {
            const auto& st = lane[static_cast<size_t> (s)];
            const int n = std::snprintf (buf, sizeof (buf), "%s%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f", s > 0 ? ";" : "", st.on ? 1 : 0, st.accent ? 1 : 0,
                                         static_cast<double> (st.vel), static_cast<double> (st.prob), static_cast<double> (st.ratchet),
                                         static_cast<double> (st.pitch), static_cast<double> (st.mod));
            out.append (buf, static_cast<size_t> (n > 0 ? n : 0));
        }
    }
    return out;
}

/** Vraća false ako zapis nije ispravan (pattern se tada ne mijenja). */
inline bool decode (std::string_view text, Pattern& out)
{
    Pattern p;
    int lane = 0, step = 0, field = 0;
    float vals[7] {};
    auto flush = [&] {
        if (lane < Pattern::kLanes && step < Pattern::kSteps && field > 0)
        {
            auto& st = p.lanes[static_cast<size_t> (lane)][static_cast<size_t> (step)];
            st.on = vals[0] > 0.5f;
            st.accent = vals[1] > 0.5f;
            st.vel = clamp (vals[2], 0.0f, 1.0f);
            st.prob = clamp (vals[3], 0.0f, 1.0f);
            st.ratchet = clamp (vals[4], 0.0f, 1.0f);
            st.pitch = clamp (vals[5], 0.0f, 1.0f);
            st.mod = clamp (vals[6], 0.0f, 1.0f);
        }
        field = 0;
        for (float& v : vals) v = 0.0f;
        vals[2] = 0.8f; vals[3] = 1.0f; vals[5] = 0.5f;
    };
    flush();
    size_t i = 0;
    while (i < text.size())
    {
        const char c = text[i];
        if (c == '|') { flush(); ++lane; step = 0; ++i; continue; }
        if (c == ';') { flush(); ++step; ++i; continue; }
        if (c == ',') { ++i; continue; }
        float v = 0.0f;
        size_t j = i;
        while (j < text.size() && text[j] != ',' && text[j] != ';' && text[j] != '|') ++j;
        const std::string tok (text.substr (i, j - i));
        char* end = nullptr;
        v = std::strtof (tok.c_str(), &end);
        if (end == tok.c_str()) return false;
        if (field < 7) vals[field] = v;
        ++field;
        i = j;
    }
    flush();
    out = p;
    return true;
}
} // namespace mf::dsp::codec

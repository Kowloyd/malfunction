#pragma once
// Izvori i odredišta Chaos Mod Matrix-a — redoslijed je IDENTIČAN listama MOD_SRC / MOD_DST u gui/js/pages.js.

#include "../params/ParamIndex.h"

namespace mf::dsp
{
enum class ModSrc : int
{
    Off = 0,
    Lfo1, Lfo2, Lfo3, Lfo4,
    Rnd1, Rnd2, Rnd3, Rnd4,
    Drift1, Drift2,
    Prob1, Prob2,
    Env1, Env2, Env3, Env4,
    Velocity, Aftertouch, MpeX, MpeY, MpeZ, ModWheel, KeyTrack,
    Chaos,
    RhyGate, RhyAccent, RhyVelocity, RhyStep,
    Count
};

enum class ModDst : int
{
    Off = 0,
    E1Pitch, E1Detune, E1Pwm, E1Drift, Cutoff, Reso, Drive,                 // po glasu
    GrainSize, GrainDensity, GrainPos, GrainScatter,
    CorruptBits, CorruptRate, CorruptDrop, Smear, Shift,
    FbAmount, FbColor, FbDelay, ChaosRate,
    MacroInstab, MacroDestr, MacroFrag, MacroChaos, MacroFb, MacroDecay,
    Fx1Mix, Fx2Mix, MasterLevel,
    Count
};

inline constexpr int kNumSrc = static_cast<int> (ModSrc::Count);
inline constexpr int kNumDst = static_cast<int> (ModDst::Count);

/** Izvori koji imaju vrijednost po glasu (ostali su globalni). */
inline constexpr bool isVoiceSource (ModSrc s) noexcept
{
    return (s >= ModSrc::Env1 && s <= ModSrc::Env4) || s == ModSrc::Velocity || s == ModSrc::MpeX || s == ModSrc::MpeY
        || s == ModSrc::MpeZ || s == ModSrc::KeyTrack;
}

/** Unipolarni izvori (0..1); ostali su bipolarni (−1..1). */
inline constexpr bool isUnipolarSource (ModSrc s) noexcept
{
    return (s >= ModSrc::Prob1 && s <= ModSrc::Velocity) || s == ModSrc::Aftertouch || s == ModSrc::MpeY || s == ModSrc::MpeZ
        || s == ModSrc::ModWheel || (s >= ModSrc::RhyGate && s <= ModSrc::RhyStep);
}

inline constexpr bool isVoiceDest (ModDst d) noexcept { return d >= ModDst::E1Pitch && d <= ModDst::Drive; }

/** Globalno odredište → parametar (−1 ako nema direktnog parametra). */
inline constexpr int destParam (ModDst d) noexcept
{
    switch (d)
    {
        case ModDst::E1Detune:     return pi::e1_oscA_detune;
        case ModDst::E1Pwm:        return pi::e1_oscA_pw;
        case ModDst::E1Drift:      return pi::e1_drift;
        case ModDst::Cutoff:       return pi::e1_flt_cut;
        case ModDst::Reso:         return pi::e1_flt_res;
        case ModDst::Drive:        return pi::e1_flt_drive;
        case ModDst::GrainSize:    return pi::e2_size;
        case ModDst::GrainDensity: return pi::e2_density;
        case ModDst::GrainPos:     return pi::e2_pos;
        case ModDst::GrainScatter: return pi::e2_scatter;
        case ModDst::CorruptBits:  return pi::e3_bits;
        case ModDst::CorruptRate:  return pi::e3_rate;
        case ModDst::CorruptDrop:  return pi::e3_drop;
        case ModDst::Smear:        return pi::e3_smear;
        case ModDst::Shift:        return pi::e3_shift;
        case ModDst::FbAmount:     return pi::e4_amount;
        case ModDst::FbColor:      return pi::e4_color;
        case ModDst::FbDelay:      return pi::e4_delay;
        case ModDst::ChaosRate:    return pi::chaos_rate;
        case ModDst::MacroInstab:  return pi::macro_instability;
        case ModDst::MacroDestr:   return pi::macro_destruction;
        case ModDst::MacroFrag:    return pi::macro_fragment;
        case ModDst::MacroChaos:   return pi::macro_chaos;
        case ModDst::MacroFb:      return pi::macro_feedback;
        case ModDst::MacroDecay:   return pi::macro_decay;
        case ModDst::Fx1Mix:       return pi::fx_0_mix;
        case ModDst::Fx2Mix:       return pi::fx_1_mix;
        case ModDst::MasterLevel:  return pi::master_level;
        default:                   return -1;
    }
}

/** Vrijednosti izvora koje svaki glas nosi (indeks = ModSrc). Globalni izvori se kopiraju u isti niz. */
struct ModSourceValues
{
    float v[kNumSrc] {};
    float operator[] (ModSrc s) const noexcept { return v[static_cast<int> (s)]; }
    float& operator[] (ModSrc s) noexcept { return v[static_cast<int> (s)]; }
};

/** Offseti po glasu (normalizovani, osim pitch-a u polutonovima). */
struct VoiceModOffsets
{
    float pitchSemis = 0, detune = 0, pwm = 0, drift = 0, cutoff = 0, reso = 0, drive = 0;
};

/** Kompilirana ruta (jedan aktivan slot matrice). */
struct ModRoute
{
    ModSrc src = ModSrc::Off;
    ModDst dst = ModDst::Off;
    float amount = 0;
    bool unipolar = false;   // UNI: bipolarni izvor se mapira u 0..1
};

inline float shapeSource (ModSrc s, float value, bool uni) noexcept
{
    if (uni && ! isUnipolarSource (s)) return 0.5f * (value + 1.0f);
    return value;
}
} // namespace mf::dsp

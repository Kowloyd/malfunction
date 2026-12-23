#include "FactoryBank.h"

#include "../core/Rng.h"
#include "../params/ParamFrame.h"
#include "../modulation/ModTypes.h"
#include "../core/Math.h"

namespace mf::dsp
{
namespace
{
    constexpr int kCounts[FactoryBank::kCategories] = { 100, 100, 80, 100, 100, 100, 80, 100, 90, 150 };
    constexpr const char* kNames[FactoryBank::kCategories] = { "ANALOG", "LEADS", "KEYS", "BASS", "GRANULAR", "DIGITAL", "FEEDBACK", "SND DESIGN", "SEQUENCE", "DRUMS & RHY" };
    constexpr const char* kDesc[FactoryBank::kCategories] = {
        "Nestabilni analogni oscilatori, drift i topla saturacija.",
        "Eksperimentalni lead: glide, vibrato i rezonantni filter.",
        "Polomljene klavijature: ostarjele komponente i lagana degradacija.",
        "Industrijski bas: sub, saturacija i agresivan filter envelope.",
        "Granularna tekstura iz internog bafera E1, bez sampleova.",
        "Digitalna korupcija: bit-redukcija, glitch, fold i dropouti.",
        "Ograničena povratna sprega E4 na rubu samooscilacije.",
        "Dizajn zvuka: chaos modulacija, State Engine u pokretu.",
        "Sekvenca: proceduralni pattern sinhronizovan sa hostom.",
        "Sintetizovani bubnjevi i ritam (pokreni host ili RUN)." };
    constexpr const char* kA[] = { "RUSTED", "COLD", "BROKEN", "HOLLOW", "ORBITAL", "MAGNETIC", "DEAD", "SILENT", "FERRIC", "BURNT", "STATIC", "LEAKING",
        "HEAVY", "GLASS", "CARBON", "NEON", "TESLA", "VACUUM", "GRID", "RADIANT", "COPPER", "FROZEN", "SHIFTED", "DUSTY", "SALT", "IRON", "PALE", "ACID" };
    constexpr const char* kN[] = { "VALVE", "SIGNAL", "RELAY", "CIRCUIT", "PULSE", "TRANSMITTER", "FURNACE", "MACHINE", "GENERATOR", "TERMINAL", "COIL", "CARRIER",
        "REACTOR", "TAPE", "CORE", "BEACON", "DRONE", "FOUNDRY", "MATRIX", "CHAMBER", "ANTENNA", "DYNAMO", "LATTICE", "ENGINE", "WIRE", "FIELD", "PISTON" };
    constexpr const char* kSuffix[] = { "", "", "", " II", " MK2", " X", " 7U", " 344", " 504", "" };

    struct Builder
    {
        std::array<float, pi::kCount>& v;
        Rng& r;
        void set (pi::Id id, float value) { v[static_cast<size_t> (id)] = value; }
        void norm (pi::Id id, float n) { v[static_cast<size_t> (id)] = paramDenorm (id, n); }
        float u (float lo, float hi) { return lo + (hi - lo) * r.uniform(); }
        void normR (pi::Id id, float lo, float hi) { norm (id, u (lo, hi)); }
        void setR (pi::Id id, float lo, float hi) { set (id, u (lo, hi)); }
        int pick (int n) { return static_cast<int> (r.below (static_cast<std::uint32_t> (n))); }
        bool chance (float p) { return r.uniform() < p; }
        void route (int slot, ModSrc s, ModDst d, float amt)
        {
            static constexpr pi::Id src[4] = { pi::mm_0_src, pi::mm_1_src, pi::mm_2_src, pi::mm_3_src };
            static constexpr pi::Id dst[4] = { pi::mm_0_dst, pi::mm_1_dst, pi::mm_2_dst, pi::mm_3_dst };
            static constexpr pi::Id am[4] = { pi::mm_0_amt, pi::mm_1_amt, pi::mm_2_amt, pi::mm_3_amt };
            set (src[slot], static_cast<float> (static_cast<int> (s)));
            set (dst[slot], static_cast<float> (static_cast<int> (d)));
            set (am[slot], amt);
        }
    };

    void common (Builder& b)
    {
        // neutralna polazna tačka: matrica prazna (GUI ima demo rute u prva 4 slota), sigurni izlaz
        for (int s = 0; s < 4; ++s) b.route (s, ModSrc::Off, ModDst::Off, 0.0f);
        b.set (pi::out_limit, 1); b.set (pi::safe_limit, 1); b.set (pi::e3_guard, 1);
        b.set (pi::seq_run, 0);
        b.set (pi::mix_e2, -48); b.set (pi::mix_e3, -48); b.set (pi::mix_e4, -48);   // engine slojevi se uključuju po receptu
        b.set (pi::e4_amount, 0);
    }

    void analogBase (Builder& b)
    {
        b.set (pi::e1_oscA_wave, static_cast<float> (b.pick (5)));
        b.set (pi::e1_oscB_wave, static_cast<float> (b.pick (3)));
        b.setR (pi::e1_oscB_level, 0.2f, 0.8f);
        b.setR (pi::e1_oscB_detune, -0.25f, 0.25f);
        b.set (pi::e1_oscB_oct, b.chance (0.3f) ? -1.0f : 0.0f);
    }
} // namespace

const char* FactoryBank::categoryName (int c) noexcept { return kNames[clamp (c, 0, kCategories - 1)]; }

int FactoryBank::categoryOf (int index) noexcept
{
    int acc = 0;
    for (int c = 0; c < kCategories; ++c) { acc += kCounts[c]; if (index < acc) return c; }
    return kCategories - 1;
}

std::string FactoryBank::nameOf (int index)
{
    const int c = categoryOf (index);
    constexpr int nA = static_cast<int> (std::size (kA)), nN = static_cast<int> (std::size (kN)), nS = static_cast<int> (std::size (kSuffix));
    return std::string (kA[(index * 7 + c * 3) % nA]) + " " + kN[(index * 11 + c * 5 + index / nA) % nN] + kSuffix[(index * 3 + c) % nS];
}

FactoryPreset FactoryBank::make (int index)
{
    index = clamp (index, 0, kCount - 1);
    FactoryPreset p;
    p.category = categoryOf (index);
    p.name = nameOf (index);
    p.description = kDesc[p.category];
    for (int i = 0; i < pi::kCount; ++i) p.values[static_cast<size_t> (i)] = pi::meta[i].def;

    Rng r (static_cast<std::uint32_t> (index) * 2654435761u + 12345u);
    Builder b { p.values, r };
    common (b);

    switch (p.category)
    {
        case 0:   // ANALOG UNSTABLE
            analogBase (b);
            b.normR (pi::e1_drift, .2f, .6f); b.normR (pi::e1_instab, .1f, .4f); b.normR (pi::e1_aging, .1f, .5f); b.normR (pi::e1_sat, .1f, .4f);
            b.set (pi::e1_flt_type, b.chance (.5f) ? 0.0f : 2.0f); b.normR (pi::e1_flt_cut, .35f, .75f); b.normR (pi::e1_flt_res, .1f, .6f);
            b.setR (pi::e1_flt_env, .1f, .5f); b.setR (pi::amp_a, 5, 400); b.setR (pi::amp_r, 300, 2500); b.setR (pi::mfx_rev_mix, .15f, .35f);
            break;
        case 1:   // EXPERIMENTAL LEADS
            analogBase (b);
            b.set (pi::voice_mode, b.chance (.6f) ? 1.0f : 2.0f); b.set (pi::voice_unison, static_cast<float> (2 + b.pick (3)));
            b.setR (pi::voice_glide, 20, 150); b.set (pi::voice_legato, 1);
            b.set (pi::e1_flt_type, static_cast<float> (b.pick (2))); b.normR (pi::e1_flt_cut, .5f, .85f); b.normR (pi::e1_flt_res, .3f, .7f); b.setR (pi::e1_flt_env, .2f, .6f);
            b.set (pi::mfx_dly_on, 1); b.setR (pi::mfx_dly_mix, .12f, .28f);
            b.setR (pi::lfo_0_rate, 4.5f, 6.5f); b.set (pi::lfo_0_shape, 0);
            b.route (0, ModSrc::Lfo1, ModDst::E1Pitch, b.u (.004f, .012f));
            b.normR (pi::macro_instability, .05f, .3f);
            break;
        case 2:   // BROKEN KEYS
            b.set (pi::e1_oscA_wave, b.chance (.5f) ? 2.0f : 3.0f); b.set (pi::e1_oscB_wave, 3); b.setR (pi::e1_oscB_level, .2f, .5f); b.setR (pi::e1_oscB_detune, -.1f, .1f);
            b.setR (pi::amp_a, 1, 6); b.setR (pi::amp_d, 600, 1500); b.setR (pi::amp_s, 0, .2f); b.setR (pi::amp_r, 300, 800);
            b.normR (pi::e1_aging, .4f, .8f); b.normR (pi::e1_drift, .2f, .4f); b.normR (pi::e1_flt_cut, .45f, .7f);
            b.normR (pi::macro_destruction, .15f, .45f); b.setR (pi::e3_drop, .05f, .15f);
            b.route (0, ModSrc::Rnd1, ModDst::E1Pitch, b.u (.002f, .006f)); b.setR (pi::rnd_1_rate, .3f, 1.2f);
            break;
        case 3:   // INDUSTRIAL BASS
            b.set (pi::voice_mode, 1); b.set (pi::e1_oscA_oct, b.chance (.5f) ? -1.0f : -2.0f); b.set (pi::e1_oscB_oct, -1);
            b.set (pi::e1_oscA_wave, b.chance (.5f) ? 0.0f : 1.0f); b.setR (pi::e1_sub, .5f, .9f); b.setR (pi::e1_oscB_level, .2f, .6f);
            b.set (pi::e1_flt_type, b.chance (.5f) ? 0.0f : 2.0f); b.normR (pi::e1_flt_cut, .2f, .45f); b.normR (pi::e1_flt_res, .4f, .8f);
            b.normR (pi::e1_flt_drive, .4f, .8f); b.setR (pi::e1_flt_env, .4f, .9f); b.setR (pi::fenv_d, 80, 250); b.set (pi::fenv_s, 0);
            b.normR (pi::e1_sat, .4f, .8f); b.set (pi::mfx_sat_on, 1); b.normR (pi::mfx_sat_drive, .2f, .45f);
            b.set (pi::mix_e3, -9); b.setR (pi::e3_bits, 8, 12);
            break;
        case 4:   // GRANULAR TEXTURES
            b.set (pi::e1_oscA_wave, b.chance (.5f) ? 3.0f : 2.0f); b.setR (pi::amp_a, 300, 2000); b.setR (pi::amp_r, 2000, 5000); b.setR (pi::amp_s, .6f, 1);
            b.set (pi::mix_e1, b.u (-12, -6)); b.set (pi::mix_e2, 0); b.setR (pi::e2_mix, .7f, 1);
            b.setR (pi::e2_size, 60, 300); b.setR (pi::e2_density, 10, 60); b.setR (pi::e2_scatter, .3f, .9f);
            { static constexpr int iv[3] = { 0, 7, 12 }; b.set (pi::e2_pitchRnd, static_cast<float> (iv[b.pick (3)])); } b.set (pi::e2_reverse, b.chance (.4f) ? 1.0f : 0.0f);
            b.set (pi::e2_stereo, .85f); b.setR (pi::mfx_rev_mix, .3f, .5f); b.setR (pi::mfx_rev_decay, 3, 8);
            break;
        case 5:   // DIGITAL CORRUPTION
            analogBase (b);
            b.set (pi::mix_e3, 0); b.set (pi::mix_e1, b.u (-24, -12));
            b.setR (pi::e3_bits, 4, 10); b.setR (pi::e3_rate, .2f, .6f); b.setR (pi::e3_fold, .1f, .5f); b.setR (pi::e3_glitch, .2f, .6f); b.setR (pi::e3_drop, .1f, .3f);
            b.normR (pi::macro_destruction, .3f, .7f);
            if (b.chance (.3f)) { b.set (pi::state_auto, 1); b.setR (pi::state_time, 400, 3000); }
            break;
        case 6:   // FEEDBACK MACHINES
            b.set (pi::e1_oscA_wave, 3); b.setR (pi::amp_a, 1, 5); b.setR (pi::amp_d, 100, 400); b.set (pi::amp_s, 0); b.setR (pi::amp_r, 100, 400);
            b.set (pi::mix_e4, 0); b.setR (pi::e4_amount, .6f, .95f); b.normR (pi::e4_delay, .1f, .7f); b.setR (pi::e4_color, -.6f, .6f);
            b.setR (pi::e4_reso, .3f, .7f); b.setR (pi::e4_sat, .3f, .6f); b.setR (pi::e4_modDepth, .2f, .6f); b.set (pi::e4_scope, 0);
            b.normR (pi::macro_feedback, .3f, .6f);
            break;
        case 7:   // SOUND DESIGN
            analogBase (b);
            b.normR (pi::macro_chaos, .3f, .8f); b.set (pi::state_auto, 1); b.setR (pi::state_time, 200, 4000);
            b.setR (pi::e1_noise, 0, .3f);
            b.set (pi::mix_e2, b.u (-18, -3)); b.set (pi::mix_e3, b.u (-18, -3)); b.set (pi::mix_e4, b.u (-18, -3)); b.setR (pi::e4_amount, .3f, .7f);
            b.route (0, ModSrc::Lfo2, ModDst::Cutoff, b.u (.1f, .4f)); b.setR (pi::lfo_1_rate, .05f, 2);
            b.route (1, ModSrc::Chaos, ModDst::GrainPos, b.u (.2f, .5f));
            b.setR (pi::mfx_rev_mix, .25f, .45f);
            break;
        case 8:   // SEQUENCES
        case 9:   // DRUMS & RHYTHMS
        {
            p.hasPattern = true;
            PatternGenerator::Settings s;
            static constexpr int lens[4] = { 16, 16, 32, 64 };
            s.style = b.pick (9); s.length = lens[b.pick (4)];
            s.density = b.u (.3f, .75f); s.complexity = b.u (.2f, .7f); s.randomness = b.u (.1f, .5f); s.repeat = b.u (.4f, .9f);
            s.seed = static_cast<std::uint32_t> (index * 97 + 13);
            PatternGenerator::generate (p.pattern, s);
            b.set (pi::seq_length, s.length == 16 ? 0.0f : s.length == 32 ? 1.0f : 2.0f);
            b.set (pi::seq_run, 1); b.set (pi::gen_style, static_cast<float> (s.style)); b.set (pi::gen_seed, static_cast<float> (s.seed));
            b.setR (pi::seq_swing, 0, .35f);
            for (int lane = 0; lane < 8; ++lane)
            {
                const int base = static_cast<int> (pi::drum_0_corrupt) + lane * 13;
                b.set (static_cast<pi::Id> (base + 4), static_cast<float> (b.pick (3)));     // model
                b.setR (static_cast<pi::Id> (base + 12), -6, 6);                               // tune
                b.set (static_cast<pi::Id> (base + 2), b.u (0, .5f));                          // drive
                if (b.chance (.25f)) b.set (static_cast<pi::Id> (base + 0), b.u (0, .5f));     // corrupt
            }
            if (p.category == 8)
            {
                b.set (pi::mix_rhy, -6); b.set (pi::e1_oscA_wave, 0); b.setR (pi::amp_d, 120, 400); b.set (pi::amp_s, .2f);
                b.route (0, ModSrc::RhyGate, ModDst::Cutoff, b.u (.15f, .4f));
            }
            b.set (pi::mfx_comp_on, 1); b.setR (pi::mfx_rev_mix, .05f, .18f);
            break;
        }
        default: break;
    }
    return p;
}
} // namespace mf::dsp

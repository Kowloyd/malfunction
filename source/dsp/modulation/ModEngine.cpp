#include "ModEngine.h"

#include <cmath>

namespace mf::dsp
{
namespace
{
    struct Target { pi::Id id; float amount; };

    // ---- makro mape (normalizovani offset pri makrou = 1.0, MALFUNCTION mod)
    constexpr Target kInstability[] = { { pi::e1_drift, .6f }, { pi::e1_instab, .7f }, { pi::e1_flt_instab, .5f }, { pi::e4_instab, .4f }, { pi::e1_thermal, .3f } };
    constexpr Target kDestruction[] = { { pi::e3_bits, -.75f }, { pi::e3_rate, .5f }, { pi::e3_fold, .6f }, { pi::e1_sat, .5f }, { pi::mix_e3, .5f }, { pi::mix_e1, -.2f }, { pi::e3_artif, .3f } };
    constexpr Target kFragment[] = { { pi::e2_frag, .8f }, { pi::e3_drop, .5f }, { pi::e3_glitch, .6f }, { pi::e2_scatter, .4f }, { pi::mix_e2, .35f } };
    constexpr Target kChaos[] = { { pi::e3_phase, .5f }, { pi::e2_pitchRnd, .5f }, { pi::e3_smear, .4f }, { pi::chaos_rate, .4f } };
    constexpr Target kFeedback[] = { { pi::e4_amount, .8f }, { pi::mix_e4, .5f }, { pi::e4_reso, .4f }, { pi::e4_sat, .3f } };
    constexpr Target kDecay[] = { { pi::e3_loss, .6f }, { pi::e3_collapse, .5f }, { pi::e1_aging, .5f }, { pi::mfx_rev_decay, .3f } };

    // ---- STATE ENGINE: vektor offseta po stanju
    constexpr Target kUnstable[] = { { pi::e1_drift, .4f }, { pi::e1_instab, .5f }, { pi::e1_flt_instab, .3f }, { pi::e4_instab, .3f } };
    constexpr Target kDegrading[] = { { pi::e1_drift, .3f }, { pi::e3_bits, -.5f }, { pi::e3_rate, .4f }, { pi::e3_drop, .2f }, { pi::e1_aging, .5f }, { pi::mix_e3, .3f } };
    constexpr Target kCollapse[] = { { pi::e3_glitch, .7f }, { pi::e3_drop, .5f }, { pi::e3_fold, .6f }, { pi::e3_collapse, .6f }, { pi::e4_amount, .5f },
                                     { pi::e2_frag, .6f }, { pi::e3_bits, -.6f }, { pi::mix_e3, .5f }, { pi::mix_e1, -.25f } };
    constexpr Target kRecovery[] = { { pi::e1_drift, .15f }, { pi::e1_instab, .1f }, { pi::e3_drop, .05f } };

    template <size_t N>
    void apply (ParamFrame& f, const Target (&t)[N], float k) noexcept
    {
        if (k == 0.0f) return;
        for (const auto& x : t) f.offset[static_cast<size_t> (x.id)] += x.amount * k;
    }

    float smoothstep (float x) noexcept { x = x < 0 ? 0 : (x > 1 ? 1 : x); return x * x * (3.0f - 2.0f * x); }
} // namespace

void ModEngine::prepare (double sampleRate, int controlInterval) noexcept
{
    sr = sampleRate;
    dt = controlInterval / sampleRate;
}

void ModEngine::reset (std::uint32_t seed) noexcept
{
    rng.setSeed (seed * 2654435761u + 7u);
    for (int k = 0; k < 4; ++k)
    {
        lfoPhase[static_cast<size_t> (k)] = 0;
        lfoRng[static_cast<size_t> (k)].setSeed (seed + 101u * static_cast<std::uint32_t> (k + 1));
        lfoRnd[static_cast<size_t> (k)] = lfoRndPrev[static_cast<size_t> (k)] = lfoWalk[static_cast<size_t> (k)] = 0;
        lfoChaos[static_cast<size_t> (k)] = 0.37f;
        rndPhase[static_cast<size_t> (k)] = 0;
        rndA[static_cast<size_t> (k)] = rndB[static_cast<size_t> (k)] = 0;
        lfoCycle[static_cast<size_t> (k)] = 0;
    }
    driftV.fill (0); driftT.fill (0); probGate.fill (0);
    lx = 0.1; ly = 0; lz = 0;
    lastProbStep = -1; internalClock = 0;
    state = from = MachineState::Normal;
    stateBlend = 1.0f; stateTimer = 0.0f;
    g = {};
}

void ModEngine::process (ParamFrame& f, const ModSourceValues& lastVoice) noexcept
{
    f.offset.fill (0.0f);
    const float fdt = static_cast<float> (dt);

    // ================= izvori =================
    static constexpr pi::Id lfoRate[4] = { pi::lfo_0_rate, pi::lfo_1_rate, pi::lfo_2_rate, pi::lfo_3_rate };
    static constexpr pi::Id lfoShape[4] = { pi::lfo_0_shape, pi::lfo_1_shape, pi::lfo_2_shape, pi::lfo_3_shape };
    static constexpr pi::Id lfoSync[4] = { pi::lfo_0_sync, pi::lfo_1_sync, pi::lfo_2_sync, pi::lfo_3_sync };
    static constexpr pi::Id lfoRetrig[4] = { pi::lfo_0_retrig, pi::lfo_1_retrig, pi::lfo_2_retrig, pi::lfo_3_retrig };
    static constexpr pi::Id lfoPh[4] = { pi::lfo_0_phase, pi::lfo_1_phase, pi::lfo_2_phase, pi::lfo_3_phase };
    static constexpr pi::Id lfoSm[4] = { pi::lfo_0_smooth, pi::lfo_1_smooth, pi::lfo_2_smooth, pi::lfo_3_smooth };
    static constexpr double kDivBeats[9] = { 32, 16, 8, 4, 2, 1, 0.5, 0.25, 0.125 };   // 8 taktova … 1/32

    for (int k = 0; k < 4; ++k)
    {
        const auto K = static_cast<size_t> (k);
        double hz = f.raw (lfoRate[k]);
        if (f.on (lfoSync[k]))
        {
            const int div = static_cast<int> (std::lround (paramNorm (lfoRate[k], static_cast<float> (hz)) * 8.0));
            hz = bpm / 60.0 / kDivBeats[div];
        }
        if (retrigPending && f.on (lfoRetrig[k])) lfoPhase[K] = 0.0;
        const double ph0 = f.raw (lfoPh[k]) / 360.0;
        lfoPhase[K] += hz * dt;
        if (lfoPhase[K] >= 1.0)
        {
            lfoPhase[K] -= std::floor (lfoPhase[K]);
            ++lfoCycle[K];
            auto& r = lfoRng[K];
            lfoRndPrev[K] = lfoRnd[K];
            lfoRnd[K] = r.bipolar();
            lfoWalk[K] = clamp (lfoWalk[K] + r.bipolar() * 0.35f, -1.0f, 1.0f);
            lfoChaos[K] = 3.91f * lfoChaos[K] * (1.0f - lfoChaos[K]);
        }
        double p = lfoPhase[K] + ph0;
        p -= std::floor (p);
        const auto t = static_cast<float> (p);
        float y = 0.0f;
        switch (f.choice (lfoShape[k]))
        {
            case 0: y = std::sin (kTwoPi * t); break;                                         // SINE
            case 1: y = 1.0f - 4.0f * std::fabs (t - 0.5f); break;                            // TRIANGLE
            case 2: y = t < 0.5f ? 1.0f : -1.0f; break;                                       // SQUARE
            case 3: y = std::round (lfoRnd[K] * 4.0f) / 4.0f; break;                          // RND STEP
            case 4: { const float s = 0.5f - 0.5f * std::cos (kPi * t); y = lfoRndPrev[K] + (lfoRnd[K] - lfoRndPrev[K]) * s; break; } // RND SMOOTH
            case 5: y = lfoRnd[K]; break;                                                     // S & H
            case 6: y = lfoWalk[K]; break;                                                    // BROWNIAN
            default: y = lfoChaos[K] * 2.0f - 1.0f; break;                                    // CHAOTIC
        }
        const float sm = f.raw (lfoSm[k]);
        const float a = sm <= 0.0f ? 1.0f : 1.0f - std::exp (-fdt / (sm * 0.25f));
        lfoOut[K] += (y - lfoOut[K]) * a;
        g.v[static_cast<int> (ModSrc::Lfo1) + k] = lfoOut[K];
    }
    retrigPending = false;

    static constexpr pi::Id rndRate[4] = { pi::rnd_1_rate, pi::rnd_2_rate, pi::rnd_3_rate, pi::rnd_4_rate };
    for (int k = 0; k < 4; ++k)
    {
        const auto K = static_cast<size_t> (k);
        rndPhase[K] += f.raw (rndRate[k]) * dt;
        if (rndPhase[K] >= 1.0) { rndPhase[K] -= std::floor (rndPhase[K]); rndA[K] = rndB[K]; rndB[K] = rng.bipolar(); }
        const auto t = static_cast<float> (rndPhase[K]);
        g.v[static_cast<int> (ModSrc::Rnd1) + k] = rndA[K] + (rndB[K] - rndA[K]) * t;
    }

    static constexpr pi::Id driftDepth[2] = { pi::drift_1_depth, pi::drift_2_depth };
    for (int k = 0; k < 2; ++k)
    {
        const auto K = static_cast<size_t> (k);
        if (rng.uniform() < 0.12f * fdt * 4.0f) driftT[K] = rng.bipolar();
        driftV[K] += (driftT[K] - driftV[K]) * clamp (0.25f * fdt, 0.0f, 1.0f);
        g.v[static_cast<int> (ModSrc::Drift1) + k] = driftV[K] * f.raw (driftDepth[k]);
    }

    // PROB: gate na svaku šesnaestinu (host transport ili interni 120 BPM sat)
    internalClock += dt * bpm / 60.0;
    const double beats = playing ? ppq : internalClock;
    const long long step = static_cast<long long> (std::floor (beats * 4.0));
    if (step != lastProbStep)
    {
        lastProbStep = step;
        probGate[0] = rng.uniform() < f.raw (pi::prob_1) ? 1.0f : 0.0f;
        probGate[1] = rng.uniform() < f.raw (pi::prob_2) ? 1.0f : 0.0f;
    }
    g[ModSrc::Prob1] = probGate[0];
    g[ModSrc::Prob2] = probGate[1];

    // Lorenz chaos (RK2), normalizovan
    {
        const double s = f.raw (pi::chaos_sigma), r = f.raw (pi::chaos_rho), b = f.raw (pi::chaos_beta);
        const double h = (0.002 + f.get (pi::chaos_rate) * 0.03) * (dt * 48000.0 / 32.0);
        const auto d = [&] (double x, double y, double z, double& dx, double& dy, double& dz) { dx = s * (y - x); dy = x * (r - z) - y; dz = x * y - b * z; };
        double k1x, k1y, k1z, k2x, k2y, k2z;
        d (lx, ly, lz, k1x, k1y, k1z);
        d (lx + h * k1x, ly + h * k1y, lz + h * k1z, k2x, k2y, k2z);
        lx += 0.5 * h * (k1x + k2x); ly += 0.5 * h * (k1y + k2y); lz += 0.5 * h * (k1z + k2z);
        if (! std::isfinite (lx) || std::fabs (lx) > 1000.0) { lx = 0.1; ly = 0; lz = 0; }
        g[ModSrc::Chaos] = clamp (static_cast<float> (lx / 20.0), -1.0f, 1.0f);
    }

    g[ModSrc::Aftertouch] = at;
    g[ModSrc::ModWheel] = wheel;
    g[ModSrc::RhyGate] = rGate;
    g[ModSrc::RhyAccent] = rAcc;
    g[ModSrc::RhyVelocity] = rVel;
    g[ModSrc::RhyStep] = rStep;
    // izvori glasa (ENV, velocity, MPE, key) za globalna odredišta: poslednji aktivni glas
    for (ModSrc s : { ModSrc::Env1, ModSrc::Env2, ModSrc::Env3, ModSrc::Env4, ModSrc::Velocity, ModSrc::MpeX, ModSrc::MpeY, ModSrc::MpeZ, ModSrc::KeyTrack })
        g[s] = lastVoice[s];

    // ================= matrica =================
    nCompiled = 0;
    static constexpr pi::Id mmSrc[kSlots] = { pi::mm_0_src, pi::mm_1_src, pi::mm_2_src, pi::mm_3_src, pi::mm_4_src, pi::mm_5_src, pi::mm_6_src, pi::mm_7_src,
        pi::mm_8_src, pi::mm_9_src, pi::mm_10_src, pi::mm_11_src, pi::mm_12_src, pi::mm_13_src, pi::mm_14_src, pi::mm_15_src, pi::mm_16_src,
        pi::mm_17_src, pi::mm_18_src, pi::mm_19_src, pi::mm_20_src, pi::mm_21_src, pi::mm_22_src, pi::mm_23_src };
    static constexpr pi::Id mmDst[kSlots] = { pi::mm_0_dst, pi::mm_1_dst, pi::mm_2_dst, pi::mm_3_dst, pi::mm_4_dst, pi::mm_5_dst, pi::mm_6_dst, pi::mm_7_dst,
        pi::mm_8_dst, pi::mm_9_dst, pi::mm_10_dst, pi::mm_11_dst, pi::mm_12_dst, pi::mm_13_dst, pi::mm_14_dst, pi::mm_15_dst, pi::mm_16_dst,
        pi::mm_17_dst, pi::mm_18_dst, pi::mm_19_dst, pi::mm_20_dst, pi::mm_21_dst, pi::mm_22_dst, pi::mm_23_dst };
    static constexpr pi::Id mmAmt[kSlots] = { pi::mm_0_amt, pi::mm_1_amt, pi::mm_2_amt, pi::mm_3_amt, pi::mm_4_amt, pi::mm_5_amt, pi::mm_6_amt, pi::mm_7_amt,
        pi::mm_8_amt, pi::mm_9_amt, pi::mm_10_amt, pi::mm_11_amt, pi::mm_12_amt, pi::mm_13_amt, pi::mm_14_amt, pi::mm_15_amt, pi::mm_16_amt,
        pi::mm_17_amt, pi::mm_18_amt, pi::mm_19_amt, pi::mm_20_amt, pi::mm_21_amt, pi::mm_22_amt, pi::mm_23_amt };
    static constexpr pi::Id mmPol[kSlots] = { pi::mm_0_pol, pi::mm_1_pol, pi::mm_2_pol, pi::mm_3_pol, pi::mm_4_pol, pi::mm_5_pol, pi::mm_6_pol, pi::mm_7_pol,
        pi::mm_8_pol, pi::mm_9_pol, pi::mm_10_pol, pi::mm_11_pol, pi::mm_12_pol, pi::mm_13_pol, pi::mm_14_pol, pi::mm_15_pol, pi::mm_16_pol,
        pi::mm_17_pol, pi::mm_18_pol, pi::mm_19_pol, pi::mm_20_pol, pi::mm_21_pol, pi::mm_22_pol, pi::mm_23_pol };
    static constexpr pi::Id mmOn[kSlots] = { pi::mm_0_on, pi::mm_1_on, pi::mm_2_on, pi::mm_3_on, pi::mm_4_on, pi::mm_5_on, pi::mm_6_on, pi::mm_7_on,
        pi::mm_8_on, pi::mm_9_on, pi::mm_10_on, pi::mm_11_on, pi::mm_12_on, pi::mm_13_on, pi::mm_14_on, pi::mm_15_on, pi::mm_16_on,
        pi::mm_17_on, pi::mm_18_on, pi::mm_19_on, pi::mm_20_on, pi::mm_21_on, pi::mm_22_on, pi::mm_23_on };

    for (int slot = 0; slot < kSlots; ++slot)
    {
        const int s = f.choice (mmSrc[slot]), d = f.choice (mmDst[slot]);
        const float amt = f.raw (mmAmt[slot]);
        if (s <= 0 || d <= 0 || s >= kNumSrc || d >= kNumDst || ! f.on (mmOn[slot]) || amt == 0.0f) continue;
        compiled[static_cast<size_t> (nCompiled++)] = { static_cast<ModSrc> (s), static_cast<ModDst> (d), amt, f.choice (mmPol[slot]) == 1 };
    }

    // globalna odredišta matrice (uključujući makroe → zato prije makro mapa)
    pitchExtra = 0.0f;
    for (int r = 0; r < nCompiled; ++r)
    {
        const auto& rt = compiled[static_cast<size_t> (r)];
        if (isVoiceDest (rt.dst)) continue;
        const int p = destParam (rt.dst);
        if (p < 0) continue;
        f.offset[static_cast<size_t> (p)] += shapeSource (rt.src, g[rt.src], rt.unipolar) * rt.amount;
    }

    // ================= makroi =================
    const float modeScale = f.on (pi::mode_malfunction) ? 1.0f : 0.35f;
    addMacroOffsets (f, modeScale, g[ModSrc::Chaos]);

    // ================= STATE ENGINE =================
    advanceState (f);
    addStateOffsets (f, modeScale * f.raw (pi::state_intensity));

    // ================= RHYTHM → MOD =================
    const float rg = rGate;
    if (rg > 0.0f)
    {
        pitchExtra += f.raw (pi::rmod_pitch) * rg * 12.0f;
        f.offset[pi::e1_flt_cut] += f.raw (pi::rmod_cut) * rg * 0.5f;
        f.offset[pi::e2_size] += f.raw (pi::rmod_grain) * rg * 0.5f;
        f.offset[pi::e3_bits] -= f.raw (pi::rmod_corr) * rg * 0.5f;
        f.offset[pi::e4_amount] += f.raw (pi::rmod_fb) * rg * 0.5f;
        f.offset[pi::chaos_rate] += f.raw (pi::rmod_chaos) * rg * 0.5f;
        f.offset[pi::fx_0_mix] += f.raw (pi::rmod_fx) * rg * 0.5f;
        f.offset[pi::master_level] += f.raw (pi::rmod_master) * rg * 0.25f;
    }
}

void ModEngine::addMacroOffsets (ParamFrame& f, float scale, float chaosValue) noexcept
{
    const float mi = clamp (f.get (pi::macro_instability), 0.0f, 1.0f) * scale;
    const float md = clamp (f.get (pi::macro_destruction), 0.0f, 1.0f) * scale;
    const float mf_ = clamp (f.get (pi::macro_fragment), 0.0f, 1.0f) * scale;
    const float mc = clamp (f.get (pi::macro_chaos), 0.0f, 1.0f) * scale;
    const float mb = clamp (f.get (pi::macro_feedback), 0.0f, 1.0f) * scale;
    const float my = clamp (f.get (pi::macro_decay), 0.0f, 1.0f) * scale;
    apply (f, kInstability, mi);
    apply (f, kDestruction, md);
    apply (f, kFragment, mf_);
    apply (f, kChaos, mc);
    apply (f, kFeedback, mb);
    apply (f, kDecay, my);
    // CHAOS makro takođe vodi Lorenz generator na cutoff, feedback delay i poziciju zrna
    if (mc > 0.0f)
    {
        f.offset[pi::e1_flt_cut] += chaosValue * 0.3f * mc;
        f.offset[pi::e4_delay] += chaosValue * 0.2f * mc;
        f.offset[pi::e2_pos] += chaosValue * 0.3f * mc;
    }
}

void ModEngine::advanceState (const ParamFrame& f) noexcept
{
    const float fdt = static_cast<float> (dt);
    const float transit = std::max (0.005f, f.raw (pi::state_time) * 0.001f);
    auto go = [&] (MachineState next) {
        if (next == state) return;
        from = state;
        state = next;
        stateBlend = 0.0f;
        stateTimer = 0.0f;
        dwell = (4.0f + 8.0f * rng.uniform()) * (1.5f - 0.9f * f.raw (pi::state_intensity));
    };

    const int p = f.choice (pi::state_current);
    if (f.on (pi::state_auto))
    {
        if (p != lastStateParam) go (static_cast<MachineState> (clamp (p, 0, 4)));   // ručni skok i dalje radi
        stateTimer += fdt;
        if (stateBlend >= 1.0f && stateTimer > dwell)
            go (static_cast<MachineState> ((static_cast<int> (state) + 1) % static_cast<int> (MachineState::Count)));
    }
    else if (p != static_cast<int> (state))
    {
        go (static_cast<MachineState> (clamp (p, 0, 4)));
    }
    lastStateParam = p;
    stateBlend = std::min (1.0f, stateBlend + fdt / transit);
}

void ModEngine::addStateOffsets (ParamFrame& f, float scale) const noexcept
{
    const float s = smoothstep (stateBlend);
    auto add = [&] (MachineState st, float k) {
        switch (st)
        {
            case MachineState::Unstable:  apply (f, kUnstable, k); break;
            case MachineState::Degrading: apply (f, kDegrading, k); break;
            case MachineState::Collapse:  apply (f, kCollapse, k); break;
            case MachineState::Recovery:  apply (f, kRecovery, k); break;
            default: break;
        }
    };
    add (from, (1.0f - s) * scale);
    add (state, s * scale);
}
} // namespace mf::dsp

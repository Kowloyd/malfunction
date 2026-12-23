#include "AnalogVoice.h"

namespace mf::dsp
{
void AnalogVoice::prepare (double sampleRate, int ctlInterval, int idx, std::uint32_t unitSeed) noexcept
{
    sr = sampleRate;
    controlInterval = ctlInterval;
    index = idx;
    oscA.prepare (sr);
    oscB.prepare (sr);
    filter.prepare (sr * 2.0);
    amp.prepare (sr);
    fenv.prepare (sr);
    for (auto& e : modEnv) e.prepare (sr / controlInterval);
    comb.prepare (static_cast<int> (sr * 0.05) + 8);
    dc.prepare (sr, 10.0f);
    reseed (unitSeed);
    reset();
}

void AnalogVoice::reseed (std::uint32_t unitSeed) noexcept
{
    rng.setSeed (unitSeed * 7919u + static_cast<std::uint32_t> (index) * 104729u + 17u);
    ageDetuneA = rng.bipolar();
    ageDetuneB = rng.bipolar();
    agePw = rng.bipolar();
    ageCut = rng.bipolar();
}

void AnalogVoice::reset() noexcept
{
    active = false;
    amp.reset();
    fenv.reset();
    for (auto& e : modEnv) e.reset();
    filter.reset();
    for (auto& s : up) s.reset();
    for (auto& s : down) s.reset();
    comb.reset();
    hpPre.reset();
    dc.reset();
}

void AnalogVoice::start (int newNote, float vel, int ch, int uIndex, int uCount, bool glide, const VoiceShared& sh) noexcept
{
    const bool wasActive = active;
    note = newNote;
    channel = clamp (ch, 1, 16);
    const float e = std::exp2 (-sh.velCurve * 1.5f);
    velocity = std::pow (clamp (vel, 0.0f, 1.0f), e);
    targetPitch = static_cast<float> (newNote);
    if (! wasActive || ! glide) pitch = targetPitch;
    unisonPos = uCount > 1 ? static_cast<float> (uIndex) / static_cast<float> (uCount - 1) * 2.0f - 1.0f : 0.0f;
    unisonGain = 1.0f / std::sqrt (static_cast<float> (std::max (1, uCount)));

    if (! wasActive)
    {
        oscA.reset (rng.uniform());
        oscB.reset (rng.uniform());
        subPhase = 0;
        filter.reset();
        comb.reset();
        dc.reset();
    }
    if (sh.envReset && ! (sh.legato && wasActive)) { amp.reset(); fenv.reset(); for (auto& m : modEnv) m.reset(); }
    amp.noteOn();
    fenv.noteOn();
    for (auto& m : modEnv) m.noteOn();

    src[ModSrc::Velocity] = velocity;
    src[ModSrc::KeyTrack] = clamp ((static_cast<float> (newNote) - 60.0f) / 48.0f, -1.0f, 1.0f);
    active = true;
}

void AnalogVoice::retarget (int newNote, float vel) noexcept
{
    note = newNote;
    targetPitch = static_cast<float> (newNote);
    velocity = vel;
    src[ModSrc::Velocity] = vel;
    src[ModSrc::KeyTrack] = clamp ((static_cast<float> (newNote) - 60.0f) / 48.0f, -1.0f, 1.0f);
}

void AnalogVoice::release() noexcept
{
    amp.noteOff();
    fenv.noteOff();
    for (auto& m : modEnv) m.noteOff();
}

void AnalogVoice::control (const ParamFrame& f, const VoiceShared& sh) noexcept
{
    const float dtCtl = static_cast<float> (controlInterval / sr);

    // --- mod envelope-i (ENV 1–4) na kontrolnoj stopi
    static constexpr pi::Id envIds[4][4] = {
        { pi::env_0_a, pi::env_0_d, pi::env_0_s, pi::env_0_r }, { pi::env_1_a, pi::env_1_d, pi::env_1_s, pi::env_1_r },
        { pi::env_2_a, pi::env_2_d, pi::env_2_s, pi::env_2_r }, { pi::env_3_a, pi::env_3_d, pi::env_3_s, pi::env_3_r } };
    for (int k = 0; k < 4; ++k)
    {
        auto& e = modEnv[static_cast<size_t> (k)];
        e.setParameters (f.raw (envIds[k][0]), f.raw (envIds[k][1]), f.raw (envIds[k][2]), f.raw (envIds[k][3]));
        src.v[static_cast<int> (ModSrc::Env1) + k] = e.process();
    }
    src[ModSrc::MpeX] = sh.mpe ? sh.chanBend[static_cast<size_t> (channel)] : 0.0f;
    src[ModSrc::MpeY] = sh.mpe ? sh.chanTimbre[static_cast<size_t> (channel)] : 0.0f;
    src[ModSrc::MpeZ] = sh.mpe ? sh.chanPressure[static_cast<size_t> (channel)] : sh.aftertouch;

    // --- mod rute koje ciljaju glas
    VoiceModOffsets vo;
    for (int r = 0; r < sh.numRoutes; ++r)
    {
        const auto& rt = sh.routes[r];
        if (! isVoiceDest (rt.dst)) continue;
        const float raw = isVoiceSource (rt.src) ? src[rt.src] : (sh.globalSources ? (*sh.globalSources)[rt.src] : 0.0f);
        const float v = shapeSource (rt.src, raw, rt.unipolar) * rt.amount;
        switch (rt.dst)
        {
            case ModDst::E1Pitch:  vo.pitchSemis += v * 24.0f; break;
            case ModDst::E1Detune: vo.detune += v; break;
            case ModDst::E1Pwm:    vo.pwm += v; break;
            case ModDst::E1Drift:  vo.drift += v; break;
            case ModDst::Cutoff:   vo.cutoff += v; break;
            case ModDst::Reso:     vo.reso += v; break;
            case ModDst::Drive:    vo.drive += v; break;
            default: break;
        }
    }

    // --- nelinearni model: drift (spori slučajni hod) i instability (brzi jitter)
    const float tempK = 0.4f + sh.temperature / 25.0f * 0.6f;
    if (rng.uniform() < 0.35f * tempK * dtCtl * 4.0f) { driftTgtA = rng.bipolar(); driftTgtB = rng.bipolar(); }
    driftA += (driftTgtA - driftA) * clamp (0.6f * dtCtl * tempK, 0.0f, 1.0f);
    driftB += (driftTgtB - driftB) * clamp (0.5f * dtCtl * tempK, 0.0f, 1.0f);
    if (rng.uniform() < 9.0f * dtCtl) jitterTgt = rng.bipolar();
    jitter += (jitterTgt - jitter) * clamp (40.0f * dtCtl, 0.0f, 1.0f);

    const float driftAmt = clamp (f.get (pi::e1_drift, vo.drift), 0.0f, 1.0f);
    const float instab = f.get (pi::e1_instab);
    const float aging = clamp (f.get (pi::e1_aging) + sh.globalAge, 0.0f, 1.0f);
    const float tolerance = (0.4f + 6.0f * sh.tolerance) * (0.5f + sh.voiceVar * 3.0f);
    const float uDet = unisonPos * f.get (pi::voice_uDetune) * 50.0f;
    const float centsA = driftA * driftAmt * 25.0f + jitter * instab * 10.0f + ageDetuneA * aging * 6.0f * tolerance + uDet;
    const float centsB = driftB * driftAmt * 25.0f - jitter * instab * 8.0f + ageDetuneB * aging * 6.0f * tolerance + uDet;
    const float bend = sh.mpe ? sh.chanBend[static_cast<size_t> (channel)] * sh.mpeBendRange : sh.bendSemis;

    offA = 12.0f * static_cast<float> (f.choice (pi::e1_oscA_oct)) + f.get (pi::e1_oscA_detune, vo.detune) + vo.pitchSemis + bend + centsA * 0.01f;
    offB = 12.0f * static_cast<float> (f.choice (pi::e1_oscB_oct)) + f.get (pi::e1_oscB_detune, vo.detune) + vo.pitchSemis + bend + centsB * 0.01f;
    a4 = sh.a4;
    c.freqA = noteToHz (pitch + offA, a4);
    c.freqB = noteToHz (pitch + offB, a4);

    const auto wave = [] (int w) { return w == 1 ? Wave::Pulse : static_cast<Wave> (clamp (w, 0, 4)); };
    oscA.setWave (wave (f.choice (pi::e1_oscA_wave)));
    oscB.setWave (wave (f.choice (pi::e1_oscB_wave)));
    c.pwA = clamp (f.get (pi::e1_oscA_pw, vo.pwm) + agePw * aging * 0.05f, 0.05f, 0.95f);
    c.pwB = clamp (f.get (pi::e1_oscB_pw, vo.pwm) - agePw * aging * 0.05f, 0.05f, 0.95f);
    oscA.setPulseWidth (c.pwA);
    oscB.setPulseWidth (c.pwB);
    c.levA = f.get (pi::e1_oscA_level);
    c.levB = f.get (pi::e1_oscB_level);
    c.sub = f.get (pi::e1_sub);
    c.noise = f.get (pi::e1_noise);
    c.sync = f.on (pi::e1_sync);
    c.ring = f.on (pi::e1_ring);
    c.sat = f.get (pi::e1_sat);
    c.leak = f.get (pi::e1_leak);
    c.thermal = f.get (pi::e1_thermal);

    // --- filter
    c.ftype = static_cast<FilterType> (clamp (f.choice (pi::e1_flt_type), 0, 3));
    float cut = f.get (pi::e1_flt_cut, vo.cutoff);
    cut *= std::exp2 ((static_cast<float> (note) - 60.0f) / 12.0f * f.get (pi::e1_flt_key));
    const float fv = f.get (pi::e1_flt_vel);
    cut *= std::exp2 (fv * (velocity * 3.0f - 1.5f));
    cut *= std::exp2 (ageCut * aging * 0.35f + jitter * f.get (pi::e1_flt_instab) * 0.6f);
    c.cutoffHz = cut;
    c.fenvOct = f.get (pi::e1_flt_env) * 6.0f;
    c.reso = clamp (f.get (pi::e1_flt_res, vo.reso), 0.0f, 1.0f);
    c.drive = clamp (f.get (pi::e1_flt_drive, vo.drive), 0.0f, 1.0f);
    c.slope24 = f.on (pi::e1_flt_slope);
    c.selfOsc = f.on (pi::e1_flt_selfosc);
    c.hpHz = f.get (pi::e1_flt_hp);
    hpPre.setLowpass (sr, c.hpHz);

    // --- envelope-i i VCA
    amp.setParameters (f.raw (pi::amp_a), f.raw (pi::amp_d), f.raw (pi::amp_s), f.raw (pi::amp_r));
    fenv.setParameters (f.raw (pi::fenv_a), f.raw (pi::fenv_d), f.raw (pi::fenv_s), f.raw (pi::fenv_r));
    if (sh.envLoop && amp.getStage() == Adsr::Stage::Sustain) { amp.noteOn(); fenv.noteOn(); }
    c.envCurve = f.raw (pi::env_curve);
    c.velAmp = f.raw (pi::env_velAmp);
    c.gain = 0.25f * (1.0f - c.velAmp + c.velAmp * velocity) * unisonGain;
    const float pan = clamp (0.5f + 0.5f * (unisonPos * f.get (pi::voice_uSpread) + (static_cast<float> ((index * 37) % 17) / 8.0f - 1.0f) * sh.spread), 0.0f, 1.0f);
    c.gL = std::cos (pan * kPi * 0.5f);
    c.gR = std::sin (pan * kPi * 0.5f);
    glideCoeff = [&] {
        const float ms = f.raw (pi::voice_glide);
        return ms <= 0.0f ? 1.0f : 1.0f - std::exp (-4.6f / (ms * 0.001f * static_cast<float> (sr)));
    }();

    // --- per-voice feedback petlja (E4 scope = VOICE)
    c.comb = f.on (pi::e4_scope) && f.get (pi::e4_amount) > 0.001f;
    if (c.comb)
    {
        c.combAmt = clamp (f.get (pi::e4_amount), 0.0f, 1.0f) * 0.92f;
        c.combDelay = clamp (f.get (pi::e4_delay), 0.1f, 50.0f) * static_cast<float> (sr) * 0.001f;
        c.combSat = f.get (pi::e4_sat);
        c.combPol = f.on (pi::e4_polarity) ? 1.0f : -1.0f;
    }

    // --- oversampling faktor (promjena resetuje filter)
    if (sh.osFactor != osFactor)
    {
        osFactor = sh.osFactor == 4 ? 4 : (sh.osFactor == 2 ? 2 : 1);
        filter.prepare (sr * osFactor);
        for (auto& s : up) s.reset();
        for (auto& s : down) s.reset();
    }
    ctlCounter = 0;
}

float AnalogVoice::processFilterOS (float x) noexcept
{
    if (osFactor == 1) return filter.process (x);
    if (osFactor == 2)
    {
        const float a = filter.process (up[0].upFirst (x));
        const float b = filter.process (up[0].upSecond());
        return down[0].down (a, b);
    }
    // 4×: dvije kaskadne 2× faze
    const float h0 = up[0].upFirst (x), h1 = up[0].upSecond();
    const float a0 = filter.process (up[1].upFirst (h0)), a1 = filter.process (up[1].upSecond());
    const float b0 = filter.process (up[1].upFirst (h1)), b1 = filter.process (up[1].upSecond());
    return down[0].down (down[1].down (a0, a1), down[1].down (b0, b1));
}

bool AnalogVoice::render (float* L, float* R, int n, const float* fbIn) noexcept
{
    if (! active) return false;

    oscA.setFrequency (c.freqA);
    oscB.setFrequency (c.freqB);
    const float subInc = c.freqA / static_cast<float> (sr) * 0.5f;

    for (int i = 0; i < n; ++i)
    {
        if (pitch != targetPitch)
        {
            pitch += (targetPitch - pitch) * glideCoeff;
            if (std::fabs (targetPitch - pitch) < 1.0e-4f) pitch = targetPitch;
            oscA.setFrequency (noteToHz (pitch + offA, a4));
            oscB.setFrequency (noteToHz (pitch + offB, a4));
        }

        const double prevPhase = oscA.getPhase();
        const float a = oscA.process();
        if (c.sync && oscA.getPhase() < prevPhase) oscB.reset (0.0);
        float b = oscB.process();
        if (c.ring) b *= a;

        const float aL = a + c.leak * 0.06f * b, bL = b + c.leak * 0.06f * a;
        subPhase += subInc;
        if (subPhase >= 1.0) subPhase -= 1.0;

        float x = aL * c.levA + bL * c.levB + std::sin (kTwoPi * static_cast<float> (subPhase)) * c.sub + rng.bipolar() * c.noise * 0.5f;
        if (c.thermal > 0.0f) x += rng.bipolar() * c.thermal * 0.015f;
        if (fbIn != nullptr) x += fbIn[i];
        if (c.hpHz > 21.0f) x = hpPre.hp (x);
        if (c.sat > 0.0f) x = fastTanh (x * (1.0f + c.sat * 3.0f)) / (1.0f + c.sat * 0.5f);

        float ae = amp.process();
        const float fe = fenv.process();
        if ((ctlCounter++ & 3) == 0)
            filter.set (c.ftype, c.cutoffHz * std::exp2 (c.fenvOct * fe), c.reso, c.drive, c.slope24, c.selfOsc);

        float y = processFilterOS (x);
        if (c.envCurve != 0.0f)
        {
            const float k = 1.0f + 3.0f * std::fabs (c.envCurve);
            ae = c.envCurve > 0.0f ? std::pow (ae, k) : 1.0f - std::pow (1.0f - ae, k);
        }
        y *= ae * c.gain;

        if (c.comb)
        {
            const float d = comb.read (c.combDelay);
            const float y2 = y + c.combPol * c.combAmt * d;
            comb.push (fastTanh (y2 * (1.0f + c.combSat * 2.0f)));
            y = dc.process (y2);
        }

        L[i] += y * c.gL;
        R[i] += y * c.gR;
    }

    if (! amp.isActive()) active = false;
    return active;
}
} // namespace mf::dsp

#include "MalfunctionEngine.h"

#include <algorithm>
#include <chrono>

#include "core/Denormals.h"

namespace mf::dsp
{
void MalfunctionEngine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    maxBlock = std::max (32, maxBlockSize);
    const auto seed = static_cast<std::uint32_t> (frame.raw (pi::cal_seed));
    for (int v = 0; v < kVoices; ++v) voices[static_cast<size_t> (v)].prepare (sr, kControl, v, seed);
    lastUnitSeed = seed;
    mod.prepare (sr, kControl);
    granular.prepare (sr);
    corrupt.prepare (sr);
    feedback.prepare (sr);
    drums.prepare (sr);
    seq.prepare (sr);
    rack.prepare (sr, maxBlock);
    master.prepare (sr);
    for (auto* b : { &vL, &vR, &busL, &busR, &sendL, &sendR, &fbSeg }) b->assign (static_cast<size_t> (maxBlock), 0.0f);
    reset();
}

void MalfunctionEngine::reset() noexcept
{
    allocator.reset();
    for (auto& v : voices) v.reset();
    const auto seed = static_cast<std::uint32_t> (frame.raw (pi::mod_seed));
    mod.reset (seed);
    granular.reset (seed + 1);
    corrupt.reset (static_cast<std::uint32_t> (frame.raw (pi::e3_seed)));
    feedback.reset (seed + 2);
    drums.reset();
    seq.reset();
    rack.reset();
    master.reset();
    injRing.fill (0);
    e3pL = e3pR = e4pL = e4pR = busPL = busPR = 0;
    for (float& x : inj) x = 0;
    rGate = rAcc = rVel = rStep = 0;
    sampleCounter = 0;
    lastVoice = -1;
    adaptive = 1.0f;
}

void MalfunctionEngine::readConfig (bool realtime) noexcept
{
    const auto& f = frame;
    const int profile = f.choice (pi::perf_profile);                 // 0 ECO · 1 NORMAL · 2 EXTREME
    static constexpr int osTable[4] = { 1, 2, 4, 4 };
    int os = osTable[clamp (f.choice (pi::dsp_os), 0, 3)];
    os = std::min (os, profile == 0 ? 1 : profile == 1 ? 2 : 4);
    if (! realtime && f.on (pi::dsp_osOffline)) os = 4;
    shared.osFactor = os;
    static constexpr int grainCap[3] = { 64, 256, 1024 };
    const int adaptiveLimit = f.on (pi::dsp_adaptive) ? static_cast<int> (static_cast<float> (grainCap[clamp (profile, 0, 2)]) * adaptive) : grainCap[clamp (profile, 0, 2)];
    grainLimit = std::max (8, std::min (adaptiveLimit, static_cast<int> (f.raw (pi::dsp_grainLimit))));

    const int maxV = std::min (static_cast<int> (f.raw (pi::voice_poly)), profile == 0 ? 16 : 32);
    if (allocator.configure (static_cast<VoiceMode> (clamp (f.choice (pi::voice_mode), 0, 2)), maxV, static_cast<int> (f.raw (pi::voice_unison))))
        for (auto& v : voices) v.reset();
    allocator.setLegato (f.on (pi::voice_legato) || f.on (pi::env_legato));
    allocator.setStealing (f.on (pi::voice_steal));

    const auto seed = static_cast<std::uint32_t> (f.raw (pi::cal_seed));
    if (seed != lastUnitSeed) { for (auto& v : voices) v.reseed (seed); lastUnitSeed = seed; }
    trigNote = static_cast<int> (f.raw (pi::trig_note));
}

void MalfunctionEngine::applyCommands (int count, int channel) noexcept
{
    const bool glide = frame.raw (pi::voice_glide) > 0.0f;
    for (int i = 0; i < count; ++i)
    {
        const auto& c = cmds[static_cast<size_t> (i)];
        auto& v = voices[static_cast<size_t> (c.voice)];
        switch (c.type)
        {
            case VoiceCommand::Type::Start:
                v.start (c.note, c.velocity, channel > 0 ? channel : v.getChannel(), c.unisonIndex, c.unisonCount, glide, shared);
                v.control (frame, shared);   // odmah efektivne vrijednosti (inače bi prvih ≤ 32 odbirka bilo sa starim)
                lastVoice = c.voice;
                break;
            case VoiceCommand::Type::Retarget: v.retarget (c.note, c.velocity); break;
            case VoiceCommand::Type::Release:  v.release(); break;
        }
    }
}

void MalfunctionEngine::handleMidi (const MidiEvent& e) noexcept
{
    const auto& f = frame;
    const bool mpe = f.on (pi::midi_mpe);
    const int chFilter = f.choice (pi::midi_ch);            // 0 = OMNI
    if (! mpe && chFilter > 0 && e.channel != chFilter) return;
    const int masterCh = f.choice (pi::midi_zone) == 0 ? 1 : 16;
    const std::span<VoiceCommand> out (cmds);

    switch (e.type)
    {
        case MidiEvent::Type::NoteOn:
            if (e.data2 == 0) { if (e.data1 == trigNote) seq.triggerOff(); else applyCommands (allocator.noteOff (e.data1, out), 0); break; }
            if (e.data1 == trigNote) { seq.triggerOn(); break; }
            mod.noteOn();
            applyCommands (allocator.noteOn (e.data1, static_cast<float> (e.data2) / 127.0f, out), e.channel);
            break;
        case MidiEvent::Type::NoteOff:
            if (e.data1 == trigNote) { seq.triggerOff(); break; }
            applyCommands (allocator.noteOff (e.data1, out), 0);
            break;
        case MidiEvent::Type::Controller:
            if (e.data1 == 1) wheel = static_cast<float> (e.data2) / 127.0f;
            else if (e.data1 == 74) shared.chanTimbre[e.channel & 15u] = static_cast<float> (e.data2) / 127.0f;
            else if (e.data1 == 64 && f.on (pi::voice_sustain)) applyCommands (allocator.setSustain (e.data2 >= 64, out), 0);
            else if (e.data1 == 120 || e.data1 == 123) applyCommands (allocator.allNotesOff (out), 0);
            break;
        case MidiEvent::Type::AllNotesOff:
            applyCommands (allocator.allNotesOff (out), 0);
            break;
        case MidiEvent::Type::PitchBend:
            if (mpe && e.channel != masterCh) shared.chanBend[e.channel & 15u] = static_cast<float> (e.bend) / 8192.0f;
            else pbRaw = static_cast<float> (e.bend) / 8192.0f;
            break;
        case MidiEvent::Type::ChannelPressure:
        {
            const float c = f.raw (pi::midi_atCurve);
            const float v = std::pow (static_cast<float> (e.data2) / 127.0f, std::exp2 (-c * 1.5f));
            if (mpe) shared.chanPressure[e.channel & 15u] = v; else at = v;
            break;
        }
    }
}

void MalfunctionEngine::controlStep() noexcept
{
    const float dt = static_cast<float> (kControl / sr);
    rGate *= std::exp (-dt / 0.15f);
    rAcc *= std::exp (-dt / 0.25f);

    mod.setMidi (at, wheel);
    mod.setRhythm (rGate, rAcc, rVel, rStep);
    mod.setTransport (bpmNow, ppqNow, hostPlaying);
    static const ModSourceValues empty {};
    mod.process (frame, lastVoice >= 0 && voices[static_cast<size_t> (lastVoice)].isActive() ? voices[static_cast<size_t> (lastVoice)].sources() : empty);

    const auto& f = frame;
    shared.bendSemis = pbRaw * f.raw (pi::voice_pbRange) + mod.globalPitchSemis();
    shared.mpe = f.on (pi::midi_mpe);
    shared.mpeBendRange = f.raw (pi::midi_mpeBend);
    shared.aftertouch = at;
    shared.velCurve = f.raw (pi::midi_velCurve);
    shared.spread = f.get (pi::mix_pan);
    shared.a4 = f.raw (pi::cal_tune);
    shared.globalAge = f.raw (pi::cal_age);
    shared.temperature = f.raw (pi::cal_temp);
    shared.tolerance = f.raw (pi::cal_tol);
    shared.voiceVar = f.raw (pi::cal_voiceVar);
    shared.legato = f.on (pi::voice_legato) || f.on (pi::env_legato);
    shared.envReset = f.on (pi::env_reset);
    shared.envLoop = f.on (pi::env_loop);
    shared.routes = mod.routes();
    shared.numRoutes = mod.numRoutes();
    shared.globalSources = &mod.globals();

    for (auto& v : voices) if (v.isActive()) v.control (frame, shared);
    granular.control (frame, grainLimit);
    corrupt.control (frame);
    feedback.control (frame);
    fbMatrix.control (frame);
    drums.control (frame);

    const auto lvl = [&] (pi::Id db, pi::Id on) { return f.on (on) ? dbToGain (f.get (db)) : 0.0f; };
    mx.e1 = lvl (pi::mix_e1, pi::mix_e1_on);
    mx.e2 = lvl (pi::mix_e2, pi::mix_e2_on);
    mx.e3 = lvl (pi::mix_e3, pi::mix_e3_on);
    mx.e4 = lvl (pi::mix_e4, pi::mix_e4_on);
    mx.rhy = dbToGain (f.get (pi::mix_rhy)) * f.get (pi::rt_rhyBus);
    mx.e2src = f.choice (pi::e2_src);
    mx.e1gran = f.on (pi::rt_e1gran);
    mx.rhygran = f.on (pi::rt_rhygran);
    mx.busCorr = f.on (pi::rt_buscorr);
}

void MalfunctionEngine::renderSegment (int start, int n) noexcept
{
    if (n <= 0) return;
    float* L = vL.data() + start;
    float* R = vR.data() + start;
    std::fill (L, L + n, 0.0f);
    std::fill (R, R + n, 0.0f);

    // ubrizgavanje feedback matrice u E1 (kasni 64 odbirka → uvijek već izračunato)
    const float* fbIn = nullptr;
    if (std::fabs (frame.raw (pi::fb_0_0)) + std::fabs (frame.raw (pi::fb_1_0)) + std::fabs (frame.raw (pi::fb_2_0)) + std::fabs (frame.raw (pi::fb_3_0)) > 0.001f)
    {
        for (int i = 0; i < n; ++i) fbSeg[static_cast<size_t> (i)] = injRing[static_cast<size_t> ((sampleCounter + i - 64) & 127)];
        fbIn = fbSeg.data();
    }
    for (int v = 0; v < kVoices; ++v)
    {
        auto& voice = voices[static_cast<size_t> (v)];
        if (voice.isActive() && ! voice.render (L, R, n, fbIn)) allocator.voiceFinished (v);
    }

    for (int i = 0; i < n; ++i)
    {
        const auto I = static_cast<size_t> (start + i);
        const float e1L = vL[I] * mx.e1, e1R = vR[I] * mx.e1;

        // bubnjevi
        float dL, dR, sL, sR;
        drums.process (dL, dR, sL, sR);
        dL *= mx.rhy; dR *= mx.rhy;

        // E2 granular
        float gIn = 0, gInR = 0;
        switch (mx.e2src) { case 1: gIn = e3pL; gInR = e3pR; break; case 2: gIn = e4pL; gInR = e4pR; break; case 3: gIn = busPL; gInR = busPR; break; default: gIn = vL[I]; gInR = vR[I]; }
        if (mx.e2src != 0 && mx.e1gran) { gIn += vL[I]; gInR += vR[I]; }
        if (mx.rhygran) { gIn += dL; gInR += dR; }
        float g2L, g2R;
        granular.process (gIn + inj[1], gInR + inj[1], g2L, g2R);
        const float e2L = g2L * mx.e2, e2R = g2R * mx.e2;

        // E3 digital corrupt
        float c3L, c3R;
        const float cInL = (mx.busCorr ? vL[I] + g2L : vL[I]) + inj[2], cInR = (mx.busCorr ? vR[I] + g2R : vR[I]) + inj[2];
        corrupt.process (cInL, cInR, c3L, c3R);
        e3pL = c3L; e3pR = c3R;
        const float e3L = c3L * mx.e3, e3R = c3R * mx.e3;

        // E4 feedback
        float f4L, f4R;
        feedback.process (vL[I] + g2L + c3L * 0.5f + inj[3], vR[I] + g2R + c3R * 0.5f + inj[3], f4L, f4R);
        e4pL = f4L; e4pR = f4R;
        const float e4L = f4L * mx.e4, e4R = f4R * mx.e4;

        // feedback matrica (izlazi ovog odbirka → ulazi narednog)
        const float outs[4] = { 0.5f * (e1L + e1R), 0.5f * (g2L + g2R), 0.5f * (c3L + c3R), 0.5f * (f4L + f4R) };
        fbMatrix.process (outs, inj);
        injRing[static_cast<size_t> ((sampleCounter + i) & 127)] = inj[0];

        const float bL = e1L + e2L + e3L + e4L + dL, bR = e1R + e2R + e3R + e4R + dR;
        busPL = bL; busPR = bR;
        busL[I] = bL; busR[I] = bR;
        sendL[I] = sL * mx.rhy; sendR[I] = sR * mx.rhy;
    }
    sampleCounter += n;
}

void MalfunctionEngine::processChunk (float* L, float* R, int n, std::span<const MidiEvent> events, const Transport& tr) noexcept
{
    hostPlaying = tr.hostPlaying;
    bpmNow = tr.bpm > 0 ? tr.bpm : 120.0;
    const double ppqInc = bpmNow / 60.0 / sr;

    const int nh = seq.process (frame, tr, n, hits.data());
    size_t ei = 0;
    int hi = 0, pos = 0;
    while (pos < n)
    {
        // događaji na poziciji pos
        while (ei < events.size() && std::clamp (events[ei].sampleOffset, 0, n - 1) <= pos) handleMidi (events[ei++]);
        while (hi < nh && hits[static_cast<size_t> (hi)].offset <= pos)
        {
            const auto& h = hits[static_cast<size_t> (hi++)];
            drums.hit (h.lane, h.velocity, h.pitchSemis);
            rGate = std::max (rGate, std::min (1.0f, h.velocity));
            if (h.accent) rAcc = 1.0f;
            rVel = h.velocity;
            rStep = h.mod;
        }
        if ((sampleCounter % kControl) == 0)
        {
            ppqNow = tr.ppq + pos * ppqInc;
            controlStep();
            rack.control (frame);            // FX/master na kontrolnoj stopi → nezavisno od veličine bloka
            master.control (frame, bpmNow);
        }
        int next = std::min (n, pos + static_cast<int> (kControl - (sampleCounter % kControl)));
        if (ei < events.size()) next = std::min (next, std::max (pos + 1, std::clamp (events[ei].sampleOffset, 0, n - 1)));
        if (hi < nh) next = std::min (next, std::max (pos + 1, hits[static_cast<size_t> (hi)].offset));
        const int len = next - pos;
        renderSegment (pos, len);
        // FX rack → master FX za isti segment
        std::copy (busL.begin() + pos, busL.begin() + next, L + pos);
        std::copy (busR.begin() + pos, busR.begin() + next, R + pos);
        rack.process (L + pos, R + pos, sendL.data() + pos, sendR.data() + pos, len);
        for (int i = pos; i < next; ++i) master.process (L[i], R[i]);
        pos = next;
    }
}

void MalfunctionEngine::process (float* L, float* R, int n, std::span<const MidiEvent> events, const Transport& tr, bool realtime) noexcept
{
    const ScopedFlushDenormals noDenormals;
    const auto t0 = std::chrono::steady_clock::now();

    // PANIC / POWER
    const bool panic = frame.on (pi::safe_mute);
    if (panic && ! panicLatched) reset();
    panicLatched = panic;
    if (panic || ! frame.on (pi::power))
    {
        std::fill (L, L + n, 0.0f);
        std::fill (R, R + n, 0.0f);
        return;
    }

    readConfig (realtime);
    int done = 0;
    size_t ev = 0;
    Transport t = tr;
    std::array<MidiEvent, 256> local {};
    while (done < n)
    {
        const int len = std::min (maxBlock, n - done);
        size_t cnt = 0;
        while (ev < events.size() && events[ev].sampleOffset < done + len)
        {
            if (cnt < local.size()) { local[cnt] = events[ev]; local[cnt].sampleOffset -= done; ++cnt; }
            ++ev;
        }
        processChunk (L + done, R + done, len, std::span<const MidiEvent> (local.data(), cnt), t);
        t.ppq += len * (t.bpm > 0 ? t.bpm : 120.0) / 60.0 / sr;
        done += len;
    }

    // status
    int active = 0;
    for (const auto& v : voices) active += v.isActive() ? 1 : 0;
    st.activeVoices = active;
    st.seqStep = seq.currentStep();
    st.seqRunning = seq.isRunning();
    st.machineState = mod.currentState();
    st.grains = granular.activeGrains();
    st.fbLoop = feedback.loopGain();
    st.grDb = master.gainReduction();

    // adaptivni scheduler: kad blok troši > 70 % budžeta, smanji gornju granicu zrna
    if (realtime)
    {
        const double used = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const double budget = n / sr;
        adaptive = used > budget * 0.7 ? std::max (0.25f, adaptive * 0.9f) : std::min (1.0f, adaptive * 1.01f + 0.001f);
    }
}
} // namespace mf::dsp

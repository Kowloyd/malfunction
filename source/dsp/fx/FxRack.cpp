#include "FxRack.h"

#include "../core/Math.h"

#include <algorithm>

namespace mf::dsp
{
static_assert (pi::fx_1_bypass == pi::fx_0_bypass + 16 && pi::fx_7_type == pi::fx_0_bypass + 127 && pi::fx_0_p10 == pi::fx_0_bypass + 4,
               "fx.N.* parametri moraju biti blokovi od 16 u abecednom redu");

void FxRack::prepare (double sampleRate, int maxBlock)
{
    for (auto& s : slots)
    {
        s.mod[1] = makeChestitka();
        s.mod[2] = makeProstor();
        for (int t = 1; t < kTypes; ++t) s.mod[static_cast<size_t> (t)]->prepare (sampleRate, maxBlock);
    }
    for (auto* v : { &bufL, &bufR, &inL, &inR, &accL, &accR, &grpL, &grpR, &tmpL, &tmpR, &dryL, &dryR }) v->assign (static_cast<size_t> (maxBlock), 0.0f);
    fadeStep = static_cast<float> (1.0 / (0.005 * sampleRate));
    reset();
}

void FxRack::reset() noexcept
{
    for (auto& s : slots)
    {
        for (int t = 1; t < kTypes; ++t) s.mod[static_cast<size_t> (t)]->reset();
        s.gain = 0.0f;
    }
}

void FxRack::control (const ParamFrame& f) noexcept
{
    mode = f.choice (pi::rt_fxMode);
    sendA = f.get (pi::rt_sendA);
    sendB = f.get (pi::rt_sendB);
    ret = f.get (pi::rt_ret);
    inGain = dbToGain (f.get (pi::fx_in));
    outGain = dbToGain (f.get (pi::fx_out));
    wet = clamp (f.get (pi::fx_dry), 0.0f, 1.0f);
    for (int n = 0; n < kSlots; ++n)
    {
        auto& s = slots[static_cast<size_t> (n)];
        // fx.N.*: bypass, mix, p0, p1, p10, p11, p2 … p9, route, type (abecedno)
        const int b = static_cast<int> (pi::fx_0_bypass) + n * 16;
        s.bypass = f.on (static_cast<pi::Id> (b + 0));
        s.mix = f.get (static_cast<pi::Id> (b + 1));
        static constexpr int order[12] = { 2, 3, 6, 7, 8, 9, 10, 11, 12, 13, 4, 5 };   // p0..p11 → pozicija u bloku
        for (int k = 0; k < FxModule::kParams; ++k) s.p[static_cast<size_t> (k)] = f.get (static_cast<pi::Id> (b + order[k]));
        s.parallel = f.choice (static_cast<pi::Id> (b + 14)) == 1;
        s.pendingType = std::clamp (f.choice (static_cast<pi::Id> (b + 15)), 0, kTypes - 1);
        if (s.type != 0) s.mod[static_cast<size_t> (s.type)]->setParams (s.p.data(), s.mix);
    }
}

void FxRack::runSlot (Slot& s, float* L, float* R, int n) noexcept
{
    const bool wantOn = ! s.bypass && s.pendingType != 0 && s.pendingType == s.type;
    if (s.type == 0 && s.pendingType != 0) { s.type = s.pendingType; s.mod[static_cast<size_t> (s.type)]->reset(); s.mod[static_cast<size_t> (s.type)]->setParams (s.p.data(), s.mix); }
    if (s.type == 0) return;

    // efekat obrađuje kopiju, pa se crossfade-uje sa ulazom (bypass i promjena tipa bez klika)
    std::copy (L, L + n, bufL.begin());
    std::copy (R, R + n, bufR.begin());
    s.mod[static_cast<size_t> (s.type)]->process (bufL.data(), bufR.data(), n);
    for (int i = 0; i < n; ++i)
    {
        s.gain = wantOn ? std::min (1.0f, s.gain + fadeStep) : std::max (0.0f, s.gain - fadeStep);
        L[i] += (bufL[static_cast<size_t> (i)] - L[i]) * s.gain;
        R[i] += (bufR[static_cast<size_t> (i)] - R[i]) * s.gain;
    }
    if (s.gain <= 0.0f && s.pendingType != s.type)   // fade-out završen → zamijeni tip
    {
        s.type = s.pendingType;
        if (s.type != 0) { s.mod[static_cast<size_t> (s.type)]->reset(); s.mod[static_cast<size_t> (s.type)]->setParams (s.p.data(), s.mix); }
    }
}

void FxRack::process (float* L, float* R, const float* sendL, const float* sendR, int n) noexcept
{
    bool active = false;
    for (const auto& s : slots) active |= s.type != 0 || s.pendingType != 0;
    if (! active || n <= 0) return;
    n = std::min (n, static_cast<int> (dryL.size()));
    std::copy (L, L + n, dryL.begin());
    std::copy (R, R + n, dryR.begin());
    for (int i = 0; i < n; ++i) { L[i] *= inGain; R[i] *= inGain; }
    processChain (L, R, sendL, sendR, n);
    const float d = 1.0f - wet, w = wet * outGain;
    for (int i = 0; i < n; ++i)
    {
        L[i] = dryL[static_cast<size_t> (i)] * d + L[i] * w;
        R[i] = dryR[static_cast<size_t> (i)] * d + R[i] * w;
    }
}

void FxRack::processChain (float* L, float* R, const float* sendL, const float* sendR, int n) noexcept
{
    bool any = false;
    for (const auto& s : slots) any |= s.type != 0 || s.pendingType != 0;
    if (! any || n <= 0) return;
    n = std::min (n, static_cast<int> (bufL.size()));

    if (mode == 1)   // PARALLEL: svi slotovi dobijaju isti ulaz, izlazi se usrednjavaju
    {
        std::copy (L, L + n, inL.begin()); std::copy (R, R + n, inR.begin());
        std::fill (accL.begin(), accL.begin() + n, 0.0f); std::fill (accR.begin(), accR.begin() + n, 0.0f);
        int used = 0;
        for (auto& s : slots)
        {
            if (s.type == 0 && s.pendingType == 0) continue;
            std::copy (inL.begin(), inL.begin() + n, L); std::copy (inR.begin(), inR.begin() + n, R);
            runSlot (s, L, R, n);
            for (int i = 0; i < n; ++i) { accL[static_cast<size_t> (i)] += L[i]; accR[static_cast<size_t> (i)] += R[i]; }
            ++used;
        }
        const float k = used > 0 ? 1.0f / static_cast<float> (used) : 1.0f;
        for (int i = 0; i < n; ++i) { L[i] = accL[static_cast<size_t> (i)] * k; R[i] = accR[static_cast<size_t> (i)] * k; }
        return;
    }

    float* chainL = L;
    float* chainR = R;
    if (mode == 2)   // SEND/RTN: rack radi na send signalu, povrat se dodaje
    {
        for (int i = 0; i < n; ++i)
        {
            inL[static_cast<size_t> (i)] = L[i] * sendA + (sendL ? sendL[i] : 0.0f) * sendB;
            inR[static_cast<size_t> (i)] = R[i] * sendA + (sendR ? sendR[i] : 0.0f) * sendB;
        }
        chainL = inL.data();
        chainR = inR.data();
    }

    // SERIAL sa paralelnim grupama: PAR slot dobija ISTI ulaz kao prethodni slot, a njegova razlika (izlaz − ulaz) se dodaje
    bool first = true;
    for (auto& s : slots)
    {
        if (s.type == 0 && s.pendingType == 0) continue;
        if (first || ! s.parallel)
        {
            std::copy (chainL, chainL + n, grpL.begin());
            std::copy (chainR, chainR + n, grpR.begin());
            runSlot (s, chainL, chainR, n);
        }
        else
        {
            std::copy (grpL.begin(), grpL.begin() + n, tmpL.begin());
            std::copy (grpR.begin(), grpR.begin() + n, tmpR.begin());
            runSlot (s, tmpL.data(), tmpR.data(), n);
            for (int i = 0; i < n; ++i)
            {
                chainL[i] += tmpL[static_cast<size_t> (i)] - grpL[static_cast<size_t> (i)];
                chainR[i] += tmpR[static_cast<size_t> (i)] - grpR[static_cast<size_t> (i)];
            }
        }
        first = false;
    }
    if (mode == 2)
        for (int i = 0; i < n; ++i) { L[i] += chainL[i] * ret; R[i] += chainR[i] * ret; }
}
} // namespace mf::dsp

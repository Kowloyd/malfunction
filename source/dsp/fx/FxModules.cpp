// Adapteri: MALFUNCTION FxModule ↔ originalni engine-i CHESTITKA! i PROSTOR? (neizmijenjeni, vidi fx_shared/VENDORED.md).
// Mapiranje 12 normalizovanih parametara slota na originalne opsege iz njihovih PluginProcessor.cpp.

#include <algorithm>
#include <cmath>
#include <vector>

#include "FxModule.h"

#include <chestitka/GranularEngine.h>
#include <chestitka/WetFilters.h>
#include <prostor/ProstorEngine.h>

namespace mf::dsp
{
namespace
{
    template <typename Fn>
    void forAligned (long long& counter, int n, Fn&& fn) noexcept
    {
        constexpr int kChunk = 32;
        int o = 0;
        while (o < n)
        {
            const int len = std::min (n - o, kChunk - static_cast<int> (counter % kChunk));
            fn (o, len);
            o += len;
            counter += len;
        }
    }

    float lin (float n, float lo, float hi) { return lo + std::clamp (n, 0.0f, 1.0f) * (hi - lo); }
    float expo (float n, float lo, float hi) { return lo * std::pow (hi / lo, std::clamp (n, 0.0f, 1.0f)); }
    int pick (float n, int count) { return std::clamp (static_cast<int> (n * static_cast<float> (count)), 0, count - 1); }

    // =============================================================== CHESTITKA!
    class ChestitkaFx final : public FxModule
    {
    public:
        const char* name() const noexcept override { return "CHESTITKA!"; }

        void prepare (double sampleRate, int maxBlock) override
        {
            sr = sampleRate;
            engine.prepare (sampleRate, maxBlock);
            filters.prepare (sampleRate);
            wetL.assign (static_cast<size_t> (std::max (maxBlock, 64)), 0.0f);
            wetR.assign (wetL.size(), 0.0f);
        }

        void reset() noexcept override { engine.reset(); filters.reset(); counter = 0; }

        void setParams (const float* p, float mixIn) noexcept override
        {
            // DELAY 1–2500 ms · GRAIN 5–500 ms · DENSITY 0.5–80/s · PITCH ±12 st · MOD · FEEDBACK · TONE 300–20000 Hz
            // SPREAD · MODE (8) · QUANTIZE (7) · FB TYPE (4) · FREEZE
            cestitka::EngineParams e;
            e.delaySamples = expo (p[0], 1.0f, 2500.0f) * 0.001 * sr;
            e.grainMs = expo (p[1], 5.0f, 500.0f);
            e.densityHz = expo (p[2], 0.5f, 80.0f);
            e.pitchSemis = std::round (lin (p[3], -12.0f, 12.0f));
            e.mod = p[4];
            e.feedback = p[5];
            e.toneHz = expo (p[6], 300.0f, 20000.0f);
            e.spread = p[7];
            e.mode = static_cast<cestitka::Mode> (pick (p[8], static_cast<int> (cestitka::Mode::NumModes)));
            e.quantize = static_cast<cestitka::Quantize> (pick (p[9], static_cast<int> (cestitka::Quantize::NumQuantize)));
            e.fbType = static_cast<cestitka::FeedbackType> (pick (p[10], static_cast<int> (cestitka::FeedbackType::NumTypes)));
            e.freeze = p[11] > 0.9f;
            engine.setParams (e);
            mix = std::clamp (mixIn, 0.0f, 1.0f);
        }

        void process (float* L, float* R, int n) noexcept override
        {
            n = std::min (n, static_cast<int> (wetL.size()));
            // Original radi glađenje po pozivu → pozivi u fiksnim, apsolutno poravnatim komadima od 32
            // daju isti rezultat za svaku veličinu host bloka (bez dodatne latencije).
            forAligned (counter, n, [&] (int o, int len) {
                engine.process (L + o, R + o, wetL.data() + o, wetR.data() + o, len);
                filters.process (wetL.data() + o, wetR.data() + o, len);
            });
            const float d = std::cos (mix * 1.5707963f), w = std::sin (mix * 1.5707963f);   // equal-power kao u originalu
            for (int i = 0; i < n; ++i)
            {
                L[i] = L[i] * d + wetL[static_cast<size_t> (i)] * w;
                R[i] = R[i] * d + wetR[static_cast<size_t> (i)] * w;
            }
        }

        std::span<const FxParamDesc> params() const noexcept override
        {
            static constexpr FxParamDesc d[kParams] = { { "DELAY", "ms" }, { "GRAIN", "ms" }, { "DENS", "/s" }, { "PITCH", "st" }, { "MOD", "%" },
                { "FDBK", "%" }, { "TONE", "Hz" }, { "SPREAD", "%" }, { "MODE", "" }, { "QUANT", "" }, { "FB TYPE", "" }, { "FREEZE", "" } };
            return d;
        }

    private:
        double sr = 48000.0;
        cestitka::GranularEngine engine;
        cestitka::WetFilters filters;
        std::vector<float> wetL, wetR;
        float mix = 0.5f;
        long long counter = 0;
    };

    // =============================================================== PROSTOR?
    class ProstorFx final : public FxModule
    {
    public:
        const char* name() const noexcept override { return "PROSTOR?"; }
        void prepare (double sampleRate, int) override { engine.prepare (sampleRate); }
        void reset() noexcept override { engine.reset(); counter = 0; }

        void setParams (const float* p, float mixIn) noexcept override
        {
            // MODE (8) · DECAY · PRE 0–500 ms · HI · LO · MOD · RATE · DELAY 10–2000 ms · FEEDBACK · BALANCE · DYN (3) · INFINITE
            prostor::Params q;
            q.mode = pick (p[0], prostor::NumModes);
            q.decay = p[1];
            q.preMs = lin (p[2], 0.0f, 500.0f);
            q.hi = p[3];
            q.lo = p[4];
            q.mod = p[5];
            q.rate = p[6];
            q.delayMs = expo (p[7], 10.0f, 2000.0f);
            q.feedback = p[8];
            q.balance = p[9];
            q.dynMode = pick (p[10], 3);
            q.infinite = p[11] > 0.9f;
            q.blend = std::clamp (mixIn, 0.0f, 1.0f);   // PROSTOR? sam radi equal-power dry/wet
            q.trails = true;
            engine.setParams (q);
        }

        void process (float* L, float* R, int n) noexcept override
        {
            forAligned (counter, n, [&] (int o, int len) { engine.process (L + o, R + o, len); });
        }

        std::span<const FxParamDesc> params() const noexcept override
        {
            static constexpr FxParamDesc d[kParams] = { { "MODE", "" }, { "DECAY", "%" }, { "PRE", "ms" }, { "HI", "%" }, { "LO", "%" }, { "MOD", "%" },
                { "RATE", "%" }, { "DELAY", "ms" }, { "FDBK", "%" }, { "BAL", "%" }, { "DYN", "" }, { "INF", "" } };
            return d;
        }

    private:
        prostor::Engine engine;
        long long counter = 0;
    };
} // namespace

std::unique_ptr<FxModule> makeChestitka() { return std::make_unique<ChestitkaFx>(); }
std::unique_ptr<FxModule> makeProstor() { return std::make_unique<ProstorFx>(); }
} // namespace mf::dsp

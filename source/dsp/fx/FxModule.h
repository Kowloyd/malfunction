#pragma once
// Interfejs modula u MASTER FX RACK-u (8 slotova). Svaki slot dobija 12 normalizovanih parametara (fx.N.p0..p11).

#include <memory>
#include <span>

namespace mf::dsp
{
struct FxParamDesc
{
    const char* name;
    const char* unit;
};

class FxModule
{
public:
    static constexpr int kParams = 12;
    virtual ~FxModule() = default;

    virtual const char* name() const noexcept = 0;
    virtual void prepare (double sampleRate, int maxBlock) = 0;   // ovdje je alokacija dozvoljena
    virtual void reset() noexcept = 0;
    /** p = 12 normalizovanih vrijednosti (0..1), mix = dry/wet slota (0..1). Poziva se jednom po bloku. */
    virtual void setParams (const float* p, float mix) noexcept = 0;
    /** In-place stereo obrada; izlaz već sadrži dry/wet miks. */
    virtual void process (float* L, float* R, int n) noexcept = 0;
    virtual std::span<const FxParamDesc> params() const noexcept = 0;
    virtual int latency() const noexcept { return 0; }
};

std::unique_ptr<FxModule> makeChestitka();
std::unique_ptr<FxModule> makeProstor();
} // namespace mf::dsp

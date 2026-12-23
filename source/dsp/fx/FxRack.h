#pragma once
// MASTER EFFECTS RACK — 8 slotova. Tip slota: 0 prazan, 1 CHESTITKA!, 2 PROSTOR?.
// Svi moduli su alocirani u prepare(), pa promjena tipa ne alocira na audio niti (crossfade 5 ms).
// Režimi (rt.fxMode): SERIAL (uz SER/PAR po slotu = paralelne grupe), PARALLEL, SEND/RTN.

#include <array>
#include <memory>
#include <vector>

#include "../params/ParamFrame.h"
#include "FxModule.h"

namespace mf::dsp
{
class FxRack
{
public:
    static constexpr int kSlots = 8, kTypes = 3;

    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    void control (const ParamFrame& f) noexcept;

    /** In-place: L/R = ulaz synth bus-a; sendL/R = send bus bubnjeva (za SEND režim). */
    void process (float* L, float* R, const float* sendL, const float* sendR, int n) noexcept;

private:
    struct Slot
    {
        std::array<std::unique_ptr<FxModule>, kTypes> mod;   // [0] = nullptr (prazan)
        int type = 0, pendingType = 0;
        bool bypass = false, parallel = false;
        float gain = 0.0f, mix = 1.0f;   // gain = crossfade (0 = prolaz, 1 = efekat)
        std::array<float, FxModule::kParams> p {};
    };

    void runSlot (Slot& s, float* L, float* R, int n) noexcept;
    void processChain (float* L, float* R, const float* sendL, const float* sendR, int n) noexcept;

    std::array<Slot, kSlots> slots;
    std::vector<float> bufL, bufR, inL, inR, accL, accR, grpL, grpR, tmpL, tmpR, dryL, dryR;
    int mode = 0;
    float sendA = 0.2f, sendB = 0, ret = 0.8f, fadeStep = 0.01f;
    float inGain = 1, outGain = 1, wet = 1;   // fx.in / fx.out / fx.dry (DRY/WET cijelog racka)
};
} // namespace mf::dsp

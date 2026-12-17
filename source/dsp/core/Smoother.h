#pragma once
// Glađenje parametara po odbirku (click-free promjene). Ponašanje ne zavisi od veličine bloka.

#include <cmath>
#include <functional>

namespace mf::dsp
{
/** Linearna rampa do cilja u zadatom vremenu (za nivoe, mix). */
class LinearSmoother
{
public:
    void prepare (double sampleRate, float rampMs) noexcept
    {
        rampSamples = static_cast<int> (std::lround (sampleRate * rampMs * 0.001));
        if (rampSamples < 1) rampSamples = 1;
    }

    void reset (float value) noexcept { current = target = value; remaining = 0; }

    void setTarget (float value) noexcept
    {
        if (std::equal_to<float> {} (value, target)) return;   // namjerno tačno poređenje
        target = value;
        remaining = rampSamples;
        step = (target - current) / static_cast<float> (remaining);
    }

    float next() noexcept
    {
        if (remaining > 0)
        {
            current += step;
            if (--remaining == 0) current = target;
        }
        return current;
    }

    float getCurrent() const noexcept { return current; }
    bool isSmoothing() const noexcept { return remaining > 0; }

private:
    float current = 0.0f, target = 0.0f, step = 0.0f;
    int remaining = 0, rampSamples = 1;
};

/** Jednopolni eksponencijalni smoother (za frekvencije, pitch). */
class OnePoleSmoother
{
public:
    void prepare (double sampleRate, float timeMs) noexcept
    {
        const double tau = timeMs * 0.001 * sampleRate;
        coeff = tau <= 0.0 ? 1.0f : static_cast<float> (1.0 - std::exp (-1.0 / tau));
    }

    void reset (float value) noexcept { y = target = value; }
    void setTarget (float value) noexcept { target = value; }
    float next() noexcept { y += (target - y) * coeff; return y; }
    float getCurrent() const noexcept { return y; }

private:
    float y = 0.0f, target = 0.0f, coeff = 1.0f;
};
} // namespace mf::dsp

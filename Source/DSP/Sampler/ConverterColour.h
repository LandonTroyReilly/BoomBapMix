#pragma once

#include "../Filters/Biquad.h"

#include <algorithm>
#include <cmath>

namespace bbm
{
struct SamplerColour
{
    Biquad lpf;
    float held = 0.f;
    float phase = 0.f;

    void prepare (double sampleRate) noexcept
    {
        lpf.setLowpass (sampleRate, 12000.f, 0.707f);
    }

    float step = 1.f;
    float bitDepth = 16.f;

    void reset() noexcept
    {
        lpf.reset();
        held = 0.f;
        phase = 0.f;
    }

    // Call once per block. mode: 0 off, 1 warm, 2 dusty, 3 rack, 4 clean.
    void update (double sampleRate, int mode, float rateHz, float bits) noexcept
    {
        float targetRate = std::clamp (rateHz, 4000.f, (float) sampleRate);
        bitDepth = std::clamp (bits, 4.f, 16.f);
        float tone = 0.9f;

        if (mode == 1)
        {
            targetRate = std::min (targetRate, 30000.f);
            bitDepth = std::min (bitDepth, 12.f);
            tone = 0.65f;
        }
        else if (mode == 2)
        {
            targetRate = std::min (targetRate, 26040.f);
            bitDepth = std::min (bitDepth, 12.f);
            tone = 0.45f;
        }
        else if (mode == 3)
        {
            targetRate = std::min (targetRate, 22000.f);
            tone = 0.55f;
        }

        step = targetRate / (float) sampleRate;
        lpf.setLowpass (sampleRate, std::max (800.f, targetRate * tone), 0.707f);
    }

    inline float process (float x, int mode, float mix) noexcept
    {
        if (mode <= 0 || mix <= 1.0e-5f)
            return x;

        phase += step;
        if (phase >= 1.f)
        {
            phase -= 1.f;
            const float steps = std::pow (2.f, bitDepth - 1.f);
            held = std::round (std::clamp (x, -1.2f, 1.2f) * steps) / steps;
        }

        return x * (1.f - mix) + lpf.process (held) * mix;
    }
};
}

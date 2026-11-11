#pragma once

#include "../EnvelopeFollowers/EnvelopeFollower.h"

#include <algorithm>
#include <cmath>

namespace bbm
{
struct TransientBand
{
    EnvelopeFollower fast, slow;

    void reset() noexcept
    {
        fast.reset();
        slow.reset();
    }

    // attack/body/sustain are bipolar. Zero amounts return the sample unchanged.
    inline float process (float x, float attack, float body, float sustain,
                          float fastA, float fastR, float slowA, float slowR) noexcept
    {
        if (std::abs (attack) < 1.0e-5f && std::abs (body) < 1.0e-5f && std::abs (sustain) < 1.0e-5f)
            return x;

        const float mag = std::abs (x);
        const float f = fast.process (mag, fastA, fastR);
        const float s = slow.process (mag, slowA, slowR);
        const float diff = f - s;
        float g = 1.f + body * std::min (1.5f, s * 4.f);
        if (diff >= 0.f)
            g += attack * std::min (2.f, diff * 10.f);
        else
            g += sustain * std::min (2.f, -diff * 8.f);
        g = std::clamp (g, 0.12f, 4.f);
        return x * g;
    }
};
}

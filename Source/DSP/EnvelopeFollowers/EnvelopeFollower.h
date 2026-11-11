#pragma once

#include <algorithm>
#include <cmath>

namespace bbm
{
inline float onePoleCoef (float seconds, float sampleRate) noexcept
{
    const float samples = std::max (1.f, seconds * sampleRate);
    return std::exp (-1.f / samples);
}

struct EnvelopeFollower
{
    float z = 0.f;

    void reset() noexcept { z = 0.f; }

    inline float process (float target, float attackCoef, float releaseCoef) noexcept
    {
        const float c = target > z ? attackCoef : releaseCoef;
        z = c * z + (1.f - c) * target;
        return z;
    }
};
}

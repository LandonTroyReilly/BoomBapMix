#pragma once

#include "Util.h"

namespace boombap
{

inline float softClip (float x) noexcept
{
    return std::tanh (x);
}

// Identity at drive 0. Asymmetric soft clip as drive rises.
inline float cassetteSat (float x, float drive) noexcept
{
    if (drive <= 0.0008f)
        return x;

    const float amount = clampf (drive, 0.f, 1.f);
    const float gain = 1.f + amount * 5.f;
    const float biased = x * gain + amount * 0.35f * x * std::fabs (x);
    const float norm = std::tanh (gain);
    return std::tanh (biased) / std::max (0.05f, norm);
}

} // namespace boombap

#pragma once

#include <algorithm>
#include <cmath>

namespace boombap
{

constexpr float pi = 3.14159265358979323846f;

inline float clampf (float value, float lo, float hi) noexcept
{
    return std::max (lo, std::min (hi, value));
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.f, db * 0.05f);
}

inline float flushDenormal (float x) noexcept
{
    return std::fabs (x) < 1.0e-15f ? 0.f : x;
}

} // namespace boombap

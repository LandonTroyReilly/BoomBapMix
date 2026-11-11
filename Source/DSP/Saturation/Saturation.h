#pragma once

#include <algorithm>
#include <cmath>

namespace bbm
{
inline float tapeSample (float x, float drive, float& memory) noexcept
{
    if (drive < 1.0e-5f)
        return x;

    const float d = 1.f + drive * 5.f;
    memory = memory * 0.996f + x * 0.004f;
    const float y = std::tanh ((x + 0.3f * memory) * d);
    return y / std::tanh (d);
}

inline float transformerSample (float x, float drive) noexcept
{
    if (drive < 1.0e-5f)
        return x;

    const float d = 1.f + drive * 3.5f;
    float y = x * d;
    y += 0.45f * y * std::abs (y);
    y = std::tanh (y);
    return y / std::tanh (d);
}

inline float tubeSample (float x, float drive) noexcept
{
    if (drive < 1.0e-5f)
        return x;

    const float d = 1.f + drive * 6.f;
    float y = x * d;
    y += 0.2f * y * y * y;
    y = std::tanh (y);
    return y / std::tanh (d);
}

inline float crushSample (float x, float drive) noexcept
{
    if (drive < 1.0e-5f)
        return x;

    const float d = 1.f + drive * 14.f;
    return std::atan (x * d) / std::atan (d);
}

inline float ampSample (float x, float drive) noexcept
{
    if (drive < 1.0e-5f)
        return x;

    const float d = 1.f + drive * 9.f;
    const float y = std::tanh (d * x + 0.25f * drive * x * std::abs (x));
    return y / std::tanh (d);
}

inline float mixDryWet (float dry, float wet, float mix) noexcept
{
    const float m = std::clamp (mix, 0.f, 1.f);
    return dry * (1.f - m) + wet * m;
}
}

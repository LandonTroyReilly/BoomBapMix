#pragma once

#include <algorithm>
#include <cmath>

namespace bbm
{
struct Biquad
{
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;

    void reset() noexcept { z1 = z2 = 0.f; }

    void setLowpass (double sr, float freq, float q) noexcept { setCommon (sr, freq, q, 0); }
    void setHighpass (double sr, float freq, float q) noexcept { setCommon (sr, freq, q, 1); }
    void setBandpass (double sr, float freq, float q) noexcept { setCommon (sr, freq, q, 2); }
    void setPeak (double sr, float freq, float q, float gainDb) noexcept { setShelf (sr, freq, q, gainDb, 0); }
    void setLowShelf (double sr, float freq, float q, float gainDb) noexcept { setShelf (sr, freq, q, gainDb, 1); }
    void setHighShelf (double sr, float freq, float q, float gainDb) noexcept { setShelf (sr, freq, q, gainDb, 2); }

    inline float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    void setCommon (double sr, float freq, float q, int kind) noexcept
    {
        const float ny = (float) (sr * 0.49);
        freq = std::clamp (freq, 10.f, ny);
        q = std::max (0.05f, q);
        const float w0 = 6.28318530718f * freq / (float) sr;
        const float c = std::cos (w0);
        const float s = std::sin (w0);
        const float alpha = s / (2.f * q);
        const float a0 = 1.f + alpha;

        if (kind == 0)
        {
            b0 = ((1.f - c) * 0.5f) / a0;
            b1 = (1.f - c) / a0;
            b2 = b0;
        }
        else if (kind == 1)
        {
            b0 = ((1.f + c) * 0.5f) / a0;
            b1 = -(1.f + c) / a0;
            b2 = b0;
        }
        else
        {
            b0 = alpha / a0;
            b1 = 0.f;
            b2 = -alpha / a0;
        }

        a1 = (-2.f * c) / a0;
        a2 = (1.f - alpha) / a0;
    }

    void setShelf (double sr, float freq, float q, float gainDb, int kind) noexcept
    {
        const float ny = (float) (sr * 0.49);
        freq = std::clamp (freq, 10.f, ny);
        q = std::max (0.05f, q);
        const float A = std::pow (10.f, gainDb / 40.f);
        const float w0 = 6.28318530718f * freq / (float) sr;
        const float c = std::cos (w0);
        const float s = std::sin (w0);
        const float alpha = s / (2.f * q);

        float a0 = 1.f;
        if (kind == 0)
        {
            a0 = 1.f + alpha / A;
            b0 = (1.f + alpha * A) / a0;
            b1 = (-2.f * c) / a0;
            b2 = (1.f - alpha * A) / a0;
            a1 = (-2.f * c) / a0;
            a2 = (1.f - alpha / A) / a0;
            return;
        }

        const float twoSqAAlpha = 2.f * std::sqrt (A) * alpha;
        if (kind == 1)
        {
            a0 = (A + 1.f) + (A - 1.f) * c + twoSqAAlpha;
            b0 = A * ((A + 1.f) - (A - 1.f) * c + twoSqAAlpha) / a0;
            b1 = 2.f * A * ((A - 1.f) - (A + 1.f) * c) / a0;
            b2 = A * ((A + 1.f) - (A - 1.f) * c - twoSqAAlpha) / a0;
            a1 = -2.f * ((A - 1.f) + (A + 1.f) * c) / a0;
            a2 = ((A + 1.f) + (A - 1.f) * c - twoSqAAlpha) / a0;
        }
        else
        {
            a0 = (A + 1.f) - (A - 1.f) * c + twoSqAAlpha;
            b0 = A * ((A + 1.f) + (A - 1.f) * c + twoSqAAlpha) / a0;
            b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * c) / a0;
            b2 = A * ((A + 1.f) + (A - 1.f) * c - twoSqAAlpha) / a0;
            a1 = 2.f * ((A - 1.f) - (A + 1.f) * c) / a0;
            a2 = ((A + 1.f) - (A - 1.f) * c - twoSqAAlpha) / a0;
        }
    }
};
}

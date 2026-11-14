#pragma once

#include "Util.h"

namespace boombap
{

struct Biquad
{
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;

    void reset() noexcept { z1 = z2 = 0.f; }

    void copyCoeffsFrom (const Biquad& other) noexcept
    {
        b0 = other.b0;
        b1 = other.b1;
        b2 = other.b2;
        a1 = other.a1;
        a2 = other.a2;
    }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return flushDenormal (y);
    }

    void setLowPass (double sampleRate, float frequency, float q) noexcept
    {
        const float freq = clampf (frequency, 10.f, (float) sampleRate * 0.45f);
        const float w0 = 2.f * pi * freq / (float) sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.f * std::max (0.1f, q));
        const float a0 = 1.f + alpha;
        b0 = ((1.f - cosw) * 0.5f) / a0;
        b1 = (1.f - cosw) / a0;
        b2 = b0;
        a1 = (-2.f * cosw) / a0;
        a2 = (1.f - alpha) / a0;
    }

    void setHighPass (double sampleRate, float frequency, float q) noexcept
    {
        const float freq = clampf (frequency, 10.f, (float) sampleRate * 0.45f);
        const float w0 = 2.f * pi * freq / (float) sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.f * std::max (0.1f, q));
        const float a0 = 1.f + alpha;
        b0 = ((1.f + cosw) * 0.5f) / a0;
        b1 = (-(1.f + cosw)) / a0;
        b2 = b0;
        a1 = (-2.f * cosw) / a0;
        a2 = (1.f - alpha) / a0;
    }

    void setPeak (double sampleRate, float frequency, float gainDb, float q) noexcept
    {
        const float freq = clampf (frequency, 10.f, (float) sampleRate * 0.45f);
        const float A = std::pow (10.f, gainDb / 40.f);
        const float w0 = 2.f * pi * freq / (float) sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.f * std::max (0.1f, q));
        const float a0 = 1.f + alpha / A;
        b0 = (1.f + alpha * A) / a0;
        b1 = (-2.f * cosw) / a0;
        b2 = (1.f - alpha * A) / a0;
        a1 = b1;
        a2 = (1.f - alpha / A) / a0;
    }

    void setLowShelf (double sampleRate, float frequency, float gainDb, float slope = 1.f) noexcept
    {
        const float freq = clampf (frequency, 10.f, (float) sampleRate * 0.45f);
        const float A = std::pow (10.f, gainDb / 40.f);
        const float w0 = 2.f * pi * freq / (float) sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float safeSlope = std::max (0.1f, slope);
        const float alpha = sinw * 0.5f * std::sqrt ((A + 1.f / A) * (1.f / safeSlope - 1.f) + 2.f);
        const float twoSqrtA = 2.f * std::sqrt (A);
        const float a0 = (A + 1.f) + (A - 1.f) * cosw + twoSqrtA * alpha;
        b0 = A * ((A + 1.f) - (A - 1.f) * cosw + twoSqrtA * alpha) / a0;
        b1 = 2.f * A * ((A - 1.f) - (A + 1.f) * cosw) / a0;
        b2 = A * ((A + 1.f) - (A - 1.f) * cosw - twoSqrtA * alpha) / a0;
        a1 = -2.f * ((A - 1.f) + (A + 1.f) * cosw) / a0;
        a2 = ((A + 1.f) + (A - 1.f) * cosw - twoSqrtA * alpha) / a0;
    }

    void setHighShelf (double sampleRate, float frequency, float gainDb, float slope = 1.f) noexcept
    {
        const float freq = clampf (frequency, 10.f, (float) sampleRate * 0.45f);
        const float A = std::pow (10.f, gainDb / 40.f);
        const float w0 = 2.f * pi * freq / (float) sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float safeSlope = std::max (0.1f, slope);
        const float alpha = sinw * 0.5f * std::sqrt ((A + 1.f / A) * (1.f / safeSlope - 1.f) + 2.f);
        const float twoSqrtA = 2.f * std::sqrt (A);
        const float a0 = (A + 1.f) - (A - 1.f) * cosw + twoSqrtA * alpha;
        b0 = A * ((A + 1.f) + (A - 1.f) * cosw + twoSqrtA * alpha) / a0;
        b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * cosw) / a0;
        b2 = A * ((A + 1.f) + (A - 1.f) * cosw - twoSqrtA * alpha) / a0;
        a1 = 2.f * ((A - 1.f) - (A + 1.f) * cosw) / a0;
        a2 = ((A + 1.f) - (A - 1.f) * cosw - twoSqrtA * alpha) / a0;
    }
};

struct StereoBiquad
{
    Biquad left, right;

    void reset() noexcept
    {
        left.reset();
        right.reset();
    }

    void shareCoeffs() noexcept { right.copyCoeffsFrom (left); }

    void setLowPass (double sampleRate, float frequency, float q) noexcept
    {
        left.setLowPass (sampleRate, frequency, q);
        shareCoeffs();
    }

    void setHighPass (double sampleRate, float frequency, float q) noexcept
    {
        left.setHighPass (sampleRate, frequency, q);
        shareCoeffs();
    }

    void setPeak (double sampleRate, float frequency, float gainDb, float q) noexcept
    {
        left.setPeak (sampleRate, frequency, gainDb, q);
        shareCoeffs();
    }

    void setLowShelf (double sampleRate, float frequency, float gainDb) noexcept
    {
        left.setLowShelf (sampleRate, frequency, gainDb);
        shareCoeffs();
    }

    void setHighShelf (double sampleRate, float frequency, float gainDb) noexcept
    {
        left.setHighShelf (sampleRate, frequency, gainDb);
        shareCoeffs();
    }

    void process (float& l, float& r) noexcept
    {
        l = left.process (l);
        r = right.process (r);
    }
};

// Two cascaded Butterworth sections, 24 dB/oct.
struct StereoLowPass24
{
    StereoBiquad a, b;

    void reset() noexcept
    {
        a.reset();
        b.reset();
    }

    void set (double sampleRate, float frequency) noexcept
    {
        a.setLowPass (sampleRate, frequency, 0.54119610f);
        b.setLowPass (sampleRate, frequency, 1.30656296f);
    }

    void process (float& l, float& r) noexcept
    {
        a.process (l, r);
        b.process (l, r);
    }
};

struct OnePole
{
    float z = 0.f;
    float coef = 1.f;

    void reset() noexcept { z = 0.f; }

    void setCutoff (double sampleRate, float frequency) noexcept
    {
        const float freq = clampf (frequency, 10.f, (float) sampleRate * 0.45f);
        coef = 1.f - std::exp (-2.f * pi * freq / (float) sampleRate);
    }

    float process (float x) noexcept
    {
        z += coef * (x - z);
        z = flushDenormal (z);
        return z;
    }
};

} // namespace boombap

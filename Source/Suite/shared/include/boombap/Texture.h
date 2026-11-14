#pragma once

#include "DelayLine.h"

#include <cstdint>

namespace boombap
{

struct Rng
{
    uint32_t state = 0xA341316Cu;

    float signedUnit() noexcept
    {
        state = state * 1664525u + 1013904223u;
        return ((state >> 8) & 0x00FFFFFFu) * (1.f / 8388608.f) - 1.f;
    }

    float unit() noexcept
    {
        return signedUnit() * 0.5f + 0.5f;
    }
};

struct Crusher
{
    float heldLeft = 0.f;
    float heldRight = 0.f;
    float accumulator = 0.f;

    void reset() noexcept
    {
        heldLeft = heldRight = accumulator = 0.f;
    }

    void process (float& left, float& right, float targetHz, float bits, double sampleRate) noexcept
    {
        const float safeBits = clampf (bits, 4.f, 16.f);
        const float hz = clampf (targetHz, 500.f, (float) sampleRate);
        const float step = (float) sampleRate / hz;

        if (safeBits >= 15.5f && step <= 1.05f)
            return;

        accumulator += 1.f;
        if (accumulator >= step)
        {
            accumulator -= step;
            const float levels = std::pow (2.f, safeBits - 1.f);
            heldLeft = std::round (clampf (left, -1.f, 1.f) * levels) / levels;
            heldRight = std::round (clampf (right, -1.f, 1.f) * levels) / levels;
        }

        left = heldLeft;
        right = heldRight;
    }
};

struct WowFlutter
{
    DelayLine left, right;
    float wowPhase = 0.f;
    float flutterPhase = 0.f;
    double sampleRate = 44100.0;

    void prepare (double sr)
    {
        sampleRate = sr;
        left.prepare (sr, 0.08);
        right.prepare (sr, 0.08);
        reset();
    }

    void reset() noexcept
    {
        left.reset();
        right.reset();
        wowPhase = flutterPhase = 0.f;
    }

    void process (float& l, float& r, float wow, float flutter) noexcept
    {
        if (wow <= 0.001f && flutter <= 0.001f)
            return;

        left.push (l);
        right.push (r);

        wowPhase += 2.f * pi * 0.55f / (float) sampleRate;
        flutterPhase += 2.f * pi * 7.4f / (float) sampleRate;
        if (wowPhase > 2.f * pi) wowPhase -= 2.f * pi;
        if (flutterPhase > 2.f * pi) flutterPhase -= 2.f * pi;

        const float mod = wow * 0.0032f * std::sin (wowPhase) + flutter * 0.00055f * std::sin (flutterPhase);
        const float delaySamples = std::max (1.f, (0.0075f + mod) * (float) sampleRate);
        l = left.read (delaySamples);
        r = right.read (delaySamples * 1.01f);
    }
};

struct TextureNoise
{
    Rng rng;
    float dustEnv = 0.f;
    float hissState = 0.f;
    int dropoutSamples = 0;
    float dropoutGain = 1.f;

    void reset() noexcept
    {
        dustEnv = hissState = 0.f;
        dropoutSamples = 0;
        dropoutGain = 1.f;
    }

    void process (float& left, float& right, float dust, float hiss, float dropout, double sampleRate) noexcept
    {
        if (dust > 0.001f && rng.unit() < dust * 0.0015f)
            dustEnv = (0.25f + 0.75f * rng.unit()) * dust * 0.55f;

        const float click = dustEnv;
        dustEnv *= 0.86f;

        float noise = 0.f;
        if (hiss > 0.001f)
        {
            const float white = rng.signedUnit() * hiss * 0.02f;
            hissState = 0.82f * hissState + 0.18f * white;
            noise = hissState;
        }

        float gain = 1.f;
        if (dropout > 0.001f)
        {
            if (dropoutSamples <= 0 && rng.unit() < dropout * 0.00012f)
            {
                dropoutSamples = (int) (sampleRate * (0.018 + 0.09 * rng.unit()));
                dropoutGain = 0.04f + 0.22f * rng.unit();
            }

            if (dropoutSamples > 0)
            {
                --dropoutSamples;
                gain = dropoutGain;
            }
        }

        left = (left + click + noise) * gain;
        right = (right + click * 0.85f + noise) * gain;
    }
};

inline float targetSampleRateHz (float rate, double sampleRate) noexcept
{
    const float hi = (float) sampleRate;
    const float lo = 2500.f;
    const float t = clampf (rate, 0.f, 1.f);
    return hi * std::pow (lo / hi, t);
}

} // namespace boombap

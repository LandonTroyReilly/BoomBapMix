#pragma once

#include "Util.h"

namespace boombap
{

struct Compressor
{
    float env = 1.f;
    float attackCoef = 0.f;
    float releaseCoef = 0.f;
    float thresholdDb = 0.f;
    float ratio = 1.f;
    float makeup = 1.f;
    float sampleRate = 44100.f;

    void prepare (double sr) noexcept
    {
        sampleRate = (float) sr;
        env = 1.f;
    }

    void reset() noexcept { env = 1.f; }

    void set (float newThresholdDb, float newRatio, float attackMs, float releaseMs, float makeupDb) noexcept
    {
        thresholdDb = newThresholdDb;
        ratio = std::max (1.f, newRatio);
        const float attackSamples = std::max (1.f, 0.001f * attackMs * sampleRate);
        const float releaseSamples = std::max (1.f, 0.001f * releaseMs * sampleRate);
        attackCoef = std::exp (-1.f / attackSamples);
        releaseCoef = std::exp (-1.f / releaseSamples);
        makeup = dbToGain (makeupDb);
    }

    // Linked detector. Returns a linear gain for this sample.
    float nextGain (float detector) noexcept
    {
        const float level = std::max (std::fabs (detector), 1.0e-8f);
        const float db = 20.f * std::log10 (level);
        const float over = db - thresholdDb;
        const float outDb = over > 0.f ? thresholdDb + over / ratio : db;
        const float target = dbToGain (outDb - db);
        const float coef = target < env ? attackCoef : releaseCoef;
        env = coef * env + (1.f - coef) * target;
        env = flushDenormal (env);
        return env * makeup;
    }
};

struct TransientShaper
{
    float fast = 0.f;
    float slow = 0.f;
    float fastCoef = 0.f;
    float slowCoef = 0.f;

    void prepare (double sampleRate) noexcept
    {
        fastCoef = std::exp (-1.f / std::max (1.f, 0.002f * (float) sampleRate));
        slowCoef = std::exp (-1.f / std::max (1.f, 0.040f * (float) sampleRate));
        reset();
    }

    void reset() noexcept { fast = slow = 0.f; }

    float process (float x, float snap) noexcept
    {
        const float absX = std::fabs (x);
        fast = fastCoef * fast + (1.f - fastCoef) * absX;
        slow = slowCoef * slow + (1.f - slowCoef) * absX;
        const float delta = fast - slow;
        const float gain = clampf (1.f + snap * delta * 12.f, 0.f, 4.f);
        return x * gain;
    }
};

struct EnvelopeFollower
{
    float env = 0.f;
    float attackCoef = 0.f;
    float releaseCoef = 0.f;

    void prepare (double sampleRate, float attackMs, float releaseMs) noexcept
    {
        attackCoef = std::exp (-1.f / std::max (1.f, 0.001f * attackMs * (float) sampleRate));
        releaseCoef = std::exp (-1.f / std::max (1.f, 0.001f * releaseMs * (float) sampleRate));
    }

    void setRelease (double sampleRate, float releaseMs) noexcept
    {
        releaseCoef = std::exp (-1.f / std::max (1.f, 0.001f * releaseMs * (float) sampleRate));
    }

    void reset() noexcept { env = 0.f; }

    float process (float x) noexcept
    {
        const float coef = x > env ? attackCoef : releaseCoef;
        env = coef * env + (1.f - coef) * x;
        return flushDenormal (env);
    }
};

} // namespace boombap

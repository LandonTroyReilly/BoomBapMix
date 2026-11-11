#pragma once

#include "../EnvelopeFollowers/EnvelopeFollower.h"
#include "../Filters/Biquad.h"

#include <algorithm>
#include <cmath>

namespace bbm
{
struct VCASettings
{
    bool enabled = false;
    float thresholdDb = -18.f;
    float ratio = 2.f;
    float attackSec = 0.02f;
    float releaseSec = 0.12f;
    float kneeDb = 6.f;
    float hpfHz = 80.f;
    float makeupDb = 0.f;
    float mix = 1.f;
};

struct StereoVCA
{
    EnvelopeFollower env;
    Biquad hpfL, hpfR;
    float grDb = 0.f;

    void prepare (double sampleRate, float hpfHz) noexcept
    {
        hpfL.setHighpass (sampleRate, hpfHz, 0.707f);
        hpfR.setHighpass (sampleRate, hpfHz, 0.707f);
    }

    void reset() noexcept
    {
        env.reset();
        hpfL.reset();
        hpfR.reset();
        grDb = 0.f;
    }

    void process (float& l, float& r, const VCASettings& s, float attackCoef, float releaseCoef) noexcept
    {
        if (! s.enabled || s.mix <= 0.0001f)
        {
            grDb = 0.f;
            return;
        }

        const float det = std::max (std::abs (hpfL.process (l)), std::abs (hpfR.process (r)));
        const float level = env.process (det, attackCoef, releaseCoef);
        const float inDb = 20.f * std::log10 (level + 1.0e-8f);
        float over = inDb - s.thresholdDb;
        const float knee = std::max (0.f, s.kneeDb);

        if (knee > 0.f && over > -knee * 0.5f && over < knee * 0.5f)
        {
            const float x = over + knee * 0.5f;
            over = (x * x) / (2.f * knee);
        }
        else if (over < 0.f)
            over = 0.f;

        const float ratio = std::max (1.f, s.ratio);
        grDb = over * (1.f - 1.f / ratio);
        const float g = std::pow (10.f, (-grDb + s.makeupDb) / 20.f);
        const float wetL = l * g;
        const float wetR = r * g;
        const float m = std::clamp (s.mix, 0.f, 1.f);
        l = l * (1.f - m) + wetL * m;
        r = r * (1.f - m) + wetR * m;
    }
};
}

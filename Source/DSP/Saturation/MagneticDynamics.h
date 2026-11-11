#pragma once

#include "../Dynamics/VCACompressor.h"

#include <algorithm>
#include <cmath>

namespace bbm
{
// Design times, not measured Magnetismus 2 constants.
// Timing index 0 and 9 land on the published endpoints; the eight steps between are log-spaced.
inline void magneticTiming (int index, float& attackSec, float& releaseSec) noexcept
{
    const float t = std::clamp (index, 0, 9) / 9.f;
    attackSec = 0.007f * std::pow (1.3f / 0.007f, t);
    releaseSec = 0.011f * std::pow (4.5f / 0.011f, t);
}

// Eisen > Kobalt > Nickel. Window lengths are an original design choice.
inline float fluxWindowSeconds (int mode) noexcept
{
    if (mode <= 0)
        return 0.040f;
    if (mode == 1)
        return 0.012f;
    return 0.004f;
}

struct MagneticSettings
{
    bool enabled = false;
    bool vca = true;
    bool transformer = true;
    float thresholdDb = -16.f;
    float ratio = 2.f;
    float attackSec = 0.03f;
    float releaseSec = 0.12f;
    float makeupDb = 0.f;
    float intensity = 0.f;
    float outputDb = 0.f;
    float mix = 1.f;
    int fluxMode = 1;
};

struct MagneticDynamics
{
    StereoVCA vca;
    EnvelopeFollower fastL, slowL, fastR, slowR;
    float fluxVu = 0.f;

    void prepare (double sampleRate) noexcept
    {
        vca.prepare (sampleRate, 40.f);
    }

    void reset() noexcept
    {
        vca.reset();
        fastL.reset();
        slowL.reset();
        fastR.reset();
        slowR.reset();
        fluxVu = 0.f;
    }

    void process (float& l, float& r, const MagneticSettings& s, float sr) noexcept
    {
        if (! s.enabled || s.mix <= 0.0001f)
        {
            fluxVu = 0.f;
            return;
        }

        const float dryL = l;
        const float dryR = r;
        float yL = l;
        float yR = r;

        if (s.vca)
        {
            VCASettings vs;
            vs.enabled = true;
            vs.thresholdDb = s.thresholdDb;
            vs.ratio = s.ratio;
            vs.kneeDb = 6.f;
            vs.makeupDb = 0.f;
            vs.mix = 1.f;
            const float ac = onePoleCoef (s.attackSec, sr);
            const float rc = onePoleCoef (s.releaseSec, sr);
            vca.process (yL, yR, vs, ac, rc);
        }

        const float drive = std::pow (10.f, std::max (0.f, s.makeupDb) / 20.f);
        yL *= drive;
        yR *= drive;
        fluxVu = std::max (std::abs (yL), std::abs (yR));

        if (s.intensity > 1.0e-5f)
        {
            const float window = fluxWindowSeconds (s.fluxMode);
            const float fastAttack = onePoleCoef (window * 0.18f, sr);
            const float fastRelease = onePoleCoef (window * 0.45f, sr);
            const float slowAttack = onePoleCoef (window, sr);
            const float slowRelease = onePoleCoef (window * 2.4f, sr);
            auto roundOne = [&] (float x, EnvelopeFollower& fastEnv, EnvelopeFollower& slowEnv)
            {
                const float mag = std::abs (x);
                const float excess = std::max (0.f, fastEnv.process (mag, fastAttack, fastRelease)
                                                    - slowEnv.process (mag, slowAttack, slowRelease));
                const float reduction = std::min (0.9f, s.intensity * excess * 7.f);
                return x * (1.f - reduction);
            };
            yL = roundOne (yL, fastL, slowL);
            yR = roundOne (yR, fastR, slowR);
        }

        if (s.transformer && s.makeupDb > 0.05f)
        {
            auto xform = [] (float x, float d)
            {
                float y = x;
                y += 0.22f * (d - 1.f) * y * std::abs (y);
                const float shaped = std::tanh (y);
                const float norm = std::tanh (std::max (0.2f, d * 0.5f));
                return shaped / std::max (0.2f, norm);
            };
            yL = xform (yL, drive);
            yR = xform (yR, drive);
        }

        const float out = std::pow (10.f, s.outputDb / 20.f);
        yL *= out;
        yR *= out;

        const float m = std::clamp (s.mix, 0.f, 1.f);
        l = dryL * (1.f - m) + yL * m;
        r = dryR * (1.f - m) + yR * m;
    }
};
}

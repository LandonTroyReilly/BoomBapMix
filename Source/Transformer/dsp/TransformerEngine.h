#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

// Manufacturer-guided topology for the TK Audio Transformer description.
// This is not a measured component model. Stages are separate on purpose so
// bypass, Even, HF and Class A can be tested independently of one another.
namespace transformer
{

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kMs = 0.7071067811865476f;

inline float sanitize (float x) noexcept
{
    if (! std::isfinite (x))
        return 0.f;
    return std::clamp (x, -8.f, 8.f);
}

inline float dbToGain (float db) noexcept
{
    if (db == 0.f)
        return 1.f;
    return std::pow (10.f, db / 20.f);
}

inline float mix (float dry, float wet, float amount) noexcept
{
    if (amount <= 0.f)
        return dry;
    if (amount >= 1.f)
        return wet;
    return dry + amount * (wet - dry);
}

inline float follow (float& state, float target, float coeff, bool snap) noexcept
{
    if (snap || state == target)
    {
        state = target;
        return state;
    }

    state += coeff * (target - state);
    if (std::abs (state - target) < 1.0e-6f)
        state = target;
    return state;
}

struct Biquad
{
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;

    void reset() noexcept { z1 = z2 = 0.f; }

    void setPeak (float sampleRate, float freq, float q, float gainDb) noexcept
    {
        if (! (sampleRate > 0.f) || gainDb < 0.05f)
        {
            b0 = 1.f;
            b1 = b2 = a1 = a2 = 0.f;
            return;
        }

        const float A = std::pow (10.f, gainDb / 40.f);
        const float w0 = 2.f * kPi * freq / sampleRate;
        const float cosine = std::cos (w0);
        const float sine = std::sin (w0);
        const float alpha = sine / (2.f * std::max (0.2f, q));
        const float a0 = 1.f + alpha / A;
        b0 = (1.f + alpha * A) / a0;
        b1 = (-2.f * cosine) / a0;
        b2 = (1.f - alpha * A) / a0;
        a1 = (-2.f * cosine) / a0;
        a2 = (1.f - alpha / A) / a0;
    }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return std::isfinite (y) ? y : 0.f;
    }
};

struct ChannelParams
{
    bool enabled = true;
    bool tx = false;
    float drive = 0.f;
    float gainDb = 0.f;
    bool sat = false;
    bool even = false;
    bool ge = false;
    float trimDb = 0.f;
    float blend = 1.f;
    bool classA = false;
    bool classHf = false;
};

struct Params
{
    ChannelParams channel[2];
    bool ms = false;
    float inputDb = 0.f;
    float outputDb = 0.f;
    int compare = 0;
};

struct ChannelState
{
    float flux = 0.f;
    float txLow = 0.f;
    float satDc = 0.f;
    float geLp = 0.f;
    float classFlux = 0.f;
    float classLp = 0.f;
    float enTx = 0.f;
    float enSat = 0.f;
    float enGe = 0.f;
    float enClass = 0.f;
    float enChannel = 1.f;
    float smDrive = 0.f;
    float smGain = 1.f;
    float smTrim = 1.f;
    float smBlend = 1.f;
    float bumpDb = -1000.f;
    Biquad bump;
};

class Engine
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = (float) std::max (1.0, sampleRate);
        coeff = 1.f - std::exp (-1.f / (0.02f * fs));
        reset();
    }

    void reset() noexcept
    {
        channels[0] = {};
        channels[1] = {};
        snap = true;
    }

    void setRate (float sampleRate) noexcept
    {
        if (sampleRate > 0.f && std::abs (sampleRate - fs) > 0.5f)
        {
            fs = sampleRate;
            coeff = 1.f - std::exp (-1.f / (0.02f * fs));
            channels[0].bumpDb = -1000.f;
            channels[1].bumpDb = -1000.f;
        }
    }

    void process (float* left, float* right, int numSamples, const Params& params) noexcept
    {
        if (left == nullptr || numSamples <= 0)
            return;

        const float inGain = dbToGain (params.inputDb);
        const float outGain = dbToGain (params.outputDb);
        const bool snapNow = snap;
        snap = false;

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = sanitize (left[i]) * inGain;
            const float inR = right != nullptr ? sanitize (right[i]) * inGain : 0.f;

            if (params.compare == 1)
            {
                left[i] = sanitize (inL * outGain);
                if (right != nullptr)
                    right[i] = sanitize (inR * outGain);
                continue;
            }

            float encodedA = inL;
            float encodedB = inR;
            if (params.ms)
            {
                encodedA = (inL + inR) * kMs;
                encodedB = (inL - inR) * kMs;
            }

            const bool snapSample = snapNow && i == 0;
            const float harmA = harmonic (encodedA, channels[0], params.channel[0], snapSample, params.ms);
            const float harmB = harmonic (encodedB, channels[1], params.channel[1], snapSample, params.ms);

            float outL = harmA;
            float outR = harmB;
            if (params.ms)
            {
                outL = (harmA + harmB) * kMs;
                outR = (harmA - harmB) * kMs;
            }

            outL = classStage (outL, channels[0], params.channel[0]);
            outR = classStage (outR, channels[1], params.channel[1]);

            // L/R channel bypass includes Class A. In M/S the enable switch already
            // returned that encoded channel to its dry tap inside harmonic().
            if (! params.ms)
            {
                outL = mix (inL, outL, channels[0].enChannel);
                outR = mix (inR, outR, channels[1].enChannel);
            }

            left[i] = sanitize (outL * outGain);
            if (right != nullptr)
                right[i] = sanitize (outR * outGain);
        }
    }

    ChannelState channels[2];

private:
    float harmonic (float dry, ChannelState& state, const ChannelParams& params, bool snapNow, bool encodedBypass) noexcept
    {
        const float drive = std::clamp (params.drive, 0.f, 1.f);
        state.smDrive = follow (state.smDrive, drive, coeff, snapNow);
        state.smGain = follow (state.smGain, dbToGain (std::clamp (params.gainDb, 0.f, 20.f)), coeff, snapNow);
        state.smTrim = follow (state.smTrim, dbToGain (std::clamp (params.trimDb, -20.f, 0.f)), coeff, snapNow);
        state.smBlend = follow (state.smBlend, std::clamp (params.blend, 0.f, 1.f), coeff, snapNow);
        state.enTx = follow (state.enTx, params.tx ? 1.f : 0.f, coeff, snapNow);
        state.enSat = follow (state.enSat, params.sat ? 1.f : 0.f, coeff, snapNow);
        state.enGe = follow (state.enGe, params.ge ? 1.f : 0.f, coeff, snapNow);
        state.enClass = follow (state.enClass, params.classA ? 1.f : 0.f, coeff, snapNow);
        state.enChannel = follow (state.enChannel, params.enabled ? 1.f : 0.f, coeff, snapNow);

        float wet = dry;
        if (params.tx || state.enTx > 0.f)
            wet = mix (wet, processTx (wet, state.smDrive, state), state.enTx);

        wet *= state.smGain;

        if (params.sat || state.enSat > 0.f)
            wet = mix (wet, processSat (wet, params.sat && params.even, state), state.enSat);

        if (params.ge || state.enGe > 0.f)
            wet = mix (wet, processGe (wet, state), state.enGe);

        wet *= state.smTrim;
        wet = mix (dry, wet, state.smBlend);
        if (encodedBypass)
            wet = mix (dry, wet, state.enChannel);
        return wet;
    }

    // Class A follows the physical channel after M/S decode. HF is read only
    // while this stage is actually in circuit. Channel bypass multiplies the
    // amount so a disabled channel cannot leave Class A running.
    float classStage (float dry, ChannelState& state, const ChannelParams& params) noexcept
    {
        const float amount = state.enClass * state.enChannel;
        if (amount <= 0.f)
            return dry;
        return mix (dry, processClass (dry, params.classA && params.classHf, state), amount);
    }

    float processTx (float x, float drive, ChannelState& state) noexcept
    {
        const float followCoeff = 1.f - std::exp (-2.f * kPi * 200.f / fs);
        state.flux += followCoeff * (x - state.flux);
        const float flux = state.flux;
        const float cubic = 0.42f * flux * flux * flux;
        const float even = 0.05f * flux * std::abs (flux);
        float y = x + cubic + even;

        const float highCoeff = 1.f - std::exp (-2.f * kPi * 2200.f / fs);
        state.txLow += highCoeff * (x - state.txLow);
        const float high = x - state.txLow;
        y += (1.f - drive) * 0.22f * high * high * high;

        const float bumpDb = 2.0f * (1.f - drive);
        if (std::abs (bumpDb - state.bumpDb) > 0.03f)
        {
            state.bump.setPeak (fs, 30.f, 0.9f, bumpDb);
            state.bumpDb = bumpDb;
        }
        y = state.bump.process (y);

        if (! std::isfinite (y) || ! std::isfinite (state.flux))
        {
            state.flux = 0.f;
            state.txLow = 0.f;
            state.bump.reset();
            state.bumpDb = -1000.f;
            return x;
        }
        return y;
    }

    float processSat (float x, bool even, ChannelState& state) noexcept
    {
        const float bias = even ? 0.07f : 0.f;
        constexpr float drive = 1.55f;
        float y = std::tanh ((x + bias) * drive) / drive;
        if (even)
        {
            const float dc = std::exp (-2.f * kPi * 28.f / fs);
            state.satDc = dc * state.satDc + (1.f - dc) * y;
            y -= state.satDc;
        }
        return std::isfinite (y) ? y : 0.f;
    }

    float processGe (float x, ChannelState& state) noexcept
    {
        const float shaped = x >= 0.f ? std::tanh (0.85f * x)
                                      : std::tanh (1.55f * x) * (0.85f / 1.55f);
        const float low = 1.f - std::exp (-2.f * kPi * 6800.f / fs);
        state.geLp += low * (shaped - state.geLp);
        return std::isfinite (state.geLp) ? state.geLp : 0.f;
    }

    float processClass (float x, bool hf, ChannelState& state) noexcept
    {
        const float followCoeff = 1.f - std::exp (-2.f * kPi * 140.f / fs);
        state.classFlux += followCoeff * (x - state.classFlux);
        const float flux = state.classFlux;
        float y = x + 0.28f * flux * flux * flux;
        if (hf)
        {
            const float low = 1.f - std::exp (-2.f * kPi * 8500.f / fs);
            state.classLp += low * (x - state.classLp);
            y += 0.32f * (x - state.classLp);
        }
        if (! std::isfinite (y))
        {
            state.classFlux = 0.f;
            state.classLp = 0.f;
            return x;
        }
        return y;
    }

    float fs = 48000.f;
    float coeff = 0.01f;
    bool snap = true;
};

} // namespace transformer

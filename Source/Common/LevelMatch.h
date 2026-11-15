#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace boom
{
// Keeps a processed block as loud as the dry input, times the trim the user still wants to hear.
// Input and output knobs stay in referenceGain. A silent dry signal is left alone, so a generator
// with no input does not get turned down.
struct LevelMatch
{
    juce::SmoothedValue<float> gain { 1.f };
    bool holding = false;
    float held = 1.f;

    void prepare (double sampleRate)
    {
        gain.reset (sampleRate > 0.0 ? sampleRate : 44100.0, 0.05);
        gain.setCurrentAndTargetValue (1.f);
        holding = false;
        held = 1.f;
    }

    void apply (float* wetL, float* wetR, const float* dryL, const float* dryR, int n, bool enabled, float referenceGain)
    {
        if (! enabled || wetL == nullptr || dryL == nullptr || n <= 0)
        {
            gain.setCurrentAndTargetValue (1.f);
            holding = false;
            return;
        }

        double wetSq = 0.0;
        double drySq = 0.0;
        const float ref = referenceGain;
        for (int i = 0; i < n; ++i)
        {
            const float preR = wetR != nullptr ? wetR[i] : wetL[i];
            wetSq += (double) wetL[i] * wetL[i] + (double) preR * preR;
            const float dL = dryL[i] * ref;
            const float dR = (dryR != nullptr ? dryR[i] : dryL[i]) * ref;
            drySq += (double) dL * dL + (double) dR * dR;
        }

        const float wetRms = std::sqrt ((float) (wetSq / (double) (n * 2)));
        const float dryRms = std::sqrt ((float) (drySq / (double) (n * 2)));
        const float target = (wetRms > 1.0e-5f && dryRms > 1.0e-5f)
            ? juce::jlimit (0.25f, 4.f, dryRms / wetRms)
            : 1.f;
        gain.setTargetValue (target);

        for (int i = 0; i < n; ++i)
        {
            const float m = gain.getNextValue();
            wetL[i] *= m;
            if (wetR != nullptr)
                wetR[i] *= m;
        }
    }

    // For a synth with no audio input. Holds the loudness of the voice from when matching turned on,
    // before the input, mix, and output trims.
    void applyGenerated (float* wetL, float* wetR, int n, bool enabled)
    {
        if (! enabled || wetL == nullptr || n <= 0)
        {
            gain.setCurrentAndTargetValue (1.f);
            holding = false;
            return;
        }

        double sq = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const float r = wetR != nullptr ? wetR[i] : wetL[i];
            sq += (double) wetL[i] * wetL[i] + (double) r * r;
        }
        const float rms = std::sqrt ((float) (sq / (double) (n * 2)));
        if (! holding && rms > 1.0e-4f)
        {
            holding = true;
            held = rms;
        }
        const float target = (holding && rms > 1.0e-5f) ? juce::jlimit (0.25f, 4.f, held / rms) : 1.f;
        gain.setTargetValue (target);
        for (int i = 0; i < n; ++i)
        {
            const float m = gain.getNextValue();
            wetL[i] *= m;
            if (wetR != nullptr)
                wetR[i] *= m;
        }
    }
};
}

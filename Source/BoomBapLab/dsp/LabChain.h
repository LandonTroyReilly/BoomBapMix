#pragma once

#include "ColourStage.h"
#include "Parameters.h"

#include <juce_dsp/juce_dsp.h>

#include <atomic>
#include <cmath>

struct LabMeters
{
    std::atomic<float>* gainReductionDb = nullptr;
    std::atomic<float>* outputPeak = nullptr;
    std::atomic<float>* inputPeak = nullptr;
    std::atomic<bool>* sidechainActive = nullptr;
};

class LabChain
{
public:
    void prepare (double newSampleRate, int channels)
    {
        sampleRate = juce::jmax (1.0, newSampleRate);
        numChannels = juce::jlimit (1, 2, channels);
        colour.prepare (sampleRate);
        reset();
    }

    void reset() noexcept
    {
        primed = false;
        fastEnv = slowEnv = 0.0f;
        expanderEnvDb = 0.0f;
        expanderHold = 0;
        glueEnv = crushEnv = duckEnv = dynEnv = 0.0f;
        holdPhase = 0.0;
        colour.reset();
        for (int channel = 0; channel < 2; ++channel)
        {
            held[channel] = lpfState[channel] = emphState[channel] = 0.0f;
            filters (channel);
            for (auto* filter : filterList)
                if (filter != nullptr)
                    filter->reset();
        }
    }

    void process (juce::AudioBuffer<float>& buffer, const juce::AudioBuffer<float>* sidechain,
                  const ParameterSnapshot& snapshot, LabMeters meters)
    {
        const int samples = buffer.getNumSamples();
        const int channels = juce::jmin (numChannels, buffer.getNumChannels());
        if (samples <= 0 || channels <= 0)
            return;

        if (! primed)
        {
            bypassMix = snapshot.globalBypass ? 0.0f : juce::jlimit (0.0f, 1.0f, snapshot.amount);
            primed = true;
        }

        juce::AudioBuffer<float> dry (channels, samples);
        for (int channel = 0; channel < channels; ++channel)
            dry.copyFrom (channel, 0, buffer, channel, 0, samples);

        float blockPeak = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
            blockPeak = juce::jmax (blockPeak, buffer.getMagnitude (channel, 0, samples));
        const float peakDecay = std::exp (-1.0f / (0.3f * (float) sampleRate));
        inputPeakState = juce::jmax (blockPeak, inputPeakState * std::pow (peakDecay, (float) samples));
        if (meters.inputPeak != nullptr)
            meters.inputPeak->store (inputPeakState);

        const float inputGain = juce::Decibels::decibelsToGain (snapshot.inputTrimDb);
        buffer.applyGain (inputGain);

        if (! snapshot.repairBypass)
            processRepair (buffer, channels, samples, snapshot);
        if (snapshot.samplerProfile != (int) SamplerProfile::off)
            processSampler (buffer, channels, samples, snapshot);
        if (! punchIsNeutral (snapshot))
            processPunch (buffer, channels, samples, snapshot, meters);
        if (! lowEndIsNeutral (snapshot))
            processLowEnd (buffer, channels, samples, sidechain, snapshot, meters);
        else if (meters.sidechainActive != nullptr)
            meters.sidechainActive->store (false);
        if (! ColourStage::isNeutral (snapshot))
            colour.process (buffer, snapshot);

        const float outputGain = juce::Decibels::decibelsToGain (snapshot.outputDb);
        const float amountTarget = snapshot.globalBypass ? 0.0f : juce::jlimit (0.0f, 1.0f, snapshot.amount);
        const float bypassStep = 1.0f - std::exp (-1.0f / (0.01f * (float) sampleRate));
        float peakOut = 0.0f;

        for (int index = 0; index < samples; ++index)
        {
            bypassMix += (amountTarget - bypassMix) * bypassStep;
            const float wetMix = bypassMix;
            for (int channel = 0; channel < channels; ++channel)
            {
                const float drySample = dry.getSample (channel, index);
                const float wetSample = buffer.getSample (channel, index) * outputGain;
                float mixed = drySample;
                if (wetMix >= 0.999f)
                    mixed = wetSample;
                else if (wetMix > 0.0001f)
                    mixed = drySample + (wetSample - drySample) * wetMix;
                buffer.setSample (channel, index, mixed);
                peakOut = juce::jmax (peakOut, std::abs (mixed));
            }
        }

        if (meters.outputPeak != nullptr)
            meters.outputPeak->store (peakOut);
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    bool punchIsNeutral (const ParameterSnapshot& snapshot) const noexcept
    {
        return snapshot.glueBypass && snapshot.crushBypass
            && snapshot.driveDb <= 0.001f && snapshot.clipDriveDb <= 0.001f;
    }

    bool lowEndIsNeutral (const ParameterSnapshot& snapshot) const noexcept
    {
        return snapshot.lowRoute == (int) LowRoute::off
            && snapshot.monoAmount <= 0.001f
            && snapshot.duckDepthDb <= 0.001f;
    }

    void filters (int channel) noexcept
    {
        filterList[0] = &hp1[(size_t) channel];
        filterList[1] = &hp2[(size_t) channel];
        filterList[2] = &lp1[(size_t) channel];
        filterList[3] = &lp2[(size_t) channel];
        filterList[4] = &shelf[(size_t) channel];
        filterList[5] = &bell[(size_t) channel];
        filterList[6] = &dynBand[(size_t) channel];
        filterList[7] = &dynCut[(size_t) channel];
        filterList[8] = &crushHp[(size_t) channel];
        filterList[9] = &bassLp[(size_t) channel];
        filterList[10] = &topHp[(size_t) channel];
        filterList[11] = &monoLp[(size_t) channel];
    }

    static float dbToGain (float db) noexcept
    {
        return juce::Decibels::decibelsToGain (db);
    }

    float msCoeff (float milliseconds) const noexcept
    {
        return std::exp (-1.0f / juce::jmax (0.05f, milliseconds * 0.001f * (float) sampleRate));
    }

    void assign (Filter& filter, Coeffs::Ptr coefficients) noexcept
    {
        filter.coefficients = coefficients;
    }

    void share (Filter& left, Filter& right) noexcept
    {
        right.coefficients = left.coefficients;
    }

    void updateRepairCoefficients (const ParameterSnapshot& snapshot)
    {
        const float nyquist = (float) sampleRate * 0.45f;
        const float hpFreq = juce::jlimit (20.0f, nyquist, snapshot.hpHz);
        const float lpFreq = juce::jlimit (80.0f, nyquist, snapshot.lpHz);
        assign (hp1[0], Coeffs::makeHighPass (sampleRate, hpFreq, 0.707f));
        assign (hp2[0], Coeffs::makeHighPass (sampleRate, hpFreq, 0.707f));
        assign (lp1[0], Coeffs::makeLowPass (sampleRate, lpFreq, 0.707f));
        assign (lp2[0], Coeffs::makeLowPass (sampleRate, lpFreq, 0.707f));
        const float shelfGain = std::abs (snapshot.shelfDb) < 0.01f ? 1.0f : dbToGain (snapshot.shelfDb);
        assign (shelf[0], Coeffs::makeLowShelf (sampleRate, juce::jlimit (30.0f, nyquist, snapshot.shelfHz), 0.707f, shelfGain));
        const float bellGain = std::abs (snapshot.bellDb) < 0.01f ? 1.0f : dbToGain (snapshot.bellDb);
        assign (bell[0], Coeffs::makePeakFilter (sampleRate, juce::jlimit (40.0f, nyquist, snapshot.bellHz),
                                                  juce::jlimit (0.2f, 12.0f, snapshot.bellQ), bellGain));
        assign (dynBand[0], Coeffs::makeBandPass (sampleRate, juce::jlimit (40.0f, nyquist, snapshot.dynHz),
                                                   juce::jlimit (0.2f, 12.0f, snapshot.dynQ)));
        for (int channel = 0; channel < 2; ++channel)
        {
            share (hp1[0], hp1[(size_t) channel]);
            share (hp2[0], hp2[(size_t) channel]);
            share (lp1[0], lp1[(size_t) channel]);
            share (lp2[0], lp2[(size_t) channel]);
            share (shelf[0], shelf[(size_t) channel]);
            share (bell[0], bell[(size_t) channel]);
            share (dynBand[0], dynBand[(size_t) channel]);
        }
    }

    float compressorGainDb (float levelDb, float threshold, float ratio, float knee) const noexcept
    {
        const float safeRatio = juce::jmax (1.0f, ratio);
        const float halfKnee = juce::jmax (0.0f, knee) * 0.5f;
        const float lower = threshold - halfKnee;
        const float upper = threshold + halfKnee;
        if (levelDb <= lower)
            return 0.0f;
        const float full = (threshold - levelDb) * (1.0f - 1.0f / safeRatio);
        if (levelDb >= upper || halfKnee <= 0.01f)
            return full;
        const float x = (levelDb - lower) / juce::jmax (0.01f, knee);
        const float soft = (threshold - (lower + x * halfKnee)) * (1.0f - 1.0f / safeRatio);
        return soft * x;
    }

    void processRepair (juce::AudioBuffer<float>& buffer, int channels, int samples, const ParameterSnapshot& snapshot)
    {
        updateRepairCoefficients (snapshot);
        const bool useSecondHp = snapshot.hpSlope > 0;
        const bool useLp = snapshot.lpEnabled && snapshot.lpHz < 19000.0f;
        const bool useSecondLp = useLp && snapshot.lpSlope > 0;
        const float attackGain = dbToGain (snapshot.attackDb);
        const float bodyGain = dbToGain (snapshot.bodyDb);
        const bool shape = std::abs (snapshot.attackDb) > 0.01f || std::abs (snapshot.bodyDb) > 0.01f;
        const bool expand = snapshot.expanderRangeDb > 0.05f;
        const float fastRelease = msCoeff (35.0f);
        const float slowAttack = msCoeff (20.0f);
        const float slowRelease = msCoeff (160.0f);
        const float expandRelease = msCoeff (snapshot.expanderReleaseMs);
        const int holdSamples = (int) std::round (snapshot.expanderHoldMs * 0.001f * sampleRate);
        const float dynFollow = msCoeff (25.0f);

        for (int index = 0; index < samples; ++index)
        {
            float linked = 0.0f;
            float bandLinked = 0.0f;
            for (int channel = 0; channel < channels; ++channel)
            {
                float sample = buffer.getSample (channel, index);
                sample = hp1[(size_t) channel].processSample (sample);
                if (useSecondHp)
                    sample = hp2[(size_t) channel].processSample (sample);
                if (useLp)
                {
                    sample = lp1[(size_t) channel].processSample (sample);
                    if (useSecondLp)
                        sample = lp2[(size_t) channel].processSample (sample);
                }
                sample = shelf[(size_t) channel].processSample (sample);
                sample = bell[(size_t) channel].processSample (sample);
                const float band = dynBand[(size_t) channel].processSample (sample);
                bandLinked = juce::jmax (bandLinked, std::abs (band));
                linked = juce::jmax (linked, std::abs (sample));
                buffer.setSample (channel, index, sample);
            }

            if (linked > fastEnv)
                fastEnv = linked;
            else
                fastEnv = linked + (fastEnv - linked) * fastRelease;
            const float slowCoeff = linked > slowEnv ? slowAttack : slowRelease;
            slowEnv = linked + (slowEnv - linked) * slowCoeff;

            float shapeGain = 1.0f;
            if (shape && fastEnv > 1.0e-7f)
            {
                const float mix = juce::jlimit (0.0f, 1.0f, (fastEnv - slowEnv) / fastEnv);
                shapeGain = bodyGain + (attackGain - bodyGain) * mix;
            }

            dynEnv = bandLinked + (dynEnv - bandLinked) * dynFollow;
            float dynGainDb = 0.0f;
            if (snapshot.dynMaxCutDb < -0.05f)
            {
                const float bandDb = juce::Decibels::gainToDecibels (dynEnv, -100.0f);
                const float depth = juce::jlimit (0.0f, 1.0f, (bandDb + 24.0f) / 18.0f);
                dynGainDb = snapshot.dynMaxCutDb * depth;
            }
            const float nyquist = (float) sampleRate * 0.45f;
            assign (dynCut[0], Coeffs::makePeakFilter (sampleRate, juce::jlimit (40.0f, nyquist, snapshot.dynHz),
                                                        juce::jlimit (0.2f, 12.0f, snapshot.dynQ), dbToGain (dynGainDb)));
            share (dynCut[0], dynCut[1]);

            const float levelDb = juce::Decibels::gainToDecibels (linked, -100.0f);
            float expanderTarget = 0.0f;
            if (expand && levelDb < snapshot.expanderThresholdDb)
            {
                if (expanderHold > 0)
                    --expanderHold;
                else
                    expanderTarget = -juce::jmin (snapshot.expanderRangeDb, snapshot.expanderThresholdDb - levelDb);
            }
            else
            {
                expanderHold = holdSamples;
            }
            expanderEnvDb = expanderTarget + (expanderEnvDb - expanderTarget) * expandRelease;
            const float postGain = shapeGain * dbToGain (expanderEnvDb);

            for (int channel = 0; channel < channels; ++channel)
            {
                float sample = dynCut[(size_t) channel].processSample (buffer.getSample (channel, index));
                buffer.setSample (channel, index, sample * postGain);
            }
        }
    }

    void processSampler (juce::AudioBuffer<float>& buffer, int channels, int samples, const ParameterSnapshot& snapshot)
    {
        const auto profile = (SamplerProfile) snapshot.samplerProfile;
        float virtualRate = (float) sampleRate;
        int bits = 16;
        float into = 1.0f;
        float replay = snapshot.replayLpHz;
        switch (profile)
        {
            case SamplerProfile::crate26:
                virtualRate = 26040.0f;
                bits = 12;
                into = 0.25f;
                replay = juce::jmin (replay, 7500.0f);
                break;
            case SamplerProfile::pad40:
                virtualRate = 40000.0f;
                bits = 12;
                into = 0.35f;
                break;
            case SamplerProfile::studio44:
                virtualRate = 44100.0f;
                bits = 16;
                into = 1.0f;
                break;
            case SamplerProfile::rack:
                virtualRate = (float) sampleRate;
                bits = 12;
                into = 0.2f;
                replay = juce::jmin (replay, 6500.0f);
                break;
            case SamplerProfile::custom:
                virtualRate = snapshot.virtualRateHz;
                bits = 12;
                into = 0.3f;
                break;
            case SamplerProfile::off:
                return;
        }

        const float steps = std::pow (2.0f, (float) (bits - 1));
        const float hostPerHold = juce::jmax (1.0f, (float) sampleRate / juce::jmax (1000.0f, virtualRate));
        const float lpfCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * juce::jlimit (200.0f, (float) sampleRate * 0.45f, replay) / (float) sampleRate);
        const float emphCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 1800.0f / (float) sampleRate);
        const bool emphasis = profile == SamplerProfile::pad40;

        for (int index = 0; index < samples; ++index)
        {
            holdPhase += 1.0;
            const bool take = holdPhase >= (double) hostPerHold;
            if (take)
                holdPhase -= (double) hostPerHold;

            for (int channel = 0; channel < channels; ++channel)
            {
                float sample = buffer.getSample (channel, index);
                if (emphasis)
                {
                    emphState[(size_t) channel] += (sample - emphState[(size_t) channel]) * emphCoeff;
                    sample += (sample - emphState[(size_t) channel]) * 0.85f;
                }
                if (take)
                {
                    const float hot = std::clamp (sample * into, -1.0f, 1.0f);
                    held[(size_t) channel] = std::round (hot * steps) / steps / into;
                }
                lpfState[(size_t) channel] += (held[(size_t) channel] - lpfState[(size_t) channel]) * lpfCoeff;
                float output = lpfState[(size_t) channel];
                if (emphasis)
                    output = emphState[(size_t) channel] + (output - emphState[(size_t) channel]) * 0.55f;
                buffer.setSample (channel, index, output);
            }
        }
    }

    float softClip (float sample, float driveDb) const noexcept
    {
        const float drive = dbToGain (driveDb);
        constexpr float curve = 1.5f;
        return std::tanh (curve * drive * sample) / (curve * drive);
    }

    void processPunch (juce::AudioBuffer<float>& buffer, int channels, int samples,
                       const ParameterSnapshot& snapshot, LabMeters meters)
    {
        const float glueAttack = msCoeff (snapshot.glueAttackMs);
        const float glueRelease = msCoeff (snapshot.glueReleaseMs);
        const float crushAttack = msCoeff (snapshot.crushAttackMs);
        const float crushRelease = msCoeff (snapshot.crushReleaseMs);
        const float crushMix = dbToGain (snapshot.crushReturnDb);
        assign (crushHp[0], Coeffs::makeHighPass (sampleRate, juce::jlimit (20.0f, (float) sampleRate * 0.45f, snapshot.crushHpHz), 0.707f));
        share (crushHp[0], crushHp[1]);
        float maxReduction = 0.0f;

        for (int index = 0; index < samples; ++index)
        {
            float linked = 0.0f;
            for (int channel = 0; channel < channels; ++channel)
                linked = juce::jmax (linked, std::abs (buffer.getSample (channel, index)));

            const float levelDb = juce::Decibels::gainToDecibels (linked, -100.0f);
            const float glueCoeff = levelDb > glueEnv ? glueAttack : glueRelease;
            glueEnv = levelDb + (glueEnv - levelDb) * glueCoeff;
            float glueGain = 1.0f;
            if (! snapshot.glueBypass)
            {
                const float reduction = compressorGainDb (glueEnv, snapshot.glueThresholdDb, snapshot.glueRatio, snapshot.glueKneeDb);
                maxReduction = juce::jmin (maxReduction, reduction);
                glueGain = dbToGain (reduction);
            }

            const float crushCoeff = levelDb > crushEnv ? crushAttack : crushRelease;
            crushEnv = levelDb + (crushEnv - levelDb) * crushCoeff;
            const float crushGain = snapshot.crushBypass
                ? 0.0f
                : dbToGain (compressorGainDb (crushEnv, -30.0f, snapshot.crushRatio, 3.0f));

            const float drive = snapshot.driveDb + snapshot.clipDriveDb;
            for (int channel = 0; channel < channels; ++channel)
            {
                const float dry = buffer.getSample (channel, index);
                float glued = dry;
                if (! snapshot.glueBypass)
                    glued = dry + (dry * glueGain - dry) * snapshot.glueBlend;
                float crushed = 0.0f;
                if (! snapshot.crushBypass)
                    crushed = crushHp[(size_t) channel].processSample (dry * crushGain) * crushMix;
                float shaped = glued + crushed;
                if (drive > 0.001f)
                    shaped = softClip (shaped, drive);
                buffer.setSample (channel, index, shaped);
            }
        }

        if (meters.gainReductionDb != nullptr)
            meters.gainReductionDb->store (maxReduction);
    }

    void processLowEnd (juce::AudioBuffer<float>& buffer, int channels, int samples,
                        const juce::AudioBuffer<float>* sidechain, const ParameterSnapshot& snapshot, LabMeters meters)
    {
        const float nyquist = (float) sampleRate * 0.45f;
        const float bassFreq = juce::jlimit (30.0f, nyquist, snapshot.bassLpHz);
        const float q = juce::jmap (juce::jlimit (0.0f, 1.0f, snapshot.bassResonance), 0.707f, 2.4f);
        assign (bassLp[0], Coeffs::makeLowPass (sampleRate, bassFreq, q));
        share (bassLp[0], bassLp[1]);
        assign (topHp[0], Coeffs::makeHighPass (sampleRate, juce::jlimit (30.0f, nyquist, snapshot.topHpHz), 0.707f));
        share (topHp[0], topHp[1]);
        assign (monoLp[0], Coeffs::makeLowPass (sampleRate, juce::jlimit (30.0f, nyquist, snapshot.monoHz), 0.707f));
        share (monoLp[0], monoLp[1]);

        const auto route = (LowRoute) snapshot.lowRoute;
        const bool unitySplit = route == LowRoute::complementary
            && std::abs (snapshot.bassLevelDb) < 0.001f
            && snapshot.bassDriveDb <= 0.001f
            && snapshot.bassResonance <= 0.001f
            && snapshot.duckDepthDb <= 0.001f
            && snapshot.harmonicReturnDb <= -35.0f
            && snapshot.monoAmount <= 0.001f;
        const float bassGain = dbToGain (snapshot.bassLevelDb);
        const float harmonicMix = snapshot.harmonicReturnDb <= -35.0f ? 0.0f : dbToGain (snapshot.harmonicReturnDb);
        const float duckAttack = msCoeff (snapshot.duckAttackMs);
        const float duckRelease = msCoeff (snapshot.duckReleaseMs);
        const int sidechainChannels = sidechain == nullptr ? 0 : juce::jmin (sidechain->getNumChannels(), 2);
        const bool sidechainPresent = sidechainChannels > 0 && sidechain->getNumSamples() >= samples;
        if (meters.sidechainActive != nullptr)
            meters.sidechainActive->store (sidechainPresent);

        for (int index = 0; index < samples; ++index)
        {
            float side = 0.0f;
            if (sidechainPresent)
            {
                for (int channel = 0; channel < sidechainChannels; ++channel)
                    side = juce::jmax (side, std::abs (sidechain->getSample (channel, index)));
            }
            const float sideDb = juce::Decibels::gainToDecibels (side, -100.0f);
            const float duckCoeff = sideDb > duckEnv ? duckAttack : duckRelease;
            duckEnv = sideDb + (duckEnv - sideDb) * duckCoeff;
            const float duck = sidechainPresent && snapshot.duckDepthDb > 0.001f && duckEnv > -24.0f
                ? dbToGain (-snapshot.duckDepthDb * juce::jlimit (0.0f, 1.0f, (duckEnv + 24.0f) / 12.0f))
                : 1.0f;

            float bass[2] { 0.0f, 0.0f };
            float mixed[2] { 0.0f, 0.0f };
            for (int channel = 0; channel < channels; ++channel)
            {
                const float input = buffer.getSample (channel, index);
                if (unitySplit)
                {
                    mixed[(size_t) channel] = input;
                    continue;
                }

                const float low = bassLp[(size_t) channel].processSample (input);
                float shaped = low;
                if (snapshot.bassDriveDb > 0.001f)
                {
                    const float driven = softClip (low, snapshot.bassDriveDb);
                    const float harmonic = driven - low;
                    shaped = driven + harmonic * harmonicMix;
                }
                shaped *= bassGain * duck;
                bass[(size_t) channel] = shaped;

                if (route == LowRoute::bassOnly)
                    mixed[(size_t) channel] = shaped;
                else if (route == LowRoute::creative)
                    mixed[(size_t) channel] = shaped + topHp[(size_t) channel].processSample (input);
                else if (route == LowRoute::complementary)
                    mixed[(size_t) channel] = shaped + (input - low);
                else
                    mixed[(size_t) channel] = input;
            }

            if (snapshot.monoAmount > 0.001f && channels > 1)
            {
                float sub[2];
                float rest[2];
                for (int channel = 0; channel < channels; ++channel)
                {
                    sub[(size_t) channel] = monoLp[(size_t) channel].processSample (mixed[(size_t) channel]);
                    rest[(size_t) channel] = mixed[(size_t) channel] - sub[(size_t) channel];
                }
                const float mid = 0.5f * (sub[0] + sub[1]);
                const float amount = snapshot.monoAmount;
                for (int channel = 0; channel < channels; ++channel)
                    mixed[(size_t) channel] = rest[(size_t) channel] + sub[(size_t) channel] + (mid - sub[(size_t) channel]) * amount;
            }

            for (int channel = 0; channel < channels; ++channel)
                buffer.setSample (channel, index, mixed[(size_t) channel]);
        }
    }

    double sampleRate = 48000.0;
    int numChannels = 2;
    bool primed = false;
    float bypassMix = 1.0f;
    float inputPeakState = 0.0f;
    float fastEnv = 0.0f;
    float slowEnv = 0.0f;
    float expanderEnvDb = 0.0f;
    int expanderHold = 0;
    float glueEnv = -100.0f;
    float crushEnv = -100.0f;
    float duckEnv = -100.0f;
    float dynEnv = 0.0f;
    double holdPhase = 0.0;
    float held[2] {};
    float lpfState[2] {};
    float emphState[2] {};
    std::array<Filter, 2> hp1, hp2, lp1, lp2, shelf, bell, dynBand, dynCut, crushHp, bassLp, topHp, monoLp;
    Filter* filterList[12] {};
    ColourStage colour;
};

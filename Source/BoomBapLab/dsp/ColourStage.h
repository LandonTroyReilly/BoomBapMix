#pragma once

#include "Parameters.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <cmath>
#include <vector>

// Parallel texture, echo and space. Every path is silent unless its control
// leaves the neutral default, so a bypassed chain stays delay-aligned.
class ColourStage
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = juce::jmax (1.0, newSampleRate);
        const int echoSamples = (int) std::ceil (sampleRate * 2.0) + 8;
        const int wowSamples = (int) std::ceil (sampleRate * 0.08) + 8;
        const int preSamples = (int) std::ceil (sampleRate * 0.1) + 8;
        for (int channel = 0; channel < 2; ++channel)
        {
            echoBuffer[(size_t) channel].assign ((size_t) echoSamples, 0.0f);
            wowBuffer[(size_t) channel].assign ((size_t) wowSamples, 0.0f);
            chorusBuffer[(size_t) channel].assign ((size_t) wowSamples, 0.0f);
            predelay[(size_t) channel].assign ((size_t) preSamples, 0.0f);
        }
        send[0].assign (8192, 0.0f);
        send[1].assign (8192, 0.0f);
        wet[0].assign (8192, 0.0f);
        wet[1].assign (8192, 0.0f);
        reverb.setSampleRate (sampleRate);
        reset();
    }

    void reset() noexcept
    {
        for (int channel = 0; channel < 2; ++channel)
        {
            clear (echoBuffer[(size_t) channel]);
            clear (wowBuffer[(size_t) channel]);
            clear (chorusBuffer[(size_t) channel]);
            clear (predelay[(size_t) channel]);
            bedState[(size_t) channel] = hissState[(size_t) channel] = 0.0f;
            echoHp[(size_t) channel] = echoLp[(size_t) channel] = 0.0f;
            spaceHp[(size_t) channel] = spaceLp[(size_t) channel] = 0.0f;
        }
        echoWrite = wowWrite = chorusWrite = preWrite = 0;
        wowPhase = flutterPhase = tremoloPhase = springPhase = 0.0;
        tickCountdown = 0.0;
        dropoutSamples = 0;
        dropoutGain = 1.0f;
        gateHold = 0;
        gateGain = 1.0f;
        reverb.reset();
        random.setSeed (0xB00B1AB);
    }

    static bool isNeutral (const ParameterSnapshot& snapshot) noexcept
    {
        return snapshot.echoMode == (int) EchoMode::off
            && snapshot.spaceType == (int) SpaceType::off
            && snapshot.vinylBedDb <= -79.0f
            && snapshot.hissDb <= -79.0f
            && snapshot.tickRate <= 0.001f
            && snapshot.wowCents <= 0.01f
            && snapshot.flutterCents <= 0.01f
            && snapshot.dropoutDepthDb <= 0.01f
            && snapshot.chorusCents <= 0.01f
            && snapshot.tremoloDepth <= 0.001f
            && std::abs (snapshot.width - 1.0f) <= 0.001f;
    }

    void process (juce::AudioBuffer<float>& buffer, const ParameterSnapshot& snapshot)
    {
        const int channels = juce::jmin (2, buffer.getNumChannels());
        const int samples = buffer.getNumSamples();
        if (channels <= 0 || samples <= 0 || echoBuffer[0].empty())
            return;

        processTexture (buffer, channels, samples, snapshot);

        const bool echoOn = snapshot.echoMode != (int) EchoMode::off && snapshot.echoReturnDb > -79.0f;
        const bool spaceOn = snapshot.spaceType != (int) SpaceType::off && snapshot.spaceReturnDb > -79.0f;
        if (! echoOn && ! spaceOn)
        {
            if (! spaceOn)
                reverb.reset();
            return;
        }

        int rendered = 0;
        while (rendered < samples)
        {
            const int count = juce::jmin (samples - rendered, (int) send[0].size());
            for (int index = 0; index < count; ++index)
            {
                send[0][(size_t) index] = buffer.getSample (0, rendered + index);
                send[1][(size_t) index] = channels > 1 ? buffer.getSample (1, rendered + index) : send[0][(size_t) index];
            }
            if (echoOn)
                processEcho (buffer, channels, rendered, count, snapshot);
            if (spaceOn)
                processSpace (buffer, channels, rendered, count, snapshot);
            else
                reverb.reset();
            rendered += count;
        }
    }

private:
    static void clear (std::vector<float>& data) noexcept
    {
        for (auto& sample : data)
            sample = 0.0f;
    }

    static float dbToGain (float db) noexcept
    {
        return juce::Decibels::decibelsToGain (db);
    }

    static float softClip (float sample, float driveDb) noexcept
    {
        if (driveDb <= 0.01f)
            return sample;
        const float drive = dbToGain (driveDb);
        constexpr float curve = 1.5f;
        return std::tanh (curve * drive * sample) / (curve * drive);
    }

    static float onePoleCoeff (double rate, float hz) noexcept
    {
        return 1.0f - std::exp (-juce::MathConstants<float>::twoPi * hz / (float) rate);
    }

    float readDelay (const std::vector<float>& data, int write, float delaySamples) const noexcept
    {
        const int size = (int) data.size();
        if (size <= 2)
            return 0.0f;
        float read = (float) write - delaySamples;
        while (read < 0.0f)
            read += (float) size;
        const int i0 = juce::jlimit (0, size - 1, (int) read);
        const int i1 = i0 + 1 >= size ? 0 : i0 + 1;
        const float frac = read - (float) i0;
        return data[(size_t) i0] + (data[(size_t) i1] - data[(size_t) i0]) * frac;
    }

    void processTexture (juce::AudioBuffer<float>& buffer, int channels, int samples, const ParameterSnapshot& snapshot)
    {
        const bool vinyl = snapshot.vinylBedDb > -79.0f;
        const bool hiss = snapshot.hissDb > -79.0f;
        const bool ticks = snapshot.tickRate > 0.001f;
        const bool wow = snapshot.wowCents > 0.01f || snapshot.flutterCents > 0.01f;
        const bool chorus = snapshot.chorusCents > 0.01f;
        const bool tremolo = snapshot.tremoloDepth > 0.001f;
        const bool dropout = snapshot.dropoutDepthDb > 0.01f && snapshot.dropoutRate > 0.001f;
        const bool width = channels > 1 && std::abs (snapshot.width - 1.0f) > 0.001f;
        if (! vinyl && ! hiss && ! ticks && ! wow && ! chorus && ! tremolo && ! dropout && ! width)
            return;

        const float bedGain = vinyl ? dbToGain (snapshot.vinylBedDb) / 0.577f : 0.0f;
        const float hissGain = hiss ? dbToGain (snapshot.hissDb) / 0.577f : 0.0f;
        const float bedCoeff = onePoleCoeff (sampleRate, 700.0f);
        const float hissCoeff = onePoleCoeff (sampleRate, 4000.0f);
        const float floorGain = dbToGain (-snapshot.dropoutDepthDb);
        const float wowHz = juce::jmax (0.05f, snapshot.wowHz);
        const float flutterHz = juce::jmax (0.5f, snapshot.flutterHz);

        for (int index = 0; index < samples; ++index)
        {
            float tick = 0.0f;
            if (ticks)
            {
                tickCountdown -= 1.0;
                if (tickCountdown <= 0.0)
                {
                    tick = random.nextFloat() > 0.5f ? 0.2f : -0.2f;
                    tickCountdown = sampleRate / (double) snapshot.tickRate;
                }
            }

            float drop = 1.0f;
            if (dropout)
            {
                if (dropoutSamples > 0)
                {
                    --dropoutSamples;
                    drop = dropoutGain;
                }
                else if (random.nextFloat() < snapshot.dropoutRate / (float) sampleRate)
                {
                    const float lengthMs = 60.0f + random.nextFloat() * 90.0f;
                    dropoutSamples = juce::jmax (1, (int) std::round (lengthMs * 0.001f * sampleRate));
                    dropoutGain = floorGain;
                    drop = dropoutGain;
                }
            }

            float tremoloGain = 1.0f;
            if (tremolo)
            {
                tremoloPhase += juce::MathConstants<double>::twoPi * (double) snapshot.tremoloHz / sampleRate;
                tremoloGain = 1.0f - snapshot.tremoloDepth * (0.5f - 0.5f * std::sin ((float) tremoloPhase));
            }
            if (wow)
            {
                wowPhase += juce::MathConstants<double>::twoPi * (double) wowHz / sampleRate;
                flutterPhase += juce::MathConstants<double>::twoPi * (double) flutterHz / sampleRate;
            }
            if (chorus)
                chorusPhase += juce::MathConstants<double>::twoPi * 0.45 / sampleRate;

            for (int channel = 0; channel < channels; ++channel)
            {
                float sample = buffer.getSample (channel, index) * drop * tremoloGain;
                if (vinyl || hiss || ticks)
                {
                    const float white = random.nextFloat() * 2.0f - 1.0f;
                    if (vinyl)
                    {
                        bedState[(size_t) channel] += (white - bedState[(size_t) channel]) * bedCoeff;
                        sample += bedState[(size_t) channel] * bedGain;
                    }
                    if (hiss)
                    {
                        hissState[(size_t) channel] += (white - hissState[(size_t) channel]) * hissCoeff;
                        sample += (white - hissState[(size_t) channel]) * hissGain;
                    }
                    sample += tick;
                }
                if (wow)
                    sample = readModulated (wowBuffer[(size_t) channel], wowWrite, sample, snapshot.wowCents, wowHz, wowPhase,
                                            snapshot.flutterCents, flutterHz, flutterPhase);
                if (chorus)
                {
                    const float voiced = readModulated (chorusBuffer[(size_t) channel], chorusWrite, sample, snapshot.chorusCents, 0.45f, chorusPhase,
                                                        0.0f, 5.0f, unusedPhase);
                    sample += (voiced - sample) * 0.35f;
                }
                buffer.setSample (channel, index, sample);
            }

            if (wow)
                wowWrite = (wowWrite + 1) % (int) wowBuffer[0].size();
            if (chorus)
                chorusWrite = (chorusWrite + 1) % (int) chorusBuffer[0].size();
            if (width)
            {
                const float left = buffer.getSample (0, index);
                const float right = buffer.getSample (1, index);
                const float mid = 0.5f * (left + right);
                const float side = 0.5f * (left - right) * snapshot.width;
                buffer.setSample (0, index, mid + side);
                buffer.setSample (1, index, mid - side);
            }
        }
    }

    float readModulated (std::vector<float>& data, int write, float input, float cents, float hz, double phase,
                         float flutterCents, float flutterHz, double flutter) const noexcept
    {
        data[(size_t) write] = input;
        const float wowSamples = centsToDelaySamples (cents, hz);
        const float flutterSamples = centsToDelaySamples (flutterCents, flutterHz);
        const float base = 0.012f * (float) sampleRate;
        const float delay = juce::jlimit (1.0f, (float) data.size() - 3.0f,
                                           base + wowSamples * std::sin ((float) phase) + flutterSamples * std::sin ((float) flutter));
        return readDelay (data, write, delay);
    }

    float centsToDelaySamples (float cents, float hz) const noexcept
    {
        if (cents <= 0.01f || hz <= 0.01f)
            return 0.0f;
        const float ratio = std::pow (2.0f, cents / 1200.0f) - 1.0f;
        return (float) sampleRate * ratio / (juce::MathConstants<float>::twoPi * hz);
    }

    float echoSeconds (const ParameterSnapshot& snapshot) const noexcept
    {
        const float beat = 60.0f / juce::jlimit (40.0f, 240.0f, snapshot.tempoBpm);
        switch ((EchoMode) snapshot.echoMode)
        {
            case EchoMode::eighth:
            case EchoMode::multi:
                return beat * 0.5f;
            case EchoMode::dotted:
                return beat * 0.75f;
            case EchoMode::quarter:
                return beat;
            case EchoMode::off:
            case EchoMode::time:
            case EchoMode::opposite:
                break;
        }
        return snapshot.echoTimeMs * 0.001f;
    }

    void processEcho (juce::AudioBuffer<float>& buffer, int channels, int offset, int count, const ParameterSnapshot& snapshot)
    {
        const int size = (int) echoBuffer[0].size();
        const float delay = juce::jlimit (1.0f, (float) size - 4.0f, echoSeconds (snapshot) * (float) sampleRate);
        const float feedback = juce::jlimit (0.0f, 0.8f, snapshot.echoFeedback);
        const float returnGain = dbToGain (snapshot.echoReturnDb);
        const float hpCoeff = onePoleCoeff (sampleRate, juce::jlimit (20.0f, 4000.0f, snapshot.echoHpHz));
        const float lpCoeff = onePoleCoeff (sampleRate, juce::jlimit (800.0f, 18000.0f, snapshot.echoLpHz));
        const bool opposite = snapshot.echoMode == (int) EchoMode::opposite;
        const bool multi = snapshot.echoMode == (int) EchoMode::multi;
        constexpr float heads[3] { 1.0f, 0.7f, 0.45f };
        constexpr float headSum = heads[0] + heads[1] + heads[2];

        for (int index = 0; index < count; ++index)
        {
            float filtered[2];
            for (int channel = 0; channel < 2; ++channel)
            {
                float tap = readDelay (echoBuffer[(size_t) channel], echoWrite, delay);
                if (multi)
                {
                    tap = heads[0] * tap;
                    tap += heads[1] * readDelay (echoBuffer[(size_t) channel], echoWrite, juce::jmin ((float) size - 4.0f, delay * 2.0f));
                    tap += heads[2] * readDelay (echoBuffer[(size_t) channel], echoWrite, juce::jmin ((float) size - 4.0f, delay * 3.0f));
                    tap /= headSum;
                }
                echoHp[(size_t) channel] += (tap - echoHp[(size_t) channel]) * hpCoeff;
                const float highPassed = tap - echoHp[(size_t) channel];
                echoLp[(size_t) channel] += (highPassed - echoLp[(size_t) channel]) * lpCoeff;
                filtered[(size_t) channel] = softClip (echoLp[(size_t) channel], snapshot.echoDriveDb);
            }

            for (int channel = 0; channel < 2; ++channel)
            {
                const float source = send[(size_t) channel][(size_t) index];
                const float recirculated = opposite ? 0.0f : filtered[(size_t) channel] * feedback;
                echoBuffer[(size_t) channel][(size_t) echoWrite] = source + recirculated;
            }

            if (channels > 0)
            {
                const float wetSample = opposite ? filtered[1] : filtered[0];
                buffer.addSample (0, offset + index, wetSample * returnGain);
            }
            if (channels > 1)
            {
                const float wetSample = opposite ? filtered[0] : filtered[1];
                buffer.addSample (1, offset + index, wetSample * returnGain);
            }
            echoWrite = (echoWrite + 1) % size;
        }
    }

    void processSpace (juce::AudioBuffer<float>& buffer, int channels, int offset, int count, const ParameterSnapshot& snapshot)
    {
        juce::Reverb::Parameters parameters;
        const float decay = juce::jlimit (0.1f, 3.0f, snapshot.spaceDecaySec);
        parameters.roomSize = juce::jlimit (0.05f, 0.95f, decay / 1.15f);
        parameters.damping = snapshot.spaceType == (int) SpaceType::plate ? 0.28f : 0.62f;
        parameters.wetLevel = 1.0f;
        parameters.dryLevel = 0.0f;
        parameters.width = snapshot.spaceType == (int) SpaceType::spring ? 0.25f : 1.0f;
        parameters.freezeMode = 0.0f;
        reverb.setParameters (parameters);

        const int preSamples = juce::jlimit (0, (int) predelay[0].size() - 2,
                                              (int) std::round (snapshot.spacePredelayMs * 0.001 * sampleRate));
        const int preSize = (int) predelay[0].size();
        const float returnGain = dbToGain (snapshot.spaceReturnDb);
        const float hpCoeff = onePoleCoeff (sampleRate, juce::jlimit (20.0f, 4000.0f, snapshot.spaceHpHz));
        const float lpCoeff = onePoleCoeff (sampleRate, juce::jlimit (800.0f, 18000.0f, snapshot.spaceLpHz));
        const bool gate = snapshot.spaceType == (int) SpaceType::gated || snapshot.spaceGateMs > 1.0f;
        const int gateSamples = (int) std::round (juce::jmax (0.0f, snapshot.spaceGateMs) * 0.001f * sampleRate);
        const bool spring = snapshot.spaceType == (int) SpaceType::spring;

        for (int index = 0; index < count; ++index)
        {
            for (int channel = 0; channel < 2; ++channel)
                predelay[(size_t) channel][(size_t) preWrite] = send[(size_t) channel][(size_t) index];
            const int read = (preWrite - preSamples + preSize) % preSize;
            wet[0][(size_t) index] = predelay[0][(size_t) read];
            wet[1][(size_t) index] = predelay[1][(size_t) read];
            preWrite = (preWrite + 1) % preSize;
        }

        if (channels > 1)
            reverb.processStereo (wet[0].data(), wet[1].data(), count);
        else
            reverb.processMono (wet[0].data(), count);

        for (int index = 0; index < count; ++index)
        {
            const float source = 0.5f * (std::abs (send[0][(size_t) index]) + std::abs (send[1][(size_t) index]));
            if (gate)
            {
                if (source > 0.02f)
                {
                    gateHold = gateSamples;
                    gateGain = 1.0f;
                }
                else if (gateHold > 0)
                {
                    --gateHold;
                    gateGain = 1.0f;
                }
                else
                    gateGain += (0.0f - gateGain) * 0.25f;
            }
            else
                gateGain = 1.0f;

            float springGain = 1.0f;
            if (spring)
            {
                springPhase += juce::MathConstants<double>::twoPi * 3.0 / sampleRate;
                springGain = 1.0f + 0.06f * std::sin ((float) springPhase);
            }

            for (int channel = 0; channel < channels; ++channel)
            {
                float sample = wet[(size_t) channel][(size_t) index] * springGain * gateGain;
                spaceHp[(size_t) channel] += (sample - spaceHp[(size_t) channel]) * hpCoeff;
                const float highPassed = sample - spaceHp[(size_t) channel];
                spaceLp[(size_t) channel] += (highPassed - spaceLp[(size_t) channel]) * lpCoeff;
                buffer.addSample (channel, offset + index, spaceLp[(size_t) channel] * returnGain);
            }
        }
    }

    double sampleRate = 48000.0;
    std::vector<float> echoBuffer[2];
    std::vector<float> wowBuffer[2];
    std::vector<float> chorusBuffer[2];
    std::vector<float> predelay[2];
    std::vector<float> send[2];
    std::vector<float> wet[2];
    int echoWrite = 0;
    int wowWrite = 0;
    int chorusWrite = 0;
    int preWrite = 0;
    float bedState[2] {};
    float hissState[2] {};
    float echoHp[2] {};
    float echoLp[2] {};
    float spaceHp[2] {};
    float spaceLp[2] {};
    double wowPhase = 0.0;
    double flutterPhase = 0.0;
    double chorusPhase = 0.0;
    double unusedPhase = 0.0;
    double tremoloPhase = 0.0;
    double springPhase = 0.0;
    double tickCountdown = 0.0;
    int dropoutSamples = 0;
    float dropoutGain = 1.0f;
    int gateHold = 0;
    float gateGain = 1.0f;
    juce::Reverb reverb;
    juce::Random random;
};

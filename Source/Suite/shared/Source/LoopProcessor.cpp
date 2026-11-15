#include "boombap/LoopProcessor.h"
#include "boombap/Util.h"

#include <algorithm>
#include <cmath>

namespace boombap
{

namespace
{

juce::AudioProcessorValueTreeState::ParameterLayout loopLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (boolParam ("bypass", "Bypass", false));
    layout.add (choiceParam ("mode", "Mode",
                              { "Chop Eighths", "Chop Sixteenths", "Swing", "Late Backbeat",
                                "Fading Repeats", "Reverse", "Half Speed", "Stop" },
                              0));
    layout.add (choiceParam ("length", "Length", { "1/4", "1/2", "1 Bar", "2 Bars" }, 2));
    layout.add (choiceParam ("division", "Division", { "1/8", "1/16", "1/8T" }, 0));
    layout.add (percentParam ("swing", "Swing", 0.5f));
    layout.add (floatParam ("late", "Late", 0.f, 80.f, 0.f, 1.f, "ms", 0));
    layout.add (floatParam ("fade", "Fade", 0.05f, 2.f, 0.4f, 0.5f, "s", 2));
    layout.add (floatParam ("stop", "Stop Time", 0.2f, 2.f, 0.8f, 0.5f, "s", 2));
    layout.add (floatParam ("input", "Input", -24.f, 24.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("mix", "Mix", 1.f));
    layout.add (floatParam ("output", "Output", -12.f, 12.f, 0.f, 1.f, "dB"));
    layout.add (boolParam ("engage", "Engage", true));
    return layout;
}

std::vector<FactoryPreset> loopPresets()
{
    auto add = [] (const char* name, std::initializer_list<std::pair<const char*, float>> values)
    {
        return preset (name, values);
    };

    const float straight = 0.5f;
    return {
        add ("Chop Eighths", { { "mode", 0.f }, { "length", 2.f }, { "division", 0.f }, { "swing", straight }, { "late", 0.f }, { "fade", 0.4f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Chop Sixteenths", { { "mode", 1.f }, { "length", 2.f }, { "division", 1.f }, { "swing", straight }, { "late", 0.f }, { "fade", 0.3f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Swing", { { "mode", 2.f }, { "length", 2.f }, { "division", 0.f }, { "swing", 0.72f }, { "late", 0.f }, { "fade", 0.4f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Late Backbeat", { { "mode", 3.f }, { "length", 2.f }, { "division", 0.f }, { "swing", straight }, { "late", 35.f }, { "fade", 0.4f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Fading Repeats", { { "mode", 4.f }, { "length", 1.f }, { "division", 0.f }, { "swing", straight }, { "late", 0.f }, { "fade", 0.35f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Reverse Bar", { { "mode", 5.f }, { "length", 2.f }, { "division", 0.f }, { "swing", straight }, { "late", 0.f }, { "fade", 0.4f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Half Speed", { { "mode", 6.f }, { "length", 2.f }, { "division", 0.f }, { "swing", straight }, { "late", 0.f }, { "fade", 0.4f }, { "stop", 0.8f }, { "mix", 1.f }, { "engage", 1.f } }),
        add ("Turntable Stop", { { "mode", 7.f }, { "length", 2.f }, { "division", 0.f }, { "swing", straight }, { "late", 0.f }, { "fade", 0.4f }, { "stop", 0.9f }, { "mix", 1.f }, { "engage", 1.f } }),
    };
}

double divisionBeats (int divisionIndex) noexcept
{
    if (divisionIndex == 1)
        return 0.25;
    if (divisionIndex == 2)
        return 1.0 / 3.0;
    return 0.5;
}

} // namespace

int LoopProcessor::windowSamples (int lengthIndex, double sampleRate, double bpm)
{
    double beats = 4.0;
    switch (lengthIndex)
    {
        case 0: beats = 1.0; break;
        case 1: beats = 2.0; break;
        case 2: beats = 4.0; break;
        default: beats = 8.0; break;
    }

    const double seconds = beats * 60.0 / std::max (1.0, bpm);
    const int cap = std::max (64, (int) std::floor (sampleRate * 8.0));
    return std::max (32, std::min ((int) std::llround (seconds * sampleRate), cap - 8));
}

LoopProcessor::LoopProcessor()
    : BoomBapProcessor ("BoomBap Loop & Performance", stereoBuses (false), loopLayout(), loopPresets())
{
    mode = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("mode"));
    length = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("length"));
    division = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("division"));
    engage = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("engage"));
    swing = rawOf ("swing");
    late = rawOf ("late");
    fade = rawOf ("fade");
    stop = rawOf ("stop");
    mix = rawOf ("mix");
    output = rawOf ("output");
}

void LoopProcessor::prepareDsp (double sampleRate, int)
{
    capacity = std::max (64, (int) std::ceil (sampleRate * 8.0));
    capL.assign ((size_t) capacity, 0.f);
    capR.assign ((size_t) capacity, 0.f);
    writeIndex = 0;
}

void LoopProcessor::resetDsp()
{
    std::fill (capL.begin(), capL.end(), 0.f);
    std::fill (capR.begin(), capR.end(), 0.f);
    writeIndex = 0;
    readPos = 0.0;
    reversePos = 0.0;
    stopPos = 0.0;
    stopRate = 1.0;
    fadeFrom = 0.0;
    reverseLeft = 0;
    fadeLeft = 0;
    swingWait = 0;
    currentDiv = -999999;
    sliceStart = 0;
    sliceCursor = 0;
    lastMode = -1;
    repeatGain = 1.f;
    reverseArmed = false;
    stopArmed = false;
    sliceArmed = false;
}

int LoopProcessor::latencyForCurrentSettings() const
{
    if (engage == nullptr || mode == nullptr || length == nullptr || ! engage->get())
        return 0;

    const int modeIndex = mode->getIndex();
    if (modeIndex != 5 && modeIndex != 6)
        return 0;

    const double bpm = getTransportBpm() > 1.0 ? getTransportBpm() : 90.0;
    return windowSamples (length->getIndex(), processSampleRate, bpm);
}

void LoopProcessor::push (float left, float right) noexcept
{
    capL[(size_t) writeIndex] = left;
    capR[(size_t) writeIndex] = right;
    ++writeIndex;
    if (writeIndex >= capacity)
        writeIndex = 0;
}

void LoopProcessor::readAt (double position, float& left, float& right) const noexcept
{
    if (capacity <= 1)
    {
        left = right = 0.f;
        return;
    }

    double wrapped = std::fmod (position, (double) capacity);
    if (wrapped < 0.0)
        wrapped += capacity;

    const int i0 = std::min (capacity - 1, (int) wrapped);
    const float frac = (float) (wrapped - std::floor (wrapped));
    const int i1 = i0 + 1 >= capacity ? 0 : i0 + 1;
    left = capL[(size_t) i0] * (1.f - frac) + capL[(size_t) i1] * frac;
    right = capR[(size_t) i0] * (1.f - frac) + capR[(size_t) i1] * frac;
}

void LoopProcessor::startSlice (int divisionIndex, int divisionLength, int fadeSamples)
{
    fadeFrom = (double) sliceStart + sliceCursor;
    fadeLeft = fadeSamples;
    fadeLen = std::max (1, fadeSamples);
    sliceStart = writeIndex - divisionLength;
    sliceLen = std::max (1, divisionLength);
    sliceCursor = 0;
    currentDiv = divisionIndex;
    sliceArmed = true;
}

void LoopProcessor::processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples)
{
    juce::ignoreUnused (block);

    if (capacity <= 1 || mode == nullptr || engage == nullptr)
        return;

    const int modeIndex = mode->getIndex();
    int divisionIndex = division != nullptr ? division->getIndex() : 0;
    if (modeIndex == 0)
        divisionIndex = 0;
    else if (modeIndex == 1)
        divisionIndex = 1;

    if (modeIndex != lastMode)
    {
        lastMode = modeIndex;
        stopArmed = false;
        reverseArmed = false;
        sliceArmed = false;
        readPos = 0.0;
        repeatGain = 1.f;
        fadeLeft = 0;
        swingWait = 0;
        currentDiv = -999999;
    }

    const bool engaged = engage->get();
    const double bpm = std::max (1.0, getTransportBpm());
    const double beats = divisionBeats (divisionIndex);
    const int divisionLength = std::max (32, (int) std::llround (beats * 60.0 / bpm * processSampleRate));
    const int window = windowSamples (length != nullptr ? length->getIndex() : 2, processSampleRate, bpm);
    const int fadeSamples = std::max (8, (int) std::llround (0.005 * processSampleRate));
    const float swingAmount = swing->load();
    const float lateMs = late->load();
    const float fadeSeconds = std::max (0.05f, fade->load());
    const float stopSeconds = std::max (0.05f, stop->load());
    const float mixAmount = clampf (mix->load(), 0.f, 1.f);
    const float outGain = dbToGain (output->load());
    const float repeatDecay = std::exp (-(divisionLength / (float) processSampleRate) / fadeSeconds);
    const int swingSamples = (int) (std::max (0.f, (swingAmount - 0.5f) * 2.f) * (float) divisionLength * 0.45f);

    auto* left = main.getWritePointer (0);
    auto* right = main.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float inL = left[i];
        const float inR = right[i];
        push (inL, inR);

        if (! engaged)
        {
            left[i] = inL * outGain;
            right[i] = inR * outGain;
            continue;
        }

        float wetL = 0.f;
        float wetR = 0.f;
        const double ppq = getTransportPpq() + i * getPpqPerSample();

        if (modeIndex == 6)
        {
            readAt (readPos, wetL, wetR);
            readPos += 0.5;
            if (readPos >= capacity)
                readPos -= capacity;
        }
        else if (modeIndex == 5)
        {
            if (! reverseArmed)
            {
                reversePos = (double) writeIndex - 1.0;
                reverseLeft = window;
                reverseArmed = true;
            }

            readAt (reversePos, wetL, wetR);
            reversePos -= 1.0;
            if (--reverseLeft <= 0)
            {
                reversePos = (double) writeIndex - 1.0;
                reverseLeft = window;
            }
        }
        else if (modeIndex == 7)
        {
            if (! stopArmed)
            {
                stopPos = (double) writeIndex - 1.0;
                stopRate = 1.0;
                stopArmed = true;
            }

            if (stopRate <= 0.0008)
            {
                wetL = wetR = 0.f;
            }
            else
            {
                readAt (stopPos, wetL, wetR);
                stopPos += stopRate;
                stopRate = std::max (0.0, stopRate - 1.0 / (stopSeconds * processSampleRate));
            }
        }
        else if (modeIndex == 3)
        {
            double beat = std::fmod (ppq, 4.0);
            if (beat < 0.0)
                beat += 4.0;
            const int beatIndex = (int) beat;
            int delaySamples = 48;
            if (beatIndex == 1 || beatIndex == 3)
                delaySamples += (int) std::llround (lateMs * 0.001 * processSampleRate);
            readAt ((double) writeIndex - delaySamples, wetL, wetR);
        }
        else if (modeIndex == 4)
        {
            const bool bufferWrapped = writeIndex < divisionLength && sliceCursor > 0;
            const bool haveSlice = writeIndex >= divisionLength || bufferWrapped;

            if (! sliceArmed)
            {
                if (! haveSlice)
                {
                    wetL = inL;
                    wetR = inR;
                    left[i] = wetL;
                    right[i] = wetR;
                    continue;
                }

                sliceStart = writeIndex - divisionLength;
                sliceLen = divisionLength;
                sliceCursor = 0;
                repeatGain = 1.f;
                sliceArmed = true;
            }

            float sampleL = 0.f, sampleR = 0.f;
            readAt ((double) sliceStart + sliceCursor, sampleL, sampleR);
            wetL = sampleL * repeatGain;
            wetR = sampleR * repeatGain;
            ++sliceCursor;
            if (sliceCursor >= sliceLen)
            {
                sliceCursor = 0;
                repeatGain *= repeatDecay;
            }
        }
        else
        {
            const int divNow = (int) std::floor (ppq / beats);
            const bool odd = (divNow & 1) != 0;

            if (divNow != currentDiv)
            {
                if (modeIndex == 2 && odd && swingSamples > 0)
                {
                    pendingDiv = divNow;
                    swingWait = swingSamples;
                    currentDiv = divNow;
                }
                else
                {
                    startSlice (divNow, divisionLength, fadeSamples);
                    if (modeIndex != 4)
                        repeatGain = 1.f;
                }
            }

            if (swingWait > 0 && --swingWait == 0)
                startSlice (pendingDiv, divisionLength, fadeSamples);

            float nowL = 0.f, nowR = 0.f;
            readAt ((double) sliceStart + sliceCursor, nowL, nowR);

            if (fadeLeft > 0)
            {
                float oldL = 0.f, oldR = 0.f;
                readAt (fadeFrom, oldL, oldR);
                const float t = (float) fadeLeft / (float) std::max (1, fadeLen);
                const float oldWeight = std::sin (t * pi * 0.5f);
                const float newWeight = std::cos (t * pi * 0.5f);
                nowL = oldL * oldWeight + nowL * newWeight;
                nowR = oldR * oldWeight + nowR * newWeight;
                fadeFrom += 1.0;
                --fadeLeft;
            }

            wetL = nowL;
            wetR = nowR;
            ++sliceCursor;
            if (sliceCursor >= std::max (1, sliceLen))
                sliceCursor = 0;
        }

        left[i] = (inL * (1.f - mixAmount) + wetL * mixAmount) * outGain;
        right[i] = (inR * (1.f - mixAmount) + wetR * mixAmount) * outGain;
    }
}

} // namespace boombap

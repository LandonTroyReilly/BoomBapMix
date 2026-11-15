#pragma once

#include "BoomBapProcessor.h"
#include "Biquad.h"
#include "DelayLine.h"

#include <juce_dsp/juce_dsp.h>

#include <atomic>

namespace boombap
{

class EchoProcessor : public BoomBapProcessor
{
public:
    EchoProcessor();

    void prepareDsp (double sampleRate, int maxBlock) override;
    void resetDsp() override;
    void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) override;
    double tailSeconds() const override { return 3.5; }

private:
    float delaySamplesFor (int type, float time) const;
    void updateReverb (int type, float time, float tone, float width);

    DelayLine delayL, delayR, spring;
    OnePole dampL, dampR;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> reverbBuffer;
    juce::SmoothedValue<float> mixS;

    float currentDelay = 1000.f;
    float throwEnv = 0.f;
    float throwCoef = 0.f;
    float tapePhase = 0.f;
    float springPhase = 0.f;
    bool throwWasDown = false;

    juce::AudioParameterChoice* type = nullptr;
    std::atomic<float>* time = nullptr;
    std::atomic<float>* feedback = nullptr;
    std::atomic<float>* tone = nullptr;
    std::atomic<float>* width = nullptr;
    std::atomic<float>* mix = nullptr;
    std::atomic<float>* output = nullptr;
    juce::AudioParameterBool* throwButton = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoProcessor)
};

} // namespace boombap

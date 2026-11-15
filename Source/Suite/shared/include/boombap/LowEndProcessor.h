#pragma once

#include "BoomBapProcessor.h"
#include "Biquad.h"
#include "Dynamics.h"

#include <atomic>

namespace boombap
{

class LowEndProcessor : public BoomBapProcessor
{
public:
    LowEndProcessor();

    void prepareDsp (double sampleRate, int maxBlock) override;
    void resetDsp() override;
    void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) override;
    double tailSeconds() const override { return 0.15; }

private:
    StereoLowPass24 lowPass;
    EnvelopeFollower sideEnv;
    juce::SmoothedValue<float> bassS, sampleS, outS;

    std::atomic<float>* cutoff = nullptr;
    std::atomic<float>* bass = nullptr;
    std::atomic<float>* sample = nullptr;
    std::atomic<float>* harmonics = nullptr;
    std::atomic<float>* duck = nullptr;
    std::atomic<float>* release = nullptr;
    std::atomic<float>* mix = nullptr;
    std::atomic<float>* output = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowEndProcessor)
};

} // namespace boombap

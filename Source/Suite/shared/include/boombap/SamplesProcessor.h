#pragma once

#include "BoomBapProcessor.h"
#include "Biquad.h"
#include "Dynamics.h"

#include <atomic>

namespace boombap
{

class SamplesProcessor : public BoomBapProcessor
{
public:
    SamplesProcessor();

    void prepareDsp (double sampleRate, int maxBlock) override;
    void resetDsp() override;
    void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) override;
    double tailSeconds() const override { return 0.12; }

private:
    StereoBiquad hpf, warmthShelf, darkShelf, chopBell, pocketBell;
    EnvelopeFollower sideEnv;
    juce::SmoothedValue<float> mixS, outS;

    std::atomic<float>* mud = nullptr;
    std::atomic<float>* warmth = nullptr;
    std::atomic<float>* dark = nullptr;
    std::atomic<float>* chop = nullptr;
    std::atomic<float>* pocket = nullptr;
    std::atomic<float>* duck = nullptr;
    std::atomic<float>* mix = nullptr;
    std::atomic<float>* output = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplesProcessor)
};

} // namespace boombap

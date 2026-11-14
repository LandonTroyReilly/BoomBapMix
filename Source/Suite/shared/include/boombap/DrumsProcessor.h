#pragma once

#include "BoomBapProcessor.h"
#include "Biquad.h"
#include "Dynamics.h"

#include <atomic>

namespace boombap
{

class DrumsProcessor : public BoomBapProcessor
{
public:
    DrumsProcessor();

    void prepareDsp (double sampleRate, int maxBlock) override;
    void resetDsp() override;
    void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) override;
    double tailSeconds() const override { return 0.2; }

private:
    StereoBiquad hpf, bodyShelf, snareBell, airShelf;
    TransientShaper transL, transR;
    Compressor comp;
    juce::SmoothedValue<float> mixS, outS;

    std::atomic<float>* focus = nullptr;
    std::atomic<float>* body = nullptr;
    std::atomic<float>* snare = nullptr;
    std::atomic<float>* air = nullptr;
    std::atomic<float>* snap = nullptr;
    std::atomic<float>* squeeze = nullptr;
    std::atomic<float>* punch = nullptr;
    std::atomic<float>* mix = nullptr;
    std::atomic<float>* output = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumsProcessor)
};

} // namespace boombap

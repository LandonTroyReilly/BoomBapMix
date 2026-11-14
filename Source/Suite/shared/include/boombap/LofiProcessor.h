#pragma once

#include "BoomBapProcessor.h"
#include "Biquad.h"
#include "Texture.h"

#include <atomic>

namespace boombap
{

class LofiProcessor : public BoomBapProcessor
{
public:
    LofiProcessor();

    void prepareDsp (double sampleRate, int maxBlock) override;
    void resetDsp() override;
    void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) override;
    double tailSeconds() const override { return 0.05; }

private:
    Crusher crusher;
    WowFlutter wowFlutter;
    TextureNoise texture;
    StereoBiquad tone;
    juce::SmoothedValue<float> mixS, outS;

    std::atomic<float>* rate = nullptr;
    std::atomic<float>* bits = nullptr;
    std::atomic<float>* cassette = nullptr;
    std::atomic<float>* toneAmount = nullptr;
    std::atomic<float>* wow = nullptr;
    std::atomic<float>* flutter = nullptr;
    std::atomic<float>* dust = nullptr;
    std::atomic<float>* hiss = nullptr;
    std::atomic<float>* dropout = nullptr;
    std::atomic<float>* mix = nullptr;
    std::atomic<float>* output = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LofiProcessor)
};

} // namespace boombap

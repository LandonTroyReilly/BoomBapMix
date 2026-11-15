#pragma once

#include "BoomBapProcessor.h"

#include <atomic>
#include <vector>

namespace boombap
{

class LoopProcessor : public BoomBapProcessor
{
public:
    LoopProcessor();

    void prepareDsp (double sampleRate, int maxBlock) override;
    void resetDsp() override;
    void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) override;
    int latencyForCurrentSettings() const override;

    static int windowSamples (int lengthIndex, double sampleRate, double bpm);

private:
    void push (float left, float right) noexcept;
    void readAt (double position, float& left, float& right) const noexcept;
    void startSlice (int divisionIndex, int divisionLength, int fadeSamples);

    std::vector<float> capL, capR;
    int capacity = 0;
    int writeIndex = 0;

    double readPos = 0.0;
    double reversePos = 0.0;
    double stopPos = 0.0;
    double stopRate = 1.0;
    double fadeFrom = 0.0;

    int reverseLeft = 0;
    int fadeLeft = 0;
    int fadeLen = 1;
    int swingWait = 0;
    int pendingDiv = 0;
    int currentDiv = -999999;
    int sliceStart = 0;
    int sliceCursor = 0;
    int sliceLen = 32;
    int lastMode = -1;

    float repeatGain = 1.f;
    bool reverseArmed = false;
    bool stopArmed = false;
    bool sliceArmed = false;

    juce::AudioParameterChoice* mode = nullptr;
    juce::AudioParameterChoice* length = nullptr;
    juce::AudioParameterChoice* division = nullptr;
    juce::AudioParameterBool* engage = nullptr;
    std::atomic<float>* swing = nullptr;
    std::atomic<float>* late = nullptr;
    std::atomic<float>* fade = nullptr;
    std::atomic<float>* stop = nullptr;
    std::atomic<float>* mix = nullptr;
    std::atomic<float>* output = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoopProcessor)
};

} // namespace boombap

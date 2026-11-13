#pragma once

#include "Engine/Stages.h"
#include "Parameters/ParameterLayout.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>

class BoomBapHarmonicsAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapHarmonicsAudioProcessor();
    ~BoomBapHarmonicsAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Harmonics"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    void toggleAB();
    void moveSlot (int position, int delta);
    void copyOrder (int* positions) const;
    void captureCompare();
    void commitCompare();
    float raw (const char* id) const;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> subTab { 0 };
    std::atomic<int> diskReads { 0 };
    std::atomic<int> loadWarning { 0 };
    std::atomic<float> compareTrim { 0.f };

    struct Meters
    {
        std::atomic<float> inPeak { 0.f }, outPeak { 0.f }, inRms { 0.f }, outRms { 0.f };
        std::atomic<float> slotIn[6] {};
        std::atomic<float> slotOut[6] {};
        std::atomic<float> slotEven[6] {};
    };

    Meters meters;

private:
    struct Impl;
    struct Bound
    {
        std::atomic<float>* type = nullptr;
        std::atomic<float>* variant = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* trim = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::atomic<float>* context = nullptr;
        std::atomic<float>* bass = nullptr;
        std::atomic<float>* hz = nullptr;
        std::atomic<float>* top = nullptr;
        std::atomic<float>* focus = nullptr;
        std::atomic<float>* stereo = nullptr;
    };

    void bindAll();
    void updateQuality();
    void writeProperties (juce::ValueTree& state) const;
    void applyOrderProperty (const juce::String& text);
    uint32_t packOrder (const int* positions) const noexcept;
    bbh::SlotRead readSlot (int index) const;

    std::unique_ptr<Impl> impl;
    Bound bound[6];
    std::atomic<float>* inP = nullptr;
    std::atomic<float>* outP = nullptr;
    std::atomic<float>* qualityP = nullptr;
    std::atomic<uint32_t> packedOrder { 0 };
    juce::ValueTree scenes[2];
    int scene = 0;
    int program = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapHarmonicsAudioProcessor)
};

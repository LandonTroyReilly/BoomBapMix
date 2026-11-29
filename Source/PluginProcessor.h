#pragma once

#include "Core/ProcessContext.h"
#include "Modes/Bass/BassProcessor.h"
#include "Modes/Drum/DrumProcessor.h"
#include "Modes/Sample/SampleProcessor.h"
#include "DSP/Utilities/Modulation.h"
#include "Parameters/ParameterLayout.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <unordered_map>
#include <vector>

class BoomBapMixAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapMixAudioProcessor();
    ~BoomBapMixAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "BoomBap Mix"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

    struct Meters
    {
        std::atomic<float> inL { 0 }, inR { 0 }, outL { 0 }, outR { 0 };
        std::atomic<float> gr { 0 }, flux { 0 }, low { 0 }, mid { 0 }, high { 0 };
        std::atomic<float> reverb { 0 }, delay { 0 }, cpu { 0 };
        std::atomic<int> sidechain { 0 }, mode { 0 };
    };

    Meters meters;
    std::atomic<int> subTab[3] { { 0 }, { 0 }, { 0 } };
    std::atomic<int> editorWidth { 1320 }, editorHeight { 840 };
    std::atomic<bool> dirty { false };

    void applyFactoryPreset (int index);
    void toggleAB();
    int getSelectedPreset (int mode) const;
    juce::String getPresetDescription() const;
    float value (const char* id, float fallback = 0.f) const noexcept;

private:
    std::atomic<float>* bind (const char* id);
    float raw (std::atomic<float>* p, float fallback = 0.f) const noexcept;
    int asInt (std::atomic<float>* p, int fallback = 0) const noexcept;
    bool asBool (std::atomic<float>* p) const noexcept;

    bbm::DrumSettings makeDrum (int os) const;
    bbm::SampleSettings makeSample (int os) const;
    bbm::BassSettings makeBass (int os) const;
    void captureSlot (int mode, int slot);
    void restoreSlot (int mode, int slot);
    juce::ValueTree captureModeTree (int mode) const;
    void restoreModeTree (int mode, const juce::ValueTree& tree);

    bbm::DrumProcessor drum;
    bbm::SampleProcessor sample;
    bbm::BassProcessor bass;
    bbm::StereoDelayLine dryDelay;
    juce::SmoothedValue<float> bypassGain, mixGain, outGain, matchGain;
    juce::AudioBuffer<float> fadeA, fadeB;
    double currentSampleRate = 48000.0;
    int maxBlock = 4096;
    int reportedLatency = 0;
    int currentProgram = 0;
    int selectedPreset[3] { 0, -1, -1 };
    int abSlot[3] { 0, 0, 0 };
    juce::ValueTree abState[3][2];
    std::atomic<bool> applying { false };
    float matchRms = 1.f;

    std::unordered_map<const char*, std::atomic<float>*> bound;
    int fadeFrom = 0;
    int fadeTo = 0;
    int fadeLeft = 0;
    int fadeTotal = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapMixAudioProcessor)
};

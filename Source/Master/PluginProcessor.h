#pragma once

#include "Parameters/ParameterLayout.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>
#include <unordered_map>

class BoomBapMasterAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapMasterAudioProcessor();
    ~BoomBapMasterAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Master"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    void toggleAB();
    float value (const char* id, float fallback = 0.f) const noexcept;
    float sixteenthMs() const noexcept;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> subTab { 0 };

    struct Meters
    {
        std::atomic<float> inPeak { 0 }, outPeak { 0 }, samplePeak { 0 }, truePeak { 0 };
        std::atomic<float> glueGr { 0 }, dynGr { 0 }, mbGr { 0 }, limGr { 0 }, guardGr { 0 }, clipGr { 0 };
        std::atomic<float> correlation { 1 }, lufsM { -70 }, lufsS { -70 }, lufsI { -70 }, bpm { 90 };
        std::atomic<float> spectrum[6] {};
    };

    Meters meters;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    std::unordered_map<const char*, std::atomic<float>*> bound;
    juce::ValueTree slots[2];
    int ab = 0;
    int program = 0;

    std::atomic<float>* bind (const char* id);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapMasterAudioProcessor)
};

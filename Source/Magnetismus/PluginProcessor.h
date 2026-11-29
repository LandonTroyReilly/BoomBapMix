#pragma once

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

class BoomBapMagnetismusAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapMagnetismusAudioProcessor();
    ~BoomBapMagnetismusAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "BoomBap Magnetismus"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    int getFactoryPresetCount() const noexcept { return 6; }
    int getFactoryPresetIndex() const noexcept { return program; }
    void loadFactoryPreset (int index);
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::atomic<float> reductionDb { 0.f };
    std::atomic<float> workDb { -60.f };
    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    void setRaw (const char* id, float raw);

    double sr = 48000.0;
    int program = 0;
    float detector = 0.f;
    float reduction = 0.f;
    float memory = 0.f;
    float tail = 0.f;
    float workPeak = 0.f;
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapMagnetismusAudioProcessor)
};

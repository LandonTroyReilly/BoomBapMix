#pragma once

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

class BoomBapDrumPunchAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapDrumPunchAudioProcessor();
    ~BoomBapDrumPunchAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Drum Punch"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 8; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gainDb { 0.f };

private:
    void setRaw (const char* id, float raw);
    int program = 0;
    double sr = 48000.0;
    float fast = 0.f;
    float slow = 0.f;
    float body = 0.f;
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapDrumPunchAudioProcessor)
};

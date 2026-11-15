#pragma once

#include "../Common/LevelMatch.h"
#include "dsp/FactoryPresets.h"
#include "dsp/LabChain.h"

#include <juce_audio_processors/juce_audio_processors.h>

class BoomBapLabAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapLabAudioProcessor();
    ~BoomBapLabAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Boom Bap Lab"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyRole (InputRole role);
    void learnThreshold();
    bool isSidechainActive() const noexcept { return sidechainActive.load(); }
    int getUiZoomPercent() const noexcept { return uiZoomPercent; }
    void setUiZoomPercent (int percent) noexcept { uiZoomPercent = juce::jlimit (50, 100, percent); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<float> outputPeakLinear { 0.0f };

private:
    ParameterSnapshot captureSnapshot() const;
    void applyPresetValues (const FactoryPreset& preset);
    float readRaw (const char* parameterId) const;
    int readChoice (const char* parameterId, int maxIndex) const;
    bool readFlag (const char* parameterId) const;

    LabChain chain;
    int currentProgram = 0;
    int uiZoomPercent = 75;
    bool prepared = false;
    std::atomic<float> inputPeak { 0.0f };
    std::atomic<bool> sidechainActive { false };
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapLabAudioProcessor)
};

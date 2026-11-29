#pragma once

#include "../Common/LevelMatch.h"
#include "dsp/SaturatorChain.h"

#include <juce_audio_processors/juce_audio_processors.h>

class SoundSaturatorAudioProcessor : public juce::AudioProcessor
{
public:
    SoundSaturatorAudioProcessor();
    ~SoundSaturatorAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BoomBap Sound Saturator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // One host program. Factory presets stay in the plugin, so a project reload
    // cannot write a factory preset back over the saved knobs.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}
    int getFactoryPresetIndex() const noexcept { return currentProgram; }
    void loadFactoryPreset (int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    OversamplingLatencies getOversamplingLatencies() const noexcept { return chain.latencies(); }
    int getUiZoomPercent() const noexcept { return uiZoomPercent; }
    void setUiZoomPercent (int percent) noexcept;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<float> outputPeakLinear { 0.0f };

private:
    ParameterSnapshot captureSnapshot() const;
    void applyPreset (int index);
    float readRaw (const char* parameterId) const;
    int readChoice (const char* parameterId, int maxIndex) const;
    bool readFlag (const char* parameterId) const;

    SaturatorChain chain;
    int currentProgram = 0;
    int uiZoomPercent = 75;
    int preparedBlockSize = 512;
    bool prepared = false;
    bool stateRestored = false;
    bool appliedDefaultQuality = false;
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoundSaturatorAudioProcessor)
};

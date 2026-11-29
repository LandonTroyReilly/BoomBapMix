#pragma once

#include "dsp/TransformerEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class TransformerAudioProcessor : public juce::AudioProcessor
{
public:
    TransformerAudioProcessor();
    ~TransformerAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "BoomBap Transformer"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    int getFactoryPresetCount() const;
    int getFactoryPresetIndex() const noexcept { return program; }
    void loadFactoryPreset (int index);
    const juce::String getProgramName (int index) override;
    const juce::String getProgramDetail (int index) const;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // UI gestures honour link. Host automation writes one parameter and does not copy.
    void applyUiGesture (const juce::String& parameterId, float rawValue);
    void mirrorLinkedChannels();
    void setRaw (const juce::String& parameterId, float rawValue);

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inPeak { 0.f };
    std::atomic<float> outPeak { 0.f };

private:
    transformer::Params readParams() const;
    void updateLatency();
    void writeLinked (const juce::String& parameterId, float rawValue);

    transformer::Engine engine;
    juce::AudioBuffer<float> scratch;
    juce::dsp::Oversampling<float> studioOs { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::dsp::Oversampling<float> highOs { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    double sampleRate = 48000.0;
    int maxBlock = 512;
    int program = 0;
    bool linking = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransformerAudioProcessor)
};

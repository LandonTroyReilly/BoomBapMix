#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class BoomBapSpectrumAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 11;

    BoomBapSpectrumAudioProcessor();
    ~BoomBapSpectrumAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Master Spectrum"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Provisional range"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void captureReference();
    float bandShare (int index) const noexcept;
    float bandDiffDb (int index) const noexcept;
    bool bandRed (int index) const noexcept { return index >= 0 && index < bandCount && red[(size_t) index].load() != 0; }
    static const char* bandLabel (int index) noexcept;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    std::atomic<int> red[bandCount] {};
    float share[bandCount] {};
    float diffDb[bandCount] {};
    float reference[bandCount] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapSpectrumAudioProcessor)
};

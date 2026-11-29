#pragma once

#include "Common/LevelMatch.h"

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

    const juce::String getName() const override { return "BoomBap Master Spectrum"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    int getFactoryPresetCount() const noexcept { return 7; }
    int getFactoryPresetIndex() const noexcept { return program; }
    void loadFactoryPreset (int index);
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void captureReference();
    float bandShare (int index) const noexcept;
    float bandDiffDb (int index) const noexcept;
    bool bandRed (int index) const noexcept { return index >= 0 && index < bandCount && red[(size_t) index].load() != 0; }
    static const char* bandLabel (int index) noexcept;

    static constexpr int fftOrder = 12;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int spectrumBins = fftSize / 2;

    struct SpectrumFrame
    {
        float left[spectrumBins];
        float right[spectrumBins];
        float peak[spectrumBins];
    };

    bool copySpectrum (SpectrumFrame& dest) const noexcept;
    double spectrumSampleRate() const noexcept;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    void setRaw (const char* id, float raw);
    int program = 0;
    struct Impl;
    std::unique_ptr<Impl> impl;
    std::atomic<int> red[bandCount] {};
    float share[bandCount] {};
    float diffDb[bandCount] {};
    float reference[bandCount] {};
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapSpectrumAudioProcessor)
};

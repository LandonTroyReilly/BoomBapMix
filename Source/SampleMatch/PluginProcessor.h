#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

class BoomBapSampleMatchAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapSampleMatchAudioProcessor();
    ~BoomBapSampleMatchAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Sample Match"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Match"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    int scanFolder (const juce::File& folder);
    int entryCount() const noexcept { return (int) entries.size(); }
    juce::String entryPath (int index) const;
    float entryScore (int index) const;
    juce::String entryText (int index) const;
    bool loadPreview (int index);
    int diskReads() const noexcept { return reads.load(); }

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    struct Entry
    {
        juce::String path;
        int pitchClass = 0;
        float bpm = 90.f;
        float score = 0.f;
        int shift = 0;
    };

    double sr = 48000.0;
    std::vector<Entry> entries;
    std::vector<float> preview[2];
    std::atomic<int> previewSlot { -1 };
    double cursor = 0.0;
    std::atomic<int> reads { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapSampleMatchAudioProcessor)
};

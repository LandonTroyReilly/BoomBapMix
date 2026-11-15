#pragma once

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <cstdint>
#include <vector>

class BoomBapNoiseAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int layerCount = 4;

    BoomBapNoiseAudioProcessor();
    ~BoomBapNoiseAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Noise"; }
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

    bool loadLoop (const juce::File& file);
    int diskReads() const noexcept { return reads.load(); }

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    struct Layer
    {
        uint32_t rng = 1;
        float pink = 0.f;
        float brown = 0.f;
        float radio = 0.f;
        float rain = 0.f;
        float phase = 0.f;
    };

    void reseed();
    float layerSample (int index, int type, float mainsHz);
    void setRaw (const char* id, float raw);

    double sr = 48000.0;
    int program = 0;
    int appliedSeed = -1;
    float duckEnv = 0.f;
    int loopPos = 0;
    Layer layers[layerCount];
    std::vector<float> loop;
    std::atomic<int> reads { 0 };
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapNoiseAudioProcessor)
};

#pragma once

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <cstdint>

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

    const juce::String getName() const override { return "BoomBap Noise"; }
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
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    struct Layer
    {
        uint32_t rng = 1;
        float pink = 0.f;
        float brown = 0.f;
        float radio = 0.f;
        float phase = 0.f;
        float lpL = 0.f, lpR = 0.f, hpL = 0.f, hpR = 0.f;
        float envL = 0.f, envR = 0.f;
        float pingL = 2000.f, pingR = 2000.f;
        float phaseL = 0.f, phaseR = 0.f;
        float crackle = 0.f, pop = 0.f, popLp = 0.f;
        float flutter = 0.f;
        float brownR = 0.f;
    };

    void reseed();
    void layerSample (int index, int type, float mainsHz, float& left, float& right);
    void setRaw (const char* id, float raw);

    double sr = 48000.0;
    int program = 0;
    int appliedSeed = -1;
    float duckEnv = 0.f;
    Layer layers[layerCount];
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapNoiseAudioProcessor)
};

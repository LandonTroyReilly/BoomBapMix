#pragma once

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <vector>

class BoomBapBasslineAudioProcessor : public juce::AudioProcessor
{
public:
    struct Note
    {
        int midi = 45;
        int startTick = 0;
        int lengthTick = 220;
        int velocity = 100;
    };

    BoomBapBasslineAudioProcessor();
    ~BoomBapBasslineAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Bassline"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void analyseLoop (const float* samples, int numSamples, double sampleRate);
    void randomise();
    bool exportMidi (const juce::File& file);
    bool exportWav (const juce::File& file, double sampleRate);
    void renderAudition (juce::AudioBuffer<float>& buffer, double sampleRate) const;

    int detectedPitchClass() const noexcept { return pitchClass; }
    int getRootMidi() const noexcept { return rootMidi; }
    float getTuningCents() const noexcept { return tuningCents; }
    int noteCount() const;
    int noteMidi (int index) const;
    int noteStart (int index) const;
    int noteVelocity (int index) const;
    int diskReads() const noexcept { return reads.load(); }

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    struct Published
    {
        Note notes[64] {};
        int count = 0;
        float bpm = 90.f;
    };

    int program = 0;
    float raw (const char* id) const;
    bool flag (const char* id) const;
    int takeIndex() const;
    void setRaw (const char* id, float value);
    void rebuild();
    void publish();
    const Note* notesFor (int index, int& count) const;

    double sr = 48000.0;
    int pitchClass = 0;
    int rootMidi = 45;
    float tuningCents = 0.f;
    std::array<std::vector<Note>, 3> takes;
    Published published[2];
    std::atomic<int> publishedIndex { 0 };
    std::vector<float> capture;
    int capturePos = 0;
    int playingNote = -1;
    int noteAge = 0;
    float oscPhase = 0.f;
    float lowpass = 0.f;
    boom::LevelMatch levelMatch;
    std::atomic<int> reads { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapBasslineAudioProcessor)
};

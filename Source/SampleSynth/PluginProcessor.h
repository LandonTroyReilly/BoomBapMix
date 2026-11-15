#pragma once

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

class BoomBapSampleSynthAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapSampleSynthAudioProcessor();
    ~BoomBapSampleSynthAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Sample Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void analyseOneShot (const float* samples, int numSamples, double sampleRate);
    int transcribe (const float* samples, int numSamples, double sampleRate, int& midiNote) const;
    void renderFit (juce::AudioBuffer<float>& buffer, int midiNote, double sampleRate) const;
    bool exportMidi (const juce::File& file) const;
    bool exportWav (const juce::File& file, double sampleRate);
    float getRootHz() const noexcept { return rootHz; }

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;

private:
    void setRaw (const char* id, float raw);
    int program = 0;
    double sr = 48000.0;
    float rootHz = 110.f;
    float partials[8] { 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
    int midiNote = 45;
    bool voiceOn = false;
    int voiceNote = 45;
    int voiceAge = 0;
    bool releasing = false;
    float phase[8] {};
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapSampleSynthAudioProcessor)
};

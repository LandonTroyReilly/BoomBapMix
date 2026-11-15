#pragma once

#include "Engine/ScratchEngine.h"
#include "Index/FolderIndex.h"
#include "Parameters/ParameterLayout.h"

#include "Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>
#include <vector>

class BoomBapScratchAudioProcessor : public juce::AudioProcessor
{
public:
    BoomBapScratchAudioProcessor();
    ~BoomBapScratchAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "Boom Bap Scratch"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void startScan (const juce::File& folder);
    void cancelScan();
    bool scanBusy() const;
    juce::String scanStatus() const;
    int diskReads() const { return index.diskReads.load(); }
    int regionCount() const { return index.regionCount(); }
    juce::String regionLabel (int index) const;
    std::vector<int> searchRegions (const juce::String& query) const;
    void labelRegion (int index, const juce::String& label);
    void loadRegionToPad (int pad, int region);
    void previewRegion (int region);

    void loadBufferToPad (int pad, const float* data, int numSamples, double sampleRate);
    void setPadLabel (int pad, const juce::String& label);
    void applyPitch (int pad);
    void setCue (int pad, int sample, bool vowel);
    void commitRecording();

    void clearHook();
    void loadFactoryHook();
    void addHookEvent (int pad, int gesture, double beat);
    int hookEventCount() const;
    juce::String hookEventText (int index) const;
    bool writeHookWav (const juce::File& file, double bpm);

    struct PadView
    {
        juce::String label;
        float detectedHz = 0.f;
        bool pitchOk = false;
        int cue = 0;
        int vowel = 0;
        int length = 0;
        std::vector<float> wave;
    };

    PadView padView (int pad) const;
    void setSelectedPad (int pad);
    int getSelectedPad() const { return selected.load(); }
    void startVoice (int pad, int gesture, float travelScale, float timeScale, float gain, bool vowel);

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> subTab { 0 };
    std::atomic<bool> recordArm { false };
    std::atomic<float> meter { 0.f };
    bbs::FolderIndex index;

private:
    struct ScanThread;
    struct Pad
    {
        std::vector<float> raw;
        std::vector<float> play;
        double rawSr = 48000.0;
        int inS = 0, outS = 0, cueS = 0, vowelS = 0;
        int playCue = 0, playVowel = 0;
        juce::String label;
        float detected = 0.f;
        bool pitchOk = false;
    };
    struct HookEvent
    {
        int pad = 0;
        int gesture = 0;
        double beat = 0.0;
        double travelSec = 0.12;
        double timeScale = 1.0;
        float gain = 1.f;
        bool vowel = false;
    };
    struct Voice
    {
        bool on = false;
        std::shared_ptr<std::vector<float>> audio;
        int cue = 0;
        bbs::GestureSpec spec;
        int time = 0;
        float fader = -1.f;
        float low = 0.f;
        float gain = 1.f;
    };

    void setRaw (const char* id, float raw);
    int program = 0;
    float param (const char* id, float fallback = 0.f) const noexcept;
    void rebuildPad (int pad);
    float sampleVoice (Voice& voice, float rampStep);
    std::vector<float> renderHook (double bpm);
    void restorePads (const juce::ValueTree& scratch);

    std::unique_ptr<ScanThread> scanner;
    Pad pads[8];
    std::vector<HookEvent> hook;
    mutable juce::SpinLock hookLock;
    Voice voices[8];
    double hostSr = 48000.0;
    double lastPpq = 0.0;
    bool havePpq = false;
    bool liveCut = false;
    float liveFader = 1.f;
    double jog = 0.0;
    std::atomic<int> selected { 0 };
    std::vector<float> rec;
    std::atomic<int> recCount { 0 };
    boom::LevelMatch levelMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapScratchAudioProcessor)
};

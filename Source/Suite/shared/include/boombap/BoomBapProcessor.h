#pragma once

#include "../../../../Common/LevelMatch.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <initializer_list>
#include <vector>

namespace boombap
{

struct FactoryPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

inline FactoryPreset preset (const char* name, std::initializer_list<std::pair<const char*, float>> values)
{
    FactoryPreset result;
    result.name = name;
    result.values.reserve (values.size());

    for (const auto& value : values)
        result.values.emplace_back (value.first, value.second);

    return result;
}

inline std::unique_ptr<juce::RangedAudioParameter> floatParam (const char* id, const char* name,
                                                               float min, float max, float def,
                                                               float skew, const char* label, int decimals = 1)
{
    using Parameter = juce::AudioProcessorValueTreeState::Parameter;
    using Attributes = juce::AudioProcessorValueTreeStateParameterAttributes;

    return std::make_unique<Parameter> (
        juce::ParameterID { id, 1 }, name,
        juce::NormalisableRange<float> { min, max, 0.f, skew }, def,
        Attributes()
            .withLabel (label)
            .withStringFromValueFunction ([decimals] (float value, int)
            {
                return juce::String (value, decimals);
            }));
}

inline std::unique_ptr<juce::RangedAudioParameter> percentParam (const char* id, const char* name, float def)
{
    using Parameter = juce::AudioProcessorValueTreeState::Parameter;
    using Attributes = juce::AudioProcessorValueTreeStateParameterAttributes;

    return std::make_unique<Parameter> (
        juce::ParameterID { id, 1 }, name,
        juce::NormalisableRange<float> { 0.f, 1.f }, def,
        Attributes()
            .withLabel ("%")
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (juce::roundToInt (value * 100.f));
            })
            .withValueFromStringFunction ([] (const juce::String& text)
            {
                return text.getFloatValue() / 100.f;
            }));
}

inline std::unique_ptr<juce::RangedAudioParameter> bipolarPercentParam (const char* id, const char* name, float def)
{
    using Parameter = juce::AudioProcessorValueTreeState::Parameter;
    using Attributes = juce::AudioProcessorValueTreeStateParameterAttributes;

    return std::make_unique<Parameter> (
        juce::ParameterID { id, 1 }, name,
        juce::NormalisableRange<float> { -1.f, 1.f }, def,
        Attributes()
            .withLabel ("%")
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (juce::roundToInt (value * 100.f));
            })
            .withValueFromStringFunction ([] (const juce::String& text)
            {
                return text.getFloatValue() / 100.f;
            }));
}

inline std::unique_ptr<juce::RangedAudioParameter> choiceParam (const char* id, const char* name,
                                                                const juce::StringArray& options, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, options, def);
}

inline std::unique_ptr<juce::RangedAudioParameter> boolParam (const char* id, const char* name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}

class BoomBapProcessor : public juce::AudioProcessor
{
public:
    BoomBapProcessor (juce::String name,
                      BusesProperties buses,
                      juce::AudioProcessorValueTreeState::ParameterLayout layout,
                      std::vector<FactoryPreset> factoryPresets);
    ~BoomBapProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return false; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return pluginName; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tailSeconds(); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void setFactoryPreset (int index, bool notifyHost);
    int getFactoryPresetIndex() const noexcept { return presetIndex.load(); }
    int getNumFactoryPresets() const noexcept { return (int) presets.size(); }
    juce::String getFactoryPresetName (int index) const;
    float getPeak() const noexcept { return peak.load(); }

    juce::AudioProcessorValueTreeState apvts;

    double getTransportBpm() const noexcept { return transportBpm; }
    double getTransportPpq() const noexcept { return transportPpq; }
    double getPpqPerSample() const noexcept { return ppqPerSample; }

    static BusesProperties stereoBuses (bool withSidechain);

protected:
    virtual void prepareDsp (double sampleRate, int maxBlock) = 0;
    virtual void resetDsp() = 0;
    virtual void processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples) = 0;
    virtual int latencyForCurrentSettings() const { return 0; }
    virtual double tailSeconds() const { return 0.0; }

    std::atomic<float>* rawOf (const char* id) const noexcept { return apvts.getRawParameterValue (id); }
    const juce::AudioBuffer<float>& dryBuffer() const noexcept { return dry; }
    bool isBypassed() const noexcept { return bypass != nullptr && bypass->get(); }

    double processSampleRate = 44100.0;
    int processBlockSize = 512;

private:
    void updateTransport (int numSamples);
    void updateLatency();

    juce::String pluginName;
    std::vector<FactoryPreset> presets;
    juce::AudioParameterBool* bypass = nullptr;
    juce::AudioParameterBool* levelMatchParam = nullptr;
    std::atomic<float>* input = nullptr;
    boom::LevelMatch levelMatch;
    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> bypassMix;
    std::atomic<float> peak { 0.f };
    std::atomic<int> presetIndex { 0 };
    double transportBpm = 90.0;
    double transportPpq = 0.0;
    double ppqPerSample = 0.0;
    double freewheelPpq = 0.0;
    juce::AudioBuffer<float>* currentBlock = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapProcessor)
};

} // namespace boombap

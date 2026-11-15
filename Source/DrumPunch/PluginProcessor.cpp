#include "PluginProcessor.h"

#include "Common/Music.h"

#include <algorithm>

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout params;
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dp.punch", 1 }, "Punch",
        juce::NormalisableRange<float> (-1.f, 1.f, 0.01f), 0.f));
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "dp.profile", 1 }, "Profile",
        juce::StringArray { "Kick", "Snare", "Break", "Bus" }, 0));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dp.input", 1 }, "Input",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dp.mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dp.output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "dp.levelMatch", 1 }, "Level Match", false));
    return params;
}
}

BoomBapDrumPunchAudioProcessor::BoomBapDrumPunchAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "DP", layout())
{
}

void BoomBapDrumPunchAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void BoomBapDrumPunchAudioProcessor::setCurrentProgram (int index)
{
    program = std::clamp (index, 0, getNumPrograms() - 1);
    const float punch[] = { 0.f, 0.75f, -0.55f, 0.9f, -0.7f, 0.55f, -0.4f, 0.4f };
    const float profile[] = { 0.f, 0.f, 0.f, 1.f, 1.f, 2.f, 2.f, 3.f };
    setRaw ("dp.punch", punch[program]);
    setRaw ("dp.profile", profile[program]);
}

const juce::String BoomBapDrumPunchAudioProcessor::getProgramName (int index)
{
    static const char* names[] = {
        "Centre", "Kick forward", "Kick soften", "Snare crack",
        "Snare tuck", "Break push", "Break soften", "Bus lift"
    };
    if (index < 0 || index >= getNumPrograms())
        return {};
    return names[index];
}

void BoomBapDrumPunchAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    fast = slow = body = 0.f;
    levelMatch.prepare (sampleRate);
}

bool BoomBapDrumPunchAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BoomBapDrumPunchAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    const int n = buffer.getNumSamples();
    juce::AudioBuffer<float> dry (2, n);
    dry.copyFrom (0, 0, buffer, 0, 0, n);
    dry.copyFrom (1, 0, buffer, 1, 0, n);
    const float punch = apvts.getRawParameterValue ("dp.punch")->load();
    const float mix = apvts.getRawParameterValue ("dp.mix")->load();
    const float inGain = boom::dbToGain (apvts.getRawParameterValue ("dp.input")->load());
    const float outGain = boom::dbToGain (apvts.getRawParameterValue ("dp.output")->load());
    const bool match = apvts.getRawParameterValue ("dp.levelMatch")->load() > 0.5f;
    auto finish = [&]
    {
        levelMatch.apply (buffer.getWritePointer (0), buffer.getWritePointer (1),
                          dry.getReadPointer (0), dry.getReadPointer (1),
                          n, match, inGain * outGain);
    };
    const int profile = (int) std::lround (apvts.getRawParameterValue ("dp.profile")->load());
    const bool effect = std::abs (punch) >= 1.0e-5f && mix > 1.0e-5f;
    if (! effect && inGain == 1.f && outGain == 1.f)
    {
        gainDb.store (0.f);
        finish();
        return;
    }

    const float fastMs = profile == 1 ? 0.4f : profile >= 2 ? 2.2f : 1.0f;
    const float slowMs = profile == 1 ? 8.f : profile >= 2 ? 28.f : 18.f;
    const float range = profile >= 2 ? 0.55f : 1.f;
    const float fastC = 1.f - std::exp (-1.f / (fastMs * 0.001f * (float) sr));
    const float slowC = 1.f - std::exp (-1.f / (slowMs * 0.001f * (float) sr));
    const float bodyC = 1.f - std::exp (-1.f / (0.040f * (float) sr));
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    float lastDb = 0.f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        l[i] *= inGain;
        r[i] *= inGain;
        const float rect = std::max (std::abs (l[i]), std::abs (r[i]));
        fast += (rect - fast) * fastC;
        slow += (rect - slow) * slowC;
        const float atk = std::clamp ((fast + 1.0e-8f) / (slow + 1.0e-8f) - 1.f, 0.f, 3.f) / 3.f;
        body += (atk - body) * bodyC;
        const float atkDb = (punch > 0.f ? 5.f * punch : 6.f * punch) * range;
        const float bodyDb = 2.f * punch * range;
        lastDb = atkDb * atk + bodyDb * body;
        const float g = boom::dbToGain (lastDb);
        const float srcL = l[i];
        const float srcR = r[i];
        l[i] = (srcL + (effect ? mix : 0.f) * (srcL * g - srcL)) * outGain;
        r[i] = (srcR + (effect ? mix : 0.f) * (srcR * g - srcR)) * outGain;
    }
    gainDb.store (lastDb);
    finish();
}

void BoomBapDrumPunchAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapDrumPunchAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

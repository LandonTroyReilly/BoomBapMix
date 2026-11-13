#include "PluginProcessor.h"

#include "Common/Music.h"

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

void BoomBapDrumPunchAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    fast = slow = body = 0.f;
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

    const float punch = apvts.getRawParameterValue ("dp.punch")->load();
    const int profile = (int) std::lround (apvts.getRawParameterValue ("dp.profile")->load());
    if (std::abs (punch) < 1.0e-5f)
    {
        gainDb.store (0.f);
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
        const float rect = std::max (std::abs (l[i]), std::abs (r[i]));
        fast += (rect - fast) * fastC;
        slow += (rect - slow) * slowC;
        const float atk = std::clamp ((fast + 1.0e-8f) / (slow + 1.0e-8f) - 1.f, 0.f, 3.f) / 3.f;
        body += (atk - body) * bodyC;
        const float atkDb = (punch > 0.f ? 5.f * punch : 6.f * punch) * range;
        const float bodyDb = 2.f * punch * range;
        lastDb = atkDb * atk + bodyDb * body;
        const float g = boom::dbToGain (lastDb);
        l[i] *= g;
        r[i] *= g;
    }
    gainDb.store (lastDb);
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

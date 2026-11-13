#include "PluginProcessor.h"

#include "DSP/Filters/Biquad.h"

#include <algorithm>
#include <cmath>

namespace
{
struct BandDef
{
    float centre;
    const char* label;
};

const BandDef bands[BoomBapSpectrumAudioProcessor::bandCount] = {
    { 26.f, "20-35" }, { 46.f, "35-60" }, { 77.f, "60-100" }, { 134.f, "100-180" },
    { 250.f, "180-350" }, { 495.f, "350-700" }, { 1025.f, "700-1.5k" }, { 2450.f, "1.5-4k" },
    { 5650.f, "4-8k" }, { 9800.f, "8-12k" }, { 15000.f, "12-20k" }
};

const float defaultRef[BoomBapSpectrumAudioProcessor::bandCount] = {
    0.04f, 0.08f, 0.14f, 0.14f, 0.12f, 0.12f, 0.12f, 0.10f, 0.07f, 0.04f, 0.03f
};

juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout params;
    juce::StringArray listen { "Off" };
    for (const auto& band : bands)
        listen.add (band.label);
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sp.listen", 1 }, "Listen", listen, 0));
    return params;
}
}

struct BoomBapSpectrumAudioProcessor::Impl
{
    double sr = 48000.0;
    bbm::Biquad filter[bandCount][2];
    int hold[bandCount] {};

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (int i = 0; i < bandCount; ++i)
        {
            hold[i] = 0;
            for (int ch = 0; ch < 2; ++ch)
            {
                filter[i][ch].reset();
                filter[i][ch].setBandpass (sr, bands[i].centre, 0.7f);
            }
        }
    }
};

BoomBapSpectrumAudioProcessor::BoomBapSpectrumAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "SP", layout()),
      impl (std::make_unique<Impl>())
{
    for (int i = 0; i < bandCount; ++i)
        reference[i] = defaultRef[i];
}

BoomBapSpectrumAudioProcessor::~BoomBapSpectrumAudioProcessor() = default;

const char* BoomBapSpectrumAudioProcessor::bandLabel (int index) noexcept
{
    return index >= 0 && index < bandCount ? bands[index].label : "";
}

void BoomBapSpectrumAudioProcessor::prepareToPlay (double sampleRate, int)
{
    impl->prepare (sampleRate);
}

bool BoomBapSpectrumAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BoomBapSpectrumAudioProcessor::captureReference()
{
    for (int i = 0; i < bandCount; ++i)
    {
        reference[i] = std::max (share[i], 1.0e-5f);
        impl->hold[i] = 0;
        red[i].store (0);
    }
}

float BoomBapSpectrumAudioProcessor::bandShare (int index) const noexcept
{
    return index >= 0 && index < bandCount ? share[index] : 0.f;
}

float BoomBapSpectrumAudioProcessor::bandDiffDb (int index) const noexcept
{
    return index >= 0 && index < bandCount ? diffDb[index] : 0.f;
}

void BoomBapSpectrumAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2 || impl == nullptr)
        return;

    const int listen = (int) std::lround (apvts.getRawParameterValue ("sp.listen")->load());
    const int n = buffer.getNumSamples();
    const bool solo = listen > 0 && listen <= bandCount;
    double energy[bandCount] = {};

    for (int i = 0; i < n; ++i)
    {
        const float inL = buffer.getSample (0, i);
        const float inR = buffer.getSample (1, i);
        float monitored = 0.f;
        for (int b = 0; b < bandCount; ++b)
        {
            const float y = 0.5f * (impl->filter[b][0].process (inL) + impl->filter[b][1].process (inR));
            energy[b] += (double) y * (double) y;
            if (solo && b == listen - 1)
                monitored = y;
        }
        if (solo)
        {
            buffer.setSample (0, i, monitored);
            buffer.setSample (1, i, monitored);
        }
    }

    double total = 0.0;
    for (double e : energy)
        total += e;
    const bool audible = total > 1.0e-8 * (double) std::max (1, n);
    for (int b = 0; b < bandCount; ++b)
    {
        share[b] = audible ? (float) (energy[b] / total) : 0.f;
        if (! audible)
        {
            impl->hold[b] = 0;
            diffDb[b] = 0.f;
            red[b].store (0);
            continue;
        }
        const float diff = 10.f * std::log10 ((share[b] + 1.0e-6f) / (reference[b] + 1.0e-6f));
        diffDb[b] = diff;
        if (diff > 2.f)
            impl->hold[b] += n;
        else if (diff < 1.f)
            impl->hold[b] = 0;
        red[b].store (impl->hold[b] >= (int) std::lround (impl->sr * 2.0) ? 1 : 0);
    }
}

void BoomBapSpectrumAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    for (int i = 0; i < bandCount; ++i)
        state.setProperty ("spRef" + juce::String (i), reference[i], nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapSpectrumAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (state);
        for (int i = 0; i < bandCount; ++i)
            if (state.hasProperty ("spRef" + juce::String (i)))
                reference[i] = (float) state.getProperty ("spRef" + juce::String (i));
    }
}

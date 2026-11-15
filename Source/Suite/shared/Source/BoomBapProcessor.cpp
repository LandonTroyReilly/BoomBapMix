#include "boombap/BoomBapProcessor.h"
#include "boombap/BoomBapEditor.h"
#include "boombap/Util.h"

namespace boombap
{

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout withLevelMatch (juce::AudioProcessorValueTreeState::ParameterLayout layout)
{
    layout.add (boombap::boolParam ("levelMatch", "Level Match", false));
    return layout;
}
}

BoomBapProcessor::BoomBapProcessor (juce::String name,
                                    BusesProperties buses,
                                    juce::AudioProcessorValueTreeState::ParameterLayout layout,
                                    std::vector<FactoryPreset> factoryPresets)
    : AudioProcessor (buses),
      apvts (*this, nullptr, "PARAMS", withLevelMatch (std::move (layout))),
      pluginName (std::move (name)),
      presets (std::move (factoryPresets))
{
    bypass = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("bypass"));
    levelMatchParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("levelMatch"));
    if (apvts.getParameter ("input") != nullptr)
        input = rawOf ("input");

    if (! presets.empty())
        setFactoryPreset (0, false);
}

BoomBapProcessor::~BoomBapProcessor() = default;

juce::AudioProcessor::BusesProperties BoomBapProcessor::stereoBuses (bool withSidechain)
{
    auto buses = BusesProperties()
                     .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true);

    if (withSidechain)
        buses = buses.withInput ("Sidechain", juce::AudioChannelSet::stereo(), false);

    return buses;
}

void BoomBapProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    processSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    processBlockSize = std::max (1, samplesPerBlock);
    dry.setSize (2, processBlockSize, false, false, true);
    bypassMix.reset (processSampleRate, 0.02);
    levelMatch.prepare (processSampleRate);
    const bool bypassed = isBypassed();
    bypassMix.setCurrentAndTargetValue (bypassed ? 1.f : 0.f);
    prepareDsp (processSampleRate, processBlockSize);
    resetDsp();
    updateLatency();
}

void BoomBapProcessor::releaseResources() {}

void BoomBapProcessor::reset()
{
    resetDsp();
}

bool BoomBapProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto side = layouts.getChannelSet (true, 1);
        if (! side.isDisabled()
            && side != juce::AudioChannelSet::stereo()
            && side != juce::AudioChannelSet::mono())
            return false;
    }

    return true;
}

void BoomBapProcessor::updateTransport (int numSamples)
{
    transportBpm = 90.0;
    bool playing = false;

    if (auto* head = getPlayHead())
    {
        if (auto position = head->getPosition())
        {
            if (auto bpm = position->getBpm())
                if (*bpm > 1.0)
                    transportBpm = *bpm;

            if (position->getIsPlaying())
            {
                if (auto ppq = position->getPpqPosition())
                {
                    transportPpq = *ppq;
                    freewheelPpq = *ppq;
                    playing = true;
                }
            }
        }
    }

    ppqPerSample = transportBpm / (60.0 * processSampleRate);

    if (! playing)
    {
        transportPpq = freewheelPpq;
        freewheelPpq += numSamples * ppqPerSample;
    }
}

void BoomBapProcessor::updateLatency()
{
    const int needed = std::max (0, latencyForCurrentSettings());
    if (needed != getLatencySamples())
        setLatencySamples (needed);
}

void BoomBapProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    if (dry.getNumSamples() < numSamples)
        dry.setSize (2, numSamples, false, false, true);

    updateTransport (numSamples);
    updateLatency();

    currentBlock = &buffer;
    auto main = getBusBuffer (buffer, true, 0);

    if (main.getNumChannels() < 2)
    {
        currentBlock = nullptr;
        buffer.clear();
        return;
    }

    for (int channel = 0; channel < 2; ++channel)
        dry.copyFrom (channel, 0, main, channel, 0, numSamples);

    if (input != nullptr)
    {
        const float gain = dbToGain (input->load());
        if (gain != 1.f)
            main.applyGain (gain);
    }

    processDsp (buffer, main, numSamples);

    float reference = 1.f;
    if (input != nullptr)
        reference *= dbToGain (input->load());
    if (apvts.getParameter ("output") != nullptr)
        reference *= dbToGain (rawOf ("output")->load());
    const bool match = levelMatchParam != nullptr && levelMatchParam->get();
    levelMatch.apply (main.getWritePointer (0), main.getWritePointer (1),
                      dry.getReadPointer (0), dry.getReadPointer (1),
                      numSamples, match, reference);

    const float bypassTarget = isBypassed() ? 1.f : 0.f;
    bypassMix.setTargetValue (bypassTarget);

    float blockPeak = 0.f;
    auto* left = main.getWritePointer (0);
    auto* right = main.getWritePointer (1);
    const auto* dryLeft = dry.getReadPointer (0);
    const auto* dryRight = dry.getReadPointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float blend = bypassMix.getNextValue();
        left[i] = dryLeft[i] * blend + left[i] * (1.f - blend);
        right[i] = dryRight[i] * blend + right[i] * (1.f - blend);
        blockPeak = std::max (blockPeak, std::max (std::fabs (left[i]), std::fabs (right[i])));
    }

    const float decayed = peak.load() * 0.92f;
    peak.store (std::max (blockPeak, decayed));
    currentBlock = nullptr;
}

void BoomBapProcessor::processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer&)
{
    buffer.clear();
}

juce::AudioProcessorEditor* BoomBapProcessor::createEditor()
{
    return new BoomBapEditor (*this);
}

void BoomBapProcessor::setFactoryPreset (int index, bool notifyHost)
{
    if (presets.empty())
        return;

    index = juce::jlimit (0, (int) presets.size() - 1, index);
    presetIndex.store (index);

    for (const auto& entry : presets[(size_t) index].values)
    {
        if (auto* parameter = apvts.getParameter (entry.first))
        {
            const float normalised = parameter->convertTo0to1 (entry.second);
            if (notifyHost)
                parameter->setValueNotifyingHost (normalised);
            else
                parameter->setValue (normalised);
        }
    }
}

juce::String BoomBapProcessor::getFactoryPresetName (int index) const
{
    if (index < 0 || index >= (int) presets.size())
        return {};

    return presets[(size_t) index].name;
}

void BoomBapProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = apvts.copyState();
    tree.setProperty ("factoryPreset", presetIndex.load(), nullptr);

    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            presetIndex.store ((int) tree.getProperty ("factoryPreset", presetIndex.load()));
            apvts.replaceState (tree);
        }
    }
}

} // namespace boombap

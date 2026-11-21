#include "PluginProcessor.h"
#include "Shared/SuiteInfo.h"

namespace
{
const char* presetNames[] = {
    "Clean Route",
    "30 Hz Weight",
    "Odd Drum Edge",
    "Even Body",
    "Ge Soft Top",
    "Mid Iron / Wide Grit",
    "Class A Air",
    "Serial Colour"
};

const char* presetDetails[] = {
    "Manufacturer-guided. Every colour stage is off. Direct quality, unity gain.",
    "Manufacturer-guided. TX on, drive low so the 30 Hz bump stays up. Later stages off.",
    "Manufacturer-guided. Passive Sat only. Even is off, so the bend is mostly odd.",
    "Manufacturer-guided. Sat with Even. The even harmonics sit on the odd ones.",
    "Manufacturer-guided. Germanium on, gain kept modest, top softened by the stage.",
    "Manufacturer-guided. Mid/Side. TX on the mid, Sat and Ge on the side.",
    "Manufacturer-guided. Harmonic blend dry. Class A and HF still colour the output.",
    "Creative approximation. TX, Sat, Ge and Class A in series with some trim back."
};

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto percent = [] (const String& name)
    {
        return AudioParameterFloatAttributes()
            .withLabel ("%")
            .withStringFromValueFunction ([name] (float value, int)
            {
                juce::ignoreUnused (name);
                return String (roundToInt (value * 100.0f)) + " %";
            });
    };
    auto decibel = []
    {
        return AudioParameterFloatAttributes()
            .withLabel ("dB")
            .withStringFromValueFunction ([] (float value, int)
            {
                return String (value, 1) + " dB";
            });
    };

    for (const char* side : { "a", "b" })
    {
        const String sideName = String (side) == "a" ? "A / Left" : "B / Right";
        const String prefix = "xfm." + String (side) + ".";
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "enabled", 1 }, sideName + " On", true));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "tx.enabled", 1 }, sideName + " TX", false));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { prefix + "tx.drive", 1 }, sideName + " Drive",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent (sideName)));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { prefix + "gainDb", 1 }, sideName + " Gain",
                                                           NormalisableRange<float> (0.0f, 20.0f, 0.01f), 0.0f, decibel()));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "sat.enabled", 1 }, sideName + " Sat", false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "sat.even", 1 }, sideName + " Even", false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "ge.enabled", 1 }, sideName + " Ge", false));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { prefix + "trimDb", 1 }, sideName + " Trim",
                                                           NormalisableRange<float> (-20.0f, 0.0f, 0.01f), 0.0f, decibel()));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { prefix + "blend", 1 }, sideName + " Blend",
                                                           NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent (sideName)));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "classA.enabled", 1 }, sideName + " Class A", false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { prefix + "classA.hf", 1 }, sideName + " HF", false));
    }

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "xfm.ms.enabled", 1 }, "Mid/Side", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "xfm.link.enabled", 1 }, "Link", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "xfm.stepped", 1 }, "41-step gestures", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "xfm.inputDb", 1 }, "Input Trim",
                                                       NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, decibel()));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "xfm.outputDb", 1 }, "Output Trim",
                                                       NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, decibel()));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "xfm.quality", 1 }, "Quality",
                                                        StringArray { "Direct", "Studio", "High" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "xfm.compareMode", 1 }, "Compare",
                                                        StringArray { "Live", "Input" }, 0));
    return layout;
}

bool rawBool (const juce::AudioProcessorValueTreeState& state, const char* id)
{
    return state.getRawParameterValue (id)->load() >= 0.5f;
}

float rawFloat (const juce::AudioProcessorValueTreeState& state, const char* id)
{
    return state.getRawParameterValue (id)->load();
}
}

TransformerAudioProcessor::TransformerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "TRANSFORMER", createParameterLayout())
{
}

void TransformerAudioProcessor::prepareToPlay (double newSampleRate, int samplesPerBlock)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maxBlock = std::max (1, samplesPerBlock);
    scratch.setSize (2, maxBlock, false, false, true);
    studioOs.initProcessing ((size_t) maxBlock);
    highOs.initProcessing ((size_t) maxBlock);
    studioOs.reset();
    highOs.reset();
    engine.prepare (sampleRate);
    updateLatency();
}

void TransformerAudioProcessor::releaseResources()
{
    studioOs.reset();
    highOs.reset();
}

bool TransformerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainIn != mainOut)
        return false;
    return mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo();
}

transformer::Params TransformerAudioProcessor::readParams() const
{
    transformer::Params params;
    params.ms = rawBool (apvts, "xfm.ms.enabled");
    params.inputDb = rawFloat (apvts, "xfm.inputDb");
    params.outputDb = rawFloat (apvts, "xfm.outputDb");
    params.compare = (int) std::lround (rawFloat (apvts, "xfm.compareMode"));

    for (int channel = 0; channel < 2; ++channel)
    {
        const juce::String prefix = channel == 0 ? "xfm.a." : "xfm.b.";
        auto& dest = params.channel[(size_t) channel];
        dest.enabled = rawBool (apvts, (prefix + "enabled").toRawUTF8());
        dest.tx = rawBool (apvts, (prefix + "tx.enabled").toRawUTF8());
        dest.drive = rawFloat (apvts, (prefix + "tx.drive").toRawUTF8());
        dest.gainDb = rawFloat (apvts, (prefix + "gainDb").toRawUTF8());
        dest.sat = rawBool (apvts, (prefix + "sat.enabled").toRawUTF8());
        dest.even = rawBool (apvts, (prefix + "sat.even").toRawUTF8());
        dest.ge = rawBool (apvts, (prefix + "ge.enabled").toRawUTF8());
        dest.trimDb = rawFloat (apvts, (prefix + "trimDb").toRawUTF8());
        dest.blend = rawFloat (apvts, (prefix + "blend").toRawUTF8());
        dest.classA = rawBool (apvts, (prefix + "classA.enabled").toRawUTF8());
        dest.classHf = rawBool (apvts, (prefix + "classA.hf").toRawUTF8());
    }
    return params;
}

void TransformerAudioProcessor::updateLatency()
{
    const int quality = (int) std::lround (rawFloat (apvts, "xfm.quality"));
    int latency = 0;
    if (quality == 1)
        latency = (int) studioOs.getLatencyInSamples();
    else if (quality >= 2)
        latency = (int) highOs.getLatencyInSamples();
    if (getLatencySamples() != latency)
        setLatencySamples (latency);
}

void TransformerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    for (int channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, numSamples);

    updateLatency();
    const auto params = readParams();
    const int quality = (int) std::lround (rawFloat (apvts, "xfm.quality"));
    juce::dsp::Oversampling<float>* oversampling = nullptr;
    if (quality == 1)
        oversampling = &studioOs;
    else if (quality >= 2)
        oversampling = &highOs;

    float inMax = 0.f;
    float outMax = 0.f;

    int offset = 0;
    while (offset < numSamples)
    {
        const int count = std::min (maxBlock, numSamples - offset);
        scratch.clear();
        for (int i = 0; i < count; ++i)
        {
            const float left = buffer.getSample (0, offset + i);
            const float right = numChannels > 1 ? buffer.getSample (1, offset + i) : left;
            inMax = std::max (inMax, std::max (std::abs (left), std::abs (right)));
            scratch.setSample (0, i, left);
            scratch.setSample (1, i, right);
        }

        if (oversampling == nullptr)
        {
            engine.setRate ((float) sampleRate);
            engine.process (scratch.getWritePointer (0), scratch.getWritePointer (1), count, params);
        }
        else
        {
            auto block = juce::dsp::AudioBlock<float> (scratch).getSubBlock (0, (size_t) count);
            auto up = oversampling->processSamplesUp (block);
            engine.setRate ((float) (sampleRate * (double) oversampling->getOversamplingFactor()));
            engine.process (up.getChannelPointer (0), up.getChannelPointer (1), (int) up.getNumSamples(), params);
            oversampling->processSamplesDown (block);
        }

        for (int i = 0; i < count; ++i)
        {
            const float left = scratch.getSample (0, i);
            const float right = scratch.getSample (1, i);
            outMax = std::max (outMax, std::max (std::abs (left), std::abs (right)));
            buffer.setSample (0, offset + i, left);
            if (numChannels > 1)
                buffer.setSample (1, offset + i, right);
        }
        offset += count;
    }

    inPeak.store (inMax);
    outPeak.store (outMax);
}

int TransformerAudioProcessor::getNumPrograms()
{
    return (int) (sizeof (presetNames) / sizeof (presetNames[0]));
}

const juce::String TransformerAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return {};
    return presetNames[index];
}

const juce::String TransformerAudioProcessor::getProgramDetail (int index) const
{
    if (index < 0 || index >= (int) (sizeof (presetDetails) / sizeof (presetDetails[0])))
        return {};
    return presetDetails[index];
}

void TransformerAudioProcessor::setRaw (const juce::String& parameterId, float rawValue)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (parameterId)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (rawValue));
}

void TransformerAudioProcessor::applyUiGesture (const juce::String& parameterId, float rawValue)
{
    if (linking)
        return;

    setRaw (parameterId, rawValue);
    if (! rawBool (apvts, "xfm.link.enabled"))
        return;

    juce::String other;
    if (parameterId.startsWith ("xfm.a."))
        other = parameterId.replaceFirstOccurrenceOf ("xfm.a.", "xfm.b.");
    else if (parameterId.startsWith ("xfm.b."))
        other = parameterId.replaceFirstOccurrenceOf ("xfm.b.", "xfm.a.");

    if (other.isEmpty() || apvts.getParameter (other) == nullptr)
        return;

    linking = true;
    setRaw (other, rawValue);
    linking = false;
}

void TransformerAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;

    program = index;
    const bool midSide = index == 5;
    const bool satA = index == 2 || index == 3 || index == 7;
    const bool satB = index == 2 || index == 3 || index == 5 || index == 7;
    const bool even = index == 3;
    const bool geA = index == 4 || index == 7;
    const bool geB = index == 4 || index == 5 || index == 7;
    const bool classA = index == 6 || index == 7;
    const float drive = index == 1 ? 0.08f : (index == 7 ? 0.35f : 0.2f);
    const float gainA = index == 4 ? 4.0f : (index == 7 ? 3.0f : 0.0f);
    const float gainB = index == 4 ? 4.0f : (index == 5 ? 3.0f : (index == 7 ? 3.0f : 0.0f));
    const float trim = index == 7 ? -6.0f : 0.0f;
    const float blendA = index == 6 ? 0.0f : (index == 3 ? 0.8f : (index == 4 ? 0.75f : (index == 7 ? 0.85f : 1.0f)));
    const float blendB = index == 6 ? 0.0f : (index == 5 ? 0.8f : blendA);

    setRaw ("xfm.ms.enabled", midSide ? 1.0f : 0.0f);
    setRaw ("xfm.link.enabled", midSide ? 0.0f : 1.0f);
    setRaw ("xfm.stepped", 0.0f);
    setRaw ("xfm.inputDb", 0.0f);
    setRaw ("xfm.outputDb", 0.0f);
    setRaw ("xfm.quality", 0.0f);
    setRaw ("xfm.compareMode", 0.0f);

    setRaw ("xfm.a.enabled", 1.0f);
    setRaw ("xfm.b.enabled", 1.0f);
    setRaw ("xfm.a.tx.enabled", (index == 1 || index == 5 || index == 7) ? 1.0f : 0.0f);
    setRaw ("xfm.b.tx.enabled", (index == 1 || index == 7) ? 1.0f : 0.0f);
    setRaw ("xfm.a.tx.drive", drive);
    setRaw ("xfm.b.tx.drive", drive);
    setRaw ("xfm.a.gainDb", gainA);
    setRaw ("xfm.b.gainDb", gainB);
    setRaw ("xfm.a.sat.enabled", satA ? 1.0f : 0.0f);
    setRaw ("xfm.b.sat.enabled", satB ? 1.0f : 0.0f);
    setRaw ("xfm.a.sat.even", even ? 1.0f : 0.0f);
    setRaw ("xfm.b.sat.even", even ? 1.0f : 0.0f);
    setRaw ("xfm.a.ge.enabled", geA ? 1.0f : 0.0f);
    setRaw ("xfm.b.ge.enabled", geB ? 1.0f : 0.0f);
    setRaw ("xfm.a.trimDb", trim);
    setRaw ("xfm.b.trimDb", trim);
    setRaw ("xfm.a.blend", blendA);
    setRaw ("xfm.b.blend", blendB);
    setRaw ("xfm.a.classA.enabled", classA ? 1.0f : 0.0f);
    setRaw ("xfm.b.classA.enabled", classA ? 1.0f : 0.0f);
    setRaw ("xfm.a.classA.hf", index == 6 || index == 7 ? 1.0f : 0.0f);
    setRaw ("xfm.b.classA.hf", index == 6 || index == 7 ? 1.0f : 0.0f);
}

void TransformerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("schema", boombap::stateSchema, nullptr);
    state.setProperty ("suite", boombap::suiteVersion, nullptr);
    state.setProperty ("program", program, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TransformerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid() || tree.getType() != apvts.state.getType())
        return;

    apvts.replaceState (tree);
    program = (int) apvts.state.getProperty ("program", program);
    engine.reset();
}

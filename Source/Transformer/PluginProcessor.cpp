#include "PluginProcessor.h"
#include "Shared/SuiteInfo.h"

namespace
{
struct FactoryPreset
{
    const char* name;
    const char* detail;
    bool txA = false;
    bool txB = false;
    float driveA = 0.0f;
    float driveB = 0.0f;
    float gainA = 0.0f;
    float gainB = 0.0f;
    bool satA = false;
    bool satB = false;
    bool evenA = false;
    bool evenB = false;
    bool geA = false;
    bool geB = false;
    float trimA = 0.0f;
    float trimB = 0.0f;
    float blendA = 1.0f;
    float blendB = 1.0f;
    bool classA = false;
    bool hf = false;
    bool midSide = false;
    bool link = true;
};

FactoryPreset both (const char* name, const char* detail, bool tx, float drive, float gain,
                    bool sat, bool even, bool ge, float blend, bool classA, bool hf, float trim = 0.0f)
{
    FactoryPreset preset;
    preset.name = name;
    preset.detail = detail;
    preset.txA = preset.txB = tx;
    preset.driveA = preset.driveB = drive;
    preset.gainA = preset.gainB = gain;
    preset.satA = preset.satB = sat;
    preset.evenA = preset.evenB = even;
    preset.geA = preset.geB = ge;
    preset.trimA = preset.trimB = trim;
    preset.blendA = preset.blendB = blend;
    preset.classA = classA;
    preset.hf = hf;
    return preset;
}

const FactoryPreset presets[] = {
    both ("Clean Route", "Every colour stage is off. This is the open-plugin default.",
          false, 0.0f, 0.0f, false, false, false, 1.0f, false, false),
    both ("TX", "Transformer only, drive at 6 percent so the 30 Hz weight stays soft.",
          true, 0.06f, 0.0f, false, false, false, 1.0f, false, false),
    both ("Sat", "Sat only, odd bend, blended at 65 percent.",
          false, 0.0f, 0.0f, true, false, false, 0.65f, false, false),
    both ("Sat Even", "Sat with Even. The even harmonics sit lightly on the odd ones.",
          false, 0.0f, 0.0f, true, true, false, 0.65f, false, false),
    both ("Ge", "Germanium only. One decibel of gain, top softened, blend 70 percent.",
          false, 0.0f, 1.0f, false, false, true, 0.70f, false, false),
    both ("Sat + Ge", "Sat into Germanium. No Even, no extra drive.",
          false, 0.0f, 1.0f, true, false, true, 0.60f, false, false),
    both ("Sat Even + Ge", "Sat, Even and Germanium together, still at a low level.",
          false, 0.0f, 1.0f, true, true, true, 0.60f, false, false),
    both ("TX + Sat", "Soft transformer into odd Sat.",
          true, 0.05f, 0.0f, true, false, false, 0.60f, false, false),
    both ("TX + Sat Even", "Soft transformer into Sat with Even.",
          true, 0.05f, 0.0f, true, true, false, 0.60f, false, false),
    both ("TX + Ge", "Soft transformer into Germanium.",
          true, 0.05f, 1.0f, false, false, true, 0.60f, false, false),
    both ("TX + Sat + Ge", "Transformer, odd Sat and Germanium. Drive stays at 5 percent.",
          true, 0.05f, 1.0f, true, false, true, 0.55f, false, false),
    both ("TX + Sat Even + Ge", "Transformer, Sat, Even and Germanium, blended back with the dry signal.",
          true, 0.05f, 1.0f, true, true, true, 0.55f, false, false),
    both ("Class A", "Class A only. The earlier stages stay out.",
          false, 0.0f, 0.0f, false, false, false, 1.0f, true, false),
    both ("Class A Air", "Class A with the HF lift. Harmonic blend stays dry.",
          false, 0.0f, 0.0f, false, false, false, 0.0f, true, true),
    both ("Sat + Class A", "Odd Sat, then Class A. Blend 55 percent.",
          false, 0.0f, 0.0f, true, false, false, 0.55f, true, false),
    both ("Even + Air", "Sat with Even, then Class A and HF.",
          false, 0.0f, 0.0f, true, true, false, 0.55f, true, true),
    both ("Full Gentle", "Every stage on. Drive 5 percent, one decibel of gain, a decibel of trim back.",
          true, 0.05f, 1.0f, true, true, true, 0.45f, true, true, -1.0f),
    []
    {
        FactoryPreset preset = both ("Mid TX / Side Colour",
                                     "Mid keeps a soft transformer. The side gets Sat and Germanium.",
                                     true, 0.05f, 0.0f, false, false, false, 1.0f, false, false);
        preset.txB = false;
        preset.driveB = 0.0f;
        preset.gainB = 1.0f;
        preset.satB = true;
        preset.geB = true;
        preset.blendB = 0.6f;
        preset.midSide = true;
        preset.link = false;
        return preset;
    }()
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

int TransformerAudioProcessor::getFactoryPresetCount() const
{
    return (int) (sizeof (presets) / sizeof (presets[0]));
}

const juce::String TransformerAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getFactoryPresetCount())
        return {};
    return presets[index].name;
}

const juce::String TransformerAudioProcessor::getProgramDetail (int index) const
{
    if (index < 0 || index >= (int) (sizeof (presets) / sizeof (presets[0])))
        return {};
    return presets[index].detail;
}

void TransformerAudioProcessor::writeLinked (const juce::String& parameterId, float rawValue)
{
    auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (parameterId));
    if (parameter == nullptr)
        return;
    if (auto* current = apvts.getRawParameterValue (parameterId))
        if (std::abs (current->load() - rawValue) < 1.0e-4f)
            return;

    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (rawValue));
    parameter->endChangeGesture();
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
    writeLinked (other, rawValue);
    linking = false;
}

void TransformerAudioProcessor::mirrorLinkedChannels()
{
    if (linking || ! rawBool (apvts, "xfm.link.enabled"))
        return;

    const char* leaves[] = {
        "enabled", "tx.enabled", "tx.drive", "gainDb", "sat.enabled", "sat.even",
        "ge.enabled", "trimDb", "blend", "classA.enabled", "classA.hf"
    };

    linking = true;
    for (const char* leaf : leaves)
    {
        const auto from = juce::String ("xfm.a.") + leaf;
        const auto to = juce::String ("xfm.b.") + leaf;
        if (auto* value = apvts.getRawParameterValue (from))
            writeLinked (to, value->load());
    }
    linking = false;
}

void TransformerAudioProcessor::loadFactoryPreset (int index)
{
    if (index < 0 || index >= getFactoryPresetCount())
        return;

    program = index;
    const FactoryPreset& preset = presets[index];

    setRaw ("xfm.ms.enabled", preset.midSide ? 1.0f : 0.0f);
    setRaw ("xfm.link.enabled", preset.link ? 1.0f : 0.0f);
    setRaw ("xfm.stepped", 0.0f);
    setRaw ("xfm.inputDb", 0.0f);
    setRaw ("xfm.outputDb", 0.0f);
    setRaw ("xfm.quality", 0.0f);
    setRaw ("xfm.compareMode", 0.0f);

    setRaw ("xfm.a.enabled", 1.0f);
    setRaw ("xfm.b.enabled", 1.0f);
    setRaw ("xfm.a.tx.enabled", preset.txA ? 1.0f : 0.0f);
    setRaw ("xfm.b.tx.enabled", preset.txB ? 1.0f : 0.0f);
    setRaw ("xfm.a.tx.drive", preset.driveA);
    setRaw ("xfm.b.tx.drive", preset.driveB);
    setRaw ("xfm.a.gainDb", preset.gainA);
    setRaw ("xfm.b.gainDb", preset.gainB);
    setRaw ("xfm.a.sat.enabled", preset.satA ? 1.0f : 0.0f);
    setRaw ("xfm.b.sat.enabled", preset.satB ? 1.0f : 0.0f);
    setRaw ("xfm.a.sat.even", preset.evenA ? 1.0f : 0.0f);
    setRaw ("xfm.b.sat.even", preset.evenB ? 1.0f : 0.0f);
    setRaw ("xfm.a.ge.enabled", preset.geA ? 1.0f : 0.0f);
    setRaw ("xfm.b.ge.enabled", preset.geB ? 1.0f : 0.0f);
    setRaw ("xfm.a.trimDb", preset.trimA);
    setRaw ("xfm.b.trimDb", preset.trimB);
    setRaw ("xfm.a.blend", preset.blendA);
    setRaw ("xfm.b.blend", preset.blendB);
    setRaw ("xfm.a.classA.enabled", preset.classA ? 1.0f : 0.0f);
    setRaw ("xfm.b.classA.enabled", preset.classA ? 1.0f : 0.0f);
    setRaw ("xfm.a.classA.hf", preset.hf ? 1.0f : 0.0f);
    setRaw ("xfm.b.classA.hf", preset.hf ? 1.0f : 0.0f);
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

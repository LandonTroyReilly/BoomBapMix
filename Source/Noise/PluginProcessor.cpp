#include "PluginProcessor.h"

#include "Common/Music.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>

namespace
{
const char* programNames[] = {
    "Clean Wax", "Dusty 33", "Worn Cassette", "Sampler Idle",
    "Quiet Studio", "AM Through a Wall", "Rain Outside", "Basement 50 Hz"
};

juce::String typeId (int layer) { return "nz.l" + juce::String (layer + 1) + ".type"; }
juce::String levelId (int layer) { return "nz.l" + juce::String (layer + 1) + ".level"; }

juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout params;
    params.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "nz.seed", 1 }, "Seed", 1, 999999, 12345));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nz.duck", 1 }, "Duck",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 0.35f));
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "nz.mains", 1 }, "Mains",
        juce::StringArray { "50 Hz", "60 Hz" }, 0));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nz.scene", 1 }, "Scene",
        juce::NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nz.input", 1 }, "Input",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nz.mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nz.output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "nz.levelMatch", 1 }, "Level Match", false));
    const juce::StringArray types { "Off", "Dust", "Hiss", "Hum", "Pink", "Brown", "Radio", "Rain", "Loop" };
    for (int i = 0; i < BoomBapNoiseAudioProcessor::layerCount; ++i)
    {
        params.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { typeId (i), 1 }, "Layer " + juce::String (i + 1), types, 0));
        params.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { levelId (i), 1 }, "Layer " + juce::String (i + 1) + " Level",
            juce::NormalisableRange<float> (-60.f, 0.f, 0.1f), -18.f));
    }
    return params;
}

uint32_t mixSeed (uint32_t seed, int layer)
{
    uint32_t value = seed * 0x9E3779B9u ^ (uint32_t) ((layer + 1) * 0x85EBCA6B);
    return value == 0 ? 1u : value;
}
}

BoomBapNoiseAudioProcessor::BoomBapNoiseAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "NZ", layout())
{
}

void BoomBapNoiseAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    levelMatch.prepare (sampleRate);
    appliedSeed = -1;
    duckEnv = 0.f;
    loopPos = 0;
}

bool BoomBapNoiseAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    const auto side = layouts.getChannelSet (true, 1);
    return side.isDisabled() || side == juce::AudioChannelSet::stereo();
}

void BoomBapNoiseAudioProcessor::reseed()
{
    const auto seed = (uint32_t) std::max (1, (int) std::lround (apvts.getRawParameterValue ("nz.seed")->load()));
    for (int i = 0; i < layerCount; ++i)
    {
        layers[i] = {};
        layers[i].rng = mixSeed (seed, i);
    }
    duckEnv = 0.f;
    loopPos = 0;
    appliedSeed = (int) seed;
}

float BoomBapNoiseAudioProcessor::layerSample (int index, int type, float mainsHz)
{
    auto& layer = layers[index];
    switch (type)
    {
        case 1:
        {
            const float w = boom::white (layer.rng);
            return w > 0.997f ? (w - 0.997f) * 30.f : w * 0.02f;
        }
        case 2:
            return boom::white (layer.rng);
        case 3:
        {
            layer.phase += 6.2831853f * mainsHz / (float) sr;
            if (layer.phase > 6.2831853f)
                layer.phase -= 6.2831853f;
            return std::sin (layer.phase) + 0.2f * std::sin (2.f * layer.phase) + 0.08f * std::sin (3.f * layer.phase);
        }
        case 4:
        {
            const float w = boom::white (layer.rng);
            layer.pink = 0.97f * layer.pink + 0.03f * w;
            return layer.pink * 3.5f;
        }
        case 5:
            layer.brown = std::clamp (layer.brown * 0.98f + 0.05f * boom::white (layer.rng), -1.f, 1.f);
            return layer.brown;
        case 6:
        {
            const float w = boom::white (layer.rng);
            layer.radio = layer.radio * 0.85f + w * 0.15f;
            return (w - layer.radio) * 1.5f;
        }
        case 7:
        {
            const float w = boom::white (layer.rng);
            if (w > 0.998f)
                layer.rain = 1.f;
            layer.rain *= 0.9995f;
            return w * layer.rain;
        }
        case 8:
            if (loop.empty())
                return 0.f;
            loopPos %= (int) loop.size();
            return loop[(size_t) loopPos++];
        default:
            return 0.f;
    }
}

void BoomBapNoiseAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    int types[layerCount];
    float levels[layerCount];
    bool active = false;
    for (int i = 0; i < layerCount; ++i)
    {
        types[i] = (int) std::lround (apvts.getRawParameterValue (typeId (i))->load());
        levels[i] = boom::dbToGain (apvts.getRawParameterValue (levelId (i))->load());
        if (types[i] > 0 && ! (types[i] == 8 && loop.empty()))
            active = true;
    }
    const float inGain = boom::dbToGain (apvts.getRawParameterValue ("nz.input")->load());
    const float outGain = boom::dbToGain (apvts.getRawParameterValue ("nz.output")->load());
    const float mix = apvts.getRawParameterValue ("nz.mix")->load();
    const int n = buffer.getNumSamples();
    juce::AudioBuffer<float> dry (2, n);
    dry.copyFrom (0, 0, buffer, 0, 0, n);
    dry.copyFrom (1, 0, buffer, 1, 0, n);
    const bool match = apvts.getRawParameterValue ("nz.levelMatch")->load() > 0.5f;
    auto finish = [&]
    {
        levelMatch.apply (buffer.getWritePointer (0), buffer.getWritePointer (1),
                          dry.getReadPointer (0), dry.getReadPointer (1),
                          n, match, inGain * outGain);
    };
    if (! active)
    {
        const float gain = inGain * outGain;
        if (gain != 1.f)
            buffer.applyGain (gain);
        finish();
        return;
    }

    const int seed = (int) std::lround (apvts.getRawParameterValue ("nz.seed")->load());
    if (seed != appliedSeed)
        reseed();

    const float duck = apvts.getRawParameterValue ("nz.duck")->load();
    const float scene = boom::dbToGain (apvts.getRawParameterValue ("nz.scene")->load());
    const float mains = apvts.getRawParameterValue ("nz.mains")->load() > 0.5f ? 60.f : 50.f;
    const float atk = 1.f - std::exp (-1.f / (0.015f * (float) sr));
    const float rel = 1.f - std::exp (-1.f / (0.280f * (float) sr));
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float noise = 0.f;
        for (int layer = 0; layer < layerCount; ++layer)
            if (types[layer] > 0)
                noise += layerSample (layer, types[layer], mains) * levels[layer];
        noise *= scene;
        const float srcL = left[i] * inGain;
        const float srcR = right[i] * inGain;
        const float rect = std::max (std::abs (srcL), std::abs (srcR));
        duckEnv += (rect - duckEnv) * (rect > duckEnv ? atk : rel);
        const float gain = 1.f - duck * std::clamp (duckEnv * 2.f, 0.f, 1.f);
        noise *= gain * mix;
        left[i] = (srcL + noise) * outGain;
        right[i] = (srcR + noise) * outGain;
    }
    finish();
}

void BoomBapNoiseAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void BoomBapNoiseAudioProcessor::setCurrentProgram (int index)
{
    program = std::clamp (index, 0, getNumPrograms() - 1);
    for (int i = 0; i < layerCount; ++i)
    {
        setRaw (typeId (i).toRawUTF8(), 0.f);
        setRaw (levelId (i).toRawUTF8(), -18.f);
    }
    setRaw ("nz.mains", 0.f);
    if (program == 1)
    {
        setRaw (typeId (0).toRawUTF8(), 1.f);
        setRaw (levelId (0).toRawUTF8(), -28.f);
    }
    else if (program == 2)
    {
        setRaw (typeId (0).toRawUTF8(), 2.f);
        setRaw (levelId (0).toRawUTF8(), -24.f);
        setRaw (typeId (1).toRawUTF8(), 5.f);
        setRaw (levelId (1).toRawUTF8(), -30.f);
    }
    else if (program == 3)
    {
        setRaw (typeId (0).toRawUTF8(), 2.f);
        setRaw (levelId (0).toRawUTF8(), -32.f);
    }
    else if (program == 4)
    {
        setRaw (typeId (0).toRawUTF8(), 2.f);
        setRaw (levelId (0).toRawUTF8(), -40.f);
    }
    else if (program == 5)
    {
        setRaw (typeId (0).toRawUTF8(), 6.f);
        setRaw (levelId (0).toRawUTF8(), -22.f);
    }
    else if (program == 6)
    {
        setRaw (typeId (0).toRawUTF8(), 7.f);
        setRaw (levelId (0).toRawUTF8(), -20.f);
    }
    else if (program == 7)
    {
        setRaw (typeId (0).toRawUTF8(), 3.f);
        setRaw (levelId (0).toRawUTF8(), -18.f);
        setRaw ("nz.mains", 0.f);
    }
}

const juce::String BoomBapNoiseAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return {};
    return programNames[index];
}

bool BoomBapNoiseAudioProcessor::loadLoop (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    ++reads;
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;
    const int n = (int) std::min<juce::int64> (reader->lengthInSamples, 48000 * 20);
    juce::AudioBuffer<float> buffer ((int) reader->numChannels, n);
    reader->read (&buffer, 0, n, 0, true, true);
    loop.resize ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        float sum = 0.f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            sum += buffer.getSample (ch, i);
        loop[(size_t) i] = sum / (float) std::max (1, buffer.getNumChannels());
    }
    loopPos = 0;
    return true;
}

void BoomBapNoiseAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapNoiseAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
    appliedSeed = -1;
}

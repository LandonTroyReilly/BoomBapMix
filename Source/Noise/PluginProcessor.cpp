#include "PluginProcessor.h"

#include "Common/Music.h"

#include <cmath>

namespace
{
struct NoisePreset
{
    const char* name;
    int type[4];
    float level[4];
    float duck;
    float mains;
};

const NoisePreset presets[] = {
    { "Clean Wax", { 0, 0, 0, 0 }, { -18.f, -18.f, -18.f, -18.f }, 0.35f, 0.f },
    { "Dusty 33", { 1, 0, 0, 0 }, { -28.f, -18.f, -18.f, -18.f }, 0.4f, 0.f },
    { "Worn Cassette", { 9, 5, 0, 0 }, { -22.f, -34.f, -18.f, -18.f }, 0.35f, 0.f },
    { "Sampler Idle", { 2, 3, 0, 0 }, { -34.f, -46.f, -18.f, -18.f }, 0.25f, 0.f },
    { "Quiet Studio", { 2, 10, 0, 0 }, { -42.f, -36.f, -18.f, -18.f }, 0.2f, 0.f },
    { "AM Through a Wall", { 6, 10, 0, 0 }, { -22.f, -34.f, -18.f, -18.f }, 0.45f, 0.f },
    { "Rain Outside", { 7, 10, 0, 0 }, { -16.f, -30.f, -18.f, -18.f }, 0.45f, 0.f },
    { "Basement 50 Hz", { 3, 10, 0, 0 }, { -18.f, -32.f, -18.f, -18.f }, 0.3f, 0.f },
    { "Light Rain", { 7, 0, 0, 0 }, { -26.f, -18.f, -18.f, -18.f }, 0.4f, 0.f },
    { "Hard Rain", { 11, 7, 5, 0 }, { -16.f, -24.f, -30.f, -18.f }, 0.5f, 0.f },
    { "Window Rain", { 7, 2, 0, 0 }, { -18.f, -36.f, -18.f, -18.f }, 0.45f, 0.f },
    { "Rain on Wax", { 7, 8, 1, 0 }, { -20.f, -30.f, -34.f, -18.f }, 0.45f, 0.f },
    { "Vinyl Dust", { 8, 1, 0, 0 }, { -22.f, -30.f, -18.f, -18.f }, 0.4f, 0.f },
    { "Heavy Crackle", { 1, 8, 0, 0 }, { -16.f, -26.f, -18.f, -18.f }, 0.45f, 0.f },
    { "Tape Hiss", { 9, 0, 0, 0 }, { -20.f, -18.f, -18.f, -18.f }, 0.3f, 0.f },
    { "Worn Tape", { 9, 5, 3, 0 }, { -18.f, -32.f, -38.f, -18.f }, 0.35f, 0.f },
    { "Night Room", { 10, 2, 0, 0 }, { -24.f, -40.f, -18.f, -18.f }, 0.25f, 0.f },
    { "Between Stations", { 6, 2, 4, 0 }, { -18.f, -32.f, -36.f, -18.f }, 0.4f, 0.f },
    { "Studio Floor", { 2, 3, 10, 0 }, { -36.f, -42.f, -32.f, -18.f }, 0.2f, 0.f },
    { "SP Idle", { 2, 3, 4, 0 }, { -30.f, -44.f, -40.f, -18.f }, 0.25f, 1.f },
    { "60 Hz Basement", { 3, 5, 0, 0 }, { -18.f, -34.f, -18.f, -18.f }, 0.3f, 1.f },
    { "Pink Room", { 4, 10, 0, 0 }, { -22.f, -32.f, -18.f, -18.f }, 0.35f, 0.f },
    { "Brown Rumble", { 5, 0, 0, 0 }, { -18.f, -18.f, -18.f, -18.f }, 0.4f, 0.f },
    { "Attic", { 5, 1, 2, 10 }, { -28.f, -30.f, -36.f, -30.f }, 0.35f, 0.f },
    { "Fog", { 4, 6, 10, 0 }, { -24.f, -34.f, -32.f, -18.f }, 0.3f, 0.f },
    { "Wet Street", { 11, 5, 10, 0 }, { -18.f, -30.f, -28.f, -18.f }, 0.5f, 0.f },
    { "Needle Dust", { 1, 8, 4, 0 }, { -20.f, -26.f, -38.f, -18.f }, 0.4f, 0.f },
    { "Record Rain", { 7, 1, 4, 8 }, { -18.f, -34.f, -36.f, -32.f }, 0.45f, 0.f },
    { "Cassette Hum", { 2, 3, 9, 0 }, { -22.f, -30.f, -34.f, -18.f }, 0.35f, 0.f },
    { "City Wash", { 11, 6, 10, 4 }, { -26.f, -32.f, -28.f, -36.f }, 0.4f, 0.f },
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
    const juce::StringArray types { "Off", "Dust", "Hiss", "Hum", "Pink", "Brown", "Radio", "Rain", "Vinyl", "Tape", "Room", "Storm" };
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
    appliedSeed = (int) seed;
}

void BoomBapNoiseAudioProcessor::layerSample (int index, int type, float mainsHz, float& left, float& right)
{
    auto& layer = layers[index];
    auto next = [&layer] { return boom::white (layer.rng); };
    auto mono = [&] (float sample)
    {
        left = right = sample;
    };
    const float srF = (float) std::max (1.0, sr);

    switch (type)
    {
        case 1:
        {
            const float w = next();
            mono (w > 0.997f ? (w - 0.997f) * 30.f : w * 0.02f);
            return;
        }
        case 2:
            mono (next());
            return;
        case 3:
        {
            layer.phase += 6.2831853f * mainsHz / srF;
            if (layer.phase > 6.2831853f)
                layer.phase -= 6.2831853f;
            mono (std::sin (layer.phase) + 0.2f * std::sin (2.f * layer.phase) + 0.08f * std::sin (3.f * layer.phase));
            return;
        }
        case 4:
        {
            const float w = next();
            layer.pink = 0.97f * layer.pink + 0.03f * w;
            mono (layer.pink * 3.5f);
            return;
        }
        case 5:
            layer.brown = std::clamp (layer.brown * 0.98f + 0.05f * next(), -1.f, 1.f);
            mono (layer.brown);
            return;
        case 6:
        {
            const float w = next();
            layer.radio = layer.radio * 0.85f + w * 0.15f;
            mono ((w - layer.radio) * 1.5f);
            return;
        }
        case 7:
        case 11:
        {
            const bool storm = type == 11;
            const float hpCut = storm ? 450.f : 1400.f;
            const float lpCut = storm ? 4200.f : 6800.f;
            const float slow = 1.f - std::exp (-6.2831853f * hpCut / srF);
            const float fast = 1.f - std::exp (-6.2831853f * lpCut / srF);
            const float dropDecay = std::exp (-1.f / ((storm ? 0.016f : 0.0065f) * srF));
            const float driftA = 1.f - std::exp (-6.2831853f * 0.3f / srF);
            const float smallGate = storm ? 0.990f : 0.9955f;
            const float bigGate = storm ? 0.9988f : 0.9994f;
            layer.flutter += driftA * (next() - layer.flutter);
            const float drift = 0.78f + 0.22f * layer.flutter;

            auto channel = [&] (float& fastLp, float& slowLp, float& env, float& ping, float& phase)
            {
                const float n = next();
                const float gate = next();
                const float colour = std::abs (next());
                fastLp += fast * (n - fastLp);
                slowLp += slow * (n - slowLp);
                const float bed = (fastLp - slowLp) * (storm ? 0.7f : 0.42f);
                if (gate > bigGate)
                {
                    env = 0.75f + 0.25f * colour;
                    ping = (storm ? 280.f : 900.f) + colour * (storm ? 900.f : 2200.f);
                    phase = 0.f;
                }
                else if (gate > smallGate)
                {
                    env = std::max (env, 0.18f + 0.22f * colour);
                    ping = 2200.f + colour * 3600.f;
                }
                env *= dropDecay;
                phase += 6.2831853f * ping / srF;
                if (phase > 6.2831853f)
                    phase -= 6.2831853f;
                const float tick = env * (0.55f * n + 0.45f * std::sin (phase));
                return (bed + tick) * drift;
            };

            left = channel (layer.lpL, layer.hpL, layer.envL, layer.pingL, layer.phaseL);
            right = channel (layer.lpR, layer.hpR, layer.envR, layer.pingR, layer.phaseR);
            return;
        }
        case 8:
        {
            const float w = next();
            layer.pink = 0.992f * layer.pink + 0.012f * w;
            const float surface = layer.pink * 0.55f;
            const float gate = next();
            const float tick = next();
            const float side = next();
            const float crackleDecay = std::exp (-1.f / (0.0022f * srF));
            const float popDecay = std::exp (-1.f / (0.014f * srF));
            if (gate > 0.99972f)
                layer.pop = gate >= 0.f ? 0.9f : -0.9f;
            else if (gate > 0.9984f)
                layer.crackle = 0.35f + 0.5f * std::abs (gate);
            layer.crackle *= crackleDecay;
            layer.pop *= popDecay;
            layer.popLp += (1.f - std::exp (-6.2831853f * 700.f / srF)) * (layer.pop - layer.popLp);
            const float crack = layer.crackle * tick;
            left = surface + crack + layer.popLp * 1.6f;
            right = surface * 0.8f + layer.crackle * side + layer.popLp * 1.2f;
            return;
        }
        case 9:
        {
            const float w = next();
            const float hissA = 1.f - std::exp (-6.2831853f * 2200.f / srF);
            const float flutterA = 1.f - std::exp (-6.2831853f * 1.4f / srF);
            layer.hpL += hissA * (w - layer.hpL);
            layer.flutter += flutterA * (next() - layer.flutter);
            layer.brown = std::clamp (layer.brown * 0.996f + 0.015f * next(), -1.f, 1.f);
            const float hiss = (w - layer.hpL) * (0.85f + 0.15f * layer.flutter);
            mono (hiss * 0.55f + layer.brown * 0.12f);
            return;
        }
        case 10:
        {
            const float roomA = std::exp (-6.2831853f * 180.f / srF);
            layer.brown = std::clamp (layer.brown * roomA + 0.04f * next(), -1.f, 1.f);
            layer.brownR = std::clamp (layer.brownR * roomA + 0.04f * next(), -1.f, 1.f);
            left = layer.brown * 0.7f;
            right = layer.brownR * 0.7f;
            return;
        }
        default:
            left = right = 0.f;
            return;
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
        if (types[i] > 0)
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
        float noiseL = 0.f;
        float noiseR = 0.f;
        for (int layer = 0; layer < layerCount; ++layer)
            if (types[layer] > 0)
            {
                float sampleL = 0.f;
                float sampleR = 0.f;
                layerSample (layer, types[layer], mains, sampleL, sampleR);
                noiseL += sampleL * levels[layer];
                noiseR += sampleR * levels[layer];
            }
        noiseL *= scene;
        noiseR *= scene;
        const float srcL = left[i] * inGain;
        const float srcR = right[i] * inGain;
        const float rect = std::max (std::abs (srcL), std::abs (srcR));
        duckEnv += (rect - duckEnv) * (rect > duckEnv ? atk : rel);
        const float gain = 1.f - duck * std::clamp (duckEnv * 2.f, 0.f, 1.f);
        noiseL *= gain * mix;
        noiseR *= gain * mix;
        left[i] = (srcL + noiseL) * outGain;
        right[i] = (srcR + noiseR) * outGain;
    }
    finish();
}

void BoomBapNoiseAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

int BoomBapNoiseAudioProcessor::getFactoryPresetCount() const
{
    return (int) (sizeof (presets) / sizeof (presets[0]));
}

void BoomBapNoiseAudioProcessor::loadFactoryPreset (int index)
{
    program = std::clamp (index, 0, getFactoryPresetCount() - 1);
    const NoisePreset& preset = presets[program];
    for (int i = 0; i < layerCount; ++i)
    {
        setRaw (typeId (i).toRawUTF8(), (float) preset.type[i]);
        setRaw (levelId (i).toRawUTF8(), preset.level[i]);
    }
    setRaw ("nz.duck", preset.duck);
    setRaw ("nz.mains", preset.mains);
    setRaw ("nz.scene", 0.f);
    setRaw ("nz.input", 0.f);
    setRaw ("nz.mix", 1.f);
    setRaw ("nz.output", 0.f);
}

const juce::String BoomBapNoiseAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getFactoryPresetCount())
        return {};
    return presets[index].name;
}

void BoomBapNoiseAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", program, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapNoiseAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            program = juce::jlimit (0, getFactoryPresetCount() - 1, (int) state.getProperty ("program", program));
            apvts.replaceState (state);
        }
    }
    appliedSeed = -1;
}

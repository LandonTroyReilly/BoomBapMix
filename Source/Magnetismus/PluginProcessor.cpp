#include "PluginProcessor.h"

#include "Common/Music.h"

#include <cmath>

namespace
{
const char* programNames[] = {
    "Quiet Start", "Nickel Snare Edge", "Kobalt Break Glue",
    "Eisen Thick Drums", "VCA Bus", "Crushed Parallel"
};

juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout params;
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.input", 1 }, "Input",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.threshold", 1 }, "Threshold",
        juce::NormalisableRange<float> (-40.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.ratio", 1 }, "Ratio",
        juce::NormalisableRange<float> (1.f, 20.f, 0.1f), 2.f));
    params.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "mg.timing", 1 }, "Timing", 0, 9, 0));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.intensity", 1 }, "Flux",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mg.flux", 1 }, "Flux mode",
        juce::StringArray { "Nickel", "Kobalt", "Eisen" }, 0));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.makeup", 1 }, "Makeup",
        juce::NormalisableRange<float> (-12.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.output", 1 }, "Drive",
        juce::NormalisableRange<float> (-12.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.trim", 1 }, "Output",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mg.mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "mg.levelMatch", 1 }, "Level Match", false));
    return params;
}

float logDetent (float a, float b, int index)
{
    const float t = std::clamp (index, 0, 9) / 9.f;
    return std::exp (std::log (a) + t * (std::log (b) - std::log (a)));
}
}

BoomBapMagnetismusAudioProcessor::BoomBapMagnetismusAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "MG", layout())
{
}

void BoomBapMagnetismusAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    levelMatch.prepare (sampleRate);
    detector = 0.f;
    reduction = 0.f;
    memory = 0.f;
}

bool BoomBapMagnetismusAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BoomBapMagnetismusAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void BoomBapMagnetismusAudioProcessor::setCurrentProgram (int index)
{
    program = std::clamp (index, 0, getNumPrograms() - 1);
    setRaw ("mg.threshold", 0.f);
    setRaw ("mg.ratio", 2.f);
    setRaw ("mg.timing", 0.f);
    setRaw ("mg.intensity", 0.f);
    setRaw ("mg.flux", 0.f);
    setRaw ("mg.makeup", 0.f);
    setRaw ("mg.output", 0.f);
    setRaw ("mg.trim", 0.f);
    setRaw ("mg.mix", 1.f);
    if (program == 1)
    {
        setRaw ("mg.threshold", -16.f);
        setRaw ("mg.ratio", 4.f);
        setRaw ("mg.timing", 2.f);
        setRaw ("mg.intensity", 72.f);
        setRaw ("mg.output", 2.f);
        setRaw ("mg.makeup", 2.f);
    }
    else if (program == 2)
    {
        setRaw ("mg.threshold", -20.f);
        setRaw ("mg.ratio", 3.f);
        setRaw ("mg.timing", 5.f);
        setRaw ("mg.intensity", 60.f);
        setRaw ("mg.flux", 1.f);
        setRaw ("mg.makeup", 2.f);
    }
    else if (program == 3)
    {
        setRaw ("mg.threshold", -18.f);
        setRaw ("mg.ratio", 3.f);
        setRaw ("mg.timing", 8.f);
        setRaw ("mg.intensity", 55.f);
        setRaw ("mg.flux", 2.f);
        setRaw ("mg.makeup", 1.f);
    }
    else if (program == 4)
    {
        setRaw ("mg.threshold", -12.f);
        setRaw ("mg.ratio", 2.f);
        setRaw ("mg.timing", 6.f);
    }
    else if (program == 5)
    {
        setRaw ("mg.threshold", -28.f);
        setRaw ("mg.ratio", 8.f);
        setRaw ("mg.timing", 1.f);
        setRaw ("mg.intensity", 80.f);
        setRaw ("mg.output", 4.f);
        setRaw ("mg.mix", 0.5f);
    }
}

const juce::String BoomBapMagnetismusAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return {};
    return programNames[index];
}

void BoomBapMagnetismusAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    const float inGain = boom::dbToGain (apvts.getRawParameterValue ("mg.input")->load());
    const float mix = apvts.getRawParameterValue ("mg.mix")->load();
    const int n = buffer.getNumSamples();
    juce::AudioBuffer<float> dry (2, n);
    dry.copyFrom (0, 0, buffer, 0, 0, n);
    dry.copyFrom (1, 0, buffer, 1, 0, n);
    const bool match = apvts.getRawParameterValue ("mg.levelMatch")->load() > 0.5f;
    if (mix <= 1.0e-5f)
    {
        if (inGain != 1.f)
            buffer.applyGain (inGain);
        levelMatch.apply (buffer.getWritePointer (0), buffer.getWritePointer (1),
                          dry.getReadPointer (0), dry.getReadPointer (1),
                          n, match, inGain);
        return;
    }

    const float threshold = apvts.getRawParameterValue ("mg.threshold")->load();
    const float ratio = std::max (1.f, apvts.getRawParameterValue ("mg.ratio")->load());
    const int timing = (int) std::lround (apvts.getRawParameterValue ("mg.timing")->load());
    const float intensity = apvts.getRawParameterValue ("mg.intensity")->load();
    const int flux = (int) std::lround (apvts.getRawParameterValue ("mg.flux")->load());
    const float makeup = apvts.getRawParameterValue ("mg.makeup")->load();
    const float output = apvts.getRawParameterValue ("mg.output")->load();
    const float trim = apvts.getRawParameterValue ("mg.trim")->load();
    const float attackMs = logDetent (7.f, 1300.f, timing);
    const float releaseMs = logDetent (11.f, 4500.f, timing);
    const float detectC = 1.f - std::exp (-1.f / (0.0003f * (float) sr));
    const float atkC = 1.f - std::exp (-1.f / (attackMs * 0.001f * (float) sr));
    const float relC = 1.f - std::exp (-1.f / (releaseMs * 0.001f * (float) sr));
    const float windowMs = flux == 0 ? 1.5f : flux == 1 ? 8.f : 28.f;
    const float fluxC = 1.f - std::exp (-1.f / (windowMs * 0.001f * (float) sr));
    const float makeupGain = boom::dbToGain (makeup);
    const float driveGain = boom::dbToGain (output);
    const float trimGain = boom::dbToGain (trim);
    const bool colour = intensity > 1.0e-3f || std::abs (output) > 1.0e-3f;
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float dryL = left[i] * inGain;
        const float dryR = right[i] * inGain;
        const float rect = std::max (std::abs (dryL), std::abs (dryR));
        detector += (rect - detector) * detectC;
        const float inDb = 20.f * std::log10 (detector + 1.0e-8f);
        float over = inDb - threshold;
        constexpr float knee = 3.f;
        if (over <= -knee * 0.5f)
            over = 0.f;
        else if (over < knee * 0.5f)
        {
            const float x = over + knee * 0.5f;
            over = x * x / (2.f * knee);
        }
        const float target = over * (1.f - 1.f / ratio);
        reduction += (target - reduction) * (target > reduction ? atkC : relC);
        if (reduction < 0.f)
            reduction = 0.f;
        const bool moving = reduction > 1.0e-4f || std::abs (makeup) > 1.0e-3f || std::abs (trim) > 1.0e-3f;
        if (! colour && ! moving && target < 1.0e-4f)
        {
            if (inGain != 1.f)
            {
                left[i] = dryL;
                right[i] = dryR;
            }
            continue;
        }

        const float gain = boom::dbToGain (-reduction);
        float wetL = dryL * gain * makeupGain;
        float wetR = dryR * gain * makeupGain;
        const float linked = 0.5f * (wetL + wetR);
        memory += (linked - memory) * fluxC;
        if (colour)
        {
            const float amt = intensity / 100.f;
            auto shape = [&] (float sample)
            {
                const float driven = (sample * driveGain + memory * amt * 3.f) * (1.f + amt);
                return std::tanh (driven);
            };
            wetL = shape (wetL);
            wetR = shape (wetR);
        }
        wetL *= trimGain;
        wetR *= trimGain;
        if (mix >= 0.999f)
        {
            left[i] = wetL;
            right[i] = wetR;
        }
        else
        {
            left[i] = dryL * (1.f - mix) + wetL * mix;
            right[i] = dryR * (1.f - mix) + wetR * mix;
        }
    }
    reductionDb.store (reduction);
    levelMatch.apply (buffer.getWritePointer (0), buffer.getWritePointer (1),
                      dry.getReadPointer (0), dry.getReadPointer (1),
                      n, match, inGain * trimGain);
}

void BoomBapMagnetismusAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapMagnetismusAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

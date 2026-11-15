#include "PluginProcessor.h"

#include "Common/Music.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout params;
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sy.brightness", 1 }, "Brightness",
        juce::NormalisableRange<float> (0.25f, 2.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sy.noise", 1 }, "Noise",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sy.input", 1 }, "Input",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sy.mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sy.output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "sy.levelMatch", 1 }, "Level Match", false));
    return params;
}

float additive (const float* partials, float* phase, int note, float brightness, float noiseMix, uint32_t& noiseState, double sampleRate)
{
    const float base = boom::midiToHz ((float) note);
    float y = 0.f;
    for (int k = 0; k < 8; ++k)
    {
        const float freq = base * (float) (k + 1);
        if (freq >= (float) sampleRate * 0.45f)
            break;
        const float amp = partials[k] * std::pow (brightness, (float) k);
        y += amp * std::sin (phase[k]);
        phase[k] += 6.2831853f * freq / (float) sampleRate;
    }
    if (noiseMix > 0.f)
        y += noiseMix * 0.15f * boom::white (noiseState);
    return y * 0.2f;
}
}

BoomBapSampleSynthAudioProcessor::BoomBapSampleSynthAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "SY", layout())
{
}

void BoomBapSampleSynthAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void BoomBapSampleSynthAudioProcessor::setCurrentProgram (int index)
{
    program = std::clamp (index, 0, getNumPrograms() - 1);
    const float brightness[] = { 1.f, 0.4f, 1.75f, 0.85f, 1.1f, 1.55f };
    const float noise[] = { 0.f, 0.f, 0.05f, 0.4f, 0.22f, 0.f };
    setRaw ("sy.brightness", brightness[program]);
    setRaw ("sy.noise", noise[program]);
}

const juce::String BoomBapSampleSynthAudioProcessor::getProgramName (int index)
{
    static const char* names[] = { "Neutral", "Dark", "Bright", "Dust", "Soft hiss", "Thin" };
    if (index < 0 || index >= getNumPrograms())
        return {};
    return names[index];
}

void BoomBapSampleSynthAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    levelMatch.prepare (sampleRate);
    voiceOn = false;
    releasing = false;
    voiceAge = 0;
}

bool BoomBapSampleSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    const auto input = layouts.getMainInputChannelSet();
    return output == juce::AudioChannelSet::stereo()
        && (input.isDisabled() || input == juce::AudioChannelSet::stereo());
}

void BoomBapSampleSynthAudioProcessor::analyseOneShot (const float* samples, int numSamples, double sampleRate)
{
    const auto fit = boom::fitHarmonics (samples, numSamples, sampleRate);
    if (fit.rootHz <= 0.f)
        return;
    rootHz = fit.rootHz;
    for (int i = 0; i < 8; ++i)
        partials[i] = fit.partial[i];
    midiNote = std::clamp ((int) std::lround (boom::hzToMidi (rootHz)), 0, 127);
}

int BoomBapSampleSynthAudioProcessor::transcribe (const float* samples, int numSamples, double sampleRate, int& midi) const
{
    const auto pitch = boom::estimateYin (samples, numSamples, sampleRate);
    if (pitch.hz < 40.f || pitch.confidence < 0.2f)
    {
        midi = 0;
        return 0;
    }
    midi = std::clamp ((int) std::lround (boom::hzToMidi (pitch.hz)), 0, 127);
    return 1;
}

void BoomBapSampleSynthAudioProcessor::renderFit (juce::AudioBuffer<float>& buffer, int note, double sampleRate) const
{
    const float brightness = apvts.getRawParameterValue ("sy.brightness")->load();
    const float noise = apvts.getRawParameterValue ("sy.noise")->load();
    float localPhase[8] {};
    uint32_t noiseState = 1;
    const int atk = std::max (1, (int) std::lround (0.005 * sampleRate));
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float env = i < atk ? (float) i / (float) atk : 1.f;
        const float y = additive (partials, localPhase, note, brightness, noise, noiseState, sampleRate) * env;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, y);
    }
}

bool BoomBapSampleSynthAudioProcessor::exportMidi (const juce::File& file) const
{
    juce::MidiMessageSequence sequence;
    sequence.addEvent (juce::MidiMessage::tempoMetaEvent (666666), 0.0);
    sequence.addEvent (juce::MidiMessage::noteOn (1, midiNote, (juce::uint8) 100), 0.0);
    sequence.addEvent (juce::MidiMessage::noteOff (1, midiNote), 1920.0);
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote (960);
    midi.addTrack (sequence);
    file.deleteFile();
    juce::FileOutputStream stream (file);
    if (! stream.openedOk())
        return false;
    return midi.writeTo (stream);
}

bool BoomBapSampleSynthAudioProcessor::exportWav (const juce::File& file, double sampleRate)
{
    juce::AudioBuffer<float> buffer (1, (int) std::lround (sampleRate));
    renderFit (buffer, midiNote, sampleRate);
    juce::WavAudioFormat format;
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);
    if (! fileStream->openedOk())
        return false;
    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);
    auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                    .withSampleRate (sampleRate)
                                                    .withNumChannels (1)
                                                    .withBitsPerSample (24));
    if (writer == nullptr)
        return false;
    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

void BoomBapSampleSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (buffer.getNumChannels() < 1)
        return;

    for (const auto meta : midi)
    {
        const auto message = meta.getMessage();
        if (message.isNoteOn())
        {
            voiceOn = true;
            releasing = false;
            voiceNote = message.getNoteNumber();
            voiceAge = 0;
            for (float& value : phase)
                value = 0.f;
        }
        else if (message.isNoteOff() && message.getNoteNumber() == voiceNote)
            releasing = true;
    }

    if (! voiceOn)
        return;

    const float brightness = apvts.getRawParameterValue ("sy.brightness")->load();
    const float noise = apvts.getRawParameterValue ("sy.noise")->load();
    uint32_t noiseState = 1u + (uint32_t) voiceNote;
    const int atk = std::max (1, (int) std::lround (0.005 * sr));
    const int rel = std::max (1, (int) std::lround (0.080 * sr));
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float env = voiceAge < atk ? (float) voiceAge / (float) atk : 1.f;
        if (releasing)
        {
            const int age = voiceAge - atk;
            env *= std::max (0.f, 1.f - (float) std::max (0, age) / (float) rel);
            if (age > rel)
                voiceOn = false;
        }
        const float y = voiceOn ? additive (partials, phase, voiceNote, brightness, noise, noiseState, sr) * env : 0.f;
        left[i] = y;
        right[i] = y;
        ++voiceAge;
    }
    const bool match = apvts.getRawParameterValue ("sy.levelMatch")->load() > 0.5f;
    levelMatch.applyGenerated (left, right, buffer.getNumSamples(), match);
    const float level = boom::dbToGain (apvts.getRawParameterValue ("sy.input")->load())
                      * apvts.getRawParameterValue ("sy.mix")->load()
                      * boom::dbToGain (apvts.getRawParameterValue ("sy.output")->load());
    if (level != 1.f)
        buffer.applyGain (level);
}

void BoomBapSampleSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("sy.root", rootHz, nullptr);
    state.setProperty ("sy.midi", midiNote, nullptr);
    for (int i = 0; i < 8; ++i)
        state.setProperty ("sy.p" + juce::String (i), partials[i], nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapSampleSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.hasProperty ("sy.root"))
            rootHz = (float) state.getProperty ("sy.root");
        if (state.hasProperty ("sy.midi"))
            midiNote = (int) state.getProperty ("sy.midi");
        for (int i = 0; i < 8; ++i)
            if (state.hasProperty ("sy.p" + juce::String (i)))
                partials[i] = (float) state.getProperty ("sy.p" + juce::String (i));
        apvts.replaceState (state);
    }
}

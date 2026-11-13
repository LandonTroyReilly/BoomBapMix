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
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sm.role", 1 }, "Role",
        juce::StringArray { "Complement", "Find Similar", "Drum Fit" }, 1));
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sm.key", 1 }, "Key",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sm.bpm", 1 }, "BPM",
        juce::NormalisableRange<float> (40.f, 200.f, 0.1f), 90.f));
    params.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "sm.transpose", 1 }, "Transpose", -6, 6, 0));
    params.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "sm.audition", 1 }, "Audition", false));
    return params;
}
}

BoomBapSampleMatchAudioProcessor::BoomBapSampleMatchAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "SM", layout())
{
}

void BoomBapSampleMatchAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    cursor = 0.0;
}

bool BoomBapSampleMatchAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    const auto side = layouts.getChannelSet (true, 1);
    return side.isDisabled() || side == juce::AudioChannelSet::stereo();
}

int BoomBapSampleMatchAudioProcessor::scanFolder (const juce::File& folder)
{
    entries.clear();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    juce::Array<juce::File> found;
    folder.findChildFiles (found, juce::File::findFiles, true, "*");
    const int queryPc = (int) std::lround (apvts.getRawParameterValue ("sm.key")->load());
    const float queryBpm = apvts.getRawParameterValue ("sm.bpm")->load();
    const int role = (int) std::lround (apvts.getRawParameterValue ("sm.role")->load());

    for (const auto& file : found)
    {
        if ((int) entries.size() >= 2000)
            break;
        const auto ext = file.getFileExtension().toLowerCase();
        if (ext != ".wav" && ext != ".aif" && ext != ".aiff" && ext != ".flac")
            continue;
        if (file.getSize() > 40 * 1024 * 1024)
            continue;
        ++reads;
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples <= 0)
            continue;
        const int n = (int) std::min<juce::int64> (reader->lengthInSamples, (juce::int64) std::lround (reader->sampleRate * 2.0));
        juce::AudioBuffer<float> buffer ((int) reader->numChannels, n);
        reader->read (&buffer, 0, n, 0, true, true);
        std::vector<float> mono ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            float sum = 0.f;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                sum += buffer.getSample (ch, i);
            mono[(size_t) i] = sum / (float) std::max (1, buffer.getNumChannels());
        }
        const auto key = boom::estimateKey (mono.data(), n, reader->sampleRate);
        Entry entry;
        entry.path = file.getFullPathName();
        entry.pitchClass = key.pitchClass;
        entry.bpm = queryBpm;
        const double seconds = (double) reader->lengthInSamples / reader->sampleRate;
        if (seconds > 0.4 && seconds < 16.0)
        {
            const float implied = (float) (60.0 * 4.0 / seconds);
            if (implied >= 40.f && implied <= 200.f)
                entry.bpm = implied;
        }
        entry.shift = queryPc - entry.pitchClass;
        while (entry.shift > 6)
            entry.shift -= 12;
        while (entry.shift < -6)
            entry.shift += 12;
        entry.score = boom::matchScore (queryPc, entry.pitchClass, queryBpm, entry.bpm);
        if (role == 0 && std::abs (entry.shift) >= 3 && std::abs (entry.shift) <= 7)
            entry.score = std::min (1.f, entry.score + 0.05f);
        if (role == 2 && seconds < 2.0)
            entry.score = std::min (1.f, entry.score + 0.05f);
        entries.push_back (entry);
    }

    std::sort (entries.begin(), entries.end(), [] (const Entry& a, const Entry& b) { return a.score > b.score; });
    return (int) entries.size();
}

juce::String BoomBapSampleMatchAudioProcessor::entryPath (int index) const
{
    return index >= 0 && index < (int) entries.size() ? entries[(size_t) index].path : juce::String();
}

float BoomBapSampleMatchAudioProcessor::entryScore (int index) const
{
    return index >= 0 && index < (int) entries.size() ? entries[(size_t) index].score : 0.f;
}

juce::String BoomBapSampleMatchAudioProcessor::entryText (int index) const
{
    if (index < 0 || index >= (int) entries.size())
        return {};
    const auto& entry = entries[(size_t) index];
    const juce::String shift = (entry.shift > 0 ? "+" : "") + juce::String (entry.shift);
    return boom::pitchName (entry.pitchClass) + juce::String (" · ") + shift + " st · "
         + juce::String (entry.bpm, 0) + " BPM · " + juce::String (juce::roundToInt (entry.score * 100.f));
}

bool BoomBapSampleMatchAudioProcessor::loadPreview (int index)
{
    if (index < 0 || index >= (int) entries.size())
        return false;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    ++reads;
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (juce::File (entries[(size_t) index].path)));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;
    const int n = (int) std::min<juce::int64> (reader->lengthInSamples, 48000 * 30);
    juce::AudioBuffer<float> buffer ((int) reader->numChannels, n);
    reader->read (&buffer, 0, n, 0, true, true);
    const int slot = previewSlot.load() == 0 ? 1 : 0;
    preview[slot].resize ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        float sum = 0.f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            sum += buffer.getSample (ch, i);
        preview[slot][(size_t) i] = sum / (float) std::max (1, buffer.getNumChannels());
    }
    cursor = 0.0;
    previewSlot.store (slot);
    return true;
}

void BoomBapSampleMatchAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;
    if (apvts.getRawParameterValue ("sm.audition")->load() < 0.5f)
        return;
    const int slot = previewSlot.load();
    if (slot < 0 || preview[slot].empty())
        return;

    const auto& data = preview[slot];
    const float semis = apvts.getRawParameterValue ("sm.transpose")->load();
    const double rate = std::pow (2.0, (double) semis / 12.0);
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const int index = (int) cursor;
        const float frac = (float) (cursor - (double) index);
        const int next = (index + 1) % (int) data.size();
        const float y = data[(size_t) index] * (1.f - frac) + data[(size_t) next] * frac;
        left[i] = y;
        right[i] = y;
        cursor += rate;
        if (cursor >= (double) data.size())
            cursor -= (double) data.size();
    }
}

void BoomBapSampleMatchAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapSampleMatchAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

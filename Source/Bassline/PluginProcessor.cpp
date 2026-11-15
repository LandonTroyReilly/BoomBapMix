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
        juce::ParameterID { "bl.family", 1 }, "Groove",
        juce::StringArray { "Follow the sample", "Kick pocket", "Root and answer", "Soul pocket", "Sparse pedal", "Filtered sample double" }, 1));
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "bl.swing", 1 }, "Swing",
        juce::StringArray { "Straight", "MPC swing", "Follow loop" }, 0));
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "bl.sound", 1 }, "Sound",
        juce::StringArray { "Sine", "Triangle", "Filtered" }, 0));
    params.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "bl.take", 1 }, "Take", 0, 2, 0));
    params.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "bl.seed", 1 }, "Seed", 1, 99999, 1));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bl.bpm", 1 }, "BPM",
        juce::NormalisableRange<float> (40.f, 200.f, 0.1f), 90.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bl.input", 1 }, "Input",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bl.mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bl.output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "bl.bars", 1 }, "Bars", 1, 8, 2));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.audition", 1 }, "Audition", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.capture", 1 }, "Capture", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.lockKey", 1 }, "Lock key", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.lockGroove", 1 }, "Lock groove", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.lockNotes", 1 }, "Lock notes", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.lockKick", 1 }, "Lock kick", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.lockSound", 1 }, "Lock sound", false));
    params.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bl.levelMatch", 1 }, "Level Match", false));
    return params;
}

int tickFor (int bar, int sixteenth, int swing)
{
    const int barTick = bar * 3840;
    if (swing == 1 && (sixteenth % 2) == 1)
        return barTick + (sixteenth / 2) * 480 + (int) std::lround (0.57 * 480.0);
    return barTick + sixteenth * 240;
}

float oscillator (int sound, float phase, float& lowpass)
{
    const float sine = std::sin (phase);
    if (sound == 1)
    {
        float wrapped = phase / 6.2831853f;
        wrapped -= std::floor (wrapped);
        return 4.f * std::abs (wrapped - 0.5f) - 1.f;
    }
    if (sound == 2)
    {
        lowpass += (sine - lowpass) * 0.08f;
        return lowpass;
    }
    return sine;
}
}

BoomBapBasslineAudioProcessor::BoomBapBasslineAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "BL", layout())
{
}

void BoomBapBasslineAudioProcessor::setCurrentProgram (int index)
{
    program = std::clamp (index, 0, getNumPrograms() - 1);
    setRaw ("bl.family", 1.f);
    setRaw ("bl.swing", 1.f);
    setRaw ("bl.sound", 0.f);
    setRaw ("bl.bpm", 90.f);
    setRaw ("bl.bars", 2.f);
    if (program == 1)
    {
        setRaw ("bl.family", 3.f);
        setRaw ("bl.sound", 1.f);
        setRaw ("bl.bpm", 86.f);
    }
    else if (program == 2)
    {
        setRaw ("bl.family", 4.f);
        setRaw ("bl.swing", 0.f);
        setRaw ("bl.bpm", 80.f);
        setRaw ("bl.bars", 4.f);
    }
    else if (program == 3)
    {
        setRaw ("bl.family", 5.f);
        setRaw ("bl.swing", 2.f);
        setRaw ("bl.sound", 2.f);
        setRaw ("bl.bpm", 93.f);
    }
    else if (program == 4)
    {
        setRaw ("bl.family", 2.f);
        setRaw ("bl.swing", 0.f);
        setRaw ("bl.sound", 1.f);
        setRaw ("bl.bpm", 96.f);
    }
    else if (program == 5)
    {
        setRaw ("bl.family", 0.f);
        setRaw ("bl.swing", 2.f);
        setRaw ("bl.bpm", 90.f);
    }
}

const juce::String BoomBapBasslineAudioProcessor::getProgramName (int index)
{
    static const char* names[] = {
        "Kick pocket", "Soul pocket", "Sparse pedal",
        "Filtered double", "Root and answer", "Follow the sample"
    };
    if (index < 0 || index >= getNumPrograms())
        return {};
    return names[index];
}

void BoomBapBasslineAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    levelMatch.prepare (sampleRate);
    capture.assign ((size_t) std::lround (sampleRate * 8.0), 0.f);
    capturePos = 0;
    playingNote = -1;
}

bool BoomBapBasslineAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

float BoomBapBasslineAudioProcessor::raw (const char* id) const
{
    return apvts.getRawParameterValue (id)->load();
}

bool BoomBapBasslineAudioProcessor::flag (const char* id) const
{
    return raw (id) > 0.5f;
}

int BoomBapBasslineAudioProcessor::takeIndex() const
{
    return std::clamp ((int) std::lround (raw ("bl.take")), 0, 2);
}

void BoomBapBasslineAudioProcessor::setRaw (const char* id, float value)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

const BoomBapBasslineAudioProcessor::Note* BoomBapBasslineAudioProcessor::notesFor (int index, int& count) const
{
    const int take = std::clamp (index, 0, 2);
    count = (int) takes[(size_t) take].size();
    return count > 0 ? takes[(size_t) take].data() : nullptr;
}

int BoomBapBasslineAudioProcessor::noteCount() const
{
    return (int) takes[(size_t) takeIndex()].size();
}

int BoomBapBasslineAudioProcessor::noteMidi (int index) const
{
    const auto& notes = takes[(size_t) takeIndex()];
    return index >= 0 && index < (int) notes.size() ? notes[(size_t) index].midi : 0;
}

int BoomBapBasslineAudioProcessor::noteStart (int index) const
{
    const auto& notes = takes[(size_t) takeIndex()];
    return index >= 0 && index < (int) notes.size() ? notes[(size_t) index].startTick : 0;
}

int BoomBapBasslineAudioProcessor::noteVelocity (int index) const
{
    const auto& notes = takes[(size_t) takeIndex()];
    return index >= 0 && index < (int) notes.size() ? notes[(size_t) index].velocity : 0;
}

void BoomBapBasslineAudioProcessor::rebuild()
{
    const int bars = std::clamp ((int) std::lround (raw ("bl.bars")), 1, 8);
    const int family = std::clamp ((int) std::lround (raw ("bl.family")), 0, 5);
    const int swing = std::clamp ((int) std::lround (raw ("bl.swing")), 0, 2);
    const int seed = std::max (1, (int) std::lround (raw ("bl.seed")));
    const bool kickLock = flag ("bl.lockKick");

    for (int take = 0; take < 3; ++take)
    {
        int sixteenths[8];
        int count = 0;
        const bool kickGrid = kickLock || family == 1;
        if (kickGrid)
        {
            sixteenths[count++] = 0;
            sixteenths[count++] = 8;
        }
        else if (family == 3)
        {
            sixteenths[count++] = 3;
            sixteenths[count++] = 7;
            sixteenths[count++] = 11;
            sixteenths[count++] = 15;
        }
        else if (family == 4)
            sixteenths[count++] = 0;
        else
        {
            sixteenths[count++] = 0;
            sixteenths[count++] = 4;
            sixteenths[count++] = 8;
            sixteenths[count++] = 12;
        }
        if (take == 1 && count > 1)
            count = 1;

        boom::Rng rng ((uint32_t) seed + (uint32_t) take * 17u);
        auto& dest = takes[(size_t) take];
        dest.clear();
        for (int bar = 0; bar < bars; ++bar)
        {
            for (int i = 0; i < count; ++i)
            {
                Note note;
                int degree = 0;
                if (family == 2 && (i % 2) == 1)
                    degree = 7;
                if (take == 2 && (i % 2) == 1)
                    degree = 12;
                note.midi = std::clamp (rootMidi + degree, 24, 84);
                note.startTick = tickFor (bar, sixteenths[i], swing);
                if (take > 0 && ! kickLock)
                    note.startTick += (int) std::lround ((rng.uni() * 2.f - 1.f) * 20.f);
                note.lengthTick = family == 4 ? 1440 : family == 3 ? 140 : 220;
                note.velocity = 80 + (int) std::lround (rng.uni() * 40.f);
                if ((int) dest.size() < 64)
                    dest.push_back (note);
            }
        }
    }
    publish();
}

void BoomBapBasslineAudioProcessor::publish()
{
    const int next = 1 - publishedIndex.load();
    auto& slot = published[next];
    const auto& notes = takes[(size_t) takeIndex()];
    slot.count = std::min (64, (int) notes.size());
    for (int i = 0; i < slot.count; ++i)
        slot.notes[i] = notes[(size_t) i];
    slot.bpm = std::clamp (raw ("bl.bpm"), 40.f, 200.f);
    publishedIndex.store (next);
}

void BoomBapBasslineAudioProcessor::analyseLoop (const float* samples, int numSamples, double sampleRate)
{
    if (samples != nullptr && numSamples > 512 && sampleRate > 1000.0)
    {
        const int use = std::min (numSamples, (int) std::lround (sampleRate * 2.0));
        const auto pitch = boom::estimateYin (samples, use, sampleRate);
        const auto key = boom::estimateKey (samples, use, sampleRate);
        if (! flag ("bl.lockKey"))
        {
            if (key.confidence > 0.f)
                pitchClass = key.pitchClass;
            else if (pitch.hz > 0.f)
                pitchClass = boom::wrapPc ((int) std::lround (boom::hzToMidi (pitch.hz)));
            if (pitch.hz > 0.f)
            {
                float midi = boom::hzToMidi (pitch.hz);
                tuningCents = (midi - std::round (midi)) * 100.f;
                while (midi > 48.f)
                    midi -= 12.f;
                while (midi < 33.f)
                    midi += 12.f;
                rootMidi = (int) std::lround (midi);
            }
        }
    }
    if (! flag ("bl.lockNotes"))
        rebuild();
    else
        publish();
}

void BoomBapBasslineAudioProcessor::randomise()
{
    const int seed = std::max (1, (int) std::lround (raw ("bl.seed")));
    setRaw ("bl.seed", (float) ((seed * 17 + 41) % 99991 + 1));
    if (! flag ("bl.lockNotes") && ! flag ("bl.lockGroove"))
        setRaw ("bl.family", (float) (((int) std::lround (raw ("bl.family")) + 1) % 6));
    if (! flag ("bl.lockNotes") && ! flag ("bl.lockSound"))
        setRaw ("bl.sound", (float) (((int) std::lround (raw ("bl.sound")) + 1) % 3));
    if (! flag ("bl.lockNotes"))
        rebuild();
}

void BoomBapBasslineAudioProcessor::renderAudition (juce::AudioBuffer<float>& buffer, double sampleRate) const
{
    const float bpm = std::clamp (raw ("bl.bpm"), 40.f, 200.f);
    const int sound = std::clamp ((int) std::lround (raw ("bl.sound")), 0, 2);
    const double samplesPerTick = sampleRate * 60.0 / (double) bpm / 960.0;
    const int atk = std::max (1, (int) std::lround (0.008 * sampleRate));
    const int rel = std::max (1, (int) std::lround (0.080 * sampleRate));
    int count = 0;
    const Note* notes = notesFor (takeIndex(), count);
    float phase = 0.f;
    float filterState = 0.f;
    int current = -1;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const int tick = (int) (i / samplesPerTick);
        int found = -1;
        for (int n = 0; n < count; ++n)
            if (tick >= notes[n].startTick && tick < notes[n].startTick + notes[n].lengthTick)
                found = n;
        float y = 0.f;
        if (found >= 0)
        {
            if (found != current)
            {
                phase = 0.f;
                current = found;
            }
            const int startSample = (int) std::lround (notes[found].startTick * samplesPerTick);
            const int endSample = (int) std::lround ((notes[found].startTick + notes[found].lengthTick) * samplesPerTick);
            const int age = i - startSample;
            float env = age < atk ? (float) age / (float) atk : 1.f;
            const int remain = endSample - i;
            if (remain < rel)
                env *= std::max (0.f, (float) remain / (float) rel);
            const float hz = boom::midiToHz ((float) notes[found].midi);
            y = oscillator (sound, phase, filterState) * env * (notes[found].velocity / 127.f);
            phase += 6.2831853f * hz / (float) sampleRate;
        }
        else
            current = -1;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, y);
    }
}

bool BoomBapBasslineAudioProcessor::exportMidi (const juce::File& file)
{
    int count = 0;
    const Note* notes = notesFor (takeIndex(), count);
    juce::MidiMessageSequence sequence;
    const int bpm = std::clamp ((int) std::lround (raw ("bl.bpm")), 40, 200);
    sequence.addEvent (juce::MidiMessage::tempoMetaEvent (60000000 / bpm), 0.0);
    sequence.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    for (int i = 0; i < count; ++i)
    {
        sequence.addEvent (juce::MidiMessage::noteOn (1, notes[i].midi, (juce::uint8) notes[i].velocity), notes[i].startTick);
        sequence.addEvent (juce::MidiMessage::noteOff (1, notes[i].midi), notes[i].startTick + notes[i].lengthTick);
    }
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote (960);
    midi.addTrack (sequence);
    file.deleteFile();
    juce::FileOutputStream stream (file);
    ++reads;
    if (! stream.openedOk())
        return false;
    return midi.writeTo (stream);
}

bool BoomBapBasslineAudioProcessor::exportWav (const juce::File& file, double sampleRate)
{
    const float bpm = std::clamp (raw ("bl.bpm"), 40.f, 200.f);
    const int bars = std::clamp ((int) std::lround (raw ("bl.bars")), 1, 8);
    const int n = std::max (1, (int) std::lround (sampleRate * (double) bars * 4.0 * 60.0 / (double) bpm));
    juce::AudioBuffer<float> buffer (1, n);
    renderAudition (buffer, sampleRate);
    juce::WavAudioFormat format;
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);
    ++reads;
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

void BoomBapBasslineAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    const float inGain = boom::dbToGain (raw ("bl.input"));
    const float outGain = boom::dbToGain (raw ("bl.output"));
    const float mix = raw ("bl.mix");
    const int n = buffer.getNumSamples();
    juce::AudioBuffer<float> dry (2, n);
    dry.copyFrom (0, 0, buffer, 0, 0, n);
    dry.copyFrom (1, 0, buffer, 1, 0, n);
    const bool match = flag ("bl.levelMatch");
    auto finish = [&]
    {
        levelMatch.apply (buffer.getWritePointer (0), buffer.getWritePointer (1),
                          dry.getReadPointer (0), dry.getReadPointer (1),
                          n, match, inGain * outGain);
    };
    auto passThrough = [&] {
        const float gain = inGain * outGain;
        if (gain != 1.f)
            buffer.applyGain (gain);
    };

    if (flag ("bl.capture") && capturePos + buffer.getNumSamples() < (int) capture.size())
    {
        auto* left = buffer.getReadPointer (0);
        auto* right = buffer.getReadPointer (1);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            capture[(size_t) capturePos++] = 0.5f * (left[i] + right[i]);
    }

    if (! flag ("bl.audition"))
    {
        passThrough();
        finish();
        return;
    }

    auto* head = getPlayHead();
    if (head == nullptr)
    {
        passThrough();
        finish();
        return;
    }
    const auto position = head->getPosition();
    if (! position || ! position->getIsPlaying() || ! position->getPpqPosition())
    {
        passThrough();
        finish();
        return;
    }

    const int slot = publishedIndex.load();
    const auto& set = published[slot];
    const double startPpq = *position->getPpqPosition();
    const double samplesPerTick = sr * 60.0 / (double) set.bpm / 960.0;
    const int origin = (int) std::lround (startPpq * 960.0);
    const int blockTicks = std::max (1, (int) std::lround (buffer.getNumSamples() / samplesPerTick));
    const int sound = std::clamp ((int) std::lround (raw ("bl.sound")), 0, 2);
    const int atk = std::max (1, (int) std::lround (0.008 * sr));
    const int rel = std::max (1, (int) std::lround (0.080 * sr));

    for (int n = 0; n < set.count; ++n)
    {
        const int start = set.notes[n].startTick;
        const int end = start + set.notes[n].lengthTick;
        if (start >= origin && start < origin + blockTicks)
        {
            const int offset = std::clamp ((int) std::lround ((start - origin) * samplesPerTick), 0, buffer.getNumSamples() - 1);
            midi.addEvent (juce::MidiMessage::noteOn (1, set.notes[n].midi, (juce::uint8) set.notes[n].velocity), offset);
        }
        if (end >= origin && end < origin + blockTicks)
        {
            const int offset = std::clamp ((int) std::lround ((end - origin) * samplesPerTick), 0, buffer.getNumSamples() - 1);
            midi.addEvent (juce::MidiMessage::noteOff (1, set.notes[n].midi), offset);
        }
    }

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const int tick = origin + (int) (i / samplesPerTick);
        int found = -1;
        for (int n = 0; n < set.count; ++n)
            if (tick >= set.notes[n].startTick && tick < set.notes[n].startTick + set.notes[n].lengthTick)
                found = n;
        if (found < 0)
        {
            playingNote = -1;
            left[i] *= inGain * outGain;
            right[i] *= inGain * outGain;
            continue;
        }
        if (found != playingNote)
        {
            playingNote = found;
            noteAge = 0;
            oscPhase = 0.f;
        }
        const int endSample = (int) std::lround (set.notes[found].lengthTick * samplesPerTick);
        float env = noteAge < atk ? (float) noteAge / (float) atk : 1.f;
        const int remain = endSample - noteAge;
        if (remain < rel)
            env *= std::max (0.f, (float) remain / (float) rel);
        const float y = oscillator (sound, oscPhase, lowpass) * env * (set.notes[found].velocity / 127.f);
        oscPhase += 6.2831853f * boom::midiToHz ((float) set.notes[found].midi) / (float) sr;
        ++noteAge;
        const float dryL = left[i] * inGain;
        const float dryR = right[i] * inGain;
        left[i] = (dryL + mix * (y - dryL)) * outGain;
        right[i] = (dryR + mix * (y - dryR)) * outGain;
    }
    finish();
}

void BoomBapBasslineAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("bl.pc", pitchClass, nullptr);
    state.setProperty ("bl.root", rootMidi, nullptr);
    state.setProperty ("bl.cents", tuningCents, nullptr);
    juce::ValueTree notes ("blNotes");
    for (int take = 0; take < 3; ++take)
        for (const auto& note : takes[(size_t) take])
        {
            juce::ValueTree child ("n");
            child.setProperty ("t", take, nullptr);
            child.setProperty ("m", note.midi, nullptr);
            child.setProperty ("s", note.startTick, nullptr);
            child.setProperty ("l", note.lengthTick, nullptr);
            child.setProperty ("v", note.velocity, nullptr);
            notes.appendChild (child, nullptr);
        }
    state.appendChild (notes, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapBasslineAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        for (auto& take : takes)
            take.clear();
        if (auto notes = state.getChildWithName ("blNotes"); notes.isValid())
        {
            for (int i = 0; i < notes.getNumChildren(); ++i)
            {
                auto child = notes.getChild (i);
                const int take = std::clamp ((int) child.getProperty ("t"), 0, 2);
                Note note;
                note.midi = (int) child.getProperty ("m");
                note.startTick = (int) child.getProperty ("s");
                note.lengthTick = (int) child.getProperty ("l");
                note.velocity = (int) child.getProperty ("v");
                takes[(size_t) take].push_back (note);
            }
            state.removeChild (notes, nullptr);
        }
        if (state.hasProperty ("bl.pc"))
            pitchClass = (int) state.getProperty ("bl.pc");
        if (state.hasProperty ("bl.root"))
            rootMidi = (int) state.getProperty ("bl.root");
        if (state.hasProperty ("bl.cents"))
            tuningCents = (float) state.getProperty ("bl.cents");
        apvts.replaceState (state);
        publish();
    }
}

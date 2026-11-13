#include "PluginProcessor.h"

#include "Common/Music.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
int failures = 0;

void expect (bool ok, const char* name)
{
    std::cout << (ok ? "PASS " : "FAIL ") << name << "\n";
    if (! ok)
        ++failures;
}

void setRaw (BoomBapBasslineAudioProcessor& p, const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

std::vector<float> tone (float freq, int n)
{
    std::vector<float> data ((size_t) n);
    for (int i = 0; i < n; ++i)
        data[(size_t) i] = 0.4f * std::sin (6.2831853f * freq * (float) i / 48000.f);
    return data;
}
}

int main()
{
    const auto loop = tone (110.f, 48000);
    BoomBapBasslineAudioProcessor processor;
    setRaw (processor, "bl.family", 1.f);
    setRaw (processor, "bl.swing", 0.f);
    setRaw (processor, "bl.bpm", 90.f);
    setRaw (processor, "bl.bars", 2.f);
    setRaw (processor, "bl.take", 0.f);
    setRaw (processor, "bl.seed", 42.f);
    processor.analyseLoop (loop.data(), (int) loop.size(), 48000.0);
    expect (processor.detectedPitchClass() == 9, "110 Hz is pitch class A");
    expect (processor.noteCount() == 4, "kick pocket writes four notes across two bars");
    bool root = processor.noteCount() == 4;
    for (int i = 0; i < processor.noteCount(); ++i)
        root = root && processor.noteMidi (i) == 45;
    expect (root, "those notes are MIDI 45");

    std::vector<int> midiNotes, starts, velocity;
    for (int i = 0; i < processor.noteCount(); ++i)
    {
        midiNotes.push_back (processor.noteMidi (i));
        starts.push_back (processor.noteStart (i));
        velocity.push_back (processor.noteVelocity (i));
    }
    processor.analyseLoop (loop.data(), (int) loop.size(), 48000.0);
    bool same = processor.noteCount() == (int) midiNotes.size();
    for (int i = 0; i < processor.noteCount() && same; ++i)
        same = processor.noteMidi (i) == midiNotes[(size_t) i]
            && processor.noteStart (i) == starts[(size_t) i]
            && processor.noteVelocity (i) == velocity[(size_t) i];
    expect (same, "the same seed writes the same notes");

    setRaw (processor, "bl.lockNotes", 1.f);
    processor.randomise();
    same = processor.noteCount() == (int) midiNotes.size();
    for (int i = 0; i < processor.noteCount() && same; ++i)
        same = processor.noteMidi (i) == midiNotes[(size_t) i]
            && processor.noteStart (i) == starts[(size_t) i];
    expect (same, "locked notes survive a new seed");

    processor.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> block (2, 256);
    block.clear();
    juce::MidiBuffer midi;
    const int reads = processor.diskReads();
    processor.processBlock (block, midi);
    expect (processor.diskReads() == reads, "processBlock does not read the disk");

    auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("boom-bap-bassline.mid");
    expect (processor.exportMidi (file), "a MIDI file can be written");
    juce::FileInputStream stream (file);
    juce::MidiFile recorded;
    const bool read = stream.openedOk() && recorded.readFrom (stream);
    bool noteOn = false;
    if (read)
        for (int track = 0; track < recorded.getNumTracks(); ++track)
            for (int i = 0; i < recorded.getTrack (track)->getNumEvents(); ++i)
                noteOn = noteOn || recorded.getTrack (track)->getEventPointer (i)->message.isNoteOn();
    expect (noteOn, "the MIDI file contains a note-on");
    file.deleteFile();

    juce::AudioBuffer<float> rendered (1, 12000);
    processor.renderAudition (rendered, 48000.0);
    std::vector<float> mono ((size_t) rendered.getNumSamples());
    for (int i = 0; i < rendered.getNumSamples(); ++i)
        mono[(size_t) i] = rendered.getSample (0, i);
    const float low = boom::sineMag (mono.data(), (int) mono.size(), 110.f, 48000.f);
    const float high = boom::sineMag (mono.data(), (int) mono.size(), 440.f, 48000.f);
    expect (low > high * 4.f && low > 0.02f, "the first note has energy at 110 Hz");

    if (failures == 0)
        std::cout << "ALL BASSLINE TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

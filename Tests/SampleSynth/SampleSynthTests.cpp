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

std::vector<float> tone (float freq, int n)
{
    std::vector<float> data ((size_t) n);
    for (int i = 0; i < n; ++i)
        data[(size_t) i] = 0.5f * std::sin (6.2831853f * freq * (float) i / 48000.f);
    return data;
}

float rms (const juce::AudioBuffer<float>& buffer)
{
    double energy = 0.0;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        energy += (double) buffer.getSample (0, i) * (double) buffer.getSample (0, i);
    return buffer.getNumSamples() > 0 ? (float) std::sqrt (energy / (double) buffer.getNumSamples()) : 0.f;
}
}

int main()
{
    const auto sine = tone (220.f, 24000);
    BoomBapSampleSynthAudioProcessor processor;
    processor.analyseOneShot (sine.data(), (int) sine.size(), 48000.0);
    const float root = processor.getRootHz();
    expect (std::abs (boom::hzToMidi (root) - boom::hzToMidi (220.f)) < 0.2f, "a 220 Hz sine lands within 20 cents");

    juce::AudioBuffer<float> rendered (1, 16000);
    processor.renderFit (rendered, (int) std::lround (boom::hzToMidi (root)), 48000.0);
    std::vector<float> mono ((size_t) rendered.getNumSamples());
    for (int i = 0; i < rendered.getNumSamples(); ++i)
        mono[(size_t) i] = rendered.getSample (0, i);
    const float fund = boom::sineMag (mono.data(), (int) mono.size(), root, 48000.f);
    const float third = boom::sineMag (mono.data(), (int) mono.size(), root * 3.f, 48000.f);
    expect (fund > third * 4.f && fund > 0.02f, "the resynth fundamental is stronger than the third harmonic");

    int midiNote = -1;
    expect (processor.transcribe (sine.data(), (int) sine.size(), 48000.0, midiNote) == 1 && midiNote == 57,
            "a steady note transcribes as one note");

    processor.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> silent (2, 2048);
    juce::MidiBuffer empty;
    processor.processBlock (silent, empty);
    juce::AudioBuffer<float> played (2, 2048);
    juce::MidiBuffer notes;
    notes.addEvent (juce::MidiMessage::noteOn (1, midiNote, (juce::uint8) 100), 0);
    processor.processBlock (played, notes);
    expect (rms (played) > rms (silent) + 0.02f, "a MIDI note at the root produces sound");

    juce::MemoryBlock state;
    processor.getStateInformation (state);
    BoomBapSampleSynthAudioProcessor recalled;
    recalled.setStateInformation (state.getData(), (int) state.getSize());
    expect (std::abs (recalled.getRootHz() - root) < 0.05f, "recall keeps the root without analysing again");

    if (failures == 0)
        std::cout << "ALL SAMPLE SYNTH TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

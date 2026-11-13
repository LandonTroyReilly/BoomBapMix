#include "PluginProcessor.h"

#include "Common/Music.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <iostream>

namespace
{
int failures = 0;

void expect (bool ok, const char* name)
{
    std::cout << (ok ? "PASS " : "FAIL ") << name << "\n";
    if (! ok)
        ++failures;
}
}

int main()
{
    expect (boom::matchScore (9, 9, 90.f, 90.f) > boom::matchScore (9, 3, 90.f, 140.f),
            "the same key and tempo ranks above a distant one");

    auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("boom-bap-sample-match");
    root.deleteRecursively();
    root.createDirectory();
    const auto file = root.getChildFile ("loop_a.wav");
    juce::AudioBuffer<float> audio (1, 16000);
    for (int i = 0; i < audio.getNumSamples(); ++i)
        audio.setSample (0, i, 0.3f * std::sin (6.2831853f * 110.f * (float) i / 48000.f));
    juce::WavAudioFormat format;
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);
    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);
    auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                    .withSampleRate (48000.0)
                                                    .withNumChannels (1)
                                                    .withBitsPerSample (16));
    expect (writer != nullptr && writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples()), "a temp wav can be written");
    writer.reset();

    BoomBapSampleMatchAudioProcessor processor;
    const int found = processor.scanFolder (root);
    bool named = false;
    for (int i = 0; i < processor.entryCount(); ++i)
        named = named || processor.entryPath (i).contains ("loop_a.wav");
    expect (found == 1 && named, "a folder scan finds the wav");

    processor.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> buffer (2, 256);
    for (int i = 0; i < 256; ++i)
    {
        buffer.setSample (0, i, 0.2f);
        buffer.setSample (1, i, -0.1f);
    }
    const auto input = buffer;
    juce::MidiBuffer midi;
    const int reads = processor.diskReads();
    processor.processBlock (buffer, midi);
    bool same = true;
    for (int ch = 0; ch < 2 && same; ++ch)
        for (int i = 0; i < 256; ++i)
            same = same && buffer.getSample (ch, i) == input.getSample (ch, i);
    expect (same, "a match that is not auditioning is an exact copy");
    expect (processor.diskReads() == reads, "processBlock does not read the disk");
    root.deleteRecursively();

    if (failures == 0)
        std::cout << "ALL SAMPLE MATCH TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

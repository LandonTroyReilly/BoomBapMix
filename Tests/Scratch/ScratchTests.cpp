#include "Engine/ScratchEngine.h"
#include "Index/FolderIndex.h"
#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
int failures = 0;

void expect (bool condition, const char* name)
{
    if (condition)
        std::cout << "PASS " << name << "\n";
    else
    {
        std::cout << "FAIL " << name << "\n";
        ++failures;
    }
}

float rmsIf (const bbs::Rendered& rendered, bool push)
{
    double energy = 0.0;
    int count = 0;
    for (int i = 0; i < (int) rendered.audio.size(); ++i)
    {
        const bool match = push ? rendered.speed[(size_t) i] > 0.15f : rendered.speed[(size_t) i] < -0.05f;
        if (! match)
            continue;
        const float s = rendered.audio[(size_t) i];
        energy += (double) s * s;
        ++count;
    }
    return count == 0 ? 0.f : (float) std::sqrt (energy / (double) count);
}

float windowRms (const std::vector<float>& audio, int a, int b)
{
    double energy = 0.0;
    b = std::min (b, (int) audio.size());
    a = std::clamp (a, 0, b);
    if (b <= a)
        return 0.f;
    for (int i = a; i < b; ++i)
        energy += (double) audio[(size_t) i] * audio[(size_t) i];
    return (float) std::sqrt (energy / (double) (b - a));
}

bbs::GestureSpec scratchSpec (bbs::Gesture type, double sr)
{
    bbs::GestureSpec spec;
    spec.type = type;
    spec.travelSamples = 0.12 * sr;
    spec.durationSamples = 0.26 * sr;
    return spec;
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const double sr = 48000.0;
    const int ramp = (int) std::lround (sr * 0.0005);

    {
        std::vector<float> rampTone (1000);
        for (int i = 0; i < 1000; ++i)
            rampTone[(size_t) i] = (float) i * 0.001f;
        const auto played = bbs::renderConstant (rampTone.data(), 1000, 20, 1.0, 80);
        bool match = played.size() == 80;
        for (int i = 0; i < 80 && match; ++i)
            match = std::abs (played[(size_t) i] - rampTone[(size_t) (20 + i)]) < 1.0e-4f;
        expect (match, "open fader and speed +1 plays the slice from the cue");

        std::vector<float> loud (400, 0.8f);
        const auto held = bbs::renderConstant (loud.data(), 400, 20, 0.0, 120);
        float peak = 0.f;
        for (float s : held)
            peak = std::max (peak, std::abs (s));
        expect (peak < 1.0e-5f, "speed 0 is silent");
    }

    {
        std::vector<float> tone ((size_t) sr, 0.6f);
        const auto forward = bbs::renderGesture (tone.data(), (int) tone.size(), 2000, scratchSpec (bbs::Gesture::forward, sr), ramp);
        const float push = rmsIf (forward, true);
        const float pull = rmsIf (forward, false);
        expect (push > 0.2f && pull < push * 0.08f, "forward gesture is open on the push and silent on the pull");
        expect (std::abs (forward.position.back()) < 0.05f, "forward playhead returns to the cue");
    }

    {
        std::vector<float> tone ((size_t) sr, 0.6f);
        const auto chirp = bbs::renderGesture (tone.data(), (int) tone.size(), 2000, scratchSpec (bbs::Gesture::chirp, sr), ramp);
        const int n = (int) chirp.audio.size();
        const float first = windowRms (chirp.audio, 0, n / 3);
        const float middle = windowRms (chirp.audio, n / 3, 2 * n / 3);
        const float last = windowRms (chirp.audio, 2 * n / 3, n);
        expect (first > middle * 2.5f && last > middle * 2.f, "chirp has two bursts and a gap across the turnaround");
    }

    {
        std::vector<float> rising ((size_t) sr);
        for (int i = 0; i < (int) sr; ++i)
            rising[(size_t) i] = ((float) i - 2000.f) / (float) sr;
        const auto baby = bbs::renderGesture (rising.data(), (int) rising.size(), 2000, scratchSpec (bbs::Gesture::baby, sr), ramp);
        double up = 0.0, down = 0.0;
        int upN = 0, downN = 0;
        double upE = 0.0, downE = 0.0;
        for (int i = 1; i < (int) baby.audio.size(); ++i)
        {
            const float diff = baby.audio[(size_t) i] - baby.audio[(size_t) i - 1];
            if (baby.speed[(size_t) i] > 0.2f)
            {
                up += diff;
                upE += std::abs (baby.audio[(size_t) i]);
                ++upN;
            }
            if (baby.speed[(size_t) i] < -0.2f)
            {
                down += diff;
                downE += std::abs (baby.audio[(size_t) i]);
                ++downN;
            }
        }
        expect (upN > 10 && downN > 10 && up / upN > 0.f && down / downN < 0.f, "a rising tone comes back reversed");
        expect (upE / upN > 0.01 && downE / downN > 0.01, "baby has energy on both halves");
    }

    {
        std::vector<float> tone ((size_t) sr, 0.6f);
        const auto transform = bbs::renderGesture (tone.data(), (int) tone.size(), 2000, scratchSpec (bbs::Gesture::transform, sr), ramp);
        bool rising = true;
        for (int i = 1; i < (int) transform.position.size(); ++i)
            if (transform.position[(size_t) i] + 1.0e-3f < transform.position[(size_t) i - 1])
                rising = false;
        int bursts = 0;
        bool hot = false;
        for (float sample : transform.audio)
        {
            const bool now = std::abs (sample) > 0.05f;
            if (now && ! hot)
                ++bursts;
            hot = now;
        }
        expect (rising && bursts >= 3 && bursts <= 5, "transform pulses follow the fader on one record stroke");
    }

    {
        std::vector<float> sine ((size_t) sr);
        for (int i = 0; i < (int) sr; ++i)
            sine[(size_t) i] = std::sin (6.2831853f * 150.f * (float) i / (float) sr);
        const auto low = bbs::estimateYin (sine.data(), (int) sine.size(), sr);
        const auto shifted = bbs::shiftByRatio (sine.data(), (int) sine.size(), 180.0 / 150.0);
        const auto high = bbs::estimateYin (shifted.data(), (int) shifted.size(), sr);
        expect (low.voiced && std::abs (low.hz - 150.f) < 2.f && high.voiced && std::abs (high.hz - 180.f) < 3.f,
                "YIN plus a constant ratio moves 150 Hz onto 180 Hz");

        bbs::GestureSpec bend = scratchSpec (bbs::Gesture::baby, sr);
        bend.travelSamples = 0.09 * sr;
        const int cue = 4000;
        const auto scratched = bbs::renderGesture (shifted.data(), (int) shifted.size(), cue, bend, ramp);
        const int span = std::min (800, (int) scratched.audio.size() / 5);
        const auto steady = bbs::renderConstant (shifted.data(), (int) shifted.size(), cue, 1.0, span);
        const int fast = bbs::zeroCrossings (scratched.audio, 8, span);
        const int plain = bbs::zeroCrossings (steady, 8, span);
        expect (fast > plain * 1.3f, "a scratch after the match still bends away from the note");
    }

    {
        std::vector<float> bursts ((size_t) sr, 0.f);
        for (int i = 2000; i < 5000; ++i)
            bursts[(size_t) i] = 0.4f * std::sin (0.2f * (float) i);
        for (int i = 14000; i < 17000; ++i)
            bursts[(size_t) i] = 0.4f * std::sin (0.2f * (float) i);
        const auto found = bbs::findBursts (bursts.data(), (int) bursts.size(), sr);
        expect ((int) found.size() == 2, "an onset split finds two bursts and does not invent a third");
    }

    {
        auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("boom-bap-scratch-scan");
        root.deleteRecursively();
        root.createDirectory();
        const auto file = root.getChildFile ("bring_it_back.wav");
        juce::AudioBuffer<float> buffer (1, 16000);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            buffer.setSample (0, i, 0.3f * std::sin (0.15f * (float) i));
        juce::WavAudioFormat format;
        auto fileStream = std::make_unique<juce::FileOutputStream> (file);
        std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);
        auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                          .withSampleRate (sr)
                                                          .withNumChannels (1)
                                                          .withBitsPerSample (16));
        expect (writer != nullptr, "test wav can be written");
        if (writer != nullptr)
        {
            writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
            writer.reset();
        }
        bbs::FolderIndex index;
        std::atomic<bool> cancel { false };
        index.scan (root, cancel);
        expect (index.fileCount() == 1 && index.regionCount() >= 1, "a temp-folder scan indexes a wav");
        index.setRegionLabel (0, "bring it back");
        const auto hits = index.search ("bring it back");
        expect (! hits.empty(), "a typed label is searchable");
        root.deleteRecursively();
    }

    {
        BoomBapScratchAudioProcessor processor;
        processor.prepareToPlay (sr, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;
        const int before = processor.diskReads();
        for (int block = 0; block < 4; ++block)
        {
            buffer.clear();
            processor.processBlock (buffer, midi);
        }
        float idle = 0.f;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            idle = std::max (idle, std::abs (buffer.getSample (0, i)));
        expect (processor.diskReads() == before && idle < 1.0e-5f, "processBlock does not read the disk");

        std::vector<float> word ((size_t) sr, 0.5f);
        processor.loadBufferToPad (0, word.data(), (int) word.size(), sr);
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 0);
        double energy = 0.0;
        const int reads = processor.diskReads();
        for (int block = 0; block < 40; ++block)
        {
            if (block > 0)
                midi.clear();
            buffer.clear();
            processor.processBlock (buffer, midi);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                energy += std::abs (buffer.getSample (0, i));
        }
        expect (energy > 20.0 && processor.diskReads() == reads, "a loaded word scratches from memory");
    }

    if (failures == 0)
        std::cout << "ALL SCRATCH TESTS PASSED\n";
    else
        std::cout << failures << " SCRATCH TESTS FAILED\n";
    return failures == 0 ? 0 : 1;
}

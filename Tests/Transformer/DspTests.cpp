#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <limits>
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

void setRaw (TransformerAudioProcessor& processor, const char* id, float raw)
{
    processor.setRaw (id, raw);
}

bool finiteBuffer (const std::vector<float>& samples)
{
    for (float sample : samples)
        if (! std::isfinite (sample))
            return false;
    return true;
}

float maxAbs (const std::vector<float>& samples)
{
    float peak = 0.f;
    for (float sample : samples)
        peak = std::max (peak, std::abs (sample));
    return peak;
}

float rms (const std::vector<float>& samples)
{
    double sum = 0.0;
    for (float sample : samples)
        sum += (double) sample * (double) sample;
    return samples.empty() ? 0.f : (float) std::sqrt (sum / (double) samples.size());
}

float magnitude (const std::vector<float>& samples, float freq, double sampleRate)
{
    const float omega = 6.28318530718f * freq / (float) sampleRate;
    const float coeff = 2.f * std::cos (omega);
    float s0 = 0.f, s1 = 0.f, s2 = 0.f;
    for (float sample : samples)
    {
        s0 = sample + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return std::sqrt (std::max (0.f, s1 * s1 + s2 * s2 - coeff * s1 * s2));
}

struct Render
{
    std::vector<float> left;
    std::vector<float> right;
};

Render render (TransformerAudioProcessor& processor, double sampleRate, int block, float freq,
               float leftAmp, float rightAmp, int settle, int capture)
{
    processor.prepareToPlay (sampleRate, block);
    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    Render out;
    const int total = settle + capture;
    int rendered = 0;
    while (rendered < total)
    {
        for (int i = 0; i < block; ++i)
        {
            const float time = (float) (rendered + i) / (float) sampleRate;
            const float phase = 6.28318530718f * freq * time;
            buffer.setSample (0, i, leftAmp * std::sin (phase));
            buffer.setSample (1, i, rightAmp * std::sin (phase));
        }
        processor.processBlock (buffer, midi);
        if (rendered + block > settle)
        {
            for (int i = 0; i < block; ++i)
            {
                if (rendered + i < settle)
                    continue;
                out.left.push_back (buffer.getSample (0, i));
                out.right.push_back (buffer.getSample (1, i));
            }
        }
        rendered += block;
    }
    return out;
}

float maxDelta (const std::vector<float>& a, const std::vector<float>& b)
{
    const size_t count = std::min (a.size(), b.size());
    float peak = 0.f;
    for (size_t i = 0; i < count; ++i)
        peak = std::max (peak, std::abs (a[i] - b[i]));
    return peak;
}

float thd (const std::vector<float>& samples, float freq, double sampleRate)
{
    const float fundamental = magnitude (samples, freq, sampleRate);
    if (fundamental < 1.0e-6f)
        return 0.f;
    double harm = 0.0;
    for (int n = 2; n <= 6; ++n)
        harm += std::pow ((double) magnitude (samples, freq * (float) n, sampleRate), 2.0);
    return (float) (std::sqrt (harm) / fundamental);
}
}

int main()
{
    const char* ids[] = {
        "xfm.a.enabled", "xfm.b.enabled", "xfm.a.tx.enabled", "xfm.b.tx.enabled",
        "xfm.a.tx.drive", "xfm.b.tx.drive", "xfm.a.gainDb", "xfm.b.gainDb",
        "xfm.a.sat.enabled", "xfm.b.sat.enabled", "xfm.a.sat.even", "xfm.b.sat.even",
        "xfm.a.ge.enabled", "xfm.b.ge.enabled", "xfm.a.trimDb", "xfm.b.trimDb",
        "xfm.a.blend", "xfm.b.blend", "xfm.a.classA.enabled", "xfm.b.classA.enabled",
        "xfm.a.classA.hf", "xfm.b.classA.hf", "xfm.ms.enabled", "xfm.link.enabled",
        "xfm.inputDb", "xfm.outputDb", "xfm.quality", "xfm.compareMode", "xfm.stepped"
    };

    {
        TransformerAudioProcessor processor;
        bool present = true;
        for (const char* id : ids)
            present = present && processor.apvts.getParameter (id) != nullptr;
        expect (present, "stable parameter ids exist");
        expect (processor.getLatencySamples() == 0 || processor.getLatencySamples() >= 0, "latency is defined");
        processor.prepareToPlay (48000.0, 256);
        expect (processor.getLatencySamples() == 0, "direct quality reports zero latency");
    }

    {
        TransformerAudioProcessor processor;
        const auto dry = render (processor, 48000.0, 128, 440.f, 0.25f, -0.1f, 256, 1024);
        std::vector<float> input;
        for (int i = 256; i < 256 + 1024; ++i)
            input.push_back (0.25f * std::sin (6.28318530718f * 440.f * (float) i / 48000.f));
        expect (maxDelta (dry.left, input) < 1.0e-5f, "stages off is the left input");
        std::vector<float> right;
        for (int i = 256; i < 256 + 1024; ++i)
            right.push_back (-0.1f * std::sin (6.28318530718f * 440.f * (float) i / 48000.f));
        expect (maxDelta (dry.right, right) < 1.0e-5f, "stages off keeps the right channel");
    }

    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        TransformerAudioProcessor processor;
        const auto out = render (processor, rate, 64, 1000.f, 0.2f, 0.2f, 128, 256);
        std::vector<float> input;
        for (int i = 128; i < 128 + 256; ++i)
            input.push_back (0.2f * std::sin (6.28318530718f * 1000.f * (float) i / (float) rate));
        expect (maxDelta (out.left, input) < 1.0e-4f, "identity holds at 44.1, 48 and 96 kHz");
    }

    {
        TransformerAudioProcessor processor;
        processor.prepareToPlay (48000.0, 32);
        juce::AudioBuffer<float> buffer (2, 32);
        buffer.clear();
        buffer.setSample (0, 4, std::numeric_limits<float>::quiet_NaN());
        buffer.setSample (1, 4, 1.0e20f);
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
        bool ok = true;
        for (int channel = 0; channel < 2; ++channel)
            for (int i = 0; i < 32; ++i)
                ok = ok && std::isfinite (buffer.getSample (channel, i)) && std::abs (buffer.getSample (channel, i)) <= 8.01f;
        expect (ok, "non-finite and hot samples stay finite");
    }

    {
        TransformerAudioProcessor sat;
        setRaw (sat, "xfm.a.sat.enabled", 1.f);
        setRaw (sat, "xfm.b.sat.enabled", 1.f);
        setRaw (sat, "xfm.a.sat.even", 0.f);
        setRaw (sat, "xfm.b.sat.even", 0.f);
        const auto odd = render (sat, 48000.0, 256, 220.f, 0.55f, 0.55f, 4800, 4800);
        const float h2 = magnitude (odd.left, 440.f, 48000.0);
        const float h3 = magnitude (odd.left, 660.f, 48000.0);
        const float h1 = magnitude (odd.left, 220.f, 48000.0);
        expect (h3 > h2 * 2.f && h3 > h1 * 0.01f, "Sat without Even is mostly odd");

        TransformerAudioProcessor even;
        setRaw (even, "xfm.a.sat.enabled", 1.f);
        setRaw (even, "xfm.b.sat.enabled", 1.f);
        setRaw (even, "xfm.a.sat.even", 1.f);
        setRaw (even, "xfm.b.sat.even", 1.f);
        const auto withEven = render (even, 48000.0, 256, 220.f, 0.55f, 0.55f, 9600, 4800);
        const float evenH2 = magnitude (withEven.left, 440.f, 48000.0);
        const float evenH3 = magnitude (withEven.left, 660.f, 48000.0);
        expect (evenH2 > h2 * 2.f && evenH3 > h1 * 0.005f, "Even adds H2 without erasing H3");
    }

    {
        TransformerAudioProcessor off;
        setRaw (off, "xfm.a.sat.even", 0.f);
        setRaw (off, "xfm.b.sat.even", 0.f);
        TransformerAudioProcessor on;
        setRaw (on, "xfm.a.sat.even", 1.f);
        setRaw (on, "xfm.b.sat.even", 1.f);
        const auto a = render (off, 48000.0, 128, 180.f, 0.4f, -0.25f, 512, 512);
        const auto b = render (on, 48000.0, 128, 180.f, 0.4f, -0.25f, 512, 512);
        expect (maxDelta (a.left, b.left) < 1.0e-6f && maxDelta (a.right, b.right) < 1.0e-6f,
                "Even does nothing while Sat is bypassed");
    }

    {
        TransformerAudioProcessor low;
        setRaw (low, "xfm.a.sat.enabled", 1.f);
        setRaw (low, "xfm.b.sat.enabled", 1.f);
        TransformerAudioProcessor hot;
        setRaw (hot, "xfm.a.sat.enabled", 1.f);
        setRaw (hot, "xfm.b.sat.enabled", 1.f);
        setRaw (hot, "xfm.a.gainDb", 10.f);
        setRaw (hot, "xfm.b.gainDb", 10.f);
        const auto quiet = render (low, 48000.0, 256, 180.f, 0.18f, 0.18f, 4800, 4800);
        const auto driven = render (hot, 48000.0, 256, 180.f, 0.18f, 0.18f, 4800, 4800);
        expect (magnitude (driven.left, 540.f, 48000.0) > magnitude (quiet.left, 540.f, 48000.0) * 1.4f,
                "Gain pushes Sat harder");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.a.gainDb", 20.f);
        setRaw (processor, "xfm.b.gainDb", 20.f);
        const auto out = render (processor, 48000.0, 128, 1000.f, 0.02f, 0.02f, 256, 1024);
        std::vector<float> input;
        for (int i = 256; i < 256 + 1024; ++i)
            input.push_back (0.02f * std::sin (6.28318530718f * 1000.f * (float) i / 48000.f));
        const float ratio = rms (out.left) / std::max (1.0e-8f, rms (input));
        expect (std::abs (ratio - 10.f) < 0.15f, "Gain +20 dB is twenty decibels with later stages off");
    }

    {
        TransformerAudioProcessor trimmed;
        setRaw (trimmed, "xfm.a.trimDb", -20.f);
        setRaw (trimmed, "xfm.b.trimDb", -20.f);
        const auto wet = render (trimmed, 48000.0, 128, 1000.f, 0.4f, 0.4f, 256, 1024);
        std::vector<float> input;
        for (int i = 256; i < 256 + 1024; ++i)
            input.push_back (0.4f * std::sin (6.28318530718f * 1000.f * (float) i / 48000.f));
        const float ratio = rms (wet.left) / std::max (1.0e-8f, rms (input));
        expect (std::abs (ratio - 0.1f) < 0.01f, "Trim scales the wet branch");

        TransformerAudioProcessor dryBlend;
        setRaw (dryBlend, "xfm.a.trimDb", -20.f);
        setRaw (dryBlend, "xfm.b.trimDb", -20.f);
        setRaw (dryBlend, "xfm.a.blend", 0.f);
        setRaw (dryBlend, "xfm.b.blend", 0.f);
        const auto dry = render (dryBlend, 48000.0, 128, 1000.f, 0.4f, 0.4f, 256, 1024);
        expect (maxDelta (dry.left, input) < 1.0e-4f, "Trim is ahead of Blend");
    }

    {
        TransformerAudioProcessor plain;
        setRaw (plain, "xfm.a.blend", 0.f);
        setRaw (plain, "xfm.b.blend", 0.f);
        setRaw (plain, "xfm.a.classA.enabled", 1.f);
        setRaw (plain, "xfm.b.classA.enabled", 1.f);
        TransformerAudioProcessor trimmed;
        setRaw (trimmed, "xfm.a.blend", 0.f);
        setRaw (trimmed, "xfm.b.blend", 0.f);
        setRaw (trimmed, "xfm.a.trimDb", -20.f);
        setRaw (trimmed, "xfm.b.trimDb", -20.f);
        setRaw (trimmed, "xfm.a.classA.enabled", 1.f);
        setRaw (trimmed, "xfm.b.classA.enabled", 1.f);
        const auto a = render (plain, 48000.0, 128, 80.f, 0.45f, 0.45f, 4000, 2000);
        const auto b = render (trimmed, 48000.0, 128, 80.f, 0.45f, 0.45f, 4000, 2000);
        expect (maxDelta (a.left, b.left) < 1.0e-4f, "Trim does not scale the dry side of Blend");

        TransformerAudioProcessor bypassed;
        setRaw (bypassed, "xfm.a.blend", 0.f);
        setRaw (bypassed, "xfm.b.blend", 0.f);
        const auto dry = render (bypassed, 48000.0, 128, 80.f, 0.45f, 0.45f, 2000, 2000);
        expect (maxDelta (a.left, dry.left) > 0.001f, "Class A still colours Blend at zero");
    }

    {
        TransformerAudioProcessor off;
        setRaw (off, "xfm.a.classA.hf", 1.f);
        setRaw (off, "xfm.b.classA.hf", 0.f);
        TransformerAudioProcessor other;
        setRaw (other, "xfm.a.classA.hf", 0.f);
        setRaw (other, "xfm.b.classA.hf", 1.f);
        const auto a = render (off, 48000.0, 128, 1000.f, 0.3f, 0.2f, 512, 512);
        const auto b = render (other, 48000.0, 128, 1000.f, 0.3f, 0.2f, 512, 512);
        expect (maxDelta (a.left, b.left) < 1.0e-6f && maxDelta (a.right, b.right) < 1.0e-6f,
                "HF does nothing while Class A is off");

        TransformerAudioProcessor dark;
        setRaw (dark, "xfm.a.classA.enabled", 1.f);
        setRaw (dark, "xfm.b.classA.enabled", 1.f);
        TransformerAudioProcessor air;
        setRaw (air, "xfm.a.classA.enabled", 1.f);
        setRaw (air, "xfm.b.classA.enabled", 1.f);
        setRaw (air, "xfm.a.classA.hf", 1.f);
        setRaw (air, "xfm.b.classA.hf", 1.f);
        const auto base = render (dark, 96000.0, 256, 12000.f, 0.25f, 0.25f, 8000, 4000);
        const auto bright = render (air, 96000.0, 256, 12000.f, 0.25f, 0.25f, 8000, 4000);
        expect (rms (bright.left) > rms (base.left) * 1.04f, "HF lifts the top of Class A");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.a.enabled", 0.f);
        setRaw (processor, "xfm.a.sat.enabled", 1.f);
        setRaw (processor, "xfm.b.sat.enabled", 1.f);
        setRaw (processor, "xfm.a.classA.enabled", 1.f);
        setRaw (processor, "xfm.b.classA.enabled", 1.f);
        const auto out = render (processor, 48000.0, 128, 150.f, 0.5f, 0.35f, 2000, 1000);
        std::vector<float> left;
        std::vector<float> right;
        for (int i = 2000; i < 3000; ++i)
        {
            const float phase = 6.28318530718f * 150.f * (float) i / 48000.f;
            left.push_back (0.5f * std::sin (phase));
            right.push_back (0.35f * std::sin (phase));
        }
        expect (maxDelta (out.left, left) < 1.0e-4f, "channel bypass is the whole left path");
        expect (maxDelta (out.right, right) > 0.01f, "the other channel still processes");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.ms.enabled", 1.f);
        const auto out = render (processor, 48000.0, 64, 330.f, 0.22f, -0.14f, 256, 512);
        std::vector<float> left;
        std::vector<float> right;
        for (int i = 256; i < 768; ++i)
        {
            const float phase = 6.28318530718f * 330.f * (float) i / 48000.f;
            left.push_back (0.22f * std::sin (phase));
            right.push_back (-0.14f * std::sin (phase));
        }
        expect (maxDelta (out.left, left) < 2.0e-5f && maxDelta (out.right, right) < 2.0e-5f,
                "M/S encode and decode round-trip");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.ms.enabled", 1.f);
        setRaw (processor, "xfm.link.enabled", 0.f);
        setRaw (processor, "xfm.b.sat.enabled", 1.f);
        const auto mono = render (processor, 48000.0, 128, 200.f, 0.4f, 0.4f, 3000, 1000);
        std::vector<float> input;
        for (int i = 3000; i < 4000; ++i)
            input.push_back (0.4f * std::sin (6.28318530718f * 200.f * (float) i / 48000.f));
        expect (maxDelta (mono.left, input) < 1.0e-4f, "side Sat leaves a mono signal alone");

        TransformerAudioProcessor side;
        setRaw (side, "xfm.ms.enabled", 1.f);
        setRaw (side, "xfm.link.enabled", 0.f);
        setRaw (side, "xfm.a.classA.enabled", 1.f);
        setRaw (side, "xfm.a.blend", 0.f);
        setRaw (side, "xfm.b.blend", 0.f);
        const auto anti = render (side, 48000.0, 128, 90.f, 0.4f, -0.4f, 4000, 2000);
        std::vector<float> right;
        for (int i = 4000; i < 6000; ++i)
            right.push_back (-0.4f * std::sin (6.28318530718f * 90.f * (float) i / 48000.f));
        expect (maxDelta (anti.right, right) < 1.0e-4f, "right channel is outside the left Class A stage");
        std::vector<float> leftIn;
        for (int i = 4000; i < 6000; ++i)
            leftIn.push_back (0.4f * std::sin (6.28318530718f * 90.f * (float) i / 48000.f));
        expect (maxDelta (anti.left, leftIn) > 0.001f, "Class A colours the decoded left output");
    }

    {
        TransformerAudioProcessor lowDrive;
        setRaw (lowDrive, "xfm.a.tx.enabled", 1.f);
        setRaw (lowDrive, "xfm.b.tx.enabled", 1.f);
        setRaw (lowDrive, "xfm.a.tx.drive", 0.f);
        setRaw (lowDrive, "xfm.b.tx.drive", 0.f);
        TransformerAudioProcessor highDrive;
        setRaw (highDrive, "xfm.a.tx.enabled", 1.f);
        setRaw (highDrive, "xfm.b.tx.enabled", 1.f);
        setRaw (highDrive, "xfm.a.tx.drive", 1.f);
        setRaw (highDrive, "xfm.b.tx.drive", 1.f);
        const auto bassOpen = render (lowDrive, 48000.0, 256, 30.f, 0.45f, 0.45f, 12000, 8000);
        const auto bassShut = render (highDrive, 48000.0, 256, 30.f, 0.45f, 0.45f, 12000, 8000);
        const float openFund = magnitude (bassOpen.left, 30.f, 48000.0);
        const float shutFund = magnitude (bassShut.left, 30.f, 48000.0);
        expect (openFund > shutFund * 1.08f && openFund < shutFund * 1.6f, "TX drive lowers the 30 Hz bump");
        expect (thd (bassOpen.left, 30.f, 48000.0) > 0.004f && thd (bassShut.left, 30.f, 48000.0) > 0.004f,
                "low-frequency TX harmonics remain as drive rises");

        const auto midOpen = render (lowDrive, 48000.0, 256, 1000.f, 0.45f, 0.45f, 4000, 4000);
        const auto midShut = render (highDrive, 48000.0, 256, 1000.f, 0.45f, 0.45f, 4000, 4000);
        const float midRatio = rms (midOpen.left) / std::max (1.0e-8f, rms (midShut.left));
        expect (midRatio > 0.9f && midRatio < 1.12f, "TX drive keeps the 1 kHz level roughly still");

        const auto low = render (lowDrive, 48000.0, 256, 40.f, 0.5f, 0.5f, 8000, 8000);
        const auto high = render (lowDrive, 48000.0, 256, 4000.f, 0.5f, 0.5f, 8000, 4000);
        expect (thd (low.left, 40.f, 48000.0) > thd (high.left, 4000.f, 48000.0) * 2.f,
                "TX distortion favours low frequencies");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.a.ge.enabled", 1.f);
        setRaw (processor, "xfm.b.ge.enabled", 1.f);
        const auto out = render (processor, 48000.0, 256, 160.f, 0.7f, 0.7f, 4800, 4800);
        const float h1 = magnitude (out.left, 160.f, 48000.0);
        const float h2 = magnitude (out.left, 320.f, 48000.0);
        expect (h2 > h1 * 0.01f, "Germanium stage is asymmetric");

        TransformerAudioProcessor dark;
        setRaw (dark, "xfm.a.ge.enabled", 1.f);
        setRaw (dark, "xfm.b.ge.enabled", 1.f);
        const auto highOn = render (dark, 96000.0, 256, 12000.f, 0.3f, 0.3f, 6000, 4000);
        TransformerAudioProcessor dry;
        const auto highOff = render (dry, 96000.0, 256, 12000.f, 0.3f, 0.3f, 6000, 4000);
        expect (rms (highOn.left) < rms (highOff.left) * 0.9f, "Germanium softens the top");
    }

    {
        TransformerAudioProcessor small;
        setRaw (small, "xfm.a.sat.enabled", 1.f);
        setRaw (small, "xfm.b.sat.enabled", 1.f);
        const auto a = render (small, 48000.0, 64, 175.f, 0.48f, 0.22f, 2048, 2048);
        TransformerAudioProcessor large;
        setRaw (large, "xfm.a.sat.enabled", 1.f);
        setRaw (large, "xfm.b.sat.enabled", 1.f);
        const auto b = render (large, 48000.0, 512, 175.f, 0.48f, 0.22f, 2048, 2048);
        expect (maxDelta (a.left, b.left) < 1.0e-4f && maxDelta (a.right, b.right) < 1.0e-4f,
                "block size does not change the sat result");
    }

    {
        TransformerAudioProcessor processor;
        processor.prepareToPlay (48000.0, 128);
        expect (processor.getLatencySamples() == 0, "latency starts at zero");
        setRaw (processor, "xfm.a.sat.enabled", 1.f);
        setRaw (processor, "xfm.a.classA.enabled", 1.f);
        juce::AudioBuffer<float> buffer (2, 128);
        juce::MidiBuffer midi;
        buffer.clear();
        processor.processBlock (buffer, midi);
        expect (processor.getLatencySamples() == 0, "switches do not change direct latency");
        setRaw (processor, "xfm.quality", 1.f);
        processor.prepareToPlay (48000.0, 128);
        const int studio = processor.getLatencySamples();
        expect (studio > 0, "studio quality reports oversampling latency");
        setRaw (processor, "xfm.a.tx.enabled", 1.f);
        processor.processBlock (buffer, midi);
        expect (processor.getLatencySamples() == studio, "studio latency stays fixed while stages switch");
        buffer.clear();
        for (int i = 0; i < 128; ++i)
            buffer.setSample (0, i, 0.2f);
        processor.processBlock (buffer, midi);
        bool ok = true;
        for (int i = 0; i < 128; ++i)
            ok = ok && std::isfinite (buffer.getSample (0, i));
        expect (ok, "studio oversampling stays finite");
    }

    {
        TransformerAudioProcessor processor;
        processor.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> prime (2, 64);
        juce::MidiBuffer primeMidi;
        prime.clear();
        processor.processBlock (prime, primeMidi);
        setRaw (processor, "xfm.a.gainDb", 12.f);
        setRaw (processor, "xfm.b.gainDb", 12.f);
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;
        for (int i = 0; i < 256; ++i)
        {
            buffer.setSample (0, i, 0.2f);
            buffer.setSample (1, i, 0.2f);
        }
        processor.processBlock (buffer, midi);
        float peakStep = 0.f;
        for (int i = 1; i < 256; ++i)
            peakStep = std::max (peakStep, std::abs (buffer.getSample (0, i) - buffer.getSample (0, i - 1)));
        expect (peakStep < 0.08f, "gain automation is smoothed");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.a.gainDb", 7.5f);
        setRaw (processor, "xfm.ms.enabled", 1.f);
        setRaw (processor, "xfm.b.sat.enabled", 1.f);
        processor.apvts.state.setProperty ("futureNote", "keep", nullptr);
        juce::MemoryBlock block;
        processor.getStateInformation (block);
        TransformerAudioProcessor restored;
        restored.setStateInformation (block.getData(), (int) block.getSize());
        restored.setCurrentProgram (0);
        expect (std::abs (restored.apvts.getRawParameterValue ("xfm.a.gainDb")->load() - 7.5f) < 0.02f,
                "state recalls gain");
        expect (restored.apvts.getRawParameterValue ("xfm.ms.enabled")->load() >= 0.5f, "state recalls routing");
        expect (restored.apvts.state.getProperty ("schema").toString() == "1", "schema version is stored");
        expect (restored.apvts.state.getProperty ("futureNote").toString() == "keep", "unknown state fields survive");
        restored.setStateInformation ("not-a-preset", 12);
        expect (std::abs (restored.apvts.getRawParameterValue ("xfm.a.gainDb")->load() - 7.5f) < 0.02f,
                "corrupt state is ignored");
    }

    {
        TransformerAudioProcessor processor;
        auto findPreset = [&processor] (const juce::String& name)
        {
            for (int i = 0; i < processor.getFactoryPresetCount(); ++i)
                if (processor.getProgramName (i) == name)
                    return i;
            return -1;
        };
        expect (processor.getProgramName (0) == "Clean Route", "clean preset name");
        expect (processor.getFactoryPresetCount() >= 16, "the bank covers the stage combinations");
        expect (processor.getNumPrograms() == 1, "the host sees one program so a project recall keeps the knobs");
        const int sat = findPreset ("Sat");
        processor.loadFactoryPreset (sat);
        expect (processor.getFactoryPresetIndex() == sat, "preset name follows the index");
        expect (processor.apvts.getRawParameterValue ("xfm.a.sat.enabled")->load() >= 0.5f, "Sat enables Sat");
        expect (processor.apvts.getRawParameterValue ("xfm.a.sat.even")->load() < 0.5f, "Sat leaves Even off");
        expect (processor.apvts.getRawParameterValue ("xfm.a.tx.drive")->load() < 0.12f, "Sat does not drive the transformer hard");
        const int air = findPreset ("Class A Air");
        processor.loadFactoryPreset (air);
        expect (processor.apvts.getRawParameterValue ("xfm.a.blend")->load() < 0.01f, "Class A Air keeps the harmonic blend dry");
        expect (processor.apvts.getRawParameterValue ("xfm.a.classA.enabled")->load() >= 0.5f, "Class A Air enables Class A");
        const int full = findPreset ("Full Gentle");
        processor.loadFactoryPreset (full);
        expect (processor.apvts.getRawParameterValue ("xfm.a.tx.drive")->load() <= 0.05f, "the full preset stays at a low drive");
        expect (processor.apvts.getRawParameterValue ("xfm.a.sat.even")->load() >= 0.5f, "the full preset includes Even");
        expect (processor.apvts.getRawParameterValue ("xfm.a.ge.enabled")->load() >= 0.5f, "the full preset includes Ge");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.a.gainDb", 3.f);
        expect (processor.apvts.getRawParameterValue ("xfm.b.gainDb")->load() < 0.1f,
                "link does not copy host automation");
        processor.applyUiGesture ("xfm.a.gainDb", 6.f);
        expect (std::abs (processor.apvts.getRawParameterValue ("xfm.b.gainDb")->load() - 6.f) < 0.05f,
                "link copies a user gesture");
        setRaw (processor, "xfm.a.tx.drive", 0.4f);
        setRaw (processor, "xfm.b.tx.drive", 0.05f);
        processor.mirrorLinkedChannels();
        expect (std::abs (processor.apvts.getRawParameterValue ("xfm.b.tx.drive")->load() - 0.4f) < 0.02f,
                "engaging link copies channel 1 onto channel 2");
        setRaw (processor, "xfm.link.enabled", 0.f);
        processor.applyUiGesture ("xfm.a.gainDb", 1.f);
        expect (std::abs (processor.apvts.getRawParameterValue ("xfm.b.gainDb")->load() - 6.f) < 0.05f,
                "unlinked gesture leaves the other channel");
    }

    {
        TransformerAudioProcessor processor;
        setRaw (processor, "xfm.a.tx.enabled", 1.f);
        setRaw (processor, "xfm.a.sat.enabled", 1.f);
        setRaw (processor, "xfm.a.sat.even", 1.f);
        setRaw (processor, "xfm.a.ge.enabled", 1.f);
        setRaw (processor, "xfm.a.classA.enabled", 1.f);
        setRaw (processor, "xfm.a.classA.hf", 1.f);
        setRaw (processor, "xfm.b.tx.enabled", 1.f);
        setRaw (processor, "xfm.b.sat.enabled", 1.f);
        setRaw (processor, "xfm.b.ge.enabled", 1.f);
        setRaw (processor, "xfm.b.classA.enabled", 1.f);
        const auto out = render (processor, 48000.0, 128, 50.f, 0.f, 0.f, 8000, 2000);
        expect (finiteBuffer (out.left) && maxAbs (out.left) < 1.0e-3f, "silence with every stage on stays quiet");
    }

    if (failures == 0)
        std::cout << "ALL TRANSFORMER TESTS PASSED\n";
    else
        std::cout << failures << " TRANSFORMER TESTS FAILED\n";
    return failures == 0 ? 0 : 1;
}

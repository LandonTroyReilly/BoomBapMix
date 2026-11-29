#include "PluginProcessor.h"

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

void processSine (BoomBapSpectrumAudioProcessor& p, float freq, float amp, int total, double& phase)
{
    constexpr double sr = 48000.0;
    int done = 0;
    while (done < total)
    {
        const int n = std::min (512, total - done);
        juce::AudioBuffer<float> buffer (2, n);
        for (int i = 0; i < n; ++i)
        {
            phase += 6.283185307179586 * (double) freq / sr;
            const float s = amp * std::sin ((float) phase);
            buffer.setSample (0, i, s);
            buffer.setSample (1, i, s);
        }
        juce::MidiBuffer midi;
        p.processBlock (buffer, midi);
        done += n;
    }
}

bool anyRed (BoomBapSpectrumAudioProcessor& p)
{
    for (int i = 0; i < BoomBapSpectrumAudioProcessor::bandCount; ++i)
        if (p.bandRed (i))
            return true;
    return false;
}

bool highRed (BoomBapSpectrumAudioProcessor& p)
{
    for (int i = 8; i < BoomBapSpectrumAudioProcessor::bandCount; ++i)
        if (p.bandRed (i))
            return true;
    return false;
}
}

int main()
{
    {
        BoomBapSpectrumAudioProcessor p;
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        for (int i = 0; i < 256; ++i)
        {
            const float s = 0.2f * std::sin (0.05f * (float) i);
            buffer.setSample (0, i, s);
            buffer.setSample (1, i, s * 0.5f);
        }
        const auto input = buffer;
        juce::MidiBuffer midi;
        p.processBlock (buffer, midi);
        bool same = true;
        for (int ch = 0; ch < 2 && same; ++ch)
            for (int i = 0; i < 256; ++i)
                same = same && buffer.getSample (ch, i) == input.getSample (ch, i);
        expect (same, "monitor off is an exact copy");
    }

    {
        BoomBapSpectrumAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        double phase = 0.0;
        processSine (p, 80.f, 0.2f, 24000, phase);
        expect (p.bandShare (2) > p.bandShare (7) * 4.f, "80 Hz energy sits in 60-100, not 1.5-4 kHz");
    }

    {
        BoomBapSpectrumAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        double phase = 0.0;
        processSine (p, 8000.f, 0.2f, 9600, phase);
        expect (! anyRed (p), "a short 8 kHz tone does not turn a band red");
        processSine (p, 8000.f, 0.2f, 48000 * 3 - 9600, phase);
        expect (highRed (p), "a sustained 8 kHz tone turns a high band red");
        expect (! p.bandRed (2), "that 8 kHz tone does not turn 60-100 red");
    }

    {
        BoomBapSpectrumAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        double phase = 0.0;
        processSine (p, 80.f, 0.1f, 48000, phase);
        p.captureReference();
        processSine (p, 80.f, 0.45f, 48000 * 3, phase);
        expect (! anyRed (p), "a louder copy of the same tone does not go red");
    }

    {
        BoomBapSpectrumAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        buffer.clear();
        juce::MidiBuffer midi;
        for (int i = 0; i < 300; ++i)
            p.processBlock (buffer, midi);
        expect (! anyRed (p), "silence does not go red");
    }

    {
        BoomBapSpectrumAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        double phase = 0.0;
        processSine (p, 1000.f, 0.5f, 48000, phase);
        BoomBapSpectrumAudioProcessor::SpectrumFrame frame {};
        expect (p.copySpectrum (frame), "a tone publishes a spectrum");
        const double sr = p.spectrumSampleRate();
        auto binAt = [&] (float hz)
        {
            return std::clamp ((int) std::lround (hz * (double) BoomBapSpectrumAudioProcessor::fftSize / sr),
                               1, BoomBapSpectrumAudioProcessor::spectrumBins - 1);
        };
        const int tone = binAt (1000.f);
        const int away = binAt (100.f);
        float toneDb = -100.f;
        for (int bin = tone - 3; bin <= tone + 3; ++bin)
            toneDb = std::max (toneDb, frame.left[bin]);
        expect (toneDb > frame.left[away] + 12.f, "1 kHz rises on the spectrum");
    }

    {
        BoomBapSpectrumAudioProcessor p;
        expect (p.getNumPrograms() == 1, "the host sees one program so a project recall keeps the knobs");
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter ("sp.output")))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (-4.f));
        p.loadFactoryPreset (2);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        BoomBapSpectrumAudioProcessor restored;
        restored.setStateInformation (state.getData(), (int) state.getSize());
        restored.setCurrentProgram (0);
        expect (restored.getFactoryPresetIndex() == 2, "the saved preset name comes back");
        expect (std::abs (restored.apvts.getRawParameterValue ("sp.output")->load() + 4.f) < 0.05f,
                "a saved spectrum setting survives the host program change");
    }

    if (failures == 0)
        std::cout << "ALL SPECTRUM TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

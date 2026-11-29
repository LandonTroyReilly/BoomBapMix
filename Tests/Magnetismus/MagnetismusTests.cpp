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

void setRaw (BoomBapMagnetismusAudioProcessor& p, const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

juce::AudioBuffer<float> sine (float amp, int n)
{
    juce::AudioBuffer<float> buffer (2, n);
    for (int i = 0; i < n; ++i)
    {
        const float s = amp * std::sin (6.2831853f * 220.f * (float) i / 48000.f);
        buffer.setSample (0, i, s);
        buffer.setSample (1, i, s);
    }
    return buffer;
}

float rmsFrom (const juce::AudioBuffer<float>& buffer, int from)
{
    double energy = 0.0;
    int count = 0;
    for (int i = from; i < buffer.getNumSamples(); ++i)
    {
        energy += (double) buffer.getSample (0, i) * (double) buffer.getSample (0, i);
        ++count;
    }
    return count > 0 ? (float) std::sqrt (energy / (double) count) : 0.f;
}

float meanAbs (const juce::AudioBuffer<float>& buffer, int n)
{
    double sum = 0.0;
    const int count = std::min (n, buffer.getNumSamples());
    for (int i = 0; i < count; ++i)
        sum += std::abs (buffer.getSample (0, i));
    return count > 0 ? (float) (sum / (double) count) : 0.f;
}
}

int main()
{
    {
        BoomBapMagnetismusAudioProcessor p;
        p.prepareToPlay (48000.0, 256);
        auto buffer = sine (0.1f, 1024);
        const auto input = buffer;
        juce::MidiBuffer midi;
        p.processBlock (buffer, midi);
        bool same = true;
        bool finite = true;
        for (int i = 0; i < 1024; ++i)
        {
            same = same && buffer.getSample (0, i) == input.getSample (0, i);
            finite = finite && std::isfinite (buffer.getSample (0, i));
        }
        expect (same && finite, "quiet defaults leave a modest sine unchanged");
    }

    {
        BoomBapMagnetismusAudioProcessor p;
        setRaw (p, "mg.threshold", -24.f);
        setRaw (p, "mg.ratio", 4.f);
        setRaw (p, "mg.timing", 0.f);
        p.prepareToPlay (48000.0, 256);
        auto buffer = sine (0.6f, 24000);
        const float dry = rmsFrom (buffer, 12000);
        juce::MidiBuffer midi;
        p.processBlock (buffer, midi);
        expect (rmsFrom (buffer, 12000) < dry * 0.75f, "a hot sine above a low threshold is reduced");
    }

    {
        auto step = [] (int timing)
        {
            BoomBapMagnetismusAudioProcessor p;
            setRaw (p, "mg.threshold", -20.f);
            setRaw (p, "mg.ratio", 4.f);
            setRaw (p, "mg.timing", (float) timing);
            p.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buffer (2, 2048);
            for (int i = 0; i < 2048; ++i)
            {
                buffer.setSample (0, i, 0.8f);
                buffer.setSample (1, i, 0.8f);
            }
            juce::MidiBuffer midi;
            p.processBlock (buffer, midi);
            return meanAbs (buffer, 256);
        };
        expect (step (0) < step (9) * 0.9f, "timing 0 reduces the first 256 samples more than timing 9");
    }

    {
        auto impulse = [] (int flux)
        {
            BoomBapMagnetismusAudioProcessor p;
            setRaw (p, "mg.threshold", 10.f);
            setRaw (p, "mg.intensity", 100.f);
            setRaw (p, "mg.flux", (float) flux);
            p.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buffer (2, 2048);
            buffer.clear();
            buffer.setSample (0, 0, 1.f);
            buffer.setSample (1, 0, 1.f);
            juce::MidiBuffer midi;
            p.processBlock (buffer, midi);
            return buffer;
        };
        const auto nickel = impulse (0);
        const auto eisen = impulse (2);
        double diff = 0.0;
        bool finite = true;
        for (int i = 0; i < 2048; ++i)
        {
            diff += std::abs (nickel.getSample (0, i) - eisen.getSample (0, i));
            finite = finite && std::isfinite (nickel.getSample (0, i)) && std::isfinite (eisen.getSample (0, i));
        }
        expect (diff / 2048.0 > 1.0e-4 && finite, "nickel and eisen differ on an impulse");
    }

    {
        BoomBapMagnetismusAudioProcessor p;
        expect (p.getProgramName (1).contains ("Nickel"), "program 1 is the nickel snare edge");
        p.loadFactoryPreset (1);
        expect (p.apvts.getRawParameterValue ("mg.intensity")->load() > 0.f, "the nickel program turns flux on");
        setRaw (p, "mg.threshold", -8.f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        BoomBapMagnetismusAudioProcessor restored;
        restored.setStateInformation (state.getData(), (int) state.getSize());
        restored.setCurrentProgram (0);
        expect (restored.getFactoryPresetIndex() == 1, "the saved preset name comes back");
        expect (std::abs (restored.apvts.getRawParameterValue ("mg.threshold")->load() + 8.f) < 0.05f,
                "a saved magnetismus setting survives the host program change");
    }

    if (failures == 0)
        std::cout << "ALL MAGNETISMUS TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

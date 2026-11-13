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

void setRaw (BoomBapDrumPunchAudioProcessor& p, const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

float peak (const juce::AudioBuffer<float>& buffer)
{
    float m = 0.f;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        m = std::max (m, std::abs (buffer.getSample (0, i)));
    return m;
}
}

int main()
{
    {
        BoomBapDrumPunchAudioProcessor p;
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        for (int i = 0; i < 256; ++i)
        {
            const float x = 0.2f * std::sin (6.2831853f * 80.f * (float) i / 48000.f);
            buffer.setSample (0, i, x);
            buffer.setSample (1, i, x * 0.5f);
        }
        const auto input = buffer;
        juce::MidiBuffer midi;
        p.processBlock (buffer, midi);
        bool same = true;
        for (int ch = 0; ch < 2 && same; ++ch)
            for (int i = 0; i < 256; ++i)
                same = same && buffer.getSample (ch, i) == input.getSample (ch, i);
        expect (same && p.getLatencySamples() == 0, "centre punch is an exact copy");
    }

    {
        auto burst = [] (float punch, int profile)
        {
            BoomBapDrumPunchAudioProcessor p;
            setRaw (p, "dp.punch", punch);
            setRaw (p, "dp.profile", (float) profile);
            p.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buffer (2, 2048);
            for (int i = 0; i < 180; ++i)
            {
                buffer.setSample (0, i, 0.5f);
                buffer.setSample (1, i, 0.25f);
            }
            juce::MidiBuffer midi;
            p.processBlock (buffer, midi);
            return buffer;
        };
        const auto up = burst (1.f, 0);
        const auto down = burst (-1.f, 0);
        const auto bus = burst (1.f, 3);
        expect (peak (up) > 0.55f, "positive punch raises the hit");
        expect (peak (down) < 0.45f, "negative punch softens the hit");
        expect (peak (up) > peak (bus) + 0.02f, "bus profile moves less than kick");
        const float ratio = std::abs (up.getSample (1, 20) / std::max (1.0e-6f, up.getSample (0, 20)));
        expect (std::abs (ratio - 0.5f) < 0.02f, "both channels share one gain");
    }

    if (failures == 0)
        std::cout << "ALL DRUM PUNCH TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

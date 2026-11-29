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

void setRaw (BoomBapNoiseAudioProcessor& p, const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void render (BoomBapNoiseAudioProcessor& p, juce::AudioBuffer<float>& buffer, int block)
{
    juce::MidiBuffer midi;
    int done = 0;
    while (done < buffer.getNumSamples())
    {
        const int n = std::min (block, buffer.getNumSamples() - done);
        juce::AudioBuffer<float> chunk (2, n);
        for (int i = 0; i < n; ++i)
        {
            chunk.setSample (0, i, buffer.getSample (0, done + i));
            chunk.setSample (1, i, buffer.getSample (1, done + i));
        }
        p.processBlock (chunk, midi);
        for (int i = 0; i < n; ++i)
        {
            buffer.setSample (0, done + i, chunk.getSample (0, i));
            buffer.setSample (1, done + i, chunk.getSample (1, i));
        }
        done += n;
    }
}

float noiseRms (const juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, int from)
{
    double energy = 0.0;
    int count = 0;
    for (int i = from; i < out.getNumSamples(); ++i)
    {
        const double d = (double) out.getSample (0, i) - (double) in.getSample (0, i);
        energy += d * d;
        ++count;
    }
    return count > 0 ? (float) std::sqrt (energy / (double) count) : 0.f;
}
}

int main()
{
    {
        BoomBapNoiseAudioProcessor p;
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        for (int i = 0; i < 256; ++i)
        {
            buffer.setSample (0, i, 0.2f);
            buffer.setSample (1, i, -0.1f);
        }
        const auto input = buffer;
        render (p, buffer, 128);
        bool same = true;
        for (int ch = 0; ch < 2 && same; ++ch)
            for (int i = 0; i < 256; ++i)
                same = same && buffer.getSample (ch, i) == input.getSample (ch, i);
        expect (same, "all layers off is an exact copy");
    }

    {
        auto make = [] (int seed, int block)
        {
            BoomBapNoiseAudioProcessor p;
            setRaw (p, "nz.seed", (float) seed);
            setRaw (p, "nz.l1.type", 2.f);
            setRaw (p, "nz.l1.level", -12.f);
            setRaw (p, "nz.duck", 0.f);
            p.prepareToPlay (48000.0, block);
            juce::AudioBuffer<float> buffer (2, 1024);
            buffer.clear();
            render (p, buffer, block);
            return buffer;
        };
        const auto a = make (11, 128);
        const auto b = make (11, 1024);
        const auto c = make (99, 128);
        bool same = true;
        bool finite = true;
        double diff = 0.0;
        for (int i = 0; i < 1024; ++i)
        {
            same = same && a.getSample (0, i) == b.getSample (0, i);
            finite = finite && std::isfinite (a.getSample (0, i));
            diff += std::abs (a.getSample (0, i) - c.getSample (0, i));
        }
        expect (same, "the same seed matches across block sizes");
        expect (diff > 0.5, "a different seed changes the noise");
        expect (finite, "noise stays finite");
    }

    {
        auto bed = [] (float input)
        {
            BoomBapNoiseAudioProcessor p;
            setRaw (p, "nz.l1.type", 2.f);
            setRaw (p, "nz.l1.level", -12.f);
            setRaw (p, "nz.duck", 1.f);
            p.prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buffer (2, 24000);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                buffer.setSample (0, i, input);
                buffer.setSample (1, i, input);
            }
            const auto dry = buffer;
            render (p, buffer, 256);
            return noiseRms (buffer, dry, 12000);
        };
        expect (bed (0.5f) < bed (0.f) * 0.6f, "a hot input ducks the noise");
    }

    {
        BoomBapNoiseAudioProcessor p;
        setRaw (p, "nz.l1.type", 3.f);
        setRaw (p, "nz.l1.level", -6.f);
        setRaw (p, "nz.mains", 0.f);
        setRaw (p, "nz.duck", 0.f);
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 48000);
        buffer.clear();
        render (p, buffer, 256);
        std::vector<float> mono ((size_t) buffer.getNumSamples());
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            mono[(size_t) i] = buffer.getSample (0, i);
        const float at50 = boom::sineMag (mono.data(), (int) mono.size(), 50.f, 48000.f);
        const float at200 = boom::sineMag (mono.data(), (int) mono.size(), 200.f, 48000.f);
        expect (at50 > at200 * 4.f, "50 Hz hum is stronger at 50 Hz than at 200 Hz");
    }

    {
        auto renderType = [] (float type, float level)
        {
            BoomBapNoiseAudioProcessor p;
            setRaw (p, "nz.l1.type", type);
            setRaw (p, "nz.l1.level", level);
            setRaw (p, "nz.duck", 0.f);
            p.prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buffer (2, 48000);
            buffer.clear();
            render (p, buffer, 256);
            return buffer;
        };
        auto rmsOf = [] (const juce::AudioBuffer<float>& buffer)
        {
            double energy = 0.0;
            for (int i = 4000; i < buffer.getNumSamples(); ++i)
                energy += (double) buffer.getSample (0, i) * (double) buffer.getSample (0, i);
            return (float) std::sqrt (energy / (double) (buffer.getNumSamples() - 4000));
        };
        auto highOverLow = [] (const juce::AudioBuffer<float>& buffer)
        {
            double lowE = 0.0;
            double highE = 0.0;
            float low = 0.f;
            for (int i = 4000; i < buffer.getNumSamples(); ++i)
            {
                const float x = buffer.getSample (0, i);
                low += 0.02f * (x - low);
                lowE += (double) low * (double) low;
                const float high = x - low;
                highE += (double) high * (double) high;
            }
            return (float) (highE / std::max (1.0e-12, lowE));
        };
        const auto rain = renderType (7.f, -12.f);
        const auto storm = renderType (11.f, -12.f);
        const auto rainAgain = renderType (7.f, -12.f);
        bool rainSame = true;
        bool finite = true;
        bool wide = false;
        for (int i = 0; i < rain.getNumSamples(); ++i)
        {
            rainSame = rainSame && rain.getSample (0, i) == rainAgain.getSample (0, i);
            finite = finite && std::isfinite (rain.getSample (0, i)) && std::isfinite (storm.getSample (0, i));
            wide = wide || std::abs (rain.getSample (0, i) - rain.getSample (1, i)) > 0.0001f;
        }
        expect (rmsOf (rain) > 0.01f, "rain is a continuous bed, not sparse ticks");
        expect (highOverLow (rain) > 1.5f, "rain sits in the top, not the rumble");
        expect (rmsOf (storm) > rmsOf (rain), "storm is heavier than rain");
        expect (rainSame && finite && wide, "rain repeats from the seed and moves in stereo");

        BoomBapNoiseAudioProcessor presets;
        expect (presets.getFactoryPresetCount() >= 24, "the noise bank has the extra combinations");
        expect (presets.getNumPrograms() == 1, "the host sees one program so a project recall keeps the knobs");
        expect (presets.getProgramName (0) == "Clean Wax", "clean preset stays first");
        bool foundRain = false;
        for (int i = 0; i < presets.getFactoryPresetCount(); ++i)
            foundRain = foundRain || presets.getProgramName (i) == "Rain Outside";
        expect (foundRain, "Rain Outside is still in the bank");
        presets.loadFactoryPreset (0);
        expect (presets.apvts.getRawParameterValue ("nz.l1.type")->load() < 0.5f, "Clean Wax leaves the layers off");

        presets.loadFactoryPreset (3);
        setRaw (presets, "nz.output", -6.f);
        juce::MemoryBlock state;
        presets.getStateInformation (state);
        BoomBapNoiseAudioProcessor restored;
        restored.setStateInformation (state.getData(), (int) state.getSize());
        restored.setCurrentProgram (0);
        expect (restored.getFactoryPresetIndex() == 3, "the saved preset name comes back");
        expect (std::abs (restored.apvts.getRawParameterValue ("nz.output")->load() + 6.f) < 0.05f,
                "a saved noise setting survives the host program change");
    }

    if (failures == 0)
        std::cout << "ALL NOISE TESTS PASSED\n";
    return failures == 0 ? 0 : 1;
}

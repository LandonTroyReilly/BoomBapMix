#include "Parameters/ParameterIds.h"
#include "PluginProcessor.h"

#include <cmath>
#include <functional>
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

void setRaw (BoomBapHarmonicsAudioProcessor& processor, const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void fillNoise (juce::AudioBuffer<float>& buffer, uint32_t seed)
{
    uint32_t state = seed == 0 ? 1u : seed;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        state = state * 1664525u + 1013904223u;
        const float x = (((state >> 8) & 65535u) / 65535.f) * 0.8f - 0.4f;
        buffer.setSample (0, i, x);
        buffer.setSample (1, i, x * 0.75f);
    }
}

bool exactMatch (const juce::AudioBuffer<float>& input, const juce::AudioBuffer<float>& output)
{
    if (input.getNumSamples() != output.getNumSamples())
        return false;
    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < input.getNumSamples(); ++i)
            if (output.getSample (channel, i) != input.getSample (channel, i))
                return false;
    return true;
}

bool delayedMatch (const juce::AudioBuffer<float>& input, const juce::AudioBuffer<float>& output, int delay)
{
    if (delay < 0 || input.getNumSamples() != output.getNumSamples() || delay >= input.getNumSamples())
        return false;
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int i = 0; i < delay; ++i)
            if (std::abs (output.getSample (channel, i)) > 1.0e-6f)
                return false;
        for (int i = delay; i < input.getNumSamples(); ++i)
            if (output.getSample (channel, i) != input.getSample (channel, i - delay))
                return false;
    }
    return true;
}

struct Take
{
    std::vector<float> samples;
};

Take render (BoomBapHarmonicsAudioProcessor& processor, int total, const std::function<float (int)>& sample)
{
    Take take;
    take.samples.resize ((size_t) total);
    juce::MidiBuffer midi;
    int done = 0;
    while (done < total)
    {
        const int count = std::min (512, total - done);
        juce::AudioBuffer<float> buffer (2, count);
        for (int i = 0; i < count; ++i)
        {
            const float x = sample (done + i);
            buffer.setSample (0, i, x);
            buffer.setSample (1, i, x);
        }
        processor.processBlock (buffer, midi);
        for (int i = 0; i < count; ++i)
            take.samples[(size_t) (done + i)] = buffer.getSample (0, i);
        done += count;
    }
    return take;
}

float magnitude (const Take& take, float frequency)
{
    constexpr int sr = 48000;
    const int period = std::max (1, (int) std::lround ((double) sr / (double) frequency));
    const int n = period * 16;
    if ((int) take.samples.size() < n)
        return 0.f;
    const int start = (int) take.samples.size() - n;
    double real = 0.0;
    double imag = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double phase = 6.283185307179586 * (double) frequency * (double) i / (double) sr;
        const double x = take.samples[(size_t) (start + i)];
        real += x * std::cos (phase);
        imag += x * std::sin (phase);
    }
    return (float) (2.0 * std::sqrt (real * real + imag * imag) / (double) n);
}

bool allFinite (const Take& take, float limit)
{
    for (float x : take.samples)
        if (! std::isfinite (x) || std::abs (x) > limit)
            return false;
    return true;
}

void prepare (BoomBapHarmonicsAudioProcessor& processor)
{
    processor.prepareToPlay (48000.0, 512);
}

void armClip (BoomBapHarmonicsAudioProcessor& processor, int variant, float drive, float context)
{
    setRaw (processor, bbh::quality, 0.f);
    setRaw (processor, bbh::typeId[0], (float) bbh::typeClip);
    setRaw (processor, bbh::variantId[0], (float) variant);
    setRaw (processor, bbh::driveId[0], drive);
    setRaw (processor, bbh::mixId[0], 100.f);
    setRaw (processor, bbh::trimId[0], 0.f);
    setRaw (processor, bbh::contextId[0], context);
    setRaw (processor, bbh::bassId[0], 0.f);
    setRaw (processor, bbh::topId[0], 0.f);
    setRaw (processor, bbh::focusId[0], 0.f);
    setRaw (processor, bbh::bypassId[0], 0.f);
}
}

int main()
{
    {
        BoomBapHarmonicsAudioProcessor processor;
        setRaw (processor, bbh::quality, 0.f);
        prepare (processor);
        juce::AudioBuffer<float> buffer (2, 256);
        fillNoise (buffer, 7u);
        const auto input = buffer;
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
        expect (processor.getLatencySamples() == 0 && exactMatch (input, buffer),
                "Empty rack at Quality Off is an exact copy");
    }

    {
        BoomBapHarmonicsAudioProcessor processor;
        setRaw (processor, bbh::quality, 1.f);
        setRaw (processor, bbh::typeId[0], (float) bbh::typeDiode);
        setRaw (processor, bbh::variantId[0], 1.f);
        setRaw (processor, bbh::driveId[0], 20.f);
        setRaw (processor, bbh::mixId[0], 0.f);
        prepare (processor);
        juce::AudioBuffer<float> buffer (2, 12000);
        fillNoise (buffer, 99u);
        const auto input = buffer;
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
        const int delay = processor.getLatencySamples();
        expect (delay > 0 && delayedMatch (input, buffer, delay), "Mix at 0% matches the delayed dry path at Eco");
        if (delay <= 0 || ! delayedMatch (input, buffer, delay))
            std::cout << "  latency " << delay << "\n";
    }

    {
        auto measure = [] (int variant, float harmonic)
        {
            BoomBapHarmonicsAudioProcessor processor;
            setRaw (processor, bbh::quality, 0.f);
            setRaw (processor, bbh::typeId[0], (float) bbh::typeDiode);
            setRaw (processor, bbh::variantId[0], (float) variant);
            setRaw (processor, bbh::driveId[0], 14.f);
            setRaw (processor, bbh::mixId[0], 100.f);
            setRaw (processor, bbh::contextId[0], 0.5f);
            prepare (processor);
            auto take = render (processor, 24000, [] (int i)
            {
                return 0.45f * std::sin (6.2831853f * 480.f * (float) i / 48000.f);
            });
            return magnitude (take, 480.f * harmonic);
        };
        const float odd2 = measure (0, 2.f);
        const float odd3 = measure (0, 3.f);
        const float even2 = measure (1, 2.f);
        const bool symmetric = odd3 > 0.02f && odd3 > odd2 * 3.f;
        const bool asymmetric = even2 > 0.02f && even2 > odd2 * 2.f;
        expect (symmetric, "Symmetric diode on a centred sine is dominated by odd harmonics");
        expect (asymmetric, "Asymmetric diode raises the second harmonic");
        if (! symmetric || ! asymmetric)
            std::cout << "  symmetric H2 " << odd2 << " H3 " << odd3 << " asymmetric H2 " << even2 << "\n";
    }

    {
        auto fundamental = [] (int variant)
        {
            BoomBapHarmonicsAudioProcessor processor;
            setRaw (processor, bbh::quality, 0.f);
            setRaw (processor, bbh::typeId[0], (float) bbh::typeTransformer);
            setRaw (processor, bbh::variantId[0], (float) variant);
            setRaw (processor, bbh::driveId[0], 10.f);
            setRaw (processor, bbh::mixId[0], 100.f);
            setRaw (processor, bbh::contextId[0], 0.5f);
            setRaw (processor, bbh::bassId[0], 0.f);
            setRaw (processor, bbh::topId[0], 0.f);
            prepare (processor);
            auto take = render (processor, 36000, [] (int i)
            {
                return 0.55f * std::sin (6.2831853f * 60.f * (float) i / 48000.f);
            });
            return magnitude (take, 60.f);
        };
        const float nickel = fundamental (0);
        const float steel = fundamental (1);
        expect (nickel > steel * 1.25f && std::abs (nickel - steel) > 0.01f,
                "Nickel and steel transformers differ on a 60 Hz tone at the same drive, and steel strains the low tone more");
        if (! (nickel > steel * 1.25f))
            std::cout << "  nickel " << nickel << " steel " << steel << "\n";
    }

    {
        auto tone = [] (float frequency)
        {
            BoomBapHarmonicsAudioProcessor processor;
            armClip (processor, 1, 12.f, 1.f);
            setRaw (processor, bbh::bassId[0], 2.f);
            setRaw (processor, bbh::hzId[0], 180.f);
            prepare (processor);
            auto take = render (processor, 48000, [frequency] (int i)
            {
                return 0.5f * std::sin (6.2831853f * frequency * (float) i / 48000.f);
            });
            return magnitude (take, frequency);
        };
        const float low = tone (50.f);
        const float mid = tone (1000.f);
        const float lowDb = 20.f * std::log10 (std::max (low, 1.0e-8f) / 0.5f);
        expect (std::abs (lowDb) <= 0.5f && mid < 0.5f * 0.75f,
                "Bass Protect holds a 50 Hz fundamental within about 0.5 dB while a midrange tone in the same slot is reduced");
        if (std::abs (lowDb) > 0.5f || mid >= 0.5f * 0.75f)
            std::cout << "  50 Hz dB " << lowDb << " 1 kHz mag " << mid << "\n";
    }

    {
        auto level = [] (float frequency)
        {
            BoomBapHarmonicsAudioProcessor processor;
            armClip (processor, 0, -18.f, 0.5f);
            setRaw (processor, bbh::topId[0], 100.f);
            prepare (processor);
            auto take = render (processor, 24000, [frequency] (int i)
            {
                return 0.25f * std::sin (6.2831853f * frequency * (float) i / 48000.f);
            });
            return 20.f * std::log10 (std::max (magnitude (take, frequency), 1.0e-8f) / 0.25f);
        };
        const float high = level (8000.f);
        const float low = level (200.f);
        expect (high < low - 1.f, "Top Round lowers an 8 kHz tone more than a 200 Hz tone");
        if (! (high < low - 1.f))
            std::cout << "  8 kHz " << high << " dB  200 Hz " << low << " dB\n";
    }

    {
        BoomBapHarmonicsAudioProcessor processor;
        setRaw (processor, bbh::quality, 0.f);
        setRaw (processor, bbh::typeId[0], (float) bbh::typeHarmonic);
        setRaw (processor, bbh::variantId[0], 0.f);
        setRaw (processor, bbh::driveId[0], 0.f);
        setRaw (processor, bbh::mixId[0], 100.f);
        setRaw (processor, bbh::contextId[0], 1.f);
        prepare (processor);
        auto take = render (processor, 24000, [] (int i)
        {
            return 0.85f * std::sin (6.2831853f * 480.f * (float) i / 48000.f);
        });
        const float second = magnitude (take, 960.f);
        const float third = magnitude (take, 1440.f);
        expect (second > 0.12f && second > third * 4.f, "Harmonic designer H2 on a sine produces energy at twice the frequency");
        if (! (second > 0.12f && second > third * 4.f))
            std::cout << "  H2 " << second << " H3 " << third << "\n";
    }

    {
        auto chain = [] (bool transformerFirst)
        {
            BoomBapHarmonicsAudioProcessor processor;
            setRaw (processor, bbh::quality, 0.f);
            const int first = transformerFirst ? bbh::typeTransformer : bbh::typeTriode;
            const int second = transformerFirst ? bbh::typeTriode : bbh::typeTransformer;
            setRaw (processor, bbh::typeId[0], (float) first);
            setRaw (processor, bbh::variantId[0], transformerFirst ? 1.f : 0.f);
            setRaw (processor, bbh::driveId[0], transformerFirst ? 6.f : 6.f);
            setRaw (processor, bbh::mixId[0], 100.f);
            setRaw (processor, bbh::typeId[1], (float) second);
            setRaw (processor, bbh::variantId[1], transformerFirst ? 0.f : 1.f);
            setRaw (processor, bbh::driveId[1], 6.f);
            setRaw (processor, bbh::mixId[1], 100.f);
            prepare (processor);
            return render (processor, 36000, [] (int i)
            {
                const float t = (float) i / 48000.f;
                return 0.5f * std::sin (6.2831853f * 60.f * t) + 0.22f * std::sin (6.2831853f * 180.f * t);
            });
        };
        const auto forward = chain (true);
        const auto reverse = chain (false);
        const int n = 8000;
        double diff = 0.0;
        const int start = (int) forward.samples.size() - n;
        for (int i = 0; i < n; ++i)
            diff += std::abs (forward.samples[(size_t) (start + i)] - reverse.samples[(size_t) (start + i)]);
        diff /= (double) n;
        expect (diff > 0.01, "Transformer-then-triode and triode-then-transformer do not match on a bass-heavy tone");
        if (diff <= 0.01)
            std::cout << "  mean abs diff " << diff << "\n";
    }

    {
        auto stress = [] (int quality, int total, const std::function<float (int)>& sample)
        {
            BoomBapHarmonicsAudioProcessor processor;
            setRaw (processor, bbh::quality, (float) quality);
            for (int slot = 0; slot < 6; ++slot)
            {
                setRaw (processor, bbh::typeId[slot], (float) (slot + 1));
                setRaw (processor, bbh::variantId[slot], 1.f);
                setRaw (processor, bbh::driveId[slot], 30.f);
                setRaw (processor, bbh::mixId[slot], 100.f);
            }
            prepare (processor);
            return allFinite (render (processor, total, sample), 8.f);
        };
        const bool silence = stress (0, 4096, [] (int) { return 0.f; });
        const bool sine = stress (0, 8192, [] (int i)
        {
            return 0.9f * std::sin (6.2831853f * 1000.f * (float) i / 48000.f);
        });
        const bool bass = stress (0, 8192, [] (int) { return 0.8f; });
        const bool eco = stress (1, 2048, [] (int i)
        {
            return 0.7f * std::sin (6.2831853f * 80.f * (float) i / 48000.f);
        });
        expect (silence && sine && bass && eco, "Six driven stages stay finite on silence, a hot sine, and a DC-like bass tone");
    }

    {
        BoomBapHarmonicsAudioProcessor processor;
        processor.setCurrentProgram (1);
        int order[6] = {};
        processor.copyOrder (order);
        const bool loaded = std::lround (processor.raw (bbh::typeId[0])) == bbh::typeTransformer
            && std::lround (processor.raw (bbh::typeId[1])) == bbh::typeTape
            && std::abs (processor.raw (bbh::driveId[0]) - 1.5f) < 0.05f
            && std::abs (processor.raw (bbh::driveId[1]) - 1.5f) < 0.05f
            && order[0] == 0 && order[1] == 1;

        juce::MemoryBlock state;
        processor.getStateInformation (state);
        processor.setCurrentProgram (0);
        const bool cleared = std::lround (processor.raw (bbh::typeId[0])) == bbh::typeBypass;
        processor.setStateInformation (state.getData(), (int) state.getSize());
        int restored[6] = {};
        processor.copyOrder (restored);
        const bool recalled = cleared
            && std::lround (processor.raw (bbh::typeId[0])) == bbh::typeTransformer
            && std::lround (processor.raw (bbh::typeId[1])) == bbh::typeTape
            && std::abs (processor.raw (bbh::driveId[0]) - 1.5f) < 0.05f
            && restored[0] == 0 && restored[1] == 1;
        expect (loaded && recalled, "Rounded & Fat recall restores order, types, and drive");
    }

    {
        BoomBapHarmonicsAudioProcessor processor;
        prepare (processor);
        const int reads = processor.diskReads.load();
        auto take = render (processor, 2048, [] (int i)
        {
            return 0.2f * std::sin (6.2831853f * 220.f * (float) i / 48000.f);
        });
        expect (processor.diskReads.load() == reads && reads == 0 && allFinite (take, 8.f),
                "processBlock does not allocate or read the disk");
    }

    if (failures == 0)
        std::cout << "ALL HARMONICS TESTS PASSED\n";
    else
        std::cout << failures << " HARMONICS TESTS FAILED\n";
    return failures == 0 ? 0 : 1;
}

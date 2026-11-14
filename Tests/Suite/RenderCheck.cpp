#include "boombap/Biquad.h"
#include "boombap/DrumsProcessor.h"
#include "boombap/EchoProcessor.h"
#include "boombap/LofiProcessor.h"
#include "boombap/LoopProcessor.h"
#include "boombap/LowEndProcessor.h"
#include "boombap/SamplesProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace
{

struct Check
{
    int fails = 0;
    std::ofstream log { "rendercheck-log.txt" };

    void expect (bool condition, const std::string& message)
    {
        const std::string line = std::string (condition ? "PASS " : "FAIL ") + message;
        log << line << '\n';
        (condition ? std::cout : std::cerr) << line << '\n';
        if (! condition)
            ++fails;
    }
};

int findPreset (boombap::BoomBapProcessor& processor, const char* name)
{
    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
        if (processor.getFactoryPresetName (i) == name)
            return i;

    return -1;
}

void prepare (boombap::BoomBapProcessor& processor, double sampleRate, int block)
{
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (juce::AudioChannelSet::stereo());
    layout.outputBuses.add (juce::AudioChannelSet::stereo());

    if (processor.getBusCount (true) > 1)
        layout.inputBuses.add (juce::AudioChannelSet::disabled());

    processor.setBusesLayout (layout);
    processor.setRateAndBufferSizeDetails (sampleRate, block);
    processor.prepareToPlay (sampleRate, block);
}

std::vector<float> render (boombap::BoomBapProcessor& processor, const std::vector<float>& input,
                           double sampleRate, int block)
{
    prepare (processor, sampleRate, block);

    std::vector<float> output (input.size(), 0.f);
    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;

    for (size_t pos = 0; pos < input.size(); pos += (size_t) block)
    {
        buffer.clear();
        const int count = (int) std::min ((size_t) block, input.size() - pos);

        for (int i = 0; i < count; ++i)
        {
            buffer.setSample (0, i, input[pos + (size_t) i]);
            buffer.setSample (1, i, input[pos + (size_t) i]);
        }

        processor.processBlock (buffer, midi);

        for (int i = 0; i < count; ++i)
            output[pos + (size_t) i] = buffer.getSample (0, i);
    }

    return output;
}

std::vector<float> tone (double sampleRate, double seconds, double frequency, float amplitude)
{
    const int count = (int) std::llround (sampleRate * seconds);
    std::vector<float> signal ((size_t) count);

    for (int i = 0; i < count; ++i)
        signal[(size_t) i] = amplitude * (float) std::sin (2.0 * boombap::pi * frequency * i / sampleRate);

    return signal;
}

std::vector<float> mixed (double sampleRate, double seconds)
{
    const int count = (int) std::llround (sampleRate * seconds);
    std::vector<float> signal ((size_t) count);

    for (int i = 0; i < count; ++i)
    {
        const float a = 0.2f * (float) std::sin (2.0 * boombap::pi * 80.0 * i / sampleRate);
        const float b = 0.15f * (float) std::sin (2.0 * boombap::pi * 1000.0 * i / sampleRate);
        signal[(size_t) i] = a + b + (i % 5000 == 0 ? 0.6f : 0.f);
    }

    return signal;
}

float bandRms (const std::vector<float>& signal, double sampleRate, bool highPass, float frequency)
{
    boombap::Biquad filter;
    if (highPass)
        filter.setHighPass (sampleRate, frequency, 0.707f);
    else
        filter.setLowPass (sampleRate, frequency, 0.707f);

    double energy = 0.0;
    for (float sample : signal)
    {
        const float filtered = filter.process (sample);
        energy += (double) filtered * filtered;
    }

    return (float) std::sqrt (energy / (double) std::max<size_t> (1, signal.size()));
}

float maxAbsIn (const std::vector<float>& signal, int start, int end)
{
    float peak = 0.f;
    const int last = std::min (end, (int) signal.size());
    for (int i = std::max (0, start); i < last; ++i)
        peak = std::max (peak, std::fabs (signal[(size_t) i]));
    return peak;
}

float meanAbsDiff (const std::vector<float>& a, const std::vector<float>& b)
{
    const size_t count = std::min (a.size(), b.size());
    double total = 0.0;
    for (size_t i = 0; i < count; ++i)
        total += std::fabs ((double) a[i] - (double) b[i]);
    return (float) (total / (double) std::max<size_t> (1, count));
}

float positivePeriod (const std::vector<float>& signal, int start, int end)
{
    std::vector<int> crosses;
    const int last = std::min (end, (int) signal.size());

    for (int i = std::max (1, start); i < last; ++i)
        if (signal[(size_t) i - 1] <= 0.f && signal[(size_t) i] > 0.f)
            crosses.push_back (i);

    if (crosses.size() < 6)
        return -1.f;

    double total = 0.0;
    for (size_t i = 1; i < crosses.size(); ++i)
        total += (double) (crosses[i] - crosses[i - 1]);

    return (float) (total / (double) (crosses.size() - 1));
}

void expectCounts (Check& check, boombap::BoomBapProcessor& processor, int expected, const char* name)
{
    check.expect (processor.getNumFactoryPresets() == expected,
                  std::string (name) + " preset count " + std::to_string (processor.getNumFactoryPresets()));

    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
        check.expect (processor.getFactoryPresetName (i).isNotEmpty(), std::string (name) + " preset name " + std::to_string (i));
}

void expectFinitePresets (Check& check, boombap::BoomBapProcessor& processor, const char* name)
{
    const double sampleRate = 44100.0;
    const auto input = mixed (sampleRate, 0.3);

    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
    {
        processor.setFactoryPreset (i, false);
        bool parametersOk = true;

        for (auto* parameter : processor.getParameters())
            parametersOk = parametersOk && std::isfinite (parameter->getValue());

        const auto output = render (processor, input, sampleRate, 256);
        float peak = 0.f;
        bool finite = true;

        for (float sample : output)
        {
            if (! std::isfinite (sample))
                finite = false;
            peak = std::max (peak, std::fabs (sample));
        }

        const std::string label = std::string (name) + " / " + processor.getFactoryPresetName (i).toStdString();
        check.expect (parametersOk && finite && peak < 24.f,
                      label + " finite (peak " + std::to_string (peak) + ")");
    }
}

} // namespace

int main (int argc, char* argv[])
{
    juce::ignoreUnused (argc, argv);
    juce::ScopedJuceInitialiser_GUI juceInit;

    Check check;
    const double sampleRate = 44100.0;

    boombap::DrumsProcessor drums;
    boombap::SamplesProcessor samples;
    boombap::LowEndProcessor lowEnd;
    boombap::LofiProcessor lofi;
    boombap::EchoProcessor echo;
    boombap::LoopProcessor loop;

    expectCounts (check, drums, 12, "Drums");
    expectCounts (check, samples, 12, "Samples");
    expectCounts (check, lowEnd, 8, "Low End");
    expectCounts (check, lofi, 12, "Lo-fi");
    expectCounts (check, echo, 12, "Echo");
    expectCounts (check, loop, 8, "Loop");

    {
        const int index = findPreset (drums, "Thick Kick");
        check.expect (index >= 0, "Thick Kick exists");
        drums.setFactoryPreset (index, false);
        const auto input = tone (sampleRate, 0.6, 60.0, 0.3f);
        const auto output = render (drums, input, sampleRate, 512);
        const float inLow = bandRms (input, sampleRate, false, 150.f);
        const float outLow = bandRms (output, sampleRate, false, 150.f);
        check.expect (outLow > inLow * 1.35f,
                      "Thick Kick lifts low energy " + std::to_string (outLow / std::max (1.0e-6f, inLow)));
        check.expect (drums.getLatencySamples() == 0, "Drums reports no latency");

        juce::MemoryBlock state;
        drums.getStateInformation (state);
        const int hats = findPreset (drums, "Soft Hats");
        drums.setFactoryPreset (hats, false);
        const float hatsBody = drums.apvts.getRawParameterValue ("body")->load();
        check.expect (std::fabs (hatsBody) < 0.2f,
                      "Soft Hats sets body " + std::to_string (hatsBody));
        drums.setStateInformation (state.getData(), (int) state.getSize());
        const float body = drums.apvts.getRawParameterValue ("body")->load();
        check.expect (std::fabs (body - 10.f) < 0.2f && drums.getFactoryPresetIndex() == index,
                      "Drums state restores Thick Kick body " + std::to_string (body));
    }

    {
        const int index = findPreset (samples, "Mud Cut");
        check.expect (index >= 0, "Mud Cut exists");
        samples.setFactoryPreset (index, false);
        const int count = (int) std::llround (sampleRate * 0.5);
        std::vector<float> input ((size_t) count);
        for (int i = 0; i < count; ++i)
            input[(size_t) i] = 0.45f * (float) std::sin (2.0 * boombap::pi * 40.0 * i / sampleRate)
                              + 0.45f * (float) std::sin (2.0 * boombap::pi * 1000.0 * i / sampleRate);

        const auto output = render (samples, input, sampleRate, 512);
        const float inSub = bandRms (input, sampleRate, false, 80.f);
        const float outSub = bandRms (output, sampleRate, false, 80.f);
        const float inMid = bandRms (input, sampleRate, true, 400.f);
        const float outMid = bandRms (output, sampleRate, true, 400.f);
        const float outRatio = outSub / std::max (1.0e-6f, outMid);
        const float inRatio = inSub / std::max (1.0e-6f, inMid);
        check.expect (outRatio < 0.25f && inRatio > 0.4f && outMid > inMid * 0.45f,
                      "Mud Cut reduces sub energy ratio " + std::to_string (outRatio));
    }

    {
        const int index = findPreset (lowEnd, "Filtered Bass");
        check.expect (index >= 0, "Filtered Bass exists");
        lowEnd.setFactoryPreset (index, false);
        const int count = (int) std::llround (sampleRate * 0.5);
        std::vector<float> input ((size_t) count);
        for (int i = 0; i < count; ++i)
            input[(size_t) i] = 0.4f * (float) std::sin (2.0 * boombap::pi * 70.0 * i / sampleRate)
                              + 0.4f * (float) std::sin (2.0 * boombap::pi * 2500.0 * i / sampleRate);

        const auto output = render (lowEnd, input, sampleRate, 512);
        const float inHigh = bandRms (input, sampleRate, true, 1000.f);
        const float outHigh = bandRms (output, sampleRate, true, 1000.f);
        const float inLow = bandRms (input, sampleRate, false, 160.f);
        const float outLow = bandRms (output, sampleRate, false, 160.f);
        check.expect (outHigh < inHigh * 0.12f && outLow > inLow * 0.35f,
                      "Filtered Bass is low-passed high " + std::to_string (outHigh / std::max (1.0e-6f, inHigh))
                          + " low " + std::to_string (outLow / std::max (1.0e-6f, inLow)));
    }

    {
        const int index = findPreset (lofi, "8-bit Chop");
        check.expect (index >= 0, "8-bit Chop exists");
        lofi.setFactoryPreset (index, false);
        const auto input = tone (sampleRate, 0.4, 440.0, 0.6f);
        const auto output = render (lofi, input, sampleRate, 256);
        const float difference = meanAbsDiff (input, output);
        check.expect (difference > 0.02f, "8-bit Chop changes a sine by " + std::to_string (difference));
    }

    {
        const int index = findPreset (echo, "Slap 90");
        check.expect (index >= 0, "Slap 90 exists");
        echo.setFactoryPreset (index, false);
        const int count = (int) std::llround (sampleRate * 0.5);
        std::vector<float> input ((size_t) count, 0.f);
        input[0] = 1.f;
        const auto output = render (echo, input, sampleRate, 256);
        int peakIndex = 0;
        float peakValue = 0.f;
        for (int i = (int) (0.01 * sampleRate); i < count; ++i)
        {
            const float magnitude = std::fabs (output[(size_t) i]);
            if (magnitude > peakValue)
            {
                peakValue = magnitude;
                peakIndex = i;
            }
        }
        const float early = maxAbsIn (output, (int) (0.015 * sampleRate), (int) (0.055 * sampleRate));
        const float slap = maxAbsIn (output, (int) (0.070 * sampleRate), (int) (0.115 * sampleRate));
        check.expect (slap > 0.15f && early < 0.05f,
                      "Slap 90 rings after the impulse (early " + std::to_string (early)
                          + ", slap " + std::to_string (slap)
                          + ", peak " + std::to_string (peakValue)
                          + " at " + std::to_string (1000.0 * peakIndex / sampleRate) + " ms"
                          + ", type " + std::to_string (echo.apvts.getRawParameterValue ("type")->load())
                          + ", time " + std::to_string (echo.apvts.getRawParameterValue ("time")->load())
                          + ", mix " + std::to_string (echo.apvts.getRawParameterValue ("mix")->load()) + ")");
    }

    {
        const int half = findPreset (loop, "Half Speed");
        const int reverse = findPreset (loop, "Reverse Bar");
        check.expect (half >= 0 && reverse >= 0, "Loop performance presets exist");

        loop.setFactoryPreset (half, false);
        prepare (loop, sampleRate, 512);
        const int expected = boombap::LoopProcessor::windowSamples (2, sampleRate, 90.0);
        check.expect (std::abs (loop.getLatencySamples() - expected) <= 2,
                      "Half Speed latency " + std::to_string (loop.getLatencySamples())
                          + " expected " + std::to_string (expected));

        const auto input = tone (sampleRate, 1.2, 220.0, 0.5f);
        const auto output = render (loop, input, sampleRate, 512);
        const int start = (int) (0.15 * sampleRate);
        const int end = (int) (1.05 * sampleRate);
        const float dryPeriod = positivePeriod (input, start, end);
        const float wetPeriod = positivePeriod (output, start, end);
        const float target = (float) (sampleRate / 110.0);
        check.expect (wetPeriod > 0.f && std::fabs (wetPeriod - target) < target * 0.12f
                          && wetPeriod > dryPeriod * 1.7f,
                      "Half Speed period " + std::to_string (wetPeriod) + " dry " + std::to_string (dryPeriod));

        loop.setFactoryPreset (reverse, false);
        prepare (loop, sampleRate, 512);
        check.expect (std::abs (loop.getLatencySamples() - expected) <= 2,
                      "Reverse Bar latency " + std::to_string (loop.getLatencySamples()));
    }

    expectFinitePresets (check, drums, "Drums");
    expectFinitePresets (check, samples, "Samples");
    expectFinitePresets (check, lowEnd, "Low End");
    expectFinitePresets (check, lofi, "Lo-fi");
    expectFinitePresets (check, echo, "Echo");
    expectFinitePresets (check, loop, "Loop");

    check.expect (check.fails == 0, "all checks");
    std::cout << (check.fails == 0 ? "RenderCheck passed\n" : "RenderCheck failed\n");
    return check.fails == 0 ? 0 : 1;
}

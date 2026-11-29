#include "boombap/Biquad.h"
#include "boombap/EchoProcessor.h"
#include "boombap/LofiProcessor.h"
#include "boombap/LowEndProcessor.h"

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

    boombap::LowEndProcessor lowEnd;
    boombap::LofiProcessor lofi;
    boombap::EchoProcessor echo;

    expectCounts (check, lowEnd, 42, "Low End");
    expectCounts (check, lofi, 12, "Lo-fi");
    expectCounts (check, echo, 12, "Echo");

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

        for (int i = 0; i < lowEnd.getNumFactoryPresets(); ++i)
        {
            lowEnd.setFactoryPreset (i, false);
            const float harm = lowEnd.apvts.getRawParameterValue ("harmonics")->load();
            const float bassAmt = lowEnd.apvts.getRawParameterValue ("bass")->load();
            const float sampleAmt = lowEnd.apvts.getRawParameterValue ("sample")->load();
            const float level = lowEnd.apvts.getRawParameterValue ("output")->load();
            const std::string label = lowEnd.getFactoryPresetName (i).toStdString();
            check.expect (harm <= 0.31f, label + " keeps harmonics inside a filter");
            check.expect (bassAmt + sampleAmt < 1.15f || level <= -1.4f,
                          label + " trims the output when bass and sample stack");
        }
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

    auto recallKeeps = [&check] (boombap::BoomBapProcessor& processor, const char* id, float raw, const char* name)
    {
        check.expect (processor.getNumPrograms() == 1, std::string (name) + " publishes one host program");
        if (auto* parameter = processor.apvts.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
        juce::MemoryBlock state;
        processor.getStateInformation (state);
        const int savedPreset = processor.getFactoryPresetIndex();
        std::unique_ptr<boombap::BoomBapProcessor> restored;
        if (dynamic_cast<boombap::LowEndProcessor*> (&processor) != nullptr)
            restored = std::make_unique<boombap::LowEndProcessor>();
        else if (dynamic_cast<boombap::LofiProcessor*> (&processor) != nullptr)
            restored = std::make_unique<boombap::LofiProcessor>();
        else
            restored = std::make_unique<boombap::EchoProcessor>();
        restored->setStateInformation (state.getData(), (int) state.getSize());
        restored->setCurrentProgram (0);
        const float value = restored->apvts.getRawParameterValue (id)->load();
        check.expect (std::abs (value - raw) < 0.05f, std::string (name) + " keeps a saved knob");
        check.expect (restored->getFactoryPresetIndex() == savedPreset, std::string (name) + " keeps the saved preset");
    };
    recallKeeps (lowEnd, "cutoff", 73.f, "Low End");
    recallKeeps (lofi, "wow", 0.4f, "Lo-fi");
    recallKeeps (echo, "feedback", 0.12f, "Echo");

    expectFinitePresets (check, lowEnd, "Low End");
    expectFinitePresets (check, lofi, "Lo-fi");
    expectFinitePresets (check, echo, "Echo");

    check.expect (check.fails == 0, "all checks");
    std::cout << (check.fails == 0 ? "RenderCheck passed\n" : "RenderCheck failed\n");
    return check.fails == 0 ? 0 : 1;
}

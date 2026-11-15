#include "boombap/LowEndProcessor.h"
#include "boombap/Saturation.h"

namespace boombap
{

namespace
{

juce::AudioProcessorValueTreeState::ParameterLayout lowEndLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (boolParam ("bypass", "Bypass", false));
    layout.add (floatParam ("cutoff", "Cutoff", 40.f, 250.f, 120.f, 0.7f, "Hz", 0));
    layout.add (percentParam ("bass", "Bass", 1.f));
    layout.add (percentParam ("sample", "Sample", 0.f));
    layout.add (percentParam ("harmonics", "Harmonics", 0.f));
    layout.add (percentParam ("duck", "Duck", 0.f));
    layout.add (floatParam ("release", "Release", 20.f, 400.f, 120.f, 0.5f, "ms", 0));
    layout.add (floatParam ("input", "Input", -24.f, 24.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("mix", "Mix", 1.f));
    layout.add (floatParam ("output", "Output", -12.f, 12.f, 0.f, 1.f, "dB"));
    return layout;
}

std::vector<FactoryPreset> lowEndPresets()
{
    auto add = [] (const char* name, std::initializer_list<std::pair<const char*, float>> values)
    {
        return preset (name, values);
    };

    return {
        add ("Filtered Bass", { { "cutoff", 120.f }, { "bass", 1.f }, { "sample", 0.f }, { "harmonics", 0.f }, { "duck", 0.f }, { "release", 120.f }, { "output", 0.f } }),
        add ("Sub From Sample", { { "cutoff", 70.f }, { "bass", 1.f }, { "sample", 0.08f }, { "harmonics", 0.12f }, { "duck", 0.f }, { "release", 150.f }, { "output", 0.f } }),
        add ("Bass and Sample", { { "cutoff", 140.f }, { "bass", 0.65f }, { "sample", 0.72f }, { "harmonics", 0.22f }, { "duck", 0.08f }, { "release", 110.f }, { "output", 0.f } }),
        add ("Sample Forward", { { "cutoff", 170.f }, { "bass", 0.32f }, { "sample", 0.92f }, { "harmonics", 0.12f }, { "duck", 0.f }, { "release", 80.f }, { "output", 0.f } }),
        add ("Harmonic Bass", { { "cutoff", 130.f }, { "bass", 0.88f }, { "sample", 0.16f }, { "harmonics", 0.86f }, { "duck", 0.f }, { "release", 120.f }, { "output", 0.f } }),
        add ("Speaker Bass", { { "cutoff", 190.f }, { "bass", 0.8f }, { "sample", 0.22f }, { "harmonics", 0.74f }, { "duck", 0.12f }, { "release", 90.f }, { "output", 1.f } }),
        add ("Kick Duck", { { "cutoff", 110.f }, { "bass", 0.86f }, { "sample", 0.34f }, { "harmonics", 0.28f }, { "duck", 0.92f }, { "release", 85.f }, { "output", 0.f } }),
        add ("Duck and Bloom", { { "cutoff", 100.f }, { "bass", 0.9f }, { "sample", 0.28f }, { "harmonics", 0.32f }, { "duck", 0.88f }, { "release", 320.f }, { "output", 0.f } }),
    };
}

} // namespace

LowEndProcessor::LowEndProcessor()
    : BoomBapProcessor ("BoomBap Low End", stereoBuses (true), lowEndLayout(), lowEndPresets())
{
    cutoff = rawOf ("cutoff");
    bass = rawOf ("bass");
    sample = rawOf ("sample");
    harmonics = rawOf ("harmonics");
    duck = rawOf ("duck");
    release = rawOf ("release");
    mix = rawOf ("mix");
    output = rawOf ("output");
}

void LowEndProcessor::prepareDsp (double sampleRate, int)
{
    sideEnv.prepare (sampleRate, 6.f, release->load());
    bassS.reset (sampleRate, 0.02);
    sampleS.reset (sampleRate, 0.02);
    outS.reset (sampleRate, 0.02);
    bassS.setCurrentAndTargetValue (bass->load());
    sampleS.setCurrentAndTargetValue (sample->load());
    outS.setCurrentAndTargetValue (dbToGain (output->load()));
}

void LowEndProcessor::resetDsp()
{
    lowPass.reset();
    sideEnv.reset();
}

void LowEndProcessor::processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples)
{
    const float cutoffHz = cutoff->load();
    const float harm = harmonics->load();
    const float duckAmount = duck->load();

    lowPass.set (processSampleRate, cutoffHz);
    sideEnv.setRelease (processSampleRate, release->load());
    bassS.setTargetValue (bass->load());
    sampleS.setTargetValue (sample->load());
    outS.setTargetValue (dbToGain (output->load()));

    const float* sideLeft = nullptr;
    const float* sideRight = nullptr;
    juce::AudioBuffer<float> side;

    if (duckAmount > 0.001f && getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        side = getBusBuffer (block, true, 1);
        if (side.getNumChannels() > 0)
            sideLeft = side.getReadPointer (0);
        if (side.getNumChannels() > 1)
            sideRight = side.getReadPointer (1);
    }

    auto* left = main.getWritePointer (0);
    auto* right = main.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        float bassL = left[i];
        float bassR = right[i];
        lowPass.process (bassL, bassR);

        if (harm > 0.001f)
        {
            bassL += harm * (cassetteSat (bassL, harm) - bassL);
            bassR += harm * (cassetteSat (bassR, harm) - bassR);
        }

        if (duckAmount > 0.001f && sideLeft != nullptr)
        {
            float detector = std::fabs (sideLeft[i]);
            if (sideRight != nullptr)
                detector = std::max (detector, std::fabs (sideRight[i]));
            sideEnv.process (detector);
            const float depth = clampf ((sideEnv.env - 0.02f) / 0.28f, 0.f, 1.f);
            const float gain = 1.f - duckAmount * depth;
            bassL *= gain;
            bassR *= gain;
        }

        const float bassGain = bassS.getNextValue();
        const float sampleGain = sampleS.getNextValue();
        const float out = outS.getNextValue();
        const float wet = mix->load();
        const float processedL = (left[i] * sampleGain + bassL * bassGain) * out;
        const float processedR = (right[i] * sampleGain + bassR * bassGain) * out;
        left[i] = dryBuffer().getSample (0, i) * (1.f - wet) + processedL * wet;
        right[i] = dryBuffer().getSample (1, i) * (1.f - wet) + processedR * wet;
    }
}

} // namespace boombap

#include "boombap/SamplesProcessor.h"
#include "boombap/Saturation.h"

namespace boombap
{

namespace
{

juce::AudioProcessorValueTreeState::ParameterLayout samplesLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (boolParam ("bypass", "Bypass", false));
    layout.add (floatParam ("mud", "Mud", 20.f, 500.f, 240.f, 0.5f, "Hz", 0));
    layout.add (percentParam ("warmth", "Warmth", 0.f));
    layout.add (percentParam ("dark", "Dark", 0.f));
    layout.add (floatParam ("chop", "Chop", -6.f, 6.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("pocket", "Pocket", 0.f));
    layout.add (percentParam ("duck", "Duck", 0.f));
    layout.add (floatParam ("input", "Input", -24.f, 24.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("mix", "Mix", 1.f));
    layout.add (floatParam ("output", "Output", -12.f, 12.f, 0.f, 1.f, "dB"));
    return layout;
}

std::vector<FactoryPreset> samplesPresets()
{
    auto add = [] (const char* name, std::initializer_list<std::pair<const char*, float>> values)
    {
        return preset (name, values);
    };

    return {
        add ("Mud Cut", { { "mud", 240.f }, { "warmth", 0.f }, { "dark", 0.f }, { "chop", 0.f }, { "pocket", 0.f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Deep Mud", { { "mud", 360.f }, { "warmth", 0.05f }, { "dark", 0.12f }, { "chop", 0.f }, { "pocket", 0.12f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Thin Sample", { { "mud", 70.f }, { "warmth", 0.8f }, { "dark", 0.f }, { "chop", 3.f }, { "pocket", 0.f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 1.f } }),
        add ("Warm Loop", { { "mud", 100.f }, { "warmth", 0.62f }, { "dark", 0.22f }, { "chop", 0.5f }, { "pocket", 0.08f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Dark Horns", { { "mud", 80.f }, { "warmth", 0.22f }, { "dark", 0.82f }, { "chop", -2.f }, { "pocket", 0.05f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Muted Brass", { { "mud", 95.f }, { "warmth", 0.34f }, { "dark", 0.68f }, { "chop", -1.f }, { "pocket", 0.18f }, { "duck", 0.1f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Jazz Chop", { { "mud", 120.f }, { "warmth", 0.28f }, { "dark", 0.18f }, { "chop", 4.f }, { "pocket", 0.12f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Chop Edge", { { "mud", 150.f }, { "warmth", 0.08f }, { "dark", 0.f }, { "chop", 6.f }, { "pocket", 0.f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Drum Pocket", { { "mud", 60.f }, { "warmth", 0.12f }, { "dark", 0.08f }, { "chop", 1.f }, { "pocket", 0.88f }, { "duck", 0.78f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Under the Kit", { { "mud", 50.f }, { "warmth", 0.1f }, { "dark", 0.05f }, { "chop", 0.f }, { "pocket", 0.55f }, { "duck", 0.96f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Dusty Sample", { { "mud", 110.f }, { "warmth", 0.55f }, { "dark", 0.58f }, { "chop", -1.f }, { "pocket", 0.2f }, { "duck", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Clear Chop", { { "mud", 190.f }, { "warmth", 0.12f }, { "dark", 0.04f }, { "chop", 5.f }, { "pocket", 0.1f }, { "duck", 0.15f }, { "mix", 1.f }, { "output", 0.f } }),
    };
}

} // namespace

SamplesProcessor::SamplesProcessor()
    : BoomBapProcessor ("BoomBap Samples", stereoBuses (true), samplesLayout(), samplesPresets())
{
    mud = rawOf ("mud");
    warmth = rawOf ("warmth");
    dark = rawOf ("dark");
    chop = rawOf ("chop");
    pocket = rawOf ("pocket");
    duck = rawOf ("duck");
    mix = rawOf ("mix");
    output = rawOf ("output");
}

void SamplesProcessor::prepareDsp (double sampleRate, int)
{
    sideEnv.prepare (sampleRate, 5.f, 90.f);
    mixS.reset (sampleRate, 0.02);
    outS.reset (sampleRate, 0.02);
    mixS.setCurrentAndTargetValue (mix->load());
    outS.setCurrentAndTargetValue (dbToGain (output->load()));
}

void SamplesProcessor::resetDsp()
{
    hpf.reset();
    warmthShelf.reset();
    darkShelf.reset();
    chopBell.reset();
    pocketBell.reset();
    sideEnv.reset();
}

void SamplesProcessor::processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples)
{
    const float mudHz = mud->load();
    const float warmthAmount = warmth->load();
    const float darkAmount = dark->load();
    const float chopDb = chop->load();
    const float pocketAmount = pocket->load();
    const float duckAmount = duck->load();

    if (mudHz >= 25.f)
        hpf.setHighPass (processSampleRate, mudHz, 0.707f);
    if (warmthAmount > 0.001f)
        warmthShelf.setLowShelf (processSampleRate, 180.f, 6.f * warmthAmount);
    if (darkAmount > 0.001f)
        darkShelf.setHighShelf (processSampleRate, 5200.f, -16.f * darkAmount);
    if (std::fabs (chopDb) >= 0.05f)
        chopBell.setPeak (processSampleRate, 2800.f, chopDb, 0.85f);
    if (pocketAmount > 0.001f)
        pocketBell.setPeak (processSampleRate, 130.f, -14.f * pocketAmount, 0.8f);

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

    mixS.setTargetValue (mix->load());
    outS.setTargetValue (dbToGain (output->load()));

    auto* left = main.getWritePointer (0);
    auto* right = main.getWritePointer (1);
    const auto* dryLeft = dryBuffer().getReadPointer (0);
    const auto* dryRight = dryBuffer().getReadPointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        float l = left[i];
        float r = right[i];

        if (mudHz >= 25.f)
            hpf.process (l, r);
        if (warmthAmount > 0.001f)
        {
            warmthShelf.process (l, r);
            l = cassetteSat (l, warmthAmount * 0.7f);
            r = cassetteSat (r, warmthAmount * 0.7f);
        }
        if (darkAmount > 0.001f)
            darkShelf.process (l, r);
        if (std::fabs (chopDb) >= 0.05f)
            chopBell.process (l, r);
        if (pocketAmount > 0.001f)
            pocketBell.process (l, r);

        if (duckAmount > 0.001f && sideLeft != nullptr)
        {
            float detector = std::fabs (sideLeft[i]);
            if (sideRight != nullptr)
                detector = std::max (detector, std::fabs (sideRight[i]));
            sideEnv.process (detector);
            const float depth = clampf ((sideEnv.env - 0.02f) / 0.25f, 0.f, 1.f);
            const float gain = 1.f - duckAmount * depth;
            l *= gain;
            r *= gain;
        }

        const float wet = mixS.getNextValue();
        const float gain = outS.getNextValue();
        left[i] = (dryLeft[i] * (1.f - wet) + l * wet) * gain;
        right[i] = (dryRight[i] * (1.f - wet) + r * wet) * gain;
    }
}

} // namespace boombap

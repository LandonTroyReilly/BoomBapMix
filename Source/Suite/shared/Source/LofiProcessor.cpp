#include "boombap/LofiProcessor.h"
#include "boombap/Saturation.h"

namespace boombap
{

namespace
{

juce::AudioProcessorValueTreeState::ParameterLayout lofiLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (boolParam ("bypass", "Bypass", false));
    layout.add (percentParam ("rate", "Rate", 0.82f));
    layout.add (floatParam ("bits", "Bits", 4.f, 16.f, 8.f, 1.f, "bit", 1));
    layout.add (percentParam ("cassette", "Cassette", 0.2f));
    layout.add (percentParam ("tone", "Tone", 0.7f));
    layout.add (percentParam ("wow", "Wow", 0.f));
    layout.add (percentParam ("flutter", "Flutter", 0.f));
    layout.add (percentParam ("dust", "Dust", 0.f));
    layout.add (percentParam ("hiss", "Hiss", 0.f));
    layout.add (percentParam ("dropout", "Dropout", 0.f));
    layout.add (floatParam ("input", "Input", -24.f, 24.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("mix", "Mix", 1.f));
    layout.add (floatParam ("output", "Output", -12.f, 12.f, 0.f, 1.f, "dB"));
    return layout;
}

std::vector<FactoryPreset> lofiPresets()
{
    auto add = [] (const char* name, std::initializer_list<std::pair<const char*, float>> values)
    {
        return preset (name, values);
    };

    return {
        add ("SP-1200", { { "rate", 0.184f }, { "bits", 12.f }, { "cassette", 0.16f }, { "tone", 0.78f }, { "wow", 0.04f }, { "flutter", 0.02f }, { "dust", 0.f }, { "hiss", 0.f }, { "dropout", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("MPC Colour", { { "rate", 0.12f }, { "bits", 12.f }, { "cassette", 0.08f }, { "tone", 0.86f }, { "wow", 0.f }, { "flutter", 0.f }, { "dust", 0.f }, { "hiss", 0.f }, { "dropout", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("8-bit Chop", { { "rate", 0.82f }, { "bits", 8.f }, { "cassette", 0.2f }, { "tone", 0.7f }, { "wow", 0.f }, { "flutter", 0.f }, { "dust", 0.f }, { "hiss", 0.f }, { "dropout", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Cassette", { { "rate", 0.05f }, { "bits", 16.f }, { "cassette", 0.82f }, { "tone", 0.42f }, { "wow", 0.22f }, { "flutter", 0.12f }, { "dust", 0.f }, { "hiss", 0.16f }, { "dropout", 0.04f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Soft Tape", { { "rate", 0.f }, { "bits", 16.f }, { "cassette", 0.38f }, { "tone", 0.62f }, { "wow", 0.1f }, { "flutter", 0.04f }, { "dust", 0.f }, { "hiss", 0.08f }, { "dropout", 0.f }, { "mix", 0.8f }, { "output", 0.f } }),
        add ("Vinyl Dust", { { "rate", 0.08f }, { "bits", 14.f }, { "cassette", 0.18f }, { "tone", 0.5f }, { "wow", 0.16f }, { "flutter", 0.04f }, { "dust", 0.88f }, { "hiss", 0.1f }, { "dropout", 0.02f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Dusty 45", { { "rate", 0.22f }, { "bits", 12.f }, { "cassette", 0.34f }, { "tone", 0.34f }, { "wow", 0.42f }, { "flutter", 0.18f }, { "dust", 0.7f }, { "hiss", 0.2f }, { "dropout", 0.08f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Tape Hiss", { { "rate", 0.f }, { "bits", 16.f }, { "cassette", 0.12f }, { "tone", 0.72f }, { "wow", 0.04f }, { "flutter", 0.f }, { "dust", 0.04f }, { "hiss", 0.92f }, { "dropout", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Wow", { { "rate", 0.f }, { "bits", 16.f }, { "cassette", 0.08f }, { "tone", 0.82f }, { "wow", 0.92f }, { "flutter", 0.04f }, { "dust", 0.f }, { "hiss", 0.f }, { "dropout", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Flutter", { { "rate", 0.04f }, { "bits", 16.f }, { "cassette", 0.08f }, { "tone", 0.76f }, { "wow", 0.04f }, { "flutter", 0.96f }, { "dust", 0.f }, { "hiss", 0.f }, { "dropout", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Dropout", { { "rate", 0.f }, { "bits", 16.f }, { "cassette", 0.16f }, { "tone", 0.6f }, { "wow", 0.08f }, { "flutter", 0.08f }, { "dust", 0.08f }, { "hiss", 0.08f }, { "dropout", 0.96f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Worn Copy", { { "rate", 0.26f }, { "bits", 12.f }, { "cassette", 0.34f }, { "tone", 0.4f }, { "wow", 0.28f }, { "flutter", 0.22f }, { "dust", 0.4f }, { "hiss", 0.32f }, { "dropout", 0.22f }, { "mix", 0.85f }, { "output", 0.f } }),
    };
}

} // namespace

LofiProcessor::LofiProcessor()
    : BoomBapProcessor ("BoomBap Lo-fi", stereoBuses (false), lofiLayout(), lofiPresets())
{
    rate = rawOf ("rate");
    bits = rawOf ("bits");
    cassette = rawOf ("cassette");
    toneAmount = rawOf ("tone");
    wow = rawOf ("wow");
    flutter = rawOf ("flutter");
    dust = rawOf ("dust");
    hiss = rawOf ("hiss");
    dropout = rawOf ("dropout");
    mix = rawOf ("mix");
    output = rawOf ("output");
}

void LofiProcessor::prepareDsp (double sampleRate, int)
{
    wowFlutter.prepare (sampleRate);
    mixS.reset (sampleRate, 0.02);
    outS.reset (sampleRate, 0.02);
    mixS.setCurrentAndTargetValue (mix->load());
    outS.setCurrentAndTargetValue (dbToGain (output->load()));
}

void LofiProcessor::resetDsp()
{
    crusher.reset();
    wowFlutter.reset();
    texture.reset();
    tone.reset();
}

void LofiProcessor::processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples)
{
    juce::ignoreUnused (block);

    const float rateAmount = rate->load();
    const float bitDepth = bits->load();
    const float cassetteAmount = cassette->load();
    const float toneValue = toneAmount->load();
    const float wowAmount = wow->load();
    const float flutterAmount = flutter->load();
    const float dustAmount = dust->load();
    const float hissAmount = hiss->load();
    const float dropoutAmount = dropout->load();
    const float targetHz = targetSampleRateHz (rateAmount, processSampleRate);
    const bool filterTone = toneValue < 0.98f;

    if (filterTone)
        tone.setLowPass (processSampleRate, 700.f + toneValue * 16000.f, 0.707f);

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

        crusher.process (l, r, targetHz, bitDepth, processSampleRate);

        if (cassetteAmount > 0.001f)
        {
            l = cassetteSat (l, cassetteAmount);
            r = cassetteSat (r, cassetteAmount);
        }

        if (filterTone)
            tone.process (l, r);

        wowFlutter.process (l, r, wowAmount, flutterAmount);
        texture.process (l, r, dustAmount, hissAmount, dropoutAmount, processSampleRate);

        const float wet = mixS.getNextValue();
        const float gain = outS.getNextValue();
        left[i] = (dryLeft[i] * (1.f - wet) + l * wet) * gain;
        right[i] = (dryRight[i] * (1.f - wet) + r * wet) * gain;
    }
}

} // namespace boombap

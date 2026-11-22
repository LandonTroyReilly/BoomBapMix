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
    // Cutoff is the low-pass on the bass band. Sample is the original, left in beside it.
    // Harmonics stay low: a little so a small speaker can hear the note, not enough to fuzz it.
    auto low = [] (const char* name, float cutoffHz, float bassAmt, float sampleAmt,
                   float harm, float duckAmt, float releaseMs, float outDb)
    {
        return preset (name, {
            { "input", 0.f }, { "cutoff", cutoffHz }, { "bass", bassAmt }, { "sample", sampleAmt },
            { "harmonics", harm }, { "duck", duckAmt }, { "release", releaseMs },
            { "mix", 1.f }, { "output", outDb },
        });
    };

    return {
        low ("Filtered Bass", 120.f, 1.f, 0.f, 0.f, 0.f, 120.f, 0.f),
        low ("Sub From Sample", 68.f, 1.f, 0.06f, 0.08f, 0.f, 160.f, -0.5f),
        low ("Bass and Sample", 140.f, 0.5f, 0.5f, 0.06f, 0.f, 120.f, -2.f),
        low ("Sample Forward", 180.f, 0.22f, 0.82f, 0.f, 0.f, 90.f, -1.5f),
        low ("Harmonic Bass", 130.f, 0.78f, 0.08f, 0.3f, 0.f, 120.f, -1.5f),
        low ("Speaker Bass", 210.f, 0.65f, 0.18f, 0.26f, 0.1f, 90.f, -1.5f),
        low ("Kick Duck", 100.f, 0.82f, 0.16f, 0.f, 0.88f, 65.f, -1.f),
        low ("Duck and Bloom", 95.f, 0.82f, 0.18f, 0.08f, 0.82f, 340.f, -1.f),

        low ("Low End Theory", 108.f, 0.88f, 0.1f, 0.f, 0.32f, 150.f, -1.f),
        low ("Upright Bass", 128.f, 0.92f, 0.04f, 0.f, 0.15f, 190.f, 0.f),
        low ("Jazz Split", 100.f, 0.72f, 0.4f, 0.f, 0.22f, 160.f, -2.f),
        low ("Soul Bass", 115.f, 0.84f, 0.16f, 0.05f, 0.12f, 170.f, -1.f),
        low ("Loop Stripped", 72.f, 0.95f, 0.06f, 0.f, 0.28f, 130.f, 0.f),
        low ("Horn Split", 88.f, 0.78f, 0.38f, 0.f, 0.18f, 140.f, -2.f),
        low ("Piano Split", 105.f, 0.65f, 0.48f, 0.f, 0.18f, 120.f, -2.f),

        low ("Tight Pocket", 82.f, 0.8f, 0.12f, 0.f, 0.92f, 50.f, -0.5f),
        low ("Dry Split", 92.f, 0.86f, 0.14f, 0.f, 0.68f, 70.f, -0.5f),
        low ("Head Nod", 100.f, 0.78f, 0.22f, 0.f, 0.5f, 230.f, -1.f),
        low ("Dark Chamber", 78.f, 0.9f, 0.2f, 0.1f, 0.18f, 210.f, -1.f),
        low ("Filtered Loop", 230.f, 0.82f, 0.08f, 0.f, 0.f, 100.f, -1.f),
        low ("Half Closed", 170.f, 0.62f, 0.32f, 0.f, 0.f, 110.f, -2.f),
        low ("Muffled Break", 145.f, 0.58f, 0.22f, 0.f, 0.38f, 85.f, -1.5f),

        low ("SP Bass", 155.f, 0.88f, 0.04f, 0.2f, 0.12f, 100.f, -1.5f),
        low ("MPC Clean", 125.f, 0.95f, 0.f, 0.f, 0.22f, 85.f, 0.f),
        low ("Deep Sub", 52.f, 1.f, 0.f, 0.12f, 0.f, 160.f, -1.f),
        low ("Finger Bass", 175.f, 0.82f, 0.06f, 0.1f, 0.18f, 75.f, -1.f),
        low ("Muted Bass", 150.f, 0.78f, 0.04f, 0.06f, 0.4f, 60.f, -0.5f),
        low ("Rhodes Bass", 165.f, 0.72f, 0.2f, 0.08f, 0.12f, 140.f, -1.5f),
        low ("Organ Pedal", 68.f, 1.f, 0.04f, 0.f, 0.f, 300.f, 0.f),
        low ("Synth Bass", 90.f, 0.92f, 0.f, 0.12f, 0.42f, 95.f, -1.f),
        low ("Round Bass", 112.f, 0.88f, 0.f, 0.18f, 0.16f, 150.f, -1.f),

        low ("Under the Verse", 80.f, 0.68f, 0.08f, 0.f, 0.4f, 170.f, -1.f),
        low ("Hook Lift", 155.f, 0.8f, 0.28f, 0.06f, 0.16f, 120.f, -2.f),
        low ("Sub Only", 46.f, 1.f, 0.f, 0.f, 0.25f, 180.f, 0.f),
        low ("Radio Body", 250.f, 0.55f, 0.12f, 0.16f, 0.f, 100.f, -1.5f),
        low ("Stacked Sub", 58.f, 0.55f, 0.5f, 0.f, 0.22f, 160.f, -2.5f),
        low ("Dusty Bottom", 102.f, 0.8f, 0.16f, 0.04f, 0.12f, 200.f, -1.f),
        low ("Filter Open", 250.f, 0.35f, 0.72f, 0.f, 0.f, 90.f, -2.f),
        low ("Filter Closed", 42.f, 1.f, 0.f, 0.f, 0.f, 140.f, 0.f),
        low ("Kick Then Bass", 74.f, 0.6f, 0.28f, 0.f, 0.78f, 55.f, -1.5f),
        low ("Verse Tuck", 70.f, 0.5f, 0.35f, 0.f, 0.35f, 180.f, -2.f),
        low ("Chorus Bass", 140.f, 0.75f, 0.22f, 0.05f, 0.2f, 110.f, -1.5f),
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

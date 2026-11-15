#include "boombap/DrumsProcessor.h"
#include "boombap/Saturation.h"

namespace boombap
{

namespace
{

juce::AudioProcessorValueTreeState::ParameterLayout drumsLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (boolParam ("bypass", "Bypass", false));
    layout.add (floatParam ("focus", "Focus", 20.f, 400.f, 20.f, 0.5f, "Hz", 0));
    layout.add (floatParam ("body", "Body", -12.f, 12.f, 10.f, 1.f, "dB"));
    layout.add (floatParam ("snare", "Snare", -12.f, 12.f, 0.f, 1.f, "dB"));
    layout.add (floatParam ("air", "Air", -12.f, 12.f, -1.f, 1.f, "dB"));
    layout.add (bipolarPercentParam ("snap", "Snap", 0.05f));
    layout.add (percentParam ("squeeze", "Squeeze", 0.f));
    layout.add (percentParam ("punch", "Punch", 0.15f));
    layout.add (floatParam ("input", "Input", -24.f, 24.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("mix", "Mix", 1.f));
    layout.add (floatParam ("output", "Output", -12.f, 12.f, 0.f, 1.f, "dB"));
    return layout;
}

std::vector<FactoryPreset> drumsPresets()
{
    using P = std::initializer_list<std::pair<const char*, float>>;
    auto add = [] (const char* name, P values) { return preset (name, values); };

    return {
        add ("Thick Kick", { { "focus", 20.f }, { "body", 10.f }, { "snare", 0.f }, { "air", -1.f }, { "snap", 0.05f }, { "squeeze", 0.f }, { "punch", 0.15f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Kick Weight", { { "focus", 24.f }, { "body", 11.f }, { "snare", -2.f }, { "air", -3.f }, { "snap", -0.2f }, { "squeeze", 0.18f }, { "punch", 0.22f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Soft Kick", { { "focus", 32.f }, { "body", 6.f }, { "snare", -1.f }, { "air", -2.f }, { "snap", -0.5f }, { "squeeze", 0.22f }, { "punch", 0.08f }, { "mix", 1.f }, { "output", -1.f } }),
        add ("Snare Body", { { "focus", 70.f }, { "body", 1.f }, { "snare", 7.f }, { "air", 1.f }, { "snap", 0.08f }, { "squeeze", 0.28f }, { "punch", 0.18f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Snare Crack", { { "focus", 90.f }, { "body", -1.f }, { "snare", 3.f }, { "air", 6.f }, { "snap", 0.7f }, { "squeeze", 0.16f }, { "punch", 0.28f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Soft Hats", { { "focus", 48.f }, { "body", 0.f }, { "snare", -2.f }, { "air", -8.f }, { "snap", -0.6f }, { "squeeze", 0.12f }, { "punch", 0.f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Hat Tuck", { { "focus", 80.f }, { "body", -1.f }, { "snare", -1.f }, { "air", -5.f }, { "snap", -0.25f }, { "squeeze", 0.32f }, { "punch", 0.08f }, { "mix", 0.85f }, { "output", 0.f } }),
        add ("Tight Break", { { "focus", 150.f }, { "body", -2.f }, { "snare", 2.f }, { "air", 2.f }, { "snap", 0.5f }, { "squeeze", 0.42f }, { "punch", 0.22f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Break Glue", { { "focus", 55.f }, { "body", 2.f }, { "snare", 1.f }, { "air", -1.5f }, { "snap", -0.1f }, { "squeeze", 0.72f }, { "punch", 0.38f }, { "mix", 1.f }, { "output", 1.f } }),
        add ("Parallel Punch", { { "focus", 36.f }, { "body", 3.f }, { "snare", 1.f }, { "air", 1.f }, { "snap", 0.28f }, { "squeeze", 0.36f }, { "punch", 0.88f }, { "mix", 1.f }, { "output", 0.f } }),
        add ("Bus Squeeze", { { "focus", 42.f }, { "body", 2.f }, { "snare", 1.f }, { "air", -2.f }, { "snap", -0.05f }, { "squeeze", 0.82f }, { "punch", 0.34f }, { "mix", 1.f }, { "output", 1.5f } }),
        add ("Dry Knock", { { "focus", 46.f }, { "body", 2.f }, { "snare", 2.f }, { "air", 3.f }, { "snap", 0.72f }, { "squeeze", 0.12f }, { "punch", 0.16f }, { "mix", 0.72f }, { "output", 0.f } }),
    };
}

} // namespace

DrumsProcessor::DrumsProcessor()
    : BoomBapProcessor ("BoomBap Drums", stereoBuses (false), drumsLayout(), drumsPresets())
{
    focus = rawOf ("focus");
    body = rawOf ("body");
    snare = rawOf ("snare");
    air = rawOf ("air");
    snap = rawOf ("snap");
    squeeze = rawOf ("squeeze");
    punch = rawOf ("punch");
    mix = rawOf ("mix");
    output = rawOf ("output");
}

void DrumsProcessor::prepareDsp (double sampleRate, int)
{
    transL.prepare (sampleRate);
    transR.prepare (sampleRate);
    comp.prepare (sampleRate);
    mixS.reset (sampleRate, 0.02);
    outS.reset (sampleRate, 0.02);
    mixS.setCurrentAndTargetValue (mix->load());
    outS.setCurrentAndTargetValue (dbToGain (output->load()));
}

void DrumsProcessor::resetDsp()
{
    hpf.reset();
    bodyShelf.reset();
    snareBell.reset();
    airShelf.reset();
    transL.reset();
    transR.reset();
    comp.reset();
}

void DrumsProcessor::processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples)
{
    juce::ignoreUnused (block);

    const float focusHz = focus->load();
    const float bodyDb = body->load();
    const float snareDb = snare->load();
    const float airDb = air->load();
    const float snapAmount = snap->load();
    const float squeezeAmount = squeeze->load();
    const float punchAmount = punch->load();

    if (focusHz >= 25.f)
        hpf.setHighPass (processSampleRate, focusHz, 0.707f);
    if (std::fabs (bodyDb) >= 0.05f)
        bodyShelf.setLowShelf (processSampleRate, 100.f, bodyDb);
    if (std::fabs (snareDb) >= 0.05f)
        snareBell.setPeak (processSampleRate, 200.f, snareDb, 0.9f);
    if (std::fabs (airDb) >= 0.05f)
        airShelf.setHighShelf (processSampleRate, 8000.f, airDb);

    if (squeezeAmount > 0.001f)
        comp.set (-8.f - 22.f * squeezeAmount, 1.f + 6.f * squeezeAmount, 10.f, 120.f, 4.f * squeezeAmount);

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

        if (focusHz >= 25.f)
            hpf.process (l, r);
        if (std::fabs (bodyDb) >= 0.05f)
            bodyShelf.process (l, r);
        if (std::fabs (snareDb) >= 0.05f)
            snareBell.process (l, r);
        if (std::fabs (airDb) >= 0.05f)
            airShelf.process (l, r);

        const float shapedL = l;
        const float shapedR = r;

        if (std::fabs (snapAmount) >= 0.001f)
        {
            l = transL.process (l, snapAmount);
            r = transR.process (r, snapAmount);
        }

        if (squeezeAmount > 0.001f)
        {
            const float gain = comp.nextGain (std::max (std::fabs (l), std::fabs (r)));
            l *= gain;
            r *= gain;
        }

        if (punchAmount > 0.001f)
        {
            const float drive = 2.f + punchAmount * 4.f;
            l += punchAmount * softClip (shapedL * drive);
            r += punchAmount * softClip (shapedR * drive);
        }

        const float wet = mixS.getNextValue();
        const float gain = outS.getNextValue();
        left[i] = (dryLeft[i] * (1.f - wet) + l * wet) * gain;
        right[i] = (dryRight[i] * (1.f - wet) + r * wet) * gain;
    }
}

} // namespace boombap

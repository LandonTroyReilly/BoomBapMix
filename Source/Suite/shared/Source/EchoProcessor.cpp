#include "boombap/EchoProcessor.h"
#include "boombap/Util.h"

namespace boombap
{

namespace
{

juce::AudioProcessorValueTreeState::ParameterLayout echoLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (boolParam ("bypass", "Bypass", false));
    layout.add (choiceParam ("type", "Type", { "Slap", "Rhythmic", "Tape", "Double", "Room", "Plate", "Spring" }, 0));
    layout.add (floatParam ("time", "Time", 0.f, 1.f, 0.3125f, 1.f, "", 2));
    layout.add (percentParam ("feedback", "Feedback", 0.35f));
    layout.add (percentParam ("tone", "Tone", 0.7f));
    layout.add (percentParam ("width", "Width", 0.1f));
    layout.add (floatParam ("input", "Input", -24.f, 24.f, 0.f, 1.f, "dB"));
    layout.add (percentParam ("mix", "Mix", 0.45f));
    layout.add (floatParam ("output", "Output", -12.f, 12.f, 0.f, 1.f, "dB"));
    layout.add (boolParam ("throw", "Throw", false));
    return layout;
}

std::vector<FactoryPreset> echoPresets()
{
    auto add = [] (const char* name, std::initializer_list<std::pair<const char*, float>> values)
    {
        return preset (name, values);
    };

    return {
        add ("Slap 90", { { "type", 0.f }, { "time", 0.3125f }, { "feedback", 0.35f }, { "tone", 0.7f }, { "width", 0.1f }, { "mix", 0.45f }, { "throw", 0.f } }),
        add ("Slap 120", { { "type", 0.f }, { "time", 0.5f }, { "feedback", 0.4f }, { "tone", 0.65f }, { "width", 0.15f }, { "mix", 0.5f }, { "throw", 0.f } }),
        add ("Eighth Note", { { "type", 1.f }, { "time", 0.25f }, { "feedback", 0.45f }, { "tone", 0.6f }, { "width", 0.35f }, { "mix", 0.4f }, { "throw", 0.f } }),
        add ("Dotted Eighth", { { "type", 1.f }, { "time", 0.42f }, { "feedback", 0.5f }, { "tone", 0.55f }, { "width", 0.55f }, { "mix", 0.42f }, { "throw", 0.f } }),
        add ("Triplet", { { "type", 1.f }, { "time", 0.58f }, { "feedback", 0.48f }, { "tone", 0.6f }, { "width", 0.4f }, { "mix", 0.4f }, { "throw", 0.f } }),
        add ("Three-Head Tape", { { "type", 2.f }, { "time", 0.3f }, { "feedback", 0.55f }, { "tone", 0.4f }, { "width", 0.45f }, { "mix", 0.4f }, { "throw", 0.f } }),
        add ("Stereo Double", { { "type", 3.f }, { "time", 0.45f }, { "feedback", 0.08f }, { "tone", 0.75f }, { "width", 0.9f }, { "mix", 0.55f }, { "throw", 0.f } }),
        add ("Throw", { { "type", 1.f }, { "time", 0.25f }, { "feedback", 0.62f }, { "tone", 0.5f }, { "width", 0.7f }, { "mix", 0.15f }, { "throw", 0.f } }),
        add ("Small Room", { { "type", 4.f }, { "time", 0.3f }, { "feedback", 0.35f }, { "tone", 0.45f }, { "width", 0.55f }, { "mix", 0.32f }, { "throw", 0.f } }),
        add ("Wood Room", { { "type", 4.f }, { "time", 0.48f }, { "feedback", 0.5f }, { "tone", 0.3f }, { "width", 0.65f }, { "mix", 0.38f }, { "throw", 0.f } }),
        add ("Plate", { { "type", 5.f }, { "time", 0.72f }, { "feedback", 0.55f }, { "tone", 0.72f }, { "width", 0.95f }, { "mix", 0.36f }, { "throw", 0.f } }),
        add ("Spring", { { "type", 6.f }, { "time", 0.5f }, { "feedback", 0.6f }, { "tone", 0.8f }, { "width", 0.4f }, { "mix", 0.4f }, { "throw", 0.f } }),
    };
}

double rhythmicBeats (float time) noexcept
{
    if (time < 0.16f) return 0.25;
    if (time < 0.33f) return 0.5;
    if (time < 0.50f) return 0.75;
    if (time < 0.66f) return 1.0 / 3.0;
    if (time < 0.83f) return 1.0;
    return 2.0;
}

} // namespace

EchoProcessor::EchoProcessor()
    : BoomBapProcessor ("BoomBap Echo & Space", stereoBuses (false), echoLayout(), echoPresets())
{
    type = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("type"));
    time = rawOf ("time");
    feedback = rawOf ("feedback");
    tone = rawOf ("tone");
    width = rawOf ("width");
    mix = rawOf ("mix");
    output = rawOf ("output");
    throwButton = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("throw"));
}

float EchoProcessor::delaySamplesFor (int typeIndex, float timeValue) const
{
    const float seconds = typeIndex == 0 ? (40.f + timeValue * 160.f) * 0.001f
                         : typeIndex == 3 ? (10.f + timeValue * 28.f) * 0.001f
                                          : (float) (rhythmicBeats (timeValue) * 60.0 / std::max (1.0, getTransportBpm()));
    return std::max (1.f, seconds * (float) processSampleRate);
}

void EchoProcessor::updateReverb (int typeIndex, float timeValue, float toneValue, float widthValue)
{
    juce::dsp::Reverb::Parameters params;
    params.dryLevel = 0.f;
    params.wetLevel = 1.f;
    params.freezeMode = 0.f;

    if (typeIndex == 5)
    {
        params.roomSize = 0.55f + timeValue * 0.4f;
        params.damping = clampf (0.45f - toneValue * 0.25f, 0.05f, 0.95f);
        params.width = 0.65f + 0.35f * widthValue;
    }
    else if (typeIndex == 6)
    {
        params.roomSize = 0.18f + timeValue * 0.28f;
        params.damping = clampf (0.28f - toneValue * 0.1f, 0.05f, 0.9f);
        params.width = 0.25f + 0.45f * widthValue;
    }
    else
    {
        params.roomSize = 0.22f + timeValue * 0.5f;
        params.damping = clampf (0.8f - toneValue * 0.55f, 0.05f, 0.95f);
        params.width = 0.2f + 0.7f * widthValue;
    }

    reverb.setParameters (params);
}

void EchoProcessor::prepareDsp (double sampleRate, int maxBlock)
{
    delayL.prepare (sampleRate, 4.0);
    delayR.prepare (sampleRate, 4.0);
    spring.prepare (sampleRate, 0.2);
    reverbBuffer.setSize (2, std::max (maxBlock, 1), false, false, true);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) std::max (maxBlock, 1);
    spec.numChannels = 2;
    reverb.prepare (spec);

    mixS.reset (sampleRate, 0.02);
    mixS.setCurrentAndTargetValue (mix->load());
    throwCoef = std::exp (-1.f / (0.45f * (float) sampleRate));

    const int typeIndex = type != nullptr ? type->getIndex() : 0;
    currentDelay = delaySamplesFor (typeIndex, time->load());
    dampL.setCutoff (sampleRate, 500.f + tone->load() * 14000.f);
    dampR.setCutoff (sampleRate, 500.f + tone->load() * 14000.f);
    updateReverb (typeIndex, time->load(), tone->load(), width->load());
}

void EchoProcessor::resetDsp()
{
    delayL.reset();
    delayR.reset();
    spring.reset();
    dampL.reset();
    dampR.reset();
    reverb.reset();
    throwEnv = 0.f;
    throwWasDown = false;
    tapePhase = springPhase = 0.f;
}

void EchoProcessor::processDsp (juce::AudioBuffer<float>& block, juce::AudioBuffer<float>& main, int numSamples)
{
    juce::ignoreUnused (block);

    const int typeIndex = type != nullptr ? type->getIndex() : 0;
    const float timeValue = time->load();
    const float feedbackAmount = clampf (feedback->load(), 0.f, 1.f) * 0.9f;
    const float toneValue = tone->load();
    const float widthValue = width->load();
    const bool reverbType = typeIndex >= 4;

    dampL.setCutoff (processSampleRate, 500.f + toneValue * 14000.f);
    dampR.setCutoff (processSampleRate, 500.f + toneValue * 14000.f);
    mixS.setTargetValue (mix->load());
    const float outGain = dbToGain (output->load());

    const float targetDelay = delaySamplesFor (typeIndex, timeValue);
    if (std::fabs (currentDelay - targetDelay) > std::max (8.f, targetDelay * 0.35f))
        currentDelay = targetDelay;

    if (reverbType)
        updateReverb (typeIndex, timeValue, toneValue, widthValue);

    auto* left = main.getWritePointer (0);
    auto* right = main.getWritePointer (1);
    const auto* dryLeft = dryBuffer().getReadPointer (0);
    const auto* dryRight = dryBuffer().getReadPointer (1);

    if (reverbBuffer.getNumSamples() < numSamples)
        reverbBuffer.setSize (2, numSamples, false, false, true);

    auto* revL = reverbBuffer.getWritePointer (0);
    auto* revR = reverbBuffer.getWritePointer (1);

    const float delayCoef = 1.f - std::exp (-1.f / (0.03f * (float) processSampleRate));

    for (int i = 0; i < numSamples; ++i)
    {
        const bool thrown = throwButton != nullptr && throwButton->get();
        if (thrown && ! throwWasDown)
            throwEnv = 1.f;
        throwWasDown = thrown;

        currentDelay += delayCoef * (targetDelay - currentDelay);
        const float delayLSamples = std::max (1.f, currentDelay);
        const float delayRSamples = delayLSamples * (1.f + 0.03f * widthValue);

        float wetL = 0.f;
        float wetR = 0.f;

        if (typeIndex == 2)
        {
            tapePhase += 2.f * pi * 0.55f / (float) processSampleRate;
            if (tapePhase > 2.f * pi)
                tapePhase -= 2.f * pi;

            const float wobble = 1.f + 0.0045f * std::sin (tapePhase);
            const float base = delayLSamples * wobble;
            const float h1L = delayL.read (base);
            const float h2L = delayL.read (base * 0.62f);
            const float h3L = delayL.read (base * 1.42f);
            const float h1R = delayR.read (base * (1.f + 0.02f * widthValue));
            const float h2R = delayR.read (base * 0.7f);
            const float h3R = delayR.read (base * 1.5f);
            wetL = h1L * 0.5f + h2L * 0.32f + h3L * 0.28f;
            wetR = h1R * 0.5f + h2R * 0.32f + h3R * 0.28f;

            const float fbL = dampL.process (h1L) * feedbackAmount;
            const float fbR = dampR.process (h1R) * feedbackAmount;
            delayL.push (left[i] + fbL);
            delayR.push (right[i] + fbR);
        }
        else if (! reverbType)
        {
            const float usedFeedback = typeIndex == 3 ? feedbackAmount * 0.25f : feedbackAmount;
            wetL = delayL.read (delayLSamples);
            wetR = delayR.read (typeIndex == 3 ? delayLSamples * (1.12f + 0.12f * widthValue) : delayRSamples);

            const float cross = typeIndex == 1 && widthValue > 0.45f ? widthValue : 0.f;
            const float fbL = dampL.process (wetL);
            const float fbR = dampR.process (wetR);
            delayL.push (left[i] + usedFeedback * (fbL * (1.f - cross) + fbR * cross));
            delayR.push (right[i] + usedFeedback * (fbR * (1.f - cross) + fbL * cross));
        }
        else
        {
            float tapL = 0.f;
            float tapR = 0.f;

            if (typeIndex == 6)
            {
                spring.push (left[i]);
                springPhase += 2.f * pi * 4.5f / (float) processSampleRate;
                if (springPhase > 2.f * pi)
                    springPhase -= 2.f * pi;

                const float flutter = 1.f + 0.012f * std::sin (springPhase);
                tapL = 0.5f * spring.read (0.029f * flutter * (float) processSampleRate)
                     + 0.28f * spring.read (0.047f * (float) processSampleRate);
                tapR = 0.45f * spring.read (0.034f * flutter * (float) processSampleRate)
                     + 0.25f * spring.read (0.053f * (float) processSampleRate);
            }

            revL[i] = left[i] + tapL;
            revR[i] = right[i] + tapR;
        }

        if (! reverbType)
        {
            throwEnv *= throwCoef;
            const float wetMix = clampf (mixS.getNextValue() + throwEnv * (1.f - mix->load()), 0.f, 1.f);
            left[i] = (dryLeft[i] * (1.f - wetMix) + wetL * wetMix) * outGain;
            right[i] = (dryRight[i] * (1.f - wetMix) + wetR * wetMix) * outGain;
        }
    }

    if (reverbType)
    {
        juce::dsp::AudioBlock<float> audioBlock (reverbBuffer);
        auto subBlock = audioBlock.getSubBlock (0, (size_t) numSamples);
        juce::dsp::ProcessContextReplacing<float> context (subBlock);
        reverb.process (context);

        const float baseMix = mix->load();

        for (int i = 0; i < numSamples; ++i)
        {
            throwEnv *= throwCoef;
            const float wetMix = clampf (baseMix + throwEnv * (1.f - baseMix), 0.f, 1.f);
            left[i] = (dryLeft[i] * (1.f - wetMix) + revL[i] * wetMix) * outGain;
            right[i] = (dryRight[i] * (1.f - wetMix) + revR[i] * wetMix) * outGain;
        }
    }
}

} // namespace boombap

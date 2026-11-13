#include "Parameters/ParameterLayout.h"

#include "Parameters/ParameterIds.h"

namespace
{
juce::String slotLabel (int slot, const char* leaf)
{
    return "S" + juce::String (slot + 1) + " " + leaf;
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createHarmonicsParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const char* id, const juce::String& name, float start, float end, float interval, float value, const char* unit)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (start, end, interval), value,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    auto addChoice = [&] (const char* id, const juce::String& name, const juce::StringArray& choices, int selected)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, selected));
    };

    addFloat (bbh::inGain, "Input", -24.f, 24.f, 0.1f, 0.f, "dB");
    addFloat (bbh::outGain, "Output", -24.f, 24.f, 0.1f, 0.f, "dB");
    addChoice (bbh::quality, "Quality", { "Off", "Eco", "Studio", "Render" }, 0);

    const juce::StringArray types { "Bypass", "Clip", "Diode", "Transformer", "Tape", "Triode", "Transistor", "Harmonic" };
    const juce::StringArray bass { "Off", "Weight", "Protect" };
    const juce::StringArray focus { "Full", "Low", "Mid", "High" };
    const juce::StringArray stereo { "Stereo", "Dual Mono", "Mid/Side" };

    for (int i = 0; i < bbh::slotCount; ++i)
    {
        addChoice (bbh::typeId[i], slotLabel (i, "Type"), types, 0);
        addFloat (bbh::variantId[i], slotLabel (i, "Variant"), 0.f, 3.f, 1.f, 0.f, {});
        addFloat (bbh::driveId[i], slotLabel (i, "Drive"), -18.f, 30.f, 0.1f, 0.5f, "dB");
        addFloat (bbh::mixId[i], slotLabel (i, "Mix"), 0.f, 100.f, 0.1f, 100.f, "%");
        addFloat (bbh::trimId[i], slotLabel (i, "Trim"), -18.f, 18.f, 0.1f, 0.f, "dB");
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { bbh::bypassId[i], 1 }, slotLabel (i, "Bypass"), false));
        addFloat (bbh::contextId[i], slotLabel (i, "Context"), 0.f, 1.f, 0.01f, 0.5f, {});
        addChoice (bbh::bassId[i], slotLabel (i, "Bass"), bass, 0);
        addFloat (bbh::hzId[i], slotLabel (i, "Bass Hz"), 35.f, 180.f, 0.1f, 80.f, "Hz");
        addFloat (bbh::topId[i], slotLabel (i, "Top Round"), 0.f, 100.f, 0.1f, 0.f, "%");
        addChoice (bbh::focusId[i], slotLabel (i, "Focus"), focus, 0);
        addChoice (bbh::stereoId[i], slotLabel (i, "Stereo"), stereo, 0);
    }

    return layout;
}

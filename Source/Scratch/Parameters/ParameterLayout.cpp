#include "ParameterLayout.h"
#include "ParameterIds.h"

juce::AudioProcessorValueTreeState::ParameterLayout createScratchParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { bbs::id::gesture, 1 }, "Gesture",
                                                        StringArray { "Baby", "Forward", "Chirp", "Transform", "Stab" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::travel, 1 }, "Travel",
                                                       NormalisableRange<float> (0.02f, 0.45f, 0.001f), 0.12f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::timeScale, 1 }, "Time",
                                                       NormalisableRange<float> (0.5f, 2.f, 0.01f), 1.f));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { bbs::id::hamster, 1 }, "Hamster", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::ramp, 1 }, "Fader Ramp",
                                                       NormalisableRange<float> (0.3f, 0.8f, 0.01f), 0.5f));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { bbs::id::pitchMode, 1 }, "Pitch",
                                                        StringArray { "Original", "Match note", "Match voice", "Manual" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::targetHz, 1 }, "Target Hz",
                                                       NormalisableRange<float> (40.f, 800.f, 0.1f, 0.5f), 180.f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::manual, 1 }, "Manual",
                                                       NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { bbs::id::refPad, 1 }, "Reference Pad", 1, 8, 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { bbs::id::bars, 1 }, "Bars",
                                                        StringArray { "1 bar", "2 bars" }, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::swing, 1 }, "Swing",
                                                       NormalisableRange<float> (0.f, 1.f, 0.01f), 0.f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::input, 1 }, "Input",
                                                       NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::mix, 1 }, "Mix",
                                                       NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { bbs::id::trim, 1 }, "Output",
                                                       NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { bbs::id::levelMatch, 1 }, "Level Match", false));
    return layout;
}

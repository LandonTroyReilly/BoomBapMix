#pragma once

#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"

#include <memory>
#include <vector>

class BoomBapMasterAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit BoomBapMasterAudioProcessorEditor (BoomBapMasterAudioProcessor&);
    ~BoomBapMasterAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuild();
    void layoutControls();

    BoomBapMasterAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::ComboBox presets;
    juce::TextButton abButton { "A/B" }, bypassButton { "BYPASS" };
    std::vector<std::unique_ptr<juce::TextButton>> tabs;
    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::Label>> values;
    std::vector<std::unique_ptr<juce::ComboBox>> boxes;
    std::vector<std::unique_ptr<juce::TextButton>> toggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::Label latencyLabel, noteLabel;
    int shown = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapMasterAudioProcessorEditor)
};

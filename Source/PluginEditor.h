#pragma once

#include "PluginProcessor.h"
#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"
#include "UI/LookAndFeel.h"

#include <memory>
#include <vector>

class BoomBapMixAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit BoomBapMixAudioProcessorEditor (BoomBapMixAudioProcessor&);
    ~BoomBapMixAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

private:
    void timerCallback() override;
    void rebuildControls();
    void refreshPresetList();
    void layoutControls();
    void applySuggestion();

    BoomBapMixAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    boombap::UpdateBadge updateBadge;
    juce::ComboBox presets;
    juce::TextButton abButton { "A/B" }, undoButton { "Undo" }, redoButton { "Redo" }, bypassButton { "BYPASS" }, helpButton { "HELP" };
    juce::TextButton modeButtons[3];
    std::vector<std::unique_ptr<juce::TextButton>> subButtons;
    std::vector<std::unique_ptr<juce::TextButton>> spaceButtons;
    std::vector<std::unique_ptr<juce::TextButton>> stepButtons;
    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::Label>> knobLabels;
    std::vector<std::unique_ptr<juce::Label>> knobValues;
    std::vector<std::unique_ptr<juce::ComboBox>> choices;
    std::vector<std::unique_ptr<juce::TextButton>> toggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAttachment;
    juce::TextButton matchButton { "LEVEL MATCH" };
    juce::ComboBox oversampling;
    juce::Slider inputKnob, outputKnob, mixKnob;
    juce::Label inputLabel, outputLabel, mixLabel, inputReadout, outputReadout, mixReadout, qualityLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment, outputAttachment, mixAttachment;
    juce::Label cpuLabel, latencyLabel, descriptionLabel, activeLabel;
    juce::TextButton suggestButton { "APPLY SUGGESTION" };
    int shownMode = -1;
    int shownSub = -1;
    int shownSpace = 0;
    bool updatingPresets = false;
    bbm::HostViewRecovery hostViewRecovery { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapMixAudioProcessorEditor)
};

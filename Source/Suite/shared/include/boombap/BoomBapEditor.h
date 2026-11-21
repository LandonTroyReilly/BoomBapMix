#pragma once

#include "BoomBapProcessor.h"
#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"

namespace boombap
{

class BoomBapEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit BoomBapEditor (BoomBapProcessor&);
    ~BoomBapEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

private:
    class MomentaryButton;

    void timerCallback() override;
    void buildControls();

    BoomBapProcessor& processor;
    std::unique_ptr<juce::LookAndFeel> lookAndFeel;

    juce::Label title;
    ::boombap::UpdateBadge updateBadge;
    juce::Label presetCaption;
    juce::ComboBox presetBox;
    juce::TextButton bypassButton { "Bypass" };
    juce::TextButton levelMatchButton { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> levelMatchAttachment;
    std::unique_ptr<juce::TextButton> engageButton;
    std::unique_ptr<MomentaryButton> throwButton;

    struct Cell
    {
        juce::String id;
        juce::Label label;
        juce::Component* control = nullptr;
    };

    std::vector<std::unique_ptr<Cell>> cells;
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::ComboBox>> choices;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> engageAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> throwAttachment;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> choiceAttachments;

    juce::Rectangle<int> meterArea;
    juce::Rectangle<int> blendArea;
    juce::Rectangle<int> phraseArea;
    juce::Rectangle<int> feelArea;
    bool loopPanel = false;
    float peakShown = 0.f;
    bool updatingPreset = false;
    bbm::HostViewRecovery hostViewRecovery { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapEditor)
};

} // namespace boombap

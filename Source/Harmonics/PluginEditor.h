#pragma once

#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"

#include <functional>
#include <memory>
#include <vector>

class HarmonicRowHandle : public juce::Component
{
public:
    std::function<void (int)> onStep;
    int playOrder = 1;

    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void paint (juce::Graphics&) override;

private:
    bool sent = false;
};

class BoomBapHarmonicsAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit BoomBapHarmonicsAudioProcessorEditor (BoomBapHarmonicsAudioProcessor&);
    ~BoomBapHarmonicsAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showTab (int tab);
    void refreshVariants();
    void refreshPresetInfo();
    void layoutRack (juce::Rectangle<int> area);

    BoomBapHarmonicsAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note;
    juce::ComboBox presetBox, qualityBox;
    juce::TextButton abButton { "A/B" };
    juce::TextButton tabs[4];
    juce::Slider inSlider, outSlider;
    juce::Label inLabel, outLabel, qualityLabel, calibrate, presetInfo, analyse;
    juce::TextButton captureButton { "Capture loudness" }, commitButton { "Commit trim" };
    std::vector<std::unique_ptr<juce::TextButton>> presetButtons;

    juce::Label slotId[6], contextCaption[6], knobLabel[6][6];
    juce::ComboBox typeBox[6], variantBox[6], bassBox[6], focusBox[6], stereoBox[6];
    juce::TextButton bypass[6], up[6], down[6];
    juce::Slider knob[6][6];
    HarmonicRowHandle handles[6];
    int shownType[6] { -1, -1, -1, -1, -1, -1 };
    int tab = 1;
    bool syncing = false;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapHarmonicsAudioProcessorEditor)
};

#pragma once

#include "PluginProcessor.h"
#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"

class BoomBapLabAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit BoomBapLabAudioProcessorEditor (BoomBapLabAudioProcessor&);
    ~BoomBapLabAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Surface;
    class LabLookAndFeel;
    friend class Surface;

    void timerCallback() override;
    void configureSlider (juce::Slider& slider, const juce::String& name);
    void paintDesign (juce::Graphics&);
    void layoutDesign();
    void setZoomPercent (int percent);
    void syncZoomButtons();

    BoomBapLabAudioProcessor& lab;
    juce::ComboBox presetBox;
    boombap::UpdateBadge updateBadge;
    juce::TextButton drumsButton { "Drums" };
    juce::TextButton samplesButton { "Samples" };
    juce::TextButton bassButton { "Bass" };
    juce::TextButton busButton { "Bus" };
    juce::TextButton learnButton { "Learn" };
    juce::TextButton fixDrumsButton { "Fix Drums" };
    juce::TextButton fixSamplesButton { "Fix Samples" };
    juce::TextButton lowEndButton { "Low End" };
    juce::TextButton zoomSmall { "50%" };
    juce::TextButton zoomMedium { "75%" };
    juce::TextButton zoomFull { "100%" };
    juce::Label sidechainLabel;
    std::unique_ptr<LabLookAndFeel> look;
    std::unique_ptr<Surface> surface;

    juce::Slider inputSlider, hpSlider, lpSlider, shelfSlider, bellSlider, dynSlider, attackSlider, bodySlider, tailSlider;
    juce::Slider samplerSlider, replaySlider;
    juce::Slider thresholdSlider, glueSlider, driveSlider, clipSlider, crushSlider;
    juce::Slider bassCutSlider, bassLevelSlider, topSlider, monoSlider, duckSlider;
    juce::Slider vinylSlider, tickSlider, hissSlider, wowSlider;
    juce::Slider echoTimeSlider, echoFeedbackSlider, echoReturnSlider;
    juce::Slider spaceDecaySlider, spaceReturnSlider, widthSlider;
    juce::Slider amountSlider, outputSlider;

    juce::Label meterLabel;
    juce::TextButton levelMatch { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> levelMatchAttachment;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> samplerAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> routeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> echoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> spaceAttachment;
    juce::ComboBox samplerBox;
    juce::ComboBox routeBox;
    juce::ComboBox echoBox;
    juce::ComboBox spaceBox;
    bbm::HostViewRecovery hostViewRecovery { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapLabAudioProcessorEditor)
};

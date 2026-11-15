#pragma once

#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"

#include <memory>
#include <vector>

class BoomBapScratchAudioProcessorEditor : public juce::AudioProcessorEditor,
                                           public juce::FileDragAndDropTarget,
                                           private juce::Timer
{
public:
    explicit BoomBapScratchAudioProcessorEditor (BoomBapScratchAudioProcessor&);
    ~BoomBapScratchAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    class HitList;
    void timerCallback() override;
    void showTab (int tab);
    void refreshHits();
    void layout();

    BoomBapScratchAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    std::shared_ptr<juce::FileChooser> chooser;
    juce::TextButton tabs[4];
    juce::TextButton pads[8];
    juce::TextButton folderButton { "Scan folder" }, previewButton { "Preview" }, sendButton { "Send to pad" };
    juce::TextButton wordsButton { "Words to pads" }, applyPitchButton { "Apply pitch" };
    juce::TextButton playButton { "Play cut" }, factoryButton { "Factory hook" }, clearButton { "Clear hook" };
    juce::TextButton addButton { "Add event" }, renderButton { "Print WAV" }, recordButton { "Record phrase" };
    juce::TextEditor searchBox, labelBox;
    juce::Label status, pitchLabel, beatLabel, hint, inputLabel, mixLabel, outputLabel;
    juce::ComboBox preset, hits, hookList, refPad;
    juce::Slider cueSlider, beatSlider;
    juce::Slider travel, timeScale, ramp, targetHz, manual, swing, trim, input, mix;
    juce::ComboBox gesture, pitchMode, bars;
    juce::ToggleButton hamster { "Hamster" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> travelA, timeA, rampA, hzA, manualA, swingA, trimA, inputA, mixA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> gestureA, pitchA, barsA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hamsterA, matchA;
    juce::TextButton match { "LEVEL MATCH" };
    std::vector<int> hitRegions;
    int shown = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomBapScratchAudioProcessorEditor)
};

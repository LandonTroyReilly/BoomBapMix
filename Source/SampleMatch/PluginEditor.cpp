#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapSampleMatchAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit BoomBapSampleMatchAudioProcessorEditor (BoomBapSampleMatchAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setSize (720, 480);
        title.setText ("BOOM BAP SAMPLE MATCH", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("Local WAV, AIFF and FLAC. Ranked by key and BPM. Audition resamples pitch and time together. No online model and no database.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        addAndMakeVisible (role);
        addAndMakeVisible (key);
        addAndMakeVisible (audition);
        roleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "sm.role", role);
        keyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "sm.key", key);
        auditionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "sm.audition", audition);
        audition.setButtonText ("Audition match");
        bpm.setSliderStyle (juce::Slider::LinearHorizontal);
        bpm.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
        addAndMakeVisible (bpm);
        bpmAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sm.bpm", bpm);
        scan.setButtonText ("Scan folder");
        scan.onClick = [this]
        {
            chooser = std::make_shared<juce::FileChooser> ("Folder", juce::File());
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                   [this] (const juce::FileChooser& dialog)
                                   {
                                       const auto folder = dialog.getResult();
                                       if (folder.isDirectory())
                                       {
                                           processor.scanFolder (folder);
                                           refresh();
                                       }
                                   });
        };
        addAndMakeVisible (scan);
        for (int i = 0; i < 6; ++i)
        {
            rows[i].setColour (juce::Label::textColourId, bbm::theme::text());
            addAndMakeVisible (rows[i]);
        }
    }

    ~BoomBapSampleMatchAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (bbm::theme::background()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        note.setBounds (area.removeFromTop (40));
        role.setBounds (area.removeFromTop (28));
        key.setBounds (area.removeFromTop (28));
        bpm.setBounds (area.removeFromTop (28));
        auto row = area.removeFromTop (28);
        scan.setBounds (row.removeFromLeft (140));
        row.removeFromLeft (8);
        audition.setBounds (row.removeFromLeft (160));
        area.removeFromTop (8);
        for (int i = 0; i < 6; ++i)
            rows[i].setBounds (area.removeFromTop (28));
    }

private:
    void refresh()
    {
        for (int i = 0; i < 6; ++i)
        {
            if (i < processor.entryCount())
            {
                rows[i].setText (juce::File (processor.entryPath (i)).getFileName() + "  " + processor.entryText (i), juce::dontSendNotification);
                const int index = i;
                rows[i].setInterceptsMouseClicks (true, false);
                juce::ignoreUnused (index);
            }
            else
                rows[i].setText ({}, juce::dontSendNotification);
        }
        if (processor.entryCount() > 0)
            processor.loadPreview (0);
    }

    BoomBapSampleMatchAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note;
    juce::Label rows[6];
    juce::ComboBox role, key;
    juce::Slider bpm;
    juce::ToggleButton audition;
    juce::TextButton scan;
    std::shared_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> roleAttachment, keyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> auditionAttachment;
};

juce::AudioProcessorEditor* BoomBapSampleMatchAudioProcessor::createEditor()
{
    return new BoomBapSampleMatchAudioProcessorEditor (*this);
}

bool BoomBapSampleMatchAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapSampleMatchAudioProcessor();
}

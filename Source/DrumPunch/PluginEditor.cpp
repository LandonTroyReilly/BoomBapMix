#include "PluginProcessor.h"

#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapDrumPunchAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapDrumPunchAudioProcessorEditor (BoomBapDrumPunchAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setSize (520, 280);
        title.setText ("BOOM BAP DRUM PUNCH", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("Centre is the input. Right brings the hit forward. Left softens it. One gain envelope for both channels.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        addAndMakeVisible (punch);
        addAndMakeVisible (profile);
        punchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "dp.punch", punch);
        profileAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "dp.profile", profile);
        punch.setSliderStyle (juce::Slider::LinearHorizontal);
        punch.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
        addAndMakeVisible (gain);
        gain.setColour (juce::Label::textColourId, bbm::theme::text());
        startTimerHz (15);
    }

    ~BoomBapDrumPunchAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (bbm::theme::background()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        note.setBounds (area.removeFromTop (48));
        profile.setBounds (area.removeFromTop (28).removeFromLeft (180));
        area.removeFromTop (12);
        punch.setBounds (area.removeFromTop (36));
        gain.setBounds (area.removeFromTop (24));
    }

private:
    void timerCallback() override
    {
        gain.setText ("Last gain " + juce::String (processor.gainDb.load(), 1) + " dB", juce::dontSendNotification);
    }

    BoomBapDrumPunchAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note, gain;
    juce::Slider punch;
    juce::ComboBox profile;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> punchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> profileAttachment;
};

juce::AudioProcessorEditor* BoomBapDrumPunchAudioProcessor::createEditor()
{
    return new BoomBapDrumPunchAudioProcessorEditor (*this);
}

bool BoomBapDrumPunchAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapDrumPunchAudioProcessor();
}

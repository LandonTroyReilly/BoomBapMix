#include "PluginProcessor.h"

#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"
#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapDrumPunchAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapDrumPunchAudioProcessorEditor (BoomBapDrumPunchAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (760, 460, 1800, 1100);
        setSize (920, 560);
        title.setText ("BoomBap Drum Punch", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        title.setFont (juce::Font (juce::FontOptions (20.f).withStyle ("Bold")));
        title.setMinimumHorizontalScale (0.6f);
        addAndMakeVisible (title);
        addAndMakeVisible (updateBadge);
        note.setText ("Input drives the hit. Centre punch is the dry drum. Right brings it forward, left softens it. Mix blends that back, and Output trims the level.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
        preset.onChange = [this] { processor.setCurrentProgram (preset.getSelectedItemIndex()); };
        preset.setJustificationType (juce::Justification::centredLeft);
        preset.setColour (juce::ComboBox::textColourId, bbm::theme::ink());
        preset.setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
        preset.setTooltip ("A starting punch amount and profile. The knob still moves after you pick one.");
        profile.addItemList ({ "Kick", "Snare", "Break", "Bus" }, 1);
        profile.setTooltip ("Kick and snare use different attack speeds. Break and bus move less.");
        presetLabel.setText ("Preset", juce::dontSendNotification);
        profileLabel.setText ("Profile", juce::dontSendNotification);
        inputLabel.setText ("Input", juce::dontSendNotification);
        mixLabel.setText ("Mix", juce::dontSendNotification);
        outputLabel.setText ("Output", juce::dontSendNotification);
        for (auto* label : { &presetLabel, &profileLabel, &punchLabel, &inputLabel, &mixLabel, &outputLabel })
        {
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::ink());
            addAndMakeVisible (*label);
        }
        punchLabel.setText ("Punch", juce::dontSendNotification);
        presetLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (preset);
        addAndMakeVisible (profile);
        addAndMakeVisible (punch);
        addAndMakeVisible (input);
        addAndMakeVisible (mix);
        addAndMakeVisible (output);
        punchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "dp.punch", punch);
        inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "dp.input", input);
        mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "dp.mix", mix);
        outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "dp.output", output);
        profileAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "dp.profile", profile);
        for (auto* slider : { &punch, &input, &mix, &output })
        {
            slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
            styleSliderReadout (*slider, &lookAndFeel);
        }
        addAndMakeVisible (gain);
        gain.setColour (juce::Label::textColourId, bbm::theme::text());
        match.setClickingTogglesState (true);
        match.setTooltip ("Keep the effect as loud as the dry drum. Input and Output still change the level.");
        addAndMakeVisible (match);
        matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "dp.levelMatch", match);
        startTimerHz (15);
    }

    ~BoomBapDrumPunchAudioProcessorEditor() override { releaseEditorLookAndFeel (*this); }

    void paint (juce::Graphics& g) override { bbm::chassis::paintPlate (g, getLocalBounds()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto titleRow = area.removeFromTop (36);
        match.setBounds (titleRow.removeFromRight (130).reduced (0, 4));
        updateBadge.setBounds (titleRow.removeFromRight (160).reduced (4, 4));
        title.setBounds (titleRow);
        title.toFront (false);
        note.setBounds (area.removeFromTop (48));
        auto presetRow = area.removeFromTop (44);
        presetLabel.setBounds (presetRow.removeFromLeft (78).reduced (0, 8));
        preset.setBounds (presetRow.reduced (0, 4));
        preset.toFront (false);
        auto profileRow = area.removeFromTop (36);
        profileLabel.setBounds (profileRow.removeFromLeft (78).reduced (0, 6));
        profile.setBounds (profileRow.removeFromLeft (220).reduced (0, 4));
        area.removeFromTop (8);
        gain.setBounds (area.removeFromBottom (24));
        auto knobs = area;
        juce::Slider* sliders[] = { &punch, &input, &mix, &output };
        juce::Label* names[] = { &punchLabel, &inputLabel, &mixLabel, &outputLabel };
        const int width = knobs.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = knobs.removeFromLeft (width).reduced (10, 0);
            names[i]->setBounds (cell.removeFromBottom (20));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 200);
            sliders[i]->setBounds (cell.withSizeKeepingCentre (side, side));
        }
    }

private:
    void timerCallback() override
    {
        gain.setText ("Last gain " + juce::String (processor.gainDb.load(), 1) + " dB", juce::dontSendNotification);
    }

    BoomBapDrumPunchAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    boombap::UpdateBadge updateBadge;
    juce::Label title, note, gain, presetLabel, profileLabel, punchLabel, inputLabel, mixLabel, outputLabel;
    juce::Slider punch, input, mix, output;
    juce::ComboBox preset, profile;
    juce::TextButton match { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> punchAttachment, inputAttachment, mixAttachment, outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> profileAttachment;
    bbm::HostViewRecovery hostViewRecovery { *this };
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

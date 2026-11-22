#include "PluginProcessor.h"

#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"
#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapNoiseAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit BoomBapNoiseAudioProcessorEditor (BoomBapNoiseAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (820, 560, 1800, 1200);
        setSize (980, 680);
        title.setText ("BoomBap Noise", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        title.setFont (juce::Font (juce::FontOptions (20.f).withStyle ("Bold")));
        title.setMinimumHorizontalScale (0.6f);
        addAndMakeVisible (title);
        addAndMakeVisible (updateBadge);
        note.setText ("Four seeded layers. All Off is the input. Rain and dust are synthesized. No factory field recordings.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
        preset.setJustificationType (juce::Justification::centredLeft);
        preset.setColour (juce::ComboBox::textColourId, bbm::theme::ink());
        preset.setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
        preset.onChange = [this]
        {
            processor.setCurrentProgram (preset.getSelectedItemIndex());
        };
        addAndMakeVisible (preset);
        addAndMakeVisible (seed);
        addAndMakeVisible (duck);
        addAndMakeVisible (mains);
        seed.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        duck.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        seed.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
        duck.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
        styleSliderReadout (seed, &lookAndFeel);
        styleSliderReadout (duck, &lookAndFeel);
        seedLabel.setText ("Seed", juce::dontSendNotification);
        duckLabel.setText ("Duck", juce::dontSendNotification);
        for (auto* label : { &seedLabel, &duckLabel })
        {
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*label);
        }
        seedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "nz.seed", seed);
        duckAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "nz.duck", duck);
        const char* levelIds[] = { "nz.input", "nz.mix", "nz.output" };
        const char* levelNames[] = { "Input", "Mix", "Output" };
        juce::Slider* levelKnobs[] = { &input, &mix, &output };
        juce::Label* levelLabels[] = { &inputLabel, &mixLabel, &outputLabel };
        for (int i = 0; i < 3; ++i)
        {
            levelKnobs[i]->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            levelKnobs[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
            styleSliderReadout (*levelKnobs[i], &lookAndFeel);
            levelLabels[i]->setText (levelNames[i], juce::dontSendNotification);
            levelLabels[i]->setJustificationType (juce::Justification::centred);
            levelLabels[i]->setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*levelKnobs[i]);
            addAndMakeVisible (*levelLabels[i]);
            driveAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, levelIds[i], *levelKnobs[i]);
        }
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("nz.mains")))
            mains.addItemList (choice->choices, 1);
        mainsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "nz.mains", mains);
        for (int i = 0; i < BoomBapNoiseAudioProcessor::layerCount; ++i)
        {
            const juce::String id = juce::String (i + 1);
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("nz.l" + id + ".type")))
                type[i].addItemList (choice->choices, 1);
            addAndMakeVisible (type[i]);
            addAndMakeVisible (level[i]);
            level[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            level[i].setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
            styleSliderReadout (level[i], &lookAndFeel);
            levelLabel[i].setText ("Layer " + juce::String (i + 1), juce::dontSendNotification);
            levelLabel[i].setJustificationType (juce::Justification::centred);
            levelLabel[i].setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (levelLabel[i]);
            typeAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "nz.l" + id + ".type", type[i]);
            levelAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "nz.l" + id + ".level", level[i]);
        }
        load.setButtonText ("Load loop");
        load.onClick = [this]
        {
            chooser = std::make_shared<juce::FileChooser> ("Loop", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                   [this] (const juce::FileChooser& dialog)
                                   {
                                       const auto file = dialog.getResult();
                                       if (file.existsAsFile())
                                           processor.loadLoop (file);
                                   });
        };
        addAndMakeVisible (load);
        match.setClickingTogglesState (true);
        match.setTooltip ("Keep the noise as loud as the dry signal. Input and Output still change the level.");
        addAndMakeVisible (match);
        matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "nz.levelMatch", match);
    }

    ~BoomBapNoiseAudioProcessorEditor() override { releaseEditorLookAndFeel (*this); }

    void paint (juce::Graphics& g) override { bbm::chassis::paintPlate (g, getLocalBounds()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto titleRow = area.removeFromTop (44);
        match.setBounds (titleRow.removeFromRight (130).reduced (0, 4));
        updateBadge.setBounds (titleRow.removeFromRight (160).reduced (4, 4));
        title.setBounds (titleRow);
        title.toFront (false);
        note.setBounds (area.removeFromTop (36));
        preset.setBounds (area.removeFromTop (44).reduced (0, 4));
        preset.toFront (false);
        area.removeFromTop (8);
        auto row = area.removeFromTop (28);
        mains.setBounds (row.removeFromLeft (140));
        row.removeFromLeft (12);
        load.setBounds (row.removeFromLeft (120));
        area.removeFromTop (8);
        auto knobs = area.removeFromTop (150);
        const int width = knobs.getWidth() / 6;
        auto place = [&] (juce::Slider& slider, juce::Label& label)
        {
            auto cell = knobs.removeFromLeft (width).reduced (6, 0);
            label.setBounds (cell.removeFromBottom (18));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 120);
            slider.setBounds (cell.withSizeKeepingCentre (side, side));
        };
        place (seed, seedLabel);
        place (duck, duckLabel);
        for (int i = 0; i < BoomBapNoiseAudioProcessor::layerCount; ++i)
            place (level[i], levelLabel[i]);
        area.removeFromTop (8);
        auto types = area.removeFromTop (28);
        for (int i = 0; i < BoomBapNoiseAudioProcessor::layerCount; ++i)
            type[i].setBounds (types.removeFromLeft (types.getWidth() / (BoomBapNoiseAudioProcessor::layerCount - i)).reduced (4, 0));
        area.removeFromTop (12);
        auto levels = area.removeFromTop (juce::jmin (200, area.getHeight()));
        juce::Slider* levelKnobs[] = { &input, &mix, &output };
        juce::Label* levelLabels[] = { &inputLabel, &mixLabel, &outputLabel };
        const int levelWidth = std::max (1, levels.getWidth() / 3);
        for (int i = 0; i < 3; ++i)
        {
            auto cell = levels.removeFromLeft (levelWidth).reduced (10, 0);
            levelLabels[i]->setBounds (cell.removeFromBottom (18));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 170);
            levelKnobs[i]->setBounds (cell.withSizeKeepingCentre (side, side));
        }
    }

private:
    BoomBapNoiseAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    boombap::UpdateBadge updateBadge;
    juce::Label title, note, seedLabel, duckLabel, inputLabel, mixLabel, outputLabel;
    juce::Slider input, mix, output;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment[3];
    juce::Label levelLabel[BoomBapNoiseAudioProcessor::layerCount];
    juce::ComboBox preset, mains;
    juce::Slider seed, duck;
    juce::ComboBox type[BoomBapNoiseAudioProcessor::layerCount];
    juce::Slider level[BoomBapNoiseAudioProcessor::layerCount];
    juce::TextButton load;
    juce::TextButton match { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::shared_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> seedAttachment, duckAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> mainsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttachment[BoomBapNoiseAudioProcessor::layerCount];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment[BoomBapNoiseAudioProcessor::layerCount];
    bbm::HostViewRecovery hostViewRecovery { *this };
};

juce::AudioProcessorEditor* BoomBapNoiseAudioProcessor::createEditor()
{
    return new BoomBapNoiseAudioProcessorEditor (*this);
}

bool BoomBapNoiseAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapNoiseAudioProcessor();
}

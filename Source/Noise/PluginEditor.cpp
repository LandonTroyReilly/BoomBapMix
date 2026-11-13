#include "PluginProcessor.h"

#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapNoiseAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit BoomBapNoiseAudioProcessorEditor (BoomBapNoiseAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setSize (680, 460);
        title.setText ("BOOM BAP NOISE", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("Four seeded layers. All Off is the input. Rain and dust are synthesized. No factory field recordings.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
        preset.onChange = [this]
        {
            processor.setCurrentProgram (preset.getSelectedItemIndex());
        };
        addAndMakeVisible (preset);
        addAndMakeVisible (seed);
        addAndMakeVisible (duck);
        addAndMakeVisible (mains);
        seed.setSliderStyle (juce::Slider::LinearHorizontal);
        duck.setSliderStyle (juce::Slider::LinearHorizontal);
        seed.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
        duck.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
        seedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "nz.seed", seed);
        duckAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "nz.duck", duck);
        mainsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "nz.mains", mains);
        for (int i = 0; i < BoomBapNoiseAudioProcessor::layerCount; ++i)
        {
            addAndMakeVisible (type[i]);
            addAndMakeVisible (level[i]);
            level[i].setSliderStyle (juce::Slider::LinearHorizontal);
            level[i].setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
            const juce::String id = juce::String (i + 1);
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
    }

    ~BoomBapNoiseAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (bbm::theme::background()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        note.setBounds (area.removeFromTop (36));
        preset.setBounds (area.removeFromTop (28).removeFromLeft (240));
        area.removeFromTop (8);
        seed.setBounds (area.removeFromTop (28));
        duck.setBounds (area.removeFromTop (28));
        auto row = area.removeFromTop (28);
        mains.setBounds (row.removeFromLeft (140));
        row.removeFromLeft (12);
        load.setBounds (row.removeFromLeft (120));
        area.removeFromTop (8);
        for (int i = 0; i < BoomBapNoiseAudioProcessor::layerCount; ++i)
        {
            auto line = area.removeFromTop (32);
            type[i].setBounds (line.removeFromLeft (160));
            line.removeFromLeft (8);
            level[i].setBounds (line);
        }
    }

private:
    BoomBapNoiseAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note;
    juce::ComboBox preset, mains;
    juce::Slider seed, duck;
    juce::ComboBox type[BoomBapNoiseAudioProcessor::layerCount];
    juce::Slider level[BoomBapNoiseAudioProcessor::layerCount];
    juce::TextButton load;
    std::shared_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> seedAttachment, duckAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> mainsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttachment[BoomBapNoiseAudioProcessor::layerCount];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment[BoomBapNoiseAudioProcessor::layerCount];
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

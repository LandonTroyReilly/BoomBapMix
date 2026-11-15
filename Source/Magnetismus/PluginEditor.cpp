#include "PluginProcessor.h"

#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapMagnetismusAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapMagnetismusAudioProcessorEditor (BoomBapMagnetismusAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (820, 600, 1800, 1200);
        setSize (980, 720);
        title.setText ("MAGNETISMUS", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("Input drives the compressor. Drive is the colour. Output is the level, and Mix blends back to dry. Flux stays silent until Intensity is up.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (0, juce::dontSendNotification);
        preset.onChange = [this] { processor.setCurrentProgram (preset.getSelectedItemIndex()); };
        presetLabel.setText ("Preset", juce::dontSendNotification);
        fluxLabel.setText ("Flux", juce::dontSendNotification);
        for (auto* label : { &presetLabel, &fluxLabel })
        {
            label->setColour (juce::Label::textColourId, bbm::theme::muted());
            label->setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (*label);
        }
        flux.setTooltip ("Nickel is fast, Kobalt is wider, Eisen is slow. Turn Intensity up to hear it.");
        addAndMakeVisible (preset);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("mg.flux")))
            flux.addItemList (choice->choices, 1);
        addAndMakeVisible (flux);
        fluxAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "mg.flux", flux);
        const char* ids[] = { "mg.input", "mg.threshold", "mg.ratio", "mg.timing", "mg.intensity", "mg.makeup", "mg.output", "mg.trim", "mg.mix" };
        juce::Slider* sliders[] = { &input, &threshold, &ratio, &timing, &intensity, &makeup, &output, &trim, &mix };
        for (int i = 0; i < 9; ++i)
        {
            sliders[i]->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            sliders[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
            const char* names[] = { "Input", "Threshold", "Ratio", "Timing", "Intensity", "Makeup", "Drive", "Output", "Mix" };
            labels[i].setText (names[i], juce::dontSendNotification);
            labels[i].setJustificationType (juce::Justification::centred);
            labels[i].setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (labels[i]);
            addAndMakeVisible (*sliders[i]);
            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, ids[i], *sliders[i]);
        }
        reduction.setColour (juce::Label::textColourId, bbm::theme::text());
        addAndMakeVisible (reduction);
        match.setClickingTogglesState (true);
        match.setTooltip ("Keep the compression as loud as the dry signal. Input and Output still change the level.");
        addAndMakeVisible (match);
        matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "mg.levelMatch", match);
        startTimerHz (15);
    }

    ~BoomBapMagnetismusAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { bbm::chassis::paintPlate (g, getLocalBounds()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto titleRow = area.removeFromTop (28);
        match.setBounds (titleRow.removeFromRight (130).reduced (0, 2));
        title.setBounds (titleRow);
        note.setBounds (area.removeFromTop (36));
        auto caption = area.removeFromTop (16);
        presetLabel.setBounds (caption.removeFromLeft (220));
        caption.removeFromLeft (12);
        fluxLabel.setBounds (caption.removeFromLeft (180));
        auto row = area.removeFromTop (28);
        preset.setBounds (row.removeFromLeft (220));
        row.removeFromLeft (12);
        flux.setBounds (row.removeFromLeft (180));
        area.removeFromTop (8);
        reduction.setBounds (area.removeFromBottom (24));
        juce::Slider* sliders[] = { &input, &threshold, &ratio, &timing, &intensity, &makeup, &output, &trim, &mix };
        const int rowH = std::max (120, area.getHeight() / 3);
        auto top = area.removeFromTop (rowH);
        auto middle = area.removeFromTop (rowH);
        auto bottom = area;
        const int width = top.getWidth() / 3;
        for (int i = 0; i < 9; ++i)
        {
            auto cell = (i < 3 ? top : i < 6 ? middle : bottom).removeFromLeft (width).reduced (8, 0);
            labels[i].setBounds (cell.removeFromBottom (18));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 160);
            sliders[i]->setBounds (cell.withSizeKeepingCentre (side, side));
        }
    }

private:
    void timerCallback() override
    {
        reduction.setText ("Gain reduction " + juce::String (processor.reductionDb.load(), 1) + " dB", juce::dontSendNotification);
    }

    BoomBapMagnetismusAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note, reduction, presetLabel, fluxLabel;
    juce::ComboBox preset, flux;
    juce::Slider input, threshold, ratio, timing, intensity, makeup, output, trim, mix;
    juce::Label labels[9];
    juce::TextButton match { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fluxAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[9];
};

juce::AudioProcessorEditor* BoomBapMagnetismusAudioProcessor::createEditor()
{
    return new BoomBapMagnetismusAudioProcessorEditor (*this);
}

bool BoomBapMagnetismusAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapMagnetismusAudioProcessor();
}

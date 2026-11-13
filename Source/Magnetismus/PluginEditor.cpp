#include "PluginProcessor.h"

#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapMagnetismusAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapMagnetismusAudioProcessorEditor (BoomBapMagnetismusAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setSize (680, 460);
        title.setText ("MAGNETISMUS", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("Circuit-inspired VCA, Flux and output stage. Intensity 0 leaves Flux out. Timing is log-spaced between the published 7/11 ms and 1300/4500 ms ends. Not a measured unit.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (0, juce::dontSendNotification);
        preset.onChange = [this] { processor.setCurrentProgram (preset.getSelectedItemIndex()); };
        addAndMakeVisible (preset);
        addAndMakeVisible (flux);
        fluxAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "mg.flux", flux);
        const char* ids[] = { "mg.threshold", "mg.ratio", "mg.timing", "mg.intensity", "mg.makeup", "mg.output", "mg.trim", "mg.mix" };
        juce::Slider* sliders[] = { &threshold, &ratio, &timing, &intensity, &makeup, &output, &trim, &mix };
        for (int i = 0; i < 8; ++i)
        {
            sliders[i]->setSliderStyle (juce::Slider::LinearHorizontal);
            sliders[i]->setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
            addAndMakeVisible (*sliders[i]);
            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, ids[i], *sliders[i]);
        }
        reduction.setColour (juce::Label::textColourId, bbm::theme::text());
        addAndMakeVisible (reduction);
        startTimerHz (15);
    }

    ~BoomBapMagnetismusAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (bbm::theme::background()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        note.setBounds (area.removeFromTop (48));
        auto row = area.removeFromTop (28);
        preset.setBounds (row.removeFromLeft (220));
        row.removeFromLeft (12);
        flux.setBounds (row.removeFromLeft (160));
        area.removeFromTop (8);
        juce::Slider* sliders[] = { &threshold, &ratio, &timing, &intensity, &makeup, &output, &trim, &mix };
        for (auto* slider : sliders)
            slider->setBounds (area.removeFromTop (32));
        reduction.setBounds (area.removeFromTop (24));
    }

private:
    void timerCallback() override
    {
        reduction.setText ("Gain reduction " + juce::String (processor.reductionDb.load(), 1) + " dB", juce::dontSendNotification);
    }

    BoomBapMagnetismusAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note, reduction;
    juce::ComboBox preset, flux;
    juce::Slider threshold, ratio, timing, intensity, makeup, output, trim, mix;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fluxAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[8];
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

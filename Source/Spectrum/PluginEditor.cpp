#include "PluginProcessor.h"

#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapSpectrumAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapSpectrumAudioProcessorEditor (BoomBapSpectrumAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setSize (760, 420);
        title.setText ("BOOM BAP MASTER SPECTRUM", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("Unity while Listen is Off. Red means a band stays at least 2 dB above the reference shape for about 2 seconds. This is not a certified loudness meter.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        addAndMakeVisible (listen);
        listenAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "sp.listen", listen);
        capture.setButtonText ("Capture shape");
        capture.onClick = [this] { processor.captureReference(); };
        addAndMakeVisible (capture);
        for (int i = 0; i < BoomBapSpectrumAudioProcessor::bandCount; ++i)
        {
            band[i].setColour (juce::Label::textColourId, bbm::theme::text());
            band[i].setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (band[i]);
        }
        startTimerHz (15);
    }

    ~BoomBapSpectrumAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (bbm::theme::background()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        note.setBounds (area.removeFromTop (44));
        auto row = area.removeFromTop (28);
        listen.setBounds (row.removeFromLeft (180));
        row.removeFromLeft (12);
        capture.setBounds (row.removeFromLeft (140));
        area.removeFromTop (8);
        for (int i = 0; i < BoomBapSpectrumAudioProcessor::bandCount; ++i)
            band[i].setBounds (area.removeFromTop (24));
    }

private:
    void timerCallback() override
    {
        for (int i = 0; i < BoomBapSpectrumAudioProcessor::bandCount; ++i)
        {
            const float diff = processor.bandDiffDb (i);
            juce::String text = juce::String (BoomBapSpectrumAudioProcessor::bandLabel (i))
                              + "  " + juce::String (diff, 1) + " dB";
            if (processor.bandRed (i))
                text += "  HIGH";
            else if (diff < -2.f)
                text += "  low";
            band[i].setText (text, juce::dontSendNotification);
            band[i].setColour (juce::Label::textColourId, processor.bandRed (i) ? bbm::theme::warn() : bbm::theme::text());
        }
    }

    BoomBapSpectrumAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note;
    juce::Label band[BoomBapSpectrumAudioProcessor::bandCount];
    juce::ComboBox listen;
    juce::TextButton capture;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> listenAttachment;
};

juce::AudioProcessorEditor* BoomBapSpectrumAudioProcessor::createEditor()
{
    return new BoomBapSpectrumAudioProcessorEditor (*this);
}

bool BoomBapSpectrumAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapSpectrumAudioProcessor();
}

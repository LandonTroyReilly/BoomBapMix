#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

#include <vector>

class BoomBapSampleSynthAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapSampleSynthAudioProcessorEditor (BoomBapSampleSynthAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setSize (640, 320);
        title.setText ("BOOM BAP SAMPLE SYNTH", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("A harmonic fit of a clean one-shot. Play it from MIDI. Recall keeps the fit without analysing again. No neural model.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);
        status.setColour (juce::Label::textColourId, bbm::theme::text());
        addAndMakeVisible (status);
        brightness.setSliderStyle (juce::Slider::LinearHorizontal);
        brightness.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
        addAndMakeVisible (brightness);
        brightnessAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sy.brightness", brightness);
        load.setButtonText ("Load one-shot");
        midi.setButtonText ("Export MIDI");
        wav.setButtonText ("Export WAV");
        load.onClick = [this] { pick (0); };
        midi.onClick = [this] { pick (1); };
        wav.onClick = [this] { pick (2); };
        addAndMakeVisible (load);
        addAndMakeVisible (midi);
        addAndMakeVisible (wav);
        startTimerHz (10);
    }

    ~BoomBapSampleSynthAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { g.fillAll (bbm::theme::background()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        note.setBounds (area.removeFromTop (44));
        status.setBounds (area.removeFromTop (28));
        brightness.setBounds (area.removeFromTop (32));
        auto row = area.removeFromTop (32);
        load.setBounds (row.removeFromLeft (140));
        row.removeFromLeft (8);
        midi.setBounds (row.removeFromLeft (120));
        row.removeFromLeft (8);
        wav.setBounds (row.removeFromLeft (120));
    }

private:
    void timerCallback() override
    {
        status.setText ("Root " + juce::String (processor.getRootHz(), 1) + " Hz", juce::dontSendNotification);
    }

    void pick (int mode)
    {
        const char* pattern = mode == 0 ? "*.wav;*.aif;*.aiff;*.flac" : mode == 1 ? "*.mid" : "*.wav";
        chooser = std::make_shared<juce::FileChooser> ("File", juce::File(), pattern);
        const int flags = mode == 0 ? juce::FileBrowserComponent::openMode : juce::FileBrowserComponent::saveMode;
        chooser->launchAsync (flags | juce::FileBrowserComponent::canSelectFiles,
                               [this, mode] (const juce::FileChooser& dialog)
                               {
                                   const auto file = dialog.getResult();
                                   if (file == juce::File())
                                       return;
                                   if (mode == 1)
                                       processor.exportMidi (file);
                                   else if (mode == 2)
                                       processor.exportWav (file, 48000.0);
                                   else
                                       loadFile (file);
                               });
    }

    void loadFile (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr)
            return;
        const int n = (int) std::min<juce::int64> (reader->lengthInSamples, 48000 * 4);
        juce::AudioBuffer<float> buffer ((int) reader->numChannels, n);
        reader->read (&buffer, 0, n, 0, true, true);
        std::vector<float> mono ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            float sum = 0.f;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                sum += buffer.getSample (ch, i);
            mono[(size_t) i] = sum / (float) std::max (1, buffer.getNumChannels());
        }
        processor.analyseOneShot (mono.data(), n, reader->sampleRate);
    }

    BoomBapSampleSynthAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note, status;
    juce::Slider brightness;
    juce::TextButton load, midi, wav;
    std::shared_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> brightnessAttachment;
};

juce::AudioProcessorEditor* BoomBapSampleSynthAudioProcessor::createEditor()
{
    return new BoomBapSampleSynthAudioProcessorEditor (*this);
}

bool BoomBapSampleSynthAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapSampleSynthAudioProcessor();
}

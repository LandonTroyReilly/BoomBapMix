#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include "UI/Chassis.h"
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
        setResizable (true, true);
        setResizeLimits (820, 480, 1800, 1100);
        setSize (980, 560);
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
        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
        preset.onChange = [this] { processor.setCurrentProgram (preset.getSelectedItemIndex()); };
        addAndMakeVisible (preset);
        for (auto* slider : { &brightness, &noise, &input, &mix, &output })
        {
            slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
        }
        brightnessLabel.setText ("Brightness", juce::dontSendNotification);
        noiseLabel.setText ("Noise", juce::dontSendNotification);
        inputLabel.setText ("Input", juce::dontSendNotification);
        mixLabel.setText ("Mix", juce::dontSendNotification);
        outputLabel.setText ("Output", juce::dontSendNotification);
        for (auto* label : { &brightnessLabel, &noiseLabel, &inputLabel, &mixLabel, &outputLabel })
        {
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*label);
        }
        addAndMakeVisible (brightness);
        addAndMakeVisible (noise);
        addAndMakeVisible (input);
        addAndMakeVisible (mix);
        addAndMakeVisible (output);
        brightnessAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sy.brightness", brightness);
        noiseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sy.noise", noise);
        inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sy.input", input);
        mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sy.mix", mix);
        outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "sy.output", output);
        load.setButtonText ("Load one-shot");
        midi.setButtonText ("Export MIDI");
        wav.setButtonText ("Export WAV");
        load.onClick = [this] { pick (0); };
        midi.onClick = [this] { pick (1); };
        wav.onClick = [this] { pick (2); };
        addAndMakeVisible (load);
        addAndMakeVisible (midi);
        addAndMakeVisible (wav);
        match.setClickingTogglesState (true);
        match.setTooltip ("Hold the voice at the loudness it had when matching was turned on. Input, Mix, and Output still change the level.");
        addAndMakeVisible (match);
        matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "sy.levelMatch", match);
        startTimerHz (10);
    }

    ~BoomBapSampleSynthAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { bbm::chassis::paintPlate (g, getLocalBounds()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto titleRow = area.removeFromTop (28);
        match.setBounds (titleRow.removeFromRight (130).reduced (0, 2));
        title.setBounds (titleRow);
        note.setBounds (area.removeFromTop (44));
        preset.setBounds (area.removeFromTop (28).removeFromLeft (220));
        status.setBounds (area.removeFromTop (28));
        auto knobs = area.removeFromTop (juce::jmin (240, area.getHeight() - 40));
        juce::Slider* sliders[] = { &brightness, &noise, &input, &mix, &output };
        juce::Label* names[] = { &brightnessLabel, &noiseLabel, &inputLabel, &mixLabel, &outputLabel };
        const int width = knobs.getWidth() / 5;
        for (int i = 0; i < 5; ++i)
        {
            auto cell = knobs.removeFromLeft (width).reduced (8, 0);
            names[i]->setBounds (cell.removeFromBottom (18));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 180);
            sliders[i]->setBounds (cell.withSizeKeepingCentre (side, side));
        }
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
    juce::Label title, note, status, brightnessLabel, noiseLabel, inputLabel, mixLabel, outputLabel;
    juce::ComboBox preset;
    juce::Slider brightness, noise, input, mix, output;
    juce::TextButton load, midi, wav, match { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::shared_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> brightnessAttachment, noiseAttachment, inputAttachment, mixAttachment, outputAttachment;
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

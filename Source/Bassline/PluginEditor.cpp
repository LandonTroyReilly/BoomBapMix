#include "PluginProcessor.h"

#include "Common/Music.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapBasslineAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapBasslineAudioProcessorEditor (BoomBapBasslineAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (720, 780, 1400, 1200);
        setSize (720, 780);
        title.setText ("BOOM BAP BASSLINE", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::copper());
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        addAndMakeVisible (title);
        note.setText ("File analysis, six grooves, sine audition, Type 0 MIDI and a loop WAV. Not an MPC keygroup.",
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
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("bl.family")))
            family.addItemList (choice->choices, 1);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("bl.swing")))
            swing.addItemList (choice->choices, 1);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("bl.sound")))
            sound.addItemList (choice->choices, 1);
        addAndMakeVisible (family);
        addAndMakeVisible (swing);
        addAndMakeVisible (sound);
        familyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "bl.family", family);
        swingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "bl.swing", swing);
        soundAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "bl.sound", sound);
        bpm.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        bpm.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
        bpmLabel.setText ("BPM", juce::dontSendNotification);
        bpmLabel.setJustificationType (juce::Justification::centred);
        bpmLabel.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (bpmLabel);
        addAndMakeVisible (bpm);
        bpmAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "bl.bpm", bpm);
        const char* levelIds[] = { "bl.input", "bl.mix", "bl.output" };
        const char* levelNames[] = { "Input", "Mix", "Output" };
        juce::Slider* levelKnobs[] = { &input, &mix, &output };
        for (int i = 0; i < 3; ++i)
        {
            levelKnobs[i]->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            levelKnobs[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
            levelLabel[i].setText (levelNames[i], juce::dontSendNotification);
            levelLabel[i].setJustificationType (juce::Justification::centred);
            levelLabel[i].setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*levelKnobs[i]);
            addAndMakeVisible (levelLabel[i]);
            levelAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, levelIds[i], *levelKnobs[i]);
        }
        const char* lockIds[] = { "bl.lockKey", "bl.lockGroove", "bl.lockNotes", "bl.lockKick", "bl.lockSound", "bl.audition" };
        const char* lockText[] = { "Lock key", "Lock groove", "Lock notes", "Lock kick", "Lock sound", "Audition" };
        for (int i = 0; i < 6; ++i)
        {
            locks[i].setButtonText (lockText[i]);
            addAndMakeVisible (locks[i]);
            lockAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, lockIds[i], locks[i]);
        }
        analyse.setButtonText ("Analyse file");
        randomise.setButtonText ("Randomise");
        midi.setButtonText ("Export MIDI");
        wav.setButtonText ("Export WAV");
        analyse.onClick = [this] { pick (false); };
        randomise.onClick = [this] { processor.randomise(); };
        midi.onClick = [this] { pick (true); };
        wav.onClick = [this] { pickWav(); };
        addAndMakeVisible (analyse);
        addAndMakeVisible (randomise);
        addAndMakeVisible (midi);
        addAndMakeVisible (wav);
        match.setClickingTogglesState (true);
        match.setTooltip ("Keep the audition as loud as the dry signal. Input and Output still change the level.");
        addAndMakeVisible (match);
        matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "bl.levelMatch", match);
        startTimerHz (10);
    }

    ~BoomBapBasslineAudioProcessorEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { bbm::chassis::paintPlate (g, getLocalBounds()); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto titleRow = area.removeFromTop (28);
        match.setBounds (titleRow.removeFromRight (130).reduced (0, 2));
        title.setBounds (titleRow);
        note.setBounds (area.removeFromTop (36));
        preset.setBounds (area.removeFromTop (28).removeFromLeft (240));
        auto levels = area.removeFromTop (168);
        juce::Slider* levelKnobs[] = { &input, &mix, &output };
        const int levelWidth = levels.getWidth() / 3;
        for (int i = 0; i < 3; ++i)
        {
            auto cell = levels.removeFromLeft (levelWidth).reduced (10, 0);
            levelLabel[i].setBounds (cell.removeFromBottom (18));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 150);
            levelKnobs[i]->setBounds (cell.withSizeKeepingCentre (side, side));
        }
        status.setBounds (area.removeFromTop (48));
        family.setBounds (area.removeFromTop (28));
        swing.setBounds (area.removeFromTop (28));
        sound.setBounds (area.removeFromTop (28));
        bpm.setBounds (area.removeFromTop (110).removeFromLeft (110).removeFromTop (92));
        bpmLabel.setBounds (bpm.getX(), bpm.getBottom(), 110, 18);
        for (int i = 0; i < 6; ++i)
            locks[i].setBounds (area.removeFromTop (26));
        auto row = area.removeFromTop (32);
        analyse.setBounds (row.removeFromLeft (140));
        row.removeFromLeft (8);
        randomise.setBounds (row.removeFromLeft (140));
        row = area.removeFromTop (32);
        midi.setBounds (row.removeFromLeft (140));
        row.removeFromLeft (8);
        wav.setBounds (row.removeFromLeft (140));
    }

private:
    void timerCallback() override
    {
        status.setText ("Key " + juce::String (boom::pitchName (processor.detectedPitchClass()))
                            + "   root " + juce::String (processor.getRootMidi())
                            + "   " + juce::String (processor.getTuningCents(), 1) + " cents"
                            + "   notes " + juce::String (processor.noteCount()),
                        juce::dontSendNotification);
    }

    void pick (bool midiFile)
    {
        chooser = std::make_shared<juce::FileChooser> (midiFile ? "MIDI" : "Loop", juce::File(), midiFile ? "*.mid" : "*.wav;*.aif;*.aiff;*.flac");
        const int browserFlags = midiFile ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode;
        chooser->launchAsync (browserFlags | juce::FileBrowserComponent::canSelectFiles,
                               [this, midiFile] (const juce::FileChooser& dialog)
                               {
                                   const auto file = dialog.getResult();
                                   if (file == juce::File())
                                       return;
                                   if (midiFile)
                                       processor.exportMidi (file);
                                   else
                                       loadLoop (file);
                               });
    }

    void pickWav()
    {
        chooser = std::make_shared<juce::FileChooser> ("WAV", juce::File(), "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                               [this] (const juce::FileChooser& dialog)
                               {
                                   const auto file = dialog.getResult();
                                   if (file != juce::File())
                                       processor.exportWav (file, 48000.0);
                               });
    }

    void loadLoop (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr)
            return;
        const int n = (int) std::min<juce::int64> (reader->lengthInSamples, 48000 * 16);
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
        processor.analyseLoop (mono.data(), n, reader->sampleRate);
    }

    BoomBapBasslineAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, note, status, bpmLabel;
    juce::Label levelLabel[3];
    juce::ComboBox preset;
    juce::ComboBox family, swing, sound;
    juce::Slider bpm, input, mix, output;
    juce::ToggleButton locks[6];
    juce::TextButton analyse, randomise, midi, wav, match { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::shared_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> familyAttachment, swingAttachment, soundAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment[3];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lockAttachment[6];
};

juce::AudioProcessorEditor* BoomBapBasslineAudioProcessor::createEditor()
{
    return new BoomBapBasslineAudioProcessorEditor (*this);
}

bool BoomBapBasslineAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapBasslineAudioProcessor();
}

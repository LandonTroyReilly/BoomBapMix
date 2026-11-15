#include "PluginEditor.h"

#include "Parameters/ParameterIds.h"
#include "UI/Chassis.h"
#include "UI/Theme.h"

#include <cmath>

BoomBapScratchAudioProcessorEditor::BoomBapScratchAudioProcessorEditor (BoomBapScratchAudioProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        preset.addItem (processor.getProgramName (i), i + 1);
    preset.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
    preset.onChange = [this] { processor.setCurrentProgram (preset.getSelectedItemIndex()); };
    addAndMakeVisible (preset);
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (1080, 720, 1800, 1200);
    setSize (1280, 860);

    const char* tabNames[] = { "FIND", "SLICE & PITCH", "SCRATCH", "HOOK" };
    for (int i = 0; i < 4; ++i)
    {
        tabs[i].setButtonText (tabNames[i]);
        tabs[i].onClick = [this, i] { processor.subTab = i; showTab (i); };
        addAndMakeVisible (tabs[i]);
    }
    for (int i = 0; i < 8; ++i)
    {
        pads[i].setButtonText (juce::String (i + 1));
        pads[i].onClick = [this, i]
        {
            processor.setSelectedPad (i);
            auto view = processor.padView (i);
            cueSlider.setRange (0.0, std::max (1, view.length - 1), 1.0);
            cueSlider.setValue (view.cue, juce::dontSendNotification);
            labelBox.setText (view.label, juce::dontSendNotification);
        };
        addAndMakeVisible (pads[i]);
    }

    searchBox.setTextToShowWhenEmpty ("Search a word or phrase", bbm::theme::muted());
    searchBox.onTextChange = [this] { refreshHits(); };
    labelBox.setTextToShowWhenEmpty ("Type the word", bbm::theme::muted());
    addAndMakeVisible (searchBox);
    addAndMakeVisible (labelBox);
    addAndMakeVisible (hits);
    addAndMakeVisible (hookList);
    addAndMakeVisible (status);
    addAndMakeVisible (pitchLabel);
    addAndMakeVisible (hint);
    status.setColour (juce::Label::textColourId, bbm::theme::muted());
    pitchLabel.setColour (juce::Label::textColourId, bbm::theme::copper());
    hint.setColour (juce::Label::textColourId, bbm::theme::muted());
    hint.setText ("Labels are typed. Pitch is matched before the record moves, then the scratch bends it.", juce::dontSendNotification);

    folderButton.onClick = [this]
    {
        chooser = std::make_shared<juce::FileChooser> ("Vocal folder");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [this] (const juce::FileChooser& box)
                              {
                                  if (box.getResult().isDirectory())
                                      processor.startScan (box.getResult());
                              });
    };
    previewButton.onClick = [this]
    {
        const int id = hits.getSelectedId();
        if (id > 0)
            processor.previewRegion (hitRegions[(size_t) id - 1]);
    };
    sendButton.onClick = [this]
    {
        const int id = hits.getSelectedId();
        if (id > 0)
            processor.loadRegionToPad (processor.getSelectedPad(), hitRegions[(size_t) id - 1]);
    };
    wordsButton.onClick = [this]
    {
        int pad = processor.getSelectedPad();
        for (int region : hitRegions)
        {
            processor.loadRegionToPad (pad, region);
            if (++pad >= 8)
                break;
        }
    };
    labelBox.onReturnKey = [this]
    {
        const int id = hits.getSelectedId();
        if (id > 0)
        {
            processor.labelRegion (hitRegions[(size_t) id - 1], labelBox.getText());
            refreshHits();
        }
        processor.setPadLabel (processor.getSelectedPad(), labelBox.getText());
    };
    applyPitchButton.onClick = [this] { processor.applyPitch (processor.getSelectedPad()); };
    playButton.onClick = [this]
    {
        const int gesture = (int) std::lround (processor.apvts.getRawParameterValue (bbs::id::gesture)->load());
        processor.startVoice (processor.getSelectedPad(), gesture, 1.f, 1.f, 1.f, false);
    };
    factoryButton.onClick = [this] { processor.loadFactoryHook(); };
    clearButton.onClick = [this] { processor.clearHook(); };
    addButton.onClick = [this]
    {
        const int gesture = (int) std::lround (processor.apvts.getRawParameterValue (bbs::id::gesture)->load());
        processor.addHookEvent (processor.getSelectedPad(), gesture, beatSlider.getValue());
    };
    renderButton.onClick = [this]
    {
        chooser = std::make_shared<juce::FileChooser> ("Print hook", juce::File(), "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& box)
                              {
                                  auto file = box.getResult();
                                  if (file == juce::File())
                                      return;
                                  if (! file.hasFileExtension ("wav"))
                                      file = file.withFileExtension ("wav");
                                  processor.writeHookWav (file, 92.0);
                              });
    };
    recordButton.setClickingTogglesState (true);
    recordButton.onClick = [this]
    {
        if (recordButton.getToggleState())
            processor.recordArm = true;
        else
            processor.commitRecording();
    };
    cueSlider.setRange (0.0, 1.0, 1.0);
    cueSlider.onValueChange = [this] { processor.setCue (processor.getSelectedPad(), (int) cueSlider.getValue(), false); };
    beatSlider.setRange (0.0, 8.0, 0.25);
    beatSlider.setValue (0.0);
    for (auto* button : { &folderButton, &previewButton, &sendButton, &wordsButton, &applyPitchButton, &playButton,
                          &factoryButton, &clearButton, &addButton, &renderButton, &recordButton })
        addAndMakeVisible (button);
    addAndMakeVisible (cueSlider);
    addAndMakeVisible (beatSlider);
    addAndMakeVisible (beatLabel);
    beatLabel.setText ("Beat", juce::dontSendNotification);

    auto& tree = processor.apvts;
    auto fill = [&] (juce::ComboBox& box, const char* id)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (tree.getParameter (id)))
            box.addItemList (choice->choices, 1);
    };
    fill (gesture, bbs::id::gesture);
    fill (pitchMode, bbs::id::pitchMode);
    fill (bars, bbs::id::bars);
    gestureA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (tree, bbs::id::gesture, gesture);
    pitchA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (tree, bbs::id::pitchMode, pitchMode);
    barsA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (tree, bbs::id::bars, bars);
    hamsterA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (tree, bbs::id::hamster, hamster);
    travelA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::travel, travel);
    timeA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::timeScale, timeScale);
    rampA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::ramp, ramp);
    hzA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::targetHz, targetHz);
    manualA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::manual, manual);
    swingA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::swing, swing);
    trimA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::trim, trim);
    inputA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::input, input);
    mixA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (tree, bbs::id::mix, mix);
    match.setClickingTogglesState (true);
    match.setTooltip ("Keep the scratch as loud as the dry input. Input and Output still change the level.");
    addAndMakeVisible (match);
    matchA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (tree, bbs::id::levelMatch, match);
    inputLabel.setText ("Input", juce::dontSendNotification);
    mixLabel.setText ("Mix", juce::dontSendNotification);
    outputLabel.setText ("Output", juce::dontSendNotification);
    for (auto* label : { &inputLabel, &mixLabel, &outputLabel })
    {
        label->setJustificationType (juce::Justification::centred);
        label->setColour (juce::Label::textColourId, bbm::theme::muted());
        label->setFont (juce::Font (juce::FontOptions (11.f)));
        addAndMakeVisible (*label);
    }
    for (auto* slider : { &travel, &timeScale, &ramp, &targetHz, &manual, &swing, &trim, &input, &mix, &cueSlider, &beatSlider })
    {
        slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
        addAndMakeVisible (slider);
    }
    for (auto* box : { &gesture, &pitchMode, &bars })
        addAndMakeVisible (box);
    addAndMakeVisible (hamster);
    showTab (0);
    startTimerHz (15);
}

BoomBapScratchAudioProcessorEditor::~BoomBapScratchAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

bool BoomBapScratchAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray&) { return true; }

void BoomBapScratchAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    for (const auto& path : files)
    {
        juce::File file (path);
        if (file.isDirectory())
            processor.startScan (file);
        else
        {
            processor.startScan (file.getParentDirectory());
            break;
        }
    }
}

void BoomBapScratchAudioProcessorEditor::showTab (int tab)
{
    shown = tab;
    const bool find = tab == 0;
    const bool slice = tab == 1;
    const bool scratch = tab == 2;
    const bool hook = tab == 3;
    juce::Component* findItems[] = { &searchBox, &labelBox, &hits, &folderButton, &previewButton, &sendButton, &wordsButton };
    juce::Component* sliceItems[] = { &pitchMode, &targetHz, &manual, &applyPitchButton, &cueSlider, &pitchLabel };
    juce::Component* scratchItems[] = { &gesture, &travel, &timeScale, &ramp, &hamster, &playButton };
    juce::Component* hookItems[] = { &bars, &swing, &hookList, &beatSlider, &beatLabel, &addButton, &factoryButton, &clearButton, &renderButton, &recordButton };
    for (auto* item : findItems)
        item->setVisible (find);
    for (auto* item : sliceItems)
        item->setVisible (slice);
    for (auto* item : scratchItems)
        item->setVisible (scratch);
    for (auto* item : hookItems)
        item->setVisible (hook);
    hint.setVisible (find || slice);
    resized();
}

void BoomBapScratchAudioProcessorEditor::refreshHits()
{
    hitRegions = processor.searchRegions (searchBox.getText());
    if (searchBox.getText().isEmpty())
    {
        hitRegions.clear();
        const int count = std::min (processor.regionCount(), 64);
        for (int i = 0; i < count; ++i)
            hitRegions.push_back (i);
    }
    hits.clear (juce::dontSendNotification);
    int id = 1;
    for (int region : hitRegions)
        hits.addItem (processor.regionLabel (region), id++);
    if (hits.getNumItems() > 0)
        hits.setSelectedId (1, juce::dontSendNotification);
}

void BoomBapScratchAudioProcessorEditor::paint (juce::Graphics& g)
{
    bbm::chassis::paintPlate (g, getLocalBounds());
    g.setColour (bbm::theme::panel().withAlpha (0.88f));
    g.fillRect (0, 0, getWidth(), 168);
    g.setColour (bbm::theme::text());
    g.setFont (juce::Font (juce::FontOptions (26.f)));
    g.drawText ("BOOM BAP SCRATCH", 20, 8, 420, 30, juce::Justification::left);
    g.setColour (bbm::theme::copper());
    g.setFont (juce::Font (juce::FontOptions (12.f)));
    g.drawText ("RECORD MOVEMENT  +  CROSSFADER", 22, 38, 360, 16, juce::Justification::left);

    if (shown == 1 || shown == 2)
    {
        auto area = getLocalBounds().reduced (24, 0).withTrimmedTop (274).withHeight (180);
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (area.toFloat(), 8.f);
        auto view = processor.padView (processor.getSelectedPad());
        if (! view.wave.empty())
        {
            juce::Path path;
            const float mid = (float) area.getCentreY();
            for (int i = 0; i < (int) view.wave.size(); ++i)
            {
                const float x = (float) area.getX() + 8.f + (float) i / (float) view.wave.size() * (float) (area.getWidth() - 16);
                const float y = mid - view.wave[(size_t) i] * (float) area.getHeight() * 0.4f;
                if (i == 0)
                    path.startNewSubPath (x, y);
                else
                    path.lineTo (x, y);
            }
            g.setColour (bbm::theme::copper());
            g.strokePath (path, juce::PathStrokeType (1.4f));
        }
    }
    if (shown == 2)
    {
        auto lanes = getLocalBounds().reduced (24, 0).withTrimmedTop (466).withHeight (150);
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (lanes.toFloat(), 8.f);
        bbs::GestureSpec spec;
        spec.type = (bbs::Gesture) std::clamp ((int) std::lround (processor.apvts.getRawParameterValue (bbs::id::gesture)->load()), 0, 4);
        spec.travelSamples = 1.0;
        spec.durationSamples = 200.0;
        juce::Path record, fader;
        for (int i = 0; i < 200; ++i)
        {
            const auto eval = bbs::evaluate (spec, (double) i);
            const float x = (float) lanes.getX() + 12.f + (float) i / 199.f * (float) (lanes.getWidth() - 24);
            const float yPos = (float) lanes.getY() + 20.f + (1.f - (float) eval.position) * 50.f;
            const float yFader = (float) lanes.getBottom() - 20.f - eval.fader * 40.f;
            if (i == 0)
            {
                record.startNewSubPath (x, yPos);
                fader.startNewSubPath (x, yFader);
            }
            else
            {
                record.lineTo (x, yPos);
                fader.lineTo (x, yFader);
            }
        }
        g.setColour (bbm::theme::copper());
        g.strokePath (record, juce::PathStrokeType (1.6f));
        g.setColour (bbm::theme::meter());
        g.strokePath (fader, juce::PathStrokeType (1.6f));
    }
    bbm::chassis::paintScrews (g, getLocalBounds().toFloat());
}

void BoomBapScratchAudioProcessorEditor::layout()
{
    auto header = getLocalBounds().removeFromTop (168);
    preset.setBounds (header.removeFromLeft (220).reduced (16, 64));
    match.setBounds (header.removeFromLeft (140).reduced (12, 64));
    auto levels = header.removeFromRight (520).reduced (8, 8);
    const int levelWidth = std::max (1, levels.getWidth() / 3);
    auto placeLevel = [&] (juce::Slider& slider, juce::Label& label)
    {
        auto cell = levels.removeFromLeft (levelWidth);
        label.setBounds (cell.removeFromBottom (16));
        const int side = juce::jmin (cell.getWidth() - 8, cell.getHeight(), 140);
        slider.setBounds (cell.withSizeKeepingCentre (side, side));
    };
    placeLevel (input, inputLabel);
    placeLevel (mix, mixLabel);
    placeLevel (trim, outputLabel);
    auto tabRow = getLocalBounds().withTrimmedTop (176).withHeight (32).reduced (16, 0);
    for (auto& tab : tabs)
        tab.setBounds (tabRow.removeFromLeft (160).reduced (4, 2));
    auto padRow = getLocalBounds().withTrimmedTop (214).withHeight (36).reduced (16, 0);
    for (auto& pad : pads)
        pad.setBounds (padRow.removeFromLeft (54).reduced (3, 2));

    auto content = getLocalBounds().withTrimmedTop (shown == 0 ? 266 : 466).reduced (20, 8);
    if (shown == 0)
    {
        searchBox.setBounds (content.removeFromTop (32).removeFromLeft (360));
        labelBox.setBounds (content.removeFromTop (32).removeFromLeft (360));
        hits.setBounds (content.removeFromTop (180).removeFromLeft (520));
        auto row = content.removeFromTop (36);
        folderButton.setBounds (row.removeFromLeft (140).reduced (2));
        previewButton.setBounds (row.removeFromLeft (110).reduced (2));
        sendButton.setBounds (row.removeFromLeft (130).reduced (2));
        wordsButton.setBounds (row.removeFromLeft (140).reduced (2));
        hint.setBounds (content.removeFromTop (24));
        status.setBounds (content.removeFromTop (24));
    }
    else if (shown == 1)
    {
        auto row = content.removeFromTop (120);
        pitchMode.setBounds (row.removeFromLeft (160).reduced (6, 36));
        targetHz.setBounds (row.removeFromLeft (100));
        manual.setBounds (row.removeFromLeft (100));
        cueSlider.setBounds (row.removeFromLeft (100));
        applyPitchButton.setBounds (row.removeFromLeft (140).reduced (8, 40));
        pitchLabel.setBounds (content.removeFromTop (24));
        hint.setBounds (content.removeFromTop (24));
    }
    else if (shown == 2)
    {
        auto row = content.removeFromTop (130);
        gesture.setBounds (row.removeFromLeft (160).reduced (6, 40));
        travel.setBounds (row.removeFromLeft (100));
        timeScale.setBounds (row.removeFromLeft (100));
        ramp.setBounds (row.removeFromLeft (100));
        hamster.setBounds (row.removeFromLeft (120).reduced (6, 40));
        playButton.setBounds (row.removeFromLeft (120).reduced (8, 40));
    }
    else
    {
        auto row = content.removeFromTop (130);
        bars.setBounds (row.removeFromLeft (120).reduced (6, 40));
        swing.setBounds (row.removeFromLeft (100));
        beatSlider.setBounds (row.removeFromLeft (100));
        addButton.setBounds (row.removeFromLeft (120).reduced (6, 40));
        factoryButton.setBounds (row.removeFromLeft (130).reduced (6, 40));
        clearButton.setBounds (row.removeFromLeft (120).reduced (6, 40));
        renderButton.setBounds (row.removeFromLeft (120).reduced (6, 40));
        recordButton.setBounds (row.removeFromLeft (140).reduced (6, 40));
        hookList.setBounds (content.removeFromTop (180).removeFromLeft (520));
        status.setBounds (content.removeFromTop (24));
    }
}

void BoomBapScratchAudioProcessorEditor::resized() { layout(); }

void BoomBapScratchAudioProcessorEditor::timerCallback()
{
    if (processor.subTab.load() != shown)
        showTab (processor.subTab.load());
    for (int i = 0; i < 4; ++i)
        tabs[i].setToggleState (i == shown, juce::dontSendNotification);
    for (int i = 0; i < 8; ++i)
    {
        const auto view = processor.padView (i);
        pads[i].setToggleState (i == processor.getSelectedPad(), juce::dontSendNotification);
        pads[i].setButtonText (view.label.isNotEmpty() ? juce::String (i + 1) + " " + view.label.substring (0, 6) : juce::String (i + 1));
    }
    status.setText (processor.scanBusy() ? "Scanning..." : processor.scanStatus(), juce::dontSendNotification);
    const auto view = processor.padView (processor.getSelectedPad());
    pitchLabel.setText (view.detectedHz > 0.f ? ("Detected " + juce::String (view.detectedHz, 1) + " Hz" + (view.pitchOk ? "  matched" : "  original"))
                                               : "No reliable pitch. Use Manual.",
                        juce::dontSendNotification);
    if (shown == 0 && hits.getNumItems() == 0 && processor.regionCount() > 0 && searchBox.getText().isEmpty())
        refreshHits();
    hookList.clear (juce::dontSendNotification);
    for (int i = 0; i < processor.hookEventCount(); ++i)
        hookList.addItem (processor.hookEventText (i), i + 1);
    if (hookList.getNumItems() > 0 && hookList.getSelectedId() == 0)
        hookList.setSelectedId (hookList.getNumItems(), juce::dontSendNotification);
    recordButton.setToggleState (processor.recordArm.load(), juce::dontSendNotification);
    repaint();
}

juce::AudioProcessorEditor* BoomBapScratchAudioProcessor::createEditor()
{
    return new BoomBapScratchAudioProcessorEditor (*this);
}

bool BoomBapScratchAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapScratchAudioProcessor();
}

#include "PluginEditor.h"

#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "UI/Theme.h"

#include <cmath>

namespace
{
juce::String dbText (float peak)
{
    if (peak < 1.0e-6f)
        return "-inf";
    return juce::String (20.0 * std::log10 ((double) peak), 1);
}

const char* knobNames[6] = { "Drive", "Mix", "Trim", "Context", "Hz", "Top" };

const char* knobIds (int slot, int knob)
{
    switch (knob)
    {
        case 0: return bbh::driveId[slot];
        case 1: return bbh::mixId[slot];
        case 2: return bbh::trimId[slot];
        case 3: return bbh::contextId[slot];
        case 4: return bbh::hzId[slot];
        default: return bbh::topId[slot];
    }
}
}

void HarmonicRowHandle::mouseDrag (const juce::MouseEvent& event)
{
    if (sent)
        return;
    const int dy = event.getDistanceFromDragStartY();
    if (std::abs (dy) < 24)
        return;
    sent = true;
    if (onStep)
        onStep (dy > 0 ? 1 : -1);
}

void HarmonicRowHandle::mouseUp (const juce::MouseEvent&)
{
    sent = false;
}

void HarmonicRowHandle::paint (juce::Graphics& g)
{
    g.setColour (bbm::theme::copper());
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 3.f);
    g.setColour (bbm::theme::background());
    g.setFont (juce::Font (juce::FontOptions (13.f)));
    g.drawFittedText (juce::String (playOrder), getLocalBounds(), juce::Justification::centred, 1);
}

BoomBapHarmonicsAudioProcessorEditor::BoomBapHarmonicsAudioProcessorEditor (BoomBapHarmonicsAudioProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (1100, 760, 1800, 1200);
    setSize (1280, 900);

    title.setText ("BOOM BAP HARMONICS", juce::dontSendNotification);
    title.setColour (juce::Label::textColourId, bbm::theme::copper());
    title.setFont (juce::Font (juce::FontOptions (18.f)));
    addAndMakeVisible (title);

    note.setText ("Synthetic stages. Not measured hardware. -18 dBFS RMS is the provisional +4 dBu scale. "
                  "Harmonic names match one sine; loops also intermodulate. Compare trim stays out of the preset until you commit it.",
                  juce::dontSendNotification);
    note.setColour (juce::Label::textColourId, bbm::theme::muted());
    note.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (note);

    const char* tabNames[4] = { "INPUT", "RACK", "PRESETS", "ANALYSE" };
    for (int i = 0; i < 4; ++i)
    {
        tabs[i].setButtonText (tabNames[i]);
        tabs[i].onClick = [this, i] { showTab (i); resized(); };
        addAndMakeVisible (tabs[i]);
    }

    abButton.onClick = [this] { processor.toggleAB(); };
    addAndMakeVisible (abButton);
    addAndMakeVisible (presetBox);

    auto attachSlider = [this] (juce::Slider& slider, juce::Label& label, const char* id, const juce::String& name)
    {
        label.setText (name, juce::dontSendNotification);
        label.setColour (juce::Label::textColourId, bbm::theme::muted());
        label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (label);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 16);
        addAndMakeVisible (slider);
        sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, slider));
    };

    attachSlider (inSlider, inLabel, bbh::inGain, "Input");
    attachSlider (outSlider, outLabel, bbh::outGain, "Output");
    qualityLabel.setText ("Quality", juce::dontSendNotification);
    qualityLabel.setColour (juce::Label::textColourId, bbm::theme::muted());
    addAndMakeVisible (qualityLabel);
    addAndMakeVisible (qualityBox);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbh::quality, qualityBox));

    calibrate.setText ("Quality Off reports no latency, so an empty rack is an exact copy. Eco, Studio, and Render are 2x, 4x, and 8x. "
                       "The dry path uses that same latency, which is why Mix at 0% can null. Nickel and steel are two knees on one synthetic flux model, not catalogue cores.",
                       juce::dontSendNotification);
    calibrate.setColour (juce::Label::textColourId, bbm::theme::text());
    calibrate.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (calibrate);

    for (int slot = 0; slot < 6; ++slot)
    {
        slotId[slot].setText ("S" + juce::String (slot + 1), juce::dontSendNotification);
        slotId[slot].setColour (juce::Label::textColourId, bbm::theme::text());
        slotId[slot].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (slotId[slot]);

        addAndMakeVisible (handles[slot]);
        handles[slot].setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        handles[slot].onStep = [this, slot] (int direction)
        {
            int positions[6];
            processor.copyOrder (positions);
            int row = 0;
            for (int i = 0; i < 6; ++i)
                if (positions[i] == slot)
                    row = i;
            processor.moveSlot (row, direction);
            resized();
        };

        up[slot].setButtonText ("Up");
        down[slot].setButtonText ("Dn");
        up[slot].onClick = [this, slot]
        {
            int positions[6];
            processor.copyOrder (positions);
            int row = 0;
            for (int i = 0; i < 6; ++i)
                if (positions[i] == slot)
                    row = i;
            processor.moveSlot (row, -1);
            resized();
        };
        down[slot].onClick = [this, slot]
        {
            int positions[6];
            processor.copyOrder (positions);
            int row = 0;
            for (int i = 0; i < 6; ++i)
                if (positions[i] == slot)
                    row = i;
            processor.moveSlot (row, 1);
            resized();
        };
        addAndMakeVisible (up[slot]);
        addAndMakeVisible (down[slot]);

        addAndMakeVisible (typeBox[slot]);
        addAndMakeVisible (variantBox[slot]);
        addAndMakeVisible (bassBox[slot]);
        addAndMakeVisible (focusBox[slot]);
        addAndMakeVisible (stereoBox[slot]);
        bypass[slot].setClickingTogglesState (true);
        bypass[slot].setButtonText ("Bypass");
        addAndMakeVisible (bypass[slot]);
        contextCaption[slot].setColour (juce::Label::textColourId, bbm::theme::copper());
        addAndMakeVisible (contextCaption[slot]);

        comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbh::typeId[slot], typeBox[slot]));
        comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbh::bassId[slot], bassBox[slot]));
        comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbh::focusId[slot], focusBox[slot]));
        comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbh::stereoId[slot], stereoBox[slot]));
        buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, bbh::bypassId[slot], bypass[slot]));

        variantBox[slot].onChange = [this, slot]
        {
            if (syncing)
                return;
            const int index = variantBox[slot].getSelectedId() - 1;
            if (index < 0)
                return;
            if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (bbh::variantId[slot])))
                parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) index));
        };

        for (int k = 0; k < 6; ++k)
        {
            knobLabel[slot][k].setText (knobNames[k], juce::dontSendNotification);
            knobLabel[slot][k].setColour (juce::Label::textColourId, bbm::theme::muted());
            knobLabel[slot][k].setJustificationType (juce::Justification::centred);
            addAndMakeVisible (knobLabel[slot][k]);
            knob[slot][k].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            knob[slot][k].setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 14);
            addAndMakeVisible (knob[slot][k]);
            sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, knobIds (slot, k), knob[slot][k]));
        }
    }

    const auto& presets = bbh::harmonicsPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        presetBox.addItem (presets[(size_t) i].name, i + 1);
        auto button = std::make_unique<juce::TextButton> (presets[(size_t) i].name);
        button->onClick = [this, i] { processor.applyPreset (i); refreshPresetInfo(); };
        addAndMakeVisible (*button);
        presetButtons.push_back (std::move (button));
    }
    presetBox.onChange = [this]
    {
        if (syncing)
            return;
        const int id = presetBox.getSelectedId();
        if (id > 0)
            processor.applyPreset (id - 1);
    };
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);

    presetInfo.setColour (juce::Label::textColourId, bbm::theme::text());
    presetInfo.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (presetInfo);

    analyse.setColour (juce::Label::textColourId, bbm::theme::text());
    analyse.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (analyse);
    captureButton.onClick = [this] { processor.captureCompare(); };
    commitButton.onClick = [this] { processor.commitCompare(); };
    addAndMakeVisible (captureButton);
    addAndMakeVisible (commitButton);

    showTab (1);
    refreshVariants();
    refreshPresetInfo();
    resized();
    startTimerHz (15);
}

BoomBapHarmonicsAudioProcessorEditor::~BoomBapHarmonicsAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BoomBapHarmonicsAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bbm::theme::background());
}

void BoomBapHarmonicsAudioProcessorEditor::showTab (int next)
{
    tab = std::clamp (next, 0, 3);
    processor.subTab = tab;
    const bool input = tab == 0;
    const bool rack = tab == 1;
    const bool presets = tab == 2;
    const bool analysis = tab == 3;

    inSlider.setVisible (input);
    outSlider.setVisible (input);
    inLabel.setVisible (input);
    outLabel.setVisible (input);
    qualityBox.setVisible (input);
    qualityLabel.setVisible (input);
    calibrate.setVisible (input);

    for (int slot = 0; slot < 6; ++slot)
    {
        const juce::Component* widgets[] = {
            &slotId[slot], &handles[slot], &up[slot], &down[slot], &typeBox[slot], &variantBox[slot],
            &bassBox[slot], &focusBox[slot], &stereoBox[slot], &bypass[slot], &contextCaption[slot]
        };
        for (const auto* widget : widgets)
            const_cast<juce::Component*> (widget)->setVisible (rack);
        for (int k = 0; k < 6; ++k)
        {
            knob[slot][k].setVisible (rack);
            knobLabel[slot][k].setVisible (rack);
        }
    }

    for (auto& button : presetButtons)
        button->setVisible (presets);
    presetInfo.setVisible (presets);
    analyse.setVisible (analysis);
    captureButton.setVisible (analysis);
    commitButton.setVisible (analysis);
}

void BoomBapHarmonicsAudioProcessorEditor::refreshVariants()
{
    for (int slot = 0; slot < 6; ++slot)
    {
        const int type = (int) std::lround (processor.raw (bbh::typeId[slot]));
        const int count = bbh::variantCount (type);
        if (shownType[slot] != type)
        {
            syncing = true;
            variantBox[slot].clear (juce::dontSendNotification);
            for (int variant = 0; variant < count; ++variant)
                variantBox[slot].addItem (bbh::variantName (type, variant), variant + 1);
            shownType[slot] = type;
            syncing = false;
        }

        int current = (int) std::lround (processor.raw (bbh::variantId[slot]));
        if (current >= count)
        {
            current = count - 1;
            if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (bbh::variantId[slot])))
                parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) current));
        }
        if (! variantBox[slot].isPopupActive() && variantBox[slot].getSelectedId() != current + 1)
        {
            syncing = true;
            variantBox[slot].setSelectedId (current + 1, juce::dontSendNotification);
            syncing = false;
        }
        contextCaption[slot].setText (bbh::contextName (type), juce::dontSendNotification);
    }
}

void BoomBapHarmonicsAudioProcessorEditor::refreshPresetInfo()
{
    const auto& presets = bbh::harmonicsPresets();
    const int index = std::clamp (processor.getCurrentProgram(), 0, (int) presets.size() - 1);
    presetInfo.setText (presets[(size_t) index].description, juce::dontSendNotification);
    if (! presetBox.isPopupActive() && presetBox.getSelectedId() != index + 1)
    {
        syncing = true;
        presetBox.setSelectedId (index + 1, juce::dontSendNotification);
        syncing = false;
    }
}

void BoomBapHarmonicsAudioProcessorEditor::timerCallback()
{
    refreshVariants();
    refreshPresetInfo();

    int positions[6];
    processor.copyOrder (positions);
    for (int row = 0; row < 6; ++row)
        handles[positions[row]].playOrder = row + 1;
    for (auto& handle : handles)
        handle.repaint();

    juce::String text;
    text << "Latency  " << processor.getLatencySamples() << " samples\n";
    text << "Input peak  " << dbText (processor.meters.inPeak.load()) << " dB    Output peak  "
         << dbText (processor.meters.outPeak.load()) << " dB\n";
    text << "Compare trim  " << juce::String (processor.compareTrim.load(), 1)
         << " dB. Capture matches the heard output to the input. Commit writes it into Output.\n";
    if (processor.loadWarning.load() != 0)
        text << "A stage type in this state is not in this version. That slot is bypassed.\n";
    for (int row = 0; row < 6; ++row)
    {
        const int slot = positions[row];
        text << row + 1 << "  S" << slot + 1
             << "  in " << dbText (processor.meters.slotIn[slot].load())
             << "  out " << dbText (processor.meters.slotOut[slot].load())
             << "  even " << juce::String (processor.meters.slotEven[slot].load(), 2) << "\n";
    }
    text << "The even figure is a rough positive/negative balance, not an IMD analyser.";
    analyse.setText (text, juce::dontSendNotification);
}

void BoomBapHarmonicsAudioProcessorEditor::layoutRack (juce::Rectangle<int> area)
{
    int positions[6];
    processor.copyOrder (positions);
    const int rowHeight = std::max (108, area.getHeight() / 6);
    for (int row = 0; row < 6; ++row)
    {
        const int slot = positions[row];
        auto rowArea = area.removeFromTop (rowHeight).reduced (0, 4);
        handles[slot].playOrder = row + 1;
        handles[slot].setBounds (rowArea.removeFromLeft (28).removeFromTop (28).reduced (1));
        auto nudge = rowArea.removeFromLeft (40);
        up[slot].setBounds (nudge.removeFromTop (24).reduced (1));
        down[slot].setBounds (nudge.removeFromTop (24).reduced (1));
        slotId[slot].setBounds (rowArea.removeFromLeft (36).removeFromTop (24));

        auto controls = rowArea.removeFromLeft (std::min (560, rowArea.getWidth() / 2));
        auto topLine = controls.removeFromTop (26);
        typeBox[slot].setBounds (topLine.removeFromLeft (130).reduced (1, 0));
        variantBox[slot].setBounds (topLine.removeFromLeft (130).reduced (1, 0));
        bypass[slot].setBounds (topLine.removeFromLeft (78).reduced (1, 0));
        contextCaption[slot].setBounds (topLine.reduced (1, 0));
        auto midLine = controls.removeFromTop (26);
        bassBox[slot].setBounds (midLine.removeFromLeft (130).reduced (1, 0));
        focusBox[slot].setBounds (midLine.removeFromLeft (110).reduced (1, 0));
        stereoBox[slot].setBounds (midLine.removeFromLeft (120).reduced (1, 0));

        const int knobWidth = std::max (70, rowArea.getWidth() / 6);
        for (int k = 0; k < 6; ++k)
        {
            auto column = rowArea.removeFromLeft (knobWidth).reduced (2, 0);
            knobLabel[slot][k].setBounds (column.removeFromTop (16));
            knob[slot][k].setBounds (column);
        }
    }
}

void BoomBapHarmonicsAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto header = area.removeFromTop (32);
    title.setBounds (header.removeFromLeft (280));
    abButton.setBounds (header.removeFromRight (64).reduced (2));
    presetBox.setBounds (header.removeFromRight (220).reduced (2));

    auto tabRow = area.removeFromTop (30);
    for (auto& button : tabs)
        button.setBounds (tabRow.removeFromLeft (110).reduced (2));

    note.setBounds (area.removeFromBottom (42));
    auto content = area.reduced (0, 6);

    if (tab == 0)
    {
        auto knobs = content.removeFromTop (180);
        auto input = knobs.removeFromLeft (160);
        inLabel.setBounds (input.removeFromTop (18));
        inSlider.setBounds (input);
        auto output = knobs.removeFromLeft (160);
        outLabel.setBounds (output.removeFromTop (18));
        outSlider.setBounds (output);
        auto quality = knobs.removeFromLeft (220);
        qualityLabel.setBounds (quality.removeFromTop (18));
        qualityBox.setBounds (quality.removeFromTop (28).reduced (4, 0));
        calibrate.setBounds (content.removeFromTop (120));
    }
    else if (tab == 1)
        layoutRack (content);
    else if (tab == 2)
    {
        presetInfo.setBounds (content.removeFromTop (64));
        const int columns = 2;
        const int rows = ((int) presetButtons.size() + 1) / columns;
        const int height = std::max (28, std::min (36, content.getHeight() / std::max (1, rows)));
        auto left = content.removeFromLeft (content.getWidth() / 2);
        for (int i = 0; i < (int) presetButtons.size(); ++i)
        {
            auto& column = (i < rows) ? left : content;
            presetButtons[(size_t) i]->setBounds (column.removeFromTop (height).reduced (4, 2));
        }
    }
    else
    {
        auto buttons = content.removeFromTop (34);
        captureButton.setBounds (buttons.removeFromLeft (180).reduced (2));
        commitButton.setBounds (buttons.removeFromLeft (140).reduced (2));
        analyse.setBounds (content);
    }
}

juce::AudioProcessorEditor* BoomBapHarmonicsAudioProcessor::createEditor()
{
    return new BoomBapHarmonicsAudioProcessorEditor (*this);
}

bool BoomBapHarmonicsAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapHarmonicsAudioProcessor();
}

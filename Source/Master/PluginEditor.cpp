#include "PluginEditor.h"

#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "UI/Theme.h"

#include <algorithm>
#include <cmath>

namespace
{
struct Page
{
    const char* name;
    std::vector<const char*> ids;
};

const std::vector<Page>& pages()
{
    using namespace bbm::master;
    static const std::vector<Page> all = {
        { "INPUT", { inTrim, inDc, inHpfOn, inHpfHz, in1On, in1Hz, in1Db, in1Q, in2On, in2Hz, in2Db, in2Q, in3On, in3Hz, in3Db, in3Q, in4On, in4Hz, in4Db, in4Q } },
        { "COLOUR", { sampOn, sampVoice, sampMix, sampLevel, conOn, conVoice, conDrive, conHead, conTrim, conBlend, tapeOn, tapeSpeed, tapeDrive, tapeTrim, tapeBlend, tapeHiss, tapeWow } },
        { "EQ", { toneOn, lowOn, lowHz, lowDb, lowAssign, highOn, highHz, highDb, highAssign, bell1On, bell1Hz, bell1Db, bell1Q, bell1Assign, bell2On, bell2Hz, bell2Db, bell2Q, bell2Assign, boostDb, attenDb, tiltDb } },
        { "DYNAMICS", { glueOn, gluePos, glueMode, glueThr, glueRatio, glueKnee, glueAtk, glueRel, glueHpf, glueMake, glueMix, glueCap, dynOn, dyn1On, dyn1Hz, dyn1Range, dyn1Thr, dyn2On, dyn2Hz, dyn2Range, dyn2Thr, deessOn, deessHz, deessRange, mbOn, mbLowHz, mbHighHz, mbSolo, mbLOn, mbLThr, mbLRatio, mbLAtk, mbLRel, mbLCap, mbMOn, mbMThr, mbMRatio, mbMAtk, mbMRel, mbMCap, mbHOn, mbHThr, mbHRatio, mbHAtk, mbHRel, mbHCap } },
        { "STEREO", { stOn, stMid, stSide, stBal, stHpfOn, stHpfHz, stHpfBlend } },
        { "FINISH", { clipOn, clipThr, clipHard, clipComp, finishTrim, limOn, limMode, limLook, limRel, limCeil, limDrive, guardOn, guardCeil } },
        { "OUTPUT", { dither, os } }
    };
    return all;
}

juce::String textOf (juce::RangedAudioParameter* param)
{
    return param == nullptr ? juce::String() : param->getCurrentValueAsText();
}
}

BoomBapMasterAudioProcessorEditor::BoomBapMasterAudioProcessorEditor (BoomBapMasterAudioProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (1100, 760, 1800, 1200);
    setSize (1360, 980);

    presets.onChange = [this]
    {
        const int id = presets.getSelectedId();
        if (id > 0)
            processor.applyPreset (id - 1);
    };
    addAndMakeVisible (presets);
    abButton.onClick = [this] { processor.toggleAB(); };
    addAndMakeVisible (abButton);
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, bbm::master::bypass, bypassButton);
    addAndMakeVisible (latencyLabel);
    addAndMakeVisible (noteLabel);
    latencyLabel.setColour (juce::Label::textColourId, bbm::theme::muted());
    noteLabel.setColour (juce::Label::textColourId, bbm::theme::copper());
    rebuild();
    startTimerHz (30);
}

BoomBapMasterAudioProcessorEditor::~BoomBapMasterAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BoomBapMasterAudioProcessorEditor::rebuild()
{
    knobs.clear();
    labels.clear();
    values.clear();
    boxes.clear();
    toggles.clear();
    sliderAttachments.clear();
    comboAttachments.clear();
    buttonAttachments.clear();
    tabs.clear();

    const auto& list = pages();
    shown = std::clamp (processor.subTab.load(), 0, (int) list.size() - 1);
    processor.subTab = shown;

    presets.clear (juce::dontSendNotification);
    int index = 1;
    for (const auto& preset : bbm::master::masterPresets())
        presets.addItem (preset.name, index++);
    if (presets.getNumItems() > 0 && presets.getSelectedId() == 0)
        presets.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);

    for (int i = 0; i < (int) list.size(); ++i)
    {
        auto button = std::make_unique<juce::TextButton> (list[(size_t) i].name);
        button->onClick = [this, i]
        {
            processor.subTab = i;
            rebuild();
            resized();
        };
        addAndMakeVisible (*button);
        tabs.push_back (std::move (button));
    }

    for (const char* id : list[(size_t) shown].ids)
    {
        auto* param = processor.apvts.getParameter (id);
        if (param == nullptr)
            continue;
        const auto name = param->getName (28);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList (choice->choices, 1);
            addAndMakeVisible (*box);
            comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id, *box));
            auto label = std::make_unique<juce::Label>();
            label->setText (name, juce::dontSendNotification);
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*label);
            labels.push_back (std::move (label));
            boxes.push_back (std::move (box));
            knobs.push_back (nullptr);
            values.push_back (nullptr);
            toggles.push_back (nullptr);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
        {
            auto button = std::make_unique<juce::TextButton> (name);
            button->setClickingTogglesState (true);
            addAndMakeVisible (*button);
            buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id, *button));
            toggles.push_back (std::move (button));
            knobs.push_back (nullptr);
            labels.push_back (nullptr);
            values.push_back (nullptr);
            boxes.push_back (nullptr);
        }
        else
        {
            auto slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
            slider->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            addAndMakeVisible (*slider);
            sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, *slider));
            auto label = std::make_unique<juce::Label>();
            label->setText (name, juce::dontSendNotification);
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::text());
            auto value = std::make_unique<juce::Label>();
            value->setJustificationType (juce::Justification::centred);
            value->setColour (juce::Label::textColourId, bbm::theme::copper());
            value->setText (textOf (dynamic_cast<juce::RangedAudioParameter*> (param)), juce::dontSendNotification);
            auto* valuePtr = value.get();
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param);
            slider->onValueChange = [valuePtr, ranged]
            {
                if (valuePtr != nullptr)
                    valuePtr->setText (textOf (ranged), juce::dontSendNotification);
            };
            addAndMakeVisible (*label);
            addAndMakeVisible (*value);
            knobs.push_back (std::move (slider));
            labels.push_back (std::move (label));
            values.push_back (std::move (value));
            boxes.push_back (nullptr);
            toggles.push_back (nullptr);
        }
    }
}

void BoomBapMasterAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bbm::theme::background());
    g.setColour (bbm::theme::panel());
    g.fillRect (0, 0, getWidth(), 64);
    g.setColour (bbm::theme::text());
    g.setFont (juce::Font (juce::FontOptions (26.f)));
    g.drawText ("BOOM BAP MASTER", 20, 8, 420, 30, juce::Justification::left);
    g.setColour (bbm::theme::copper());
    g.setFont (juce::Font (juce::FontOptions (12.f)));
    g.drawText ("STEREO MASTER BUS", 22, 38, 280, 16, juce::Justification::left);

    using namespace bbm::master;
    const auto on = [this] (const char* id) { return processor.value (id) > 0.5f; };
    const bool inputOn = std::abs (processor.value (inTrim)) > 0.05f || on (inDc) || on (inHpfOn)
                      || on (in1On) || on (in2On) || on (in3On) || on (in4On);
    const bool mixBus = std::lround (processor.value (gluePos)) == 1;
    struct Cell { const char* name; bool enabled; juce::String reading; };
    const Cell glue { "GLUE", on (glueOn), juce::String (processor.meters.glueGr.load(), 1) + " dB" };
    std::vector<Cell> cells = {
        { "IN", inputOn, juce::String (processor.meters.inPeak.load(), 2) },
        { "SAMP", on (sampOn), "PRINT" },
        { "DESK", on (conOn), "COLOUR" },
        { "TAPE", on (tapeOn), "PRINT" },
        { "EQ", on (toneOn), "TONE" },
        { "DYN", on (dynOn) || on (deessOn), juce::String (processor.meters.dynGr.load(), 1) + " dB" },
        { "BAND", on (mbOn), juce::String (processor.meters.mbGr.load(), 1) + " dB" },
        { "IMAGE", on (stOn), juce::String (processor.meters.correlation.load(), 2) },
        { "CLIP", on (clipOn), juce::String (processor.meters.clipGr.load(), 1) + " dB" },
        { "LIMIT", on (limOn), juce::String (processor.meters.limGr.load(), 1) + " dB" },
        { "GUARD", on (guardOn), juce::String (processor.meters.guardGr.load(), 1) + " dB" }
    };
    cells.insert (cells.begin() + (mixBus ? 3 : 5), glue);
    auto strip = getLocalBounds().withTrimmedTop (92).withHeight (46).reduced (16, 0);
    const int w = strip.getWidth() / (int) cells.size();
    for (const auto& cell : cells)
    {
        auto box = strip.removeFromLeft (w).reduced (3, 0);
        g.setColour (cell.enabled ? bbm::theme::raised() : bbm::theme::panel());
        g.fillRoundedRectangle (box.toFloat(), 6.f);
        g.setColour (bbm::theme::muted());
        g.setFont (juce::Font (juce::FontOptions (10.f)));
        g.drawText (cell.name, box.removeFromTop (14), juce::Justification::centred);
        g.setColour (cell.enabled ? bbm::theme::copper() : bbm::theme::border());
        g.drawText (cell.enabled ? cell.reading : "OFF", box, juce::Justification::centred);
    }

    if (shown == (int) pages().size() - 1)
    {
        auto area = getLocalBounds().withTrimmedTop (230).withTrimmedBottom (80).reduced (40, 10);
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (area.toFloat(), 10.f);
        g.setColour (bbm::theme::text());
        g.setFont (juce::Font (juce::FontOptions (14.f)));
        const auto line = "Momentary " + juce::String (processor.meters.lufsM.load(), 1)
                        + " LUFS    Short " + juce::String (processor.meters.lufsS.load(), 1)
                        + "    Integrated " + juce::String (processor.meters.lufsI.load(), 1)
                        + "    True peak " + juce::String (20.f * std::log10 (processor.meters.truePeak.load() + 1.0e-8f), 1) + " dBTP";
        g.drawText (line, area.removeFromTop (28).reduced (12, 4), juce::Justification::centredLeft);
        g.setColour (bbm::theme::muted());
        g.drawText ("Loudness is a working guide, not a certified meter. Flat controls leave the master at unity.", area.removeFromTop (22).reduced (12, 0), juce::Justification::centredLeft);
        auto bars = area.reduced (16, 8);
        const int bw = bars.getWidth() / 6;
        const char* bandName[] = { "60", "150", "400", "1k", "3k", "8k" };
        for (int i = 0; i < 6; ++i)
        {
            auto col = bars.removeFromLeft (bw).reduced (8, 0);
            g.setColour (bbm::theme::muted());
            g.drawText (bandName[i], col.removeFromBottom (16), juce::Justification::centred);
            g.setColour (bbm::theme::border());
            g.fillRect (col);
            const int h = (int) (col.getHeight() * juce::jlimit (0.f, 1.f, processor.meters.spectrum[i].load() * 4.f));
            g.setColour (bbm::theme::copper());
            g.fillRect (col.getX(), col.getBottom() - h, col.getWidth(), h);
        }
    }
}

void BoomBapMasterAudioProcessorEditor::layoutControls()
{
    auto header = getLocalBounds().removeFromTop (64);
    header.removeFromLeft (360);
    presets.setBounds (header.removeFromLeft (360).reduced (8, 16));
    abButton.setBounds (header.removeFromLeft (70).reduced (6, 16));
    bypassButton.setBounds (header.removeFromLeft (110).reduced (6, 16));
    noteLabel.setBounds (header.removeFromLeft (220).reduced (4, 18));
    latencyLabel.setBounds (header.reduced (6, 18));

    auto tabRow = getLocalBounds().withTrimmedTop (146).withHeight (32).reduced (12, 0);
    if (! tabs.empty())
    {
        const int w = std::max (80, tabRow.getWidth() / (int) tabs.size());
        for (auto& tab : tabs)
            tab->setBounds (tabRow.removeFromLeft (std::min (w, tabRow.getWidth())).reduced (3, 2));
    }

    auto content = getLocalBounds();
    content.removeFromTop (188);
    content.removeFromBottom (16);
    content = content.reduced (18, 0);
    if (shown == (int) pages().size() - 1)
        content = content.withHeight (40);

    const int columns = std::max (1, content.getWidth() / 118);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int col = (int) i % columns;
        const int row = (int) i / columns;
        auto cell = juce::Rectangle<int> (content.getX() + col * 118, content.getY() + row * 108, 112, 102);
        if (knobs[i] != nullptr)
        {
            knobs[i]->setBounds (cell.removeFromTop (64));
            if (values[i] != nullptr)
                values[i]->setBounds (cell.removeFromTop (16));
            if (labels[i] != nullptr)
                labels[i]->setBounds (cell);
        }
        else if (boxes[i] != nullptr)
        {
            if (labels[i] != nullptr)
                labels[i]->setBounds (cell.removeFromTop (18));
            boxes[i]->setBounds (cell.removeFromTop (28).reduced (2, 0));
        }
        else if (toggles[i] != nullptr)
            toggles[i]->setBounds (cell.reduced (6, 30));
    }
}

void BoomBapMasterAudioProcessorEditor::resized()
{
    layoutControls();
}

void BoomBapMasterAudioProcessorEditor::timerCallback()
{
    if (processor.subTab.load() != shown)
    {
        rebuild();
        layoutControls();
    }
    for (size_t i = 0; i < tabs.size(); ++i)
        tabs[i]->setToggleState ((int) i == shown, juce::dontSendNotification);
    latencyLabel.setText ("LATENCY " + juce::String (processor.getLatencySamples()) + " smp", juce::dontSendNotification);
    noteLabel.setText ("1/16 " + juce::String (processor.sixteenthMs(), 0) + " ms", juce::dontSendNotification);
    const auto& list = bbm::master::masterPresets();
    if (processor.getCurrentProgram() >= 0 && processor.getCurrentProgram() < (int) list.size())
        presets.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    repaint();
}

juce::AudioProcessorEditor* BoomBapMasterAudioProcessor::createEditor()
{
    return new BoomBapMasterAudioProcessorEditor (*this);
}

bool BoomBapMasterAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapMasterAudioProcessor();
}

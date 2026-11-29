#include "PluginEditor.h"
#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "UI/Chassis.h"
#include "UI/Theme.h"

#include <cmath>
#include <vector>

namespace
{
struct Page
{
    const char* name;
    std::vector<const char*> ids;
};

const std::vector<Page>& pagesFor (int mode)
{
    using namespace bbm::ids;
    static const std::vector<Page> drum = {
        { "OVERVIEW", { drumPunch, drumWeight, drumSnap, drumDust, drumWarmth, drumGlue, drumCrush, drumTight } },
    };
    static const std::vector<Page> sample = {
        { "OVERVIEW", { sampleDust, sampleWarmth, sampleFilter, sampleBody, sampleWobble, sampleSpace, sampleWidth, samplePocket } },
    };
    static const std::vector<Page> bass = {
        { "OVERVIEW", { bassWeight, bassWarmth, bassThump, bassTight, bassGrit, bassBody, bassPluck, bassFilter, bassKick } },
    };
    if (mode == 1)
        return sample;
    if (mode == 2)
        return bass;
    return drum;
}

const char* modeTitle (int mode)
{
    if (mode == 1)
        return "SAMPLE";
    if (mode == 2)
        return "BASS";
    return "DRUMS";
}

const char* modeSubtitle (int mode)
{
    if (mode == 1)
        return "DUST & TEXTURE";
    if (mode == 2)
        return "WEIGHT & DEPTH";
    return "PUNCH & GLUE";
}

struct MixChrome
{
    juce::Rectangle<int> header, modes, description, master, knobs, footer, inMeters, outMeters;
};

MixChrome chromeFor (juce::Rectangle<int> bounds)
{
    // MPC's plugin view clips the last pixels of the editor. Keep LOAD / LATENCY
    // and the meters inside a padded box, and shrink the cards when the host
    // gives us less than the design height.
    MixChrome chrome;
    const int height = juce::jmax (1, bounds.getHeight());
    int pad = 16;
    int headerH = 118;
    int modesH = 44;
    int descH = 22;
    int masterH = 196;
    int meterH = 72;
    int footerH = 36;
    int knobsH = height - (pad + headerH + modesH + descH + masterH + meterH + footerH);

    if (knobsH < 120)
    {
        const int deficit = 120 - knobsH;
        auto shrink = [deficitLeft = deficit] (int& band, int floor) mutable
        {
            const int cut = juce::jmin (deficitLeft, band - floor);
            if (cut > 0)
            {
                band -= cut;
                deficitLeft -= cut;
            }
        };
        shrink (masterH, 132);
        shrink (meterH, 48);
        shrink (headerH, 100);
        shrink (modesH, 34);
        shrink (pad, 8);
        knobsH = height - (pad + headerH + modesH + descH + masterH + meterH + footerH);
    }

    auto area = bounds;
    area.removeFromBottom (juce::jmax (0, pad));
    chrome.header = area.removeFromTop (juce::jmax (0, headerH));
    chrome.modes = area.removeFromTop (juce::jmax (0, modesH)).reduced (24, 4);
    chrome.description = area.removeFromTop (juce::jmax (0, descH)).reduced (24, 0);
    chrome.footer = area.removeFromBottom (juce::jmax (0, footerH)).reduced (16, 6);
    auto meters = area.removeFromBottom (juce::jmax (0, meterH)).reduced (24, 4);
    chrome.inMeters = meters.removeFromLeft (meters.getWidth() / 2).reduced (6, 0);
    chrome.outMeters = meters.reduced (6, 0);
    chrome.master = area.removeFromTop (juce::jmin (masterH, area.getHeight())).reduced (36, 4);
    chrome.knobs = area.reduced (28, 4);
    return chrome;
}

struct HeaderBand
{
    juce::Rectangle<int> title, subtitle, controls;
};

HeaderBand headerBand (juce::Rectangle<int> header)
{
    HeaderBand band;
    auto top = header.removeFromTop (juce::jmin (76, header.getHeight()));
    const int rowH = 32;
    const int insetX = 26;
    const int insetY = 20;
    band.controls = { top.getX() + insetX, top.getY() + insetY,
                      juce::jmax (0, top.getWidth() - insetX * 2),
                      juce::jmin (rowH, juce::jmax (0, top.getHeight() - insetY)) };
    band.title = { band.controls.getX(), band.controls.getY(), 168, band.controls.getHeight() };
    band.subtitle = { band.controls.getX() + 2, band.controls.getBottom() + 1, 180,
                      juce::jmax (0, top.getBottom() - band.controls.getBottom() - 1) };
    return band;
}

juce::String formatValue (juce::RangedAudioParameter* param)
{
    if (param == nullptr)
        return {};
    return param->getCurrentValueAsText();
}
}

BoomBapMixAudioProcessorEditor::BoomBapMixAudioProcessorEditor (BoomBapMixAudioProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (1000, 670, 2200, 1400);
    setSize (processor.editorWidth.load(), processor.editorHeight.load());

    presets.setTextWhenNothingSelected ("Preset");
    presets.setJustificationType (juce::Justification::centredLeft);
    presets.setColour (juce::ComboBox::textColourId, bbm::theme::ink());
    presets.setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
    presets.setColour (juce::ComboBox::outlineColourId, bbm::theme::ink());
    presets.onChange = [this]
    {
        if (updatingPresets)
            return;
        const int id = presets.getSelectedId();
        if (id > 0)
            processor.applyFactoryPreset (id - 1);
    };
    addAndMakeVisible (presets);
    addAndMakeVisible (updateBadge);

    abButton.onClick = [this] { processor.toggleAB(); };
    undoButton.onClick = [this] { processor.undoManager.undo(); };
    redoButton.onClick = [this] { processor.undoManager.redo(); };
    helpButton.onClick = [this]
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "BoomBap Mix",
            "One stereo effect, three processors. The top tabs change the audio mode. "
            "The lower tabs only change the screen. Load DRUM MIX, SAMPLE MIX and BASS MIX "
            "on three buses. Reverse Bloom is causal. Magnetic Dynamics is not a tape machine "
            "and is not a measured Magnetismus clone. Bass Mix does not invent notes.");
    };
    suggestButton.onClick = [this] { applySuggestion(); };

    for (auto* button : { &abButton, &undoButton, &redoButton, &bypassButton, &helpButton, &matchButton, &suggestButton })
    {
        button->setClickingTogglesState (button == &bypassButton || button == &matchButton);
        addAndMakeVisible (*button);
    }
    abButton.setVisible (false);
    helpButton.setVisible (false);
    suggestButton.setVisible (false);

    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, bbm::ids::bypass, bypassButton);
    matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, bbm::ids::levelMatch, matchButton);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (bbm::ids::oversampling)))
        oversampling.addItemList (choice->choices, 1);
    osAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbm::ids::oversampling, oversampling);
    qualityLabel.setText ("Quality", juce::dontSendNotification);
    addAndMakeVisible (oversampling);
    addAndMakeVisible (qualityLabel);

    auto makeDrive = [this] (juce::Slider& slider, juce::Label& name, juce::Label& readout, const char* text)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        name.setText (text, juce::dontSendNotification);
        name.setJustificationType (juce::Justification::centred);
        name.setColour (juce::Label::textColourId, bbm::theme::ink());
        readout.setJustificationType (juce::Justification::centred);
        readout.getProperties().set ("readout", true);
        readout.setColour (juce::Label::textColourId, bbm::theme::ink());
        readout.setColour (juce::Label::backgroundColourId, bbm::theme::paper());
        readout.setColour (juce::Label::outlineColourId, bbm::theme::ink());
        addAndMakeVisible (slider);
        addAndMakeVisible (name);
        addAndMakeVisible (readout);
    };
    makeDrive (inputKnob, inputLabel, inputReadout, "Input");
    makeDrive (outputKnob, outputLabel, outputReadout, "Output");
    makeDrive (mixKnob, mixLabel, mixReadout, "Mix");
    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, bbm::ids::inputDb, inputKnob);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, bbm::ids::outputDb, outputKnob);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, bbm::ids::mix, mixKnob);

    for (int i = 0; i < 3; ++i)
    {
        modeButtons[i].setButtonText (modeTitle (i));
        modeButtons[i].setClickingTogglesState (false);
        modeButtons[i].setColour (juce::TextButton::buttonColourId, bbm::theme::raised());
        modeButtons[i].setColour (juce::TextButton::buttonOnColourId, bbm::theme::copper());
        modeButtons[i].setColour (juce::TextButton::textColourOffId, bbm::theme::muted());
        modeButtons[i].setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a1612));
        modeButtons[i].onClick = [this, i]
        {
            if (auto* param = processor.apvts.getParameter (bbm::ids::mode))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
        };
        addAndMakeVisible (modeButtons[i]);
    }

    for (auto* label : { &cpuLabel, &latencyLabel, &descriptionLabel, &activeLabel })
    {
        label->setJustificationType (juce::Justification::centredLeft);
        label->setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (*label);
    }
    activeLabel.setColour (juce::Label::textColourId, bbm::theme::copper());
    descriptionLabel.setColour (juce::Label::textColourId, bbm::theme::text());
    addAndMakeVisible (suggestButton);

    refreshPresetList();
    rebuildControls();
    startTimerHz (30);
    juce::Component::SafePointer<BoomBapMixAudioProcessorEditor> safe (this);
    juce::MessageManager::callAsync ([safe]
    {
        if (safe != nullptr && safe->getWidth() > 0)
            safe->layoutControls();
    });
}

BoomBapMixAudioProcessorEditor::~BoomBapMixAudioProcessorEditor()
{
    releaseEditorLookAndFeel (*this);
}

void BoomBapMixAudioProcessorEditor::refreshPresetList()
{
    updatingPresets = true;
    presets.clear (juce::dontSendNotification);
    const int mode = std::clamp ((int) std::lround (processor.apvts.getRawParameterValue (bbm::ids::mode)->load()), 0, 2);
    const auto& all = bbm::factoryPresets();
    for (int i = 0; i < (int) all.size(); ++i)
        if (all[(size_t) i].mode == mode)
            presets.addItem (all[(size_t) i].name, i + 1);
    const int selected = processor.getSelectedPreset (mode);
    if (selected >= 0)
        presets.setSelectedId (selected + 1, juce::dontSendNotification);
    descriptionLabel.setText (processor.getPresetDescription(), juce::dontSendNotification);
    updatingPresets = false;
}

void BoomBapMixAudioProcessorEditor::rebuildControls()
{
    sliderAttachments.clear();
    comboAttachments.clear();
    buttonAttachments.clear();
    knobs.clear();
    knobLabels.clear();
    knobValues.clear();
    choices.clear();
    toggles.clear();
    subButtons.clear();
    spaceButtons.clear();
    stepButtons.clear();

    const int mode = std::clamp ((int) std::lround (processor.apvts.getRawParameterValue (bbm::ids::mode)->load()), 0, 2);
    const auto& pages = pagesFor (mode);
    const int pageCount = (int) pages.size();
    int sub = processor.subTab[mode].load();
    sub = std::clamp (sub, 0, pageCount - 1);
    processor.subTab[mode] = sub;
    shownMode = mode;
    shownSub = sub;

    const bool space = mode == 1 && juce::String (pages[(size_t) sub].name) == "SPACE";
    const bool rhythm = mode == 1 && juce::String (pages[(size_t) sub].name) == "RHYTHM";
    std::vector<const char*> ids = pages[(size_t) sub].ids;

    if (space)
    {
        const char* names[] = { "REVERB", "DELAY", "ROUTING" };
        for (int i = 0; i < 3; ++i)
        {
            auto button = std::make_unique<juce::TextButton> (names[i]);
            button->setToggleState (i == shownSpace, juce::dontSendNotification);
            button->onClick = [this, i]
            {
                shownSpace = i;
                rebuildControls();
                resized();
            };
            addAndMakeVisible (*button);
            spaceButtons.push_back (std::move (button));
        }
        using namespace bbm::ids;
        if (shownSpace == 0)
            ids = { sampleRevMode, sampleRevSend, sampleRevDecay, sampleRevPredelay, sampleRevDamp, sampleRevHpf, sampleRevLpf, sampleRevWidth, sampleRevReturn };
        else if (shownSpace == 1)
            ids = { sampleDelMode, sampleDelSync, sampleDelDivision, sampleDelTime, sampleDelFeedback, sampleDelHpf, sampleDelLpf, sampleDelSend, sampleDelReturn, sampleDelPitch };
        else
            ids = { sampleRouting, samplePreSend, sampleSpace };
    }

    for (const char* id : ids)
    {
        auto* param = processor.apvts.getParameter (id);
        if (param == nullptr)
            continue;
        const auto name = param->getName (24);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList (choice->choices, 1);
            box->setTooltip (name + " changes the active DSP, not just the picture.");
            addAndMakeVisible (*box);
            comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id, *box));
            auto label = std::make_unique<juce::Label>();
            label->setText (name, juce::dontSendNotification);
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*label);
            knobLabels.push_back (std::move (label));
            choices.push_back (std::move (box));
            knobs.push_back (nullptr);
            knobValues.push_back (nullptr);
            toggles.push_back (nullptr);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
        {
            auto button = std::make_unique<juce::TextButton> (name);
            button->setClickingTogglesState (true);
            button->setTooltip (name);
            addAndMakeVisible (*button);
            buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id, *button));
            toggles.push_back (std::move (button));
            knobs.push_back (nullptr);
            knobLabels.push_back (nullptr);
            knobValues.push_back (nullptr);
            choices.push_back (nullptr);
        }
        else
        {
            auto slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
            juce::String tip = name + ": " + formatValue (param);
            if (id == bbm::ids::drumSmileLow || id == bbm::ids::drumSmileAir
                || id == bbm::ids::drumSmashThreshold || id == bbm::ids::drumSmashRatio)
                tip << " Blended with Crush Mix.";
            slider->setTooltip (tip);
            slider->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            addAndMakeVisible (*slider);
            sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, *slider));
            auto label = std::make_unique<juce::Label>();
            label->setText (name, juce::dontSendNotification);
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::ink());
            addAndMakeVisible (*label);
            auto value = std::make_unique<juce::Label>();
            value->setJustificationType (juce::Justification::centred);
            value->getProperties().set ("readout", true);
            value->setColour (juce::Label::textColourId, bbm::theme::ink());
            value->setColour (juce::Label::backgroundColourId, bbm::theme::paper());
            value->setColour (juce::Label::outlineColourId, bbm::theme::ink());
            value->setText (formatValue (param), juce::dontSendNotification);
            slider->onValueChange = [this, raw = slider.get(), valuePtr = value.get(), param, id]
            {
                valuePtr->setText (formatValue (param), juce::dontSendNotification);
                juce::String next = param->getName (24) + ": " + formatValue (param);
                if (id == bbm::ids::drumSmileLow || id == bbm::ids::drumSmileAir
                    || id == bbm::ids::drumSmashThreshold || id == bbm::ids::drumSmashRatio)
                    next << " Blended with Crush Mix.";
                raw->setTooltip (next);
            };
            addAndMakeVisible (*value);
            knobs.push_back (std::move (slider));
            knobLabels.push_back (std::move (label));
            knobValues.push_back (std::move (value));
            choices.push_back (nullptr);
            toggles.push_back (nullptr);
        }
    }

    if (rhythm)
    {
        auto* steps = dynamic_cast<juce::AudioParameterInt*> (processor.apvts.getParameter (bbm::ids::sampleSteps));
        const int mask = steps != nullptr
            ? (int) std::lround (processor.apvts.getRawParameterValue (bbm::ids::sampleSteps)->load())
            : 65535;
        for (int i = 0; i < 16; ++i)
        {
            auto button = std::make_unique<juce::TextButton> (juce::String (i + 1));
            button->setClickingTogglesState (true);
            button->setToggleState ((mask & (1 << i)) != 0, juce::dontSendNotification);
            button->onClick = [this, i]
            {
                auto* param = dynamic_cast<juce::AudioParameterInt*> (processor.apvts.getParameter (bbm::ids::sampleSteps));
                if (param == nullptr)
                    return;
                int bits = (int) std::lround (processor.apvts.getRawParameterValue (bbm::ids::sampleSteps)->load());
                bits ^= (1 << i);
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 ((float) bits));
                param->endChangeGesture();
            };
            addAndMakeVisible (*button);
            stepButtons.push_back (std::move (button));
        }
    }

    juce::ignoreUnused (space);
    layoutControls();
}

void BoomBapMixAudioProcessorEditor::applySuggestion()
{
    const int mode = shownMode < 0 ? 0 : shownMode;
    auto set = [this] (const char* id, float raw)
    {
        if (auto* param = processor.apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (raw));
            param->endChangeGesture();
        }
    };

    if (mode == 0 && processor.meters.low.load() > processor.meters.high.load() * 1.3f)
        set (bbm::ids::drumWeight, std::max (0.f, processor.value (bbm::ids::drumWeight) - 0.1f));
    else if (mode == 1 && processor.meters.reverb.load() > 0.25f)
        set (bbm::ids::sampleRevReturn, std::max (0.f, processor.value (bbm::ids::sampleRevReturn) - 0.08f));
    else if (mode == 2)
        set (bbm::ids::bassMonoHz, std::min (180.f, processor.value (bbm::ids::bassMonoHz, 120.f) + 10.f));
    else
        set (bbm::ids::outputDb, 0.f);
}

void BoomBapMixAudioProcessorEditor::paint (juce::Graphics& g)
{
    bbm::chassis::paintPlate (g, getLocalBounds());
    const auto chrome = chromeFor (getLocalBounds());
    bbm::chassis::paintCard (g, chrome.master.expanded (8, 4));
    bbm::chassis::paintCard (g, chrome.knobs.expanded (8, 4));
    const auto band = headerBand (chrome.header);
    g.setColour (bbm::theme::ink());
    g.setFont (juce::Font (juce::FontOptions (22.f).withStyle ("Bold")));
    g.drawText ("BoomBap Mix", band.title, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (12.5f)));
    g.setColour (bbm::theme::muted());
    g.drawText (modeSubtitle (shownMode < 0 ? 0 : shownMode), band.subtitle, juce::Justification::centredLeft);

    auto drawMeter = [&g] (juce::Rectangle<int> area, float value, const juce::String& name)
    {
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (area.toFloat(), 8.f);
        g.setColour (bbm::theme::muted());
        g.setFont (juce::Font (juce::FontOptions (11.f)));
        g.drawText (name, area.removeFromTop (16), juce::Justification::centred);
        auto inner = area.reduced (8, 4);
        g.setColour (bbm::theme::border());
        g.fillRect (inner);
        const int h = (int) (inner.getHeight() * juce::jlimit (0.f, 1.f, value));
        g.setColour (value > 0.98f ? bbm::theme::warn() : bbm::theme::meter());
        g.fillRect (inner.getX(), inner.getBottom() - h, inner.getWidth(), h);
    };

    auto in = chrome.inMeters;
    auto out = chrome.outMeters;
    drawMeter (in.removeFromLeft (in.getWidth() / 2).reduced (3, 0), processor.meters.inL.load(), "IN L");
    drawMeter (in.reduced (3, 0), processor.meters.inR.load(), "IN R");
    drawMeter (out.removeFromLeft (out.getWidth() / 2).reduced (3, 0), processor.meters.outL.load(), "OUT L");
    drawMeter (out.reduced (3, 0), processor.meters.outR.load(), "OUT R");
    bbm::chassis::paintScrews (g, getLocalBounds().toFloat());
}

void BoomBapMixAudioProcessorEditor::layoutControls()
{
    const auto chrome = chromeFor (getLocalBounds());
    auto header = chrome.header;
    const auto band = headerBand (header);
    header.removeFromTop (juce::jmin (76, header.getHeight()));
    helpButton.setVisible (false);
    suggestButton.setVisible (false);
    activeLabel.setVisible (false);
    abButton.setVisible (false);

    auto toolbar = band.controls;
    auto gap = [&toolbar] (int amount) { toolbar.removeFromRight (juce::jmin (amount, juce::jmax (0, toolbar.getWidth()))); };
    auto take = [&] (int width)
    {
        auto cell = toolbar.removeFromRight (juce::jmin (width, juce::jmax (0, toolbar.getWidth())));
        gap (8);
        return cell;
    };
    bypassButton.setBounds (take (96));
    matchButton.setBounds (take (122));
    gap (10);
    oversampling.setBounds (take (78));
    qualityLabel.setBounds (take (66));
    qualityLabel.setJustificationType (juce::Justification::centredRight);
    qualityLabel.setColour (juce::Label::textColourId, bbm::theme::muted());
    gap (10);
    redoButton.setBounds (take (70));
    undoButton.setBounds (take (70));

    const int badgeW = 96;
    const int badgeX = band.title.getRight() + 10;
    if (badgeX + badgeW + 12 <= toolbar.getRight())
        updateBadge.setBounds (badgeX, band.controls.getY(), badgeW, band.controls.getHeight());
    else
        updateBadge.setBounds (band.subtitle.getRight() + 8, band.subtitle.getY(), badgeW, juce::jmax (22, band.subtitle.getHeight()));
    presets.setBounds (header.reduced (26, 4));
    presets.toFront (false);

    auto modes = chrome.modes;
    const int groupW = std::min (520, modes.getWidth());
    auto group = modes.withSizeKeepingCentre (groupW, modes.getHeight());
    const int modeW = group.getWidth() / 3;
    for (int i = 0; i < 3; ++i)
        modeButtons[i].setBounds (group.removeFromLeft (modeW).reduced (3, 0));

    descriptionLabel.setBounds (chrome.description);
    descriptionLabel.setJustificationType (juce::Justification::centredLeft);

    auto footer = chrome.footer;
    cpuLabel.setBounds (footer.removeFromLeft (150));
    latencyLabel.setBounds (footer.removeFromLeft (170));

    auto placeDrive = [] (juce::Rectangle<int> cell, juce::Slider& slider, juce::Label& name, juce::Label& readout)
    {
        cell = cell.reduced (8, 0);
        name.setBounds (cell.removeFromBottom (18));
        readout.setBounds (cell.removeFromBottom (22));
        const int side = juce::jmin (cell.getWidth(), cell.getHeight());
        slider.setBounds (cell.withSizeKeepingCentre (side, side));
    };
    auto master = chrome.master;
    const int masterW = std::max (1, master.getWidth() / 3);
    placeDrive (master.removeFromLeft (masterW), inputKnob, inputLabel, inputReadout);
    placeDrive (master.removeFromLeft (masterW), mixKnob, mixLabel, mixReadout);
    placeDrive (master, outputKnob, outputLabel, outputReadout);

    auto content = chrome.knobs;
    const int columns = std::max (1, (int) knobs.size());
    const int usedW = std::max (1, content.getWidth() / columns);
    const int labelBlock = 40;
    const int dial = juce::jlimit (48, 168, juce::jmin (usedW - 12, juce::jmax (32, content.getHeight() - labelBlock)));
    const int rowH = juce::jmin (content.getHeight(), dial + labelBlock);
    auto row = content.withSizeKeepingCentre (content.getWidth(), juce::jmax (1, rowH));
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto cell = juce::Rectangle<int> (row.getX() + (int) i * usedW, row.getY(), usedW, rowH).reduced (4, 0);
        if (knobs[i] != nullptr)
        {
            auto name = cell.removeFromBottom (18);
            auto value = cell.removeFromBottom (22);
            const int side = juce::jmin (cell.getWidth(), cell.getHeight());
            knobs[i]->setBounds (cell.withSizeKeepingCentre (side, side));
            if (knobValues[i] != nullptr)
                knobValues[i]->setBounds (value);
            if (knobLabels[i] != nullptr)
                knobLabels[i]->setBounds (name);
        }
        else if (choices[i] != nullptr)
        {
            if (knobLabels[i] != nullptr)
                knobLabels[i]->setBounds (cell.removeFromBottom (18));
            choices[i]->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 8, 28));
        }
        else if (toggles[i] != nullptr)
            toggles[i]->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 12, 32));
    }
}

void BoomBapMixAudioProcessorEditor::visibilityChanged()
{
    if (isShowing() && getWidth() > 0)
        layoutControls();
}

void BoomBapMixAudioProcessorEditor::resized()
{
    if (getWidth() >= 64 && getHeight() >= 64)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    layoutControls();
}

void BoomBapMixAudioProcessorEditor::timerCallback()
{
    if (getWidth() > 0 && ! knobs.empty() && knobs[0] != nullptr && knobs[0]->getWidth() <= 0)
        layoutControls();

    const int mode = std::clamp ((int) std::lround (processor.apvts.getRawParameterValue (bbm::ids::mode)->load()), 0, 2);
    for (int i = 0; i < 3; ++i)
        modeButtons[i].setToggleState (i == mode, juce::dontSendNotification);
    if (mode != shownMode || processor.subTab[mode].load() != shownSub)
    {
        refreshPresetList();
        rebuildControls();
        layoutControls();
    }

    for (size_t i = 0; i < subButtons.size(); ++i)
        subButtons[i]->setToggleState ((int) i == shownSub, juce::dontSendNotification);

    latencyLabel.setText ("LATENCY " + juce::String (processor.getLatencySamples()) + " smp", juce::dontSendNotification);
    cpuLabel.setText ("LOAD " + juce::String (processor.meters.cpu.load() * 100.f, 1) + "%", juce::dontSendNotification);
    auto show = [this] (juce::Label& label, const char* id)
    {
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (id)))
            label.setText (formatValue (param), juce::dontSendNotification);
    };
    show (inputReadout, bbm::ids::inputDb);
    show (outputReadout, bbm::ids::outputDb);
    show (mixReadout, bbm::ids::mix);

    if (shownMode == 1 || shownMode == 2)
    {
        const bool connected = processor.meters.sidechain.load() > 0;
        descriptionLabel.setText (connected ? "SIDECHAIN CONNECTED" : "NO SIDECHAIN CONNECTED", juce::dontSendNotification);
    }

    repaint();
}

juce::AudioProcessorEditor* BoomBapMixAudioProcessor::createEditor()
{
    return new BoomBapMixAudioProcessorEditor (*this);
}

bool BoomBapMixAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapMixAudioProcessor();
}

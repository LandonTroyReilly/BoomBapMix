#include "PluginEditor.h"
#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "UI/Theme.h"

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
        { "OVERVIEW", { drumPunch, drumWeight, drumSnap, drumDust, drumWarmth, drumGlue, drumCrush, drumTight, drumMagOn, drumMagFlux, drumMagIntensity } },
        { "TONE", { drumHpfHz, drumKickHz, drumKickDb, drumBodyHz, drumBodyDb, drumPresenceHz, drumPresenceDb, drumAirHz, drumAirDb, drumXLow, drumXHigh } },
        { "TRANSIENT", { drumLowAttack, drumLowBody, drumLowDecay, drumMidAttack, drumMidBody, drumMidDecay, drumHighAttack, drumHighSustain } },
        { "SAMPLER", { drumSamplerMode, drumSamplerRate, drumSamplerBits, drumSamplerMix } },
        { "ANALOGUE", { drumColourMode, drumColourDrive, drumColourMix } },
        { "GLUE", { drumGlueOn, drumGlueThreshold, drumGlueRatio, drumGlueAttack, drumGlueRelease, drumGlueKnee, drumGlueHpf, drumGlueMakeup, drumGlueMix } },
        { "MAGNETIC", { drumMagOn, drumMagRouting, drumMagThreshold, drumMagRatio, drumMagTiming, drumMagMakeup, drumMagFlux, drumMagIntensity, drumMagTransformer, drumMagOutput, drumMagMix } },
        { "PARALLEL", { drumCrushDrive, drumCrushMix, drumCrushTone, oversampling } },
        { "OUTPUT", { inputDb, outputDb, mix, levelMatch } },
        { "ANALYZE", {} }
    };
    static const std::vector<Page> sample = {
        { "OVERVIEW", { sampleDust, sampleWarmth, sampleFilter, sampleBody, sampleWobble, sampleSpace, sampleWidth, samplePocket, sampleBassRole } },
        { "TONE", { sampleBassRole, sampleHpf, sampleLpf, sampleTilt, samplePresence, sampleBodyDb, sampleBassLane, sampleBassLaneHz } },
        { "SAMPLER", { sampleSamplerMode, sampleSamplerRate, sampleSamplerBits, sampleSamplerMix } },
        { "ANALOGUE", { sampleColourMode, sampleColourDrive, sampleColourMix, sampleModMode, sampleModRate, sampleModDepth, sampleModMix } },
        { "VINYL", { sampleVinyl, sampleWow, sampleFlutter } },
        { "DYNAMICS", { sampleDynOn, sampleDynThreshold, sampleDynRatio, sampleDynAttack, sampleDynRelease, sampleDynMix } },
        { "MAGNETIC", { sampleMagOn, sampleMagThreshold, sampleMagRatio, sampleMagTiming, sampleMagMakeup, sampleMagFlux, sampleMagIntensity, sampleMagTransformer, sampleMagOutput, sampleMagMix } },
        { "STEREO", { sampleStereoWidth, sampleMonoHz, sampleWidth } },
        { "SPACE", {} },
        { "RHYTHM", { sampleGateDepth, sampleGateMix, samplePreSend } },
        { "ANALYZE", {} }
    };
    static const std::vector<Page> bass = {
        { "OVERVIEW", { bassWeight, bassWarmth, bassThump, bassTight, bassGrit, bassBody, bassPluck, bassFilter, bassKick, bassBlend, bassSource } },
        { "TONE", { bassSource, bassWeight, bassBody, bassWarmth } },
        { "RECORD FILTER", { bassCutoff, bassReso, bassFilter, bassSource } },
        { "SAMPLER", { bassSamplerMode, bassSamplerRate, bassSamplerBits, bassSamplerMix } },
        { "HARMONICS", { bassHarm, bassOctave, bassThump, bassGrit } },
        { "ENVELOPE", { bassPluck, bassPluckAmt, bassDecayAmt, bassTight } },
        { "DYNAMICS", { bassDynOn, bassDynThreshold, bassDynRatio, bassDynAttack, bassDynRelease } },
        { "KICK SPACE", { bassKick, bassKickDepth, bassKickSens } },
        { "STEREO", { bassMonoHz, bassBlend } },
        { "OUTPUT", { bassOut, outputDb, mix, inputDb } },
        { "ANALYZE", {} }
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
        return "SAMPLE MIX";
    if (mode == 2)
        return "BASS MIX";
    return "DRUM MIX";
}

const char* modeSubtitle (int mode)
{
    if (mode == 1)
        return "DUST & TEXTURE";
    if (mode == 2)
        return "WEIGHT & DEPTH";
    return "PUNCH & GLUE";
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
    presets.onChange = [this]
    {
        if (updatingPresets)
            return;
        const int id = presets.getSelectedId();
        if (id > 0)
            processor.applyFactoryPreset (id - 1);
    };
    addAndMakeVisible (presets);

    abButton.onClick = [this] { processor.toggleAB(); };
    undoButton.onClick = [this] { processor.undoManager.undo(); };
    redoButton.onClick = [this] { processor.undoManager.redo(); };
    helpButton.onClick = [this]
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Boom Bap Mix",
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

    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, bbm::ids::bypass, bypassButton);
    matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, bbm::ids::levelMatch, matchButton);
    osAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, bbm::ids::oversampling, oversampling);
    addAndMakeVisible (oversampling);

    for (int i = 0; i < 3; ++i)
    {
        modeButtons[i].setButtonText (modeTitle (i));
        modeButtons[i].setClickingTogglesState (false);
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
}

BoomBapMixAudioProcessorEditor::~BoomBapMixAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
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

    for (int i = 0; i < pageCount; ++i)
    {
        auto button = std::make_unique<juce::TextButton> (pages[(size_t) i].name);
        button->setClickingTogglesState (false);
        button->onClick = [this, mode, i]
        {
            processor.subTab[mode] = i;
            rebuildControls();
            resized();
        };
        addAndMakeVisible (*button);
        subButtons.push_back (std::move (button));
    }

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
            slider->setTooltip (name + ": " + formatValue (param));
            slider->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            addAndMakeVisible (*slider);
            sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, *slider));
            auto label = std::make_unique<juce::Label>();
            label->setText (name, juce::dontSendNotification);
            label->setJustificationType (juce::Justification::centred);
            addAndMakeVisible (*label);
            auto value = std::make_unique<juce::Label>();
            value->setJustificationType (juce::Justification::centred);
            value->setText (formatValue (param), juce::dontSendNotification);
            slider->onValueChange = [this, raw = slider.get(), valuePtr = value.get(), param]
            {
                valuePtr->setText (formatValue (param), juce::dontSendNotification);
                raw->setTooltip (param->getName (24) + ": " + formatValue (param));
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
    g.fillAll (bbm::theme::background());
    auto header = getLocalBounds().removeFromTop (78);
    g.setColour (bbm::theme::panel());
    g.fillRect (header);
    g.setColour (bbm::theme::text());
    g.setFont (juce::Font (juce::FontOptions (28.f)));
    g.drawText ("BOOM BAP MIX", 24, 8, 360, 34, juce::Justification::left);
    g.setFont (juce::Font (juce::FontOptions (12.f)));
    g.setColour (bbm::theme::muted());
    g.drawText ("GOLDEN ERA PRODUCTION SUITE", 26, 40, 360, 18, juce::Justification::left);

    const int mode = shownMode < 0 ? 0 : shownMode;
    g.setColour (bbm::theme::text());
    g.setFont (juce::Font (juce::FontOptions (22.f)));
    g.drawText (modeTitle (mode), 24, 132, 280, 28, juce::Justification::left);
    g.setColour (bbm::theme::copper());
    g.setFont (juce::Font (juce::FontOptions (13.f)));
    g.drawText (modeSubtitle (mode), 250, 136, 220, 22, juce::Justification::left);

    auto drawMeter = [&g] (juce::Rectangle<int> area, float value, const juce::String& name)
    {
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (area.toFloat(), 8.f);
        auto inner = area.reduced (10, 24);
        g.setColour (bbm::theme::border());
        g.fillRect (inner);
        const int h = (int) (inner.getHeight() * juce::jlimit (0.f, 1.f, value));
        g.setColour (value > 0.98f ? bbm::theme::warn() : bbm::theme::meter());
        g.fillRect (inner.getX(), inner.getBottom() - h, inner.getWidth(), h);
        g.setColour (bbm::theme::muted());
        g.setFont (juce::Font (juce::FontOptions (11.f)));
        g.drawText (name, area.removeFromTop (18), juce::Justification::centred);
    };

    auto bounds = getLocalBounds();
    bounds.removeFromTop (168);
    bounds.removeFromBottom (46);
    drawMeter (bounds.removeFromLeft (54).reduced (6, 8), processor.meters.inL.load(), "IN L");
    drawMeter (bounds.removeFromLeft (54).reduced (6, 8), processor.meters.inR.load(), "IN R");
    auto right = bounds.removeFromRight (108);
    drawMeter (right.removeFromLeft (54).reduced (6, 8), processor.meters.outL.load(), "OUT L");
    drawMeter (right.reduced (6, 8), processor.meters.outR.load(), "OUT R");

    if (shownSub == 0 || (shownMode >= 0 && shownSub >= 0))
    {
        auto hero = getLocalBounds().reduced (140, 0);
        hero = hero.withTrimmedTop (210).withHeight (70).withTrimmedLeft (20).withTrimmedRight (20);
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (hero.toFloat(), 10.f);
        const float vals[3] = { processor.meters.low.load(), processor.meters.mid.load(), processor.meters.high.load() };
        const char* names[3] = { "LOW", "BODY", "EDGE" };
        if (shownMode == 1)
        {
            names[0] = "REV";
            names[1] = "DLY";
            names[2] = "GR";
        }
        for (int i = 0; i < 3; ++i)
        {
            auto slot = hero.reduced (12, 10);
            const int w = slot.getWidth() / 3;
            auto bar = slot.removeFromLeft (w).reduced (8, 0);
            g.setColour (bbm::theme::muted());
            g.drawText (names[i], bar.removeFromTop (14), juce::Justification::centred);
            g.setColour (bbm::theme::border());
            g.fillRect (bar);
            g.setColour (bbm::theme::copper());
            const int fill = (int) (bar.getWidth() * juce::jlimit (0.f, 1.f, vals[i]));
            g.fillRect (bar.removeFromLeft (fill));
        }
    }
}

void BoomBapMixAudioProcessorEditor::layoutControls()
{
    auto bounds = getLocalBounds();
    auto header = bounds.removeFromTop (72);
    header.removeFromLeft (390);
    presets.setBounds (header.removeFromLeft (280).reduced (8, 20));
    abButton.setBounds (header.removeFromLeft (64).reduced (6, 20));
    undoButton.setBounds (header.removeFromLeft (72).reduced (6, 20));
    redoButton.setBounds (header.removeFromLeft (72).reduced (6, 20));
    bypassButton.setBounds (header.removeFromLeft (96).reduced (6, 20));
    helpButton.setBounds (header.removeFromRight (72).reduced (8, 20));

    auto modes = bounds.removeFromTop (48).reduced (180, 6);
    const int modeW = modes.getWidth() / 3;
    for (int i = 0; i < 3; ++i)
        modeButtons[i].setBounds (modes.removeFromLeft (modeW).reduced (6, 2));

    auto title = bounds.removeFromTop (36);
    descriptionLabel.setBounds (title.removeFromRight (520).reduced (8, 4));
    activeLabel.setBounds (24, 168, 420, 18);

    auto bottom = getLocalBounds().removeFromBottom (44).reduced (12, 6);
    matchButton.setBounds (bottom.removeFromLeft (130));
    oversampling.setBounds (bottom.removeFromLeft (120).reduced (6, 0));
    cpuLabel.setBounds (bottom.removeFromLeft (140));
    latencyLabel.setBounds (bottom.removeFromLeft (150));
    suggestButton.setBounds (bottom.removeFromRight (170));

    auto tabs = getLocalBounds();
    tabs.removeFromTop (196);
    tabs = tabs.removeFromTop (34).reduced (16, 2);
    if (! subButtons.empty())
    {
        const int w = std::max (72, tabs.getWidth() / (int) subButtons.size());
        for (auto& button : subButtons)
            button->setBounds (tabs.removeFromLeft (juce::jmin (w, tabs.getWidth())).reduced (3, 1));
    }

    auto content = getLocalBounds();
    content.removeFromTop (236);
    content.removeFromBottom (52);
    content.removeFromLeft (120);
    content.removeFromRight (120);

    if (! spaceButtons.empty())
    {
        auto row = content.removeFromTop (32);
        for (auto& button : spaceButtons)
            button->setBounds (row.removeFromLeft (110).reduced (4, 2));
    }
    if (! stepButtons.empty())
    {
        auto row = content.removeFromTop (36);
        for (auto& button : stepButtons)
            button->setBounds (row.removeFromLeft (row.getWidth() / 16).reduced (2, 4));
    }

    const int columns = std::max (1, content.getWidth() / 110);
    int index = 0;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int col = index % columns;
        const int row = index / columns;
        auto cell = juce::Rectangle<int> (content.getX() + col * 110, content.getY() + row * 126, 104, 120);
        if (knobs[i] != nullptr)
        {
            knobs[i]->setBounds (cell.removeFromTop (72));
            if (knobValues[i] != nullptr)
                knobValues[i]->setBounds (cell.removeFromTop (16));
            if (knobLabels[i] != nullptr)
                knobLabels[i]->setBounds (cell);
        }
        else if (choices[i] != nullptr)
        {
            if (knobLabels[i] != nullptr)
                knobLabels[i]->setBounds (cell.removeFromTop (18));
            choices[i]->setBounds (cell.removeFromTop (28).reduced (4, 0));
        }
        else if (toggles[i] != nullptr)
            toggles[i]->setBounds (cell.reduced (6, 36));
        ++index;
    }
}

void BoomBapMixAudioProcessorEditor::resized()
{
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();
    layoutControls();
}

void BoomBapMixAudioProcessorEditor::timerCallback()
{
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

    activeLabel.setText ("ACTIVE PROCESSOR: " + juce::String (modeTitle (mode)), juce::dontSendNotification);
    latencyLabel.setText ("LATENCY " + juce::String (processor.getLatencySamples()) + " smp", juce::dontSendNotification);
    cpuLabel.setText ("LOAD " + juce::String (processor.meters.cpu.load() * 100.f, 1) + "%", juce::dontSendNotification);

    if (shownMode == 2)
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

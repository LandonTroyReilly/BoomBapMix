#include "PluginEditor.h"
#include "../UI/Chassis.h"
#include "../UI/LookAndFeel.h"
#include "Shared/UI/UpdateBadge.h"
#include "dsp/FactoryPresets.h"

namespace
{
constexpr int kPanelWidth = 1120;
constexpr int kPanelHeight = 960;
const juce::Colour kInk { 0xff24304A };
const juce::Colour kCard { 0xffFFF6D8 };
const juce::Colour kCream { 0xff24304A };
const juce::Colour kMuted { 0xff3E4C66 };
const juce::Colour kBrass { 0xffF47B68 };
const juce::Colour kLine { 0xff24304A };

juce::Rectangle<int> columnBox (juce::Rectangle<int> area, int index, int count)
{
    const int gap = 10;
    const int width = (area.getWidth() - gap * (count - 1)) / count;
    return area.withWidth (width).withX (area.getX() + index * (width + gap));
}
}

class BoomBapLabAudioProcessorEditor::LabLookAndFeel : public BoomLookAndFeel
{
public:
    LabLookAndFeel()
    {
        setColour (juce::PopupMenu::backgroundColourId, kCard);
        setColour (juce::PopupMenu::textColourId, kCream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kBrass);
        setColour (juce::PopupMenu::highlightedTextColourId, kInk);
        setColour (juce::ComboBox::backgroundColourId, kCard);
        setColour (juce::ComboBox::textColourId, kCream);
        setColour (juce::ComboBox::outlineColourId, kLine);
        setColour (juce::ComboBox::arrowColourId, kBrass);
        setColour (juce::TextButton::textColourOffId, kCream);
        setColour (juce::TextButton::textColourOnId, kInk);
        setColour (juce::Label::textColourId, kCream);
    }

    void drawRotarySlider (juce::Graphics& graphics, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
        auto caption = bounds.removeFromBottom (42.0f);
        const float angle = startAngle + position * (endAngle - startAngle);
        bbm::chassis::paintKnob (graphics, bounds, angle, startAngle, endAngle, kBrass);

        graphics.setColour (kInk);
        graphics.setFont (juce::FontOptions (11.0f));
        graphics.drawFittedText (slider.getName(), caption.removeFromTop (16.0f).toNearestInt(), juce::Justification::centred, 1);
        auto valueArea = caption.toNearestInt().reduced (4, 1);
        graphics.setColour (bbm::theme::paper());
        graphics.fillRoundedRectangle (valueArea.toFloat(), 3.0f);
        graphics.setColour (kInk);
        graphics.drawRoundedRectangle (valueArea.toFloat(), 3.0f, 1.2f);
        graphics.setFont (juce::FontOptions (13.0f));
        graphics.drawFittedText (slider.getTextFromValue (slider.getValue()), valueArea, juce::Justification::centred, 1, 0.55f);
    }

    void drawButtonBackground (juce::Graphics& graphics, juce::Button& button, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = button.getToggleState() || down;
        graphics.setColour (on ? kBrass : kCard);
        graphics.fillRoundedRectangle (bounds, 7.0f);
        graphics.setColour (kInk);
        graphics.drawRoundedRectangle (bounds, 7.0f, highlighted || on ? 2.2f : 1.6f);
    }

    void drawComboBox (juce::Graphics& graphics, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
        graphics.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        graphics.fillRoundedRectangle (bounds, 7.0f);
        graphics.setColour (kLine);
        graphics.drawRoundedRectangle (bounds, 7.0f, 2.0f);
        juce::Path arrow;
        const float cx = (float) width - 16.0f;
        const float cy = (float) height * 0.5f;
        arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
        graphics.setColour (kInk);
        graphics.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (12, 1, juce::jmax (40, box.getWidth() - 36), box.getHeight() - 2);
        label.setFont (juce::FontOptions (15.0f));
        label.setJustificationType (juce::Justification::centredLeft);
        label.setMinimumHorizontalScale (0.85f);
        label.setColour (juce::Label::textColourId, kInk);
        label.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    }

    void drawPopupMenuBackground (juce::Graphics& graphics, int width, int height) override
    {
        graphics.fillAll (kCard);
        graphics.setColour (kLine);
        graphics.drawRect (0, 0, width, height, 2);
    }
};

class BoomBapLabAudioProcessorEditor::Surface : public juce::Component
{
public:
    explicit Surface (BoomBapLabAudioProcessorEditor& owner) : editor (owner) {}

    void paint (juce::Graphics& graphics) override { editor.paintDesign (graphics); }
    void resized() override { editor.layoutDesign(); }

private:
    BoomBapLabAudioProcessorEditor& editor;
};

BoomBapLabAudioProcessorEditor::~BoomBapLabAudioProcessorEditor()
{
    releaseEditorLookAndFeel (*this);
}

BoomBapLabAudioProcessorEditor::BoomBapLabAudioProcessorEditor (BoomBapLabAudioProcessor& labProcessor)
    : AudioProcessorEditor (labProcessor), lab (labProcessor)
{
    look = std::make_unique<LabLookAndFeel>();
    setLookAndFeel (look.get());
    surface = std::make_unique<Surface> (*this);
    addAndMakeVisible (*surface);

    for (int index = 0; index < kFactoryPresetCount; ++index)
    {
        const auto& preset = factoryPresets()[(size_t) index];
        const juce::String group { preset.group };
        if (index == 0 || juce::String (factoryPresets()[(size_t) index - 1].group) != group)
            presetBox.addSectionHeading (group);
        presetBox.addItem (preset.name, index + 1);
    }
    presetBox.setTextWhenNothingSelected ("Preset");
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.setColour (juce::ComboBox::textColourId, kInk);
    presetBox.setColour (juce::ComboBox::backgroundColourId, kCard);
    presetBox.setColour (juce::ComboBox::outlineColourId, kInk);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
            lab.setCurrentProgram (id - 1);
    };
    surface->addAndMakeVisible (presetBox);
    surface->addAndMakeVisible (updateBadge);
    levelMatch.setClickingTogglesState (true);
    levelMatch.setTooltip ("Keep the lab as loud as the dry signal. Input and Output still change the level.");
    surface->addAndMakeVisible (levelMatch);
    levelMatchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        lab.apvts, ids::levelMatch, levelMatch);

    auto bindRole = [this] (juce::TextButton& button, InputRole role)
    {
        button.onClick = [this, role] { lab.applyRole (role); };
        surface->addAndMakeVisible (button);
    };
    bindRole (drumsButton, InputRole::drums);
    bindRole (samplesButton, InputRole::samples);
    bindRole (bassButton, InputRole::bass);
    bindRole (busButton, InputRole::bus);

    learnButton.onClick = [this] { lab.learnThreshold(); };
    surface->addAndMakeVisible (learnButton);
    sidechainLabel.setText ("Sidechain idle", juce::dontSendNotification);
    sidechainLabel.setJustificationType (juce::Justification::centredLeft);
    surface->addAndMakeVisible (sidechainLabel);
    meterLabel.setJustificationType (juce::Justification::centredLeft);
    surface->addAndMakeVisible (meterLabel);

    auto attach = [this] (juce::Slider& slider, const char* parameterId, const juce::String& name)
    {
        configureSlider (slider, name);
        sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            lab.apvts, parameterId, slider));
    };

    attach (inputSlider, ids::inputTrim, "Input");
    attach (hpSlider, ids::hpHz, "High Pass");
    attach (lpSlider, ids::lpHz, "Low Pass");
    attach (shelfSlider, ids::shelfDb, "Shelf");
    attach (bellSlider, ids::bellDb, "Bell");
    attach (dynSlider, ids::dynMaxCutDb, "Dynamic Cut");
    attach (attackSlider, ids::attackDb, "Attack");
    attach (bodySlider, ids::bodyDb, "Body");
    attach (tailSlider, ids::expanderRangeDb, "Tail");
    attach (replaySlider, ids::replayLpHz, "Replay");
    attach (thresholdSlider, ids::glueThreshold, "Threshold");
    attach (glueSlider, ids::glueBlend, "Glue");
    attach (driveSlider, ids::driveDb, "Drive");
    attach (clipSlider, ids::clipDriveDb, "Clip");
    attach (crushSlider, ids::crushReturnDb, "Crush");
    attach (bassCutSlider, ids::bassLpHz, "Bass Cutoff");
    attach (bassLevelSlider, ids::bassLevelDb, "Bass Level");
    attach (topSlider, ids::topHpHz, "Top Cutoff");
    attach (monoSlider, ids::monoAmount, "Mono");
    attach (duckSlider, ids::duckDepthDb, "Duck");
    attach (vinylSlider, ids::vinylBedDb, "Vinyl");
    attach (tickSlider, ids::tickRate, "Ticks");
    attach (hissSlider, ids::hissDb, "Hiss");
    attach (wowSlider, ids::wowCents, "Wow");
    attach (echoTimeSlider, ids::echoTimeMs, "Time");
    attach (echoFeedbackSlider, ids::echoFeedback, "Feedback");
    attach (echoReturnSlider, ids::echoReturnDb, "Echo");
    attach (spaceDecaySlider, ids::spaceDecaySec, "Decay");
    attach (spaceReturnSlider, ids::spaceReturnDb, "Space");
    attach (widthSlider, ids::width, "Width");
    attach (amountSlider, ids::amount, "Mix");
    attach (outputSlider, ids::outputDb, "Output");

    samplerBox.addItemList ({ "Off", "Crate 26", "Pad 40", "Studio 44", "Rack", "Custom" }, 1);
    routeBox.addItemList ({ "Off", "Bass Only", "Split", "Creative Split" }, 1);
    echoBox.addItemList ({ "Off", "Time", "1/8", "1/8 Dotted", "1/4", "Three Head", "Opposite" }, 1);
    spaceBox.addItemList ({ "Off", "Room", "Plate", "Spring", "Gated" }, 1);
    surface->addAndMakeVisible (samplerBox);
    surface->addAndMakeVisible (routeBox);
    surface->addAndMakeVisible (echoBox);
    surface->addAndMakeVisible (spaceBox);
    samplerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (lab.apvts, ids::samplerProfile, samplerBox);
    routeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (lab.apvts, ids::lowRoute, routeBox);
    echoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (lab.apvts, ids::echoMode, echoBox);
    spaceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (lab.apvts, ids::spaceType, spaceBox);

    auto loadNamed = [this] (juce::TextButton& button, const char* presetName)
    {
        button.onClick = [this, presetName]
        {
            for (int index = 0; index < kFactoryPresetCount; ++index)
                if (juce::String (factoryPresets()[(size_t) index].name) == presetName)
                    lab.setCurrentProgram (index);
        };
        surface->addAndMakeVisible (button);
    };
    loadNamed (fixDrumsButton, "Tight Drum Fix");
    loadNamed (fixSamplesButton, "Clear Sample Fix");
    loadNamed (lowEndButton, "Bass From Record");

    auto setupZoom = [this] (juce::TextButton& button, int percent)
    {
        button.setClickingTogglesState (false);
        button.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe0a15a));
        button.onClick = [this, percent] { setZoomPercent (percent); };
        surface->addAndMakeVisible (button);
    };
    setupZoom (zoomSmall, 50);
    setupZoom (zoomMedium, 75);
    setupZoom (zoomFull, 100);

    presetBox.setSelectedId (lab.getCurrentProgram() + 1, juce::dontSendNotification);
    setResizable (true, true);
    setResizeLimits (kPanelWidth / 2, kPanelHeight / 2, kPanelWidth, kPanelHeight);
    if (auto* bounds = getConstrainer())
        bounds->setFixedAspectRatio ((double) kPanelWidth / (double) kPanelHeight);
    const float savedZoom = (float) lab.getUiZoomPercent() / 100.0f;
    setSize (juce::roundToInt (kPanelWidth * savedZoom), juce::roundToInt (kPanelHeight * savedZoom));
    startTimerHz (15);
}

void BoomBapLabAudioProcessorEditor::configureSlider (juce::Slider& slider, const juce::String& name)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setName (name);
    styleSliderReadout (slider, look.get());
    surface->addAndMakeVisible (slider);
}

void BoomBapLabAudioProcessorEditor::paint (juce::Graphics& graphics)
{
    bbm::chassis::paintPlate (graphics, getLocalBounds());
}

void BoomBapLabAudioProcessorEditor::paintDesign (juce::Graphics& graphics)
{
    bbm::chassis::paintPlate (graphics, { 0, 0, kPanelWidth, kPanelHeight });

    graphics.setColour (kInk);
    graphics.setFont (juce::FontOptions (24.0f).withStyle ("Bold"));
    graphics.drawText ("BoomBap Lab", 28, 22, 200, 28, juce::Justification::centredLeft);

    auto drawSection = [&graphics] (juce::Rectangle<int> area, const juce::String& title)
    {
        bbm::chassis::paintCard (graphics, area, kBrass);
        graphics.setColour (kInk);
        graphics.setFont (juce::FontOptions (14.0f));
        graphics.drawText (title, area.getX() + 56, area.getY() + 8, area.getWidth() - 68, 20, juce::Justification::centredLeft);
    };

    auto bounds = juce::Rectangle<int> (0, 0, kPanelWidth, kPanelHeight).reduced (16);
    bounds.removeFromTop (72);
    auto top = bounds.removeFromTop (430);
    bounds.removeFromTop (46);
    drawSection (columnBox (top, 0, 4), "Repair");
    drawSection (columnBox (top, 1, 4), "Sampler");
    drawSection (columnBox (top, 2, 4), "Dynamics");
    drawSection (columnBox (top, 3, 4), "Bass");
    drawSection (columnBox (bounds, 0, 4), "Texture");
    drawSection (columnBox (bounds, 1, 4), "Echo");
    drawSection (columnBox (bounds, 2, 4), "Space");
    drawSection (columnBox (bounds, 3, 4), "Output");
}

void BoomBapLabAudioProcessorEditor::setZoomPercent (int percent)
{
    lab.setUiZoomPercent (percent);
    const float scale = (float) lab.getUiZoomPercent() / 100.0f;
    setSize (juce::roundToInt (kPanelWidth * scale), juce::roundToInt (kPanelHeight * scale));
}

void BoomBapLabAudioProcessorEditor::syncZoomButtons()
{
    const int percent = lab.getUiZoomPercent();
    auto mark = [percent] (juce::TextButton& button, int step)
    {
        button.setToggleState (std::abs (percent - step) <= 4, juce::dontSendNotification);
    };
    mark (zoomSmall, 50);
    mark (zoomMedium, 75);
    mark (zoomFull, 100);
}

void BoomBapLabAudioProcessorEditor::resized()
{
    const float scale = juce::jlimit (0.5f, 1.0f, (float) getWidth() / (float) kPanelWidth);
    lab.setUiZoomPercent (juce::roundToInt (scale * 100.0f));
    surface->setBounds (0, 0, kPanelWidth, kPanelHeight);
    surface->setTransform (juce::AffineTransform::scale (scale));
    syncZoomButtons();
}

void BoomBapLabAudioProcessorEditor::layoutDesign()
{
    auto header = juce::Rectangle<int> (0, 0, kPanelWidth, kPanelHeight).reduced (16).removeFromTop (108);
    auto titleRow = header.removeFromTop (48);
    titleRow.removeFromLeft (210);
    updateBadge.setBounds (titleRow.removeFromLeft (176).reduced (6, 8));
    levelMatch.setBounds (titleRow.removeFromLeft (140).reduced (6, 8));
    auto roles = titleRow.removeFromRight (360);
    busButton.setBounds (roles.removeFromRight (78).reduced (3, 8));
    bassButton.setBounds (roles.removeFromRight (78).reduced (3, 8));
    samplesButton.setBounds (roles.removeFromRight (96).reduced (3, 8));
    drumsButton.setBounds (roles.removeFromRight (84).reduced (3, 8));
    presetBox.setBounds (header.reduced (2, 4));
    presetBox.toFront (false);

    auto body = juce::Rectangle<int> (0, 0, kPanelWidth, kPanelHeight).reduced (16);
    body.removeFromTop (124);
    auto top = body.removeFromTop (430);
    auto actions = body.removeFromTop (46);

    auto placeGrid = [] (juce::Rectangle<int> area, std::initializer_list<juce::Slider*> knobs, int columns)
    {
        const int count = (int) knobs.size();
        if (count == 0 || columns <= 0)
            return;
        const int rows = (count + columns - 1) / columns;
        const int cellWidth = area.getWidth() / columns;
        const int cellHeight = area.getHeight() / rows;
        int index = 0;
        for (auto* knob : knobs)
        {
            const int column = index % columns;
            const int row = index / columns;
            knob->setBounds (area.getX() + column * cellWidth, area.getY() + row * cellHeight, cellWidth, cellHeight);
            ++index;
        }
    };

    auto content = [] (juce::Rectangle<int> card)
    {
        return card.reduced (8, 6).withTrimmedTop (28);
    };

    placeGrid (content (columnBox (top, 0, 4)),
               { &inputSlider, &hpSlider, &lpSlider, &shelfSlider, &bellSlider, &dynSlider, &attackSlider, &bodySlider, &tailSlider },
               3);

    auto sampler = content (columnBox (top, 1, 4));
    samplerBox.setBounds (sampler.removeFromTop (32).reduced (6, 2));
    placeGrid (sampler, { &replaySlider }, 1);

    auto dynamics = content (columnBox (top, 2, 4));
    auto learnRow = dynamics.removeFromBottom (36);
    placeGrid (dynamics, { &thresholdSlider, &glueSlider, &driveSlider, &clipSlider, &crushSlider }, 3);
    learnButton.setBounds (learnRow.reduced (8, 4).withWidth (120));

    auto bass = content (columnBox (top, 3, 4));
    routeBox.setBounds (bass.removeFromTop (32).reduced (6, 2));
    placeGrid (bass, { &bassCutSlider, &bassLevelSlider, &topSlider, &monoSlider, &duckSlider }, 3);

    fixDrumsButton.setBounds (actions.removeFromLeft (132).reduced (4, 8));
    fixSamplesButton.setBounds (actions.removeFromLeft (148).reduced (4, 8));
    lowEndButton.setBounds (actions.removeFromLeft (120).reduced (4, 8));
    auto zoom = actions.removeFromRight (198);
    const int zoomWidth = zoom.getWidth() / 3;
    zoomSmall.setBounds (zoom.removeFromLeft (zoomWidth).reduced (4, 8));
    zoomMedium.setBounds (zoom.removeFromLeft (zoomWidth).reduced (4, 8));
    zoomFull.setBounds (zoom.reduced (4, 8));

    placeGrid (content (columnBox (body, 0, 4)), { &vinylSlider, &tickSlider, &hissSlider, &wowSlider }, 2);

    auto echo = content (columnBox (body, 1, 4));
    echoBox.setBounds (echo.removeFromTop (32).reduced (6, 2));
    placeGrid (echo, { &echoTimeSlider, &echoFeedbackSlider, &echoReturnSlider }, 3);

    auto space = content (columnBox (body, 2, 4));
    spaceBox.setBounds (space.removeFromTop (32).reduced (6, 2));
    placeGrid (space, { &spaceDecaySlider, &spaceReturnSlider }, 2);

    auto output = content (columnBox (body, 3, 4));
    auto readout = output.removeFromBottom (56);
    placeGrid (output, { &widthSlider, &amountSlider, &outputSlider }, 3);
    sidechainLabel.setBounds (readout.removeFromTop (22).reduced (8, 0));
    meterLabel.setBounds (readout.reduced (8, 0));
    sidechainLabel.setColour (juce::Label::textColourId, kMuted);
    meterLabel.setColour (juce::Label::textColourId, kCream);
}

void BoomBapLabAudioProcessorEditor::timerCallback()
{
    const int wanted = lab.getCurrentProgram() + 1;
    if (! presetBox.isPopupActive() && presetBox.getSelectedId() != wanted)
        presetBox.setSelectedId (wanted, juce::dontSendNotification);

    const float reduction = lab.gainReductionDb.load();
    const float peak = lab.outputPeakLinear.load();
    meterLabel.setText ("Glue " + juce::String (reduction, 1) + " dB\nPeak "
                            + juce::String (juce::Decibels::gainToDecibels (peak, -100.0f), 1) + " dB",
                        juce::dontSendNotification);
    const bool sidechain = lab.isSidechainActive();
    sidechainLabel.setColour (juce::Label::textColourId, sidechain ? kBrass : kMuted);
    sidechainLabel.setText (sidechain ? "Sidechain in" : "Sidechain idle", juce::dontSendNotification);
}

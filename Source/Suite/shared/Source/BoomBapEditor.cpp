#include "boombap/BoomBapEditor.h"
#include "../../../UI/Chassis.h"
#include "../../../UI/Theme.h"

namespace boombap
{

class SuiteLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SuiteLookAndFeel()
    {
        setColour (juce::Slider::rotarySliderFillColourId, bbm::theme::copper());
        setColour (juce::Slider::textBoxTextColourId, bbm::theme::text());
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, bbm::theme::text());
        setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
        setColour (juce::ComboBox::textColourId, bbm::theme::text());
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff4a4038));
        setColour (juce::ComboBox::arrowColourId, bbm::theme::copper());
        setColour (juce::PopupMenu::backgroundColourId, bbm::theme::panel());
        setColour (juce::PopupMenu::textColourId, bbm::theme::text());
        setColour (juce::PopupMenu::highlightedBackgroundColourId, bbm::theme::copper());
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff1a120c));
        setColour (juce::TextButton::buttonColourId, bbm::theme::raised());
        setColour (juce::TextButton::buttonOnColourId, bbm::theme::copper());
        setColour (juce::TextButton::textColourOffId, bbm::theme::text());
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a120c));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        const float angle = startAngle + pos * (endAngle - startAngle);
        bbm::chassis::paintKnob (g, { (float) x, (float) y, (float) width, (float) height },
                                 angle, startAngle, endAngle, bbm::theme::copper());
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.f);
        const bool on = button.getToggleState();
        auto fill = on ? bbm::theme::copper() : juce::Colour (0xff2a241f);
        if (highlighted)
            fill = fill.brighter (0.08f);
        if (down)
            fill = fill.darker (0.12f);
        g.setColour (fill);
        g.fillRoundedRectangle (bounds, 8.f);
        g.setColour (on ? bbm::theme::copper().brighter (0.25f) : juce::Colour (0xff4a4038));
        g.drawRoundedRectangle (bounds, 8.f, 1.f);
    }
};

class BoomBapEditor::MomentaryButton : public juce::TextButton
{
public:
    using juce::TextButton::TextButton;

    void mouseDown (const juce::MouseEvent& event) override
    {
        setToggleState (true, juce::sendNotificationSync);
        juce::TextButton::mouseDown (event);
    }

    void mouseUp (const juce::MouseEvent& event) override
    {
        juce::TextButton::mouseUp (event);
        setToggleState (false, juce::sendNotificationSync);
    }
};

BoomBapEditor::BoomBapEditor (BoomBapProcessor& proc)
    : AudioProcessorEditor (proc),
      processor (proc),
      lookAndFeel (std::make_unique<SuiteLookAndFeel>())
{
    setLookAndFeel (lookAndFeel.get());
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (900, 640, 2200, 1500);
    setSize (1040, 760);

    title.setText (processor.getName(), juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (18.f)));
    title.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (title);

    const int presetCount = std::max (1, processor.getNumFactoryPresets());
    presetCaption.setText ("PRESET", juce::dontSendNotification);
    presetCaption.setJustificationType (juce::Justification::centred);
    presetCaption.setFont (juce::Font (juce::FontOptions (12.f)));
    presetCaption.setColour (juce::Label::textColourId, bbm::theme::muted());
    addAndMakeVisible (presetCaption);

    presetKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    presetKnob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 190, 22);
    presetKnob.textFromValueFunction = [this] (double value)
    {
        const int index = (int) std::lround (value);
        const auto name = processor.getFactoryPresetName (index);
        return name.isEmpty() ? juce::String (index + 1) : name;
    };
    presetKnob.valueFromTextFunction = [this] (const juce::String& text)
    {
        for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
            if (processor.getFactoryPresetName (i).equalsIgnoreCase (text))
                return (double) i;
        return presetKnob.getValue();
    };
    presetKnob.setRange (0.0, (double) (presetCount - 1), 1.0);
    presetKnob.setValue ((double) std::max (0, processor.getFactoryPresetIndex()), juce::dontSendNotification);
    presetKnob.onValueChange = [this]
    {
        if (updatingPreset)
            return;
        processor.setFactoryPreset ((int) std::lround (presetKnob.getValue()), true);
    };
    presetKnob.setTooltip ("Turn to load a factory preset.");
    addAndMakeVisible (presetKnob);

    bypassButton.setClickingTogglesState (true);
    addAndMakeVisible (bypassButton);
    levelMatchButton.setClickingTogglesState (true);
    levelMatchButton.setTooltip ("Keep the effect as loud as the dry signal. Input and Output still change the level.");
    addAndMakeVisible (levelMatchButton);
    levelMatchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "levelMatch", levelMatchButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "bypass", bypassButton);

    buildControls();
    startTimerHz (30);
    resized();
}

BoomBapEditor::~BoomBapEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BoomBapEditor::buildControls()
{
    for (auto* parameter : processor.getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);
        if (ranged == nullptr)
            continue;

        const auto id = ranged->getParameterID();

        if (id == "bypass" || id == "levelMatch")
            continue;

        if (auto* button = dynamic_cast<juce::AudioParameterBool*> (parameter))
        {
            if (id == "throw")
            {
                throwButton = std::make_unique<MomentaryButton> ("Throw");
                throwButton->setClickingTogglesState (false);
                addAndMakeVisible (*throwButton);
                throwAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                    processor.apvts, id, *throwButton);
            }
            else
            {
                engageButton = std::make_unique<juce::TextButton> (button->getName (24));
                engageButton->setClickingTogglesState (true);
                addAndMakeVisible (*engageButton);
                engageAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                    processor.apvts, id, *engageButton);
            }
            continue;
        }

        auto cell = std::make_unique<Cell>();
        cell->id = id;
        juce::String caption = parameter->getName (24);
        if (id == "input")
            caption = "INPUT";
        else if (id == "mix")
            caption = "MIX";
        else if (id == "output")
            caption = "MASTER";
        cell->label.setText (caption, juce::dontSendNotification);
        cell->label.setJustificationType (juce::Justification::centred);
        cell->label.setFont (juce::Font (juce::FontOptions (12.f)));
        cell->label.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (cell->label);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (parameter))
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList (choice->getAllValueStrings(), 1);
            addAndMakeVisible (*box);
            choiceAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
                processor.apvts, id, *box));
            cell->control = box.get();
            choices.push_back (std::move (box));
        }
        else if (dynamic_cast<juce::AudioParameterFloat*> (parameter) != nullptr)
        {
            auto slider = std::make_unique<juce::Slider>();
            slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
            addAndMakeVisible (*slider);
            sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                processor.apvts, id, *slider));
            cell->control = slider.get();
            sliders.push_back (std::move (slider));
        }

        cells.push_back (std::move (cell));
    }
}

void BoomBapEditor::visibilityChanged()
{
    if (isShowing() && getWidth() > 0)
        resized();
}

void BoomBapEditor::paint (juce::Graphics& g)
{
    bbm::chassis::paintPlate (g, getLocalBounds());
    bbm::chassis::paintCard (g, blendArea);

    g.setColour (bbm::theme::raised());
    g.fillRoundedRectangle (meterArea.toFloat(), 3.f);

    const float amount = juce::jlimit (0.f, 1.f, peakShown);
    if (amount > 0.f && meterArea.getWidth() > 0)
    {
        auto filled = meterArea.toFloat();
        filled.setWidth (filled.getWidth() * amount);
        g.setColour (amount > 0.92f ? bbm::theme::warn() : bbm::theme::copper());
        g.fillRoundedRectangle (filled, 3.f);
    }

    g.setColour (bbm::theme::muted());
    g.setFont (juce::Font (juce::FontOptions (11.f)));
    g.drawText ("Output", meterArea.reduced (6, 0), juce::Justification::centredLeft);
}

void BoomBapEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (6);
    auto header = area.removeFromTop (40);
    title.setBounds (header.removeFromLeft (280));

    auto buttons = header.removeFromRight (340);
    juce::Component* extras[2] = { engageButton.get(), throwButton.get() };
    for (auto* extra : extras)
    {
        if (extra != nullptr)
            extra->setBounds (buttons.removeFromRight (84).reduced (4, 0));
    }
    levelMatchButton.setBounds (buttons.removeFromRight (124).reduced (4, 0));
    bypassButton.setBounds (buttons.removeFromRight (88).reduced (4, 0));

    area.removeFromTop (8);
    meterArea = area.removeFromBottom (18);
    area.removeFromBottom (8);

    Cell* driveCells[3] = {};
    std::vector<Cell*> rest;
    for (auto& cell : cells)
    {
        if (cell->id == "input")
            driveCells[0] = cell.get();
        else if (cell->id == "mix")
            driveCells[1] = cell.get();
        else if (cell->id == "output")
            driveCells[2] = cell.get();
        else
            rest.push_back (cell.get());
    }

    auto place = [] (juce::Component* control, juce::Label* label, juce::Rectangle<int> slot, int maxSide)
    {
        if (control == nullptr)
            return;

        slot = slot.reduced (8, 4);
        if (label != nullptr)
            label->setBounds (slot.removeFromBottom (18));
        if (dynamic_cast<juce::ComboBox*> (control) != nullptr)
            control->setBounds (slot.withSizeKeepingCentre (juce::jmax (40, slot.getWidth() - 8), 32));
        else
        {
            const int side = juce::jmin (slot.getWidth(), slot.getHeight(), maxSide);
            control->setBounds (slot.withSizeKeepingCentre (side, side));
        }
    };

    const int blendH = juce::jlimit (200, 280, rest.empty() ? area.getHeight() : area.getHeight() / 2);
    blendArea = area.removeFromTop (blendH).reduced (4, 0);
    auto blend = blendArea;
    const int blendW = std::max (1, blend.getWidth() / 4);
    place (&presetKnob, &presetCaption, blend.removeFromLeft (blendW), 240);
    for (auto* cell : driveCells)
    {
        if (cell == nullptr)
            continue;
        place (cell->control, &cell->label, blend.removeFromLeft (blendW), 240);
    }

    area.removeFromTop (8);
    if (rest.empty())
        return;

    const int columns = juce::jmax (1, juce::jmin ((int) rest.size(), juce::jmax (1, area.getWidth() / 150)));
    const int rows = ((int) rest.size() + columns - 1) / columns;
    const int cellW = area.getWidth() / columns;
    const int cellH = juce::jmin (210, area.getHeight() / rows);
    const int gridH = cellH * rows;
    auto grid = area.withSizeKeepingCentre (area.getWidth(), gridH);

    for (int i = 0; i < (int) rest.size(); ++i)
    {
        auto bounds = juce::Rectangle<int> (grid.getX() + (i % columns) * cellW,
                                             grid.getY() + (i / columns) * cellH,
                                             cellW, cellH);
        place (rest[(size_t) i]->control, &rest[(size_t) i]->label, bounds, 200);
    }
}

void BoomBapEditor::timerCallback()
{
    for (auto& cell : cells)
    {
        if (cell->id == "input" && cell->control != nullptr && cell->control->getWidth() <= 0 && getWidth() > 0)
        {
            resized();
            break;
        }
    }

    const int index = processor.getFactoryPresetIndex();
    if (index >= 0 && index != (int) std::lround (presetKnob.getValue()))
    {
        updatingPreset = true;
        presetKnob.setValue ((double) index, juce::dontSendNotification);
        presetKnob.updateText();
        updatingPreset = false;
    }

    const float nextPeak = processor.getPeak() * 0.97f + peakShown * 0.0f;
    peakShown *= 0.86f;
    peakShown = std::max (peakShown, nextPeak);
    repaint();
}

} // namespace boombap

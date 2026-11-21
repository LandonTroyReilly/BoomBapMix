#include "boombap/BoomBapEditor.h"
#include "../../../UI/Chassis.h"
#include "../../../UI/LookAndFeel.h"
#include "../../../UI/Theme.h"

namespace boombap
{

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
      lookAndFeel (std::make_unique<BoomLookAndFeel>())
{
    setLookAndFeel (lookAndFeel.get());
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (900, 640, 2200, 1500);
    setSize (1040, 760);

    loopPanel = processor.getName().containsIgnoreCase ("loop");
    title.setText (processor.getName(), juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (20.f).withStyle ("Bold")));
    title.setJustificationType (juce::Justification::centredLeft);
    title.setMinimumHorizontalScale (0.6f);
    title.setColour (juce::Label::textColourId, bbm::theme::ink());
    title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (title);
    addAndMakeVisible (updateBadge);

    const int presetCount = std::max (1, processor.getNumFactoryPresets());
    presetCaption.setText ("Preset", juce::dontSendNotification);
    presetCaption.setJustificationType (juce::Justification::centredLeft);
    presetCaption.setFont (juce::Font (juce::FontOptions (13.f)));
    presetCaption.setColour (juce::Label::textColourId, bbm::theme::ink());
    addAndMakeVisible (presetCaption);

    for (int i = 0; i < presetCount; ++i)
    {
        auto name = processor.getFactoryPresetName (i);
        if (name.isEmpty())
            name = juce::String (i + 1);
        presetBox.addItem (name, i + 1);
    }
    presetBox.setTextWhenNothingSelected ("Preset");
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.setSelectedId (std::max (0, processor.getFactoryPresetIndex()) + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        if (updatingPreset || presetBox.getSelectedId() <= 0)
            return;
        processor.setFactoryPreset (presetBox.getSelectedId() - 1, true);
    };
    presetBox.setTooltip ("Factory preset. The name stays in the box.");
    addAndMakeVisible (presetBox);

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
        cell->label.setColour (juce::Label::textColourId, bbm::theme::ink());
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
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 140, 22);
            slider->setColour (juce::Slider::textBoxTextColourId, bbm::theme::ink());
            slider->setColour (juce::Slider::textBoxBackgroundColourId, bbm::theme::lemon());
            slider->setColour (juce::Slider::textBoxOutlineColourId, bbm::theme::ink());
            if (loopPanel)
            {
                auto accent = bbm::theme::coral();
                if (id == "mix" || id == "late")
                    accent = bbm::theme::lemon();
                else if (id == "output" || id == "fade")
                    accent = bbm::theme::turquoise();
                else if (id == "swing")
                    accent = bbm::theme::cobalt();
                else if (id == "stop")
                    accent = bbm::theme::plum();
                slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
            }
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

    auto paintNamedCard = [&] (juce::Rectangle<int> bounds, const juce::String& name, juce::Colour accent)
    {
        if (bounds.isEmpty())
            return;
        bbm::chassis::paintCard (g, bounds, accent);
        g.setColour (bbm::theme::ink());
        g.setFont (juce::Font (juce::FontOptions (13.f)));
        g.drawText (name, bounds.getX() + 56, bounds.getY() + 6, bounds.getWidth() - 70, 18,
                    juce::Justification::centredLeft);
    };

    if (loopPanel)
    {
        paintNamedCard (phraseArea, "PHRASE", bbm::theme::lemon());
        paintNamedCard (feelArea, "FEEL", bbm::theme::turquoise());
        paintNamedCard (blendArea, "LEVEL", bbm::theme::coral());
    }
    else
    {
        bbm::chassis::paintCard (g, blendArea);
    }

    g.setColour (bbm::theme::raised());
    g.fillRoundedRectangle (meterArea.toFloat(), 3.f);
    g.setColour (bbm::theme::ink());
    g.drawRoundedRectangle (meterArea.toFloat(), 3.f, 1.4f);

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
    auto header = area.removeFromTop (48);
    auto buttons = header;
    updateBadge.setBounds (buttons.removeFromRight (156).reduced (4, 6));
    juce::Component* extras[2] = { engageButton.get(), throwButton.get() };
    for (auto* extra : extras)
    {
        if (extra != nullptr)
            extra->setBounds (buttons.removeFromRight (84).reduced (4, 4));
    }
    levelMatchButton.setBounds (buttons.removeFromRight (124).reduced (4, 4));
    bypassButton.setBounds (buttons.removeFromRight (88).reduced (4, 4));
    title.setBounds (buttons.reduced (0, 4));
    title.toFront (false);

    auto presetRow = area.removeFromTop (44);
    presetCaption.setBounds (presetRow.removeFromLeft (78).reduced (2, 8));
    presetBox.setBounds (presetRow.reduced (4, 4));
    presetBox.toFront (false);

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

    if (loopPanel)
    {
        phraseArea = area.removeFromTop (148);
        area.removeFromTop (10);
        const int blendH = juce::jlimit (170, 230, area.getHeight() / 2);
        blendArea = area.removeFromBottom (blendH);
        area.removeFromBottom (10);
        feelArea = area;

        auto content = [] (juce::Rectangle<int> card)
        {
            return card.reduced (14, 8).withTrimmedTop (24);
        };

        Cell* phraseCells[3] = {};
        Cell* feelCells[4] = {};
        for (auto* cell : rest)
        {
            if (cell->id == "mode") phraseCells[0] = cell;
            else if (cell->id == "length") phraseCells[1] = cell;
            else if (cell->id == "division") phraseCells[2] = cell;
            else if (cell->id == "swing") feelCells[0] = cell;
            else if (cell->id == "late") feelCells[1] = cell;
            else if (cell->id == "fade") feelCells[2] = cell;
            else if (cell->id == "stop") feelCells[3] = cell;
        }

        auto phrase = content (phraseArea);
        const int phraseW = std::max (1, phrase.getWidth() / 3);
        for (auto* cell : phraseCells)
        {
            if (cell == nullptr)
                continue;
            auto slot = phrase.removeFromLeft (phraseW).reduced (8, 2);
            cell->label.setBounds (slot.removeFromTop (18));
            if (cell->control != nullptr)
                cell->control->setBounds (slot.removeFromTop (36).reduced (4, 0));
        }

        auto feel = content (feelArea);
        const int feelW = std::max (1, feel.getWidth() / 4);
        for (auto* cell : feelCells)
        {
            if (cell == nullptr)
                continue;
            place (cell->control, &cell->label, feel.removeFromLeft (feelW), 180);
        }

        auto blend = content (blendArea);
        const int levelW = std::max (1, blend.getWidth() / 3);
        for (auto* cell : driveCells)
        {
            if (cell == nullptr)
                continue;
            place (cell->control, &cell->label, blend.removeFromLeft (levelW), 200);
        }
        return;
    }

    const int blendH = juce::jlimit (200, 280, rest.empty() ? area.getHeight() : area.getHeight() / 2);
    blendArea = area.removeFromTop (blendH).reduced (4, 0);
    auto blend = blendArea;
    const int blendW = std::max (1, blend.getWidth() / 3);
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
    if (index >= 0 && ! presetBox.isPopupActive() && presetBox.getSelectedId() != index + 1)
    {
        updatingPreset = true;
        presetBox.setSelectedId (index + 1, juce::dontSendNotification);
        updatingPreset = false;
    }

    const float nextPeak = processor.getPeak() * 0.97f + peakShown * 0.0f;
    peakShown *= 0.86f;
    peakShown = std::max (peakShown, nextPeak);
    repaint();
}

} // namespace boombap

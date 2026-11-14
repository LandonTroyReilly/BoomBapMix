#include "boombap/BoomBapEditor.h"

namespace boombap
{

namespace
{
const juce::Colour kBackground { 0xff12110f };
const juce::Colour kPanel { 0xff1c1a17 };
const juce::Colour kAmber { 0xffe0a045 };
const juce::Colour kText { 0xfff3eee6 };
const juce::Colour kDim { 0xff9a9186 };
}

class BoomBapEditor::LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::Label::textColourId, kText);
        setColour (juce::Slider::textBoxTextColourId, kText);
        setColour (juce::Slider::textBoxBackgroundColourId, kPanel);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::backgroundColourId, kPanel);
        setColour (juce::ComboBox::textColourId, kText);
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a342c));
        setColour (juce::ComboBox::arrowColourId, kAmber);
        setColour (juce::PopupMenu::backgroundColourId, kPanel);
        setColour (juce::PopupMenu::textColourId, kText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kAmber);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
        setColour (juce::TextButton::buttonColourId, kPanel);
        setColour (juce::TextButton::buttonOnColourId, kAmber);
        setColour (juce::TextButton::textColourOffId, kText);
        setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + position * (endAngle - startAngle);

        g.setColour (juce::Colour (0xff2a2622));
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.f, radius * 2.f);

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius - 2.f, radius - 2.f, 0.f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff3a342c));
        g.strokePath (track, juce::PathStrokeType (3.f));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius - 2.f, radius - 2.f, 0.f, startAngle, angle, true);
        g.setColour (kAmber);
        g.strokePath (value, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path needle;
        needle.addRoundedRectangle (-1.4f, -radius + 7.f, 2.8f, radius * 0.48f, 1.f);
        g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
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
      lookAndFeel (std::make_unique<LookAndFeel>())
{
    setLookAndFeel (lookAndFeel.get());
    setOpaque (true);
    setSize (640, 420);
    setResizable (false, false);

    title.setText (processor.getName(), juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (18.f)));
    title.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (title);

    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
        presetBox.addItem (processor.getFactoryPresetName (i), i + 1);

    presetBox.setSelectedItemIndex (processor.getFactoryPresetIndex(), juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        if (updatingPreset)
            return;

        const int index = presetBox.getSelectedItemIndex();
        if (index >= 0)
            processor.setFactoryPreset (index, true);
    };
    addAndMakeVisible (presetBox);

    bypassButton.setClickingTogglesState (true);
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "bypass", bypassButton);

    buildControls();
    startTimerHz (30);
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

        if (id == "bypass")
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
        cell->label.setText (parameter->getName (24), juce::dontSendNotification);
        cell->label.setJustificationType (juce::Justification::centred);
        cell->label.setFont (juce::Font (juce::FontOptions (12.f)));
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

void BoomBapEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackground);
    g.setColour (kAmber);
    g.fillRect (0, 0, getWidth(), 3);

    g.setColour (juce::Colour (0xff2a2622));
    g.fillRoundedRectangle (meterArea.toFloat(), 3.f);

    const float amount = juce::jlimit (0.f, 1.f, peakShown);
    if (amount > 0.f && meterArea.getWidth() > 0)
    {
        auto filled = meterArea.toFloat();
        filled.setWidth (filled.getWidth() * amount);
        g.setColour (amount > 0.92f ? juce::Colour (0xffd25b4a) : kAmber);
        g.fillRoundedRectangle (filled, 3.f);
    }

    g.setColour (kDim);
    g.setFont (juce::Font (juce::FontOptions (11.f)));
    g.drawText ("Output", meterArea.reduced (6, 0), juce::Justification::centredLeft);
}

void BoomBapEditor::resized()
{
    auto area = getLocalBounds().reduced (14);
    area.removeFromTop (4);
    auto header = area.removeFromTop (32);

    title.setBounds (header.removeFromLeft (210));

    juce::Component* extras[2] = { engageButton.get(), throwButton.get() };
    for (auto* extra : extras)
    {
        if (extra != nullptr)
            extra->setBounds (header.removeFromRight (84).reduced (4, 2));
    }

    bypassButton.setBounds (header.removeFromRight (84).reduced (4, 2));
    presetBox.setBounds (header.reduced (8, 2));

    area.removeFromTop (10);
    meterArea = area.removeFromBottom (18);
    area.removeFromBottom (10);

    const int count = (int) cells.size();
    if (count == 0)
        return;

    const int columns = count <= 7 ? count : (count + 1) / 2;
    const int rows = (count + columns - 1) / columns;
    const int cellW = area.getWidth() / columns;
    const int cellH = area.getHeight() / std::max (1, rows);

    for (int i = 0; i < count; ++i)
    {
        auto bounds = juce::Rectangle<int> (area.getX() + (i % columns) * cellW,
                                             area.getY() + (i / columns) * cellH,
                                             cellW, cellH).reduced (4, 2);
        cells[(size_t) i]->label.setBounds (bounds.removeFromTop (16));
        if (cells[(size_t) i]->control != nullptr)
            cells[(size_t) i]->control->setBounds (bounds);
    }
}

void BoomBapEditor::timerCallback()
{
    const int index = processor.getFactoryPresetIndex();
    if (index >= 0 && index != presetBox.getSelectedItemIndex())
    {
        updatingPreset = true;
        presetBox.setSelectedItemIndex (index, juce::dontSendNotification);
        updatingPreset = false;
    }

    const float nextPeak = processor.getPeak() * 0.97f + peakShown * 0.0f;
    peakShown *= 0.86f;
    peakShown = std::max (peakShown, nextPeak);
    repaint();
}

} // namespace boombap

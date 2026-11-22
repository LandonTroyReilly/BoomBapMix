#include "LookAndFeel.h"
#include "Chassis.h"
#include "Theme.h"

BoomLookAndFeel::BoomLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, bbm::theme::coral());
    setColour (juce::Slider::rotarySliderOutlineColourId, bbm::theme::ink());
    setColour (juce::Slider::thumbColourId, bbm::theme::ink());
    setColour (juce::Slider::textBoxTextColourId, bbm::theme::ink());
    setColour (juce::Slider::textBoxBackgroundColourId, bbm::theme::lemon());
    setColour (juce::Slider::textBoxOutlineColourId, bbm::theme::ink());
    setColour (juce::Slider::textBoxHighlightColourId, bbm::theme::coral().withAlpha (0.45f));
    setColour (juce::Label::textColourId, bbm::theme::ink());
    setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
    setColour (juce::ComboBox::textColourId, bbm::theme::ink());
    setColour (juce::ComboBox::outlineColourId, bbm::theme::ink());
    setColour (juce::ComboBox::arrowColourId, bbm::theme::ink());
    setColour (juce::PopupMenu::backgroundColourId, bbm::theme::paper());
    setColour (juce::PopupMenu::textColourId, bbm::theme::ink());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, bbm::theme::lemon());
    setColour (juce::PopupMenu::highlightedTextColourId, bbm::theme::ink());
    setColour (juce::TextButton::buttonColourId, bbm::theme::raised());
    setColour (juce::TextButton::buttonOnColourId, bbm::theme::coral());
    setColour (juce::TextButton::textColourOffId, bbm::theme::ink());
    setColour (juce::TextButton::textColourOnId, bbm::theme::ink());
    setColour (juce::ScrollBar::thumbColourId, bbm::theme::ink());
    setColour (juce::ScrollBar::trackColourId, bbm::theme::panel());
    setColour (juce::TooltipWindow::backgroundColourId, bbm::theme::paper());
    setColour (juce::TooltipWindow::textColourId, bbm::theme::ink());
    setColour (juce::TooltipWindow::outlineColourId, bbm::theme::ink());
    setColour (juce::TextEditor::backgroundColourId, bbm::theme::raised());
    setColour (juce::TextEditor::textColourId, bbm::theme::ink());
    setColour (juce::TextEditor::outlineColourId, bbm::theme::ink());
    setColour (juce::CaretComponent::caretColourId, bbm::theme::coral());
}

void BoomLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                        float startAngle, float endAngle, juce::Slider& slider)
{
    const float angle = startAngle + pos * (endAngle - startAngle);
    auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    if (! slider.isEnabled())
        accent = accent.withMultipliedAlpha (0.4f);
    const int detents = (int) slider.getProperties()["detents"];
    bbm::chassis::paintKnob (g, { (float) x, (float) y, (float) width, (float) height },
                             angle, startAngle, endAngle, accent, detents);
    if (slider.hasKeyboardFocus (true))
    {
        g.setColour (bbm::theme::cobalt());
        g.drawRoundedRectangle (juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.f), 12.f, 2.f);
    }
}

void BoomLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.f);
    const bool on = button.getToggleState();
    const auto lamp = button.getProperties()["lamp"].toString();
    auto lit = bbm::theme::coral();
    if (lamp == "green")
        lit = bbm::theme::grass();
    else if (lamp == "red")
        lit = bbm::theme::warn();
    else if (lamp == "amber")
        lit = bbm::theme::lemon();
    auto fill = on ? lit : bbm::theme::raised();
    if (! button.isEnabled())
        fill = fill.withMultipliedAlpha (0.45f);
    else if (highlighted)
        fill = fill.brighter (0.08f);
    if (down)
        fill = fill.darker (0.08f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 8.f);
    g.setColour (on ? bbm::theme::ink() : bbm::theme::ink().withAlpha (0.85f));
    g.drawRoundedRectangle (bounds, 8.f, on ? 2.2f : 1.5f);
    if (button.hasKeyboardFocus (true))
    {
        g.setColour (bbm::theme::cobalt());
        g.drawRoundedRectangle (bounds.expanded (2.f), 10.f, 2.f);
    }
}

void BoomLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0.f, 0.f, (float) width, (float) height).reduced (0.5f);
    g.setColour (box.isEnabled() ? bbm::theme::raised() : bbm::theme::panel());
    g.fillRoundedRectangle (bounds, 8.f);
    g.setColour (box.hasKeyboardFocus (true) ? bbm::theme::cobalt() : bbm::theme::ink());
    g.drawRoundedRectangle (bounds, 8.f, box.hasKeyboardFocus (true) ? 2.2f : 1.5f);

    juce::Path arrow;
    const float cx = (float) width - 14.f;
    const float cy = (float) height * 0.5f;
    arrow.startNewSubPath (cx - 4.f, cy - 2.f);
    arrow.lineTo (cx + 4.f, cy - 2.f);
    arrow.lineTo (cx, cy + 3.f);
    arrow.closeSubPath();
    g.setColour (bbm::theme::ink());
    g.fillPath (arrow);
}

void BoomLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, juce::jmax (20, box.getWidth() - 32), box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setMinimumHorizontalScale (0.85f);
    label.setColour (juce::Label::textColourId, bbm::theme::ink());
    label.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
}

void BoomLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (bbm::theme::paper());
    g.setColour (bbm::theme::ink());
    g.drawRect (0, 0, width, height, 2);
}

void BoomLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    g.setColour (bbm::theme::paper());
    g.fillRoundedRectangle (0.f, 0.f, (float) width, (float) height, 8.f);
    g.setColour (bbm::theme::ink());
    g.drawRoundedRectangle (1.f, 1.f, (float) width - 2.f, (float) height - 2.f, 8.f, 1.6f);
    g.setFont (juce::Font (juce::FontOptions (13.f)));
    g.drawFittedText (text, 8, 4, width - 16, height - 8, juce::Justification::centredLeft, 4);
}

void BoomLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                                     bool vertical, int thumbStart, int thumbSize, bool mouseOver, bool mouseDown)
{
    g.setColour (bbm::theme::panel());
    g.fillRoundedRectangle ((float) x, (float) y, (float) width, (float) height, 4.f);
    g.setColour (mouseDown ? bbm::theme::coral() : (mouseOver ? bbm::theme::turquoise() : bbm::theme::ink()));
    if (vertical)
        g.fillRoundedRectangle ((float) x + 1.f, (float) thumbStart, (float) width - 2.f, (float) thumbSize, 4.f);
    else
        g.fillRoundedRectangle ((float) thumbStart, (float) y + 1.f, (float) thumbSize, (float) height - 2.f, 4.f);
}

juce::Font BoomLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (13.f));
}

juce::Font BoomLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (15.f));
}

juce::Font BoomLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (13.f));
}

namespace
{
class ReadoutLabel : public juce::Label
{
public:
    ReadoutLabel()
    {
        setJustificationType (juce::Justification::centred);
        setKeyboardType (juce::TextInputTarget::decimalKeyboard);
        setFont (juce::Font (juce::FontOptions (13.f)));
        setMinimumHorizontalScale (0.55f);
        setColour (juce::Label::textColourId, bbm::theme::ink());
        setColour (juce::Label::backgroundColourId, bbm::theme::paper());
        setColour (juce::Label::outlineColourId, bbm::theme::ink());
        setColour (juce::Label::textWhenEditingColourId, bbm::theme::ink());
        setColour (juce::TextEditor::textColourId, bbm::theme::ink());
        setColour (juce::TextEditor::backgroundColourId, bbm::theme::paper());
        setColour (juce::TextEditor::highlightColourId, bbm::theme::lemon());
        setColour (juce::TextEditor::highlightedTextColourId, bbm::theme::ink());
        setColour (juce::TextEditor::outlineColourId, bbm::theme::ink());
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (bbm::theme::paper());
        g.fillRoundedRectangle (bounds, 4.f);
        g.setColour (bbm::theme::ink());
        g.drawRoundedRectangle (bounds, 4.f, 1.2f);
        if (isBeingEdited())
            return;
        g.setFont (juce::Font (juce::FontOptions (13.f)));
        g.drawFittedText (getText(), getLocalBounds().reduced (4, 1), juce::Justification::centred, 1, 0.55f);
    }
};
}

juce::Label* BoomLookAndFeel::createSliderTextBox (juce::Slider&)
{
    return new ReadoutLabel();
}

void BoomLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr || label.getProperties()["readout"])
    {
        auto bounds = label.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (bbm::theme::paper());
        g.fillRoundedRectangle (bounds, 4.f);
        g.setColour (bbm::theme::ink());
        g.drawRoundedRectangle (bounds, 4.f, 1.2f);
        if (! label.isBeingEdited())
        {
            g.setFont (juce::Font (juce::FontOptions (13.f)));
            g.drawFittedText (label.getText(), label.getLocalBounds().reduced (4, 1), juce::Justification::centred, 1, 0.55f);
        }
        return;
    }

    juce::LookAndFeel_V4::drawLabel (g, label);
}

juce::Slider::SliderLayout BoomLookAndFeel::getSliderLayout (juce::Slider& slider)
{
    auto layout = juce::LookAndFeel_V4::getSliderLayout (slider);
    if (slider.getTextBoxPosition() != juce::Slider::TextBoxBelow || slider.getTextBoxHeight() <= 0)
        return layout;

    auto bounds = slider.getLocalBounds();
    const int height = juce::jlimit (18, 24, juce::jmax (18, bounds.getHeight() / 5));
    if (bounds.getHeight() <= height + 12)
        return layout;

    layout.textBoxBounds = bounds.removeFromBottom (height).reduced (2, 1);
    layout.sliderBounds = bounds.reduced (0, 2);
    return layout;
}

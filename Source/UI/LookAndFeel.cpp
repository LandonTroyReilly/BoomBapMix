#include "LookAndFeel.h"
#include "Chassis.h"
#include "Theme.h"

BoomLookAndFeel::BoomLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, bbm::theme::copper());
    setColour (juce::Slider::rotarySliderOutlineColourId, bbm::theme::border());
    setColour (juce::Slider::thumbColourId, bbm::theme::text());
    setColour (juce::Slider::textBoxTextColourId, bbm::theme::text());
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, bbm::theme::copper().withAlpha (0.35f));
    setColour (juce::Label::textColourId, bbm::theme::text());
    setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
    setColour (juce::ComboBox::textColourId, bbm::theme::text());
    setColour (juce::ComboBox::outlineColourId, bbm::theme::border());
    setColour (juce::ComboBox::arrowColourId, bbm::theme::copper());
    setColour (juce::PopupMenu::backgroundColourId, bbm::theme::panel());
    setColour (juce::PopupMenu::textColourId, bbm::theme::text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, bbm::theme::copper().withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff1a1612));
    setColour (juce::TextButton::buttonColourId, bbm::theme::raised());
    setColour (juce::TextButton::buttonOnColourId, bbm::theme::copper());
    setColour (juce::TextButton::textColourOffId, bbm::theme::text());
    setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a120c));
    setColour (juce::ScrollBar::thumbColourId, bbm::theme::border());
}

void BoomLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                        float startAngle, float endAngle, juce::Slider&)
{
    const float angle = startAngle + pos * (endAngle - startAngle);
    bbm::chassis::paintKnob (g, { (float) x, (float) y, (float) width, (float) height },
                             angle, startAngle, endAngle, bbm::theme::copper());
}

void BoomLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.f);
    const bool on = button.getToggleState();
    auto fill = on ? bbm::theme::copper() : juce::Colour (0xff2a241f);
    if (! button.isEnabled())
        fill = fill.withMultipliedAlpha (0.45f);
    else if (highlighted)
        fill = fill.brighter (0.08f);
    if (down)
        fill = fill.darker (0.12f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 8.f);
    g.setColour (on ? bbm::theme::copper().brighter (0.25f) : juce::Colour (0xff4a4038));
    g.drawRoundedRectangle (bounds, 8.f, 1.f);
}

void BoomLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0.f, 0.f, (float) width, (float) height).reduced (0.5f);
    g.setColour (juce::Colour (0xff2a241f));
    g.fillRoundedRectangle (bounds, 7.f);
    g.setColour (juce::Colour (0xff4a4038));
    g.drawRoundedRectangle (bounds, 7.f, 1.f);

    juce::Path arrow;
    const float cx = (float) width - 14.f;
    const float cy = (float) height * 0.5f;
    arrow.addTriangle (cx - 4.f, cy - 2.f, cx + 4.f, cy - 2.f, cx, cy + 3.f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

juce::Font BoomLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (13.f));
}

juce::Font BoomLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (14.f));
}

juce::Font BoomLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (13.f));
}

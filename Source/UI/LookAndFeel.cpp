#include "LookAndFeel.h"
#include "Theme.h"

BoomLookAndFeel::BoomLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, bbm::theme::copper());
    setColour (juce::Slider::rotarySliderOutlineColourId, bbm::theme::border());
    setColour (juce::Slider::thumbColourId, bbm::theme::text());
    setColour (juce::Label::textColourId, bbm::theme::text());
    setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
    setColour (juce::ComboBox::textColourId, bbm::theme::text());
    setColour (juce::ComboBox::outlineColourId, bbm::theme::border());
    setColour (juce::ComboBox::arrowColourId, bbm::theme::copper());
    setColour (juce::PopupMenu::backgroundColourId, bbm::theme::panel());
    setColour (juce::PopupMenu::textColourId, bbm::theme::text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, bbm::theme::copper().withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId, bbm::theme::background());
    setColour (juce::TextButton::buttonColourId, bbm::theme::raised());
    setColour (juce::TextButton::buttonOnColourId, bbm::theme::copper());
    setColour (juce::TextButton::textColourOffId, bbm::theme::text());
    setColour (juce::TextButton::textColourOnId, bbm::theme::background());
    setColour (juce::ScrollBar::thumbColourId, bbm::theme::border());
}

void BoomLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                        float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (size, size);
    const auto radius = size * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    g.setColour (bbm::theme::raised());
    g.fillEllipse (bounds);
    g.setColour (bbm::theme::border());
    g.drawEllipse (bounds, 1.2f);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 3.f, radius - 3.f, 0.f, startAngle, endAngle, true);
    g.setColour (bbm::theme::border().withAlpha (0.7f));
    g.strokePath (track, juce::PathStrokeType (2.5f));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - 3.f, radius - 3.f, 0.f, startAngle, angle, true);
    g.setColour (bbm::theme::copper());
    g.strokePath (value, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRectangle (-1.1f, -radius + 8.f, 2.2f, radius * 0.42f);
    g.setColour (bbm::theme::text());
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void BoomLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& background,
                                            bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto colour = button.getToggleState() ? bbm::theme::copper() : background;
    if (highlighted)
        colour = colour.brighter (0.08f);
    if (down)
        colour = colour.darker (0.08f);
    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 8.f);
    g.setColour (button.getToggleState() ? bbm::theme::copper().brighter (0.15f) : bbm::theme::border());
    g.drawRoundedRectangle (bounds, 8.f, 1.f);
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

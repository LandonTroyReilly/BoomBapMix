#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace bbm::chassis
{

inline void paintScrew (juce::Graphics& g, float cx, float cy, float radius)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - radius + 1.1f, cy - radius + 1.6f, radius * 2.f, radius * 2.f);

    juce::ColourGradient head (juce::Colour (0xffe4ddd0), cx - radius * 0.35f, cy - radius * 0.45f,
                               juce::Colour (0xff5a554c), cx + radius * 0.45f, cy + radius * 0.55f, true);
    g.setGradientFill (head);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.f, radius * 2.f);
    g.setColour (juce::Colour (0xff2a2722));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.f, radius * 2.f, 1.f);
    g.setColour (juce::Colour (0xff1a1814).withAlpha (0.9f));
    g.drawLine (cx - radius * 0.55f, cy, cx + radius * 0.55f, cy, 1.35f);
}

inline void paintScrews (juce::Graphics&, juce::Rectangle<float>)
{
}

inline void paintPlate (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.setColour (juce::Colour (0xff12100e));
    g.fillRect (bounds);
    g.setColour (juce::Colour (0xffe0a15a));
    g.fillRect (bounds.getX(), bounds.getY(), bounds.getWidth(), 3);
}

inline void paintCard (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    if (bounds.isEmpty())
        return;

    g.setColour (juce::Colour (0xff1c1815));
    g.fillRoundedRectangle (bounds.toFloat(), 14.f);
    g.setColour (juce::Colour (0xff3a332c));
    g.drawRoundedRectangle (bounds.toFloat().reduced (0.5f), 14.f, 1.4f);
}

inline void paintKnob (juce::Graphics& g, juce::Rectangle<float> bounds, float angle,
                       float startAngle, float endAngle, juce::Colour accent)
{
    auto area = bounds.reduced (6.f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    if (radius < 4.f)
        return;

    const auto centre = area.getCentre();
    const float track = radius * 0.78f;
    const float thickness = juce::jmax (3.f, radius * 0.11f);

    juce::Path background;
    background.addCentredArc (centre.x, centre.y, track, track, 0.f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff3a332c));
    g.strokePath (background, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (angle > startAngle + 0.01f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, track, track, 0.f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float cap = radius * 0.58f;
    g.setColour (juce::Colour (0xff2a241f));
    g.fillEllipse (centre.x - cap, centre.y - cap, cap * 2.f, cap * 2.f);
    g.setColour (juce::Colour (0xff4a4038));
    g.drawEllipse (centre.x - cap, centre.y - cap, cap * 2.f, cap * 2.f, 1.2f);

    const auto pointer = centre.getPointOnCircumference (cap * 0.72f, angle);
    g.setColour (accent);
    g.drawLine (centre.x, centre.y, pointer.x, pointer.y, juce::jmax (2.f, radius * 0.06f));
}

} // namespace bbm::chassis

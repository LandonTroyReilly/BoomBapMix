#pragma once

#include "Theme.h"

#include <juce_graphics/juce_graphics.h>

namespace bbm::chassis
{

inline void paintPlate (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.setColour (theme::paper());
    g.fillRect (bounds);

    auto plate = bounds.toFloat().reduced (8.f);
    g.setColour (theme::paper().darker (0.03f));
    g.fillRoundedRectangle (plate, 22.f);
    g.setColour (theme::ink());
    g.drawRoundedRectangle (plate, 22.f, 3.2f);
    g.drawRoundedRectangle (plate.reduced (6.f), 16.f, 1.3f);
}

inline void paintCard (juce::Graphics& g, juce::Rectangle<int> bounds, juce::Colour accent = theme::coral(), bool sticker = true)
{
    if (bounds.isEmpty())
        return;

    auto card = bounds.toFloat();
    g.setColour (theme::ink().withAlpha (0.16f));
    g.fillRoundedRectangle (card.translated (3.f, 4.f), 18.f);
    g.setColour (theme::raised());
    g.fillRoundedRectangle (card, 18.f);
    g.setColour (theme::ink());
    g.drawRoundedRectangle (card.reduced (0.8f), 18.f, 2.4f);
    g.drawRoundedRectangle (card.reduced (5.f), 14.f, 1.15f);

    if (! sticker)
        return;

    auto tape = juce::Rectangle<float> (card.getX() + 14.f, card.getY() + 10.f, 34.f, 9.f);
    g.setColour (accent);
    g.fillRoundedRectangle (tape, 2.f);
    g.setColour (theme::ink());
    g.drawRoundedRectangle (tape, 2.f, 1.2f);
}

inline void paintKnob (juce::Graphics& g, juce::Rectangle<float> bounds, float angle,
                       float startAngle, float endAngle, juce::Colour accent, int detents = 0)
{
    auto area = bounds.reduced (6.f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    if (radius < 4.f)
        return;

    const auto centre = area.getCentre();
    const float track = radius * 0.78f;
    const float thickness = juce::jmax (3.4f, radius * 0.13f);
    const float wobble[8] = { 1.00f, 0.94f, 1.05f, 0.96f, 1.07f, 0.93f, 1.03f, 0.97f };

    if (detents > 1)
    {
        for (int i = 0; i < detents; ++i)
        {
            const float t = (float) i / (float) (detents - 1);
            const float tickAngle = startAngle + t * (endAngle - startAngle);
            const float length = radius * 0.12f * wobble[i % 8];
            const auto outer = centre.getPointOnCircumference (track + thickness, tickAngle);
            const auto inner = centre.getPointOnCircumference (track + thickness - length, tickAngle);
            g.setColour (theme::ink().withAlpha (i % 5 == 0 ? 0.9f : 0.45f));
            g.drawLine (inner.x, inner.y, outer.x, outer.y, i % 5 == 0 ? 1.6f : 1.f);
        }
    }

    juce::Path background;
    background.addCentredArc (centre.x, centre.y, track, track, 0.f, startAngle, endAngle, true);
    g.setColour (theme::ink().withAlpha (0.35f));
    g.strokePath (background, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (angle > startAngle + 0.01f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, track, track, 0.f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (thickness + 0.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float cap = radius * 0.56f;
    g.setColour (theme::ink().withAlpha (0.18f));
    g.fillEllipse (centre.x - cap + 1.5f, centre.y - cap + 2.f, cap * 2.f, cap * 2.f);
    g.setColour (theme::raised());
    g.fillEllipse (centre.x - cap, centre.y - cap, cap * 2.f, cap * 2.f);
    g.setColour (theme::ink());
    g.drawEllipse (centre.x - cap, centre.y - cap, cap * 2.f, cap * 2.f, 1.8f);

    const auto pointer = centre.getPointOnCircumference (cap * 0.78f, angle);
    g.setColour (theme::ink());
    g.drawLine (centre.x, centre.y, pointer.x, pointer.y, juce::jmax (2.f, radius * 0.07f));
    g.setColour (accent);
    g.fillEllipse (pointer.x - 3.f, pointer.y - 3.f, 6.f, 6.f);
}

inline void paintScrews (juce::Graphics&, juce::Rectangle<float>)
{
}

inline void paintScrew (juce::Graphics& g, float cx, float cy, float radius)
{
    g.setColour (theme::ink());
    g.drawEllipse (cx - radius, cy - radius, radius * 2.f, radius * 2.f, 1.4f);
    g.drawLine (cx - radius * 0.5f, cy, cx + radius * 0.5f, cy, 1.3f);
}

}

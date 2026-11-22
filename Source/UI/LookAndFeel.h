#pragma once

#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

inline void styleSliderReadout (juce::Slider& slider, juce::LookAndFeel* lookAndFeel)
{
    slider.setColour (juce::Slider::textBoxTextColourId, bbm::theme::ink());
    slider.setColour (juce::Slider::textBoxBackgroundColourId, bbm::theme::paper());
    slider.setColour (juce::Slider::textBoxOutlineColourId, bbm::theme::ink());
    slider.setColour (juce::Slider::textBoxHighlightColourId, bbm::theme::lemon());
    if (lookAndFeel != nullptr)
        slider.setLookAndFeel (lookAndFeel);
}

inline void releaseEditorLookAndFeel (juce::Component& component)
{
    for (int index = component.getNumChildComponents(); --index >= 0;)
        if (auto* child = component.getChildComponent (index))
            releaseEditorLookAndFeel (*child);
    component.setLookAndFeel (nullptr);
}

class BoomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BoomLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& background,
                               bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height,
                        bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                        bool isMouseOver, bool isMouseDown) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
};

#pragma once

#include "Shared/Updates/ReleaseCheck.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace boombap
{

class UpdateBadge : public juce::Component,
                    private juce::Timer
{
public:
    UpdateBadge();
    ~UpdateBadge() override;

    void paint (juce::Graphics&) override;
    void resized() override {}
    void mouseUp (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void showDrawer();

    update::Decision decision;
    bool started = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdateBadge)
};

} // namespace boombap

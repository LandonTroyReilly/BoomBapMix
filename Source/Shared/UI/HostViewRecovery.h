#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace bbm
{

// MPC (and a few other VST3 hosts) detach the plugin view and attach it again
// when you switch inserts. JUCE 9 deletes the editor on detach. On the way back
// the host can report a 0x0 size, and the new NSView is left empty because the
// wrapper swallows the editor's attempt to correct that size. A later repaint
// into that empty view does nothing, so the panel stays blank.
//
// After each attach, watch the native view for a short time. If it collapses,
// push the last real editor size back to the host and redraw once the view has pixels.
class HostViewRecovery : public juce::ComponentListener,
                         private juce::Timer
{
public:
    explicit HostViewRecovery (juce::Component& editorIn)
        : editor (editorIn)
    {
        editor.addComponentListener (this);
    }

    ~HostViewRecovery() override
    {
        stopTimer();
        editor.removeComponentListener (this);
    }

private:
    static constexpr int kMinLiveSize = 32;

    void componentParentHierarchyChanged (juce::Component&) override { arm(); }
    void componentVisibilityChanged (juce::Component&) override
    {
        if (editor.isShowing())
            arm();
    }

    void componentMovedOrResized (juce::Component&, bool, bool wasResized) override
    {
        if (repairing || ! wasResized)
            return;

        const int width = editor.getWidth();
        const int height = editor.getHeight();
        if (width >= kMinLiveSize && height >= kMinLiveSize)
        {
            goodWidth = width;
            goodHeight = height;
            return;
        }

        arm();
    }

    void arm()
    {
        ticks = 0;
        waitTicks = 0;
        healthyTicks = 0;
        didInitialLayout = false;
        startTimerHz (10);
    }

    bool componentCollapsed() const
    {
        return editor.getWidth() < kMinLiveSize || editor.getHeight() < kMinLiveSize;
    }

    bool nativeCollapsed() const
    {
        auto* peer = editor.getPeer();
        if (peer == nullptr)
            return false;

        const auto bounds = peer->getBounds();
        return bounds.getWidth() < 8 || bounds.getHeight() < 8;
    }

    void restoreView()
    {
        if (repairing)
            return;

        const juce::ScopedValueSetter<bool> guard (repairing, true);

        if (componentCollapsed() && goodWidth >= kMinLiveSize && goodHeight >= kMinLiveSize)
            editor.setSize (goodWidth, goodHeight);
        else if (! componentCollapsed())
        {
            const int width = editor.getWidth();
            const int height = editor.getHeight();
            editor.setSize (width, height - 1);
            editor.setSize (width, height);
        }

        if (auto* peer = editor.getPeer())
        {
            auto& top = peer->getComponent();
            if (top.getWidth() >= kMinLiveSize && top.getHeight() >= kMinLiveSize
                && (peer->getBounds().getWidth() < 8 || peer->getBounds().getHeight() < 8))
                peer->setBounds (top.getLocalBounds(), false);
        }
    }

    void redraw()
    {
        editor.repaint();

        if (auto* peer = editor.getPeer())
        {
            peer->getComponent().repaint();
            peer->performAnyPendingRepaintsNow();
        }
    }

    void timerCallback() override
    {
        if (editor.getPeer() == nullptr || ! editor.isShowing())
        {
            if (++waitTicks > 45)
                stopTimer();
            return;
        }

        waitTicks = 0;

        if (componentCollapsed() || nativeCollapsed())
            restoreView();

        const bool collapsed = componentCollapsed() || nativeCollapsed();
        if (! collapsed)
        {
            if (! didInitialLayout)
            {
                editor.resized();
                didInitialLayout = true;
            }
            ++healthyTicks;
        }
        else
        {
            healthyTicks = 0;
        }

        redraw();

        if (healthyTicks >= 6 || ++ticks >= 45)
            stopTimer();
    }

    juce::Component& editor;
    int goodWidth = 0;
    int goodHeight = 0;
    int ticks = 0;
    int waitTicks = 0;
    int healthyTicks = 0;
    bool repairing = false;
    bool didInitialLayout = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HostViewRecovery)
};

} // namespace bbm

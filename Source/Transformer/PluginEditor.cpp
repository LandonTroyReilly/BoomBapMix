#include "PluginProcessor.h"

#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"
#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

namespace
{
juce::String channelId (int channel, const char* leaf)
{
    return juce::String (channel == 0 ? "xfm.a." : "xfm.b.") + leaf;
}
}

class TransformerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit TransformerAudioProcessorEditor (TransformerAudioProcessor& processorIn)
        : AudioProcessorEditor (processorIn), processor (processorIn)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (1100, 620, 1900, 1200);
        setSize (1240, 680);

        title.setText ("BoomBap Transformer", juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (28.f).withStyle ("Bold")));
        title.setJustificationType (juce::Justification::centredLeft);
        title.setMinimumHorizontalScale (0.6f);
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        title.setTitle ("BoomBap Transformer");
        addAndMakeVisible (title);

        for (int i = 0; i < processor.getFactoryPresetCount(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedId (processor.getFactoryPresetIndex() + 1, juce::dontSendNotification);
        preset.onChange = [this]
        {
            if (preset.getSelectedId() > 0)
                processor.loadFactoryPreset (preset.getSelectedId() - 1);
        };
        preset.setJustificationType (juce::Justification::centredLeft);
        preset.setColour (juce::ComboBox::textColourId, bbm::theme::ink());
        preset.setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
        preset.setTitle ("Preset");
        preset.setTooltip ("Factory presets. Creative ones are labelled in the detail line.");
        addAndMakeVisible (preset);
        addAndMakeVisible (badge);

        link.setClickingTogglesState (true);
        ms.setClickingTogglesState (true);
        stepped.setClickingTogglesState (true);
        for (auto* button : { &link, &ms, &stepped })
        {
            button->setWantsKeyboardFocus (true);
            addAndMakeVisible (*button);
        }
        link.setTooltip ("Link the two channels. Turning it on copies Channel 1 onto Channel 2, then every move follows on the other side.");
        link.onClick = [this]
        {
            if (processor.apvts.getRawParameterValue ("xfm.link.enabled")->load() >= 0.5f)
                processor.mirrorLinkedChannels();
        };
        ms.setTooltip ("Process mid and side instead of left and right. Class A stays after the decode, on the real left and right.");
        ms.getProperties().set ("lamp", "amber");
        stepped.setTooltip ("Snap your own knob moves to the 41 hardware detents. Automation stays smooth.");

        linkAttachment = std::make_unique<ButtonAttachment> (processor.apvts, "xfm.link.enabled", link);
        msAttachment = std::make_unique<ButtonAttachment> (processor.apvts, "xfm.ms.enabled", ms);
        steppedAttachment = std::make_unique<ButtonAttachment> (processor.apvts, "xfm.stepped", stepped);

        configureChannel (0);
        configureChannel (1);

        detail.setColour (juce::Label::textColourId, bbm::theme::muted());
        detail.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (detail);
        disclaimer.setText ("Manufacturer-guided topology. Not a measured TK Audio clone.", juce::dontSendNotification);
        disclaimer.setColour (juce::Label::textColourId, bbm::theme::muted());
        disclaimer.setFont (juce::Font (juce::FontOptions (12.f)));
        addAndMakeVisible (disclaimer);

        applyStepping();
        startTimerHz (12);
    }

    ~TransformerAudioProcessorEditor() override
    {
        releaseEditorLookAndFeel (*this);
    }

    void paint (juce::Graphics& g) override
    {
        bbm::chassis::paintPlate (g, getLocalBounds());
        bbm::chassis::paintCard (g, leftCard, bbm::theme::lemon(), false);
        bbm::chassis::paintCard (g, rightCard, bbm::theme::cobalt(), false);

        auto paintMeter = [&g] (juce::Rectangle<int> area, float amount, const juce::String& name)
        {
            g.setColour (bbm::theme::raised());
            g.fillRoundedRectangle (area.toFloat(), 6.f);
            g.setColour (bbm::theme::ink());
            g.drawRoundedRectangle (area.toFloat(), 6.f, 1.2f);
            const float shown = juce::jlimit (0.f, 1.f, amount);
            if (shown > 0.f)
            {
                auto fill = area.reduced (3);
                fill.setWidth (juce::roundToInt ((float) fill.getWidth() * shown));
                g.setColour (shown > 0.98f ? bbm::theme::warn() : bbm::theme::turquoise());
                g.fillRoundedRectangle (fill.toFloat(), 4.f);
            }
            g.setColour (bbm::theme::ink());
            g.setFont (juce::Font (juce::FontOptions (11.f)));
            g.drawText (name, area, juce::Justification::centred);
        };
        paintMeter (inMeter, processor.inPeak.load(), "IN");
        paintMeter (outMeter, processor.outPeak.load(), "OUT");
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (18, 16);
        auto header = area.removeFromTop (44);
        badge.setBounds (header.removeFromRight (168).reduced (4, 6));
        title.setBounds (header.reduced (0, 2));
        title.toFront (false);
        auto presetRow = area.removeFromTop (44);
        preset.setBounds (presetRow.reduced (2, 4));
        preset.toFront (false);
        auto modes = area.removeFromTop (32);
        link.setBounds (modes.removeFromLeft (90).reduced (2));
        stepped.setBounds (modes.removeFromLeft (130).reduced (2));
        disclaimer.setBounds (area.removeFromBottom (18));
        auto meters = area.removeFromBottom (22);
        inMeter = meters.removeFromLeft (meters.getWidth() / 2).reduced (4, 0);
        outMeter = meters.reduced (4, 0);
        detail.setBounds (area.removeFromBottom (28));

        auto face = area.reduced (4, 2);
        const int bandH = 214;
        if (face.getHeight() > bandH)
            face = face.withSizeKeepingCentre (face.getWidth(), bandH);
        const int gap = 72;
        leftCard = face.removeFromLeft ((face.getWidth() - gap) / 2).reduced (4, 0);
        rightCard = face.removeFromRight (leftCard.getWidth()).reduced (4, 0);
        ms.setBounds (face.withSizeKeepingCentre (64, 32));
        layoutChannel (0, leftCard.reduced (14, 12));
        layoutChannel (1, rightCard.reduced (14, 12));
    }

private:
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    struct Channel
    {
        juce::Label name;
        juce::TextButton on { "In" }, tx { "TX" }, sat { "Sat" }, even { "Even" }, ge { "Ge" }, classA { "A" }, hf { "HF" };
        juce::Slider drive, gain, trim, blend;
        juce::Label driveLabel, gainLabel, trimLabel, blendLabel;
    };

    void configureChannel (int index)
    {
        auto& channel = channels[(size_t) index];
        addAndMakeVisible (channel.name);
        channel.name.setJustificationType (juce::Justification::centredLeft);
        channel.name.setMinimumHorizontalScale (0.7f);
        channel.name.setFont (juce::Font (juce::FontOptions (16.f)));
        channel.name.setColour (juce::Label::textColourId, bbm::theme::ink());

        juce::TextButton* buttons[] = { &channel.on, &channel.tx, &channel.sat, &channel.even, &channel.ge, &channel.classA, &channel.hf };
        const char* leaves[] = { "enabled", "tx.enabled", "sat.enabled", "sat.even", "ge.enabled", "classA.enabled", "classA.hf" };
        for (int i = 0; i < 7; ++i)
        {
            buttons[i]->setClickingTogglesState (true);
            buttons[i]->setWantsKeyboardFocus (true);
            addAndMakeVisible (*buttons[i]);
            buttonAttachments.push_back (std::make_unique<ButtonAttachment> (processor.apvts, channelId (index, leaves[i]), *buttons[i]));
            const auto id = channelId (index, leaves[i]);
            auto* button = buttons[i];
            button->onClick = [this, id, button]
            {
                processor.applyUiGesture (id, button->getToggleState() ? 1.0f : 0.0f);
            };
        }
        channel.on.setTooltip ("Channel in. Off bypasses the whole channel, including Class A.");
        channel.tx.setTooltip ("TX Drive in. Low-end harmonics and the 30 Hz bump, with the level held steady.");
        channel.sat.setTooltip ("Passive saturation. Odd harmonics, driven by Gain.");
        channel.even.setTooltip ("Adds even harmonics inside Sat. Silent while Sat is off.");
        channel.ge.setTooltip ("Germanium stage, before the trim and blend. More even harmonics and a soft top.");
        channel.hf.setTooltip ("A little air inside Class A. Silent while A is off.");
        channel.classA.setTooltip ("Class A after the blend and after M/S decode. The face puts Ge and HF under this lamp, same as the unit.");
        channel.on.getProperties().set ("lamp", "green");
        channel.classA.getProperties().set ("lamp", "green");
        for (auto* lamp : { &channel.tx, &channel.sat, &channel.even, &channel.ge, &channel.hf })
            lamp->getProperties().set ("lamp", "red");

        addChannelKnob (channel.drive, channel.driveLabel, index, "tx.drive", "TX Drive", bbm::theme::lemon());
        addChannelKnob (channel.gain, channel.gainLabel, index, "gainDb", "Gain", bbm::theme::coral());
        addChannelKnob (channel.trim, channel.trimLabel, index, "trimDb", "Output trim", bbm::theme::turquoise());
        addChannelKnob (channel.blend, channel.blendLabel, index, "blend", "Blend", bbm::theme::cobalt());
        channel.drive.getProperties().set ("detents", 41);
        channel.drive.setTitle (index == 0 ? "A Drive" : "B Drive");
        channel.drive.setTooltip ("TX Drive. Low-frequency harmonics stay while the 30 Hz bump and the upper harmonics ease off.");
        channel.gain.setTooltip ("Up to +20 dB into the Sat and Ge stages.");
        channel.trim.setTooltip ("Output trim after Sat and Ge, from -20 dB to 0 dB, before Blend.");
        channel.blend.setTooltip ("Blends the harmonic stages with the dry signal. Class A still sits after this.");
    }

    void addChannelKnob (juce::Slider& slider, juce::Label& label, int index, const char* leaf,
                         const juce::String& name, juce::Colour accent)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
        styleSliderReadout (slider, &lookAndFeel);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setWantsKeyboardFocus (true);
        slider.setTitle (name);
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
        const auto id = channelId (index, leaf);
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.apvts, id, slider));
        slider.onValueChange = [this, id, &slider]
        {
            processor.applyUiGesture (id, (float) slider.getValue());
        };
    }

    void layoutChannel (int index, juce::Rectangle<int> area)
    {
        auto& channel = channels[(size_t) index];
        channel.name.setBounds (area.removeFromTop (26).reduced (8, 2));
        const int knob = 84;
        const int readout = 22;
        const int buttonH = 26;
        const int labelH = 16;
        const int stackH = knob + readout + buttonH + labelH;
        if (area.getHeight() > stackH)
            area = area.withSizeKeepingCentre (area.getWidth(), stackH);
        const int colW = area.getWidth() / 6;
        auto take = [&] { return area.removeFromLeft (colW).reduced (3, 0); };
        auto placeKnob = [&] (juce::Rectangle<int> cell, juce::Slider& slider, juce::Label& label, juce::TextButton* under)
        {
            auto dial = cell.removeFromTop (knob + readout);
            slider.setBounds (dial.withSizeKeepingCentre (juce::jmin (knob, dial.getWidth()), knob + readout));
            auto buttonRow = cell.removeFromTop (buttonH);
            if (under != nullptr)
                under->setBounds (buttonRow.reduced (8, 1));
            label.setBounds (cell.removeFromTop (labelH));
        };
        auto placeLamps = [&] (juce::Rectangle<int> cell, juce::TextButton& top, juce::TextButton& left, juce::TextButton& right)
        {
            auto dial = cell.removeFromTop (knob + readout);
            auto cluster = dial.withSizeKeepingCentre (juce::jmin (cell.getWidth() - 2, 100), 60);
            top.setBounds (cluster.removeFromTop (28).reduced (8, 1));
            left.setBounds (cluster.removeFromLeft (cluster.getWidth() / 2).reduced (2, 1));
            right.setBounds (cluster.reduced (2, 1));
        };

        placeKnob (take(), channel.drive, channel.driveLabel, &channel.tx);
        placeKnob (take(), channel.gain, channel.gainLabel, nullptr);
        placeLamps (take(), channel.on, channel.sat, channel.even);
        placeKnob (take(), channel.trim, channel.trimLabel, nullptr);
        placeLamps (take(), channel.classA, channel.ge, channel.hf);
        placeKnob (take(), channel.blend, channel.blendLabel, nullptr);
    }

    void applyStepping()
    {
        const bool snap = processor.apvts.getRawParameterValue ("xfm.stepped")->load() >= 0.5f;
        const double interval = snap ? 1.0 / 40.0 : 0.0;
        channels[0].drive.setRange (0.0, 1.0, interval);
        channels[1].drive.setRange (0.0, 1.0, interval);
    }

    void timerCallback() override
    {
        const int program = processor.getFactoryPresetIndex();
        if (preset.getSelectedId() != program + 1)
            preset.setSelectedId (program + 1, juce::dontSendNotification);
        detail.setText (processor.getProgramDetail (program), juce::dontSendNotification);

        const bool midSide = processor.apvts.getRawParameterValue ("xfm.ms.enabled")->load() >= 0.5f;
        channels[0].name.setText (midSide ? "Channel 1   MID" : "Channel 1", juce::dontSendNotification);
        channels[1].name.setText (midSide ? "Channel 2   SIDE" : "Channel 2", juce::dontSendNotification);
        const bool snap = processor.apvts.getRawParameterValue ("xfm.stepped")->load() >= 0.5f;
        if (snap != steppedKnobs)
        {
            steppedKnobs = snap;
            applyStepping();
        }
        repaint();
    }

    TransformerAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, detail, disclaimer;
    juce::ComboBox preset;
    juce::TextButton link { "LINK" }, ms { "M/S" }, stepped { "41 STEP" };
    boombap::UpdateBadge badge;
    Channel channels[2];
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::unique_ptr<ButtonAttachment> linkAttachment, msAttachment, steppedAttachment;
    juce::Rectangle<int> inMeter, outMeter, leftCard, rightCard;
    bool steppedKnobs = false;
    bbm::HostViewRecovery hostViewRecovery { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransformerAudioProcessorEditor)
};

juce::AudioProcessorEditor* TransformerAudioProcessor::createEditor()
{
    return new TransformerAudioProcessorEditor (*this);
}

bool TransformerAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TransformerAudioProcessor();
}

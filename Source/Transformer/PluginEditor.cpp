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
        setResizeLimits (980, 640, 1800, 1200);
        setSize (1080, 700);

        title.setText ("BoomBap Transformer", juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (28.f).withStyle ("Bold")));
        title.setJustificationType (juce::Justification::centredLeft);
        title.setMinimumHorizontalScale (0.6f);
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        title.setTitle ("BoomBap Transformer");
        addAndMakeVisible (title);

        for (int i = 0; i < processor.getNumPrograms(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
        preset.onChange = [this]
        {
            if (preset.getSelectedId() > 0)
                processor.setCurrentProgram (preset.getSelectedId() - 1);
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
        advanced.setClickingTogglesState (true);
        for (auto* button : { &link, &ms, &stepped, &advanced })
        {
            button->setWantsKeyboardFocus (true);
            addAndMakeVisible (*button);
        }
        link.setTooltip ("Copy a knob or switch you move onto the other channel. Host automation still writes one parameter.");
        ms.setTooltip ("Process mid and side instead of left and right. Class A stays on the decoded left and right.");
        stepped.setTooltip ("Snap your own knob moves to the 41 hardware detents. Automation stays smooth.");
        advanced.setButtonText ("Advanced");
        advanced.onClick = [this] { showAdvanced (advanced.getToggleState()); };

        linkAttachment = std::make_unique<ButtonAttachment> (processor.apvts, "xfm.link.enabled", link);
        msAttachment = std::make_unique<ButtonAttachment> (processor.apvts, "xfm.ms.enabled", ms);
        steppedAttachment = std::make_unique<ButtonAttachment> (processor.apvts, "xfm.stepped", stepped);

        configureChannel (0);
        configureChannel (1);

        addKnob (input, "Input", "xfm.inputDb", bbm::theme::turquoise());
        addKnob (output, "Output", "xfm.outputDb", bbm::theme::cobalt());
        quality.addItemList ({ "Direct", "Studio", "High" }, 1);
        compare.addItemList ({ "Live", "Input" }, 1);
        quality.setTooltip ("Direct is zero latency. Studio and High oversample and keep that latency while you switch stages.");
        compare.setTooltip ("Input listens to the digital input trim and skips the colour path.");
        addAndMakeVisible (quality);
        addAndMakeVisible (compare);
        qualityAttachment = std::make_unique<ComboAttachment> (processor.apvts, "xfm.quality", quality);
        compareAttachment = std::make_unique<ComboAttachment> (processor.apvts, "xfm.compareMode", compare);

        detail.setColour (juce::Label::textColourId, bbm::theme::muted());
        detail.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (detail);
        disclaimer.setText ("Manufacturer-guided topology. Not a measured TK Audio clone.", juce::dontSendNotification);
        disclaimer.setColour (juce::Label::textColourId, bbm::theme::muted());
        disclaimer.setFont (juce::Font (juce::FontOptions (12.f)));
        addAndMakeVisible (disclaimer);

        showAdvanced (false);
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
        g.setColour (bbm::theme::ink());
        g.setFont (juce::Font (juce::FontOptions (13.f)));
        g.drawText ("TX  →  GAIN  →  SAT / EVEN  →  GE  →  TRIM  →  BLEND  →  CLASS A / HF",
                    pathArea, juce::Justification::centredLeft);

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

        auto curveBox = mascot.withTrimmedBottom (14);
        const float x0 = (float) curveBox.getX();
        const float y0 = (float) curveBox.getBottom();
        const float x1 = (float) curveBox.getCentreX();
        const float y1 = (float) curveBox.getY();
        const float x2 = (float) curveBox.getRight();
        const float y2 = (float) curveBox.getCentreY();
        const float x3 = (float) curveBox.getRight();
        const float y3 = (float) curveBox.getBottom();
        g.setColour (bbm::theme::turquoise().withAlpha (0.9f));
        juce::Path iron;
        iron.startNewSubPath (x0, y0);
        iron.cubicTo (x1, y1, x2, y2, x3, y3);
        g.strokePath (iron, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float travel = 0.18f + 0.64f * bendShown;
        const float u = 1.f - travel;
        const float bx = u * u * u * x0 + 3.f * u * u * travel * x1 + 3.f * u * travel * travel * x2 + travel * travel * travel * x3;
        const float by = u * u * u * y0 + 3.f * u * u * travel * y1 + 3.f * u * travel * travel * y2 + travel * travel * travel * y3;
        g.setColour (bbm::theme::coral());
        g.fillEllipse (bx - 6.f, by - 6.f, 12.f, 12.f);
        g.setColour (bbm::theme::ink());
        g.drawEllipse (bx - 6.f, by - 6.f, 12.f, 12.f, 1.4f);
        g.setFont (juce::Font (juce::FontOptions (10.f)));
        g.drawText ("BEND", mascot.withTop (curveBox.getBottom()), juce::Justification::centred);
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
        auto modes = area.removeFromTop (36);
        link.setBounds (modes.removeFromLeft (90).reduced (2));
        ms.setBounds (modes.removeFromLeft (110).reduced (2));
        stepped.setBounds (modes.removeFromLeft (130).reduced (2));
        advanced.setBounds (modes.removeFromLeft (120).reduced (2));
        pathArea = area.removeFromTop (22).reduced (4, 0);
        disclaimer.setBounds (area.removeFromBottom (18));
        auto meters = area.removeFromBottom (22);
        inMeter = meters.removeFromLeft (meters.getWidth() / 2).reduced (4, 0);
        outMeter = meters.reduced (4, 0);
        detail.setBounds (area.removeFromBottom (32));

        auto extra = area.removeFromBottom (showExtras ? 92 : 0);
        if (showExtras)
        {
            auto knobs = extra.removeFromTop (78);
            input.setBounds (knobs.removeFromLeft (knobs.getWidth() / 2).reduced (8, 0));
            output.setBounds (knobs.reduced (8, 0));
            quality.setBounds (extra.removeFromLeft (extra.getWidth() / 2).reduced (8, 4));
            compare.setBounds (extra.reduced (8, 4));
        }

        mascot = area.removeFromRight (72).removeFromTop (56).reduced (8);
        auto left = area.removeFromLeft (area.getWidth() / 2).reduced (6, 0);
        auto right = area.reduced (6, 0);
        layoutChannel (0, left);
        layoutChannel (1, right);
    }

private:
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Channel
    {
        juce::Label name;
        juce::TextButton on { "ON" }, tx { "TX" }, sat { "SAT" }, even { "EVEN" }, ge { "GE" }, classA { "A" }, hf { "HF" };
        juce::Slider drive, gain, trim, blend;
        juce::Label driveLabel, gainLabel, trimLabel, blendLabel;
    };

    void configureChannel (int index)
    {
        auto& channel = channels[(size_t) index];
        addAndMakeVisible (channel.name);
        channel.name.setJustificationType (juce::Justification::centredLeft);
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
            buttons[i]->onClick = [this, id] { gesture (id); };
        }
        channel.even.setTooltip ("Even harmonics in the Sat stage. Silent while Sat is off.");
        channel.hf.setTooltip ("High-frequency lift inside Class A. Silent while Class A is off.");
        channel.classA.setTooltip ("Class A output stage, after Blend and after M/S decode.");

        addChannelKnob (channel.drive, channel.driveLabel, index, "tx.drive", "Drive", bbm::theme::lemon());
        addChannelKnob (channel.gain, channel.gainLabel, index, "gainDb", "Gain", bbm::theme::coral());
        addChannelKnob (channel.trim, channel.trimLabel, index, "trimDb", "Trim", bbm::theme::turquoise());
        addChannelKnob (channel.blend, channel.blendLabel, index, "blend", "Blend", bbm::theme::cobalt());
        channel.drive.getProperties().set ("detents", 41);
        channel.drive.setTitle (index == 0 ? "A Drive" : "B Drive");
        channel.drive.setTooltip ("TX drive. Low-frequency harmonics stay while the 30 Hz bump and upper harmonics ease off.");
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
        slider.onDragEnd = [this, id] { gesture (id); };
    }

    void addKnob (juce::Slider& slider, const juce::String& name, const char* id, juce::Colour accent)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
        styleSliderReadout (slider, &lookAndFeel);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setTitle (name);
        slider.setName (name);
        addAndMakeVisible (slider);
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.apvts, id, slider));
    }

    void layoutChannel (int index, juce::Rectangle<int> area)
    {
        auto& channel = channels[(size_t) index];
        channel.name.setBounds (area.removeFromTop (24));
        auto buttons = area.removeFromTop (34);
        juce::TextButton* row[] = { &channel.on, &channel.tx, &channel.sat, &channel.even, &channel.ge, &channel.classA, &channel.hf };
        const int width = buttons.getWidth() / 7;
        for (auto* button : row)
            button->setBounds (buttons.removeFromLeft (width).reduced (2, 2));
        auto knobs = area;
        juce::Slider* sliders[] = { &channel.drive, &channel.gain, &channel.trim, &channel.blend };
        juce::Label* labels[] = { &channel.driveLabel, &channel.gainLabel, &channel.trimLabel, &channel.blendLabel };
        const int knobWidth = knobs.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = knobs.removeFromLeft (knobWidth).reduced (4, 0);
            labels[i]->setBounds (cell.removeFromTop (16));
            sliders[i]->setBounds (cell);
        }
    }

    void showAdvanced (bool open)
    {
        showExtras = open;
        input.setVisible (open);
        output.setVisible (open);
        quality.setVisible (open);
        compare.setVisible (open);
        resized();
    }

    void applyStepping()
    {
        const bool snap = processor.apvts.getRawParameterValue ("xfm.stepped")->load() >= 0.5f;
        const double interval = snap ? 1.0 / 40.0 : 0.0;
        channels[0].drive.setRange (0.0, 1.0, interval);
        channels[1].drive.setRange (0.0, 1.0, interval);
    }

    void gesture (const juce::String& id)
    {
        if (auto* value = processor.apvts.getRawParameterValue (id))
            processor.applyUiGesture (id, value->load());
    }

    void timerCallback() override
    {
        const int program = processor.getCurrentProgram();
        if (preset.getSelectedId() != program + 1)
            preset.setSelectedId (program + 1, juce::dontSendNotification);
        detail.setText (processor.getProgramDetail (program), juce::dontSendNotification);

        const bool midSide = processor.apvts.getRawParameterValue ("xfm.ms.enabled")->load() >= 0.5f;
        channels[0].name.setText (midSide ? "MID" : "LEFT", juce::dontSendNotification);
        channels[1].name.setText (midSide ? "SIDE" : "RIGHT", juce::dontSendNotification);
        const bool snap = processor.apvts.getRawParameterValue ("xfm.stepped")->load() >= 0.5f;
        if (snap != steppedKnobs)
        {
            steppedKnobs = snap;
            applyStepping();
        }
        ms.setButtonText (midSide ? "M/S" : "L/R");
        const float target = juce::jlimit (0.f, 1.f, processor.outPeak.load());
        bendShown += 0.35f * (target - bendShown);
        repaint();
    }

    TransformerAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    juce::Label title, detail, disclaimer;
    juce::ComboBox preset, quality, compare;
    juce::TextButton link { "LINK" }, ms { "L/R" }, stepped { "41 STEP" }, advanced { "Advanced" };
    boombap::UpdateBadge badge;
    Channel channels[2];
    juce::Slider input, output;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::unique_ptr<ButtonAttachment> linkAttachment, msAttachment, steppedAttachment;
    std::unique_ptr<ComboAttachment> qualityAttachment, compareAttachment;
    juce::Rectangle<int> pathArea, inMeter, outMeter, mascot;
    bool showExtras = false;
    bool steppedKnobs = false;
    float bendShown = 0.f;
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

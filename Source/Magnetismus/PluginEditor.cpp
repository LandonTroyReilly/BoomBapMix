#include "PluginProcessor.h"

#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"
#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

class BoomBapMagnetismusAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapMagnetismusAudioProcessorEditor (BoomBapMagnetismusAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (980, 560, 1800, 1100);
        setSize (1120, 640);
        title.setText ("BoomBap Magnetismus", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        title.setFont (juce::Font (juce::FontOptions (20.f).withStyle ("Bold")));
        title.setMinimumHorizontalScale (0.6f);
        addAndMakeVisible (title);
        addAndMakeVisible (updateBadge);
        note.setText ("Same path as the unit: compressor, then the flux rounder, then the output transformer.",
                      juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);

        for (int i = 0; i < processor.getFactoryPresetCount(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (processor.getFactoryPresetIndex(), juce::dontSendNotification);
        preset.setJustificationType (juce::Justification::centredLeft);
        preset.setColour (juce::ComboBox::textColourId, bbm::theme::ink());
        preset.setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
        preset.onChange = [this] { processor.loadFactoryPreset (preset.getSelectedItemIndex()); };
        addAndMakeVisible (preset);

        auto setupKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& name, const char* id)
        {
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
            styleSliderReadout (slider, &lookAndFeel);
            label.setText (name, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setColour (juce::Label::textColourId, bbm::theme::ink());
            addAndMakeVisible (label);
            addAndMakeVisible (slider);
            knobAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, slider));
        };
        setupKnob (threshold, thresholdLabel, "Threshold", "mg.threshold");
        setupKnob (timing, timingLabel, "Timing", "mg.timing");
        setupKnob (ratio, ratioLabel, "Ratio", "mg.ratio");
        setupKnob (makeup, makeupLabel, "Makeup", "mg.makeup");
        setupKnob (output, outputLabel, "Output", "mg.output");

        timing.setTextValueSuffix ("");
        timing.textFromValueFunction = [] (double value)
        {
            static const char* pairs[] = { "7/11", "10/16", "15/25", "21/44", "38/120", "68/220", "130/520", "286/1.6k", "611/2.8k", "1.3k/4.5k" };
            const int index = juce::jlimit (0, 9, (int) std::lround (value));
            return juce::String (index + 1) + "  " + pairs[index];
        };
        timing.valueFromTextFunction = [] (const juce::String& text)
        {
            return (double) juce::jlimit (0, 9, text.getIntValue() - 1);
        };
        timing.setTooltip ("One stepped control for attack and release. 1 is 7 ms / 11 ms. 10 is 1.3 s / 4.5 s.");
        threshold.setTooltip ("The compressor starts once the signal passes this level.");
        ratio.textFromValueFunction = [] (double value)
        {
            const float steps[] = { 1.f, 1.5f, 2.f, 4.f, 8.f, 20.f };
            const char* names[] = { "OFF", "1.5", "2", "4", "8", "LIM" };
            int best = 0;
            float bestDistance = 1000.f;
            for (int i = 0; i < 6; ++i)
            {
                const float distance = std::abs (steps[i] - (float) value);
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = i;
                }
            }
            return juce::String (names[best]);
        };
        ratio.onDragEnd = [this]
        {
            const float steps[] = { 1.f, 1.5f, 2.f, 4.f, 8.f, 20.f };
            const float raw = (float) ratio.getValue();
            float best = steps[0];
            float bestDistance = 1000.f;
            for (float step : steps)
                if (std::abs (step - raw) < bestDistance)
                {
                    bestDistance = std::abs (step - raw);
                    best = step;
                }
            if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter ("mg.ratio")))
                parameter->setValueNotifyingHost (parameter->convertTo0to1 (best));
        };
        ratio.setTooltip ("OFF leaves the compressor out. LIM holds the peaks.");
        makeup.setTooltip ("Makes up the gain reduction and sets how hard the signal hits the flux stage. Aim the meter at 0.");
        output.setTooltip ("Restores the level and drives the output transformer. 0 is unity.");

        intensity.setSliderStyle (juce::Slider::LinearVertical);
        intensity.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 22);
        styleSliderReadout (intensity, &lookAndFeel);
        intensity.setTooltip ("How far the flux window rounds the transient. 0 leaves it alone.");
        intensityLabel.setText ("Intensity", juce::dontSendNotification);
        intensityLabel.setJustificationType (juce::Justification::centred);
        intensityLabel.setColour (juce::Label::textColourId, bbm::theme::ink());
        addAndMakeVisible (intensity);
        addAndMakeVisible (intensityLabel);
        intensityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "mg.intensity", intensity);
        intensity.textFromValueFunction = [] (double value) { return juce::String (value / 10.0, 1); };
        intensity.valueFromTextFunction = [] (const juce::String& text) { return text.getDoubleValue() * 10.0; };

        eisen.setClickingTogglesState (true);
        kobalt.setClickingTogglesState (true);
        nickel.setClickingTogglesState (true);
        eisen.setTooltip ("Widest transient window.");
        kobalt.setTooltip ("Middle transient window.");
        nickel.setTooltip ("Narrowest transient window, the edge of a hit.");
        eisen.getProperties().set ("lamp", "amber");
        kobalt.getProperties().set ("lamp", "amber");
        nickel.getProperties().set ("lamp", "amber");
        eisen.onClick = [this] { setFlux (2); };
        kobalt.onClick = [this] { setFlux (1); };
        nickel.onClick = [this] { setFlux (0); };
        for (auto* button : { &eisen, &kobalt, &nickel, &bypass })
            addAndMakeVisible (*button);
        bypass.setClickingTogglesState (true);
        bypass.setTooltip ("Hard bypass of the compressor, the flux stage, and the output transformer.");
        bypass.getProperties().set ("lamp", "amber");
        bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "mg.bypass", bypass);

        grCaption.setText ("GR", juce::dontSendNotification);
        vuCaption.setText ("VU", juce::dontSendNotification);
        fluxCaption.setText ("Flux", juce::dontSendNotification);
        for (auto* label : { &grCaption, &vuCaption, &fluxCaption })
        {
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, bbm::theme::ink());
            addAndMakeVisible (*label);
        }
        startTimerHz (15);
    }

    ~BoomBapMagnetismusAudioProcessorEditor() override { releaseEditorLookAndFeel (*this); }

    void paint (juce::Graphics& g) override
    {
        bbm::chassis::paintPlate (g, getLocalBounds());
        bbm::chassis::paintCard (g, compressorCard, bbm::theme::coral());
        bbm::chassis::paintCard (g, fluxCard, bbm::theme::turquoise());
        paintMeter (g, grMeter, processor.reductionDb.load() / 20.f, true);
        const float vu = juce::jmap (processor.workDb.load(), -24.f, 6.f, 0.f, 1.f);
        paintMeter (g, vuMeter, vu, false);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto titleRow = area.removeFromTop (40);
        updateBadge.setBounds (titleRow.removeFromRight (168).reduced (4, 4));
        title.setBounds (titleRow);
        title.toFront (false);
        note.setBounds (area.removeFromTop (28));
        preset.setBounds (area.removeFromTop (40).reduced (0, 4));
        preset.toFront (false);
        area.removeFromTop (6);
        auto face = area.reduced (4, 8);
        if (face.getHeight() > 280)
            face = face.withSizeKeepingCentre (face.getWidth(), 270);
        compressorCard = face.removeFromLeft (face.getWidth() * 58 / 100).reduced (4, 0);
        fluxCard = face.reduced (4, 0);

        auto comp = compressorCard.reduced (12, 10);
        auto fluxArea = fluxCard.reduced (12, 10);
        auto placeKnob = [] (juce::Rectangle<int> cell, juce::Slider& slider, juce::Label& label)
        {
            label.setBounds (cell.removeFromBottom (18));
            const int side = juce::jmin (112, cell.getWidth() - 6, cell.getHeight() - 4);
            slider.setBounds (cell.withSizeKeepingCentre (side, side));
        };
        const int knobW = comp.getWidth() / 6;
        placeKnob (comp.removeFromLeft (knobW), threshold, thresholdLabel);
        placeKnob (comp.removeFromLeft (knobW), timing, timingLabel);
        placeKnob (comp.removeFromLeft (knobW), ratio, ratioLabel);
        placeKnob (comp.removeFromLeft (knobW), makeup, makeupLabel);
        auto gr = comp.removeFromLeft (comp.getWidth() / 2);
        grCaption.setBounds (gr.removeFromBottom (18));
        grMeter = gr.withSizeKeepingCentre (28, juce::jmin (168, gr.getHeight() - 8));
        vuCaption.setBounds (comp.removeFromBottom (18));
        vuMeter = comp.withSizeKeepingCentre (28, juce::jmin (168, comp.getHeight() - 8));

        const int fluxW = fluxArea.getWidth() / 4;
        auto fluxButtons = fluxArea.removeFromLeft (fluxW);
        fluxCaption.setBounds (fluxButtons.removeFromBottom (18));
        auto stack = fluxButtons.withSizeKeepingCentre (juce::jmin (108, fluxButtons.getWidth() - 4), 126);
        eisen.setBounds (stack.removeFromTop (38).reduced (2, 2));
        kobalt.setBounds (stack.removeFromTop (38).reduced (2, 2));
        nickel.setBounds (stack.reduced (2, 2));
        auto sliderCell = fluxArea.removeFromLeft (fluxW);
        intensityLabel.setBounds (sliderCell.removeFromBottom (18));
        intensity.setBounds (sliderCell.withSizeKeepingCentre (46, juce::jmin (168, sliderCell.getHeight() - 8)));
        placeKnob (fluxArea.removeFromLeft (fluxW), output, outputLabel);
        bypass.setBounds (fluxArea.withSizeKeepingCentre (juce::jmin (108, fluxArea.getWidth() - 8), 42));
    }

private:
    void setFlux (int index)
    {
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter ("mg.flux")))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) index));
    }

    void paintMeter (juce::Graphics& g, juce::Rectangle<int> area, float amount, bool reduction) const
    {
        g.setColour (bbm::theme::raised());
        g.fillRoundedRectangle (area.toFloat(), 8.f);
        g.setColour (bbm::theme::ink());
        g.drawRoundedRectangle (area.toFloat(), 8.f, 1.4f);
        const int segments = 12;
        auto inner = area.reduced (8, 8);
        const int gap = 3;
        const int segH = std::max (4, (inner.getHeight() - gap * (segments - 1)) / segments);
        const int lit = juce::jlimit (0, segments, (int) std::round (juce::jlimit (0.f, 1.f, amount) * (float) segments));
        for (int i = 0; i < segments; ++i)
        {
            auto segment = inner.removeFromBottom (segH);
            inner.removeFromBottom (gap);
            const bool on = i < lit;
            const bool hot = i > segments - 3;
            g.setColour (on ? (hot && ! reduction ? bbm::theme::warn() : bbm::theme::turquoise()) : bbm::theme::panel());
            g.fillRoundedRectangle (segment.toFloat(), 2.f);
        }
    }

    void timerCallback() override
    {
        const int flux = (int) std::lround (processor.apvts.getRawParameterValue ("mg.flux")->load());
        eisen.setToggleState (flux == 2, juce::dontSendNotification);
        kobalt.setToggleState (flux == 1, juce::dontSendNotification);
        nickel.setToggleState (flux == 0, juce::dontSendNotification);
        if (preset.getSelectedItemIndex() != processor.getFactoryPresetIndex())
            preset.setSelectedItemIndex (processor.getFactoryPresetIndex(), juce::dontSendNotification);
        repaint();
    }

    BoomBapMagnetismusAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    boombap::UpdateBadge updateBadge;
    juce::Label title, note, thresholdLabel, timingLabel, ratioLabel, makeupLabel, outputLabel, intensityLabel;
    juce::Label grCaption, vuCaption, fluxCaption;
    juce::ComboBox preset;
    juce::Slider threshold, timing, ratio, makeup, output, intensity;
    juce::TextButton eisen { "EISEN" }, kobalt { "KOBALT" }, nickel { "NICKEL" }, bypass { "BYPASS" };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> knobAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> intensityAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::Rectangle<int> grMeter, vuMeter, compressorCard, fluxCard;
    bbm::HostViewRecovery hostViewRecovery { *this };
};

juce::AudioProcessorEditor* BoomBapMagnetismusAudioProcessor::createEditor()
{
    return new BoomBapMagnetismusAudioProcessorEditor (*this);
}

bool BoomBapMagnetismusAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapMagnetismusAudioProcessor();
}
